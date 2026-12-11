#include "tracker.h"
#include "bencode.h"
#include "tcp_utils.h"
#include "torrent.h"
#include "url.h"
#include "wire.h"
#include "xmalloc.h"

#include <arpa/inet.h>
#include <netdb.h>
#include <netinet/in.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

#define LISTEN_PORT "6881"     /* our port, sent to the tracker */
#define PCT_ENCODED_BYTE_LEN 3 /* one unsafe byte becomes "%XX" */
#define ENCODED_HASH_SIZE (SHA_DIGEST_LENGTH * PCT_ENCODED_BYTE_LEN + 1)

void format_hash(const unsigned char *in, size_t n, char *out) {
  size_t pos = 0;
  for (size_t i = 0; i < n; i++) {
    unsigned char b = in[i];
    if (IS_SAFE(b)) {
      out[pos] = b;
      pos++;
    } else {
      out[pos] = '%';
      char out_tmp[2 + 1]; /* 2 hex digits + '\0' */
      snprintf(out_tmp, sizeof out_tmp, "%02X", b);
      strcpy(out + pos + 1, out_tmp);
      pos += PCT_ENCODED_BYTE_LEN;
    }
  }
  out[pos] = '\0';
}

void build_announce_request(const torrent_t *tor, const url_t *u,
                            const char *peer_id, char *req, size_t req_size) {
  char sep = (strchr(u->path, '?') != NULL) ? '&' : '?';

  char encoded[ENCODED_HASH_SIZE];
  format_hash(tor->info_hash, SHA_DIGEST_LENGTH, encoded);

  snprintf(req, req_size,
           "GET "
           "%s%cinfo_hash=%s&peer_id=%s&port=%s&uploaded=0&downloaded=0&"
           "left=%llu&"
           "compact=1 HTTP/1.0\r\nHost:%s:%s\r\n\r\n",
           u->path, sep, encoded, peer_id, LISTEN_PORT,
           (unsigned long long)tor->length, u->host, u->port);
}

peer_t *fill_peers(bencode_entry_t *p, size_t *count) {
  if (p->type != B_STR) {
    fprintf(stderr, "the peers are not in compact mode\n");
    exit(EXIT_FAILURE);
  }
  if (p->as.string.size % N_BYTE_PER_PEER != 0) {
    fprintf(stderr, "the peers are malformed : not a multiple of %d\n",
            N_BYTE_PER_PEER);
    exit(EXIT_FAILURE);
  }

  size_t p_size = p->as.string.size / N_BYTE_PER_PEER;
  *count = p_size;

  peer_t *peers = xmalloc(p_size * sizeof *peers);

  for (size_t i = 0; i < *count; i++) {
    unsigned char *peer =
        (unsigned char *)p->as.string.str + (i * N_BYTE_PER_PEER);
    struct in_addr ip;
    memcpy(&ip, peer, PEER_IP_LEN);
    /* port: the 2 bytes after the IP, big-endian */
    uint16_t port = (peer[PEER_IP_LEN] << 8) | peer[PEER_IP_LEN + 1];

    peers[i] = (peer_t){.addr = ip, .port = port};
  }

  return peers;
}

#define PEERS_PER_ROW 2
#define PEER_TEXT_SIZE (INET_ADDRSTRLEN + sizeof ":65535")

void tracker_show_peers(peer_t *peers, size_t n) {
  const char *rule =
      "────────────────────────────────────────────────────────────";

  printf("\npiecemeal — peers\n");
  printf("%s\n", rule);
  printf("  %-12s  %zu\n", "Peers", n);
  printf("%s\n", rule);

  if (n == 0)
    printf("  (no peers returned by the tracker)\n");

  for (size_t i = 0; i < n; i++) {
    char ip[INET_ADDRSTRLEN];
    char peer_text[PEER_TEXT_SIZE];

    inet_ntop(AF_INET, &peers[i].addr, ip, sizeof ip);
    snprintf(peer_text, sizeof peer_text, "%s:%u", ip, peers[i].port);

    printf("  %3zu  %-21s", i + 1, peer_text);

    if ((i + 1) % PEERS_PER_ROW == 0 || i + 1 == n)
      printf("\n");
  }

  printf("%s\n", rule);
}

int tracker_announce(const torrent_t *t, peer_t **peers, size_t *count) {
  url_t u;
  if (url_parse(t->announce, &u) != 0) {
    fprintf(stderr, "unsupported announce URL: %s\n", t->announce);
    return 1;
  }

  int s = tcp_connect(u.host, u.port, 5);
  if (s == -1)
    return 2;

  const char *peer_id = PEER_ID;
  char req[REQUEST_BUF_SIZE];
  build_announce_request(t, &u, peer_id, req, sizeof req);

  if (send_all(s, req, strlen(req)) != 0) {
    close(s);
    return 2;
  }

  unsigned char buf[RESPONSE_BUF_SIZE];
  ssize_t received = recv_all(s, buf, sizeof buf);
  close(s);
  if (received < 0)
    return 2;

  size_t body_len;
  unsigned char *body = find_body(buf, (size_t)received, &body_len);
  if (body == NULL) {
    fprintf(stderr, "malformed HTTP response: no end of headers\n");
    return 2;
  }

  bencode_entry_t *root = decode_one_entry(&body);
  bencode_entry_t *p = dict_get(root, "peers");

  *peers = fill_peers(p, count);

  free_bencode_tree(root);

  return 0;
}

#include "tracker.h"
#include "bencode.h"
#include "torrent.h"
#include "url.h"
#include "xmalloc.h"
#include <arpa/inet.h>
#include <netdb.h>
#include <netinet/in.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#define LISTEN_PORT "6881"             /* our port, sent to the tracker */
#define PEER_ID "-PM0001-000000000001" /* 20 bytes identifying this client */
#define PCT_ENCODED_BYTE_LEN 3         /* one unsafe byte becomes "%XX" */
#define ENCODED_HASH_SIZE (SHA_DIGEST_LENGTH * PCT_ENCODED_BYTE_LEN + 1)
#define REQUEST_BUF_SIZE 2048
#define RESPONSE_BUF_SIZE 2048
#define HTTP_HEADER_END "\r\n\r\n"
#define HTTP_HEADER_END_LEN (sizeof HTTP_HEADER_END - 1)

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

int tcp_connect(const char *host, const char *port) {
  struct addrinfo hints, *res;
  int status;
  int s;

  memset(&hints, 0, sizeof hints);
  hints.ai_family = AF_INET;
  hints.ai_socktype = SOCK_STREAM;

  if ((status = getaddrinfo(host, port, &hints, &res)) != 0) {
    fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(status));
    return -1;
  }

  if ((s = socket(res->ai_family, res->ai_socktype, res->ai_protocol)) == -1) {
    perror("socket");
    freeaddrinfo(res);
    return -1;
  }

  if (connect(s, res->ai_addr, res->ai_addrlen) == -1) {
    perror("connect");
    close(s);
    freeaddrinfo(res);
    return -1;
  }

  freeaddrinfo(res);
  return s;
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

int send_all(int s, const char *data, size_t len) {
  size_t sent = 0;
  while (sent < len) {
    ssize_t n = send(s, data + sent, len - sent, 0);
    if (n < 0) {
      perror("send");
      return -1;
    }
    sent += n;
  }
  return 0;
}

ssize_t recv_all(int s, unsigned char *buf, size_t cap) {
  size_t received = 0;
  while (1) {
    if (received == cap) {
      fprintf(stderr, "recv: response larger than %zu bytes\n", cap);
      return -1;
    }
    ssize_t n = recv(s, buf + received, cap - received, 0);
    if (n < 0) {
      perror("recv");
      return -1;
    }
    if (n == 0)
      break;
    received += n;
  }
  return (ssize_t)received;
}

unsigned char *find_body(unsigned char *buf, size_t len, size_t *body_len) {
  for (size_t i = 0; i + HTTP_HEADER_END_LEN <= len; i++) {
    if (memcmp(buf + i, HTTP_HEADER_END, HTTP_HEADER_END_LEN) == 0) {
      *body_len = len - (i + HTTP_HEADER_END_LEN);
      return buf + i + HTTP_HEADER_END_LEN;
    }
  }
  return NULL;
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
#define PEER_TEXT_SIZE (INET_ADDRSTRLEN + sizeof ":65535") /* "ip:port" + '\0' */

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

  int s = tcp_connect(u.host, u.port);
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

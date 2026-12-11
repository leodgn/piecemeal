#include "wire.h"
#include <arpa/inet.h>
#include <stdio.h>
#include <string.h>

void build_handshake(const torrent_t *t, const char *peer_id,
                     unsigned char *out) {
  *out = PSTR_LEN;
  memcpy(out + 1, "BitTorrent protocol", PSTR_LEN);
  memset(out + 20, 0, RESERVED_LEN);
  memcpy(out + 28, t->info_hash, SHA_DIGEST_LENGTH);
  memcpy(out + 48, peer_id, SHA_DIGEST_LENGTH);
}

bool check_handshake(unsigned char *buf, char *ip, const void *info_hash) {
  if (buf[0] != PSTR_LEN || memcmp(buf + 1, "BitTorrent protocol", 19) != 0) {
    fprintf(stderr, "peer %s do not respect protocol", ip);
    return false;
  }

  if (memcmp(buf + 28, info_hash, 20) != 0) {
    fprintf(stderr, "peer %s did not responded for the same torrent", ip);
    return false;
  }

  return true;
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

#ifndef WIRE_H
#define WIRE_H

#include "torrent.h"
#include <stdbool.h>

#define PSTR "BitTorrent protocol"
#define PSTR_LEN 19
#define RESERVED_LEN 8
#define LENGTH_LEN 4
#define HANDSHAKE_LEN                                                          \
  (1 + PSTR_LEN + RESERVED_LEN + 2 * SHA_DIGEST_LENGTH) /* 68 */
#define HTTP_HEADER_END "\r\n\r\n"
#define HTTP_HEADER_END_LEN (sizeof HTTP_HEADER_END - 1)
#define REQUEST_BUF_SIZE 2048
#define RESPONSE_BUF_SIZE 2048


void build_handshake(const torrent_t *t, const char *peer_id,
                     unsigned char *out);

bool check_handshake(unsigned char *buf, char *ip, const void *info_hash);

unsigned char *find_body(unsigned char *buf, size_t len, size_t *body_len);

#endif // !WIRE_H

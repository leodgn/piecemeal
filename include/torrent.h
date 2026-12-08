#ifndef TORRENT_H
#define TORRENT_H
#include "bencode.h"
#include <openssl/sha.h>
#include <stddef.h>
#include <stdint.h>

typedef struct torrent {
  char *announce; /* tracker URL: own copy, '\0'-terminated        */
  char *name;     /* file name:   own copy, '\0'-terminated        */

  uint64_t length;       /* file size in bytes: 64-bit, files can be > 4 GB */
  uint32_t piece_length; /* bytes per piece (the last piece may be shorter) */

  size_t piece_count; /* number of pieces = size of `pieces` / SHA_DIGEST_LENGTH      */
  unsigned char *piece_hashes; /* piece_count × SHA1_LEN bytes, own copy */

  unsigned char
      info_hash[SHA_DIGEST_LENGTH]; /* SHA-1 of the raw bencoded `info` bytes */
} torrent_t;

torrent_t *torrent_fill(bencode_entry_t *b_file);

void torrent_show_info(torrent_t *t);

void torrent_free(torrent_t *t);

#endif // !DEBUG

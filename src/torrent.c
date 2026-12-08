#include "torrent.h"
#include "xmalloc.h"
#include <openssl/sha.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

torrent_t *fill_torrent(bencode_entry_t *b_file) {
  torrent_t *t = xmalloc(sizeof *t);

  bencode_entry_t *announce = dict_get(b_file, "announce");
  bencode_entry_t *info = dict_get(b_file, "info");
  bencode_entry_t *name = dict_get(info, "name");
  bencode_entry_t *length = dict_get(info, "length");
  bencode_entry_t *piece_lenght = dict_get(info, "piece length");
  bencode_entry_t *pieces = dict_get(info, "pieces");

  // announce
  size_t announce_size = announce->as.string.size;
  char *announce_cpy = xmalloc(announce_size + 1);
  memcpy(announce_cpy, announce->as.string.str, announce_size);
  announce_cpy[announce_size] = '\0';
  t->announce = announce_cpy;

  // name
  size_t name_size = name->as.string.size;
  char *name_cpy = xmalloc(name_size + 1);
  memcpy(name_cpy, name->as.string.str, name_size);
  name_cpy[name_size] = '\0';
  t->name = name_cpy;

  // length
  t->length = length->as.integer.value;

  // piece_lenght
  t->piece_length = piece_lenght->as.integer.value;

  // pieces_count
  size_t pieces_size = pieces->as.string.size;
  size_t piece_count = pieces_size / SHA_DIGEST_LENGTH;
  uint64_t expected = (t->length + t->piece_length - 1) / t->piece_length;
  if (piece_count != expected) {
    fprintf(stderr, "invalid torrent: %zu hashes for %llu pieces\n",
            piece_count, (unsigned long long)expected);
    exit(EXIT_FAILURE);
  }
  t->piece_count = piece_count;

  // piece_hashes
  unsigned char *piece_hashes = xmalloc(pieces_size + 1);
  memcpy(piece_hashes, pieces->as.string.str, pieces_size);
  piece_hashes[pieces_size] = '\0';
  t->piece_hashes = piece_hashes;

  // info_hash
  SHA1(info->raw, info->raw_len, t->info_hash);

  return t;
}

void torrent_free(torrent_t *t) {
  free(t->announce);
  free(t->name);
  free(t->piece_hashes);
  free(t);
}

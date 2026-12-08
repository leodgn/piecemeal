#include "torrent.h"
#include "xmalloc.h"
#include <openssl/sha.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

torrent_t *torrent_fill(bencode_entry_t *b_file) {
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

static void format_size(uint64_t bytes, char *buf, size_t buf_size) {
  const char *units[] = {"B", "KiB", "MiB", "GiB", "TiB"};
  double value = (double)bytes;
  size_t u = 0;

  while (value >= 1024.0 && u < sizeof units / sizeof units[0] - 1) {
    value /= 1024.0;
    u++;
  }
  if (u == 0)
    snprintf(buf, buf_size, "%llu B", (unsigned long long)bytes);
  else
    snprintf(buf, buf_size, "%.1f %s", value, units[u]);
}

void torrent_show_info(torrent_t *t) {
  const char *rule =
      "────────────────────────────────────────────────────────────";
  char size[32], piece[32], last[32];

  uint64_t last_piece =
      t->length - (uint64_t)t->piece_length * (t->piece_count - 1);

  format_size(t->length, size, sizeof size);
  format_size(t->piece_length, piece, sizeof piece);
  format_size(last_piece, last, sizeof last);

  printf("piecemeal — torrent info\n");
  printf("%s\n", rule);
  printf("  %-12s  %s\n", "Name", t->name);
  printf("  %-12s  %s  (%llu bytes)\n", "Size", size,
         (unsigned long long)t->length);
  printf("  %-12s  %zu × %s  (last piece: %s)\n", "Pieces", t->piece_count,
         piece, last);

  printf("  %-12s  ", "Info hash");
  for (size_t i = 0; i < SHA_DIGEST_LENGTH; i++)
    printf("%02x", t->info_hash[i]);
  printf("\n");

  printf("  %-12s  %s\n", "Tracker", t->announce);
  printf("%s\n", rule);
}

void torrent_free(torrent_t *t) {
  free(t->announce);
  free(t->name);
  free(t->piece_hashes);
  free(t);
}

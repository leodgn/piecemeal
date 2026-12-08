#include "bencode.h"
#include "torrent.h"
#include "xmalloc.h"

#include <openssl/sha.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

torrent_t *decode_file(FILE *f) {
  fseek(f, 0, SEEK_END);
  size_t f_size = ftell(f);
  rewind(f);
  unsigned char *buff = xmalloc(f_size);

  if (fread(buff, 1, f_size, f) != f_size) {
    free(buff);
    return NULL;
  }

  unsigned char *tmp = buff;
  bencode_entry_t *bencode_file = decode_one_entry(&tmp);
  torrent_t *torrent = fill_torrent(bencode_file);

  free_bencode_tree(bencode_file);
  free(buff);

  return torrent;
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

void show_file_info(torrent_t *t) {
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

int main(int argc, char **argv) {
  FILE *fptr;

  if (argc != 2) {
    fprintf(stderr, "usage: %s <file.torrent>\n", argv[0]);
    return EXIT_FAILURE;
  }

  const char *path = argv[1];
  fptr = fopen(path, "r");

  if (fptr == NULL) {
    fclose(fptr);
    fprintf(stderr, "%s could not be oppened\n", path);
    return EXIT_FAILURE;
  }

  fprintf(stdout, "decoding file %s\n", path);

  torrent_t *torrent = decode_file(fptr);

  if (torrent == NULL) {
    fclose(fptr);
    fprintf(stderr, "could not start torrent\n");
    exit(EXIT_FAILURE);
  }

  show_file_info(torrent);

  torrent_free(torrent);
  fclose(fptr);
  return EXIT_SUCCESS;
}

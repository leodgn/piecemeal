#include "bencode.h"
#include "torrent.h"
#include "tracker.h"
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
  torrent_t *torrent = torrent_fill(bencode_file);

  free_bencode_tree(bencode_file);
  free(buff);

  return torrent;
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

  torrent_show_info(torrent);

  peer_t *peers = NULL;
  size_t peer_count = 0;
  if (tracker_announce(torrent, &peers, &peer_count) != 0) {
    fprintf(stderr, "tracker announce failed\n");
    torrent_free(torrent);
    fclose(fptr);
    return EXIT_FAILURE;
  }

  tracker_show_peers(peers, peer_count);

  free(peers);
  torrent_free(torrent);
  fclose(fptr);
  return EXIT_SUCCESS;

  torrent_free(torrent);
  fclose(fptr);
  return EXIT_SUCCESS;
}

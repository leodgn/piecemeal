#include "bencode.h"
#include "peer.h"
#include "torrent.h"
#include "tracker.h"
#include "xmalloc.h"

#include <openssl/sha.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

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
  int ret = EXIT_FAILURE;
  FILE *fptr = NULL;
  torrent_t *torrent = NULL;
  peer_t *peers = NULL;
  size_t peers_count = 0;
  peer_conn_t conn = {.fd = -1};

  if (argc != 2) {
    fprintf(stderr, "usage: %s <file.torrent>\n", argv[0]);
    return EXIT_FAILURE;
  }

  const char *path = argv[1];
  fptr = fopen(path, "r");
  if (fptr == NULL) {
    fprintf(stderr, "%s could not be oppened\n", path);
    goto cleanup;
  }

  fprintf(stdout, "decoding file %s\n", path);

  torrent = decode_file(fptr);
  if (torrent == NULL) {
    fprintf(stderr, "could not start torrent\n");
    goto cleanup;
  }

  torrent_show_info(torrent);

  peers = NULL;
  peers_count = 0;
  if (tracker_announce(torrent, &peers, &peers_count) != 0) {
    fprintf(stderr, "tracker announce failed\n");
    goto cleanup;
  }

  // tracker_show_peers(peers, peer_count);

  if (peer_connect_first(torrent, peers, peers_count, &conn) == -1) {
    fprintf(stderr, "handshake failed\n");
    goto cleanup;
  }
  printf("peer handshaked\n");

  ret = EXIT_SUCCESS;
cleanup:
  if (conn.fd != -1)
    close(conn.fd);
  free(peers);
  if (fptr != NULL)
    fclose(fptr);
  if (torrent != NULL)
    torrent_free(torrent);
  return ret;
}

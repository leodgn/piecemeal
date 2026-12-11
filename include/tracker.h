#ifndef TRACKER_H
#define TRACKER_H

#include "peer.h"
#include "torrent.h"
#include <stddef.h>
#include <stdint.h>
#include <time.h>

#define IS_SAFE(b)                                                             \
  (((b) >= 'a' && (b) <= 'z') || ((b) >= 'A' && (b) <= 'Z') ||                 \
   ((b) >= '0' && (b) <= '9') || (b) == '-' || (b) == '.' || (b) == '_' ||     \
   (b) == '~')

#define N_BYTE_PER_PEER 6 /* compact peer: 4 bytes IPv4 + 2 bytes port */
#define PEER_IP_LEN 4     /* bytes of the IPv4 address in a compact peer */

int tracker_announce(const torrent_t *t, peer_t **peers, size_t *count);

void tracker_show_peers(peer_t *peers, size_t n);

#endif // !TRACKER_H

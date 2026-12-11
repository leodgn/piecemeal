#include "peer.h"
#include "tcp_utils.h"
#include "wire.h"
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

int connect_peer(const peer_t *peer) {
  char port_str[6];
  snprintf(port_str, sizeof port_str, "%u", peer->port);
  char ip[INET_ADDRSTRLEN];
  inet_ntop(AF_INET, &peer->addr, ip, sizeof ip);
  return tcp_connect(ip, port_str, 1);
}

int peer_connect_first(const torrent_t *t, const peer_t *peers, size_t count,
                       peer_conn_t *conn) {
  if (count == 0) {
    fprintf(stderr, "no peer to connect : peers count = %llu\n",
            (unsigned long long)count);
    return -1;
  }

  unsigned char handshake[HANDSHAKE_LEN];
  int received;
  int s;
  const peer_t *peer = NULL;

  for (size_t i = 0; i < count; i++) {
    peer = peers + i;
    s = connect_peer(&peers[i]);
    if (s == -1) {
      continue;
    }
    build_handshake(t, PEER_ID, handshake);
    if (send_all(s, handshake, sizeof handshake) != 0) {
      close(s);
      continue;
    }

    received = recv_exact(s, handshake, sizeof handshake);
    if (received < 0) {
      close(s);
      continue;
    }
    char ip[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &(peer->addr), ip, sizeof ip);

    if (!check_handshake(handshake, ip, t->info_hash)) {
      close(s);
      continue;
    }
    goto peer_found;
  }

  fprintf(stderr, "no peer available\n");
  return -1;

peer_found:
  conn->fd = s;
  conn->peer = peer;
  return 0;
}

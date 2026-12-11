#ifndef PEER_H
#define PEER_H

#include "torrent.h"
#include <netinet/in.h>
#include <stddef.h>
#include <stdint.h>

#define PEER_ID "-PM0001-000000000001" /* 20 bytes identifying this client */

typedef struct peer {
  struct in_addr addr;
  uint16_t port;
} peer_t;

/* Message IDs (BEP 3). */
enum msg_id {
  MSG_CHOKE = 0,
  MSG_UNCHOKE = 1,
  MSG_INTERESTED = 2,
  MSG_NOT_INTERESTED = 3,
  MSG_HAVE = 4,
  MSG_BITFIELD = 5,
  MSG_REQUEST = 6,
  MSG_PIECE = 7,
  MSG_CANCEL = 8,
};

/* One open connection to a peer. */
typedef struct peer_conn {
  int fd;             /* connected socket, -1 if closed */
  const peer_t *peer; /* which peer (points into the tracker's array) */
} peer_conn_t;

/* One message read from a peer. */
typedef struct peer_msg {
  int keep_alive;         /* 1 if it was a keep-alive (no id, no payload) */
  uint8_t id;             /* enum msg_id */
  unsigned char *payload; /* heap-allocated, NULL if none */
  size_t payload_len;
} peer_msg_t;

/* Connects to the first peer that completes a handshake for `t`.
 * Returns 0 and fills `conn`, or -1 if no peer answered. */
int peer_connect_first(const torrent_t *t, const peer_t *peers, size_t count,
                       peer_conn_t *conn);

/* Reads exactly one message. Returns 0, or -1 on error or disconnect.
 * The caller frees msg->payload. */
int peer_read_message(peer_conn_t *conn, peer_msg_t *msg);

/* Closes the connection (safe to call on an already-closed one). */
void peer_close(peer_conn_t *conn);

#endif // !PEER_H

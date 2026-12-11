#include "tcp_utils.h"
#include <bits/types/struct_timeval.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>

int tcp_connect(const char *host, const char *port, time_t t) {
  struct addrinfo hints, *res;
  int status;
  int s;

  memset(&hints, 0, sizeof hints);
  hints.ai_family = AF_INET;
  hints.ai_socktype = SOCK_STREAM;

  if ((status = getaddrinfo(host, port, &hints, &res)) != 0) {
    fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(status));
    return -1;
  }

  if ((s = socket(res->ai_family, res->ai_socktype, res->ai_protocol)) == -1) {
    perror("socket");
    freeaddrinfo(res);
    return -1;
  }

  struct timeval tv = {.tv_sec = t, .tv_usec = 0};
  if (setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof tv) == -1) {
    perror("setsockopt");
    close(s);
    freeaddrinfo(res);
    return -1;
  }

  if (setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv) == -1) {
    perror("setsockopt");
    close(s);
    freeaddrinfo(res);
    return -1;
  }

  if (connect(s, res->ai_addr, res->ai_addrlen) == -1) {
    if (errno == EINPROGRESS)
      fprintf(stderr, "connect: timed out after %ld s\n", (long)t);
    else
      perror("connect");
    close(s);
    freeaddrinfo(res);
    return -1;
  }

  freeaddrinfo(res);
  return s;
}

ssize_t recv_exact(int s, unsigned char *buf, size_t target) {
  size_t received = 0;
  while (received < target) {
    ssize_t n = recv(s, buf + received, target - received, 0);
    if (n < 0) {
      perror("recv");
      return -1;
    }
    if (n == 0)
      break;
    received += n;
  }

  if (received != target) {
    fprintf(stderr, "recv: peer sent only %zu bytes (wanted %zu)\n", received,
            target);
    return -1;
  }

  return (ssize_t)received;
}

ssize_t recv_all(int s, unsigned char *buf, size_t cap) {
  size_t received = 0;
  while (1) {
    if (received == cap) {
      fprintf(stderr, "recv: response larger than %zu bytes\n", cap);
      return -1;
    }
    ssize_t n = recv(s, buf + received, cap - received, 0);
    if (n < 0) {
      perror("recv");
      return -1;
    }
    if (n == 0)
      break;
    received += n;
  }
  return (ssize_t)received;
}

int send_all(int s, const void *data, size_t len) {
  size_t sent = 0;
  while (sent < len) {
    ssize_t n = send(s, data + sent, len - sent, 0);
    if (n < 0) {
      perror("send");
      return -1;
    }
    sent += n;
  }
  return 0;
}

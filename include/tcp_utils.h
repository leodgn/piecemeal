#ifndef TCP_UTILS_H
#define TCP_UTILS_H

#include <arpa/inet.h>
#include <netdb.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

int tcp_connect(const char *host, const char *port, time_t t);

int send_all(int s, const void *data, size_t len);

ssize_t recv_all(int s, unsigned char *buf, size_t cap);

ssize_t recv_exact(int s, unsigned char *buf, size_t target);

#endif // !TCP_UTILS_H

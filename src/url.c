#include "url.h"

#include <string.h>

/* Copies the `len` bytes at `src` into `dst` (of size `dst_size`), adding '\0'.
 * Returns -1 if they don't fit. */
static int copy_part(char *dst, size_t dst_size, const char *src, size_t len) {
  if (len >= dst_size)
    return -1;
  memcpy(dst, src, len);
  dst[len] = '\0';
  return 0;
}

int url_parse(const char *s, url_t *out) {
  const char *scheme = "http://";
  size_t scheme_len = strlen(scheme);

  /* 1. scheme */
  if (strncmp(s, scheme, scheme_len) != 0)
    return -1;
  const char *host = s + scheme_len;

  /* 2. path: from the first '/' after the host, or "/" if there is none */
  const char *slash = strchr(host, '/');
  if (slash == NULL)
    slash = host + strlen(host);

  /* 3. port: a ':' between the host and the path */
  const char *colon = memchr(host, ':', (size_t)(slash - host));
  const char *host_end = (colon != NULL) ? colon : slash;

  if (host_end == host) /* empty host */
    return -1;
  if (copy_part(out->host, sizeof out->host, host, (size_t)(host_end - host)) !=
      0)
    return -1;

  if (colon != NULL) {
    if (slash == colon + 1) /* "host:" with no digits */
      return -1;
    if (copy_part(out->port, sizeof out->port, colon + 1,
                  (size_t)(slash - (colon + 1))) != 0)
      return -1;
  } else {
    if (copy_part(out->port, sizeof out->port, "80", 2) != 0)
      return -1;
  }

  if (*slash == '\0') {
    if (copy_part(out->path, sizeof out->path, "/", 1) != 0)
      return -1;
  } else {
    if (copy_part(out->path, sizeof out->path, slash, strlen(slash)) != 0)
      return -1;
  }

  return 0;
}

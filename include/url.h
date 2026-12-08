#ifndef URL_H
#define URL_H

/* The three parts of an "http://host[:port][/path]" URL. */
typedef struct url {
  char host[256];  /* "bttracker.debian.org" */
  char port[16];   /* "6969", or "80" if the URL has no port */
  char path[1024]; /* "/announce", or "/" if the URL has no path */
} url_t;

/* Splits `s` into out->host, out->port and out->path.
 * Returns 0 on success, -1 if the URL is not http:// or a part is too long. */
int url_parse(const char *s, url_t *out);

#endif // !URL_H

#include "bencode.h"
#include "bencode_list.h"
#include "xmalloc.h"
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct bencode_entry bencode_file;

struct bencode_entry *decode_one_entry(unsigned char **f) {
  struct bencode_entry *e = xmalloc(sizeof *e);

  switch (**f) {
  case 'd':
    break;
  case 'l': {
    entry_node_t *head = xmalloc(sizeof *head);
    bencode_list_init(head);
    *f += 1;
    while (**f != 'e') {
      struct bencode_entry *entry = decode_one_entry(f);
      bencode_list_push_back(entry, head);
    }

    e->type = B_LIST;
    e->as.list.head = head;
    *f += 1;

    return e;
    break;
  }
  case 'i': {
    char *e_pos;
    long value = strtol((const char *)*f + 1, &e_pos, 10);

    e->type = B_INT;
    e->as.integer.value = value;
    *f = (unsigned char *)e_pos + 1;

    return e;
    break;
  }
  default: {
    char *colon;
    long size = strtol((const char *)*f, &colon, 10);

    e->type = B_STR;
    e->as.string.str = colon + 1;
    e->as.string.size = (size_t)size;
    *f = (unsigned char *)colon + size + 1;

    return e;
    break;
  }
  }
  return NULL;
}

int decode_file(FILE *f) {
  fseek(f, 0, SEEK_END);
  size_t f_size = ftell(f);
  rewind(f);
  unsigned char *buff = xmalloc(f_size);

  if (fread(buff, 1, f_size, f) != f_size)
    return EXIT_FAILURE;

  unsigned char *tmp = buff;
  decode_one_entry(&tmp);

  free(buff);
  return EXIT_SUCCESS;
}

void show_file_info() {}

int main(int argc, char **argv) {
  FILE *fptr;

  if (argc != 2) {
    fprintf(stderr, "usage: %s <file.torrent>\n", argv[0]);
    return EXIT_FAILURE;
  }

  const char *path = argv[1];

  fptr = fopen(path, "r");

  if (fptr == NULL)
    printf("%s could not be oppened", path);

  if (decode_file(fptr) == EXIT_FAILURE)
    printf("the torrent could not be start");

  show_file_info();

  fclose(fptr);
  return EXIT_SUCCESS;
}

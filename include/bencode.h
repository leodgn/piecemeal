#include "bencode_list.h"
#include <stddef.h>
#ifndef BENCODE_H
#define BENCODE_H

enum B_TYPE { B_INT, B_LIST, B_DICT, B_STR };

typedef struct bencode_entry {
  enum B_TYPE type;
  union {
    struct {
      char *str;
      size_t size;
    } string;
    struct {
      long value;
    } integer;
    struct {
      entry_node_t *head;
    } list;
    struct {
      entry_node_t *head_names;
      entry_node_t *head_values;
    } dict;

  } as;
} bencode_entry_t;

#endif // !DEBUG

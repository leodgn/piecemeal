#include "bencode_list.h"
#include <stddef.h>
#ifndef BENCODE_H
#define BENCODE_H

#define BENCODE_TERMINATOR 'e'

enum B_TYPE { B_INT, B_LIST, B_DICT, B_STR };

typedef struct bencode_entry {
  enum B_TYPE type;
  const unsigned char *raw;
  size_t raw_len;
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
      size_t size;
    } list;
    struct {
      entry_node_t *head_names;
      entry_node_t *head_values;
      size_t size;
    } dict;

  } as;
} bencode_entry_t;

bencode_entry_t *decode_entry_inner(unsigned char **file);

bencode_entry_t *decode_one_entry(unsigned char **file);

bencode_entry_t *dict_get(bencode_entry_t *dict, const char *key);

void free_bencode_tree(bencode_entry_t *tree);

#endif // !DEBUG

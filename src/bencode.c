#include "bencode.h"
#include "bencode_list.h"
#include "xmalloc.h"
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

bencode_entry_t *decode_one_entry(unsigned char **f) {
  const unsigned char *start = *f;
  struct bencode_entry *e = decode_entry_inner(f);
  if (e != NULL) {
    e->raw = start;
    e->raw_len = (size_t)(*f - start);
  }
  return e;
}

bencode_entry_t *decode_entry_inner(unsigned char **f) {
  bencode_entry_t *e = xmalloc(sizeof *e);

  switch (**f) {
  case 'd': {
    entry_node_t *head_names = xmalloc(sizeof *head_names);
    entry_node_t *head_values = xmalloc(sizeof *head_values);
    bencode_list_init(head_names);
    bencode_list_init(head_values);
    size_t size = 0;

    *f += 1;
    while (**f != BENCODE_TERMINATOR) {
      struct bencode_entry *name = decode_one_entry(f);

      struct bencode_entry *value = decode_one_entry(f);

      if (value == NULL || name == NULL) {
        fprintf(stderr, "dictionnary not valid : one of the entry is NULL\n");
        exit(EXIT_FAILURE);
      }
      if (name->type != B_STR) {
        fprintf(stderr,
                "dictionnary not valid : one of the key is not a string\n");
        exit(EXIT_FAILURE);
      }
      bencode_list_push_back(name, head_names);
      bencode_list_push_back(value, head_values);
      size++;
    }
    e->type = B_DICT;
    e->as.dict.head_names = head_names;
    e->as.dict.head_values = head_values;
    e->as.dict.size = size;
    *f += 1;

    return e;
    break;
  }
  case 'l': {
    entry_node_t *head = xmalloc(sizeof *head);
    bencode_list_init(head);
    size_t size = 0;

    *f += 1;
    while (**f != BENCODE_TERMINATOR) {
      bencode_entry_t *entry = decode_one_entry(f);
      bencode_list_push_back(entry, head);
      size++;
    }

    e->type = B_LIST;
    e->as.list.head = head;
    e->as.list.size = size;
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

bencode_entry_t *dict_get(bencode_entry_t *dict, const char *key) {
  int index = 0;
  int found = 0;

  if (dict->type != B_DICT) {
    fprintf(stderr, "the dict is not valid");
    exit(EXIT_FAILURE);
  }

  for (size_t i = 0; i < dict->as.dict.size; i++) {
    bencode_entry_t *name = bencode_list_get(i, dict->as.dict.head_names);
    size_t name_size = name->as.string.size;
    if (name == NULL || name->type != B_STR) {
      fprintf(stderr, "the disct is not valid");
      exit(EXIT_FAILURE);
    }
    if (name_size == strlen(key) &&
        memcmp(name->as.string.str, key, name_size) == 0) {
      index = i;
      found = 1;
      break;
    }
  }

  if (found != 1) {
    fprintf(stderr, "the key : %s dosent exist in the dict", key);
    exit(EXIT_FAILURE);
  }

  return bencode_list_get(index, dict->as.dict.head_values);
}

void free_bencode_tree(bencode_entry_t *tree) {
  switch (tree->type) {
  case B_LIST:
    bencode_list_free(tree->as.list.head);
    break;
  case B_DICT:
    bencode_list_free(tree->as.dict.head_names);
    bencode_list_free(tree->as.dict.head_values);
    break;
  case B_INT:
  case B_STR:
    break;
  }
  free(tree);
}

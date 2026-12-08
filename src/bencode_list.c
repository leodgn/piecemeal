#include "bencode_list.h"
#include "bencode.h"
#include "xmalloc.h"
#include <stdlib.h>

void bencode_list_init(entry_node_t *head) {
  head->next = head;
  head->prev = head;
}

void bencode_list_push_back(bencode_entry_t *entry, entry_node_t *head) {
  entry_node_t *e = xmalloc(sizeof *e);

  head->prev->next = e;
  e->next = head;
  e->prev = head->prev;
  head->prev = e;

  e->entry = entry;
}

bencode_entry_t *bencode_list_get(int index, entry_node_t *head) {
  entry_node_t *e = head->next;
  bencode_entry_t *b;
  for (int i = 0; i < index; i++) {
    e = e->next;
  }
  b = e->entry;
  return b;
}

void bencode_list_free(entry_node_t *head) {
  entry_node_t *n = head->next;
  while (n != head) {
    entry_node_t *next = n->next;
    free_bencode_tree(n->entry);
    free(n);
    n = next;
  }
  free(head);
}

#include "bencode_list.h"
#include "bencode.h"
#include "xmalloc.h"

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

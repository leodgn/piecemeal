#ifndef LIST_H
#define LIST_H

struct bencode_entry;

typedef struct entry_node {
  struct bencode_entry *entry;
  struct entry_node *prev;
  struct entry_node *next;
} entry_node_t;

void bencode_list_init(entry_node_t *head);

void bencode_list_push_back(struct bencode_entry *entry, entry_node_t *head);

struct bencode_entry *bencode_list_get(int index, entry_node_t *head);

void bencode_list_free(entry_node_t *head);

#endif // !LIST_H

# Journal of decisions

## Step 1 : `.torrent` parsing

The goal of this step is to parse correctly a `.torrent` file. The specs can be
found [on this page](https://www.bittorrent.org/beps/bep_0003.html).

Example :
> The string "d4name:4teste" is a dictionnary `{'name':'test'}`

The first step is to extract the basic file information of the .torrent such as
filename, pieces, tracker, etc.

Decisions:

- Only handle the `lenght` key for now (key for single files torrents)
- Define a struct that wraps the file informations
- Defined a recursive tree struct to define a bencode_entry, where integer and strings
  are leaves and list and dictionnary are nodes.
- Decided to implement a circular linked list using a sentinel.

Example

```text
Input: li4ei5e4:testi1ee   (17 bytes, stays in the file buffer)

root  (bencode_entry, heap)
┌──────────────────┐
│ type: B_LIST     │
│ as.list.head ────┼──► sentinel  (entry_node, heap)
└──────────────────┘      next ──► node 1
                          prev ──► node 4
                          entry:   unused

sentinel ⇄ node 1 ⇄ node 2 ⇄ node 3 ⇄ node 4 ⇄ sentinel     (circular, doubly linked)
             │        │        │        │
             │ entry  │ entry  │ entry  │ entry
             ▼        ▼        ▼        ▼
          ┌───────┐┌───────┐┌─────────────┐┌───────┐
          │ B_INT ││ B_INT ││ B_STR       ││ B_INT │   (bencode_entry, heap)
          │ 4     ││ 5     ││ str ──► buf+9 ("test", not copied)
          │       ││       ││ size: 4     ││ 1     │
          └───────┘└───────┘└─────────────┘└───────┘

Allocations: 1 root + 1 sentinel + 4 nodes + 4 entries = 10 mallocs (+ the file buffer).
Strings point into the buffer → the buffer must outlive the tree.
```

## Step 2 : announce and list peers

The goal of this step send a GET request to the tracker following the BEP3 protocol and
to parse his answer to list peers.

Decisions:

- Used compact mode instead of bencoded list (to learn).
- Reuse the bencode interface made on the previous step.
- Define a url parser (AI made (uninteresting)).
- Define a peer struct that will be usefull for the 68 bit handshake.

# Task 1 — DSA: LRU Cache (Hash Map + Doubly Linked List)

## Problem Statement

Design and implement a **Least Recently Used (LRU) cache** with a fixed positive
capacity `capacity`.

Support two operations, both in **O(1)** average time:

- `get(key)` — return the value stored under `key` if it exists, otherwise
  `-1`. A successful `get` marks the key as most recently used.
- `put(key, value)` — insert or update the value for `key`. If the key already
  exists, update its value and mark it as most recently used. If inserting a
  *new* key would exceed `capacity`, evict the **least recently used** key
  first, then insert.

"Recently used" is determined by the order of `get`/`put` calls: the key touched
most recently by either operation is the most recent; a key never touched since
insertion ranks by insertion time.

### Example

```
LRUCache cache = new LRUCache(2);
cache.put(1, 1);      // cache: {1=1}
cache.put(2, 2);      // cache: {1=1, 2=2}
cache.get(1);         // returns 1; 1 becomes most recent → {2=2, 1=1}
cache.put(3, 3);      // capacity exceeded, evict LRU (2) → {1=1, 3=3}
cache.get(2);         // returns -1 (2 was evicted)
cache.put(4, 4);      // evict LRU (1) → {3=3, 4=4}
cache.get(1);         // returns -1
cache.get(3);         // returns 3
cache.get(4);         // returns 4
```

Constraints:

- `1 <= capacity <= 3000`
- `0 <= key, value <= 10^4`
- At most `2 * 10^5` calls to `get` and `put` combined
- Keys are integers in this implementation (strings/objects work the same way)

## Approach

Classic **hash map + doubly linked list** combination:

1. **Hash map** `node[key] -> DLR node` gives O(1) lookup of any node.
2. **Doubly linked list** maintains recency order. Convention used here:
   - Head side = **most recently used (MRU)**
   - Tail side = **least recently used (LRU)**
   A doubly linked list allows O(1) unlink and O(1) insertion at a known
   position (the map gives us the node, so no search is needed).
3. **Sentinel head/tail nodes** eliminate all NULL/edge-case branching:
   `head <-> ...nodes... <-> tail`. Insertion is always `insert_after(head, n)`;
   eviction is always `remove(tail.prev)`.
4. **`get(key)`**: look up node in the map. Miss → return `-1`. Hit → unlink the
   node, move it right after `head` (now MRU), return its value.
5. **`put(key, value)`**: if the key exists, update value and move the node to
   MRU position (same as `get`'s promote step). Otherwise create a new node,
   insert after `head`; if `size > capacity`, remove `tail.prev` (LRU) and
   delete it from the map.
6. **`_promote(node)`** is shared by `get` and `put` — one code path for the
   "mark as recently used" rule.

An `OrderedDict`-based one-liner exists in Python, but the explicit map + DLL
version is the standard interview answer and mirrors what you would implement
in C++/Java.

## Complexity

- **Time:** `O(1)` per `get`/`put` — hash lookup is O(1) average; unlink and
  head-insertion are O(1) pointer surgery.
- **Space:** `O(capacity)` — at most `capacity` nodes plus the map entries;
  two sentinel nodes are constant overhead.

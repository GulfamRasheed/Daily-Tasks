"""LRU cache: O(1) get/put via hash map + doubly linked list with sentinels."""

from __future__ import annotations


class _Node:
    __slots__ = ("key", "value", "prev", "next")

    def __init__(self, key: int = 0, value: int = 0) -> None:
        self.key = key
        self.value = value
        self.prev: "_Node | None" = None
        self.next: "_Node | None" = None


class LRUCache:
    """Fixed-capacity least-recently-used cache.

    Order convention: head side is most-recently-used, tail side is
    least-recently-used. Sentinel nodes remove edge-case handling.
    """

    def __init__(self, capacity: int) -> None:
        if capacity <= 0:
            raise ValueError("capacity must be positive")
        self._capacity = capacity
        self._map: dict[int, _Node] = {}
        self._head = _Node()  # sentinel: next = MRU
        self._tail = _Node()  # sentinel: prev = LRU
        self._head.next = self._tail
        self._tail.prev = self._head
        self._size = 0

    def get(self, key: int) -> int:
        node = self._map.get(key)
        if node is None:
            return -1
        self._promote(node)
        return node.value

    def put(self, key: int, value: int) -> None:
        node = self._map.get(key)
        if node is not None:
            node.value = value
            self._promote(node)
            return
        node = _Node(key, value)
        self._map[key] = node
        self._insert_after_head(node)
        self._size += 1
        if self._size > self._capacity:
            lru = self._tail.prev
            assert lru is not None and lru is not self._head
            self._unlink(lru)
            del self._map[lru.key]
            self._size -= 1

    def _promote(self, node: _Node) -> None:
        self._unlink(node)
        self._insert_after_head(node)

    def _insert_after_head(self, node: _Node) -> None:
        node.prev = self._head
        node.next = self._head.next
        assert self._head.next is not None
        self._head.next.prev = node
        self._head.next = node

    @staticmethod
    def _unlink(node: _Node) -> None:
        assert node.prev is not None and node.next is not None
        node.prev.next = node.next
        node.next.prev = node.prev
        node.prev = node.next = None

    def __len__(self) -> int:
        return self._size

    def keys_mru_first(self) -> list[int]:
        """Debug helper: keys ordered most-recently-used first."""
        keys: list[int] = []
        cur = self._head.next
        while cur is not None and cur is not self._tail:
            keys.append(cur.key)
            cur = cur.next
        return keys


def _run_tests() -> None:
    # Classic LeetCode-style sequence.
    c = LRUCache(2)
    c.put(1, 1)
    c.put(2, 2)
    assert c.get(1) == 1
    c.put(3, 3)                 # evicts 2
    assert c.get(2) == -1
    c.put(4, 4)                 # evicts 1
    assert c.get(1) == -1
    assert c.get(3) == 3
    assert c.get(4) == 4

    # Update existing key must not evict anything.
    c = LRUCache(2)
    c.put(1, 10)
    c.put(2, 20)
    c.put(1, 11)                # update + promote 1 → LRU is 2
    assert c.get(1) == 11
    c.put(3, 30)                # evicts 2, not 1
    assert c.get(2) == -1
    assert c.get(1) == 11
    assert c.get(3) == 30

    # Capacity 1.
    c = LRUCache(1)
    c.put(1, 1)
    c.put(2, 2)
    assert c.get(1) == -1
    assert c.get(2) == 2

    # get() promotes: touch the LRU so the other key gets evicted next.
    c = LRUCache(2)
    c.put(1, 1)
    c.put(2, 2)
    c.get(1)                    # now LRU is 2
    c.put(3, 3)
    assert c.get(2) == -1
    assert c.get(1) == 1

    # MRU-order invariant check.
    c = LRUCache(3)
    for k in (1, 2, 3):
        c.put(k, k)
    c.get(1)
    assert c.keys_mru_first() == [1, 3, 2]
    c.put(4, 4)                 # evict 2
    assert c.keys_mru_first() == [4, 1, 3]

    print("All tests passed.")


if __name__ == "__main__":
    _run_tests()

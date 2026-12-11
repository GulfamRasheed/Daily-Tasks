# Task 2 — OS: Custom Heap Allocator (`malloc`/`free`/`realloc`)

## Problem Statement

Implement a small **dynamic memory allocator** from scratch, the way a
libc `malloc` works underneath:

1. **`my_malloc(size)`** — allocate `size` bytes from a fixed static arena
   and return a pointer to a suitably aligned block, or `NULL` when the
   arena cannot satisfy the request.
2. **`my_free(ptr)`** — release a block previously returned by
   `my_malloc`/`my_realloc`; the space becomes reusable. Freeing `NULL` is
   a no-op (as required by C).
3. **`my_realloc(ptr, size)`** — resize a block, preserving the first
   `min(old_size, size)` bytes; grow in place when possible, otherwise
   allocate-copy-free.
4. **`my_calloc(n, size)`** — allocate and zero-fill, with overflow
   checking on `n * size`.

All four must keep the heap's bookkeeping **consistent**: adjacent free
blocks are always coalesced, every block header lies inside the arena, and
a self-check function validates the whole structure (used by the test
program after every phase).

### Constraints / interface

- Arena: `ARENA_SIZE` (1 MiB) static byte array, no `sbrk`/`VirtualAlloc`.
- Alignment: every payload must be a multiple of `ALIGNMENT` (16 bytes).
- Allocation policy: **first-fit** with block **splitting**; `my_free`
  **coalesces** with the previous and next block (so fragmentation is
  reclaimed immediately).
- The program is self-testing: `main()` runs deterministic scenarios
  (allocate/free/realloc/calloc, exhaustion, double-free detection,
  coalescing checks) and prints a heap summary.

### Example run (abridged)

```
phase 1: alloc 8 blocks of 64 bytes ... ok
phase 2: free every other block ...... ok
phase 3: realloc 64 -> 1000 -> 32 .... ok
phase 4: fill the arena .............. ok (253 x 4 KiB)
phase 5: free everything ............. ok
HEAP OK: 0 leaks, all invariants hold
```

## Approach

The arena is carved into a **doubly-linked list of variable-size blocks**
in address order. Every block starts with a header:

```c
struct block {
    size_t         size;   /* payload bytes (header excluded)  */
    int            free;   /* 1 = free, 0 = in use             */
    struct block  *prev;   /* previous block in address order  */
    struct block  *next;   /* next block in address order      */
};
```

Because headers are stored *inside* the arena, splitting a block just
creates a new header in the middle of it — no bookkeeping outside the
arena is needed.

1. **Initialisation:** one free block covering the whole arena minus its
   header.
2. **`my_malloc`:** walk the list (first-fit) for a free block with
   `size >= need`. If the leftover is large enough to hold a header plus
   the minimum payload, **split**: shrink the taken block and insert a new
   free block right after it. Mark the block in use and return the payload
   (address just past the header — naturally 16-byte aligned because both
   the arena and every header size are alignment multiples).
3. **`my_free`:** mark the block free, then **coalesce forward** while the
   next block is free (absorb its header+payload into this block) and
   **coalesce backward** if the previous block is free (extend it over
   this block). Coalescing after every free keeps the free list free of
   adjacent free blocks, which is what makes a later `my_malloc` able to
   reuse fragmented space.
4. **`my_realloc`:** `NULL` ptr → `my_malloc`; `size == 0` → `my_free` +
   `NULL`. If the current block already fits, optionally split the tail
   and return the same pointer (in-place shrink/grow). Otherwise
   `my_malloc` the new size, `memcpy` the old payload, `my_free` the old
   block.
5. **Safety:** pointers handed to `my_free`/`my_realloc` are validated
   (inside the arena, header-aligned, currently marked in use) so a
   double-free or foreign pointer aborts with a clear message instead of
   corrupting the list.

**Why it works:** all state lives in the block headers, and the two
invariants — *blocks tile the arena exactly* and *no two adjacent blocks
are free* — are re-established after every operation (split, free +
coalesce). The test's `heap_check()` verifies both by walking the list:
summing `sizeof(block) + size` must equal `ARENA_SIZE`, `prev`/`next` must
be mutual, and adjacent-free pairs are forbidden.

## Complexity

- `my_malloc`: `O(b)` worst case for the first-fit scan over `b` blocks
  (`O(b)` insertion), `O(1)` extra space; splitting is `O(1)`.
- `my_free`: `O(1)` — only the two neighbours are inspected during
  coalescing.
- `my_realloc`: `O(b + n)` when it must move (`n` = payload bytes
  copied), `O(b)` when it fits in place.
- Heap walk / validation: `O(b)`. In the test program the arena holds at
  most `ARENA_SIZE / (2·ALIGNMENT)` blocks, so every phase is effectively
  constant-bounded.

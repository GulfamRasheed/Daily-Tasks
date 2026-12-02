# Task 2 — OS: Contiguous Memory Allocation (First / Best / Worst Fit)

## Problem Statement

Simulate **contiguous (dynamic) memory allocation** for a heap of `mem_size`
units. Memory is modelled as a list of blocks; each block is either **free** or
**owned by one process**. Implement the two operations below and replay the
same operation trace under all three classic placement policies — **First
Fit**, **Best Fit** and **Worst Fit** — then report how each policy
fragmented the heap.

**Operations**

- `A <pid> <size>` — allocate `size` units for process `pid`.
  Pick the placement block according to the policy, then **split** the block if
  the leftover would be at least `SPLIT_MIN = 32` units; otherwise hand the
  whole block to the process (the excess becomes **internal fragmentation**).
  If no free block fits, the allocation **fails**.
- `F <pid>` — free the block owned by `pid` and **coalesce** it with any
  adjacent free blocks (right neighbour first, then left).

**Metrics**

- *internal fragmentation* — `block size - requested size` summed over all
  successful allocations (0 when the block was split),
- *external fragmentation* — `total free space - largest free block` at the
  end of the trace,
- *layout check* — asserts that the blocks still tile `[0, mem_size)` exactly
  with no two adjacent free blocks (the coalescing invariant).

### Input format (stdin)

```
mem_size n_ops
A pid size     # or: F pid
...
```

### Example (verified by compiling with MSVC `cl /W4 /O2`)

```
Input:
1000 9
A 1 400
A 2 200
A 3 350
F 1
A 4 40
A 5 200
F 2
A 6 300
A 7 700
```

```
=== First Fit (memory = 1000) ===
   1. A  P1    400 -> placed at [    0,   400)  (internal frag 0)
   2. A  P2    200 -> placed at [  400,   600)  (internal frag 0)
   3. A  P3    350 -> placed at [  600,   950)  (internal frag 0)
   4. F  P1        -> freed [    0,   400)
   5. A  P4     40 -> placed at [    0,    40)  (internal frag 0)
   6. A  P5    200 -> placed at [   40,   240)  (internal frag 0)
   7. F  P2        -> freed [  400,   600)
   8. A  P6    300 -> placed at [  240,   540)  (internal frag 0)
   9. A  P7    700 -> FAILED (largest free block is 60)
  Memory map:
    [    0,    40)  P4
    [   40,   240)  P5
    [  240,   540)  P6
    [  540,   600)  FREE
    [  600,   950)  P3
    [  950,  1000)  FREE
  allocations=6  frees=2  failures=1  internal_frag=0
  free space=110 in 2 block(s), largest free=60, external_frag=50
  layout check: OK

=== Best Fit (memory = 1000) ===
   1. A  P1    400 -> placed at [    0,   400)  (internal frag 0)
   2. A  P2    200 -> placed at [  400,   600)  (internal frag 0)
   3. A  P3    350 -> placed at [  600,   950)  (internal frag 0)
   4. F  P1        -> freed [    0,   400)
   5. A  P4     40 -> placed at [  950,  1000)  (internal frag 10)
   6. A  P5    200 -> placed at [    0,   200)  (internal frag 0)
   7. F  P2        -> freed [  400,   600)
   8. A  P6    300 -> placed at [  200,   500)  (internal frag 0)
   9. A  P7    700 -> FAILED (largest free block is 100)
  Memory map:
    [    0,   200)  P5
    [  200,   500)  P6
    [  500,   600)  FREE
    [  600,   950)  P3
    [  950,  1000)  P4
  allocations=6  frees=2  failures=1  internal_frag=10
  free space=100 in 1 block(s), largest free=100, external_frag=0
  layout check: OK

=== Worst Fit (memory = 1000) ===
   1. A  P1    400 -> placed at [    0,   400)  (internal frag 0)
   2. A  P2    200 -> placed at [  400,   600)  (internal frag 0)
   3. A  P3    350 -> placed at [  600,   950)  (internal frag 0)
   4. F  P1        -> freed [    0,   400)
   5. A  P4     40 -> placed at [    0,    40)  (internal frag 0)
   6. A  P5    200 -> placed at [   40,   240)  (internal frag 0)
   7. F  P2        -> freed [  400,   600)
   8. A  P6    300 -> placed at [  240,   540)  (internal frag 0)
   9. A  P7    700 -> FAILED (largest free block is 60)
  Memory map:
    [    0,    40)  P4
    [   40,   240)  P5
    [  240,   540)  P6
    [  540,   600)  FREE
    [  600,   950)  P3
    [  950,  1000)  FREE
  allocations=6  frees=2  failures=1  internal_frag=0
  free space=110 in 2 block(s), largest free=60, external_frag=50
  layout check: OK

=== Comparison ===
policy      allocs   fails  int_frag largest_free     ext_frag
First Fit        6       1         0           60           50
Best Fit         6       1        10          100            0
Worst Fit        6       1         0           60           50
```

Reading of the example: after `F P1`/`F P2` two large holes exist, so First
Fit parks `P4` in the front hole while Best Fit squeezes it into the 50-unit
tail block (which is too small to split → 10 units of internal fragmentation).
Best Fit ends with one coalesced 100-unit hole (no external fragmentation),
while First/Worst Fit leave two small holes totalling 110 units of which only
60 are usable in one block.

## Approach

1. **Representation.** A sorted array of `Block {start, size, free, pid}`
   that always tiles `[0, mem_size)`; initially a single free block.
2. **Placement scan.** One left-to-right pass over the blocks collecting free
   blocks large enough: First Fit takes the first one and stops; Best Fit
   keeps the *smallest* fitting block; Worst Fit keeps the *largest* (strict
   `<`/`>` comparisons, so ties resolve to the lower address — deterministic).
3. **Splitting.** If `block.size - request >= SPLIT_MIN`, the block is
   truncated to `request` and a new free tail block is inserted after it
   (`memmove` of the tail of the array). Otherwise the whole block is
   assigned, which is exactly where internal fragmentation comes from.
4. **Freeing.** Locate the block by `pid`, mark it free, then repeatedly merge
   it with the free block on its right and, afterwards, with the free block on
   its left. Merging both directions keeps the invariant *no two adjacent free
   blocks* — without it the allocator would leak holes the simulator could
   never reuse.
5. **Self-check.** `heap_ok()` re-validates the tiling and the no-adjacent-
   free invariant after every run; the process exits with code `2` if it ever
   fails (used as the assertion mechanism for the 60 randomized traces the
   solution was stress-tested with).

## Complexity

- Let `B` = current number of blocks (`B <= mem_size / 1`, practically
  bounded by allocations + splits).
- **Allocate:** `O(B)` scan + `O(B)` `memmove` for the split → `O(B)`.
- **Free:** `O(B)` search + `O(B)` `memmove` for the merges → `O(B)`.
- **Trace of `n` operations:** `O(n · B)` time, `O(B)` space (plus `O(1)`
  per process for the live-allocation table).
- No policy uses a free list / tree here; a real allocator would keep free
  blocks in a size-ordered structure to reach `O(log B)` searches.

## Build & run

```
gcc -std=c11 -O2 -Wall -Wextra -o memfit solution.c     # or: cl /nologo /W4 /O2 solution.c
memfit < input.txt
```

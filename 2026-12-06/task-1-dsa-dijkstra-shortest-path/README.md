# Task 1 — DSA: Single-Source Shortest Paths (Dijkstra's Algorithm)

## Problem Statement

You are given a weighted **directed** graph and a source node. Compute the
shortest distance from the source to every node, and be able to reconstruct
one shortest path to any node.

- `dijkstra(num_nodes, edges, src) -> (dist, prev)`
  - `edges` is a list of `(u, v, w)` directed edges with weight `w >= 0`.
  - `dist[v]` = length of the shortest `src -> v` path (`float('inf')` if
    `v` is unreachable).
  - `prev[v]` = the predecessor of `v` on that path (`-1` if none).
  - Must raise `ValueError` if any edge has a **negative** weight
    (Dijkstra's greedy invariant does not hold for negative edges).
- `reconstruct_path(prev, src, dst) -> list[int]`
  - The node sequence `src ... dst`, or `[]` when `dst` is unreachable.

### Example (verified by running `python solution.py`)

Road network (`u, v, minutes`):

```
(0,1,7) (0,2,9) (0,5,14) (1,2,10) (1,3,15)
(2,3,11) (2,5,2) (3,4,6) (4,5,9) (5,4,4)
```

```
source = A
node dist     path
A    0        A
B    7        A B
C    9        A C
D    20       A C D
E    15       A C F E
F    11       A C F

negative edge rejected: negative weight -3 on edge (0, 1): Dijkstra requires w >= 0
```

Sanity checks: `A→D` prefers `A-C-D` (9+11=20) over `A-B-D` (7+15=22);
`A→F` prefers `A-C-F` (9+2=11) over the direct edge (14);
`A→E` goes `A-C-F-E` (11+4=15) — the `prev` chain is `4→5→2→0`.

## Approach — lazy Dijkstra with a binary heap

1. **Non-negativity check.** Reject any `w < 0` up front: with negative
   edges a node can be improved after it is settled, which breaks the
   algorithm's correctness (and negative cycles could make distances
   undefined).
2. **Relaxation loop.** Keep `dist[]` (best known distance) and `prev[]`
   (which edge achieved it). Push `(distance, node)` tuples into a min-heap.
   Pop the smallest; if it is *stale* (its distance is greater than the
   already-settled `dist[node]`, or the node was already settled) skip it.
   Otherwise the popped distance is final — every other heap entry is ≥ it,
   and all remaining edge weights are ≥ 0, so no later relaxation can
   improve this node. Relax each outgoing edge `u → v`: if `d + w < dist[v]`,
   update `dist[v]`, set `prev[v] = u`, and push the improved pair.
3. **Path reconstruction.** Walk `prev` backwards from `dst` until `src` is
   reached (a `seen` set guards against pathological cycles); reverse the
   chain. Unreachable nodes keep `prev = -1`, so the walk fails and `[]` is
   returned. `reconstruct_path(prev, src, src)` returns `[src]`.

**Why it works:** when a node `u` is popped with the smallest distance, any
not-yet-processed alternative route to `u` must pass through an unsettled
node whose tentative distance is already ≥ `dist[u]`; with non-negative
weights that route can only get longer, so `dist[u]` is optimal. This is the
classic "greedy choice is safe" exchange argument.

**Note on complexity vs. correctness:** stale heap entries mean a node can be
pushed multiple times, but each push corresponds to a strict improvement of
`dist`, so correctness is unaffected — only performance.

## Complexity

- Let `V = num_nodes`, `E = len(edges)`.
- **Time:** `O((V + E) log V)` — each vertex is settled once, each edge is
  relaxed once, and each relaxation may cause one `O(log H)` heap push (the
  heap holds up to `O(E)` entries).
- **Space:** `O(V + E)` for the adjacency list, `dist`/`prev` arrays and the
  heap.

## Run

```
python solution.py
```

(Tests include an unreachable-node case and a negative-edge rejection case,
asserted in `main`.)

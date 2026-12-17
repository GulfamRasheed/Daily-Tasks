# Task 1 — DSA: Number of Islands

## Problem Statement

Given an `m x n` grid of characters `'1'` (land) and `'0'` (water), count the number of
islands. An island is surrounded by water and is formed by connecting adjacent lands
horizontally or vertically (4-directionally). You may assume all four edges of the grid
are surrounded by water.

### Example

```
Input:
[
  ["1","1","0","0","0"],
  ["1","1","0","0","0"],
  ["0","0","1","0","0"],
  ["0","0","0","1","1"]
]

Output: 3
```

Explanation: the first island is the top-left 2x2 block, the second is the single `'1'`
in the middle, and the third is the bottom-right L-shaped pair.

## Approach

Depth-first search (flood fill):

1. Iterate over every cell of the grid.
2. When a cell containing `'1'` is found, increment the island counter and start a DFS
   from that cell, marking every reachable land cell as visited by flipping it to `'0'`.
3. The DFS explores the 4 neighbours (up, down, left, right), recursing only on cells
   that are in bounds and contain `'1'`.
4. Because each cell is flipped the first time it is visited, every land cell belongs to
   exactly one flood fill, so islands are counted exactly once.

An iterative DFS with an explicit stack is used to avoid recursion-depth limits on
large grids.

## Complexity

- **Time:** `O(m * n)` — every cell is visited a constant number of times.
- **Space:** `O(min(m, n))` worst-case for the DFS stack (grid is mutated in place, so
  no separate visited matrix is needed).

# Task 1 — DSA: Course Schedule (Topological Sort / Kahn's Algorithm)

## Problem Statement

There are `numCourses` courses labelled `0 .. numCourses-1` and a list of
prerequisites where `prerequisites[i] = [a, b]` means **course `a` depends on
course `b`** — you must finish `b` before `a`.

1. **`can_finish(numCourses, prerequisites) -> bool`** — is it possible to
   finish every course (i.e. is the dependency graph acyclic)?
2. **`find_order(numCourses, prerequisites) -> list[int]`** — return *any*
   valid order in which all courses can be taken, or `[]` when impossible.

### Examples

| numCourses | prerequisites                  | can_finish | one valid order   |
|------------|-------------------------------|------------|-------------------|
| 2          | `[[1,0]]`                     | `True`     | `[0, 1]`          |
| 2          | `[[1,0],[0,1]]` (cycle)       | `False`    | `[]`              |
| 4          | `[[1,0],[2,0],[3,1],[3,2]]`    | `True`     | `[0, 1, 2, 3]`    |
| 1          | `[]`                          | `True`     | `[0]`             |
| 3          | `[[0,1],[1,2]]`               | `True`     | `[2, 1, 0]`       |

**Constraints:** `0 <= numCourses <= 2000`, `0 <= prerequisites.length <= 2000`,
every pair appears at most once (parallel duplicate edges may be present and
are handled naturally).

## Approach — Kahn's algorithm (BFS on in-degrees)

1. Build the graph as an adjacency list `src -> [dst]` (edge `b -> a` for the
   prerequisite `[a, b]`) and an **in-degree** counter for each course.
2. Push every course with in-degree `0` into a queue — these have no unmet
   prerequisites, so they can be scheduled immediately.
3. Repeatedly pop a course, append it to the answer, and *delete* its outgoing
   edges by decrementing the in-degree of each neighbour. A neighbour that
   reaches in-degree `0` becomes ready and is enqueued.
4. If the produced order contains all `numCourses` courses, the graph was a
   **DAG** and the order is a valid topological ordering. If fewer courses are
   produced, the untouched courses are exactly those trapped in (or reachable
   from) a cycle, so the answer is `[]`.

**Why it works:** every emitted course has all of its incoming edges already
accounted for, so all its prerequisites appear earlier in the order — that is
the topological-sort invariant. A directed graph has a topological ordering
**iff** it is acyclic; Kahn's algorithm gets stuck precisely when a cycle
remains, which is the standard cycle-detection argument.

`can_finish` is simply `len(find_order(...)) == numCourses`, so a single BFS
answers both questions.

**Alternative:** DFS with three-colour marking (white/grey/black) detects a
back edge in `O(V+E)` too and yields the order by post-order reversal; BFS was
chosen because it produces the order directly and needs no recursion (no stack
overflow at 2000 courses).

## Complexity

- **Time:** `O(V + E)` — each vertex is enqueued/dequeued at most once and each
  edge is relaxed exactly once, all operations being `O(1)`.
- **Space:** `O(V + E)` for the adjacency list, in-degree array and queue
  (`O(V)` extra beyond the input).

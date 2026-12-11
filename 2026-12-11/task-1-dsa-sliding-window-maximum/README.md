# Task 1 — DSA: Sliding Window Maximum (Monotonic Deque)

## Problem Statement

Given an integer array `nums` and a window size `k`, return a list containing
the **maximum of every contiguous window of size `k`**. There are
`n - k + 1` windows, so the answer has that length.

Formally: for each start index `i` in `0 .. n-k`, the window is
`nums[i .. i+k-1]`; output `max(nums[i .. i+k-1])` for every `i`.

### Examples

| nums                        | k | output             |
|-----------------------------|---|--------------------|
| `[1,3,-1,-3,5,3,6,7]`       | 3 | `[3,3,5,5,6,7]`    |
| `[1]`                       | 1 | `[1]`              |
| `[9,8,7,6]`                 | 2 | `[9,8,7]`          |
| `[4,2,12,3,1,5]`            | 4 | `[12,12,12]`      |
| `[-5,-1,-9,-3]`             | 2 | `[-1,-1,-3]`       |

**Constraints:** `1 <= k <= len(nums)` (the solution raises `ValueError`
otherwise), `1 <= len(nums) <= 10^5`, values fit in a 32-bit int and may be
negative or duplicated.

## Approach — monotonic (decreasing) deque of indices

A naive scan recomputes each window's max in `O(k)`, giving `O(n·k)`. The
trick is to keep **candidates for future maxima** in a deque whose values are
monotonic decreasing from front to back:

1. **Push `i`:** before appending the new index, pop indices from the *back*
   while `nums[back] <= nums[i]` — those smaller (or equal) values can never
   become a window maximum again: `i` is strictly newer *and* at least as
   large, so they are dominated for every future window.
2. **Expire:** if the front index is `<= i-k`, it has slid out of the current
   window — pop it from the *front*.
3. **Answer:** once `i >= k-1`, the front of the deque holds the index of the
   maximum of `nums[i-k+1 .. i]`, because the deque stores indices in
   decreasing value order and only removes out-of-window indices.

**Why it works (invariant):** at every step the deque contains exactly the
indices of the current window that are *not dominated* by a later window
element, in decreasing value order. Any index removed from the back was
dominated by `i` before `i` entered the window; any index removed from the
front has left the window. The front is therefore always the largest
surviving value, i.e. the window maximum. Equal values are dropped too —
the newer index survives longer, which is why duplicates are handled
correctly without ambiguity.

Each index enters and leaves the deque at most once, so no element is
re-examined after its eviction.

## Complexity

- **Time:** `O(n)` amortized — each of the `n` indices is pushed once and
  popped at most once; all deque operations are `O(1)`.
- **Space:** `O(k)` — the deque never holds more than `k` indices (plus
  `O(n)` for the output list).

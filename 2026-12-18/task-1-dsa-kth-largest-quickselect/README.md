# Task 1 — DSA: Kth Largest Element (Quickselect)

## Problem Statement

Given an integer array `nums` and an integer `k`, return the `k`th largest element in
the array. Note that it is the `k`th largest element in *sorted order*, not the
`k`th distinct element.

You must solve it in better than `O(n log n)` average time.

### Example

```
Input:  nums = [3, 2, 1, 5, 6, 4], k = 2
Output: 5

Input:  nums = [3, 2, 3, 1, 2, 4, 5, 5, 6], k = 4
Output: 4
```

Constraints:

- `1 <= k <= len(nums) <= 10^5`
- `-10^4 <= nums[i] <= 10^4`

## Approach

Use the **quickselect** algorithm (the selection cousin of quicksort):

1. The `k`th largest element of an array of length `n` is the element that would sit
   at index `n - k` in ascending sorted order. Transform the problem into finding the
   element at that pivot index.
2. Choose a pivot (the last element of the current window), partition the window into
   elements `< pivot` and elements `> pivot`, and place the pivot at its final sorted
   position `p`.
3. If `p == target index`, the pivot is the answer. If `target < p`, recurse/iterate on
   the left window; otherwise on the right window.
4. Discard the half that cannot contain the target, so on average only `n/2` work is
   done per pass.

To avoid `O(n)` worst-case recursion depth on adversarial input, the pivot is chosen
randomly (randomized quickselect), which makes the expected linear running time hold
regardless of input order. The implementation is iterative, using an explicit window
`[lo, hi]` instead of recursion.

Hoare-style partition (two pointers moving inward) is used so partitions stay balanced
on arrays with many duplicate values.

## Complexity

- **Time:** `O(n)` expected / average — each pass shrinks the window geometrically;
  randomized pivoting gives `O(n)` expected comparisons even with duplicates.
- **Space:** `O(1)` extra — the array is partitioned in place and the loop keeps only
  index variables.

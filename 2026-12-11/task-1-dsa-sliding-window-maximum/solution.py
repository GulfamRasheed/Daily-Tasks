"""Sliding window maximum with a monotonic (decreasing) deque of indices."""

from collections import deque
import random


def max_sliding_window(nums, k):
    """Return the maximum of every contiguous window of size k.

    The deque stores indices of the current window whose values are strictly
    decreasing from front to back; the front therefore always indexes the
    window maximum. Raises ValueError when k is outside 1..len(nums).
    """
    if k < 1 or k > len(nums):
        raise ValueError("k must satisfy 1 <= k <= len(nums), got %r" % (k,))

    dq = deque()  # indices; nums[dq[0]] >= nums[dq[1]] >= ... >= nums[dq[-1]]
    out = []

    for i, x in enumerate(nums):
        # Values <= x can never be a max of any future window: i is newer
        # and at least as large, so drop them from the back.
        while dq and nums[dq[-1]] <= x:
            dq.pop()
        dq.append(i)

        # Front has slid out of the window [i-k+1, i].
        if dq[0] <= i - k:
            dq.popleft()

        if i >= k - 1:
            out.append(nums[dq[0]])

    return out


def max_sliding_window_bruteforce(nums, k):
    """O(n*k) reference implementation used to validate the deque version."""
    if k < 1 or k > len(nums):
        raise ValueError("k must satisfy 1 <= k <= len(nums), got %r" % (k,))
    return [max(nums[i:i + k]) for i in range(len(nums) - k + 1)]


def main():
    examples = [
        ([1, 3, -1, -3, 5, 3, 6, 7], 3),
        ([1], 1),
        ([9, 8, 7, 6], 2),
        ([4, 2, 12, 3, 1, 5], 4),
        ([-5, -1, -9, -3], 2),
        ([2, 2, 2, 2], 2),
        ([7, 2, 4], 2),
    ]

    for nums, k in examples:
        got = max_sliding_window(nums, k)
        want = max_sliding_window_bruteforce(nums, k)
        assert got == want, (nums, k, got, want)
        print("nums=%s k=%d -> %s" % (nums, k, got))

    # Randomised cross-check against the brute force.
    rng = random.Random(20261211)
    for _ in range(500):
        n = rng.randint(1, 40)
        nums = [rng.randint(-20, 20) for _ in range(n)]
        k = rng.randint(1, n)
        got = max_sliding_window(nums, k)
        want = max_sliding_window_bruteforce(nums, k)
        assert got == want, (nums, k, got, want)

    # Single element per window when k == n.
    assert max_sliding_window([3, 1, 4, 1, 5], 5) == [5]

    # Invalid window sizes are rejected.
    for bad_k in (0, -1, 6):
        try:
            max_sliding_window([1, 2, 3], bad_k)
        except ValueError:
            pass
        else:
            raise AssertionError("k=%d should raise ValueError" % bad_k)

    print("500 random tests passed; edge cases OK.")


if __name__ == "__main__":
    main()

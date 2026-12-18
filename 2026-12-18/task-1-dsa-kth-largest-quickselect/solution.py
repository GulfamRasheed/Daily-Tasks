import random
from typing import List


class Solution:
    def findKthLargest(self, nums: List[int], k: int) -> int:
        """Return the kth largest element using iterative quickselect.

        The kth largest element in an array of length n sits at index n - k
        in ascending sorted order, so we select that index.
        """
        if not nums:
            raise ValueError("nums must be non-empty")
        if not 1 <= k <= len(nums):
            raise ValueError("k must satisfy 1 <= k <= len(nums)")

        target = len(nums) - k
        lo, hi = 0, len(nums) - 1

        while lo < hi:
            pivot_index = random.randint(lo, hi)
            nums[lo], nums[pivot_index] = nums[pivot_index], nums[lo]
            pivot = nums[lo]

            i, j = lo, hi
            while i < j:
                while i < j and nums[j] >= pivot:
                    j -= 1
                nums[i] = nums[j]
                while i < j and nums[i] <= pivot:
                    i += 1
                nums[j] = nums[i]
            nums[i] = pivot

            if i == target:
                return nums[i]
            if i < target:
                lo = i + 1
            else:
                hi = i - 1

        return nums[lo]


if __name__ == "__main__":
    s = Solution()

    print(s.findKthLargest([3, 2, 1, 5, 6, 4], 2))  # 5
    print(s.findKthLargest([3, 2, 3, 1, 2, 4, 5, 5, 6], 4))  # 4
    print(s.findKthLargest([1], 1))  # 1
    print(s.findKthLargest([7, 7, 7, 7], 3))  # 7 (duplicates)
    print(s.findKthLargest([-1, -2, -3, -4, -5], 2))  # -2
    print(s.findKthLargest([2, 1], 2))  # 1

    # Cross-check against sorting on random inputs.
    rng = random.Random(20261218)
    for _ in range(200):
        arr = [rng.randint(-50, 50) for _ in range(rng.randint(1, 40))]
        k = rng.randint(1, len(arr))
        expected = sorted(arr, reverse=True)[k - 1]
        got = s.findKthLargest(list(arr), k)
        assert got == expected, (arr, k, expected, got)
    print("randomized cross-check: OK")

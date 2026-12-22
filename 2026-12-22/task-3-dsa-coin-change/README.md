# Task 3 — DSA: Coin Change (Minimum Coins, DP)

## Problem Statement

You are given an array of coin denominations `coins` (each a positive integer, values
may repeat-free but unlimited supply of each) and an integer `amount`. Return the
**fewest** number of coins needed to make up `amount`. If `amount` cannot be made up by
any combination of the coins, return `-1`.

### Example

```
Input:  coins = [1, 2, 5], amount = 11
Output: 3            (5 + 5 + 1)

Input:  coins = [2], amount = 3
Output: -1

Input:  coins = [1], amount = 0
Output: 0
```

Constraints:

- `1 <= len(coins) <= 12`
- `1 <= coins[i] <= 2^31 - 1`
- `0 <= amount <= 10^4`

## Approach

**Bottom-up dynamic programming (unbounded knapsack / minimum coin change):**

1. Let `dp[a]` = minimum coins needed to make amount `a`. Initialize `dp[0] = 0`
   (zero coins make zero) and `dp[a] = INF` for `a > 0`.
2. For each amount `a` from `1..amount`, and for each coin `c <= a`, try using `c` as
   the *last* coin: `dp[a] = min(dp[a], dp[a - c] + 1)`. If `dp[a - c]` is reachable,
   placing one more `c` after it reaches `a`.
3. Answer is `dp[amount]`, or `-1` if it is still `INF`.

Order of loops (outer = amount, inner = coins) yields the classic `O(amount × n)`
table fill. Equivalently one can loop coins outer / amounts inner — both are correct
for minimization because every combination is considered; the chosen order reads
naturally as "for each target amount, try every coin as the final step."

The `INF` sentinel is `amount + 1` (more coins than using all-1s, if a 1-coin exists,
is impossible as an optimal value), so no overflow-prone large constant is needed.

Optimization noted in the code: skip coins larger than `a` with `break` when coins are
sorted ascending.

## Complexity

- **Time:** `O(len(coins) × amount)` — one table cell per (amount, coin) pair.
- **Space:** `O(amount)` — a single 1-D DP array of size `amount + 1`.

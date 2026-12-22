from typing import List


def coin_change(coins: List[int], amount: int) -> int:
    if amount == 0:
        return 0

    inf = amount + 1
    dp = [0] + [inf] * amount

    coins.sort()
    for a in range(1, amount + 1):
        for c in coins:
            if c > a:
                break
            if dp[a - c] + 1 < dp[a]:
                dp[a] = dp[a - c] + 1

    return dp[amount] if dp[amount] <= amount else -1


if __name__ == "__main__":
    tests = [
        ([1, 2, 5], 11, 3),
        ([2], 3, -1),
        ([1], 0, 0),
        ([1, 2, 5], 100, 20),
        ([186, 419, 83, 408], 6249, 20),
    ]
    for coins, amount, expected in tests:
        got = coin_change(coins, amount)
        status = "ok" if got == expected else f"FAIL (expected {expected})"
        print(f"coins={coins} amount={amount} -> {got} [{status}]")

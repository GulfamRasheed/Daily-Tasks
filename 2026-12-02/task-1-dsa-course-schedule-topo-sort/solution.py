"""Course Schedule (LeetCode 207 + 210): topological sort with Kahn's BFS.

There are `numCourses` courses labelled 0 .. numCourses-1 and a list of
prerequisites where `prerequisites[i] = [a, b]` means course `a` depends
on course `b` (b must be taken before a).

`find_order` returns a valid completion order (empty list if impossible),
`can_finish` reports whether every course can be completed.
"""

from collections import deque
from typing import List


def find_order(num_courses: int, prerequisites: List[List[int]]) -> List[int]:
    indeg = [0] * num_courses
    adj: List[List[int]] = [[] for _ in range(num_courses)]
    for dst, src in prerequisites:
        adj[src].append(dst)
        indeg[dst] += 1

    ready = deque(i for i in range(num_courses) if indeg[i] == 0)
    order: List[int] = []

    while ready:
        course = ready.popleft()
        order.append(course)
        for nxt in adj[course]:
            indeg[nxt] -= 1
            if indeg[nxt] == 0:
                ready.append(nxt)

    if len(order) != num_courses:
        return []  # a cycle exists: some course still has indegree > 0
    return order


def can_finish(num_courses: int, prerequisites: List[List[int]]) -> bool:
    return len(find_order(num_courses, prerequisites)) == num_courses


def _is_valid_order(order: List[int], prerequisites: List[List[int]]) -> bool:
    if sorted(order) != list(range(len(order))):
        return False
    pos = {c: i for i, c in enumerate(order)}
    return all(pos[src] < pos[dst] for dst, src in prerequisites)


if __name__ == "__main__":
    cases = [
        (2, [[1, 0]], True),
        (2, [[1, 0], [0, 1]], False),
        (4, [[1, 0], [2, 0], [3, 1], [3, 2]], True),
        (1, [], True),
        (6, [], True),
        (5, [[1, 4], [2, 4], [3, 1], [4, 0], [0, 3]], False),
        (3, [[0, 1], [1, 2]], True),
        (7, [[1, 0], [2, 1], [3, 2], [5, 4], [6, 5]], True),
    ]
    for num, prereqs, expected in cases:
        order = find_order(num, prereqs)
        got = can_finish(num, prereqs)
        if got:
            assert _is_valid_order(order, prereqs), (
                f"invalid order {order} for prerequisites {prereqs}"
            )
        else:
            assert order == [], f"expected no order but got {order}"
        status = "OK" if got == expected else "FAIL"
        print(
            f"{status}: can_finish({num}, {prereqs}) = {got} "
            f"(expected {expected}) order={order}"
        )
        assert got == expected, f"failed on {prereqs}"

    print("All tests passed.")

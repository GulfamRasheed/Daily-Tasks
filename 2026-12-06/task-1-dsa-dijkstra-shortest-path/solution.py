"""Single-source shortest paths: Dijkstra with a min-heap and path reconstruction."""

from collections import defaultdict
import heapq


def dijkstra(num_nodes, edges, src):
    """Return (dist, prev) arrays for shortest paths from src.

    edges: iterable of (u, v, w) directed edges with weight w >= 0.
    dist[v] is the shortest distance src -> v (float('inf') if unreachable).
    prev[v] is the predecessor of v on that shortest path (-1 if none).
    Raises ValueError if any edge has a negative weight.
    """
    for u, v, w in edges:
        if w < 0:
            raise ValueError(
                "negative weight %r on edge (%d, %d): Dijkstra requires w >= 0"
                % (w, u, v)
            )

    graph = defaultdict(list)
    for u, v, w in edges:
        graph[u].append((v, w))

    dist = [float("inf")] * num_nodes
    prev = [-1] * num_nodes
    dist[src] = 0

    heap = [(0, src)]
    settled = [False] * num_nodes

    while heap:
        d, u = heapq.heappop(heap)
        if settled[u]:
            continue
        settled[u] = True
        for v, w in graph[u]:
            nd = d + w
            if nd < dist[v]:
                dist[v] = nd
                prev[v] = u
                heapq.heappush(heap, (nd, v))

    return dist, prev


def reconstruct_path(prev, src, dst):
    """Walk prev[] from dst back to src; return [] when dst is unreachable."""
    path = []
    cur = dst
    seen = set()
    while cur != -1 and cur not in seen:
        path.append(cur)
        if cur == src:
            break
        seen.add(cur)
        cur = prev[cur]
    if not path or path[-1] != src:
        return []
    path.reverse()
    return path


def main():
    # Directed road network: (from, to, minutes).
    edges = [
        (0, 1, 7),
        (0, 2, 9),
        (0, 5, 14),
        (1, 2, 10),
        (1, 3, 15),
        (2, 3, 11),
        (2, 5, 2),
        (3, 4, 6),
        (4, 5, 9),
        (5, 4, 4),
    ]
    src = 0
    names = ["A", "B", "C", "D", "E", "F"]

    dist, prev = dijkstra(6, edges, src)

    print("source = %s" % names[src])
    print("%-4s %-8s %s" % ("node", "dist", "path"))
    for v in range(6):
        d = dist[v]
        d_str = "inf" if d == float("inf") else str(d)
        path = reconstruct_path(prev, src, v)
        path_str = " ".join(names[n] for n in path) if path else "-"
        print("%-4s %-8s %s" % (names[v], d_str, path_str))

    # Unreachable node test.
    dist2, prev2 = dijkstra(6, [(0, 1, 1), (2, 3, 1)], 0)
    assert dist2[3] == float("inf")
    assert reconstruct_path(prev2, 0, 3) == []
    assert reconstruct_path(prev2, 0, 0) == [0]

    # Negative edge must be rejected.
    try:
        dijkstra(2, [(0, 1, -3)], 0)
    except ValueError as exc:
        print("\nnegative edge rejected: %s" % exc)
    else:
        raise AssertionError("negative edge was not rejected")


if __name__ == "__main__":
    main()

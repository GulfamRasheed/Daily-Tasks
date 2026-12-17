from dataclasses import dataclass, field
from typing import List, Tuple


@dataclass
class Process:
    pid: str
    arrival: int
    burst: int
    remaining: int = field(init=False)
    completion: int = field(default=0)

    def __post_init__(self) -> None:
        self.remaining = self.burst


def schedule(processes: List[Process]) -> Tuple[List[Tuple[int, int, str]], dict]:
    processes = sorted(processes, key=lambda p: (p.arrival, p.pid))
    for p in processes:
        p.remaining = p.burst
        p.completion = 0

    gantt: List[Tuple[int, int, str]] = []
    stats: dict = {}
    total = sum(p.burst for p in processes)
    finished = 0
    t = 0
    idx = 0
    n = len(processes)

    while finished < n:
        while idx < n and processes[idx].arrival <= t:
            idx += 1
        ready = [p for p in processes[:idx] if p.remaining > 0]

        if not ready:
            t += 1
            continue

        current = min(ready, key=lambda p: (p.remaining, p.arrival, p.pid))
        current.remaining -= 1
        t += 1

        if gantt and gantt[-1][2] == current.pid and gantt[-1][1] == t - 1:
            gantt[-1] = (gantt[-1][0], t, current.pid)
        else:
            gantt.append((t - 1, t, current.pid))

        if current.remaining == 0:
            current.completion = t
            finished += 1
            turnaround = current.completion - current.arrival
            waiting = turnaround - current.burst
            stats[current.pid] = {
                "completion": current.completion,
                "turnaround": turnaround,
                "waiting": waiting,
            }

    return gantt, stats


def report(processes: List[Process]) -> None:
    gantt, stats = schedule(processes)

    print("Gantt chart:")
    for start, end, pid in gantt:
        print(f"  [{start:>3} -> {end:>3}] {pid}")

    print(f"\n{'PID':<6}{'Arrival':>8}{'Burst':>7}{'Completion':>12}"
          f"{'Turnaround':>12}{'Waiting':>9}")
    total_ta = total_wt = 0
    for p in sorted(processes, key=lambda x: x.pid):
        s = stats[p.pid]
        total_ta += s["turnaround"]
        total_wt += s["waiting"]
        print(f"{p.pid:<6}{p.arrival:>8}{p.burst:>7}{s['completion']:>12}"
              f"{s['turnaround']:>12}{s['waiting']:>9}")

    n = len(processes)
    print(f"\nAverage turnaround time: {total_ta / n:.2f}")
    print(f"Average waiting time   : {total_wt / n:.2f}")


if __name__ == "__main__":
    report([
        Process("P1", 0, 6),
        Process("P2", 1, 4),
        Process("P3", 2, 2),
        Process("P4", 3, 1),
    ])

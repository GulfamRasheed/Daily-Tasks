# Task 2 — OS/System Programming: SJF CPU Scheduling (with Preemption)

## Problem Statement

Implement **Shortest Job First (SJF)** CPU scheduling — in its preemptive form,
also called **Shortest Remaining Time First (SRTF)**.

Given `n` processes with arrival times and burst times, compute:

1. The order in which processes execute (as time-sliced Gantt chart entries).
2. For each process: completion time, turnaround time
   (`turnaround = completion - arrival`) and waiting time
   (`waiting = turnaround - burst`).
3. The average turnaround time and average waiting time.

### Example

Expected result:

```
Gantt:  P1[0-1] P2[1-2] P3[2-4] P4[4-5] P2[5-8] P1[8-13]

Completion  : P1=13, P2=8, P3=4, P4=5
Turnaround  : P1=13, P2=7,  P3=2, P4=2
Waiting     : P1=7,  P2=3,  P3=0, P4=1

Average waiting time    = 2.75
Average turnaround time = 6.00
```

## Approach

Preemptive SJF simulation, tick by tick:

1. Maintain the set of processes that have arrived at or before the current time but
   have not yet finished (`ready`).
2. At every time unit `t`, add newly arrived processes to `ready`.
3. If `ready` is non-empty, pick the process with the **smallest remaining burst**
   (ties broken by earlier arrival, then by name), run it for exactly one tick, and
   decrement its remaining time.
4. Record Gantt entries: consecutive ticks running the same process are merged into a
   single `(start, end, pid)` entry.
5. When a process's remaining time hits 0 at time `t+1`, record its completion time.
6. If nothing is ready, advance time (CPU idle).
7. Simulation ends when all processes complete; then derive turnaround/waiting times
   from the recorded completion times.

The algorithm is `O(T * n)` where `T` is total elapsed time — perfectly adequate for
teaching-scale inputs.

## Complexity

- **Time:** `O((sum of bursts + idle) * n)` for scanning the ready set each tick.
- **Space:** `O(n)` for process state plus `O(number of context switches)` for the
  Gantt chart.

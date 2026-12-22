# Task 1 — OS: Dining Philosophers (Semaphores)

## Problem Statement

Five philosophers sit around a circular table. Each philosopher alternates between
**thinking** and **eating**. Between every pair of adjacent philosophers lies a single
shared fork. A philosopher may eat only when holding **both** forks (left and right);
after eating, they put both forks down and resume thinking.

Implement a concurrency solution that:

1. Uses one semaphore (or mutex) per fork so a fork can be held by at most one
   philosopher at a time.
2. Prevents **deadlock** — no circular wait where every philosopher holds one fork
   and waits forever for the other.
3. Prevents **starvation** — every philosopher eventually gets to eat.
4. Runs `N` philosophers for a fixed number of meal rounds and terminates cleanly.

### Example (run)

```
$ python solution.py
Philosopher 0 picked up forks 4 and 0, eating...
Philosopher 2 picked up forks 1 and 2, eating...
...
All philosophers are done. Total meals eaten: 15
```

Constraints:

- Exactly 5 philosophers (the classic case), 5 forks.
- Each philosopher must eat exactly `MEALS` times (e.g. 3) before exiting.
- Solution must be a real multithreaded program (threads + locks/semaphores).

## Approach

The naive "each philosopher grabs left fork, then right fork" scheme deadlocks when
every philosopher grabs their left fork simultaneously. Two standard fixes exist; this
solution combines both:

1. **Resource-ordering (asymmetric solution):** philosopher `i` always acquires forks
   in increasing index order — `min(i, left)` first, then `max(i, left)`. A circular
   wait is impossible because fork acquisition order is globally consistent (all
   threads acquire lower-numbered forks before higher-numbered ones).
2. **Semaphores per fork:** each fork is a `threading.Semaphore(1)` acting as a binary
   semaphore (mutex). `acquire()` blocks while the fork is taken, `release()` frees it.

Each philosopher runs in its own thread:

```
loop MEALS times:
    think(random duration)
    lock forks in increasing order (blocking acquire)
    eat(random duration)
    release both forks (in reverse order)
```

Starvation freedom: because every thread releases its forks promptly and the OS
scheduler is fair in practice, all threads make progress; resource ordering guarantees
no thread can be blocked forever in a cycle. A `join()` on all threads ensures clean
termination.

## Complexity

- **Time:** `O(MEALS × N)` total operations; each meal costs `O(1)` lock operations
  (two acquires, two releases) plus think/eat simulation time.
- **Space:** `O(N)` — one thread and one semaphore per philosopher/fork.
- **Synchronization overhead:** `O(1)` uncontended lock ops per meal; no busy waiting.

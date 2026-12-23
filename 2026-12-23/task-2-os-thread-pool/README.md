# Task 2 — OS/System Programming: Fixed-Size Thread Pool (POSIX Threads)

## Problem Statement

Implement a **fixed-size thread pool** — a core OS/systems primitive used by
web servers, task schedulers, and runtimes to amortize thread-creation cost.

Requirements:

1. Create a pool of `NUM_WORKERS` worker threads **once**, up front.
2. Producers submit callable tasks (`void (*)(void *)` plus an argument) into a
   bounded/unbounded FIFO queue protected by a mutex.
3. Idle workers block on a condition variable until a task is available; when a
   task arrives, exactly one worker is woken, dequeues it, and executes it
   outside the queue lock (so slow tasks never block other submissions).
4. **Graceful shutdown:** after all producers finish, `pool_shutdown()` wakes
   every worker, lets each drain remaining queued tasks, then joins all
   threads. No task may be lost or run twice.
5. Deliver a complete, portable C program (Win32 `CRITICAL_SECTION` +
   `CONDITION_VARIABLE` + `CreateThread` on Windows, POSIX `pthread`s
   elsewhere) that submits tasks from multiple producer threads and
   **self-verifies**: every submitted task must run exactly once (checked via a
   per-task counter and an atomic total), and the program prints
   `RESULT: PASS` only if all invariants hold.

### Example behavior

```
=== thread pool demo: 4 workers, 4 producers x 10 tasks ===
[worker 2] ran task 17 (arg=17)
[worker 0] ran task 3  (arg=3)
...
=== summary ===
tasks submitted : 40
tasks executed  : 40
duplicate runs  : 0
lost tasks      : 0
RESULT: PASS
```

Constraints / notes:

- Worker count and task count are compile-time constants for simplicity
  (`NUM_WORKERS`, `NUM_PRODUCERS`, `TASKS_PER_PRODUCER`).
- Task arguments in the demo are heap-allocated integers that the task frees
  itself (shows ownership transfer to the pool).

## Approach

1. **Portable layer:** a thin abstraction (`mutex_t`, `cond_t`, `thread_t`)
   implemented twice — Win32 and pthreads — exactly like the readers-writers
   task from 2026-12-18, so the pool logic itself is written once.
2. **Shared state** guarded by one mutex `lock`:
   - `task_queue` — circular buffer (array + head/tail/count) of
     `{fn, arg}` entries, giving FIFO order.
   - `shutdown` — flag set by `pool_shutdown()`.
3. **Worker loop:**
   ```
   lock
   while (queue empty && !shutdown) wait(can_work, lock)
   if (queue empty && shutdown) break        // drain-then-exit protocol
   pop task
   unlock
   run task (fn(arg))                        // OUTSIDE the lock
   lock
   ```
   The predicate is a `while` loop to tolerate spurious wake-ups; the
   `queue empty && shutdown` check distinguishes "wake to run a task" from
   "wake to die" and guarantees queued tasks are drained before exit.
4. **Submit:** lock; (optionally grow/wait if full — demo queue is sized to
   hold all tasks); push `{fn, arg}`; `signal(can_work)` (one task → one
   worker); unlock.
5. **Shutdown:** lock; set `shutdown = 1`; `broadcast(can_work)` (every idle
   worker must re-check the predicate); unlock; `thread_join` each worker.
   Workers that are mid-task finish it first, then see empty queue + shutdown
   and exit — so no task is lost.
6. **Verification:** each task increments a global `executed` counter and its
   own `run_count` under the lock; at the end the program asserts
   `executed == submitted`, every `run_count == 1` (no duplicates), and prints
   `RESULT: PASS/FAIL` with exit code 0/1.

Why signal per submit and broadcast on shutdown: `signal` wakes one worker per
task (no thundering herd), while `broadcast` is required at shutdown because
*all* idle workers must wake to observe the flag — a single `signal` would
leave the rest blocked forever (the same broadcast-vs-signal pitfall as in the
readers-writers monitor).

## Complexity

- **Time:** `O(1)` per submit/dequeue (circular-buffer push/pop under one
  lock); task execution time is whatever the task itself costs.
- **Space:** `O(NUM_WORKERS + queue_capacity)` — worker stacks are owned by
  the OS; the queue is a fixed array of task descriptors.
- **Synchronization:** one mutex acquisition per submit and per dequeue;
  workers sleep (no busy-waiting) on the condition variable while idle.
- **Amortized benefit:** threads are created once — submitting `N` tasks costs
  `N` wake-ups instead of `N` thread creations (`O(N)` vs `O(N × create)`).

## Build & Run

```sh
# POSIX
gcc -std=c11 -Wall -Wextra -pthread solution.c -o solution && ./solution

# Windows (MSVC developer prompt)
cl /W4 solution.c && solution.exe
```

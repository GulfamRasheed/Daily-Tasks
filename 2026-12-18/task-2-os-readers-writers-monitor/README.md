# Task 2 — OS/System Programming: Readers-Writers with Monitor (POSIX Threads)

## Problem Statement

Implement the classic **readers-writers** synchronization problem for a shared
resource (a simulated shared database). Multiple threads are either *readers* or
*writers*:

- Any number of readers may read the resource **concurrently**.
- Writers need **exclusive** access: no reader and no other writer may be in the
  critical section at the same time.
- No thread should starve: with a steady stream of writers, readers must not wait
  forever, and with a steady stream of readers, writers must not wait forever
  (solution must avoid writer starvation, which the naive "readers-priority" version
  suffers from).

Deliver a complete, runnable C program using POSIX threads (`pthread`) that:

1. Spawns `N` reader threads and `M` writer threads with randomized durations.
2. Uses a **monitor-style** solution: a mutex protecting the shared state plus two
   condition variables (`can_read`, `can_write`) and counters
   (`readers`, `writers`, `waiting_writers`).
3. Enforces mutual exclusion for writers and concurrent access for readers.
4. Prints a consistent trace of enter/exit events so the invariants can be verified
   by inspection (no two writers overlap; no writer overlaps any reader).

### Scheduling policy

**Writers-preference with fairness for readers** (a "fair" / queueing variant):

- A writer enters only when `readers == 0 && writers == 0`.
- A reader enters when `writers == 0 && waiting_writers == 0`; otherwise it waits.
- When the last active reader leaves, it wakes a queued writer if one exists,
  otherwise it **broadcasts** `can_read` so *all* queued readers proceed together.
- When a writer leaves, it broadcasts `can_write` if writers are waiting, otherwise
  broadcasts `can_read`.
- This prevents both reader and writer starvation: waiting writers block new
  readers, and once the active readers drain, a writer proceeds; when no writer is
  queued, every waiting reader is released in one broadcast (a plain one-at-a-time
  `signal` here would strand the remaining readers and deadlock).

## Approach

1. **State:** `readers` (currently reading), `writers` (currently writing),
   `waiting_writers` (blocked writers), guarded by `pthread_mutex_t lock`.
2. **Condition variables:** readers wait on `can_read`, writers wait on
   `can_write`. Waiting releases the mutex and re-acquires it on wake-up
   (`pthread_cond_wait` / `SleepConditionVariableCS`), so the predicates are
   re-checked in a `while` loop to handle spurious wake-ups. The code is
   portable: Win32 (`CRITICAL_SECTION` + `CONDITION_VARIABLE` + `CreateThread`)
   on Windows, POSIX pthreads elsewhere.
3. **Reader entry:** wait until no writer is active or queued, increment
   `readers`, then read (readers that arrive while no writer is active enter
   without blocking at all).
4. **Reader exit:** decrement `readers`; if it hits 0, signal `can_write` when
   writers are queued, otherwise broadcast `can_read` to release every waiting
   reader.
5. **Writer entry:** increment `waiting_writers`, wait until no active reader or
   writer, decrement `waiting_writers`, increment `writers`, then write.
6. **Writer exit:** decrement `writers`; if writers are waiting signal `can_write`,
   else broadcast `can_read`.
7. **Main:** seed the RNG, create threads, join them all, print a final summary
   (`read ops`, `write ops`, peak concurrency checks).

The shared counters also track observed concurrency so the program self-verifies:
`max_readers_in_cs >= 1` (readers really do overlap) and
`max_writers_in_cs == 1` (writers never overlap), asserted at the end.

## Complexity

- **Time:** `O(T)` where `T` is the number of thread operations; each enter/exit is
  `O(1)` plus condition-variable wake-ups.
- **Space:** `O(N + M)` for thread handles and per-thread state; `O(1)` shared
  synchronization state.
- **Synchronization cost:** one mutex acquisition per enter/exit — the contention is
  constant per operation, no busy-waiting.

## Build & Run

```sh
# POSIX
gcc -std=c11 -Wall -Wextra -pthread solution.c -o solution && ./solution

# Windows (MSVC developer prompt)
cl /W4 solution.c && solution.exe
```

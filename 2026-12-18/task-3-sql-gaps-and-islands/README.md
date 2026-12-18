# Task 3 — SQL: Gaps and Islands (Consecutive Session Date Ranges)

## Problem Statement

You are given a table `sessions` that logs one row per day a user was active:

```sql
CREATE TABLE sessions (
    user_id    INT NOT NULL,
    login_date DATE NOT NULL,
    PRIMARY KEY (user_id, login_date)
);
```

Using **gaps-and-islands** techniques, produce for every user the contiguous date
ranges of their activity. For each range return:

| column | meaning |
|---|---|
| `user_id` | the user |
| `start_date` | first day of the consecutive run |
| `end_date` | last day of the consecutive run |
| `days_in_range` | number of days in the run |

Rules:

1. A *run* is a maximal set of dates where every date is exactly one day after the
   previous one (no gaps). Single-day runs count too.
2. Output one row per user per run, ordered by `user_id`, then `start_date`.
3. The solution must use SQL (window functions); it must not use recursion.

### Sample data

```
user_id | login_date
--------+------------
      1 | 2026-12-01
      1 | 2026-12-02
      1 | 2026-12-03   <- gap
      1 | 2026-12-07
      1 | 2026-12-08   <- gap
      1 | 2026-12-11
      2 | 2026-12-01
      2 | 2026-12-05
```

### Expected output

```
user_id | start_date | end_date   | days_in_range
--------+------------+------------+--------------
      1 | 2026-12-01 | 2026-12-03 | 3
      1 | 2026-12-07 | 2026-12-08 | 2
      1 | 2026-12-11 | 2026-12-11 | 1
      2 | 2026-12-01 | 2026-12-01 | 1
      2 | 2026-12-05 | 2026-12-05 | 1
```

## Approach

**Islands via the row-number / date-offset trick:**

1. For each user, compute `ROW_NUMBER() OVER (PARTITION BY user_id ORDER BY login_date)`
   as `rn`.
2. Compute `login_date - rn * INTERVAL '1 day'` as `grp`. Inside a consecutive run,
   `login_date` advances by exactly 1 day while `rn` also advances by 1, so the
   difference is **constant**. Across a gap the difference jumps. Therefore rows
   sharing the same `(user_id, grp)` form one island.
3. Group by `(user_id, grp)` and aggregate:
   - `start_date = MIN(login_date)`
   - `end_date   = MAX(login_date)`
   - `days_in_range = COUNT(*)`
   (equivalently `end_date - start_date + 1`, which the query also selects as a
   cross-check).

No recursion and no correlated subqueries: two window functions plus one `GROUP BY`.

> Portability note: the sample uses PostgreSQL/SQLite-style date arithmetic
> (`date - integer * INTERVAL`). For MySQL replace the expression with
> `DATE_SUB(login_date, INTERVAL rn DAY)`; for SQL Server with
> `DATEADD(day, -rn, login_date)`.

## Complexity

- **Time:** `O(n log n)` — dominated by the two window-function sorts over the
  `n` session rows (partitioning by `user_id`, ordering by `login_date`).
- **Space:** `O(n)` for the window state and the grouping hash table.

## Verification

`solution.sql` contains the query plus an inline `WITH` sample-data fixture that
reproduces the expected output above, so the whole script runs standalone on
SQLite / PostgreSQL (via `psql -f solution.sql` or `sqlite3 < solution.sql` with a
dialect tweak) and can be checked by eye or with an assertion query.

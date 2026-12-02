# Task 3 — SQL: Monthly Order-Status Pivot (Conditional Aggregation)

## Problem Statement

Given an `Orders` table of e-commerce orders, use **conditional aggregation**
(`SUM`/`COUNT` over `CASE` expressions) to reshape rows into columns — a
*pivot* — without any engine-specific `PIVOT` operator.

```sql
CREATE TABLE Orders (
    order_id    INTEGER PRIMARY KEY,
    customer_id INTEGER NOT NULL,
    order_date  TEXT    NOT NULL,          -- 'YYYY-MM-DD'
    status      TEXT    NOT NULL CHECK
                  (status IN ('pending','shipped','cancelled','returned')),
    amount      REAL    NOT NULL
);
```

**Q1. Monthly counts pivot** — one row per month (`YYYY-MM`), one column per
status holding how many orders were in that status that month, plus
`total_orders`, ordered by month.

**Q2. Monthly revenue pivot** — the same shape for money: revenue per status,
the month's `total_amt`, and `lost_pct` = revenue of
`cancelled + returned` as a percentage of the month's revenue (2 decimals).

**Q3. High-loss months** — return every month whose lost share exceeded 10 % of
its revenue, with `lost_amt`, `total_amt` and `lost_pct`, ordered by month.

### Sample data (15 orders, 2026-10-01 … 2026-12-15)

```
order_id | customer | date       | status    | amount
---------+----------+------------+-----------+-------
1        | 10       | 2026-10-03 | shipped   | 120.00
2        | 11       | 2026-10-07 | pending   |  60.00
3        | 10       | 2026-10-15 | cancelled |  45.50
4        | 12       | 2026-10-22 | shipped   | 200.00
5        | 13       | 2026-10-28 | pending   |  30.00
6        | 11       | 2026-11-02 | returned  |  75.00
7        | 13       | 2026-11-09 | shipped   | 310.00
8        | 10       | 2026-11-14 | pending   |  40.00
9        | 12       | 2026-11-27 | cancelled |  90.00
10       | 14       | 2026-12-01 | returned  |  55.00
11       | 11       | 2026-12-06 | shipped   | 220.00
12       | 10       | 2026-12-10 | shipped   |  88.00
13       | 15       | 2026-12-11 | cancelled |  50.00
14       | 15       | 2026-12-12 | cancelled |  70.00
15       | 16       | 2026-12-15 | pending   | 100.00
```

### Expected results (verified with SQLite 3.45, `sqlite3 -header -column :memory: < solution.sql`)

**Q1**
```
month    pending  shipped  cancelled  returned  total_orders
2026-10  2        2        1          0         5
2026-11  1        1        1          1         4
2026-12  1        2        2          1         6
```

**Q2**
```
month    pending_amt  shipped_amt  cancelled_amt  returned_amt  total_amt  lost_pct
2026-10  90.0         320.0        45.5           0.0           455.5      9.99
2026-11  40.0         310.0        90.0           75.0          515.0      32.04
2026-12  100.0        308.0        120.0          55.0          583.0      30.02
```

**Q3**
```
month    lost_amt  total_amt  lost_pct
2026-11  165.0     515.0      32.04
2026-12  175.0     583.0      30.02
```

(October's 9.99 % stays below the 10 % threshold and is correctly excluded.)

## Approach

- **Q1/Q2 (pivot).** `GROUP BY substr(order_date, 1, 7)` reduces each month
  to one output row; inside that group every `SUM(CASE WHEN status = 'x' THEN
  … END)` acts as a *filtered accumulator*: rows matching the status
  contribute their value, all others evaluate to `ELSE 0` (or `NULL`, which
  `SUM` skips — but `0` is used so empty statuses print `0`/`0.00` instead of
  blank and cannot poison the later division). `COUNT(*)` reuses the same
  single pass for the row total. The percentage is computed **after** the sums
  inside the same select list, so it is a function of aggregates, not of raw
  rows.
- **Q3 (filter on aggregates).** The predicate `lost > 10 % of total` must see
  whole months, so the aggregation runs first in a CTE (`monthly`) and the
  `WHERE lost_amt > 0.10 * total_amt` is applied to the grouped result.
  Writing that condition as a `WHERE` on `Orders` would be wrong (it would
  discard individual rows before summation); `HAVING` on the base query is the
  equivalent alternative. Dividing by `SUM(amount)` is safe because every
  month has at least one order, so the denominator is never 0.
- **Portability.** Only `substr`, `CASE`, `SUM`, `COUNT`, `ROUND` and a CTE
  are used — all core SQL-99/2003 features — so the queries run unchanged on
  SQLite, PostgreSQL, MySQL 8+, SQL Server and Oracle.

## Complexity

- Let `n` = rows in `Orders` and `m` = distinct months.
- **Q1/Q2:** `O(n)` for the single grouped pass (plus `O(n log n)` if the
  engine must sort by `month`, avoided with an index on `order_date`),
  `O(m)` space for the hash/aggregate table.
- **Q3:** same `O(n)` aggregation in the CTE, then `O(m)` for the threshold
  filter — linear overall.

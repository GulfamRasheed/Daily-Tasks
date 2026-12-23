# Task 3 — SQL: Month-over-Month Revenue Growth (LAG Window Function)

## Problem Statement

Given a `orders` table of customer orders, compute **monthly revenue** and the
**month-over-month (MoM) growth** for every month that has at least one order.

Schema:

```sql
orders(
    order_id    INTEGER PRIMARY KEY,
    order_date  DATE     NOT NULL,
    customer_id INTEGER  NOT NULL,
    amount      NUMERIC(10,2) NOT NULL   -- positive = sale, negative = refund
)
```

For each distinct calendar month (YYYY-MM) in the data, return:

| column | meaning |
|---|---|
| `month` | the calendar month as `YYYY-MM` |
| `revenue` | sum of `amount` in that month, rounded to 2 decimals |
| `prev_revenue` | previous month's revenue (NULL for the earliest month) |
| `mom_change` | `revenue - prev_revenue` (NULL for the earliest month) |
| `mom_growth_pct` | `(revenue - prev_revenue) / prev_revenue * 100`, rounded to 2 decimals; NULL when `prev_revenue` is 0 or the month is first |

Rows must be ordered chronologically by `month`.

### Example

```
orders:
  (1, 2026-10-05, 10, 100.00)
  (2, 2026-10-20, 11, 150.00)
  (3, 2026-11-03, 10, 400.00)
  (4, 2026-11-27, 12,  50.00)
  (5, 2026-12-01, 13, 200.00)

Expected result:
  month    | revenue | prev_revenue | mom_change | mom_growth_pct
  ----------+---------+--------------+------------+---------------
  2026-10  |  250.00 | NULL         | NULL       | NULL
  2026-11  |  450.00 |       250.00 |     200.00 |         80.00
  2026-12  |  200.00 |       450.00 |    -250.00 |        -55.56
```

Notes:

- Months with **no orders are skipped** (there is no zero-revenue row to
  invent) — the "previous month" for growth purposes is simply the previous
  *month that has data*; state this assumption if the interviewer wants true
  calendar-gap filling instead (that would be the gaps-and-islands problem,
  already covered on 2026-12-18).
- Works on PostgreSQL, MySQL 8.0+, SQL Server 2012+, and SQLite 3.25+ (all
  support window functions). The alternative without `LAG` is shown as a
  commented self-join.

## Approach

1. **Aggregate first:** `GROUP BY` the month bucket
   (`strftime`/`TO_CHAR`/`FORMAT` depending on dialect — the solution uses
   SQLite/standard-ish `strftime('%Y-%m', order_date)` with a MySQL/Postgres
   variant in comments) to get one row per month with `SUM(amount)`.
2. **Lag the aggregate:** apply `LAG(revenue) OVER (ORDER BY month)` on the
   *already aggregated* rows. Ordering by the month string is safe because
   `YYYY-MM` sorts lexicographically in chronological order.
3. **Derive growth columns** in the outer `SELECT`:
   - `mom_change = revenue - prev_revenue`
   - `mom_growth_pct = ROUND((revenue - prev_revenue) * 100.0 / prev_revenue, 2)`
     using `* 100.0` (not `* 100`) to force decimal division; division by
     NULL or zero naturally yields NULL.
4. Wrap the aggregate+LAG in a CTE (or derived table) so the final `SELECT`
   can compute derived columns without repeating the window expression.

Key ordering rule: **`LAG` must run after aggregation**, otherwise you would be
lagging individual orders rather than monthly totals.

## Complexity

- **Time:** `O(N log N)` where `N` = number of rows — the `GROUP BY` sorts (or
  hashes) all orders; the window over `M` distinct months costs `O(M log M)`,
  with `M << N` typically.
- **Space:** `O(M)` for the grouped intermediate result (one row per month).

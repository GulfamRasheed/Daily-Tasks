# Task 3 — SQL: Running Totals and Ranking with Window Functions

## Problem Statement

You are given a table of daily sales for an online store:

```sql
CREATE TABLE sales (
    sale_date   DATE    NOT NULL,
    product_id  INT     NOT NULL,
    amount      DECIMAL(10, 2) NOT NULL,
    PRIMARY KEY (sale_date, product_id)
);
```

Write a single query that, **for each product**, reports every sale row with:

1. `running_total` — the cumulative sum of `amount` for that product ordered by
   `sale_date` (earliest to latest).
2. `pct_of_product_total` — the row's `amount` as a percentage of the product's
   total sales across all dates, rounded to 2 decimals.
3. `day_rank` — the rank of that day by `amount` within the product, highest amount
   first (1 = biggest sale day; ties share a rank, standard competition ranking).

### Sample data

| sale_date  | product_id | amount |
|------------|------------|--------|
| 2026-12-01 | 101        | 50.00  |
| 2026-12-02 | 101        | 30.00  |
| 2026-12-03 | 101        | 70.00  |
| 2026-12-01 | 102        | 100.00 |
| 2026-12-02 | 102        | 40.00  |

### Expected output (product 101)

| sale_date  | product_id | amount | running_total | pct_of_product_total | day_rank |
|------------|------------|--------|---------------|----------------------|----------|
| 2026-12-01 | 101        | 50.00  | 50.00         | 33.33                | 2        |
| 2026-12-02 | 101        | 30.00  | 80.00         | 20.00                | 3        |
| 2026-12-03 | 101        | 70.00  | 150.00        | 46.67                | 1        |

## Approach

Everything is computed in one pass with three window functions, all partitioned by
`product_id`:

- `SUM(amount) OVER (PARTITION BY product_id ORDER BY sale_date
  ROWS BETWEEN UNBOUNDED PRECEDING AND CURRENT ROW)` gives the running total.
- `SUM(amount) OVER (PARTITION BY product_id)` gives each product's grand total;
  dividing the row amount by it (and multiplying by 100) gives the percentage.
  No self-join or correlated subquery is required.
- `RANK() OVER (PARTITION BY product_id ORDER BY amount DESC)` gives the day rank;
  `RANK` skips values after ties, which is the standard competition ranking.

## Complexity

- **Time:** `O(n log n)` — dominated by the sort windows perform per partition.
- **Space:** `O(n)` for the sorted/partitioned input.
- Works on PostgreSQL, MySQL 8+, SQL Server, and SQLite 3.25+.

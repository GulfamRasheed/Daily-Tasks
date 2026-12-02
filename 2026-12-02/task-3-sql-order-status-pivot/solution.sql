-- Task 3: monthly order-status pivot through conditional aggregation
--          (COUNT/SUM + CASE), revenue share, and filtering on aggregates.
-- Runs on SQLite 3.45 (`sqlite3 :memory: < solution.sql`). MySQL/Postgres:
-- use IF(status='x',1,0) / FILTER (WHERE ...) instead of CASE if preferred.

CREATE TABLE Orders (
    order_id    INTEGER PRIMARY KEY,
    customer_id INTEGER NOT NULL,
    order_date  TEXT    NOT NULL,          -- 'YYYY-MM-DD'
    status      TEXT    NOT NULL CHECK
                  (status IN ('pending','shipped','cancelled','returned')),
    amount      REAL    NOT NULL
);

INSERT INTO Orders (order_id, customer_id, order_date, status, amount) VALUES
    ( 1, 10, '2026-10-03', 'shipped',   120.00),
    ( 2, 11, '2026-10-07', 'pending',    60.00),
    ( 3, 10, '2026-10-15', 'cancelled',  45.50),
    ( 4, 12, '2026-10-22', 'shipped',   200.00),
    ( 5, 13, '2026-10-28', 'pending',    30.00),
    ( 6, 11, '2026-11-02', 'returned',   75.00),
    ( 7, 13, '2026-11-09', 'shipped',   310.00),
    ( 8, 10, '2026-11-14', 'pending',    40.00),
    ( 9, 12, '2026-11-27', 'cancelled',  90.00),
    (10, 14, '2026-12-01', 'returned',   55.00),
    (11, 11, '2026-12-06', 'shipped',   220.00),
    (12, 10, '2026-12-10', 'shipped',    88.00),
    (13, 15, '2026-12-11', 'cancelled',  50.00),
    (14, 15, '2026-12-12', 'cancelled',  70.00),
    (15, 16, '2026-12-15', 'pending',   100.00);

-- ---------------------------------------------------------------------------
-- Q1: pivot - one row per month, one column per status (order counts).
--     Each column is a COUNT restricted by a CASE expression, so every row of
--     the month group is inspected exactly once and lands in the right bucket.
-- ---------------------------------------------------------------------------
SELECT substr(order_date, 1, 7)                          AS month,
       SUM(CASE WHEN status = 'pending'   THEN 1 ELSE 0 END) AS pending,
       SUM(CASE WHEN status = 'shipped'   THEN 1 ELSE 0 END) AS shipped,
       SUM(CASE WHEN status = 'cancelled' THEN 1 ELSE 0 END) AS cancelled,
       SUM(CASE WHEN status = 'returned'  THEN 1 ELSE 0 END) AS returned,
       COUNT(*)                                           AS total_orders
FROM Orders
GROUP BY month
ORDER BY month;

-- ---------------------------------------------------------------------------
-- Q2: same pivot for revenue, plus the month's total and the "lost" share
--     (cancelled + returned revenue as a percentage of the month's revenue).
--     The ELSE 0 keeps statuses with no orders in a month showing as 0.00
--     rather than NULL (NULL would also poison the share arithmetic below).
-- ---------------------------------------------------------------------------
SELECT substr(order_date, 1, 7) AS month,
       ROUND(SUM(CASE WHEN status = 'pending'   THEN amount ELSE 0 END), 2) AS pending_amt,
       ROUND(SUM(CASE WHEN status = 'shipped'    THEN amount ELSE 0 END), 2) AS shipped_amt,
       ROUND(SUM(CASE WHEN status = 'cancelled'  THEN amount ELSE 0 END), 2) AS cancelled_amt,
       ROUND(SUM(CASE WHEN status = 'returned'   THEN amount ELSE 0 END), 2) AS returned_amt,
       ROUND(SUM(amount), 2) AS total_amt,
       ROUND(100.0 * SUM(CASE WHEN status IN ('cancelled','returned')
                              THEN amount ELSE 0 END) / SUM(amount), 2) AS lost_pct
FROM Orders
GROUP BY month
ORDER BY month;

-- ---------------------------------------------------------------------------
-- Q3: months whose lost share exceeded 10% of revenue.
--     The HAVING/WHERE-style predicate must run on the *aggregated* values,
--     never on individual rows - filtering rows first would drop
--     cancelled/returned money before it could be summed. Hence the CTE.
-- ---------------------------------------------------------------------------
WITH monthly AS (
    SELECT substr(order_date, 1, 7) AS month,
           SUM(CASE WHEN status IN ('cancelled','returned')
                    THEN amount ELSE 0 END) AS lost_amt,
           SUM(amount)                     AS total_amt
    FROM Orders
    GROUP BY substr(order_date, 1, 7)
)
SELECT month,
       ROUND(lost_amt, 2)  AS lost_amt,
       ROUND(total_amt, 2) AS total_amt,
       ROUND(100.0 * lost_amt / total_amt, 2) AS lost_pct
FROM monthly
WHERE lost_amt > 0.10 * total_amt
ORDER BY month;

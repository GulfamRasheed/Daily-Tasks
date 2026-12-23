-- Month-over-month revenue growth using an aggregate + LAG window function.
-- Works on SQLite 3.25+, PostgreSQL, MySQL 8.0+, SQL Server 2012+ (dialect
-- notes for the month-bucket expression are given inline).

-- Sample data (SQLite):
CREATE TABLE orders (
    order_id    INTEGER PRIMARY KEY,
    order_date  TEXT    NOT NULL,   -- DATE type on Postgres/MySQL
    customer_id INTEGER NOT NULL,
    amount      NUMERIC(10,2) NOT NULL
);
INSERT INTO orders VALUES
    (1, '2026-10-05', 10, 100.00),
    (2, '2026-10-20', 11, 150.00),
    (3, '2026-11-03', 10, 400.00),
    (4, '2026-11-27', 12,  50.00),
    (5, '2026-12-01', 13, 200.00);
-- Expected:
--   2026-10 | 250.00 | NULL     | NULL     | NULL
--   2026-11 | 450.00 |   250.00 |   200.00 |  80.00
--   2026-12 | 200.00 |   450.00 |  -250.00 | -55.56

-- Month bucket dialects:
--   SQLite   : strftime('%Y-%m', order_date)
--   PostgreSQL: TO_CHAR(order_date, 'YYYY-MM')
--   MySQL 8  : DATE_FORMAT(order_date, '%Y-%m')

WITH monthly AS (
    SELECT
        strftime('%Y-%m', order_date) AS month,
        ROUND(SUM(amount), 2)         AS revenue
    FROM orders
    GROUP BY strftime('%Y-%m', order_date)
),
lagged AS (
    SELECT
        month,
        revenue,
        LAG(revenue) OVER (ORDER BY month) AS prev_revenue
    FROM monthly
)
SELECT
    month,
    revenue,
    prev_revenue,
    ROUND(revenue - prev_revenue, 2) AS mom_change,
    CASE
        WHEN prev_revenue IS NULL OR prev_revenue = 0 THEN NULL
        ELSE ROUND((revenue - prev_revenue) * 100.0 / prev_revenue, 2)
    END AS mom_growth_pct
FROM lagged
ORDER BY month;

-- ---------------------------------------------------------------------------
-- Alternative without window functions: self-join on "previous month with
-- data" (the row whose month is the max month strictly less than this one).
-- Kept as a comment for engines without LAG.
-- ---------------------------------------------------------------------------
-- WITH monthly AS (
--     SELECT strftime('%Y-%m', order_date) AS month,
--            ROUND(SUM(amount), 2)         AS revenue
--     FROM orders
--     GROUP BY strftime('%Y-%m', order_date)
-- )
-- SELECT
--     a.month,
--     a.revenue,
--     b.revenue AS prev_revenue,
--     ROUND(a.revenue - b.revenue, 2) AS mom_change,
--     CASE
--         WHEN b.revenue IS NULL OR b.revenue = 0 THEN NULL
--         ELSE ROUND((a.revenue - b.revenue) * 100.0 / b.revenue, 2)
--     END AS mom_growth_pct
-- FROM monthly a
-- LEFT JOIN monthly b
--   ON b.month = (
--         SELECT MAX(c.month) FROM monthly c WHERE c.month < a.month
--      )
-- ORDER BY a.month;

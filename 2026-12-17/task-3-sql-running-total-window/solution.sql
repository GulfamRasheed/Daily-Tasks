-- Task 3: Running totals, percentage of product total, and day rank
-- per product using window functions.

WITH product_stats AS (
    SELECT
        sale_date,
        product_id,
        amount,
        SUM(amount) OVER (
            PARTITION BY product_id
            ORDER BY sale_date
            ROWS BETWEEN UNBOUNDED PRECEDING AND CURRENT ROW
        ) AS running_total,
        SUM(amount) OVER (
            PARTITION BY product_id
        ) AS product_total,
        RANK() OVER (
            PARTITION BY product_id
            ORDER BY amount DESC
        ) AS day_rank
    FROM sales
)
SELECT
    sale_date,
    product_id,
    amount,
    running_total,
    ROUND(100.0 * amount / product_total, 2) AS pct_of_product_total,
    day_rank
FROM product_stats
ORDER BY product_id, sale_date;

-- ---------------------------------------------------------------------------
-- Verification against the sample data from README.md
-- ---------------------------------------------------------------------------
WITH sales (sale_date, product_id, amount) AS (
    SELECT '2026-12-01', 101,  50.00 UNION ALL
    SELECT '2026-12-02', 101,  30.00 UNION ALL
    SELECT '2026-12-03', 101,  70.00 UNION ALL
    SELECT '2026-12-01', 102, 100.00 UNION ALL
    SELECT '2026-12-02', 102,  40.00
),
product_stats AS (
    SELECT
        sale_date,
        product_id,
        amount,
        SUM(amount) OVER (
            PARTITION BY product_id
            ORDER BY sale_date
            ROWS BETWEEN UNBOUNDED PRECEDING AND CURRENT ROW
        ) AS running_total,
        SUM(amount) OVER (PARTITION BY product_id) AS product_total,
        RANK() OVER (
            PARTITION BY product_id
            ORDER BY amount DESC
        ) AS day_rank
    FROM sales
)
SELECT
    sale_date,
    product_id,
    amount,
    running_total,
    ROUND(100.0 * amount / product_total, 2) AS pct_of_product_total,
    day_rank
FROM product_stats
ORDER BY product_id, sale_date;

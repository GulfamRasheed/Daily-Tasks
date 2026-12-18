-- Task 3: Gaps and islands — collapse consecutive login dates into ranges.
--
-- Classic island trick: ROW_NUMBER() advances by 1 per row while login_date
-- advances by 1 day inside a run, so (login_date - rn days) is constant per
-- contiguous run and changes at every gap.
--
-- Dialect: SQLite (verified with `sqlite3 < solution.sql`).
-- PostgreSQL variant of the island key:
--     login_date - rn * INTERVAL '1 day'
-- MySQL:      DATE_SUB(login_date, INTERVAL rn DAY)
-- SQL Server: DATEADD(day, -rn, login_date)
--
-- The first statement below is the deliverable: it runs against your own
-- `sessions` table. The CREATE TABLE IF NOT EXISTS guard makes the whole file
-- runnable on an empty database; the second statement is a self-contained
-- fixture with the sample data from README.md.

CREATE TABLE IF NOT EXISTS sessions (
    user_id    INT NOT NULL,
    login_date DATE NOT NULL,
    PRIMARY KEY (user_id, login_date)
);

WITH numbered AS (
    SELECT
        user_id,
        login_date,
        ROW_NUMBER() OVER (
            PARTITION BY user_id
            ORDER BY login_date
        ) AS rn
    FROM sessions
),
islands AS (
    SELECT
        user_id,
        login_date,
        date(login_date, '-' || rn || ' day') AS grp
    FROM numbered
)
SELECT
    user_id,
    MIN(login_date)                    AS start_date,
    MAX(login_date)                    AS end_date,
    COUNT(*)                           AS days_in_range
FROM islands
GROUP BY user_id, grp
ORDER BY user_id, start_date;

-- ---------------------------------------------------------------------------
-- Verification against the sample data from README.md
-- ---------------------------------------------------------------------------
WITH sessions (user_id, login_date) AS (
    SELECT 1, '2026-12-01' UNION ALL
    SELECT 1, '2026-12-02' UNION ALL
    SELECT 1, '2026-12-03' UNION ALL
    SELECT 1, '2026-12-07' UNION ALL
    SELECT 1, '2026-12-08' UNION ALL
    SELECT 1, '2026-12-11' UNION ALL
    SELECT 2, '2026-12-01' UNION ALL
    SELECT 2, '2026-12-05'
),
numbered AS (
    SELECT
        user_id,
        login_date,
        ROW_NUMBER() OVER (
            PARTITION BY user_id
            ORDER BY login_date
        ) AS rn
    FROM sessions
),
islands AS (
    SELECT
        user_id,
        login_date,
        date(login_date, '-' || rn || ' day') AS grp
    FROM numbered
)
SELECT
    user_id,
    MIN(login_date)                    AS start_date,
    MAX(login_date)                    AS end_date,
    COUNT(*)                           AS days_in_range
FROM islands
GROUP BY user_id, grp
ORDER BY user_id, start_date;

-- Expected:
--  1 | 2026-12-01 | 2026-12-03 | 3
--  1 | 2026-12-07 | 2026-12-08 | 2
--  1 | 2026-12-11 | 2026-12-11 | 1
--  2 | 2026-12-01 | 2026-12-01 | 1
--  2 | 2026-12-05 | 2026-12-05 | 1

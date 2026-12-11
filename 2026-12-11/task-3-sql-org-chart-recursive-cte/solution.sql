-- Task 3: employee org chart with WITH RECURSIVE — depth/path listing,
--          subtree rollups, chain of command, and hierarchy validation.
-- Runs on SQLite 3.45 (`sqlite3 -header -column :memory: < solution.sql`).
-- MySQL 8 / PostgreSQL / SQL Server support WITH RECURSIVE as written.

CREATE TABLE Employee (
    id          INTEGER PRIMARY KEY,
    name        TEXT    NOT NULL,
    title       TEXT    NOT NULL,
    salary      INTEGER NOT NULL,
    manager_id  INTEGER REFERENCES Employee(id)
);

INSERT INTO Employee (id, name, title, salary, manager_id) VALUES
    ( 1, 'Dana',   'CEO',                 300000, NULL),
    ( 2, 'Sam',    'VP Engineering',      240000, 1),
    ( 3, 'Alex',   'VP Operations',       230000, 1),
    ( 4, 'Blake',  'Engineering Manager', 180000, 2),
    ( 5, 'Casey',  'Engineering Manager', 175000, 2),
    ( 6, 'Drew',   'Ops Manager',         160000, 3),
    ( 7, 'Morgan', 'Senior Engineer',     150000, 4),
    ( 8, 'Jamie',  'Engineer',            130000, 4),
    ( 9, 'Riley',  'Engineer',            125000, 5),
    (10, 'Avery',  'Support Lead',        120000, 6),
    (11, 'Quinn',  'Engineer',            118000, 5),
    (12, 'Pat',    'Intern',               60000, 9);

-- ---------------------------------------------------------------------------
-- Q1: org chart with depth and path.
--     Anchor = every CEO (manager_id IS NULL) at depth 0.
--     Recursion = attach direct reports of everything already reached,
--     extending the path string. The engine loops until no rows appear.
-- ---------------------------------------------------------------------------
WITH RECURSIVE chart(id, name, depth, path) AS (
    SELECT id, name, 0, name
    FROM Employee
    WHERE manager_id IS NULL
    UNION ALL
    SELECT e.id, e.name, c.depth + 1,
           c.path || ' > ' || e.name
    FROM Employee e
    JOIN chart c ON e.manager_id = c.id
)
SELECT depth, path
FROM chart
ORDER BY path;

-- ---------------------------------------------------------------------------
-- Q2: subtree size and payroll for every employee.
--     Anchor = each employee as the root of their OWN subtree.
--     Recursion walks DOWN from each root, tagging rows with root_id;
--     grouping by root_id aggregates each subtree. This single recursion
--     computes all n subtrees simultaneously.
-- ---------------------------------------------------------------------------
WITH RECURSIVE subtree(root_id, emp_id, salary) AS (
    SELECT id, id, salary
    FROM Employee
    UNION ALL
    SELECT s.root_id, e.id, e.salary
    FROM Employee e
    JOIN subtree s ON e.manager_id = s.emp_id
)
SELECT e.id,
       e.name,
       COUNT(*)      AS team_size,
       SUM(s.salary) AS team_payroll
FROM subtree s
JOIN Employee e ON e.id = s.root_id
GROUP BY e.id, e.name
ORDER BY team_payroll DESC, e.id;

-- ---------------------------------------------------------------------------
-- Q3: chain of command for employee 9 (Riley), CEO first.
--     Same CTE shape as Q1 but the join direction is flipped: the anchor
--     is the target employee and each recursion step climbs one level by
--     joining on m.id = c.manager_id (the manager of the row we already
--     have). NULL manager_id naturally terminates the climb. `hops` counts
--     up from Riley (0); subtracting it from MAX(hops) renumbers the
--     chain so the CEO sits at depth 0.
-- ---------------------------------------------------------------------------
WITH RECURSIVE chain(id, name, manager_id, hops) AS (
    SELECT id, name, manager_id, 0
    FROM Employee
    WHERE id = 9
    UNION ALL
    SELECT m.id, m.name, m.manager_id, c.hops + 1
    FROM chain c
    JOIN Employee m ON m.id = c.manager_id
)
SELECT MAX(hops) OVER () - hops AS depth, name
FROM chain
ORDER BY depth;

-- ---------------------------------------------------------------------------
-- Q4: hierarchy validation.
--     (a) employees whose manager_id points at a row that does not exist
--         (orphan) — plain anti-join, no recursion needed.
--     (b) self-managers (immediate cycle) and cycles detectable as an
--         employee appearing in their own ancestor path: run the Q1-style
--         recursion per employee and look for a repeated name.
--     For the sample data both return no rows.
-- ---------------------------------------------------------------------------
SELECT e.id, e.name, e.manager_id
FROM Employee e
LEFT JOIN Employee m ON m.id = e.manager_id
WHERE e.manager_id IS NOT NULL
  AND m.id IS NULL
ORDER BY e.id;

-- (b) self-manager check:
SELECT id, name, manager_id
FROM Employee
WHERE manager_id = id
ORDER BY id;

-- (b) ancestor-path cycle check: from every employee, climb the manager
--     chain while recording visited ids in `seen`. If the walk ever comes
--     back to the employee we started from (oid), that employee sits on a
--     cycle. The `seen NOT LIKE` guard makes the recursion terminate even
--     when the data itself is cyclic. For acyclic data the anchor's
--     `seen` ('>') never contains oid, so nothing is reported.
WITH RECURSIVE up(oid, cur_id, manager_id, seen) AS (
    SELECT id, id, manager_id, '>'
    FROM Employee
    UNION ALL
    SELECT u.oid, m.id, m.manager_id, u.seen || m.id || '>'
    FROM up u
    JOIN Employee m ON m.id = u.manager_id
    WHERE u.seen NOT LIKE '%' || m.id || '%'
)
SELECT DISTINCT e.id, e.name, e.manager_id
FROM up u
JOIN Employee e ON e.id = u.oid
WHERE u.seen LIKE '%' || u.oid || '%'
ORDER BY e.id;

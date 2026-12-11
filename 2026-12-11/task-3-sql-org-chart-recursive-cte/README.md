# Task 3 — SQL: Employee Org Chart with a Recursive CTE

## Problem Statement

Given an `Employee` table where each row points at its manager
(`manager_id`, `NULL` for the CEO), answer hierarchy questions that would
otherwise require application-side graph traversal:

**Q1. Org chart with depth and path**
Return every employee with `depth` (CEO = 0) and a `path` string of names
from the CEO down to that employee (e.g. `Dana > Sam > Blake`), ordered by
path.

**Q2. Subtree size and payroll per manager**
For each employee, count how many people are in their subtree **including
themselves** (`team_size`) and the total salary paid under them
(`team_payroll`), ordered by payroll descending.

**Q3. Chain of command**
For a given employee id (here: `9`), list their chain of command from the
CEO down to that employee, with `depth` from the top.

**Q4. Manager validity check**
Find employees whose `manager_id` references a missing employee **or**
forms a cycle (an employee who is their own ancestor).

### Schema
```sql
CREATE TABLE Employee (
    id          INTEGER PRIMARY KEY,
    name        TEXT    NOT NULL,
    title       TEXT    NOT NULL,
    salary      INTEGER NOT NULL,
    manager_id  INTEGER REFERENCES Employee(id)
);
```

### Sample data
```
id | name    | title              | salary | manager_id
---+---------+--------------------+--------+-----------
1  | Dana    | CEO                | 300000 | NULL
2  | Sam     | VP Engineering     | 240000 | 1
3  | Alex    | VP Operations      | 230000 | 1
4  | Blake   | Engineering Manager| 180000 | 2
5  | Casey   | Engineering Manager| 175000 | 2
6  | Drew    | Ops Manager        | 160000 | 3
7  | Morgan  | Senior Engineer    | 150000 | 4
8  | Jamie   | Engineer           | 130000 | 4
9  | Riley   | Engineer           | 125000 | 5
10 | Avery   | Support Lead       | 120000 | 6
11 | Quinn   | Engineer           | 118000 | 5
12 | Pat     | Intern             |  60000 | 9
```

### Expected results (verified with SQLite 3.45)

**Q1** (12 rows; CEO path is `Dana`, ordered by path)
```
depth | path
------+---------------------------------
0     | Dana
1     | Dana > Alex
2     | Dana > Alex > Drew
3     | Dana > Alex > Drew > Avery
1     | Dana > Sam
2     | Dana > Sam > Blake
3     | Dana > Sam > Blake > Jamie
3     | Dana > Sam > Blake > Morgan
2     | Dana > Sam > Casey
3     | Dana > Sam > Casey > Quinn
3     | Dana > Sam > Casey > Riley
4     | Dana > Sam > Casey > Riley > Pat
```

**Q2** (ordered by payroll descending)
```
id | name   | team_size | team_payroll
---+--------+-----------+-------------
1  | Dana   | 12        | 1988000
2  | Sam    | 8         | 1178000
3  | Alex   | 3         | 510000
5  | Casey  | 4         | 478000
4  | Blake  | 3         | 460000
6  | Drew   | 2         | 280000
9  | Riley  | 2         | 185000
7  | Morgan | 1         | 150000
8  | Jamie  | 1         | 130000
10 | Avery  | 1         | 120000
11 | Quinn  | 1         | 118000
12 | Pat    | 1         | 60000
```

**Q3** (chain of command for id 9)
```
depth | name
------+------
0     | Dana
1     | Sam
2     | Casey
3     | Riley
```

**Q4** → no rows for the sample data (with a deliberately broken row the
query reports it).

## Approach — `WITH RECURSIVE`

A recursive CTE has two parts joined by `UNION ALL`:

1. **Anchor:** the base case — here, the CEO row(s) (`manager_id IS NULL`)
   at `depth 0`.
2. **Recursive term:** join `Employee` back to the *current* result on
   `e.manager_id = r.id`, producing each employee one level below whatever
   has already been produced, with `depth + 1` and the path extended by
   `|| ' > ' || e.name`.

The engine iterates the recursive term until it yields no new rows, i.e.
until every leaf is reached — the traversal is a BFS over the forest of
reporting lines.

- **Q1** is the raw recursion with `depth` and the concatenated path; the
  path also serves as a human-readable topological order.
- **Q2** needs *subtree aggregation*: the anchor is every employee (each is
  the root of their own subtree), and the recursion walks **downward** from
  each root, tagging rows with `root_id`. Grouping by `root_id` then
  counts members and sums salaries — one recursion covers all subtrees at
  once (`O(n·depth)` rows generated, `O(n·depth)` aggregated).
- **Q3** walks **upward** instead: anchor is the target employee, and the
  recursive term joins on `m.id = r.manager_id`. Ordering by `depth`
  reversed yields CEO → employee. This is the same CTE shape as Q1 with
  the join direction flipped.
- **Q4** relies on the recursive CTE's implicit **cycle guard**: SQLite
  (and the SQL standard) disallows a row appearing twice in the
  recursive working table, so a `manager_id` cycle terminates instead of
  looping forever. Detecting cycles explicitly is done with a self-join
  (`e.manager_id = e.id`) plus an ancestor path check
  (`path LIKE '%' || name || '%'` on the Q1 recursion), and a missing
  manager is a simple anti-join (`LEFT ... WHERE manager_id IS NOT NULL
  AND m.id IS NULL`).

**Portability:** `WITH RECURSIVE` is supported by SQLite ≥3.8.3,
PostgreSQL, MySQL 8+, SQL Server and Oracle 11g2+.

## Complexity

Let `n` = employees, `h` = height of the org tree (worst case `n`).

- **Q1/Q3:** `O(n)` rows produced, `O(n·h)` worst-case string building for
  the paths (path concatenation is O(depth) per row); space `O(n)`.
- **Q2:** the recursion emits `Σ subtree_size = O(n·h)` rows (each node
  once per ancestor), then groups them in `O(n·h)`; with `h = O(log n)`
  for a balanced org this is `O(n log n)`.
- **Q4:** two `O(n)` scans (anti-join + self-join); the ancestor-path
  cycle check is `O(n·h)` like Q1.
- All queries run in `O(n)`/`O(n log n)` with indexes on `id` (PK) and
  `manager_id`.

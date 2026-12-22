# Task 2 — SQL: Find Users Who Rated Every Movie (Relational Division)

## Problem Statement

Given the tables:

```sql
users   (user_id INT, name VARCHAR)
movies  (movie_id INT, title VARCHAR)
ratings (user_id INT, movie_id INT, rating INT)
```

Write a query that returns the `user_id` and `name` of every user who has rated
**every** movie that exists in the `movies` table (relational division / "division"
pattern). Users who rated no movies, or only a subset of movies, must not appear.

### Example

`movies`: `(1,'Heat')`, `(2,'Alien')`, `(3,'Roma')`

| user_id | name   | rated movies |
|---------|--------|--------------|
| 1       | Ada    | 1, 2, 3      |
| 2       | Linus  | 1, 2         |
| 3       | Grace  | 1, 2, 3      |
| 4       | Alan   | (none)       |

Expected output:

```
user_id | name
--------+------
      1 | Ada
      3 | Grace
```

Constraints:

- A user may rate a movie at most once (but your query should not rely on that).
- Prefer a solution that does **not** use `NOT EXISTS` with a correlated
  double-negation on the ratings table alone — you may use it, but also show the
  `GROUP BY ... HAVING COUNT(DISTINCT ...)` form.

## Approach

Relational division asks: *find `u` such that for every `m` in `movies`, the pair
`(u, m)` exists in `ratings`.*

**Form 1 — anti-join / double negation:**

```sql
SELECT u.user_id, u.name
FROM users u
WHERE NOT EXISTS (
    SELECT 1 FROM movies m
    WHERE NOT EXISTS (
        SELECT 1 FROM ratings r
        WHERE r.user_id = u.user_id AND r.movie_id = m.movie_id
    )
)
```

Read as: "there is no movie that this user has *not* rated." The inner `NOT EXISTS`
finds a missing pair; the outer one rejects users having any such missing pair.

**Form 2 — grouping (shown in `solution.sql`):** join `users` to `ratings`, group by
user, and keep only users whose distinct rated-movie count equals the total number of
movies. This is `O(|ratings|)` with a single hash aggregation.

```sql
SELECT u.user_id, u.name
FROM users u
JOIN ratings r ON r.user_id = u.user_id
GROUP BY u.user_id, u.name
HAVING COUNT(DISTINCT r.movie_id) = (SELECT COUNT(*) FROM movies)
```

Edge case: if `movies` is empty, Form 2 returns nothing while Form 1 returns all
users — `solution.sql` handles this explicitly with a `CROSS JOIN` guard so both forms
agree.

## Complexity

- **Form 1:** `O(|users| × |movies|)` correlated probes in the worst case; indexes on
  `ratings(user_id, movie_id)` make each probe `O(log |ratings|)`.
- **Form 2:** `O(|ratings|)` time to hash-aggregate plus `O(|movies|)` for the scalar
  subquery; `O(|users|)` extra space for the hash table.
- **Space:** `O(distinct users)` for grouping; Form 1 needs `O(1)` besides indexes.

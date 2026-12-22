-- Find users who have rated every movie in the movies table (relational division).
-- Works on PostgreSQL / MySQL 8+ / SQLite (standard aggregate form).

-- Form 2 (primary): count-based division.
-- A user qualifies when the number of distinct movies they rated equals the
-- total number of movies. The CROSS JOIN guard makes an empty movies table
-- behave the same as Form 1 (every user trivially "rated all zero movies").
SELECT u.user_id, u.name
FROM users u
JOIN ratings r ON r.user_id = u.user_id
CROSS JOIN (SELECT COUNT(*) AS movie_cnt FROM movies) c
WHERE c.movie_cnt > 0
GROUP BY u.user_id, u.name
HAVING COUNT(DISTINCT r.movie_id) = c.movie_cnt

UNION ALL

SELECT u.user_id, u.name
FROM users u
CROSS JOIN (SELECT COUNT(*) AS movie_cnt FROM movies) c
WHERE c.movie_cnt = 0

ORDER BY user_id;

-- ---------------------------------------------------------------------------
-- Form 1 (alternative): double-negation / anti-join.
-- "There is no movie that this user has not rated."
-- ---------------------------------------------------------------------------
-- SELECT u.user_id, u.name
-- FROM users u
-- WHERE NOT EXISTS (
--     SELECT 1
--     FROM movies m
--     WHERE NOT EXISTS (
--         SELECT 1
--         FROM ratings r
--         WHERE r.user_id = u.user_id
--           AND r.movie_id = m.movie_id
--     )
-- )
-- ORDER BY u.user_id;

-- ---------------------------------------------------------------------------
-- Sample data for manual verification:
--
-- INSERT INTO users   VALUES (1,'Ada'),(2,'Linus'),(3,'Grace'),(4,'Alan');
-- INSERT INTO movies  VALUES (1,'Heat'),(2,'Alien'),(3,'Roma');
-- INSERT INTO ratings VALUES (1,1,5),(1,2,4),(1,3,3),
--                            (2,1,4),(2,2,5),
--                            (3,1,3),(3,2,4),(3,3,5);
-- Expected: 1 Ada, 3 Grace
-- ---------------------------------------------------------------------------

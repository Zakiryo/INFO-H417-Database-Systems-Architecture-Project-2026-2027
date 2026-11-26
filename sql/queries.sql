-- Q1: PERFORMANCE COMPARISON BETWEEN GIN INDEX AND SEQUENTIAL SCAN

-- Remove the index if it already exists.
DROP INDEX IF EXISTS individual_genotype_gt_gin_idx;


ANALYZE individual_genotype;

-- 1. QUERY WITHOUT GIN INDEX
EXPLAIN (ANALYZE, BUFFERS)
SELECT ig.ind_id
FROM individual_genotype ig
JOIN individual i ON i.id = ig.ind_id
JOIN species s ON s.id = i.species
WHERE s.name = 'wolf'
AND ig.gt @> '2:16002-16028 1?????1???????1???????????1'::genotype;

-- 2. CREATE GIN INDEX
CREATE INDEX individual_genotype_gt_gin_idx
ON individual_genotype
USING gin (gt genotype_gin_ops);

ANALYZE individual_genotype;

-- 3. QUERY WITH GIN INDEX
EXPLAIN (ANALYZE, BUFFERS)
SELECT ig.ind_id
FROM individual_genotype ig
JOIN individual i ON i.id = ig.ind_id
JOIN species s ON s.id = i.species
WHERE s.name = 'wolf'
AND ig.gt @> '2:16002-16028 1?????1???????1???????????1'::genotype;


--4. LIST OF FOUND IDENTIFIERS
SELECT ig.ind_id
FROM individual_genotype ig
JOIN individual i ON i.id = ig.ind_id
JOIN species s ON s.id = i.species
WHERE s.name = 'wolf'
AND ig.gt @> '2:16002-16028 1?????1???????1???????????1'::genotype
ORDER BY ig.ind_id;

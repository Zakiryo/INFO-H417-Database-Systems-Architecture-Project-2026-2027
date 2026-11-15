-- Q1: PERFORMANCE COMPARISON BETWEEN GIN INDEX AND SEQUENTIAL SCAN

-- Remove the index if it already exists.
DROP INDEX IF EXISTS individual_genotype_gt_gin_idx;


ANALYZE individual_genotype;

-- 1. QUERY WITHOUT GIN INDEX

EXPLAIN (ANALYZE, BUFFERS)
SELECT ind_id
FROM individual_genotype
WHERE gt @> '2:16002-16028 1?????1???????1???????????1'::genotype;

-- 2. CREATE GIN INDEX
CREATE INDEX individual_genotype_gt_gin_idx
ON individual_genotype
USING gin (gt genotype_gin_ops);

ANALYZE individual_genotype;

-- 3. QUERY WITH GIN INDEX
EXPLAIN (ANALYZE, BUFFERS)
SELECT ind_id
FROM individual_genotype
WHERE gt @> '2:16002-16028 1?????1???????1???????????1'::genotype;
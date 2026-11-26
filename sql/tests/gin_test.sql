-- GIN TESTS FOR THE GENOTYPE TYPE


CREATE TEMP TABLE gin_genotype_test (
    gt genotype NOT NULL
);

-- Insert test genotypes.
INSERT INTO gin_genotype_test(gt) VALUES
    ('1:1-10 0010210000'),
    ('1:1-10 0010200000'),
    ('1:1-10 0011200000'),
    ('1:1-10 0000000000'),
    ('2:1-10 0010200000'),
    ('1:3-10 11200000');

-- Create the GIN index.
CREATE INDEX gin_genotype_test_idx
ON gin_genotype_test
USING gin (gt genotype_gin_ops);

-- Force PostgreSQL to consider the index.
SET enable_seqscan = off;

-- TEST 1: MUTATION PATTERN
EXPLAIN (ANALYZE, BUFFERS)
SELECT gt
FROM gin_genotype_test
WHERE gt @> '1:3-6 102?'::genotype;

-- TEST 2: CHECK THE RESULTS
DO $$
BEGIN
    IF (
        SELECT count(*)
        FROM gin_genotype_test
        WHERE gt @> '1:3-6 102?'::genotype
    ) <> 2 THEN
        RAISE EXCEPTION 'GIN mutation-pattern test failed';
    END IF;

    -- TEST 3: PATTERN WITH ONLY 0 AND ?
    IF (
        SELECT count(*)
        FROM gin_genotype_test
        WHERE gt @> '1:1-3 00?'::genotype
    ) <> 4 THEN
        RAISE EXCEPTION 'GIN all-zero / wildcard test failed';
    END IF;

    -- TEST 4: REGION INCLUSION
    IF (
        SELECT count(*)
        FROM gin_genotype_test
        WHERE gt @> '1:1-6 ??1?2?'::genotype
    ) <> 3 THEN
        RAISE EXCEPTION 'GIN anchored-region recheck test failed';
    END IF;
END
$$;


-- TEST 5: Q1 PATTERN (WOLF MUTATIONS)
-- Create a temporary table for the Q1 test.
CREATE TEMP TABLE gin_q1_pattern_test (
    id integer PRIMARY KEY,
    gt genotype NOT NULL
);

-- Insert three artificial genotypes.
-- ID 1: matches all four mutations.
-- ID 2: matches all four mutations, with an extra mutation.
-- ID 3: does not match: mutation at position 16008 is missing.

INSERT INTO gin_q1_pattern_test(id, gt) VALUES
    (1, '2:16002-16028 100000100000001000000000001'),
    (2, '2:16002-16028 120000100000001000000000001'),
    (3, '2:16002-16028 100000000000001000000000001');

ANALYZE gin_q1_pattern_test;

-- Q1 PATTERN WITHOUT GIN INDEX
EXPLAIN (ANALYZE, BUFFERS)
SELECT id
FROM gin_q1_pattern_test
WHERE gt @> '2:16002-16028 1?????1???????1???????????1'::genotype;

-- Check the expected results.
DO $$
BEGIN
    IF (
        SELECT array_agg(id ORDER BY id)
        FROM gin_q1_pattern_test
        WHERE gt @> '2:16002-16028 1?????1???????1???????????1'::genotype
    ) IS DISTINCT FROM ARRAY[1, 2] THEN
        RAISE EXCEPTION 'Q1 pattern test failed';
    END IF;
END
$$;

-- Create the GIN index.
CREATE INDEX gin_q1_pattern_test_idx
ON gin_q1_pattern_test
USING gin (gt genotype_gin_ops);

-- Q1 PATTERN WITH GIN INDEX
EXPLAIN (ANALYZE, BUFFERS)
SELECT id
FROM gin_q1_pattern_test
WHERE gt @> '2:16002-16028 1?????1???????1???????????1'::genotype;

-- Display the matching genotypes.
SELECT id
FROM gin_q1_pattern_test
WHERE gt @> '2:16002-16028 1?????1???????1???????????1'::genotype
ORDER BY id;

-- Remove the temporary Q1 table.
DROP TABLE gin_q1_pattern_test;

-- Restore PostgreSQL planner settings.
RESET enable_seqscan;

-- Remove temporary test table.
DROP TABLE gin_genotype_test;
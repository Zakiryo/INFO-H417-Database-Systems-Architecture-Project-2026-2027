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

-- Restore PostgreSQL planner settings.
RESET enable_seqscan;

-- Remove temporary test table.
DROP TABLE gin_genotype_test;
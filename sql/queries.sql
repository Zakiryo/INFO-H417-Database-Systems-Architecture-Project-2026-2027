/******************************************************************************
 *
 * Q1. Carriers
 *
 ******************************************************************************/

-- FIND THE PATTERN
SELECT substr(gt, '2:16002-16028'::genomic_region)
FROM individual_genotype
WHERE ind_id = 12 AND chrom(region(gt)) = 2;

/*
                  substr                   
-------------------------------------------
 2:16002-16028 100000100000001000000000001
(1 row)

The pattern is 2:16002-16028 1?????1???????1???????????1.
*/

-- LIST OF FOUND WOLVES WITH SAME THE SAME PATTERN
SELECT ig.ind_id
FROM individual_genotype ig
JOIN individual i ON i.id = ig.ind_id
JOIN species s ON s.id = i.species
WHERE s.name = 'wolf'
AND ig.gt @> '2:16002-16028 1?????1???????1???????????1'::genotype
ORDER BY ig.ind_id;

/*
 ind_id
--------
     12
     34
     77
    121
    182
    255
(6 rows)

6 wolves carry the pattern: wolf 12 and 5 others.
*/

-- EXPLAIN WITHOUT INDEX
EXPLAIN (ANALYZE, BUFFERS)
SELECT ig.ind_id
FROM individual_genotype ig
JOIN individual i ON i.id = ig.ind_id
JOIN species s ON s.id = i.species
WHERE s.name = 'wolf'
AND ig.gt @> '2:16002-16028 1?????1???????1???????????1'::genotype;

/*
 Hash Join  (cost=15.12..225.11 rows=270 width=4) (actual time=1.948..3.205 rows=6 loops=1)
   Hash Cond: (ig.ind_id = i.id)
   Buffers: shared hit=1509
   ->  Seq Scan on individual_genotype ig  (cost=0.00..204.25 rows=810 width=4) (actual time=1.706..2.957 rows=6 loops=1)
         Filter: (gt @> '2:16002-16028 1?????1???????1???????????1'::genotype)
         Rows Removed by Filter: 1614
         Buffers: shared hit=1505
   ->  Hash  (cost=12.87..12.87 rows=180 width=4) (actual time=0.224..0.226 rows=300 loops=1)
         Buckets: 1024  Batches: 1  Memory Usage: 19kB
         Buffers: shared hit=4
         ->  Hash Join  (cost=1.05..12.87 rows=180 width=4) (actual time=0.025..0.178 rows=300 loops=1)
               Hash Cond: (i.species = s.id)
               Buffers: shared hit=4
               ->  Seq Scan on individual i  (cost=0.00..8.40 rows=540 width=6) (actual time=0.009..0.061 rows=540 loops=1)
                     Buffers: shared hit=3
               ->  Hash  (cost=1.04..1.04 rows=1 width=2) (actual time=0.010..0.011 rows=1 loops=1)
                     Buckets: 1024  Batches: 1  Memory Usage: 9kB
                     Buffers: shared hit=1
                     ->  Seq Scan on species s  (cost=0.00..1.04 rows=1 width=2) (actual time=0.006..0.007 rows=1 loops=1)
                           Filter: (name = 'wolf'::text)
                           Rows Removed by Filter: 2
                           Buffers: shared hit=1
 Planning:
   Buffers: shared hit=17 dirtied=1
 Planning Time: 0.478 ms
 Execution Time: 3.240 ms
*/

-- EXPLAIN WITH INDEX
CREATE INDEX individual_genotype_gt_gin_idx ON individual_genotype USING gin (gt genotype_gin_ops);
SET enable_seqscan = off; /*Need to disable seqscan to make PG use the index*/

EXPLAIN (ANALYZE, BUFFERS)
SELECT ig.ind_id
FROM individual_genotype ig
JOIN individual i ON i.id = ig.ind_id
JOIN species s ON s.id = i.species
WHERE s.name = 'wolf'
AND ig.gt @> '2:16002-16028 1?????1???????1???????????1'::genotype;

/*
 Hash Join  (cost=89.96..289.82 rows=270 width=4) (actual time=0.185..0.192 rows=6 loops=1)
   Hash Cond: (ig.ind_id = i.id)
   Buffers: shared hit=27
   ->  Bitmap Heap Scan on individual_genotype ig  (cost=43.15..237.27 rows=810 width=4) (actual time=0.013..0.018 rows=6 loops=1)
         Recheck Cond: (gt @> '2:16002-16028 1?????1???????1???????????1'::genotype)
         Heap Blocks: exact=6
         Buffers: shared hit=15
         ->  Bitmap Index Scan on individual_genotype_gt_gin_idx  (cost=0.00..42.95 rows=810 width=0) (actual time=0.008..0.008 rows=6 loops=1)
               Index Cond: (gt @> '2:16002-16028 1?????1???????1???????????1'::genotype)
               Buffers: shared hit=9
   ->  Hash  (cost=44.56..44.56 rows=180 width=4) (actual time=0.166..0.167 rows=300 loops=1)
         Buckets: 1024  Batches: 1  Memory Usage: 19kB
         Buffers: shared hit=12
         ->  Nested Loop  (cost=0.42..44.56 rows=180 width=4) (actual time=0.008..0.147 rows=300 loops=1)
               Buffers: shared hit=12
               ->  Index Scan using individual_pkey on individual i  (cost=0.28..30.38 rows=540 width=6) (actual time=0.003..0.040 rows=540 loops=1)
                     Buffers: shared hit=6
               ->  Memoize  (cost=0.14..0.18 rows=1 width=2) (actual time=0.000..0.000 rows=1 loops=540)
                     Cache Key: i.species
                     Cache Mode: logical
                     Hits: 537  Misses: 3  Evictions: 0  Overflows: 0  Memory Usage: 1kB
                     Buffers: shared hit=6
                     ->  Index Scan using species_pkey on species s  (cost=0.13..0.17 rows=1 width=2) (actual time=0.001..0.001 rows=0 loops=3)
                           Index Cond: (id = i.species)
                           Filter: (name = 'wolf'::text)
                           Rows Removed by Filter: 1
                           Buffers: shared hit=6
 Planning:
   Buffers: shared hit=36 dirtied=1
 Planning Time: 0.180 ms
 Execution Time: 0.211 ms
*/

-- COMPARISON

/*
Without the index: the 1620 genotypes are tested with @>. We can see it with "1614 rows removed by the filter".
With the GIN index: only 6 candidates are read and rechecked.
individual_genotype go from 1505 to 15 and the execution time from 2.418 ms to 0.211 ms.

We have to disable sequential scans, otherwise PostgreSQL does not use the index.
It does not know how many rows our @> operator keeps so it expects 810 rows instead of 6 and thinks that reading the whole table is cheaper.
*/

/******************************************************************************
 *
 * Q2. Closest relatives
 *
 ******************************************************************************/

-- THREE CLOSEST WOLVES TO WOLF 1

SELECT b.ind_id, i.grp, genetic_distance(a.gt, b.gt) AS genetic_distance
FROM individual_genotype a
JOIN individual_genotype b ON region(a.gt) = region(b.gt)
JOIN individual i ON i.id = b.ind_id
WHERE a.ind_id = 1 AND b.ind_id <> 1 AND i.species = 1
GROUP BY b.ind_id, i.grp
ORDER BY genetic_distance
LIMIT 3;

/*
 ind_id | grp |   genetic_distance    
--------+-----+-----------------------
      7 |   1 | 0.0014272121788772598
     26 |   1 | 0.0014956490210297317
     55 |   1 | 0.0020333952603199057
(3 rows)

The 3 closest wolves to wolf 1 are 7, 26 and 55.
The closest one (7) is in the same group as wolf 1 (group 1).
*/

-- EXPLAIN AND PLAN
EXPLAIN (ANALYZE, BUFFERS)
SELECT b.ind_id, i.grp, genetic_distance(a.gt, b.gt) AS genetic_distance
FROM individual_genotype a
JOIN individual_genotype b ON region(a.gt) = region(b.gt)
JOIN individual i ON i.id = b.ind_id
WHERE a.ind_id = 1 AND b.ind_id <> 1 AND i.species = 1
GROUP BY b.ind_id, i.grp
ORDER BY genetic_distance
LIMIT 3;

/*
 Limit  (cost=591.18..591.18 rows=3 width=14) (actual time=19.683..19.687 rows=3 loops=1)
   Buffers: shared hit=7659
   ->  Sort  (cost=591.18..593.88 rows=1080 width=14) (actual time=19.681..19.684 rows=3 loops=1)
         Sort Key: (genetic_distance(a.gt, b.gt))
         Sort Method: top-N heapsort  Memory: 25kB
         Buffers: shared hit=7659
         ->  GroupAggregate  (cost=550.24..577.22 rows=1080 width=14) (actual time=12.179..19.630 rows=299 loops=1)
               Group Key: b.ind_id, i.grp
               Buffers: shared hit=7659
               ->  Sort  (cost=550.24..553.61 rows=1348 width=1736) (actual time=12.120..12.218 rows=897 loops=1)
                     Sort Key: b.ind_id, i.grp
                     Sort Method: quicksort  Memory: 1683kB
                     Buffers: shared hit=5837
                     ->  Nested Loop  (cost=13.50..480.17 rows=1348 width=1736) (actual time=0.274..11.306 rows=897 loops=1)
                           Join Filter: (region(a.gt) = region(b.gt))
                           Rows Removed by Join Filter: 1794
                           Buffers: shared hit=5837
                           ->  Hash Join  (cost=13.50..222.03 rows=898 width=871) (actual time=0.209..1.338 rows=897 loops=1)
                                 Hash Cond: (b.ind_id = i.id)
                                 Buffers: shared hit=187
                                 ->  Seq Scan on individual_genotype b  (cost=0.00..204.25 rows=1617 width=869) (actual time=0.010..0.653 rows=1617 loops=1)
                                       Filter: (ind_id <> 1)
                                       Rows Removed by Filter: 3
                                       Buffers: shared hit=184
                                 ->  Hash  (cost=9.75..9.75 rows=300 width=6) (actual time=0.169..0.170 rows=300 loops=1)
                                       Buckets: 1024  Batches: 1  Memory Usage: 20kB
                                       Buffers: shared hit=3
                                       ->  Seq Scan on individual i  (cost=0.00..9.75 rows=300 width=6) (actual time=0.030..0.104 rows=300 loops=1)
                                             Filter: (species = 1)
                                             Rows Removed by Filter: 240
                                             Buffers: shared hit=3
                           ->  Materialize  (cost=0.00..204.26 rows=3 width=865) (actual time=0.000..0.001 rows=3 loops=897)
                                 Buffers: shared hit=184
                                 ->  Seq Scan on individual_genotype a  (cost=0.00..204.25 rows=3 width=865) (actual time=0.016..0.439 rows=3 loops=1)
                                       Filter: (ind_id = 1)
                                       Rows Removed by Filter: 1617
                                       Buffers: shared hit=184
 Planning:
   Buffers: shared hit=6
 Planning Time: 0.405 ms
 Execution Time: 19.739 ms
*/

-- COMMENT

/*
GIN index is not used. It's useless here because it only supports @> and this query doesn't use it.

The 897 rows of the other wolves are compared with the 3 rows of wolf 1 in a nested loop.
It keeps only the pairs with the same region (897 pairs and 1794 are removed).
PostgreSQL uses a nested loop because our = operator on genomic_region cannot be used for a hash or merge join.

The 897 rows are sorted by wolf then genetic_distance returns one distance per wolf (299 rows).
The last sort only keeps the 3 smallest ones. No parallel plan is used.

The time is 19.739 ms. The nested loop ends at 11.306 ms (where region() is called on the
genotypes of every pair tested). The aggregate ends at 19.630 ms so it takes ~ 7 ms after the sort.
*/

/******************************************************************************
 *
 * Q3. Parallel aggregation
 *
 ******************************************************************************/

/*
Without statistics on chrom(region(seq)), the planner expects 600 groups
instead of 9 and does not parallelise the aggregate.
*/

CREATE STATISTICS individual_seq_chrom ON (chrom(region(seq))) FROM individual_seq;
ANALYZE individual_seq;

-- WITHOUT PARALLELISM
SET max_parallel_workers_per_gather = 0;

EXPLAIN (ANALYZE, BUFFERS)
CREATE TABLE reference_seq_0 AS
SELECT i.species, reference(q.seq)
FROM individual_seq q
JOIN individual i ON i.id = q.ind_id
GROUP BY i.species, chrom(region(q.seq));

/*
 HashAggregate  (cost=117.62..117.83 rows=12 width=38) (actual time=775.526..777.343 rows=9 loops=1)
   Group Key: i.species, chrom(region(q.seq))
   Batches: 1  Memory Usage: 8885kB
   Buffers: shared hit=24296
   ->  Hash Join  (cost=15.15..93.32 rows=3240 width=24) (actual time=0.445..95.002 rows=3240 loops=1)
         Hash Cond: (q.ind_id = i.id)
         Buffers: shared hit=12143
         ->  Seq Scan on individual_seq q  (cost=0.00..53.40 rows=3240 width=22) (actual time=0.010..0.388 rows=3240 loops=1)
               Buffers: shared hit=21
         ->  Hash  (cost=8.40..8.40 rows=540 width=6) (actual time=0.259..0.260 rows=540 loops=1)
               Buckets: 1024  Batches: 1  Memory Usage: 30kB
               Buffers: shared hit=3
               ->  Seq Scan on individual i  (cost=0.00..8.40 rows=540 width=6) (actual time=0.011..0.130 rows=540 loops=1)
                     Buffers: shared hit=3
 Planning:
   Buffers: shared hit=21
 Planning Time: 0.695 ms
 Execution Time: 788.693 ms
*/

-- WITH PARALLELISM
SET max_parallel_workers_per_gather = 4;
SET parallel_setup_cost = 0;
SET min_parallel_table_scan_size = 0;

EXPLAIN (ANALYZE, BUFFERS)
CREATE TABLE reference_seq_4 AS
SELECT i.species, reference(q.seq)
FROM individual_seq q
JOIN individual i ON i.id = q.ind_id
GROUP BY i.species, chrom(region(q.seq));

/*
 Finalize HashAggregate  (cost=59.51..59.72 rows=12 width=38) (actual time=240.055..246.536 rows=9 loops=1)
   Group Key: i.species, (chrom(region(q.seq)))
   Batches: 3  Memory Usage: 41466kB  Disk Usage: 11864kB
   Buffers: shared hit=24525, temp read=1371 written=1696
   ->  Gather  (cost=55.34..59.15 rows=36 width=38) (actual time=213.859..220.908 rows=36 loops=1)
         Workers Planned: 3
         Workers Launched: 3
         Buffers: shared hit=24525
         ->  Partial HashAggregate  (cost=55.34..55.55 rows=12 width=38) (actual time=202.255..204.007 rows=9 loops=4)
               Group Key: i.species, chrom(region(q.seq))
               Batches: 1  Memory Usage: 8885kB
               Buffers: shared hit=24525
               Worker 0:  Batches: 1  Memory Usage: 8885kB
               Worker 1:  Batches: 1  Memory Usage: 8885kB
               Worker 2:  Batches: 1  Memory Usage: 8853kB
               ->  Parallel Hash Join  (cost=8.06..47.50 rows=1045 width=24) (actual time=0.441..24.802 rows=810 loops=4)
                     Hash Cond: (q.ind_id = i.id)
                     Buffers: shared hit=12272
                     ->  Parallel Seq Scan on individual_seq q  (cost=0.00..31.45 rows=1045 width=22) (actual time=0.007..0.118 rows=810 loops=4)
                           Buffers: shared hit=21
                     ->  Parallel Hash  (cost=5.25..5.25 rows=225 width=6) (actual time=0.079..0.080 rows=135 loops=4)
                           Buckets: 1024  Batches: 1  Memory Usage: 40kB
                           Buffers: shared hit=3
                           ->  Parallel Seq Scan on individual i  (cost=0.00..5.25 rows=225 width=6) (actual time=0.013..0.108 rows=540 loops=1)
                                 Buffers: shared hit=3
 Planning:
   Buffers: shared hit=6
 Planning Time: 0.321 ms
 Execution Time: 269.032 ms
*/

-- CHECK THAT THE RESULTS ARE EQUAL
SELECT COUNT(*)
FROM reference_seq_0 r0
JOIN reference_seq_4 r4 ON r0.species = r4.species AND r0.reference::text = r4.reference::text;

/*
 count 
-------
     9
(1 row)

Each table has 9 identical rows, the results are equal.
*/

-- COMPARISON

/*
GIN index is not used. It's useless here because it only supports @> and this query doesn't use it.

Without parallelism: a single process joins the tables and aggregates the 3240 sequences.

With parallelism: 3 workers are launched and the leader works with them (so, 4 in total).
Each of the 4 processes runs a "Partial HashAggregate" on its part of the sequences.
They collects 36 partial states (4 processes x 9 chromosomes) and
the "Finalize HashAggregate" merges them into only 9 references, so the results are equals.

The time goes from 788.693 ms to 269.032 ms.
Most of the work is in the aggregate. Without parallelism, the join already ends at 95.002 ms.
So, it's worth sharing by doing parallelisme.
It is not 4 times faster because parallelism has a cost: the states must be sent to the leader and merged
and the final step writes on disk ("Disk Usage: 11864kB").
*/

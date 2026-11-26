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
CREATE INDEX individual_genotype_gt_gin_idx
ON individual_genotype
USING gin (gt genotype_gin_ops);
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
   ->  Bitmap Heap Scan on individual_genotype ig  (cost=43.15..237.27 rows=810 width=4) (actual tim
e=0.013..0.018 rows=6 loops=1)
         Recheck Cond: (gt @> '2:16002-16028 1?????1???????1???????????1'::genotype)
         Heap Blocks: exact=6
         Buffers: shared hit=15
         ->  Bitmap Index Scan on individual_genotype_gt_gin_idx  (cost=0.00..42.95 rows=810 width=0
) (actual time=0.008..0.008 rows=6 loops=1)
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
         ->  GroupAggregate  (cost=550.24..577.22 rows=1080 width=14) (actual time=12.179..19.630 ro
ws=299 loops=1)
               Group Key: b.ind_id, i.grp
               Buffers: shared hit=7659
               ->  Sort  (cost=550.24..553.61 rows=1348 width=1736) (actual time=12.120..12.218 rows
=897 loops=1)
                     Sort Key: b.ind_id, i.grp
                     Sort Method: quicksort  Memory: 1683kB
                     Buffers: shared hit=5837
                     ->  Nested Loop  (cost=13.50..480.17 rows=1348 width=1736) (actual time=0.274..
11.306 rows=897 loops=1)
                           Join Filter: (region(a.gt) = region(b.gt))
                           Rows Removed by Join Filter: 1794
                           Buffers: shared hit=5837
                           ->  Hash Join  (cost=13.50..222.03 rows=898 width=871) (actual time=0.209
..1.338 rows=897 loops=1)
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

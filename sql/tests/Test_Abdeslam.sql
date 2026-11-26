/* Test 1 */

/* Test access db */


DROP EXTENSION "infoh417-project";
CREATE EXTENSION "infoh417-project";


/* Test chrom - start - end */

SELECT chrom('2:1000-2000');
SELECT "start"('2:1000-2000');
SELECT "end"('2:1000-2000');
SELECT '2:1-10'::genomic_region && '2:10-20'::genomic_region;
SELECT '2:1-10'::genomic_region && '3:1-10'::genomic_region;
SELECT '2:1-100'::genomic_region <@ '2:1-100'::genomic_region;
SELECT '2:1-10' = '2:1-10';


/* Tests dna */

SELECT '2:1001-1007 GATTACA'::dna;
-- 2:1001-1007 GATTACA

SELECT dna('2:1-7', 'GATTACA');
-- 2:1-7 GATTACA

SELECT dna('2:1-7'::genomic_region, 'GATTACA');
-- 2:1-7 GATTACA

SELECT dna('2:1-7', 'GAT');
-- ERROR:  sequence length (3) does not match region length (7)

-- s := dna('1:1-5000000', repeat('ACGT', 1250000)); -> à ajouter si possible
SELECT dna('1:1-5000000', repeat('ACGT', 1250000));

SELECT region( dna('1:1-5000000', repeat('ACGT', 1250000)));

SELECT region('2:1-3 GAT'::dna);
SELECT region('2:1-3 GAT');

SELECT length('2:1-3 GAT'::dna);
SELECT length(dna('2:1-3','GAT'));
SELECT length('2:1-4 GAT'::dna);
-- ERROR:  sequence length (3) does not match region length (4)
SELECT length('2:1-3 GATA'::dna);
-- ERROR:  sequence length (4) does not match region length (3)
SELECT length('2:1-4 GAT='::dna);
-- ERROR:  dna_make -> invalid input syntax for type dna: "GAT="
SELECT dna_length('2:1-3 GAT');
-- SELECT length('2:1-3 GAT'); -> ne fonctionne pas

SELECT substr('2:1001-1007 GATTACA'::dna, '2:1002-1004')



/* Création des tables OK */
CREATE TABLE species (
  id          smallint PRIMARY KEY,
  name        text NOT NULL,
  chromosomes text[] NOT NULL
);
CREATE TABLE individual (
  id      int PRIMARY KEY,
  species smallint NOT NULL REFERENCES species,
  grp     smallint NOT NULL        -- group 1 or 2 within the species
);
-- The letters as read, one row per copy of each chromosome.
CREATE TABLE raw_seq (
  ind_id  int NOT NULL REFERENCES individual,
  copy    smallint NOT NULL CHECK (copy IN (1, 2)),
  chrom   smallint NOT NULL,
  letters text NOT NULL
);


SELECT *
FROM species

SELECT *
FROM individual

SELECT *
FROM individual
WHERE species = 2

SELECT count(*)
FROM individual

SELECT *
FROM individual

SELECT *
FROM raw_seq

SELECT length(dna('2:1-3','GAT'));



----------------------
SELECT COUNT(*)/6 AS nb_elem
FROM raw_seq

(SELECT COUNT(*)
FROM raw_seq rs
WHERE rs.ind_id =119 and chrom = 1
GROUP BY letters)

(SELECT rs.ind_id, rs.ind_id, rs.letters
FROM raw_seq rs
WHERE rs.copy = 1)
EXCEPT
(SELECT rs.ind_id, rs.ind_id, rs.letters
FROM raw_seq rs
WHERE rs.copy = 2)

SELECT a.ind_id, a.letters
FROM (SELECT ind_id, chrom, letters FROM raw_seq WHERE copy = 1) AS a
JOIN (SELECT ind_id, chrom, letters FROM raw_seq WHERE copy = 2) AS b
  ON a.ind_id = b.ind_id AND a.chrom = b.chrom AND a.letters = b.letters;

SELECT *
FROM 
	(SELECT r1.ind_id,
	       r1.chrom,
	       (r1.letters = r2.letters) AS identiques
	FROM raw_seq r1
	JOIN raw_seq r2
	  ON r2.ind_id = r1.ind_id
	 AND r2.chrom  = r1.chrom
	 AND r2.copy   = 2
	WHERE r1.copy = 1
	ORDER BY r1.ind_id, r1.chrom)
WHERE identiques = true

---------------------- SOLUTION

SELECT *
FROM raw_seq

SELECT i.id, s.name, s.chromosomes
FROM species s, individual i
WHERE s.id = i.species

SELECT chrom(region::genomic_region), region::genomic_region
FROM string_to_table(trim(both '{}' from '{1:1-40000,2:1-30000,3:1-20000}'), ',') AS region;

SELECT s.id, s.name,
       chrom(r::genomic_region)  AS chrom,
       r::genomic_region         AS region
FROM species s,
     unnest(s.chromosomes) AS r;

------------- BEST response simplement en table
SELECT rq.ind_id, rq.copy, rq.chrom::smallint AS chrom, s.name, r::genomic_region AS region, dna(r::genomic_region, rq.letters)
FROM raw_seq rq
JOIN individual i ON i.id = rq.ind_id
JOIN species s    ON s.id = i.species
CROSS JOIN LATERAL unnest(s.chromosomes) AS r
WHERE chrom(r::genomic_region) = rq.chrom::smallint
  AND ("end"(r::genomic_region) - start(r::genomic_region) + 1) = length(rq.letters)
ORDER BY rq.ind_id, rq.chrom, rq.copy;
--------------------------------- VERSION FINALE
INSERT INTO individual_seq (ind_id, copy, seq)
SELECT rq.ind_id, rq.copy::smallint, dna(reg::genomic_region, rq.letters)
FROM raw_seq rq
JOIN individual i ON i.id = rq.ind_id
JOIN species s    ON s.id = i.species
CROSS JOIN LATERAL unnest(s.chromosomes) AS reg
WHERE chrom(reg::genomic_region) = rq.chrom::smallint
  AND ("end"(reg::genomic_region) - start(reg::genomic_region) + 1) = length(rq.letters)
ORDER BY rq.ind_id, rq.chrom, rq.copy;
--------------------------------------------------------------------------------------
DROP TABLE individual_seq

SELECT *
FROM individual_seq

----------------old version
SELECT sol_all.ind_id, sol_all.chrom, sol_all.copy, sol_all.name, reg.region, ("end"(reg.region)-start(reg.region)+1) = length(sol_all.letters) AS valid, sol_all.letters-- dna(reg.region, sol_all.letters)
FROM
(
	SELECT chrom(region::genomic_region), region::genomic_region
	FROM string_to_table(trim(both '{}' from '{1:1-40000,2:1-30000,3:1-20000}'), ',') AS region
) AS reg
JOIN
(
	SELECT rq.ind_id, rq.copy, rq.chrom::smallint, s_i.name, s_i.chromosomes, rq.letters--, length('2:1-4 GAT'::dna)
	FROM 
		(
		SELECT *
		FROM raw_seq
		) AS rq
	JOIN
		(
		SELECT i.id, s.name, s.chromosomes
		FROM species s, individual i
		WHERE s.id = i.species
		) AS s_i
	ON rq.ind_id = s_i.id
) AS sol_all
ON sol_all.chrom = reg.chrom
ORDER BY sol_all.ind_id, sol_all.chrom, sol_all.copy


SELECT rq.chrom::smallint, count(*)
FROM raw_seq rq
GROUP BY rq.chrom
ORDER BY rq.chrom;


----------------------


/* Création des tables OK*/

CREATE TABLE individual_seq (
  ind_id int NOT NULL REFERENCES individual,
  copy   smallint NOT NULL CHECK (copy IN (1, 2)),
  seq    dna NOT NULL
);
-- One row per (species, chromosome).
CREATE TABLE reference_seq (
  species smallint NOT NULL REFERENCES species,
  seq     dna NOT NULL
);
-- One row per (individual, chromosome).
CREATE TABLE individual_genotype (
  ind_id int NOT NULL REFERENCES individual,
  gt     genotype NOT NULL
);

SELECT *
FROM individual_seq

SELECT *
FROM reference_seq

SELECT *
FROM individual_genotype




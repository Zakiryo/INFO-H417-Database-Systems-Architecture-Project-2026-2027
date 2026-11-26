/* Test 1 */

/* Test access db */
SELECT *
FROM rental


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

/* Chargement des tables KO -> ne marche pas car les types dna et genotype n'existent pas */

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






/* Test 1 */

/* Test access db */
SELECT *
FROM rental


CREATE EXTENSION popgen;

/* Test chrom - start - end */

SELECT chrom('2:1000-2000');
SELECT "start"('2:1000-2000');
SELECT "end"('2:1000-2000');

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






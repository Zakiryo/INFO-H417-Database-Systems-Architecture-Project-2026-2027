/******************************************************************************
 * Build the individual_sequence table from the raw_seq table
 ******************************************************************************/

TRUNCATE individual_seq;

INSERT INTO individual_seq (ind_id, copy, seq)
SELECT r.ind_id, r.copy, dna(s.chromosomes[r.chrom]::genomic_region, r.letters)
FROM raw_seq r
JOIN individual i ON i.id = r.ind_id
JOIN species s ON s.id = i.species;

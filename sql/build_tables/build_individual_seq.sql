/******************************************************************************
 * Build the individual_sequence table from the raw_seq table
 ******************************************************************************/

INSERT INTO individual_seq (ind_id, copy, seq)
SELECT rq.ind_id, rq.copy, dna(reg::genomic_region, rq.letters)
FROM raw_seq rq
JOIN individual i ON i.id = rq.ind_id
JOIN species s    ON s.id = i.species
LEFT JOIN LATERAL unnest(s.chromosomes) AS reg ON chrom(reg::genomic_region) = rq.chrom;

/******************************************************************************
 * Build the reference_seq table from the raw_seq table
 ******************************************************************************/

INSERT INTO reference_seq (species, seq)
SELECT i.species,reference(seq)
FROM individual_seq iq
    JOIN individual i ON i.id = iq.ind_id
    JOIN species s ON i.species = s.id
group by i.species, chrom(region(seq));

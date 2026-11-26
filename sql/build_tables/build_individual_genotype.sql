/******************************************************************************
 * Build the individual_genotype table from the individual_seq and reference_seq tables
 ******************************************************************************/

INSERT INTO individual_genotype (ind_id, gt)
SELECT c1.ind_id, genotype(c1.seq, c2.seq, ref.seq)
FROM individual_seq c1
    JOIN individual_seq c2 ON c2.ind_id = c1.ind_id AND c2.copy = 2 AND region(c2.seq) = region(c1.seq)
    JOIN individual i ON i.id = c1.ind_id
    JOIN reference_seq ref ON ref.species = i.species AND region(ref.seq) = region(c1.seq)
WHERE c1.copy = 1;

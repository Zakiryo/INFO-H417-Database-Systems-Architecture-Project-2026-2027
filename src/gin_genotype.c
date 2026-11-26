#include "postgres.h"
#include "access/gin.h"
#include "fmgr.h"
#include "utils/builtins.h"
#include "utils/memutils.h"
#include "infoh417-project.h"

/*
 * GIN key format (stored as bigint):
 *
 *   63                         32 31                         1 0
 *  +----------------------------+-----------------------------+-+
 *  |       chromosome (32)      |       position (31)         |v|
 *  +----------------------------+-----------------------------+-+
 *
 * v is 0 for genotype value 1 and 1 for genotype value 2.
 *
 * Encoding chromosome, absolute position and genotype value in
 * one key prevents matches across chromosomes or positions.
 */
static inline int64
make_genotype_gin_key(int32 chrom, int32 position, uint32 value) {
    uint64 key;
    Assert(chrom > 0);
    Assert(position > 0);
    Assert(value == 1 || value == 2);
    key = ((uint64) (uint32) chrom << 32) |
          ((uint64) (uint32) position << 1) |
          (uint64) (value == 2);
    return (int64) key;
}

/*
 * Count the indexed keys without expanding the run-length encoded genotype.
 * Since we index only 1s and 2s, and not 0s and ?s, we only count 1s and 2s. 
 */
static int32
count_mutation_keys(const genotype *g) {
    int64 count = 0;
    int32 i;
    for (i = 0; i < g->nruns; i++)
    {
        if (g->runs[i].value == 1 || g->runs[i].value == 2)
            count += g->runs[i].length;
    }
    if (count > PG_INT32_MAX ||
        (Size) count > MaxAllocSize / sizeof(Datum))
        ereport(ERROR,
                (errcode(ERRCODE_PROGRAM_LIMIT_EXCEEDED),
                 errmsg("too many genotype keys for a GIN index")));
    return (int32) count;
}


/******************************************************************************
 * extractValue function needed for a GIN index
 * Extract the keys from a genotype being inserted into the index.
 * We only index values 1 and 2, values 0 and ? are deliberately omitted.
 ******************************************************************************/

PG_FUNCTION_INFO_V1(gin_extract_value_genotype);
Datum gin_extract_value_genotype(PG_FUNCTION_ARGS) {

    genotype *g = PG_GETARG_GENOTYPE_P(0);
    int32 *nkeys = (int32 *) PG_GETARG_POINTER(1);
    bool **nullFlags = (bool **) PG_GETARG_POINTER(2);
    Datum *entries;
    int32 count;
    int32 n = 0;
    int64 position = g->region.start_position;
    int32 i;
    *nullFlags = NULL;
    count = count_mutation_keys(g);
    *nkeys = count;

    // count == 0 means no key to store
    if (count == 0)
        PG_RETURN_POINTER(NULL);

    entries = (Datum *) palloc(sizeof(Datum) * count);

    // Browse the RLE runs, ie the compressed form of the input (00011 -> (0,3),(1,2)).
    for (i = 0; i < g->nruns; i++) {
        uint32 value = g->runs[i].value;
        uint32 run_length = g->runs[i].length;
        uint32 j;
        if (value == 1 || value == 2) {
            for (j = 0; j < run_length; j++) {
                // for each uncompressed 1 or 2 value, make a key
                int64 key = make_genotype_gin_key(
                    g->region.chrom_number,
                    (int32) (position + j),
                    value
                );
                entries[n++] = Int64GetDatum(key);
            }
        }
        position += run_length;
    }
    Assert(n == count);
    PG_RETURN_POINTER(entries);
}


/******************************************************************************
 * extractQuery function needed for a GIN index
 * Extract the mandatory keys from the pattern on the right side of the @> operator.
 ******************************************************************************/

PG_FUNCTION_INFO_V1(gin_extract_query_genotype);
Datum gin_extract_query_genotype(PG_FUNCTION_ARGS) {

    genotype *pattern = PG_GETARG_GENOTYPE_P(0);
    int32 *nkeys = (int32 *) PG_GETARG_POINTER(1);
    bool **pmatch = (bool **) PG_GETARG_POINTER(3);
    Pointer **extra_data = (Pointer **) PG_GETARG_POINTER(4);
    bool **nullFlags = (bool **) PG_GETARG_POINTER(5);
    int32 *searchMode = (int32 *) PG_GETARG_POINTER(6);
    Datum *entries;
    int32 count;
    int32 n = 0;
    int64 position = pattern->region.start_position;
    int32 i;
    *pmatch = NULL;
    *extra_data = NULL;
    *nullFlags = NULL;
    count = count_mutation_keys(pattern);
    *nkeys = count;

    /*
     * If we search for a pattern with only 0 and ?, this doesn't generate key
     * Thus, we need to search everything since we don't have keys to help us
     */
    if (count == 0) {
        *searchMode = GIN_SEARCH_MODE_ALL;
        PG_RETURN_POINTER(NULL);
    }

    *searchMode = GIN_SEARCH_MODE_DEFAULT;
    entries = (Datum *) palloc(sizeof(Datum) * count);
    for (i = 0; i < pattern->nruns; i++) {
        uint32 value = pattern->runs[i].value;
        uint32 run_length = pattern->runs[i].length;
        uint32 j;

        if (value == 1 || value == 2) {
            for (j = 0; j < run_length; j++) {
                int64 key = make_genotype_gin_key(
                    pattern->region.chrom_number,
                    (int32) (position + j),
                    value
                );
                entries[n++] = Int64GetDatum(key);
            }
        }
        position += run_length;
    }

    Assert(n == count);
    PG_RETURN_POINTER(entries);
}


/******************************************************************************
 * consistent function needed for a GIN index
 * Determine whether an indexed genotype is a possible match.
 ******************************************************************************/

PG_FUNCTION_INFO_V1(gin_consistent_genotype);
Datum gin_consistent_genotype(PG_FUNCTION_ARGS) {

    bool *check = (bool *) PG_GETARG_POINTER(0);
    int32 nkeys = PG_GETARG_INT32(3);
    bool *recheck = (bool *) PG_GETARG_POINTER(5);
    int32 i;

    // We always need to recheck the original operator.
    *recheck = true;

    // Every mandatory mutation must be present.
    for (i = 0; i < nkeys; i++) {
        if (!check[i])
            PG_RETURN_BOOL(false);
    }

    PG_RETURN_BOOL(true);
}
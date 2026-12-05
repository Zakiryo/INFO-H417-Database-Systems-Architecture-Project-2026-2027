#include "infoh417-project.h"
#include "utils/memutils.h"

//Creation of struct for the step
typedef struct
{
    int64 count_A;
    int64 count_C;
    int64 count_G;
    int64 count_T;
    int64 count_N;
} LetterCounter;

typedef struct
{
    int64 n;
    genomic_region region;
    LetterCounter counters[];
} ReferenceState;


static int64 region_length(genomic_region region){
    return (int64)region.end_position - (int64)region.start_position + 1;
}

static Size reference_state_size(genomic_region region)
{
    int64 len = region_length(region);

    if (region.chrom_number < 1 || region.start_position < 1 ||
        len <= 0 || (uint64)len > (MaxAllocSize - sizeof(ReferenceState)) / sizeof(LetterCounter))
        ereport(ERROR, (errcode(ERRCODE_PROGRAM_LIMIT_EXCEEDED),
                        errmsg("reference region is too large for aggregate state")));

    return sizeof(ReferenceState) + sizeof(LetterCounter) * (Size)len;
}

static ReferenceState *reference_state_new(MemoryContext context, genomic_region region)
{
    ReferenceState *rs = MemoryContextAllocZero(context, reference_state_size(region));
    rs->region = region;
    return rs;
}


//  the reference transition function
PG_FUNCTION_INFO_V1(reference_trans);
Datum reference_trans(PG_FUNCTION_ARGS)
{
    MemoryContext aggctx;
    ReferenceState *rs;
    int64 len;
    if (!AggCheckCallContext(fcinfo, &aggctx))
        elog(ERROR, "called outside an aggregate");

    
    if (PG_ARGISNULL(0) && PG_ARGISNULL(1)) /* we should initialize the state but we have no dna to take the region from */
        PG_RETURN_NULL();

    if (PG_ARGISNULL(0)){
            dna *d = PG_GETARG_DNA_P(1);
        rs = reference_state_new(aggctx, d->region);
    }
    else
        rs = (ReferenceState *) PG_GETARG_POINTER(0);

    if (!PG_ARGISNULL(1)) { 
        dna *d = PG_GETARG_DNA_P(1);
        if (!genomic_region_equal(&d->region,&rs->region)){
            ereport(ERROR, (errcode(ERRCODE_INVALID_PARAMETER_VALUE),
                        errmsg("all the DNAs must cover the same region")));
        }
        
        rs->n++;
        len = region_length(d->region);
        for (int64 i =0; i<len;i++){
            switch (d->seq[i]) {
                case 'A':
                    rs->counters[i].count_A++;
                    break;
                case 'C':
                    rs->counters[i].count_C++;
                    break;
                case 'G':
                    rs->counters[i].count_G++;
                    break;
                case 'T':
                    rs->counters[i].count_T++;
                    break;
                case 'N':
                    rs->counters[i].count_N++;
                }
        }
    }
    PG_RETURN_POINTER(rs); 
}

PG_FUNCTION_INFO_V1(reference_combine);
Datum reference_combine(PG_FUNCTION_ARGS)
{
    MemoryContext aggctx;
    ReferenceState *state1, *state2;
    int64 len;

    if (!AggCheckCallContext(fcinfo, &aggctx))
        elog(ERROR, "called outside an aggregate");

    if (PG_ARGISNULL(1))
    {
        if (PG_ARGISNULL(0))
            PG_RETURN_NULL();
        PG_RETURN_POINTER(PG_GETARG_POINTER(0));
    }

    state2 = (ReferenceState *)PG_GETARG_POINTER(1);
    if (PG_ARGISNULL(0))
    {
        state1 = reference_state_new(aggctx, state2->region);
        memcpy(state1, state2, reference_state_size(state2->region));
        PG_RETURN_POINTER(state1);
    }

    state1 = (ReferenceState *)PG_GETARG_POINTER(0);
    if (!genomic_region_equal(&state1->region, &state2->region))
        ereport(ERROR, (errcode(ERRCODE_INVALID_PARAMETER_VALUE),
                        errmsg("all the DNAs must cover the same region")));

    len = region_length(state1->region);
    state1->n += state2->n;
    for (int64 i = 0; i < len; i++)
    {
        state1->counters[i].count_A += state2->counters[i].count_A;
        state1->counters[i].count_C += state2->counters[i].count_C;
        state1->counters[i].count_G += state2->counters[i].count_G;
        state1->counters[i].count_T += state2->counters[i].count_T;
        state1->counters[i].count_N += state2->counters[i].count_N;
    }

    PG_RETURN_POINTER(state1);
}

PG_FUNCTION_INFO_V1(reference_serialize);
Datum reference_serialize(PG_FUNCTION_ARGS)
{
    ReferenceState *state = (ReferenceState *)PG_GETARG_POINTER(0);
    Size state_size = reference_state_size(state->region);
    bytea *result;

    if (state_size > MaxAllocSize - VARHDRSZ)
        ereport(ERROR, (errcode(ERRCODE_PROGRAM_LIMIT_EXCEEDED),
                        errmsg("reference aggregate state is too large to serialize")));

    result = (bytea *)palloc(VARHDRSZ + state_size);
    SET_VARSIZE(result, VARHDRSZ + state_size);
    memcpy(VARDATA(result), state, state_size);
    PG_RETURN_BYTEA_P(result);
}

PG_FUNCTION_INFO_V1(reference_deserialize);
Datum reference_deserialize(PG_FUNCTION_ARGS)
{
    MemoryContext aggctx;
    bytea *bytes = PG_GETARG_BYTEA_PP(0);
    ReferenceState header;
    ReferenceState *state;
    Size state_size;

    if (!AggCheckCallContext(fcinfo, &aggctx))
        elog(ERROR, "called outside an aggregate");

    if (VARSIZE_ANY_EXHDR(bytes) < sizeof(ReferenceState))
        ereport(ERROR, (errcode(ERRCODE_INVALID_BINARY_REPRESENTATION),
                        errmsg("invalid serialized reference aggregate state")));

    memcpy(&header, VARDATA_ANY(bytes), sizeof(ReferenceState));
    state_size = reference_state_size(header.region);
    if (VARSIZE_ANY_EXHDR(bytes) != state_size)
        ereport(ERROR, (errcode(ERRCODE_INVALID_BINARY_REPRESENTATION),
                        errmsg("invalid serialized reference aggregate state")));

    state = MemoryContextAlloc(aggctx, state_size);
    memcpy(state, VARDATA_ANY(bytes), state_size);
    PG_RETURN_POINTER(state);
}


PG_FUNCTION_INFO_V1(reference_final);
Datum
reference_final(PG_FUNCTION_ARGS)
{
    ReferenceState *rs;
    int64 len;
    int64 n;
    int64 i;
    char *seq;

    if (PG_ARGISNULL(0)) 
        PG_RETURN_NULL();

    rs = (ReferenceState *) PG_GETARG_POINTER(0);
    n = rs->n;
    if (rs->n == 0) 
        PG_RETURN_NULL();
    len = region_length(rs->region);
    seq = palloc0((Size) len + 1);
    for (i =0; i<len;i++){
        LetterCounter lc = rs->counters[i];
        char resChar = 'N';
        int64 max_occur = 0;
        if (lc.count_A>max_occur){
            max_occur=lc.count_A;
            resChar = 'A';
        }
        if (lc.count_C>max_occur){
            max_occur=lc.count_C;
            resChar = 'C';
        }
        if (lc.count_G>max_occur){
            max_occur=lc.count_G;
            resChar = 'G';
        }
        if (lc.count_T>max_occur){
            max_occur=lc.count_T;
            resChar = 'T';
        }
        if (lc.count_N==n){
            max_occur=lc.count_N;
            resChar = 'N';
        }
        seq[i] = resChar;

    }
    seq[len]='\0';

    PG_RETURN_DNA_P ( dna_make(rs->region, seq));
}

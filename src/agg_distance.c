#include "infoh417-project.h"

typedef struct
{
    int64 sum;   /* sum of |g1 - g2| over the positions known in both genotypes */
    int64 count; /* number of positions known in both genotypes */
} distance_state;

/* create an empty state in the memory of the aggregate */
static distance_state *distance_state_new(FunctionCallInfo fcinfo)
{
    MemoryContext aggctx;

    if (!AggCheckCallContext(fcinfo, &aggctx)) /* check if the function is called by an aggregate */
        ereport(ERROR, (errcode(ERRCODE_FEATURE_NOT_SUPPORTED),
                        errmsg("called outside an aggregate")));

    return MemoryContextAllocZero(aggctx, sizeof(distance_state));
}

/******************************************************************************
 * Transition
 ******************************************************************************/

PG_FUNCTION_INFO_V1(distance_transition);
Datum distance_transition(PG_FUNCTION_ARGS)
{
    distance_state *state;
    genotype *g1, *g2;
    int32 end1, end2;    /* last position of the current run of g1 and g2 */
    int32 i1 = 0, i2 = 0; /* index of the current run of g1 and g2 */
    int32 pos, end, v1, v2;

    /* first row : create the initial NULL state */
    if (PG_ARGISNULL(0))
        state = distance_state_new(fcinfo);
    else /* or get the current one */
        state = (distance_state *)PG_GETARG_POINTER(0);

    /* a row with a NULL genotype is ignored */
    if (PG_ARGISNULL(1) || PG_ARGISNULL(2))
        PG_RETURN_POINTER(state);

    g1 = PG_GETARG_GENOTYPE_P(1);
    g2 = PG_GETARG_GENOTYPE_P(2);

    if (!genomic_region_equal(&g1->region, &g2->region))
        ereport(ERROR, (errcode(ERRCODE_INVALID_PARAMETER_VALUE),
                        errmsg("the two genotypes must cover the same region")));

    pos = g1->region.start_position;
    end1 = pos + g1->runs[0].length - 1;
    end2 = pos + g2->runs[0].length - 1;

    /* browse the runs of both genotypes together, each step is a part where the two current runs overlap */
    for (;;)
    {
        end = Min(end1, end2);
        v1 = g1->runs[i1].value;
        v2 = g2->runs[i2].value;

        if (v1 != 3 && v2 != 3) /* skip the positions with a '?' */
        {
            /* Update the state */
            state->sum += (int64)abs(v1 - v2) * (end - pos + 1);
            state->count += end - pos + 1;
        }

        /* stop if we've reached the end */
        if (end == g1->region.end_position)
            break;

        pos = end + 1;
        if (end1 == end)
            end1 += g1->runs[++i1].length;
        if (end2 == end)
            end2 += g2->runs[++i2].length;
    }

    PG_RETURN_POINTER(state);
}

/******************************************************************************
 * Combine
 ******************************************************************************/

PG_FUNCTION_INFO_V1(distance_combine);
Datum distance_combine(PG_FUNCTION_ARGS)
{
    distance_state *state1, *state2;

    if (PG_ARGISNULL(1)) /* nothing to add */
    {
        if (PG_ARGISNULL(0))
            PG_RETURN_NULL();
        PG_RETURN_POINTER(PG_GETARG_POINTER(0));
    }

    state2 = (distance_state *)PG_GETARG_POINTER(1);
    if (PG_ARGISNULL(0)) /* first one: copy into the memory of the aggregate */
    {
        state1 = distance_state_new(fcinfo);
        *state1 = *state2;
        PG_RETURN_POINTER(state1);
    }

    state1 = (distance_state *)PG_GETARG_POINTER(0); /* if both, combine into state1 */
    state1->sum += state2->sum;
    state1->count += state2->count;
    PG_RETURN_POINTER(state1);
}

/******************************************************************************
 * Serialize / deserialize
 * -> Required because our state is "internal" and we want parallelism
 ******************************************************************************/

PG_FUNCTION_INFO_V1(distance_serialize);
Datum distance_serialize(PG_FUNCTION_ARGS)
{
    distance_state *state = (distance_state *)PG_GETARG_POINTER(0);
    bytea *result = (bytea *)palloc(VARHDRSZ + sizeof(distance_state)); /* header + distance_state */
    SET_VARSIZE(result, VARHDRSZ + sizeof(distance_state)); /* write the total size of the header */
    memcpy(VARDATA(result), state, sizeof(distance_state));
    PG_RETURN_BYTEA_P(result);
}

PG_FUNCTION_INFO_V1(distance_deserialize);
Datum distance_deserialize(PG_FUNCTION_ARGS)
{
    bytea *bytes = PG_GETARG_BYTEA_PP(0);
    distance_state *state = distance_state_new(fcinfo);
    memcpy(state, VARDATA_ANY(bytes), sizeof(distance_state)); /* reconstruct the state from bytes */
    PG_RETURN_POINTER(state);
}

/******************************************************************************
 * Final
 ******************************************************************************/

PG_FUNCTION_INFO_V1(distance_final);
Datum distance_final(PG_FUNCTION_ARGS)
{
    distance_state *state = PG_ARGISNULL(0) ? NULL : (distance_state *)PG_GETARG_POINTER(0);

    if (state == NULL || state->count == 0)
        PG_RETURN_NULL();

    PG_RETURN_FLOAT8((float8)state->sum / (2.0 * state->count));
}

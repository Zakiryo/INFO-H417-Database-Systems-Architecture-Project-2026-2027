#include "infoh417-project.h"
#include "funcapi.h"

static genotype *genotype_make(const genomic_region *region, const genotype_run *runs, int32 nruns)
{
    Size size = offsetof(genotype, runs) + nruns * sizeof(genotype_run);
    genotype *g;
    g = palloc0(size);
    SET_VARSIZE(g, size); /* write the length on the header */
    g->region = *region;
    g->nruns = nruns;
    memcpy(g->runs, runs, nruns * sizeof(genotype_run)); /* copy the runs */
    return g;
}

/******************************************************************************
 * Parsing
 ******************************************************************************/

genotype *genotype_parse(const char *str)
{
    const char *space = strchr(str, ' ');
    const char *letters;
    genomic_region *region;
    genotype_run *runs;
    int32 length, nruns = 0, char_read = 0, i;

    /* seperate the region and the genotype part */
    if (space == NULL)
        ereport(ERROR, (errcode(ERRCODE_INVALID_TEXT_REPRESENTATION),
                        errmsg("invalid input syntax for type genotype")));

    region = genomic_region_parse(pnstrdup(str, space - str)); /* get the region part only and convert to string */
    letters = space + 1;                                       /* get the genotype part only */
    length = region->end_position - region->start_position + 1;

    /* read only '0,1,2,?' characters and verify the syntax and the length */
    sscanf(letters, "%*[012?]%n", &char_read);
    if (char_read != strlen(letters))
        ereport(ERROR, (errcode(ERRCODE_INVALID_TEXT_REPRESENTATION),
                        errmsg("invalid input syntax for type genotype")));

    /* check if there is one value per position */
    if (char_read != length)
        ereport(ERROR, (errcode(ERRCODE_INVALID_PARAMETER_VALUE),
                        errmsg("genotype must have one value per position of its region")));

    /* construct the runs */
    runs = palloc(length * sizeof(genotype_run));
    for (i = 0; i < length; i++)
    {
        int32 value = (letters[i] == '?') ? 3 : letters[i] - '0'; /* store '?' as 3 */

        /* check if we need to create a new run or increment the actual one */
        if (nruns > 0 && runs[nruns - 1].value == value)
            runs[nruns - 1].length++;
        else
        {
            runs[nruns].value = value;
            runs[nruns].length = 1;
            nruns++;
        }
    }

    return genotype_make(region, runs, nruns);
}

char *genotype_to_str(const genotype *g)
{
    int32 length = g->region.end_position - g->region.start_position + 1;
    char *gen_values = palloc(length + 1);
    char *p = gen_values;
    int32 i, j;

    /* Browse each gen of each run to create the final string */
    for (i = 0; i < g->nruns; i++)
        for (j = 0; j < g->runs[i].length; j++)
            *p++ = (g->runs[i].value == 3) ? '?' : '0' + g->runs[i].value;
    *p = '\0';

    return psprintf("%s %s", genomic_region_to_str(&g->region), gen_values);
}

/******************************************************************************
 * Input/Output
 ******************************************************************************/

PG_FUNCTION_INFO_V1(genotype_in);
Datum genotype_in(PG_FUNCTION_ARGS)
{
    char *str = PG_GETARG_CSTRING(0);
    PG_RETURN_GENOTYPE_P(genotype_parse(str));
}

PG_FUNCTION_INFO_V1(genotype_out);
Datum genotype_out(PG_FUNCTION_ARGS)
{
    genotype *g = PG_GETARG_GENOTYPE_P(0);
    char *result = genotype_to_str(g);
    PG_RETURN_CSTRING(result);
}

/******************************************************************************
 * Functions
 ******************************************************************************/

PG_FUNCTION_INFO_V1(genotype_region);
Datum genotype_region(PG_FUNCTION_ARGS)
{
    genotype *g = PG_GETARG_GENOTYPE_P(0);
    genomic_region *result = palloc(sizeof(genomic_region));
    *result = g->region;
    PG_RETURN_GENOMIC_REGION_P(result);
}

PG_FUNCTION_INFO_V1(genotype_length);
Datum genotype_length(PG_FUNCTION_ARGS)
{
    genotype *g = PG_GETARG_GENOTYPE_P(0);
    PG_RETURN_INT32(g->region.end_position - g->region.start_position + 1);
}

PG_FUNCTION_INFO_V1(genotype_get);
Datum genotype_get(PG_FUNCTION_ARGS)
{
    genotype *g = PG_GETARG_GENOTYPE_P(0);
    int32 pos = PG_GETARG_INT32(1);
    int32 start_of_current_run = g->region.start_position;
    int32 i;

    if (pos < g->region.start_position || pos > g->region.end_position)
        ereport(ERROR, (errcode(ERRCODE_ARRAY_SUBSCRIPT_ERROR),
                        errmsg("this position is outside the region of the genotype")));

    /* browse all the runs from 1 to the requested position and return the value */
    for (i = 0; i < g->nruns; i++)
    {
        if (pos < start_of_current_run + g->runs[i].length) /* search for the run containing pos */
        {
            if (g->runs[i].value == 3) /* for '?' cases */
                PG_RETURN_NULL();
            PG_RETURN_INT16(g->runs[i].value);
        }
        start_of_current_run += g->runs[i].length;
    }

    PG_RETURN_NULL(); /* never reached, to avoid compilation warning */
}

PG_FUNCTION_INFO_V1(genotype_substr);
Datum genotype_substr(PG_FUNCTION_ARGS)
{
    genotype *g = PG_GETARG_GENOTYPE_P(0);
    genomic_region *r = PG_GETARG_GENOMIC_REGION_P(1);
    genotype_run *runs = palloc(g->nruns * sizeof(genotype_run));
    int32 nruns = 0;
    int32 start_of_current_run = g->region.start_position;
    int32 i;

    if (!genomic_region_includes(&g->region, r))
        ereport(ERROR, (errcode(ERRCODE_INVALID_PARAMETER_VALUE),
                        errmsg("region must be contained in the region of the genotype")));

    /* browse all the runs to find the ones belonging the region */
    for (i = 0; i < g->nruns; i++)
    {
        int32 start_pos = Max(start_of_current_run, r->start_position);
        int32 end_pos = Min(start_of_current_run + g->runs[i].length - 1, r->end_position);

        /* if the visited run belong the region, we copy it */
        if (start_pos <= end_pos)
        {
            runs[nruns].value = g->runs[i].value;
            runs[nruns].length = end_pos - start_pos + 1;
            nruns++;
        }
        start_of_current_run += g->runs[i].length;
    }

    PG_RETURN_GENOTYPE_P(genotype_make(r, runs, nruns));
}

PG_FUNCTION_INFO_V1(genotype_counts);
Datum genotype_counts(PG_FUNCTION_ARGS)
{
    genotype *g = PG_GETARG_GENOTYPE_P(0);
    int32 n[4] = {0};
    Datum values[4];
    bool nulls[4] = {false}; /* declare that any column is null */
    TupleDesc tupdesc;       /* will contain the return row's schema */
    int32 i;

    for (i = 0; i < g->nruns; i++)
        n[g->runs[i].value] += g->runs[i].length; /* counting each values */

    get_call_result_type(fcinfo, NULL, &tupdesc); /* get the return row's schema*/
    tupdesc = BlessTupleDesc(tupdesc);

    for (i = 0; i < 4; i++)
        values[i] = Int32GetDatum(n[i]); /* convert int32 to Datum */

    PG_RETURN_DATUM(HeapTupleGetDatum(heap_form_tuple(tupdesc, values, nulls)));
}

PG_FUNCTION_INFO_V1(genotype_build);
Datum genotype_build(PG_FUNCTION_ARGS)
{
    dna *c1 = PG_GETARG_DNA_P(0);
    dna *c2 = PG_GETARG_DNA_P(1);
    dna *ref = PG_GETARG_DNA_P(2);
    genotype_run *runs;
    int32 length;
    int32 nruns = 0;
    int32 i;

    if (!genomic_region_equal(&c1->region, &ref->region) ||
        !genomic_region_equal(&c2->region, &ref->region))
        ereport(ERROR, (errcode(ERRCODE_INVALID_PARAMETER_VALUE),
                        errmsg("the two copies and the reference must cover the same region")));

    length = ref->region.end_position - ref->region.start_position + 1;
    runs = palloc(length * sizeof(genotype_run));
    for (i = 0; i < length; i++)
    {
        int32 value;

        /* "?" if one of the copies could not be read, else the number of copies different from the reference */
        if (c1->seq[i] == 'N' || c2->seq[i] == 'N')
            value = 3;
        else
            value = (c1->seq[i] != ref->seq[i]) + (c2->seq[i] != ref->seq[i]);

        /* check if we need to create a new run or increment the actual on */
        if (nruns > 0 && runs[nruns - 1].value == value)
            runs[nruns - 1].length++;
        else
        {
            runs[nruns].value = value;
            runs[nruns].length = 1;
            nruns++;
        }
    }

    PG_RETURN_GENOTYPE_P(genotype_make(&ref->region, runs, nruns));
}

/******************************************************************************
 * Operators
 ******************************************************************************/

PG_FUNCTION_INFO_V1(genotype_contains);
Datum genotype_contains(PG_FUNCTION_ARGS)
{
    genotype *g = PG_GETARG_GENOTYPE_P(0);
    genotype *p = PG_GETARG_GENOTYPE_P(1);
    int32 g_end = g->region.start_position + g->runs[0].length - 1; /* last position of the current run of g and p */
    int32 p_end = p->region.start_position + p->runs[0].length - 1;
    int32 gi = 0; /* index of the current run of g and p */
    int32 pi = 0;
    int32 end;

    /* if the p region is not contained in g, the pattern doesn't match */
    if (!genomic_region_includes(&g->region, &p->region))
        PG_RETURN_BOOL(false);

    /* skip the runs of g that end before the start of p */
    while (g_end < p->region.start_position)
    {
        ++gi;
        g_end += g->runs[gi].length;
    }

    for (;;)
    {
        /* check the current run for false values */
        if (p->runs[pi].value != 3 && p->runs[pi].value != g->runs[gi].value)
            PG_RETURN_BOOL(false);

        end = Min(g_end, p_end);           /* search first of the two ends */
        if (end == p->region.end_position) /* check if the whole region of p has been compared */
            PG_RETURN_BOOL(true);

        /* if not, move to the next run */
        g_end = g_end == end ? g_end + g->runs[++gi].length : g_end;
        p_end = p_end == end ? p_end + p->runs[++pi].length : p_end;
    }
}

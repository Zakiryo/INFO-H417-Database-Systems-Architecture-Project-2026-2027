#include "popgen.h"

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

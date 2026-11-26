#include "infoh417-project.h"

static bool
is_valid_chars(const char *dna_str)
{
    return dna_str[strspn(dna_str, "ACGTNacgtn")] == '\0'; // strspn counts the leading characters that are all in the accepted set
}

dna * dna_make(genomic_region gr, const char *dna_str)
{
    size_t len;
    size_t expected;
    size_t size;
    size_t i;
    dna *r;

    len = strlen(dna_str);                                      // number of letters
    expected = (size_t)gr.end_position - gr.start_position + 1; // number of positions of the region

    if (len != expected)
        ereport(ERROR,
                (errcode(ERRCODE_INVALID_PARAMETER_VALUE),
                 errmsg("sequence length (%zu) does not match region length (%zu)",
                        len, expected)));
    else
    {
        if (!is_valid_chars(dna_str))
            ereport(ERROR,
                    (errcode(ERRCODE_INVALID_TEXT_REPRESENTATION),
                     errmsg("invalid input syntax for type dna: \"%s\"", dna_str),
                     errdetail("Letters must be A, C, G, T or N.")));
    }

    size = offsetof(dna, seq) + len + 1;
    r = (dna *)palloc0(size);
    SET_VARSIZE(r, size);
    r->region = gr;
    memcpy(r->seq, dna_str, len + 1);
    for (i = 0; i < len; i++)
        r->seq[i] = pg_toupper((unsigned char)r->seq[i]);
    return r;
}

/******************************************************************************
 * Parsing
 ******************************************************************************/

static dna *
dna_parse(const char *dna_str)
{
    const char *seq = strchr(dna_str, ' ');
    char *region_str;
    genomic_region *gr;
    dna *result;

    if (seq == NULL)
        ereport(ERROR,
                (errcode(ERRCODE_INVALID_TEXT_REPRESENTATION),
                 errmsg("invalid input syntax for type dna: \"%s\"", dna_str)));

    region_str = pnstrdup(dna_str, seq - dna_str);
    gr = genomic_region_parse(region_str);

    while (*seq == ' ')
        seq++;

    result = dna_make(*gr, seq);
    pfree(region_str);
    pfree(gr);

    return result;
}

/******************************************************************************
 * Input/Output
 ******************************************************************************/

PG_FUNCTION_INFO_V1(dna_in);
Datum dna_in(PG_FUNCTION_ARGS)
{
    PG_RETURN_DNA_P(dna_parse(PG_GETARG_CSTRING(0)));
}

PG_FUNCTION_INFO_V1(dna_constructor);
Datum dna_constructor(PG_FUNCTION_ARGS)
{
    char *region_str;
    char *seq_str;
    genomic_region *gr;
    dna *r;

    region_str = text_to_cstring(PG_GETARG_TEXT_PP(0));
    seq_str = text_to_cstring(PG_GETARG_TEXT_PP(1));

    gr = genomic_region_parse(region_str);
    r = dna_make(*gr, seq_str);

    pfree(gr);
    PG_RETURN_DNA_P(r);
}

PG_FUNCTION_INFO_V1(dna_out);
Datum dna_out(PG_FUNCTION_ARGS)
{
    dna *d = (dna *)PG_GETARG_VARLENA_P(0);

    char *result = psprintf("%s %s", genomic_region_to_str(&d->region), d->seq);
    PG_RETURN_CSTRING(result);
}

PG_FUNCTION_INFO_V1(dna_constructor_region);
Datum dna_constructor_region(PG_FUNCTION_ARGS)
{
    genomic_region *gr = PG_GETARG_GENOMIC_REGION_P(0);
    char *seq_str = text_to_cstring(PG_GETARG_TEXT_PP(1));

    PG_RETURN_DNA_P(dna_make(*gr, seq_str));
}

/******************************************************************************
 * Functions
 ******************************************************************************/

PG_FUNCTION_INFO_V1(region);
Datum region(PG_FUNCTION_ARGS)
{
    dna *d = (dna *)PG_GETARG_VARLENA_P(0);
    genomic_region *result;

    result = genomic_region_make(d->region.chrom_number,
                                 d->region.start_position,
                                 d->region.end_position);

    PG_FREE_IF_COPY(d, 0);

    PG_RETURN_GENOMIC_REGION_P(result);
}

PG_FUNCTION_INFO_V1(length);
Datum length(PG_FUNCTION_ARGS)
{
    dna *d = (dna *)PG_GETARG_VARLENA_P(0);
    int result = d->region.end_position - d->region.start_position + 1;

    PG_FREE_IF_COPY(d, 0);

    PG_RETURN_INT32(result);
}

PG_FUNCTION_INFO_V1(dna_substr);
Datum dna_substr(PG_FUNCTION_ARGS)
{
    dna *d = PG_GETARG_DNA_P(0);
    genomic_region *gr = PG_GETARG_GENOMIC_REGION_P(1);
    char *result_str;
    char *result;
    int offset;
    int len;
    dna *result_dna;

    if (d->region.chrom_number != gr->chrom_number ||
        gr->start_position < d->region.start_position ||
        gr->end_position > d->region.end_position)
        ereport(ERROR,
                (errcode(ERRCODE_INVALID_PARAMETER_VALUE),
                 errmsg("region must be contained in the region of the dna")));

    offset = gr->start_position - d->region.start_position;
    len = gr->end_position - gr->start_position + 1;

    result_str = pnstrdup(d->seq + offset, len);

    result = psprintf("%d:%d-%d %s", d->region.chrom_number, gr->start_position, gr->end_position, result_str);

    result_dna = dna_parse(result);

    PG_RETURN_DNA_P(result_dna);
}

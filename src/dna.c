#include "popgen.h"


//////////////////////////////
#ifndef GENOMIC_REGION_H
#define GENOMIC_REGION_H

#include "postgres.h"

extern genomic_region *genomic_region_parse(const char *str);
extern genomic_region *genomic_region_make(int32 chrom, int32 start, int32 end);

#endif
//////////////////////////////


// static dna *
// dna_make(genomic_region gr, const char *dna_str)
// {
//     size_t len = strlen(dna_str);
//     size_t expected = (size_t) gr.end_position - gr.start_position + 1;

//     if (len != expected)
//         ereport(ERROR,
//                 (errcode(ERRCODE_INVALID_PARAMETER_VALUE),
//                  errmsg("sequence length (%zu) does not match region length (%zu)",
//                         len, expected)));

//     size_t size = offsetof(dna, seq) + len + 1;
//     dna *r = (dna *) palloc0(size);

//     SET_VARSIZE(r, size);
//     r->region = gr;
//     memcpy(r->seq, dna_str, len + 1);
//     return r;
// }

static dna *
dna_make(genomic_region gr, const char *dna_str)
{
    size_t len;
    size_t expected;
    size_t size;
    dna   *r;

    len = strlen(dna_str);
    expected = (size_t) gr.end_position - gr.start_position + 1;

    if (len != expected)
        ereport(ERROR,
                (errcode(ERRCODE_INVALID_PARAMETER_VALUE),                  
                errmsg("sequence length (%zu) does not match region length (%zu)",
                len, expected)));

    size = offsetof(dna, seq) + len + 1;
    r = (dna *) palloc0(size);
    SET_VARSIZE(r, size);
    r->region = gr;
    memcpy(r->seq, dna_str, len + 1);
    return r;
}


/******************************************************************************
 * Input/Output
 ******************************************************************************/

// PG_FUNCTION_INFO_V1(dna_in);
// Datum
// dna_in(PG_FUNCTION_ARGS)
// {
//     char *str = PG_GETARG_CSTRING(0);
//     const char *space = strchr(str, ' ');

//     if (space == NULL)
//         ereport(ERROR,
//                 (errcode(ERRCODE_INVALID_TEXT_REPRESENTATION),
//                  errmsg("invalid input syntax for type dna: \"%s\"", str)));

//     char *region_str = pnstrdup(str, space - str);
//     genomic_region *gr = genomic_region_parse(region_str);

//     while (*space == ' ')
//         space++;

//     dna *r = dna_make(*gr, space);   // dna_make prend une structure par valeur
//     pfree(region_str);
//     pfree(gr);
//     PG_RETURN_POINTER(r);
// }

PG_FUNCTION_INFO_V1(dna_in);
Datum
dna_in(PG_FUNCTION_ARGS)
{
    char           *str = PG_GETARG_CSTRING(0);
    const char     *space;
    char           *region_str;
    genomic_region *gr;
    dna            *r;

    space = strchr(str, ' ');
    if (space == NULL)
        ereport(ERROR,
                (errcode(ERRCODE_INVALID_TEXT_REPRESENTATION),
                 errmsg("invalid input syntax for type dna: \"%s\"", str)));

    region_str = pnstrdup(str, space - str);
    gr = genomic_region_parse(region_str);

    while (*space == ' ')
        space++;

    r = dna_make(*gr, space);
    pfree(region_str);
    pfree(gr);
    PG_RETURN_POINTER(r);
}

// PG_FUNCTION_INFO_V1(dna_constructor);
// Datum
// dna_constructor(PG_FUNCTION_ARGS)
// {
//     char *region_str = text_to_cstring(PG_GETARG_TEXT_PP(0));
//     char *seq_str    = text_to_cstring(PG_GETARG_TEXT_PP(1));
//     genomic_region gr;
//     int n;

//     if (!parse_region(region_str, &gr, &n) || region_str[n] != '\0')
//         ereport(ERROR,
//                 (errcode(ERRCODE_INVALID_TEXT_REPRESENTATION),
//                  errmsg("invalid region: \"%s\"", region_str)));

//     PG_RETURN_POINTER(dna_make(gr, seq_str));
// }

PG_FUNCTION_INFO_V1(dna_constructor);
Datum
dna_constructor(PG_FUNCTION_ARGS)
{
    char           *region_str;
    char           *seq_str;
    genomic_region *gr;
    dna            *r;

    region_str = text_to_cstring(PG_GETARG_TEXT_PP(0));
    seq_str = text_to_cstring(PG_GETARG_TEXT_PP(1));

    gr = genomic_region_parse(region_str);
    r = dna_make(*gr, seq_str);

    pfree(gr);
    PG_RETURN_POINTER(r);
}


PG_FUNCTION_INFO_V1(dna_out);
Datum
dna_out(PG_FUNCTION_ARGS)
{
    dna *d = (dna *) PG_GETARG_VARLENA_P(0);

    char *result = psprintf("%d:%d-%d %s",
                            d->region.chrom_number,
                            d->region.start_position,
                            d->region.end_position,
                            d->seq);
    PG_RETURN_CSTRING(result);
}
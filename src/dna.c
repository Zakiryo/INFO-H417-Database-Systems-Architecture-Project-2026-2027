#include "popgen.h"

//////////////////////////////
#ifndef GENOMIC_REGION_H
#define GENOMIC_REGION_H

#include "postgres.h"

extern genomic_region *genomic_region_parse(const char *str);
extern genomic_region *genomic_region_make(int32 chrom, int32 start, int32 end);

#endif

#include <string.h>
#include <stdbool.h>
//////////////////////////////

static bool
is_valid_chars(const char *dna_str)
{
    return dna_str[strspn(dna_str, "ACGTN")] == '\0'; // strspn(s, accept) retourne la longueur du préfixe de s composé uniquement de caractères de
                                                      // accept. Si cette longueur égale strlen(s), toute la chaîne est valide.
}

static dna *
dna_make(genomic_region gr, const char *dna_str)
{
    size_t len;
    size_t expected;
    size_t size;
    dna *r;

    len = strlen(dna_str);                                      // taille du string sans \0
    expected = (size_t)gr.end_position - gr.start_position + 1; // casting de la taille du genomic_region en type size_t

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
                     errmsg("dna_make -> invalid input syntax for type dna: \"%s\"", dna_str)));
    }

    size = offsetof(dna, seq) + len + 1;
    r = (dna *)palloc0(size);
    SET_VARSIZE(r, size);
    r->region = gr;
    memcpy(r->seq, dna_str, len + 1);
    return r;
}

/******************************************************************************
 * Parsing
 ******************************************************************************/

static dna *
dna_parse(const char *dna_str)
{
    int32 chrom, start, end;
    int n = 0;
    const char *seq;
    genomic_region *gr;
    dna *result;

    // if (sscanf(dna_str, "%d:%d-%d%n", &chrom, &start, &end, &n) != 3)
    //     ereport(ERROR,
    //             (errcode(ERRCODE_INVALID_TEXT_REPRESENTATION),
    //              errmsg("invalid input syntax for type dna: \"%s\"", dna_str)));

    if (sscanf(dna_str, "%d:%d-%d %n", &chrom, &start, &end, &n) != 3)
        ereport(ERROR,
                (errcode(ERRCODE_INVALID_TEXT_REPRESENTATION),
                 errmsg("dna_parse -> invalid input syntax for type dna: \"%s\"", dna_str)));

    seq = dna_str + n;
    while (*seq == ' ')
        seq++;

    gr = genomic_region_make(chrom, start, end);
    result = dna_make(*gr, seq);
    pfree(gr);

    return result;
}

/******************************************************************************
 * Input/Output
 ******************************************************************************/

 /*
PG_FUNCTION_INFO_V1(dna_in);
Datum dna_in(PG_FUNCTION_ARGS)
{
    char *str = PG_GETARG_CSTRING(0);
    const char *space;
    char *region_str;
    genomic_region *gr;
    dna *r;

    space = strchr(str, ' ');
    if (space == NULL)
        ereport(ERROR,
                (errcode(ERRCODE_INVALID_TEXT_REPRESENTATION),
                 errmsg("dna_in -> invalid input syntax for type dna: \"%s\"", str)));

    region_str = pnstrdup(str, space - str);
    gr = genomic_region_parse(region_str);

    while (*space == ' ')
        space++;

    r = dna_make(*gr, space);
    pfree(region_str);
    pfree(gr);
    PG_RETURN_POINTER(r);
}*/

PG_FUNCTION_INFO_V1(dna_in);
Datum
dna_in(PG_FUNCTION_ARGS)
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

    char *result = psprintf("%d:%d-%d %s",
                            d->region.chrom_number,
                            d->region.start_position,
                            d->region.end_position,
                            d->seq);
    PG_RETURN_CSTRING(result);
}

PG_FUNCTION_INFO_V1(dna_constructor_region);
Datum
dna_constructor_region(PG_FUNCTION_ARGS)
{
    genomic_region *gr = PG_GETARG_GENOMIC_REGION_P(0);
    char           *seq_str = text_to_cstring(PG_GETARG_TEXT_PP(1));

    PG_RETURN_DNA_P(dna_make(*gr, seq_str));
}

/******************************************************************************
 * Functions
 ******************************************************************************/

PG_FUNCTION_INFO_V1(region);
Datum region(PG_FUNCTION_ARGS)
{
    // Complex *c = PG_GETARG_COMPLEX_P(0);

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

    // int result = strlen(d->seq);

    int result = d->region.end_position - d->region.start_position +1;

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
                 errmsg("Le range de region n'est pas inclu dans la region de dna rrgion")));

    offset = gr->start_position - d->region.start_position;
    len = gr->end_position - gr->start_position + 1;

    result_str = pnstrdup(d->seq + offset, len);

    result = psprintf("%d:%d-%d %s", d->region.chrom_number, gr->start_position, gr->end_position, result_str);

    result_dna = dna_parse(result);

    PG_RETURN_DNA_P(result_dna);
}

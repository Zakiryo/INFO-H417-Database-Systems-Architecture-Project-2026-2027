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

    len = strlen(dna_str);                                          // taille du string sans \0
    expected = (size_t) gr.end_position - gr.start_position + 1;    // casting de la taille du genomic_region en type size_t 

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
 * Parsing
 ******************************************************************************/

static dna *
dna_parse(const char *dna_str)
{
    int32           chrom, start, end;
    int             n = 0;
    const char     *seq;
    genomic_region *gr;
    dna            *result;

    if (sscanf(dna_str, "%d:%d-%d%n", &chrom, &start, &end, &n) != 3)
        ereport(ERROR,
                (errcode(ERRCODE_INVALID_TEXT_REPRESENTATION),
                 errmsg("invalid input syntax for type dna: \"%s\"", dna_str)));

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

/******************************************************************************
 * Functions
 ******************************************************************************/

PG_FUNCTION_INFO_V1(region);
Datum
region(PG_FUNCTION_ARGS)
{
    // Complex *c = PG_GETARG_COMPLEX_P(0);

    dna *d = (dna *) PG_GETARG_VARLENA_P(0);

    genomic_region *result;

    result = genomic_region_make(d->region.chrom_number,
                                 d->region.start_position,
                                 d->region.end_position);

    PG_FREE_IF_COPY(d, 0);

    PG_RETURN_GENOMIC_REGION_P(result);
}


PG_FUNCTION_INFO_V1(length);
Datum
length(PG_FUNCTION_ARGS)
{
    // Complex *c = PG_GETARG_COMPLEX_P(0);

    dna *d = (dna *) PG_GETARG_VARLENA_P(0);

    int result = strlen(d->seq);

    PG_FREE_IF_COPY(d, 0);

    PG_RETURN_INT32(result);
}

PG_FUNCTION_INFO_V1(dna_length);
Datum
dna_length(PG_FUNCTION_ARGS)
{
    // Complex *c = PG_GETARG_COMPLEX_P(0);

    dna *d = (dna *) PG_GETARG_VARLENA_P(0);

    int result = strlen(d->seq);

    PG_FREE_IF_COPY(d, 0);

    PG_RETURN_INT32(result);
}


PG_FUNCTION_INFO_V1(dna_substr);
Datum
dna_substr(PG_FUNCTION_ARGS)
{
    dna            *d = PG_GETARG_DNA_P(0);
    genomic_region *gr = PG_GETARG_GENOMIC_REGION_P(1);
    char            *result_str;
    char            *result;
    int             offset;
    int             len;
    dna             *result_dna;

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


// PG_FUNCTION_INFO_V1(substr);
// Datum
// substr(PG_FUNCTION_ARGS)
// {
//     // Complex *c = PG_GETARG_COMPLEX_P(0);

//     char *dna_str = PG_GETARG_CSTRING(0);
//     char *gr_str = PG_GETARG_CSTRING(1);
//     genomic_region *gr;

//     // gr = genomic_region_parse(gr_str)

//     int chrom_dna, start_dna, end_dna;
//     int chrom, start, end;
//     int n = 0
//     char str_

//     bool error = true

//     char *substr_ = NULL

//     if (sscanf(dna_str, "%d:%d-%d %d", &chrom_dna, &start_dna, &end_dna, &n) == 4)
//     {
//         if (sscanf(gr_str, "%d:%d-%d", &chrom, &start, &end) == 3)
//         {
//             str_ = dna_str + n;
//             while (*str_ == ' ')
//                 str_++;

//             if (chrom_dna == chrom && start_dna <= start && end_dna >= end)
//             {
//                 error = false;

//                 *substr_ = pnstrdup(str_, end - start + 1);
//             }
//         }
//     }

//     if (error)
//     {
//         ereport(ERROR,
//                 (errcode(ERRCODE_INVALID_TEXT_REPRESENTATION),
//                  errmsg("invalid input syntax for type dna or genomic_region")));   
//     }



//     PG_FREE_IF_COPY(d, 0);

//     PG_RETURN_TEXT_P(cstring_to_text(substr_));
// }
#include "popgen.h"

static genomic_region *
genomic_region_make(int32 chrom, int32 start, int32 end)
{
    genomic_region *r = palloc0(sizeof(genomic_region));
    r->chrom_number = chrom;
    r->start_position = start;
    r->end_position = end;
    return r;
}

/******************************************************************************
 * Parsing
 ******************************************************************************/

genomic_region *
genomic_region_parse(const char *str)
{
    int32 chrom, start, end;
    int char_read = 0;

    if (sscanf(str, "%d:%d-%d%n", &chrom, &start, &end, &char_read) != 3)
    {
        if (sscanf(str, "%d:%d%n", &chrom, &start, &char_read) != 2)
            ereport(ERROR, (errcode(ERRCODE_INVALID_TEXT_REPRESENTATION),
                            errmsg("invalid input syntax for type genomic_region")));
        end = start;
    }

    if (str[char_read] != '\0')
        ereport(ERROR, (errcode(ERRCODE_INVALID_TEXT_REPRESENTATION),
                        errmsg("invalid input syntax for type genomic_region")));

    if (chrom < 1 || start < 1)
        ereport(ERROR, (errcode(ERRCODE_INVALID_PARAMETER_VALUE),
                        errmsg("chromosome and positions must start at 1")));

    if (start > end)
        ereport(ERROR, (errcode(ERRCODE_INVALID_PARAMETER_VALUE),
                        errmsg("start must not exceed end")));

    return genomic_region_make(chrom, start, end);
}

char *
genomic_region_to_str(const genomic_region *r)
{
    if (r->start_position == r->end_position)
        return psprintf("%d:%d", r->chrom_number, r->start_position);

    return psprintf("%d:%d-%d", r->chrom_number, r->start_position, r->end_position);
}

/******************************************************************************
 * Input/Output
 ******************************************************************************/

PG_FUNCTION_INFO_V1(genomic_region_in);
Datum genomic_region_in(PG_FUNCTION_ARGS)
{
    char *str = PG_GETARG_CSTRING(0);
    PG_RETURN_GENOMIC_REGION_P(genomic_region_parse(str));
}

PG_FUNCTION_INFO_V1(genomic_region_out);
Datum genomic_region_out(PG_FUNCTION_ARGS)
{
    genomic_region *r = PG_GETARG_GENOMIC_REGION_P(0);
    char *result = genomic_region_to_str(r);
    PG_RETURN_CSTRING(result);
}

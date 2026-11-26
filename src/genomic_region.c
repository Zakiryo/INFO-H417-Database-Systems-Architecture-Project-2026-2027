#include "infoh417-project.h"

genomic_region *genomic_region_make(int32 chrom, int32 start, int32 end)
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

genomic_region *genomic_region_parse(const char *str)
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

char *genomic_region_to_str(const genomic_region *r)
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

/******************************************************************************
 * Functions
 ******************************************************************************/

PG_FUNCTION_INFO_V1(chrom);
Datum chrom(PG_FUNCTION_ARGS)
{
    genomic_region *r = PG_GETARG_GENOMIC_REGION_P(0);
    int32 chrom = r->chrom_number;
    PG_RETURN_INT32(chrom);
}

PG_FUNCTION_INFO_V1(start);
Datum start(PG_FUNCTION_ARGS)
{
    genomic_region *r = PG_GETARG_GENOMIC_REGION_P(0);
    int32 start = r->start_position;
    PG_RETURN_INT32(start);
}

PG_FUNCTION_INFO_V1(end);
Datum end(PG_FUNCTION_ARGS)
{
    genomic_region *r = PG_GETARG_GENOMIC_REGION_P(0);
    int32 end = r->end_position;
    PG_RETURN_INT32(end);
}

/******************************************************************************
 * Operators
 ******************************************************************************/

PG_FUNCTION_INFO_V1(genomic_region_overlaps);
Datum genomic_region_overlaps(PG_FUNCTION_ARGS)
{
    genomic_region *r1 = PG_GETARG_GENOMIC_REGION_P(0);
    genomic_region *r2 = PG_GETARG_GENOMIC_REGION_P(1);

    PG_RETURN_BOOL(r1->chrom_number == r2->chrom_number &&
                   r1->start_position <= r2->end_position &&
                   r2->start_position <= r1->end_position);
}

bool genomic_region_includes(const genomic_region *r1, const genomic_region *r2)
{
    return r1->chrom_number == r2->chrom_number &&
           r1->start_position <= r2->start_position &&
           r2->end_position <= r1->end_position;
}

PG_FUNCTION_INFO_V1(genomic_region_contains);
Datum genomic_region_contains(PG_FUNCTION_ARGS)
{
    genomic_region *r1 = PG_GETARG_GENOMIC_REGION_P(0);
    genomic_region *r2 = PG_GETARG_GENOMIC_REGION_P(1);
    PG_RETURN_BOOL(genomic_region_includes(r1, r2));
}

PG_FUNCTION_INFO_V1(genomic_region_contained);
Datum genomic_region_contained(PG_FUNCTION_ARGS)
{
    genomic_region *r1 = PG_GETARG_GENOMIC_REGION_P(0);
    genomic_region *r2 = PG_GETARG_GENOMIC_REGION_P(1);
    PG_RETURN_BOOL(genomic_region_includes(r2, r1));
}

/* C dedicated function allowed to be called somewhere in the project */
bool genomic_region_equal(const genomic_region *r1, const genomic_region *r2)
{
    return r1->chrom_number == r2->chrom_number &&
           r1->start_position == r2->start_position &&
           r1->end_position == r2->end_position;
}

/* SQL implementation of the genomic_region_equal function */
PG_FUNCTION_INFO_V1(genomic_region_eq);
Datum genomic_region_eq(PG_FUNCTION_ARGS)
{
    genomic_region *r1 = PG_GETARG_GENOMIC_REGION_P(0);
    genomic_region *r2 = PG_GETARG_GENOMIC_REGION_P(1);
    PG_RETURN_BOOL(genomic_region_equal(r1, r2));
}

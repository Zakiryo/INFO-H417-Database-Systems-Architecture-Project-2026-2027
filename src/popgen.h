#ifndef POPGEN_H
#define POPGEN_H

#include "postgres.h"
#include "fmgr.h"

/******************************************************************************
 * genomic_region
 ******************************************************************************/

typedef struct
{
    int32 chrom_number;
    int32 start_position;
    int32 end_position;
} genomic_region;

#define DatumGetGenomicRegionP(X) ((genomic_region *)DatumGetPointer(X))
#define GenomicRegionPGetDatum(X) PointerGetDatum(X)
#define PG_GETARG_GENOMIC_REGION_P(n) DatumGetGenomicRegionP(PG_GETARG_DATUM(n))
#define PG_RETURN_GENOMIC_REGION_P(x) return GenomicRegionPGetDatum(x)

extern genomic_region *genomic_region_parse(const char *str);
extern char *genomic_region_to_str(const genomic_region *r);

#endif

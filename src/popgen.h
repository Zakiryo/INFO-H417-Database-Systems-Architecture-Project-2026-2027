#ifndef POPGEN_H
#define POPGEN_H

#include "postgres.h"
#include "fmgr.h"
#include "varatt.h"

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
extern bool genomic_region_includes(const genomic_region *r1, const genomic_region *r2);

/******************************************************************************
 * genotype
 ******************************************************************************/

/* value is 0, 1, 2 or 3 for ?, 2 + 30 bits = 4 bytes per run */
typedef struct
{
    uint32 value : 2;   /* 4 possible values, 2 bits */
    uint32 length : 30; /* 32 - 2 = 30 remaining bits for length */
} genotype_run;

typedef struct
{
    int32 vl_len_; /* required to handle variable length */
    int32 nruns;   /* number of runs stored */
    genomic_region region;
    genotype_run runs[FLEXIBLE_ARRAY_MEMBER]; /* array without fixed size */
} genotype;

#define DatumGetGenotypeP(X) ((genotype *)PG_DETOAST_DATUM(X)) /* required to decompress large values */
#define GenotypePGetDatum(X) PointerGetDatum(X)
#define PG_GETARG_GENOTYPE_P(n) DatumGetGenotypeP(PG_GETARG_DATUM(n))
#define PG_RETURN_GENOTYPE_P(x) return GenotypePGetDatum(x)

extern genotype *genotype_parse(const char *str);
extern char *genotype_to_str(const genotype *g);

#endif

// #ifndef POPGEN_H
// #define POPGEN_H

// #include "postgres.h"
// #include "fmgr.h"
// #include "varatt.h"          // PostgreSQL 16+ : SET_VARSIZE, VARSIZE, VARDATA
// #include "utils/builtins.h"  // text_to_cstring, etc.

// /******************************************************************************
//  * genomic_region
//  ******************************************************************************/

// typedef struct
// {
//     int32   chrom_number;
//     int32   start_position;
//     int32   end_position;
// } genomic_region;

// /******************************************************************************
//  * dna
//  ******************************************************************************/

// typedef struct
// {
//     int32          vl_len_;                  // en-tête varlena, ne pas toucher directement
//     genomic_region region;                   // par valeur, plus de pointeur
//     char           seq[FLEXIBLE_ARRAY_MEMBER];
// } dna;

// #define DatumGetGenomicRegionP(X) ((genomic_region *)DatumGetPointer(X))
// #define GenomicRegionPGetDatum(X) PointerGetDatum(X)
// #define PG_GETARG_GENOMIC_REGION_P(n) DatumGetGenomicRegionP(PG_GETARG_DATUM(n))
// #define PG_RETURN_GENOMIC_REGION_P(x) return GenomicRegionPGetDatum(x)

// #endif


#ifndef POPGEN_H
#define POPGEN_H

#include "postgres.h"
#include "fmgr.h"
#include "varatt.h"          /* PG 16+ uniquement */
#include "utils/builtins.h"

typedef struct
{
    int32 chrom_number;
    int32 start_position;
    int32 end_position;
} genomic_region;

typedef struct
{
    int32          vl_len_;
    genomic_region region;
    char           seq[FLEXIBLE_ARRAY_MEMBER];
} dna;

#define DatumGetGenomicRegionP(X)     ((genomic_region *) DatumGetPointer(X))
#define GenomicRegionPGetDatum(X)     PointerGetDatum(X)
#define PG_GETARG_GENOMIC_REGION_P(n) DatumGetGenomicRegionP(PG_GETARG_DATUM(n))
#define PG_RETURN_GENOMIC_REGION_P(x) PG_RETURN_POINTER(x)

#define DatumGetDnaP(X)               ((dna *) PG_DETOAST_DATUM(X))
#define DnaPGetDatum(X)               PointerGetDatum(X)
#define PG_GETARG_DNA_P(n)            DatumGetDnaP(PG_GETARG_DATUM(n))
#define PG_RETURN_DNA_P(x)            PG_RETURN_POINTER(x)

extern genomic_region *genomic_region_make(int32 chrom, int32 start, int32 end);
extern genomic_region *genomic_region_parse(const char *str);
extern char *genomic_region_to_str(const genomic_region *r);
#endif
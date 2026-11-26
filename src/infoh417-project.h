#ifndef INFOH417_PROJECT_H
#define INFOH417_PROJECT_H

#include "postgres.h"
#include "fmgr.h"
#include "varatt.h" /* PG 16+ uniquement */
#include "utils/builtins.h"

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

/* extern functions allowed to be called somewhere in the code */
extern genomic_region *genomic_region_parse(const char *str);
extern char *genomic_region_to_str(const genomic_region *r);
extern bool genomic_region_includes(const genomic_region *r1, const genomic_region *r2);
extern bool genomic_region_equal(const genomic_region *r1, const genomic_region *r2);
extern genomic_region *genomic_region_make(int32 chrom, int32 start, int32 end);

/******************************************************************************
 * dna
 ******************************************************************************/

typedef struct
{
    int32 vl_len_; // vl_len_ est l’en-tête de longueur du format varlena : il contient la taille totale (en octets) de la valeur, en-tête compris. C’est ce qui permet à PostgreSQL de savoir où votre valeur commence et où elle se termine sans rien connaître de son contenu.
    genomic_region region;
    char seq[FLEXIBLE_ARRAY_MEMBER];
} dna;

#define DatumGetDnaP(X) ((dna *)PG_DETOAST_DATUM(X))
#define DnaPGetDatum(X) PointerGetDatum(X)
#define PG_GETARG_DNA_P(n) DatumGetDnaP(PG_GETARG_DATUM(n))
#define PG_RETURN_DNA_P(x) return DnaPGetDatum(x)

extern dna *dna_make(genomic_region gr, const char *dna_str);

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

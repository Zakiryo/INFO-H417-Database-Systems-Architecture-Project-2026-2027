-- complain if script is sourced in psql, rather than via CREATE EXTENSION
\echo Use "CREATE EXTENSION popgen" to load this file. \quit

/******************************************************************************
 * Inputs/Outputs
 ******************************************************************************/

CREATE FUNCTION genomic_region_in(cstring)
    RETURNS genomic_region
    AS 'MODULE_PATHNAME'
    LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

CREATE FUNCTION genomic_region_out(genomic_region)
    RETURNS cstring
    AS 'MODULE_PATHNAME'
    LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

CREATE FUNCTION genotype_in(cstring)
    RETURNS genotype
    AS 'MODULE_PATHNAME'
    LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

CREATE FUNCTION genotype_out(genotype)
    RETURNS cstring
    AS 'MODULE_PATHNAME'
    LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

/******************************************************************************
 * Types
 ******************************************************************************/

 CREATE TYPE genomic_region (
    internallength = 12, /* 3 integers attributes of 4 bytes, 12 bytes in total */
    input          = genomic_region_in,
    output         = genomic_region_out,
    alignment      = int4
);

CREATE TYPE genotype (
    internallength = variable,
    input          = genotype_in,
    output         = genotype_out,
    alignment      = int4,
    storage        = external /* no compression, so that pg_column_size shows the size of the runs only */
);

/******************************************************************************
 * Functions
 ******************************************************************************/

CREATE FUNCTION chrom(genomic_region)
    RETURNS integer
    AS 'MODULE_PATHNAME', 'chrom'
    LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

CREATE FUNCTION start(genomic_region)
    RETURNS integer
    AS 'MODULE_PATHNAME', 'start'
    LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

CREATE FUNCTION "end"(genomic_region)
    RETURNS integer
    AS 'MODULE_PATHNAME', 'end'
    LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

/******************************************************************************
 * Operators
 ******************************************************************************/

CREATE FUNCTION genomic_region_overlaps(genomic_region, genomic_region)
    RETURNS boolean
    AS 'MODULE_PATHNAME'
    LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

CREATE FUNCTION genomic_region_contains(genomic_region, genomic_region)
    RETURNS boolean
    AS 'MODULE_PATHNAME'
    LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

CREATE FUNCTION genomic_region_contained(genomic_region, genomic_region)
    RETURNS boolean
    AS 'MODULE_PATHNAME'
    LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

CREATE FUNCTION genomic_region_eq(genomic_region, genomic_region)
    RETURNS boolean
    AS 'MODULE_PATHNAME'
    LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

CREATE OPERATOR && (
    LEFTARG    = genomic_region,
    RIGHTARG   = genomic_region,
    PROCEDURE  = genomic_region_overlaps,
    COMMUTATOR = &&
);

CREATE OPERATOR @> (
    LEFTARG    = genomic_region,
    RIGHTARG   = genomic_region,
    PROCEDURE  = genomic_region_contains,
    COMMUTATOR = <@
);

CREATE OPERATOR <@ (
    LEFTARG    = genomic_region,
    RIGHTARG   = genomic_region,
    PROCEDURE  = genomic_region_contained,
    COMMUTATOR = @>
);

CREATE OPERATOR = (
    LEFTARG    = genomic_region,
    RIGHTARG   = genomic_region,
    PROCEDURE  = genomic_region_eq,
    COMMUTATOR = =
);

-- complain if script is sourced in psql, rather than via CREATE EXTENSION
\echo Use "CREATE EXTENSION popgen" to load this file. \quit

/******************************************************************************
 * Input/Output
 ******************************************************************************/

CREATE TYPE genomic_region;

CREATE FUNCTION genomic_region_in(cstring)
    RETURNS genomic_region
    AS 'MODULE_PATHNAME'
    LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

CREATE FUNCTION genomic_region_out(genomic_region)
    RETURNS cstring
    AS 'MODULE_PATHNAME'
    LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

CREATE TYPE genomic_region (
    internallength = 12,
    input          = genomic_region_in,
    output         = genomic_region_out,
    alignment      = int4
);

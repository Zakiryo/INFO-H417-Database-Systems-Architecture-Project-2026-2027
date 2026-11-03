-- complain if script is sourced in psql, rather than via CREATE EXTENSION
\echo Use "CREATE EXTENSION popgen" to load this file. \quit

/******************************************************************************
 * Inputs/Outputs genomic_region
 ******************************************************************************/

CREATE FUNCTION genomic_region_in(cstring)
    RETURNS genomic_region
    AS 'MODULE_PATHNAME'
    LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

CREATE FUNCTION genomic_region_out(genomic_region)
    RETURNS cstring
    AS 'MODULE_PATHNAME'
    LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

/******************************************************************************
 * Inputs/Outputs dna
 ******************************************************************************/

CREATE FUNCTION dna_in(cstring)
RETURNS dna
AS 'MODULE_PATHNAME', 'dna_in'
LANGUAGE C IMMUTABLE STRICT;

CREATE FUNCTION dna(text, text)
RETURNS dna
AS 'MODULE_PATHNAME', 'dna_constructor'
LANGUAGE C IMMUTABLE STRICT;

CREATE FUNCTION dna_out(dna)
RETURNS cstring
AS 'MODULE_PATHNAME', 'dna_out'
LANGUAGE C IMMUTABLE STRICT;

/******************************************************************************
 * Types
 ******************************************************************************/

 CREATE TYPE genomic_region (
    internallength = 12,
    input          = genomic_region_in,
    output         = genomic_region_out,
    alignment      = int4
);

CREATE TYPE dna (
    INTERNALLENGTH = VARIABLE,
    INPUT          = dna_in,
    OUTPUT         = dna_out,
    ALIGNMENT      = int4,
    STORAGE        = extended
);

/******************************************************************************
 * Functions genomic_region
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
 * Functions dna
 ******************************************************************************/

CREATE FUNCTION region(dna)
    RETURNS genomic_region
    AS 'MODULE_PATHNAME', 'region'
    LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

CREATE FUNCTION region(text)
RETURNS genomic_region
AS $$ SELECT region($1::dna) $$
LANGUAGE SQL IMMUTABLE STRICT;

CREATE FUNCTION length(dna)
    RETURNS integer
    AS 'MODULE_PATHNAME', 'length'
    LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

CREATE FUNCTION dna_length(dna) RETURNS int4
AS 'MODULE_PATHNAME', 'dna_length'
LANGUAGE C IMMUTABLE STRICT;

CREATE FUNCTION substr(dna, genomic_region)
RETURNS text
AS 'MODULE_PATHNAME', 'dna_substr'
LANGUAGE C IMMUTABLE STRICT;

/******************************************************************************
 * Operators
 ******************************************************************************/

CREATE FUNCTION genomic_region_overlaps(genomic_region, genomic_region)
    RETURNS boolean
    AS 'MODULE_PATHNAME'
    LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

CREATE OPERATOR && (
    LEFTARG    = genomic_region,
    RIGHTARG   = genomic_region,
    PROCEDURE  = genomic_region_overlaps,
    COMMUTATOR = &&
);

CREATE FUNCTION genomic_region_contains(genomic_region, genomic_region)
    RETURNS boolean
    AS 'MODULE_PATHNAME'
    LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

CREATE FUNCTION genomic_region_contained(genomic_region, genomic_region)
    RETURNS boolean
    AS 'MODULE_PATHNAME'
    LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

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

CREATE FUNCTION genomic_region_eq(genomic_region, genomic_region)
    RETURNS boolean
    AS 'MODULE_PATHNAME'
    LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

CREATE OPERATOR = (
    LEFTARG    = genomic_region,
    RIGHTARG   = genomic_region,
    PROCEDURE  = genomic_region_eq,
    COMMUTATOR = =
);

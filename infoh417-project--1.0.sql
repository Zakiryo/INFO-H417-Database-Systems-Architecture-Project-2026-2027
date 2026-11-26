-- complain if script is sourced in psql, rather than via CREATE EXTENSION
\echo Use 'CREATE EXTENSION "infoh417-project"' to load this file. \quit

/******************************************************************************
 *
 * Inputs/Outputs
 *
 ******************************************************************************/

 /***************************** genomic_region ********************************/

CREATE FUNCTION genomic_region_in(cstring)
    RETURNS genomic_region
    AS 'MODULE_PATHNAME'
    LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

CREATE FUNCTION genomic_region_out(genomic_region)
    RETURNS cstring
    AS 'MODULE_PATHNAME'
    LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

 /***************************** dna ********************************/

CREATE FUNCTION dna_in(cstring)
RETURNS dna
AS 'MODULE_PATHNAME', 'dna_in'
LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

CREATE FUNCTION dna(text, text)
RETURNS dna
AS 'MODULE_PATHNAME', 'dna_constructor'
LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

CREATE FUNCTION dna_out(dna)
RETURNS cstring
AS 'MODULE_PATHNAME', 'dna_out'
LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

CREATE FUNCTION dna(genomic_region, text) RETURNS dna
AS 'MODULE_PATHNAME', 'dna_constructor_region'
LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

 /***************************** genotype ********************************/

CREATE FUNCTION genotype_in(cstring)
    RETURNS genotype
    AS 'MODULE_PATHNAME'
    LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

CREATE FUNCTION genotype_out(genotype)
    RETURNS cstring
    AS 'MODULE_PATHNAME'
    LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

/******************************************************************************
 *
 * Types
 *
 ******************************************************************************/

 CREATE TYPE genomic_region (
    internallength = 12, /* 3 integers attributes of 4 bytes, 12 bytes in total */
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

CREATE TYPE genotype (
    internallength = variable,
    input          = genotype_in,
    output         = genotype_out,
    alignment      = int4,
    storage        = external /* no compression, so that pg_column_size shows the size of the runs only */
);

/******************************************************************************
 *
 * Functions
 *
 ******************************************************************************/

 /***************************** genomic_region ********************************/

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

 /***************************** dna *******************************************/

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

CREATE FUNCTION dna_length(text)
RETURNS integer
AS $$ SELECT "length"($1::dna) $$
LANGUAGE SQL IMMUTABLE STRICT;

CREATE FUNCTION substr(dna, genomic_region)
RETURNS dna
AS 'MODULE_PATHNAME', 'dna_substr'
LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

 /***************************** genotype *************************************/

CREATE FUNCTION region(genotype)
    RETURNS genomic_region
    AS 'MODULE_PATHNAME', 'genotype_region'
    LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

CREATE FUNCTION length(genotype)
    RETURNS integer
    AS 'MODULE_PATHNAME', 'genotype_length'
    LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

CREATE FUNCTION get(genotype, integer)
    RETURNS smallint
    AS 'MODULE_PATHNAME', 'genotype_get'
    LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

CREATE FUNCTION substr(genotype, genomic_region)
    RETURNS genotype
    AS 'MODULE_PATHNAME', 'genotype_substr'
    LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

CREATE FUNCTION counts_internal(g genotype, OUT n0 integer, OUT n1 integer, OUT n2 integer, OUT nmissing integer)
    RETURNS record
    AS 'MODULE_PATHNAME', 'genotype_counts'
    LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

CREATE FUNCTION counts(genotype)
    RETURNS TABLE (n0 integer, n1 integer, n2 integer, nmissing integer)
    AS 'SELECT * FROM counts_internal($1)'
    LANGUAGE SQL IMMUTABLE STRICT PARALLEL SAFE;

CREATE FUNCTION genotype(c1 dna, c2 dna, ref dna)
    RETURNS genotype
    AS 'MODULE_PATHNAME', 'genotype_build'
    LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

/******************************************************************************
 *
 * Operators
 *
 ******************************************************************************/

  /***************************** genomic_region *******************************/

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

 /***************************** genotype ********************************/

CREATE FUNCTION genotype_contains(genotype, genotype)
    RETURNS boolean
    AS 'MODULE_PATHNAME'
    LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

CREATE OPERATOR @> (
    LEFTARG   = genotype,
    RIGHTARG  = genotype,
    PROCEDURE = genotype_contains
);

/******************************************************************************
 *
 * GIN index
 *
 ******************************************************************************/

/* Extract keys from an indexed genotype. */
CREATE FUNCTION gin_extract_value_genotype(
    genotype,
    internal,
    internal
)
RETURNS internal
AS 'MODULE_PATHNAME', 'gin_extract_value_genotype'
LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

/* Extract keys from the query pattern. */
CREATE FUNCTION gin_extract_query_genotype(
    genotype,
    internal,
    smallint,
    internal,
    internal,
    internal,
    internal
)
RETURNS internal
AS 'MODULE_PATHNAME', 'gin_extract_query_genotype'
LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

/* Check whether the indexed item can satisfy the query. */
CREATE FUNCTION gin_consistent_genotype(
    internal,
    smallint,
    genotype,
    integer,
    internal,
    internal,
    internal,
    internal
)
RETURNS boolean
AS 'MODULE_PATHNAME', 'gin_consistent_genotype'
LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

/* GIN operator class for genotype. */
CREATE OPERATOR CLASS genotype_gin_ops
DEFAULT FOR TYPE genotype USING gin AS

    OPERATOR 1 @> (genotype, genotype),

    FUNCTION 1 pg_catalog.btint8cmp(bigint, bigint),
    FUNCTION 2 gin_extract_value_genotype(
        genotype,
        internal,
        internal
    ),
    FUNCTION 3 gin_extract_query_genotype(
        genotype,
        internal,
        smallint,
        internal,
        internal,
        internal,
        internal
    ),
    FUNCTION 4 gin_consistent_genotype(
        internal,
        smallint,
        genotype,
        integer,
        internal,
        internal,
        internal,
        internal
    ),
    STORAGE bigint;

/******************************************************************************
 *
 * Aggregates
 *
 ******************************************************************************/

/***************************** genetic_distance ********************************/

CREATE FUNCTION distance_transition(internal, genotype, genotype)
    RETURNS internal
    AS 'MODULE_PATHNAME'
    LANGUAGE C IMMUTABLE PARALLEL SAFE;

CREATE FUNCTION distance_combine(internal, internal)
    RETURNS internal
    AS 'MODULE_PATHNAME'
    LANGUAGE C IMMUTABLE PARALLEL SAFE;

CREATE FUNCTION distance_serialize(internal)
    RETURNS bytea
    AS 'MODULE_PATHNAME'
    LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

CREATE FUNCTION distance_deserialize(bytea, internal)
    RETURNS internal
    AS 'MODULE_PATHNAME'
    LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

CREATE FUNCTION distance_final(internal)
    RETURNS float8
    AS 'MODULE_PATHNAME'
    LANGUAGE C IMMUTABLE PARALLEL SAFE;

CREATE AGGREGATE genetic_distance(genotype, genotype) (
    SFUNC        = distance_transition,
    STYPE        = internal,
    COMBINEFUNC  = distance_combine,
    SERIALFUNC   = distance_serialize,
    DESERIALFUNC = distance_deserialize,
    FINALFUNC    = distance_final,
    PARALLEL     = SAFE
);

/***************************** reference ********************************/

CREATE FUNCTION reference_trans(internal, dna)
    RETURNS internal
AS 'MODULE_PATHNAME'
    LANGUAGE C IMMUTABLE PARALLEL SAFE;

CREATE FUNCTION reference_combine(internal, internal)
    RETURNS internal
AS 'MODULE_PATHNAME'
    LANGUAGE C IMMUTABLE PARALLEL SAFE;

CREATE FUNCTION reference_serialize(internal)
    RETURNS bytea
AS 'MODULE_PATHNAME'
    LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

CREATE FUNCTION reference_deserialize(bytea, internal)
    RETURNS internal
AS 'MODULE_PATHNAME'
    LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

CREATE FUNCTION reference_final(internal)
    RETURNS dna
AS 'MODULE_PATHNAME'
    LANGUAGE C IMMUTABLE PARALLEL SAFE;

CREATE AGGREGATE reference(dna) (
    SFUNC        = reference_trans,
    STYPE        = internal,
    COMBINEFUNC  = reference_combine,
    SERIALFUNC   = reference_serialize,
    DESERIALFUNC = reference_deserialize,
    FINALFUNC    = reference_final,
    PARALLEL     = SAFE
);
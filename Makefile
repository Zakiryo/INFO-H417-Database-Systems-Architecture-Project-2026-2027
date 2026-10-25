EXTENSION = popgen
MODULE_big = popgen
DATA = popgen--1.0.sql popgen.control
OBJS = \
	src/popgen.o \
	src/dna.o \
	src/genomic_region.o \
	src/genotype.o \
	src/genotype_build.o \
	src/agg_distance.o \
	src/agg_reference.o \
	src/gin_genotype.o

PG_CONFIG ?= pg_config
PGXS := $(shell $(PG_CONFIG) --pgxs)
include $(PGXS)

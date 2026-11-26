EXTENSION = infoh417-project
MODULE_big = infoh417-project
DATA = infoh417-project--1.0.sql infoh417-project.control
OBJS = \
	src/infoh417-project.o \
	src/dna.o \
	src/genomic_region.o \
	src/genotype.o \
	src/agg_distance.o \
	src/agg_reference.o \
	src/gin_genotype.o

PG_CONFIG ?= pg_config
PGXS := $(shell $(PG_CONFIG) --pgxs)
include $(PGXS)

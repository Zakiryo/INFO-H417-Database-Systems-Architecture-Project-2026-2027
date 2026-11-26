# infoh417-project

PostgreSQL extension for the INFO-H417 (Database System Architecture) project.

## Project structure

| Path | Content |
|---|---|
| `src/` | C sources of the extension |
| `infoh417-project--1.0.sql` | SQL script of the extension |
| `infoh417-project.control`, `Makefile` | Extension control file and build file |
| `sql/queries.sql` | Project queries |
| `sql/tests/` | SQL tests |
| `sql/build_tables/` | Requests that fill `individual_seq`, `reference_seq` and `individual_genotype` |
| `sql/genomics-dataset/` | Course dataset |

## Running the project with the course Docker image

Prerequisite: the `info-h417-course-image:latest` image has been built or loaded.

### 1. Start the container

From the root of the project:

```sh
# Windows
docker run -it -v "${PWD}:/extension" -v pgdata:/var/lib/postgresql/data -p 5432:5432 info-h417-course-image:latest

# Linux
docker run -it -v "$(pwd):/extension" -v pgdata:/var/lib/postgresql/data -p 5432:5432 info-h417-course-image:latest
```

The project is mounted in `/extension`.

### 2. Build and install the extension

In the container terminal as root:

```sh
make
make install
```

### 3. Create the database and load the raw data

```sh
cd /extension/sql/genomics-dataset
su postgres
createdb infoh417-project
psql -d infoh417-project -f schema.sql -f load.sql
```

This creates and fills the `species`, `individual` and `raw_seq` tables.

### 4. Load the extension and create the tables

```sh
psql -d infoh417-project -c 'CREATE EXTENSION "infoh417-project"' -f tables.sql
```

This creates the extension and the empty `individual_seq`, `reference_seq` and `individual_genotype` tables.

### 5. Fill the tables

The three scripts must be run in this order:

```sh
psql -d infoh417-project -f ../build_tables/build_individual_seq.sql
psql -d infoh417-project -f ../build_tables/build_reference_seq.sql
psql -d infoh417-project -f ../build_tables/build_individual_genotype.sql
```

Expected result:

| individual_seq | reference_seq | individual_genotype |
|---|---|---|
| 3240 | 9 | 1620 |

### 6. Connect to the database

```sh
psql -d infoh417-project
```

## Rebuilding after a code change

As root:

```sh
make clean && make && make install
```

Then recreate the database so that the new version of the extension is loaded.

```sh
su postgres
dropdb infoh417-project
```

Then run steps 3 to 5 again.

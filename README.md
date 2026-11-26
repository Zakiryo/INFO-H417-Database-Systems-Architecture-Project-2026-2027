# popgen

Extension PostgreSQL pour le projet INFO-H417.

## Setup avec l'image Docker du cours

Prérequis : l'image `info-h417-course-image:latest` est construite ou chargée (étape 1 du tutoriel du cours sur l'UV).

### 1. Lancer le conteneur

Cloner le dépôt et se positionner à la racine :

```sh
git clone https://github.com/Zakiryo/INFO-H417-Database-Systems-Architecture-Project-2026-2027.git popgen
cd /popgen
```

Depuis la racine du dépôt :

```sh
# PowerShell
docker run -it -v "${PWD}:/extension" -v pgdata:/var/lib/postgresql/data -p 5432:5432 info-h417-course-image:latest

# bash / zsh
docker run -it -v "$(pwd):/extension" -v pgdata:/var/lib/postgresql/data -p 5432:5432 info-h417-course-image:latest
```

Le dépôt est monté dans `/extension`.

### 2. Compiler et installer l'extension

Dans le terminal du conteneur (en root) :

```sh
make
make install
```

### 3. Créer la base de données et charger les données du cours

Créer la base et charger les tables brutes `species`, `individual` et `raw_seq` :

```sh
cd /extension/sql/genomics-dataset
su postgres
createdb popgen
psql -d popgen -f schema.sql -f load.sql
```

Créer les tables vides `individual_seq`, `reference_seq` et `individual_genotype` :

```sh
psql -d popgen -c "CREATE EXTENSION IF NOT EXISTS popgen" -f tables.sql
```

### 4. Charger l'extension

```sh
su postgres
psql -d popgen
```

```sql
CREATE EXTENSION popgen;
```

### Après une modification du code

```sh
# en root, dans /extension
make clean && make && make install
```

Recréer l'extension :

```sql
DROP EXTENSION popgen;
CREATE EXTENSION popgen;
```

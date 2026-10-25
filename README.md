# popgen

Extension PostgreSQL pour le projet INFO-H417.

## Setup avec l'image Docker du cours

Prérequis : l'image `info-h417-course-image:latest` est construite ou chargée (étape 1 du tutoriel du cours sur l'UV).

### 1. Lancer le conteneur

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
cd /extension
make
make install
```

### 3. Charger l'extension

```sh
su postgres
psql
```

```sql
CREATE EXTENSION popgen;
\dx   -- popgen doit apparaître dans la liste
```

### Après une modification du code

```sh
# en root, dans /extension
make clean && make && make install
```

Puis dans `psql`, reconnectez-vous (`\c`) pour que la nouvelle bibliothèque soit chargée. Si le script SQL a changé, recrée aussi l'extension :

```sql
DROP EXTENSION popgen;
CREATE EXTENSION popgen;
```

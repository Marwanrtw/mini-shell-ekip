# OCSH - Mini-Shell en C

## 1. Présentation du projet

OCSH est un mini-shell développé en langage C dans
le cadre du module Systèmes d'exploitation à
l'Université Internationale de Rabat (UIR).

Ce projet consiste à développer un interpréteur
de commandes permettant d'interagir avec le
système Linux.

## 2. Objectifs

- Comprendre le fonctionnement d'un shell.
- Manipuler les processus sous Linux.
- Utiliser les appels système.
- Gérer les pipes, les redirections et les signaux.
- Exécuter des commandes et des scripts.

## 3. Fonctionnalités

### Commandes internes

| Commande | Description |
|---|---|
| go | Changer de répertoire |
| path | Afficher le répertoire courant |
| say | Afficher un texte |
| quit | Quitter le shell |
| info | Afficher l'aide |
| past | Afficher l'historique |
| past -c | Effacer l'historique |
| export | Exporter des variables |
| osinfo | Afficher les informations du projet |

### Alias

| Alias OCSH | Commande Linux |
|---|---|
| list | ls |
| show | cat |
| copy | cp |
| move | mv |
| del | rm |
| newdir | mkdir |
| newfile | touch |

### Gestion des processus

- Exécution des commandes externes.
- Création de processus avec fork().
- Exécution avec execvp().
- Attente des processus avec waitpid().
- Exécution en arrière-plan avec &.
- Gestion des signaux SIGINT et SIGCHLD.
- Récupération des processus terminés.

### Pipes et redirections

- Pipe : ->
- Redirection de sortie : >
- Ajout dans un fichier : >>
- Redirection d'entrée : <

### Variables et scripts

- Variables locales et d'environnement.
- Expansion des variables $VAR et ${VAR}.
- Variables spéciales $? et $!.
- Substitution de commandes.
- Structures conditionnelles if/else.
- Boucles for et while.
- Chargement du fichier .ocshrc.
- Exécution de scripts .ocsh.

## 4. Structure du projet

```text
mini-shell-ekip/
├── include/
│   └── ocsh.h
├── src/
│   ├── main.c
│   ├── builtins.c
│   ├── aliases.c
│   ├── executor.c
│   ├── vars.c
│   └── script.c
├── tests/
│   └── test_member1.ocsh
├── Makefile
├── .gitignore
└── README.md
```

| Fichier | Rôle |
|---|---|
| main.c | Boucle principale et signaux |
| builtins.c | Commandes internes et historique |
| aliases.c | Gestion des alias |
| executor.c | Processus, pipes et redirections |
| vars.c | Gestion et expansion des variables |
| script.c | Exécution des scripts et structures de contrôle |
| ocsh.h | Déclarations et structures communes |
| Makefile | Automatisation de la compilation |

## 5. Prérequis

- Linux ou Ubuntu (WSL).
- Compilateur GCC.
- Outil Make.

## 6. Compilation

Depuis le répertoire du projet :

```bash
make
```

Pour supprimer les fichiers générés :

```bash
make clean
```

Pour recompiler le projet :

```bash
make re
```

## 7. Utilisation

Lancer le mini-shell :

```bash
./ocsh
```

Le prompt suivant apparaît :

```text
ocsh>
```

### Exemples de commandes

```text
path
list
say Bonjour
list -> wc -l
say Bonjour > fichier.txt
say OCSH >> fichier.txt
show < fichier.txt
sleep 5 &
past
quit
```

### Exécution d'un script

```bash
./ocsh tests/test_member1.ocsh
```

## 8. Répartition des tâches

| Membre | Responsabilités |
|---|---|
| Marwan | Commandes internes, alias et historique |
| Aya | Processus, pipes, redirections et signaux |
| Salma | Variables, expansions et scripts |

## 9. Technologies utilisées

- Langage C (C11).
- Linux et API POSIX.
- GCC.
- Makefile.
- Git et GitHub.

## 10. Conclusion

Ce projet permet de mettre en pratique les
principaux concepts étudiés dans le module
Systèmes d'exploitation, notamment la gestion
des processus, la communication entre processus,
les entrées-sorties et les signaux.

Il repose également sur un travail collaboratif
et une organisation du développement avec
Git et GitHub.

## Équipe du projet
- Marwan (`Marwanrtw`)
- Aya (`ayadrissi`)
- Salma (`Rougsalma00`)

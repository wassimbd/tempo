# Travail pratique 1: Mise en place de l'application `tempo`


## Description

Ce projet consiste à développer un programme en langage **C** nommé **`tempo`**, permettant
de valider et analyser des séries temporelles à partir d’un flux texte lu sur l’entrée standard (`stdin`).  
Le travail s’inscrit dans le cadre du cours INF3135 – Construction et maintenance de logiciels donné à l’Université du Québec à Montréal (UQAM).

Lien vers le [sujet du travail](sujet.md).

Le programme `tempo` implémente plusieurs sous-commandes :

* `help` : affiche l’aide du programme.  
* `show` : affiche les observations dans l’ordre chronologique.  
* `describe` : décrit les propriétés statistiques d’une série temporelle (domaine, codomaine, taille, durée, amplitude).

## Auteur ou autrice

Wassim Boudaoud

## Fonctionnement

Le programme **`tempo`** est conçu pour être exécuté dans un environnement **Linux** à partir d’un terminal.  
Il se compile et s’exécute uniquement avec des outils standards (aucune dépendance externe).

### Étape 1 — Compilation
Dans le répertoire racine du projet, entrez la commande suivante :

```sh
$ make
```
Cette commande :

1. compile le code source du projet (situé dans src/),
2. crée le dossier bin/ s’il n’existe pas, et place l’exécutable dans ce dossier.

L’exécutable généré est : 

```sh
$ bin/tempo
```

### Étape 2 — Exécution
Le programme lit les données depuis l’entrée standard (stdin). Cela signifie qu’on lui envoie du texte (une série temporelle) avec la commande 
`printf`.
Une série temporelle commence toujours par une date de référence au format : `YYYY-mm-DDTHH:MM:SS` puis chaque ligne 
suivante contient : `OFFSET VALUE` où `OFFSET` est un entier positif (en secondes) et `VALUE` un entier.


## Tests

Pour exécuter tous les tests automatisés fournis avec le projet :
```sh
$ make test
```
Cela exécute toutes les suites de tests situées dans le dossier bats :

* `test_tempo.bats`
* `test_input.bats`
* `test_show.bats`
* `test_describe.bats`

## Dépendances

Le projet utilise uniquement des outils standards disponibles sous Linux. 
Voici les dépendances requises (ou recommandées) :

* `GCC` (ou Clang) — compilateur C compatible C11
* `GNU` Make — pour piloter la compilation via le `Makefile`
* `Bash` + utilitaires `POSIX` (coreutils, grep, etc.) — nécessaires à l’exécution des tests Bats
* `Bats` (Bash Automated Testing System) — framework de tests en ligne de commande


## Références

* Documentation officielle du langage **C** (ISO C11) — https://en.cppreference.com/w/c
* Manuel `man` sous **Linux**
* Documentation **GNU Make** — https://www.gnu.org/software/make/manual/make.html
* Tutoriel `GitLab` et outil d’intelligence artificielle générative (ChatGPT - OpenAI) pour la gestion de branches et de merge requests
* Documentation officielle de **BATS** (Bash Automated Testing System)
* Stack Overflow  — pour la compréhension de certaines fonctions standards du **C** et du comportement de `time_t`

## État du projet

Indiquez toutes les tâches qui ont été complétés en insérant un `X` entre les
crochets. Si une tâche n'a pas été complétée, expliquez pourquoi.

* [`X`] Le nom du dépôt GitLab est exactement `inf3135-253-tp1`
* [`X`] L'URL du dépôt GitLab est exactement (remplacer `utilisateur` par votre
  nom identifiant GitLab)
  `https://gitlab.info.uqam.ca/utilisateur/inf3135-253-tp1`
* [`X`] Les utilisateurs `blondin_al` et `guite-vinet.julien` on accès au projet
  en mode *Maintainer*
* [`X`] Le dépôt GitLab est un *fork* du gabarit fourni
* [`X`] Le dépôt GitLab est privé
* [`X`] Le dépôt contient au moins un fichier `.gitignore`
* [`X`] Les sections incomplètes de ce fichier (`README.md`) ont été complétées
* [`X`] Toutes les fonctions du fichier `tempo.c` sont documentées (*docstring*)

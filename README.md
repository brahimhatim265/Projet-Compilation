# Compilateur Algorithme → C / Java / Python

## À propos

Ce projet implémente un compilateur pédagogique capable de traduire un langage algorithmique en français vers trois langages de programmation : C, Java et Python. Il s'agit d'un outil d'apprentissage conçu pour illustrer les principes fondamentaux de la compilation et de la traduction de langages.

Le compilateur effectue une analyse lexicale complète, construit un arbre syntaxique selon une grammaire LL(1), puis génère du code optimisé dans le langage cible choisi.

## Fonctionnalités

Le compilateur prend en charge les éléments algorithmiques suivants :

- Déclaration de variables (entiers, réels, chaînes)
- Tableaux unidimensionnels
- Opérations arithmétiques et logiques
- Structures conditionnelles (SI/SINON)
- Boucles itératives (TANTQUE, POUR)
- Entrées/sorties (LIRE, AFFICHER)
- Fonctions avec paramètres et valeurs de retour

## Exemple d'utilisation

Voici un programme simple écrit en langage algorithmique :

```
LANGAGE : PYTHON

VAR
    x : ENTIER;
    y : ENTIER;

DEBUT
    LIRE(x);
    y <- x + 5;
    AFFICHER(y);
FIN
```

Ce programme sera traduit en Python comme suit :

```python
x = 0
y = 0

x = int(input())
y = x + 5
print(y)
```

## Installation et compilation

### Prérequis

- Compilateur GCC (pour compiler le compilateur lui-même)
- Système Unix/Linux ou Windows avec MinGW

### Étapes

1. Clonez ou téléchargez le projet
2. Compilez le fichier source :

```bash
gcc main.c -o compilateur
```

3. Créez votre programme algorithmique dans `text.txt`
4. Exécutez le compilateur :

```bash
./compilateur
```

Le code généré s'affichera dans la console.

## Structure du projet

- `main.c` : contient l'analyseur lexical, le parseur et le générateur de code
- `text.txt` : fichier d'entrée contenant le programme algorithmique à compiler
- `README.md` : documentation du projet

## Choix du langage cible

Le langage de sortie se spécifie directement dans le fichier algorithmique avec la directive :

```
LANGAGE : C
```

ou

```
LANGAGE : JAVA
```

ou

```
LANGAGE : PYTHON
```

## Architecture technique

Le compilateur utilise une approche classique en trois phases :

1. **Analyse lexicale** : découpage du code source en tokens (mots-clés, identifiants, opérateurs)
2. **Analyse syntaxique** : vérification de la structure du programme selon une grammaire LL(1)
3. **Génération de code** : production du code cible dans le langage choisi

Une table des symboles permet de gérer les variables et leurs types tout au long du processus de compilation.

## Perspectives d'évolution

Plusieurs améliorations pourraient être apportées :

- Gestion d'erreurs plus détaillée avec numéros de ligne
- Support des types composés (structures, enregistrements)
- Génération directe dans des fichiers (`.c`, `.java`, `.py`)
- Optimisations du code généré
- Interface graphique pour faciliter l'utilisation
- Débogueur intégré

## Contexte pédagogique

Ce projet a été développé dans le cadre de l'apprentissage des compilateurs et de la théorie des langages. Il permet de mettre en pratique les concepts d'automates, de grammaires formelles, et d'analyse syntaxique vus en cours.

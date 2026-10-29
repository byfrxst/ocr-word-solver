# OCR Word Search Solver
## Contrat d'Interface et Spécifications Logicielles

* **Équipe Projet :** EPITA S3 TLS-G8
* **Date de rendu :** 30 octobre 2026

## Résumé

Ce document définit les spécifications techniques et les contrats d'interface entre les différents modules du projet OCR Word Search Solver. L'objectif est de garantir un découpage modulaire rigoureux permettant un développement en parallèle sans conflits d'intégration.

---

## 1. Normes de Développement

* **Langage :** C.
* **Compilation :** Options obligatoires `-Wall -Wextra -Werror`.
* **Style de code :** Lignes de 80 colonnes maximum, pas d'espaces de fin de ligne, et utilisation de l'anglais pour tous les identifiants et commentaires.
* **Gestion mémoire :** Traçage rigoureux des fuites via `valgrind` ou `-fsanitize=address`.

---

## 2. Contrats d'Interface

Pour assurer la transition entre le traitement d'image, le réseau de neurones et l'algorithme de résolution, les structures de données partagées suivantes sont adoptées :

### 2.1. Entrée du Réseau de Neurones (Module Image $\rightarrow$ Neurones)

Le module de traitement d'image fournit au réseau de neurones chaque caractère extrait sous forme d'une structure normalisée :

```c
typedef struct {
    int width;             // Largeur de l'image (ex: 16 pixels)
    int height;            // Hauteur de l'image (ex: 16 pixels)
    unsigned char *pixels; // Tableau 1D binarisé (0 = fond, 1 = trait)
} CharacterImage;
```

### 2.2. Sortie du Réseau de Neurones / Entrée du Solver (Neurones $\rightarrow$ Solver)

Une fois les caractères reconnus, le réseau de neurones et la phase de reconstruction transmettent les données structurées prêtes à l'algorithme de recherche :

```c
typedef struct {
    // Matrice 2D représentant la grille de mots cachés
    char **grid;
    int grid_rows;
    int grid_cols;
    
    // Tableau des mots de la liste à rechercher
    char **words;
    int word_count;
} SolvedData;
```
/*
- Programme autonome d'entrainement et d'evaluation du reseau de neurones (MLP).
- Charge les images PNG du dataset (dossiers A a Z), les normalise en 16x16
- avec exactement les memes fonctions que le module Image, decoupe les donnees
- en trois ensembles (80% entrainement, 10% validation, 10% test final), puis
- sauvegarde les poids entraines dans letters_16x16.weights.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <SDL2/SDL.h>

#include "network.h"
#include "preprocessing.h"
#include "segmentation.h"

#define INPUT_SIZE (CHARACTER_SIZE * CHARACTER_SIZE)
#define NUM_CLASSES 26
#define DEFAULT_DATASET "/Users/noahozenne/Developer/epita/s3/LetterLab-Lite"
#define WEIGHTS_OUTPUT "letters_16x16.weights"

/* Verifie qu'un fichier possede bien l'extension ".png" (ignore .DS_Store, etc.) */
int has_png_extension(const char *name)
{
    size_t len = strlen(name);
    return len > 4 && strcmp(name + len - 4, ".png") == 0;
}

/*
- Determine la boite englobante serree autour des pixels d'encre (valeur 1).
- Permet a extract_character() de centrer et redimensionner la lettre
- exactement comme lorsqu'elle est extraite d'une vraie grille de mots meles.
 */
Box find_tight_box(const BinaryImage *bin)
{
    int min_x = bin->width;
    int min_y = bin->height;
    int max_x = -1;
    int max_y = -1;

    for (int y = 0; y < bin->height; y++)
    {
        for (int x = 0; x < bin->width; x++)
        {
            if (bin->pixels[y * bin->width + x])
            {
                if (x < min_x) min_x = x;
                if (y < min_y) min_y = y;
                if (x > max_x) max_x = x;
                if (y > max_y) max_y = y;
            }
        }
    }

    /* Secours si l'image est completement blanche (aucun pixel d'encre) */
    if (max_x < min_x || max_y < min_y)
    {
        Box full = {0, 0, bin->width, bin->height};
        return full;
    }

    Box box = {min_x, min_y, max_x - min_x + 1, max_y - min_y + 1};
    return box;
}

/*
- Charge une image PNG, applique la chaine de pretraitement du projet
- (niveaux de gris, seuillage d'Otsu, binarisation) puis la normalise en
- grille 16x16 convertie en vecteur de 256 doubles pour le MLP.
 */
double *image_to_input(const char *path)
{
    SDL_Surface *surf = load_image(path);
    if (!surf)
        return NULL;

    to_grayscale(surf);
    int thresh = otsu_threshold(surf);
    to_black_and_white(surf, thresh);

    BinaryImage *bin = surface_to_binary(surf);
    SDL_FreeSurface(surf);
    if (!bin)
        return NULL;

    Box box = find_tight_box(bin);
    CharacterImage *ch = extract_character(bin, box);
    free_binary_image(bin);
    if (!ch)
        return NULL;

    double *vec = malloc(INPUT_SIZE * sizeof(double));
    if (vec)
    {
        for (int i = 0; i < INPUT_SIZE; i++)
            vec[i] = (double)ch->pixels[i];
    }

    free_character(ch);
    return vec;
}

/*
- Parcourt les 26 dossiers (A a Z) du dataset, convertit chaque image PNG
- en vecteur d'entree et cree le vecteur cible en one-hot encoding
- (1.0 sur l'indice de la lettre attendue, 0.0 sur les 25 autres).
 */
int load_dataset(const char *root_dir, double ***out_inputs,
                 double ***out_targets)
{
    int capacity = 4096;
    int count = 0;
    double **inputs = malloc((size_t)capacity * sizeof(double *));
    double **targets = malloc((size_t)capacity * sizeof(double *));
    if (!inputs || !targets)
    {
        free(inputs);
        free(targets);
        return -1;
    }

    for (int c = 0; c < NUM_CLASSES; c++)
    {
        char class_dir[512];
        snprintf(class_dir, sizeof(class_dir), "%s/%c", root_dir, 'A' + c);

        DIR *dir = opendir(class_dir);
        if (!dir)
        {
            fprintf(stderr, "Impossible d'ouvrir %s\n", class_dir);
            continue;
        }

        struct dirent *entry;
        while ((entry = readdir(dir)) != NULL)
        {
            /* Ignore les fichiers caches (., .., .DS_Store) et les non-PNG */
            if (entry->d_name[0] == '.' || !has_png_extension(entry->d_name))
                continue;

            char img_path[2048];
            snprintf(img_path, sizeof(img_path), "%s/%s",
                     class_dir, entry->d_name);

            double *vec = image_to_input(img_path);
            if (!vec)
                continue;

            double *target = calloc(NUM_CLASSES, sizeof(double));
            if (!target)
            {
                free(vec);
                continue;
            }
            target[c] = 1.0;

            /* Double la capacite des tableaux des qu'ils sont pleins */
            if (count >= capacity)
            {
                capacity *= 2;
                double **new_in =
                    realloc(inputs, (size_t)capacity * sizeof(double *));
                if (new_in)
                    inputs = new_in;

                double **new_tg =
                    realloc(targets, (size_t)capacity * sizeof(double *));
                if (new_tg)
                    targets = new_tg;

                if (!new_in || !new_tg)
                {
                    free(vec);
                    free(target);
                    closedir(dir);
                    *out_inputs = inputs;
                    *out_targets = targets;
                    return count;
                }
            }

            inputs[count] = vec;
            targets[count] = target;
            count++;
        }
        closedir(dir);
        printf("Classe %c chargee (%d images au total)\n", 'A' + c, count);
    }

    *out_inputs = inputs;
    *out_targets = targets;
    return count;
}

/*
- Calcule le taux de bonnes predictions du reseau sur un ensemble donne
- en comparant le neurone le plus actif (argmax) a la classe attendue.
 */
double evaluate_accuracy(Network *net, double **inputs,
                         double **targets, int size)
{
    int correct = 0;
    for (int i = 0; i < size; i++)
    {
        double *out = forward_propagation(net, inputs[i]);
        int pred = 0;
        int truth = 0;
        for (int k = 1; k < NUM_CLASSES; k++)
        {
            if (out[k] > out[pred]) pred = k;
            if (targets[i][k] > targets[i][truth]) truth = k;
        }
        if (pred == truth)
            correct++;
    }
    return ((double)correct / size) * 100.0;
}

int main(int argc, char *argv[])
{
    /* Arguments optionnels : ./network [chemin_dataset] [epochs] [learning_rate] */
    const char *dataset_path = (argc >= 2) ? argv[1] : DEFAULT_DATASET;
    int epochs = (argc >= 3) ? atoi(argv[2]) : 15;
    double lr = (argc >= 4) ? atof(argv[3]) : 0.1;

    /* Architecture attendue par main_app.c : 256 entrees -> 64 caches -> 26 sorties */
    int layer_sizes[3] = {INPUT_SIZE, 64, NUM_CLASSES};
    Network *net = create_network(3, layer_sizes);
    if (!net)
    {
        fprintf(stderr, "Erreur creation reseau\n");
        return 1;
    }

    printf("Chargement du dataset depuis : %s\n", dataset_path);
    double **inputs = NULL;
    double **targets = NULL;
    int total = load_dataset(dataset_path, &inputs, &targets);
    if (total <= 10)
    {
        fprintf(stderr, "Dataset vide ou introuvable (%d images)\n", total);
        free_network(net);
        return 1;
    }

    /*
- Melange aleatoire complet (Fisher-Yates) avant le decoupage 80 / 10 / 10,
- afin que chaque sous-ensemble contienne une repartition equilibree de A a Z.
     */
    for (int i = total - 1; i > 0; i--)
    {
        int j = rand() % (i + 1);
        double *tmp_in = inputs[i];
        inputs[i] = inputs[j];
        inputs[j] = tmp_in;

        double *tmp_tg = targets[i];
        targets[i] = targets[j];
        targets[j] = tmp_tg;
    }

    /* Decoupage standard en 3 ensembles : 80% Train / 10% Validation / 10% Test */
    int train_size = (total * 8) / 10;
    int val_size = (total - train_size) / 2;
    int test_size = total - train_size - val_size;

    printf("\nDecoupage : %d train / %d validation / %d test\n",
           train_size, val_size, test_size);
    printf("Entrainement sur %d images (%d epochs, lr=%.3f)...\n",
           train_size, epochs, lr);
    train(net, inputs, targets, train_size, epochs, lr);

    /* Score de validation (sert a ajuster architecture, epochs et learning rate) */
    double val_acc = evaluate_accuracy(net, inputs + train_size,
                                       targets + train_size, val_size);
    printf("\nPrecision validation (%d images) : %.2f%%\n",
           val_size, val_acc);

    /* Score de test final (mesure neutre sur des images jamais utilisees) */
    double test_acc = evaluate_accuracy(net, inputs + train_size + val_size,
                                        targets + train_size + val_size, test_size);
    printf("Precision test final (%d images) : %.2f%%\n",
           test_size, test_acc);

    if (save_weights(net, WEIGHTS_OUTPUT))
        printf("\nPoids sauvegardes dans : %s\n", WEIGHTS_OUTPUT);
    else
        fprintf(stderr, "\nErreur sauvegarde %s\n", WEIGHTS_OUTPUT);

    /* Liberation propre de toute la memoire allouee */
    for (int i = 0; i < total; i++)
    {
        free(inputs[i]);
        free(targets[i]);
    }
    free(inputs);
    free(targets);
    free_network(net);
    return 0;
}
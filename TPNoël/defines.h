/**
 * \file defines.h
 * \brief Fichier de déclaration des constantes et types de base.
 * \author Sébastien Angibaud (modifié par le binôme)
 */

#ifndef DEFINES_H
#define DEFINES_H

#include <QString>

#define VERSION "1.0"

// Les ressources (feuille de style) sont intégrées à l'exécutable grâce au
// fichier ressources.qrc : le chemin ":/" fonctionne quel que soit le dossier
// de build (Qt 5 ou Qt 6), plus besoin d'adapter le chemin relatif.
#define APPLICATION_DIR ":/"

// ---------------------------------------------------------------------------
// Dimensions du terrain
// ---------------------------------------------------------------------------
/** \brief Nombre de colonnes de la grille. */
const int NB_COLONNES = 15;
/** \brief Nombre de lignes de la grille. */
const int NB_LIGNES = 10;
/** \brief Taille d'une case en pixels "pixel art" (avant agrandissement). */
const int TAILLE_SPRITE = 16;
/** \brief Facteur d'agrandissement des pixels à l'écran. */
const int ECHELLE = 3;

// ---------------------------------------------------------------------------
// Règles du jeu
// ---------------------------------------------------------------------------
/** \brief Nombre de cadeaux à rapporter au traîneau. */
const int NB_CADEAUX = 9;
/** \brief Nombre maximum de cadeaux dans la hotte. */
const int CAPACITE_HOTTE = 3;
/** \brief Nombre de vies au début de la partie. */
const int NB_VIES_DEPART = 3;
/** \brief Période de déplacement des cadeaux (ms). */
const int PERIODE_CADEAUX_MS = 1000;
/** \brief Période de déplacement des lutins en difficulté normale (ms). */
const int PERIODE_LUTINS_MS = 500;

// ---------------------------------------------------------------------------
// Types énumérés
// ---------------------------------------------------------------------------
/** \brief Contenu fixe d'une case de la grille. */
enum TypeCase { VIDE, SAPIN, TRAINEAU };

/** \brief Les quatre directions de déplacement. */
enum Direction { HAUT, BAS, GAUCHE, DROITE };

/** \brief Les différents états d'une partie. */
enum EtatPartie { EN_COURS, EN_PAUSE, GAGNEE, PERDUE };

/** \brief Niveau de difficulté (vitesse des lutins). */
enum Difficulte { FACILE, NORMALE, DIFFICILE };

#endif // DEFINES_H

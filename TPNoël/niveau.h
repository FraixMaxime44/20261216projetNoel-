/**
 * \file niveau.h
 * \brief Fichier de déclaration de la classe Niveau (le terrain et ses occupants).
 */

#ifndef NIVEAU_H
#define NIVEAU_H

#include "cadeau.h"
#include "defines.h"
#include "joueur.h"
#include "lutin.h"
#include "yeti.h"

#include <QPoint>
#include <QVector>

#include <random>

/** -----------------------------------------------------------
    * \Class Niveau
    * \Brief Le terrain de jeu : grille fixe (vide, sapins, traîneau), Père Noël,
    *        cadeaux et lutins. Applique toutes les règles du jeu
    *        (déplacements, ramassage, dépôt, contacts).
*/
class Niveau
{
public:
    // Constructeur
    Niveau();

    void reset();
    void chargerNiveauInitial();
    void genererAleatoire( int numeroNiveau );
    int version() const;

    // Interrogation du terrain
    bool estDansTerrain( const QPoint & position ) const;
    bool estAccessible( const QPoint & position ) const;
    TypeCase typeCase( const QPoint & position ) const;
    QPoint traineau() const;

    // Déplacements (chacun applique ensuite les règles d'interaction)
    bool deplacerJoueur( Direction direction );
    void deplacerCadeaux();
    void deplacerLutins();

    // État de la partie
    bool estGagne() const;
    bool estPerdu() const;
    int nbDeposes() const;
    int nbCadeauxDisponibles() const;

    // Accès aux objets du niveau
    const Joueur & joueur() const;
    Joueur & joueur();
    Cadeau & cadeau( int indice );
    Lutin & lutin( int indice );
    int nbLutins() const;
    const QVector<Cadeau> & cadeaux() const;
    const QVector<Lutin> & lutins() const;
    const QVector<Yeti> & yetis() const;

    // Fonctionnalité personnelle : obstacles (sapins) activables
    void setSapinsActifs( bool actifs );
    bool sapinsActifs() const;

    // Fonctionnalité personnelle : un yéti dès le niveau 1 (désactivable)
    void setYetiNiveau1( bool actif );
    bool yetiNiveau1() const;

    void verifierInteractions();


private:
    void construireGrille();
    bool toutEstAccessible() const;
    void deplacerYetis();
    void verifierContactLutins();
    void verifierRamassage();
    void verifierTraineau();
    void deposerHotte();

    /** \brief Contenu fixe de chaque case : m_grille[ligne][colonne]. */
    TypeCase m_grille[NB_LIGNES][NB_COLONNES];

    /** \brief Case du traîneau (en bas à gauche). */
    QPoint m_traineau;

    /** \brief Le Père Noël. */
    Joueur m_joueur;

    /** \brief Les neuf cadeaux. */
    QVector<Cadeau> m_cadeaux;

    /** \brief Les lutins (un horizontal, un vertical). */
    QVector<Lutin> m_lutins;

    /** \brief Les yétis (aucun au niveau 1 ; mode infini seulement). */
    QVector<Yeti> m_yetis;

    /** \brief Les cases occupées par un sapin. */
    QVector<QPoint> m_sapins;

    /** \brief Change à chaque nouveau terrain (l'affichage sait qu'il doit se redessiner). */
    int m_version;

    /** \brief Les yétis n'avancent qu'un tour de lutin sur deux. */
    int m_tourYeti;

    /** \brief Nombre de cadeaux déposés dans le traîneau. */
    int m_nbDeposes;

    /** \brief Vrai si les sapins (obstacles) sont placés sur le terrain. */
    bool m_sapinsActifs;

    /** \brief Vrai si un yéti est présent dès le niveau 1 (ajout personnel). */
    bool m_yetiNiveau1;

    /** \brief Générateur aléatoire pour la direction des cadeaux. */
    std::mt19937 m_generateur;
};

#endif // NIVEAU_H

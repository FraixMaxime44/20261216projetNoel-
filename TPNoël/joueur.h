/**
 * \file joueur.h
 * \brief Fichier de déclaration de la classe Joueur (le Père Noël).
 */

#ifndef JOUEUR_H
#define JOUEUR_H

#include <QPoint>

/** -----------------------------------------------------------
    * \Class Joueur
    * \Brief Le Père Noël : sa position, ses vies, sa hotte et son nombre de pas.
*/
class Joueur
{
public:
    // Constructeur
    Joueur();

    void reset( const QPoint & depart );

    // Déplacements
    QPoint position() const;
    void deplacer( const QPoint & nouvellePosition );
    void teleporter( const QPoint & nouvellePosition );

    // Gestion de la hotte
    bool hottePleine() const;
    bool ajouterCadeau();
    int viderHotte();
    int nbCadeauxHotte() const;

    // Gestion des vies et du score
    void perdreVie();
    int vies() const;
    int nbPas() const;


private:
    /** \brief Case occupée par le Père Noël. */
    QPoint m_position;

    /** \brief Nombre de vies restantes. */
    int m_vies;

    /** \brief Nombre de cadeaux transportés dans la hotte (0 à CAPACITE_HOTTE). */
    int m_hotte;

    /** \brief Nombre de pas effectués depuis le début de la partie. */
    int m_nbPas;
};

#endif // JOUEUR_H

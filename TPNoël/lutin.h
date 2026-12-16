/**
 * \file lutin.h
 * \brief Fichier de déclaration de la classe Lutin (ennemi).
 */

#ifndef LUTIN_H
#define LUTIN_H

#include <QPoint>

/** -----------------------------------------------------------
    * \Class Lutin
    * \Brief Un lutin farceur qui patrouille en ligne droite (horizontale ou verticale)
    *        entre deux bornes et fait demi-tour aux extrémités.
*/
class Lutin
{
public:
    // Constructeur
    Lutin( const QPoint & depart = QPoint( 0, 0 ), bool horizontal = true,
           int borneMin = 0, int borneMax = 0 );

    void reset();
    void avancer();

    QPoint position() const;
    bool estHorizontal() const;
    int borneMin() const;
    int borneMax() const;
    int sens() const;


private:
    /** \brief Case de départ (utilisée pour recommencer). */
    QPoint m_depart;

    /** \brief Case actuelle. */
    QPoint m_position;

    /** \brief Vrai : patrouille horizontale (sur une ligne), faux : verticale (sur une colonne). */
    bool m_horizontal;

    /** \brief Première case du parcours (colonne ou ligne selon m_horizontal). */
    int m_borneMin;

    /** \brief Dernière case du parcours. */
    int m_borneMax;

    /** \brief Sens actuel du déplacement : +1 ou -1. */
    int m_sens;
};

#endif // LUTIN_H

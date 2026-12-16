/**
 * \file lutin.cpp
 * \brief Fichier d'implémentation de la classe Lutin.
 */

#include "lutin.h"

#include "defines.h"


/** -----------------------------------------------------------
    * \Brief Constructeur de la classe Lutin.
    * \param depart La case de départ.
    * \param horizontal Vrai pour une patrouille horizontale, faux pour verticale.
    * \param borneMin Première case du parcours.
    * \param borneMax Dernière case du parcours.
*/
Lutin::Lutin( const QPoint & depart, bool horizontal, int borneMin, int borneMax )
    : m_depart( depart ),
      m_position( depart ),
      m_horizontal( horizontal ),
      m_borneMin( borneMin ),
      m_borneMax( borneMax ),
      m_sens( 1 )
{
}

/** -----------------------------------------------------------
    * \Brief Remet le lutin à sa position et dans son sens de départ.
*/
void Lutin::reset()
{
    m_position = m_depart;
    m_sens = 1;
}

/** -----------------------------------------------------------
    * \Brief Avance le lutin d'une case ; demi-tour s'il est au bout du parcours.
*/
void Lutin::avancer()
{
    int coordonnee = m_horizontal ? m_position.x() : m_position.y();

    // au bout du parcours : on fait demi-tour
    if ( coordonnee + m_sens > m_borneMax || coordonnee + m_sens < m_borneMin )
        m_sens = -m_sens;

    coordonnee += m_sens;

    if ( m_horizontal )
        m_position.setX( coordonnee );
    else
        m_position.setY( coordonnee );
}

/** -----------------------------------------------------------
    * \Brief Retourne la case du lutin.
*/
QPoint Lutin::position() const
{
    return m_position;
}

/** -----------------------------------------------------------
    * \Brief Indique si la patrouille est horizontale.
*/
bool Lutin::estHorizontal() const
{
    return m_horizontal;
}

/** -----------------------------------------------------------
    * \Brief Retourne la première case du parcours.
*/
int Lutin::borneMin() const
{
    return m_borneMin;
}

/** -----------------------------------------------------------
    * \Brief Retourne la dernière case du parcours.
*/
int Lutin::borneMax() const
{
    return m_borneMax;
}

/** -----------------------------------------------------------
    * \Brief Retourne le sens actuel du déplacement (+1 ou -1).
*/
int Lutin::sens() const
{
    return m_sens;
}

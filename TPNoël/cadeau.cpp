/**
 * \file cadeau.cpp
 * \brief Fichier d'implémentation de la classe Cadeau.
 */

#include "cadeau.h"

#include "defines.h"


/** -----------------------------------------------------------
    * \Brief Constructeur de la classe Cadeau.
    * \param depart La case de départ du cadeau.
    * \param couleur La couleur du paquet.
*/
Cadeau::Cadeau( const QPoint & depart, const QColor & couleur )
    : m_positionDepart( depart ),
      m_position( depart ),
      m_couleur( couleur ),
      m_ramasse( false )
{
}

/** -----------------------------------------------------------
    * \Brief Remet le cadeau à sa position de départ, disponible.
*/
void Cadeau::reset()
{
    m_position = m_positionDepart;
    m_ramasse = false;
}

/** -----------------------------------------------------------
    * \Brief Retourne la case du cadeau.
*/
QPoint Cadeau::position() const
{
    return m_position;
}

/** -----------------------------------------------------------
    * \Brief Change la case du cadeau (la validité est vérifiée par le Niveau).
    * \param position La nouvelle case.
*/
void Cadeau::setPosition( const QPoint & position )
{
    m_position = position;
}

/** -----------------------------------------------------------
    * \Brief Indique si le cadeau est encore sur le terrain.
*/
bool Cadeau::estDisponible() const
{
    return ! m_ramasse;
}

/** -----------------------------------------------------------
    * \Brief Marque le cadeau comme ramassé : il disparaît et ne bouge plus.
*/
void Cadeau::ramasser()
{
    m_ramasse = true;
}

/** -----------------------------------------------------------
    * \Brief Retourne la couleur du paquet (pour l'affichage).
*/
QColor Cadeau::couleur() const
{
    return m_couleur;
}

/**
 * \file yeti.cpp
 * \brief Fichier d'implémentation de la classe Yeti.
 */

#include "yeti.h"

#include <QtGlobal>

/** -----------------------------------------------------------
    * \Brief Constructeur.
    * \param depart La tanière du yéti (case de départ).
*/
Yeti::Yeti( const QPoint & depart )
    : m_depart( depart ),
      m_position( depart )
{
}

/** -----------------------------------------------------------
    * \Brief Renvoie le yéti dans sa tanière.
*/
void Yeti::reset()
{
    m_position = m_depart;
}

/** -----------------------------------------------------------
    * \Brief Retourne la case actuelle du yéti.
*/
QPoint Yeti::position() const
{
    return m_position;
}

/** -----------------------------------------------------------
    * \Brief Place le yéti sur une case (le Niveau vérifie qu'elle est libre).
*/
void Yeti::setPosition( const QPoint & position )
{
    m_position = position;
}

/** -----------------------------------------------------------
    * \Brief Les cases voisines qui rapprochent le yéti de sa cible, la meilleure
    *        en premier : il réduit d'abord l'écart le plus grand (horizontal ou vertical).
    * \param cible La case visée (celle du Père Noël).
    * \return Zéro, une ou deux cases candidates.
*/
QVector<QPoint> Yeti::casesVers( const QPoint & cible ) const
{
    const int dx = cible.x() - m_position.x(), dy = cible.y() - m_position.y();
    QVector<QPoint> cases;
    const QPoint pasX = m_position + QPoint( dx > 0 ? 1 : -1, 0 );
    const QPoint pasY = m_position + QPoint( 0, dy > 0 ? 1 : -1 );

    if ( qAbs( dx ) >= qAbs( dy ) )
    {
        if ( dx != 0 ) cases.append( pasX );
        if ( dy != 0 ) cases.append( pasY );
    }
    else
    {
        cases.append( pasY );
        if ( dx != 0 ) cases.append( pasX );
    }
    return cases;
}

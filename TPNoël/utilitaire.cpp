/**
 * \file utilitaire.cpp
 * \brief Fichier d'implémentation de la classe utilitaire.
 * \author Sébastien Angibaud (modifié par le binôme)
 */

#include "utilitaire.h"

/** -----------------------------------------------------------
    * \Brief Constructeur par défaut de la classe Utilitaire.
*/
Utilitaire::Utilitaire()
{

}

/** -----------------------------------------------------------
    * \Brief Retourne le chemin relatif du fichier donné en paramètre.
    * \param filename Le nom du fichier demandé.
    * \return Le chemin relatif du fichier demandé.
*/
QString Utilitaire::relativeFileName( QString fileName )
{
    return QString( APPLICATION_DIR ).append(fileName);
}

/** -----------------------------------------------------------
    * \Brief Retourne la case voisine d'une position dans une direction.
    * \param position La case de départ.
    * \param direction La direction du déplacement.
    * \return La case voisine (elle peut être hors du terrain).
*/
QPoint Utilitaire::caseVoisine( const QPoint & position, Direction direction )
{
    switch ( direction )
    {
        case HAUT :   return QPoint( position.x(), position.y() - 1 );
        case BAS :    return QPoint( position.x(), position.y() + 1 );
        case GAUCHE : return QPoint( position.x() - 1, position.y() );
        case DROITE : return QPoint( position.x() + 1, position.y() );
    }
    return position;
}

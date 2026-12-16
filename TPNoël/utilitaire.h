/**
 * \file utilitaire.h
 * \brief Fichier de déclaration de la classe utilitaire.
 * \author Sébastien Angibaud (modifié par le binôme)
 */

#ifndef UTILITAIRE_H
#define UTILITAIRE_H

#include "defines.h"

#include <QPoint>
#include <QString>

/** -----------------------------------------------------------
    * \Class Utilitaire
    * \Brief Déclaration de la classe Utilitaire regroupant les méthodes utiles à l'application.
*/
class Utilitaire
{
public:
    // Constructeur
    Utilitaire();

    // Méthodes statiques accessibles sans instanciation de la classe utilitaire
    static QString relativeFileName( QString fileName );
    static QPoint caseVoisine( const QPoint & position, Direction direction );
};

#endif // UTILITAIRE_H

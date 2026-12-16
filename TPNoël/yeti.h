/**
 * \file yeti.h
 * \brief Fichier de déclaration de la classe Yeti (ennemi du mode infini).
 */

#ifndef YETI_H
#define YETI_H

#include <QPoint>
#include <QVector>

/** -----------------------------------------------------------
    * \Class Yeti
    * \Brief Un yéti : contrairement aux lutins (qui patrouillent), il poursuit
    *        le Père Noël, une case à la fois. Il n'apparaît que dans les niveaux
    *        aléatoires du mode infini (ajout personnel).
*/
class Yeti
{
public:
    // Constructeur
    Yeti( const QPoint & depart = QPoint( 0, 0 ) );

    void reset();

    QPoint position() const;
    void setPosition( const QPoint & position );

    QVector<QPoint> casesVers( const QPoint & cible ) const;

private:
    /** \brief Sa tanière : case de départ (il y retourne après un contact). */
    QPoint m_depart;

    /** \brief Case actuelle. */
    QPoint m_position;
};

#endif // YETI_H

/**
 * \file cadeau.h
 * \brief Fichier de déclaration de la classe Cadeau.
 */

#ifndef CADEAU_H
#define CADEAU_H

#include <QColor>
#include <QPoint>

/** -----------------------------------------------------------
    * \Class Cadeau
    * \Brief Un cadeau perdu : il se déplace au hasard tant qu'il n'est pas ramassé.
*/
class Cadeau
{
public:
    // Constructeur
    Cadeau( const QPoint & depart = QPoint( 0, 0 ), const QColor & couleur = Qt::red );

    void reset();

    QPoint position() const;
    void setPosition( const QPoint & position );

    QColor couleur() const;
    bool estDisponible() const;
    void ramasser();


private:
    /** \brief Case de départ (utilisée pour recommencer). */
    QPoint m_positionDepart;

    /** \brief Case actuelle. */
    QPoint m_position;

    /** \brief Couleur du paquet. */
    QColor m_couleur;

    /** \brief Vrai si le cadeau a été ramassé (il n'est plus sur le terrain). */
    bool m_ramasse;
};

#endif // CADEAU_H

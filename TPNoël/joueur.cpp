/**
 * \file joueur.cpp
 * \brief Fichier d'implémentation de la classe Joueur.
 */

#include "joueur.h"

#include "defines.h"


/** -----------------------------------------------------------
    * \Brief Constructeur par défaut : joueur en (0,0), 3 vies, hotte vide.
*/
Joueur::Joueur()
{
    reset( QPoint( 0, 0 ) );
}

/** -----------------------------------------------------------
    * \Brief Remet le joueur dans son état de début de partie.
    * \param depart La case de départ (le traîneau).
*/
void Joueur::reset( const QPoint & depart )
{
    m_position = depart;
    m_vies = NB_VIES_DEPART;
    m_hotte = 0;
    m_nbPas = 0;
}

/** -----------------------------------------------------------
    * \Brief Retourne la case occupée par le joueur.
*/
QPoint Joueur::position() const
{
    return m_position;
}

/** -----------------------------------------------------------
    * \Brief Déplace le joueur d'un pas (la case a déjà été validée par le Niveau).
    * \param nouvellePosition La nouvelle case.
*/
void Joueur::deplacer( const QPoint & nouvellePosition )
{
    m_position = nouvellePosition;
    m_nbPas++;
}

/** -----------------------------------------------------------
    * \Brief Place le joueur sur une case sans compter de pas (retour au traîneau).
    * \param nouvellePosition La nouvelle case.
*/
void Joueur::teleporter( const QPoint & nouvellePosition )
{
    m_position = nouvellePosition;
}

/** -----------------------------------------------------------
    * \Brief Indique si la hotte est pleine.
*/
bool Joueur::hottePleine() const
{
    return m_hotte >= CAPACITE_HOTTE;
}

/** -----------------------------------------------------------
    * \Brief Ajoute un cadeau dans la hotte si elle n'est pas pleine.
    * \return true si le cadeau a été ajouté.
*/
bool Joueur::ajouterCadeau()
{
    if ( hottePleine() )
        return false;

    m_hotte++;
    return true;
}

/** -----------------------------------------------------------
    * \Brief Vide la hotte.
    * \return Le nombre de cadeaux qui étaient dans la hotte.
*/
int Joueur::viderHotte()
{
    int nb = m_hotte;
    m_hotte = 0;
    return nb;
}

/** -----------------------------------------------------------
    * \Brief Retourne le nombre de cadeaux dans la hotte.
*/
int Joueur::nbCadeauxHotte() const
{
    return m_hotte;
}

/** -----------------------------------------------------------
    * \Brief Retire une vie au joueur (sans descendre sous zéro).
*/
void Joueur::perdreVie()
{
    if ( m_vies > 0 )
        m_vies--;
}

/** -----------------------------------------------------------
    * \Brief Retourne le nombre de vies restantes.
*/
int Joueur::vies() const
{
    return m_vies;
}

/** -----------------------------------------------------------
    * \Brief Retourne le nombre de pas effectués.
*/
int Joueur::nbPas() const
{
    return m_nbPas;
}

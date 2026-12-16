/**
 * \file niveau.cpp
 * \brief Fichier d'implémentation de la classe Niveau.
 */

#include "niveau.h"

#include "utilitaire.h"

#include <QDateTime>

/** -----------------------------------------------------------
    * \Brief Constructeur : construit la grille, place le traîneau,
    *        les 9 cadeaux et les 2 lutins.
*/
Niveau::Niveau()
    : m_traineau( 0, NB_LIGNES - 1 ),
      m_nbDeposes( 0 ),
      m_sapinsActifs( true ),
      m_generateur( static_cast<unsigned int>( QDateTime::currentMSecsSinceEpoch() ) )
{
    construireGrille();

    // les neuf cadeaux (positions de départ fixes, hors sapins et hors traîneau)
    const QPoint departs[NB_CADEAUX] = {
        QPoint( 2, 1 ), QPoint( 7, 1 ), QPoint( 13, 1 ),
        QPoint( 2, 5 ), QPoint( 7, 5 ), QPoint( 12, 5 ),
        QPoint( 5, 8 ), QPoint( 10, 8 ), QPoint( 14, 9 ) };
    const QColor couleurs[NB_CADEAUX] = {
        QColor( 220, 50, 50 ), QColor( 50, 110, 220 ), QColor( 150, 60, 200 ),
        QColor( 40, 170, 90 ), QColor( 240, 130, 30 ), QColor( 220, 60, 150 ),
        QColor( 30, 170, 190 ), QColor( 190, 40, 40 ), QColor( 90, 90, 210 ) };

    for ( int i = 0; i < NB_CADEAUX; ++i )
        m_cadeaux.append( Cadeau( departs[i], couleurs[i] ) );

    // deux lutins : l'un patrouille sur la ligne 3, l'autre sur la colonne 9.
    // Le traîneau (0,9) est hors de leurs parcours.
    m_lutins.append( Lutin( QPoint( 2, 3 ), true, 2, 13 ) );    // horizontal
    m_lutins.append( Lutin( QPoint( 9, 0 ), false, 0, 8 ) );    // vertical

    reset();
}

/** -----------------------------------------------------------
    * \Brief Place les sapins (obstacles) et le traîneau dans la grille.
    *        Les sapins ne sont ni sur le parcours des lutins ni sur le traîneau.
*/
void Niveau::construireGrille()
{
    for ( int ligne = 0; ligne < NB_LIGNES; ++ligne )
        for ( int colonne = 0; colonne < NB_COLONNES; ++colonne )
            m_grille[ligne][colonne] = VIDE;

    const QPoint sapins[] = {
        QPoint( 4, 1 ), QPoint( 4, 2 ), QPoint( 12, 1 ),
        QPoint( 3, 6 ), QPoint( 4, 6 ), QPoint( 6, 6 ),
        QPoint( 12, 6 ), QPoint( 13, 6 ), QPoint( 7, 8 ), QPoint( 12, 8 ) };

    if ( m_sapinsActifs )
        for ( const QPoint & s : sapins )
            m_grille[s.y()][s.x()] = SAPIN;

    m_grille[m_traineau.y()][m_traineau.x()] = TRAINEAU;
}

/** -----------------------------------------------------------
    * \Brief Rétablit le niveau de départ : positions, 9 cadeaux disponibles,
    *        3 vies, hotte vide et compteurs à zéro.
*/
void Niveau::reset()
{
    m_joueur.reset( m_traineau );
    m_nbDeposes = 0;

    for ( Cadeau & c : m_cadeaux )
        c.reset();

    for ( Lutin & l : m_lutins )
        l.reset();
}

/** -----------------------------------------------------------
    * \Brief Indique si une case est dans les limites du terrain.
*/
bool Niveau::estDansTerrain( const QPoint & position ) const
{
    return position.x() >= 0 && position.x() < NB_COLONNES
        && position.y() >= 0 && position.y() < NB_LIGNES;
}

/** -----------------------------------------------------------
    * \Brief Indique si une case peut être occupée (dans le terrain et sans sapin).
*/
bool Niveau::estAccessible( const QPoint & position ) const
{
    return estDansTerrain( position ) && typeCase( position ) != SAPIN;
}

/** -----------------------------------------------------------
    * \Brief Retourne le contenu fixe d'une case (VIDE si hors terrain).
*/
TypeCase Niveau::typeCase( const QPoint & position ) const
{
    if ( ! estDansTerrain( position ) )
        return VIDE;
    return m_grille[position.y()][position.x()];
}

/** -----------------------------------------------------------
    * \Brief Retourne la case du traîneau.
*/
QPoint Niveau::traineau() const
{
    return m_traineau;
}

/** -----------------------------------------------------------
    * \Brief Déplace le Père Noël d'une case s'il ne sort pas du terrain
    *        et ne rentre pas dans un sapin, puis applique les règles.
    * \param direction La direction demandée.
    * \return true si le déplacement a eu lieu.
*/
bool Niveau::deplacerJoueur( Direction direction )
{
    if ( estPerdu() )
        return false;

    QPoint cible = Utilitaire::caseVoisine( m_joueur.position(), direction );
    if ( ! estAccessible( cible ) )
        return false;

    m_joueur.deplacer( cible );
    verifierInteractions();
    return true;
}

/** -----------------------------------------------------------
    * \Brief Chaque cadeau disponible tire une direction au hasard et avance
    *        d'une case, sauf si la case est hors terrain, un sapin ou le traîneau.
    *        Plusieurs cadeaux peuvent partager une case.
*/
void Niveau::deplacerCadeaux()
{
    std::uniform_int_distribution<int> tirage( 0, 3 );

    for ( Cadeau & c : m_cadeaux )
    {
        if ( ! c.estDisponible() )
            continue;

        Direction direction = static_cast<Direction>( tirage( m_generateur ) );
        QPoint cible = Utilitaire::caseVoisine( c.position(), direction );

        if ( estAccessible( cible ) && typeCase( cible ) != TRAINEAU )
            c.setPosition( cible );
    }

    verifierInteractions();
}

/** -----------------------------------------------------------
    * \Brief Fait avancer chaque lutin d'une case, puis applique les règles.
*/
void Niveau::deplacerLutins()
{
    for ( Lutin & l : m_lutins )
        l.avancer();

    verifierInteractions();
}

/** -----------------------------------------------------------
    * \Brief Applique les règles après chaque déplacement :
    *        1) contact avec un lutin, 2) ramassage, 3) dépôt au traîneau.
*/
void Niveau::verifierInteractions()
{
    if ( estPerdu() )
        return;

    verifierContactLutins();
    if ( estPerdu() )
        return;

    verifierRamassage();
    verifierTraineau();
}

/** -----------------------------------------------------------
    * \Brief Contact avec un lutin : une vie en moins. S'il reste des vies,
    *        le Père Noël retourne au traîneau et y dépose sa hotte.
*/
void Niveau::verifierContactLutins()
{
    for ( const Lutin & l : m_lutins )
    {
        if ( l.position() == m_joueur.position() )
        {
            m_joueur.perdreVie();
            if ( m_joueur.vies() > 0 )
            {
                m_joueur.teleporter( m_traineau );
                deposerHotte();
            }
            return;     // une seule vie perdue par contact
        }
    }
}

/** -----------------------------------------------------------
    * \Brief Ramasse les cadeaux disponibles situés sur la case du Père Noël,
    *        dans la limite de la capacité de la hotte.
*/
void Niveau::verifierRamassage()
{
    for ( Cadeau & c : m_cadeaux )
    {
        if ( c.estDisponible() && c.position() == m_joueur.position() )
        {
            if ( m_joueur.ajouterCadeau() )
                c.ramasser();
        }
    }
}

/** -----------------------------------------------------------
    * \Brief Si le Père Noël est sur le traîneau, il dépose sa hotte.
*/
void Niveau::verifierTraineau()
{
    if ( m_joueur.position() == m_traineau )
        deposerHotte();
}

/** -----------------------------------------------------------
    * \Brief Transfère le contenu de la hotte dans le traîneau.
*/
void Niveau::deposerHotte()
{
    m_nbDeposes += m_joueur.viderHotte();
}

/** -----------------------------------------------------------
    * \Brief Victoire : les neuf cadeaux sont dans le traîneau.
*/
bool Niveau::estGagne() const
{
    return m_nbDeposes >= NB_CADEAUX;
}

/** -----------------------------------------------------------
    * \Brief Défaite : plus aucune vie.
*/
bool Niveau::estPerdu() const
{
    return m_joueur.vies() <= 0;
}

/** -----------------------------------------------------------
    * \Brief Retourne le nombre de cadeaux déposés dans le traîneau.
*/
int Niveau::nbDeposes() const
{
    return m_nbDeposes;
}

/** -----------------------------------------------------------
    * \Brief Retourne le nombre de cadeaux encore sur le terrain.
*/
int Niveau::nbCadeauxDisponibles() const
{
    int nb = 0;
    for ( const Cadeau & c : m_cadeaux )
        if ( c.estDisponible() )
            nb++;
    return nb;
}

/** -----------------------------------------------------------
    * \Brief Accès en lecture au Père Noël.
*/
const Joueur & Niveau::joueur() const
{
    return m_joueur;
}

/** -----------------------------------------------------------
    * \Brief Accès en écriture au Père Noël (utilisé par les tests).
*/
Joueur & Niveau::joueur()
{
    return m_joueur;
}

/** -----------------------------------------------------------
    * \Brief Accès à un cadeau (utilisé par les tests).
*/
Cadeau & Niveau::cadeau( int indice )
{
    return m_cadeaux[indice];
}

/** -----------------------------------------------------------
    * \Brief Accès à un lutin (utilisé par les tests).
*/
Lutin & Niveau::lutin( int indice )
{
    return m_lutins[indice];
}

/** -----------------------------------------------------------
    * \Brief Retourne le nombre de lutins.
*/
int Niveau::nbLutins() const
{
    return m_lutins.size();
}

/** -----------------------------------------------------------
    * \Brief Accès en lecture aux cadeaux (pour l'affichage).
*/
const QVector<Cadeau> & Niveau::cadeaux() const
{
    return m_cadeaux;
}

/** -----------------------------------------------------------
    * \Brief Accès en lecture aux lutins (pour l'affichage).
*/
const QVector<Lutin> & Niveau::lutins() const
{
    return m_lutins;
}

/** -----------------------------------------------------------
    * \Brief Active ou désactive les sapins (obstacles), puis recommence le niveau.
    * \param actifs Vrai pour placer les sapins.
*/
void Niveau::setSapinsActifs( bool actifs )
{
    m_sapinsActifs = actifs;
    construireGrille();
    reset();
}

/** -----------------------------------------------------------
    * \Brief Indique si les sapins sont présents.
*/
bool Niveau::sapinsActifs() const
{
    return m_sapinsActifs;
}

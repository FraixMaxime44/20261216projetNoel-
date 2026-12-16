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
      m_version( 0 ),
      m_tourYeti( 0 ),
      m_nbDeposes( 0 ),
      m_sapinsActifs( true ),
      m_yetiNiveau1( false ),
      m_generateur( static_cast<unsigned int>( QDateTime::currentMSecsSinceEpoch() ) )
{
    chargerNiveauInitial();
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

    if ( m_sapinsActifs )
        for ( const QPoint & s : m_sapins )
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

    for ( Yeti & y : m_yetis )
        y.reset();
    m_tourYeti = 0;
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

    // les yétis (mode infini) sont plus lents : un tour sur deux
    if ( ++m_tourYeti % 2 == 0 )
        deplacerYetis();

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

    // même règle pour un yéti ; en plus, il retourne dans sa tanière
    for ( Yeti & y : m_yetis )
    {
        if ( y.position() == m_joueur.position() )
        {
            m_joueur.perdreVie();
            if ( m_joueur.vies() > 0 )
            {
                m_joueur.teleporter( m_traineau );
                deposerHotte();
            }
            y.reset();
            return;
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
    chargerNiveauInitial();
}

/** -----------------------------------------------------------
    * \Brief Indique si les sapins sont présents.
*/
bool Niveau::sapinsActifs() const
{
    return m_sapinsActifs;
}

/** -----------------------------------------------------------
    * \Brief Ajoute ou retire le yéti du niveau 1, puis recommence le niveau.
    *        (Les niveaux aléatoires ont toujours leur yéti.)
    * \param actif Vrai pour qu'un yéti soit présent dès le niveau 1.
*/
void Niveau::setYetiNiveau1( bool actif )
{
    m_yetiNiveau1 = actif;
    chargerNiveauInitial();
}

/** -----------------------------------------------------------
    * \Brief Indique si un yéti est présent dès le niveau 1.
*/
bool Niveau::yetiNiveau1() const
{
    return m_yetiNiveau1;
}

/** -----------------------------------------------------------
    * \Brief Couleur du cadeau numéro i.
*/
static QColor couleurCadeau( int i )
{
    static const QColor couleurs[NB_CADEAUX] = {
        QColor( 220, 50, 50 ), QColor( 50, 110, 220 ), QColor( 150, 60, 200 ),
        QColor( 40, 170, 90 ), QColor( 240, 130, 30 ), QColor( 220, 60, 150 ),
        QColor( 30, 170, 190 ), QColor( 190, 40, 40 ), QColor( 90, 90, 210 ) };
    return couleurs[i % NB_CADEAUX];
}

/** -----------------------------------------------------------
    * \Brief Installe le niveau 1, toujours le même : c'est le jeu du cahier des
    *        charges (9 cadeaux, 2 lutins). Si l'option est activée, un yéti s'y ajoute.
*/
void Niveau::chargerNiveauInitial()
{
    m_sapins.clear();
    m_sapins << QPoint( 4, 1 ) << QPoint( 4, 2 ) << QPoint( 12, 1 )
             << QPoint( 3, 6 ) << QPoint( 4, 6 ) << QPoint( 6, 6 )
             << QPoint( 12, 6 ) << QPoint( 13, 6 ) << QPoint( 7, 8 ) << QPoint( 12, 8 );
    construireGrille();

    // les neuf cadeaux (positions de départ fixes, hors sapins et hors traîneau)
    const QPoint departs[NB_CADEAUX] = {
        QPoint( 2, 1 ), QPoint( 7, 1 ), QPoint( 13, 1 ),
        QPoint( 2, 5 ), QPoint( 7, 5 ), QPoint( 12, 5 ),
        QPoint( 5, 8 ), QPoint( 10, 8 ), QPoint( 14, 9 ) };
    m_cadeaux.clear();
    for ( int i = 0; i < NB_CADEAUX; ++i )
        m_cadeaux.append( Cadeau( departs[i], couleurCadeau( i ) ) );

    // deux lutins : l'un patrouille sur la ligne 3, l'autre sur la colonne 9.
    // Le traîneau (0,9) est hors de leurs parcours.
    m_lutins.clear();
    m_lutins.append( Lutin( QPoint( 2, 3 ), true, 2, 13 ) );    // horizontal
    m_lutins.append( Lutin( QPoint( 9, 0 ), false, 0, 8 ) );    // vertical

    m_yetis.clear();
    // ajout personnel : un yéti part du coin opposé au traîneau (option "YETI")
    if ( m_yetiNiveau1 )
        m_yetis.append( Yeti( QPoint( NB_COLONNES - 1, 0 ) ) );
    m_version++;
    reset();
}

/** -----------------------------------------------------------
    * \Brief Mode infini (ajout personnel) : fabrique un terrain au hasard.
    *        Les patrouilles des lutins changent (et ils sont plus nombreux aux
    *        niveaux élevés), les sapins et les cadeaux sont placés au hasard,
    *        et un yéti apparaît. Le terrain est toujours jouable : toutes les
    *        cases libres restent accessibles depuis le traîneau.
    * \param numeroNiveau Le numéro du niveau (2 ou plus).
*/
void Niveau::genererAleatoire( int numeroNiveau )
{
    auto hasard = [this]( int min, int max )
    {
        return std::uniform_int_distribution<int>( min, max )( m_generateur );
    };
    auto distanceTraineau = [this]( const QPoint & p )
    {
        return qAbs( p.x() - m_traineau.x() ) + qAbs( p.y() - m_traineau.y() );
    };

    // 1. les lutins : chacun patrouille sur une ligne ou une colonne tirée au hasard
    //    (jamais la ligne ni la colonne du traîneau)
    m_lutins.clear();
    QVector<QPoint> parcours;
    QVector<int> lignesPrises, colonnesPrises;
    const int nbLutins = qMin( 2 + ( numeroNiveau - 1 ) / 2, 4 );
    for ( int i = 0; i < nbLutins; ++i )
    {
        if ( i % 2 == 0 )       // patrouille horizontale
        {
            int ligne;
            do { ligne = hasard( 0, NB_LIGNES - 3 ); } while ( lignesPrises.contains( ligne ) );
            lignesPrises.append( ligne );
            const int debut = hasard( 0, 6 );
            const int fin = qMin( NB_COLONNES - 1, debut + hasard( 6, 12 ) );
            m_lutins.append( Lutin( QPoint( hasard( debut, fin ), ligne ), true, debut, fin ) );
            for ( int x = debut; x <= fin; ++x )
                parcours.append( QPoint( x, ligne ) );
        }
        else                    // patrouille verticale
        {
            int colonne;
            do { colonne = hasard( 2, NB_COLONNES - 1 ); } while ( colonnesPrises.contains( colonne ) );
            colonnesPrises.append( colonne );
            const int debut = hasard( 0, 3 );
            const int fin = qMin( NB_LIGNES - 1, debut + hasard( 5, 9 ) );
            m_lutins.append( Lutin( QPoint( colonne, hasard( debut, fin ) ), false, debut, fin ) );
            for ( int y = debut; y <= fin; ++y )
                parcours.append( QPoint( colonne, y ) );
        }
    }

    // 2. les sapins : au hasard, mais jamais sur une patrouille ni contre le traîneau.
    //    On recommence le tirage tant qu'une case libre est enfermée.
    m_sapins.clear();
    if ( m_sapinsActifs )
    {
        for ( int essai = 0; essai < 60; ++essai )
        {
            QVector<QPoint> candidats;
            const int nombre = hasard( 9, 14 );
            while ( candidats.size() < nombre )
            {
                const QPoint p( hasard( 0, NB_COLONNES - 1 ), hasard( 0, NB_LIGNES - 1 ) );
                if ( distanceTraineau( p ) >= 2 && ! parcours.contains( p ) && ! candidats.contains( p ) )
                    candidats.append( p );
            }
            m_sapins = candidats;
            construireGrille();
            if ( toutEstAccessible() )
                break;
            m_sapins.clear();
        }
    }
    construireGrille();

    // 3. les neuf cadeaux : sur des cases libres, pas trop près du traîneau
    QVector<QPoint> prises;
    m_cadeaux.clear();
    for ( int i = 0; i < NB_CADEAUX; ++i )
    {
        QPoint p;
        do { p = QPoint( hasard( 0, NB_COLONNES - 1 ), hasard( 0, NB_LIGNES - 1 ) ); }
        while ( ! estAccessible( p ) || distanceTraineau( p ) < 3 || prises.contains( p ) );
        prises.append( p );
        m_cadeaux.append( Cadeau( p, couleurCadeau( i ) ) );
    }

    // 4. le yéti (deux à partir du niveau 5) : sa tanière est loin du traîneau
    m_yetis.clear();
    const int nbYetis = ( numeroNiveau >= 5 ) ? 2 : 1;
    for ( int i = 0; i < nbYetis; ++i )
    {
        QPoint p;
        do { p = QPoint( hasard( 0, NB_COLONNES - 1 ), hasard( 0, NB_LIGNES - 1 ) ); }
        while ( ! estAccessible( p ) || distanceTraineau( p ) < 9 || prises.contains( p ) );
        prises.append( p );
        m_yetis.append( Yeti( p ) );
    }

    m_version++;
    reset();
}

/** -----------------------------------------------------------
    * \Brief Vérifie, en partant du traîneau et en avançant de case en case,
    *        que toutes les cases sans sapin peuvent être atteintes.
*/
bool Niveau::toutEstAccessible() const
{
    bool vue[NB_LIGNES][NB_COLONNES] = {};
    QVector<QPoint> aVisiter;
    aVisiter.append( m_traineau );
    vue[m_traineau.y()][m_traineau.x()] = true;
    int atteintes = 0;

    while ( ! aVisiter.isEmpty() )
    {
        const QPoint p = aVisiter.takeLast();
        atteintes++;
        const QPoint voisines[4] = { p + QPoint( 1, 0 ), p + QPoint( -1, 0 ), p + QPoint( 0, 1 ), p + QPoint( 0, -1 ) };
        for ( const QPoint & v : voisines )
            if ( estAccessible( v ) && ! vue[v.y()][v.x()] )
            {
                vue[v.y()][v.x()] = true;
                aVisiter.append( v );
            }
    }

    int libres = 0;
    for ( int ligne = 0; ligne < NB_LIGNES; ++ligne )
        for ( int colonne = 0; colonne < NB_COLONNES; ++colonne )
            if ( m_grille[ligne][colonne] != SAPIN )
                libres++;
    return atteintes == libres;
}

/** -----------------------------------------------------------
    * \Brief Chaque yéti avance d'une case vers le Père Noël. Les sapins le
    *        bloquent et il ne peut pas entrer dans le traîneau.
*/
void Niveau::deplacerYetis()
{
    for ( Yeti & y : m_yetis )
    {
        for ( const QPoint & cible : y.casesVers( m_joueur.position() ) )
        {
            if ( estAccessible( cible ) && typeCase( cible ) != TRAINEAU )
            {
                y.setPosition( cible );
                break;
            }
        }
    }
}

/** -----------------------------------------------------------
    * \Brief Accès en lecture aux yétis.
*/
const QVector<Yeti> & Niveau::yetis() const
{
    return m_yetis;
}

/** -----------------------------------------------------------
    * \Brief Numéro de version du terrain : il change à chaque nouveau terrain.
*/
int Niveau::version() const
{
    return m_version;
}

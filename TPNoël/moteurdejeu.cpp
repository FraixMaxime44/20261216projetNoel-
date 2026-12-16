/**
 * \file moteurdejeu.cpp
 * \brief Fichier d'implémentation de la classe MoteurDeJeu.
 */

#include "moteurdejeu.h"

/** -----------------------------------------------------------
    * \Brief Constructeur : relie les timers à leurs slots et lance une partie.
    * \param parent L'objet parent Qt.
*/
MoteurDeJeu::MoteurDeJeu( QObject * parent )
    : QObject( parent ),
      m_etat( EN_COURS ),
      m_difficulte( NORMALE ),
      m_numeroNiveau( 1 )
{
    connect( &m_timerCadeaux, SIGNAL(timeout()), this, SLOT(tickCadeaux()) );
    connect( &m_timerLutins, SIGNAL(timeout()), this, SLOT(tickLutins()) );
}

/** -----------------------------------------------------------
    * \Brief Recommence : remet le niveau à zéro et relance les timers.
*/
void MoteurDeJeu::nouvellePartie()
{
    m_numeroNiveau = 1;
    m_niveau.chargerNiveauInitial();     // le niveau 1 est toujours celui du cahier des charges
    m_etat = EN_COURS;
    lancerTimers();
    emit etatModifie();
}

/** -----------------------------------------------------------
    * \Brief Mode infini (ajout personnel) : après une victoire, lance un niveau
    *        de plus, tiré au hasard, avec des lutins 12 % plus rapides et un yéti. Sans effet si la partie
    *        n'est pas gagnée : le niveau 1 reste exactement le jeu demandé.
*/
void MoteurDeJeu::niveauSuivant()
{
    if ( m_etat != GAGNEE )
        return;
    m_numeroNiveau++;
    m_niveau.genererAleatoire( m_numeroNiveau );     // terrain, patrouilles et yéti tirés au hasard
    m_etat = EN_COURS;
    lancerTimers();
    emit etatModifie();
}

/** -----------------------------------------------------------
    * \Brief Retourne le numéro du niveau en cours (1 au départ).
*/
int MoteurDeJeu::numeroNiveau() const
{
    return m_numeroNiveau;
}

/** -----------------------------------------------------------
    * \Brief Met en pause ou reprend la partie (sans effet si elle est finie).
*/
void MoteurDeJeu::basculerPause()
{
    if ( m_etat == EN_COURS )
    {
        m_etat = EN_PAUSE;
        arreterTimers();
    }
    else if ( m_etat == EN_PAUSE )
    {
        m_etat = EN_COURS;
        lancerTimers();
    }
    emit etatModifie();
}

/** -----------------------------------------------------------
    * \Brief Demande un déplacement du Père Noël (ignoré en pause ou en fin de partie).
    * \param direction La direction demandée.
*/
void MoteurDeJeu::deplacerJoueur( Direction direction )
{
    if ( m_etat != EN_COURS )
        return;

    if ( m_niveau.deplacerJoueur( direction ) )
    {
        verifierFinDePartie();
        emit etatModifie();
    }
}

/** -----------------------------------------------------------
    * \Brief Change la difficulté (vitesse des lutins) et recommence la partie.
    * \param difficulte La nouvelle difficulté.
*/
void MoteurDeJeu::setDifficulte( Difficulte difficulte )
{
    m_difficulte = difficulte;
    nouvellePartie();
}

/** -----------------------------------------------------------
    * \Brief Active ou désactive les sapins (obstacles) et recommence la partie.
    * \param actifs Vrai pour jouer avec les sapins.
*/
void MoteurDeJeu::setSapinsActifs( bool actifs )
{
    m_niveau.setSapinsActifs( actifs );
    nouvellePartie();
}

/** -----------------------------------------------------------
    * \Brief Ajoute ou retire le yéti du niveau 1 et recommence la partie.
    * \param actif Vrai pour jouer avec un yéti dès le niveau 1.
*/
void MoteurDeJeu::setYetiNiveau1( bool actif )
{
    m_niveau.setYetiNiveau1( actif );
    nouvellePartie();
}

/** -----------------------------------------------------------
    * \Brief Retourne l'état de la partie.
*/
EtatPartie MoteurDeJeu::etat() const
{
    return m_etat;
}

/** -----------------------------------------------------------
    * \Brief Retourne la difficulté.
*/
Difficulte MoteurDeJeu::difficulte() const
{
    return m_difficulte;
}

/** -----------------------------------------------------------
    * \Brief Période de déplacement des lutins selon la difficulté.
    * \return La période en millisecondes (500 ms en normal, comme le cahier des charges).
*/
int MoteurDeJeu::periodeLutins() const
{
    int periode = PERIODE_LUTINS_MS;
    if ( m_difficulte == FACILE )    periode = 800;
    if ( m_difficulte == DIFFICILE ) periode = 300;

    // mode infini : 12 % plus rapide à chaque niveau gagné (minimum 140 ms)
    for ( int n = 1; n < m_numeroNiveau; ++n )
        periode = periode * 88 / 100;
    return qMax( 140, periode );
}

/** -----------------------------------------------------------
    * \Brief Accès en lecture au niveau (pour l'affichage).
*/
const Niveau & MoteurDeJeu::niveau() const
{
    return m_niveau;
}

/** -----------------------------------------------------------
    * \Brief Slot appelé chaque seconde : les cadeaux se déplacent.
*/
void MoteurDeJeu::tickCadeaux()
{
    if ( m_etat != EN_COURS )
        return;

    m_niveau.deplacerCadeaux();
    verifierFinDePartie();
    emit etatModifie();
}

/** -----------------------------------------------------------
    * \Brief Slot appelé toutes les 0,5 s : les lutins avancent.
*/
void MoteurDeJeu::tickLutins()
{
    if ( m_etat != EN_COURS )
        return;

    m_niveau.deplacerLutins();
    verifierFinDePartie();
    emit etatModifie();
}

/** -----------------------------------------------------------
    * \Brief Démarre (ou redémarre) les deux timers.
*/
void MoteurDeJeu::lancerTimers()
{
    m_timerCadeaux.start( PERIODE_CADEAUX_MS );
    m_timerLutins.start( periodeLutins() );
}

/** -----------------------------------------------------------
    * \Brief Arrête les deux timers : plus rien ne bouge.
*/
void MoteurDeJeu::arreterTimers()
{
    m_timerCadeaux.stop();
    m_timerLutins.stop();
}

/** -----------------------------------------------------------
    * \Brief Détecte la victoire ou la défaite et arrête alors la partie.
*/
void MoteurDeJeu::verifierFinDePartie()
{
    if ( m_niveau.estGagne() )
    {
        m_etat = GAGNEE;
        arreterTimers();
    }
    else if ( m_niveau.estPerdu() )
    {
        m_etat = PERDUE;
        arreterTimers();
    }
}

/**
 * \file tst_regles.cpp
 * \brief Tests automatiques des règles du jeu (reprend le tableau "Vérifier le jeu").
 */

#include "moteurdejeu.h"
#include "niveau.h"

#include <QtTest>

class TestRegles : public QObject
{
    Q_OBJECT

private:
    /** Range tous les cadeaux dans un coin (14,0) pour qu'ils ne gênent pas. */
    void rangerCadeaux( Niveau & n )
    {
        for ( int i = 0; i < NB_CADEAUX; ++i )
            n.cadeau( i ).setPosition( QPoint( 14, 0 ) );
    }

    /** Éloigne les lutins (ils restent sur leur parcours mais loin du joueur). */
    void eloignerLutins( Niveau & n )
    {
        for ( int i = 0; i < n.nbLutins(); ++i )
            n.lutin( i ).reset();
    }

private slots:

    // ---------------------------------------------------------------------
    // Essai 1 : déplacements dans les 4 directions et blocage aux bords
    // ---------------------------------------------------------------------
    void deplacementsEtBords()
    {
        Niveau n;
        rangerCadeaux( n );
        QCOMPARE( n.joueur().position(), QPoint( 0, 9 ) );   // départ : traîneau en bas à gauche

        QVERIFY( ! n.deplacerJoueur( GAUCHE ) );               // bord gauche
        QVERIFY( ! n.deplacerJoueur( BAS ) );                  // bord bas
        QCOMPARE( n.joueur().position(), QPoint( 0, 9 ) );
        QCOMPARE( n.joueur().nbPas(), 0 );                     // pas refusé = pas non compté

        QVERIFY( n.deplacerJoueur( DROITE ) );
        QCOMPARE( n.joueur().position(), QPoint( 1, 9 ) );
        QVERIFY( n.deplacerJoueur( HAUT ) );
        QCOMPARE( n.joueur().position(), QPoint( 1, 8 ) );
        QVERIFY( n.deplacerJoueur( BAS ) );
        QVERIFY( n.deplacerJoueur( GAUCHE ) );
        QCOMPARE( n.joueur().position(), QPoint( 0, 9 ) );
        QCOMPARE( n.joueur().nbPas(), 4 );

        // bord haut et bord droit
        n.joueur().teleporter( QPoint( 14, 0 ) );
        QVERIFY( ! n.deplacerJoueur( HAUT ) );
        QVERIFY( ! n.deplacerJoueur( DROITE ) );
        QCOMPARE( n.joueur().position(), QPoint( 14, 0 ) );
    }

    // ---------------------------------------------------------------------
    // Essai 2a : les cadeaux tentent un pas par tick, jamais hors terrain,
    //            jamais sur le traîneau ni dans un sapin
    // ---------------------------------------------------------------------
    void cadeauxAleatoires()
    {
        Niveau n;
        n.joueur().teleporter( QPoint( 0, 9 ) );
        for ( int tour = 0; tour < 2000; ++tour )
        {
            QVector<QPoint> avant;
            for ( int i = 0; i < NB_CADEAUX; ++i )
                avant.append( n.cadeau( i ).position() );

            n.deplacerCadeaux();

            for ( int i = 0; i < NB_CADEAUX; ++i )
            {
                QPoint p = n.cadeau( i ).position();
                QVERIFY( n.estDansTerrain( p ) );
                QVERIFY( n.typeCase( p ) == VIDE );
                QVERIFY( ( p - avant[i] ).manhattanLength() <= 1 );
            }
            if ( n.nbCadeauxDisponibles() < NB_CADEAUX )
                break;      // un cadeau a atteint le joueur : test suffisant
        }
    }

    // ---------------------------------------------------------------------
    // Essai 2b : lutins : une case par tick, demi-tour aux extrémités,
    //            jamais sur le traîneau
    // ---------------------------------------------------------------------
    void lutinsPatrouille()
    {
        Niveau n;
        rangerCadeaux( n );
        n.joueur().teleporter( QPoint( 0, 9 ) );

        const Lutin & h = n.lutin( 0 );
        QVERIFY( h.estHorizontal() );
        QCOMPARE( h.position(), QPoint( 2, 3 ) );

        QPoint precedent = h.position();
        int demiTours = 0;
        int sensPrecedent = 1;
        for ( int tick = 0; tick < 60; ++tick )
        {
            n.deplacerLutins();
            QPoint p = h.position();
            QCOMPARE( ( p - precedent ).manhattanLength(), 1 );   // exactement une case
            QCOMPARE( p.y(), 3 );                                   // reste sur sa ligne
            QVERIFY( p.x() >= 2 && p.x() <= 13 );
            int sens = p.x() - precedent.x();
            if ( sens != sensPrecedent ) demiTours++;
            sensPrecedent = sens;
            precedent = p;

            for ( int i = 0; i < n.nbLutins(); ++i )
                QVERIFY( n.lutin( i ).position() != n.traineau() );
        }
        QVERIFY( demiTours >= 4 );

        const Lutin & v = n.lutin( 1 );
        QVERIFY( ! v.estHorizontal() );
        QCOMPARE( v.position().x(), 9 );
    }

    // ---------------------------------------------------------------------
    // Essai 3 : ramasser 3 cadeaux, le 4e reste sur le terrain
    // ---------------------------------------------------------------------
    void hotteLimiteeATrois()
    {
        Niveau n;
        rangerCadeaux( n );
        for ( int i = 0; i < 4; ++i )
            n.cadeau( i ).setPosition( QPoint( 2, 9 ) );

        n.deplacerJoueur( DROITE );
        n.deplacerJoueur( DROITE );          // arrive sur (2,9) avec 4 cadeaux

        QCOMPARE( n.joueur().nbCadeauxHotte(), 3 );
        QCOMPARE( n.nbCadeauxDisponibles(), NB_CADEAUX - 3 );
        QVERIFY( n.cadeau( 3 ).estDisponible() );           // le 4e reste
    }

    // ---------------------------------------------------------------------
    // Ramassage même si le Père Noël est immobile (le cadeau vient à lui)
    // ---------------------------------------------------------------------
    void ramassageJoueurImmobile()
    {
        Niveau n;
        rangerCadeaux( n );
        n.joueur().teleporter( QPoint( 5, 5 ) );
        n.cadeau( 0 ).setPosition( QPoint( 5, 5 ) );
        n.verifierInteractions();             // ce qui est appelé après chaque déplacement de cadeau
        QCOMPARE( n.joueur().nbCadeauxHotte(), 1 );
        QVERIFY( ! n.cadeau( 0 ).estDisponible() );

        // un cadeau ramassé ne bouge plus
        QPoint p = n.cadeau( 0 ).position();
        for ( int k = 0; k < 50; ++k ) n.deplacerCadeaux();
        QCOMPARE( n.cadeau( 0 ).position(), p );
    }

    // ---------------------------------------------------------------------
    // Essai 4 : revenir au traîneau avec un seul cadeau
    // ---------------------------------------------------------------------
    void depotAuTraineau()
    {
        Niveau n;
        rangerCadeaux( n );
        n.cadeau( 0 ).setPosition( QPoint( 1, 9 ) );
        n.deplacerJoueur( DROITE );
        QCOMPARE( n.joueur().nbCadeauxHotte(), 1 );
        n.deplacerJoueur( GAUCHE );
        QCOMPARE( n.nbDeposes(), 1 );
        QCOMPARE( n.joueur().nbCadeauxHotte(), 0 );
    }

    // ---------------------------------------------------------------------
    // Essai 5 : pas de victoire avant le dernier dépôt
    // ---------------------------------------------------------------------
    void victoireApresDernierDepot()
    {
        Niveau n;
        rangerCadeaux( n );
        for ( int vague = 0; vague < 3; ++vague )
        {
            for ( int i = 0; i < 3; ++i )
                n.cadeau( vague * 3 + i ).setPosition( QPoint( 1, 9 ) );
            n.deplacerJoueur( DROITE );
            if ( vague == 2 )
            {
                QCOMPARE( n.nbCadeauxDisponibles(), 0 );   // dernier cadeau ramassé...
                QVERIFY( ! n.estGagne() );                  // ...mais pas encore déposé
            }
            n.deplacerJoueur( GAUCHE );
        }
        QCOMPARE( n.nbDeposes(), 9 );
        QVERIFY( n.estGagne() );
    }

    // ---------------------------------------------------------------------
    // Essai 6 : contact lutin : -1 vie, retour + dépôt, défaite à zéro
    // ---------------------------------------------------------------------
    void contactLutinEtDefaite()
    {
        Niveau n;
        rangerCadeaux( n );

        // on transporte 2 cadeaux puis on touche le lutin horizontal en (2,3)
        n.joueur().ajouterCadeau();
        n.joueur().ajouterCadeau();
        n.joueur().teleporter( QPoint( 2, 4 ) );
        n.deplacerJoueur( HAUT );                 // va sur le lutin

        QCOMPARE( n.joueur().vies(), 2 );
        QCOMPARE( n.joueur().position(), n.traineau() );
        QCOMPARE( n.nbDeposes(), 2 );             // dépôt des cadeaux transportés
        QCOMPARE( n.joueur().nbCadeauxHotte(), 0 );

        // deuxième et troisième contact
        for ( int vie = 1; vie >= 0; --vie )
        {
            eloignerLutins( n );
            n.joueur().teleporter( QPoint( 2, 4 ) );
            n.deplacerJoueur( HAUT );
            QCOMPARE( n.joueur().vies(), vie );
        }
        QVERIFY( n.estPerdu() );
        QVERIFY( ! n.deplacerJoueur( BAS ) );     // plus de déplacement après la défaite
    }

    // ---------------------------------------------------------------------
    // Contact provoqué par le lutin (le joueur ne bouge pas)
    // ---------------------------------------------------------------------
    void contactParLeLutin()
    {
        Niveau n;
        rangerCadeaux( n );
        n.joueur().teleporter( QPoint( 3, 3 ) );  // juste devant le lutin (2,3) qui va à droite
        n.deplacerLutins();
        QCOMPARE( n.joueur().vies(), 2 );
        QCOMPARE( n.joueur().position(), n.traineau() );
    }

    // ---------------------------------------------------------------------
    // Essai 7 : pause / reprise (moteur)
    // ---------------------------------------------------------------------
    void pauseEtReprise()
    {
        MoteurDeJeu m;
        m.nouvellePartie();
        QCOMPARE( m.etat(), EN_COURS );

        m.basculerPause();
        QCOMPARE( m.etat(), EN_PAUSE );
        QPoint avant = m.niveau().joueur().position();
        m.deplacerJoueur( DROITE );
        QCOMPARE( m.niveau().joueur().position(), avant );   // joueur bloqué

        QPoint lutinAvant = const_cast<Niveau &>( m.niveau() ).lutin( 0 ).position();
        QTest::qWait( 1300 );
        QCOMPARE( const_cast<Niveau &>( m.niveau() ).lutin( 0 ).position(), lutinAvant );  // lutins arrêtés

        m.basculerPause();
        QCOMPARE( m.etat(), EN_COURS );
        QTest::qWait( 700 );
        QVERIFY( const_cast<Niveau &>( m.niveau() ).lutin( 0 ).position() != lutinAvant );  // de nouveau mobiles
    }

    // ---------------------------------------------------------------------
    // Essai 8 : recommencer après ramassages et contacts
    // ---------------------------------------------------------------------
    void recommencer()
    {
        Niveau n;
        n.cadeau( 0 ).setPosition( QPoint( 1, 9 ) );
        n.deplacerJoueur( DROITE );
        n.joueur().teleporter( QPoint( 2, 4 ) );
        n.deplacerJoueur( HAUT );                 // contact
        n.deplacerLutins();
        n.deplacerCadeaux();

        n.reset();
        QCOMPARE( n.nbCadeauxDisponibles(), NB_CADEAUX );
        QCOMPARE( n.joueur().vies(), NB_VIES_DEPART );
        QCOMPARE( n.joueur().nbCadeauxHotte(), 0 );
        QCOMPARE( n.joueur().nbPas(), 0 );
        QCOMPARE( n.nbDeposes(), 0 );
        QCOMPARE( n.joueur().position(), n.traineau() );
        QCOMPARE( n.cadeau( 0 ).position(), QPoint( 2, 1 ) );
        QCOMPARE( n.lutin( 0 ).position(), QPoint( 2, 3 ) );
        QCOMPARE( n.lutin( 1 ).position(), QPoint( 9, 0 ) );
    }

    // ---------------------------------------------------------------------
    // Fonctionnalité perso 1 : les sapins bloquent le joueur
    // ---------------------------------------------------------------------
    void sapinsBloquants()
    {
        Niveau n;
        rangerCadeaux( n );
        n.joueur().teleporter( QPoint( 3, 5 ) );
        QCOMPARE( n.typeCase( QPoint( 3, 6 ) ), SAPIN );
        QVERIFY( ! n.deplacerJoueur( BAS ) );
        QCOMPARE( n.joueur().position(), QPoint( 3, 5 ) );
    }

    // ---------------------------------------------------------------------
    // Fonctionnalité perso 1 bis : sans sapins = jeu exact du cahier des charges
    // ---------------------------------------------------------------------
    void sapinsDesactivables()
    {
        Niveau n;
        n.setSapinsActifs( false );
        for ( int y = 0; y < NB_LIGNES; ++y )
            for ( int x = 0; x < NB_COLONNES; ++x )
                QVERIFY( n.typeCase( QPoint( x, y ) ) != SAPIN );
        QCOMPARE( n.typeCase( n.traineau() ), TRAINEAU );

        n.setSapinsActifs( true );
        QCOMPARE( n.typeCase( QPoint( 3, 6 ) ), SAPIN );
    }

    // ---------------------------------------------------------------------
    // Fonctionnalité perso 2 : difficulté (vitesse des lutins)
    // ---------------------------------------------------------------------
    void difficulte()
    {
        MoteurDeJeu m;
        QCOMPARE( m.periodeLutins(), 500 );       // normal = cahier des charges
        m.setDifficulte( FACILE );
        QCOMPARE( m.periodeLutins(), 800 );
        m.setDifficulte( DIFFICILE );
        QCOMPARE( m.periodeLutins(), 300 );
        QCOMPARE( m.etat(), EN_COURS );           // changer la difficulté relance une partie
    }

    /** Mode infini : 200 terrains au hasard, tous jouables ; le niveau 1 reste celui du sujet. */
    void niveauxAleatoires()
    {
        Niveau niveau;
        for ( int essai = 0; essai < 200; ++essai )
        {
            niveau.genererAleatoire( 2 + essai % 8 );
            QCOMPARE( niveau.cadeaux().size(), int( NB_CADEAUX ) );
            QVERIFY( niveau.nbLutins() >= 2 );
            QVERIFY( niveau.yetis().size() >= 1 );
            QCOMPARE( niveau.joueur().position(), niveau.traineau() );

            // cadeaux et yétis sur des cases libres, jamais sur le traîneau
            for ( const Cadeau & c : niveau.cadeaux() )
                QVERIFY( niveau.estAccessible( c.position() ) && c.position() != niveau.traineau() );
            for ( const Yeti & y : niveau.yetis() )
                QVERIFY( niveau.estAccessible( y.position() ) && y.position() != niveau.traineau() );

            // aucune patrouille ne passe sur un sapin ni sur le traîneau
            for ( const Lutin & l : niveau.lutins() )
                for ( int k = l.borneMin(); k <= l.borneMax(); ++k )
                {
                    const QPoint p = l.estHorizontal() ? QPoint( k, l.position().y() ) : QPoint( l.position().x(), k );
                    QVERIFY( niveau.typeCase( p ) == VIDE );
                }

            // les deux cases autour du traîneau restent libres
            QVERIFY( niveau.estAccessible( QPoint( 1, NB_LIGNES - 1 ) ) );
            QVERIFY( niveau.estAccessible( QPoint( 0, NB_LIGNES - 2 ) ) );
        }

        // retour au niveau 1 : exactement le terrain du cahier des charges
        niveau.chargerNiveauInitial();
        QCOMPARE( niveau.nbLutins(), 2 );
        QCOMPARE( niveau.yetis().size(), 0 );
        QCOMPARE( niveau.lutin( 0 ).position(), QPoint( 2, 3 ) );
        QCOMPARE( niveau.lutin( 1 ).position(), QPoint( 9, 0 ) );
        QCOMPARE( niveau.cadeau( 0 ).position(), QPoint( 2, 1 ) );
    }

    /** Le yéti se rapproche du Père Noël, n'entre jamais dans le traîneau, et un contact coûte une vie. */
    void yetiPoursuit()
    {
        Niveau niveau;
        niveau.setSapinsActifs( false );
        niveau.genererAleatoire( 2 );
        QCOMPARE( niveau.yetis().size(), 1 );

        const QPoint depart = niveau.yetis()[0].position();
        auto distance = [&]() {
            const QPoint d = niveau.yetis()[0].position() - niveau.joueur().position();
            return qAbs( d.x() ) + qAbs( d.y() );
        };

        // le Père Noël reste sur le traîneau : le yéti s'approche mais n'y entre jamais
        // (on ne fait bouger que le yéti : un tour de lutin sur deux)
        const int avant = distance();
        int vies = niveau.joueur().vies();
        for ( int tour = 0; tour < 80; ++tour )
            niveau.deplacerLutins();
        QVERIFY( distance() < avant );
        QCOMPARE( distance(), 1 );
        QCOMPARE( niveau.joueur().vies(), vies );

        // le Père Noël marche sur le yéti : une vie en moins, retour au traîneau, le yéti rentre chez lui
        const QPoint d = niveau.yetis()[0].position() - niveau.joueur().position();
        niveau.deplacerJoueur( d.x() > 0 ? DROITE : HAUT );
        QCOMPARE( niveau.joueur().vies(), vies - 1 );
        QCOMPARE( niveau.joueur().position(), niveau.traineau() );
        QCOMPARE( niveau.yetis()[0].position(), depart );
    }
    /** Option "YETI" : absent par défaut au niveau 1, présent si on l'active. */
    void yetiNiveau1()
    {
        Niveau niveau;
        QCOMPARE( niveau.yetis().size(), 0 );
        niveau.setYetiNiveau1( true );
        QCOMPARE( niveau.yetis().size(), 1 );
        QCOMPARE( niveau.yetis().first().position(), QPoint( NB_COLONNES - 1, 0 ) );
        QCOMPARE( niveau.lutins().size(), 2 );
        QCOMPARE( niveau.cadeaux().size(), NB_CADEAUX );
        niveau.setYetiNiveau1( false );
        QCOMPARE( niveau.yetis().size(), 0 );
    }
};

QTEST_MAIN(TestRegles)
#include "tst_regles.moc"

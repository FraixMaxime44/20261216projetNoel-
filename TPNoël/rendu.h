/**
 * \file rendu.h
 * \brief Fichier de déclaration de la classe Rendu (la "vue" du jeu).
 */

#ifndef RENDU_H
#define RENDU_H

#include "defines.h"
#include "niveau.h"

#include <QColor>
#include <QImage>
#include <QPainter>
#include <QPointF>
#include <QVector>

#include <random>

/** -----------------------------------------------------------
    * \Class Rendu
    * \Brief Fabrique l'image du jeu à partir du Niveau (sans le modifier) :
    *        pixel art 16 x 16 agrandi x3, éclairage de nuit dynamique avec
    *        ombres portées, reflets d'aurore boréale, "bloom" (halo lumineux),
    *        neige éclairée, particules, onde de choc et filtre "vieil écran".
    *        Séparer le rendu du modèle permet de tester les règles sans affichage.
*/
class Rendu
{
public:
    // Constructeur
    Rendu();

    QImage rendre( const Niveau & niveau, EtatPartie etat, int numeroNiveau = 1 );

    QImage rendreTableau( const Niveau & niveau, int numeroNiveau ) const;

    void setDoublePas( bool doublePas );
    void vueSuivante();
    int vue() const;

    static int largeur();
    static int hauteur();

private:
    /** \brief Un sprite : ses couleurs et ses pixels lumineux (pour le bloom). */
    struct Sprite
    {
        QImage couleur;
        QImage lumiere;
        QImage ombre;       // silhouette noire : sert aux ombres portées
    };

    /** \brief Un objet qui projette une ombre (personnage, sapin, cadeau...). */
    struct Occulteur
    {
        QPointF pieds;          // point d'appui au sol (pixels "pixel art")
        const Sprite * sprite;
        bool miroir;
        qreal hauteur;          // 1 = taille normale ; plus grand = ombre plus longue
    };

    /** \brief Une trace de pas laissée dans la neige. */
    struct Trace
    {
        QPoint caseGrille;
        bool horizontale;
        int age;
    };

    /** \brief Un petit texte qui s'envole ("+1", "PLEINE !"...). */
    struct Texte
    {
        QPointF position;
        QString texte;
        QColor couleur;
        int vie;
    };

    /** \brief Une étincelle (ramassage, dépôt, contact, feu d'artifice). */
    struct Particule
    {
        QPointF position;
        QPointF vitesse;
        QColor couleur;
        int vie;
    };

    /** \brief Un flocon de neige décoratif. */
    struct Flocon
    {
        QPointF position;
        qreal vitesse;
        qreal phase;
        int taille;
    };

    /** \brief Une source de lumière pour l'éclairage de nuit. */
    struct Lumiere
    {
        QPointF centre;
        qreal rayon;
        QColor couleur;
        int proprietaire;       // numéro de l'occulteur qui porte la lumière (-1 : aucun)
        int vie;                // pour les éclairs des explosions (images restantes)
        bool faisceau;          // vrai : n'éclaire que dans un cône (lanterne des lutins)
        QPointF direction;      // direction du faisceau (longueur 1)

        Lumiere() : rayon( 0 ), proprietaire( -1 ), vie( 0 ), faisceau( false ) {}
        Lumiere( const QPointF & c, qreal r, const QColor & coul, int proprio = -1 )
            : centre( c ), rayon( r ), couleur( coul ), proprietaire( proprio ), vie( 0 ), faisceau( false ) {}
    };

    static Sprite construireSprite( const char * const lignes[16],
                                    const QColor & principale = QColor( 200, 40, 40 ) );
    static void flouter( QImage & image, int rayon );
    static void posteriser( QImage & image, int niveaux );

    void detecterEvenements( const Niveau & niveau, EtatPartie etat );
    void animer( const Niveau & niveau, EtatPartie etat );
    qreal hasard( qreal min, qreal max );
    void exploser( const QPointF & centre, const QColor & couleur, int nombre, qreal force );
    void construireFond( const Niveau & niveau );

    int dessinerSprite( QPainter & peintre, QPainter & lumiere, QPainter & masque, const Sprite & sprite,
                        const QPointF & caseEcran, int decalageY, bool miroir, qreal intensite = 1.0,
                        qreal hauteur = 1.0 );
    void dessinerScene( QPainter & peintre, QPainter & lumiere, QPainter & masque, QVector<Lumiere> & lumieres,
                        const Niveau & niveau, EtatPartie etat );
    void dessinerMessage( QPainter & peintre, QPainter & lumiere, EtatPartie etat, const Niveau & niveau );
    void dessinerOmbre( QPainter & peintre, const Occulteur & occulteur, const QPointF & origine,
                        const QPointF & direction, qreal etirement, qreal opacite ) const;
    QImage eclairage( const QVector<Lumiere> & lumieres, const QImage & masque ) const;
    void ondeDeChoc( QImage & image ) const;
    static void aberration( QImage & image );
    void construireBruit();
    qreal bruit( qreal x, qreal y ) const;
    void ajouterTexte( const QPointF & position, const QString & texte, const QColor & couleur, int vie = 40 );

    /** \brief Sprites de base. */
    Sprite m_pereNoel, m_lutin, m_sapin, m_traineau;

    /** \brief Un sprite par cadeau (chacun a sa couleur). */
    QVector<Sprite> m_spritesCadeaux;

    /** \brief Fond enneigé pré-calculé (dépend des sapins). */
    QImage m_fond;
    bool m_fondValide;
    bool m_fondAvecSapins;

    /** \brief Positions affichées (glissent vers les positions du modèle). */
    QPointF m_affJoueur;
    QVector<QPointF> m_affLutins;
    QVector<QPointF> m_affCadeaux;
    bool m_joueurVersGauche;

    /** \brief Relief de la neige : une normale (x, y, z) par pixel, pour l'éclairage. */
    QVector<float> m_normales;
    /** \brief Texture de bruit 64 x 64 qui se répète (relief, brume). */
    QVector<float> m_bruit;

    QVector<Particule> m_particules;
    QVector<Occulteur> m_occulteurs;    // reconstruit à chaque image
    QVector<Lumiere> m_eclairs;         // lumières brèves des explosions
    QVector<Trace> m_traces;
    QVector<Texte> m_textes;

    /** \brief Onde de choc après un contact : centre et âge (0 = aucune). */
    QPointF m_ondeCentre;
    int m_onde;

    /** \brief Vue affichée : 0 image finale, 1 couleurs, 2 lumière, 3 pixels lumineux. */
    int m_vue;
    int m_numeroNiveau;
    int m_apparition;       // fondu d'ouverture d'une nouvelle partie
    int m_extinction;       // la lanterne s'éteint après une défaite
    bool m_pleineSignalee;
    QPoint m_joueurPrec;
    QVector<Flocon> m_flocons;

    /** \brief Compteur d'images animées (figé pendant la pause). */
    int m_image;
    /** \brief Compteur d'images total (pour le clignotement des messages). */
    int m_temps;
    int m_tremblement;
    int m_flash;

    /** \brief Valeurs de l'image précédente, pour détecter les événements. */
    bool m_premier;
    int m_viesPrec, m_hottePrec, m_deposesPrec, m_pasPrec, m_disponiblesPrec;

    std::mt19937 m_alea;

    /** \brief Lignes de balayage + coins sombres, calculés une seule fois. */
    QImage m_voile;
    /** \brief Angle (radians) du faisceau de chaque lutin : il tourne en douceur. */
    QVector<qreal> m_anglesLutins;
    /** \brief Images écoulées depuis le début de la partie (les lumières s'allument en vague). */
    int m_allumage;
    /** \brief Nombre d'appels à rendre() (60 par seconde). */
    int m_appels;
    /** \brief Vrai un appel sur deux : les compteurs avancent 30 fois par seconde. */
    bool m_demi;
    bool m_victoire;

    /** \brief Le yéti (mode infini) et ses positions affichées. */
    Sprite m_yeti;
    QVector<QPointF> m_affYetis;
    /** \brief Version du terrain déjà dessinée / déjà vue (voir Niveau::version). */
    int m_versionFond, m_versionVue;
    /** \brief Vrai sur un ordinateur lent : deux pas d'animation par image (30 images/s). */
    bool m_doublePas;
};

#endif // RENDU_H

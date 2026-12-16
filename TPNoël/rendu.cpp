/**
 * \file rendu.cpp
 * \brief Fichier d'implémentation de la classe Rendu.
 *
 * Étapes d'une image (60 par seconde) :
 *  1. dessin "pixel art" sur une petite image 240 x 160 (couleurs + pixels lumineux) ;
 *  2. éclairage de nuit : l'image est multipliée par une carte de lumière
 *     (clair de lune + aurore boréale + lanternes, étoiles, cadeaux, lutins) ;
 *     chaque lumière projette l'OMBRE de la silhouette des objets voisins ;
 *  3. neige (éclairée par les lumières), particules, textes et messages ;
 *  4. onde de choc (déformation) après un contact ;
 *  5. agrandissement x3 sans lissage (pixels nets) ;
 *  6. bloom : les pixels lumineux sont floutés puis ajoutés (halo) ;
 *  7. finitions : flash, aberration chromatique, lignes de balayage, vignette.
 *
 * La touche V affiche les étapes séparément (couleurs, lumière, pixels lumineux).
 */

#include "rendu.h"

#include "sprites.h"

#include <QFont>
#include <QLinearGradient>
#include <QTransform>
#include <QRadialGradient>

#include <cmath>

namespace
{
    /** \brief Largeur de l'image "pixel art". */
    const int L = NB_COLONNES * TAILLE_SPRITE;
    /** \brief Hauteur de l'image "pixel art". */
    const int H = NB_LIGNES * TAILLE_SPRITE;
    /** \brief Taille des paliers de lumière (plus grand = marches plus visibles). */
    const int PALIER = 8;
    /** \brief Nombre de flocons de neige. */
    const int NB_FLOCONS = 90;

    /** \brief Couleur d'un caractère de sprite et part de lumière émise (0 à 1). */
    QColor couleurPalette( char c, const QColor & principale, qreal & lumiere )
    {
        lumiere = 0.0;
        switch ( c )
        {
            case 'K' : return QColor( 24, 16, 36 );
            case 'R' : return QColor( 220, 44, 52 );
            case 'r' : return QColor( 150, 24, 48 );
            case 'W' : return QColor( 244, 244, 255 );
            case 'w' : return QColor( 176, 190, 220 );
            case 'S' : return QColor( 255, 206, 165 );
            case 's' : return QColor( 222, 150, 112 );
            case 'G' : return QColor( 52, 176, 84 );
            case 'g' : return QColor( 24, 110, 64 );
            case 'B' : return QColor( 128, 80, 40 );
            case 'b' : return QColor( 86, 52, 28 );
            case 'Y' : lumiere = 0.55; return QColor( 255, 206, 72 );
            case 'E' : lumiere = 1.0;  return QColor( 255, 60, 60 );
            case 'L' : lumiere = 1.0;  return QColor( 255, 236, 150 );
            case 'I' : lumiere = 1.0;  return QColor( 110, 225, 255 );
            case 'C' : lumiere = 0.35; return principale;
            case 'c' : return principale.darker( 160 );
        }
        return QColor( Qt::transparent );
    }

    /** \brief Assombrit une couleur (facteur entre 0 et 1). */
    QColor attenuer( const QColor & c, qreal facteur )
    {
        return QColor( qBound( 0, int( c.red() * facteur ), 255 ),
                       qBound( 0, int( c.green() * facteur ), 255 ),
                       qBound( 0, int( c.blue() * facteur ), 255 ) );
    }

    /** \brief Matrice de Bayer 4x4 pour un tramage rétro de la lumière. */
    const int BAYER[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 } };
}

/** -----------------------------------------------------------
    * \Brief Constructeur : prépare les sprites et la neige.
*/
Rendu::Rendu()
    : m_fondValide( false ),
      m_fondAvecSapins( true ),
      m_joueurVersGauche( false ),
      m_onde( 0 ),
      m_vue( 0 ),
      m_numeroNiveau( 1 ),
      m_apparition( 0 ),
      m_extinction( 0 ),
      m_pleineSignalee( false ),
      m_image( 0 ),
      m_temps( 0 ),
      m_tremblement( 0 ),
      m_flash( 0 ),
      m_premier( true ),
      m_viesPrec( 0 ), m_hottePrec( 0 ), m_deposesPrec( 0 ), m_pasPrec( 0 ), m_disponiblesPrec( 0 ),
      m_alea( 2024 ),
      m_allumage( 0 ),
      m_appels( 0 ),
      m_demi( false ),
      m_victoire( false ),
      m_versionFond( -1 ),
      m_versionVue( -1 ),
      m_doublePas( false )
{
    m_pereNoel = construireSprite( Sprites::PERE_NOEL );
    m_lutin = construireSprite( Sprites::LUTIN );
    m_sapin = construireSprite( Sprites::SAPIN );
    m_traineau = construireSprite( Sprites::TRAINEAU );
    m_yeti = construireSprite( Sprites::YETI );

    for ( int i = 0; i < NB_FLOCONS; ++i )
    {
        Flocon f;
        f.position = QPointF( hasard( 0, L ), hasard( 0, H ) );
        f.vitesse = hasard( 0.15, 0.55 );
        f.phase = hasard( 0, 6.28 );
        f.taille = hasard( 0, 1 ) < 0.15 ? 2 : 1;
        m_flocons.append( f );
    }
    for ( int i = 0; i < 9; ++i )       // gros flocons de premier plan, plus rapides
    {
        Flocon f;
        f.position = QPointF( hasard( 0, L ), hasard( 0, H ) );
        f.vitesse = hasard( 0.9, 1.4 );
        f.phase = hasard( 0, 6.28 );
        f.taille = 3;
        m_flocons.append( f );
    }
    construireBruit();

    // voile "vieil écran" : lignes de balayage et coins assombris (calculé une fois)
    m_voile = QImage( largeur(), hauteur(), QImage::Format_ARGB32_Premultiplied );
    m_voile.fill( Qt::transparent );
    QPainter v( &m_voile );
    for ( int y = ECHELLE - 1; y < hauteur(); y += ECHELLE )
        v.fillRect( 0, y, largeur(), 1, QColor( 0, 0, 0, 30 ) );
    QRadialGradient vignette( largeur() / 2.0, hauteur() / 2.0, largeur() * 0.70 );
    vignette.setColorAt( 0.5, QColor( 0, 0, 0, 0 ) );
    vignette.setColorAt( 1.0, QColor( 0, 0, 10, 200 ) );
    v.fillRect( m_voile.rect(), vignette );
    v.end();
}

/** -----------------------------------------------------------
    * \Brief Largeur de l'image produite (pixels écran).
*/
int Rendu::largeur()
{
    return L * ECHELLE;
}

/** -----------------------------------------------------------
    * \Brief Hauteur de l'image produite (pixels écran).
*/
int Rendu::hauteur()
{
    return H * ECHELLE;
}

/** -----------------------------------------------------------
    * \Brief Dessine le bandeau du haut en pixel art : le titre (un reflet le
    *        traverse) puis le tableau de bord : vies (coeurs), hotte (paquets),
    *        cadeaux déposés (un paquet par cadeau) et nombre de pas.
    *        Chaque compteur est aussi écrit en chiffres (ex. "VIES 3/3").
    * \param niveau Le niveau à afficher.
    * \param numeroNiveau Le numéro du niveau (mode infini).
    * \return L'image du bandeau (720 x 128 pixels).
*/
QImage Rendu::rendreTableau( const Niveau & niveau, int numeroNiveau ) const
{
    const int LT = 360, HT = 64, ZOOM = 2, Y0 = 26, HB = 38;
    const QImage::Format format = QImage::Format_ARGB32_Premultiplied;
    const Joueur & joueur = niveau.joueur();

    QImage base( LT, HT, format ), lum( LT, HT, format );
    base.fill( QColor( 5, 7, 20 ) );
    lum.fill( Qt::transparent );
    QPainter p( &base ), l( &lum );

    QFont police( "Press Start 2P" );
    police.setStyleStrategy( QFont::NoAntialias );
    police.setPixelSize( 16 );
    for ( QPainter * peintre : { &p, &l } )
    {
        peintre->setRenderHint( QPainter::TextAntialiasing, false );
        peintre->setFont( police );
    }

    // ---- le titre : étoiles qui scintillent, lettres dorées, reflet blanc qui passe
    for ( int i = 0; i < 26; ++i )
    {
        const qreal eclat = std::sin( m_temps * 0.09 + i * 2.1 );
        if ( eclat < 0.2 )
            continue;
        const int x = ( i * 53 + 7 ) % LT, y = 1 + ( i * 17 ) % 23;
        p.fillRect( x, y, 1, 1, QColor( 200, 215, 255 ) );
        if ( eclat > 0.8 )
            l.fillRect( x, y, 1, 1, QColor( 150, 170, 230 ) );
    }
    const QRect zoneTitre( 0, 3, LT, 20 );
    const QString titre( "LA HOTTE DU PERE NOEL" );
    p.setPen( QColor( 150, 20, 40 ) );
    p.drawText( zoneTitre.translated( 1, 2 ), Qt::AlignCenter, titre );
    p.setPen( QColor( 255, 206, 72 ) );
    p.drawText( zoneTitre, Qt::AlignCenter, titre );
    l.setPen( QColor( 150, 110, 30 ) );
    l.drawText( zoneTitre, Qt::AlignCenter, titre );
    const int reflet = ( m_temps * 4 ) % 700 - 60;
    for ( QPainter * peintre : { &p, &l } )
    {
        peintre->setClipRect( reflet, 0, 22, Y0 );
        peintre->setPen( QColor( 255, 255, 255 ) );
        peintre->drawText( zoneTitre, Qt::AlignCenter, titre );
        peintre->setClipping( false );
    }

    police.setPixelSize( 8 );
    p.setFont( police );
    l.setFont( police );

    // un "gros pixel" de 2 x 2, dessiné sur l'image et sur le calque lumineux
    auto point = [&]( int x, int y, const QColor & couleur, bool brille )
    {
        p.fillRect( x, y, 2, 2, couleur );
        if ( brille )
            l.fillRect( x, y, 2, 2, attenuer( couleur, 0.75 ) );
    };
    auto coeur = [&]( int x, int y, bool plein )
    {
        static const char * const dessin[6] = { ".XX.XX.", "XXXXXXX", "XXXXXXX", ".XXXXX.", "..XXX..", "...X..." };
        for ( int j = 0; j < 6; ++j )
            for ( int i = 0; i < 7; ++i )
                if ( dessin[j][i] == 'X' )
                    point( x + i * 2, y + j * 2, plein ? ( i == 1 && j == 1 ? QColor( 255, 200, 200 ) : QColor( 255, 60, 80 ) )
                                                       : QColor( 44, 34, 60 ), plein );
    };
    auto paquet = [&]( int x, int y, const QColor & couleur, bool plein )
    {
        for ( int j = 0; j < 5; ++j )
            for ( int i = 0; i < 5; ++i )
            {
                const bool ruban = ( i == 2 || j == 2 );
                if ( plein )
                    point( x + i * 2, y + j * 2, ruban ? QColor( 255, 214, 90 ) : couleur, true );
                else if ( i == 0 || j == 0 || i == 4 || j == 4 )
                    point( x + i * 2, y + j * 2, QColor( 44, 50, 88 ), false );
            }
    };
    auto bloc = [&]( int x, int largeurBloc, const QString & texte, const QColor & couleur )
    {
        p.fillRect( x, Y0 + 1, largeurBloc, HB - 2, QColor( 12, 16, 40 ) );
        p.fillRect( x + 1, Y0 + 2, largeurBloc - 2, 13, QColor( 18, 24, 56 ) );
        p.setPen( attenuer( couleur, 0.5 ) );
        p.setBrush( Qt::NoBrush );
        p.drawRect( x, Y0 + 1, largeurBloc - 1, HB - 3 );
        // coins lumineux
        for ( const QPoint & coin : { QPoint( x, Y0 + 1 ), QPoint( x + largeurBloc - 1, Y0 + 1 ),
                                      QPoint( x, Y0 + HB - 2 ), QPoint( x + largeurBloc - 1, Y0 + HB - 2 ) } )
        {
            p.fillRect( coin.x(), coin.y(), 1, 1, couleur );
            l.fillRect( coin.x(), coin.y(), 1, 1, couleur );
        }
        p.setPen( couleur );
        p.drawText( QRect( x, Y0 + 5, largeurBloc, 10 ), Qt::AlignCenter, texte );
        l.setPen( attenuer( couleur, 0.55 ) );
        l.drawText( QRect( x, Y0 + 5, largeurBloc, 10 ), Qt::AlignCenter, texte );
    };

    // vies : le dernier coeur bat quand il ne reste qu'une vie
    bloc( 0, 82, QString( "VIES %1/%2" ).arg( joueur.vies() ).arg( NB_VIES_DEPART ), QColor( 255, 90, 110 ) );
    for ( int i = 0; i < NB_VIES_DEPART; ++i )
    {
        const bool bat = ( joueur.vies() == 1 && i == 0 && ( m_temps / 8 ) % 2 == 0 );
        coeur( 15 + i * 19, Y0 + 20 - ( bat ? 1 : 0 ), i < joueur.vies() );
    }

    // hotte
    static const QColor paquets[3] = { QColor( 255, 90, 90 ), QColor( 90, 200, 255 ), QColor( 120, 230, 120 ) };
    bloc( 84, 86, QString( "HOTTE %1/%2" ).arg( joueur.nbCadeauxHotte() ).arg( CAPACITE_HOTTE ), QColor( 110, 210, 255 ) );
    for ( int i = 0; i < CAPACITE_HOTTE; ++i )
        paquet( 84 + 22 + i * 16, Y0 + 21, paquets[i % 3], i < joueur.nbCadeauxHotte() );

    // cadeaux déposés
    bloc( 172, 116, QString( "DEPOSES %1/%2" ).arg( niveau.nbDeposes() ).arg( NB_CADEAUX ), QColor( 255, 214, 90 ) );
    for ( int i = 0; i < NB_CADEAUX && i < niveau.cadeaux().size(); ++i )
        paquet( 172 + 5 + i * 12, Y0 + 21, niveau.cadeaux()[i].couleur(), i < niveau.nbDeposes() );

    // pas (et niveau du mode infini)
    bloc( 290, 70, QString( "PAS %1" ).arg( joueur.nbPas() ), QColor( 130, 240, 150 ) );
    p.setPen( QColor( 150, 160, 210 ) );
    p.drawText( QRect( 290, Y0 + 22, 70, 10 ), Qt::AlignCenter, QString( "NIV. %1" ).arg( numeroNiveau ) );
    p.end();
    l.end();

    // agrandissement net + halo lumineux (bloom), comme pour l'image du jeu
    QImage halo = lum;
    flouter( halo, 2 );
    QImage halo2 = lum.scaled( LT / 2, HT / 2, Qt::IgnoreAspectRatio, Qt::SmoothTransformation );
    flouter( halo2, 2 );
    QImage ecran( LT * ZOOM, HT * ZOOM, QImage::Format_RGB32 );
    QPainter e( &ecran );
    e.drawImage( ecran.rect(), base );
    e.setRenderHint( QPainter::SmoothPixmapTransform, true );
    e.setCompositionMode( QPainter::CompositionMode_Plus );
    e.drawImage( ecran.rect(), halo );
    e.setOpacity( 0.8 );
    e.drawImage( ecran.rect(), halo2 );
    e.setOpacity( 1.0 );
    e.setCompositionMode( QPainter::CompositionMode_SourceOver );
    for ( int y = 1; y < ecran.height(); y += 2 )
        e.fillRect( 0, y, ecran.width(), 1, QColor( 0, 0, 0, 40 ) );
    e.end();
    return ecran;
}

/** -----------------------------------------------------------
    * \Brief Sur un ordinateur lent, la fenêtre demande deux pas d'animation par
    *        image : le jeu s'affiche alors à 30 images/s, à la même vitesse.
*/
void Rendu::setDoublePas( bool doublePas )
{
    m_doublePas = doublePas;
}

/** -----------------------------------------------------------
    * \Brief Passe à la vue suivante (image finale, couleurs, lumière, pixels lumineux).
*/
void Rendu::vueSuivante()
{
    m_vue = ( m_vue + 1 ) % 4;
}

/** -----------------------------------------------------------
    * \Brief Retourne le numéro de la vue affichée (0 = image finale).
*/
int Rendu::vue() const
{
    return m_vue;
}

/** -----------------------------------------------------------
    * \Brief Ajoute un petit texte qui monte puis disparaît.
*/
void Rendu::ajouterTexte( const QPointF & position, const QString & texte, const QColor & couleur, int vie )
{
    Texte t;
    t.position = position;
    t.texte = texte;
    t.couleur = couleur;
    t.vie = vie;
    m_textes.append( t );
}

/** -----------------------------------------------------------
    * \Brief Tire un nombre réel au hasard.
*/
qreal Rendu::hasard( qreal min, qreal max )
{
    return std::uniform_real_distribution<qreal>( min, max )( m_alea );
}

/** -----------------------------------------------------------
    * \Brief Fabrique un sprite à partir de son dessin texte (16 lignes de 16 caractères).
    * \param lignes Le dessin.
    * \param principale La couleur qui remplace 'C' (cadeaux).
    * \return Les images couleur et lumière du sprite.
*/
Rendu::Sprite Rendu::construireSprite( const char * const lignes[16], const QColor & principale )
{
    Sprite s;
    s.couleur = QImage( TAILLE_SPRITE, TAILLE_SPRITE, QImage::Format_ARGB32_Premultiplied );
    s.lumiere = QImage( TAILLE_SPRITE, TAILLE_SPRITE, QImage::Format_ARGB32_Premultiplied );
    s.couleur.fill( Qt::transparent );
    s.lumiere.fill( Qt::transparent );
    s.ombre = s.couleur;
    s.ombre.fill( Qt::transparent );

    for ( int y = 0; y < TAILLE_SPRITE; ++y )
        for ( int x = 0; x < TAILLE_SPRITE; ++x )
        {
            char c = lignes[y][x];
            if ( c == '.' )
                continue;

            qreal part;
            QColor couleur = couleurPalette( c, principale, part );
            s.couleur.setPixel( x, y, couleur.rgba() );
            s.ombre.setPixel( x, y, qRgba( 0, 0, 0, 255 ) );
            if ( part > 0 )
                s.lumiere.setPixel( x, y, qRgba( int( couleur.red() * part ), int( couleur.green() * part ),
                                                 int( couleur.blue() * part ), int( 255 * part ) ) );
        }
    return s;
}

/** -----------------------------------------------------------
    * \Brief Flou "boîte" séparable (2 passes ~ flou gaussien), utilisé pour le bloom.
    * \param image L'image à flouter (format ARGB32 prémultiplié).
    * \param rayon Le rayon du flou en pixels.
*/
void Rendu::flouter( QImage & image, int rayon )
{
    const int w = image.width();
    const int h = image.height();
    const int n = 2 * rayon + 1;
    QVector<QRgb> tampon( w * h );

    for ( int passe = 0; passe < 2; ++passe )
    {
        // horizontal : image -> tampon
        for ( int y = 0; y < h; ++y )
        {
            const QRgb * ligne = reinterpret_cast<const QRgb *>( image.constScanLine( y ) );
            for ( int x = 0; x < w; ++x )
            {
                int a = 0, r = 0, g = 0, b = 0;
                for ( int k = -rayon; k <= rayon; ++k )
                {
                    int xx = x + k;
                    if ( xx < 0 || xx >= w ) continue;
                    QRgb c = ligne[xx];
                    a += qAlpha( c ); r += qRed( c ); g += qGreen( c ); b += qBlue( c );
                }
                tampon[y * w + x] = qRgba( r / n, g / n, b / n, a / n );
            }
        }
        // vertical : tampon -> image
        for ( int y = 0; y < h; ++y )
        {
            QRgb * ligne = reinterpret_cast<QRgb *>( image.scanLine( y ) );
            for ( int x = 0; x < w; ++x )
            {
                int a = 0, r = 0, g = 0, b = 0;
                for ( int k = -rayon; k <= rayon; ++k )
                {
                    int yy = y + k;
                    if ( yy < 0 || yy >= h ) continue;
                    QRgb c = tampon[yy * w + x];
                    a += qAlpha( c ); r += qRed( c ); g += qGreen( c ); b += qBlue( c );
                }
                ligne[x] = qRgba( r / n, g / n, b / n, a / n );
            }
        }
    }
}

/** -----------------------------------------------------------
    * \Brief Réduit la carte de lumière à quelques niveaux avec un tramage
    *        de Bayer : donne des halos "en marches", style rétro.
    * \param image La carte de lumière.
    * \param niveaux Le nombre de niveaux par couleur.
*/
void Rendu::posteriser( QImage & image, int niveaux )
{
    const qreal pas = 255.0 / ( niveaux - 1 );
    for ( int y = 0; y < image.height(); ++y )
    {
        QRgb * ligne = reinterpret_cast<QRgb *>( image.scanLine( y ) );
        for ( int x = 0; x < image.width(); ++x )
        {
            const qreal seuil = BAYER[y % 4][x % 4] / 16.0;
            QRgb c = ligne[x];
            int canaux[3] = { qRed( c ), qGreen( c ), qBlue( c ) };
            for ( int & v : canaux )
                v = qBound( 0, int( std::floor( v / pas + seuil ) * pas ), 255 );
            ligne[x] = qRgb( canaux[0], canaux[1], canaux[2] );
        }
    }
}

/** -----------------------------------------------------------
    * \Brief Fabrique une texture de bruit doux 64 x 64 qui se répète sans
    *        raccord : des valeurs au hasard tous les 8 pixels, reliées en douceur.
*/
void Rendu::construireBruit()
{
    const int N = 64, CASE = 8, G = N / CASE;
    std::mt19937 generateur( 77 );
    std::uniform_real_distribution<float> tirage( 0.0f, 1.0f );
    float grille[8][8];
    for ( int j = 0; j < G; ++j )
        for ( int i = 0; i < G; ++i )
            grille[j][i] = tirage( generateur );

    m_bruit.resize( N * N );
    for ( int y = 0; y < N; ++y )
        for ( int x = 0; x < N; ++x )
        {
            const int i0 = x / CASE, j0 = y / CASE, i1 = ( i0 + 1 ) % G, j1 = ( j0 + 1 ) % G;
            float fx = ( x % CASE ) / float( CASE ), fy = ( y % CASE ) / float( CASE );
            fx = fx * fx * ( 3 - 2 * fx );      // transition douce
            fy = fy * fy * ( 3 - 2 * fy );
            const float haut = grille[j0][i0] + ( grille[j0][i1] - grille[j0][i0] ) * fx;
            const float bas = grille[j1][i0] + ( grille[j1][i1] - grille[j1][i0] ) * fx;
            m_bruit[y * N + x] = haut + ( bas - haut ) * fy;
        }
}

/** -----------------------------------------------------------
    * \Brief Lit la texture de bruit (entre 0 et 1) en un point quelconque.
*/
qreal Rendu::bruit( qreal x, qreal y ) const
{
    const int N = 64;
    const int xi = int( std::floor( x ) ), yi = int( std::floor( y ) );
    const qreal fx = x - xi, fy = y - yi;
    const int x0 = ( ( xi % N ) + N ) % N, y0 = ( ( yi % N ) + N ) % N;
    const int x1 = ( x0 + 1 ) % N, y1 = ( y0 + 1 ) % N;
    const qreal haut = m_bruit[y0 * N + x0] + ( m_bruit[y0 * N + x1] - m_bruit[y0 * N + x0] ) * fx;
    const qreal bas = m_bruit[y1 * N + x0] + ( m_bruit[y1 * N + x1] - m_bruit[y1 * N + x0] ) * fx;
    return haut + ( bas - haut ) * fy;
}

/** -----------------------------------------------------------
    * \Brief Dessine le fond enneigé (couleurs claires : l'éclairage les assombrira),
    *        avec les traces de pas sur le parcours des lutins.
*/
void Rendu::construireFond( const Niveau & niveau )
{
    m_fond = QImage( L, H, QImage::Format_ARGB32_Premultiplied );
    std::mt19937 generateur( 1234 );
    std::uniform_int_distribution<int> tirage( 0, 99 );

    QVector<QPoint> chemin;
    for ( const Lutin & l : niveau.lutins() )
        for ( int k = l.borneMin(); k <= l.borneMax(); ++k )
            chemin.append( l.estHorizontal() ? QPoint( k, l.position().y() ) : QPoint( l.position().x(), k ) );

    for ( int y = 0; y < H; ++y )
        for ( int x = 0; x < L; ++x )
        {
            const int cx = x / TAILLE_SPRITE, cy = y / TAILLE_SPRITE;
            const int lx = x % TAILLE_SPRITE, ly = y % TAILLE_SPRITE;
            QColor c = ( ( cx + cy ) % 2 == 0 ) ? QColor( 178, 192, 222 ) : QColor( 168, 183, 215 );

            // congères : de larges ondulations claires et sombres dans la neige
            const qreal vague = std::sin( x * 0.09 + std::sin( y * 0.05 ) * 2.0 ) + std::sin( y * 0.11 + x * 0.03 );
            c = c.lighter( 100 + qRound( vague * 1.5 ) * 3 );

            int r = tirage( generateur );
            if ( r < 2 )      c = QColor( 214, 224, 248 );
            else if ( r < 6 ) c = c.darker( 108 );

            if ( chemin.contains( QPoint( cx, cy ) ) )
            {
                c = ( r < 20 ) ? QColor( 122, 134, 170 ) : QColor( 136, 148, 184 );
                if ( ( ( lx == 4 || lx == 5 ) && ly == 5 ) || ( ( lx == 10 || lx == 11 ) && ly == 11 ) )
                    c = QColor( 90, 98, 136 );
            }
            m_fond.setPixel( x, y, c.rgb() );
        }

    // relief de la neige : une hauteur par pixel (congères, bosses, chemins tassés
    // par les lutins), puis une "normale" par pixel = la direction vers laquelle
    // la neige est tournée. Une bosse tournée vers une lanterne sera plus éclairée.
    QVector<float> hauteur( L * H );
    for ( int y = 0; y < H; ++y )
        for ( int x = 0; x < L; ++x )
        {
            qreal h = 1.4 * ( std::sin( x * 0.09 + std::sin( y * 0.05 ) * 2.0 ) + std::sin( y * 0.11 + x * 0.03 ) )
                    + 2.4 * bruit( x * 1.0, y * 1.0 ) + 1.1 * bruit( x * 2.3 + 11, y * 2.3 + 5 );
            if ( chemin.contains( QPoint( x / TAILLE_SPRITE, y / TAILLE_SPRITE ) ) )
                h += 0.7 * bruit( x * 4.1, y * 4.1 );     // neige tassée, plus irrégulière
            hauteur[y * L + x] = float( h );
        }
    m_normales.resize( L * H * 3 );
    for ( int y = 0; y < H; ++y )
        for ( int x = 0; x < L; ++x )
        {
            const int xg = qMax( 0, x - 1 ), xd = qMin( L - 1, x + 1 ), yh = qMax( 0, y - 1 ), yb = qMin( H - 1, y + 1 );
            const qreal nx = -( hauteur[y * L + xd] - hauteur[y * L + xg] ) * 0.42;
            const qreal ny = -( hauteur[yb * L + x] - hauteur[yh * L + x] ) * 0.42;
            const qreal longueur = std::sqrt( nx * nx + ny * ny + 1.0 );
            m_normales[( y * L + x ) * 3] = float( nx / longueur );
            m_normales[( y * L + x ) * 3 + 1] = float( ny / longueur );
            m_normales[( y * L + x ) * 3 + 2] = float( 1.0 / longueur );
        }

    m_fondValide = true;
    m_fondAvecSapins = niveau.sapinsActifs();
    m_versionFond = niveau.version();
}

/** -----------------------------------------------------------
    * \Brief Fait jaillir des étincelles.
    * \param centre Le point de départ (pixels "pixel art").
    * \param couleur La couleur des étincelles.
    * \param nombre Le nombre d'étincelles.
    * \param force La vitesse initiale.
*/
void Rendu::exploser( const QPointF & centre, const QColor & couleur, int nombre, qreal force )
{
    for ( int i = 0; i < nombre; ++i )
    {
        Particule p;
        const qreal angle = hasard( 0, 6.2832 );
        const qreal vitesse = hasard( 0.3, 1.0 ) * force;
        p.position = centre;
        p.vitesse = QPointF( std::cos( angle ) * vitesse, std::sin( angle ) * vitesse - 0.6 );
        p.couleur = ( i % 4 == 0 ) ? QColor( 255, 255, 240 ) : couleur;
        p.vie = int( hasard( 25, 50 ) );
        m_particules.append( p );
    }

    // l'explosion éclaire brièvement la scène (et projette des ombres)
    Lumiere eclair( centre, 16.0 + nombre * 1.2, couleur );
    eclair.vie = 12;
    m_eclairs.append( eclair );
}

/** -----------------------------------------------------------
    * \Brief Compare le niveau avec l'image précédente pour déclencher les effets :
    *        ramassage, dépôt, contact avec un lutin, nouvelle partie.
*/
void Rendu::detecterEvenements( const Niveau & niveau, EtatPartie etat )
{
    Q_UNUSED( etat );
    const Joueur & joueur = niveau.joueur();
    const qreal T = TAILLE_SPRITE;

    const bool nouvellePartie = m_premier
            || niveau.version() != m_versionVue
            || joueur.vies() > m_viesPrec
            || niveau.nbDeposes() < m_deposesPrec
            || joueur.nbPas() < m_pasPrec
            || niveau.nbCadeauxDisponibles() > m_disponiblesPrec;

    if ( nouvellePartie )
    {
        m_particules.clear();
        m_eclairs.clear();
        m_traces.clear();
        m_textes.clear();
        m_onde = 0;
        m_extinction = 0;
        m_apparition = 12;
        m_allumage = 0;
        m_anglesLutins.clear();
        m_pleineSignalee = false;
        m_joueurPrec = joueur.position();
        if ( m_numeroNiveau > 1 )
            ajouterTexte( QPointF( L / 2.0, H / 2.0 ), QString( "NIVEAU %1" ).arg( m_numeroNiveau ),
                          QColor( 255, 215, 80 ), 70 );
        else
            ajouterTexte( QPointF( L / 2.0, H / 2.0 + 8 ), "RAMENE LES 9 CADEAUX !", QColor( 255, 215, 80 ), 75 );
        m_tremblement = 0;
        m_flash = 0;
        m_joueurVersGauche = false;
        m_affJoueur = QPointF( joueur.position() );
        m_affLutins.clear();
        for ( const Lutin & l : niveau.lutins() )
            m_affLutins.append( QPointF( l.position() ) );
        m_affCadeaux.clear();
        for ( const Cadeau & c : niveau.cadeaux() )
            m_affCadeaux.append( QPointF( c.position() ) );
        m_affYetis.clear();
        for ( const Yeti & y : niveau.yetis() )
            m_affYetis.append( QPointF( y.position() ) );
        m_versionVue = niveau.version();
    }
    else
    {
        if ( joueur.vies() < m_viesPrec )
        {
            m_tremblement = 14;
            m_flash = 12;
            exploser( ( m_affJoueur + QPointF( 0.5, 0.5 ) ) * T, QColor( 255, 50, 50 ), 34, 1.8 );
            m_ondeCentre = ( m_affJoueur + QPointF( 0.5, 0.5 ) ) * T;
            m_onde = 1;
            ajouterTexte( m_ondeCentre - QPointF( 0, 12 ), "-1 VIE", QColor( 255, 80, 80 ), 50 );
        }
        if ( joueur.nbCadeauxHotte() > m_hottePrec )
        {
            const QPointF centre = ( QPointF( joueur.position() ) + QPointF( 0.5, 0.5 ) ) * T;
            exploser( centre, QColor( 255, 215, 90 ), 18, 1.2 );
            ajouterTexte( centre, QString( "+%1" ).arg( joueur.nbCadeauxHotte() - m_hottePrec ), QColor( 255, 225, 110 ) );
        }
        if ( niveau.nbDeposes() > m_deposesPrec )
        {
            const QPointF centre = ( QPointF( niveau.traineau() ) + QPointF( 0.5, 0.3 ) ) * T;
            exploser( centre, QColor( 255, 230, 120 ), 36, 1.7 );
            ajouterTexte( centre + QPointF( 14, 0 ), QString( "DEPOT +%1" ).arg( niveau.nbDeposes() - m_deposesPrec ),
                          QColor( 140, 255, 160 ), 55 );
        }

        // traces de pas dans la neige
        if ( joueur.position() != m_joueurPrec )
        {
            const QPoint d = joueur.position() - m_joueurPrec;
            if ( qAbs( d.x() ) + qAbs( d.y() ) == 1 )
            {
                Trace t;
                t.caseGrille = m_joueurPrec;
                t.horizontale = ( d.x() != 0 );
                t.age = 0;
                m_traces.append( t );
                if ( m_traces.size() > 90 )
                    m_traces.remove( 0 );

                // un petit nuage de neige soulevé par le pas
                for ( int k = 0; k < 5; ++k )
                {
                    Particule neige;
                    neige.position = ( QPointF( t.caseGrille ) + QPointF( hasard( 0.3, 0.7 ), 0.9 ) ) * T;
                    neige.vitesse = QPointF( hasard( -0.5, 0.5 ) - d.x() * 0.4, hasard( -0.7, -0.2 ) - d.y() * 0.3 );
                    neige.couleur = QColor( 225, 235, 255 );
                    neige.vie = int( hasard( 10, 20 ) );
                    m_particules.append( neige );
                }
            }
            m_joueurPrec = joueur.position();
        }

        // hotte pleine sur un cadeau : il n'est pas ramassé, on le signale
        bool surCadeau = false;
        for ( const Cadeau & cadeau : niveau.cadeaux() )
            if ( cadeau.estDisponible() && cadeau.position() == joueur.position() )
                surCadeau = true;
        if ( surCadeau && joueur.hottePleine() && ! m_pleineSignalee )
            ajouterTexte( ( QPointF( joueur.position() ) + QPointF( 0.5, 0.2 ) ) * T, "HOTTE PLEINE !",
                          QColor( 255, 150, 60 ), 45 );
        m_pleineSignalee = surCadeau && joueur.hottePleine();
    }

    m_premier = false;
    m_viesPrec = joueur.vies();
    m_hottePrec = joueur.nbCadeauxHotte();
    m_deposesPrec = niveau.nbDeposes();
    m_pasPrec = joueur.nbPas();
    m_disponiblesPrec = niveau.nbCadeauxDisponibles();
}

/** -----------------------------------------------------------
    * \Brief Avance les animations. Appelée 60 fois par seconde : les glissements,
    *        la neige et les particules avancent d'un demi-pas à chaque appel
    *        (mouvement très fluide) ; les compteurs n'avancent qu'un appel sur
    *        deux (m_demi), donc 30 fois par seconde.
*/
void Rendu::animer( const Niveau & niveau, EtatPartie etat )
{
    m_demi = ! m_demi;
    m_victoire = ( etat == GAGNEE );
    const qreal PI = 3.14159265358979;

    // les personnages glissent vers leur case (téléportation si trop loin)
    auto glisser = []( QPointF & affiche, const QPointF & cible )
    {
        QPointF d = cible - affiche;
        if ( std::abs( d.x() ) + std::abs( d.y() ) > 1.6 )
            affiche = cible;
        else
            affiche += d * 0.2;
    };

    const QPointF cibleJoueur( niveau.joueur().position() );
    if ( cibleJoueur.x() < m_affJoueur.x() - 0.01 ) m_joueurVersGauche = true;
    else if ( cibleJoueur.x() > m_affJoueur.x() + 0.01 ) m_joueurVersGauche = false;
    glisser( m_affJoueur, cibleJoueur );

    const QVector<Lutin> & lutins = niveau.lutins();
    for ( int i = 0; i < m_affLutins.size() && i < lutins.size(); ++i )
        glisser( m_affLutins[i], QPointF( lutins[i].position() ) );
    for ( int i = 0; i < m_affCadeaux.size() && i < niveau.cadeaux().size(); ++i )
        glisser( m_affCadeaux[i], QPointF( niveau.cadeaux()[i].position() ) );

    for ( int i = 0; i < m_affYetis.size() && i < niveau.yetis().size(); ++i )
        glisser( m_affYetis[i], QPointF( niveau.yetis()[i].position() ) );

    // le faisceau de chaque lutin pivote en douceur quand il fait demi-tour
    for ( int i = 0; i < lutins.size(); ++i )
    {
        const qreal cible = lutins[i].estHorizontal() ? ( lutins[i].sens() > 0 ? 0.0 : PI )
                                                      : ( lutins[i].sens() > 0 ? PI / 2 : -PI / 2 );
        if ( i >= m_anglesLutins.size() )
            m_anglesLutins.append( cible );
        qreal ecart = cible - m_anglesLutins[i];
        while ( ecart > PI ) ecart -= 2 * PI;
        while ( ecart < -PI ) ecart += 2 * PI;
        m_anglesLutins[i] += ecart * 0.10;
    }

    // particules : un demi-pas à chaque appel ; gravité et frottement un appel sur deux
    for ( int i = m_particules.size() - 1; i >= 0; --i )
    {
        Particule & p = m_particules[i];
        p.position += p.vitesse * 0.5;
        if ( m_demi )
        {
            p.vitesse.setY( p.vitesse.y() + 0.04 );
            p.vitesse *= 0.95;
            if ( --p.vie <= 0 )
                m_particules.remove( i );
        }
    }

    // neige (avec des rafales de vent)
    for ( Flocon & f : m_flocons )
    {
        f.position.ry() += f.vitesse * 0.5;
        f.position.rx() += ( std::sin( f.phase + f.position.y() * 0.06 ) * 0.25
                             + ( 0.18 + 0.22 * std::sin( m_image * 0.011 ) ) * f.vitesse ) * 0.5;
        if ( f.position.y() > H + 2 )
            f.position = QPointF( hasard( 0, L ), -2 );
        if ( f.position.x() < 0 ) f.position.rx() += L;
        if ( f.position.x() >= L ) f.position.rx() -= L;
    }

    for ( int i = m_textes.size() - 1; i >= 0; --i )
    {
        m_textes[i].position.ry() -= 0.175;
        if ( m_demi && --m_textes[i].vie <= 0 )
            m_textes.remove( i );
    }

    if ( ! m_demi )
        return;

    // ---- la suite n'avance que 30 fois par seconde
    m_image++;
    if ( m_allumage < 1000 ) m_allumage++;
    if ( m_tremblement > 0 ) m_tremblement--;
    if ( m_flash > 0 ) m_flash--;
    if ( m_apparition > 0 ) m_apparition--;
    if ( m_onde > 0 && ++m_onde > 26 ) m_onde = 0;
    if ( etat == PERDUE && m_extinction < 90 ) m_extinction++;

    for ( int i = m_eclairs.size() - 1; i >= 0; --i )
        if ( --m_eclairs[i].vie <= 0 )
            m_eclairs.remove( i );
    for ( int i = m_traces.size() - 1; i >= 0; --i )
        if ( ++m_traces[i].age > 100 )    // environ 3 secondes
            m_traces.remove( i );

    // les cadeaux laissent échapper de petites étincelles de leur couleur
    const QVector<Cadeau> & cadeaux = niveau.cadeaux();
    for ( int i = 0; i < cadeaux.size() && i < m_affCadeaux.size(); ++i )
    {
        if ( ! cadeaux[i].estDisponible() || hasard( 0, 1 ) > 0.07 )
            continue;
        Particule etincelle;
        etincelle.position = ( m_affCadeaux[i] + QPointF( hasard( 0.2, 0.8 ), hasard( 0.3, 0.7 ) ) ) * TAILLE_SPRITE;
        etincelle.vitesse = QPointF( hasard( -0.15, 0.15 ), hasard( -0.75, -0.4 ) );
        etincelle.couleur = cadeaux[i].couleur().lighter( 150 );
        etincelle.vie = int( hasard( 14, 26 ) );
        m_particules.append( etincelle );
    }

    // feu d'artifice de victoire
    if ( etat == GAGNEE && m_image % 12 == 0 )
    {
        static const QColor couleurs[4] = { QColor( 255, 80, 80 ), QColor( 255, 215, 80 ),
                                            QColor( 90, 220, 255 ), QColor( 120, 255, 140 ) };
        exploser( QPointF( hasard( 20, L - 20 ), hasard( 15, H / 2 ) ), couleurs[m_image / 12 % 4], 40, 2.2 );
    }
}

/** -----------------------------------------------------------
    * \Brief Dessine un sprite (couleurs + pixels lumineux) sur une case et
    *        l'enregistre comme "occulteur" : il projettera une ombre.
    * \return Le numéro de l'occulteur (pour qu'une lumière portée par cet
    *         objet ne projette pas sa propre ombre).
*/
int Rendu::dessinerSprite( QPainter & peintre, QPainter & lumiere, QPainter & masque, const Sprite & sprite,
                           const QPointF & caseEcran, int decalageY, bool miroir, qreal intensite, qreal hauteur )
{
    const QPoint pos( qRound( caseEcran.x() * TAILLE_SPRITE ), qRound( caseEcran.y() * TAILLE_SPRITE ) );
    const QPoint posSprite = pos + QPoint( 0, decalageY );

    peintre.drawImage( posSprite, miroir ? sprite.couleur.mirrored( true, false ) : sprite.couleur );
    masque.drawImage( posSprite, miroir ? sprite.ombre.mirrored( true, false ) : sprite.ombre );
    lumiere.setOpacity( intensite );
    lumiere.drawImage( posSprite, miroir ? sprite.lumiere.mirrored( true, false ) : sprite.lumiere );
    lumiere.setOpacity( 1.0 );

    Occulteur o;
    o.pieds = QPointF( pos.x() + 8, pos.y() + 15 );
    o.sprite = &sprite;
    o.miroir = miroir;
    o.hauteur = hauteur;
    m_occulteurs.append( o );
    return m_occulteurs.size() - 1;
}

/** -----------------------------------------------------------
    * \Brief Dessine l'ombre d'un objet : sa silhouette, couchée sur le sol dans
    *        la direction opposée à la lumière et étirée (transformation affine).
    * \param origine Coin de l'image de destination (pixels "pixel art").
    * \param direction Direction de l'ombre (vecteur de longueur 1).
    * \param etirement Longueur de l'ombre (1 = hauteur de l'objet).
*/
void Rendu::dessinerOmbre( QPainter & peintre, const Occulteur & o, const QPointF & origine,
                           const QPointF & direction, qreal etirement, qreal opacite ) const
{
    const QPointF pieds = o.pieds - origine;
    const qreal e = etirement * o.hauteur;
    // l'axe horizontal du sprite devient perpendiculaire à l'ombre, son axe vertical la suit
    peintre.setTransform( QTransform( -direction.y(), direction.x(),
                                      -direction.x() * e, -direction.y() * e,
                                      pieds.x(), pieds.y() ) );
    peintre.setOpacity( opacite );
    peintre.drawImage( QPointF( -8, -15 ), o.miroir ? o.sprite->ombre.mirrored( true, false ) : o.sprite->ombre );
    peintre.setOpacity( 1.0 );
    peintre.resetTransform();
}

/** -----------------------------------------------------------
    * \Brief Dessine le terrain et ses occupants, et liste les sources de lumière.
*/
void Rendu::dessinerScene( QPainter & p, QPainter & l, QPainter & m, QVector<Lumiere> & lumieres,
                           const Niveau & niveau, EtatPartie etat )
{
    Q_UNUSED( etat );
    const qreal T = TAILLE_SPRITE;
    p.drawImage( 0, 0, m_fond );

    // traces de pas du Père Noël : la neige les recouvre en 3 secondes environ
    for ( const Trace & t : m_traces )
    {
        const int x = t.caseGrille.x() * TAILLE_SPRITE, y = t.caseGrille.y() * TAILLE_SPRITE;
        const int opacite = 210 - t.age * 210 / 100;
        const QColor creux( 62, 72, 120, opacite ), bord( 235, 240, 255, opacite / 2 );
        if ( t.horizontale )
        {
            p.fillRect( x + 3, y + 9, 3, 2, creux );
            p.fillRect( x + 3, y + 11, 3, 1, bord );
            p.fillRect( x + 10, y + 12, 3, 2, creux );
            p.fillRect( x + 10, y + 14, 3, 1, bord );
        }
        else
        {
            p.fillRect( x + 5, y + 3, 2, 3, creux );
            p.fillRect( x + 7, y + 3, 1, 3, bord );
            p.fillRect( x + 9, y + 10, 2, 3, creux );
            p.fillRect( x + 11, y + 10, 1, 3, bord );
        }
    }

    // la neige scintille : quelques cristaux s'allument un instant (et brillent grâce au bloom)
    for ( int i = 0; i < 80; ++i )
    {
        const qreal eclat = std::sin( m_image * 0.07 + i * 1.7 );
        if ( eclat < 0.90 )
            continue;
        const int x = ( i * 97 + 13 ) % L, y = ( i * 57 + 31 + i * i ) % H;
        p.fillRect( x, y, 1, 1, QColor( 255, 255, 255 ) );
        l.fillRect( x, y, 1, 1, eclat > 0.97 ? QColor( 190, 210, 255 ) : QColor( 90, 105, 150 ) );
    }

    // sapins et traîneau
    static const QColor guirlandes[4] = { QColor( 255, 60, 60 ), QColor( 255, 210, 60 ),
                                          QColor( 80, 200, 255 ), QColor( 255, 90, 220 ) };
    for ( int ligne = 0; ligne < NB_LIGNES; ++ligne )
        for ( int colonne = 0; colonne < NB_COLONNES; ++colonne )
        {
            const QPoint c( colonne, ligne );
            const TypeCase type = niveau.typeCase( c );

            if ( type == SAPIN )
            {
                const qreal pulsation = 0.85 + 0.15 * std::sin( m_image * 0.08 + colonne );
                const int id = dessinerSprite( p, l, m, m_sapin, QPointF( c ), 0, false, pulsation, 1.35 );
                for ( int k = 0; k < 8; ++k )
                {
                    if ( ( m_image / 10 + k + colonne * 3 + ligne ) % 4 == 3 )
                        continue;   // ampoule éteinte : clignotement
                    const QColor couleur = guirlandes[( k + colonne + ligne ) % 4];
                    const int x = colonne * TAILLE_SPRITE + Sprites::GUIRLANDES[k][0];
                    const int y = ligne * TAILLE_SPRITE + Sprites::GUIRLANDES[k][1];
                    p.fillRect( x, y, 1, 1, couleur );
                    l.fillRect( x, y, 1, 1, couleur );
                }
                lumieres.append( { QPointF( colonne * T + 7.5, ligne * T + 1.5 ), T * 1.7 * pulsation, QColor( 150, 112, 58 ), id } );
                lumieres.append( { QPointF( colonne * T + 8, ligne * T + 9 ), T * 1.0, QColor( 70, 40, 100 ), id } );
            }
            else if ( type == TRAINEAU )
            {
                const int id = dessinerSprite( p, l, m, m_traineau, QPointF( c ), 0, false, 1.0, 0.7 );

                // les cadeaux déposés s'empilent sur le traîneau
                static const int pile[9][2] = { { 3, 2 }, { 6, 2 }, { 9, 2 }, { 12, 2 }, { 4, -1 },
                                                { 7, -1 }, { 10, -1 }, { 5, -4 }, { 8, -4 } };
                for ( int i = 0; i < niveau.nbDeposes() && i < 9; ++i )
                {
                    const QColor couleur = niveau.cadeaux()[i].couleur();
                    const int x = colonne * TAILLE_SPRITE + pile[i][0];
                    const int y = ligne * TAILLE_SPRITE + pile[i][1];
                    p.fillRect( x, y, 3, 3, couleur );
                    p.fillRect( x + 1, y, 1, 3, QColor( 255, 206, 72 ) );
                    l.fillRect( x, y, 3, 3, attenuer( couleur, 0.5 ) );
                }

                // quand la hotte contient des cadeaux, un anneau doré appelle le Père Noël
                if ( niveau.joueur().nbCadeauxHotte() > 0 )
                {
                    const int phase = m_image % 36;
                    const qreal rayon = 5 + phase * 0.45;
                    const QColor anneau( 255, 214, 90, 230 - phase * 6 );
                    const QPointF centre( colonne * T + 8, ligne * T + 9 );
                    for ( QPainter * peintre : { &p, &l } )
                    {
                        peintre->setPen( anneau );
                        peintre->setBrush( Qt::NoBrush );
                        peintre->drawEllipse( centre, rayon, rayon * 0.7 );
                    }
                }

                const qreal flamme = 0.85 + 0.1 * std::sin( m_image * 0.5 ) + hasard( 0, 0.06 );
                lumieres.append( { QPointF( colonne * T + 1.5, ligne * T + 2.5 ), T * 3.2 * flamme, QColor( 255, 180, 100 ), id } );
            }
        }

    // cadeaux disponibles (ils flottent et pulsent)
    const QVector<Cadeau> & cadeaux = niveau.cadeaux();
    for ( int i = 0; i < cadeaux.size() && i < m_affCadeaux.size(); ++i )
    {
        if ( ! cadeaux[i].estDisponible() )
            continue;
        const int flotte = ( std::sin( m_image * 0.15 + i ) > 0 ) ? 0 : -1;
        const qreal pulsation = 0.7 + 0.3 * std::sin( m_image * 0.12 + i * 1.3 );
        const int id = dessinerSprite( p, l, m, m_spritesCadeaux[i], m_affCadeaux[i], flotte, false, pulsation, 0.6 );
        lumieres.append( { ( m_affCadeaux[i] + QPointF( 0.5, 0.55 ) ) * T, T * 1.5 * pulsation,
                           cadeaux[i].couleur(), id } );
    }

    // lutins (lumière rouge inquiétante)
    const QVector<Lutin> & lutins = niveau.lutins();
    for ( int i = 0; i < lutins.size() && i < m_affLutins.size(); ++i )
    {
        const bool miroir = lutins[i].estHorizontal() && lutins[i].sens() < 0;
        const int saut = ( ( m_image / 5 + i ) % 2 ) ? -1 : 0;
        const int id = dessinerSprite( p, l, m, m_lutin, m_affLutins[i], saut, miroir );
        const QPointF centre = ( m_affLutins[i] + QPointF( 0.5, 0.45 ) ) * T;
        lumieres.append( { centre, T * 1.5, QColor( 215, 70, 70 ), id } );

        // sa lanterne rouge : un faisceau qui balaie le chemin devant lui
        // (décor uniquement : seul le contact sur la même case fait perdre une vie)
        if ( i < m_anglesLutins.size() )
        {
            Lumiere faisceau( centre, T * 5.5, QColor( 255, 64, 48 ), id );
            faisceau.faisceau = true;
            faisceau.direction = QPointF( std::cos( m_anglesLutins[i] ), std::sin( m_anglesLutins[i] ) );
            lumieres.append( faisceau );
        }
    }

    // yétis (mode infini) : ils poursuivent le Père Noël, yeux de glace lumineux
    for ( int i = 0; i < m_affYetis.size(); ++i )
    {
        const int pas = ( ( m_image / 7 + i ) % 2 ) ? -1 : 0;
        const bool versGauche = m_affJoueur.x() < m_affYetis[i].x();
        const int id = dessinerSprite( p, l, m, m_yeti, m_affYetis[i], pas, versGauche, 1.0, 1.2 );
        const qreal souffle = 0.85 + 0.15 * std::sin( m_image * 0.2 + i );
        lumieres.append( { ( m_affYetis[i] + QPointF( 0.5, 0.4 ) ) * T, T * 2.2 * souffle, QColor( 80, 190, 255 ), id } );
    }

    // Père Noël et sa lanterne
    const Joueur & joueur = niveau.joueur();
    const QPointF cible( joueur.position() );
    const bool bouge = std::abs( cible.x() - m_affJoueur.x() ) + std::abs( cible.y() - m_affJoueur.y() ) > 0.05;
    const int saut = bouge ? ( ( m_image / 3 ) % 2 ? -1 : 0 ) : ( ( m_image / 14 ) % 2 ? -1 : 0 );
    dessinerSprite( p, l, m, m_pereNoel, m_affJoueur, saut, m_joueurVersGauche );

    // la hotte : un petit paquet par cadeau transporté, sur le dos
    static const QColor paquets[3] = { QColor( 255, 90, 90 ), QColor( 90, 200, 255 ), QColor( 120, 230, 120 ) };
    const int ex = qRound( m_affJoueur.x() * T ) + ( m_joueurVersGauche ? 12 : 0 );
    const int ey = qRound( m_affJoueur.y() * T ) + saut;
    for ( int k = 0; k < joueur.nbCadeauxHotte(); ++k )
    {
        p.fillRect( ex, ey + 8 - k * 3, 4, 3, paquets[k % 3] );
        l.fillRect( ex, ey + 8 - k * 3, 4, 3, attenuer( paquets[k % 3], 0.6 ) );
    }

    const qreal vacillement = 0.93 + hasard( 0, 0.07 );
    // après une défaite, la lanterne du Père Noël s'éteint doucement
    const qreal extinction = qMax( 0.22, 1.0 - m_extinction / 70.0 );

    // la lanterne, tenue à bout de bras du côté où il regarde : comme la lumière
    // part de sa main, le Père Noël projette lui aussi son ombre, de l'autre côté
    const int lx = qRound( m_affJoueur.x() * T ) + ( m_joueurVersGauche ? -1 : 15 );
    const int ly = qRound( m_affJoueur.y() * T ) + 9 + saut;
    p.fillRect( lx, ly - 1, 2, 1, QColor( 96, 60, 30 ) );
    const QColor flamme = attenuer( QColor( 255, 236, 150 ), extinction );
    p.fillRect( lx, ly, 2, 3, flamme );
    l.fillRect( lx, ly, 2, 3, flamme );
    lumieres.append( { QPointF( lx + 1, ly + 1.5 ), T * 5.2 * vacillement * extinction, QColor( 255, 196, 120 ), -1 } );

    // éclairs des explosions (étincelles, feu d'artifice)
    for ( const Lumiere & eclair : m_eclairs )
    {
        Lumiere lum = eclair;
        lum.rayon = eclair.rayon * ( 0.35 + eclair.vie / 18.0 );
        lumieres.append( lum );
    }

    // au début de la partie, les lumières s'allument en vague depuis le traîneau
    if ( m_allumage < 80 )
    {
        const QPointF depart = ( QPointF( niveau.traineau() ) + QPointF( 0.5, 0.5 ) ) * T;
        const qreal front = m_allumage * 5.0;
        for ( Lumiere & lum : lumieres )
        {
            const QPointF d = lum.centre - depart;
            lum.rayon *= qBound( 0.0, ( front - std::sqrt( d.x() * d.x() + d.y() * d.y() ) ) / 30.0, 1.0 );
        }
    }
}

/** -----------------------------------------------------------
    * \Brief Calcule la carte de lumière, pixel par pixel.
    *
    * Pour chaque pixel on additionne :
    *  - le clair de lune, coloré par une aurore boréale qui ondule ;
    *  - chaque lumière proche : plus forte près de son centre, et plus forte si
    *    la neige est tournée vers elle (relief, voir m_normales).
    * Les ombres : pour chaque lumière on dessine la silhouette étirée des objets
    * voisins, du côté opposé à la lumière ; un pixel du sol sous une silhouette
    * ne reçoit presque pas cette lumière. Les personnages eux-mêmes (repérés par
    * le masque) reçoivent toujours la lumière, pour rester lisibles.
    * \param lumieres Les sources de lumière de l'image.
    * \param masque Les pixels occupés par un personnage ou un objet.
*/
QImage Rendu::eclairage( const QVector<Lumiere> & lumieres, const QImage & masque ) const
{
    const QImage::Format format = QImage::Format_ARGB32_Premultiplied;
    QVector<float> cumul( L * H * 3 );

    // contour des personnages : pour chaque pixel du bord, la direction "vers
    // l'extérieur". Un bord tourné vers une lumière sera plus éclairé (liseré lumineux).
    QVector<float> bord( L * H * 2, 0.0f );
    for ( int y = 0; y < H; ++y )
        for ( int x = 0; x < L; ++x )
        {
            if ( qAlpha( masque.pixel( x, y ) ) == 0 )
                continue;
            const bool gauche = x == 0 || qAlpha( masque.pixel( x - 1, y ) ) > 0;
            const bool droite = x == L - 1 || qAlpha( masque.pixel( x + 1, y ) ) > 0;
            const bool haut = y == 0 || qAlpha( masque.pixel( x, y - 1 ) ) > 0;
            const bool bas = y == H - 1 || qAlpha( masque.pixel( x, y + 1 ) ) > 0;
            const float ex = float( gauche ) - float( droite ), ey = float( haut ) - float( bas );
            const float longueur = std::sqrt( ex * ex + ey * ey );
            if ( longueur > 0 )
            {
                bord[( y * L + x ) * 2] = ex / longueur;
                bord[( y * L + x ) * 2 + 1] = ey / longueur;
            }
        }
    const qreal aurore = m_victoire ? 2.6 : 1.0;    // l'aurore s'embrase après une victoire

    // 1. clair de lune (la lune est en haut à gauche) + aurore boréale
    QImage ombresLune( L, H, format );
    ombresLune.fill( Qt::transparent );
    {
        QPainter pl( &ombresLune );
        for ( const Occulteur & o : m_occulteurs )
            dessinerOmbre( pl, o, QPointF( 0, 0 ), QPointF( 0.80, 0.60 ), 1.15, 1.0 );
    }
    for ( int y = 0; y < H; ++y )
    {
        const QRgb * ligneMasque = reinterpret_cast<const QRgb *>( masque.constScanLine( y ) );
        const QRgb * ligneOmbre = reinterpret_cast<const QRgb *>( ombresLune.constScanLine( y ) );
        for ( int x = 0; x < L; ++x )
        {
            const int i = ( y * L + x ) * 3;
            // l'aurore : le vert et le violet se relaient en larges rubans qui ondulent
            const qreal onde = std::sin( ( x + y * 0.6 + m_image * 0.4 ) * 0.034 + 1.4 * std::sin( y * 0.021 + m_image * 0.008 ) );
            const qreal verte = 0.5 + 0.5 * onde, violette = 1.0 - verte;

            qreal relief = 1.0;
            const int ib = ( y * L + x ) * 2;
            // les personnages restent bien lisibles, avec un liseré froid côté lune
            qreal bonus = 50.0 + 40.0 * qMax( 0.0, bord[ib] * -0.74 + bord[ib + 1] * -0.67 );
            if ( qAlpha( ligneMasque[x] ) == 0 )
            {
                bonus = 0.0;
                relief = qBound( 0.0, m_normales[i] * -0.50 + m_normales[i + 1] * -0.45 + m_normales[i + 2] * 0.74, 1.0 ) * 1.3;
                if ( qAlpha( ligneOmbre[x] ) > 0 )
                    relief *= 0.42;
            }
            cumul[i]     = float( ( 13 + 20 * violette * aurore ) * relief + bonus );
            cumul[i + 1] = float( ( 19 + ( 30 * verte + 3 * violette ) * aurore ) * relief + bonus );
            cumul[i + 2] = float( ( 50 + ( 16 * verte + 28 * violette ) * aurore ) * relief + bonus );
        }
    }

    // 2. les lumières
    for ( const Lumiere & lum : lumieres )
    {
        if ( lum.rayon < 1.0 )
            continue;
        const qreal r = lum.rayon;
        const int x0 = qMax( 0, int( std::floor( lum.centre.x() - r ) ) ), x1 = qMin( L - 1, int( std::ceil( lum.centre.x() + r ) ) );
        const int y0 = qMax( 0, int( std::floor( lum.centre.y() - r ) ) ), y1 = qMin( H - 1, int( std::ceil( lum.centre.y() + r ) ) );
        if ( x1 < x0 || y1 < y0 )
            continue;

        // silhouettes des ombres portées par cette lumière
        const bool avecOmbres = ( r >= 20.0 );
        QImage ombres;
        if ( avecOmbres )
        {
            ombres = QImage( x1 - x0 + 1, y1 - y0 + 1, format );
            ombres.fill( Qt::transparent );
            QPainter po( &ombres );
            for ( int k = 0; k < m_occulteurs.size(); ++k )
            {
                if ( k == lum.proprietaire )
                    continue;
                const Occulteur & o = m_occulteurs[k];
                const QPointF d = o.pieds - QPointF( 0, 3 ) - lum.centre;
                const qreal distance = std::sqrt( d.x() * d.x() + d.y() * d.y() );
                if ( distance < 3.0 || distance > r + 4 )
                    continue;
                // plus l'objet est loin de la lumière, plus son ombre est longue
                const qreal etirement = qBound( 0.7, 0.55 + distance / 22.0, 2.6 );
                dessinerOmbre( po, o, QPointF( x0, y0 ), d / distance, etirement, 1.0 );
            }
        }

        const qreal hauteurLampe = 5.0 + r * 0.16;      // la lumière est un peu au-dessus du sol
        const qreal rouge = lum.couleur.red(), vert = lum.couleur.green(), bleu = lum.couleur.blue();
        for ( int y = y0; y <= y1; ++y )
        {
            const QRgb * ligneMasque = reinterpret_cast<const QRgb *>( masque.constScanLine( y ) );
            const QRgb * ligneOmbre = avecOmbres ? reinterpret_cast<const QRgb *>( ombres.constScanLine( y - y0 ) ) : nullptr;
            for ( int x = x0; x <= x1; ++x )
            {
                const qreal dx = lum.centre.x() - ( x + 0.5 ), dy = lum.centre.y() - ( y + 0.5 );
                const qreal distance2 = dx * dx + dy * dy;
                if ( distance2 >= r * r )
                    continue;
                const qreal distance = std::sqrt( distance2 );
                const qreal proche = 1.0 - distance / r;
                qreal force = proche * std::sqrt( proche ) * 1.45;       // s'affaiblit avec la distance
                if ( lum.faisceau )
                {
                    // faisceau : seulement les pixels situés devant la lanterne, dans un cône
                    const qreal alignement = distance < 1.0 ? 1.0
                            : ( -dx * lum.direction.x() - dy * lum.direction.y() ) / distance;
                    if ( alignement < 0.82 )
                        continue;
                    force = std::sqrt( proche ) * 1.05 * qMin( 1.0, ( alignement - 0.82 ) / 0.10 );
                }

                const int i = ( y * L + x ) * 3;
                if ( qAlpha( ligneMasque[x] ) == 0 )
                {
                    // relief : la neige tournée vers la lampe est plus éclairée
                    const qreal oriente = ( m_normales[i] * dx + m_normales[i + 1] * dy + m_normales[i + 2] * hauteurLampe )
                            / std::sqrt( distance2 + hauteurLampe * hauteurLampe );
                    force *= qBound( 0.0, 0.35 + oriente * 1.1, 1.5 );
                    if ( ligneOmbre && qAlpha( ligneOmbre[x - x0] ) > 0 )
                        force *= 0.10;
                }
                else
                {
                    // un personnage reçoit une lumière plus blanche et jamais trop forte : il reste lisible
                    // ... et son bord tourné vers la lampe s'illumine (liseré)
                    const int ib = ( y * L + x ) * 2;
                    const qreal versLampe = distance < 1.0 ? 0.0 : ( bord[ib] * dx + bord[ib + 1] * dy ) / distance;
                    force = qMin( force, 0.5 ) * ( 0.65 + 1.6 * qMax( 0.0, versLampe ) );
                    // le Père Noël tient sa lanterne tout contre lui : on adoucit
                    // cette lumière sur lui, sinon il paraît trop clair
                    if ( lum.proprietaire == -1 && distance < 18.0 )
                        force *= 0.30 + 0.70 * distance / 18.0;
                    cumul[i]     += float( ( rouge + 255 ) * 0.5 * force );
                    cumul[i + 1] += float( ( vert + 255 ) * 0.5 * force );
                    cumul[i + 2] += float( ( bleu + 255 ) * 0.5 * force );
                    continue;
                }
                cumul[i]     += float( rouge * force );
                cumul[i + 1] += float( vert * force );
                cumul[i + 2] += float( bleu * force );
            }
        }
    }

    // 3. passage en image, avec des paliers nets (aspect "pixel art")
    QImage carte( L, H, format );
    for ( int y = 0; y < H; ++y )
    {
        QRgb * ligne = reinterpret_cast<QRgb *>( carte.scanLine( y ) );
        for ( int x = 0; x < L; ++x )
        {
            const int i = ( y * L + x ) * 3;
            int canaux[3];
            for ( int k = 0; k < 3; ++k )
                canaux[k] = qMin( 255, ( int( cumul[i + k] ) / PALIER ) * PALIER + PALIER / 2 );
            ligne[x] = qRgb( canaux[0], canaux[1], canaux[2] );
        }
    }
    return carte;
}

/** -----------------------------------------------------------
    * \Brief Onde de choc : un anneau qui grandit et déforme l'image (après un contact).
*/
void Rendu::ondeDeChoc( QImage & image ) const
{
    if ( m_onde <= 0 )
        return;
    const QImage source = image.copy();
    const qreal rayon = m_onde * 4.5;
    const qreal epaisseur = 7.0;
    const qreal force = 5.0 * ( 1.0 - m_onde / 26.0 );

    for ( int y = 0; y < H; ++y )
    {
        QRgb * ligne = reinterpret_cast<QRgb *>( image.scanLine( y ) );
        for ( int x = 0; x < L; ++x )
        {
            const qreal dx = x - m_ondeCentre.x(), dy = y - m_ondeCentre.y();
            const qreal distance = std::sqrt( dx * dx + dy * dy );
            const qreal ecart = std::abs( distance - rayon );
            if ( ecart > epaisseur || distance < 1.0 )
                continue;
            const qreal decalage = force * ( 1.0 - ecart / epaisseur );
            const int sx = qBound( 0, int( x - dx / distance * decalage ), L - 1 );
            const int sy = qBound( 0, int( y - dy / distance * decalage ), H - 1 );
            ligne[x] = source.pixel( sx, sy );
        }
    }
}

/** -----------------------------------------------------------
    * \Brief Aberration chromatique : vers les bords, le rouge et le bleu se
    *        décalent légèrement, comme sur un vieil écran cathodique.
*/
void Rendu::aberration( QImage & image )
{
    const int w = image.width(), h = image.height();
    QVector<QRgb> copie( w );
    for ( int y = 0; y < h; ++y )
    {
        QRgb * ligne = reinterpret_cast<QRgb *>( image.scanLine( y ) );
        std::copy( ligne, ligne + w, copie.begin() );
        for ( int x = 0; x < w; ++x )
        {
            const int k = ( x - w / 2 ) * 3 / ( w / 2 );
            if ( k == 0 )
                continue;
            const int xr = qBound( 0, x - k, w - 1 ), xb = qBound( 0, x + k, w - 1 );
            ligne[x] = qRgb( qRed( copie[xr] ), qGreen( copie[x] ), qBlue( copie[xb] ) );
        }
    }
}

/** -----------------------------------------------------------
    * \Brief Bandeau de message (pause, victoire, défaite) en police pixel.
*/
void Rendu::dessinerMessage( QPainter & p, QPainter & l, EtatPartie etat, const Niveau & niveau )
{
    QString titre, sousTitre;
    QColor couleur;
    switch ( etat )
    {
        case EN_COURS : return;
        case EN_PAUSE :
            titre = "PAUSE"; sousTitre = "ESPACE : REPRENDRE"; couleur = QColor( 140, 200, 255 ); break;
        case GAGNEE :
            titre = "JOYEUX NOEL !";
            sousTitre = ( m_temps / 75 ) % 2 ? QString( "N : NIVEAU SUIVANT (INFINI)" )
                                             : QString( "VICTOIRE EN %1 PAS" ).arg( niveau.joueur().nbPas() );
            couleur = QColor( 255, 215, 80 ); break;
        case PERDUE :
            titre = "GAME OVER"; sousTitre = "R : REJOUER"; couleur = QColor( 255, 70, 70 ); break;
    }

    p.fillRect( 0, 54, L, 52, QColor( 6, 8, 22, 215 ) );
    p.fillRect( 0, 54, L, 1, couleur );
    p.fillRect( 0, 105, L, 1, couleur );
    l.fillRect( 0, 54, L, 1, attenuer( couleur, 0.7 ) );
    l.fillRect( 0, 105, L, 1, attenuer( couleur, 0.7 ) );

    QFont police( "Press Start 2P" );
    police.setStyleStrategy( QFont::NoAntialias );
    police.setPixelSize( 16 );
    for ( QPainter * peintre : { &p, &l } )
    {
        peintre->setRenderHint( QPainter::TextAntialiasing, false );
        peintre->setFont( police );
        peintre->setPen( couleur );
        peintre->drawText( QRect( 0, 62, L, 20 ), Qt::AlignCenter, titre );
    }

    if ( ( m_temps / 18 ) % 3 != 2 )    // le sous-titre clignote
    {
        police.setPixelSize( 8 );
        p.setFont( police );
        p.setPen( QColor( 235, 240, 255 ) );
        p.drawText( QRect( 0, 88, L, 12 ), Qt::AlignCenter, sousTitre );
        l.setFont( police );
        l.setPen( QColor( 90, 100, 130 ) );
        l.drawText( QRect( 0, 88, L, 12 ), Qt::AlignCenter, sousTitre );
    }
}

/** -----------------------------------------------------------
    * \Brief Produit l'image complète du jeu (appelée environ 30 fois par seconde).
    * \param niveau Le niveau à afficher (lecture seule).
    * \param etat L'état de la partie.
    * \return L'image prête à être affichée (720 x 480).
*/
QImage Rendu::rendre( const Niveau & niveau, EtatPartie etat, int numeroNiveau )
{
    if ( ++m_appels % 2 == 0 )      // rendre() est appelée 60 fois par seconde
        m_temps++;
    m_numeroNiveau = numeroNiveau;

    // un sprite par cadeau, à sa couleur
    if ( m_spritesCadeaux.size() != niveau.cadeaux().size() )
    {
        m_spritesCadeaux.clear();
        for ( const Cadeau & c : niveau.cadeaux() )
            m_spritesCadeaux.append( construireSprite( Sprites::CADEAU, c.couleur() ) );
    }
    if ( ! m_fondValide || m_fondAvecSapins != niveau.sapinsActifs() || m_versionFond != niveau.version() )
        construireFond( niveau );

    detecterEvenements( niveau, etat );
    if ( etat != EN_PAUSE )         // en pause, tout est figé
    {
        animer( niveau, etat );
        if ( m_doublePas )
            animer( niveau, etat );
    }

    const QImage::Format format = QImage::Format_ARGB32_Premultiplied;
    QFont police( "Press Start 2P" );
    police.setStyleStrategy( QFont::NoAntialias );
    police.setPixelSize( 8 );

    // 1. scène pixel art (couleurs) + calque des pixels lumineux + masque des objets
    QImage base( L, H, format ), lum( L, H, format ), masque( L, H, format );
    base.fill( Qt::black );
    lum.fill( Qt::transparent );
    masque.fill( Qt::transparent );
    QVector<Lumiere> lumieres;
    m_occulteurs.clear();
    {
        QPainter p( &base ), l( &lum ), m( &masque );
        dessinerScene( p, l, m, lumieres, niveau, etat );
    }
    const QImage couleurs = ( m_vue == 1 ) ? base.copy() : QImage();

    // 2. éclairage de nuit avec ombres portées
    const QImage carte = eclairage( lumieres, masque );
    {
        QPainter p( &base ), l( &lum );
        p.setCompositionMode( QPainter::CompositionMode_Multiply );
        p.drawImage( 0, 0, carte );
        p.setCompositionMode( QPainter::CompositionMode_Plus );
        p.drawImage( 0, 0, lum );       // les pixels lumineux ne sont pas assombris

        // brume : des nappes de brouillard dérivent et accrochent la lumière des lanternes
        QImage brume( L, H, format );
        const qreal derive = m_image * 0.22;
        for ( int y = 0; y < H; ++y )
        {
            QRgb * ligneBrume = reinterpret_cast<QRgb *>( brume.scanLine( y ) );
            const QRgb * ligneMasque = reinterpret_cast<const QRgb *>( masque.constScanLine( y ) );
            const QRgb * ligneCarte = reinterpret_cast<const QRgb *>( carte.constScanLine( y ) );
            for ( int x = 0; x < L; ++x )
            {
                qreal densite = bruit( x * 0.5 + derive, y * 0.5 + derive * 0.3 )
                              * bruit( x * 0.85 - derive * 0.7 + 17, y * 0.85 + 31 );
                densite = qMin( 0.42, densite * densite * 2.0 );
                if ( qAlpha( ligneMasque[x] ) > 0 )
                    densite *= 0.25;        // la brume passe surtout derrière les personnages
                const QRgb e = ligneCarte[x];
                ligneBrume[x] = qRgb( int( qRed( e ) * densite ), int( qGreen( e ) * densite ), int( qBlue( e ) * densite ) );
            }
        }
        p.drawImage( 0, 0, brume );
        p.setCompositionMode( QPainter::CompositionMode_SourceOver );

        // 3. neige : chaque flocon prend la couleur de la lumière qu'il traverse
        for ( const Flocon & f : m_flocons )
        {
            const int x = qBound( 0, int( f.position.x() ), L - 1 ), y = qBound( 0, int( f.position.y() ), H - 1 );
            if ( f.taille == 3 )        // gros flocon flou, tout près de l'écran
            {
                p.fillRect( x, y - 1, 1, 3, QColor( 225, 235, 255, 70 ) );
                p.fillRect( x - 1, y, 3, 1, QColor( 225, 235, 255, 70 ) );
                continue;
            }
            const QRgb e = carte.pixel( x, y );
            const QColor c( qMin( 255, 70 + qRed( e ) ), qMin( 255, 80 + qGreen( e ) ), qMin( 255, 95 + qBlue( e ) ),
                            f.taille > 1 ? 235 : 185 );
            p.fillRect( x, y, f.taille, f.taille, c );
            l.fillRect( x, y, f.taille, f.taille, attenuer( c, 0.38 ) );
        }
        for ( const Particule & part : m_particules )
        {
            QColor c = part.couleur;
            c.setAlpha( qMin( 255, part.vie * 9 ) );
            const int taille = part.vie > 30 ? 2 : 1;
            p.fillRect( int( part.position.x() ), int( part.position.y() ), taille, taille, c );
            l.fillRect( int( part.position.x() ), int( part.position.y() ), taille, taille, c );
        }

        // petits textes qui s'envolent
        for ( QPainter * peintre : { &p, &l } )
        {
            peintre->setRenderHint( QPainter::TextAntialiasing, false );
            peintre->setFont( police );
        }
        for ( const Texte & t : m_textes )
        {
            QColor c = t.couleur;
            c.setAlpha( qMin( 255, t.vie * 16 ) );
            const int tx = qBound( 62, int( t.position.x() ), L - 62 );
            const QRect zone( tx - 120, int( t.position.y() ) - 6, 240, 12 );
            p.setPen( QColor( 10, 10, 30, c.alpha() ) );
            p.drawText( zone.translated( 1, 1 ), Qt::AlignCenter, t.texte );
            p.setPen( c );
            p.drawText( zone, Qt::AlignCenter, t.texte );
            l.setPen( attenuer( c, 0.6 ) );
            l.drawText( zone, Qt::AlignCenter, t.texte );
        }
        if ( m_numeroNiveau > 1 )
        {
            p.setPen( QColor( 255, 215, 80, 200 ) );
            p.drawText( QRect( 0, 3, L - 4, 10 ), Qt::AlignRight | Qt::AlignVCenter,
                        QString( "NIVEAU %1" ).arg( m_numeroNiveau ) );
        }
        dessinerMessage( p, l, etat, niveau );
    }

    // 4. onde de choc après un contact
    ondeDeChoc( base );

    // 6. bloom : trois halos de tailles différentes
    QImage halo1 = lum;
    flouter( halo1, 2 );
    QImage halo2 = lum.scaled( L / 2, H / 2, Qt::IgnoreAspectRatio, Qt::SmoothTransformation );
    flouter( halo2, 3 );
    QImage halo3 = lum.scaled( L / 4, H / 4, Qt::IgnoreAspectRatio, Qt::SmoothTransformation );
    flouter( halo3, 3 );

    // 5. agrandissement pixel net (+ tremblement après un contact)
    const int LE = largeur(), HE = hauteur();
    QImage ecran( LE, HE, QImage::Format_RGB32 );
    ecran.fill( QColor( 4, 6, 14 ) );
    QPainter e( &ecran );

    // touche V : affichage d'une étape seule (pour expliquer le rendu)
    if ( m_vue != 0 )
    {
        static const char * const noms[4] = { "", "ETAPE 1 : COULEURS", "ETAPE 2 : LUMIERE ET OMBRES",
                                              "ETAPE 3 : PIXELS LUMINEUX (BLOOM)" };
        if ( m_vue == 3 )
        {
            e.fillRect( ecran.rect(), Qt::black );
            e.drawImage( ecran.rect(), lum );
        }
        else
            e.drawImage( ecran.rect(), m_vue == 1 ? couleurs : carte );
        police.setPixelSize( 16 );
        e.setFont( police );
        e.setPen( Qt::black );
        e.drawText( 14, 30, noms[m_vue] );
        e.setPen( QColor( 255, 215, 80 ) );
        e.drawText( 12, 28, noms[m_vue] );
        e.end();
        return ecran;
    }

    int dx = 0, dy = 0;
    if ( m_tremblement > 0 )
    {
        dx = int( hasard( -2, 2.99 ) ) * ECHELLE;
        dy = int( hasard( -2, 2.99 ) ) * ECHELLE;
    }
    const QRect zone( dx, dy, LE, HE );
    e.drawImage( zone, base );

    e.setRenderHint( QPainter::SmoothPixmapTransform, true );
    e.setCompositionMode( QPainter::CompositionMode_Plus );
    e.setOpacity( 0.85 ); e.drawImage( zone, halo1 );
    e.setOpacity( 0.75 ); e.drawImage( zone, halo2 );
    e.setOpacity( 0.65 ); e.drawImage( zone, halo3 );
    e.setOpacity( 1.0 );
    e.setCompositionMode( QPainter::CompositionMode_SourceOver );
    e.setRenderHint( QPainter::SmoothPixmapTransform, false );

    // 7. finitions
    if ( m_flash > 0 )
        e.fillRect( ecran.rect(), QColor( 255, 20, 30, m_flash * 9 ) );
    if ( etat == PERDUE )
        e.fillRect( ecran.rect(), QColor( 50, 0, 10, 90 ) );
    if ( m_apparition > 0 )         // fondu d'ouverture
        e.fillRect( ecran.rect(), QColor( 0, 0, 8, m_apparition * 20 ) );
    e.end();

    aberration( ecran );

    e.begin( &ecran );
    e.drawImage( 0, 0, m_voile );       // lignes de balayage et coins sombres
    e.end();

    return ecran;
}

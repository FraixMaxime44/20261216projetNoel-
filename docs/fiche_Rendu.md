# Fiche de révision : la classe `Rendu`

Fichiers : `TPNoël/rendu.h` et `TPNoël/rendu.cpp`. À lire avant l'oral : c'est la Partie 3 du diaporama (diapos 7 à 11).

## En une phrase

`Rendu` fabrique l'image du jeu, 60 fois par seconde, à partir du `Niveau`.
Elle **lit** le niveau mais ne le **modifie jamais** : c'est la « vue ». Les règles sont ailleurs (`Niveau`).

## Le vocabulaire (4 mots)

| Mot | Ce que ça veut dire |
|---|---|
| Sprite | Un petit dessin de 16 × 16 pixels (Père Noël, lutin, sapin…). Ils sont écrits en texte dans `sprites.h` : une lettre = une couleur. |
| Carte de lumière | Une image qui dit, pour chaque pixel, combien il est éclairé. Sombre = nuit, clair = près d'une lanterne. |
| Ombre portée | La silhouette d'un objet, couchée sur le sol du côté opposé à la lumière. |
| Bloom (halo) | Les pixels lumineux sont recopiés en flou par-dessus l'image : ça fait un halo autour des lumières. |

## La formule à retenir

**image finale = dessin × lumière + halo**

Dans le jeu, la touche **V** montre chaque étape : le dessin seul, la lumière seule, les pixels lumineux seuls.

## La déclaration (`rendu.h`)

```cpp
class Rendu
{
public:
    Rendu();                                             // prépare les dessins
    QImage rendre( const Niveau & niveau,                // fabrique une image
                   EtatPartie etat, int numeroNiveau = 1 );
    QImage rendreTableau( const Niveau & niveau, int numeroNiveau ) const;  // le bandeau du haut
    void vueSuivante();                                  // touche V
private:
    Sprite m_pereNoel, m_lutin, m_sapin, m_traineau;     // les dessins
    QImage m_fond;                                       // la neige
    QPointF m_affJoueur;                                 // position affichée
    QVector<Particule> m_particules;                     // les étincelles
    int m_image;                                         // compteur d'images
};
```

## Les attributs, en 4 familles

1. **Les dessins** : `m_pereNoel`, `m_lutin`, `m_sapin`, `m_traineau`, `m_spritesCadeaux`.
2. **Le décor** : `m_fond`, la neige, calculée une seule fois (pas à chaque image).
3. **Les positions affichées** : `m_affJoueur`, `m_affLutins`… Dans le `Niveau` le Père Noël saute
   d'une case à l'autre. À l'écran, la position affichée **glisse** vers la vraie case : c'est plus joli.
4. **Les effets** : `m_particules` (étincelles), `m_flocons` (neige qui tombe), `m_image` (compte les images,
   sert aux animations).

## Le constructeur `Rendu::Rendu()` (diapo 9), ligne par ligne

```cpp
Rendu::Rendu()
    : m_fondValide( false ),
      m_image( 0 ),
      m_alea( 2024 )      // ...
{
    m_pereNoel = construireSprite( Sprites::PERE_NOEL );
    ...
    for ( int i = 0; i < NB_FLOCONS; ++i ) { ... m_flocons.append( f ); }
}
```

- **`Rendu::Rendu()`** : le constructeur. Même nom que la classe, pas de type de retour.
  Il est appelé **une seule fois**, tout seul, quand `MainWindow` est créée (elle a un attribut `Rendu m_rendu`).
- **Ce qui suit les deux-points** (`: m_fondValide( false ), m_image( 0 ), ...`) : la **liste d'initialisation**.
  Elle donne une valeur de départ aux attributs, avant d'entrer dans les `{ }`.
  - `m_fondValide( false )` : « la neige du fond n'est pas encore calculée » → elle le sera au premier appel de `rendre()`.
  - `m_image( 0 )` : le compteur d'images part de 0.
  - `m_alea( 2024 )` : le générateur de nombres au hasard. 2024 est sa « graine » : la neige démarre toujours pareil.
- **`m_pereNoel = construireSprite( Sprites::PERE_NOEL );`** : dans `sprites.h`, le Père Noël est écrit avec
  16 lignes de 16 lettres. Une lettre = un pixel (`R` rouge, `W` blanc, `S` peau, `.` transparent).
  `construireSprite` lit les lettres une par une et colorie une image de 16 × 16 pixels. Pareil pour le lutin,
  le sapin, le traîneau.
- **La boucle `for`** : elle tourne 90 fois (`NB_FLOCONS = 90`). À chaque tour, elle crée un `Flocon f`, lui donne
  une position au hasard dans l'image (240 × 160 pixels), puis le range dans le tableau `m_flocons` avec `append`.
- **Les `// ...`** cachent d'autres préparations du même genre : le yéti, 9 gros flocons, la brume, les lignes
  « vieil écran ».
- **Pourquoi dans le constructeur ?** Ces dessins ne changent jamais. On les fabrique une fois au lancement,
  au lieu de 60 fois par seconde.

## La méthode la plus intéressante : `rendre()` (diapo 10), ligne par ligne

```cpp
QImage Rendu::rendre( const Niveau & niveau, EtatPartie etat, ... )
{
    detecterEvenements( niveau, etat );                     // 1
    if ( etat != EN_PAUSE )
        animer( niveau, etat );                             // 2
    QPainter p( &base ), l( &lum ), m( &masque );           // 3
    dessinerScene( p, l, m, lumieres, niveau, etat );
    const QImage carte = eclairage( lumieres, masque );     // 4
    p.setCompositionMode( QPainter::CompositionMode_Multiply );
    p.drawImage( 0, 0, carte );
    e.drawImage( zone, base );                              // 5
    e.drawImage( zone, halo1 );
    return ecran;                                           // 6
}
```

- **La signature** : `rendre` renvoie une `QImage` (l'image à afficher). Elle reçoit le niveau en
  `const Niveau &` : une référence (pas de copie) et `const` (lecture seule). `etat` dit si la partie est en cours,
  en pause, gagnée ou perdue.
1. **`detecterEvenements`** : compare le niveau avec celui de l'image d'avant (Rendu garde les anciennes valeurs :
   vies, hotte, déposés...). Une vie en moins → flash rouge, secousse, texte « -1 VIE ». Un cadeau ramassé →
   étincelles et « +1 ».
2. **`if ( etat != EN_PAUSE ) animer(...)`** : fait avancer les animations d'un cran (la neige tombe, le Père Noël
   affiché glisse vers sa vraie case, les étincelles bougent). En pause on ne l'appelle pas : tout reste figé,
   mais l'image est quand même affichée (avec le mot PAUSE).
3. **`QPainter p( &base ), l( &lum ), m( &masque );`** : un `QPainter` est l'objet de Qt qui dessine sur une image
   (rectangles, images, texte). On a trois images vides de 240 × 160 et un « pinceau » pour chacune :
   `base` = les couleurs, `lum` = ce qui brille, `masque` = où sont les personnages.
   **`dessinerScene(...)`** dessine tout le terrain sur les trois images en même temps, et remplit la liste
   `lumieres` (lanterne du Père Noël, cadeaux, lutins...).
4. **`eclairage(...)`** calcule la **carte de lumière** : pour chaque pixel, combien il est éclairé
   (bleu foncé loin de tout = clair de lune, jaune près d'une lanterne, noir dans les ombres).
   **`CompositionMode_Multiply`** : au lieu de recouvrir le dessin, on **multiplie** chaque pixel du dessin par
   celui de la carte. Blanc × bleu foncé = bleu foncé ; blanc × jaune = jaune ; n'importe quoi × noir = noir.
   C'est ce qui fait la nuit.
5. **`e.drawImage( zone, base );`** : `e` dessine sur `ecran`, la grande image de 720 × 480. Dessiner l'image
   240 × 160 dans un rectangle 3 fois plus grand l'étire ; sans lissage, chaque pixel devient un carré 3 × 3 :
   ce sont les « gros pixels ». **`halo1`** est une copie floutée de `lum` (ce qui brille), ajoutée par-dessus :
   c'est le halo (bloom). Dans le vrai code il y a trois halos de tailles différentes.
6. **`return ecran;`** : l'image terminée est renvoyée à `MainWindow::animer()`, qui la met dans le `QLabel`.

## `dessinerScene()` en détail (`rendu.cpp`, ligne 912)

```cpp
void Rendu::dessinerScene( QPainter & p, QPainter & l, QPainter & m,
                           QVector<Lumiere> & lumieres, const Niveau & niveau, EtatPartie etat )
```

- Elle reçoit les **3 pinceaux** (`p` couleurs, `l` ce qui brille, `m` silhouettes), la **liste des lumières**
  à remplir (passée par référence `&` pour pouvoir la modifier) et le **niveau en lecture seule**.
- Elle dessine **du fond vers l'avant**, comme un peintre : d'abord le décor, puis les personnages par-dessus.
  Le Père Noël est dessiné en dernier, donc il est toujours visible.
- Elle **ne calcule pas** la lumière : elle note seulement où sont les lampes. C'est `eclairage()` qui calcule ensuite.

Dans l'ordre :

1. **La neige** : `p.drawImage( 0, 0, m_fond );` colle l'image de neige préparée une seule fois.
2. **Les traces de pas** : deux petits creux par case quittée. Plus une trace est vieille, plus elle est
   transparente : elle disparaît en 3 secondes environ.
3. **La neige qui scintille** : quelques pixels blancs s'allument un instant. Ils sont aussi dessinés avec `l`,
   donc ils brillent.
4. **Les sapins et le traîneau** : une double boucle parcourt la grille (10 lignes × 15 colonnes) et demande
   `niveau.typeCase( c )`.
   - `SAPIN` : le sapin, 8 ampoules de guirlande qui clignotent, et 2 lumières.
   - `TRAINEAU` : le traîneau, les cadeaux déjà déposés empilés dessus, un anneau doré qui s'agrandit
     quand la hotte n'est pas vide (« reviens déposer ! »), et une lumière orange.
5. **Les cadeaux** : seulement ceux encore disponibles (`estDisponible()`). Ils flottent d'un pixel et
   pulsent ; chacun ajoute une lumière de sa couleur.
6. **Les lutins** : retournés (`miroir`) quand ils vont vers la gauche, ils sautillent. Chacun ajoute une
   lumière rouge et un **faisceau** (un cône rouge devant lui). Le faisceau est un décor : seul le contact
   sur la même case fait perdre une vie.
7. **Les yétis** : tournés vers le Père Noël, avec une lumière bleue.
8. **Le Père Noël** : il sautille quand il marche. Sur son dos, un petit paquet par cadeau dans la hotte
   (jusqu'à 3). Dans sa main, la **lanterne** : la plus grande lumière du jeu.

Pour chaque personnage, c'est toujours le même schéma en 2 lignes :

```cpp
const int id = dessinerSprite( p, l, m, m_lutin, m_affLutins[i], saut, miroir );  // le dessiner sur les 3 images
lumieres.append( { centre, T * 1.5, QColor( 215, 70, 70 ), id } );                // ajouter sa lumière
```

- `m_affLutins[i]` : la position **affichée** (qui glisse), pas la vraie case du `Niveau`.
- Une `Lumiere`, c'est : un centre, un rayon, une couleur, et son propriétaire (`id`), pour qu'un objet
  ne fasse pas d'ombre avec sa propre lampe.
- `T` vaut 16 (taille d'une case en pixels) : `colonne * T` transforme une case en pixels.
- Les animations (pulsation, clignotement, sautillement) utilisent `m_image`, le compteur d'images :
  `std::sin( m_image * 0.08 )` monte et descend doucement entre -1 et 1, ce qui fait « respirer » les lumières.

## Qui appelle `Rendu` ? (un appel depuis un autre objet)

La fenêtre. `MainWindow` possède un objet `Rendu m_rendu` et un `QTimer` réglé sur 16 ms :

```cpp
void MainWindow::animer()          // appelée par le timer, 60 fois par seconde
{
    m_ui->labelJeu->setPixmap( QPixmap::fromImage(
        m_rendu.rendre( m_moteur.niveau(), m_moteur.etat(), m_moteur.numeroNiveau() ) ) );
}
```

Chaîne : `QTimer` → `MainWindow::animer()` → `Rendu::rendre()` → l'image est posée dans le `QLabel`.

## Questions probables

- **Pourquoi une classe à part ?** Les règles (`Niveau`) ne dépendent pas de l'affichage : on a pu les
  tester sans fenêtre (19 tests). On pourrait changer tout le dessin sans toucher aux règles.
- **`Rendu` peut-il changer le jeu ?** Non : il reçoit un `const Niveau &`, il ne peut que lire.
- **Pourquoi `const Niveau &` et pas `Niveau` ?** La référence évite de recopier le niveau 60 fois par
  seconde, et `const` interdit de le modifier.
- **Pourquoi 240 × 160 puis ×3 ?** Pour l'aspect pixel art, et parce que calculer la lumière sur une
  petite image demande 9 fois moins de pixels.
- **Pourquoi en pause rien ne bouge ?** `rendre()` n'appelle pas `animer()` quand l'état est `EN_PAUSE`.
- **Comment savez-vous que ça tient 60 images/s ?** Mesuré : environ 11 ms par image sur notre PC
  (il faut moins de 16 ms). Si le PC est trop lent, la fenêtre passe toute seule à 30 images/s.
- **C'est quoi la liste d'initialisation ?** Ce qui suit les deux-points du constructeur : on donne une valeur
  aux attributs avant d'entrer dans les `{ }`.
- **Pourquoi `construireSprite` est `static` ?** Elle n'utilise aucun attribut de l'objet : elle transforme
  seulement du texte en image.
- **C'est quoi un `QPainter` ?** L'objet de Qt qui dessine sur une image (ou sur un widget).
- **C'est quoi `p`, `l` et `m` ?** Trois `QPainter`, un par image : `p` (peintre) dessine les couleurs sur
  `base`, `l` (lumière) seulement ce qui brille sur `lum` (pour le halo), `m` (masque) la silhouette des
  personnages sur `masque` (pour savoir où mettre les ombres). Chaque sprite est dessiné au même endroit
  sur les trois images (voir `dessinerSprite`).
- **Que fait `Multiply` ?** Il multiplie le dessin par la lumière : là où la lumière est sombre, le dessin
  devient sombre.

## Ce qu'il faut dire honnêtement

Cette classe a été écrite avec l'aide d'une IA (voir `aide_IA.md`). Nous savons expliquer son rôle,
ses attributs, son constructeur et les 4 étapes de `rendre()`. Le détail des calculs de lumière
(relief de la neige, ombres) dépasse le programme de 1re année.

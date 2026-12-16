# Fiche de révision : la classe `Rendu`

Fichiers : `TPNoël/rendu.h` et `TPNoël/rendu.cpp`. À lire avant l'oral : c'est la Partie 3 du diaporama (diapos 7 à 10).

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

## Le constructeur `Rendu::Rendu()`

Il prépare tout **une seule fois** : il transforme le texte de `sprites.h` en images
(`construireSprite`) et il place les flocons au hasard. Ensuite il n'y a plus rien à préparer.

## La méthode la plus intéressante : `rendre()`

Appelée 60 fois par seconde. Elle fait toujours les 4 mêmes étapes :

1. **Le dessin** (`dessinerScene`) : la neige, les sapins, le traîneau, les cadeaux, les lutins, le Père Noël.
   En même temps, elle note la liste des lumières (lanternes, cadeaux qui brillent).
2. **La lumière** (`eclairage`) : pour chaque pixel, on additionne la lumière de la lune et de chaque
   lanterne. Derrière un objet, on met de l'ombre.
3. **Le mélange** : dessin × lumière. Là où la lumière est sombre, le dessin devient sombre : c'est la nuit.
4. **L'agrandissement et le halo** : l'image (240 × 160) est agrandie 3 fois (720 × 480), sans flou pour
   garder les gros pixels, puis on ajoute le halo.

Avant ces étapes, `detecterEvenements` compare le niveau avec l'image d'avant : si un cadeau vient
d'être ramassé ou une vie perdue, elle lance une animation (étincelles, texte « +1 », secousse).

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

## Ce qu'il faut dire honnêtement

Cette classe a été écrite avec l'aide d'une IA (voir `aide_IA.md`). Nous savons expliquer son rôle,
ses attributs, son constructeur et les 4 étapes de `rendre()`. Le détail des calculs de lumière
(relief de la neige, ombres) dépasse le programme de 1re année.

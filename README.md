# 20261216projetNoel-

**TP 5 – La hotte du Père Noël** (BTS CIEL 1, Qt 5 / C++) — Djanis Arnaud & Maxime Fraix.

![Le jeu](docs/captures/jeu.png)

## Lancer

Ouvrir `TPNoël/TPNoel.pro` dans Qt Creator (Qt 5.9, MinGW), compiler, exécuter.
Modules Qt utilisés : `core gui widgets multimedia`.

| Touche | Action |
|---|---|
| Flèches | Déplacer le Père Noël d'une case |
| Espace | Pause / reprendre |
| R | Recommencer |
| N | Niveau suivant (mode infini, après une victoire) |
| V | Voir les étapes du rendu (couleurs, lumière et ombres, bloom) |
| M | Couper / remettre le son |

## Règles (sujet)

Grille 15 × 10, 9 cadeaux qui bougent au hasard chaque seconde, hotte de 3, dépôt automatique au
traîneau, 2 lutins en patrouille (0,5 s par case), 3 vies, victoire à 9 cadeaux déposés, défaite à 0 vie,
pause et recommencer.

## Pour aller plus loin (nos ajouts)

- Sapins obstacles (case à cocher : sans les sapins, c'est exactement le jeu du sujet).
- Vitesse des lutins réglable (Facile 0,8 s, Normal 0,5 s, Difficile 0,3 s).
- Mode infini (touche N après une victoire) : chaque nouveau niveau est tiré au hasard
  (sapins, cadeaux, parcours des lutins), les lutins sont 12 % plus rapides et plus nombreux,
  et un nouvel ennemi apparaît : le **yéti**, qui poursuit le Père Noël (les sapins le bloquent,
  il ne peut pas entrer dans le traîneau).
- Case **YETI** (cochée au lancement) : un yéti est présent dès le niveau 1. En décochant YETI et
  SAPINS, le niveau 1 est exactement le jeu du sujet.
- Flèche maintenue : un pas toutes les 110 ms au maximum.
- Rendu maison à 60 images/s : pixel art 16 × 16, nuit éclairée pixel par pixel (neige en relief),
  ombres portées, lanterne du Père Noël, faisceaux rouges des lutins (décor seulement), aurore
  boréale, brume, bloom, neige, particules, onde de choc, effet vieil écran, titre et tableau de
  bord animés en pixel art.
- Musique et bruitages calculés par le programme (aucun fichier audio ; airs du domaine public).

## Contenu

- `TPNoël/` : le projet Qt (`tests/` : tests QtTest des règles).
- `docs/` : diaporama, fiche de révision de la classe `Rendu` (`fiche_Rendu.md`), diagramme de classes (`.puml` + image : version complète,
  et version résumée `diagramme_classes_resume` utilisée dans le diaporama), captures, croquis initial,
  résultats des essais (`tests.md`), notes sur l'aide de l'IA (`aide_IA.md`).
- Police « Press Start 2P » (licence OFL, voir `TPNoël/fonts/OFL.txt`).

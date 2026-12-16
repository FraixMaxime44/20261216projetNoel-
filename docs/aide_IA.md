# Notes sur l'aide de l'IA

Nous avons utilisé **Claude (Anthropic), via Claude Code**, de façon importante : génération du code
à partir du sujet et de notre croquis de classes, moteur de rendu (pixel art, lumière, ombres, bloom),
classe `Son` (musique et bruitages synthétisés), tests QtTest, diagramme de classes et diaporama.

## Vérifications et corrections faites

1. **Relecture du sujet règle par règle** et écriture de 19 tests automatiques : tous passent.
2. **Premier rendu raté** : image granuleuse et délavée (tramage partout, lumières trop fortes).
   Corrigé : tramage seulement sur les halos, clair de lune ajouté ensuite, lumières réduites.
3. **Police pixel floue** sous Windows (ClearType) : corrigé en forçant le moteur FreeType et en
   désactivant le lissage.
4. **Sapins** : nous avons demandé si les obstacles respectaient le sujet. Ils font partie du
   « Pour aller plus loin » ; une case à cocher permet de jouer sans, exactement comme le sujet.
5. **Lutins peu visibles** après l'ajout des ombres : corrigé (lumière directe sur les personnages).
6. **Mode infini** : vérifié que le niveau 1 reste exactement le jeu demandé (lutins à 0,5 s en
   « Normal ») ; la touche N n'a d'effet qu'après une victoire.

7. **Flèche maintenue** : en jouant, le Père Noël traversait tout le terrain d'un coup
   (répétition automatique du clavier). Corrigé : un pas toutes les 110 ms au maximum.
8. **Niveaux aléatoires** : un test génère 200 terrains et vérifie que chaque case libre reste
   accessible, qu'aucune patrouille ne passe sur un sapin ou sur le traîneau.

## Limites

Le rendu et le son sont plus complexes que le niveau attendu en 1re année. Pour l'oral nous
présentons la classe `Rendu` : son rôle, ses attributs, son constructeur et les 4 étapes de
`rendre()` (voir `fiche_Rendu.md`). Le détail des calculs de lumière et le son, écrits avec l'IA,
dépassent ce que nous saurions réécrire seuls.

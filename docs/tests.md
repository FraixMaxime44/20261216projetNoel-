# Résultats des essais

## Tests automatiques (QtTest)

Projet `TPNoël/tests/TPNoelTests.pro` : les règles sont testées directement sur le modèle
(`Niveau`, `MoteurDeJeu`), sans fenêtre. Dernier passage : **19 réussis, 0 échec**.

| Essai demandé par le sujet | Test | Résultat |
|---|---|---|
| Déplacement du Père Noël, bords du terrain | `deplacementsEtBords` | OK |
| Cadeaux : déplacement aléatoire, jamais hors terrain ni sur le traîneau | `cadeauxAleatoires` | OK |
| Lutins : patrouille et demi-tour | `lutinsPatrouille` | OK |
| Hotte limitée à 3 (le 4e cadeau n'est pas ramassé) | `hotteLimiteeATrois` | OK |
| Ramassage même si le Père Noël est immobile | `ramassageJoueurImmobile` | OK |
| Dépôt automatique au traîneau | `depotAuTraineau` | OK |
| Victoire après le 9e dépôt | `victoireApresDernierDepot` | OK |
| Contact avec un lutin : -1 vie, retour au traîneau, défaite à 0 vie | `contactLutinEtDefaite`, `contactParLeLutin` | OK |
| Pause / reprise, recommencer | `pauseEtReprise`, `recommencer` | OK |
| Ajouts personnels | `sapinsBloquants`, `sapinsDesactivables`, `difficulte` | OK |
| Mode infini : 200 terrains aléatoires tous jouables, niveau 1 inchangé | `niveauxAleatoires` | OK |
| Yéti : poursuite, traîneau interdit, contact = -1 vie | `yetiPoursuit` | OK |
| Option YETI : absent par défaut au niveau 1, présent si on l'active | `yetiNiveau1` | OK |

(Les 2 tests restants sont `initTestCase` et `cleanupTestCase`.)

## Essais à la main

- Lancement du jeu compilé (Qt 5.9, MinGW) : la fenêtre s'ouvre, le jeu démarre, captures dans `docs/captures/`.
- Pause (Espace et bouton) : tout se fige, le bouton devient « REPRENDRE ».
- Écrans de victoire et de défaite : affichés, plus rien ne bouge.
- Le jeu autonome (`Jeu/TPNoel.exe`, avec les DLL Qt) démarre et se ferme proprement sans Qt installé dans le PATH.
- À refaire par le binôme avant l'oral : une partie complète au clavier, le son, le mode infini (touche N après une victoire).

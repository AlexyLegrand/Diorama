# Audit de l'outillage de niveaux (phase 1)

Audit du dépôt avant la construction du solveur (brief : `Niveaux/Brief_Claude_Agents_Diorama.md`). Tout ce qui n'est pas
établi par le code est marqué **À CONFIRMER**.

## 1. Fichiers utiles

| Rôle | Fichier |
|---|---|
| Format et chargement des niveaux | `src/world/level.c`, `level.h` (`level_parse`, `level_load`, `char_to_cell`) |
| Types de blocs, propriétés (`walkable_on`...) | `src/world/blocktype.c`, `blocktype.h` (`BLOCK_INFO`) |
| Règles de déplacement sur la grille | `src/world/movement.c`, `movement.h` (`movement_plan`, `movement_apply`, `movement_can_stand`, `movement_facing_crank`) |
| Plateformes tournantes | `src/world/platform.c` (`platform_rotate`) ; animation : `src/entities/crank.c` |
| Marche libre (hors grille) | `src/world/movement.c` (`movement_walk`), `src/entities/player.c` |
| Victoire, lotus, vies | `src/game/game.c` (`update_world`, `player_on_reward`, `collect_under_player`, `game_lose_life`) |
| Liste des mondes | `levels/worlds.txt`, `src/game/world.c` |
| Solveur (nouveau) | `src/world/solver.c`, `solver.h` ; CLI `tools/level_solver/` |
| Tests | `tests/test_movement.c`, `tests/test_solver.c`, `tests/test_solve_cli.py`, `tests/levels/` |
| Agents du projet | `.claude/agents/` (`architecte`, `codeur`, `level-designer`, `puzzle-analyst`, `qa-playtester`) |

Commandes : `make` (jeu), `make test` (tests de mouvement, solveur, i18n, CLI), `make solver` (binaire du solveur).

## 2. Format de niveau

Fichier texte `levels/world_N/level_K.txt` (+ `.sky` pour le décor, ignoré par le solveur) et `map.txt` pour la carte du monde.

- Les **couches** sont séparées par une ligne vide, de **bas en haut** (`y = 0` est la première couche).
- Dans une couche, chaque ligne est une rangée `z` (de haut en bas dans le fichier), chaque caractère une colonne `x`.
- Toutes les lignes ont la même largeur, toutes les couches le même nombre de lignes. Maximum 12 (x) x 10 (y) x 12 (z).
- Directions : `DIR_NORTH` = z-1, `DIR_EAST` = x+1, `DIR_SOUTH` = z+1, `DIR_WEST` = x-1.

| Caractère | Cellule |
|---|---|
| `.` | vide |
| `#` | sol (`BLOCK_GROUND`) |
| `c` | caisse |
| `*` | graine dorée (`BLOCK_STAR`) |
| `k` | manivelle, roue vers le sud |
| `i` | glace |
| `p` | plateforme (tourne avec la manivelle) |
| `^ > v <` | escalier orienté N, E, S, O (le haut est dans la direction indiquée) |
| `n e s w` | échelle orientée N, E, S, O |
| `@` | départ de Sprout (cellule vide) |
| `o` | lotus de cristal (cellule vide, comptés dans `collectibles`, max 32) |
| `1`..`9` | entrées de niveau (carte du monde) |
| `+` `-` | portails monde suivant / précédent |
| `T P B I V` | props / végétation (arbre, pin, buisson solides ; lierre, vigne = sol décoré) |
| `F g f m` | décor sans collision (fougère, herbe, fleurs, champignons) |

Le chargeur ne vérifie ni que le départ est sur un sol, ni qu'il y a une graine : le solveur le signale en avertissement.

## 3. Où vit chaque règle

| Règle | Implémentation |
|---|---|
| Marcher d'une case, pousser une caisse, escaliers, échelles, glisser | `movement_plan` (ordre d'essai : pousser, échelle montée, escalier montée, plat/glisse, escalier descente, échelle descente) |
| Sprout peut se tenir sur une cellule | `can_stand` (via `movement_can_stand`) |
| Tourner une manivelle | `movement_facing_crank` (adjacente, même `y`, roue tournée vers Sprout), puis `crank_start` -> `platform_rotate` |
| Rotation de plateforme | `platform_rotate` : pivot au centre de la boîte englobante, quart de tour, refus si cible occupée, si Sprout est dessus ou sur une cellule cible |
| Victoire | `update_world` : Sprout immobile sur une cellule `BLOCK_STAR` (`player_on_reward`). Les lotus ne sont **pas** requis |
| Lotus | `collect_under_player` : cellule de Sprout à l'arrêt, ou cellule traversée pendant une glissade |
| Vies et redémarrage | `game_lose_life`, touche R : aucun niveau n'a d'état mortel aujourd'hui |

## 4. États persistants et temporaires

- **Persistants dans un niveau** : position de Sprout, position de chaque caisse, configuration de la plateforme.
- **Constants** : tous les autres blocs.
- **Visuels ou de session, hors état** : animations, caméra, vies, lotus déjà pris (n'influencent aucune action), progression sauvegardée.

## 5. Ce que la boucle de test faisait avant

`tests/test_movement.c` contenait un BFS (`solve`) qui répondait seulement « la graine et les lotus sont-ils atteignables ».
Il est extrait dans `src/world/solver.c` (décision du brief §6, option 2 : aucune règle dupliquée, le solveur appelle les
fonctions du jeu). Corrections au passage : table de hachage sans collisions possibles (comparaison exacte des états),
plateforme mémorisée par configuration réelle au lieu de `rotations % 4`, états gagnants terminaux, plus de plafond fixe qui
fait planter le test.

## 6. Ambiguïtés

Voir aussi `docs/level_rules_spec.md` section « À CONFIRMER ». Les principales :

1. **Marche libre contre grille.** Le jeu marche librement, mais le solveur raisonne en actions de grille. Seul
   `test_walk_graph_matches_grid` (tests/test_movement.c) vérifie que les deux atteignent les mêmes cellules. Le coût du solveur
   est un nombre d'actions, pas une distance ni un temps.
2. **Départ sans sol** : avertissement `START_NOT_STANDABLE`, pas une erreur. À CONFIRMER si le chargeur doit le refuser.
3. **Impasses** : le jeu a un redémarrage libre ; un état mort n'est pas forcément un défaut, le rapport les compte sans juger.
4. **Nouvelles mécaniques** (Bogue, plaques, blocs à bascule, pétales : `docs/specs/`) : pas encore modélisées. Le Bogue est
   ignoré par décision de la spec `enemy-burr.md`.
5. **Caisse posée sur une plateforme** pendant la rotation : `platform_rotate` ne déplace que les cellules `BLOCK_PLATFORM`,
   la caisse resterait en l'air. Comportement du jeu repris tel quel par le solveur. À CONFIRMER si voulu.

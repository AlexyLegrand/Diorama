# Spécification des règles de niveau (phase 2)

Chaque règle ci-dessous est celle du **code du jeu** ; le solveur (`src/world/solver.c`) appelle ces fonctions au lieu de les
recopier. Entre crochets : fichier : fonction. Les règles que le code ne permet pas d'établir sont en section « À CONFIRMER ».

## 1. État

| Champ | Contenu | Source |
|---|---|---|
| `x, y, z` | cellule de Sprout | `State` dans `solver.c` |
| `crates[]` | cellules des caisses, triées | `State.crates` ; une caisse est la cellule `BLOCK_CRATE` |
| `platform` | indice de la configuration des cellules `BLOCK_PLATFORM` (table internée : la rotation ne revient pas forcément au point de départ après 4 tours) | `Search.configs` |
| `lotus_mask` | lotus déjà pris, **seulement** pour la recherche `--collectibles` (n'influence aucune action) | `State.lotus_mask` |

Deux états sont identiques si tous ces champs le sont (comparaison d'octets, pas de hachage seul).
Orientation de Sprout, animations, vies, caméra : hors état (aucune action n'en dépend).

## 2. Actions

Une action = un appui de direction qui déclenche un déplacement de grille. **Coût 1 pour toutes** (BFS, donc coût optimal =
nombre d'actions minimal). Pour un état et une direction `d`, on tente dans l'ordre de [movement.c : `movement_plan`] ;
si aucun déplacement n'est possible et qu'une manivelle est en face, on tente la manivelle.

| Action (`kind`) | Préconditions | Effet | Source |
|---|---|---|---|
| `PUSH` | la cellule devant est une caisse ; la cellule derrière elle est vide (même `y`) ; le sol sous la caisse est praticable | Sprout prend la place de la caisse ; la caisse avance d'une case, **tombe** jusqu'au premier support si le sol manque, **glisse** tant que son sol est de la glace (elle s'arrête contre un obstacle ou tombe au bord) | `plan_push`, `slide_crate`, `movement_apply` |
| `LADDER_UP` | Sprout est dans une cellule échelle orientée comme `d` ; au-dessus de la colonne, la cellule de sortie est libre et la cellule devant elle est un appui | Sprout monte en haut de la colonne et sort à `+d` | `plan_ladder_up` |
| `STAIRS_UP` | la cellule devant est un escalier orienté `d` (même `y`) ; `(+2d, y+1)` est un appui | Sprout arrive en `(+2d, y+1)` | `plan_stairs_up` |
| `WALK` | la cellule devant est un appui (cellule libre, étoile ou échelle, avec un sol praticable dessous) | Sprout avance d'une case | `plan_flat`, `can_stand` |
| `SLIDE` | comme `WALK`, mais la cellule d'arrivée a de la glace dessous | Sprout continue dans la même direction tant que le sol est de la glace et que la case suivante est un appui ; s'arrête sur la graine | `plan_flat` |
| `STAIRS_DOWN` | la cellule devant est libre ; dessous, un escalier orienté à l'opposé de `d` ; `(+2d, y-1)` est un appui | Sprout arrive en `(+2d, y-1)` | `plan_stairs_down` |
| `LADDER_DOWN` | la cellule devant est libre ; dessous, une échelle orientée à l'opposé de `d` | Sprout descend jusqu'en bas de la colonne (doit être un appui) | `plan_ladder_down` |
| `CRANK` | aucun déplacement possible, manivelle devant à la même hauteur, roue tournée vers Sprout ; `platform_rotate` accepte | les cellules plateforme font un quart de tour autour du centre de leur boîte englobante | `movement_facing_crank`, `crank_start`, `platform_rotate` |

`platform_rotate` refuse si : aucune plateforme (ou plus de 64 cellules : elle ne tourne jamais, le solveur la laisse fixe) ; Sprout se tient sur la plateforme (cellule `y-1`
d'une cellule plateforme) ; une cellule cible n'est ni vide ni plateforme ; Sprout occupe une cellule cible.

Le solveur ne recode aucune de ces conditions : il appelle `movement_plan`, `movement_facing_crank` et `platform_rotate`
sur un niveau reconstruit depuis l'état, puis lit le résultat (`MovePath`). Il ajoute seulement la **classification**
de l'action (`WALK`, `STAIRS_UP`... d'après `MovePath.push/slide`, `points[].climbing` et la variation de `y`).

## 3. Victoire

Sprout s'arrête sur une cellule `BLOCK_STAR` [game.c : `update_world` / `player_on_reward`]. Le solveur teste le type de la
cellule d'arrivée de l'action. Un état gagnant est **terminal** (le niveau est fini : pas d'expansion au-delà).
Les lotus ne sont pas nécessaires pour gagner (aucun test dans `update_world`).

## 4. Lotus de cristal

Un lotus est pris quand [game.c : `collect_under_player`] Sprout est **à l'arrêt** sur sa cellule (même `y`), ou qu'il la
**traverse en glissant** (`path.slide`). Le solveur marque donc la cellule d'arrivée de chaque action et, pour `SLIDE`, toutes
les cellules traversées. Les cellules intermédiaires d'un escalier ou d'une échelle ne comptent pas (`player.x/y/z` ne change
qu'à la fin du trajet dans `player.c`). Une action `PUSH` ne glisse jamais pour Sprout.

Sorties : atteignabilité et coût minimal de chaque lotus ; lotus sur la solution optimale ; avec `--collectibles`, coût minimal
pour gagner **en ayant pris chaque lotus** (`win_cost`) et pour les prendre **tous** (`collect_all`).

## 5. Impasses

Un état est **mort** si, depuis lui, aucun état gagnant n'est atteignable (calcul exact : atteignabilité inverse sur le graphe
complet, seulement si la recherche est exhaustive et la graine atteignable). C'est une impasse **irréversible** : de tels
états ne peuvent pas revenir au départ (sinon ils pourraient gagner). On distingue :

- `dead_states` : états morts ; `dead_without_moves` : parmi eux, ceux sans aucune action ; `dead_entries` : transitions d'un état
  vivant vers un état mort (les « décisions fatales ») ; `example` : une séquence d'actions la plus courte qui mène à un état mort ;
- `one_way_states` : états vivants (la graine reste atteignable) mais d'où le départ n'est plus atteignable : irréversibles,
  **sans danger**. Ce sont des chemins à sens unique, pas des défauts ;
- tout autre détour (état vivant d'où l'on revient au départ) est réversible et n'est pas compté.

Un état mort n'est pas automatiquement un défaut de niveau : le jeu offre le redémarrage (touche R).

## 6. Hors modèle

- Marche libre : Sprout peut stationner entre deux cellules ; le modèle ne garde que les cellules. Équivalence vérifiée par
  `test_walk_graph_matches_grid` (tests/test_movement.c).
- Délai de 0,12 s avant de pousser, recentrage, animations, caméra : sans effet sur l'accessibilité.
- Décor et vie : sans effet sur l'accessibilité.
- **Bogue** : ignoré (avertissement `ENEMIES_IGNORED`, `solver.c`, ligne d'avertissement). Le level designer garantit un trajet sans coup.
- **Plaques et blocs à bascule** : modélisés (voir §7.6). **Pétales** : un pétale est « atteignable » si une cellule d'un état
  atteint le contient (`petals.reachable`, `unreachable`) ; ils ne changent ni l'état ni la victoire.
- **Défis** (`challenges.txt`) : non vérifiés par le solveur ; la CLI ne fait que recopier la ligne du niveau (`challenge`).

## 7. À CONFIRMER

1. **Coût.** « Optimal » = moins d'actions de grille, pas le trajet le plus court en marche libre ni le plus rapide.
2. **Départ sans sol** : seulement un avertissement. Le jeu le refuse-t-il ?
3. **Plusieurs graines** : la première atteinte gagne (avertissement `MULTIPLE_GOALS`). Cas inexistant dans les niveaux actuels.
4. ✅ **Caisse sur une plateforme** pendant la rotation : la caisse ne bouge pas avec elle (`platform_rotate` ne déplace que les
   plateformes). Confirmé par Alexy le 2026-12-14.
5. ✅ **Caisse qui tombe sous le niveau** : `movement_plan` la fait atterrir en `y = 0` même sans sol ; elle devient alors un appui à
   `y = 0` (c'est ce qui comble les fosses des niveaux de test). Confirmé par Alexy le 2026-12-14.
6. ✅ **Plaques et blocs à bascule** (modélisés). Fonction pure des positions, rien dans `State` : la reconstruction de niveau de `solver.c` (commentaire « Plates and toggle blocks »)
   appelle `switches_apply` après avoir posé caisses et plateformes. Règles (`src/world/switches.c`) :
   - une plaque est enfoncée si Sprout ou une caisse est sur sa cellule (`switches_plate_down`) ; les Bogues ne les enfoncent
     pas ; une seule plaque enfoncée suffit (`switches_pressed`, OU logique) ;
   - un bloc à bascule est solide si `toggle_raised_at_start XOR pressed` ; s'il doit être solide mais que Sprout (ou un Bogue)
     occupe sa cellule, il reste vide ; s'il doit être vide mais qu'une charge (Sprout ou caisse) est dessus (`y + 1`), il reste
     solide (`switches_apply`) ;
   - une cellule contenant autre chose (caisse) n'est jamais modifiée. Le jeu appelle la même fonction (`game.c`), donc
     jeu et solveur ne divergent pas. Chaque action de la solution porte `pressed`.
   **Bogue** : ignoré (`ENEMIES_IGNORED`, décision de `enemy-burr.md`). **Pétales/défis** : voir §6.
7. **Lotus sur la cellule de sortie d'une échelle** : jamais atteignable (le sol dessous est l'échelle) ; non pris par le solveur,
   cohérent avec `collect_under_player`.
8. **Étoile traversée en marche libre** : le jeu gagne dès que Sprout est immobile dessus ; le solveur gagne à l'arrivée d'une
   action sur l'étoile. Équivalent sur la grille.

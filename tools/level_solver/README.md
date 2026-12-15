# Solveur de niveaux

Recherche en largeur exhaustive avec les règles du jeu (voir `docs/level_rules_spec.md`).

```sh
make solver                                     # construit tools/level_solver/diorama_solve
python3 -I tools/level_solver/solve.py levels/world_1/level_3.txt            # rapport lisible
python3 -I tools/level_solver/solve.py levels/world_1/level_3.txt --json --collectibles
./tools/level_solver/diorama_solve levels/world_1/level_3.txt --max-states 50000 --max-seconds 5
```

Options : `--max-states N` (états distincts gardés par recherche, défaut 1 000 000), `--max-seconds S` (temps CPU par
recherche, défaut illimité), `--collectibles` (recherche supplémentaire avec les lotus dans l'état).
Le binaire n'ouvre aucune fenêtre. Il rend toujours un JSON, même pour un niveau invalide (code retour 0) ; code 2 = usage.

## Statuts

| `status` | Sens |
|---|---|
| `SOLVED` | une solution existe ; `optimal_cost` est le minimum d'actions (BFS) même si la recherche s'est arrêtée sur une limite après |
| `UNSOLVABLE` | recherche **exhaustive** terminée, aucune victoire possible. Sur une carte sans graine (`NO_GOAL`), c'est le résultat normal |
| `INCOMPLETE` | limite atteinte (`search.limit`) sans solution trouvée : on ne sait pas. Jamais `UNSOLVABLE` quand la recherche est plafonnée |
| `INVALID_LEVEL` | fichier illisible ou refusé (`error`), ou limite du solveur (plus de 12 caisses) |

## Schéma JSON (`schema_version` 1 ; les clés `plates`, `toggles`, `enemies`, `petals`, `challenge` ont été ajoutées sans casser les clés existantes)

Les positions sont `[x, y, z]`. Les clés sont dans cet ordre.

| Clé | Contenu |
|---|---|
| `schema_version` | 1 |
| `level` | chemin donné |
| `status`, `error` | statut ; message si `INVALID_LEVEL`, sinon `null` |
| `size`, `start` | dimensions `[largeur, hauteur, profondeur]`, départ |
| `limits` | `max_states`, `max_seconds` utilisés |
| `goal_exists`, `goal_reachable`, `goal` | présence d'une graine, atteignable ?, cellule gagnante de la solution (ou `null`) |
| `optimal_cost` | nombre d'actions minimal, `null` sans solution |
| `solution` | liste d'actions (voir plus bas) |
| `search` | `complete` (tout l'espace atteignable exploré), `limit` (`none`, `max_states`, `max_time`, `memory`, `platform_configs`), `states_visited`, `states_expanded`, `transitions_examined` (couples état/direction essayés), `transitions_valid`, `time_ms` |
| `lotus` | par lotus : `index`, `pos`, `reachable`, `cost` (actions pour le prendre, -1 sinon), `on_solution`, `win_cost` (avec `--collectibles` : actions pour gagner en l'ayant pris, -1 sinon) |
| `collect_all` | `null` sans `--collectibles` ; sinon `status` (`SOLVED` ou `UNSOLVABLE` ou `INCOMPLETE`), `limit`, `states_visited`, `cost`, `solution` |
| `deadlocks` | `null` si non analysé (recherche incomplète ou graine inatteignable) ; sinon `dead_states`, `dead_without_moves`, `dead_entries`, `one_way_states`, `example` (actions jusqu'à un état mort) |
| `entrances`, `portals` | cases d'entrée/portails d'une carte et leur atteignabilité |
| `plates`, `toggles`, `enemies` | nombre de plaques, de blocs à bascule et de Bogues (les Bogues sont ignorés : avertissement `ENEMIES_IGNORED`) ; chaque action porte `pressed` (une plaque est enfoncée après l'action) |
| `challenge` | défi bonus lu dans `challenges.txt` du dossier du niveau (`level_N.txt`) : `{"type": "petals\|nohit\|pushes\|cranks\|time", "value": N ou null}`, `null` sans ligne. Informatif : le solveur ne le vérifie pas |
| `petals` | `total`, `reachable`, `unreachable` (cases des pétales jamais atteints) |
| `warnings` | `NO_GOAL`, `MULTIPLE_GOALS`, `START_NOT_STANDABLE`, `ENEMIES_IGNORED` |

Action : `{"action", "direction", "from", "to", "lotus_gained"}` (+ `crate_from`, `crate_to` pour `PUSH`).
`action` : `WALK`, `STAIRS_UP`, `STAIRS_DOWN`, `LADDER_UP`, `LADDER_DOWN`, `PUSH`, `SLIDE`, `CRANK`.
`direction` : `NORTH` (z-1), `EAST` (x+1), `SOUTH` (z+1), `WEST` (x-1). `lotus_gained` : indices de lotus pris par l'action.

`solve.py --json` ajoute la clé `measures` (mesures dérivées, **pas** un score de difficulté) : `actions_by_kind`,
`mechanics_used`, `pushes_in_solution`, `cranks_in_solution` (comptés sur la solution optimale trouvée, d'autres solutions
optimales peuvent différer), `average_branching_factor` (`transitions_valid / states_expanded`), `dead_state_fraction`,
nombres de lotus.

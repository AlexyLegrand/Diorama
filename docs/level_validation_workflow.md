# Valider un niveau (phase 7)

## Lancer le solveur

```sh
make solver
python3 -I tools/level_solver/solve.py levels/world_2/level_4.txt            # rapport lisible
python3 -I tools/level_solver/solve.py levels/world_2/level_4.txt --json --collectibles > /tmp/r.json
```

Options et schéma JSON : `tools/level_solver/README.md`. Règles modélisées : `docs/level_rules_spec.md`.
Le solveur est le code C du jeu (`src/world/solver.c` appelle `movement_plan` et `platform_rotate`) : modifier une règle du
jeu modifie le solveur. Il n'ouvre aucune fenêtre.

## Lire les statuts

- `SOLVED` : il existe une solution ; `optimal_cost` est exact. Si `search.complete` est `false`, les autres résultats
  (lotus, impasses) sont partiels.
- `UNSOLVABLE` : exhaustif, aucune victoire. Défaut de niveau, sauf pour une carte (`NO_GOAL`).
- `INCOMPLETE` : plafond atteint. **Ne rien conclure** ; relancer avec `--max-states` plus grand.
- `INVALID_LEVEL` : le niveau ne se charge pas (`error`).

Mesures utiles (ce sont des mesures, pas une difficulté) : `optimal_cost`, mécaniques utilisées, poussées et manivelles dans
la solution, facteur de branchement moyen, part d'états morts. Une impasse n'est pas un défaut en soi ; un lotus
`reachable` mais sans `win_cost` (avec `--collectibles`) ne peut pas être pris avant de gagner : à juger par le level designer
(constaté sur `world_2/level_8`, lotus 2).

## Rapports

`reports/<monde>_<niveau>/solver_result.json` : sortie `--collectibles` pour chaque niveau et carte des mondes 1 et 2.
Régénérer :

```sh
for f in levels/world_*/*.txt; do w=$(basename $(dirname $f)); l=$(basename $f .txt)
  mkdir -p reports/${w}_$l; ./tools/level_solver/diorama_solve $f --collectibles > reports/${w}_$l/solver_result.json; done
```

(`time_ms` change à chaque exécution.) `reports/` est suivi par git.

## Agents

`puzzle-analyst` et `qa-playtester` (`.claude/agents/`) appellent `solve.py`. La validation algorithmique ne remplace pas
un test en jeu par Alexy.

## Ajouter un test

1. Créer un niveau minuscule dans `tests/levels/solver/NOM.txt` : une règle par niveau (couche 0 = sol, `@` départ, `*` graine).
2. Ajouter une ligne au tableau `CASES` de `test_rules` dans `tests/test_solver.c` : statut attendu et suite d'actions
   (`W` marche, `U` / `D` escalier montée / descente, `L` / `l` échelle montée / descente, `P` pousser, `S` glisser, `C` manivelle).
   Chaque solution est rejouée avec `movement_plan` / `platform_rotate` du jeu (`check_replay`).
3. Un cas particulier (lotus, impasse, plafond) : une fonction `test_*` dédiée dans le même fichier.
4. Test du CLI : `tests/test_solve_cli.py` (unittest, stdlib).
5. `make test`.

Une règle nouvelle du jeu (ennemi, plaque, bloc...) : ajouter son champ à `State` et son effet dans `try_direction`
(`solver.c`), son niveau minuscule, son test.

## Limites connues

- Coût = nombre d'actions de grille, pas la distance en marche libre ni le temps.
- Mécaniques récentes non modélisées (Bogue ignoré par décision, plaques, blocs à bascule, pétales) : voir spec §7.
- Maximum 12 caisses et 64 configurations de plateforme distinctes par niveau ; sinon `INVALID_LEVEL` / `INCOMPLETE` (`platform_configs`).
- L'analyse des lotus en une seule fois (`--collectibles`) multiplie l'espace d'états ; sur un grand niveau elle peut atteindre
  la limite : `collect_all.status` vaut alors `INCOMPLETE`.
- Mémoire : environ 80 octets par état ; 1 000 000 états par défaut (~80 Mo).
- Le temps est le temps CPU (`clock()`), la limite `--max-seconds` est vérifiée tous les 256 états.
- Preuves de fidélité : le solveur partage le code des règles ; `tests/test_solver.c` rejoue chaque solution (et le plan « tous les
  lotus ») des mondes 1 et 2 avec les fonctions du jeu et recompte les lotus selon la règle de `game.c`. Les règles de
  victoire et de lotus (dans `game.c`, liées à l'objet joueur) sont recopiées dans `try_direction` : c'est la seule duplication.

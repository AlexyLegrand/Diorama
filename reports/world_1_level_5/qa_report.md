# QA REPORT — Monde 1 - Niveau 5 (Prairie), après correctif de l'échelle (4,1,7)

Environnement et version testés : Linux, `make` à jour (aucun warning), dépôt en l'état du jour (main, modifications non commitées).
Fichier testé : `levels/world_1/level_5.txt` (+ `level_5.sky` présent, 757 octets), `levels/world_1/challenges.txt`.
Outils et commandes utilisés : `make`, `python3 -I tools/level_solver/solve.py levels/world_1/level_5.txt --json --collectibles`, `make test`, `uv run tools/play.py --level 1 5 ...` (captures `tools/out/q5_*.png`).

Tests :
- Chargement du niveau : PASS (SOLVED, pas d'INVALID_LEVEL, aucun warning solveur).
- Structure et coordonnées : PASS (11x5x10, un seul départ (2,1,9), graine en (9,4,0), 3 lotus, 18 pétales tous atteignables, `.sky` présent). La sortie de l'échelle (4,2,6) est libre et son appui (4,1,6) existe.
- Règles de déplacement : PASS (solution : WALK, PUSH, STAIRS_UP, LADDER_UP, toutes décrites dans la spec ; aucune règle « À CONFIRMER » utilisée).
- Interactions : PASS (plaques, pont, bloc R : voir ci-dessous).
- Graine dorée atteignable : PASS (coût optimal 21, identique à l'ancien rapport).
- Lotus de cristal : PASS (3/3 atteignables : (10,1,3) coût 20, (0,2,1) coût 14, (10,2,2) coût 42). Le parcours « tous les lotus » (coût 65) passe par LADDER_DOWN (4,2,6)->(4,1,7), pousse la caisse vers l'ouest depuis le pied de l'échelle (caisse de (3,1,7) à (1,1,7), hors plaques), remonte par LADDER_UP puis prend le lotus 3 sur le bloc R. C'est exactement le correctif voulu.
- États bloqués : PASS. 86 états morts, 2 entrées mortes, 0 état mort sans coup. Le piège signalé (caisse bloquée en (3,1,7), plaque enfoncée, lotus 3 perdu) n'existe plus : la caisse y est repoussable depuis l'échelle. Les entrées mortes restantes n'ont pas été classées une par une (voir réserve).
- Régressions : PASS. `make test` vert (code de sortie 0 ; movement, solver, check_glb_origin, 7 tests CLI OK). Le message `ERROR: CHALLENGES ... chal_bad` est attendu, il vient du fixture de test négatif. `challenges.txt` monde 1 : 1 petals, 2 time 20, 3 time 18, 4 petals, 5 time 25, 6 nohit, lu sans erreur. Le défi 1-5 (time 25) reste cohérent avec le coût optimal 21. Les fichiers monde 2 n'ont été exercés que via `make test`.
- Test réel dans le jeu : PASS.
  - Niveau chargé, graine/décor lisibles, échelle bien visible à côté des plaques (q5_start.png).
  - Deux poussées vers l'est : la caisse s'arrête en (3,1,7) contre l'échelle (q5_pushed.png).
  - Poussée de retour vers l'ouest avec les séquences données : la caisse repart vers l'ouest (q5_back.png) ; le pont est visible déployé (q5_b.png).
  - Échelle montée : Sprout depuis le pied (4,1,7) se retrouve sur le belvédère ouest (q5_up.png). Échelle descendue : Sprout revient au sol à côté de la caisse/plaques (q5_down.png). Les deux sens fonctionnent.

Anomalies :
- Gravité : MINEUR
- Description : l'état précis de la plaque et du bloc R n'a pas été vérifié visuellement en jeu (captures de plaques ambiguës depuis la caméra par défaut). Le comportement « plaque relâchée, bloc R lotus 3 accessible » repose sur le solveur seulement.
- Étapes pour reproduire : jouer la séquence de poussée, puis repousser la caisse jusqu'en (1,1,7) et monter vers (10,2,2).
- Résultat attendu : bloc R replié/accessible, lotus 3 ramassable.
- Résultat observé : non vérifié en jeu.
- Preuve ou trace : `solve.py` collect_all, lotus index 2 reachable, coût 42.

Réserves (non exécuté) : lotus 3 non ramassé en jeu ; les 2 entrées mortes du solveur n'ont pas été examinées une à une ; caméra après rotation non capturée.

Verdict : PASS

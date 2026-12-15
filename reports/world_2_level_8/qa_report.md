```text
QA REPORT — world_2 / level_8 « Le grand glacier » (finale Banquise)

Environnement et version testés :
  Linux 6.11, branche main (arbre de travail non commité, base f919204), binaires ./diorama (14:12) et
  tools/level_solver/diorama_solve (14:08) déjà construits, non reconstruits (consigne : pas de make).
  Date : 2026-12-14.
Fichier testé : levels/world_2/level_8.txt (+ level_8.sky, challenges.txt ligne « 8 time 30 »)
Outils et commandes utilisés :
  - python3 -I tools/level_solver/solve.py levels/world_2/level_8.txt --json --collectibles
  - même commande sur une copie sans habillage (H, =, $ retirés ; S/W/K remplacés par #) pour vérifier que le décor ne change rien
  - comparaison avec reports/world_2_level_8/solver_result.json et puzzle_analysis.md
  - tests/test_movement.c et tests/test_solver.c compilés dans le scratchpad (pas dans le dossier de build), puis
    python3 -I tests/test_solve_cli.py
  - uv run tools/play.py --level 2 8 (mode interne caché, jamais --window), 6 sessions, captures dans tools/out/qa_w2l8_*

Tests :
- Chargement du niveau : PASS
- Structure et coordonnées : PASS
- Règles de déplacement : PASS
- Interactions : PASS
- Graine dorée atteignable : PASS
- Lotus de cristal : PASS
- États bloqués : PASS (pièges documentés, voir anomalie 2)
- Régressions : PASS
- Test réel dans le jeu : PASS

Détail des tests :
1. Format : SOLVED, aucun avertissement. Taille 12 × 5 × 11 (max 12 × 10 × 12). Un seul départ @ (1,1,10), une graine
   * (2,4,1), 3 lotus o, 18 pétales $, aucun caractère inconnu (S/W/K = sol avec matériau, = barrière non bloquante,
   H bonhomme de neige BLOCK_PROP, $ pétale). level_8.sky présent.
2. Règles : la solution (16 actions) n'utilise que SLIDE ×10, WALK ×3, STAIRS_UP, PUSH, LADDER_UP, toutes décrites dans
   docs/level_rules_spec.md §2. Aucun point « À CONFIRMER » sollicité (pas de plateforme, la caisse ne tombe pas sous y=0,
   pas de lotus sur une sortie d'échelle).
3. Solvabilité : SOLVED, coût 16, recherche complète (73 états, limite non atteinte).
   Lotus : 0 (11,1,5) coût 5 / victoire 19 ; 1 (2,2,1) coût 14 / victoire 18 ; 2 (11,2,1) coût 11 / victoire 19.
   collect_all : SOLVED en 24 actions. Le défaut du lotus 2 (puzzle_analysis.md) est corrigé : le rocher (11,2,3) est présent.
   L'habillage est purement visuel : sans H, =, $ ni matériaux, le résultat est identique (16, 73 états, collect_all 24,
   26 morts, 8 décisions fatales, win_cost [19, 18, 19]).
4. Robustesse : 26 états morts (sur 73), 8 décisions fatales, 0 état mort sans action, 13 états à sens unique.
   Exemple le plus court : arrivé en haut de l'escalier (9,2,4), glisser vers l'EST au lieu du nord (9 actions).
   Les pièges du palier haut sont listés comme voulus dans la note du coffre (« Pièges ») ; seule sortie : R.
5. Régression : sortie du solveur identique à reports/world_2_level_8/solver_result.json (hors time_ms). Avant le correctif :
   76 états, 35 morts, collect_all UNSOLVABLE ; maintenant 73 / 26 / SOLVED en 24.
   Tests compilés hors du dossier de build : « movement tests OK », « solver tests OK », test_solve_cli 7 tests OK.
   (check_glb_origin.py non relancé, sans lien avec ce niveau ; make test lancé par l'appelant juste avant.)
6. Test réel en jeu (mode caché, caméra par défaut yaw 45° : w = nord, d = est, s = sud, a = ouest) :
   - Vues : départ, 2 rotations à droite, rotation à gauche, touche C (vue d'ensemble). Le niveau se charge, la graine
     (faisceau) et la caisse sont lisibles en vue d'ensemble (C) ; deux lotus sont visibles, le lotus 1 est caché sous le
     bras de glace (voulu). En caméra rapprochée par défaut, la graine n'est visible qu'après l'intro de 1,2 s ou avec C.
   - Solution optimale rejouée en entier (16 actions) : victoire, écran « Bravo ! ». Captures tools/out/qa_w2l8_run/.
     La caisse tombe dans la crevasse en (6,1,2) et sert de pont, comme le solveur.
   - Route « tous les lotus » du solveur rejouée en entier (24 actions) : 3 lotus sur 3 au HUD puis victoire.
     Le rocher (11,2,3) arrête bien Sprout en (11,2,2) au retour du lotus 2. Captures tools/out/qa_w2l8_all/.
   - Défi « time 30 » : partie rapide scriptée (attentes serrées) : « Défi réussi ! » ; temps estimé ≈ 16 s depuis la fin
     de l'intro (somme des appuis et attentes du script). Avec des pauses de 2 s entre chaque action : « Pas cette fois ».
     Marge d'environ 14 s pour 16 décisions : plausible pour un joueur qui connaît déjà la route, pas au premier essai
     (normal pour un défi bonus). Captures tools/out/qa_w2l8_fast/.

Anomalies :

1.
- Gravité : MINEUR
- Description : depuis le ponton de départ (sol en bois, marche libre), la touche « avant » de la caméra par défaut
  (yaw 45°) fait marcher Sprout en diagonale nord-ouest. Il entre sur la glace dans la colonne x=0 et glisse jusqu'en
  (0,1,5) au lieu de la colonne x=1 prévue. La suite de la solution reste valable (même arrêt, même glissade est),
  mais les 3 pétales (1,1,6), (1,1,7), (1,1,8) sont manqués. Le défi de ce niveau est « time 30 », pas « petals » : aucun
  impact sur le défi.
- Étapes pour reproduire : uv run tools/play.py --level 2 8 "wait 3" "hold w 1.0" "wait 2" "shot n"
- Résultat attendu : glissade dans la colonne x=1 qui ramasse les 3 pétales (route décrite dans la note).
- Résultat observé : glissade dans la colonne x=0, compteur de pétales à 0 ; sur 3 parties complètes, 13 à 15 pétales sur 18.
- Preuve ou trace : tools/out/qa_w2l8_run/01_N.png, tools/out/qa_w2l8_all/f_win.png (×15).

2.
- Gravité : MINEUR
- Description : blocage silencieux sur le palier haut. En haut de l'escalier (9,2,4), glisser à l'est ou à l'ouest avant
  d'avoir poussé la caisse condamne la partie : Sprout peut encore bouger, mais la graine devient inaccessible. Seule sortie : R.
  C'est une erreur plausible (le joueur explore le palier en arrivant). Le piège est documenté et voulu dans la note du
  coffre ; je ne le classe donc pas MAJEUR. À garder en tête pour le premier essai d'Alexy.
- Étapes pour reproduire : solution jusqu'à STAIRS_UP (8 actions), puis glisser vers l'est depuis (9,2,4).
- Résultat attendu : (voulu par le level designer) la partie est perdue.
- Résultat observé : conforme au solveur (deadlocks.example, 8 décisions fatales, 0 état mort sans action).
- Preuve ou trace : sortie --json, champ deadlocks.

3.
- Gravité : MINEUR
- Description : lisibilité. Avec la caméra tournée à yaw 0° (une rotation vers la gauche depuis la vue par défaut), le
  dessus enneigé du ponton de départ se confond avec le halo rose et blanc du ciel. Le bord du ponton est peu lisible.
- Étapes pour reproduire : "wait 3" "key Right" "key Right" "key Left" "key Left" "key Left" "wait 1.2" "shot x"
- Résultat attendu : le bord du ponton reste net sur le ciel.
- Résultat observé : le bord gauche du ponton disparaît dans la lueur.
- Preuve ou trace : tools/out/qa_w2l8_views/04_rot_left.png

4. (outil, pas le niveau)
- Gravité : MINEUR
- Description : dans le mode interne de play.py, un « hold KEY S » qui suit directement un « shot » est perdu quand S est
  court (0,25 s) : la capture d'écran allonge l'image suivante, le dt dépasse S, et le KEY_DOWN et le KEY_UP partent dans la
  même image (script.c, STEP_HOLD). Contournement : « wait 0.2 » entre shot et hold.
- Étapes pour reproduire : "wait 3" "hold w 1.0" "wait 2" "shot a" "hold d 0.25" "wait 2" "shot b" : Sprout ne bouge pas.
- Résultat attendu : la glissade est comme avec "key d".
- Résultat observé : aucun mouvement.
- Preuve ou trace : tools/out/qa_w2l8_run (1er essai, écrasé), reproduit 2 fois avant le contournement.

Verdict : PASS
(Niveau valide, gagnable, 3 lotus pris puis victoire vérifiés au solveur ET en jeu, défi time 30 réussi en jeu à ≈ 16 s.
Anomalies mineures seulement. La validation reste à confirmer par un essai humain d'Alexy.)
```

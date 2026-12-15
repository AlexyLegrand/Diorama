QA REPORT — world_1 / level_6 « Patrouille » (Bogues)

Révision 2 (re-test après : lotus 3 en (9,2,5) sur la caisse tombée, refuge (2,1,5), Bogue 1 démarrée en (3,1,9)). Remplace le rapport précédent (PASS avec mineurs). Les anomalies 1 (piège ouest sans issue) et 3 (Bogue invisible au départ) sont corrigées ; l'anomalie 2 (caisse non indispensable) est inchangée et reste une remarque de design.

Environnement et version testés : Linux 6.11, dépôt `f919204` + arbre de travail non commité (2026-12-14) ; binaires déjà construits, non reconstruits.
Fichier testé : `levels/world_1/level_6.txt`, `level_6.sky` (présent), `challenges.txt` (`6 nohit`).
Outils et commandes utilisés :
- `python3 -I tools/level_solver/solve.py levels/world_1/level_6.txt --json --collectibles`
- `uv run tools/play.py --level 1 6 --out tools/out/qa2_l6/... --size 640x360 ...` (runner interne, `Right` pour w/a/s/d = N/O/S/E, une seule capture en fin de script pour ne pas fausser le tempo des Bogues, sauf mention)

Tests :
- Chargement du niveau : PASS
- Structure et coordonnées : PASS (11 × 5 × 11, 1 `@`, 1 `*`, 3 lotus, 16 pétales, 2 caisses, 3 Bogues, `.sky` présent)
- Règles de déplacement : PASS (WALK, STAIRS_UP, LADDER_UP ; Bogues non modélisées, avertissement `ENEMIES_IGNORED` conforme à la décision de la spec)
- Interactions : PASS (poussée de la caisse du palier, caisse de la jetée tombée en (9,1,5), Bogue 3 enfermée)
- Graine dorée atteignable : PASS (solveur : 16 actions ; en jeu : « Bravo ! » deux fois, voir routes)
- Lotus de cristal : PASS (solveur : 3/3, coûts 6 / 12 / 12, tous puis la graine en 48 ; en jeu : lotus 3 pris sur la caisse tombée)
- États bloqués : PASS (0 état mort au solveur ; côté Bogues : le piège ouest se passe par le refuge)
- Régressions : PARTIAL (coût 16 et 16/16 pétales inchangés ; lotus 3 : 16 -> 12 et tous les lotus 40 -> 48, attendu après son déplacement). `make test` NOT RUN (build interdit par la consigne).
- Test réel dans le jeu : PASS

Résultats des tests demandés :
- Bogue visible au départ : OUI. `tools/out/qa2_l6/start.png` (caméra par défaut, carte de titre affichée) montre la Bogue 1 en bas à droite, et `rot.png` après un quart de tour. Ancienne anomalie 3 : corrigée.
- Route sans coup standard (Bogue 2 enfermée à l'est) : PASS. Script (chaque tempo est celui du runner) : `"wait 1" "key Right" "wait 0.3" "hold w 0.9" "hold d 1.3" "hold w 1.0" "wait 4.0" "hold d 0.45" "hold w 0.6" "wait 0.8" "hold a 0.7" "hold w 0.7" "hold a 1.6" "hold w 4.0" "hold a 1.2" "wait 3" "shot end"` -> « Défi : Termine sans perdre de vie — Défi réussi ! », vies ×3 (`std4/end.png`). Un attente de 4,0 s au palier réussit ; 1, 2, 3 s (poussée refusée) et 3,6 / 3,9 s (script mal calé) donnent un coup : la fenêtre de poussée est courte (de l'ordre d'1,5 s), comme dans l'ancien rapport.
- Route sans coup du piège ouest (caisse poussée quand la Bogue 2 est à l'ouest, passage par le refuge (2,2,5)) : PASS, 2 parties sur 2. Script : `"wait 1" "key Right" "wait 0.3" "hold w 0.9" "hold d 1.3" "hold w 1.0" "hold d 0.45" "hold w 0.6" "wait 0.3" "hold a 0.5" "wait 2.0" "hold w 0.5" "hold a 0.7" "hold s 0.5" "wait 1.6" "hold w 0.5" "hold a 0.4" "hold w 4.0" "hold a 1.2" "wait 3" "shot end"` : défi réussi, vies ×3 (`westE1/end.png`, `westE2/end.png`). Vérification de l'état piège : `westV/v.png` (même script coupé) montre la caisse en (5,2,4) et la Bogue 2 enfermée à l'ouest. Ancienne anomalie 1 : corrigée.
- Lotus 3 sur la caisse tombée : PASS, 2 parties sur 2. `"... (standard jusqu'à la poussée) ..." "wait 0.8" "hold d 3.5" "wait 0.5" "shot end"` : Sprout debout en (9,2,5) sur la caisse tombée, 3e icône de lotus allumée, vies ×3, Bogue 3 enfermée au nord (`lot1/end.png`, `lot2/end.png`).

Anomalies :

1.
- Gravité : MINEUR (design, inchangée)
- Description : le moment « aha » (la caisse enferme la Bogue 2) reste facultatif : se caler dans la ronde derrière la Bogue suffit aussi (ancienne anomalie 2). Non re-testé ; je ne le rapporte que comme inchangé d'après le rapport précédent.
- Étapes pour reproduire : voir l'ancien rapport.
- Résultat attendu / observé : la caisse n'est pas nécessaire au `nohit`.
- Preuve ou trace : aucune nouvelle.

2.
- Gravité : MINEUR
- Description : le tempo est serré et dépend du chargement : au runner, la Bogue 2 a environ 0,7 s de retard sur le temps de script au départ, et une poussée à 1 s près se solde par un refus ou un coup. Plusieurs de mes premiers scripts ont pris des coups (vies ×2). Le jeu se comporte comme prévu ; cela demande au joueur de regarder la Bogue.
- Étapes pour reproduire : le script standard avec `wait 3.0` ou `wait 3.6` au palier.
- Résultat attendu : poussée refusée ou réussie selon la Bogue, sans coup si on attend.
- Résultat observé : poussée refusée, puis marche vers la Bogue = un coup, c'est une erreur de saisie du script.
- Preuve ou trace : `tools/out/qa2_l6/std_3.0/end.png`, `std2_4.0/end.png`.

Observations :
- Plusieurs parties du piège ouest sans pause (`west2`) ont fait perdre 3 vies et redémarré le niveau : une capture mi-parcours (`west3`) montre la poussée correcte, l'échec venait d'un tempo trop court dans la ronde.
- Même délai d'appui court que sur le niveau 5. Non vérifié au clavier réel.

Verdict : PASS (les deux routes sans coup et le lotus 3 sont jouables ; `make test` NOT RUN ; tempo serré, noté mineur)

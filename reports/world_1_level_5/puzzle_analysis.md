> **Révision 3 (2026-12-15)** : ré-analyse après le test d'Alexy. Changement : l'escalier (4,1,7) au bout du couloir de la plaque devient une échelle nord d'un étage (sortie (4,2,6) sur le belvédère ouest). La perte silencieuse du lotus 3 après une double poussée, signalée comme compromis dans la révision 2 puis vue par Alexy en jeu, est **supprimée** (mesuré par variantes). Verdict : **VALIDÉ (OK)**.

PUZZLE ANALYSIS — world_1 / level_5 « Interrupteurs »

Objectif pédagogique : introduire la plaque de pression momentanée et faire comprendre que la caisse peut la tenir à la place de Sprout. Le retournement (le bloc `R` s'enfonce tant que la plaque est appuyée) est réservé au lotus 3.
Mécanique principale : plaque double `__` (2,1,7)+(3,1,7), un seul canal (OU logique, `docs/level_rules_spec.md` §7.6 ✅), pont fantôme `L` (5,0,8)/(6,0,8).
Mécaniques secondaires : bloc `R` (10,1,2) sous le lotus 3 ; caisse 2 à pousser dans la fosse (6,1,3) (niveau 3) ; escaliers ; échelles, dont la nouvelle échelle (4,1,7) au bout du couloir.
Prérequis supposés : pousser une caisse et combler un trou (niveau 3), escaliers et échelles (niveaux 1-2), touche R.

Résultats du solveur (`solve.py levels/world_1/level_5.txt --json --collectibles`, relancé, identique à `reports/world_1_level_5/solver_result.json` au temps près) :
- Niveau valide : oui, SOLVED, recherche complète, 2 plaques, 3 blocs à bascule, 0 ennemi, aucun avertissement.
- Graine dorée atteignable : oui, (9,4,0).
- Solution optimale : **21 actions** (17 WALK, 2 PUSH, 1 STAIRS_UP, 1 LADDER_UP). Comme avant, l'optimal fait deux poussées vers l'est (caisse en (3,1,7)) ; plaque appuyée de l'action 5 à la fin.
- Nombre d'états visités : 750 (738 avant l'échelle), facteur de branchement moyen 2,90.
- Solutions trouvées / statut du décompte : recherche complète ; le solveur ne compte pas les solutions distinctes. Tous les lotus puis la graine : **65 actions** (67 avant).
- Lotus de cristal atteignables : 3/3, aucun sur l'optimal. (10,1,3) coût 20 (win 29) ; (0,2,1) coût 14 (13 avant, win 43) ; (10,2,2) coût **42** (44 avant, win 45). Pétales 18/18.
- États bloqués ou anomalies : 86 états morts sur 750 (11,5 %), **2 transitions fatales**, 0 état sans action. Exemple du solveur : pousser la caisse 1 vers l'ouest dans le coin (0,1,7).
  - Variantes (scratchpad, recherche complète, niveau inchangé) :

| Variante | Résultat (mesuré) | Lecture |
|---|---|---|
| graine remplacée par le lotus 3 comme seul but | 86 états morts, 2 transitions | **mêmes chiffres que pour la graine** : aucun état où la graine reste atteignable sans le lotus 3 |
| idem pour le lotus 2 / le lotus 1 | 86 / 2 ; 0 / 0 | aucun lotus ne se perd sans que la graine se perde aussi |
| caisse 1 posée d'emblée sur (3,1,7), but = lotus 3 | SOLVED, 40 actions | la poussée trop longue se rattrape (depuis le pied de l'échelle) |
| même chose avec (4,1,7) en bloc plein | UNSOLVABLE | sans l'échelle, c'était bien la perte vue par Alexy |
| échelle (4,1,7) remplacée par un bloc plein | graine 21, lotus 1 coût 29, lotus 3 inatteignable | l'échelle est le seul lien couloir ↔ belvédère, donc le chemin de retour du lotus 3 |
| sans plaque / sans caisse 1 | UNSOLVABLE / UNSOLVABLE | la plaque et la caisse restent obligatoires |
| coin (0,1,7) remplacé par une échelle nord | 0 état mort, graine 21, lotus 1 coût 10, tous 63 | les 2 transitions fatales sont toutes deux « caisse 1 dans le coin ouest » (dans deux états de la caisse 2) |

Analyse de l'énigme :
- Déduction demandée : inchangée. La plaque ne tient que sous un poids, le pont est trop loin pour que Sprout le tienne, donc la caisse doit tenir la plaque. Une seule idée sur le chemin de la graine, avec le cycle « apprendre / outil / utiliser ». Lotus 3 : se fabriquer un retour indépendant de la plaque (caisse 2 dans la fosse), revenir relâcher la plaque, repasser par la fosse. **L'idée pédagogique tient** : les variantes « sans plaque » et « sans caisse » restent insolubles, et le lotus 3 exige toujours de relâcher la plaque (le bloc `R` n'est solide que plaque relâchée).
- Raccourcis éventuels : aucun créé par l'échelle. Elle mène au même belvédère que l'ancien escalier (sortie (4,2,6) au lieu de (4,2,5), d'où lotus 1 à 14 au lieu de 13). Elle ne franchit ni le ravin ni la fosse : sans plaque ou sans caisse 1, la graine reste inatteignable (mesuré). Le gain de 2 actions sur le lotus 3 (44 → 42) vient de la poussée vers l'ouest possible depuis le pied de l'échelle, pas d'un contournement.
- Mécaniques contournables : aucune.
- Perte silencieuse d'un lotus : **plus aucune** (mesuré). Les états où le lotus 3 (ou le lotus 2) devient inatteignable sont exactement autant que ceux où la graine l'est (86, 2 transitions), et ce sont les mêmes gestes (coin ouest). Quand un lotus est perdu, la graine l'est aussi : le joueur voit qu'il est bloqué et le R est la sortie annoncée, ce n'est plus silencieux. La double poussée vers l'est n'est plus un piège : depuis (4,1,7), Sprout repousse la caisse vers l'ouest (40 actions pour le lotus 3 depuis cette position, mesuré ; confirmé en jeu au runner par l'agent appelant).
- Risques de trivialité : faibles, inchangés. Chemin de la graine court et guidé, voulu pour une introduction.
- Points intéressants :
  - Le retournement devient plus juste : la question « comment relâcher la plaque ? » a maintenant une réponse dans tous les cas, et cette réponse se lit dans l'espace (on se tient au bout du couloir, on pousse vers le départ). La réserve n° 2 de la révision 2 (découverte tardive d'une perte) disparaît.
  - Le pied d'échelle comme case « où Sprout entre mais pas la caisse » est un outil propre et réutilisable : c'est déjà une règle vérifiée (PUSH exige une cellule libre derrière la caisse, §2 de la spec).
  - Risque nouveau, **non mesuré** : la poussée de rattrapage peut s'enchaîner. Depuis (4,1,7), touche ouest tenue : (3) → (2) → (1) → coin (0), le geste fatal déjà connu. Ce n'est pas une nouvelle transition fatale (toujours 2), mais l'échelle ouvre un nouveau chemin vers elle. Elle ne coûte la graine que si la fosse n'est pas encore comblée (variantes de la révision 2 : fosse comblée → 0 transition fatale). Dans la route du lotus 3, la fosse est déjà comblée au moment du rattrapage, donc le coût réel est faible. L'enchaînement des poussées en touche tenue relève du jeu, pas du solveur : à faire confirmer par la QA.
  - Le coin ouest (0,1,7) reste le seul geste fatal (3 actions depuis le départ, sortie R). Inchangé depuis la révision 2.
- Nouveauté par rapport aux niveaux précédents : la plaque et le pont fantôme `L` (nouveaux), le bloc `R` hors du chemin de la graine. L'échelle n'est pas une nouveauté (niveaux 1-2).

Difficulté estimée : **Facile** pour la graine ; lotus 3 **Intermédiaire**.
Confiance : moyenne.
Justification : une seule idée sur 21 actions, guidée, sans impasse sur le geste attendu ni sur la double poussée. Le lotus 3 demande d'anticiper un chemin de retour (42 actions, environ deux fois la graine), au bon endroit pour du contenu optionnel. Pas de nouveau test humain ; le rendu de la double plaque et la lecture « on peut se glisser au pied de l'échelle » ne sont pas mesurés.

Recommandations :
1. **QA : vérifier l'enchaînement des poussées depuis le pied de l'échelle** (4,1,7), touche ouest tenue, avec la fosse non comblée. Si la caisse file jusqu'au coin (0,1,7) en un seul appui long, c'est une impasse facile à déclencher en voulant justement « réparer ». Effet attendu : savoir si la rec. 2 devient nécessaire.
2. **Optionnel, si la rec. 1 montre le problème** : remplacer la case (0,1,7) par une échelle nord `n` (sortie (0,2,6) sur le belvédère), sur le modèle du correctif (4,1,7). Mesuré : 0 état mort, graine toujours 21 actions, lotus 3 toujours 42. Coût : le lotus 1 passe de 14 à 10 actions (accès direct au belvédère depuis le coin), et deux échelles côte à côte au départ alourdissent un peu la lecture. À ne faire que si l'impasse est fréquente en jeu.
3. **Mettre à jour la case « Nouveau test en jeu par Alexy »** de la note du coffre avec le scénario exact : double poussée vers l'est, traversée, caisse 2 dans la fosse, retour, poussée vers l'ouest depuis le pied de l'échelle, lotus 3. Effet attendu : confirmer en jeu que le rattrapage se trouve sans aide (la case (4,1,7) doit se lire comme une case où l'on peut se tenir).

Verdict : **VALIDÉ (OK)**. La correction tient : l'idée pédagogique est intacte (plaque et caisse obligatoires, lotus 3 toujours conditionné au relâchement), aucun lotus ne peut plus être perdu sans que la graine le soit aussi (mesuré), et l'échelle ne crée aucun raccourci. Le seul geste fatal reste le coin ouest, connu et accepté depuis la révision 2.

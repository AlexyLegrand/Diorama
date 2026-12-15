> **Révision 2 (2026-12-14)** : ré-analyse du niveau révisé. Changements : lotus 3 déplacé en (9,2,5), refuge `S` en (2,1,5), Bogue 1 démarrée en (3,1,9). Rec. 1 (lotus qui exige la chute d'une caisse) : **résolue**, mesuré. Rec. 2 (piège de la caisse du palier rattrapable, note corrigée) : **résolue**, par la géométrie seulement (Bogues non modélisées). Rec. 3 (« aha » honnête dans la note) : **résolue**. Verdict : À RÉVISER → **VALIDÉ**.

PUZZLE ANALYSIS — world_1 / level_6 « Patrouille »

Objectif pédagogique : introduire la Bogue. Il faut apprendre trois choses : lire une ronde régulière, savoir qu'une case voisine ne craint rien, partir quand elle s'en va. En option, découvrir que les caisses l'enferment ou l'écrasent.
Mécanique principale : Bogue `X`/`Z` (`docs/specs/enemy-burr.md`). Bogue 1 en (3,1,9), axe X, sur la place. Bogue 2 en (6,2,4), axe X, dans le chemin de ronde x = 1..7. Bogue 3 en (9,1,2), axe Z, sur la digue z = 0..7.
Mécaniques secondaires : caisse du palier (5,2,5), caisse de la jetée (7,2,5), escalier (4,1,7), échelle (1,2,3).
Prérequis supposés : escaliers et échelles (niveaux 1-2), pousser une caisse et la faire tomber (niveaux 3 et 5).

Coordonnées (x, étage, z).

Résultats du solveur (`solve.py levels/world_1/level_6.txt --json --collectibles`, recherche complète, 64 ms) :
- Niveau valide : oui, SOLVED. Avertissement `ENEMIES_IGNORED` (3 Bogues ignorées, décision de la spec).
- Graine dorée atteignable : oui, en (0,4,0).
- Solution optimale : 16 actions (14 WALK, 1 STAIRS_UP, 1 LADDER_UP), 0 poussée (inchangé).
- Nombre d'états visités : 16 214 (facteur de branchement moyen 2,84). Avant : 41 948 ; la baisse vient du retrait d'espace libre pour les caisses, ce n'est pas une mesure de difficulté.
- Solutions trouvées / statut du décompte : recherche complète, pas de décompte des solutions. Tous les lotus puis la graine : **48 actions** (40 avant), avec 8 poussées : palier vers le nord, jetée deux fois vers l'est, puis 5 poussées de rangement vers l'ouest. Ces 5 dernières sont une égalité de coût avec la marche, sans importance.
- Lotus de cristal atteignables : 3/3, aucun sur la solution optimale.
  - (0,1,5) : coût 6, win 24.
  - (9,1,6) : coût 12, win 30.
  - **(9,2,5) : coût 12, win 26**, soit 10 actions de plus que l'optimal (2 avant).
  - Pétales 16/16.
- États bloqués ou anomalies : 0 état mort, 0 transition fatale (pour les caisses ; les Bogues ne sont pas modélisées).
- Variantes (scratchpad, recherche complète) :
  - sans caisse de la jetée : lotus 3 toujours atteignable, car la caisse du palier, poussée 4 fois vers l'est, tombe aussi en (9,1,5) ;
  - **sans les deux caisses** (ou palier fixe et pas de jetée) : lotus 3 **inatteignable** ;
  - refuge retiré : mesures identiques, il n'a aucun effet sur les caisses.

## Raisonnement sur les Bogues (NON vérifié par la machine)
Sources : spec (1,4 case/s, demi-tour 0,35 s, contact < 0,6 au même étage, `X` part vers l'est, une Bogue n'entre que dans une case vide sur sol praticable). Sprout marche à 2,5 cases/s. Les durées sont des estimations.

- **Bogue 1 visible au départ.** Elle part vers l'est depuis x = 3, à environ 2,2 cases de Sprout. La route du designer traverse z = 9 en x = 1 dans la première seconde, pendant qu'elle s'éloigne. Elle ne revient vers x = 1 qu'au bout d'environ 10 s (6 cases vers l'est, pause, 8 vers l'ouest). Attendre sur la case de départ (1,1,10) est sans danger (distance 1) : un joueur qui regarde autour de lui la verra passer **juste à côté de lui sans le toucher**. C'est la leçon du niveau, donnée en 10 s, sans risque. Le seul coup possible : rester environ 10 s puis monter vers le nord au moment où elle repasse en x = 1. Le pétale (4,1,9) est dans sa ronde, juste derrière son point de départ : il invite à la suivre, ce qui est sûr.
- **Refuge (2,2,5).** Ses voisins (1,2,5) et (3,2,5) n'ont pas de sol ((1,1,5) est vide, (3,1,5) est de l'herbe, une case vide), et (2,2,6) non plus. C'est donc une niche fermée, accessible seulement depuis la ronde (2,2,4), où une Bogue `X` n'entre jamais. Dans le piège « Bogue enfermée en x = 1..4 », on la suit vers l'ouest, on entre dans la niche pendant son demi-tour à x = 1, on la laisse repasser vers l'est (distance 1), puis on fait 1 case vers l'ouest et on prend l'échelle. Fenêtre estimée : environ 3 s pour environ 0,8 s de marche. Le designer déclare avoir rejoué ce cas au runner (vies ×3) ; c'est à confirmer par la QA. **Rec. 2 résolue**, et la note dit maintenant vrai.
- **Lotus 3 combine la leçon et l'outil.** Pour pousser la caisse de la jetée, il faut atteindre (6,2,5). Trois chemins, tous en interaction avec la Bogue 2 :
  - **a.** marcher dans la ronde (4..6,2,4) quand elle est partie vers l'ouest : facile ;
  - **b.** pousser la caisse du palier vers le nord dans la ronde (route du solveur). Si la Bogue est à l'est, elle est enfermée sur x = 6..7, la jetée se longe à une case d'elle et la ronde vers l'échelle est libre. Si elle est à l'ouest, c'est le piège, rattrapable par le refuge ;
  - **c.** pousser la caisse du palier vers l'est, puis vers le nord depuis (6,2,6).

  La caisse du palier n'est plus un outil « dominé » : c'est le chemin le plus court vers la jetée, et bien utilisée elle sécurise la ronde. Le lâcher sur la digue garde son choix (raisonnement inchangé) : Bogue 3 au nord, tout va bien ; en z = 5, elle est écrasée (« pouf ») ; en z = 6..7, elle est enfermée avec le lotus 2, qui ne se prend plus sans coup, d'où l'intérêt de prendre le lotus 2 d'abord. Une fois sur la caisse en (9,2,5), la Bogue 3 ne peut pas toucher Sprout (autre étage).
- À CONFIRMER (absent de la spec) : une caisse qui tombe dans une case seulement **visée** (pas occupée) par la Bogue 3 l'écrase-t-elle ? Sans effet sur la route sans coup.

## Analyse de l'énigme
- Déduction demandée : graine, lire la ronde de la Bogue 2 et partir quand elle s'en va (marge estimée à environ 4 s, plus un refuge). Lotus 3 : comprendre qu'une caisse qui tombe sert de marche, et choisir le moment du lâcher.
- Raccourcis éventuels : aucun raccourci de géométrie. La graine se prend par l'escalier puis l'échelle, la route voulue.
- Mécaniques contournables : les caisses, pour la graine (0 poussée, mesuré). C'est voulu et dit dans la note (« outils facultatifs »). Pour le lotus 3, une caisse est obligatoire (mesuré par variante).
- Risques de trivialité : la graine reste facile (16 actions), ce qui est voulu pour une introduction d'ennemi. Lotus 1 : léger, il demande d'observer le recoin derrière le sapin. Lotus 2 : une fenêtre d'environ 8 s. Lotus 3 n'est plus gratuit (+10 actions, 2 poussées, choix du moment).
- Points intéressants :
  - Progression « apprendre, danger, outil, retournement » complète et lisible : Bogue 1 inoffensive au départ, Bogue 2 dans un couloir avec 2 refuges, puis les caisses en option, enfin le lotus 3 qui mêle Bogue et caisse.
  - Rien ne bloque côté caisses (0 état mort, mesuré). Le pire côté Bogues, c'est un coup ou le lotus 2 perdu jusqu'à R.
  - Nouveauté par rapport aux niveaux 1-5 : seulement la Bogue. Les caisses qui tombent sont connues (niveaux 3, 5) ; « caisse qui écrase » et « caisse qui enferme » sont des découvertes optionnelles.
  - Point de vigilance de lecture : le lotus 3 flotte au-dessus de la digue, sans pétale sur la jetée pour inviter à pousser. Il doit se lire comme une invitation et non comme un bug (QA).

Difficulté estimée : **Facile** (graine) ; lotus 3 Facile à Intermédiaire.
Confiance : moyenne.
Justification : graine de 16 actions avec une seule lecture de ronde et une bonne marge, refuges en plus. Les lotus demandent l'outil et un choix de moment, sans danger obligatoire. Tout ce qui touche aux Bogues vient de la spec et d'estimations, pas d'une mesure du solveur.

Recommandations :
1. **QA : rejouer trois cas au runner.**
   - Le piège « Bogue 2 enfermée à l'ouest » jusqu'à la graine via le refuge (2,2,5), sans coup.
   - Le départ en attendant environ 10 s sur (1,1,10) : la Bogue 1 passe à côté, sans coup.
   - Vérifier que la Bogue 1 est dans le cadre de la caméra de départ.

   Effet : transformer mon raisonnement en mesure, puisque c'est le seul point non vérifié du niveau.
2. **(Optionnel) Un pétale sur la jetée, en (8,2,5), à côté de la caisse** (étage 2, ligne 5, colonne 8 : `.` → `$`). Effet attendu : le lotus suspendu (9,2,5) se lit comme un but atteignable, et le pétale montre où la caisse va passer. Il faudra relancer le solveur, car le total de pétales change.
3. **Garder l'enfermement obligatoire pour un niveau suivant**, comme dans la révision 1. Le niveau 6 apprend ; un niveau du monde 2+ pourra exiger la caisse : face-à-face sans refuge ou chute obligatoire sur une Bogue. Effet : une progression « apprendre puis réutiliser » propre.

Verdict : **VALIDÉ** (graine valide et sûre, introduction de la Bogue bien dosée, les trois recommandations précédentes sont appliquées ; le lotus 3 exige maintenant une chute de caisse (mesuré) et combine la Bogue 2 avec l'outil ; les garanties « sans coup » restent un raisonnement à confirmer par la QA).

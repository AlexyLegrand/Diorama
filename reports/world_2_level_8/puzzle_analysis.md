```text
PUZZLE ANALYSIS — world_2 / level_8 « Le grand glacier » (finale Banquise)

Objectif pédagogique : finale du monde 2. Rejouer dans un seul diorama les leçons de la glace : labyrinthe de glissades avec freins (N3), caisse qui tombe dans une crevasse et devient un pont (N5), glace sur plusieurs hauteurs avec escalier et échelle (N6).
Mécanique principale : glissade sur la glace (10 actions SLIDE sur 16).
Mécaniques secondaires : escalier (1), poussée de caisse dans une crevasse (1), échelle (1). Les freins sont des rochers et un pin (P en (5,1,7)).
Prérequis supposés : monde 2, niveaux 1 à 7. La manivelle (N7) n'est pas utilisée ici.

Résultats du solveur (relancé le 2026-12-14, identiques à reports/world_2_level_8/solver_result.json) :
- Niveau valide : oui, SOLVED, recherche exhaustive (complete: true, pas de limite atteinte, aucun avertissement).
- Graine dorée atteignable : oui, en (2,4,1).
- Solution optimale : 16 actions : SLIDE ×10, WALK ×3, STAIRS_UP ×1, PUSH ×1, LADDER_UP ×1.
  Bas : N, E, S, O, marcher N (le pin arrête), E, N, puis escalier en (9,1,5).
  Haut : N jusqu'au rocher (9,2,1), pousser la caisse (8,2,2) vers l'ouest (elle tombe en (6,1,2) et comble la crevasse x=6), O, O, N, échelle, E, S.
- Nombre d'états visités : 76 (75 développés, 182 transitions valides, facteur de branchement moyen 2,43).
- Solutions trouvées / statut du décompte : le solveur donne une solution optimale, pas de décompte du nombre de solutions.
- Lotus de cristal atteignables : 3/3 un par un.
  - Lotus 0 (11,1,5), palier bas près de l'escalier : coût 5, victoire après l'avoir pris en 19 (+3).
  - Lotus 1 (2,2,1), sous le bras de glace : coût 14, victoire en 18 (+2). Pris en glissant vers l'est depuis le pied de l'échelle.
  - Lotus 2 (11,2,1), coin nord-est du palier haut : coût 10, **victoire après l'avoir pris impossible (win_cost -1)**.
  - collect_all : UNSOLVABLE (exhaustif, 202 états). Aucune partie ne peut prendre les 3 lotus et gagner.
- États bloqués ou anomalies : 35 états morts sur 76 (46 %), 8 décisions fatales, 0 état mort sans action (le joueur bloqué peut encore bouger mais ne gagnera plus : blocage silencieux), 10 états à sens unique sans danger.
  Exemple le plus court : la solution jusqu'à l'escalier, puis glisser vers l'EST depuis (9,2,4) au lieu du nord (9 actions).

Analyse de l'énigme :
- Déduction demandée :
  1) En bas : trouver une chaîne de 7 glissades qui s'arrête en (9,1,6), au pied de l'escalier. Les freins sont le rocher (8,1,5), le rocher (4,1,9), le pin (5,1,7) et le rocher (10,1,8). C'est l'essentiel de la réflexion. Il faut lire les freins comme au N3, avec un frein nouveau (le pin).
  2) En haut : la colonne de la crevasse x=6 coupe le palier en deux. Le joueur doit voir que la caisse (8,2,2) est déjà alignée avec la crevasse et que le rocher (9,2,1) le fait s'arrêter pile derrière elle. C'est la leçon du N5 en une seule poussée.
  3) Tout en haut : échelle, puis E et S jusqu'à la graine, sans difficulté.
- Raccourcis éventuels : aucun. La poussée est obligatoire et le palier haut ne s'atteint que par l'escalier.
- Mécaniques contournables : aucune parmi celles qui sont présentes. La plateforme tournante prévue par la note (« plateforme tournante en haut ») n'existe pas dans le niveau final.
- Risques de trivialité :
  - La partie caisse est une redite exacte du N5, avec moins de préparation : la caisse est déjà alignée sur la crevasse et la case d'arrêt est imposée par le rocher. Il n'y a qu'une poussée possible et utile.
  - Le « aha » de la note (« monter la caisse… les leçons se combinent au lieu de s'additionner ») n'existe pas dans le plan final. Les leçons s'additionnent (bas : glissades, haut : caisse-pont, sommet : échelle), elles ne se combinent pas.
- Points intéressants :
  - Le labyrinthe du bas est propre : 7 glissades avec 4 freins variés, dont le pin. Le joueur voit la graine dès le départ.
  - Le rocher (9,2,1), qui sert à la fois de frein et de « cale de poussée », est une bonne idée de placement.
  - Le lotus 1, sous le surplomb, demande de penser à glisser le long de la rangée z=1 depuis le pied de l'échelle. C'est un petit écart réfléchi, dans l'esprit du pilier 3.
- Pièges et blocages :
  - Sur le palier haut, quitter la colonne x=9 avant d'avoir poussé la caisse est fatal. Glisser vers l'est ou l'ouest depuis (9,2,4) fait passer devant x=9 sans jamais s'y arrêter de nouveau. Le joueur ne peut plus redescendre l'escalier ni se placer derrière la caisse. D'après ma lecture de la grille (le solveur ne donne que l'exemple), les 8 décisions fatales sont toutes sur ce palier : mauvais côté de glissade, caisse poussée vers le sud depuis (8,2,1), lotus 2. Sortie : R uniquement. Le joueur peut encore bouger, donc rien ne lui dit qu'il est bloqué.
  - Le N4 et le N5 avaient déjà des états morts (14 et 5 décisions fatales). Pour une finale, un piège dû à la caisse reste acceptable. C'est le lotus 2 qui pose problème.
- Lotus 2 : défaut de conception ou acceptable ?
  **Défaut de conception.** Le code enregistre le lotus dès qu'il est ramassé (game.c, collect_under_player → progress_collect + progress_save). Le joueur ne le perd donc pas en appuyant sur R : techniquement, il est « ramassable ». Mais :
  1) Le prendre condamne la partie dans 100 % des cas. Après la poussée, le seul chemin vers (11,2,1) est E jusqu'à (11,2,2) puis N. Depuis là, aucune case d'arrêt ne ramène sur la rangée z=2, la seule que la caisse fait traverser. Avant la poussée, y aller fait quitter la colonne x=9 (voir plus haut).
  2) Rien ne signale ce piège. Le joueur ne sait pas que la partie est perdue (aucun état mort sans action). Il cherche une sortie qui n'existe pas, puis doit recommencer les 16 actions. Cela va contre le ton « détente » et contre le pilier 3 : le lotus doit récompenser l'exploration, pas la punir.
  3) La note du coffre dit « make test : graine, 3 lotus atteints ». Ce test vérifie que chaque lotus est atteignable, pas qu'on peut gagner après l'avoir pris. Ce défaut lui échappait. Il n'y a aucune trace d'intention : c'est un accident, pas un lotus « sacrifice » voulu.
  Correctif testé au solveur (copie temporaire, niveau non modifié) : voir la recommandation 1.

Progression dans le monde 2 (mesures du solveur, reports/) :
  N1 3 actions · N2 8 · N3 9 · N4 11 (caisse, 14 décisions fatales) · N5 18 (caisse-pont, 5) · N6 7 · N7 15 (manivelle, 0) · N8 16 (caisse-pont, 8).
  Les niveaux 1 à 7 permettent tous de prendre les 3 lotus et de gagner (collect_all SOLVED). Le N8 est le seul du monde qui ne le permet pas.
  Le N8 n'apporte rien de nouveau. Pour une finale, c'est normal, mais il reprend 3 des 4 leçons (N3, N5, N6) sans les croiser et laisse de côté celle du N7 (manivelle). Côté réflexion, il n'est pas plus dense que le N5, seulement plus long.

Difficulté estimée : Intermédiaire.
Confiance : moyenne.
Justification : le labyrinthe du bas demande vraiment de planifier (7 glissades, freins à repérer). La caisse ne pose qu'un problème déjà résolu au N5, et le sommet se fait sans réfléchir. Le principal risque d'échec n'est pas le raisonnement : ce sont les blocages silencieux du palier haut (lotus 2, glissade du mauvais côté). Ils ajoutent de la frustration, pas de la difficulté. Les mesures (16 actions, 76 états) ne sont pas une note de difficulté. Personne n'a encore joué au niveau : la confiance reste moyenne.

Recommandations :
1. Palier haut (y=2), ajouter un rocher « # » en (11,2,3), c'est-à-dire la ligne z=3 de l'étage 2, colonne 11. Le lotus 2 reste en (11,2,1).
   Effet mesuré au solveur sur une copie : SOLVED en 16 (inchangé). Lotus 2 : coût 11, victoire en 19. collect_all : SOLVED en 24. États morts : 35 → 26 (8 décisions fatales restent, celles de la caisse).
   On le prend ainsi : après la poussée, E jusqu'à (11,2,2), N jusqu'au lotus, S (le rocher arrête en (11,2,2)), puis O jusqu'au pont. Le lotus reste au « coin nord-est » et demande de remarquer un frein : c'est un petit raisonnement, pas un piège.
   Option plus simple, aussi testée : déplacer le lotus en (11,2,2). collect_all : SOLVED en 22, mais le lotus devient un simple aller-retour.
2. Mettre à jour la note du coffre « Monde 2 - Niveau 8 » (rôle du level-designer, pas le mien) : « Idée » et « aha » parlent de trois paliers, d'une plateforme tournante et d'une caisse à monter, rien de cela n'est dans le plan final. Ajouter à la checklist « collect_all SOLVED (--collectibles) » en plus de « 3 lotus atteints ».
   Effet : l'intention correspond au niveau, et le défaut du lotus 2 ne peut plus passer inaperçu sur les autres niveaux.
3. Pour que la finale croise les leçons au lieu de les additionner (non testé, à valider au solveur avant de l'adopter) : placer la caisse hors de l'alignement de la crevasse, par exemple sur la rangée z=3. Le joueur devrait d'abord se servir d'elle comme frein (leçon du N4) pour se placer, puis la pousser dans la crevasse (leçon du N5).
   Effet attendu : une vraie déduction en deux temps sur le palier haut, au lieu d'une seule poussée évidente. Risque : plus de décisions fatales, à mesurer.

Verdict : À RÉVISER
(Le niveau est valide et se termine. Un correctif d'une case suffit pour le lotus 2 (reco 1). Le reste relève de l'amélioration, pas du blocage.)
```

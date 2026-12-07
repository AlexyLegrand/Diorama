# Diorama — Contexte du projet

## Le principe

**Diorama** est un jeu de réflexion en 3D voxel, écrit en C99 avec [raylib](https://www.raylib.com/).

Le joueur incarne **Sprout**, un petit personnage-pousse, qui explore de minuscules îles flottantes
au-dessus d'une mer de nuages. Chaque niveau est un **diorama** : une petite scène en blocs, vue
de l'extérieur comme une maquette posée sur une table. L'objectif est toujours le même :
**atteindre la graine dorée** placée quelque part dans le niveau.

Le défi ne vient pas de l'adresse mais de la réflexion : il faut comprendre comment
utiliser les éléments du décor (escaliers, échelles, caisses, manivelles, plateformes) pour
se frayer un chemin jusqu'à la graine.

## Boucle de jeu

1. **Écran titre** : Jouer (ou Continuer et Nouvelle partie quand une sauvegarde existe), Paramètres,
   Quitter, avec le logo 3D posé au-dessus de l'île. Nouvelle partie demande confirmation avant d'effacer.
2. **Carte du monde** : un diorama « hub » où Sprout marche librement entre les entrées de niveaux
   (dalles numérotées). Se placer sur une dalle et valider lance le niveau.
3. **Niveau** : résoudre le puzzle pour atteindre la graine dorée.
4. **Victoire** : Sprout fait son animation de victoire, la graine est collectée, le niveau est
   marqué comme terminé (dalle dorée sur la carte) et le niveau suivant est débloqué.
5. Menu de victoire : **Niveau suivant** (s'il en reste dans le monde) ou **Retour à la carte**.

À tout moment sur la carte ou dans un niveau, **Échap** ouvre le **menu pause** : Reprendre,
Recommencer (dans un niveau), Paramètres, puis Retour à la carte (niveau) ou Menu principal (carte).
6. Quand tous les niveaux d'un monde sont terminés, une **fusée** apparaît sur le portail de la carte :
   en validant dessus, Sprout monte dedans et décolle vers le monde suivant (animation et son synchronisés).

Les niveaux se débloquent dans l'ordre : le niveau *N* s'ouvre quand le niveau *N − 1* est terminé.
Les mondes aussi : un monde s'ouvre quand tous les niveaux du précédent sont terminés. On peut
revenir à tout moment au monde précédent par son portail.
Les transitions entre la carte et les niveaux se font par un fondu au noir.

## Les mécaniques

### Monde en grille

Tout le monde est une grille 3D de cellules (au maximum 12 de large × 10 de haut × 12 de profondeur). Sprout se déplace **case par case**,
dans les quatre directions. Il ne peut se tenir que sur une case vide posée sur un bloc
« marchable » (sol, caisse, plateforme). Il n'y a ni saut ni chute libre pour le joueur.

### Déplacement relatif à la caméra

Les touches de déplacement sont interprétées **par rapport à la caméra** : « avancer » envoie
Sprout vers le fond de l'écran, quelle que soit l'orientation de la scène. La caméra tourne
par crans de 45° et la direction est arrondie à l'axe de la grille le plus proche.

### Escaliers

Un escalier (`^ > v <`, orienté) permet de monter ou descendre d'un étage en une seule action,
en marchant dans le sens de la marche.

### Échelles

Une échelle (`n e s w`, collée à un mur) permet de grimper plusieurs étages d'un coup.
Sprout monte jusqu'en haut puis descend sur la case derrière le sommet. On peut aussi
redescendre une échelle en marchant vers elle depuis le haut.

### Caisses

Marcher contre une caisse la **pousse** d'une case, si la case derrière est libre.
Une caisse poussée dans le vide **tombe** jusqu'au premier support : elle sert ainsi
à combler un trou. Elle ne peut pas servir de marche, car Sprout ne monte que par un escalier ou une échelle.

### Manivelle et plateformes

Pousser contre une **manivelle** (`k`) la fait tourner. Cela fait **pivoter de 90°** toutes les
plateformes (`p`) du niveau autour de leur centre. C'est le moyen de construire un pont
ou de dégager un passage. La rotation est bloquée si Sprout se tient sur la plateforme
ou si une case d'arrivée est occupée.

### Glace (monde 2)

Sur la glace (`i`), Sprout **glisse en ligne droite** jusqu'à un obstacle (mur, caisse, rocher), jusqu'à la première
case qui n'est pas de la glace, ou jusqu'à la graine. Au bord du vide, il **s'arrête sans tomber**. Une glissade ne
prend jamais un escalier ou une échelle. Les lotus sont ramassés sur chaque case traversée. Une caisse poussée sur la
glace glisse aussi, et **tombe** si elle arrive au bord, ce qui permet de combler un trou.

### Graine dorée

La graine (`*`) est l'objectif. Il suffit de s'arrêter dessus pour terminer le niveau.

## Ce qui est disponible aujourd'hui

### Contenu

Les mondes sont listés dans `levels/worlds.txt`, un dossier par monde.

**Monde 1 « Prairie »** (tutoriel, une mécanique par niveau)

| Niveau | Mécanique principale |
|---|---|
| Niveau 1 | Échelles : une terrasse puis une tour ; lotus secret derrière un petit bloc (échelle cachée côté nord) |
| Niveau 2 | Escaliers et échelle : deux terrasses superposées, pilier à échelle avec un lotus au sommet |
| Niveau 3 | Caisse : combler le ravin pour faire un pont, puis échelle vers la terrasse de la graine |
| Niveau 4 | Manivelle : le pont mène d'abord à une corniche isolée (lotus), puis tourné, à l'île de la graine |

Chaque niveau du monde 1 contient 3 lotus. Les anciens niveaux du monde 1 sont gardés comme cas de test
des règles de déplacement dans `tests/levels/mechanics_*.txt`.

**Monde 2 « Banquise »** (glace, la difficulté monte ; cahier des charges `docs/specs/world-2-ice.md`)

| Niveau | Rôle | Idée |
|---|---|---|
| Niveau 1 | Introduire | Lac fermé : on glisse et on s'arrête contre un rocher |
| Niveau 2 | Introduire | Le bord du vide sert de frein |
| Niveau 3 | Développer | Labyrinthe de rochers, enchaîner trois glissades |
| Niveau 4 | Développer | Une caisse poussée sur la glace devient le frein |
| Niveau 5 | Twist | Une caisse tombe dans la crevasse et fait un pont |
| Niveau 6 | Combiner | Glace, escaliers et échelle sur trois hauteurs |
| Niveau 7 | Combiner | Glace et manivelle : la plateforme devient un mur |
| Niveau 8 | Final | Grand glacier à trois paliers |

Chaque niveau contient 3 lotus. Les brouillons « Ravins » ont été abandonnés.
Visuels propres au monde dans `assets/worlds/world_2/` (blocs enneigés, congères, sapins), repli sur ceux de la Prairie
si un fichier manque. Glace brillante, neige qui tombe, brume bleutée (lignes `fog`, `sun`, `snowfall` des `.sky`),
sons de glissade et pas dans la neige.

En plus des niveaux : une **carte** par monde, reliées par des portails, et une **scène de titre**.

### Visuel

- Modèles 3D `.glb` faits dans Blender : Sprout, blocs, caisse, escalier, échelle, manivelle, graine.
- Sprout est animé : marche, escalade, poussée, manivelle, victoire et attente (idle).
- Végétation décorative animée par le vent : arbres ronds et pins, buissons, fougères, herbe,
  fleurs, champignons, lierre, lianes.
- Décor de ciel propre à chaque niveau (fichier `.sky`) : mer de nuages, soleil, nuages,
  îles flottantes, arc-en-ciel, oiseaux.
- Éclairage et ombrage des blocs.
- Post-traitement (`src/render/postfx.c`) : la scène 3D passe par un shader qui applique l'**effet maquette**
  (*tilt-shift* : haut et bas de l'écran flous, bande centrale nette), un étalonnage (saturation, contraste,
  ombres légèrement froides et lumières chaudes) et un anticrénelage FXAA. Pas de flou sur l'écran titre
  pour garder le logo lisible. Le HUD et les menus restent nets.
- Fluidité : rotation douce de Sprout, départ progressif et ralenti en fin de marche, caméra qui suit Sprout,
  poussière aux pas et à l'atterrissage, léger écrasement à l'arrivée sur un autre étage.
- Sprout : élan avant le premier pas, demi-tour sur place, regarde autour de lui après 6 s d'attente,
  petit saut en haut des échelles ; une touche pressée juste avant la fin d'un pas est gardée en mémoire.
- Objets : rebond des caisses, reflet sur la manivelle, scintillement des lotus, plateforme `platform.glb`
  qui rebondit en se posant, stalactites sous les bords des blocs du monde 2.
- Graine dorée sur un socle (`assets/reward/seed_pedestal.glb`), plus grande, avec un rayon doré visible de loin.
- Falaises en strates sous les îles et ciel en dégradé, réglables par niveau (lignes `strata` et `sky` du `.sky`) :
  coucher de soleil orangé pour le monde 1, crépuscule rose-lilas pour le monde 2.
- Niveaux des mondes 1 et 2 reconstruits en tours de 3 à 7 étages ; cartes avec entrées sur des piliers.
- Logo 3D (`assets/logo/logo.glb`) posé au-dessus de l'île de l'écran titre, éclairé comme le décor.
- Fusée (`assets/rocket/rocket.glb`) animée avec feu et fumée pour voyager entre les mondes ;
  Sprout a une animation dédiée pour y monter et décoller.
- Jeu disponible en **français et en anglais** : tous les textes sont dans `src/core/i18n.c`, et les noms
  des mondes sont bilingues dans `levels/worlds.txt` (`Prairie|Meadow`).
- Police **Lilita One** (`assets/fonts/LilitaOne-Regular.ttf`, licence OFL dans `OFL.txt`) pour tous
  les textes, avec les accents français. Sans le fichier, le jeu reprend la police par défaut.

### Caméra

- Rotation autour du diorama par crans de 45° (flèches gauche et droite).
- Trois inclinaisons : rasante, 45° et vue de dessus (flèches haut et bas).
- Zoom à la molette de la souris.
- Cadrage automatique : le niveau remplit environ 70 % de l'écran (`FRAME_FILL`).
- Ressort sur les déplacements de caméra et légères secousses (atterrissage, caisse, victoire), désactivables.

### Audio

- `diorama_ambiance.wav` : musique de l'écran titre et des paramètres.
- `diorama_ambiance_version_longue.wav` : musique de la carte et des niveaux. Elle continue
  sans repartir de zéro entre la carte et les niveaux.
- Les musiques baissent en fondu pendant les transitions.
- Effets sonores (`assets/music/player`, `world`, `ui`) : pas (4 variantes tirées au hasard), échelle
  (un son par étage), début de poussée et frottement continu de la caisse, chute de caisse, manivelle et rotation continue des plateformes, butée contre un obstacle,
  victoire et graine récoltée, navigation et validation dans les menus, volume, touche assignée,
  entrée de niveau, niveau verrouillé, transition, recommencer, monde débloqué.
- Ambiance de vent en boucle, discrète, sur la carte et dans les niveaux.
- Pas encore utilisés : `push.mp3`, `seed_idle.mp3` (scintillement de la graine) et `bird.mp3` (oiseau).

### Menus et paramètres

- Menus utilisables au clavier, et à la souris (survol, clic, clic droit pour revenir dans les paramètres).
- Menu pause (Échap) sur la carte et dans les niveaux, avec accès aux paramètres sans quitter la partie.
- Écran titre : Continuer / Nouvelle partie (avec confirmation) quand une sauvegarde existe.
  Les menus titre et confirmation sont une colonne de pilules à gauche (`MENU_ANCHOR_LEFT`), l'île décalée à droite.
  Le menu pause affiche les lotus du niveau.
- Fenêtre redimensionnable, interface qui s'adapte à la taille de la fenêtre, anticrénelage (MSAA 4×)
  et icône de fenêtre (`assets/logo/icon.png`).
- Victoire : tampon « Bravo ! / Clear! » avec un court arrêt sur image, puis Niveau suivant ou Retour à la carte.
- Pas de titre permanent : à l'entrée d'une carte ou d'un niveau, une carte de titre (plaque crème à rubans, « Niveau N » + nom du monde) apparaît ~1,8 s puis s'efface.
- Aide des touches (jeu, carte, menus, paramètres) : touches dessinées sur une bande sombre ; une seule bande à la fois. Titres de la pause dans le même style.
- Carte : numéros des niveaux en pastilles (dorées si terminés), remontés s'ils se chevauchent.
- Le soleil du ciel est placé dans la vraie direction de la lumière des ombres.
- Transition en iris (cercle qui se ferme puis s'ouvre) à la place du fondu.
- Progression (niveaux terminés, monde en cours) sauvegardée dans `progress.dat`.
- Paramètres sauvegardés dans `settings.dat` : langue (français ou anglais), volume de la musique, volume des effets sonores, plein écran, affichage des FPS,
  souris activée ou non, secousses de caméra (version 6 du fichier), touches de déplacement et de recommencement modifiables
  (avec retour aux touches par défaut).

### Technique

- Compilation avec `make` sous Linux et sous Windows (MSYS2 UCRT64).
- Tests unitaires (`make test`) : déplacement, règles de la glace (`tests/levels/ice.txt`), solveur sur chaque niveau
  (les cases traversées en glissant comptent), et vérification que chaque monde a sa carte, ses portails et ses niveaux.
- Niveaux décrits en fichiers texte (voir le README), faciles à créer et à modifier.

## Limites actuelles et pistes

- 12 niveaux sur 2 mondes. Ajouter un niveau ou un monde ne demande que des fichiers (voir le README).
- La souris ne sert que dans les menus et pour le zoom : pas de clic sur la carte, ni de caméra à la souris.
- Pas d'annulation de coup : seul « recommencer le niveau » existe.

## Objectif actuel : le monde 1 au niveau d'un jeu professionnel

On reste sur **raylib**. Plutôt que de produire beaucoup de mondes moyens, on amène **le monde 1** au
niveau d'un jeu professionnel (« tranche verticale »), qui servira de référence pour tous les autres.
Tant que ces points ne sont pas résolus, on n'avance pas sur le reste du plan.

**Préalable : les outils pour travailler efficacement** (voir `tools/README.md`)
1. Piloter le jeu : lancer, envoyer des touches, capturer des images, pour tester et régler la fluidité.
2. Piloter Blender : export `.glb` propre et automatisé depuis les `.blend`.
3. Assets libres (CC0) : sources et suivi des licences (`assets/CREDITS.md`).
4. Références : dossier `docs/references/` (captures et notes de *Captain Toad*, conférences, analyses).

**Tranche verticale du monde 1 — réalisée**
- **Rendu** : occlusion ambiante calculée dans le shader à partir des blocs voisins, vraies ombres du soleil
  (carte d'ombres 2048), soleil de fin d'après-midi venant de la gauche de la caméra, lumière de contour, bloom,
  ciel à trois tons, brume sur le décor lointain. 60 FPS en plein écran (V-Sync activée).
- **Art** : grain procédural sur la terre et l'herbe des blocs, frange d'herbe générée dans Blender
  (`assets/vegetation/grass_fringe.glb`, script `tools/make_grass_fringe.py`) sur tous les bords à l'air libre,
  touffes d'herbe réparties automatiquement hors des cases utiles.
- **Polish** : icône de lotus qui saute au ramassage, menus qui apparaissent en glissant, carte de titre du
  niveau à l'entrée, carillon de ramassage synthétisé (`tools/make_chime.py`), oiseaux aléatoires, scintillement
  de la graine qui augmente à l'approche, zoom de la caméra à la victoire.
- **Level design** : éditeur de niveaux dans le jeu (F2), solveur automatique dans les tests (chaque graine,
  chaque lotus et chaque entrée de carte doivent être atteignables), 4 niveaux du monde 1 refaits.
- Lancement direct d'un niveau pour tester : `./diorama --level MONDE NIVEAU`.

**Idées gardées pour plus tard**
- Passer à Godot : écarté pour l'instant, à reconsidérer seulement si le rendu sous raylib bloque.
- Personnalisation de Sprout avec les lotus, arbre du lore avec les graines, ennemis et vies dans les
  prochains mondes, manette, builds et page itch.io, crédits, noms des niveaux.

## Plan de développement

Les prochaines étapes, dans l'ordre :

1. **Collectibles**
   - Un collectible que l'on peut placer plusieurs fois dans un niveau.
   - Le même modèle pour tous les mondes, avec une couleur différente selon le monde.
   - **Utilité retenue : personnaliser Sprout.** Les collectibles débloqueront des accessoires
     (chapeau, écharpe de couleur…). Les graines dorées serviront plus tard au lore du jeu : faire
     repousser le grand arbre (écran titre et scène de fin).
   - **Fait** :
     - placement dans les niveaux avec le caractère `o` (jusqu'à 32 par niveau), récolte en passant dessus ;
     - la sauvegarde retient chaque collectible récolté, compte les graines (`seeds`, une par niveau
       terminé) et les collectibles (`collectibles`) ; un collectible ne compte qu'une fois ;
     - comme dans *Captain Toad*, un collectible déjà récolté lors d'une partie précédente reste visible
       en transparent ;
     - HUD : dans un niveau, « ● récoltés / total » dans la couleur du monde ; sur la carte, le total
       de graines dorées et de collectibles.
   - **Le collectible est le lotus de cristal** (`assets/collectibles/crystal_lotus.glb`), animé (Idle en
     boucle, Collect au ramassage). Ses parties en cristal prennent la teinte du monde (vert, bleu, orange,
     violet, jaune, turquoise) ; le pollen et les feuilles gardent leurs couleurs. Un lotus déjà récupéré
     lors d'une partie précédente reste visible en transparent.
   - **HUD (inspiré de *Captain Toad*, d'après `assets/hud/hud_mockup.png`)** :
     - **dans un niveau**, en haut à gauche : portrait animé de Sprout (planches `sprout_portrait_idle_sheet.png`
       et `sprout_portrait_happy_sheet.png`, l'animation joyeuse se joue au ramassage d'un lotus et à la
       victoire) avec « ×3 » vies en doré ; en dessous, une icône par lotus du niveau, en silhouette
       (`crystal_lotus_icon_empty.png`) tant qu'il n'est pas récupéré, en cristal (`crystal_lotus_icon.png`,
       recolorée selon le monde) une fois récupéré. Le titre du niveau est en haut au centre ;
     - **sur la carte du monde**, sous le nom du monde : le total de graines dorées et de lotus.
   - Sur la carte, la graine dorée utilise l'icône `assets/hud/golden_seed_icon.png`.
   - Son de ramassage : `assets/music/world/collectible.wav`, synthétisé par `tools/make_chime.py`, joué à chaque
     lotus ramassé (`SFX_COLLECTIBLE`).
   - Reste à faire : l'utilisation des compteurs (personnalisation de Sprout, arbre).
   - **Vies** : 3 vies à chaque entrée dans un niveau ; `game_lose_life()` en retire une, et à 0 le
     niveau recommence (pas de *game over*). Rien ne fait encore perdre de vie : les ennemis arriveront
     dans les prochains mondes.
2. **Monde 2 « Banquise »** : fait (glace, 8 niveaux, carte, assets, neige, sons). À ajuster après les retours
   de jeu d'Alexy.
3. **Donner un sens aux collectibles** : personnalisation de Sprout avec les lotus, grand arbre avec les graines.
4. **Finition produit** : option de qualité graphique, éditeur et `--level` réservés au développement,
   accessibilité, vrai modèle de plateforme, fusée réexportée.
5. **Distribution** : builds Windows et Linux, page itch.io, écran de crédits, tests automatiques à chaque push.
6. **Manette** : jouer et naviguer dans les menus à la manette.
7. **Mondes 3 à 6**, même recette que la Banquise ; ennemis et perte de vies ; scène de fin.

Reporté à plus tard : écran de crédits (le jeu n'est pas encore partagé), noms des niveaux,
sons non utilisés (`push.mp3`, `seed_idle.mp3`, `bird.mp3`).

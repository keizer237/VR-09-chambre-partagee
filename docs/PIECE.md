# La pièce : la chambre partagée de deux enfants

Chambre de **7,00 m × 4,00 m**, plafond à **2,90 m**, dans laquelle deux enfants
partagent la place au sol. C'est la pièce que l'application reconstruit à
l'échelle 1 : un mètre dans la scène = un mètre dans la chambre.

## La personne servie

Personne servie : le petit frère de Mardochée, 12 ans, 1,47 m (hauteur des yeux ≈ 1,35 m).
Usage : cette chambre virtuelle lui sert à essayer un réaménagement (placer le
lit superposé, le bureau et l'armoire) avant de déplacer les meubles chez elle,
et à voir la place que prend chaque meuble une fois sa porte ou son tiroir ouvert.

## Le plan coté

Cotes relevées au mètre ruban, en centimètres. Elles sont recopiées à
l'identique dans `src/piece/PieceDimensions.h` (en mètres).

| Cote | Mesure (cm) |
| --- | --- |
| longueur du sol (axe X) | 700 |
| largeur du sol (axe Z) | 400 |
| hauteur sous plafond | 290 |
| largeur de la porte | 90 |
| hauteur de la porte | 210 |
| largeur de la fenêtre | 100 |
| hauteur de la fenêtre | 100 |
| hauteur du bas de la fenêtre (appui) | 100 |
| distance du bord de la porte au coin du mur est | *à mesurer* |
| distance du bord de la fenêtre au coin du mur nord | *à mesurer* |

Dix cotes sont listées ; les deux dernières (positions de la porte et de la
fenêtre le long de leur mur) restent à confirmer au mètre ruban. En attendant,
la géométrie place la porte au milieu du mur sud (`PORTE_CENTRE_X = 2,00 m`)
et la fenêtre au milieu du mur est (`FENETRE_CENTRE_Z = 0,00 m`).

## Les photos

Les fichiers lourds vont dans la release du dépôt, pas dans l'historique Git ;
les vignettes (petit format) peuvent être citées ici.

Captures du simulateur :

- `vr09_oeil_gauche.png` – ce que voit l'œil gauche.
- `vr09_oeil_droit.png` – ce que voit l'œil droit.

Photos de la vraie chambre (à prendre par l'équipe, fichiers lourds dans la
release) :

1. la pièce depuis la porte, en entier ;
2. le mur de la fenêtre ;
3. le mur de la porte ;
4. un détail avec le mètre ruban en place, sur une cote du tableau.

## Vérifier l'échelle dans le simulateur

Une règle verticale d'un mètre, en dix segments de 10 cm alternés jaune et
noir, est posée dans le coin nord-ouest de la pièce (visible à gauche en
entrant). Elle sert d'étalon : un segment doit faire 10 cm, la règle entière
1 m. La pièce est juste si l'on retrouve les cotes du tableau à 2 cm près.

## Les meubles (assets/models)

Les meubles sont importés depuis des fichiers glTF (`.glb`, textures
embarquées) placés dans `assets/models/`. Dimensions relevées dans le
simulateur (largeur × hauteur × profondeur, en mètres) et position de leur
pied au sol (coordonnées monde X, Z ; Y = 0 = sol).

| Meuble | Fichier | Dimensions (m) | Position (X, Z) (m) |
| --- | --- | --- | --- |
| Lit superposé | `bed_bunk.glb` | 1,62 × 0,98 × 1,89 | (−2,20, −1,00) |
| Armoire | `wardrobe.glb` | 1,80 × 2,25 × 0,65 | (2,00, −1,68) |
| Bureau | `desk.glb` | 0,73 × 0,38 × 0,39 | (−2,20, 1,80) |
| Bureau | `desk.glb` | 0,73 × 0,38 × 0,39 | (−1,47, 1,80) |
| Chaise de bureau | `chair_desk.glb` | 0,33 × 0,61 × 0,31 | (−2,20, 1,30) |
| Chaise de bureau | `chair_desk.glb` | 0,33 × 0,61 × 0,31 | (−1,47, 1,30) |
| Bibliothèque | `bookcase.glb` | 0,40 × 0,88 × 0,25 | (2,80, −1,20) |
| Lampe sur pied | `lamp.glb` | 0,12 × 0,86 × 0,12 | (0,00, 0,00) |

Les modèles viennent du kit Kenney (Furniture Kit) et d'un pack « bedroom
furniture » libre ; leur licence est jointe dans `docs/` si nécessaire. Ils
ne sont pas versionnés dans Git avec le kit (le kit reste sur la machine) ;
les `.glb` sont versionnés avec le projet.

## Le code

- `src/piece/PieceDimensions.h` : toutes les cotes, en mètres, en un seul endroit.
- `src/piece/Chambre.*` : sol, plafond, quatre murs, ouverture de la porte et
  de la fenêtre, battant, carreau, règle d'un mètre.
- `src/piece/CameraVR.*` : la tête, son orientation, et les deux yeux
  (écart interpupillaire réglable, projection propre à chaque œil).
- `src/piece/Collision.*` : la tête reste dans la pièce.
- `src/main.cpp` : la fenêtre, le rendu des deux yeux côte à côte, les
  commandes et la mesure du temps d'image.

## Jalon 2 – meubles dans la chambre

La chambre est maintenant meublée : lit superposé, armoire, deux bureaux,
deux chaises, bibliothèque et lampe. Les dimensions et positions sont dans
le tableau ci-dessus. La caméra se pilote aux flèches pour regarder tout
autour et WASD pour se déplacer. Les captures `vr09_oeil_gauche.png` et
`vr09_oeil_droit.png` ont été reprises avec les meubles en place.

## Interactions (jalon 3)

- Déplacement à la taille d'une personne normale (hauteur des yeux 1,65 m).
- Saisie et pose d'un meuble avec la touche G, annulation avec R.
- Porte de la chambre articulée (touche O) avec détection de collision.
- Sol partagé en deux zones, une par enfant.
- Deux arrangements enregistrables (touches 1 et 2) et restaurables (3 et 4),
  surface libre affichée avec C.

## Ce qui viendra ensuite (semaines 2 et 3)

Les meubles (lit superposé, armoire, bureau), puis les objets articulés
(portes, tiroirs, porte de la chambre) avec leur débattement réel et la
détection de ce qu'ils gênent. La porte et la fenêtre sont déjà de vraies
ouvertures dans les murs, pas des panneaux plaqués : c'est ce qui permettra de
les animer sans refaire la géométrie.

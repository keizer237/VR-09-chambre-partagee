# VR-09 – Chambre partagée

Projet VR de la chambre partagée entre deux enfants.

## Kit utilisé

**R3D 1.1.0** (construit le 2026-12-11).

Le kit est dans `Kits/R3D/` sur la machine de construction ; il n'est pas versionné
(voir `.gitignore`). Seul ce kit est nécessaire : il fournit `user3d()` et les modules
NKRHI, NKRenderer, NKAudio, etc.

## Construire et lancer

Dans NKCode, ouvrez ce dossier puis :

- **Construire** : Ctrl+B
- **Démarrer** : Ctrl+R

Lancez le programme depuis la racine du dépôt : NKRenderer lit ses nuanceurs dans
`Resources/NKRenderer/Shaders`, relativement au dossier courant. La construction les
y copie depuis le kit.

Variables d'environnement :
- `VR09_VIEW=1..4` : capture depuis un des quatre angles.
- `VR09_EXIT=N` : quitte après N images.
- `VR09_SHOT=N` : capture l'image N.

## Commandes

- `WASD` / flèches : déplacer.
- Souris (bouton gauche ou droit) : regarder.
- `G` : saisir / poser le meuble visé.
- `R` : annuler la prise en cours.
- `Tab` : sélectionner un meuble (visé ou suivant dans la liste).
- `I` / `J` / `K` / `L` : déplacer le meuble sélectionné.
- `Z` / `X` : faire tourner le meuble sélectionné sur l'axe Z.
- `Retour arrière` : annuler la sélection.
- `O` : ouvrir / fermer la porte de la chambre.
- `T` : ouvrir / fermer les tiroirs des bureaux.
- `F` ou `U` : faire glisser la fenêtre coulissante (mur est).
- `1` / `2` : enregistrer l'arrangement actuel (fente 1 / 2).
- `3` / `4` : restaurer un arrangement enregistré.
- `C` : afficher la surface libre.
- `Q` / `E` : roulis de la tête.
- `+` / `-` : écart interpupillaire.
- `Échap` : quitter.
- Manette (filaire ou sans fil) : stick gauche déplacer, stick droit regarder,
  `A` saisir/poser, `B` annuler, `X` porte, `Y` surface libre, `LB`/`RB`
  sélectionner un meuble.

## Fonctionnement

- La caméra est à hauteur d'yeux d'une personne de taille normale (1,65 m).
- Le joueur ne traverse pas les murs ni les meubles.
- Les meubles ne sortent pas de la pièce et ne se chevauchent pas ; la pose
  est refusée si elle est invalide (le meuble revient à sa place).
- La porte de la chambre tourne sur ses gonds ; si elle heurte un meuble,
  elle s'affiche en rouge.
- Les tiroirs des deux bureaux coulissent ; s'ils heurtent un meuble, ils
  s'affichent en rouge.
- La fenêtre coulissante (mur est) glisse horizontalement ; si elle heurte
  un meuble, elle s'affiche en rouge.
- Les meubles importés conservent leurs matériaux et textures d'origine
  (lit superposé, armoire, bureaux, chaises, bibliothèque, lampe).
- Un panneau lisible est placé sur le mur (texte 3D).
- Un son de bienvenue est joué au démarrage.
- Le sol est partagé en deux zones colorées, une par enfant.
- Deux arrangements peuvent être enregistrés et comparés par leur surface libre.

## Organisation

```
Chambre.jenga        Le projet (workspace ChambreWks, cible VR-09)
src/main.cpp         Point d'entrée
src/piece/           Mon code (la pièce, les meubles, la caméra, les collisions)
docs/PIECE.md        Description de la pièce
MESURES.md           Cotes mesurées par l'équipe
EQUIPE.md            Membres de l'équipe
journal/             Journal de bord
Kits/R3D/            Kit du cours (non versionné)
```

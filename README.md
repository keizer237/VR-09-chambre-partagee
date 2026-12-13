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

# Jalon 3 - VR-09 « La chambre partagée de deux enfants »

Semaine S3 : du lundi 14 au dimanche 20 décembre 2026. Objectif : **le panneau lisible et le son placé**.

## Ce qui est livré

| Livrable | Fichiers | Vérification |
|---|---|---|
| Son placé | `son/son_math.h`, `son/son_place.h`, `son/test_son.cpp` | `test_son` : 9 vérifications passées |
| Panneau lisible | `panneau/panneau.h`, `panneau/police5x7.h`, `panneau/test_panneau.cpp` | `test_panneau` : 9 vérifications passées |
| Texture du panneau | `docs/panneau_texture.png` | rendu par `rendre_panneau` (voir limite plus bas) |

## Le son placé

- Moteur : **NKAudio 1.0.0** (kit construit le 2026-11-07 23:04, Jenga 2.10.2, cible Debug/Release-Windows).
- Rendu binaural : `AudioEngineConfig::enableHrtf = true` puis `GenerateSyntheticHrtf()` (modèle sphérique ITD/ILD, aucun fichier `.nkhrtf` à livrer).
- Chaque objet sonore est une voix 3D (`AudioSource3D` : `positional`, `useHrtf`, atténuation `INVERSE`, `minDistance` 1 m, `maxDistance` 12 m, supérieure à la diagonale de la chambre).
- À chaque image : `SetListenerPosition` + `SetListenerOrientation` avec la pose de la tête (milieu des deux yeux). C'est ce qui fait tourner le son avec la tête.
- Quand un objet est déplacé (S2), `SetSourcePosition` fait suivre le son.
- Sons synthétisés (`AudioGenerator`), donc rien à copier dans le paquet : grincement de porte (chirp 180 → 520 Hz), tiroir (bruit rose), balise (sinus 440 Hz).
- `son_math.h` donne la référence mathématique (gains gauche/droite, puissance constante) testée sans carte son.

## Le panneau lisible

- Taille d'un caractère fixée par son **angle** : 1,5° de hauteur, soit `h = 2 · d · tan(θ/2)` = 5,2 cm à 2 m ; panneau posé à 1,8 m.
- Texte clair (245) sur fond sombre (16, 20, 28) : contraste WCAG calculé ≥ 7.
- 5 lignes maximum : dimensions de la pièce, surface au sol, collisions, temps d'image.
- Panneau posé une fois devant la tête, à hauteur des yeux − 0,1 m, face à elle, puis **fixe dans la pièce** (jamais collé à la tête).

## À compléter par chaque membre (ne pas laisser vide)

- [ ] Capture d'écran du panneau **dans le simulateur** : `docs/capture_panneau_<matricule>.png`
- [ ] Panneau lu depuis la position de départ ? Oui / Non : ______
- [ ] Son entendu à gauche / à droite quand la tête tourne ? Oui / Non : ______
- [ ] Temps d'image avec le son actif, mesuré sur ma machine : ______ ms (machine : ______)
- [ ] Ma part du jalon (ce que j'ai écrit moi-même) : ______

## Limites connues (honnêtes)

- Le code n'a pas été exécuté dans le simulateur ni avec la carte son : les tests couvrent la mathématique et la mise en page. `son_place.h` a été vérifié en syntaxe contre les en-têtes NKAudio réels.
- La texture du panneau est un tableau de pixels RGBA : il reste à la charger comme texture NKRenderer (kit du 2026-11-07 23:05) et à l'afficher sur un quad avec les quatre coins de `PosePanneau::coin(i)`. Cet affichage n'est pas encore branché : l'API de dessin de NKRenderer n'a pas été lue.
- La police 5x7 n'a ni minuscules ni accents (affichés en majuscules, accents retirés).
- HRTF synthétique : moins précis qu'un jeu mesuré, mais immédiat.

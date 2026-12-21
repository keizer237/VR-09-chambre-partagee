# Mesures – VR-09 Chambre partagée

## La pièce (cotes, en mètres)

| Élément | Valeur |
| --- | --- |
| Longueur | 7,00 m |
| Largeur | 4,00 m |
| Hauteur sous plafond | 2,90 m |

## Ouvertures

| Élément | Valeur |
| --- | --- |
| Largeur de porte | 0,90 m |
| Hauteur de porte | 2,10 m |
| Largeur de fenêtre | 1,00 m |
| Hauteur d'appui de fenêtre | 1,00 m |

Ces valeurs sont aussi codées dans `src/piece/PieceDimensions.h`.

## Temps d'image (jalon 1)

Mesure réelle sur la machine de chaque membre, via le programme
(`src/main.cpp` : `std::chrono` autour de la boucle de rendu, moyenne
imprimée en fin d'exécution). Lancer avec `VR09_EXIT=200` pour une
mesure automatique.

| Membre | Machine | Méthode | Date | Temps d'image moyen |
| --- | --- | --- | --- | --- |
| Mardochée | Windows 11, NVIDIA GeForce RTX 5060 Laptop GPU, Vulkan, vsync | Programme VR-09, 2 yeux côte à côte, chambre vide, 200 images | 13/12/2026 | ~26 ms (26,20 ms) |
| Aurore | (à compléter par Aurore sur sa machine) | idem |  |  |

> Une mesure se prend vraiment, sur sa propre machine : une mesure
> inventée ou recopiée vaut zéro.

## Temps d'image (jalon 2)

Même mesure qu'au jalon 1, mais avec les meubles en place (8 meubles glTF).

| Membre | Machine | Date | Temps d'image moyen |
| --- | --- | --- | --- |
| Mardochée | Windows 11, NVIDIA GeForce RTX 5060 Laptop GPU, Vulkan, vsync | 13/12/2026 | ~24 ms (24,38 ms, 30 images) |

## Prédiction de pose (jalon final)

La prédiction de pose s'active et se désactive avec la touche `P`. Le temps
d'image est mesuré dans les deux cas (imprimé en fin d'exécution avec
`VR09_EXIT=N`). Mesure à compléter sur la machine de chaque membre :

| Membre | Machine | Prédiction active | Prédiction inactive | Date |
| --- | --- | --- | --- | --- |
| Mardochée | Windows 11, NVIDIA GeForce RTX 5060 Laptop GPU, Vulkan, vsync | à mesurer | à mesurer |  |
| Aurore | (à compléter) | à mesurer | à mesurer |  |

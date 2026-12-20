# Brancher le jalon 3 dans la boucle VR

```cpp
#include "son/son_place.h"
#include "panneau/panneau.h"
using namespace rihen;

// --- Démarrage (une fois) ---
SonPlace son;
son.Init();
son.Declarer("porte_armoire", {3.0f, 1.0f, -2.0f}, SonPlace::SonGrincement());
son.Declarer("tiroir_bureau", {-2.0f, 0.7f, -3.0f}, SonPlace::SonTiroir());
son.Declarer("balise", {0.0f, 1.2f, -3.0f}, SonPlace::SonBalise());

InfosChambre infos;                       // 7 x 4 x 2,90 m
StylePanneau style;
Texture tex = rendre_panneau(lignes_chambre(infos), style);
PosePanneau pose = poser_panneau(poseTete, tex, style.pixelsParPoint);
// -> charger tex.rgba (tex.largeur x tex.hauteur) comme texture NKRenderer
// -> dessiner un quad avec pose.coin(0..3)

// --- Chaque image ---
son.MettreAJourTete(poseTete);            // PoseTete : pos, avant, haut (milieu des deux yeux)
// infos.ms_image = <temps d'image mesuré>; re-rendre le panneau ~1 fois par seconde seulement

// --- Événements ---
son.Declencher("porte_armoire");          // quand la porte s'ouvre
son.Declencher("balise", true);           // balise en boucle pour tester le placement

// --- Arrêt ---
son.Arreter();
```

## Édition de liens (deux kits Jenga)

- NKAudio 1.0.0, construit le 2026-11-07 23:04 (Jenga 2.10.2).
- NKRenderer 1.0.0, construit le 2026-11-07 23:05 (Jenga 2.10.2).
- Cibles des deux kits : **Debug-Windows** et **Release-Windows**, clang, **libc++**, bibliothèques statiques. Le projet doit être compilé avec la même chaîne.

Dans le `.jenga` du workspace (noms d'après les en-têtes des deux kits) :

```python
loadkit("NKAudio")      # ou loadkit("D:/chemin/vers/NKAudio")
loadkit("NKRenderer")   # ou loadkit("D:/chemin/vers/NKRenderer")
# dans le projet de la chambre :
usenkaudio()
usenkrenderer()
```

Points d'attention :
- `usenkrenderer()` copie lui-même `Resources/NKRenderer/Shaders` à côté de l'exécutable après chaque construction. Un dossier `Resources/` resté dans le dossier courant passe en premier : supprimez-le s'il vient d'un ancien kit, sinon image noire ou erreur de nuanceur.
- Le kit NKRenderer réclame `vulkan-1.lib` (fournie dans le kit) et `vulkan-1.dll` à l'exécution (installée par les pilotes graphiques).
- Les deux kits contiennent les mêmes modules de base (NKCore, NKMath, NKContainers...). Si l'éditeur de liens signale des symboles en double, ne liez qu'une seule copie de chaque archive : à vérifier à la première construction.
- N'incluez aucun `.jenga` du projet d'origine.

Tests sans moteur : `g++ -std=c++17 son/test_son.cpp -o test_son && ./test_son` (idem `panneau/test_panneau.cpp`).

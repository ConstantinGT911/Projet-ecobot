# EcoBots 2D — Protection d'une réserve naturelle

Simulation en langage C (Windows) disponible en **mode console Windows** (par défaut / secours) et en **mode graphique 2D style cartoon (raylib)**, partageant le même moteur de simulation pur : un drone de surveillance détecte les déchets sur une carte naturelle (forêts, falaises/rochers, plans d'eau, centres de collecte, stations de recharge, maison de techniciens), et une **flotte coopérative de 3 robots** aux capacités identiques les collecte puis les dépose au centre.

## Architecture modulaire

- [src/simulation.h](src/simulation.h) / [src/simulation.c](src/simulation.c) : moteur de simulation pur (aucun affichage ni saisie clavier, inchangé entre les deux interfaces). Gère la carte, les biomes, le drone (manuel et patrouille autonome), la flotte de robots, la réservation coopérative sans doublon, le BFS avec évitement d'obstacles/collisions, la batterie et les secours techniciens.
- [src/affichage.h](src/affichage.h) / [src/affichage.c](src/affichage.c) : interface **console Windows** (`<conio.h>`, `<windows.h>`), mode par défaut / secours.
- [src/affichage_raylib.h](src/affichage_raylib.h) / [src/affichage_raylib.c](src/affichage_raylib.c) : interface **2D style cartoon raylib** (dessin 100 % vectoriel/procédural, sans asset externe obligatoire). Lit `const Simulation *` en lecture seule et renvoie des actions abstraites `ActionRaylib` à `main.c`. Le header n'inclut pas `<raylib.h>` afin d'éviter tout conflit avec `<windows.h>`.
- [src/main.c](src/main.c) : point d'entrée commun gérant `--console`, `--2d`, ou le menu de choix au démarrage (si compilé avec `-DECOBOTS_WITH_RAYLIB`), ainsi que la cadence logique partagée (`1 tick / 100 ms`).
- [tests/test_simulation.c](tests/test_simulation.c) : tests unitaires du moteur seul.

## Rendu 2D cartoon (raylib)

- Contours sombres nets et palette vive cel-shaded sans asset externe.
- **Réserve** : sol vert nuancé (touffes d'herbe, petites fleurs), chemins sableux autour des infrastructures, forêts (`DECOR_FORET`), falaises/rochers (`DECOR_ROCHER`) et plans d'eau animés (`DECOR_EAU`).
- **Entités** :
  - Drone avec **halo radar 3×3** (case courante + 8 voisines), hélices animées et ombre au sol.
  - Flotte de 3 robots orientés (chenilles, visière, pince frontale), badge numéroté (`R1`/`R2`/`R3`), déchet transporté visible, liens pointillés vers la cible réservée et barre de batterie.
  - Déchets distincts par forme et couleur (Plastique rouge, Verre cyan, Métal doré), badge du robot réservataire, silhouette `?` si non détectés.
  - Centres de collecte (`C`), stations de recharge (éclair animé), maison des techniciens (fumée) et technicien marcheur relié par un câble jaune en dépannage.
- **HUD compact** : mode (Manuel / Automatique), score, or, collectés/restants, détectés/réservés, collisions évitées, cartes drone/flotte/technicien, légende graphique et boutique interactive (`B`).

## Commandes

- **Globales** : `M` (basculer Manuel ↔ Automatique), `B` (Boutique hors-plateau), `X` / `Échap` (Quitter)
- **Mode manuel** :
  - `Z`, `Q`, `S`, `D` (ou `WASD` en raylib) : Drone (détection 3×3)
  - `TAB` ou `1` / `2` / `3` (ou clic sur le robot/sa carte en raylib) : Sélectionner le robot actif
  - Flèches directionnelles : Déplacer le robot actif
  - `Espace` : Collecter / Déposer

## Compilation et lancement (Windows / MinGW)

### 1. Exécutable 2D Cartoon (raylib + mode console intégré)
```powershell
New-Item -ItemType Directory -Force build | Out-Null
gcc -Wall -Wextra -Werror -DECOBOTS_WITH_RAYLIB src/main.c src/simulation.c src/affichage.c src/affichage_raylib.c -lraylib -lopengl32 -lgdi32 -lwinmm -o build\ecobots_2d.exe
```
Lancement :
```powershell
.\build\ecobots_2d.exe --2d       # ouvre directement le mode 2D cartoon
.\build\ecobots_2d.exe --console  # force le mode console Windows
.\build\ecobots_2d.exe            # menu de choix au démarrage
```

### 2. Exécutable Console seul (sans raylib)
```powershell
gcc -Wall -Wextra -Werror src/main.c src/simulation.c src/affichage.c -o ecobots.exe
```

### 3. Tests unitaires (moteur seul)
```powershell
gcc -Wall -Wextra -Werror tests/test_simulation.c src/simulation.c -o test_simulation.exe
.\test_simulation.exe
```

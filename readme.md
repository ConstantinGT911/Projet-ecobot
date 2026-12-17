# EcoBots

Simulation en C : un drone survole la reserve et detecte les dechets (zone 3x3),
un robot les ramasse et les rapporte a un centre de collecte.

## Organisation du code

| Fichier | Role |
|---|---|
| `src/simulation.c/.h` | Moteur : donnees et regles (aucun affichage, aucune saisie) |
| `src/affichage.h` | Interface de l'IHM, commune aux deux affichages |
| `src/affichage.c` | IHM console (mode obligatoire, Windows + `conio.h`) |
| `src/affichage_raylib.c` | IHM graphique 2D style cartoon (raylib, mode en plus) |
| `src/main.c` | Boucle principale, identique pour les deux IHM |
| `tests/test_simulation.c` | Tests du moteur sans affichage |

On compile `main.c` + `simulation.c` avec **une** des deux IHM : changer d'affichage
ne demande aucune modification du moteur (exigence de separation du sujet).

Les structures sont pretes pour plusieurs robots (`robots[MAX_ROBOTS]`, `robot_actif`)
et pour un mode global manuel/automatique (`mode`). Pour ajouter un robot, ajouter
un `R` dans la carte au debut de `simulation.c`.

## Compilation

Mode console :
```
gcc -Wall -std=c99 src/main.c src/simulation.c src/affichage.c -o ecobots.exe
```

Mode graphique (installer raylib pour Windows : https://www.raylib.com, l'installeur
fournit w64devkit avec gcc et raylib deja configures) :
```
gcc -Wall -std=c99 src/main.c src/simulation.c src/affichage_raylib.c -o ecobots_gui.exe -lraylib -lopengl32 -lgdi32 -lwinmm
```

Tests : `gcc -Isrc tests/test_simulation.c src/simulation.c -o test_simulation.exe`

Ou avec `make console`, `make graphique`, `make tests`.

## Commandes

| Touche | Action |
|---|---|
| Z Q S D | deplacer le drone |
| Fleches | deplacer le robot actif |
| Espace | ramasser un dechet detecte / deposer au centre |
| Tab | robot suivant |
| X ou Echap | quitter |

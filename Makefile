# EcoBots - compilation
#   make console    -> ecobots.exe     (mode console, obligatoire, Windows)
#   make graphique  -> ecobots_gui.exe (mode 2D raylib, optionnel)
#   make tests      -> tests du module simulation
CC      = gcc
CFLAGS  = -Wall -Wextra -std=c99 -Isrc
COMMUN  = src/main.c src/simulation.c
RAYLIB_LIBS = -lraylib -lopengl32 -lgdi32 -lwinmm

console:
	$(CC) $(CFLAGS) $(COMMUN) src/affichage.c -o ecobots.exe

graphique:
	$(CC) $(CFLAGS) $(COMMUN) src/affichage_raylib.c -o ecobots_gui.exe $(RAYLIB_LIBS)

tests:
	$(CC) $(CFLAGS) tests/test_simulation.c src/simulation.c -o test_simulation.exe
	./test_simulation.exe

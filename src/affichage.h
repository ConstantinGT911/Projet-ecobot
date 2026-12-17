#ifndef AFFICHAGE_H
#define AFFICHAGE_H

#include "simulation.h"

/* =====================================================================
   Module AFFICHAGE (IHM) : tout ce qui touche a l'ecran et au clavier.
   Deux implementations de la meme interface :
     - affichage.c         : mode console (obligatoire, Windows + conio.h)
     - affichage_raylib.c  : mode graphique 2D (raylib, optionnel)
   On compile l'une OU l'autre avec simulation.c et main.c.
   ===================================================================== */

#define DUREE_TOUR_MS  100   /* duree d'un tour de simulation */

void     ihm_initialiser(void);
void     ihm_afficher(const Simulation *s);   /* dessine puis attend un tour */
Commande ihm_lire_commande(void);             /* non bloquant                */
void     ihm_afficher_fin(const Simulation *s);
void     ihm_fermer(void);

#endif

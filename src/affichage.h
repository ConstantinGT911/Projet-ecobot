#ifndef AFFICHAGE_H
#define AFFICHAGE_H

#include "simulation.h"

/* Codes spéciaux renvoyés par lire_touche() */
#define FLECHE_HAUT    1
#define FLECHE_BAS     2
#define FLECHE_GAUCHE  3
#define FLECHE_DROITE  4
#define TOUCHE_TAB     9

void initialiser_console(void);
void restaurer_console(void);
void effacer_ecran(void);

/* Renvoie 1 pour démarrer (remplit mode_batterie et mode_pilotage), 0 pour quitter */
int  afficher_menu_demarrage(int *mode_batterie, int *mode_pilotage);

void afficher_reserve(const Simulation *s);
void afficher_infos(const Simulation *s);
void afficher_boutique_console(Simulation *s);
void afficher_bilan_final(const Simulation *s);
char lire_touche(void);   /* non bloquant : renvoie 0 si aucune touche */

#endif

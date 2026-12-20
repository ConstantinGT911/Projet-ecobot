#ifndef AFFICHAGE_RAYLIB_H
#define AFFICHAGE_RAYLIB_H

#include "simulation.h"

/*
 * Module graphique 2D style cartoon (raylib).
 * Ce header n'inclut volontairement pas <raylib.h> afin d'éviter tout conflit
 * de symboles avec <windows.h> (CloseWindow, DrawText, ShowCursor, etc.)
 * dans main.c. Toutes les fonctions de rendu reçoivent const Simulation *
 * en lecture seule : aucune règle métier n'est modifiée ici.
 */

/* Types d'actions utilisateur renvoyées par le module IHM vers main.c */
typedef enum {
    RL_ACT_AUCUNE = 0,
    RL_ACT_QUITTER,
    RL_ACT_BASCULER_MODE,
    RL_ACT_OUVRIR_FERMER_BOUTIQUE,
    RL_ACT_DRONE_DEPL,
    RL_ACT_ROBOT_DEPL,
    RL_ACT_ROBOT_ACTION,
    RL_ACT_ROBOT_SUIVANT,
    RL_ACT_ROBOT_CHOIX,
    RL_ACT_BOUTIQUE_AMELIO,
    RL_ACT_BOUTIQUE_SKIN_DRONE,
    RL_ACT_BOUTIQUE_SKIN_ROBOT
} TypeActionRaylib;

/* Commande abstraite retournée à la boucle principale */
typedef struct {
    TypeActionRaylib type;
    int dx;
    int dy;
    int valeur;
} ActionRaylib;

/* État purement visuel (interpolation fluide, orientation, animation) */
typedef struct {
    float drone_x;
    float drone_y;
    float robot_x[NB_ROBOTS];
    float robot_y[NB_ROBOTS];
    float robot_angle[NB_ROBOTS];   /* orientation en degrés (0=droite, 90=bas, ...) */
    float tech_x;
    float tech_y;
    float temps;
    int   initialise;
    int   boutique_ouverte;
    int   bilan_ouvert;
} EtatRenduRaylib;

/* Cycle de vie de la fenêtre 2D raylib */
void raylib_initialiser(EtatRenduRaylib *etat);
void raylib_fermer(void);
int  raylib_doit_fermer(void);
float raylib_delta_temps(void);

/* Menu de démarrage graphique (renvoie 1 pour démarrer, 0 pour quitter) */
int  raylib_afficher_menu_demarrage(int *mode_batterie, int *mode_pilotage);

/* Lecture des entrées clavier/boutique (n'altère jamais Simulation) */
ActionRaylib raylib_lire_action(const Simulation *s, EtatRenduRaylib *etat);

/* Mise à jour des animations purement visuelles et rendu cartoon 2D */
void raylib_synchroniser_visuel(EtatRenduRaylib *etat, const Simulation *s, float dt);
void raylib_dessiner_frame(const Simulation *s, const EtatRenduRaylib *etat);

/* Écran de bilan final (attend une touche ou clic pour fermer) */
void raylib_afficher_bilan_final(const Simulation *s, EtatRenduRaylib *etat);

#endif

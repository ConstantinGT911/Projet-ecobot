#ifndef SIMULATION_H
#define SIMULATION_H

/* =====================================================================
   Module SIMULATION : toutes les donnees et les regles de la reserve.
   Aucun affichage, aucune saisie clavier ici : l'IHM (console ou
   graphique) ne fait que lire la structure Simulation et envoyer des
   Commande. On peut donc changer d'IHM sans toucher a ce module.
   ===================================================================== */

/* ===== Constantes ===== */
#define LARGEUR             30
#define HAUTEUR             15
#define MAX_DECHETS         60
#define MAX_ROBOTS          4    /* pret pour plusieurs robots          */
#define DELAI               50   /* nb de tours entre deux apparitions  */
#define NB_DECHETS_DEPART   5    /* dechets poses au lancement          */

/* Contenu d'une case de la grille */
#define LIBRE        0
#define OBSTACLE     1
#define CENTRE       2
#define DECHET       3

/* Nature du terrain (sert a distinguer les obstacles : foret, eau...) */
#define TERRAIN_HERBE    0
#define TERRAIN_FORET    1
#define TERRAIN_EAU      2
#define TERRAIN_ROCHER   3

/* Mode de pilotage, commun a tous les robots */
#define MODE_MANUEL      0
#define MODE_AUTO        1

/* ===== Structures ===== */
typedef struct {
    int x;   /* colonne */
    int y;   /* ligne   */
} Position;

typedef struct {
    Position pos;
} Drone;

typedef struct {
    Position pos;
    int porte_dechet;   /* 0 ou 1 */
    int nb_deposes;     /* dechets apportes au centre par ce robot */
} Robot;

typedef struct {
    Position pos;
    int detecte;        /* 0 ou 1 : position connue grace au drone */
} Dechet;

typedef struct {
    int    grille[HAUTEUR][LARGEUR];    /* LIBRE / OBSTACLE / CENTRE / DECHET */
    int    terrain[HAUTEUR][LARGEUR];   /* TERRAIN_xxx                        */
    int    explore[HAUTEUR][LARGEUR];   /* 1 si la case a deja ete survolee   */
    Drone  drone;
    Robot  robots[MAX_ROBOTS];
    int    nb_robots;
    int    robot_actif;                 /* indice du robot pilote au clavier  */
    int    mode;                        /* MODE_MANUEL ou MODE_AUTO           */
    Dechet dechets[MAX_DECHETS];        /* dechets presents (non ramasses)    */
    int    nb_dechets;
    int    nb_detectes;                 /* total des dechets detectes         */
    int    nb_collectes;                /* total deposes dans un centre       */
    int    tour;                        /* compteur de tours                  */
    int    en_cours;
} Simulation;

/* Actions possibles, produites par l'IHM a partir du clavier */
typedef enum {
    CMD_AUCUNE = 0,
    CMD_QUITTER,
    CMD_DRONE_HAUT, CMD_DRONE_BAS, CMD_DRONE_GAUCHE, CMD_DRONE_DROITE,
    CMD_ROBOT_HAUT, CMD_ROBOT_BAS, CMD_ROBOT_GAUCHE, CMD_ROBOT_DROITE,
    CMD_ACTION,          /* collecter ou deposer selon la situation */
    CMD_ROBOT_SUIVANT    /* changer de robot pilote                 */
} Commande;

/* ===== Prototypes ===== */
void initialiser_simulation(Simulation *s);
void faire_apparaitre_dechet(Simulation *s);
int  deplacer_drone(Simulation *s, int dx, int dy);
void detecter_dechets(Simulation *s);
int  deplacer_robot(Simulation *s, int num, int dx, int dy);
int  collecter_dechet(Simulation *s, int num);
int  deposer_dechet(Simulation *s, int num);
void appliquer_commande(Simulation *s, Commande c);
void avancer_tour(Simulation *s);

/* Petites fonctions utilitaires (aussi utiles a l'IHM) */
int  dans_grille(int x, int y);
int  robot_sur_case(const Simulation *s, int x, int y);   /* indice ou -1 */
int  chercher_dechet(const Simulation *s, int x, int y);  /* indice ou -1 */

#endif

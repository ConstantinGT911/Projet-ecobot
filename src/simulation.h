#ifndef SIMULATION_H
#define SIMULATION_H

/* ===== Constantes de la grille et simulation ===== */
#define LARGEUR               30
#define HAUTEUR               15
#define MAX_DECHETS           50
#define MAX_CHEMIN            (LARGEUR * HAUTEUR)
#define DELAI                 35    /* nb de tours console entre deux apparitions */
#define DECHETS_INITIAUX      6     /* déchets présents dès le début (adapté à la flotte) */

/* ===== Adaptation : modes de pilotage et taille de la flotte ===== */
#define MODE_MANUEL           0
#define MODE_AUTOMATIQUE      1

#define NB_ROBOTS             3     /* flotte de robots aux capacités identiques */
#define ROBOT_AUCUN           (-1)

/* ===== Batterie & coûts ===== */
#define BATTERIE_BASE         100
#define SEUIL_BATTERIE_FAIBLE 30
#define SEUIL_REPRISE_CHARGE  85    /* hystérésis en mode auto pour éviter les oscillations */
#define COUT_DRONE_MOUVEMENT  1
#define COUT_DRONE_STATION    1     /* consommation continue en vol stationnaire */
#define COUT_ROBOT_VIDE       1
#define COUT_ROBOT_CHARGE     3     /* consommation plus forte avec un objet */
#define GAIN_RECHARGE         25
#define GAIN_RECHARGE_AUTO    20    /* recharge par tour en stationnement sur '+' */
#define GAIN_RECHARGE_DRONE_STATION 8
#define GAIN_URGENCE          20
#define GAIN_SECOURS_BASE     50

/* ===== Boutique & améliorations (hors plateau) ===== */
#define MAX_NIVEAU_AMELIO     5
#define NB_SKINS_DRONE        4
#define NB_SKINS_ROBOT        4

#define AMELIO_VITESSE_DRONE  0
#define AMELIO_VITESSE_ROBOT  1
#define AMELIO_BAT_DRONE      2
#define AMELIO_BAT_ROBOT      3
#define AMELIO_PUISSANCE_TECH 4

/* ===== Types de cases de la grille (logique) ===== */
#define LIBRE                 0
#define OBSTACLE              1
#define CENTRE                2
#define DECHET                3
#define STATION               4
#define MAISON_TECH           5

/* ===== Adaptation : biomes naturels pour le rendu 2D réaliste ===== */
#define DECOR_HERBE           0
#define DECOR_FORET           1
#define DECOR_ROCHER          2
#define DECOR_EAU             3

/* ===== Types de déchets ===== */
#define TYPE_PLASTIQUE        0
#define TYPE_VERRE            1
#define TYPE_METAL            2
#define NB_TYPES_DECHETS      3

/* ===== États autonomes d'un robot de la flotte ===== */
#define ROBOT_INACTIF         0
#define ROBOT_VERS_DECHET     1
#define ROBOT_VERS_CENTRE     2
#define ROBOT_VERS_STATION    3
#define ROBOT_ATTENTE         4
#define ROBOT_EN_PANNE        5

/* ===== Cibles et phases du technicien ===== */
#define SECOURS_AUCUN         0
#define SECOURS_DRONE         1
#define SECOURS_ROBOT         2

#define TECH_INACTIF          0
#define TECH_ALLER            1
#define TECH_DEPANNAGE        2
#define TECH_RETOUR           3

/* ===== Codes de messages d'état (sans IHM dans simulation) ===== */
#define MSG_AUCUN              0
#define MSG_DECHET_DETECTE     1
#define MSG_DECHET_COLLECTE    2
#define MSG_DECHET_DEPOSE      3
#define MSG_OBSTACLE           4
#define MSG_HORS_LIMITES       5
#define MSG_ROBOT_PLEIN        6
#define MSG_DECHET_NON_DETECTE 7
#define MSG_BATTERIE_VIDE      8
#define MSG_RECHARGE           9
#define MSG_RECHARGE_URGENCE   10
#define MSG_BATTERIE_FAIBLE    11
#define MSG_BOUTIQUE_ACHAT     12
#define MSG_BOUTIQUE_FONDS     13
#define MSG_COLLISION_ROBOT    14
#define MSG_MODE_MANUEL        15
#define MSG_MODE_AUTO          16
#define MSG_ROBOT_CHANGE       17

/* ===== Structures ===== */
typedef struct {
    int x;
    int y;
} Position;

typedef struct {
    Position pos;
    int      batterie;
    int      batterie_max;
    int      skin;                  /* 0 .. NB_SKINS_DRONE - 1 */
    int      niveau_vitesse;        /* 1 .. MAX_NIVEAU_AMELIO */
    int      niveau_batterie;       /* 1 .. MAX_NIVEAU_AMELIO */
    int      en_recharge_auto;      /* 1 si le drone retourne/reste sur une station */
    int      patrouille_bande;      /* bande verticale courante pour le balayage auto */
    int      patrouille_dir;        /* +1 gauche->droite, -1 droite->gauche */
} Drone;

/* Adaptation : chaque robot de la flotte possède ses propres état, cible et réservation */
typedef struct {
    int      id;                    /* 0 .. NB_ROBOTS - 1 */
    Position pos;
    int      porte_dechet;
    int      type_dechet_porte;
    int      batterie;
    int      batterie_max;
    int      skin;                  /* 0 .. NB_SKINS_ROBOT - 1 */
    int      niveau_vitesse;        /* 1 .. MAX_NIVEAU_AMELIO */
    int      niveau_batterie;       /* 1 .. MAX_NIVEAU_AMELIO */
    int      etat_auto;             /* ROBOT_INACTIF .. ROBOT_EN_PANNE */
    int      cible_dechet_idx;      /* index du déchet réservé (-1 si aucun) */
    Position cible_pos;             /* objectif courant (déchet, centre ou station) */
    int      bloque_tours;          /* compteur d'attente pour éviter les interblocages */
} Robot;

/* Adaptation : reserve_par évite que deux robots ciblent le même déchet */
typedef struct {
    Position pos;
    int      type;
    int      detecte;
    int      collecte;
    int      reserve_par;           /* id du robot réservataire, -1 si libre */
} Dechet;

typedef struct {
    int      phase;                 /* TECH_INACTIF, TECH_ALLER, TECH_DEPANNAGE, TECH_RETOUR */
    int      cible;                 /* SECOURS_AUCUN, SECOURS_DRONE, SECOURS_ROBOT */
    int      cible_robot_idx;       /* id du robot secouru (-1 si drone ou aucun) */
    Position pos;                   /* position courante (case) */
    Position chemin[MAX_CHEMIN];    /* chemin BFS depuis la maison jusqu'à l'appareil */
    int      nb_etapes;
    int      etape_courante;        /* géré dans le moteur (suppression du static dans main.c) */
    int      niveau_puissance;      /* 1 .. MAX_NIVEAU_AMELIO */
} Technicien;

typedef struct {
    int detectes[NB_TYPES_DECHETS];
    int collectes[NB_TYPES_DECHETS];
    int score;
    int pieces_or;
    int deplacements_drone;
    int deplacements_robot;         /* total cumulé de toute la flotte */
    int deplacements_robots[NB_ROBOTS];
    int collisions_evitees;
} Statistiques;

typedef struct {
    int          grille[HAUTEUR][LARGEUR];
    int          decor[HAUTEUR][LARGEUR];  /* DECOR_HERBE/FORET/ROCHER/EAU */
    Position     maison_tech;
    Drone        drone;
    Robot        robots[NB_ROBOTS];        /* flotte de robots coopératifs */
    int          robot_actif;              /* robot piloté en MODE_MANUEL */
    Technicien   tech;
    Dechet       dechets[MAX_DECHETS];
    int          nb_dechets;
    int          nb_collectes;
    int          en_cours;
    int          mode_batterie;
    int          mode_pilotage;            /* MODE_MANUEL ou MODE_AUTOMATIQUE */
    int          secours_cible;
    int          secours_robot_idx;        /* robot ciblé par le secours (-1 sinon) */
    int          message_code;
    int          message_robot_id;         /* id du robot concerné par le message (-1 sinon) */
    int          skins_drone_debloques[NB_SKINS_DRONE];
    int          skins_robot_debloques[NB_SKINS_ROBOT];
    Statistiques stats;
} Simulation;

/* ===== Prototypes (aucun affichage ni saisie clavier ici) ===== */
void initialiser_simulation(Simulation *s, int mode_batterie, int mode_pilotage);
void definir_mode_pilotage(Simulation *s, int mode_pilotage);
void basculer_mode_pilotage(Simulation *s);
void selectionner_robot_actif(Simulation *s, int robot_idx);
void selectionner_robot_suivant(Simulation *s);
void faire_apparaitre_dechet(Simulation *s);

/* Drone */
int  deplacer_drone(Simulation *s, int dx, int dy);
void detecter_dechets(Simulation *s);
void mettre_a_jour_drone_continu(Simulation *s);
void mettre_a_jour_drone_auto(Simulation *s);

/* Flotte de robots */
int  deplacer_robot(Simulation *s, int robot_idx, int dx, int dy);
void collecter_dechet(Simulation *s, int robot_idx);
void deposer_dechet(Simulation *s, int robot_idx);
void assigner_cibles_robots(Simulation *s);
void mettre_a_jour_robots_auto(Simulation *s);

/* Technicien et secours */
void declencher_secours(Simulation *s, int cible, int robot_idx);
void avancer_technicien(Simulation *s);
void passer_phase_depannage(Simulation *s);
void terminer_secours(Simulation *s);
void terminer_retour_technicien(Simulation *s);

/* Boutique (améliorations appliquées uniformément à toute la flotte) */
int  cout_amelioration(int type_amelio, int niveau_actuel);
int  acheter_amelioration(Simulation *s, int type_amelio);
int  cout_skin_drone(int skin);
int  cout_skin_robot(int skin);
int  acheter_ou_equiper_skin_drone(Simulation *s, int skin);
int  acheter_ou_equiper_skin_robot(Simulation *s, int skin);

/* Requêtes d'état */
int  batterie_faible_detectee(const Simulation *s);
int  points_par_type(int type);
int  pieces_par_type(int type);
int  gain_secours_technicien(const Simulation *s);
int  compter_dechets_detectes_actifs(const Simulation *s);
int  compter_dechets_reserves(const Simulation *s);
int  trouver_dechet_a(const Simulation *s, int x, int y);
int  trouver_robot_a(const Simulation *s, int x, int y);

#endif

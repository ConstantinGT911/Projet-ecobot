#include <stdlib.h>
#include "simulation.h"

/* =====================================================================
   Carte de la reserve (une chaine par ligne, LARGEUR caracteres)
     .  herbe (libre)        T  foret (obstacle)
     ~  eau   (obstacle)     ^  rocher / falaise (obstacle)
     C  centre de collecte   D  depart du drone
     R  depart d'un robot (jusqu'a MAX_ROBOTS)
   Pour ajouter des robots, il suffit d'ajouter des 'R' sur la carte.
   ===================================================================== */
static const char *CARTE[HAUTEUR] = {
    "TTT.......~~~~........^^^.....",
    "TT........~~~~~........^^.....",
    "T....C.....~~~~...............",
    "..........................TT..",
    "....^^.............~~.....TTT.",
    "....^^^...........~~~~....TT..",
    "...........TTT....~~~~........",
    "..R.......TTTTT....~~.....C...",
    "...........TTT................",
    "......D.......................",
    "~~~...........^^^.......TTT...",
    "~~~~..........^^........TTTT..",
    "~~~~~.....................TT..",
    "~~~~......TT.........^........",
    "~~~......TTTT.......^^^......."
};

/* ---------- Utilitaires ---------- */

int dans_grille(int x, int y)
{
    return x >= 0 && x < LARGEUR && y >= 0 && y < HAUTEUR;
}

int robot_sur_case(const Simulation *s, int x, int y)
{
    for (int i = 0; i < s->nb_robots; i++)
        if (s->robots[i].pos.x == x && s->robots[i].pos.y == y)
            return i;
    return -1;
}

int chercher_dechet(const Simulation *s, int x, int y)
{
    for (int i = 0; i < s->nb_dechets; i++)
        if (s->dechets[i].pos.x == x && s->dechets[i].pos.y == y)
            return i;
    return -1;
}

/* Retire le dechet d'indice i du tableau (on met le dernier a sa place) */
static void retirer_dechet(Simulation *s, int i)
{
    s->dechets[i] = s->dechets[s->nb_dechets - 1];
    s->nb_dechets--;
}

/* ---------- Initialisation et apparition ---------- */

void initialiser_simulation(Simulation *s)
{
    s->nb_dechets   = 0;
    s->nb_detectes  = 0;
    s->nb_collectes = 0;
    s->nb_robots    = 0;
    s->robot_actif  = 0;
    s->mode         = MODE_MANUEL;
    s->tour         = 0;
    s->en_cours     = 1;
    s->drone.pos.x  = 0;
    s->drone.pos.y  = 0;

    for (int y = 0; y < HAUTEUR; y++) {
        for (int x = 0; x < LARGEUR; x++) {
            char c = CARTE[y][x];
            s->grille[y][x]  = LIBRE;
            s->terrain[y][x] = TERRAIN_HERBE;
            s->explore[y][x] = 0;

            switch (c) {
                case 'T': s->grille[y][x] = OBSTACLE; s->terrain[y][x] = TERRAIN_FORET;  break;
                case '~': s->grille[y][x] = OBSTACLE; s->terrain[y][x] = TERRAIN_EAU;    break;
                case '^': s->grille[y][x] = OBSTACLE; s->terrain[y][x] = TERRAIN_ROCHER; break;
                case 'C': s->grille[y][x] = CENTRE; break;
                case 'D': s->drone.pos.x = x; s->drone.pos.y = y; break;
                case 'R':
                    if (s->nb_robots < MAX_ROBOTS) {
                        Robot *r = &s->robots[s->nb_robots++];
                        r->pos.x = x;
                        r->pos.y = y;
                        r->porte_dechet = 0;
                        r->nb_deposes   = 0;
                    }
                    break;
            }
        }
    }

    for (int i = 0; i < NB_DECHETS_DEPART; i++)
        faire_apparaitre_dechet(s);

    detecter_dechets(s);
}

void faire_apparaitre_dechet(Simulation *s)
{
    if (s->nb_dechets >= MAX_DECHETS)
        return;

    /* On tire des cases au hasard jusqu'a en trouver une libre
       (sans robot dessus). On limite le nombre d'essais. */
    for (int essai = 0; essai < 1000; essai++) {
        int x = rand() % LARGEUR;
        int y = rand() % HAUTEUR;
        if (s->grille[y][x] == LIBRE && robot_sur_case(s, x, y) == -1) {
            Dechet *d = &s->dechets[s->nb_dechets++];
            d->pos.x   = x;
            d->pos.y   = y;
            d->detecte = 0;
            s->grille[y][x] = DECHET;
            return;
        }
    }
}

/* ---------- Drone et detection ---------- */

int deplacer_drone(Simulation *s, int dx, int dy)
{
    int nx = s->drone.pos.x + dx;
    int ny = s->drone.pos.y + dy;

    if (!dans_grille(nx, ny) || s->grille[ny][nx] == OBSTACLE)
        return 0;

    s->drone.pos.x = nx;
    s->drone.pos.y = ny;
    detecter_dechets(s);
    return 1;
}

void detecter_dechets(Simulation *s)
{
    /* Zone 3x3 centree sur le drone */
    for (int dy = -1; dy <= 1; dy++) {
        for (int dx = -1; dx <= 1; dx++) {
            int x = s->drone.pos.x + dx;
            int y = s->drone.pos.y + dy;
            if (!dans_grille(x, y))
                continue;

            s->explore[y][x] = 1;

            if (s->grille[y][x] == DECHET) {
                int i = chercher_dechet(s, x, y);
                if (i != -1 && !s->dechets[i].detecte) {
                    s->dechets[i].detecte = 1;
                    s->nb_detectes++;
                }
            }
        }
    }
}

/* ---------- Robots, collecte, transport ---------- */

int deplacer_robot(Simulation *s, int num, int dx, int dy)
{
    if (num < 0 || num >= s->nb_robots)
        return 0;

    Robot *r = &s->robots[num];
    int nx = r->pos.x + dx;
    int ny = r->pos.y + dy;

    if (!dans_grille(nx, ny) || s->grille[ny][nx] == OBSTACLE)
        return 0;
    if (robot_sur_case(s, nx, ny) != -1)   /* deux robots ne se chevauchent pas */
        return 0;

    r->pos.x = nx;
    r->pos.y = ny;
    return 1;
}

int collecter_dechet(Simulation *s, int num)
{
    if (num < 0 || num >= s->nb_robots)
        return 0;

    Robot *r = &s->robots[num];
    if (r->porte_dechet)
        return 0;

    int i = chercher_dechet(s, r->pos.x, r->pos.y);
    if (i == -1 || !s->dechets[i].detecte)   /* inconnu : on ne le voit pas */
        return 0;

    r->porte_dechet = 1;
    s->grille[r->pos.y][r->pos.x] = LIBRE;
    retirer_dechet(s, i);
    return 1;
}

int deposer_dechet(Simulation *s, int num)
{
    if (num < 0 || num >= s->nb_robots)
        return 0;

    Robot *r = &s->robots[num];
    if (!r->porte_dechet || s->grille[r->pos.y][r->pos.x] != CENTRE)
        return 0;

    r->porte_dechet = 0;
    r->nb_deposes++;
    s->nb_collectes++;
    return 1;
}

/* ---------- Commandes et deroulement d'un tour ---------- */

void appliquer_commande(Simulation *s, Commande c)
{
    int r = s->robot_actif;

    switch (c) {
        case CMD_QUITTER:       s->en_cours = 0; break;

        case CMD_DRONE_HAUT:    deplacer_drone(s,  0, -1); break;
        case CMD_DRONE_BAS:     deplacer_drone(s,  0,  1); break;
        case CMD_DRONE_GAUCHE:  deplacer_drone(s, -1,  0); break;
        case CMD_DRONE_DROITE:  deplacer_drone(s,  1,  0); break;

        case CMD_ROBOT_HAUT:    deplacer_robot(s, r,  0, -1); break;
        case CMD_ROBOT_BAS:     deplacer_robot(s, r,  0,  1); break;
        case CMD_ROBOT_GAUCHE:  deplacer_robot(s, r, -1,  0); break;
        case CMD_ROBOT_DROITE:  deplacer_robot(s, r,  1,  0); break;

        case CMD_ACTION:
            /* deposer si on est au centre avec un dechet, sinon collecter */
            if (!deposer_dechet(s, r))
                collecter_dechet(s, r);
            break;

        case CMD_ROBOT_SUIVANT:
            if (s->nb_robots > 0)
                s->robot_actif = (s->robot_actif + 1) % s->nb_robots;
            break;

        default: break;
    }
}

void avancer_tour(Simulation *s)
{
    s->tour++;
    if (s->tour % DELAI == 0) {
        faire_apparaitre_dechet(s);
        detecter_dechets(s);   /* le drone voit un dechet qui apparait pres de lui */
    }
}

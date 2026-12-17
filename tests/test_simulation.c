/* Tests unitaires du module simulation (sans aucun affichage).
   Compilation : gcc -Isrc tests/test_simulation.c src/simulation.c -o test_sim */
#include <stdio.h>
#include <stdlib.h>
#include "simulation.h"

static int nb_ok = 0, nb_ko = 0;
#define VERIFIER(cond, msg) do { if (cond) nb_ok++; else { nb_ko++; printf("ECHEC : %s\n", msg); } } while (0)

/* Grille vide maitrisee pour des tests reproductibles */
static void simulation_vide(Simulation *s)
{
    initialiser_simulation(s);
    for (int y = 0; y < HAUTEUR; y++)
        for (int x = 0; x < LARGEUR; x++) {
            s->grille[y][x] = LIBRE;
            s->explore[y][x] = 0;
        }
    s->nb_dechets = 0;
    s->nb_detectes = 0;
    s->drone.pos = (Position){ 5, 5 };
    s->nb_robots = 1;
    s->robots[0] = (Robot){ { 10, 10 }, 0, 0 };
}

static void poser_dechet(Simulation *s, int x, int y)
{
    s->grille[y][x] = DECHET;
    s->dechets[s->nb_dechets++] = (Dechet){ { x, y }, 0 };
}

int main(void)
{
    Simulation s;
    srand(42);

    /* 1. initialisation depuis la carte */
    initialiser_simulation(&s);
    VERIFIER(s.nb_robots >= 1, "au moins un robot");
    VERIFIER(s.nb_dechets == NB_DECHETS_DEPART, "dechets de depart");
    int centres = 0;
    for (int y = 0; y < HAUTEUR; y++)
        for (int x = 0; x < LARGEUR; x++)
            centres += s.grille[y][x] == CENTRE;
    VERIFIER(centres >= 1, "au moins un centre");
    VERIFIER(s.grille[s.drone.pos.y][s.drone.pos.x] != OBSTACLE, "drone hors obstacle");
    for (int i = 0; i < s.nb_dechets; i++)
        VERIFIER(s.grille[s.dechets[i].pos.y][s.dechets[i].pos.x] == DECHET, "dechet sur la grille");

    /* 2. deplacement du drone : bords et obstacles */
    simulation_vide(&s);
    VERIFIER(deplacer_drone(&s, 1, 0) == 1 && s.drone.pos.x == 6, "drone avance");
    s.grille[5][7] = OBSTACLE;
    VERIFIER(deplacer_drone(&s, 1, 0) == 0 && s.drone.pos.x == 6, "drone bloque par obstacle");
    s.drone.pos = (Position){ 0, 0 };
    VERIFIER(deplacer_drone(&s, -1, 0) == 0, "drone bloque par le bord gauche");
    VERIFIER(deplacer_drone(&s, 0, -1) == 0, "drone bloque par le bord haut");

    /* 3. detection 3x3 */
    simulation_vide(&s);
    poser_dechet(&s, 6, 6);   /* voisin diagonal du drone (5,5) */
    poser_dechet(&s, 7, 5);   /* a 2 cases : pas detecte */
    detecter_dechets(&s);
    VERIFIER(s.dechets[0].detecte == 1, "dechet voisin detecte");
    VERIFIER(s.dechets[1].detecte == 0, "dechet a 2 cases non detecte");
    VERIFIER(s.nb_detectes == 1, "compteur de detection");
    deplacer_drone(&s, 1, 0);
    VERIFIER(s.dechets[1].detecte == 1, "detection apres deplacement");
    detecter_dechets(&s);
    VERIFIER(s.nb_detectes == 2, "pas de double comptage");

    /* 4. collecte : seulement un dechet detecte, un seul a la fois */
    simulation_vide(&s);
    poser_dechet(&s, 11, 10);
    deplacer_robot(&s, 0, 1, 0);
    VERIFIER(collecter_dechet(&s, 0) == 0, "dechet non detecte non ramassable");
    s.dechets[0].detecte = 1;
    VERIFIER(collecter_dechet(&s, 0) == 1, "collecte d'un dechet detecte");
    VERIFIER(s.robots[0].porte_dechet == 1 && s.nb_dechets == 0, "robot charge, dechet retire");
    VERIFIER(s.grille[10][11] == LIBRE, "case liberee");
    poser_dechet(&s, 12, 10);
    s.dechets[0].detecte = 1;
    deplacer_robot(&s, 0, 1, 0);
    VERIFIER(collecter_dechet(&s, 0) == 0, "un seul dechet transporte");

    /* 5. depot au centre */
    simulation_vide(&s);
    s.robots[0].porte_dechet = 1;
    s.grille[10][11] = CENTRE;
    VERIFIER(deposer_dechet(&s, 0) == 0, "pas de depot hors centre");
    deplacer_robot(&s, 0, 1, 0);
    VERIFIER(deposer_dechet(&s, 0) == 1 && s.nb_collectes == 1, "depot au centre");
    VERIFIER(s.robots[0].porte_dechet == 0, "robot vide apres depot");

    /* 6. robots : obstacles et pas de chevauchement */
    simulation_vide(&s);
    s.nb_robots = 2;
    s.robots[1] = (Robot){ { 11, 10 }, 0, 0 };
    VERIFIER(deplacer_robot(&s, 0, 1, 0) == 0, "deux robots sur une case interdit");
    s.grille[9][10] = OBSTACLE;
    VERIFIER(deplacer_robot(&s, 0, 0, -1) == 0, "robot bloque par obstacle");
    appliquer_commande(&s, CMD_ROBOT_SUIVANT);
    VERIFIER(s.robot_actif == 1, "changement de robot actif");

    /* 7. apparition : toujours sur une case libre, max respecte */
    simulation_vide(&s);
    for (int i = 0; i < MAX_DECHETS + 10; i++) faire_apparaitre_dechet(&s);
    VERIFIER(s.nb_dechets == MAX_DECHETS, "MAX_DECHETS respecte");
    for (int i = 0; i < s.nb_dechets; i++)
        VERIFIER(!(s.dechets[i].pos.x == 10 && s.dechets[i].pos.y == 10), "pas de dechet sous un robot");

    printf("%d tests reussis, %d echecs\n", nb_ok, nb_ko);
    return nb_ko != 0;
}

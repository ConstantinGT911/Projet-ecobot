#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "../src/simulation.h"

static void placer_carte_test(Simulation *s, int mode_batterie, int mode_pilotage)
{
    initialiser_simulation(s, mode_batterie, mode_pilotage);

    for (int y = 0; y < HAUTEUR; y++) {
        for (int x = 0; x < LARGEUR; x++) {
            s->grille[y][x] = LIBRE;
            s->decor[y][x]  = DECOR_HERBE;
        }
    }
    for (int i = 0; i < MAX_DECHETS; i++) {
        s->dechets[i].collecte    = 1;
        s->dechets[i].detecte     = 0;
        s->dechets[i].reserve_par = ROBOT_AUCUN;
    }
    for (int t = 0; t < NB_TYPES_DECHETS; t++) {
        s->stats.detectes[t]  = 0;
        s->stats.collectes[t] = 0;
    }
    s->nb_dechets               = 0;
    s->nb_collectes             = 0;
    s->stats.score              = 0;
    s->stats.pieces_or          = 0;
    s->stats.collisions_evitees = 0;

    s->grille[7][15] = CENTRE;
    s->grille[7][12] = OBSTACLE;
    s->decor[7][12]  = DECOR_ROCHER;
    if (mode_batterie) {
        s->grille[7][16] = STATION;
        s->grille[2][2]  = MAISON_TECH;
        s->maison_tech   = (Position){2, 2};
    }

    s->drone.pos = (Position){2, 2};
    for (int r = 0; r < NB_ROBOTS; r++) {
        s->robots[r].pos              = (Position){15 + r, 7};
        s->robots[r].porte_dechet     = 0;
        s->robots[r].batterie         = BATTERIE_BASE;
        s->robots[r].batterie_max     = BATTERIE_BASE;
        s->robots[r].cible_dechet_idx = ROBOT_AUCUN;
        s->robots[r].etat_auto        = ROBOT_INACTIF;
        s->robots[r].bloque_tours     = 0;
    }
}

static void ajouter_dechet_manuel(Simulation *s, int slot, int x, int y, int type, int detecte)
{
    s->grille[y][x]              = DECHET;
    s->dechets[slot].pos         = (Position){x, y};
    s->dechets[slot].type        = type;
    s->dechets[slot].detecte     = detecte;
    s->dechets[slot].collecte    = 0;
    s->dechets[slot].reserve_par = ROBOT_AUCUN;
    s->nb_dechets++;
}

static void test_initialisation_flotte_aleatoire(void)
{
    srand(42);
    for (int i = 0; i < 10; i++) {
        Simulation s;
        initialiser_simulation(&s, 1, MODE_AUTOMATIQUE);

        int nb_centres = 0;
        int nb_stations = 0;
        int nb_maisons = 0;
        for (int y = 0; y < HAUTEUR; y++) {
            for (int x = 0; x < LARGEUR; x++) {
                if (s.grille[y][x] == CENTRE) nb_centres++;
                if (s.grille[y][x] == STATION) nb_stations++;
                if (s.grille[y][x] == MAISON_TECH) nb_maisons++;
            }
        }
        assert(nb_centres >= 1);
        assert(nb_stations >= 1);
        assert(nb_maisons == 1);
        assert(s.grille[s.drone.pos.y][s.drone.pos.x] != OBSTACLE);
        assert(s.nb_dechets == DECHETS_INITIAUX);
        assert(s.mode_pilotage == MODE_AUTOMATIQUE);

        /* Tous les robots spawnent sur des cases distinctes et accessibles */
        for (int r = 0; r < NB_ROBOTS; r++) {
            assert(s.robots[r].id == r);
            assert(s.grille[s.robots[r].pos.y][s.robots[r].pos.x] != OBSTACLE);
            for (int j = r + 1; j < NB_ROBOTS; j++) {
                int meme_case = (s.robots[r].pos.x == s.robots[j].pos.x &&
                                 s.robots[r].pos.y == s.robots[j].pos.y);
                assert(!meme_case);
            }
        }
    }
    printf("[OK] test_initialisation_flotte_aleatoire\n");
}

static void test_deplacements_et_detection_3x3(void)
{
    Simulation s;
    placer_carte_test(&s, 0, MODE_MANUEL);

    s.drone.pos = (Position){0, 0};
    assert(deplacer_drone(&s, -1, 0) == 0);
    assert(s.message_code == MSG_HORS_LIMITES);

    s.drone.pos = (Position){11, 7};
    assert(deplacer_drone(&s, 1, 0) == 0);
    assert(s.message_code == MSG_OBSTACLE);

    ajouter_dechet_manuel(&s, 0, 10, 10, TYPE_METAL, 0);
    s.drone.pos = (Position){8, 8};
    detecter_dechets(&s);
    assert(s.dechets[0].detecte == 0);

    assert(deplacer_drone(&s, 1, 1) == 1);
    detecter_dechets(&s);
    assert(s.dechets[0].detecte == 1);
    assert(s.stats.detectes[TYPE_METAL] == 1);

    detecter_dechets(&s);
    assert(s.stats.detectes[TYPE_METAL] == 1);

    printf("[OK] test_deplacements_et_detection_3x3\n");
}

static void test_collecte_pieces_or_et_depot(void)
{
    Simulation s;
    placer_carte_test(&s, 0, MODE_MANUEL);

    ajouter_dechet_manuel(&s, 0, 14, 7, TYPE_VERRE, 0);

    s.robots[0].pos = (Position){14, 7};
    collecter_dechet(&s, 0);
    assert(s.robots[0].porte_dechet == 0);
    assert(s.message_code == MSG_DECHET_NON_DETECTE);

    s.drone.pos = (Position){13, 6};
    detecter_dechets(&s);
    assert(s.dechets[0].detecte == 1);

    collecter_dechet(&s, 0);
    assert(s.robots[0].porte_dechet == 1);
    assert(s.stats.pieces_or == 20);
    assert(s.grille[7][14] == LIBRE);
    assert(s.nb_dechets == 0);
    assert(s.message_code == MSG_DECHET_COLLECTE);

    assert(deplacer_robot(&s, 0, 1, 0) == 1);
    deposer_dechet(&s, 0);
    assert(s.robots[0].porte_dechet == 0);
    assert(s.nb_collectes == 1);
    assert(s.stats.collectes[TYPE_VERRE] == 1);
    assert(s.stats.score == 20);
    assert(s.stats.pieces_or == 25);

    printf("[OK] test_collecte_pieces_or_et_depot\n");
}

static void test_collisions_inter_robots(void)
{
    Simulation s;
    placer_carte_test(&s, 0, MODE_MANUEL);

    s.robots[0].pos = (Position){10, 5};
    s.robots[1].pos = (Position){11, 5};

    assert(deplacer_robot(&s, 0, 1, 0) == 0);
    assert(s.message_code == MSG_COLLISION_ROBOT);
    assert(s.message_robot_id == 0);
    assert(s.stats.collisions_evitees == 1);
    assert(s.robots[0].pos.x == 10 && s.robots[0].pos.y == 5);
    assert(s.robots[1].pos.x == 11 && s.robots[1].pos.y == 5);

    printf("[OK] test_collisions_inter_robots\n");
}

static void test_batterie_et_technicien_flotte(void)
{
    Simulation s;
    placer_carte_test(&s, 1, MODE_MANUEL);

    /* Consommation plus forte quand un robot transporte un objet */
    s.robots[1].pos = (Position){10, 5};
    s.robots[1].batterie = 50;
    s.robots[1].porte_dechet = 0;
    assert(deplacer_robot(&s, 1, 1, 0) == 1);
    assert(s.robots[1].batterie == 50 - COUT_ROBOT_VIDE);

    s.robots[1].porte_dechet = 1;
    assert(deplacer_robot(&s, 1, 1, 0) == 1);
    assert(s.robots[1].batterie == 50 - COUT_ROBOT_VIDE - COUT_ROBOT_CHARGE);

    /* Recharge sur station */
    s.robots[0].pos = (Position){15, 7};
    s.robots[1].pos = (Position){20, 7};
    s.robots[0].batterie = 10;
    s.robots[0].porte_dechet = 1;
    assert(deplacer_robot(&s, 0, 1, 0) == 1); /* arrive en (16,7) STATION */
    assert(s.robots[0].batterie == 10 - COUT_ROBOT_CHARGE + GAIN_RECHARGE);
    assert(s.message_code == MSG_RECHARGE);

    /* Deux appareils en panne : secours du robot 2 puis enchaînement automatique sur le drone */
    s.robots[2].pos = (Position){6, 6};
    s.robots[2].batterie = 1;
    s.robots[2].porte_dechet = 0;
    s.drone.batterie = 0;
    assert(deplacer_robot(&s, 2, 1, 0) == 1);
    assert(s.robots[2].batterie == 0);
    assert(s.tech.phase == TECH_ALLER);
    assert(s.tech.cible == SECOURS_ROBOT);
    assert(s.tech.cible_robot_idx == 2);

    while (s.tech.phase == TECH_ALLER) {
        avancer_technicien(&s);
    }
    assert(s.tech.phase == TECH_DEPANNAGE);

    terminer_secours(&s);
    assert(s.robots[2].batterie == GAIN_SECOURS_BASE);
    /* Enchaîne immédiatement vers le drone également à 0 */
    assert(s.tech.phase == TECH_ALLER);
    assert(s.tech.cible == SECOURS_DRONE);

    while (s.tech.phase == TECH_ALLER) {
        avancer_technicien(&s);
    }
    terminer_secours(&s);
    assert(s.drone.batterie == GAIN_SECOURS_BASE);
    assert(s.tech.phase == TECH_RETOUR);

    while (s.tech.phase == TECH_RETOUR) {
        avancer_technicien(&s);
    }
    assert(s.tech.phase == TECH_INACTIF);

    printf("[OK] test_batterie_et_technicien_flotte\n");
}

static void test_cooperation_et_mode_automatique(void)
{
    Simulation s;
    placer_carte_test(&s, 0, MODE_AUTOMATIQUE);

    /* Place 3 robots et 3 déchets détectés : zéro doublon de réservation */
    s.robots[0].pos = (Position){1, 1};
    s.robots[1].pos = (Position){14, 1};
    s.robots[2].pos = (Position){28, 1};

    ajouter_dechet_manuel(&s, 0, 2, 4, TYPE_PLASTIQUE, 1);
    ajouter_dechet_manuel(&s, 1, 14, 4, TYPE_VERRE, 1);
    ajouter_dechet_manuel(&s, 2, 27, 4, TYPE_METAL, 1);

    assigner_cibles_robots(&s);

    assert(s.robots[0].cible_dechet_idx == 0);
    assert(s.robots[1].cible_dechet_idx == 1);
    assert(s.robots[2].cible_dechet_idx == 2);
    assert(compter_dechets_reserves(&s) == 3);

    /* Exécution autonome sans clavier jusqu'à collecte et dépôt des 3 déchets */
    for (int tick = 0; tick < 120 && s.nb_collectes < 3; tick++) {
        mettre_a_jour_robots_auto(&s);
    }
    assert(s.nb_collectes == 3);
    assert(s.nb_dechets == 0);
    assert(s.stats.score == 60); /* 10 + 20 + 30 */

    /* Bascule vers mode manuel : les réservations restantes sont nettoyées */
    definir_mode_pilotage(&s, MODE_MANUEL);
    assert(s.mode_pilotage == MODE_MANUEL);
    assert(compter_dechets_reserves(&s) == 0);

    printf("[OK] test_cooperation_et_mode_automatique\n");
}

static void test_patrouille_drone_auto(void)
{
    srand(123);
    Simulation s;
    initialiser_simulation(&s, 0, MODE_AUTOMATIQUE);

    /* En laissant tourner drone + flotte sans clavier, la collecte progresse */
    for (int tick = 0; tick < 300; tick++) {
        mettre_a_jour_drone_auto(&s);
        mettre_a_jour_robots_auto(&s);
    }
    assert(s.stats.deplacements_drone > 0);
    assert(s.stats.deplacements_robot > 0);
    assert(s.nb_collectes >= 1);

    printf("[OK] test_patrouille_drone_auto (collectes=%d)\n", s.nb_collectes);
}

static void test_boutique_uniforme_flotte(void)
{
    Simulation s;
    placer_carte_test(&s, 1, MODE_MANUEL);

    s.stats.pieces_or = 120;

    assert(acheter_amelioration(&s, AMELIO_BAT_ROBOT) == 1);
    for (int r = 0; r < NB_ROBOTS; r++) {
        assert(s.robots[r].niveau_batterie == 2);
        assert(s.robots[r].batterie_max == BATTERIE_BASE + 30);
    }

    assert(acheter_amelioration(&s, AMELIO_VITESSE_ROBOT) == 1);
    for (int r = 0; r < NB_ROBOTS; r++) {
        assert(s.robots[r].niveau_vitesse == 2);
    }

    assert(acheter_ou_equiper_skin_robot(&s, 1) == 1);
    for (int r = 0; r < NB_ROBOTS; r++) {
        assert(s.robots[r].skin == 1);
    }

    assert(acheter_amelioration(&s, AMELIO_PUISSANCE_TECH) == 1);
    assert(gain_secours_technicien(&s) > GAIN_SECOURS_BASE);

    printf("[OK] test_boutique_uniforme_flotte\n");
}

int main(void)
{
    test_initialisation_flotte_aleatoire();
    test_deplacements_et_detection_3x3();
    test_collecte_pieces_or_et_depot();
    test_collisions_inter_robots();
    test_batterie_et_technicien_flotte();
    test_cooperation_et_mode_automatique();
    test_patrouille_drone_auto();
    test_boutique_uniforme_flotte();
    printf("Tous les tests ont reussi !\n");
    return 0;
}

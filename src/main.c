#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <windows.h>      /* Sleep() */
#include "simulation.h"
#include "affichage.h"

#ifdef ECOBOTS_WITH_RAYLIB
#include "affichage_raylib.h"
#endif

/* Calcule l'intervalle en ticks de 100 ms selon le niveau de vitesse */
static int intervalle_vitesse(int base_tours, int niveau)
{
    int intervalle = base_tours - (niveau - 1);
    return (intervalle < 1) ? 1 : intervalle;
}

/* Fait avancer les compteurs temporels partagés entre mode console et mode raylib */
static void executer_tick_simulation(Simulation *s,
                                     int *cpt_dechet,
                                     int *cpt_drone_bat,
                                     int *cpt_drone_auto,
                                     int *cpt_robots_auto,
                                     int *cpt_tech,
                                     int *besoin_rafraichir)
{
    /* Boucle autonome sans aucune intervention clavier */
    if (s->mode_pilotage == MODE_AUTOMATIQUE) {
        (*cpt_drone_auto)++;
        if (*cpt_drone_auto >= intervalle_vitesse(3, s->drone.niveau_vitesse)) {
            mettre_a_jour_drone_auto(s);
            *cpt_drone_auto = 0;
            *besoin_rafraichir = 1;
        }

        (*cpt_robots_auto)++;
        if (*cpt_robots_auto >= intervalle_vitesse(4, s->robots[0].niveau_vitesse)) {
            mettre_a_jour_robots_auto(s);
            *cpt_robots_auto = 0;
            *besoin_rafraichir = 1;
        }
    }

    /* Consommation continue de la batterie du drone en vol stationnaire */
    (*cpt_drone_bat)++;
    if (*cpt_drone_bat >= 16) {
        mettre_a_jour_drone_continu(s);
        *cpt_drone_bat = 0;
        *besoin_rafraichir = 1;
    }

    /* Déplacement autonome du technicien (logique encapsulée dans simulation.c) */
    if (s->tech.phase != TECH_INACTIF) {
        (*cpt_tech)++;
        if (s->tech.phase == TECH_ALLER && *cpt_tech >= 2) {
            avancer_technicien(s);
            *cpt_tech = 0;
            *besoin_rafraichir = 1;
        } else if (s->tech.phase == TECH_DEPANNAGE && *cpt_tech >= 10) {
            terminer_secours(s);
            *cpt_tech = 0;
            *besoin_rafraichir = 1;
        } else if (s->tech.phase == TECH_RETOUR && *cpt_tech >= 2) {
            avancer_technicien(s);
            *cpt_tech = 0;
            *besoin_rafraichir = 1;
        }
    } else {
        *cpt_tech = 0;
    }

    (*cpt_dechet)++;
    if (*cpt_dechet >= DELAI) {
        faire_apparaitre_dechet(s);
        detecter_dechets(s);
        if (s->mode_pilotage == MODE_AUTOMATIQUE) {
            assigner_cibles_robots(s);
        }
        *cpt_dechet = 0;
        *besoin_rafraichir = 1;
    }
}

/* ---------- Mode Console Windows (défaut / secours) ---------- */

static void executer_mode_console(void)
{
    Simulation s;
    int cpt_dechet = 0, cpt_drone_bat = 0, cpt_drone_auto = 0;
    int cpt_robots_auto = 0, cpt_tech = 0;
    int besoin_rafraichir = 1;
    int mode_batterie = 1;
    int mode_pilotage = MODE_MANUEL;

    initialiser_console();

    if (!afficher_menu_demarrage(&mode_batterie, &mode_pilotage)) {
        restaurer_console();
        return;
    }

    initialiser_simulation(&s, mode_batterie, mode_pilotage);

    while (s.en_cours) {
        if (besoin_rafraichir) {
            afficher_reserve(&s);
            afficher_infos(&s);
            besoin_rafraichir = 0;
        }

        char touche = lire_touche();
        if (touche != 0) {
            besoin_rafraichir = 1;

            if (touche == 'X') {
                s.en_cours = 0;
            } else if (touche == 'M') {
                basculer_mode_pilotage(&s);
                cpt_drone_auto = 0;
                cpt_robots_auto = 0;
            } else if (touche == 'B') {
                afficher_boutique_console(&s);
            } else if (s.mode_pilotage == MODE_MANUEL) {
                switch (touche) {
                    case 'Z': deplacer_drone(&s,  0, -1); detecter_dechets(&s); break;
                    case 'S': deplacer_drone(&s,  0,  1); detecter_dechets(&s); break;
                    case 'Q': deplacer_drone(&s, -1,  0); detecter_dechets(&s); break;
                    case 'D': deplacer_drone(&s,  1,  0); detecter_dechets(&s); break;

                    case TOUCHE_TAB: selectionner_robot_suivant(&s); break;
                    case '1': selectionner_robot_actif(&s, 0); break;
                    case '2': selectionner_robot_actif(&s, 1); break;
                    case '3': selectionner_robot_actif(&s, 2); break;

                    case FLECHE_HAUT:   deplacer_robot(&s, s.robot_actif,  0, -1); break;
                    case FLECHE_BAS:    deplacer_robot(&s, s.robot_actif,  0,  1); break;
                    case FLECHE_GAUCHE: deplacer_robot(&s, s.robot_actif, -1,  0); break;
                    case FLECHE_DROITE: deplacer_robot(&s, s.robot_actif,  1,  0); break;

                    case ' ':
                        collecter_dechet(&s, s.robot_actif);
                        deposer_dechet(&s, s.robot_actif);
                        break;
                }
            }
        }

        executer_tick_simulation(&s, &cpt_dechet, &cpt_drone_bat,
                                 &cpt_drone_auto, &cpt_robots_auto,
                                 &cpt_tech, &besoin_rafraichir);
        Sleep(100);
    }

    afficher_bilan_final(&s);
    restaurer_console();
}

/* ---------- Mode Graphique 2D Cartoon (raylib) ---------- */

#ifdef ECOBOTS_WITH_RAYLIB
static void executer_mode_raylib(void)
{
    Simulation s;
    EtatRenduRaylib etat;
    int cpt_dechet = 0, cpt_drone_bat = 0, cpt_drone_auto = 0;
    int cpt_robots_auto = 0, cpt_tech = 0;
    int inutile_rafraichir = 0;
    int mode_batterie = 1;
    int mode_pilotage = MODE_MANUEL;
    float accum_tick = 0.0f;

    raylib_initialiser(&etat);

    if (!raylib_afficher_menu_demarrage(&mode_batterie, &mode_pilotage)) {
        raylib_fermer();
        return;
    }

    initialiser_simulation(&s, mode_batterie, mode_pilotage);

    while (s.en_cours && !raylib_doit_fermer()) {
        float dt = raylib_delta_temps();
        ActionRaylib act = raylib_lire_action(&s, &etat);

        /* Traduction des commandes IHM vers les fonctions du moteur */
        switch (act.type) {
            case RL_ACT_QUITTER:
                s.en_cours = 0;
                break;
            case RL_ACT_BASCULER_MODE:
                basculer_mode_pilotage(&s);
                cpt_drone_auto = 0;
                cpt_robots_auto = 0;
                break;
            case RL_ACT_DRONE_DEPL:
                deplacer_drone(&s, act.dx, act.dy);
                detecter_dechets(&s);
                break;
            case RL_ACT_ROBOT_DEPL:
                deplacer_robot(&s, s.robot_actif, act.dx, act.dy);
                break;
            case RL_ACT_ROBOT_ACTION:
                collecter_dechet(&s, s.robot_actif);
                deposer_dechet(&s, s.robot_actif);
                break;
            case RL_ACT_ROBOT_SUIVANT:
                selectionner_robot_suivant(&s);
                break;
            case RL_ACT_ROBOT_CHOIX:
                selectionner_robot_actif(&s, act.valeur);
                break;
            case RL_ACT_BOUTIQUE_AMELIO:
                acheter_amelioration(&s, act.valeur);
                break;
            case RL_ACT_BOUTIQUE_SKIN_DRONE:
                acheter_ou_equiper_skin_drone(&s, act.valeur);
                break;
            case RL_ACT_BOUTIQUE_SKIN_ROBOT:
                acheter_ou_equiper_skin_robot(&s, act.valeur);
                break;
            default:
                break;
        }

        /* Cadence logique identique au mode console (1 tick / 100 ms), en pause si boutique ouverte */
        if (!etat.boutique_ouverte) {
            accum_tick += dt;
            while (accum_tick >= 0.10f) {
                accum_tick -= 0.10f;
                executer_tick_simulation(&s, &cpt_dechet, &cpt_drone_bat,
                                         &cpt_drone_auto, &cpt_robots_auto,
                                         &cpt_tech, &inutile_rafraichir);
            }
        }

        raylib_synchroniser_visuel(&etat, &s, dt);
        raylib_dessiner_frame(&s, &etat);
    }

    if (!raylib_doit_fermer()) {
        raylib_afficher_bilan_final(&s, &etat);
    }
    raylib_fermer();
}

static int choisir_interface_demarrage(void)
{
    char ligne[32];
    printf("====================================================\n");
    printf("     ECOBOTS - Choix de l'interface graphique       \n");
    printf("====================================================\n");
    printf("  [1] Console Windows 2D (defaut / secours)\n");
    printf("  [2] Graphique 2D Cartoon (raylib)\n");
    printf("Astuce CLI : ecobots_2d.exe --console  ou  --2d\n\n");
    printf("Votre choix (Defaut=1) : ");
    fflush(stdout);

    if (fgets(ligne, sizeof(ligne), stdin) != NULL && ligne[0] == '2') {
        return 1;
    }
    return 0;
}
#endif

/* ---------- Point d'entrée ---------- */

int main(int argc, char *argv[])
{
    int lancer_2d = 0;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--console") == 0) {
            lancer_2d = 0;
            srand((unsigned)time(NULL));
            executer_mode_console();
            return 0;
        }
#ifdef ECOBOTS_WITH_RAYLIB
        if (strcmp(argv[i], "--2d") == 0) {
            lancer_2d = 1;
            srand((unsigned)time(NULL));
            executer_mode_raylib();
            return 0;
        }
#endif
    }

    srand((unsigned)time(NULL));

#ifdef ECOBOTS_WITH_RAYLIB
    lancer_2d = choisir_interface_demarrage();
    if (lancer_2d) {
        executer_mode_raylib();
    } else {
        executer_mode_console();
    }
#else
    (void)lancer_2d;
    executer_mode_console();
#endif

    return 0;
}

#include <stdio.h>
#include <conio.h>
#include <ctype.h>
#include <windows.h>
#include "affichage.h"

/* ===== Palette de couleurs console Windows (rendu 2D réaliste en tuiles 2 caractères) ===== */
#define COUL_DEFAUT         7
#define COUL_TITRE          15
#define COUL_TEXTE_VERT     10
#define COUL_ALERTE         12
#define COUL_INFO           11
#define COUL_BADGE_AUTO     (BACKGROUND_GREEN | BACKGROUND_INTENSITY)
#define COUL_BADGE_MANUEL   (BACKGROUND_BLUE | BACKGROUND_GREEN | BACKGROUND_INTENSITY)

/* Tuiles terrain / biomes */
#define TUILE_HERBE         (FOREGROUND_GREEN)
#define TUILE_HERBE_CLAIRE  (FOREGROUND_GREEN | FOREGROUND_INTENSITY)
#define TUILE_FORET         (BACKGROUND_GREEN | FOREGROUND_GREEN | FOREGROUND_INTENSITY)
#define TUILE_ROCHER        (BACKGROUND_INTENSITY | FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY)
#define TUILE_EAU           (BACKGROUND_BLUE | FOREGROUND_BLUE | FOREGROUND_GREEN | FOREGROUND_INTENSITY)
#define TUILE_SCAN          (BACKGROUND_BLUE | FOREGROUND_BLUE | FOREGROUND_GREEN | FOREGROUND_INTENSITY)

/* Tuiles infrastructures */
#define TUILE_CENTRE        (BACKGROUND_GREEN | BACKGROUND_INTENSITY)
#define TUILE_STATION       (BACKGROUND_RED | BACKGROUND_BLUE | FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY)
#define TUILE_MAISON        (BACKGROUND_RED | BACKGROUND_GREEN | FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY)

/* Tuiles agents */
#define TUILE_DRONE         (BACKGROUND_BLUE | BACKGROUND_GREEN | BACKGROUND_INTENSITY)
#define TUILE_ROBOT_VIDE    (BACKGROUND_BLUE | BACKGROUND_INTENSITY | FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY)
#define TUILE_ROBOT_ACTIF   (BACKGROUND_RED | BACKGROUND_GREEN | BACKGROUND_BLUE | BACKGROUND_INTENSITY)
#define TUILE_ROBOT_PLEIN   (BACKGROUND_RED | BACKGROUND_GREEN | BACKGROUND_INTENSITY)
#define TUILE_ROBOT_PANNE   (BACKGROUND_RED | BACKGROUND_INTENSITY | FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY)
#define TUILE_TECH          (BACKGROUND_RED | BACKGROUND_INTENSITY | FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY)

/* Tuiles déchets détectés */
#define TUILE_PLASTIQUE     (BACKGROUND_RED | FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY)
#define TUILE_VERRE         (BACKGROUND_BLUE | BACKGROUND_INTENSITY | FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY)
#define TUILE_METAL         (BACKGROUND_RED | BACKGROUND_GREEN | FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY)

static WORD attribut_initial = COUL_DEFAUT;

static void placer_curseur(int x, int y)
{
    COORD pos;
    pos.X = (SHORT)x;
    pos.Y = (SHORT)y;
    SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), pos);
}

static void definir_couleur(WORD attribut)
{
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), attribut);
}

static void definir_visibilite_curseur(int visible)
{
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_CURSOR_INFO info;
    if (GetConsoleCursorInfo(h, &info)) {
        info.bVisible = visible ? TRUE : FALSE;
        SetConsoleCursorInfo(h, &info);
    }
}

static int est_dans_zone_drone(const Simulation *s, int x, int y)
{
    int dx = x - s->drone.pos.x;
    int dy = y - s->drone.pos.y;
    return (dx >= -1 && dx <= 1 && dy >= -1 && dy <= 1);
}

static const char *nom_type_dechet(int type)
{
    switch (type) {
        case TYPE_PLASTIQUE: return "Plastique";
        case TYPE_VERRE:     return "Verre";
        case TYPE_METAL:     return "Metal";
        default:             return "Inconnu";
    }
}

static char lettre_type_dechet(int type)
{
    switch (type) {
        case TYPE_PLASTIQUE: return 'P';
        case TYPE_VERRE:     return 'V';
        case TYPE_METAL:     return 'M';
        default:             return '?';
    }
}

static const char *nom_skin_drone_console(int skin)
{
    static const char *noms[NB_SKINS_DRONE] = {"Classique", "Furtif", "Solaire", "Rescue"};
    return (skin >= 0 && skin < NB_SKINS_DRONE) ? noms[skin] : "Classique";
}

static const char *nom_skin_robot_console(int skin)
{
    static const char *noms[NB_SKINS_ROBOT] = {"Chantier", "Eco-Vert", "Titane", "Cyber-Or"};
    return (skin >= 0 && skin < NB_SKINS_ROBOT) ? noms[skin] : "Chantier";
}

static const char *etat_robot_texte(const Simulation *s, const Robot *rob)
{
    if (s->mode_pilotage == MODE_MANUEL) {
        if (s->mode_batterie && rob->batterie <= 0) {
            return "PANNE";
        }
        return (rob->id == s->robot_actif) ? "Pilote" : "En veille";
    }
    switch (rob->etat_auto) {
        case ROBOT_VERS_DECHET:  return "Vers dech.";
        case ROBOT_VERS_CENTRE:  return "Vers ctr.";
        case ROBOT_VERS_STATION: return "Recharge";
        case ROBOT_EN_PANNE:     return "PANNE";
        case ROBOT_ATTENTE:      return "Attente";
        default:                 return "Inactif";
    }
}

static void formater_barre_batterie(int val, int max, char out[9])
{
    const int nb_blocs = 6;
    int remplis = 0;
    if (max > 0 && val > 0) {
        remplis = (val * nb_blocs + max - 1) / max;
        if (remplis > nb_blocs) {
            remplis = nb_blocs;
        }
    }
    out[0] = '[';
    for (int i = 0; i < nb_blocs; i++) {
        out[1 + i] = (i < remplis) ? '#' : '-';
    }
    out[7] = ']';
    out[8] = '\0';
}

static void formater_message(const Simulation *s, char *buf, size_t taille)
{
    int rid = s->message_robot_id;
    char prefixe[16] = "";
    if (rid >= 0 && rid < NB_ROBOTS) {
        snprintf(prefixe, sizeof(prefixe), "R%d : ", rid + 1);
    }

    switch (s->message_code) {
        case MSG_DECHET_DETECTE:
            snprintf(buf, taille, "Drone : nouveau dechet detecte et ajoute a la file !");
            break;
        case MSG_DECHET_COLLECTE:
            snprintf(buf, taille, "%sdechet ramasse (+or) ! Retour au centre (CC).", prefixe);
            break;
        case MSG_DECHET_DEPOSE:
            snprintf(buf, taille, "%sdechet depose au centre (+5 or bonus) !", prefixe);
            break;
        case MSG_OBSTACLE:
            snprintf(buf, taille, "%sdeplacement bloque (obstacle naturel).", prefixe);
            break;
        case MSG_HORS_LIMITES:
            snprintf(buf, taille, "%sdeplacement bloque (bord de la reserve).", prefixe);
            break;
        case MSG_ROBOT_PLEIN:
            snprintf(buf, taille, "%sporte deja un dechet. Direction centre (CC).", prefixe);
            break;
        case MSG_DECHET_NON_DETECTE:
            snprintf(buf, taille, "%sdechet non encore detecte par le drone.", prefixe);
            break;
        case MSG_BATTERIE_VIDE:
            if (rid >= 0 && rid < NB_ROBOTS) {
                snprintf(buf, taille, "URGENCE R%d batterie vide ! Technicien en route.", rid + 1);
            } else {
                snprintf(buf, taille, "URGENCE Drone batterie vide ! Technicien en route.");
            }
            break;
        case MSG_BATTERIE_FAIBLE:
            snprintf(buf, taille, "%sbatterie <= 30%% ! Recharge sur station (++).", prefixe);
            break;
        case MSG_RECHARGE:
            snprintf(buf, taille, "%srecharge en cours sur la station (++).", prefixe);
            break;
        case MSG_RECHARGE_URGENCE:
            snprintf(buf, taille, "Technicien : depannage par cable termine !");
            break;
        case MSG_BOUTIQUE_ACHAT:
            snprintf(buf, taille, "Boutique : amelioration / skin applique a la flotte !");
            break;
        case MSG_BOUTIQUE_FONDS:
            snprintf(buf, taille, "Boutique : pieces d'or insuffisantes.");
            break;
        case MSG_COLLISION_ROBOT:
            snprintf(buf, taille, "%scollision evitee avec un autre robot de la flotte.", prefixe);
            break;
        case MSG_MODE_MANUEL:
            snprintf(buf, taille, "MODE MANUEL actif (ZQSD=Drone, TAB/1-3=Robot, Fleches).");
            break;
        case MSG_MODE_AUTO:
            snprintf(buf, taille, "MODE AUTOMATIQUE actif : flotte et drone autonomes !");
            break;
        case MSG_ROBOT_CHANGE:
            snprintf(buf, taille, "Robot actif selectionne : R%d.", rid + 1);
            break;
        default:
            if (batterie_faible_detectee(s)) {
                snprintf(buf, taille, "ATTENTION : au moins une batterie est <= 30%% !");
            } else {
                snprintf(buf, taille, "Simulation en cours...");
            }
            break;
    }
}

/* ---------- Initialisation / nettoyage console Windows ---------- */

void initialiser_console(void)
{
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    if (GetConsoleScreenBufferInfo(h, &csbi)) {
        attribut_initial = csbi.wAttributes;
    }
    SetConsoleOutputCP(65001);
    definir_visibilite_curseur(0);
    effacer_ecran();
}

void restaurer_console(void)
{
    definir_couleur(attribut_initial);
    definir_visibilite_curseur(1);
}

void effacer_ecran(void)
{
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    DWORD ecrits;
    DWORD taille;
    COORD origine = {0, 0};

    if (!GetConsoleScreenBufferInfo(h, &csbi)) {
        return;
    }
    taille = (DWORD)csbi.dwSize.X * (DWORD)csbi.dwSize.Y;
    FillConsoleOutputCharacterA(h, ' ', taille, origine, &ecrits);
    FillConsoleOutputAttribute(h, attribut_initial, taille, origine, &ecrits);
    placer_curseur(0, 0);
}

/* Adaptation : menu de démarrage offrant le choix MODE MANUEL / MODE AUTOMATIQUE */
int afficher_menu_demarrage(int *mode_batterie, int *mode_pilotage)
{
    effacer_ecran();
    definir_couleur(COUL_TEXTE_VERT);
    printf("==============================================================\n");
    printf("        ECOBOTS 2D - Flotte autonome de reserve naturelle     \n");
    printf("==============================================================\n\n");
    definir_couleur(COUL_DEFAUT);
    printf("Flotte active : %d robots cooperatifs + 1 drone de detection\n", NB_ROBOTS);
    printf("Rendu         : carte 2D coloree (forets, rochers, eau, radar)\n\n");
    printf("Choisissez votre mode de lancement :\n\n");
    definir_couleur(COUL_INFO);
    printf("  [1] MODE MANUEL      - Complet (batterie, stations, tech, boutique)\n");
    printf("  [2] MODE MANUEL      - Base    (sans contrainte de batterie)\n");
    definir_couleur(COUL_TEXTE_VERT);
    printf("  [3] MODE AUTOMATIQUE - Complet (flotte + drone autonomes + batterie)\n");
    printf("  [4] MODE AUTOMATIQUE - Base    (flotte + drone autonomes sans batterie)\n\n");
    definir_couleur(COUL_DEFAUT);
    printf("  [Q] Quitter\n\n");
    printf("Astuce : appuyez sur [M] en jeu pour basculer Manuel <-> Auto.\n\n");
    printf("Votre choix : ");
    fflush(stdout);

    while (1) {
        int c = toupper(_getch());
        if (c == '1') {
            *mode_batterie = 1;
            *mode_pilotage = MODE_MANUEL;
            effacer_ecran();
            return 1;
        }
        if (c == '2') {
            *mode_batterie = 0;
            *mode_pilotage = MODE_MANUEL;
            effacer_ecran();
            return 1;
        }
        if (c == '3') {
            *mode_batterie = 1;
            *mode_pilotage = MODE_AUTOMATIQUE;
            effacer_ecran();
            return 1;
        }
        if (c == '4') {
            *mode_batterie = 0;
            *mode_pilotage = MODE_AUTOMATIQUE;
            effacer_ecran();
            return 1;
        }
        if (c == 'Q' || c == 'X') {
            effacer_ecran();
            return 0;
        }
    }
}

/* ---------- Affichage de la carte 2D réaliste ---------- */

static void afficher_tuile(WORD couleur, char c1, char c2)
{
    definir_couleur(couleur);
    putchar(c1);
    putchar(c2);
}

void afficher_reserve(const Simulation *s)
{
    placer_curseur(0, 0);

    definir_couleur(COUL_TITRE);
    printf("ECOBOTS 2D  ");
    if (s->mode_pilotage == MODE_AUTOMATIQUE) {
        definir_couleur(COUL_BADGE_AUTO);
        printf(" MODE AUTOMATIQUE ");
    } else {
        definir_couleur(COUL_BADGE_MANUEL);
        printf("   MODE MANUEL    ");
    }
    definir_couleur(COUL_DEFAUT);
    printf("   Flotte:%d robots   Mode:%s        \n",
           NB_ROBOTS, s->mode_batterie ? "Complet" : "Base");

    /* Bordure supérieure */
    definir_couleur(COUL_DEFAUT);
    putchar('+');
    for (int x = 0; x < LARGEUR * 2; x++) {
        putchar('-');
    }
    printf("+\n");

    for (int y = 0; y < HAUTEUR; y++) {
        definir_couleur(COUL_DEFAUT);
        putchar('|');
        for (int x = 0; x < LARGEUR; x++) {
            int sur_drone = (x == s->drone.pos.x && y == s->drone.pos.y);
            int robot_id  = trouver_robot_a(s, x, y);
            int sur_tech  = (s->tech.phase != TECH_INACTIF &&
                             x == s->tech.pos.x && y == s->tech.pos.y);

            if (sur_drone && robot_id >= 0) {
                /* Drone en vol juste au-dessus du robot */
                afficher_tuile(TUILE_DRONE, 'D', (char)('1' + robot_id));
            } else if (sur_drone) {
                afficher_tuile(TUILE_DRONE, 'D', 'R');
            } else if (robot_id >= 0) {
                const Robot *rob = &s->robots[robot_id];
                WORD coul = TUILE_ROBOT_VIDE;
                if (s->mode_batterie && rob->batterie <= 0) {
                    coul = TUILE_ROBOT_PANNE;
                } else if (rob->porte_dechet) {
                    coul = TUILE_ROBOT_PLEIN;
                } else if (s->mode_pilotage == MODE_MANUEL && robot_id == s->robot_actif) {
                    coul = TUILE_ROBOT_ACTIF;
                }
                afficher_tuile(coul, 'R', (char)('1' + robot_id));
            } else if (sur_tech) {
                afficher_tuile(TUILE_TECH, 'T', 'c');
            } else {
                int cell = s->grille[y][x];
                int scan = est_dans_zone_drone(s, x, y);

                if (cell == OBSTACLE) {
                    int biome = s->decor[y][x];
                    if (biome == DECOR_EAU) {
                        afficher_tuile(TUILE_EAU, '~', '~');
                    } else if (biome == DECOR_ROCHER) {
                        afficher_tuile(TUILE_ROCHER, '/', '\\');
                    } else {
                        afficher_tuile(TUILE_FORET, '^', '^');
                    }
                } else if (cell == CENTRE) {
                    afficher_tuile(TUILE_CENTRE, 'C', 'C');
                } else if (cell == STATION) {
                    afficher_tuile(TUILE_STATION, '+', '+');
                } else if (cell == MAISON_TECH) {
                    afficher_tuile(TUILE_MAISON, 'M', 'T');
                } else if (cell == DECHET) {
                    int idx = trouver_dechet_a(s, x, y);
                    if (idx >= 0 && s->dechets[idx].detecte) {
                        int type = s->dechets[idx].type;
                        int res  = s->dechets[idx].reserve_par;
                        char c1  = lettre_type_dechet(type);
                        char c2  = (res >= 0 && res < NB_ROBOTS) ? (char)('1' + res) : '*';
                        WORD coul = TUILE_PLASTIQUE;
                        if (type == TYPE_VERRE) {
                            coul = TUILE_VERRE;
                        } else if (type == TYPE_METAL) {
                            coul = TUILE_METAL;
                        }
                        afficher_tuile(coul, c1, c2);
                    } else if (scan) {
                        afficher_tuile(TUILE_SCAN, '.', ' ');
                    } else {
                        afficher_tuile(TUILE_HERBE, '.', ' ');
                    }
                } else {
                    if (scan) {
                        afficher_tuile(TUILE_SCAN, ':', ':');
                    } else {
                        WORD herbe = ((x + y) % 2 == 0) ? TUILE_HERBE : TUILE_HERBE_CLAIRE;
                        afficher_tuile(herbe, ' ', '.');
                    }
                }
            }
        }
        definir_couleur(COUL_DEFAUT);
        printf("|\n");
    }

    /* Bordure inférieure */
    putchar('+');
    for (int x = 0; x < LARGEUR * 2; x++) {
        putchar('-');
    }
    printf("+\n");
}

/* ---------- Tableau de bord (statistiques, drone, flotte coopérative) ---------- */

void afficher_infos(const Simulation *s)
{
    int detectes_actifs = compter_dechets_detectes_actifs(s);
    int reserves        = compter_dechets_reserves(s);
    char barre[9];

    definir_couleur(COUL_TITRE);
    printf("Score:%-5d | Or:%-4d | Collectes:%-3d | Detect:%-2d (Res:%d) | Evites:%-3d\n",
           s->stats.score, s->stats.pieces_or, s->nb_collectes,
           detectes_actifs, reserves, s->stats.collisions_evitees);

    /* Ligne drone */
    definir_couleur(COUL_INFO);
    if (s->mode_batterie) {
        formater_barre_batterie(s->drone.batterie, s->drone.batterie_max, barre);
        const char *etat_d = (s->drone.batterie <= 0) ? "PANNE" :
                             (s->drone.en_recharge_auto ? "Recharge" :
                             (s->mode_pilotage == MODE_AUTOMATIQUE ? "Patrouille" : "Manuel"));
        printf("DR Drone (%2d,%2d) %s %3d/%3d | %-10s | Skin:%-9s\n",
               s->drone.pos.x, s->drone.pos.y, barre,
               s->drone.batterie, s->drone.batterie_max,
               etat_d, nom_skin_drone_console(s->drone.skin));
    } else {
        printf("DR Drone (%2d,%2d) [Sans bat.] | %-10s | Depl:%-4d             \n",
               s->drone.pos.x, s->drone.pos.y,
               (s->mode_pilotage == MODE_AUTOMATIQUE) ? "Patrouille" : "Manuel",
               s->stats.deplacements_drone);
    }

    /* Tableau de la flotte de robots */
    for (int r = 0; r < NB_ROBOTS; r++) {
        const Robot *rob = &s->robots[r];
        char marque = (s->mode_pilotage == MODE_MANUEL && r == s->robot_actif) ? '>' : ' ';
        const char *cargo = rob->porte_dechet ? nom_type_dechet(rob->type_dechet_porte) : "Vide";
        char cible_txt[16] = "-";

        if (rob->porte_dechet) {
            snprintf(cible_txt, sizeof(cible_txt), "Centre");
        } else if (rob->cible_dechet_idx >= 0 && rob->cible_dechet_idx < MAX_DECHETS) {
            const Dechet *d = &s->dechets[rob->cible_dechet_idx];
            snprintf(cible_txt, sizeof(cible_txt), "%c(%d,%d)",
                     lettre_type_dechet(d->type), d->pos.x, d->pos.y);
        }

        if (s->mode_batterie && rob->batterie <= 0) {
            definir_couleur(COUL_ALERTE);
        } else if (s->mode_pilotage == MODE_MANUEL && r == s->robot_actif) {
            definir_couleur(COUL_TITRE);
        } else {
            definir_couleur(COUL_DEFAUT);
        }

        if (s->mode_batterie) {
            formater_barre_batterie(rob->batterie, rob->batterie_max, barre);
            printf("%cR%d (%2d,%2d) %s %3d/%3d | %-9s | %-10s | Cible:%-9s\n",
                   marque, r + 1, rob->pos.x, rob->pos.y, barre,
                   rob->batterie, rob->batterie_max,
                   cargo, etat_robot_texte(s, rob), cible_txt);
        } else {
            printf("%cR%d (%2d,%2d) [Sans bat.] | %-9s | %-10s | Cible:%-9s\n",
                   marque, r + 1, rob->pos.x, rob->pos.y,
                   cargo, etat_robot_texte(s, rob), cible_txt);
        }
    }

    /* Statistiques par type et état du technicien */
    definir_couleur(COUL_DEFAUT);
    const char *tech_txt = "En maison";
    if (s->tech.phase == TECH_ALLER) {
        tech_txt = "En route";
    } else if (s->tech.phase == TECH_DEPANNAGE) {
        tech_txt = "Depannage";
    } else if (s->tech.phase == TECH_RETOUR) {
        tech_txt = "Retour";
    }
    printf("Types (Det/Col) P:%d/%d  V:%d/%d  M:%d/%d | Tech: %-10s         \n",
           s->stats.detectes[TYPE_PLASTIQUE], s->stats.collectes[TYPE_PLASTIQUE],
           s->stats.detectes[TYPE_VERRE], s->stats.collectes[TYPE_VERRE],
           s->stats.detectes[TYPE_METAL], s->stats.collectes[TYPE_METAL],
           tech_txt);

    /* Bandeau d'information */
    int alerte = (s->message_code == MSG_BATTERIE_VIDE ||
                  s->message_code == MSG_BATTERIE_FAIBLE ||
                  s->message_code == MSG_COLLISION_ROBOT ||
                  batterie_faible_detectee(s));
    char msg[128];
    formater_message(s, msg, sizeof(msg));
    definir_couleur(alerte ? COUL_ALERTE : COUL_TEXTE_VERT);
    printf("Info : %-68s\n", msg);

    /* Légende 2D + commandes */
    definir_couleur(COUL_DEFAUT);
    printf("^^=Foret /\\=Rocher ~~=Eau CC=Centre ++=Station MT=Maison P1/V2/M3=Reserve\n");
    /* Ligne de nettoyage en cas de transition d'un mode vers un autre */
    if (s->mode_pilotage == MODE_AUTOMATIQUE) {
        printf("AUTO (sans clavier) | M=Passer Manuel | B=Boutique | X=Quitter             ");
    } else {
        printf("ZQSD=Drone | TAB/1-3=Robot | Fleches=Depl | Espace=Act | M=Auto | B=Shop|X ");
    }
    fflush(stdout);
}

/* ---------- Boutique hors-plateau ---------- */

void afficher_boutique_console(Simulation *s)
{
    int ouvert = 1;
    while (ouvert) {
        effacer_ecran();
        definir_couleur(COUL_TEXTE_VERT);
        printf("================ BOUTIQUE HORS-PLATEAU (FLOTTE) ================\n");
        definir_couleur(COUL_DEFAUT);
        printf("Pieces d'or disponibles : %d or\n", s->stats.pieces_or);
        printf("(Les ameliorations robot s'appliquent aux %d robots de la flotte)\n\n", NB_ROBOTS);

        printf("Ameliorations :\n");
        printf("  [1] Vitesse Drone          (Niv %d/%d) - Prix : %d or\n",
               s->drone.niveau_vitesse, MAX_NIVEAU_AMELIO,
               cout_amelioration(AMELIO_VITESSE_DRONE, s->drone.niveau_vitesse));
        printf("  [2] Vitesse Flotte Robots  (Niv %d/%d) - Prix : %d or\n",
               s->robots[0].niveau_vitesse, MAX_NIVEAU_AMELIO,
               cout_amelioration(AMELIO_VITESSE_ROBOT, s->robots[0].niveau_vitesse));
        printf("  [3] Batterie Drone (+30)   (Niv %d/%d) - Prix : %d or\n",
               s->drone.niveau_batterie, MAX_NIVEAU_AMELIO,
               cout_amelioration(AMELIO_BAT_DRONE, s->drone.niveau_batterie));
        printf("  [4] Batterie Flotte (+30)  (Niv %d/%d) - Prix : %d or\n",
               s->robots[0].niveau_batterie, MAX_NIVEAU_AMELIO,
               cout_amelioration(AMELIO_BAT_ROBOT, s->robots[0].niveau_batterie));
        printf("  [5] Puissance Technicien   (Niv %d/%d) - Prix : %d or\n\n",
               s->tech.niveau_puissance, MAX_NIVEAU_AMELIO,
               cout_amelioration(AMELIO_PUISSANCE_TECH, s->tech.niveau_puissance));

        printf("Skins Drone  (actuel: %s) : [6] Furtif(25)  [7] Solaire(50)  [8] Rescue(80)\n",
               nom_skin_drone_console(s->drone.skin));
        printf("Skins Flotte (actuel: %s) : [9] Eco-Vert(25) [0] Titane(50)\n\n",
               nom_skin_robot_console(s->robots[0].skin));
        printf("[B / Entree] Retour a la reserve\n");
        fflush(stdout);

        int c = toupper(_getch());
        switch (c) {
            case '1': acheter_amelioration(s, AMELIO_VITESSE_DRONE); break;
            case '2': acheter_amelioration(s, AMELIO_VITESSE_ROBOT); break;
            case '3': acheter_amelioration(s, AMELIO_BAT_DRONE); break;
            case '4': acheter_amelioration(s, AMELIO_BAT_ROBOT); break;
            case '5': acheter_amelioration(s, AMELIO_PUISSANCE_TECH); break;
            case '6': acheter_ou_equiper_skin_drone(s, 1); break;
            case '7': acheter_ou_equiper_skin_drone(s, 2); break;
            case '8': acheter_ou_equiper_skin_drone(s, 3); break;
            case '9': acheter_ou_equiper_skin_robot(s, 1); break;
            case '0': acheter_ou_equiper_skin_robot(s, 2); break;
            case 'B':
            case 13:
            case 27:
                ouvert = 0;
                break;
        }
    }
    effacer_ecran();
}

/* ---------- Bilan final ---------- */

void afficher_bilan_final(const Simulation *s)
{
    effacer_ecran();
    definir_couleur(COUL_TEXTE_VERT);
    printf("==============================================================\n");
    printf("               BILAN FINAL DE LA SIMULATION 2D                \n");
    printf("==============================================================\n\n");
    definir_couleur(COUL_DEFAUT);
    printf("Mode final           : %s (%s)\n",
           (s->mode_pilotage == MODE_AUTOMATIQUE) ? "AUTOMATIQUE" : "MANUEL",
           s->mode_batterie ? "Complet" : "Base");
    printf("Score final          : %d points\n", s->stats.score);
    printf("Pieces d'or          : %d or\n", s->stats.pieces_or);
    printf("Dechets collectes    : %d\n", s->nb_collectes);
    printf("Deplacements drone   : %d\n", s->stats.deplacements_drone);
    printf("Deplacements flotte  : %d (", s->stats.deplacements_robot);
    for (int r = 0; r < NB_ROBOTS; r++) {
        printf("R%d:%d%s", r + 1, s->stats.deplacements_robots[r],
               (r + 1 < NB_ROBOTS) ? ", " : "");
    }
    printf(")\n");
    printf("Collisions evitees   : %d\n\n", s->stats.collisions_evitees);
    printf("Detail par type de dechet :\n");
    printf("  - Plastique (10 or) : %d detectes / %d collectes\n",
           s->stats.detectes[TYPE_PLASTIQUE], s->stats.collectes[TYPE_PLASTIQUE]);
    printf("  - Verre     (20 or) : %d detectes / %d collectes\n",
           s->stats.detectes[TYPE_VERRE], s->stats.collectes[TYPE_VERRE]);
    printf("  - Metal     (30 or) : %d detectes / %d collectes\n\n",
           s->stats.detectes[TYPE_METAL], s->stats.collectes[TYPE_METAL]);
    printf("Appuyez sur une touche pour fermer...");
    fflush(stdout);
    _getch();
    printf("\n");
}

/* ---------- Saisie clavier non bloquante (strictement hors de simulation.c) ---------- */

char lire_touche(void)
{
    if (!_kbhit()) {
        return 0;
    }

    int c = _getch();
    if (c == 0 || c == 224) {          /* touche spéciale (flèches) */
        switch (_getch()) {
            case 72: return FLECHE_HAUT;
            case 80: return FLECHE_BAS;
            case 75: return FLECHE_GAUCHE;
            case 77: return FLECHE_DROITE;
        }
        return 0;
    }
    if (c == '\t') {
        return TOUCHE_TAB;
    }
    return (char)toupper(c);
}

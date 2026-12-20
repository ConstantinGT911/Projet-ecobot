#include <stdlib.h>
#include "simulation.h"

/* ---------- Outils internes ---------- */

static int est_dans_grille(int x, int y)
{
    return x >= 0 && x < LARGEUR && y >= 0 && y < HAUTEUR;
}

static int robot_idx_valide(int robot_idx)
{
    return robot_idx >= 0 && robot_idx < NB_ROBOTS;
}

static int abs_int(int v)
{
    return (v < 0) ? -v : v;
}

static int distance_manhattan(Position a, Position b)
{
    return abs_int(a.x - b.x) + abs_int(a.y - b.y);
}

static int case_occupee_par_autre_robot(const Simulation *s, int x, int y, int ignorer_id)
{
    for (int i = 0; i < NB_ROBOTS; i++) {
        if (i == ignorer_id) {
            continue;
        }
        if (s->robots[i].pos.x == x && s->robots[i].pos.y == y) {
            return 1;
        }
    }
    return 0;
}

/* Marque les cases accessibles depuis (start_x, start_y) par parcours en largeur (BFS) */
static int marquer_accessibles(const int grille[HAUTEUR][LARGEUR],
                               int visite[HAUTEUR][LARGEUR],
                               int start_x, int start_y)
{
    Position file[MAX_CHEMIN];
    int debut = 0, fin = 0;
    const int dirs[4][2] = {{0, -1}, {0, 1}, {-1, 0}, {1, 0}};

    for (int y = 0; y < HAUTEUR; y++) {
        for (int x = 0; x < LARGEUR; x++) {
            visite[y][x] = 0;
        }
    }

    if (!est_dans_grille(start_x, start_y) || grille[start_y][start_x] == OBSTACLE) {
        return 0;
    }

    visite[start_y][start_x] = 1;
    file[fin++] = (Position){start_x, start_y};

    while (debut < fin) {
        Position cur = file[debut++];
        for (int i = 0; i < 4; i++) {
            int nx = cur.x + dirs[i][0];
            int ny = cur.y + dirs[i][1];
            if (est_dans_grille(nx, ny) && !visite[ny][nx] && grille[ny][nx] != OBSTACLE) {
                visite[ny][nx] = 1;
                file[fin++] = (Position){nx, ny};
            }
        }
    }

    return fin;
}

/*
 * Adaptation : BFS générique utilisé pour :
 * - le technicien (obstacles statiques),
 * - le drone autonome (obstacles statiques),
 * - les robots autonomes (obstacles statiques + évitement dynamique des autres robots).
 * Renvoie la longueur du chemin (1 si depart == arrivee), ou 0 si inaccessible.
 */
static int calculer_chemin_bfs_dynamique(const Simulation *s,
                                         Position depart, Position arrivee,
                                         int ignorer_robot_id,
                                         int bloquer_autres_robots,
                                         Position chemin[MAX_CHEMIN])
{
    int visite[HAUTEUR][LARGEUR];
    Position parent[HAUTEUR][LARGEUR];
    Position file[MAX_CHEMIN];
    int debut = 0, fin = 0;
    const int dirs[4][2] = {{0, -1}, {0, 1}, {-1, 0}, {1, 0}};

    if (!est_dans_grille(depart.x, depart.y) || !est_dans_grille(arrivee.x, arrivee.y)) {
        return 0;
    }
    if (depart.x == arrivee.x && depart.y == arrivee.y) {
        if (chemin != NULL) {
            chemin[0] = depart;
        }
        return 1;
    }
    if (s->grille[arrivee.y][arrivee.x] == OBSTACLE) {
        return 0;
    }

    for (int y = 0; y < HAUTEUR; y++) {
        for (int x = 0; x < LARGEUR; x++) {
            visite[y][x] = 0;
            parent[y][x] = (Position){-1, -1};
        }
    }

    visite[depart.y][depart.x] = 1;
    file[fin++] = depart;
    int trouve = 0;

    while (debut < fin) {
        Position cur = file[debut++];
        if (cur.x == arrivee.x && cur.y == arrivee.y) {
            trouve = 1;
            break;
        }
        for (int i = 0; i < 4; i++) {
            int nx = cur.x + dirs[i][0];
            int ny = cur.y + dirs[i][1];
            if (!est_dans_grille(nx, ny) || visite[ny][nx] || s->grille[ny][nx] == OBSTACLE) {
                continue;
            }
            if (bloquer_autres_robots &&
                !(nx == arrivee.x && ny == arrivee.y) &&
                case_occupee_par_autre_robot(s, nx, ny, ignorer_robot_id)) {
                continue;
            }
            if (bloquer_autres_robots &&
                (nx == arrivee.x && ny == arrivee.y) &&
                case_occupee_par_autre_robot(s, nx, ny, ignorer_robot_id)) {
                continue;
            }
            visite[ny][nx] = 1;
            parent[ny][nx] = cur;
            file[fin++] = (Position){nx, ny};
        }
    }

    if (!trouve) {
        return 0;
    }

    if (chemin == NULL) {
        int dist = 0;
        Position cur = arrivee;
        while (!(cur.x == depart.x && cur.y == depart.y) && dist < MAX_CHEMIN) {
            dist++;
            cur = parent[cur.y][cur.x];
            if (cur.x < 0) {
                break;
            }
        }
        return dist + 1;
    }

    Position temp[MAX_CHEMIN];
    int len = 0;
    Position cur = arrivee;
    while (!(cur.x == depart.x && cur.y == depart.y) && len < MAX_CHEMIN - 1) {
        temp[len++] = cur;
        cur = parent[cur.y][cur.x];
        if (cur.x < 0) {
            break;
        }
    }
    temp[len++] = depart;

    for (int i = 0; i < len; i++) {
        chemin[i] = temp[len - 1 - i];
    }
    return len;
}

static int calculer_chemin_bfs(const Simulation *s, Position depart, Position arrivee,
                               Position chemin[MAX_CHEMIN])
{
    int len = calculer_chemin_bfs_dynamique(s, depart, arrivee, ROBOT_AUCUN, 0, chemin);
    if (len == 0) {
        chemin[0] = depart;
        chemin[1] = arrivee;
        return 2;
    }
    return len;
}

/* Cherche la case du type demandé la plus proche en distance BFS */
static int trouver_case_plus_proche(const Simulation *s, Position depart, int type_case,
                                    int ignorer_robot_id, int preferer_libre,
                                    Position *sortie, int *distance_sortie)
{
    int meilleure_dist = MAX_CHEMIN + 1;
    int trouve = 0;

    for (int y = 0; y < HAUTEUR; y++) {
        for (int x = 0; x < LARGEUR; x++) {
            if (s->grille[y][x] != type_case) {
                continue;
            }
            if (preferer_libre && case_occupee_par_autre_robot(s, x, y, ignorer_robot_id)) {
                continue;
            }
            Position p = {x, y};
            int len = calculer_chemin_bfs_dynamique(s, depart, p, ignorer_robot_id, 0, NULL);
            if (len > 0) {
                int dist = len - 1;
                if (dist < meilleure_dist) {
                    meilleure_dist = dist;
                    *sortie = p;
                    trouve = 1;
                }
            }
        }
    }

    if (trouve && distance_sortie != NULL) {
        *distance_sortie = meilleure_dist;
    }
    return trouve;
}

/* ---------- Gestion des réservations de cibles (coopération flotte) ---------- */

static void liberer_reservation_dechet(Simulation *s, int dechet_idx)
{
    if (dechet_idx < 0 || dechet_idx >= MAX_DECHETS) {
        return;
    }
    s->dechets[dechet_idx].reserve_par = ROBOT_AUCUN;
    for (int r = 0; r < NB_ROBOTS; r++) {
        if (s->robots[r].cible_dechet_idx == dechet_idx) {
            s->robots[r].cible_dechet_idx = ROBOT_AUCUN;
        }
    }
}

static void liberer_reservation_robot(Simulation *s, int robot_idx)
{
    if (!robot_idx_valide(robot_idx)) {
        return;
    }
    int idx = s->robots[robot_idx].cible_dechet_idx;
    if (idx >= 0 && idx < MAX_DECHETS && s->dechets[idx].reserve_par == robot_idx) {
        s->dechets[idx].reserve_par = ROBOT_AUCUN;
    }
    s->robots[robot_idx].cible_dechet_idx = ROBOT_AUCUN;
}

static void reserver_dechet_pour_robot(Simulation *s, int robot_idx, int dechet_idx)
{
    if (!robot_idx_valide(robot_idx) || dechet_idx < 0 || dechet_idx >= MAX_DECHETS) {
        return;
    }
    liberer_reservation_robot(s, robot_idx);
    s->dechets[dechet_idx].reserve_par = robot_idx;
    s->robots[robot_idx].cible_dechet_idx = dechet_idx;
    s->robots[robot_idx].cible_pos = s->dechets[dechet_idx].pos;
    s->robots[robot_idx].etat_auto = ROBOT_VERS_DECHET;
}

static void nettoyer_reservations_invalides(Simulation *s)
{
    for (int r = 0; r < NB_ROBOTS; r++) {
        Robot *rob = &s->robots[r];
        int idx = rob->cible_dechet_idx;
        if (idx == ROBOT_AUCUN) {
            continue;
        }
        int invalide = (idx < 0 || idx >= MAX_DECHETS ||
                        s->dechets[idx].collecte ||
                        !s->dechets[idx].detecte ||
                        s->dechets[idx].reserve_par != r ||
                        rob->porte_dechet ||
                        (s->mode_batterie && rob->batterie <= 0));
        if (invalide) {
            if (idx >= 0 && idx < MAX_DECHETS && s->dechets[idx].reserve_par == r) {
                s->dechets[idx].reserve_par = ROBOT_AUCUN;
            }
            rob->cible_dechet_idx = ROBOT_AUCUN;
        }
    }

    for (int i = 0; i < MAX_DECHETS; i++) {
        int owner = s->dechets[i].reserve_par;
        if (owner == ROBOT_AUCUN) {
            continue;
        }
        if (s->dechets[i].collecte || !s->dechets[i].detecte ||
            !robot_idx_valide(owner) ||
            s->robots[owner].cible_dechet_idx != i) {
            s->dechets[i].reserve_par = ROBOT_AUCUN;
        }
    }
}

/* ---------- Génération de la réserve naturelle ---------- */

static Position placer_case_aleatoire(Simulation *s, int type_case)
{
    for (int essai = 0; essai < 250; essai++) {
        int x = rand() % LARGEUR;
        int y = rand() % HAUTEUR;
        if (s->grille[y][x] == LIBRE) {
            s->grille[y][x] = type_case;
            s->decor[y][x]  = DECOR_HERBE;
            return (Position){x, y};
        }
    }
    for (int y = 0; y < HAUTEUR; y++) {
        for (int x = 0; x < LARGEUR; x++) {
            if (s->grille[y][x] == LIBRE) {
                s->grille[y][x] = type_case;
                s->decor[y][x]  = DECOR_HERBE;
                return (Position){x, y};
            }
        }
    }
    return (Position){0, 0};
}

static Position trouver_case_libre_aleatoire(const Simulation *s)
{
    for (int essai = 0; essai < 300; essai++) {
        int x = rand() % LARGEUR;
        int y = rand() % HAUTEUR;
        if (s->grille[y][x] == LIBRE) {
            return (Position){x, y};
        }
    }
    for (int y = 0; y < HAUTEUR; y++) {
        for (int x = 0; x < LARGEUR; x++) {
            if (s->grille[y][x] == LIBRE) {
                return (Position){x, y};
            }
        }
    }
    return (Position){0, 0};
}

/* Trouve une case accessible libre autour d'un point (spawn de la flotte sans chevauchement) */
static Position trouver_case_depart_robot(const Simulation *s, Position origine)
{
    Position file[MAX_CHEMIN];
    int visite[HAUTEUR][LARGEUR];
    int debut = 0, fin = 0;
    const int dirs[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};

    for (int y = 0; y < HAUTEUR; y++) {
        for (int x = 0; x < LARGEUR; x++) {
            visite[y][x] = 0;
        }
    }

    if (est_dans_grille(origine.x, origine.y)) {
        visite[origine.y][origine.x] = 1;
        file[fin++] = origine;
    }

    while (debut < fin) {
        Position cur = file[debut++];
        if (s->grille[cur.y][cur.x] != OBSTACLE &&
            !case_occupee_par_autre_robot(s, cur.x, cur.y, ROBOT_AUCUN)) {
            return cur;
        }
        for (int i = 0; i < 4; i++) {
            int nx = cur.x + dirs[i][0];
            int ny = cur.y + dirs[i][1];
            if (est_dans_grille(nx, ny) && !visite[ny][nx] && s->grille[ny][nx] != OBSTACLE) {
                visite[ny][nx] = 1;
                file[fin++] = (Position){nx, ny};
            }
        }
    }

    return trouver_case_libre_aleatoire(s);
}

static void generer_reserve_aleatoire(Simulation *s)
{
    int visite[HAUTEUR][LARGEUR];
    int centre_x = LARGEUR / 2;
    int centre_y = HAUTEUR / 2;

    for (int tentative = 0; tentative < 20; tentative++) {
        for (int y = 0; y < HAUTEUR; y++) {
            for (int x = 0; x < LARGEUR; x++) {
                s->grille[y][x] = LIBRE;
                s->decor[y][x]  = DECOR_HERBE;
            }
        }

        s->grille[centre_y][centre_x] = CENTRE;

        /* Îlots d'obstacles naturels typés (forêts, rochers, plans d'eau) pour le rendu 2D */
        int nb_ilots = 16 + (rand() % 7);
        for (int i = 0; i < nb_ilots; i++) {
            int ox = rand() % LARGEUR;
            int oy = rand() % HAUTEUR;
            int taille = 2 + (rand() % 4);
            int biome = DECOR_FORET + (rand() % 3); /* FORET, ROCHER ou EAU */
            for (int t = 0; t < taille; t++) {
                if (est_dans_grille(ox, oy) && s->grille[oy][ox] == LIBRE) {
                    s->grille[oy][ox] = OBSTACLE;
                    s->decor[oy][ox]  = biome;
                }
                ox += (rand() % 3) - 1;
                oy += (rand() % 3) - 1;
            }
        }

        int accessibles = marquer_accessibles(s->grille, visite, centre_x, centre_y);
        if (accessibles >= (LARGEUR * HAUTEUR) / 2) {
            for (int y = 0; y < HAUTEUR; y++) {
                for (int x = 0; x < LARGEUR; x++) {
                    if (!visite[y][x]) {
                        s->grille[y][x] = OBSTACLE;
                        if (s->decor[y][x] == DECOR_HERBE) {
                            s->decor[y][x] = DECOR_FORET;
                        }
                    }
                }
            }
            placer_case_aleatoire(s, CENTRE);

            if (s->mode_batterie) {
                s->maison_tech = placer_case_aleatoire(s, MAISON_TECH);
                placer_case_aleatoire(s, STATION);
                placer_case_aleatoire(s, STATION);
            } else {
                s->maison_tech = (Position){centre_x, centre_y};
            }
            return;
        }
    }

    /* Carte de secours garantie connexe */
    for (int y = 0; y < HAUTEUR; y++) {
        for (int x = 0; x < LARGEUR; x++) {
            s->grille[y][x] = LIBRE;
            s->decor[y][x]  = DECOR_HERBE;
        }
    }
    s->grille[centre_y][centre_x] = CENTRE;
    if (s->mode_batterie) {
        s->grille[1][1] = MAISON_TECH;
        s->maison_tech  = (Position){1, 1};
        s->grille[2][LARGEUR - 3] = STATION;
        s->grille[HAUTEUR - 3][2] = STATION;
    } else {
        s->maison_tech = (Position){centre_x, centre_y};
    }
}

/* ---------- Initialisation, modes et apparition de déchets ---------- */

void initialiser_simulation(Simulation *s, int mode_batterie, int mode_pilotage)
{
    s->nb_dechets        = 0;
    s->nb_collectes      = 0;
    s->en_cours          = 1;
    s->mode_batterie     = mode_batterie ? 1 : 0;
    s->mode_pilotage     = (mode_pilotage == MODE_AUTOMATIQUE) ? MODE_AUTOMATIQUE : MODE_MANUEL;
    s->robot_actif       = 0;
    s->secours_cible     = SECOURS_AUCUN;
    s->secours_robot_idx = ROBOT_AUCUN;
    s->message_code      = (s->mode_pilotage == MODE_AUTOMATIQUE) ? MSG_MODE_AUTO : MSG_MODE_MANUEL;
    s->message_robot_id  = ROBOT_AUCUN;

    for (int i = 0; i < MAX_DECHETS; i++) {
        s->dechets[i].pos         = (Position){0, 0};
        s->dechets[i].type        = TYPE_PLASTIQUE;
        s->dechets[i].detecte     = 0;
        s->dechets[i].collecte    = 1;
        s->dechets[i].reserve_par = ROBOT_AUCUN;
    }

    for (int t = 0; t < NB_TYPES_DECHETS; t++) {
        s->stats.detectes[t]  = 0;
        s->stats.collectes[t] = 0;
    }
    s->stats.score              = 0;
    s->stats.pieces_or          = 0;
    s->stats.deplacements_drone = 0;
    s->stats.deplacements_robot = 0;
    s->stats.collisions_evitees = 0;
    for (int r = 0; r < NB_ROBOTS; r++) {
        s->stats.deplacements_robots[r] = 0;
    }

    for (int i = 0; i < NB_SKINS_DRONE; i++) {
        s->skins_drone_debloques[i] = (i == 0) ? 1 : 0;
    }
    for (int i = 0; i < NB_SKINS_ROBOT; i++) {
        s->skins_robot_debloques[i] = (i == 0) ? 1 : 0;
    }

    generer_reserve_aleatoire(s);

    s->drone.pos              = trouver_case_libre_aleatoire(s);
    s->drone.batterie_max     = BATTERIE_BASE;
    s->drone.batterie         = BATTERIE_BASE;
    s->drone.skin             = 0;
    s->drone.niveau_vitesse   = 1;
    s->drone.niveau_batterie  = 1;
    s->drone.en_recharge_auto = 0;
    s->drone.patrouille_bande = 0;
    s->drone.patrouille_dir   = 1;

    /* Initialisation temporaire hors grille pour éviter l'auto-collision lors du spawn */
    for (int r = 0; r < NB_ROBOTS; r++) {
        s->robots[r].pos = (Position){-1, -1};
    }

    /* Adaptation : initialisation de la flotte de NB_ROBOTS robots aux capacités identiques */
    Position depart_centre = {LARGEUR / 2, HAUTEUR / 2};
    for (int r = 0; r < NB_ROBOTS; r++) {
        Robot *rob = &s->robots[r];
        rob->id                = r;
        rob->pos               = trouver_case_depart_robot(s, depart_centre);
        rob->porte_dechet      = 0;
        rob->type_dechet_porte = TYPE_PLASTIQUE;
        rob->batterie_max      = BATTERIE_BASE;
        rob->batterie          = BATTERIE_BASE;
        rob->skin              = 0;
        rob->niveau_vitesse    = 1;
        rob->niveau_batterie   = 1;
        rob->etat_auto         = ROBOT_INACTIF;
        rob->cible_dechet_idx  = ROBOT_AUCUN;
        rob->cible_pos         = rob->pos;
        rob->bloque_tours      = 0;
    }

    s->tech.phase            = TECH_INACTIF;
    s->tech.cible            = SECOURS_AUCUN;
    s->tech.cible_robot_idx  = ROBOT_AUCUN;
    s->tech.pos              = s->maison_tech;
    s->tech.nb_etapes        = 0;
    s->tech.etape_courante   = 0;
    s->tech.niveau_puissance = 1;

    for (int i = 0; i < DECHETS_INITIAUX; i++) {
        faire_apparaitre_dechet(s);
    }

    detecter_dechets(s);
    if (s->mode_pilotage == MODE_AUTOMATIQUE) {
        assigner_cibles_robots(s);
    }
}

void definir_mode_pilotage(Simulation *s, int mode_pilotage)
{
    int nouveau = (mode_pilotage == MODE_AUTOMATIQUE) ? MODE_AUTOMATIQUE : MODE_MANUEL;
    s->mode_pilotage = nouveau;
    s->message_robot_id = ROBOT_AUCUN;

    if (nouveau == MODE_AUTOMATIQUE) {
        s->message_code = MSG_MODE_AUTO;
        assigner_cibles_robots(s);
    } else {
        s->message_code = MSG_MODE_MANUEL;
        /* En mode manuel, on relâche les réservations auto pour laisser le joueur libre */
        for (int r = 0; r < NB_ROBOTS; r++) {
            liberer_reservation_robot(s, r);
            s->robots[r].etat_auto = ROBOT_INACTIF;
            s->robots[r].bloque_tours = 0;
        }
        s->drone.en_recharge_auto = 0;
    }
}

void basculer_mode_pilotage(Simulation *s)
{
    int cible = (s->mode_pilotage == MODE_AUTOMATIQUE) ? MODE_MANUEL : MODE_AUTOMATIQUE;
    definir_mode_pilotage(s, cible);
}

void selectionner_robot_actif(Simulation *s, int robot_idx)
{
    if (!robot_idx_valide(robot_idx)) {
        return;
    }
    s->robot_actif      = robot_idx;
    s->message_code     = MSG_ROBOT_CHANGE;
    s->message_robot_id = robot_idx;
}

void selectionner_robot_suivant(Simulation *s)
{
    selectionner_robot_actif(s, (s->robot_actif + 1) % NB_ROBOTS);
}

void faire_apparaitre_dechet(Simulation *s)
{
    if (s->nb_dechets >= MAX_DECHETS) {
        return;
    }

    int slot = -1;
    for (int i = 0; i < MAX_DECHETS; i++) {
        if (s->dechets[i].collecte == 1) {
            slot = i;
            break;
        }
    }
    if (slot < 0) {
        return;
    }

    for (int essai = 0; essai < 120; essai++) {
        int x = rand() % LARGEUR;
        int y = rand() % HAUTEUR;
        int occupe_drone = (x == s->drone.pos.x && y == s->drone.pos.y);
        int occupe_robot = case_occupee_par_autre_robot(s, x, y, ROBOT_AUCUN);

        if (s->grille[y][x] == LIBRE && !occupe_drone && !occupe_robot) {
            s->grille[y][x]              = DECHET;
            s->dechets[slot].pos         = (Position){x, y};
            s->dechets[slot].type        = rand() % NB_TYPES_DECHETS;
            s->dechets[slot].detecte     = 0;
            s->dechets[slot].collecte    = 0;
            s->dechets[slot].reserve_par = ROBOT_AUCUN;
            s->nb_dechets++;
            return;
        }
    }
}

/* ---------- Gestion de la batterie et des techniciens ---------- */

void declencher_secours(Simulation *s, int cible, int robot_idx)
{
    if (!s->mode_batterie || cible == SECOURS_AUCUN) {
        return;
    }
    if (cible == SECOURS_ROBOT && !robot_idx_valide(robot_idx)) {
        return;
    }
    if (s->secours_cible != SECOURS_AUCUN && s->tech.phase != TECH_RETOUR) {
        return;
    }

    Position pos_cible = (cible == SECOURS_DRONE) ? s->drone.pos : s->robots[robot_idx].pos;
    Position depart    = (s->tech.phase == TECH_RETOUR) ? s->tech.pos : s->maison_tech;

    s->secours_cible        = cible;
    s->secours_robot_idx    = (cible == SECOURS_ROBOT) ? robot_idx : ROBOT_AUCUN;
    s->tech.cible           = cible;
    s->tech.cible_robot_idx = s->secours_robot_idx;
    s->tech.phase           = TECH_ALLER;
    s->tech.pos             = depart;
    s->tech.etape_courante  = 0;
    s->tech.nb_etapes       = calculer_chemin_bfs(s, depart, pos_cible, s->tech.chemin);
    s->message_code         = MSG_BATTERIE_VIDE;
    s->message_robot_id     = s->secours_robot_idx;
}

void avancer_technicien(Simulation *s)
{
    if (s->tech.phase == TECH_ALLER) {
        if (s->tech.etape_courante < s->tech.nb_etapes - 1) {
            s->tech.etape_courante++;
            s->tech.pos = s->tech.chemin[s->tech.etape_courante];
        } else {
            passer_phase_depannage(s);
        }
    } else if (s->tech.phase == TECH_RETOUR) {
        if (s->tech.etape_courante < s->tech.nb_etapes - 1) {
            s->tech.etape_courante++;
            s->tech.pos = s->tech.chemin[s->tech.etape_courante];
        } else {
            terminer_retour_technicien(s);
        }
    }
}

void passer_phase_depannage(Simulation *s)
{
    if (s->tech.phase == TECH_ALLER) {
        s->tech.phase = TECH_DEPANNAGE;
        if (s->tech.nb_etapes > 0) {
            s->tech.pos = s->tech.chemin[s->tech.nb_etapes - 1];
        }
    }
}

int gain_secours_technicien(const Simulation *s)
{
    int gain = GAIN_SECOURS_BASE + (s->tech.niveau_puissance - 1) * 15;
    if (gain > 100) {
        gain = 100;
    }
    return gain;
}

void terminer_secours(Simulation *s)
{
    if (!s->mode_batterie) {
        s->secours_cible        = SECOURS_AUCUN;
        s->secours_robot_idx    = ROBOT_AUCUN;
        s->tech.phase           = TECH_INACTIF;
        s->tech.cible           = SECOURS_AUCUN;
        s->tech.cible_robot_idx = ROBOT_AUCUN;
        return;
    }

    int pct = gain_secours_technicien(s);
    if (s->secours_cible == SECOURS_DRONE) {
        int val = (s->drone.batterie_max * pct) / 100;
        if (s->drone.batterie < val) {
            s->drone.batterie = val;
        }
    } else if (s->secours_cible == SECOURS_ROBOT && robot_idx_valide(s->secours_robot_idx)) {
        Robot *rob = &s->robots[s->secours_robot_idx];
        int val = (rob->batterie_max * pct) / 100;
        if (rob->batterie < val) {
            rob->batterie = val;
        }
        if (rob->etat_auto == ROBOT_EN_PANNE) {
            rob->etat_auto = ROBOT_ATTENTE;
        }
    }

    /* Priorité : si le drone ou un autre robot de la flotte est en panne, enchaîner le secours */
    if (s->drone.batterie <= 0) {
        s->tech.phase        = TECH_RETOUR;
        s->secours_cible     = SECOURS_AUCUN;
        s->secours_robot_idx = ROBOT_AUCUN;
        declencher_secours(s, SECOURS_DRONE, ROBOT_AUCUN);
        return;
    }
    for (int r = 0; r < NB_ROBOTS; r++) {
        if (s->robots[r].batterie <= 0) {
            s->tech.phase        = TECH_RETOUR;
            s->secours_cible     = SECOURS_AUCUN;
            s->secours_robot_idx = ROBOT_AUCUN;
            declencher_secours(s, SECOURS_ROBOT, r);
            return;
        }
    }

    Position pos_depart = s->tech.pos;
    s->secours_cible        = SECOURS_AUCUN;
    s->secours_robot_idx    = ROBOT_AUCUN;
    s->tech.cible           = SECOURS_AUCUN;
    s->tech.cible_robot_idx = ROBOT_AUCUN;
    s->tech.phase           = TECH_RETOUR;
    s->tech.etape_courante  = 0;
    s->tech.nb_etapes       = calculer_chemin_bfs(s, pos_depart, s->maison_tech, s->tech.chemin);
    s->message_code         = MSG_RECHARGE_URGENCE;
    s->message_robot_id     = ROBOT_AUCUN;
}

void terminer_retour_technicien(Simulation *s)
{
    if (s->tech.phase == TECH_RETOUR) {
        s->tech.phase          = TECH_INACTIF;
        s->tech.pos            = s->maison_tech;
        s->tech.nb_etapes      = 0;
        s->tech.etape_courante = 0;
    }
}

static void verifier_batterie_apres_action(Simulation *s, int x, int y,
                                           int *batterie, int batterie_max,
                                           int cible, int robot_idx)
{
    if (!s->mode_batterie) {
        return;
    }
    if (s->grille[y][x] == STATION) {
        *batterie += GAIN_RECHARGE;
        if (*batterie > batterie_max) {
            *batterie = batterie_max;
        }
        s->message_code     = MSG_RECHARGE;
        s->message_robot_id = robot_idx;
        return;
    }
    if (*batterie <= 0) {
        *batterie = 0;
        if (robot_idx_valide(robot_idx)) {
            liberer_reservation_robot(s, robot_idx);
            s->robots[robot_idx].etat_auto = ROBOT_EN_PANNE;
        }
        declencher_secours(s, cible, robot_idx);
    } else if (*batterie <= SEUIL_BATTERIE_FAIBLE && s->message_code == MSG_AUCUN) {
        s->message_code     = MSG_BATTERIE_FAIBLE;
        s->message_robot_id = robot_idx;
    }
}

/* ---------- Drone : pilotage manuel et patrouille autonome ---------- */

int deplacer_drone(Simulation *s, int dx, int dy)
{
    int nx = s->drone.pos.x + dx;
    int ny = s->drone.pos.y + dy;

    if (s->mode_batterie && s->drone.batterie <= 0) {
        declencher_secours(s, SECOURS_DRONE, ROBOT_AUCUN);
        return 0;
    }
    if (!est_dans_grille(nx, ny)) {
        s->message_code     = MSG_HORS_LIMITES;
        s->message_robot_id = ROBOT_AUCUN;
        return 0;
    }
    if (s->grille[ny][nx] == OBSTACLE) {
        s->message_code     = MSG_OBSTACLE;
        s->message_robot_id = ROBOT_AUCUN;
        return 0;
    }

    s->drone.pos.x = nx;
    s->drone.pos.y = ny;
    s->stats.deplacements_drone++;
    s->message_code     = MSG_AUCUN;
    s->message_robot_id = ROBOT_AUCUN;

    if (s->mode_batterie) {
        s->drone.batterie -= COUT_DRONE_MOUVEMENT;
        if (s->drone.batterie < 0) {
            s->drone.batterie = 0;
        }
        verifier_batterie_apres_action(s, nx, ny, &s->drone.batterie,
                                       s->drone.batterie_max, SECOURS_DRONE, ROBOT_AUCUN);
    }

    return 1;
}

void mettre_a_jour_drone_continu(Simulation *s)
{
    if (!s->mode_batterie) {
        return;
    }

    int x = s->drone.pos.x;
    int y = s->drone.pos.y;

    if (s->grille[y][x] == STATION) {
        if (s->drone.batterie < s->drone.batterie_max) {
            s->drone.batterie += GAIN_RECHARGE_DRONE_STATION;
            if (s->drone.batterie > s->drone.batterie_max) {
                s->drone.batterie = s->drone.batterie_max;
            }
        }
        return;
    }

    if (s->drone.batterie <= 0) {
        return;
    }

    s->drone.batterie -= COUT_DRONE_STATION;
    if (s->drone.batterie <= 0) {
        s->drone.batterie = 0;
        declencher_secours(s, SECOURS_DRONE, ROBOT_AUCUN);
    } else if (s->drone.batterie <= SEUIL_BATTERIE_FAIBLE && s->message_code == MSG_AUCUN) {
        s->message_code     = MSG_BATTERIE_FAIBLE;
        s->message_robot_id = ROBOT_AUCUN;
    }
}

/* Trouve un point de passage navigable sur la bande de patrouille du drone */
static int choisir_cible_patrouille_drone(const Simulation *s, Position *cible)
{
    static const int bandes_y[] = {1, 4, 7, 10, 13};
    const int nb_bandes = 5;
    int b = s->drone.patrouille_bande % nb_bandes;
    int y_cible = bandes_y[b];
    int x_pref  = (s->drone.patrouille_dir > 0) ? (LARGEUR - 2) : 1;

    /* Recherche la case non-obstacle la plus proche de l'extrémité de la bande */
    for (int decal_x = 0; decal_x < LARGEUR; decal_x++) {
        int x = (s->drone.patrouille_dir > 0) ? (x_pref - decal_x) : (x_pref + decal_x);
        if (!est_dans_grille(x, y_cible)) {
            continue;
        }
        if (s->grille[y_cible][x] != OBSTACLE) {
            if (calculer_chemin_bfs_dynamique(s, s->drone.pos, (Position){x, y_cible},
                                              ROBOT_AUCUN, 0, NULL) > 0) {
                *cible = (Position){x, y_cible};
                return 1;
            }
        }
    }
    return 0;
}

/* Adaptation : patrouille autonome du drone par balayage 3x3 + retour auto vers station */
void mettre_a_jour_drone_auto(Simulation *s)
{
    if (s->mode_pilotage != MODE_AUTOMATIQUE) {
        return;
    }
    if (s->mode_batterie && s->drone.batterie <= 0) {
        declencher_secours(s, SECOURS_DRONE, ROBOT_AUCUN);
        return;
    }

    Position chemin[MAX_CHEMIN];

    /* 1. Gestion autonome de la recharge du drone avec hystérésis */
    if (s->mode_batterie) {
        Position pos_station;
        int dist_station = 0;
        int a_station = trouver_case_plus_proche(s, s->drone.pos, STATION,
                                                 ROBOT_AUCUN, 0, &pos_station, &dist_station);
        int seuil_reprise = (s->drone.batterie_max * SEUIL_REPRISE_CHARGE) / 100;

        if (a_station && (s->drone.batterie <= SEUIL_BATTERIE_FAIBLE ||
                          s->drone.batterie <= dist_station * COUT_DRONE_MOUVEMENT + 8)) {
            s->drone.en_recharge_auto = 1;
        } else if (s->drone.en_recharge_auto && s->drone.batterie >= seuil_reprise) {
            s->drone.en_recharge_auto = 0;
        }

        if (s->drone.en_recharge_auto && a_station) {
            if (s->grille[s->drone.pos.y][s->drone.pos.x] == STATION) {
                if (s->drone.batterie < s->drone.batterie_max) {
                    s->drone.batterie += GAIN_RECHARGE_DRONE_STATION;
                    if (s->drone.batterie > s->drone.batterie_max) {
                        s->drone.batterie = s->drone.batterie_max;
                    }
                }
                return;
            }
            int len = calculer_chemin_bfs_dynamique(s, s->drone.pos, pos_station,
                                                    ROBOT_AUCUN, 0, chemin);
            if (len >= 2) {
                deplacer_drone(s, chemin[1].x - s->drone.pos.x,
                               chemin[1].y - s->drone.pos.y);
                detecter_dechets(s);
                return;
            }
        }
    }

    /* 2. Balayage systématique de la réserve par bandes (couverture complète en 3x3) */
    Position cible = s->drone.pos;
    int essais = 0;
    while (essais < 5) {
        if (choisir_cible_patrouille_drone(s, &cible) &&
            distance_manhattan(s->drone.pos, cible) > 1) {
            break;
        }
        s->drone.patrouille_bande = (s->drone.patrouille_bande + 1) % 5;
        s->drone.patrouille_dir   = -s->drone.patrouille_dir;
        essais++;
    }

    int len = calculer_chemin_bfs_dynamique(s, s->drone.pos, cible, ROBOT_AUCUN, 0, chemin);
    if (len >= 2) {
        deplacer_drone(s, chemin[1].x - s->drone.pos.x, chemin[1].y - s->drone.pos.y);
        detecter_dechets(s);
    } else {
        detecter_dechets(s);
    }
}

int trouver_dechet_a(const Simulation *s, int x, int y)
{
    for (int i = 0; i < MAX_DECHETS; i++) {
        if (!s->dechets[i].collecte &&
            s->dechets[i].pos.x == x &&
            s->dechets[i].pos.y == y) {
            return i;
        }
    }
    return -1;
}

int trouver_robot_a(const Simulation *s, int x, int y)
{
    for (int r = 0; r < NB_ROBOTS; r++) {
        if (s->robots[r].pos.x == x && s->robots[r].pos.y == y) {
            return r;
        }
    }
    return ROBOT_AUCUN;
}

void detecter_dechets(Simulation *s)
{
    for (int dy = -1; dy <= 1; dy++) {
        for (int dx = -1; dx <= 1; dx++) {
            int cx = s->drone.pos.x + dx;
            int cy = s->drone.pos.y + dy;
            if (!est_dans_grille(cx, cy)) {
                continue;
            }
            if (s->grille[cy][cx] == DECHET) {
                int idx = trouver_dechet_a(s, cx, cy);
                if (idx >= 0 && !s->dechets[idx].detecte) {
                    s->dechets[idx].detecte = 1;
                    s->stats.detectes[s->dechets[idx].type]++;
                    s->message_code     = MSG_DECHET_DETECTE;
                    s->message_robot_id = ROBOT_AUCUN;
                }
            }
        }
    }
}

/* ---------- Flotte de robots : déplacements, collisions, collecte et dépôt ---------- */

int deplacer_robot(Simulation *s, int robot_idx, int dx, int dy)
{
    if (!robot_idx_valide(robot_idx)) {
        return 0;
    }

    Robot *rob = &s->robots[robot_idx];
    int nx = rob->pos.x + dx;
    int ny = rob->pos.y + dy;

    if (s->mode_batterie && rob->batterie <= 0) {
        liberer_reservation_robot(s, robot_idx);
        rob->etat_auto = ROBOT_EN_PANNE;
        declencher_secours(s, SECOURS_ROBOT, robot_idx);
        return 0;
    }
    if (!est_dans_grille(nx, ny)) {
        s->message_code     = MSG_HORS_LIMITES;
        s->message_robot_id = robot_idx;
        return 0;
    }
    if (s->grille[ny][nx] == OBSTACLE) {
        s->message_code     = MSG_OBSTACLE;
        s->message_robot_id = robot_idx;
        return 0;
    }
    /* Adaptation : prévention stricte des collisions entre robots de la flotte */
    if (case_occupee_par_autre_robot(s, nx, ny, robot_idx)) {
        s->stats.collisions_evitees++;
        s->message_code     = MSG_COLLISION_ROBOT;
        s->message_robot_id = robot_idx;
        return 0;
    }

    rob->pos.x = nx;
    rob->pos.y = ny;
    s->stats.deplacements_robot++;
    s->stats.deplacements_robots[robot_idx]++;
    s->message_code     = MSG_AUCUN;
    s->message_robot_id = robot_idx;

    if (s->mode_batterie) {
        int cout = rob->porte_dechet ? COUT_ROBOT_CHARGE : COUT_ROBOT_VIDE;
        rob->batterie -= cout;
        if (rob->batterie < 0) {
            rob->batterie = 0;
        }
        verifier_batterie_apres_action(s, nx, ny, &rob->batterie,
                                       rob->batterie_max, SECOURS_ROBOT, robot_idx);
    }

    return 1;
}

int points_par_type(int type)
{
    switch (type) {
        case TYPE_PLASTIQUE: return 10;
        case TYPE_VERRE:     return 20;
        case TYPE_METAL:     return 30;
        default:             return 10;
    }
}

int pieces_par_type(int type)
{
    switch (type) {
        case TYPE_PLASTIQUE: return 10;
        case TYPE_VERRE:     return 20;
        case TYPE_METAL:     return 30;
        default:             return 10;
    }
}

void collecter_dechet(Simulation *s, int robot_idx)
{
    if (!robot_idx_valide(robot_idx)) {
        return;
    }

    Robot *rob = &s->robots[robot_idx];
    int x = rob->pos.x;
    int y = rob->pos.y;

    if (s->grille[y][x] != DECHET) {
        return;
    }

    int idx = trouver_dechet_a(s, x, y);
    if (idx < 0) {
        return;
    }

    if (!s->dechets[idx].detecte) {
        s->message_code     = MSG_DECHET_NON_DETECTE;
        s->message_robot_id = robot_idx;
        return;
    }

    if (rob->porte_dechet) {
        s->message_code     = MSG_ROBOT_PLEIN;
        s->message_robot_id = robot_idx;
        return;
    }

    int type = s->dechets[idx].type;
    rob->porte_dechet          = 1;
    rob->type_dechet_porte     = type;
    s->dechets[idx].collecte   = 1;
    s->grille[y][x]            = LIBRE;
    s->nb_dechets--;
    s->stats.pieces_or        += pieces_par_type(type);
    s->message_code            = MSG_DECHET_COLLECTE;
    s->message_robot_id        = robot_idx;

    /* Libère toute réservation liée à ce déchet (y compris en mode manuel) */
    liberer_reservation_dechet(s, idx);
}

void deposer_dechet(Simulation *s, int robot_idx)
{
    if (!robot_idx_valide(robot_idx)) {
        return;
    }

    Robot *rob = &s->robots[robot_idx];
    int x = rob->pos.x;
    int y = rob->pos.y;

    if (rob->porte_dechet && s->grille[y][x] == CENTRE) {
        int type = rob->type_dechet_porte;
        rob->porte_dechet      = 0;
        rob->etat_auto         = ROBOT_ATTENTE;
        s->nb_collectes++;
        s->stats.collectes[type]++;
        s->stats.score        += points_par_type(type);
        s->stats.pieces_or    += 5; /* petit bonus au dépôt */
        s->message_code        = MSG_DECHET_DEPOSE;
        s->message_robot_id    = robot_idx;
    }
}

/* ---------- Coopération et navigation autonome de la flotte ---------- */

/*
 * Adaptation : répartition coopérative des déchets détectés sur la flotte.
 * Affectation gloutonne par distance BFS minimale (robot libre <-> déchet libre)
 * garantissant l'unicité des réservations (aucun doublon de cible).
 */
void assigner_cibles_robots(Simulation *s)
{
    nettoyer_reservations_invalides(s);

    int robot_disponible[NB_ROBOTS];
    for (int r = 0; r < NB_ROBOTS; r++) {
        const Robot *rob = &s->robots[r];
        int en_panne = (s->mode_batterie && rob->batterie <= 0);
        int en_charge = (s->mode_batterie && rob->etat_auto == ROBOT_VERS_STATION);
        robot_disponible[r] = (!rob->porte_dechet && !en_panne && !en_charge &&
                               rob->cible_dechet_idx == ROBOT_AUCUN);
    }

    for (int tour = 0; tour < NB_ROBOTS; tour++) {
        int meilleur_r    = ROBOT_AUCUN;
        int meilleur_d    = -1;
        int meilleure_dist = MAX_CHEMIN + 1;

        for (int r = 0; r < NB_ROBOTS; r++) {
            if (!robot_disponible[r]) {
                continue;
            }
            for (int i = 0; i < MAX_DECHETS; i++) {
                if (s->dechets[i].collecte || !s->dechets[i].detecte ||
                    s->dechets[i].reserve_par != ROBOT_AUCUN) {
                    continue;
                }
                int len = calculer_chemin_bfs_dynamique(s, s->robots[r].pos,
                                                        s->dechets[i].pos, r, 0, NULL);
                if (len > 0) {
                    int dist = len - 1;
                    if (dist < meilleure_dist) {
                        meilleure_dist = dist;
                        meilleur_r     = r;
                        meilleur_d     = i;
                    }
                }
            }
        }

        if (meilleur_r == ROBOT_AUCUN || meilleur_d < 0) {
            break;
        }
        reserver_dechet_pour_robot(s, meilleur_r, meilleur_d);
        robot_disponible[meilleur_r] = 0;
    }
}

/* Fait faire un pas de côté libre à un robot pour débloquer un couloir étroit */
static int esquiver_lateralement(Simulation *s, int robot_idx)
{
    static const int dirs[4][2] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
    int offset = (robot_idx + s->stats.deplacements_robot) % 4;
    Robot *rob = &s->robots[robot_idx];

    for (int i = 0; i < 4; i++) {
        int k = (offset + i) % 4;
        int nx = rob->pos.x + dirs[k][0];
        int ny = rob->pos.y + dirs[k][1];
        if (est_dans_grille(nx, ny) &&
            s->grille[ny][nx] != OBSTACLE &&
            !case_occupee_par_autre_robot(s, nx, ny, robot_idx)) {
            return deplacer_robot(s, robot_idx, dirs[k][0], dirs[k][1]);
        }
    }
    return 0;
}

/* Déplace un robot d'une case vers `cible` via BFS avec évitement d'autres robots */
static int deplacer_robot_vers(Simulation *s, int robot_idx, Position cible)
{
    Robot *rob = &s->robots[robot_idx];
    rob->cible_pos = cible;

    if (rob->pos.x == cible.x && rob->pos.y == cible.y) {
        rob->bloque_tours = 0;
        return 1;
    }

    Position chemin[MAX_CHEMIN];
    /* 1. Chemin qui contourne à la fois les obstacles fixes ET les autres robots */
    int len = calculer_chemin_bfs_dynamique(s, rob->pos, cible, robot_idx, 1, chemin);
    if (len >= 2) {
        int dx = chemin[1].x - rob->pos.x;
        int dy = chemin[1].y - rob->pos.y;
        if (deplacer_robot(s, robot_idx, dx, dy)) {
            rob->bloque_tours = 0;
            return 1;
        }
    }

    /* 2. Si bloqué par un autre robot, attendre brièvement puis céder le passage */
    rob->bloque_tours++;
    if (rob->bloque_tours >= 2) {
        int bouge = esquiver_lateralement(s, robot_idx);
        if (bouge) {
            rob->bloque_tours = 0;
        }
        return bouge;
    }

    /* Comptabilise la collision potentielle évitée en attendant son tour */
    s->stats.collisions_evitees++;
    return 0;
}

static void mettre_a_jour_un_robot_auto(Simulation *s, int r)
{
    Robot *rob = &s->robots[r];

    /* 1. Robot en panne : attendre le technicien et céder sa réservation */
    if (s->mode_batterie && rob->batterie <= 0) {
        liberer_reservation_robot(s, r);
        rob->etat_auto = ROBOT_EN_PANNE;
        declencher_secours(s, SECOURS_ROBOT, r);
        return;
    }

    /* 2. Gestion autonome de la batterie avec hystérésis */
    if (s->mode_batterie) {
        int seuil_reprise = (rob->batterie_max * SEUIL_REPRISE_CHARGE) / 100;
        if (s->grille[rob->pos.y][rob->pos.x] == STATION &&
            rob->etat_auto == ROBOT_VERS_STATION) {
            if (rob->batterie < seuil_reprise) {
                rob->batterie += GAIN_RECHARGE_AUTO;
                if (rob->batterie > rob->batterie_max) {
                    rob->batterie = rob->batterie_max;
                }
                return;
            }
            rob->etat_auto = ROBOT_ATTENTE;
        }

        Position pos_station;
        int dist_station = 0;
        int a_station = trouver_case_plus_proche(s, rob->pos, STATION, r, 1,
                                                 &pos_station, &dist_station);
        if (!a_station) {
            a_station = trouver_case_plus_proche(s, rob->pos, STATION, r, 0,
                                                 &pos_station, &dist_station);
        }

        int cout_pas = rob->porte_dechet ? COUT_ROBOT_CHARGE : COUT_ROBOT_VIDE;
        int doit_recharger = a_station && (rob->batterie <= SEUIL_BATTERIE_FAIBLE ||
                                           rob->batterie <= dist_station * cout_pas + 5);

        /* Exception intelligente : si déjà adjacent au centre avec un déchet, déposer d'abord */
        if (doit_recharger && rob->porte_dechet) {
            Position pos_centre_proche;
            int dist_centre = 0;
            if (trouver_case_plus_proche(s, rob->pos, CENTRE, r, 0,
                                         &pos_centre_proche, &dist_centre) &&
                dist_centre <= 1 && rob->batterie > COUT_ROBOT_CHARGE) {
                doit_recharger = 0;
            }
        }

        if (doit_recharger && a_station) {
            if (!rob->porte_dechet) {
                liberer_reservation_robot(s, r);
            }
            rob->etat_auto = ROBOT_VERS_STATION;
            deplacer_robot_vers(s, r, pos_station);
            return;
        }
    }

    /* 3. Robot chargé : retour au centre de collecte le plus proche et dépôt */
    if (rob->porte_dechet) {
        if (s->grille[rob->pos.y][rob->pos.x] == CENTRE) {
            deposer_dechet(s, r);
            return;
        }
        Position pos_centre;
        int ok = trouver_case_plus_proche(s, rob->pos, CENTRE, r, 1, &pos_centre, NULL);
        if (!ok) {
            ok = trouver_case_plus_proche(s, rob->pos, CENTRE, r, 0, &pos_centre, NULL);
        }
        if (ok) {
            rob->etat_auto = ROBOT_VERS_CENTRE;
            deplacer_robot_vers(s, r, pos_centre);
        }
        return;
    }

    /* 4. Robot vide avec cible réservée : navigation vers le déchet et ramassage */
    if (rob->cible_dechet_idx != ROBOT_AUCUN) {
        int idx = rob->cible_dechet_idx;
        if (idx >= 0 && idx < MAX_DECHETS && !s->dechets[idx].collecte &&
            s->dechets[idx].detecte) {
            Position pos_dechet = s->dechets[idx].pos;
            rob->etat_auto = ROBOT_VERS_DECHET;
            if (rob->pos.x == pos_dechet.x && rob->pos.y == pos_dechet.y) {
                collecter_dechet(s, r);
                return;
            }
            deplacer_robot_vers(s, r, pos_dechet);
            /* Ramassage immédiat en arrivant sur la case du déchet */
            if (rob->pos.x == pos_dechet.x && rob->pos.y == pos_dechet.y) {
                collecter_dechet(s, r);
            }
            return;
        }
        liberer_reservation_robot(s, r);
    }

    /* 5. En attente : libérer la case CENTRE si un autre robot doit y déposer */
    rob->etat_auto = ROBOT_ATTENTE;
    rob->cible_pos = rob->pos;
    if (s->grille[rob->pos.y][rob->pos.x] == CENTRE) {
        esquiver_lateralement(s, r);
    }
}

void mettre_a_jour_robots_auto(Simulation *s)
{
    if (s->mode_pilotage != MODE_AUTOMATIQUE) {
        return;
    }

    assigner_cibles_robots(s);
    for (int r = 0; r < NB_ROBOTS; r++) {
        mettre_a_jour_un_robot_auto(s, r);
    }
    /* Réassignation immédiate si un robot s'est libéré ou a changé d'état */
    assigner_cibles_robots(s);
}

/* ---------- Boutique (améliorations uniformes pour toute la flotte) ---------- */

int cout_amelioration(int type_amelio, int niveau_actuel)
{
    if (niveau_actuel >= MAX_NIVEAU_AMELIO) {
        return 0;
    }
    (void)type_amelio;
    return 15 + (niveau_actuel - 1) * 15;
}

int acheter_amelioration(Simulation *s, int type_amelio)
{
    int *niveau = NULL;
    switch (type_amelio) {
        case AMELIO_VITESSE_DRONE:  niveau = &s->drone.niveau_vitesse; break;
        case AMELIO_VITESSE_ROBOT:  niveau = &s->robots[0].niveau_vitesse; break;
        case AMELIO_BAT_DRONE:      niveau = &s->drone.niveau_batterie; break;
        case AMELIO_BAT_ROBOT:      niveau = &s->robots[0].niveau_batterie; break;
        case AMELIO_PUISSANCE_TECH: niveau = &s->tech.niveau_puissance; break;
        default: return 0;
    }

    if (*niveau >= MAX_NIVEAU_AMELIO) {
        return 0;
    }

    int prix = cout_amelioration(type_amelio, *niveau);
    if (s->stats.pieces_or < prix) {
        s->message_code     = MSG_BOUTIQUE_FONDS;
        s->message_robot_id = ROBOT_AUCUN;
        return 0;
    }

    s->stats.pieces_or -= prix;

    if (type_amelio == AMELIO_VITESSE_ROBOT) {
        /* Capacités identiques maintenues sur toute la flotte */
        int nouveau_niv = s->robots[0].niveau_vitesse + 1;
        for (int r = 0; r < NB_ROBOTS; r++) {
            s->robots[r].niveau_vitesse = nouveau_niv;
        }
    } else if (type_amelio == AMELIO_BAT_ROBOT) {
        int nouveau_niv = s->robots[0].niveau_batterie + 1;
        for (int r = 0; r < NB_ROBOTS; r++) {
            s->robots[r].niveau_batterie = nouveau_niv;
            s->robots[r].batterie_max   += 30;
            s->robots[r].batterie       += 30;
            if (s->robots[r].batterie > s->robots[r].batterie_max) {
                s->robots[r].batterie = s->robots[r].batterie_max;
            }
        }
    } else if (type_amelio == AMELIO_BAT_DRONE) {
        s->drone.niveau_batterie++;
        s->drone.batterie_max += 30;
        s->drone.batterie     += 30;
        if (s->drone.batterie > s->drone.batterie_max) {
            s->drone.batterie = s->drone.batterie_max;
        }
    } else {
        (*niveau)++;
    }

    s->message_code     = MSG_BOUTIQUE_ACHAT;
    s->message_robot_id = ROBOT_AUCUN;
    return 1;
}

int cout_skin_drone(int skin)
{
    static const int prix[NB_SKINS_DRONE] = {0, 25, 50, 80};
    if (skin < 0 || skin >= NB_SKINS_DRONE) return 0;
    return prix[skin];
}

int cout_skin_robot(int skin)
{
    static const int prix[NB_SKINS_ROBOT] = {0, 25, 50, 80};
    if (skin < 0 || skin >= NB_SKINS_ROBOT) return 0;
    return prix[skin];
}

int acheter_ou_equiper_skin_drone(Simulation *s, int skin)
{
    if (skin < 0 || skin >= NB_SKINS_DRONE) {
        return 0;
    }
    if (s->skins_drone_debloques[skin]) {
        s->drone.skin = skin;
        return 1;
    }
    int prix = cout_skin_drone(skin);
    if (s->stats.pieces_or < prix) {
        s->message_code     = MSG_BOUTIQUE_FONDS;
        s->message_robot_id = ROBOT_AUCUN;
        return 0;
    }
    s->stats.pieces_or -= prix;
    s->skins_drone_debloques[skin] = 1;
    s->drone.skin = skin;
    s->message_code     = MSG_BOUTIQUE_ACHAT;
    s->message_robot_id = ROBOT_AUCUN;
    return 1;
}

int acheter_ou_equiper_skin_robot(Simulation *s, int skin)
{
    if (skin < 0 || skin >= NB_SKINS_ROBOT) {
        return 0;
    }
    if (s->skins_robot_debloques[skin]) {
        for (int r = 0; r < NB_ROBOTS; r++) {
            s->robots[r].skin = skin;
        }
        return 1;
    }
    int prix = cout_skin_robot(skin);
    if (s->stats.pieces_or < prix) {
        s->message_code     = MSG_BOUTIQUE_FONDS;
        s->message_robot_id = ROBOT_AUCUN;
        return 0;
    }
    s->stats.pieces_or -= prix;
    s->skins_robot_debloques[skin] = 1;
    for (int r = 0; r < NB_ROBOTS; r++) {
        s->robots[r].skin = skin;
    }
    s->message_code     = MSG_BOUTIQUE_ACHAT;
    s->message_robot_id = ROBOT_AUCUN;
    return 1;
}

/* ---------- Requêtes d'état ---------- */

int batterie_faible_detectee(const Simulation *s)
{
    if (!s->mode_batterie) {
        return 0;
    }
    if (s->drone.batterie > 0 && s->drone.batterie <= SEUIL_BATTERIE_FAIBLE) {
        return 1;
    }
    for (int r = 0; r < NB_ROBOTS; r++) {
        if (s->robots[r].batterie > 0 && s->robots[r].batterie <= SEUIL_BATTERIE_FAIBLE) {
            return 1;
        }
    }
    return 0;
}

int compter_dechets_detectes_actifs(const Simulation *s)
{
    int total = 0;
    for (int i = 0; i < MAX_DECHETS; i++) {
        if (!s->dechets[i].collecte && s->dechets[i].detecte) {
            total++;
        }
    }
    return total;
}

int compter_dechets_reserves(const Simulation *s)
{
    int total = 0;
    for (int i = 0; i < MAX_DECHETS; i++) {
        if (!s->dechets[i].collecte && s->dechets[i].reserve_par != ROBOT_AUCUN) {
            total++;
        }
    }
    return total;
}

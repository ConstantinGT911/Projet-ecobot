#include <math.h>
#include <stdio.h>
#include <raylib.h>
#include "affichage_raylib.h"

/*
 * ===== Rendu 2D style cartoon (raylib 5.5, 100 % procédural) =====
 * Aucune image ni police externe requise : tout est dessiné via les
 * primitives vectorielles de raylib avec contours sombres nets (COL_INK)
 * et couleurs franches. Toutes les fonctions de rendu prennent const Simulation *.
 */

/* ===== Dimensions de la fenêtre et de la grille ===== */
#define WIN_W       1280
#define WIN_H       720
#define TILE        30
#define MAP_W       (LARGEUR * TILE)
#define MAP_H       (HAUTEUR * TILE)
#define MAP_X       20
#define MAP_Y       74
#define HUD_X       938
#define HUD_Y       74
#define HUD_W       322
#define HUD_H       592

#define PI_F        3.14159265f

/* ===== Palette cartoon (contours sombres + aplats vifs) ===== */
static const Color COL_BG_OUTER     = {  45,  72,  58, 255 };
static const Color COL_PANEL_BG     = { 246, 241, 227, 255 };
static const Color COL_PANEL_DARK   = {  37,  52,  44, 255 };
static const Color COL_CARD_BG      = { 255, 252, 244, 255 };
static const Color COL_INK          = {  30,  39,  33, 255 };
static const Color COL_SHADOW       = {  20,  32,  24,  75 };

static const Color COL_GRASS_A      = { 129, 204,  98, 255 };
static const Color COL_GRASS_B      = { 116, 191,  88, 255 };
static const Color COL_GRASS_TUFT   = {  88, 158,  64, 255 };
static const Color COL_PATH         = { 224, 206, 156, 255 };
static const Color COL_PATH_EDGE    = { 184, 162, 112, 255 };

static const Color COL_WATER_DEEP   = {  52, 146, 219, 255 };
static const Color COL_WATER_LIGHT  = {  94, 184, 242, 255 };
static const Color COL_WATER_RIM    = {  33, 102, 163, 255 };

static const Color COL_ROCK_BASE    = { 128, 136, 145, 255 };
static const Color COL_ROCK_LIGHT   = { 174, 182, 190, 255 };
static const Color COL_ROCK_DARK    = {  86,  94, 102, 255 };

static const Color COL_TRUNK        = { 124,  82,  46, 255 };
static const Color COL_LEAF_DARK    = {  46, 128,  58, 255 };
static const Color COL_LEAF_MID     = {  72, 166,  72, 255 };
static const Color COL_LEAF_HI      = { 134, 214, 102, 255 };

static const Color COL_CENTRE_PAD   = { 216, 224, 214, 255 };
static const Color COL_CENTRE_GREEN = {  56, 184,  92, 255 };
static const Color COL_STATION_BG   = { 132,  82, 210, 255 };
static const Color COL_STATION_BOLT = { 255, 222,  64, 255 };
static const Color COL_ROOF_RED     = { 214,  74,  62, 255 };
static const Color COL_WALL_CREAM   = { 250, 240, 218, 255 };

static const Color COL_PLASTIQUE    = { 238,  86,  76, 255 };
static const Color COL_VERRE        = {  62, 178, 224, 255 };
static const Color COL_METAL        = { 236, 176,  52, 255 };

static const Color COL_SCAN_FILL    = {  70, 218, 242,  58 };
static const Color COL_SCAN_EDGE    = {  24, 170, 206, 220 };

/* Couleurs distinctives de badge pour identifier chaque robot de la flotte */
static Color couleur_badge_robot(int robot_id)
{
    static const Color palette[NB_ROBOTS] = {
        {  56, 134, 245, 255 },   /* R1 : bleu vif */
        { 242, 126,  52, 255 },   /* R2 : orange vif */
        { 158,  82, 228, 255 }    /* R3 : violet vif */
    };
    if (robot_id >= 0 && robot_id < NB_ROBOTS) {
        return palette[robot_id];
    }
    return palette[0];
}

static Color couleur_skin_drone(int skin)
{
    static const Color skins[NB_SKINS_DRONE] = {
        {  48, 194, 218, 255 },   /* Classique */
        {  72,  82,  98, 255 },   /* Furtif */
        { 250, 198,  52, 255 },   /* Solaire */
        { 234,  78,  72, 255 }    /* Rescue */
    };
    return (skin >= 0 && skin < NB_SKINS_DRONE) ? skins[skin] : skins[0];
}

static Color couleur_skin_robot(int skin)
{
    static const Color skins[NB_SKINS_ROBOT] = {
        { 248, 198,  56, 255 },   /* Chantier */
        {  74, 196, 108, 255 },   /* Eco-Vert */
        { 164, 176, 192, 255 },   /* Titane */
        { 236, 172,  42, 255 }    /* Cyber-Or */
    };
    return (skin >= 0 && skin < NB_SKINS_ROBOT) ? skins[skin] : skins[0];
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

static const char *nom_skin_drone(int skin)
{
    static const char *noms[NB_SKINS_DRONE] = {"Classique", "Furtif", "Solaire", "Rescue"};
    return (skin >= 0 && skin < NB_SKINS_DRONE) ? noms[skin] : "Classique";
}

static const char *nom_skin_robot(int skin)
{
    static const char *noms[NB_SKINS_ROBOT] = {"Chantier", "Eco-Vert", "Titane", "Cyber-Or"};
    return (skin >= 0 && skin < NB_SKINS_ROBOT) ? noms[skin] : "Chantier";
}

static Color couleur_batterie(int val, int max)
{
    float pct = (max > 0) ? ((float)val / (float)max) : 0.0f;
    if (pct <= 0.30f) return (Color){234, 72, 64, 255};
    if (pct <= 0.60f) return (Color){245, 184, 52, 255};
    return (Color){68, 198, 96, 255};
}

static const char *etat_robot_court(const Simulation *s, const Robot *rob)
{
    if (s->mode_batterie && rob->batterie <= 0) {
        return "PANNE";
    }
    if (s->mode_pilotage == MODE_MANUEL) {
        return (rob->id == s->robot_actif) ? "Pilote" : "Veille";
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

/* ---------- Utilitaires géométriques / dessin cartoon ---------- */

static float cell_cx(float gx) { return (float)MAP_X + (gx + 0.5f) * (float)TILE; }
static float cell_cy(float gy) { return (float)MAP_Y + (gy + 0.5f) * (float)TILE; }

static unsigned int hash_case(int x, int y)
{
    unsigned int h = (unsigned int)(x * 374761393 + y * 668265263);
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}

static float lerp_f(float a, float b, float t)
{
    if (t > 1.0f) t = 1.0f;
    return a + (b - a) * t;
}

static float lerp_angle_deg(float a, float b, float t)
{
    float diff = b - a;
    while (diff > 180.0f) diff -= 360.0f;
    while (diff < -180.0f) diff += 360.0f;
    if (t > 1.0f) t = 1.0f;
    return a + diff * t;
}

static void dessiner_ligne_pointillee(Vector2 a, Vector2 b, float epaisseur, Color coul)
{
    float dx = b.x - a.x;
    float dy = b.y - a.y;
    float dist = sqrtf(dx * dx + dy * dy);
    if (dist < 1.0f) return;

    float step = 10.0f;
    float dash = 5.0f;
    for (float d = 0.0f; d < dist; d += step) {
        float t0 = d / dist;
        float t1 = (d + dash < dist) ? ((d + dash) / dist) : 1.0f;
        Vector2 p0 = { a.x + dx * t0, a.y + dy * t0 };
        Vector2 p1 = { a.x + dx * t1, a.y + dy * t1 };
        DrawLineEx(p0, p1, epaisseur, coul);
    }
}

static void dessiner_barre_batterie(Rectangle rec, int val, int max)
{
    float ratio = (max > 0) ? ((float)val / (float)max) : 0.0f;
    if (ratio < 0.0f) ratio = 0.0f;
    if (ratio > 1.0f) ratio = 1.0f;

    DrawRectangleRounded(rec, 0.4f, 6, (Color){222, 224, 218, 255});
    if (ratio > 0.0f) {
        Rectangle fill = {rec.x + 1.5f, rec.y + 1.5f,
                          (rec.width - 3.0f) * ratio, rec.height - 3.0f};
        if (fill.width > 1.0f) {
            DrawRectangleRounded(fill, 0.4f, 6, couleur_batterie(val, max));
        }
    }
    DrawRectangleRoundedLinesEx(rec, 0.4f, 6, 1.5f, COL_INK);
}

static void formater_message_rl(const Simulation *s, char *buf, size_t taille)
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
            snprintf(buf, taille, "%sdechet ramasse (+or) ! Retour au centre.", prefixe);
            break;
        case MSG_DECHET_DEPOSE:
            snprintf(buf, taille, "%sdechet depose au centre (+5 or bonus) !", prefixe);
            break;
        case MSG_OBSTACLE:
            snprintf(buf, taille, "%sdeplacement bloque par un obstacle naturel.", prefixe);
            break;
        case MSG_HORS_LIMITES:
            snprintf(buf, taille, "%sdeplacement bloque au bord de la reserve.", prefixe);
            break;
        case MSG_ROBOT_PLEIN:
            snprintf(buf, taille, "%sporte deja un dechet ! Direction le centre.", prefixe);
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
            snprintf(buf, taille, "%sbatterie <= 30%% ! Recharge sur station.", prefixe);
            break;
        case MSG_RECHARGE:
            snprintf(buf, taille, "%srecharge en cours sur la station.", prefixe);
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
            snprintf(buf, taille, "%scollision evitee avec un autre robot.", prefixe);
            break;
        case MSG_MODE_MANUEL:
            snprintf(buf, taille, "MODE MANUEL actif (ZQSD=Drone, TAB/1-3=Robot, Fleches+Espace).");
            break;
        case MSG_MODE_AUTO:
            snprintf(buf, taille, "MODE AUTOMATIQUE actif : drone et flotte cooperatifs !");
            break;
        case MSG_ROBOT_CHANGE:
            snprintf(buf, taille, "Robot actif selectionne : R%d.", rid + 1);
            break;
        default:
            if (batterie_faible_detectee(s)) {
                snprintf(buf, taille, "ATTENTION : au moins une batterie est <= 30%% !");
            } else {
                snprintf(buf, taille, "Simulation 2D en cours...");
            }
            break;
    }
}

/* ---------- Cycle de vie fenêtre raylib ---------- */

void raylib_initialiser(EtatRenduRaylib *etat)
{
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT);
    InitWindow(WIN_W, WIN_H, "EcoBots 2D - Reserve Naturelle (Cartoon)");
    SetExitKey(0);   /* Échap géré manuellement (ferme boutique ou quitte proprement) */
    SetTargetFPS(60);

    etat->temps            = 0.0f;
    etat->initialise       = 0;
    etat->boutique_ouverte = 0;
    etat->bilan_ouvert     = 0;
    for (int r = 0; r < NB_ROBOTS; r++) {
        etat->robot_angle[r] = 0.0f;
    }
}

void raylib_fermer(void)
{
    if (IsWindowReady()) {
        CloseWindow();
    }
}

int raylib_doit_fermer(void)
{
    return WindowShouldClose();
}

float raylib_delta_temps(void)
{
    float dt = GetFrameTime();
    return (dt > 0.05f) ? 0.05f : dt;
}

/* Synchronise les coordonnées visuelles (interpolation fluide, sans toucher à Simulation) */
void raylib_synchroniser_visuel(EtatRenduRaylib *etat, const Simulation *s, float dt)
{
    etat->temps += dt;

    if (!etat->initialise) {
        etat->drone_x = (float)s->drone.pos.x;
        etat->drone_y = (float)s->drone.pos.y;
        etat->tech_x  = (float)s->tech.pos.x;
        etat->tech_y  = (float)s->tech.pos.y;
        for (int r = 0; r < NB_ROBOTS; r++) {
            etat->robot_x[r]     = (float)s->robots[r].pos.x;
            etat->robot_y[r]     = (float)s->robots[r].pos.y;
            etat->robot_angle[r] = 0.0f;
        }
        etat->initialise = 1;
        return;
    }

    float lissage = 10.0f * dt;
    etat->drone_x = lerp_f(etat->drone_x, (float)s->drone.pos.x, lissage);
    etat->drone_y = lerp_f(etat->drone_y, (float)s->drone.pos.y, lissage);
    etat->tech_x  = lerp_f(etat->tech_x,  (float)s->tech.pos.x,  lissage);
    etat->tech_y  = lerp_f(etat->tech_y,  (float)s->tech.pos.y,  lissage);

    for (int r = 0; r < NB_ROBOTS; r++) {
        float tx = (float)s->robots[r].pos.x;
        float ty = (float)s->robots[r].pos.y;
        float dx = tx - etat->robot_x[r];
        float dy = ty - etat->robot_y[r];
        if (fabsf(dx) > 0.05f || fabsf(dy) > 0.05f) {
            float cible_angle = atan2f(dy, dx) * (180.0f / PI_F);
            etat->robot_angle[r] = lerp_angle_deg(etat->robot_angle[r], cible_angle, 14.0f * dt);
        }
        etat->robot_x[r] = lerp_f(etat->robot_x[r], tx, lissage);
        etat->robot_y[r] = lerp_f(etat->robot_y[r], ty, lissage);
    }
}

/* ---------- Menu de démarrage graphique 2D ---------- */

int raylib_afficher_menu_demarrage(int *mode_batterie, int *mode_pilotage)
{
    Rectangle btn[4] = {
        { 310, 250, 660, 66 },
        { 310, 330, 660, 66 },
        { 310, 424, 660, 66 },
        { 310, 504, 660, 66 }
    };
    const char *titres[4] = {
        "[1] MODE MANUEL  -  Complet (batterie, stations, tech, boutique)",
        "[2] MODE MANUEL  -  Base    (sans contrainte de batterie)",
        "[3] MODE AUTOMATIQUE  -  Complet (flotte autonome + batterie)",
        "[4] MODE AUTOMATIQUE  -  Base    (flotte autonome sans batterie)"
    };
    const Color couleurs[4] = {
        {  66, 152, 232, 255 },
        { 102, 178, 236, 255 },
        {  64, 186,  98, 255 },
        {  98, 204, 124, 255 }
    };
    Rectangle btn_quit = { 520, 594, 240, 48 };

    while (!WindowShouldClose()) {
        Vector2 souris = GetMousePosition();
        int clic = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);

        if (IsKeyPressed(KEY_ONE) || IsKeyPressed(KEY_KP_1)) {
            *mode_batterie = 1; *mode_pilotage = MODE_MANUEL; return 1;
        }
        if (IsKeyPressed(KEY_TWO) || IsKeyPressed(KEY_KP_2)) {
            *mode_batterie = 0; *mode_pilotage = MODE_MANUEL; return 1;
        }
        if (IsKeyPressed(KEY_THREE) || IsKeyPressed(KEY_KP_3)) {
            *mode_batterie = 1; *mode_pilotage = MODE_AUTOMATIQUE; return 1;
        }
        if (IsKeyPressed(KEY_FOUR) || IsKeyPressed(KEY_KP_4)) {
            *mode_batterie = 0; *mode_pilotage = MODE_AUTOMATIQUE; return 1;
        }
        if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_Q) || IsKeyPressed(KEY_X)) {
            return 0;
        }

        if (clic) {
            for (int i = 0; i < 4; i++) {
                if (CheckCollisionPointRec(souris, btn[i])) {
                    *mode_batterie = (i % 2 == 0) ? 1 : 0;
                    *mode_pilotage = (i >= 2) ? MODE_AUTOMATIQUE : MODE_MANUEL;
                    return 1;
                }
            }
            if (CheckCollisionPointRec(souris, btn_quit)) {
                return 0;
            }
        }

        BeginDrawing();
        ClearBackground(COL_BG_OUTER);

        /* Fond cartoon décoratif */
        for (int i = 0; i < 12; i++) {
            DrawCircle(60 + i * 112, 80 + (i % 2) * 18, 46, (Color){54, 86, 68, 255});
            DrawCircle(40 + i * 118, 680 - (i % 2) * 16, 52, (Color){54, 86, 68, 255});
        }

        Rectangle panneau = { 240, 74, 800, 594 };
        DrawRectangleRounded((Rectangle){panneau.x + 6, panneau.y + 8, panneau.width, panneau.height},
                             0.06f, 12, COL_SHADOW);
        DrawRectangleRounded(panneau, 0.06f, 12, COL_PANEL_BG);
        DrawRectangleRoundedLinesEx(panneau, 0.06f, 12, 4.0f, COL_INK);

        /* En-tête titre */
        Rectangle ruban = { 300, 102, 680, 74 };
        DrawRectangleRounded(ruban, 0.2f, 10, (Color){62, 174, 90, 255});
        DrawRectangleRoundedLinesEx(ruban, 0.2f, 10, 3.0f, COL_INK);
        const char *titre = "ECOBOTS 2D";
        int tw = MeasureText(titre, 44);
        DrawText(titre, 640 - tw / 2 + 2, 118, 44, COL_INK);
        DrawText(titre, 640 - tw / 2, 116, 44, WHITE);

        const char *sous = "Protection d'une reserve naturelle - Flotte de 3 robots cooperatifs";
        int sw = MeasureText(sous, 19);
        DrawText(sous, 640 - sw / 2, 196, 19, COL_INK);

        /* Séparateur Manuel / Auto */
        DrawText("PILOTAGE JOUEUR", 316, 228, 15, (Color){44, 104, 172, 255});
        DrawText("FLOTTE AUTONOME (SANS CLAVIER)", 316, 402, 15, (Color){38, 134, 68, 255});

        for (int i = 0; i < 4; i++) {
            int survol = CheckCollisionPointRec(souris, btn[i]);
            float dy = survol ? -2.0f : 0.0f;
            Rectangle r = {btn[i].x, btn[i].y + dy, btn[i].width, btn[i].height};
            DrawRectangleRounded((Rectangle){r.x + 3, r.y + 4, r.width, r.height},
                                 0.22f, 10, COL_SHADOW);
            DrawRectangleRounded(r, 0.22f, 10, couleurs[i]);
            DrawRectangleRoundedLinesEx(r, 0.22f, 10, survol ? 3.5f : 2.5f, COL_INK);
            DrawText(titres[i], (int)r.x + 22, (int)r.y + 23, 18, WHITE);
        }

        int qhover = CheckCollisionPointRec(souris, btn_quit);
        DrawRectangleRounded(btn_quit, 0.3f, 8, qhover ? (Color){222, 82, 72, 255} : (Color){186, 86, 78, 255});
        DrawRectangleRoundedLinesEx(btn_quit, 0.3f, 8, 2.5f, COL_INK);
        const char *qt = "[Q] Quitter";
        DrawText(qt, (int)(btn_quit.x + (btn_quit.width - MeasureText(qt, 20)) / 2), (int)btn_quit.y + 14, 20, WHITE);

        EndDrawing();
    }
    return 0;
}

/* ---------- Lecture des entrées utilisateur (aucune mutation de Simulation) ---------- */

ActionRaylib raylib_lire_action(const Simulation *s, EtatRenduRaylib *etat)
{
    ActionRaylib act = { RL_ACT_AUCUNE, 0, 0, 0 };

    if (IsKeyPressed(KEY_ESCAPE)) {
        if (etat->boutique_ouverte) {
            etat->boutique_ouverte = 0;
            act.type = RL_ACT_OUVRIR_FERMER_BOUTIQUE;
            return act;
        }
        act.type = RL_ACT_QUITTER;
        return act;
    }

    if (IsKeyPressed(KEY_X)) {
        act.type = RL_ACT_QUITTER;
        return act;
    }

    if (IsKeyPressed(KEY_B)) {
        etat->boutique_ouverte = !etat->boutique_ouverte;
        act.type = RL_ACT_OUVRIR_FERMER_BOUTIQUE;
        return act;
    }

    /* Si la boutique est ouverte : raccourcis clavier ou clics */
    if (etat->boutique_ouverte) {
        if (IsKeyPressed(KEY_ENTER)) {
            etat->boutique_ouverte = 0;
            act.type = RL_ACT_OUVRIR_FERMER_BOUTIQUE;
            return act;
        }
        if (IsKeyPressed(KEY_ONE)   || IsKeyPressed(KEY_KP_1)) return (ActionRaylib){RL_ACT_BOUTIQUE_AMELIO, 0, 0, AMELIO_VITESSE_DRONE};
        if (IsKeyPressed(KEY_TWO)   || IsKeyPressed(KEY_KP_2)) return (ActionRaylib){RL_ACT_BOUTIQUE_AMELIO, 0, 0, AMELIO_VITESSE_ROBOT};
        if (IsKeyPressed(KEY_THREE) || IsKeyPressed(KEY_KP_3)) return (ActionRaylib){RL_ACT_BOUTIQUE_AMELIO, 0, 0, AMELIO_BAT_DRONE};
        if (IsKeyPressed(KEY_FOUR)  || IsKeyPressed(KEY_KP_4)) return (ActionRaylib){RL_ACT_BOUTIQUE_AMELIO, 0, 0, AMELIO_BAT_ROBOT};
        if (IsKeyPressed(KEY_FIVE)  || IsKeyPressed(KEY_KP_5)) return (ActionRaylib){RL_ACT_BOUTIQUE_AMELIO, 0, 0, AMELIO_PUISSANCE_TECH};
        if (IsKeyPressed(KEY_SIX)   || IsKeyPressed(KEY_KP_6)) return (ActionRaylib){RL_ACT_BOUTIQUE_SKIN_DRONE, 0, 0, 1};
        if (IsKeyPressed(KEY_SEVEN) || IsKeyPressed(KEY_KP_7)) return (ActionRaylib){RL_ACT_BOUTIQUE_SKIN_DRONE, 0, 0, 2};
        if (IsKeyPressed(KEY_EIGHT) || IsKeyPressed(KEY_KP_8)) return (ActionRaylib){RL_ACT_BOUTIQUE_SKIN_DRONE, 0, 0, 3};
        if (IsKeyPressed(KEY_NINE)  || IsKeyPressed(KEY_KP_9)) return (ActionRaylib){RL_ACT_BOUTIQUE_SKIN_ROBOT, 0, 0, 1};
        if (IsKeyPressed(KEY_ZERO)  || IsKeyPressed(KEY_KP_0)) return (ActionRaylib){RL_ACT_BOUTIQUE_SKIN_ROBOT, 0, 0, 2};

        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            Vector2 m = GetMousePosition();
            for (int i = 0; i < 5; i++) {
                Rectangle b = { 340, 198 + (float)i * 58, 600, 46 };
                if (CheckCollisionPointRec(m, b)) {
                    return (ActionRaylib){RL_ACT_BOUTIQUE_AMELIO, 0, 0, i};
                }
            }
            for (int sk = 0; sk < NB_SKINS_DRONE; sk++) {
                Rectangle b = { 340 + (float)sk * 152, 512, 144, 38 };
                if (CheckCollisionPointRec(m, b)) {
                    return (ActionRaylib){RL_ACT_BOUTIQUE_SKIN_DRONE, 0, 0, sk};
                }
            }
            for (int sk = 0; sk < NB_SKINS_ROBOT; sk++) {
                Rectangle b = { 340 + (float)sk * 152, 566, 144, 38 };
                if (CheckCollisionPointRec(m, b)) {
                    return (ActionRaylib){RL_ACT_BOUTIQUE_SKIN_ROBOT, 0, 0, sk};
                }
            }
            Rectangle fermer = { 550, 622, 180, 38 };
            if (CheckCollisionPointRec(m, fermer)) {
                etat->boutique_ouverte = 0;
                return (ActionRaylib){RL_ACT_OUVRIR_FERMER_BOUTIQUE, 0, 0, 0};
            }
        }
        return act;
    }

    if (IsKeyPressed(KEY_M)) {
        act.type = RL_ACT_BASCULER_MODE;
        return act;
    }

    /* Boutons cliquables en en-tête */
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        Vector2 m = GetMousePosition();
        Rectangle btn_mode = { 892, 14, 174, 42 };
        Rectangle btn_shop = { 1078, 14, 182, 42 };
        if (CheckCollisionPointRec(m, btn_mode)) {
            return (ActionRaylib){RL_ACT_BASCULER_MODE, 0, 0, 0};
        }
        if (CheckCollisionPointRec(m, btn_shop)) {
            etat->boutique_ouverte = 1;
            return (ActionRaylib){RL_ACT_OUVRIR_FERMER_BOUTIQUE, 0, 0, 0};
        }
        /* Sélection directe d'un robot par clic sur sa carte HUD ou sur la carte */
        if (s->mode_pilotage == MODE_MANUEL) {
            for (int r = 0; r < NB_ROBOTS; r++) {
                Rectangle card = { HUD_X + 12, HUD_Y + 266 + (float)r * 74, HUD_W - 24, 66 };
                if (CheckCollisionPointRec(m, card)) {
                    return (ActionRaylib){RL_ACT_ROBOT_CHOIX, 0, 0, r};
                }
                Vector2 rpos = { cell_cx(etat->robot_x[r]), cell_cy(etat->robot_y[r]) };
                if (CheckCollisionPointCircle(m, rpos, (float)TILE * 0.55f)) {
                    return (ActionRaylib){RL_ACT_ROBOT_CHOIX, 0, 0, r};
                }
            }
        }
    }

    if (s->mode_pilotage != MODE_MANUEL) {
        return act;
    }

    /* Sélection de robot actif */
    if (IsKeyPressed(KEY_TAB)) {
        return (ActionRaylib){RL_ACT_ROBOT_SUIVANT, 0, 0, 0};
    }
    if (IsKeyPressed(KEY_ONE)   || IsKeyPressed(KEY_KP_1)) return (ActionRaylib){RL_ACT_ROBOT_CHOIX, 0, 0, 0};
    if (IsKeyPressed(KEY_TWO)   || IsKeyPressed(KEY_KP_2)) return (ActionRaylib){RL_ACT_ROBOT_CHOIX, 0, 0, 1};
    if (IsKeyPressed(KEY_THREE) || IsKeyPressed(KEY_KP_3)) return (ActionRaylib){RL_ACT_ROBOT_CHOIX, 0, 0, 2};

    /* Pilotage drone : compatible AZERTY (ZQSD) et QWERTY (WASD) */
    if (IsKeyPressed(KEY_W) || IsKeyPressed(KEY_Z)) return (ActionRaylib){RL_ACT_DRONE_DEPL,  0, -1, 0};
    if (IsKeyPressed(KEY_S))                        return (ActionRaylib){RL_ACT_DRONE_DEPL,  0,  1, 0};
    if (IsKeyPressed(KEY_A) || IsKeyPressed(KEY_Q)) return (ActionRaylib){RL_ACT_DRONE_DEPL, -1,  0, 0};
    if (IsKeyPressed(KEY_D))                        return (ActionRaylib){RL_ACT_DRONE_DEPL,  1,  0, 0};

    /* Pilotage robot actif (flèches + Espace) */
    if (IsKeyPressed(KEY_UP))    return (ActionRaylib){RL_ACT_ROBOT_DEPL,  0, -1, 0};
    if (IsKeyPressed(KEY_DOWN))  return (ActionRaylib){RL_ACT_ROBOT_DEPL,  0,  1, 0};
    if (IsKeyPressed(KEY_LEFT))  return (ActionRaylib){RL_ACT_ROBOT_DEPL, -1,  0, 0};
    if (IsKeyPressed(KEY_RIGHT)) return (ActionRaylib){RL_ACT_ROBOT_DEPL,  1,  0, 0};
    if (IsKeyPressed(KEY_SPACE)) return (ActionRaylib){RL_ACT_ROBOT_ACTION, 0, 0, 0};

    return act;
}

/* ---------- Dessin du terrain et des biomes cartoon ---------- */

static int est_pres_infrastructure(const Simulation *s, int x, int y)
{
    for (int dy = -1; dy <= 1; dy++) {
        for (int dx = -1; dx <= 1; dx++) {
            int nx = x + dx;
            int ny = y + dy;
            if (nx < 0 || nx >= LARGEUR || ny < 0 || ny >= HAUTEUR) continue;
            int cell = s->grille[ny][nx];
            if (cell == CENTRE || cell == STATION || cell == MAISON_TECH) {
                return 1;
            }
        }
    }
    return 0;
}

static void dessiner_arbre(float cx, float cy)
{
    /* Ombre portée cartoon */
    DrawEllipse((int)cx + 2, (int)cy + 11, 11, 5, COL_SHADOW);
    /* Tronc */
    DrawRectangleRounded((Rectangle){cx - 3.5f, cy + 1.0f, 7.0f, 11.0f}, 0.3f, 4, COL_TRUNK);
    DrawRectangleRoundedLinesEx((Rectangle){cx - 3.5f, cy + 1.0f, 7.0f, 11.0f}, 0.3f, 4, 1.5f, COL_INK);
    /* Feuillage superposé à contour sombre */
    DrawCircle((int)cx - 6, (int)cy, 8, COL_INK);
    DrawCircle((int)cx + 6, (int)cy + 1, 7, COL_INK);
    DrawCircle((int)cx, (int)cy - 6, 10, COL_INK);

    DrawCircle((int)cx - 6, (int)cy, 6.2f, COL_LEAF_DARK);
    DrawCircle((int)cx + 6, (int)cy + 1, 5.4f, COL_LEAF_DARK);
    DrawCircle((int)cx, (int)cy - 6, 8.2f, COL_LEAF_MID);
    DrawCircle((int)cx - 3, (int)cy - 9, 3.2f, COL_LEAF_HI);
}

static void dessiner_rocher(float cx, float cy)
{
    DrawEllipse((int)cx + 1, (int)cy + 10, 12, 5, COL_SHADOW);
    /* Bloc rocheux cel-shaded en deux plans */
    Vector2 base = {cx, cy + 1.0f};
    DrawPoly(base, 6, 12.5f, 12.0f, COL_ROCK_DARK);
    DrawPoly((Vector2){cx - 1.5f, cy - 2.0f}, 6, 9.5f, 12.0f, COL_ROCK_BASE);
    DrawPoly((Vector2){cx - 3.0f, cy - 4.5f}, 5, 4.8f, 20.0f, COL_ROCK_LIGHT);
    DrawPolyLinesEx(base, 6, 12.5f, 12.0f, 2.0f, COL_INK);
}

static void dessiner_eau(int x, int y, float temps)
{
    float px = (float)(MAP_X + x * TILE);
    float py = (float)(MAP_Y + y * TILE);
    DrawRectangle((int)px, (int)py, TILE, TILE, COL_WATER_DEEP);
    /* Bordure de berge */
    DrawRectangleLines((int)px, (int)py, TILE, TILE, COL_WATER_RIM);
    /* Reflets animés façon vagues cartoon */
    float phase = temps * 2.4f + (float)(x * 0.7f + y * 1.1f);
    float ox = sinf(phase) * 2.5f;
    DrawLineEx((Vector2){px + 5 + ox, py + 10}, (Vector2){px + 15 + ox, py + 10}, 2.0f, COL_WATER_LIGHT);
    DrawLineEx((Vector2){px + 14 - ox, py + 20}, (Vector2){px + 25 - ox, py + 20}, 2.0f, COL_WATER_LIGHT);
}

static void dessiner_centre(float cx, float cy)
{
    Rectangle pad = {cx - 14, cy - 14, 28, 28};
    DrawRectangleRounded(pad, 0.25f, 6, COL_CENTRE_PAD);
    DrawRectangleRoundedLinesEx(pad, 0.25f, 6, 2.0f, COL_INK);

    DrawCircle((int)cx, (int)cy, 9.5f, COL_CENTRE_GREEN);
    DrawCircleLinesV((Vector2){cx, cy}, 9.5f, COL_INK);
    /* Symbole de recyclage / dépôt stylisé (triangle + C) */
    DrawPolyLinesEx((Vector2){cx, cy + 0.5f}, 3, 5.5f, -90.0f, 1.8f, WHITE);
    DrawText("C", (int)cx - 3, (int)cy - 12, 9, COL_INK);
}

static void dessiner_station(float cx, float cy, float temps)
{
    float pulse = 0.5f + 0.5f * sinf(temps * 4.0f);
    DrawCircleLinesV((Vector2){cx, cy}, 12.0f + pulse * 3.0f, (Color){255, 222, 64, 150});

    Rectangle pad = {cx - 13, cy - 13, 26, 26};
    DrawRectangleRounded(pad, 0.35f, 8, COL_STATION_BG);
    DrawRectangleRoundedLinesEx(pad, 0.35f, 8, 2.0f, COL_INK);

    /* Éclair vectoriel */
    DrawTriangle((Vector2){cx + 1, cy - 9}, (Vector2){cx - 6, cy + 1}, (Vector2){cx + 1, cy + 1}, COL_STATION_BOLT);
    DrawTriangle((Vector2){cx - 1, cy + 9}, (Vector2){cx + 6, cy - 1}, (Vector2){cx - 1, cy - 1}, COL_STATION_BOLT);
}

static void dessiner_maison_tech(float cx, float cy, float temps)
{
    DrawEllipse((int)cx + 1, (int)cy + 12, 13, 4, COL_SHADOW);
    /* Cheminée + petite fumée cartoon */
    DrawRectangle((int)cx + 5, (int)cy - 12, 5, 8, COL_ROCK_DARK);
    DrawRectangleLines((int)cx + 5, (int)cy - 12, 5, 8, COL_INK);
    float puff = fmodf(temps * 12.0f, 10.0f);
    DrawCircle((int)(cx + 8 + sinf(temps * 2.0f) * 2.0f), (int)(cy - 14 - puff), 3.0f, (Color){255, 255, 255, 160});

    /* Murs */
    Rectangle mur = {cx - 11, cy - 2, 22, 14};
    DrawRectangleRounded(mur, 0.15f, 4, COL_WALL_CREAM);
    DrawRectangleRoundedLinesEx(mur, 0.15f, 4, 2.0f, COL_INK);
    /* Porte */
    DrawRectangle((int)cx - 3, (int)cy + 3, 6, 9, COL_TRUNK);
    DrawRectangleLines((int)cx - 3, (int)cy + 3, 6, 9, COL_INK);
    /* Fenêtre */
    DrawRectangle((int)cx + 4, (int)cy + 1, 5, 5, (Color){126, 206, 246, 255});
    /* Toit triangulaire rouge */
    DrawTriangle((Vector2){cx, cy - 13}, (Vector2){cx - 14, cy - 1}, (Vector2){cx + 14, cy - 1}, COL_ROOF_RED);
    DrawTriangleLines((Vector2){cx, cy - 13}, (Vector2){cx - 14, cy - 1}, (Vector2){cx + 14, cy - 1}, COL_INK);
}

static void dessiner_terrain(const Simulation *s, float temps)
{
    /* Cadre cartoon de la réserve */
    DrawRectangleRounded((Rectangle){MAP_X - 5, MAP_Y - 5, MAP_W + 10, MAP_H + 10}, 0.025f, 8, COL_SHADOW);
    DrawRectangleRounded((Rectangle){MAP_X - 4, MAP_Y - 4, MAP_W + 8, MAP_H + 8}, 0.025f, 8, COL_INK);

    for (int y = 0; y < HAUTEUR; y++) {
        for (int x = 0; x < LARGEUR; x++) {
            int px = MAP_X + x * TILE;
            int py = MAP_Y + y * TILE;
            float cx = cell_cx((float)x);
            float cy = cell_cy((float)y);
            Color sol = ((x + y) % 2 == 0) ? COL_GRASS_A : COL_GRASS_B;
            DrawRectangle(px, py, TILE, TILE, sol);

            /* Petits chemins sableux autour des infrastructures clés */
            if (s->grille[y][x] != OBSTACLE && est_pres_infrastructure(s, x, y)) {
                DrawRectangleRounded((Rectangle){(float)px + 2, (float)py + 2, TILE - 4, TILE - 4},
                                     0.35f, 6, COL_PATH);
                DrawRectangleRoundedLinesEx((Rectangle){(float)px + 2, (float)py + 2, TILE - 4, TILE - 4},
                                            0.35f, 6, 1.0f, COL_PATH_EDGE);
            } else if (s->grille[y][x] == LIBRE) {
                unsigned int h = hash_case(x, y);
                if (h % 5 == 0) {
                    DrawLineEx((Vector2){cx - 5, cy + 5}, (Vector2){cx - 3, cy}, 1.5f, COL_GRASS_TUFT);
                    DrawLineEx((Vector2){cx - 3, cy + 5}, (Vector2){cx - 1, cy + 1}, 1.5f, COL_GRASS_TUFT);
                } else if (h % 19 == 0) {
                    DrawCircle((int)cx + 6, (int)cy - 5, 2.5f, (Color){255, 248, 198, 255});
                    DrawCircle((int)cx + 6, (int)cy - 5, 1.0f, (Color){248, 190, 42, 255});
                }
            }

            if (s->grille[y][x] == OBSTACLE) {
                if (s->decor[y][x] == DECOR_EAU) {
                    dessiner_eau(x, y, temps);
                } else if (s->decor[y][x] == DECOR_ROCHER) {
                    dessiner_rocher(cx, cy);
                } else {
                    dessiner_arbre(cx, cy);
                }
            } else if (s->grille[y][x] == CENTRE) {
                dessiner_centre(cx, cy);
            } else if (s->grille[y][x] == STATION) {
                dessiner_station(cx, cy, temps);
            } else if (s->grille[y][x] == MAISON_TECH) {
                dessiner_maison_tech(cx, cy, temps);
            }
        }
    }
}

/* ---------- Dessin des déchets, liens coopératifs et entités ---------- */

static void dessiner_icone_dechet(float cx, float cy, int type, float echelle)
{
    if (type == TYPE_PLASTIQUE) {
        /* Bouteille plastique rouge */
        Rectangle corps = {cx - 5 * echelle, cy - 6 * echelle, 10 * echelle, 13 * echelle};
        DrawRectangleRounded(corps, 0.45f, 6, COL_PLASTIQUE);
        DrawRectangleRoundedLinesEx(corps, 0.45f, 6, 1.5f, COL_INK);
        DrawRectangle((int)(cx - 2.5f * echelle), (int)(cy - 9 * echelle), (int)(5 * echelle), (int)(4 * echelle), WHITE);
        DrawRectangleLines((int)(cx - 2.5f * echelle), (int)(cy - 9 * echelle), (int)(5 * echelle), (int)(4 * echelle), COL_INK);
        DrawLineEx((Vector2){cx - 4 * echelle, cy}, (Vector2){cx + 4 * echelle, cy}, 1.5f, (Color){255, 224, 220, 255});
    } else if (type == TYPE_VERRE) {
        /* Bocal/bouteille verre cyan */
        DrawCircle((int)cx, (int)(cy + 2 * echelle), 6.5f * echelle, COL_VERRE);
        DrawCircleLinesV((Vector2){cx, cy + 2 * echelle}, 6.5f * echelle, COL_INK);
        DrawRectangle((int)(cx - 3 * echelle), (int)(cy - 8 * echelle), (int)(6 * echelle), (int)(6 * echelle), COL_VERRE);
        DrawRectangleLines((int)(cx - 3 * echelle), (int)(cy - 8 * echelle), (int)(6 * echelle), (int)(6 * echelle), COL_INK);
        DrawCircle((int)(cx - 2 * echelle), (int)(cy + 1 * echelle), 1.8f * echelle, (Color){228, 250, 255, 255});
    } else {
        /* Canette métal dorée */
        Rectangle can = {cx - 5.5f * echelle, cy - 7 * echelle, 11 * echelle, 14 * echelle};
        DrawRectangleRounded(can, 0.35f, 6, COL_METAL);
        DrawRectangleRoundedLinesEx(can, 0.35f, 6, 1.5f, COL_INK);
        DrawEllipse((int)cx, (int)(cy - 6 * echelle), 5.0f * echelle, 2.2f * echelle, (Color){248, 232, 168, 255});
        DrawLineEx((Vector2){cx - 4 * echelle, cy + 1 * echelle}, (Vector2){cx + 4 * echelle, cy + 1 * echelle}, 1.8f, COL_INK);
    }
}

static void dessiner_dechets(const Simulation *s, float temps)
{
    for (int i = 0; i < MAX_DECHETS; i++) {
        const Dechet *d = &s->dechets[i];
        if (d->collecte) continue;

        float cx = cell_cx((float)d->pos.x);
        float cy = cell_cy((float)d->pos.y);

        if (!d->detecte) {
            /* Déchet non détecté : silhouette discrète avec '?' */
            DrawCircle((int)cx, (int)cy + 2, 7.0f, (Color){68, 92, 62, 150});
            DrawCircleLinesV((Vector2){cx, cy + 2}, 7.0f, (Color){34, 48, 34, 160});
            DrawText("?", (int)cx - 3, (int)cy - 3, 10, (Color){230, 238, 224, 190});
            continue;
        }

        float bob = sinf(temps * 4.2f + (float)i) * 1.6f;
        DrawEllipse((int)cx, (int)cy + 9, 8, 3.5f, COL_SHADOW);
        dessiner_icone_dechet(cx, cy + bob, d->type, 1.0f);

        /* Badge numérique montrant quel robot a réservé la cible */
        if (d->reserve_par >= 0 && d->reserve_par < NB_ROBOTS) {
            Color cb = couleur_badge_robot(d->reserve_par);
            DrawCircle((int)cx + 9, (int)cy - 9, 6.5f, cb);
            DrawCircleLinesV((Vector2){cx + 9, cy - 9}, 6.5f, COL_INK);
            char txt[2] = { (char)('1' + d->reserve_par), '\0' };
            DrawText(txt, (int)cx + 7, (int)cy - 13, 9, WHITE);
        }
    }
}

/* Lignes pointillées montrant visuellement la répartition coopérative des cibles */
static void dessiner_liens_cooperation(const Simulation *s, const EtatRenduRaylib *etat)
{
    if (s->mode_pilotage != MODE_AUTOMATIQUE) return;

    for (int r = 0; r < NB_ROBOTS; r++) {
        const Robot *rob = &s->robots[r];
        if (s->mode_batterie && rob->batterie <= 0) continue;

        Vector2 depart = { cell_cx(etat->robot_x[r]), cell_cy(etat->robot_y[r]) };
        Color c = couleur_badge_robot(r);
        c.a = 145;

        if (rob->etat_auto == ROBOT_VERS_DECHET &&
            rob->cible_dechet_idx >= 0 && rob->cible_dechet_idx < MAX_DECHETS) {
            const Dechet *d = &s->dechets[rob->cible_dechet_idx];
            if (!d->collecte) {
                Vector2 arr = { cell_cx((float)d->pos.x), cell_cy((float)d->pos.y) };
                dessiner_ligne_pointillee(depart, arr, 2.0f, c);
            }
        } else if (rob->etat_auto == ROBOT_VERS_CENTRE || rob->etat_auto == ROBOT_VERS_STATION) {
            Vector2 arr = { cell_cx((float)rob->cible_pos.x), cell_cy((float)rob->cible_pos.y) };
            dessiner_ligne_pointillee(depart, arr, 1.8f, c);
        }
    }
}

static void dessiner_robot(const Simulation *s, const Robot *rob,
                           float gx, float gy, float angle_deg, float temps)
{
    float cx = cell_cx(gx);
    float cy = cell_cy(gy);
    Color badge = couleur_badge_robot(rob->id);
    Color corps = couleur_skin_robot(rob->skin);
    int en_panne = (s->mode_batterie && rob->batterie <= 0);
    int est_actif = (s->mode_pilotage == MODE_MANUEL && rob->id == s->robot_actif);

    /* Halo de sélection en mode manuel */
    if (est_actif) {
        float pulse = 1.0f + sinf(temps * 6.0f) * 1.5f;
        DrawCircleLinesV((Vector2){cx, cy}, 15.5f + pulse, WHITE);
        DrawCircleLinesV((Vector2){cx, cy}, 17.0f + pulse, badge);
    }

    /* Ombre */
    DrawEllipse((int)cx + 1, (int)cy + 10, 11, 5, COL_SHADOW);

    /* Chenilles / roues orientées */
    float rad = angle_deg * (PI_F / 180.0f);
    float fx = cosf(rad), fy = sinf(rad);       /* avant */
    float rx = -fy, ry = fx;                    /* droite */

    Rectangle chassis = {cx - 10, cy - 10, 20, 20};
    DrawRectanglePro((Rectangle){cx + rx * 8.5f, cy + ry * 8.5f, 18, 5}, (Vector2){9, 2.5f}, angle_deg, COL_INK);
    DrawRectanglePro((Rectangle){cx - rx * 8.5f, cy - ry * 8.5f, 18, 5}, (Vector2){9, 2.5f}, angle_deg, COL_INK);

    /* Châssis cartoon orienté */
    DrawRectanglePro((Rectangle){cx, cy, 20, 17}, (Vector2){10, 8.5f}, angle_deg, en_panne ? (Color){222, 82, 74, 255} : corps);
    DrawRectanglePro((Rectangle){cx + fx * 3.0f, cy + fy * 3.0f, 8, 12}, (Vector2){4, 6}, angle_deg, (Color){255, 255, 255, 90});

    /* Contour et visière avant indiquant l'orientation */
    DrawRectangleRoundedLinesEx(chassis, 0.35f, 6, 2.0f, COL_INK);
    DrawCircle((int)(cx + fx * 9.5f), (int)(cy + fy * 9.5f), 4.0f, badge);
    DrawCircleLinesV((Vector2){cx + fx * 9.5f, cy + fy * 9.5f}, 4.0f, COL_INK);

    /* Pince / flèche frontale */
    DrawLineEx((Vector2){cx + fx * 10 + rx * 4, cy + fy * 10 + ry * 4},
               (Vector2){cx + fx * 14 + rx * 3, cy + fy * 14 + ry * 3}, 2.2f, COL_INK);
    DrawLineEx((Vector2){cx + fx * 10 - rx * 4, cy + fy * 10 - ry * 4},
               (Vector2){cx + fx * 14 - rx * 3, cy + fy * 14 - ry * 3}, 2.2f, COL_INK);

    /* Badge numéro R1/R2/R3 centré */
    DrawCircle((int)cx - 1, (int)cy - 1, 7.5f, badge);
    DrawCircleLinesV((Vector2){cx - 1, cy - 1}, 7.5f, COL_INK);
    char num[2] = { (char)('1' + rob->id), '\0' };
    DrawText(num, (int)cx - 3, (int)cy - 5, 10, WHITE);

    /* Déchet transporté affiché sur le dos du robot */
    if (rob->porte_dechet) {
        dessiner_icone_dechet(cx + 8, cy - 10, rob->type_dechet_porte, 0.65f);
    }

    /* Indicateur de panne clignotant */
    if (en_panne && ((int)(temps * 5.0f) % 2 == 0)) {
        DrawCircle((int)cx + 9, (int)cy - 10, 6.5f, (Color){234, 62, 54, 255});
        DrawCircleLinesV((Vector2){cx + 9, cy - 10}, 6.5f, COL_INK);
        DrawText("!", (int)cx + 8, (int)cy - 15, 10, WHITE);
    } else if (s->mode_batterie && rob->batterie < rob->batterie_max) {
        dessiner_barre_batterie((Rectangle){cx - 12, cy + 12, 24, 5}, rob->batterie, rob->batterie_max);
    }
}

static void dessiner_halo_drone(float gx, float gy, float temps)
{
    /* Zone 3x3 exacte (case courante + 8 voisines) */
    float x = cell_cx(gx) - 1.5f * (float)TILE;
    float y = cell_cy(gy) - 1.5f * (float)TILE;
    float w = 3.0f * (float)TILE;
    Rectangle zone = { x, y, w, w };

    DrawRectangleRounded(zone, 0.14f, 8, COL_SCAN_FILL);
    DrawRectangleRoundedLinesEx(zone, 0.14f, 8, 2.5f, COL_SCAN_EDGE);

    /* Onde radar circulaire animée à l'intérieur du halo */
    float r = fmodf(temps * 26.0f, 38.0f) + 6.0f;
    unsigned char alpha = (unsigned char)((1.0f - (r - 6.0f) / 38.0f) * 140.0f);
    DrawCircleLinesV((Vector2){cell_cx(gx), cell_cy(gy)}, r, (Color){255, 255, 255, alpha});
}

static void dessiner_drone(const Simulation *s, float gx, float gy, float temps)
{
    float cx = cell_cx(gx);
    float cy = cell_cy(gy);
    float hover = sinf(temps * 5.0f) * 2.2f;
    Color body = couleur_skin_drone(s->drone.skin);
    int en_panne = (s->mode_batterie && s->drone.batterie <= 0);

    /* Ombre au sol (effet d'altitude cartoon) */
    DrawEllipse((int)cx + 4, (int)cy + 12, 11, 5, COL_SHADOW);

    float dy = cy - 4.0f + hover;
    float bras = 11.0f;
    Vector2 rotors[4] = {
        {cx - bras, dy - 7}, {cx + bras, dy - 7},
        {cx - bras, dy + 7}, {cx + bras, dy + 7}
    };

    /* Bras */
    for (int i = 0; i < 4; i++) {
        DrawLineEx((Vector2){cx, dy}, rotors[i], 3.5f, COL_INK);
    }
    /* Hélices en rotation */
    float spin = temps * 22.0f;
    for (int i = 0; i < 4; i++) {
        DrawCircle((int)rotors[i].x, (int)rotors[i].y, 6.0f, (Color){225, 248, 255, 160});
        DrawCircleLinesV(rotors[i], 6.0f, COL_INK);
        float a = spin + (float)i * 1.1f;
        DrawLineEx((Vector2){rotors[i].x - cosf(a) * 5, rotors[i].y - sinf(a) * 5},
                   (Vector2){rotors[i].x + cosf(a) * 5, rotors[i].y + sinf(a) * 5}, 1.8f, COL_INK);
    }
    /* Fuselage rond + œil capteur */
    DrawCircle((int)cx, (int)dy, 8.5f, en_panne ? (Color){226, 76, 68, 255} : body);
    DrawCircleLinesV((Vector2){cx, dy}, 8.5f, COL_INK);
    DrawCircle((int)cx, (int)dy, 3.8f, WHITE);
    DrawCircle((int)cx, (int)dy, 2.0f, COL_INK);

    if (en_panne && ((int)(temps * 5.0f) % 2 == 0)) {
        DrawText("!", (int)cx - 2, (int)dy - 20, 14, (Color){234, 62, 54, 255});
    }
}

static void dessiner_technicien(const Simulation *s, const EtatRenduRaylib *etat)
{
    if (s->tech.phase == TECH_INACTIF) return;

    float cx = cell_cx(etat->tech_x);
    float cy = cell_cy(etat->tech_y);
    float marche = (s->tech.phase == TECH_DEPANNAGE) ? 0.0f : fabsf(sinf(etat->temps * 9.0f)) * 2.5f;

    /* Câble lumineux de dépannage relié à l'appareil secouru */
    if (s->tech.phase == TECH_DEPANNAGE) {
        Vector2 cible = { cell_cx(etat->drone_x), cell_cy(etat->drone_y) };
        if (s->tech.cible == SECOURS_ROBOT &&
            s->tech.cible_robot_idx >= 0 && s->tech.cible_robot_idx < NB_ROBOTS) {
            cible.x = cell_cx(etat->robot_x[s->tech.cible_robot_idx]);
            cible.y = cell_cy(etat->robot_y[s->tech.cible_robot_idx]);
        }
        DrawLineEx((Vector2){cx, cy - 2}, cible, 3.5f, COL_INK);
        DrawLineEx((Vector2){cx, cy - 2}, cible, 2.0f, COL_STATION_BOLT);
    }

    DrawEllipse((int)cx + 1, (int)cy + 10, 8, 3.5f, COL_SHADOW);
    /* Gilet orange */
    DrawRectangleRounded((Rectangle){cx - 6, cy - 1 - marche, 12, 11}, 0.4f, 6, (Color){248, 134, 42, 255});
    DrawRectangleRoundedLinesEx((Rectangle){cx - 6, cy - 1 - marche, 12, 11}, 0.4f, 6, 1.8f, COL_INK);
    /* Tête + casque jaune */
    DrawCircle((int)cx, (int)(cy - 6 - marche), 5.5f, (Color){252, 218, 182, 255});
    DrawCircleLinesV((Vector2){cx, cy - 6 - marche}, 5.5f, COL_INK);
    DrawCircleSector((Vector2){cx, cy - 7 - marche}, 6.0f, 180.0f, 360.0f, 8, COL_STATION_BOLT);
    DrawRectangle((int)cx - 7, (int)(cy - 8 - marche), 14, 2, COL_INK);
}

/* ---------- HUD compact cartoon, en-tête, légende et boutique ---------- */

static void dessiner_entete(const Simulation *s)
{
    DrawRectangle(0, 0, WIN_W, 64, COL_PANEL_DARK);
    DrawLineEx((Vector2){0, 64}, (Vector2){WIN_W, 64}, 3.0f, COL_INK);

    DrawRectangleRounded((Rectangle){20, 12, 178, 42}, 0.35f, 8, (Color){62, 178, 92, 255});
    DrawRectangleRoundedLinesEx((Rectangle){20, 12, 178, 42}, 0.35f, 8, 2.5f, COL_INK);
    DrawText("ECOBOTS 2D", 38, 21, 22, WHITE);

    int est_auto = (s->mode_pilotage == MODE_AUTOMATIQUE);
    Color badge_mode = est_auto ? (Color){64, 188, 98, 255} : (Color){62, 148, 232, 255};
    DrawRectangleRounded((Rectangle){214, 14, 216, 38}, 0.45f, 8, badge_mode);
    DrawRectangleRoundedLinesEx((Rectangle){214, 14, 216, 38}, 0.45f, 8, 2.0f, COL_INK);
    const char *mtxt = est_auto ? "MODE AUTOMATIQUE" : "MODE MANUEL";
    DrawText(mtxt, 214 + (216 - MeasureText(mtxt, 17)) / 2, 25, 17, WHITE);

    DrawRectangleRounded((Rectangle){442, 14, 130, 38}, 0.45f, 8, (Color){92, 112, 102, 255});
    DrawRectangleRoundedLinesEx((Rectangle){442, 14, 130, 38}, 0.45f, 8, 2.0f, COL_INK);
    const char *btxt = s->mode_batterie ? "BATTERIE ON" : "MODE BASE";
    DrawText(btxt, 442 + (130 - MeasureText(btxt, 14)) / 2, 26, 14, WHITE);

    /* Boutons d'action rapides */
    Rectangle btn_mode = { 892, 14, 174, 40 };
    DrawRectangleRounded(btn_mode, 0.35f, 8, (Color){248, 240, 220, 255});
    DrawRectangleRoundedLinesEx(btn_mode, 0.35f, 8, 2.0f, COL_INK);
    DrawText("[M] Changer mode", 908, 26, 15, COL_INK);

    Rectangle btn_shop = { 1078, 14, 182, 40 };
    DrawRectangleRounded(btn_shop, 0.35f, 8, (Color){244, 192, 58, 255});
    DrawRectangleRoundedLinesEx(btn_shop, 0.35f, 8, 2.0f, COL_INK);
    DrawText("[B] Boutique / Or", 1094, 26, 15, COL_INK);
}

static void dessiner_kpi(Rectangle rec, const char *label, const char *valeur, Color accent)
{
    DrawRectangleRounded(rec, 0.25f, 6, COL_CARD_BG);
    DrawRectangleRoundedLinesEx(rec, 0.25f, 6, 2.0f, COL_INK);
    DrawRectangle((int)rec.x + 6, (int)rec.y + 6, 6, (int)rec.height - 12, accent);
    DrawText(label, (int)rec.x + 18, (int)rec.y + 7, 11, (Color){92, 102, 94, 255});
    DrawText(valeur, (int)rec.x + 18, (int)rec.y + 22, 20, COL_INK);
}

static void dessiner_hud(const Simulation *s, const EtatRenduRaylib *etat)
{
    (void)etat;
    Rectangle panel = { HUD_X, HUD_Y, HUD_W, HUD_H };
    DrawRectangleRounded((Rectangle){panel.x + 4, panel.y + 5, panel.width, panel.height}, 0.04f, 10, COL_SHADOW);
    DrawRectangleRounded(panel, 0.04f, 10, COL_PANEL_BG);
    DrawRectangleRoundedLinesEx(panel, 0.04f, 10, 3.0f, COL_INK);

    /* KPI compacts */
    int detectes = compter_dechets_detectes_actifs(s);
    int reserves = compter_dechets_reserves(s);
    char buf[32];

    snprintf(buf, sizeof(buf), "%d", s->stats.score);
    dessiner_kpi((Rectangle){HUD_X + 12, HUD_Y + 12, 144, 50}, "SCORE", buf, (Color){62, 178, 92, 255});
    snprintf(buf, sizeof(buf), "%d or", s->stats.pieces_or);
    dessiner_kpi((Rectangle){HUD_X + 166, HUD_Y + 12, 144, 50}, "PIECES D'OR", buf, COL_METAL);
    snprintf(buf, sizeof(buf), "%d / %d", s->nb_collectes, s->nb_dechets);
    dessiner_kpi((Rectangle){HUD_X + 12, HUD_Y + 70, 144, 50}, "COLLECT. / REST.", buf, (Color){56, 134, 245, 255});
    snprintf(buf, sizeof(buf), "%d (%d)", detectes, reserves);
    dessiner_kpi((Rectangle){HUD_X + 166, HUD_Y + 70, 144, 50}, "DETECT. (RES.)", buf, COL_PLASTIQUE);

    /* Stats secondaires */
    DrawText(TextFormat("Collisions evitees: %d  |  P:%d V:%d M:%d",
                        s->stats.collisions_evitees,
                        s->stats.collectes[TYPE_PLASTIQUE],
                        s->stats.collectes[TYPE_VERRE],
                        s->stats.collectes[TYPE_METAL]),
             HUD_X + 16, HUD_Y + 129, 13, (Color){72, 82, 74, 255});

    /* Carte Drone */
    DrawText("SURVEILLANCE DRONE", HUD_X + 14, HUD_Y + 154, 13, COL_INK);
    Rectangle dcard = { HUD_X + 12, HUD_Y + 172, HUD_W - 24, 68 };
    DrawRectangleRounded(dcard, 0.22f, 8, COL_CARD_BG);
    DrawRectangleRoundedLinesEx(dcard, 0.22f, 8, 2.0f, COL_INK);
    DrawCircle(HUD_X + 34, HUD_Y + 206, 15, couleur_skin_drone(s->drone.skin));
    DrawCircleLinesV((Vector2){HUD_X + 34, HUD_Y + 206}, 15, COL_INK);
    DrawText("DR", HUD_X + 26, HUD_Y + 201, 12, WHITE);

    const char *etat_d = (s->mode_batterie && s->drone.batterie <= 0) ? "PANNE" :
                         (s->drone.en_recharge_auto ? "Recharge" :
                         (s->mode_pilotage == MODE_AUTOMATIQUE ? "Patrouille" : "Manuel"));
    DrawText(TextFormat("Pos (%d,%d)  |  %s", s->drone.pos.x, s->drone.pos.y, etat_d),
             HUD_X + 58, HUD_Y + 183, 14, COL_INK);
    if (s->mode_batterie) {
        dessiner_barre_batterie((Rectangle){HUD_X + 58, HUD_Y + 208, 166, 14}, s->drone.batterie, s->drone.batterie_max);
        DrawText(TextFormat("%d/%d", s->drone.batterie, s->drone.batterie_max),
                 HUD_X + 232, HUD_Y + 208, 13, COL_INK);
    } else {
        DrawText(TextFormat("Skin: %s  |  Depl: %d", nom_skin_drone(s->drone.skin), s->stats.deplacements_drone),
                 HUD_X + 58, HUD_Y + 208, 13, (Color){88, 96, 88, 255});
    }

    /* Cartes Flotte de robots */
    DrawText(TextFormat("FLOTTE DE COLLECTE (%d ROBOTS)", NB_ROBOTS), HUD_X + 14, HUD_Y + 248, 13, COL_INK);
    for (int r = 0; r < NB_ROBOTS; r++) {
        const Robot *rob = &s->robots[r];
        Rectangle rcard = { HUD_X + 12, HUD_Y + 266 + (float)r * 74, HUD_W - 24, 66 };
        int actif = (s->mode_pilotage == MODE_MANUEL && r == s->robot_actif);
        Color bc = couleur_badge_robot(r);
        DrawRectangleRounded(rcard, 0.22f, 8, actif ? (Color){236, 246, 255, 255} : COL_CARD_BG);
        DrawRectangleRoundedLinesEx(rcard, 0.22f, 8, actif ? 3.0f : 2.0f, actif ? bc : COL_INK);

        DrawCircle((int)rcard.x + 22, (int)rcard.y + 33, 14, bc);
        DrawCircleLinesV((Vector2){rcard.x + 22, rcard.y + 33}, 14, COL_INK);
        DrawText(TextFormat("R%d", r + 1), (int)rcard.x + 14, (int)rcard.y + 27, 12, WHITE);

        const char *cargo = rob->porte_dechet ? nom_type_dechet(rob->type_dechet_porte) : "Vide";
        DrawText(TextFormat("(%d,%d) %s | %s", rob->pos.x, rob->pos.y,
                            etat_robot_court(s, rob), cargo),
                 (int)rcard.x + 44, (int)rcard.y + 11, 13, COL_INK);

        if (s->mode_batterie) {
            dessiner_barre_batterie((Rectangle){rcard.x + 44, rcard.y + 36, 152, 13},
                                    rob->batterie, rob->batterie_max);
            DrawText(TextFormat("%d/%d", rob->batterie, rob->batterie_max),
                     (int)rcard.x + 204, (int)rcard.y + 36, 12, COL_INK);
        } else {
            char cible_txt[32] = "Cible: libre";
            if (rob->porte_dechet) {
                snprintf(cible_txt, sizeof(cible_txt), "Cible: Centre");
            } else if (rob->cible_dechet_idx >= 0 && rob->cible_dechet_idx < MAX_DECHETS) {
                const Dechet *d = &s->dechets[rob->cible_dechet_idx];
                snprintf(cible_txt, sizeof(cible_txt), "Cible: (%d,%d)", d->pos.x, d->pos.y);
            }
            DrawText(cible_txt, (int)rcard.x + 44, (int)rcard.y + 36, 13, (Color){88, 96, 88, 255});
        }
    }

    /* Carte Technicien */
    Rectangle tcard = { HUD_X + 12, HUD_Y + 494, HUD_W - 24, 84 };
    DrawRectangleRounded(tcard, 0.22f, 8, COL_CARD_BG);
    DrawRectangleRoundedLinesEx(tcard, 0.22f, 8, 2.0f, COL_INK);
    DrawText("MAISON TECHNICIEN", (int)tcard.x + 14, (int)tcard.y + 10, 13, COL_INK);
    if (s->mode_batterie) {
        const char *ttxt = "En veille a la maison";
        Color tc = (Color){62, 178, 92, 255};
        if (s->tech.phase == TECH_ALLER) { ttxt = "En route vers panne"; tc = COL_PLASTIQUE; }
        else if (s->tech.phase == TECH_DEPANNAGE) { ttxt = "Depannage par cable !"; tc = COL_METAL; }
        else if (s->tech.phase == TECH_RETOUR) { ttxt = "Retour a la maison"; tc = (Color){56, 134, 245, 255}; }
        DrawCircle((int)tcard.x + 22, (int)tcard.y + 42, 7, tc);
        DrawCircleLinesV((Vector2){tcard.x + 22, tcard.y + 42}, 7, COL_INK);
        DrawText(ttxt, (int)tcard.x + 36, (int)tcard.y + 35, 14, COL_INK);
        DrawText(TextFormat("Puissance secours: %d%% (Niv %d/%d)",
                            gain_secours_technicien(s), s->tech.niveau_puissance, MAX_NIVEAU_AMELIO),
                 (int)tcard.x + 14, (int)tcard.y + 59, 12, (Color){88, 96, 88, 255});
    } else {
        DrawText("Batterie desactivee (mode base).", (int)tcard.x + 14, (int)tcard.y + 36, 13, (Color){88, 96, 88, 255});
        DrawText("Secours non requis.", (int)tcard.x + 14, (int)tcard.y + 56, 12, (Color){120, 128, 120, 255});
    }
}

static void dessiner_bandeau_bas_et_legende(const Simulation *s)
{
    /* Message d'état sous la carte */
    int alerte = (s->message_code == MSG_BATTERIE_VIDE ||
                  s->message_code == MSG_BATTERIE_FAIBLE ||
                  s->message_code == MSG_COLLISION_ROBOT ||
                  batterie_faible_detectee(s));
    Rectangle info_rec = { MAP_X, 540, MAP_W, 44 };
    DrawRectangleRounded(info_rec, 0.25f, 8, alerte ? (Color){255, 224, 220, 255} : COL_CARD_BG);
    DrawRectangleRoundedLinesEx(info_rec, 0.25f, 8, 2.5f, alerte ? COL_PLASTIQUE : COL_INK);
    char msg[128];
    formater_message_rl(s, msg, sizeof(msg));
    DrawText(msg, (int)info_rec.x + 16, (int)info_rec.y + 13, 17, alerte ? (Color){176, 36, 28, 255} : COL_INK);

    /* Légende visuelle cartoon */
    Rectangle leg = { MAP_X, 594, MAP_W, 72 };
    DrawRectangleRounded(leg, 0.16f, 8, COL_PANEL_BG);
    DrawRectangleRoundedLinesEx(leg, 0.16f, 8, 2.5f, COL_INK);

    dessiner_arbre(50, 628);          DrawText("Foret",    68, 623, 14, COL_INK);
    dessiner_rocher(140, 628);        DrawText("Falaise", 158, 623, 14, COL_INK);
    DrawRectangle(226, 616, 24, 24, COL_WATER_DEEP);
    DrawRectangleLines(226, 616, 24, 24, COL_INK);
    DrawText("Eau", 256, 623, 14, COL_INK);

    dessiner_centre(318, 628);        DrawText("Centre",  338, 623, 14, COL_INK);
    dessiner_station(416, 628, 0.0f); DrawText("Station", 436, 623, 14, COL_INK);
    dessiner_maison_tech(522, 628, 0.0f); DrawText("Tech.", 542, 623, 14, COL_INK);

    dessiner_icone_dechet(618, 628, TYPE_PLASTIQUE, 0.9f); DrawText("Plast.", 634, 623, 14, COL_INK);
    dessiner_icone_dechet(712, 628, TYPE_VERRE,     0.9f); DrawText("Verre",  728, 623, 14, COL_INK);
    dessiner_icone_dechet(802, 628, TYPE_METAL,     0.9f); DrawText("Metal",  818, 623, 14, COL_INK);

    /* Bandeau raccourcis tout en bas */
    DrawRectangle(0, 680, WIN_W, 40, COL_PANEL_DARK);
    DrawLineEx((Vector2){0, 680}, (Vector2){WIN_W, 680}, 3.0f, COL_INK);
    const char *racc = (s->mode_pilotage == MODE_AUTOMATIQUE)
        ? "MODE AUTO (navigation et cooperation sans clavier)   |   M: Passer Manuel   |   B: Boutique   |   X / Echap: Quitter"
        : "ZQSD: Drone (scan 3x3)   |   TAB / 1-3 / Clic: Choisir robot   |   Fleches: Deplacer   |   Espace: Collecter/Deposer   |   M: Auto   |   B: Boutique   |   X: Quitter";
    DrawText(racc, 22, 693, 15, (Color){242, 240, 232, 255});
}

static void dessiner_overlay_boutique(const Simulation *s)
{
    DrawRectangle(0, 0, WIN_W, WIN_H, (Color){18, 28, 22, 170});
    Rectangle box = { 300, 96, 680, 580 };
    DrawRectangleRounded((Rectangle){box.x + 6, box.y + 6, box.width, box.height}, 0.05f, 12, COL_SHADOW);
    DrawRectangleRounded(box, 0.05f, 12, COL_PANEL_BG);
    DrawRectangleRoundedLinesEx(box, 0.05f, 12, 4.0f, COL_INK);

    DrawText("BOUTIQUE HORS-PLATEAU (FLOTTE)", 340, 120, 24, COL_INK);
    DrawText(TextFormat("Pieces d'or : %d or  (ameliorations appliquees aux %d robots)",
                        s->stats.pieces_or, NB_ROBOTS),
             340, 154, 16, (Color){142, 98, 24, 255});

    const char *labels[5] = {
        "[1] Vitesse Drone",
        "[2] Vitesse Flotte Robots",
        "[3] Batterie Drone (+30)",
        "[4] Batterie Flotte Robots (+30)",
        "[5] Puissance Technicien"
    };
    int niveaux[5] = {
        s->drone.niveau_vitesse,
        s->robots[0].niveau_vitesse,
        s->drone.niveau_batterie,
        s->robots[0].niveau_batterie,
        s->tech.niveau_puissance
    };

    for (int i = 0; i < 5; i++) {
        Rectangle b = { 340, 198 + (float)i * 58, 600, 46 };
        int prix = cout_amelioration(i, niveaux[i]);
        int maxe = (niveaux[i] >= MAX_NIVEAU_AMELIO);
        int ok = (!maxe && s->stats.pieces_or >= prix);
        DrawRectangleRounded(b, 0.25f, 8, maxe ? (Color){206, 212, 206, 255} : (ok ? (Color){255, 248, 224, 255} : (Color){236, 234, 228, 255}));
        DrawRectangleRoundedLinesEx(b, 0.25f, 8, 2.0f, COL_INK);
        DrawText(TextFormat("%s  (Niv %d/%d)", labels[i], niveaux[i], MAX_NIVEAU_AMELIO),
                 (int)b.x + 18, (int)b.y + 14, 17, COL_INK);
        const char *ptxt = maxe ? "MAX" : TextFormat("%d or", prix);
        DrawText(ptxt, (int)(b.x + b.width - MeasureText(ptxt, 17) - 18), (int)b.y + 14, 17,
                 maxe ? (Color){92, 102, 94, 255} : (ok ? (Color){44, 142, 68, 255} : (Color){186, 62, 54, 255}));
    }

    DrawText("Skins Drone (clic ou 6/7/8) :", 340, 490, 14, COL_INK);
    for (int sk = 0; sk < NB_SKINS_DRONE; sk++) {
        Rectangle b = { 340 + (float)sk * 152, 512, 144, 38 };
        int eq = (s->drone.skin == sk);
        int deb = s->skins_drone_debloques[sk];
        DrawRectangleRounded(b, 0.28f, 6, eq ? (Color){72, 194, 114, 255} : couleur_skin_drone(sk));
        DrawRectangleRoundedLinesEx(b, 0.28f, 6, eq ? 3.5f : 2.0f, COL_INK);
        const char *st = eq ? nom_skin_drone(sk) : (deb ? nom_skin_drone(sk) : TextFormat("%s %d", nom_skin_drone(sk), cout_skin_drone(sk)));
        DrawText(st, (int)(b.x + (b.width - MeasureText(st, 13)) / 2), (int)b.y + 12, 13, WHITE);
    }

    DrawText("Skins Flotte Robots (clic ou 9/0) :", 340, 548, 14, COL_INK);
    for (int sk = 0; sk < NB_SKINS_ROBOT; sk++) {
        Rectangle b = { 340 + (float)sk * 152, 566, 144, 38 };
        int eq = (s->robots[0].skin == sk);
        int deb = s->skins_robot_debloques[sk];
        DrawRectangleRounded(b, 0.28f, 6, eq ? (Color){72, 194, 114, 255} : couleur_skin_robot(sk));
        DrawRectangleRoundedLinesEx(b, 0.28f, 6, eq ? 3.5f : 2.0f, COL_INK);
        const char *st = eq ? nom_skin_robot(sk) : (deb ? nom_skin_robot(sk) : TextFormat("%s %d", nom_skin_robot(sk), cout_skin_robot(sk)));
        DrawText(st, (int)(b.x + (b.width - MeasureText(st, 13)) / 2), (int)b.y + 12, 13, COL_INK);
    }

    Rectangle fermer = { 550, 622, 180, 38 };
    DrawRectangleRounded(fermer, 0.3f, 8, (Color){230, 88, 76, 255});
    DrawRectangleRoundedLinesEx(fermer, 0.3f, 8, 2.5f, COL_INK);
    const char *ft = "[B / Echap] Fermer";
    DrawText(ft, (int)(fermer.x + (fermer.width - MeasureText(ft, 15)) / 2), (int)fermer.y + 12, 15, WHITE);
}

/* ---------- Frame principale ---------- */

void raylib_dessiner_frame(const Simulation *s, const EtatRenduRaylib *etat)
{
    BeginDrawing();
    ClearBackground(COL_BG_OUTER);

    dessiner_entete(s);
    dessiner_terrain(s, etat->temps);
    dessiner_halo_drone(etat->drone_x, etat->drone_y, etat->temps);
    dessiner_liens_cooperation(s, etat);
    dessiner_dechets(s, etat->temps);

    for (int r = 0; r < NB_ROBOTS; r++) {
        dessiner_robot(s, &s->robots[r], etat->robot_x[r], etat->robot_y[r],
                       etat->robot_angle[r], etat->temps);
    }
    dessiner_technicien(s, etat);
    dessiner_drone(s, etat->drone_x, etat->drone_y, etat->temps);

    dessiner_hud(s, etat);
    dessiner_bandeau_bas_et_legende(s);

    if (etat->boutique_ouverte) {
        dessiner_overlay_boutique(s);
    }

    EndDrawing();
}

/* ---------- Bilan final ---------- */

void raylib_afficher_bilan_final(const Simulation *s, EtatRenduRaylib *etat)
{
    (void)etat;
    while (!WindowShouldClose()) {
        if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_ESCAPE) ||
            IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_X) ||
            IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            break;
        }

        BeginDrawing();
        ClearBackground(COL_BG_OUTER);

        Rectangle box = { 300, 110, 680, 490 };
        DrawRectangleRounded((Rectangle){box.x + 6, box.y + 8, box.width, box.height}, 0.05f, 12, COL_SHADOW);
        DrawRectangleRounded(box, 0.05f, 12, COL_PANEL_BG);
        DrawRectangleRoundedLinesEx(box, 0.05f, 12, 4.0f, COL_INK);

        const char *titre = "BILAN FINAL - ECOBOTS 2D";
        DrawText(titre, 640 - MeasureText(titre, 30) / 2, 142, 30, COL_INK);

        DrawText(TextFormat("Mode final           : %s (%s)",
                            (s->mode_pilotage == MODE_AUTOMATIQUE) ? "AUTOMATIQUE" : "MANUEL",
                            s->mode_batterie ? "Complet" : "Base"), 350, 210, 20, COL_INK);
        DrawText(TextFormat("Score final          : %d points", s->stats.score), 350, 248, 20, COL_INK);
        DrawText(TextFormat("Pieces d'or          : %d or", s->stats.pieces_or), 350, 286, 20, COL_INK);
        DrawText(TextFormat("Dechets collectes    : %d", s->nb_collectes), 350, 324, 20, COL_INK);
        DrawText(TextFormat("Deplacements drone   : %d", s->stats.deplacements_drone), 350, 362, 20, COL_INK);
        DrawText(TextFormat("Deplacements flotte  : %d (R1:%d  R2:%d  R3:%d)",
                            s->stats.deplacements_robot,
                            s->stats.deplacements_robots[0],
                            s->stats.deplacements_robots[1],
                            s->stats.deplacements_robots[2]), 350, 400, 19, COL_INK);
        DrawText(TextFormat("Collisions evitees   : %d", s->stats.collisions_evitees), 350, 438, 20, COL_INK);

        DrawText(TextFormat("Plastique: %d/%d   Verre: %d/%d   Metal: %d/%d",
                            s->stats.collectes[TYPE_PLASTIQUE], s->stats.detectes[TYPE_PLASTIQUE],
                            s->stats.collectes[TYPE_VERRE],     s->stats.detectes[TYPE_VERRE],
                            s->stats.collectes[TYPE_METAL],     s->stats.detectes[TYPE_METAL]),
                 350, 488, 18, (Color){62, 134, 82, 255});

        const char *fin = "Appuyez sur Entree, Echap ou clic gauche pour fermer";
        DrawText(fin, 640 - MeasureText(fin, 17) / 2, 548, 17, (Color){92, 102, 94, 255});

        EndDrawing();
    }
}

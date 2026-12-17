/* =====================================================================
   IHM GRAPHIQUE 2D "cartoon" avec raylib (mode optionnel du sujet).
   Meme interface que l'IHM console (affichage.h) : la simulation ne
   sait pas qu'elle est affichee en graphique.

   Principe de raylib (a savoir expliquer en soutenance) :
     - InitWindow() ouvre la fenetre, SetTargetFPS() fixe 60 images/s.
     - Chaque image : BeginDrawing() ... fonctions Draw...() ... EndDrawing().
       EndDrawing() affiche l'image et attend pour respecter les 60 FPS.
     - IsKeyPressed(KEY_...) dit si une touche vient d'etre enfoncee.
     - Les types utilises : Color {r,g,b,a}, Vector2 {x,y},
       Rectangle {x,y,width,height}.
   Tout est dessine avec des formes simples (cercles, rectangles
   arrondis, lignes) : aucun fichier image n'est necessaire.
   ===================================================================== */
#include <math.h>
#include <stdio.h>
#include "raylib.h"
#include "affichage.h"

/* ---------- Dimensions ---------- */
#define CASE        40                       /* taille d'une case en pixels */
#define HAUT_HUD    70                       /* bandeau du haut             */
#define HAUT_BAS    44                       /* bandeau du bas              */
#define LARG_FEN    (LARGEUR * CASE)
#define HAUT_FEN    (HAUT_HUD + HAUTEUR * CASE + HAUT_BAS)

/* ---------- Palette cartoon ---------- */
#define CONTOUR     (Color){ 34,  32,  52, 255 }
#define HERBE_1     (Color){126, 200,  80, 255 }
#define HERBE_2     (Color){114, 189,  70, 255 }
#define HERBE_TOUFFE (Color){ 88, 160,  56, 255 }
#define FEUILLE_1   (Color){ 46, 139,  87, 255 }
#define FEUILLE_2   (Color){ 72, 175, 100, 255 }
#define TRONC       (Color){121,  85,  58, 255 }
#define EAU_1       (Color){ 64, 164, 223, 255 }
#define EAU_2       (Color){ 98, 190, 240, 255 }
#define ROCHE_1     (Color){134, 136, 150, 255 }
#define ROCHE_2     (Color){170, 172, 186, 255 }
#define JAUNE_PAD   (Color){255, 214,  90, 255 }
#define VERT_BAC    (Color){ 46, 174,  96, 255 }
#define CYAN_SCAN   (Color){ 80, 230, 255, 255 }
#define FOND_HUD    (Color){ 40,  44,  72, 255 }

static const Color COULEURS_ROBOTS[MAX_ROBOTS] = {
    {255, 140,  50, 255},   /* orange */
    {170, 110, 230, 255},   /* violet */
    {240,  90, 140, 255},   /* rose   */
    { 40, 190, 180, 255}    /* turquoise */
};

/* ---------- Etat propre a l'affichage (pas a la simulation) ---------- */
#define TAILLE_FILE  4
static Commande file_cmd[TAILLE_FILE];   /* touches tapees pendant un tour */
static int      nb_cmd = 0;
static int      demande_quitter = 0;

static Vector2  pos_drone;                /* positions "lissees" en pixels  */
static Vector2  pos_robots[MAX_ROBOTS];
static int      premiere_image = 1;

/* Petites particules (etoiles, textes "+1"...) pour les effets */
#define MAX_PARTICULES 64
typedef struct {
    Vector2 pos, vit;
    float   vie;          /* secondes restantes */
    Color   couleur;
    char    texte[16];    /* vide = etoile */
} Particule;
static Particule particules[MAX_PARTICULES];

static int ancien_collectes = 0, ancien_detectes = 0;
static int ancien_porte[MAX_ROBOTS];

/* =====================================================================
   Outils de dessin
   ===================================================================== */

/* Pseudo-hasard fixe par case : le decor ne "clignote" pas */
static int hash_case(int x, int y, int k)
{
    unsigned h = (unsigned)(x * 73856093) ^ (unsigned)(y * 19349663) ^ (unsigned)(k * 83492791);
    h ^= h >> 13; h *= 0x5bd1e995u; h ^= h >> 15;
    return (int)(h & 0x7fffffff);
}

static Vector2 centre_case(int x, int y)
{
    return (Vector2){ x * CASE + CASE / 2.0f, HAUT_HUD + y * CASE + CASE / 2.0f };
}

/* Cercle avec un contour epais : la base du style cartoon */
static void cercle_cartoon(Vector2 c, float r, Color col)
{
    DrawCircleV(c, r + 2.5f, CONTOUR);
    DrawCircleV(c, r, col);
}

static void rect_cartoon(Rectangle r, float arrondi, Color col)
{
    Rectangle bord = { r.x - 2.5f, r.y - 2.5f, r.width + 5, r.height + 5 };
    DrawRectangleRounded(bord, arrondi, 8, CONTOUR);
    DrawRectangleRounded(r, arrondi, 8, col);
}

/* Texte avec contour fonce (lisible sur tous les fonds) */
static void texte_cartoon(const char *t, float x, float y, float taille, Color col)
{
    Font f = GetFontDefault();
    float esp = taille / 10.0f;
    for (int dx = -2; dx <= 2; dx += 2)
        for (int dy = -2; dy <= 2; dy += 2)
            if (dx || dy)
                DrawTextEx(f, t, (Vector2){ x + dx, y + dy }, taille, esp, CONTOUR);
    DrawTextEx(f, t, (Vector2){ x, y }, taille, esp, col);
}

static float largeur_texte(const char *t, float taille)
{
    return MeasureTextEx(GetFontDefault(), t, taille, taille / 10.0f).x;
}

static Vector2 lisser(Vector2 a, Vector2 b, float k)
{
    return (Vector2){ a.x + (b.x - a.x) * k, a.y + (b.y - a.y) * k };
}

/* =====================================================================
   Particules
   ===================================================================== */
static void ajouter_particule(Vector2 p, Vector2 v, float vie, Color c, const char *texte)
{
    for (int i = 0; i < MAX_PARTICULES; i++) {
        if (particules[i].vie <= 0) {
            particules[i].pos = p;
            particules[i].vit = v;
            particules[i].vie = vie;
            particules[i].couleur = c;
            snprintf(particules[i].texte, sizeof particules[i].texte, "%s", texte ? texte : "");
            return;
        }
    }
}

static void gerbe_etoiles(Vector2 p, Color c, int n)
{
    for (int i = 0; i < n; i++) {
        float a = (float)i / n * 2 * PI;
        ajouter_particule(p, (Vector2){ cosf(a) * 90, sinf(a) * 90 - 40 }, 0.6f, c, NULL);
    }
}

static void mettre_a_jour_particules(float dt)
{
    for (int i = 0; i < MAX_PARTICULES; i++) {
        Particule *p = &particules[i];
        if (p->vie <= 0) continue;
        p->vie -= dt;
        p->pos.x += p->vit.x * dt;
        p->pos.y += p->vit.y * dt;
        if (p->texte[0] == '\0') p->vit.y += 200 * dt;   /* les etoiles retombent */
    }
}

static void dessiner_particules(void)
{
    for (int i = 0; i < MAX_PARTICULES; i++) {
        Particule *p = &particules[i];
        if (p->vie <= 0) continue;
        if (p->texte[0]) {
            float t = 22;
            texte_cartoon(p->texte, p->pos.x - largeur_texte(p->texte, t) / 2, p->pos.y, t, p->couleur);
        } else {
            DrawPoly(p->pos, 5, 5 * (p->vie / 0.6f) + 2, p->vie * 400, CONTOUR);
            DrawPoly(p->pos, 5, 5 * (p->vie / 0.6f), p->vie * 400, p->couleur);
        }
    }
}

/* =====================================================================
   Decor
   ===================================================================== */
static void dessiner_herbe(int x, int y)
{
    Color c = ((x + y) % 2 == 0) ? HERBE_1 : HERBE_2;
    DrawRectangle(x * CASE, HAUT_HUD + y * CASE, CASE, CASE, c);

    /* touffes et fleurs placees "au hasard" mais toujours au meme endroit */
    int h = hash_case(x, y, 1);
    if (h % 3 == 0) {
        float px = x * CASE + 8 + h % 22, py = HAUT_HUD + y * CASE + 10 + (h / 7) % 20;
        DrawLineEx((Vector2){ px, py }, (Vector2){ px - 3, py - 6 }, 2, HERBE_TOUFFE);
        DrawLineEx((Vector2){ px, py }, (Vector2){ px, py - 8 }, 2, HERBE_TOUFFE);
        DrawLineEx((Vector2){ px, py }, (Vector2){ px + 3, py - 6 }, 2, HERBE_TOUFFE);
    }
    if (h % 11 == 0) {
        Vector2 f = { x * CASE + 10 + (h / 3) % 20, HAUT_HUD + y * CASE + 10 + (h / 5) % 20 };
        Color pet = (h % 2) ? (Color){255, 255, 255, 255} : (Color){255, 120, 160, 255};
        for (int k = 0; k < 5; k++)
            DrawCircleV((Vector2){ f.x + cosf(k * 1.256f) * 3, f.y + sinf(k * 1.256f) * 3 }, 2.2f, pet);
        DrawCircleV(f, 1.8f, (Color){255, 210, 60, 255});
    }
}

static void dessiner_foret(int x, int y)
{
    Vector2 c = centre_case(x, y);
    int h = hash_case(x, y, 2);
    float dx = (h % 7) - 3.0f;
    DrawRectangle(x * CASE, HAUT_HUD + y * CASE, CASE, CASE, (Color){ 96, 170, 64, 255 });
    DrawEllipse((int)(c.x + 3), (int)(c.y + 14), 14, 5, (Color){ 0, 0, 0, 50 });          /* ombre */
    rect_cartoon((Rectangle){ c.x - 3 + dx, c.y + 2, 6, 12 }, 0.4f, TRONC);              /* tronc */
    cercle_cartoon((Vector2){ c.x - 7 + dx, c.y - 1 }, 9, FEUILLE_1);
    cercle_cartoon((Vector2){ c.x + 7 + dx, c.y - 1 }, 9, FEUILLE_1);
    cercle_cartoon((Vector2){ c.x + dx, c.y - 9 }, 11, FEUILLE_2);
    DrawCircleV((Vector2){ c.x - 4 + dx, c.y - 13 }, 3.5f, (Color){ 150, 220, 140, 255 }); /* reflet */
    if (h % 4 == 0) {   /* quelques pommes */
        DrawCircleV((Vector2){ c.x + 5 + dx, c.y - 6 }, 2.5f, (Color){ 230, 60, 60, 255 });
        DrawCircleV((Vector2){ c.x - 8 + dx, c.y + 1 }, 2.5f, (Color){ 230, 60, 60, 255 });
    }
}

static int est_eau(const Simulation *s, int x, int y)
{
    return dans_grille(x, y) && s->grille[y][x] == OBSTACLE && s->terrain[y][x] == TERRAIN_EAU;
}

static void dessiner_eau(const Simulation *s, int x, int y, float t)
{
    int px = x * CASE, py = HAUT_HUD + y * CASE;
    DrawRectangle(px, py, CASE, CASE, EAU_1);

    /* vaguelettes animees */
    for (int k = 0; k < 2; k++) {
        float oy = py + 12 + k * 16;
        float decal = sinf(t * 2 + x * 0.9f + y * 1.3f + k) * 4;
        float ox = px + 8 + decal + k * 8;
        DrawLineEx((Vector2){ ox, oy }, (Vector2){ ox + 5, oy - 3 }, 2.5f, EAU_2);
        DrawLineEx((Vector2){ ox + 5, oy - 3 }, (Vector2){ ox + 10, oy }, 2.5f, EAU_2);
    }
    /* berge claire quand la case voisine n'est pas de l'eau */
    Color berge = { 240, 226, 170, 255 };
    if (!est_eau(s, x, y - 1)) DrawRectangle(px, py, CASE, 4, berge);
    if (!est_eau(s, x, y + 1)) DrawRectangle(px, py + CASE - 4, CASE, 4, berge);
    if (!est_eau(s, x - 1, y)) DrawRectangle(px, py, 4, CASE, berge);
    if (!est_eau(s, x + 1, y)) DrawRectangle(px + CASE - 4, py, 4, CASE, berge);
}

static void dessiner_rocher(int x, int y)
{
    Vector2 c = centre_case(x, y);
    int h = hash_case(x, y, 3);
    dessiner_herbe(x, y);
    DrawEllipse((int)c.x, (int)(c.y + 12), 16, 5, (Color){ 0, 0, 0, 50 });
    cercle_cartoon((Vector2){ c.x - 4, c.y + 3 }, 12, ROCHE_1);
    cercle_cartoon((Vector2){ c.x + 7, c.y + 6 }, 8, ROCHE_1);
    DrawCircleV((Vector2){ c.x - 4, c.y + 3 }, 12, ROCHE_1);   /* fusionne les deux blocs */
    DrawCircleV((Vector2){ c.x - 8, c.y - 2 }, 4, ROCHE_2);
    if (h % 2) DrawLineEx((Vector2){ c.x - 2, c.y + 2 }, (Vector2){ c.x + 3, c.y + 8 }, 2, CONTOUR);
}

static void dessiner_centre(int x, int y, float t)
{
    Vector2 c = centre_case(x, y);
    dessiner_herbe(x, y);
    rect_cartoon((Rectangle){ c.x - 17, c.y - 17, 34, 34 }, 0.3f, JAUNE_PAD);
    /* bac de recyclage */
    rect_cartoon((Rectangle){ c.x - 10, c.y - 6, 20, 18 }, 0.25f, VERT_BAC);
    rect_cartoon((Rectangle){ c.x - 12, c.y - 11, 24, 5 }, 0.5f, (Color){ 30, 140, 76, 255 });
    /* symbole recyclage simplifie : 3 fleches qui tournent */
    for (int k = 0; k < 3; k++) {
        float a = t * 1.5f + k * 2.094f;
        Vector2 p = { c.x + cosf(a) * 5, c.y + 3 + sinf(a) * 5 };
        DrawCircleV(p, 2.2f, RAYWHITE);
    }
}

/* =====================================================================
   Objets mobiles
   ===================================================================== */

/* type visuel du dechet tire de sa position : bouteille, canette ou sac */
static void dessiner_objet_dechet(Vector2 c, int type, float echelle)
{
    switch (type % 3) {
        case 0:   /* bouteille */
            rect_cartoon((Rectangle){ c.x - 4 * echelle, c.y - 6 * echelle, 8 * echelle, 13 * echelle },
                         0.5f, (Color){ 120, 200, 170, 255 });
            rect_cartoon((Rectangle){ c.x - 2 * echelle, c.y - 10 * echelle, 4 * echelle, 4 * echelle },
                         0.3f, (Color){ 60, 120, 220, 255 });
            break;
        case 1:   /* canette */
            rect_cartoon((Rectangle){ c.x - 5 * echelle, c.y - 7 * echelle, 10 * echelle, 13 * echelle },
                         0.3f, (Color){ 230, 70, 70, 255 });
            DrawRectangle((int)(c.x - 5 * echelle), (int)(c.y - 2 * echelle), (int)(10 * echelle),
                          (int)(3 * echelle), RAYWHITE);
            break;
        default:  /* sac plastique */
            cercle_cartoon((Vector2){ c.x, c.y + 1 * echelle }, 7 * echelle, (Color){ 235, 235, 245, 255 });
            DrawLineEx((Vector2){ c.x - 4 * echelle, c.y - 5 * echelle },
                       (Vector2){ c.x - 2 * echelle, c.y - 9 * echelle }, 2, CONTOUR);
            DrawLineEx((Vector2){ c.x + 4 * echelle, c.y - 5 * echelle },
                       (Vector2){ c.x + 2 * echelle, c.y - 9 * echelle }, 2, CONTOUR);
            break;
    }
}

static void dessiner_dechets(const Simulation *s, float t)
{
    for (int i = 0; i < s->nb_dechets; i++) {
        const Dechet *d = &s->dechets[i];
        if (!d->detecte) continue;            /* position inconnue : pas affiche */
        Vector2 c = centre_case(d->pos.x, d->pos.y);
        float rebond = sinf(t * 4 + i) * 2;
        float pulse = 0.5f + 0.5f * sinf(t * 5 + i);
        DrawRing((Vector2){ c.x, c.y + 4 }, 11 + pulse * 6, 13 + pulse * 6, 0, 360, 24, Fade(RED, 0.9f - pulse * 0.7f));
        DrawEllipse((int)c.x, (int)(c.y + 11), 9, 3, (Color){ 0, 0, 0, 60 });
        dessiner_objet_dechet((Vector2){ c.x, c.y + rebond }, hash_case(d->pos.x, d->pos.y, 4), 1.0f);
    }
}

static void dessiner_zone_drone(Vector2 c, float t)
{
    float pulse = 0.5f + 0.5f * sinf(t * 4);
    Rectangle zone = { c.x - 1.5f * CASE + 2, c.y - 1.5f * CASE + 2, 3 * CASE - 4, 3 * CASE - 4 };
    DrawRectangleRounded(zone, 0.2f, 8, Fade(CYAN_SCAN, 0.18f + 0.10f * pulse));
    DrawRectangleRoundedLinesEx(zone, 0.2f, 8, 2.5f, Fade(CYAN_SCAN, 0.7f));
    /* ligne de balayage radar */
    float a = t * 3;
    DrawLineEx(c, (Vector2){ c.x + cosf(a) * 1.4f * CASE, c.y + sinf(a) * 1.4f * CASE }, 2, Fade(RAYWHITE, 0.5f));
}

static void dessiner_drone(Vector2 c, float t)
{
    float vol = sinf(t * 3) * 3;                     /* le drone flotte */
    Vector2 b = { c.x, c.y - 10 + vol };

    DrawEllipse((int)c.x, (int)(c.y + 10), 13 - vol, 4, (Color){ 0, 0, 0, 70 }); /* ombre au sol */

    /* bras + helices */
    Vector2 rotors[4] = { { b.x - 13, b.y - 9 }, { b.x + 13, b.y - 9 },
                          { b.x - 13, b.y + 9 }, { b.x + 13, b.y + 9 } };
    for (int k = 0; k < 4; k++)
        DrawLineEx(b, rotors[k], 4, CONTOUR);
    for (int k = 0; k < 4; k++) {
        cercle_cartoon(rotors[k], 3, (Color){ 90, 90, 110, 255 });
        float a = t * 25 + k;
        Vector2 d = { cosf(a) * 9, sinf(a) * 3 };
        DrawLineEx((Vector2){ rotors[k].x - d.x, rotors[k].y - d.y },
                   (Vector2){ rotors[k].x + d.x, rotors[k].y + d.y }, 2.5f, Fade(RAYWHITE, 0.85f));
    }
    /* corps */
    rect_cartoon((Rectangle){ b.x - 10, b.y - 7, 20, 14 }, 0.6f, (Color){ 235, 240, 250, 255 });
    cercle_cartoon((Vector2){ b.x, b.y }, 4.5f, CYAN_SCAN);       /* camera */
    DrawCircleV((Vector2){ b.x - 1.5f, b.y - 1.5f }, 1.5f, RAYWHITE);
    /* petite lumiere qui clignote */
    if (fmodf(t, 1.0f) < 0.5f) DrawCircleV((Vector2){ b.x + 7, b.y - 4 }, 2, RED);
}

static void dessiner_robot(const Simulation *s, int i, Vector2 c, float t)
{
    const Robot *r = &s->robots[i];
    Color col = COULEURS_ROBOTS[i % MAX_ROBOTS];
    float saut = fabsf(sinf(t * 6 + i)) * 1.5f;
    Vector2 b = { c.x, c.y - saut };

    DrawEllipse((int)c.x, (int)(c.y + 14), 15, 4, (Color){ 0, 0, 0, 70 });
    /* chenilles */
    rect_cartoon((Rectangle){ b.x - 15, b.y + 6, 30, 8 }, 0.8f, (Color){ 60, 60, 75, 255 });
    for (int k = 0; k < 4; k++)
        DrawCircleV((Vector2){ b.x - 10 + k * 6.6f, b.y + 10 }, 2, (Color){ 140, 140, 160, 255 });
    /* corps */
    rect_cartoon((Rectangle){ b.x - 13, b.y - 12, 26, 20 }, 0.4f, col);
    /* ecran avec des yeux qui clignent */
    DrawRectangleRounded((Rectangle){ b.x - 9, b.y - 8, 18, 10 }, 0.4f, 6, (Color){ 30, 40, 60, 255 });
    int cligne = fmodf(t + i * 0.7f, 3.0f) < 0.12f;
    Color oeil = r->porte_dechet ? (Color){ 120, 255, 140, 255 } : CYAN_SCAN;
    if (cligne) {
        DrawRectangle((int)(b.x - 6), (int)(b.y - 3), 4, 1, oeil);
        DrawRectangle((int)(b.x + 2), (int)(b.y - 3), 4, 1, oeil);
    } else {
        DrawCircleV((Vector2){ b.x - 4, b.y - 3 }, 2.3f, oeil);
        DrawCircleV((Vector2){ b.x + 4, b.y - 3 }, 2.3f, oeil);
    }
    /* antenne */
    DrawLineEx((Vector2){ b.x + 6, b.y - 12 }, (Vector2){ b.x + 9, b.y - 19 }, 2, CONTOUR);
    cercle_cartoon((Vector2){ b.x + 9, b.y - 20 }, 2, (Color){ 255, 220, 80, 255 });

    /* dechet transporte, pose sur le dos du robot */
    if (r->porte_dechet)
        dessiner_objet_dechet((Vector2){ b.x - 6, b.y - 17 }, i, 0.8f);

    /* numero + fleche au-dessus du robot pilote */
    char num[12];
    snprintf(num, sizeof num, "%d", i + 1);
    if (s->nb_robots > 1)
        texte_cartoon(num, b.x - 12, b.y - 26, 14, RAYWHITE);
    if (i == s->robot_actif && s->nb_robots > 1) {
        float f = sinf(t * 6) * 3;
        Vector2 p1 = { b.x - 6, b.y - 32 + f }, p2 = { b.x + 6, b.y - 32 + f }, p3 = { b.x, b.y - 24 + f };
        DrawTriangle(p1, p3, p2, (Color){ 255, 230, 70, 255 });
        DrawTriangleLines(p1, p3, p2, CONTOUR);
    }
}

/* =====================================================================
   Bandeaux d'information
   ===================================================================== */
static float badge(float x, float y, const char *t, Color fond)
{
    float l = largeur_texte(t, 18) + 24;
    rect_cartoon((Rectangle){ x, y, l, 30 }, 0.5f, fond);
    texte_cartoon(t, x + 12, y + 6, 18, RAYWHITE);
    return x + l + 12;
}

static void dessiner_hud(const Simulation *s, float t)
{
    char buf[64];
    DrawRectangle(0, 0, LARG_FEN, HAUT_HUD, FOND_HUD);
    DrawRectangle(0, HAUT_HUD - 4, LARG_FEN, 4, CONTOUR);

    /* titre qui ondule legerement */
    float y = 14 + sinf(t * 2) * 2;
    texte_cartoon("ECO", 20, y, 40, (Color){ 120, 230, 110, 255 });
    texte_cartoon("BOTS", 20 + largeur_texte("ECO ", 40), y, 40, (Color){ 255, 200, 70, 255 });

    float x = 250;
    snprintf(buf, sizeof buf, "Deposes : %d", s->nb_collectes);
    x = badge(x, 20, buf, (Color){ 46, 174, 96, 255 });
    snprintf(buf, sizeof buf, "Detectes : %d", s->nb_detectes);
    x = badge(x, 20, buf, (Color){ 230, 90, 90, 255 });

    int connus = 0;
    for (int i = 0; i < s->nb_dechets; i++) connus += s->dechets[i].detecte;
    snprintf(buf, sizeof buf, "A ramasser : %d", connus);
    x = badge(x, 20, buf, (Color){ 230, 140, 50, 255 });

    snprintf(buf, sizeof buf, "Robot %d : %s", s->robot_actif + 1,
             s->robots[s->robot_actif].porte_dechet ? "charge" : "vide");
    x = badge(x, 20, buf, COULEURS_ROBOTS[s->robot_actif % MAX_ROBOTS]);

    badge(x, 20, s->mode == MODE_AUTO ? "Mode : AUTO" : "Mode : MANUEL", (Color){ 90, 110, 200, 255 });
}

static void dessiner_bas(void)
{
    int y0 = HAUT_HUD + HAUTEUR * CASE;
    DrawRectangle(0, y0, LARG_FEN, HAUT_BAS, FOND_HUD);
    DrawRectangle(0, y0, LARG_FEN, 4, CONTOUR);
    const char *aide = "Drone : Z Q S D    Robot : fleches    Espace : ramasser / deposer"
                       "    Tab : robot suivant    Echap ou X : quitter";
    texte_cartoon(aide, (LARG_FEN - largeur_texte(aide, 18)) / 2, y0 + 14, 18, (Color){ 220, 225, 255, 255 });
}

/* =====================================================================
   Image complete
   ===================================================================== */
static void detecter_evenements(const Simulation *s)
{
    if (premiere_image) {
        ancien_collectes = s->nb_collectes;
        ancien_detectes = s->nb_detectes;
        for (int i = 0; i < s->nb_robots; i++) ancien_porte[i] = s->robots[i].porte_dechet;
        return;
    }
    if (s->nb_detectes > ancien_detectes) {
        Vector2 p = pos_drone;
        ajouter_particule((Vector2){ p.x, p.y - 40 }, (Vector2){ 0, -40 }, 1.0f,
                          (Color){ 255, 110, 110, 255 }, "Repere !");
    }
    for (int i = 0; i < s->nb_robots; i++) {
        int porte = s->robots[i].porte_dechet;
        Vector2 p = centre_case(s->robots[i].pos.x, s->robots[i].pos.y);
        if (porte && !ancien_porte[i]) {
            gerbe_etoiles(p, (Color){ 255, 230, 90, 255 }, 6);
            ajouter_particule((Vector2){ p.x, p.y - 36 }, (Vector2){ 0, -40 }, 0.9f, RAYWHITE, "Hop !");
        }
        if (!porte && ancien_porte[i]) {
            gerbe_etoiles(p, (Color){ 120, 255, 140, 255 }, 10);
            ajouter_particule((Vector2){ p.x, p.y - 36 }, (Vector2){ 0, -50 }, 1.2f,
                              (Color){ 120, 255, 140, 255 }, "+1");
        }
        ancien_porte[i] = porte;
    }
    ancien_collectes = s->nb_collectes;
    ancien_detectes = s->nb_detectes;
}

static void dessiner_scene(const Simulation *s)
{
    float t = (float)GetTime();
    float dt = GetFrameTime();

    /* positions lissees : les personnages glissent d'une case a l'autre */
    Vector2 cible = centre_case(s->drone.pos.x, s->drone.pos.y);
    pos_drone = premiere_image ? cible : lisser(pos_drone, cible, 0.3f);
    for (int i = 0; i < s->nb_robots; i++) {
        Vector2 c = centre_case(s->robots[i].pos.x, s->robots[i].pos.y);
        pos_robots[i] = premiere_image ? c : lisser(pos_robots[i], c, 0.3f);
    }
    detecter_evenements(s);
    premiere_image = 0;
    mettre_a_jour_particules(dt);

    ClearBackground(FOND_HUD);

    /* 1. sol et obstacles */
    for (int y = 0; y < HAUTEUR; y++) {
        for (int x = 0; x < LARGEUR; x++) {
            if (s->grille[y][x] == OBSTACLE) {
                switch (s->terrain[y][x]) {
                    case TERRAIN_FORET: dessiner_foret(x, y);       break;
                    case TERRAIN_EAU:   dessiner_eau(s, x, y, t);   break;
                    default:            dessiner_rocher(x, y);      break;
                }
            } else if (s->grille[y][x] == CENTRE) {
                dessiner_centre(x, y, t);
            } else {
                dessiner_herbe(x, y);
            }
        }
    }

    /* 2. "brouillard" sur les zones jamais survolees par le drone */
    for (int y = 0; y < HAUTEUR; y++)
        for (int x = 0; x < LARGEUR; x++)
            if (!s->explore[y][x])
                DrawRectangle(x * CASE, HAUT_HUD + y * CASE, CASE, CASE, (Color){ 20, 30, 60, 110 });

    /* 3. dechets, robots, zone du drone puis drone (le drone vole au-dessus) */
    dessiner_dechets(s, t);
    for (int i = 0; i < s->nb_robots; i++)
        dessiner_robot(s, i, pos_robots[i], t);
    dessiner_zone_drone(pos_drone, t);
    dessiner_drone(pos_drone, t);

    dessiner_particules();
    dessiner_hud(s, t);
    dessiner_bas();
}

static void dessiner_image(const Simulation *s)
{
    BeginDrawing();
    dessiner_scene(s);
    EndDrawing();
}

/* =====================================================================
   Clavier
   ===================================================================== */
static int touche(int k)
{
    return IsKeyPressed(k) || IsKeyPressedRepeat(k);
}

static void empiler(Commande c)
{
    if (nb_cmd < TAILLE_FILE)
        file_cmd[nb_cmd++] = c;
}

/* raylib donne la position physique des touches (clavier QWERTY) :
   KEY_W/A/S/D correspondent donc a Z/Q/S/D sur un clavier AZERTY. */
static void lire_clavier(void)
{
    if (WindowShouldClose() || IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_X))
        demande_quitter = 1;                         /* croix, Echap ou X */
    if (touche(KEY_W))     empiler(CMD_DRONE_HAUT);
    if (touche(KEY_S))     empiler(CMD_DRONE_BAS);
    if (touche(KEY_A))     empiler(CMD_DRONE_GAUCHE);
    if (touche(KEY_D))     empiler(CMD_DRONE_DROITE);
    if (touche(KEY_UP))    empiler(CMD_ROBOT_HAUT);
    if (touche(KEY_DOWN))  empiler(CMD_ROBOT_BAS);
    if (touche(KEY_LEFT))  empiler(CMD_ROBOT_GAUCHE);
    if (touche(KEY_RIGHT)) empiler(CMD_ROBOT_DROITE);
    if (IsKeyPressed(KEY_SPACE)) empiler(CMD_ACTION);
    if (IsKeyPressed(KEY_TAB))   empiler(CMD_ROBOT_SUIVANT);
}

/* =====================================================================
   Interface affichage.h
   ===================================================================== */
void ihm_initialiser(void)
{
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT);
    InitWindow(LARG_FEN, HAUT_FEN, "EcoBots - Protection de la reserve");
    SetExitKey(KEY_NULL);   /* Echap est gere par lire_clavier() */
    SetTargetFPS(60);
}

void ihm_afficher(const Simulation *s)
{
    /* On dessine plusieurs images pendant la duree d'un tour (100 ms)
       pour que les animations restent fluides, en notant les touches. */
    double debut = GetTime();
    do {
        lire_clavier();
        dessiner_image(s);
    } while (GetTime() - debut < DUREE_TOUR_MS / 1000.0 && !demande_quitter);
}

Commande ihm_lire_commande(void)
{
    if (demande_quitter)
        return CMD_QUITTER;
    if (nb_cmd == 0)
        return CMD_AUCUNE;

    Commande c = file_cmd[0];
    for (int i = 1; i < nb_cmd; i++) file_cmd[i - 1] = file_cmd[i];
    nb_cmd--;
    return c;
}

void ihm_afficher_fin(const Simulation *s)
{
    /* panneau de fin pendant 4 s (ou jusqu'a une touche), sauf si la
       fenetre a ete fermee avec la croix */
    double debut = GetTime();
    while (!WindowShouldClose() && GetTime() - debut < 4.0
           && !(GetTime() - debut > 0.5 && GetKeyPressed() != 0)) {
        BeginDrawing();
        dessiner_scene(s);
        DrawRectangle(0, 0, LARG_FEN, HAUT_FEN, Fade(BLACK, 0.45f));
        Rectangle p = { LARG_FEN / 2.0f - 260, HAUT_FEN / 2.0f - 90, 520, 180 };
        rect_cartoon(p, 0.2f, FOND_HUD);
        const char *titre = "Mission terminee !";
        texte_cartoon(titre, LARG_FEN / 2.0f - largeur_texte(titre, 36) / 2, p.y + 30, 36,
                      (Color){ 255, 200, 70, 255 });
        char buf[64];
        snprintf(buf, sizeof buf, "%d dechets deposes / %d detectes", s->nb_collectes, s->nb_detectes);
        texte_cartoon(buf, LARG_FEN / 2.0f - largeur_texte(buf, 22) / 2, p.y + 100, 22, RAYWHITE);
        EndDrawing();
    }
}

void ihm_fermer(void)
{
    CloseWindow();
}

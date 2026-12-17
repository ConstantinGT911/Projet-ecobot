/* =====================================================================
   IHM CONSOLE (mode obligatoire du sujet) - Windows
   Le positionnement du curseur et les couleurs passent par deux petites
   fonctions (aller_en / couleur) : on peut les remplacer par celles du
   module "affichage_console.h" fourni en cours sans rien changer d'autre.
   ===================================================================== */
#include <stdio.h>
#include <conio.h>
#include <ctype.h>
#include <stdlib.h>
#include <windows.h>
#include "affichage.h"

/* Couleurs console Windows (texte + 16 * fond) */
#define NOIR      0
#define BLEU      1
#define VERT      2
#define CYAN      3
#define ROUGE     4
#define VIOLET    5
#define JAUNE     6
#define GRIS      7
#define GRIS_F    8
#define BLEU_C    9
#define VERT_C    10
#define CYAN_C    11
#define ROUGE_C   12
#define VIOLET_C  13
#define JAUNE_C   14
#define BLANC     15

static HANDLE console;
static int    couleur_courante = -1;

static void aller_en(int lig, int col)
{
    COORD c = { (SHORT)col, (SHORT)lig };
    SetConsoleCursorPosition(console, c);
}

static void couleur(int texte, int fond)
{
    int attr = texte + 16 * fond;
    if (attr != couleur_courante) {        /* evite des appels inutiles */
        SetConsoleTextAttribute(console, (WORD)attr);
        couleur_courante = attr;
    }
}

void ihm_initialiser(void)
{
    CONSOLE_CURSOR_INFO curseur = { 1, FALSE };
    console = GetStdHandle(STD_OUTPUT_HANDLE);
    SetConsoleCursorInfo(console, &curseur);   /* cache le curseur */
    system("cls");
}

/* Ecrit les 2 caracteres d'une case (une case = 2 colonnes, plus carre) */
static void dessiner_case(const Simulation *s, int x, int y)
{
    int fond = s->explore[y][x] ? VERT : NOIR;   /* zone jamais survolee = sombre */
    int r = robot_sur_case(s, x, y);

    if (r != -1) {
        const Robot *rb = &s->robots[r];
        couleur(r == s->robot_actif ? JAUNE_C : JAUNE, ROUGE);
        printf("R%c", rb->porte_dechet ? '*' : (char)('1' + r));
        return;
    }
    if (s->drone.pos.x == x && s->drone.pos.y == y) {
        couleur(BLANC, CYAN);
        printf("<>");
        return;
    }

    switch (s->grille[y][x]) {
        case OBSTACLE:
            switch (s->terrain[y][x]) {
                case TERRAIN_FORET:  couleur(VERT_C, VERT);  printf("^^"); break;
                case TERRAIN_EAU:    couleur(CYAN_C, BLEU);  printf("~~"); break;
                default:             couleur(BLANC, GRIS_F); printf("##"); break;
            }
            break;
        case CENTRE:
            couleur(NOIR, JAUNE_C);
            printf("[]");
            break;
        case DECHET: {
            int i = chercher_dechet(s, x, y);
            if (i != -1 && s->dechets[i].detecte) {
                couleur(ROUGE_C, fond);
                printf("()");
            } else {                         /* pas encore detecte : invisible */
                couleur(VERT_C, fond);
                printf("  ");
            }
            break;
        }
        default:
            couleur(VERT_C, fond);
            printf("  ");
            break;
    }
}

/* Vrai si la case est dans la zone 3x3 du drone */
static int dans_zone_drone(const Simulation *s, int x, int y)
{
    return abs(s->drone.pos.x - x) <= 1 && abs(s->drone.pos.y - y) <= 1;
}

void ihm_afficher(const Simulation *s)
{
    aller_en(0, 0);
    couleur(JAUNE_C, NOIR);
    printf("  ===== ECO BOTS - Protection de la reserve =====\n");

    /* bord haut */
    couleur(GRIS, NOIR);
    printf("+");
    for (int x = 0; x < LARGEUR; x++) printf("--");
    printf("+\n");

    for (int y = 0; y < HAUTEUR; y++) {
        couleur(GRIS, NOIR);
        printf("|");
        for (int x = 0; x < LARGEUR; x++) {
            /* la zone de detection du drone est surlignee en cyan */
            if (dans_zone_drone(s, x, y) && s->grille[y][x] != OBSTACLE
                && robot_sur_case(s, x, y) == -1
                && !(x == s->drone.pos.x && y == s->drone.pos.y)
                && s->grille[y][x] != DECHET && s->grille[y][x] != CENTRE) {
                couleur(CYAN_C, CYAN);
                printf("  ");
            } else {
                dessiner_case(s, x, y);
            }
        }
        couleur(GRIS, NOIR);
        printf("|\n");
    }

    printf("+");
    for (int x = 0; x < LARGEUR; x++) printf("--");
    printf("+\n");

    /* informations */
    couleur(BLANC, NOIR);
    printf(" Deposes : %-3d  Detectes : %-3d  Robot actif : %d/%d (%s)      \n",
           s->nb_collectes, s->nb_detectes, s->robot_actif + 1, s->nb_robots,
           s->robots[s->robot_actif].porte_dechet ? "charge" : "vide");
    couleur(GRIS, NOIR);
    printf(" Drone : ZQSD | Robot : fleches | Espace : collecter/deposer\n");
    printf(" Tab : robot suivant | X : quitter\n");
    printf(" Legende : <> drone  R robot  () dechet  [] centre  ^^ foret  ~~ eau  ## rocher\n");

    Sleep(DUREE_TOUR_MS);
}

Commande ihm_lire_commande(void)
{
    if (!_kbhit())
        return CMD_AUCUNE;

    int c = _getch();
    if (c == 0 || c == 224) {          /* touche speciale (fleches) */
        switch (_getch()) {
            case 72: return CMD_ROBOT_HAUT;
            case 80: return CMD_ROBOT_BAS;
            case 75: return CMD_ROBOT_GAUCHE;
            case 77: return CMD_ROBOT_DROITE;
        }
        return CMD_AUCUNE;
    }

    switch (toupper(c)) {
        case 'Z': return CMD_DRONE_HAUT;
        case 'S': return CMD_DRONE_BAS;
        case 'Q': return CMD_DRONE_GAUCHE;
        case 'D': return CMD_DRONE_DROITE;
        case ' ': return CMD_ACTION;
        case '\t': return CMD_ROBOT_SUIVANT;
        case 'X': case 27: return CMD_QUITTER;
    }
    return CMD_AUCUNE;
}

void ihm_afficher_fin(const Simulation *s)
{
    couleur(JAUNE_C, NOIR);
    printf("\n Fin de la simulation. Dechets deposes : %d (detectes : %d)\n",
           s->nb_collectes, s->nb_detectes);
}

void ihm_fermer(void)
{
    couleur(GRIS, NOIR);
}

#include <stdlib.h>
#include <time.h>
#include "simulation.h"
#include "affichage.h"

/* Boucle principale : identique quel que soit le mode d'affichage */
int main(void)
{
    Simulation s;

    srand((unsigned)time(NULL));
    initialiser_simulation(&s);
    ihm_initialiser();

    while (s.en_cours) {
        ihm_afficher(&s);                         /* dessine + attend un tour */
        appliquer_commande(&s, ihm_lire_commande());
        avancer_tour(&s);                         /* apparition des dechets   */
    }

    ihm_afficher_fin(&s);
    ihm_fermer();
    return 0;
}

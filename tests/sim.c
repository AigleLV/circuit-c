// Lance la simulation SANS raylib (make sim) : la preuve qu'elle ne dépend pas de l'affichage
#include "headless.h"

int main(void)
{
    return headless_run("circuits/ovale.txt", "voitures/gt.txt");
}
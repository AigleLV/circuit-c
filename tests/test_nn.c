// Teste le réseau de neurones (make test) : avec des poids choisis à la main, il doit calculer XOR
#include <stdio.h>
#include "nn.h"

int main(void)
{
    // 2 entrées, 2 neurones cachés, 1 sortie. -1 = faux, +1 = vrai
    const int   tailles[] = { 2, 2, 1 };
    const float poids[]   = {
        5.0f, 5.0f, 5.0f,     // caché 1 : « a OU b »   (poids de a, poids de b, biais)
        5.0f, 5.0f, -5.0f,    // caché 2 : « a ET b »
        5.0f, -5.0f, -5.0f,    // sortie  : « OU, mais pas ET »   (poids de caché 1, poids de caché 2, biais)
    };
    const float cas[4][3] = {   // a, b, résultat attendu
        { -1, -1, -1 },
        { -1, +1, +1 },
        { +1, -1, +1 },
        { +1, +1, -1 },
    };

    NeuralNet nn;
    if (!nn_create(&nn, 3, tailles)) return 1;
    if (nn.n_params != 9) {
        printf("ERREUR : %d poids au lieu de 9\n", nn.n_params);
        nn_free(&nn);
        return 1;
    }
    for (int i = 0; i < nn.n_params; i++) nn.params[i] = poids[i];

    int faux = 0;
    for (int k = 0; k < 4; k++) {
        float out;
        nn_forward(&nn, cas[k], &out);
        bool ok = out * cas[k][2] > 0.9f;       // le bon signe, et presque -1 ou +1
        printf("%+.0f XOR %+.0f = %+.3f   %s\n", cas[k][0], cas[k][1], out, ok ? "OK" : "FAUX");
        if (!ok) faux++;
    }
    nn_free(&nn);
    printf("XOR : %s\n", faux == 0 ? "OK" : "ERREUR");
    return faux == 0 ? 0 : 1;
}
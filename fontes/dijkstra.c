// Implementação das estruturas auxiliares do algoritmo de Dijkstra
#include "dijkstra.h"

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>

Dijkstra *dijkstra_iniciar(int n, int origem) {
    if (n <= 0 || origem < 0 || origem >= n) {
        fprintf(stderr, "dijkstra: parametros invalidos (n=%d, origem=%d)\n",
                n, origem);
        return NULL;
    }

    Dijkstra *d = malloc(sizeof(Dijkstra));
    if (!d) return NULL;

    d->dist = malloc((size_t)n * sizeof(long long));
    d->pred = malloc((size_t)n * sizeof(int));
    d->visitado = calloc((size_t)n, sizeof(char));
    if (!d->dist || !d->pred || !d->visitado) {
        dijkstra_liberar(d);
        return NULL;
    }

    d->n = n;
    d->origem = origem;
    for (int v = 0; v < n; v++) {
        d->dist[v] = LLONG_MAX;
        d->pred[v] = -1;
    }
    d->dist[origem] = 0;
    return d;
}

void dijkstra_liberar(Dijkstra *d) {
    if (!d) return;
    free(d->dist);
    free(d->pred);
    free(d->visitado);
    free(d);
}

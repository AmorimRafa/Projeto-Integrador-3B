// Implementação das estruturas auxiliares do algoritmo de Dijkstra
#include "dijkstra.h"

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>

#include "lista_adj.h"
#include "matriz_adj.h"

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

int dijkstra_menor_vertice(const Dijkstra *d) {
    if (!d) return -1;

    int melhor = -1;
    long long menor = LLONG_MAX;
    for (int v = 0; v < d->n; v++) {
        if (d->visitado[v]) continue;
        if (d->dist[v] < menor) {
            menor = d->dist[v];
            melhor = v;
        }
    }
    return melhor;
}

/* Tenta melhorar dist[v] passando por u. Ignora destinos inválidos,
 * visitados, pesos não positivos e somas que estourariam long long. */
static void relaxar_aresta(Dijkstra *d, int u, int v, int peso) {
    if (v < 0 || v >= d->n || d->visitado[v] || peso <= 0)
        return;
    if (d->dist[u] > LLONG_MAX - (long long)peso)
        return;

    long long nova = d->dist[u] + (long long)peso;
    if (nova < d->dist[v]) {
        d->dist[v] = nova;
        d->pred[v] = u;
    }
}

int dijkstra_relaxar_vizinhos(Dijkstra *d, const Grafo *g, int u) {
    if (!d || !g || !g->dados) return 1;
    if (d->n != g->n_vertices || u < 0 || u >= d->n) return 1;
    if (d->visitado[u] || d->dist[u] == LLONG_MAX) return 0;

    if (g->repr == REPR_LISTA) {
        const ListaAdj *l = (const ListaAdj *)g->dados;
        for (const NoViz *p = lista_vizinhos(l, u); p; p = p->prox)
            relaxar_aresta(d, u, p->v, p->peso);
        return 0;
    }

    if (g->repr == REPR_MATRIZ) {
        const MatrizAdj *m = (const MatrizAdj *)g->dados;
        for (int v = 0; v < d->n; v++) {
            int peso = matriz_peso(m, u, v);
            if (peso > 0)
                relaxar_aresta(d, u, v, peso);
        }
        return 0;
    }

    return 1;
}

void dijkstra_liberar(Dijkstra *d) {
    if (!d) return;
    free(d->dist);
    free(d->pred);
    free(d->visitado);
    free(d);
}

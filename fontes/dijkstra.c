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

/* Valida os parâmetros comuns às funções que recebem um grafo. */
static int validar_grafo(const Dijkstra *d, const Grafo *g, int u) {
    if (!d || !g || !g->dados) return 1;
    if (g->repr != REPR_LISTA && g->repr != REPR_MATRIZ) return 1;
    if (!d->dist || !d->pred || !d->visitado) return 1;
    if (d->n != g->n_vertices || u < 0 || u >= d->n) return 1;
    return 0;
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

/* Relaxa as saídas de u sem verificar se u está visitado. Pressupõe
 * parâmetros já validados e u alcançável. */
static int relaxar_saidas(Dijkstra *d, const Grafo *g, int u) {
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

int dijkstra_relaxar_vizinhos(Dijkstra *d, const Grafo *g, int u) {
    if (validar_grafo(d, g, u)) return 1;
    if (d->visitado[u] || d->dist[u] == LLONG_MAX) return 0;
    return relaxar_saidas(d, g, u);
}

int dijkstra_processar_vertice(Dijkstra *d, const Grafo *g, int u) {
    if (validar_grafo(d, g, u)) return 1;
    if (d->visitado[u] || d->dist[u] == LLONG_MAX) return 0;

    d->visitado[u] = 1;
    return relaxar_saidas(d, g, u);
}

int dijkstra_executar(Dijkstra *d, const Grafo *g) {
    if (!d || !g || !g->dados) return 1;
    if (g->repr != REPR_LISTA && g->repr != REPR_MATRIZ) return 1;
    if (!d->dist || !d->pred || !d->visitado) return 1;
    if (d->n != g->n_vertices) return 1;

    int u;
    while ((u = dijkstra_menor_vertice(d)) != -1) {
        if (dijkstra_processar_vertice(d, g, u) != 0)
            return 1;
    }
    return 0;
}

int dijkstra_reconstruir_caminho(const Dijkstra *d, int destino, int *caminho,
                                 int capacidade) {
    if (!d || !d->dist || !d->pred || !caminho || capacidade <= 0) return -1;
    if (d->n <= 0 || d->origem < 0 || d->origem >= d->n) return -1;
    if (destino < 0 || destino >= d->n) return -1;
    if (d->dist[destino] == LLONG_MAX) return -1;

    int qtd = 0;
    int atual = destino;
    while (atual != d->origem) {
        if (atual < 0 || atual >= d->n) return -1;
        qtd++;
        if (qtd > d->n) return -1; /* predecessor em ciclo */
        atual = d->pred[atual];
    }
    qtd++;

    if (qtd > capacidade) return -1;

    atual = destino;
    for (int i = qtd - 1; i >= 0; i--) {
        caminho[i] = atual;
        if (atual == d->origem) break;
        atual = d->pred[atual];
    }
    return qtd;
}

int dijkstra_consultar_caminho(const Grafo *g, int origem, int destino,
                               long long *custo, int *caminho, int capacidade) {
    if (custo) *custo = LLONG_MAX;
    if (!g || !g->dados || !custo || !caminho || capacidade <= 0) return -1;
    if (g->repr != REPR_LISTA && g->repr != REPR_MATRIZ) return -1;
    if (g->n_vertices <= 0) return -1;
    if (origem < 0 || origem >= g->n_vertices || destino < 0 ||
        destino >= g->n_vertices)
        return -1;

    if (origem == destino) {
        caminho[0] = origem;
        *custo = 0;
        return 1;
    }

    Dijkstra *d = dijkstra_iniciar(g->n_vertices, origem);
    if (!d) return -1;
    if (dijkstra_executar(d, g) != 0) {
        dijkstra_liberar(d);
        return -1;
    }
    if (d->dist[destino] == LLONG_MAX) {
        dijkstra_liberar(d);
        return -1;
    }

    int qtd = dijkstra_reconstruir_caminho(d, destino, caminho, capacidade);
    if (qtd < 0) {
        dijkstra_liberar(d);
        return -1;
    }

    *custo = d->dist[destino];
    dijkstra_liberar(d);
    return qtd;
}

void dijkstra_liberar(Dijkstra *d) {
    if (!d) return;
    free(d->dist);
    free(d->pred);
    free(d->visitado);
    free(d);
}

size_t dijkstra_memoria(int n) {
    size_t nv = n > 0 ? (size_t)n : 0;
    return sizeof(Dijkstra) +
           nv * (sizeof(long long) + sizeof(int) + sizeof(char));
}

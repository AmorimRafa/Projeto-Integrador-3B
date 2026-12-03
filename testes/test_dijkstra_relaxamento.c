/*
 * test_dijkstra_relaxamento.c — Valida o relaxamento das arestas do Dijkstra
 * nas representações por lista e por matriz.
 * Uso: test_dijkstra_relaxamento
 */
#include <limits.h>
#include <stdio.h>

#include "dijkstra.h"
#include "graph.h"

static int erros = 0;

#define VERIFICAR(condicao, mensagem)                    \
    do {                                                 \
        if (!(condicao)) {                               \
            fprintf(stderr, "FAIL: %s\n", mensagem);     \
            erros++;                                     \
        }                                                \
    } while (0)

static int montar_grafo(Grafo *g, Representacao repr) {
    if (grafo_iniciar(g, 4, repr) != 0) return 1;

    const int arestas[][3] = {
        {0, 1, 10},
        {0, 2, 5},
        {0, 3, 50},
        {1, 2, 1},
        {2, 1, 2},
        {1, 3, 1},
        {2, 3, 20},
        {3, 0, 1},
    };
    for (int i = 0; i < 8; i++) {
        if (grafo_adicionar_aresta_peso(g, arestas[i][0], arestas[i][1],
                                        arestas[i][2]) != 0)
            return 1;
    }
    return 0;
}

static int executar_cenario(Representacao repr, long long *dist, int *pred) {
    Grafo g;
    if (montar_grafo(&g, repr) != 0) {
        grafo_liberar(&g);
        return 1;
    }

    Dijkstra *d = dijkstra_iniciar(4, 0);
    if (!d) {
        grafo_liberar(&g);
        return 1;
    }

    const int ordem[] = {0, 2, 1, 3};
    int ok = 1;
    for (int i = 0; i < 4 && ok; i++) {
        int u = ordem[i];
        if (dijkstra_relaxar_vizinhos(d, &g, u) != 0) {
            ok = 0;
        } else {
            d->visitado[u] = 1;
        }
    }

    if (ok) {
        for (int v = 0; v < 4; v++) {
            dist[v] = d->dist[v];
            pred[v] = d->pred[v];
        }
    }

    dijkstra_liberar(d);
    grafo_liberar(&g);
    return ok ? 0 : 1;
}

int main(void) {
    const long long dist_esp[4] = {0, 7, 5, 8};
    const int pred_esp[4] = {-1, 2, 0, 1};

    for (int repr = REPR_LISTA; repr <= REPR_MATRIZ; repr++) {
        long long dist[4];
        int pred[4];
        if (executar_cenario((Representacao)repr, dist, pred) != 0) {
            fprintf(stderr, "FAIL: execucao do cenario\n");
            return 1;
        }
        for (int v = 0; v < 4; v++) {
            VERIFICAR(dist[v] == dist_esp[v], "distancia apos relaxamento");
            VERIFICAR(pred[v] == pred_esp[v], "predecessor apos relaxamento");
        }
    }

    /* Vizinho já visitado não deve ser atualizado. */
    Grafo g;
    if (montar_grafo(&g, REPR_LISTA) != 0) {
        fprintf(stderr, "FAIL: montagem do grafo auxiliar\n");
        grafo_liberar(&g);
        return 1;
    }
    Dijkstra *d = dijkstra_iniciar(4, 0);
    if (!d) {
        fprintf(stderr, "FAIL: dijkstra_iniciar retornou NULL\n");
        grafo_liberar(&g);
        return 1;
    }

    d->visitado[1] = 1;
    VERIFICAR(dijkstra_relaxar_vizinhos(d, &g, 0) == 0,
              "relaxamento com vizinho visitado");
    VERIFICAR(d->dist[1] == LLONG_MAX, "vizinho visitado nao atualizado");
    VERIFICAR(d->dist[2] == 5, "vizinho nao visitado atualizado");
    VERIFICAR(d->pred[2] == 0, "predecessor do vizinho atualizado");

    long long antes = d->dist[2];
    d->visitado[0] = 1;
    VERIFICAR(dijkstra_relaxar_vizinhos(d, &g, 0) == 0,
              "relaxamento de vertice visitado");
    VERIFICAR(d->dist[2] == antes, "vertice visitado nao relaxa");

    VERIFICAR(dijkstra_relaxar_vizinhos(NULL, &g, 0) != 0, "d NULL");
    VERIFICAR(dijkstra_relaxar_vizinhos(d, NULL, 0) != 0, "grafo NULL");
    VERIFICAR(dijkstra_relaxar_vizinhos(d, &g, -1) != 0, "u negativo");
    VERIFICAR(dijkstra_relaxar_vizinhos(d, &g, 4) != 0, "u fora do intervalo");

    dijkstra_liberar(d);
    grafo_liberar(&g);

    /* Soma que estouraria long long deve ser ignorada. */
    Grafo g2;
    if (grafo_iniciar(&g2, 2, REPR_LISTA) != 0 ||
        grafo_adicionar_aresta_peso(&g2, 0, 1, 10) != 0) {
        fprintf(stderr, "FAIL: montagem do grafo de overflow\n");
        grafo_liberar(&g2);
        return 1;
    }
    Dijkstra *d2 = dijkstra_iniciar(2, 0);
    if (!d2) {
        fprintf(stderr, "FAIL: dijkstra_iniciar retornou NULL\n");
        grafo_liberar(&g2);
        return 1;
    }
    d2->dist[0] = LLONG_MAX - 5;
    VERIFICAR(dijkstra_relaxar_vizinhos(d2, &g2, 0) == 0,
              "relaxamento com risco de overflow");
    VERIFICAR(d2->dist[1] == LLONG_MAX, "overflow evitado");
    dijkstra_liberar(d2);
    grafo_liberar(&g2);

    if (erros != 0) {
        printf("FAIL: %d verificacao(oes) falharam\n", erros);
        return 1;
    }
    printf("PASS: relaxamento das arestas\n");
    return 0;
}

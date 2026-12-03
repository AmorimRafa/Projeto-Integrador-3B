/*
 * test_dijkstra_execucao.c — Valida o controle de visitados e a execução
 * completa do Dijkstra nas representações por lista e por matriz.
 * Uso: test_dijkstra_execucao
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

static int executar_cenario(Representacao repr, long long *dist, int *pred,
                            char *visitado) {
    Grafo g = {0};
    if (montar_grafo(&g, repr) != 0) {
        grafo_liberar(&g);
        return 1;
    }

    Dijkstra *d = dijkstra_iniciar(4, 0);
    if (!d) {
        grafo_liberar(&g);
        return 1;
    }

    int ok = dijkstra_executar(d, &g) == 0;
    if (ok) {
        for (int v = 0; v < 4; v++) {
            dist[v] = d->dist[v];
            pred[v] = d->pred[v];
            visitado[v] = d->visitado[v];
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
        char visitado[4];
        if (executar_cenario((Representacao)repr, dist, pred, visitado) != 0) {
            fprintf(stderr, "FAIL: execucao do cenario\n");
            return 1;
        }
        for (int v = 0; v < 4; v++) {
            VERIFICAR(dist[v] == dist_esp[v], "distancia final");
            VERIFICAR(pred[v] == pred_esp[v], "predecessor final");
            VERIFICAR(visitado[v] != 0, "vertice alcancavel visitado");
        }
    }

    /* Uma segunda execução não deve reprocessar nem alterar o resultado. */
    Grafo g = {0};
    if (montar_grafo(&g, REPR_LISTA) != 0) {
        fprintf(stderr, "FAIL: montagem do grafo principal\n");
        grafo_liberar(&g);
        return 1;
    }
    Dijkstra *d = dijkstra_iniciar(4, 0);
    if (!d || dijkstra_executar(d, &g) != 0) {
        fprintf(stderr, "FAIL: primeira execucao\n");
        dijkstra_liberar(d);
        grafo_liberar(&g);
        return 1;
    }

    long long copia[4];
    for (int v = 0; v < 4; v++) copia[v] = d->dist[v];
    VERIFICAR(dijkstra_executar(d, &g) == 0, "segunda execucao");
    for (int v = 0; v < 4; v++)
        VERIFICAR(d->dist[v] == copia[v], "resultado estavel na reexecucao");

    dijkstra_liberar(d);
    grafo_liberar(&g);

    /* Chamadas repetidas de processamento não alteram o estado. */
    Grafo g2 = {0};
    if (montar_grafo(&g2, REPR_LISTA) != 0) {
        fprintf(stderr, "FAIL: montagem do grafo de reprocessamento\n");
        grafo_liberar(&g2);
        return 1;
    }
    Dijkstra *d2 = dijkstra_iniciar(4, 0);
    if (!d2) {
        fprintf(stderr, "FAIL: dijkstra_iniciar retornou NULL\n");
        grafo_liberar(&g2);
        return 1;
    }

    VERIFICAR(dijkstra_processar_vertice(d2, &g2, 0) == 0,
              "primeiro processamento");
    VERIFICAR(d2->visitado[0] != 0, "vertice marcado como visitado");
    long long dist1 = d2->dist[1];
    long long dist2 = d2->dist[2];
    long long dist3 = d2->dist[3];
    VERIFICAR(dijkstra_processar_vertice(d2, &g2, 0) == 0,
              "processamento repetido");
    VERIFICAR(d2->dist[1] == dist1 && d2->dist[2] == dist2 &&
                  d2->dist[3] == dist3,
              "processamento repetido nao altera distancias");

    dijkstra_liberar(d2);
    grafo_liberar(&g2);

    /* Vértices inalcançáveis não são visitados nem processados. */
    Grafo g3 = {0};
    if (grafo_iniciar(&g3, 3, REPR_LISTA) != 0 ||
        grafo_adicionar_aresta_peso(&g3, 0, 1, 7) != 0) {
        fprintf(stderr, "FAIL: montagem do grafo com inalcancavel\n");
        grafo_liberar(&g3);
        return 1;
    }
    Dijkstra *d3 = dijkstra_iniciar(3, 0);
    if (!d3 || dijkstra_executar(d3, &g3) != 0) {
        fprintf(stderr, "FAIL: execucao com inalcancavel\n");
        dijkstra_liberar(d3);
        grafo_liberar(&g3);
        return 1;
    }
    VERIFICAR(d3->dist[1] == 7, "distancia do alcancavel");
    VERIFICAR(d3->dist[2] == LLONG_MAX, "distancia do inalcancavel");
    VERIFICAR(d3->visitado[1] != 0, "alcancavel visitado");
    VERIFICAR(d3->visitado[2] == 0, "inalcancavel nao visitado");
    VERIFICAR(dijkstra_processar_vertice(d3, &g3, 2) == 0,
              "processamento de inalcancavel");
    VERIFICAR(d3->visitado[2] == 0, "inalcancavel nao marcado");

    /* Parâmetros inválidos. */
    VERIFICAR(dijkstra_executar(NULL, &g3) != 0, "d NULL na execucao");
    VERIFICAR(dijkstra_executar(d3, NULL) != 0, "grafo NULL na execucao");
    VERIFICAR(dijkstra_processar_vertice(NULL, &g3, 0) != 0,
              "d NULL no processamento");
    VERIFICAR(dijkstra_processar_vertice(d3, NULL, 0) != 0,
              "grafo NULL no processamento");
    VERIFICAR(dijkstra_processar_vertice(d3, &g3, -1) != 0,
              "u negativo no processamento");
    VERIFICAR(dijkstra_processar_vertice(d3, &g3, 3) != 0,
              "u fora do intervalo no processamento");

    dijkstra_liberar(d3);
    grafo_liberar(&g3);

    /* Tamanhos incompatíveis entre grafo e estrutura do Dijkstra. */
    Grafo g4 = {0};
    if (grafo_iniciar(&g4, 3, REPR_LISTA) != 0) {
        fprintf(stderr, "FAIL: montagem do grafo incompativel\n");
        grafo_liberar(&g4);
        return 1;
    }
    Dijkstra *d4 = dijkstra_iniciar(4, 0);
    if (!d4) {
        fprintf(stderr, "FAIL: dijkstra_iniciar retornou NULL\n");
        grafo_liberar(&g4);
        return 1;
    }
    VERIFICAR(dijkstra_executar(d4, &g4) != 0, "tamanhos incompativeis");
    VERIFICAR(dijkstra_processar_vertice(d4, &g4, 0) != 0,
              "tamanhos incompativeis no processamento");
    dijkstra_liberar(d4);
    grafo_liberar(&g4);

    if (erros != 0) {
        printf("FAIL: %d verificacao(oes) falharam\n", erros);
        return 1;
    }
    printf("PASS: controle de visitados e execucao do Dijkstra\n");
    return 0;
}

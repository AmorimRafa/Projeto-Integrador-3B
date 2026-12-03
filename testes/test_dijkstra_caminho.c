/*
 * test_dijkstra_caminho.c — Valida a reconstrução do menor caminho a partir
 * dos predecessores produzidos pelo Dijkstra.
 * Uso: test_dijkstra_caminho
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

static int preparar(Representacao repr, Grafo *g, Dijkstra **d) {
    if (montar_grafo(g, repr) != 0) return 1;
    *d = dijkstra_iniciar(4, 0);
    if (!*d) return 1;
    return dijkstra_executar(*d, g);
}

static int comparar_caminho(const int *caminho, const int *esperado, int qtd) {
    for (int i = 0; i < qtd; i++) {
        if (caminho[i] != esperado[i]) return 0;
    }
    return 1;
}

int main(void) {
    for (int repr = REPR_LISTA; repr <= REPR_MATRIZ; repr++) {
        Grafo g = {0};
        Dijkstra *d = NULL;
        if (preparar((Representacao)repr, &g, &d) != 0) {
            fprintf(stderr, "FAIL: preparacao do cenario\n");
            dijkstra_liberar(d);
            grafo_liberar(&g);
            return 1;
        }

        int caminho[4];

        const int esp3[4] = {0, 2, 1, 3};
        VERIFICAR(dijkstra_reconstruir_caminho(d, 3, caminho, 4) == 4,
                  "quantidade de vertices ate 3");
        VERIFICAR(comparar_caminho(caminho, esp3, 4), "caminho ate 3");

        long long soma = 0;
        int arestas_ok = 1;
        for (int i = 1; i < 4; i++) {
            int peso = grafo_peso_aresta(&g, caminho[i - 1], caminho[i]);
            if (peso <= 0) {
                arestas_ok = 0;
            } else {
                soma += peso;
            }
        }
        VERIFICAR(arestas_ok, "arestas do caminho reconstruido");
        VERIFICAR(soma == d->dist[3], "soma do caminho igual a distancia");

        const int esp1[3] = {0, 2, 1};
        VERIFICAR(dijkstra_reconstruir_caminho(d, 1, caminho, 4) == 3,
                  "quantidade de vertices ate 1");
        VERIFICAR(comparar_caminho(caminho, esp1, 3), "caminho ate 1");

        const int esp2[2] = {0, 2};
        VERIFICAR(dijkstra_reconstruir_caminho(d, 2, caminho, 4) == 2,
                  "quantidade de vertices ate 2");
        VERIFICAR(comparar_caminho(caminho, esp2, 2), "caminho ate 2");

        VERIFICAR(dijkstra_reconstruir_caminho(d, 0, caminho, 4) == 1,
                  "caminho da origem para ela mesma");
        VERIFICAR(caminho[0] == 0, "origem no caminho trivial");

        int buffer[4] = {-7, -7, -7, -7};
        VERIFICAR(dijkstra_reconstruir_caminho(d, 3, buffer, 3) == -1,
                  "capacidade insuficiente");
        for (int i = 0; i < 4; i++)
            VERIFICAR(buffer[i] == -7, "buffer intacto com capacidade curta");

        VERIFICAR(dijkstra_reconstruir_caminho(d, -1, caminho, 4) == -1,
                  "destino negativo");
        VERIFICAR(dijkstra_reconstruir_caminho(d, 4, caminho, 4) == -1,
                  "destino fora do intervalo");
        VERIFICAR(dijkstra_reconstruir_caminho(NULL, 3, caminho, 4) == -1,
                  "d NULL");
        VERIFICAR(dijkstra_reconstruir_caminho(d, 3, NULL, 4) == -1,
                  "caminho NULL");
        VERIFICAR(dijkstra_reconstruir_caminho(d, 3, caminho, 0) == -1,
                  "capacidade zero");

        dijkstra_liberar(d);
        grafo_liberar(&g);
    }

    /* Destino inalcançável e consulta antes da execução. */
    Grafo g = {0};
    if (grafo_iniciar(&g, 3, REPR_LISTA) != 0 ||
        grafo_adicionar_aresta_peso(&g, 0, 1, 7) != 0) {
        fprintf(stderr, "FAIL: montagem do grafo com inalcancavel\n");
        grafo_liberar(&g);
        return 1;
    }
    Dijkstra *d = dijkstra_iniciar(3, 0);
    if (!d) {
        fprintf(stderr, "FAIL: dijkstra_iniciar retornou NULL\n");
        grafo_liberar(&g);
        return 1;
    }

    int caminho[3];
    VERIFICAR(dijkstra_reconstruir_caminho(d, 1, caminho, 3) == -1,
              "consulta antes da execucao");
    VERIFICAR(dijkstra_executar(d, &g) == 0, "execucao do grafo reduzido");
    VERIFICAR(dijkstra_reconstruir_caminho(d, 1, caminho, 3) == 2,
              "caminho para o alcancavel");
    VERIFICAR(caminho[0] == 0 && caminho[1] == 1,
              "sequencia do caminho para o alcancavel");
    VERIFICAR(dijkstra_reconstruir_caminho(d, 2, caminho, 3) == -1,
              "destino inalcancavel");
    VERIFICAR(dijkstra_reconstruir_caminho(d, 0, caminho, 3) == 1,
              "origem no grafo reduzido");
    VERIFICAR(caminho[0] == 0, "origem correta no grafo reduzido");

    dijkstra_liberar(d);
    grafo_liberar(&g);

    /* Predecessores em ciclo devem ser rejeitados. */
    Dijkstra *dc = dijkstra_iniciar(3, 0);
    if (!dc) {
        fprintf(stderr, "FAIL: dijkstra_iniciar retornou NULL\n");
        return 1;
    }
    dc->dist[1] = 5;
    dc->dist[2] = 6;
    dc->pred[1] = 2;
    dc->pred[2] = 1;
    VERIFICAR(dijkstra_reconstruir_caminho(dc, 1, caminho, 3) == -1,
              "ciclo de predecessores");
    dijkstra_liberar(dc);

    if (erros != 0) {
        printf("FAIL: %d verificacao(oes) falharam\n", erros);
        return 1;
    }
    printf("PASS: reconstrucao do menor caminho\n");
    return 0;
}

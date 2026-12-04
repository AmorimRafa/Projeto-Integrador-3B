/*
 * test_io_valorado.c — Verifica a leitura de arestas valoradas e a integração
 * com as representações do grafo.
 * Uso: test_io_valorado
 */
#include <stdio.h>
#include <stdlib.h>

#include "graph.h"
#include "io.h"

static int erros = 0;

#define VERIFICAR(condicao, mensagem)                    \
    do {                                                 \
        if (!(condicao)) {                               \
            fprintf(stderr, "FAIL: %s\n", mensagem);     \
            erros++;                                     \
        }                                                \
    } while (0)

int main(void) {
    int n = 0, m = 0, *U = NULL, *V = NULL, *P = NULL;

    if (io_ler_arestas_valoradas("dados/toy/rotas_valoradas.txt",
                                 &n, &m, &U, &V, &P) != 0) {
        fprintf(stderr, "FAIL: leitura do grafo toy valorado\n");
        return 1;
    }

    if (n != 5 || m != 6) {
        fprintf(stderr, "FAIL: dimensoes do grafo toy valorado\n");
        free(U);
        free(V);
        free(P);
        return 1;
    }

    const int U_esp[6] = {0, 1, 2, 2, 3, 4};
    const int V_esp[6] = {1, 2, 0, 3, 4, 4};
    const int P_esp[6] = {1250, 900, 1500, 700, 1100, 500};
    for (int i = 0; i < 6; i++) {
        VERIFICAR(U[i] == U_esp[i] && V[i] == V_esp[i] && P[i] == P_esp[i],
                  "aresta valorada lida na ordem esperada");
    }

    Grafo gl;
    if (grafo_iniciar(&gl, n, REPR_LISTA) != 0) {
        fprintf(stderr, "FAIL: inicializacao do grafo em lista\n");
        free(U);
        free(V);
        free(P);
        return 1;
    }
    for (int i = 0; i < m; i++)
        VERIFICAR(grafo_adicionar_aresta_peso(&gl, U[i], V[i], P[i]) == 0,
                  "insercao valorada na lista");
    VERIFICAR(grafo_peso_aresta(&gl, 0, 1) == 1250, "peso 0->1 na lista");
    VERIFICAR(grafo_peso_aresta(&gl, 2, 0) == 1500, "peso 2->0 na lista");
    VERIFICAR(grafo_peso_aresta(&gl, 0, 3) == 0, "aresta ausente na lista");
    VERIFICAR(grafo_adicionar_aresta(&gl, 0, 3) == 0,
              "insercao sem peso explicito");
    VERIFICAR(grafo_peso_aresta(&gl, 0, 3) == 1,
              "peso padrao 1 na lista");
    grafo_liberar(&gl);

    Grafo gm;
    if (grafo_iniciar(&gm, n, REPR_MATRIZ) != 0) {
        fprintf(stderr, "FAIL: inicializacao do grafo em matriz\n");
        free(U);
        free(V);
        free(P);
        return 1;
    }
    for (int i = 0; i < m; i++)
        VERIFICAR(grafo_adicionar_aresta_peso(&gm, U[i], V[i], P[i]) == 0,
                  "insercao valorada na matriz");
    VERIFICAR(grafo_peso_aresta(&gm, 0, 1) == 1250, "peso 0->1 na matriz");
    VERIFICAR(grafo_peso_aresta(&gm, 2, 0) == 1500, "peso 2->0 na matriz");
    VERIFICAR(grafo_peso_aresta(&gm, 0, 3) == 0, "aresta ausente na matriz");
    grafo_liberar(&gm);

    free(U);
    free(V);
    free(P);

    /* Arquivo da Fase I: sem terceira coluna, peso padrão 1. */
    U = V = P = NULL;
    if (io_ler_arestas_valoradas("dados/toy/cfc_simples.txt",
                                 &n, &m, &U, &V, &P) != 0) {
        fprintf(stderr, "FAIL: leitura do grafo toy sem pesos\n");
        return 1;
    }
    if (n != 5 || m != 6) {
        fprintf(stderr, "FAIL: dimensoes do grafo toy sem pesos\n");
        free(U);
        free(V);
        free(P);
        return 1;
    }
    for (int i = 0; i < m; i++)
        VERIFICAR(P[i] == 1, "peso padrao 1 ao ler arquivo da Fase I");
    free(U);
    free(V);
    free(P);

    /* io_ler_arestas continua funcionando com arquivo valorado. */
    U = V = NULL;
    if (io_ler_arestas("dados/toy/rotas_valoradas.txt", &n, &m, &U, &V) != 0) {
        fprintf(stderr, "FAIL: leitura legada de arquivo valorado\n");
        return 1;
    }
    if (n != 5 || m != 6) {
        fprintf(stderr, "FAIL: dimensoes na leitura legada\n");
        free(U);
        free(V);
        return 1;
    }
    free(U);
    free(V);

    if (erros != 0) {
        printf("FAIL: %d verificacao(oes) falharam\n", erros);
        return 1;
    }
    printf("PASS: leitura valorada e integracao com o grafo\n");
    return 0;
}

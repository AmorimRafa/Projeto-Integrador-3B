/*
 * test_matriz_peso.c — Verifica o armazenamento de pesos na matriz.
 * Uso: test_matriz_peso
 */
#include <stdio.h>
#include <stdlib.h>

#include "matriz_adj.h"

static int erros = 0;

#define VERIFICAR(condicao, mensagem)                    \
    do {                                                 \
        if (!(condicao)) {                               \
            fprintf(stderr, "FAIL: %s\n", mensagem);     \
            erros++;                                     \
        }                                                \
    } while (0)

int main(void) {
    MatrizAdj *m = matriz_criar(4);
    if (!m) {
        fprintf(stderr, "FAIL: nao foi possivel criar a matriz\n");
        return 1;
    }

    VERIFICAR(matriz_inserir_peso(m, 0, 1, 1250) == 0,
              "insercao 0->1 com peso 1250");
    VERIFICAR(matriz_inserir_peso(m, 0, 2, 900) == 0,
              "insercao 0->2 com peso 900");
    VERIFICAR(matriz_inserir(m, 1, 3) == 0,
              "insercao 1->3 com peso padrao");

    VERIFICAR(matriz_peso(m, 0, 1) == 1250, "peso 1250 em 0->1");
    VERIFICAR(matriz_peso(m, 0, 2) == 900, "peso 900 em 0->2");
    VERIFICAR(matriz_peso(m, 1, 3) == 1, "peso padrao 1 em 1->3");
    VERIFICAR(matriz_tem_aresta(m, 0, 1) == 1, "0->1 deve existir");
    VERIFICAR(matriz_tem_aresta(m, 0, 2) == 1, "0->2 deve existir");

    VERIFICAR(matriz_peso(m, 0, 3) == 0, "0->3 deve ter peso zero");
    VERIFICAR(matriz_peso(m, 3, 0) == 0, "3->0 deve ter peso zero");
    VERIFICAR(matriz_tem_aresta(m, 0, 3) == 0, "0->3 nao deve existir");
    VERIFICAR(matriz_tem_aresta(m, 3, 0) == 0, "3->0 nao deve existir");

    VERIFICAR(matriz_inserir_peso(m, 0, 1, 0) != 0,
              "peso zero deve ser rejeitado");
    VERIFICAR(matriz_inserir_peso(m, 0, 1, -5) != 0,
              "peso negativo deve ser rejeitado");
    VERIFICAR(matriz_inserir_peso(m, -1, 1, 10) != 0,
              "origem invalida deve ser rejeitada");
    VERIFICAR(matriz_inserir_peso(m, 0, 4, 10) != 0,
              "destino invalido deve ser rejeitado");
    VERIFICAR(matriz_inserir_peso(NULL, 0, 1, 10) != 0,
              "matriz nula deve ser rejeitada");
    VERIFICAR(matriz_peso(m, 0, 1) == 1250,
              "insercao invalida nao deve alterar o peso existente");

    VERIFICAR(matriz_peso(NULL, 0, 1) == 0, "matriz nula deve retornar 0");
    VERIFICAR(matriz_peso(m, -1, 0) == 0, "origem -1 deve retornar 0");
    VERIFICAR(matriz_peso(m, 0, 4) == 0, "destino 4 deve retornar 0");
    VERIFICAR(matriz_tem_aresta(m, -1, 0) == 0,
              "origem invalida nao deve ter aresta");
    VERIFICAR(matriz_tem_aresta(m, 0, 4) == 0,
              "destino invalido nao deve ter aresta");

    size_t memoria_esperada = sizeof(MatrizAdj) + 4 * sizeof(int *) +
                              16 * sizeof(int);
    VERIFICAR(matriz_memoria(m) == memoria_esperada,
              "memoria da matriz deve continuar O(V^2)");

    matriz_liberar(m);

    if (erros != 0) {
        printf("FAIL: %d verificacao(oes) falharam\n", erros);
        return 1;
    }
    printf("PASS: pesos armazenados corretamente na matriz\n");
    return 0;
}

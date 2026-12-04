/*
 * test_lista_peso.c — Verifica o armazenamento de pesos na lista de adjacência.
 * Uso: test_lista_peso
 */
#include <stdio.h>
#include <stdlib.h>

#include "lista_adj.h"

static int erros = 0;

#define VERIFICAR(condicao, mensagem)                    \
    do {                                                 \
        if (!(condicao)) {                               \
            fprintf(stderr, "FAIL: %s\n", mensagem);     \
            erros++;                                     \
        }                                                \
    } while (0)

int main(void) {
    ListaAdj *l = lista_criar(4);
    if (!l) {
        fprintf(stderr, "FAIL: nao foi possivel criar a lista\n");
        return 1;
    }

    VERIFICAR(sizeof(NoViz) == 2 * sizeof(int) + sizeof(void *),
              "NoViz deve continuar compacto (dois ints e um ponteiro)");

    VERIFICAR(lista_inserir_peso(l, 0, 1, 1250) == 0,
              "insercao 0->1 com peso 1250");
    VERIFICAR(lista_inserir_peso(l, 0, 2, 900) == 0,
              "insercao 0->2 com peso 900");
    VERIFICAR(lista_inserir(l, 1, 3) == 0,
              "insercao 1->3 com peso padrao");

    VERIFICAR(lista_inserir_peso(l, 0, 1, 0) != 0,
              "peso zero deve ser rejeitado");
    VERIFICAR(lista_inserir_peso(l, 0, 1, -5) != 0,
              "peso negativo deve ser rejeitado");
    VERIFICAR(lista_inserir_peso(l, -1, 1, 10) != 0,
              "origem invalida deve ser rejeitada");
    VERIFICAR(lista_inserir_peso(l, 0, 4, 10) != 0,
              "destino invalido deve ser rejeitado");
    VERIFICAR(lista_inserir_peso(NULL, 0, 1, 10) != 0,
              "lista nula deve ser rejeitada");

    int achou_1 = 0, achou_2 = 0;
    for (const NoViz *p = lista_vizinhos(l, 0); p; p = p->prox) {
        if (p->v == 1 && p->peso == 1250)
            achou_1 = 1;
        if (p->v == 2 && p->peso == 900)
            achou_2 = 1;
    }
    VERIFICAR(achou_1, "peso 1250 preservado em 0->1");
    VERIFICAR(achou_2, "peso 900 preservado em 0->2");

    const NoViz *p = lista_vizinhos(l, 1);
    VERIFICAR(p != NULL && p->v == 3 && p->peso == 1,
              "lista_inserir deve usar peso padrao 1");

    VERIFICAR(lista_vizinhos(l, -1) == NULL, "vertice -1 deve ser invalido");
    VERIFICAR(lista_vizinhos(l, 4) == NULL, "vertice 4 deve ser invalido");

    size_t memoria_esperada = sizeof(ListaAdj) + 4 * sizeof(NoViz *) +
                              3 * sizeof(NoViz);
    VERIFICAR(lista_memoria(l) == memoria_esperada,
              "memoria da lista deve incluir o campo peso");

    lista_liberar(l);

    if (erros != 0) {
        printf("FAIL: %d verificacao(oes) falharam\n", erros);
        return 1;
    }
    printf("PASS: pesos armazenados corretamente na lista\n");
    return 0;
}

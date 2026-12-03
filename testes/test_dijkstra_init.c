/*
 * test_dijkstra_init.c — Valida a inicialização das estruturas do Dijkstra.
 * Uso: test_dijkstra_init
 */
#include <limits.h>
#include <stdio.h>

#include "dijkstra.h"

static int erros = 0;

#define VERIFICAR(condicao, mensagem)                    \
    do {                                                 \
        if (!(condicao)) {                               \
            fprintf(stderr, "FAIL: %s\n", mensagem);     \
            erros++;                                     \
        }                                                \
    } while (0)

int main(void) {
    const int n = 5;
    const int origem = 2;

    Dijkstra *d = dijkstra_iniciar(n, origem);
    if (!d) {
        fprintf(stderr, "FAIL: dijkstra_iniciar retornou NULL\n");
        return 1;
    }

    VERIFICAR(d->n == n, "quantidade de vertices");
    VERIFICAR(d->origem == origem, "vertice de origem");
    for (int v = 0; v < n; v++) {
        VERIFICAR(d->pred[v] == -1, "predecessor inicial -1");
        VERIFICAR(d->visitado[v] == 0, "vertice inicial nao visitado");
        if (v == origem)
            VERIFICAR(d->dist[v] == 0, "distancia da origem e zero");
        else
            VERIFICAR(d->dist[v] == LLONG_MAX,
                      "demais distancias sao infinitas");
    }

    dijkstra_liberar(d);

    VERIFICAR(dijkstra_iniciar(0, 0) == NULL, "n invalido");
    VERIFICAR(dijkstra_iniciar(3, -1) == NULL, "origem negativa");
    VERIFICAR(dijkstra_iniciar(3, 3) == NULL, "origem fora do intervalo");

    dijkstra_liberar(NULL);

    if (erros != 0) {
        printf("FAIL: %d verificacao(oes) falharam\n", erros);
        return 1;
    }
    printf("PASS: inicializacao do Dijkstra\n");
    return 0;
}

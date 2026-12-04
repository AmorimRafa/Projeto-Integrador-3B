/*
 * test_dijkstra_selecao.c — Valida a seleção do vértice de menor distância.
 * Uso: test_dijkstra_selecao
 */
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
    Dijkstra *d = dijkstra_iniciar(5, 0);
    if (!d) {
        fprintf(stderr, "FAIL: dijkstra_iniciar retornou NULL\n");
        return 1;
    }

    VERIFICAR(dijkstra_menor_vertice(d) == 0, "origem selecionada");
    VERIFICAR(d->visitado[0] == 0, "selecao nao marca visitado");

    d->visitado[0] = 1;
    VERIFICAR(dijkstra_menor_vertice(d) == -1, "sem vertices alcancaveis");

    d->dist[3] = 500;
    d->dist[1] = 1200;
    d->dist[4] = 500;
    VERIFICAR(dijkstra_menor_vertice(d) == 3, "empate escolhe menor indice");

    d->visitado[3] = 1;
    VERIFICAR(dijkstra_menor_vertice(d) == 4, "proximo menor alcancavel");

    d->visitado[4] = 1;
    VERIFICAR(dijkstra_menor_vertice(d) == 1, "ultimo alcancavel");

    d->visitado[1] = 1;
    VERIFICAR(dijkstra_menor_vertice(d) == -1, "todos visitados");

    VERIFICAR(dijkstra_menor_vertice(NULL) == -1, "NULL retorna -1");

    dijkstra_liberar(d);

    if (erros != 0) {
        printf("FAIL: %d verificacao(oes) falharam\n", erros);
        return 1;
    }
    printf("PASS: selecao do menor vertice\n");
    return 0;
}

#ifndef DIJKSTRA_H
#define DIJKSTRA_H

#include "graph.h"

/*
 * dijkstra.h — Estruturas auxiliares para o algoritmo de Dijkstra.
 *
 * As distâncias usam long long para acomodar a soma dos pesos sem overflow.
 * LLONG_MAX representa um vértice ainda não alcançado.
 */

typedef struct {
    int n;           /* quantidade de vértices */
    int origem;      /* vértice de partida */
    long long *dist; /* dist[v] = menor distância conhecida até v */
    int *pred;       /* pred[v] = predecessor de v, -1 se nenhum */
    char *visitado;  /* visitado[v] != 0 quando v já foi fechado */
} Dijkstra;

/* Inicializa distâncias, predecessores e visitados para a origem indicada.
 * Retorna NULL em caso de parâmetros inválidos ou falha de alocação. */
Dijkstra *dijkstra_iniciar(int n, int origem);

/* Retorna o vértice não visitado com a menor distância acumulada.
 * Em caso de empate, retorna o menor índice. Retorna -1 se todos os vértices
 * estiverem visitados ou se os restantes forem inalcançáveis. */
int dijkstra_menor_vertice(const Dijkstra *d);

/* Relaxa todas as arestas de saída de u, atualizando dist e pred dos
 * vizinhos ainda não visitados. Funciona com lista ou matriz de adjacência.
 * Retorna 0 em sucesso; 1 em caso de parâmetros inválidos. Se u já foi
 * visitado ou é inalcançável, a função não altera nada e retorna 0. */
int dijkstra_relaxar_vizinhos(Dijkstra *d, const Grafo *g, int u);

/* Libera as estruturas auxiliares. Aceita NULL. */
void dijkstra_liberar(Dijkstra *d);

#endif /* DIJKSTRA_H */

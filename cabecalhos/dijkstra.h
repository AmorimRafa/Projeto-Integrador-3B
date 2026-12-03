#ifndef DIJKSTRA_H
#define DIJKSTRA_H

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

/* Libera as estruturas auxiliares. Aceita NULL. */
void dijkstra_liberar(Dijkstra *d);

#endif /* DIJKSTRA_H */

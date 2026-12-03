#ifndef CAMINHO_MINIMO_H
#define CAMINHO_MINIMO_H

#include <stddef.h>
#include "lista_adj.h"
#include "matriz_adj.h"

/*
 * caminho_minimo.h — Algoritmos de Menor Caminho (Fase II — Plano de Ensino CCO096):
 *   1. Dijkstra com Min-Heap Binário sobre Lista de Adjacência: O((V + E) log V)
 *   2. Dijkstra com Varredura Linear sobre Lista de Adjacência: O(V^2 + E)
 *   3. Dijkstra sobre Matriz de Adjacência: O(V^2)
 *   4. Bellman-Ford sobre Lista de Adjacência (suporta pesos negativos e detecta
 *      ciclos negativos): O(V * E)
 */

typedef struct {
    int n;                 /* quantidade de vértices */
    int origem;            /* vértice fonte */
    int ciclo_negativo;    /* 1 se Bellman-Ford detectou ciclo negativo alcançável */
    int alcancaveis;       /* total de vértices com dist < INFINITY */
    double *dist;          /* dist[v] = menor distância a partir de origem */
    int *pai;              /* pai[v] = predecessor na árvore de caminhos mínimos (-1 se raiz/inalcançável) */
} ResultadoCaminho;

ResultadoCaminho *dijkstra_lista_heap(const ListaAdj *l, int origem);
ResultadoCaminho *dijkstra_lista_vetor(const ListaAdj *l, int origem);
ResultadoCaminho *dijkstra_matriz(const MatrizAdj *m, int origem);
ResultadoCaminho *bellman_ford_lista(const ListaAdj *l, int origem);

/* Reconstrói o caminho da origem até destino em caminho[] (ordem origem -> destino).
 * Retorna o número de vértices no caminho, ou 0 se inalcançável. */
int caminho_reconstruir(const ResultadoCaminho *r, int destino, int *caminho, int max_tam);

void caminho_liberar(ResultadoCaminho *r);

/* Consumo de memória auxiliar (bytes) de cada estratégia */
size_t dijkstra_heap_memoria(int n);
size_t dijkstra_vetor_memoria(int n);
size_t bellman_ford_memoria(int n);

#endif /* CAMINHO_MINIMO_H */

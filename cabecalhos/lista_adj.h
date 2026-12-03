#ifndef LISTA_ADJ_H
#define LISTA_ADJ_H

#include <stddef.h>

/*
 * lista_adj.h — Lista de adjacência para grafo direcionado (ponderado ou não).
 * Cada vértice u tem uma lista encadeada dos seus sucessores v (u -> v, peso).
 */

typedef struct NoViz {
    int v;               /* vértice destino */
    double peso;         /* peso/custo da aresta (padrão = 1.0) */
    struct NoViz *prox;
} NoViz;

typedef struct {
    int n;               /* quantidade de vértices */
    NoViz **adj;         /* array adj[u] = cabeça da lista de sucessores de u */
} ListaAdj;

ListaAdj *lista_criar(int n);
int lista_inserir(ListaAdj *l, int u, int v);
int lista_inserir_ponderada(ListaAdj *l, int u, int v, double peso);
const NoViz *lista_vizinhos(const ListaAdj *l, int u);
void lista_liberar(ListaAdj *l);
size_t lista_memoria(const ListaAdj *l);

#endif /* LISTA_ADJ_H */

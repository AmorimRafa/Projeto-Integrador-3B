#include "graph.h"
#include "lista_adj.h"
#include "matriz_adj.h"

#include <stdlib.h>

int grafo_iniciar(Grafo *g, int n_vertices, Representacao repr) {
    if (!g || n_vertices <= 0) return 1;
    g->n_vertices = n_vertices;
    g->n_arestas = 0;
    g->ponderado = 0;
    g->repr = repr;
    if (repr == REPR_LISTA)
        g->dados = lista_criar(n_vertices);
    else
        g->dados = matriz_criar(n_vertices);
    return g->dados ? 0 : 1;
}

int grafo_adicionar_aresta_ponderada(Grafo *g, int u, int v, double peso) {
    if (!g || !g->dados) return 1;
    int rc;
    if (g->repr == REPR_LISTA)
        rc = lista_inserir_ponderada((ListaAdj *)g->dados, u, v, peso);
    else
        rc = matriz_inserir_ponderada((MatrizAdj *)g->dados, u, v, peso);
    if (rc == 0) {
        g->n_arestas++;
        if (peso != 1.0) g->ponderado = 1;
    }
    return rc;
}

int grafo_adicionar_aresta(Grafo *g, int u, int v) {
    return grafo_adicionar_aresta_ponderada(g, u, v, 1.0);
}

void grafo_liberar(Grafo *g) {
    if (!g || !g->dados) return;
    if (g->repr == REPR_LISTA)
        lista_liberar((ListaAdj *)g->dados);
    else
        matriz_liberar((MatrizAdj *)g->dados);
    g->dados = NULL;
}

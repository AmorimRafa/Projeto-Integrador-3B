#ifndef GRAPH_H
#define GRAPH_H

typedef enum {
    REPR_LISTA = 0,
    REPR_MATRIZ = 1
} Representacao;

typedef struct {
    int n_vertices;     /* quantidade de vértices |V| */
    int n_arestas;      /* quantidade de arestas |E|  */
    int ponderado;      /* 0 = não ponderado, 1 = ponderado */
    Representacao repr; /* lista ou matriz de adjacência */
    void *dados;        /* ListaAdj* ou MatrizAdj* */
} Grafo;

int grafo_iniciar(Grafo *g, int n_vertices, Representacao repr);
int grafo_adicionar_aresta(Grafo *g, int u, int v);
int grafo_adicionar_aresta_ponderada(Grafo *g, int u, int v, double peso);
void grafo_liberar(Grafo *g);

#endif /* GRAPH_H */

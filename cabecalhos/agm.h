#ifndef AGM_H
#define AGM_H

#include <stddef.h>
#include "lista_adj.h"
#include "matriz_adj.h"

/*
 * agm.h — Árvore (ou Floresta) Geradora Mínima (Fase II — Plano de Ensino CCO096):
 *   1. Kruskal com Ordenação O(E log E) + Union-Find O(E alpha(V))
 *   2. Prim com Min-Heap Binário sobre Lista de Adjacência: O((V + E) log V)
 *   3. Prim com Varredura Linear sobre Matriz de Adjacência: O(V^2)
 *
 * Opera sobre a topologia viária não-direcionada subjacente (menor peso entre u-v).
 */

typedef struct {
    int u;
    int v;
    double peso;
} ArestaAGM;

typedef struct {
    int n;                    /* quantidade de vértices */
    int arestas_agm;          /* quantidade de arestas selecionadas */
    int componentes_conexas;  /* 1 se árvore única; >1 se floresta geradora mínima */
    double custo_total;       /* soma dos pesos das arestas da AGM */
    ArestaAGM *arestas;       /* lista das arestas da AGM */
} ResultadoAGM;

ResultadoAGM *kruskal_lista(const ListaAdj *l);
ResultadoAGM *prim_lista_heap(const ListaAdj *l, int raiz);
ResultadoAGM *prim_matriz(const MatrizAdj *m, int raiz);

void agm_liberar(ResultadoAGM *r);

size_t kruskal_memoria(int n, int m);
size_t prim_heap_memoria(int n);
size_t prim_matriz_memoria(int n);

#endif /* AGM_H */

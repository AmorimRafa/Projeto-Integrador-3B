#ifndef MATRIZ_ADJ_H
#define MATRIZ_ADJ_H

#include <stddef.h>

/*
 * matriz_adj.h — Matriz de adjacência para grafo direcionado e valorado.
 * M[u][v] == 0  se a aresta u -> v não existe.
 * M[u][v] > 0   se existe; o valor é o peso da aresta.
 */

typedef struct {
    int n;   /* quantidade de vértices */
    int **m; /* matriz n x n: 0 = ausente, > 0 = peso */
} MatrizAdj;

/* Cria matriz zerada para n vértices. Retorna NULL em erro. */
MatrizAdj *matriz_criar(int n);

/* Insere/atualiza aresta u -> v com peso > 0. Retorna 0 em sucesso. */
int matriz_inserir_peso(MatrizAdj *m, int u, int v, int peso);

/* Insere aresta u -> v com peso padrão 1 (compatibilidade com a Fase I). */
int matriz_inserir(MatrizAdj *m, int u, int v);

/* Consulta se existe aresta u -> v. Retorna 1 se sim, 0 se não. */
int matriz_tem_aresta(const MatrizAdj *m, int u, int v);

/* Retorna o peso de u -> v, ou 0 se a aresta não existir. */
int matriz_peso(const MatrizAdj *m, int u, int v);

/* Libera toda a memória da matriz. */
void matriz_liberar(MatrizAdj *m);

/* Estima a memória (bytes) usada pela matriz: ponteiros + células int. */
size_t matriz_memoria(const MatrizAdj *m);

#endif /* MATRIZ_ADJ_H */

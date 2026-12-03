#ifndef MATRIZ_ADJ_H
#define MATRIZ_ADJ_H

#include <stddef.h>

/*
 * matriz_adj.h — Matriz de adjacência para grafo direcionado ponderado.
 * m[u][v] == 1 se existe aresta u -> v, 0 caso contrário.
 * pesos[u][v] armazena o menor peso inserido para u -> v (INFINITY se ausente).
 */

typedef struct {
    int n;           /* quantidade de vértices */
    int **m;         /* matriz de adjacência binária n x n */
    double **pesos;  /* matriz de pesos n x n */
} MatrizAdj;

MatrizAdj *matriz_criar(int n);
int matriz_inserir(MatrizAdj *m, int u, int v);
int matriz_inserir_ponderada(MatrizAdj *m, int u, int v, double peso);
int matriz_tem_aresta(const MatrizAdj *m, int u, int v);
double matriz_peso(const MatrizAdj *m, int u, int v);
void matriz_liberar(MatrizAdj *m);
size_t matriz_memoria(const MatrizAdj *m);

#endif /* MATRIZ_ADJ_H */

#include "matriz_adj.h"

#include <math.h>
#include <stdlib.h>

size_t matriz_memoria(const MatrizAdj *m) {
    if (!m) return 0;
    size_t n = (size_t)m->n;
    return sizeof(MatrizAdj)
         + n * sizeof(int *) + n * n * sizeof(int)
         + n * sizeof(double *) + n * n * sizeof(double);
}

MatrizAdj *matriz_criar(int n) {
    if (n <= 0) return NULL;
    MatrizAdj *m = malloc(sizeof(MatrizAdj));
    if (!m) return NULL;
    m->n = n;
    m->m = malloc((size_t)n * sizeof(int *));
    m->pesos = malloc((size_t)n * sizeof(double *));
    if (!m->m || !m->pesos) {
        free(m->m);
        free(m->pesos);
        free(m);
        return NULL;
    }
    for (int i = 0; i < n; i++) {
        m->m[i] = calloc((size_t)n, sizeof(int));
        m->pesos[i] = malloc((size_t)n * sizeof(double));
        if (!m->m[i] || !m->pesos[i]) {
            free(m->m[i]);
            free(m->pesos[i]);
            for (int j = 0; j < i; j++) {
                free(m->m[j]);
                free(m->pesos[j]);
            }
            free(m->m);
            free(m->pesos);
            free(m);
            return NULL;
        }
        for (int j = 0; j < n; j++)
            m->pesos[i][j] = INFINITY;
    }
    return m;
}

int matriz_inserir_ponderada(MatrizAdj *m, int u, int v, double peso) {
    if (!m || u < 0 || u >= m->n || v < 0 || v >= m->n)
        return 1;
    if (!m->m[u][v] || peso < m->pesos[u][v])
        m->pesos[u][v] = peso;
    m->m[u][v] = 1;
    return 0;
}

int matriz_inserir(MatrizAdj *m, int u, int v) {
    return matriz_inserir_ponderada(m, u, v, 1.0);
}

int matriz_tem_aresta(const MatrizAdj *m, int u, int v) {
    if (!m || u < 0 || u >= m->n || v < 0 || v >= m->n)
        return 0;
    return m->m[u][v];
}

double matriz_peso(const MatrizAdj *m, int u, int v) {
    if (!m || u < 0 || u >= m->n || v < 0 || v >= m->n || !m->m[u][v])
        return INFINITY;
    return m->pesos[u][v];
}

void matriz_liberar(MatrizAdj *m) {
    if (!m) return;
    for (int i = 0; i < m->n; i++) {
        free(m->m[i]);
        free(m->pesos[i]);
    }
    free(m->m);
    free(m->pesos);
    free(m);
}

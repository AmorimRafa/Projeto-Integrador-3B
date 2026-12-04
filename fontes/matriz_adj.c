#include "matriz_adj.h"

#include <limits.h>
#include <math.h>
#include <stdlib.h>

size_t matriz_memoria(const MatrizAdj *m) {
    if (!m) return 0;
    size_t n = (size_t)m->n;
    return sizeof(MatrizAdj) + n * sizeof(int *) + n * n * sizeof(int);
}

MatrizAdj *matriz_criar(int n) {
    if (n <= 0) return NULL;
    MatrizAdj *m = malloc(sizeof(MatrizAdj));
    if (!m) return NULL;
    m->n = n;
    m->m = malloc((size_t)n * sizeof(int *));
    if (!m->m) { free(m); return NULL; }
    for (int i = 0; i < n; i++) {
        m->m[i] = calloc((size_t)n, sizeof(int));
        if (!m->m[i]) {
            for (int j = 0; j < i; j++) free(m->m[j]);
            free(m->m);
            free(m);
            return NULL;
        }
    }
    return m;
}

int matriz_inserir_peso(MatrizAdj *m, int u, int v, int peso) {
    if (!m || u < 0 || u >= m->n || v < 0 || v >= m->n || peso <= 0)
        return 1;
    m->m[u][v] = peso;
    return 0;
}

int matriz_inserir_ponderada(MatrizAdj *m, int u, int v, double peso) {
    if (!isfinite(peso) || peso > (double)INT_MAX) return 1;
    long arredondado = lround(peso);
    if (arredondado <= 0) return 1;
    int atual = matriz_peso(m, u, v);
    if (atual > 0 && atual <= arredondado) {
        /* Já existe aresta mais barata: mantém o menor peso. */
        return (!m || u < 0 || u >= m->n || v < 0 || v >= m->n) ? 1 : 0;
    }
    return matriz_inserir_peso(m, u, v, (int)arredondado);
}

int matriz_inserir(MatrizAdj *m, int u, int v) {
    return matriz_inserir_peso(m, u, v, 1);
}

int matriz_peso(const MatrizAdj *m, int u, int v) {
    if (!m || u < 0 || u >= m->n || v < 0 || v >= m->n)
        return 0;
    return m->m[u][v];
}

int matriz_tem_aresta(const MatrizAdj *m, int u, int v) {
    return matriz_peso(m, u, v) > 0;
}

void matriz_liberar(MatrizAdj *m) {
    if (!m) return;
    for (int i = 0; i < m->n; i++)
        free(m->m[i]);
    free(m->m);
    free(m);
}

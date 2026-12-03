#include "io.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    int u;
    int v;
} ParAresta;

static int cmp_par_aresta(const void *a, const void *b) {
    const ParAresta *pa = (const ParAresta *)a;
    const ParAresta *pb = (const ParAresta *)b;
    if (pa->u != pb->u) return (pa->u > pb->u) - (pa->u < pb->u);
    return (pa->v > pb->v) - (pa->v < pb->v);
}

static char *proxima_linha_util(FILE *f, char *buf, int tam) {
    while (fgets(buf, tam, f) != NULL) {
        char *p = buf;
        while (*p == ' ' || *p == '\t') p++;
        if (*p == '\n' || *p == '\r' || *p == '\0' || *p == '#')
            continue;
        return buf;
    }
    return NULL;
}

int io_ler_header(const char *caminho, int *n_vertices, int *n_arestas) {
    FILE *f = fopen(caminho, "r");
    if (!f) {
        fprintf(stderr, "io: nao foi possivel abrir %s\n", caminho);
        return 1;
    }
    char buf[256];
    if (!proxima_linha_util(f, buf, sizeof(buf)) ||
        sscanf(buf, "%d %d", n_vertices, n_arestas) != 2) {
        fprintf(stderr, "io: cabecalho invalido (esperado \"V E\")\n");
        fclose(f);
        return 1;
    }
    if (*n_vertices <= 0 || *n_arestas < 0) {
        fprintf(stderr, "io: cabecalho com valores invalidos\n");
        fclose(f);
        return 1;
    }
    fclose(f);
    return 0;
}

int io_ler_arestas_ponderadas(const char *caminho, int *n_vertices, int *n_arestas,
                              int **U, int **V, double **W, int *tem_pesos) {
    if (io_ler_header(caminho, n_vertices, n_arestas) != 0)
        return 1;

    FILE *f = fopen(caminho, "r");
    if (!f) return 1;

    size_t cap = (*n_arestas > 0) ? (size_t)(*n_arestas) : 1;
    int *u = malloc(cap * sizeof(int));
    int *v = malloc(cap * sizeof(int));
    double *w = malloc(cap * sizeof(double));
    if (!u || !v || !w) {
        free(u); free(v); free(w);
        fclose(f);
        return 1;
    }

    char buf[256];
    proxima_linha_util(f, buf, sizeof(buf)); /* pula cabeçalho */

    int leu_peso = 0;
    for (int i = 0; i < *n_arestas; i++) {
        if (!proxima_linha_util(f, buf, sizeof(buf))) {
            fprintf(stderr, "io: aresta %d ausente\n", i);
            free(u); free(v); free(w); fclose(f);
            return 1;
        }
        double peso = 1.0;
        int campos = sscanf(buf, "%d %d %lf", &u[i], &v[i], &peso);
        if (campos < 2) {
            fprintf(stderr, "io: aresta %d invalida\n", i);
            free(u); free(v); free(w); fclose(f);
            return 1;
        }
        if (campos == 3) leu_peso = 1;
        w[i] = peso;
    }
    fclose(f);
    *U = u;
    *V = v;
    if (W) *W = w;
    else free(w);
    if (tem_pesos) *tem_pesos = leu_peso;
    return 0;
}

int io_ler_arestas(const char *caminho, int *n_vertices, int *n_arestas,
                   int **U, int **V) {
    return io_ler_arestas_ponderadas(caminho, n_vertices, n_arestas, U, V, NULL, NULL);
}

int io_validar_vertices(const int *U, const int *V, int n_arestas, int n_vertices) {
    for (int i = 0; i < n_arestas; i++) {
        if (U[i] < 0 || U[i] >= n_vertices || V[i] < 0 || V[i] >= n_vertices) {
            fprintf(stderr, "io: vertice fora de [0,%d) na aresta %d: %d -> %d\n",
                    n_vertices, i, U[i], V[i]);
            return 1;
        }
    }
    return 0;
}

int io_processar_arestas(const int *U, const int *V, int n_arestas,
                         int *auto_lacos, int *duplicadas) {
    *auto_lacos = 0;
    *duplicadas = 0;
    if (n_arestas <= 0) return 0;

    ParAresta *pares = malloc((size_t)n_arestas * sizeof(ParAresta));
    if (!pares) return 1;

    for (int i = 0; i < n_arestas; i++) {
        if (U[i] == V[i]) (*auto_lacos)++;
        pares[i].u = U[i];
        pares[i].v = V[i];
    }

    qsort(pares, (size_t)n_arestas, sizeof(ParAresta), cmp_par_aresta);

    int run = 1;
    for (int i = 1; i < n_arestas; i++) {
        if (pares[i].u == pares[i - 1].u && pares[i].v == pares[i - 1].v) {
            /* Mantém a mesma contagem triangular de pares repetidos da Fase I */
            *duplicadas += run;
            run++;
        } else {
            run = 1;
        }
    }

    free(pares);
    return 0;
}

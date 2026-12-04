// Arquivo para entrada/saída dos dados
#include "io.h"

#include <errno.h>
#include <limits.h>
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

typedef struct {
    int u;
    int v;
    int peso;
    int pos; /* posição original no arquivo (desempate estável) */
} ArestaValorada;

static int cmp_aresta_valorada(const void *a, const void *b) {
    const ArestaValorada *pa = (const ArestaValorada *)a;
    const ArestaValorada *pb = (const ArestaValorada *)b;
    if (pa->u != pb->u) return (pa->u > pb->u) - (pa->u < pb->u);
    if (pa->v != pb->v) return (pa->v > pb->v) - (pa->v < pb->v);
    return (pa->pos > pb->pos) - (pa->pos < pb->pos);
}

/* Pula linhas em branco e comentários (#). Retorna a linha lida ou NULL. */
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

/* Converte um token inteiro, aceitando apenas o número completo. */
static int converter_inteiro(const char *texto, int *valor) {
    char *fim;
    errno = 0;
    long numero = strtol(texto, &fim, 10);
    if (texto == fim || *fim != '\0' || errno == ERANGE ||
        numero < INT_MIN || numero > INT_MAX)
        return 1;
    *valor = (int)numero;
    return 0;
}

static void liberar_arestas(int *u, int *v, int *p) {
    free(u);
    free(v);
    free(p);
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

/*
 * Lê as arestas. Se P não for NULL, também devolve os pesos; linhas sem a
 * terceira coluna recebem peso 1. A validação dos valores fica a cargo do
 * chamador (a consistência do grafo valorado é tratada à parte).
 */
static int ler_arestas(const char *caminho, int *n_vertices, int *n_arestas,
                       int **U, int **V, int **P) {
    if (io_ler_header(caminho, n_vertices, n_arestas) != 0)
        return 1;

    FILE *f = fopen(caminho, "r");
    if (!f) return 1;

    size_t capacidade = (*n_arestas > 0) ? (size_t)*n_arestas : 1;
    int *u = malloc(capacidade * sizeof(int));
    int *v = malloc(capacidade * sizeof(int));
    int *p = P ? malloc(capacidade * sizeof(int)) : NULL;
    if (!u || !v || (P && !p)) {
        liberar_arestas(u, v, p);
        fclose(f);
        return 1;
    }

    char buf[256];
    /* pula o cabeçalho */
    proxima_linha_util(f, buf, sizeof(buf));

    for (int i = 0; i < *n_arestas; i++) {
        if (!proxima_linha_util(f, buf, sizeof(buf))) {
            fprintf(stderr, "io: aresta %d ausente\n", i);
            liberar_arestas(u, v, p);
            fclose(f);
            return 1;
        }

        char *token = strtok(buf, " \t\r\n");
        if (!token || converter_inteiro(token, &u[i])) {
            fprintf(stderr, "io: aresta %d invalida (esperado \"u v [peso]\")\n", i);
            liberar_arestas(u, v, p);
            fclose(f);
            return 1;
        }

        token = strtok(NULL, " \t\r\n");
        if (!token || converter_inteiro(token, &v[i])) {
            fprintf(stderr, "io: aresta %d invalida (esperado \"u v [peso]\")\n", i);
            liberar_arestas(u, v, p);
            fclose(f);
            return 1;
        }

        int peso = 1;
        token = strtok(NULL, " \t\r\n");
        if (token && converter_inteiro(token, &peso)) {
            fprintf(stderr, "io: peso invalido na aresta %d\n", i);
            liberar_arestas(u, v, p);
            fclose(f);
            return 1;
        }
        if (strtok(NULL, " \t\r\n") != NULL) {
            fprintf(stderr, "io: aresta %d com campos extras\n", i);
            liberar_arestas(u, v, p);
            fclose(f);
            return 1;
        }
        if (p) p[i] = peso;
    }

    fclose(f);
    *U = u;
    *V = v;
    if (P) *P = p;
    return 0;
}

int io_ler_arestas(const char *caminho, int *n_vertices, int *n_arestas,
                   int **U, int **V) {
    return ler_arestas(caminho, n_vertices, n_arestas, U, V, NULL);
}

int io_ler_arestas_valoradas(const char *caminho, int *n_vertices,
                             int *n_arestas, int **U, int **V, int **P) {
    if (!P) return 1;
    return ler_arestas(caminho, n_vertices, n_arestas, U, V, P);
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

int io_validar_pesos(const int *P, int n_arestas) {
    if (n_arestas > 0 && !P) {
        fprintf(stderr, "io: vetor de pesos ausente\n");
        return 1;
    }
    for (int i = 0; i < n_arestas; i++) {
        if (P[i] <= 0) {
            fprintf(stderr, "io: peso invalido na aresta %d: %d\n", i, P[i]);
            return 1;
        }
    }
    return 0;
}

int io_validar_duplicadas_valoradas(const int *U, const int *V, const int *P,
                                    int n_arestas) {
    if (n_arestas > 0 && (!U || !V || !P)) {
        fprintf(stderr, "io: vetores ausentes na validacao de duplicadas\n");
        return 1;
    }
    if (n_arestas <= 1) return 0;

    /* Ordena as arestas por (u, v, posição no arquivo): as repetições de um
     * mesmo par ficam vizinhas, e a validação custa O(E log E) em vez de
     * comparar todos os pares (O(E²)). */
    ArestaValorada *a = malloc((size_t)n_arestas * sizeof(ArestaValorada));
    if (!a) {
        fprintf(stderr, "io: memoria insuficiente na validacao de duplicadas\n");
        return 1;
    }
    for (int i = 0; i < n_arestas; i++) {
        a[i].u = U[i];
        a[i].v = V[i];
        a[i].peso = P[i];
        a[i].pos = i;
    }
    qsort(a, (size_t)n_arestas, sizeof(ArestaValorada), cmp_aresta_valorada);

    int inicio = 0; /* primeira ocorrência do par atual */
    for (int i = 1; i < n_arestas; i++) {
        if (a[i].u != a[inicio].u || a[i].v != a[inicio].v) {
            inicio = i;
        } else if (a[i].peso != a[inicio].peso) {
            fprintf(stderr,
                    "io: aresta duplicada inconsistente %d -> %d "
                    "(pesos %d e %d)\n",
                    a[i].u, a[i].v, a[inicio].peso, a[i].peso);
            free(a);
            return 1;
        }
    }
    free(a);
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

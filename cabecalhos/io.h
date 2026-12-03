#ifndef IO_H
#define IO_H

int io_ler_header(const char *caminho, int *n_vertices, int *n_arestas);

/* Lê arestas não ponderadas ("u v"). Retrocompatível com a Fase I. */
int io_ler_arestas(const char *caminho, int *n_vertices, int *n_arestas,
                   int **U, int **V);

/* Lê arestas com suporte opcional a pesos ("u v" ou "u v w"). */
int io_ler_arestas_ponderadas(const char *caminho, int *n_vertices, int *n_arestas,
                              int **U, int **V, double **W, int *tem_pesos);

int io_validar_vertices(const int *U, const int *V, int n_arestas, int n_vertices);

/* Otimizado em O(E log E) via ordenação de pares (u, v). */
int io_processar_arestas(const int *U, const int *V, int n_arestas,
                         int *auto_lacos, int *duplicadas);

#endif /* IO_H */

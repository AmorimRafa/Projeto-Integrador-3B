#ifndef IO_H
#define IO_H
// Header correpondente ao io.c
/*
 * io.h — Leitura e processamento do arquivo de entrada (edge list).
 * Formato: "V E" na 1ª linha, depois "u v [peso]" por aresta
 * (ver documentacao/formato_entrada.md).
 */

/* Lê o cabeçalho "V E". Retorna 0 em sucesso. */
int io_ler_header(const char *caminho, int *n_vertices, int *n_arestas);

/* Lê todas as arestas para arrays alocados dinamicamente (*U e *V devem
 * ser liberados com free pelo chamador). Pesos, se existirem, são ignorados.
 * Retorna 0 em sucesso. */
int io_ler_arestas(const char *caminho, int *n_vertices, int *n_arestas,
                   int **U, int **V);

/* Lê as arestas e os pesos inteiros. Linhas sem a terceira coluna recebem
 * peso 1, preservando a compatibilidade com os arquivos da Fase I. *U, *V e
 * *P devem ser liberados com free pelo chamador. Retorna 0 em sucesso. */
int io_ler_arestas_valoradas(const char *caminho, int *n_vertices,
                             int *n_arestas, int **U, int **V, int **P);

/* Lê arestas com peso real opcional ("u v" ou "u v w"); linhas sem peso
 * recebem 1.0. Se W for NULL, os pesos são descartados; *tem_pesos (se não
 * NULL) indica se alguma linha trouxe peso. Retorna 0 em sucesso. */
int io_ler_arestas_ponderadas(const char *caminho, int *n_vertices, int *n_arestas,
                              int **U, int **V, double **W, int *tem_pesos);

/* Valida que todos os endpoints estão em [0, n_vertices). Retorna 0 se ok. */
int io_validar_vertices(const int *U, const int *V, int n_arestas, int n_vertices);

/* Verifica se todos os pesos são inteiros positivos. Retorna 0 se ok. */
int io_validar_pesos(const int *P, int n_arestas);

/* Verifica se há arestas duplicadas com pesos inconsistentes, em
 * O(E log E) (ordenação dos pares). Retorna 0 se ok. */
int io_validar_duplicadas_valoradas(const int *U, const int *V, const int *P,
                                    int n_arestas);

/* Processa as arestas: conta auto-laços e duplicadas (par origem,destino).
 * duplicadas: quantos pares se repetem. Otimizado em O(E log E) via
 * ordenação dos pares (u, v). Retorna 0 em sucesso. */
int io_processar_arestas(const int *U, const int *V, int n_arestas,
                         int *auto_lacos, int *duplicadas);

#endif /* IO_H */

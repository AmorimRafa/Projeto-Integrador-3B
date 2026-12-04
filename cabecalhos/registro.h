/* cabecalhos/registro.h */
#ifndef REGISTRO_H
#define REGISTRO_H

#include <stddef.h>

typedef struct {
    const char *dataset;
    const char *repr;
    int n_vertices;
    int n_arestas;
    int n_cfc;
    int n_armadilhas;
    size_t memoria_bytes;
    double ms_leitura;
    double ms_tarjan;
    double ms_armadilha;
} Resultado;

typedef struct {
    const char *dataset;
    const char *repr;
    int n_vertices;
    int n_arestas;
    int repeticoes;
    size_t mem_estrutura_bytes;
    size_t mem_dijkstra_heap_bytes;
    size_t mem_dijkstra_vetor_bytes;
    size_t mem_bellman_ford_bytes;
    size_t mem_kruskal_bytes;
    size_t mem_prim_heap_bytes;
    double ms_dijkstra_heap_media;
    double ms_dijkstra_heap_dp;
    double ms_dijkstra_vetor_media;
    double ms_dijkstra_vetor_dp;
    double ms_bellman_ford_media;
    double ms_bellman_ford_dp;
    double ms_kruskal_media;
    double ms_kruskal_dp;
    double ms_prim_heap_media;
    double ms_prim_heap_dp;
    double custo_agm;
} ResultadoFase2;

int resultado_registrar(const char *caminho_csv, const Resultado *r);
int resultado_fase2_registrar(const char *caminho_csv, const ResultadoFase2 *r);

#endif /* REGISTRO_H */

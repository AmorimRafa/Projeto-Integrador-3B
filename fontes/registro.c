/* fontes/registro.c */
#include "registro.h"

#include <stdio.h>

int resultado_registrar(const char *caminho_csv, const Resultado *r) {
    if (!caminho_csv || !r) return 1;

    FILE *teste = fopen(caminho_csv, "r");
    int novo = (teste == NULL);
    if (teste) fclose(teste);

    FILE *f = fopen(caminho_csv, "a");
    if (!f) {
        fprintf(stderr, "registro: nao foi possivel abrir %s\n", caminho_csv);
        return 1;
    }

    if (novo) {
        fprintf(f,
            "dataset,repr,V,E,n_cfc,n_armadilhas,memoria_bytes,"
            "ms_leitura,ms_tarjan,ms_armadilha\n");
    }

    fprintf(f,
        "%s,%s,%d,%d,%d,%d,%zu,%.4f,%.4f,%.4f\n",
        r->dataset, r->repr, r->n_vertices, r->n_arestas,
        r->n_cfc, r->n_armadilhas, r->memoria_bytes,
        r->ms_leitura, r->ms_tarjan, r->ms_armadilha
    );

    fclose(f);
    return 0;
}

int resultado_fase2_registrar(const char *caminho_csv, const ResultadoFase2 *r) {
    if (!caminho_csv || !r) return 1;

    FILE *teste = fopen(caminho_csv, "r");
    int novo = (teste == NULL);
    if (teste) fclose(teste);

    FILE *f = fopen(caminho_csv, "a");
    if (!f) {
        fprintf(stderr, "registro: nao foi possivel abrir %s\n", caminho_csv);
        return 1;
    }

    if (novo) {
        fprintf(f,
            "dataset,repr,V,E,repeticoes,mem_estrutura_bytes,"
            "mem_dijkstra_heap_bytes,mem_dijkstra_vetor_bytes,mem_bellman_ford_bytes,"
            "mem_kruskal_bytes,mem_prim_heap_bytes,"
            "ms_dijkstra_heap_media,ms_dijkstra_heap_dp,"
            "ms_dijkstra_vetor_media,ms_dijkstra_vetor_dp,"
            "ms_bellman_ford_media,ms_bellman_ford_dp,"
            "ms_kruskal_media,ms_kruskal_dp,"
            "ms_prim_heap_media,ms_prim_heap_dp,custo_agm\n");
    }

    fprintf(f,
        "%s,%s,%d,%d,%d,%zu,%zu,%zu,%zu,%zu,%zu,"
        "%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.2f\n",
        r->dataset, r->repr, r->n_vertices, r->n_arestas, r->repeticoes,
        r->mem_estrutura_bytes, r->mem_dijkstra_heap_bytes, r->mem_dijkstra_vetor_bytes,
        r->mem_bellman_ford_bytes, r->mem_kruskal_bytes, r->mem_prim_heap_bytes,
        r->ms_dijkstra_heap_media, r->ms_dijkstra_heap_dp,
        r->ms_dijkstra_vetor_media, r->ms_dijkstra_vetor_dp,
        r->ms_bellman_ford_media, r->ms_bellman_ford_dp,
        r->ms_kruskal_media, r->ms_kruskal_dp,
        r->ms_prim_heap_media, r->ms_prim_heap_dp, r->custo_agm
    );

    fclose(f);
    return 0;
}

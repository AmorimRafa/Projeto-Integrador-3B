/*
 * main.c — Ponto de entrada do sistema (Fases I e II).
 * Uso:
 *   grafo <arquivo.txt> [--matriz] [--comparar]
 *   grafo <arquivo.txt> --fase2 [--origem U] [--destino V] [--repeticoes N] [--matriz] [--comparar]
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "graph.h"
#include "lista_adj.h"
#include "matriz_adj.h"
#include "io.h"
#include "scc.h"
#include "armadilha.h"
#include "caminho_minimo.h"
#include "agm.h"
#include "metricas.h"
#include "registro.h"

static void calcular_estatisticas(const double *amostras, int n, double *media, double *dp) {
    if (n <= 0) {
        *media = 0.0;
        *dp = 0.0;
        return;
    }
    double soma = 0.0;
    for (int i = 0; i < n; i++) soma += amostras[i];
    *media = soma / n;
    double var = 0.0;
    for (int i = 0; i < n; i++) {
        double d = amostras[i] - *media;
        var += d * d;
    }
    *dp = (n > 1) ? sqrt(var / (n - 1)) : 0.0;
}

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr,
            "uso: %s <arquivo.txt> [--matriz] [--comparar] [--fase2] "
            "[--origem U] [--destino V] [--repeticoes N]\n",
            argv[0]);
        return 2;
    }

    Representacao repr = REPR_LISTA;
    int comparar = 0;
    int fase2 = 0;
    int origem = 0;
    int destino = -1;
    int repeticoes = 10;

    for (int i = 2; i < argc; i++) {
        if (strcmp(argv[i], "--matriz") == 0) repr = REPR_MATRIZ;
        else if (strcmp(argv[i], "--comparar") == 0) comparar = 1;
        else if (strcmp(argv[i], "--fase2") == 0) fase2 = 1;
        else if (strcmp(argv[i], "--origem") == 0 && i + 1 < argc) origem = atoi(argv[++i]);
        else if (strcmp(argv[i], "--destino") == 0 && i + 1 < argc) destino = atoi(argv[++i]);
        else if (strcmp(argv[i], "--repeticoes") == 0 && i + 1 < argc) {
            repeticoes = atoi(argv[++i]);
            if (repeticoes < 1) repeticoes = 1;
        }
    }

    Cronometro t_leitura, t_tarjan, t_armadilha;

    cronometro_iniciar(&t_leitura);
    int n, m, loops, dups, tem_pesos, *U = NULL, *V = NULL;
    double *W = NULL;
    if (io_ler_arestas_ponderadas(argv[1], &n, &m, &U, &V, &W, &tem_pesos) != 0)
        return 2;
    if (io_validar_vertices(U, V, m, n) != 0) {
        free(U); free(V); free(W);
        return 2;
    }
    io_processar_arestas(U, V, m, &loops, &dups);
    double ms_leitura = cronometro_ms(&t_leitura);

    printf("Leitura+validacao: %.4f ms\n", ms_leitura);
    printf("V=%d E=%d ponderado=%s auto-lacos=%d duplicadas=%d\n",
           n, m, tem_pesos ? "sim" : "nao (peso=1.0)", loops, dups);

    Grafo g;
    if (grafo_iniciar(&g, n, repr) != 0) {
        free(U); free(V); free(W);
        return 1;
    }
    for (int i = 0; i < m; i++)
        grafo_adicionar_aresta_ponderada(&g, U[i], V[i], W[i]);

    size_t memoria_bytes = (repr == REPR_LISTA)
        ? lista_memoria((ListaAdj *)g.dados)
        : matriz_memoria((MatrizAdj *)g.dados);

    printf("Memoria %s: %zu bytes\n",
           (repr == REPR_LISTA) ? "lista" : "matriz", memoria_bytes);

    if (comparar) {
        ListaAdj *lcmp = lista_criar(n);
        MatrizAdj *mcmp = matriz_criar(n);
        if (lcmp && mcmp) {
            for (int i = 0; i < m; i++) {
                lista_inserir_ponderada(lcmp, U[i], V[i], W[i]);
                matriz_inserir_ponderada(mcmp, U[i], V[i], W[i]);
            }
            printf("\n--- Comparacao de Memoria (Estruturas Base e Auxiliares) ---\n");
            printf("Lista de adjacencia  : %zu bytes\n", lista_memoria(lcmp));
            printf("Matriz de adjacencia : %zu bytes\n", matriz_memoria(mcmp));
            printf("Aux. Dijkstra Heap   : %zu bytes\n", dijkstra_heap_memoria(n));
            printf("Aux. Dijkstra Vetor  : %zu bytes\n", dijkstra_vetor_memoria(n));
            printf("Aux. Bellman-Ford    : %zu bytes\n", bellman_ford_memoria(n));
            printf("Aux. Kruskal (DSU)   : %zu bytes\n", kruskal_memoria(n, m));
            printf("Aux. Prim Heap       : %zu bytes\n", prim_heap_memoria(n));
        }
        lista_liberar(lcmp);
        matriz_liberar(mcmp);
    }

    ListaAdj *l = (repr == REPR_LISTA) ? (ListaAdj *)g.dados : NULL;
    ListaAdj *l_tmp = NULL;
    if (repr == REPR_MATRIZ) {
        l_tmp = lista_criar(n);
        MatrizAdj *mz = (MatrizAdj *)g.dados;
        for (int u = 0; u < n; u++)
            for (int v = 0; v < n; v++)
                if (matriz_tem_aresta(mz, u, v))
                    lista_inserir_ponderada(l_tmp, u, v, matriz_peso(mz, u, v));
        l = l_tmp;
    }

    /* Fase I: Tarjan (CFCs) e Armadilhas de Trânsito */
    cronometro_iniciar(&t_tarjan);
    SCC *s = scc_tarjan(l);
    if (!s) {
        fprintf(stderr, "erro no tarjan\n");
        if (l_tmp) lista_liberar(l_tmp);
        grafo_liberar(&g);
        free(U); free(V); free(W);
        return 1;
    }
    double ms_tarjan = cronometro_ms(&t_tarjan);

    cronometro_iniciar(&t_armadilha);
    AnaliseArmadilhas *a = armadilha_analisar(l, s);
    double ms_arm = cronometro_ms(&t_armadilha);

    printf("\n[Fase I] Tarjan: %.4f ms | CFCs: %d | Armadilhas terminais: %d (%.4f ms)\n",
           ms_tarjan, s->n_comp, a ? a->n_terminais : 0, ms_arm);

    if (a) {
        Resultado r1 = {
            .dataset = argv[1],
            .repr = (repr == REPR_LISTA) ? "lista" : "matriz",
            .n_vertices = n,
            .n_arestas = m,
            .n_cfc = s->n_comp,
            .n_armadilhas = a->n_terminais,
            .memoria_bytes = memoria_bytes,
            .ms_leitura = ms_leitura,
            .ms_tarjan = ms_tarjan,
            .ms_armadilha = ms_arm
        };
        resultado_registrar("resultados/resultados.csv", &r1);
    }

    /* Fase II: Caminhos Mínimos (Dijkstra / Bellman-Ford) e AGM (Kruskal / Prim) */
    if (fase2) {
        if (origem < 0 || origem >= n) origem = 0;
        if (destino < 0 || destino >= n) destino = (n > 1) ? n - 1 : 0;

        double *t_dj_heap = malloc((size_t)repeticoes * sizeof(double));
        double *t_dj_vet  = malloc((size_t)repeticoes * sizeof(double));
        double *t_bf      = malloc((size_t)repeticoes * sizeof(double));
        double *t_kruskal = malloc((size_t)repeticoes * sizeof(double));
        double *t_prim    = malloc((size_t)repeticoes * sizeof(double));

        ResultadoCaminho *rc_heap = NULL, *rc_vet = NULL, *rc_bf = NULL;
        ResultadoAGM *agm_k = NULL, *agm_p = NULL;
        Cronometro cr;

        for (int rep = 0; rep < repeticoes; rep++) {
            caminho_liberar(rc_heap);
            cronometro_iniciar(&cr);
            rc_heap = dijkstra_lista_heap(l, origem);
            t_dj_heap[rep] = cronometro_ms(&cr);

            caminho_liberar(rc_vet);
            cronometro_iniciar(&cr);
            rc_vet = (repr == REPR_MATRIZ)
                ? dijkstra_matriz((MatrizAdj *)g.dados, origem)
                : dijkstra_lista_vetor(l, origem);
            t_dj_vet[rep] = cronometro_ms(&cr);

            caminho_liberar(rc_bf);
            cronometro_iniciar(&cr);
            rc_bf = bellman_ford_lista(l, origem);
            t_bf[rep] = cronometro_ms(&cr);

            agm_liberar(agm_k);
            cronometro_iniciar(&cr);
            agm_k = kruskal_lista(l);
            t_kruskal[rep] = cronometro_ms(&cr);

            agm_liberar(agm_p);
            cronometro_iniciar(&cr);
            agm_p = (repr == REPR_MATRIZ)
                ? prim_matriz((MatrizAdj *)g.dados, origem)
                : prim_lista_heap(l, origem);
            t_prim[rep] = cronometro_ms(&cr);
        }

        double m_dj_h, dp_dj_h, m_dj_v, dp_dj_v, m_bf, dp_bf;
        double m_kr, dp_kr, m_pr, dp_pr;
        calcular_estatisticas(t_dj_heap, repeticoes, &m_dj_h, &dp_dj_h);
        calcular_estatisticas(t_dj_vet,  repeticoes, &m_dj_v, &dp_dj_v);
        calcular_estatisticas(t_bf,      repeticoes, &m_bf,   &dp_bf);
        calcular_estatisticas(t_kruskal, repeticoes, &m_kr,   &dp_kr);
        calcular_estatisticas(t_prim,    repeticoes, &m_pr,   &dp_pr);

        printf("\n=== [Fase II] Resultados Experimentais (%d repeticoes, origem=%d, destino=%d) ===\n",
               repeticoes, origem, destino);
        if (rc_heap) {
            printf("Vertices alcancaveis a partir de %d: %d de %d\n",
                   origem, rc_heap->alcancaveis, n);
            if (isfinite(rc_heap->dist[destino]))
                printf("Menor custo (%d -> %d): %.2f\n", origem, destino, rc_heap->dist[destino]);
            else
                printf("Destino %d inalcancavel a partir de %d\n", destino, origem);
        }
        printf("Dijkstra (Min-Heap) : %.4f +- %.4f ms | Mem. aux: %zu B\n",
               m_dj_h, dp_dj_h, dijkstra_heap_memoria(n));
        printf("Dijkstra (%s)   : %.4f +- %.4f ms | Mem. aux: %zu B\n",
               (repr == REPR_MATRIZ) ? "Matriz   " : "Vetor    ",
               m_dj_v, dp_dj_v, dijkstra_vetor_memoria(n));
        printf("Bellman-Ford        : %.4f +- %.4f ms | Mem. aux: %zu B | Ciclo neg.: %s\n",
               m_bf, dp_bf, bellman_ford_memoria(n),
               (rc_bf && rc_bf->ciclo_negativo) ? "SIM" : "NAO");

        if (agm_k && agm_p) {
            printf("Kruskal (Union-Find): %.4f +- %.4f ms | Mem. aux: %zu B | Custo AGM: %.2f (arestas=%d, comp=%d)\n",
                   m_kr, dp_kr, kruskal_memoria(n, m),
                   agm_k->custo_total, agm_k->arestas_agm, agm_k->componentes_conexas);
            printf("Prim (%s)     : %.4f +- %.4f ms | Mem. aux: %zu B | Custo AGM: %.2f\n",
                   (repr == REPR_MATRIZ) ? "Matriz   " : "Min-Heap ",
                   m_pr, dp_pr,
                   (repr == REPR_MATRIZ) ? prim_matriz_memoria(n) : prim_heap_memoria(n),
                   agm_p->custo_total);
        }

        ResultadoFase2 r2 = {
            .dataset = argv[1],
            .repr = (repr == REPR_LISTA) ? "lista" : "matriz",
            .n_vertices = n,
            .n_arestas = m,
            .repeticoes = repeticoes,
            .mem_estrutura_bytes = memoria_bytes,
            .mem_dijkstra_heap_bytes = dijkstra_heap_memoria(n),
            .mem_dijkstra_vetor_bytes = dijkstra_vetor_memoria(n),
            .mem_bellman_ford_bytes = bellman_ford_memoria(n),
            .mem_kruskal_bytes = kruskal_memoria(n, m),
            .mem_prim_heap_bytes = prim_heap_memoria(n),
            .ms_dijkstra_heap_media = m_dj_h,
            .ms_dijkstra_heap_dp = dp_dj_h,
            .ms_dijkstra_vetor_media = m_dj_v,
            .ms_dijkstra_vetor_dp = dp_dj_v,
            .ms_bellman_ford_media = m_bf,
            .ms_bellman_ford_dp = dp_bf,
            .ms_kruskal_media = m_kr,
            .ms_kruskal_dp = dp_kr,
            .ms_prim_heap_media = m_pr,
            .ms_prim_heap_dp = dp_pr,
            .custo_agm = agm_k ? agm_k->custo_total : 0.0
        };
        resultado_fase2_registrar("resultados/resultados_fase2.csv", &r2);

        caminho_liberar(rc_heap);
        caminho_liberar(rc_vet);
        caminho_liberar(rc_bf);
        agm_liberar(agm_k);
        agm_liberar(agm_p);
        free(t_dj_heap); free(t_dj_vet); free(t_bf);
        free(t_kruskal); free(t_prim);
    }

    armadilha_liberar(a);
    scc_liberar(s);
    if (l_tmp) lista_liberar(l_tmp);
    grafo_liberar(&g);
    free(U); free(V); free(W);
    return 0;
}

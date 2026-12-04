#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include "custos.h"
#include "graph.h"
#include "io.h"
#include "metricas.h"
#include "pontos.h"
#include "tsp.h"

static bool rota_valida(const MatrizCustos *mc, const TspResultado *r) {
    if (r->ordem[0] != 0) return false;
    bool vis[PONTOS_MAX] = {false};
    for (int i = 0; i < r->k; i++) {
        int p = r->ordem[i];
        if (p < 0 || p >= r->k || vis[p]) return false;
        vis[p] = true;
    }
    return custos_rota(mc, r->ordem, r->k) == r->custo;
}

static int carregar_matriz_real(const char *arq_grafo, const char *arq_pontos,
                                MatrizCustos *mc) {
    int n_v = 0, n_e = 0;
    int *U = NULL, *V = NULL, *P = NULL;
    if (io_ler_arestas_valoradas(arq_grafo, &n_v, &n_e, &U, &V, &P) != 0) {
        fprintf(stderr, "Erro ao ler grafo: %s\n", arq_grafo);
        return -1;
    }

    Grafo g;
    if (grafo_iniciar(&g, n_v, REPR_LISTA) != 0) {
        free(U); free(V); free(P);
        return -1;
    }
    for (int i = 0; i < n_e; i++) {
        grafo_adicionar_aresta_peso(&g, U[i], V[i], P[i]);
    }
    free(U); free(V); free(P);

    PontosInteresse pts;
    if (pontos_ler(arq_pontos, &pts) != 0 || pontos_validar(&pts, n_v) != 0) {
        fprintf(stderr, "Erro ao ler/validar pontos: %s\n", arq_pontos);
        grafo_liberar(&g);
        return -1;
    }

    int st = custos_calcular(&g, &pts, mc);
    grafo_liberar(&g);
    return (st < 0) ? -1 : 0;
}

static void gerar_matriz_sintetica(MatrizCustos *mc, int k_max) {
    mc->k = k_max;
    for (int i = 0; i < k_max; i++) {
        for (int j = 0; j < k_max; j++) {
            if (i == j) {
                mc->custo[i][j] = 0;
            } else {
                mc->custo[i][j] = (long long)((i * 53 + j * 29 + (i ^ j) * 7) % 500 + 50);
            }
        }
    }
}

int main(int argc, char **argv) {
    MatrizCustos mc;

    if (argc >= 3) {
        printf("Carregando grafo '%s' e pontos '%s'...\n", argv[1], argv[2]);
        if (carregar_matriz_real(argv[1], argv[2], &mc) != 0) return 1;
    } else {
        printf("Uso opcional: %s <grafo.txt> <pontos.txt>\n", argv[0]);
        printf("Executando com matriz sintetica assimetrica (k=11)...\n");
        gerar_matriz_sintetica(&mc, 11);
    }

    FILE *csv = fopen("resultados/comparacao_tsp.csv", "w");
    if (!csv) {
        perror("Erro ao criar resultados/comparacao_tsp.csv");
        return 1;
    }

    fprintf(csv, "k,custo_fb,tempo_fb_ms,aval_fb,custo_bt,tempo_bt_ms,aval_bt,"
                 "custo_guloso,tempo_guloso_ms,aval_guloso,gap_percent,memoria_bytes\n");

    printf("\n%-3s | %-10s %-10s | %-10s %-10s | %-10s %-10s | %-7s | %s\n",
           "k", "Custo FB", "Tempo FB", "Custo BT", "Tempo BT",
           "Custo Gul", "Tempo Gul", "Gap(%)", "Valida");
    printf("-------------------------------------------------------------------------------------------\n");

    for (int k = 2; k <= mc.k; k++) {
        Cronometro c;
        TspResultado r_fb = {0}, r_bt = {0}, r_gu = {0};
        double t_fb = -1.0, t_bt = 0.0, t_gu = 0.0;
        bool ok_fb = true;

        /* 1. Força Bruta (limitado a k <= 10 para não travar o terminal; ajuste se quiser até 12) */
        if (k <= 10 && k <= TSP_FORCA_BRUTA_MAX) {
            cronometro_iniciar(&c);
            int st = tsp_forca_bruta(&mc, k, &r_fb);
            t_fb = cronometro_ms(&c);
            ok_fb = (st == 0 && rota_valida(&mc, &r_fb));
        } else {
            r_fb.custo = -1;
            r_fb.avaliados = 0;
        }

        /* 2. Backtracking */
        cronometro_iniciar(&c);
        int st_bt = tsp_backtracking(&mc, k, &r_bt);
        t_bt = cronometro_ms(&c);
        bool ok_bt = (st_bt == 0 && rota_valida(&mc, &r_bt));

        /* 3. Heurística Gulosa */
        cronometro_iniciar(&c);
        int st_gu = tsp_guloso(&mc, k, &r_gu);
        t_gu = cronometro_ms(&c);
        bool ok_gu = (st_gu == 0 && rota_valida(&mc, &r_gu));

        double gap = 0.0;
        if (ok_bt && ok_gu && r_bt.custo > 0) {
            gap = ((double)(r_gu.custo - r_bt.custo) / (double)r_bt.custo) * 100.0;
        }

        size_t mem = tsp_memoria(k);

        printf("%-3d | %-10lld %-10.3f | %-10lld %-10.3f | %-10lld %-10.3f | %+6.2f%% | %s\n",
               k, r_fb.custo, t_fb, r_bt.custo, t_bt, r_gu.custo, t_gu,
               gap, (ok_fb && ok_bt && ok_gu) ? "SIM" : "NAO");

        fprintf(csv, "%d,%lld,%.4f,%llu,%lld,%.4f,%llu,%lld,%.4f,%llu,%.2f,%zu\n",
                k, r_fb.custo, t_fb, r_fb.avaliados,
                r_bt.custo, t_bt, r_bt.avaliados,
                r_gu.custo, t_gu, r_gu.avaliados,
                gap, mem);
    }

    fclose(csv);
    printf("\nCSV salvo em resultados/comparacao_tsp.csv\n");
    return 0;
}
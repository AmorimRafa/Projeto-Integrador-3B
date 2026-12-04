#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include "custos.h"
#include "pontos.h"
#include "tsp.h"

/* Valida uma solução do TSP contra a matriz de custos */
static bool validar_solucao_tsp(const MatrizCustos *mc, const TspResultado *r,
                                const char *nome_alg) {
    if (!mc || !r || r->k < 2 || r->k > mc->k) {
        printf("[FALHA] %s: parametros invalidos (k=%d).\n", nome_alg, r ? r->k : -1);
        return false;
    }

    /* 1. Deve começar no depósito (ponto 0) */
    if (r->ordem[0] != 0) {
        printf("[FALHA] %s: rota nao comeca no deposito (ordem[0]=%d).\n",
               nome_alg, r->ordem[0]);
        return false;
    }

    /* 2. Todos os pontos 0 .. k-1 devem ser visitados exatamente uma vez */
    bool visitado[PONTOS_MAX] = {false};
    for (int i = 0; i < r->k; i++) {
        int p = r->ordem[i];
        if (p < 0 || p >= r->k) {
            printf("[FALHA] %s: ponto fora do intervalo: %d.\n", nome_alg, p);
            return false;
        }
        if (visitado[p]) {
            printf("[FALHA] %s: ponto %d visitado mais de uma vez.\n", nome_alg, p);
            return false;
        }
        visitado[p] = true;
    }

    for (int i = 0; i < r->k; i++) {
        if (!visitado[i]) {
            printf("[FALHA] %s: ponto %d nao foi visitado.\n", nome_alg, i);
            return false;
        }
    }

    /* 3. Recalcula o custo real usando custos_rota() e compara */
    long long custo_real = custos_rota(mc, r->ordem, r->k);
    if (custo_real != r->custo) {
        printf("[FALHA] %s: custo divergente! Informado=%lld | Real=%lld\n",
               nome_alg, r->custo, custo_real);
        return false;
    }

    return true;
}

/* Cria uma matriz assimétrica determinística para testes unitários */
static void preencher_matriz_teste(MatrizCustos *mc, int k) {
    mc->k = k;
    for (int i = 0; i < k; i++) {
        for (int j = 0; j < k; j++) {
            if (i == j) {
                mc->custo[i][j] = 0;
            } else {
                /* Assimétrico: c[i][j] != c[j][i] */
                mc->custo[i][j] = (long long)((i * 37 + j * 17) % 90 + 10);
            }
        }
    }
}

int main(void) {
    MatrizCustos mc;
    preencher_matriz_teste(&mc, 9);

    int falhas = 0;
    printf("=== Teste de Validacao de Roteirizacao (Issue #62) ===\n");

    for (int k = 2; k <= 9; k++) {
        TspResultado r_fb, r_bt, r_gu;

        int st_fb = tsp_forca_bruta(&mc, k, &r_fb);
        int st_bt = tsp_backtracking(&mc, k, &r_bt);
        int st_gu = tsp_guloso(&mc, k, &r_gu);

        if (st_fb != 0 || !validar_solucao_tsp(&mc, &r_fb, "Forca Bruta")) falhas++;
        if (st_bt != 0 || !validar_solucao_tsp(&mc, &r_bt, "Backtracking")) falhas++;
        if (st_gu != 0 || !validar_solucao_tsp(&mc, &r_gu, "Guloso")) falhas++;

        /* Exatas devem empatar no custo ótimo */
        if (r_fb.custo != r_bt.custo) {
            printf("[FALHA] k=%d: Forca Bruta (%lld) != Backtracking (%lld)\n",
                   k, r_fb.custo, r_bt.custo);
            falhas++;
        }

        /* Guloso nunca pode ser melhor que a solução ótima */
        if (r_gu.custo < r_bt.custo) {
            printf("[FALHA] k=%d: Guloso (%lld) < Otimo (%lld)\n",
                   k, r_gu.custo, r_bt.custo);
            falhas++;
        }
    }

    if (falhas == 0) {
        printf("[OK] Todas as rotas, visitas e custos foram validados com sucesso!\n");
        return 0;
    }

    printf("[ERRO] Total de falhas encontradas: %d\n", falhas);
    return 1;
}
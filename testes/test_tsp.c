/*
 * test_tsp.c — Testa o Caixeiro Viajante assimétrico (exatos e guloso):
 * ótimo conhecido, força bruta x backtracking em matrizes aleatórias,
 * validade da rota, inexistência de rota e parâmetros inválidos.
 * Uso: test_tsp
 */
#include <stdio.h>
#include <string.h>

#include "custos.h"
#include "tsp.h"

static int erros = 0;

#define VERIFICAR(condicao, mensagem)                    \
    do {                                                 \
        if (!(condicao)) {                               \
            fprintf(stderr, "FAIL: %s\n", mensagem);     \
            erros++;                                     \
        }                                                \
    } while (0)

/* A rota começa no depósito, é uma permutação de 0..k-1 e o custo informado
 * é o custo real do circuito. */
static int rota_valida(const MatrizCustos *mc, const TspResultado *r) {
    if (r->k < 2 || r->ordem[0] != 0) return 0;
    char visto[PONTOS_MAX] = {0};
    for (int i = 0; i < r->k; i++) {
        int v = r->ordem[i];
        if (v < 0 || v >= r->k || visto[v]) return 0;
        visto[v] = 1;
    }
    return custos_rota(mc, r->ordem, r->k) == r->custo;
}

static void testar_conhecido(void) {
    /* Rota ótima 0 -> 1 -> 2 -> 3 -> 0 com custo 4; o sentido inverso
     * custa 40 (assimetria). */
    MatrizCustos mc;
    memset(&mc, 0, sizeof(mc));
    mc.k = 4;
    const long long c[4][4] = {
        {0, 1, 9, 10},
        {10, 0, 1, 9},
        {9, 10, 0, 1},
        {1, 9, 10, 0},
    };
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++) mc.custo[i][j] = c[i][j];

    TspResultado fb, bt;
    VERIFICAR(tsp_forca_bruta(&mc, 4, &fb) == 0, "forca bruta encontra rota");
    VERIFICAR(tsp_backtracking(&mc, 4, &bt) == 0, "backtracking encontra rota");
    VERIFICAR(fb.custo == 4 && bt.custo == 4, "custo otimo conhecido");
    const int esperado[] = {0, 1, 2, 3};
    VERIFICAR(memcmp(fb.ordem, esperado, sizeof(esperado)) == 0,
              "ordem otima da forca bruta");
    VERIFICAR(memcmp(bt.ordem, esperado, sizeof(esperado)) == 0,
              "ordem otima do backtracking");
    VERIFICAR(fb.avaliados == 6, "forca bruta avalia (k-1)! = 6 rotas");
    VERIFICAR(bt.avaliados > 0, "backtracking conta nos");

    /* Só os 3 primeiros pontos: 0-1-2-0 = 1+1+9 = 11; 0-2-1-0 = 29. */
    VERIFICAR(tsp_forca_bruta(&mc, 3, &fb) == 0 && fb.custo == 11,
              "subconjunto k=3 na forca bruta");
    VERIFICAR(tsp_backtracking(&mc, 3, &bt) == 0 && bt.custo == 11,
              "subconjunto k=3 no backtracking");

    /* k = 2: a única rota é ida e volta. */
    VERIFICAR(tsp_forca_bruta(&mc, 2, &fb) == 0 && fb.custo == 11,
              "k=2 na forca bruta");
    VERIFICAR(tsp_backtracking(&mc, 2, &bt) == 0 && bt.custo == 11,
              "k=2 no backtracking");
}

static unsigned int semente = 777u;

static int aleatorio(void) {
    semente = semente * 1103515245u + 12345u;
    return (int)((semente >> 16) & 0x7fffu);
}

static void testar_aleatorios(void) {
    for (int t = 0; t < 40; t++) {
        int k = 2 + t % 8; /* 2 .. 9 */
        MatrizCustos mc;
        memset(&mc, 0, sizeof(mc));
        mc.k = k;
        for (int i = 0; i < k; i++)
            for (int j = 0; j < k; j++) {
                if (i == j)
                    mc.custo[i][j] = 0;
                else if (t % 5 == 4 && aleatorio() % 100 < 30)
                    mc.custo[i][j] = CUSTO_INFINITO; /* trechos ausentes */
                else
                    mc.custo[i][j] = 1 + aleatorio() % 400000;
            }

        TspResultado fb, bt;
        int rc_fb = tsp_forca_bruta(&mc, k, &fb);
        int rc_bt = tsp_backtracking(&mc, k, &bt);
        VERIFICAR(rc_fb == rc_bt, "metodos concordam sobre existir rota");
        VERIFICAR(fb.custo == bt.custo,
                  "backtracking deve achar o mesmo otimo da forca bruta");
        if (rc_fb == 0) {
            VERIFICAR(rota_valida(&mc, &fb), "rota da forca bruta valida");
            VERIFICAR(rota_valida(&mc, &bt), "rota do backtracking valida");
        }

        unsigned long long fatorial = 1;
        for (int i = 2; i < k; i++) fatorial *= (unsigned long long)i;
        VERIFICAR(fb.avaliados == fatorial,
                  "forca bruta avalia exatamente (k-1)! rotas");
    }
}

static void testar_sem_rota(void) {
    /* O ponto 2 não tem saída: nenhuma rota fechada existe. */
    MatrizCustos mc;
    memset(&mc, 0, sizeof(mc));
    mc.k = 3;
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++)
            mc.custo[i][j] = (i == j) ? 0 : (i == 2 ? CUSTO_INFINITO : 5);

    TspResultado fb, bt;
    VERIFICAR(tsp_forca_bruta(&mc, 3, &fb) == 1, "forca bruta sem rota");
    VERIFICAR(tsp_backtracking(&mc, 3, &bt) == 1, "backtracking sem rota");
    VERIFICAR(fb.custo == CUSTO_INFINITO && bt.custo == CUSTO_INFINITO,
              "custo infinito quando nao ha rota");
}

static void testar_custos_altos(void) {
    /* Custos perto do limite não podem estourar a soma da poda. */
    MatrizCustos mc;
    memset(&mc, 0, sizeof(mc));
    mc.k = 3;
    const long long grande = CUSTO_INFINITO / 2;
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++) mc.custo[i][j] = (i == j) ? 0 : grande;
    mc.custo[0][1] = 1;
    mc.custo[1][2] = 1;
    mc.custo[2][0] = 1;

    TspResultado fb, bt;
    VERIFICAR(tsp_forca_bruta(&mc, 3, &fb) == 0 && fb.custo == 3,
              "forca bruta com custos altos");
    VERIFICAR(tsp_backtracking(&mc, 3, &bt) == 0 && bt.custo == 3,
              "backtracking com custos altos");
}

static void testar_parametros(void) {
    MatrizCustos mc;
    memset(&mc, 0, sizeof(mc));
    mc.k = 4;
    TspResultado r;

    VERIFICAR(tsp_forca_bruta(NULL, 4, &r) == -1, "matriz NULL (FB)");
    VERIFICAR(tsp_backtracking(NULL, 4, &r) == -1, "matriz NULL (BT)");
    VERIFICAR(tsp_forca_bruta(&mc, 4, NULL) == -1, "resultado NULL (FB)");
    VERIFICAR(tsp_backtracking(&mc, 4, NULL) == -1, "resultado NULL (BT)");
    VERIFICAR(tsp_forca_bruta(&mc, 1, &r) == -1, "k < 2 (FB)");
    VERIFICAR(tsp_backtracking(&mc, 1, &r) == -1, "k < 2 (BT)");
    VERIFICAR(tsp_forca_bruta(&mc, 5, &r) == -1, "k > mc->k (FB)");
    VERIFICAR(tsp_backtracking(&mc, 5, &r) == -1, "k > mc->k (BT)");

    mc.k = PONTOS_MAX;
    VERIFICAR(tsp_forca_bruta(&mc, TSP_FORCA_BRUTA_MAX + 1, &r) == -1,
              "forca bruta recusa k acima do limite");

    VERIFICAR(tsp_memoria(12) > sizeof(TspResultado),
              "memoria inclui as estruturas auxiliares");
}

static void testar_guloso(void) {
    /* O vizinho mais próximo vai 0 -> 1 -> 2 -> 0 (1 + 1 + 100 = 102), mas o
     * ótimo é 0 -> 2 -> 1 -> 0 (2 + 2 + 2 = 6). */
    MatrizCustos mc;
    memset(&mc, 0, sizeof(mc));
    mc.k = 3;
    mc.custo[0][1] = 1;
    mc.custo[0][2] = 2;
    mc.custo[1][0] = 2;
    mc.custo[1][2] = 1;
    mc.custo[2][0] = 100;
    mc.custo[2][1] = 2;

    TspResultado g, bt;
    VERIFICAR(tsp_guloso(&mc, 3, &g) == 0 && g.custo == 102,
              "guloso segue o vizinho mais proximo");
    VERIFICAR(rota_valida(&mc, &g), "rota gulosa valida");
    VERIFICAR(g.avaliados == 3, "guloso examina k(k-1)/2 candidatos");
    VERIFICAR(tsp_backtracking(&mc, 3, &bt) == 0 && bt.custo == 6,
              "otimo menor que o guloso");

    /* Sem trecho de volta ao depósito: beco sem saída. */
    mc.custo[2][0] = CUSTO_INFINITO;
    VERIFICAR(tsp_guloso(&mc, 3, &g) == 1 && g.custo == CUSTO_INFINITO,
              "guloso sem retorno ao deposito");
    mc.custo[0][1] = mc.custo[0][2] = CUSTO_INFINITO;
    VERIFICAR(tsp_guloso(&mc, 3, &g) == 1, "guloso sem saida do deposito");

    /* O guloso nunca é melhor que o ótimo. */
    for (int t = 0; t < 40; t++) {
        int k = 2 + t % 8;
        memset(&mc, 0, sizeof(mc));
        mc.k = k;
        for (int i = 0; i < k; i++)
            for (int j = 0; j < k; j++)
                mc.custo[i][j] = (i == j) ? 0 : 1 + aleatorio() % 400000;
        VERIFICAR(tsp_guloso(&mc, k, &g) == 0 && rota_valida(&mc, &g),
                  "guloso em matriz completa gera rota valida");
        VERIFICAR(tsp_backtracking(&mc, k, &bt) == 0 && g.custo >= bt.custo,
                  "guloso nunca supera o otimo");
    }

    VERIFICAR(tsp_guloso(NULL, 3, &g) == -1, "matriz NULL (guloso)");
    VERIFICAR(tsp_guloso(&mc, 3, NULL) == -1, "resultado NULL (guloso)");
    VERIFICAR(tsp_guloso(&mc, 1, &g) == -1, "k < 2 (guloso)");
    VERIFICAR(tsp_guloso(&mc, mc.k + 1, &g) == -1, "k > mc->k (guloso)");
}

int main(void) {
    testar_conhecido();
    testar_aleatorios();
    testar_sem_rota();
    testar_custos_altos();
    testar_parametros();
    testar_guloso();

    if (erros != 0) {
        printf("FAIL: %d verificacao(oes) falharam\n", erros);
        return 1;
    }
    printf("PASS: caixeiro viajante (forca bruta, backtracking e guloso)\n");
    return 0;
}

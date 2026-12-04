/*
 * tsp.c — Caixeiro Viajante assimétrico: força bruta, backtracking e heurística gulosa.
 */
#include "tsp.h"

#include <string.h>

static int parametros_validos(const MatrizCustos *mc, int k, int limite,
                              const TspResultado *r) {
    return mc && r && mc->k >= 2 && mc->k <= PONTOS_MAX && k >= 2 &&
           k <= mc->k && k <= limite;
}

static void iniciar_resultado(TspResultado *r, int k) {
    memset(r, 0, sizeof(*r));
    r->k = k;
    r->custo = CUSTO_INFINITO;
}

/* Próxima permutação em ordem lexicográfica de v[ini .. fim-1].
 * Retorna 0 quando a sequência já era a última. */
static int proxima_permutacao(int *v, int ini, int fim) {
    int i = fim - 2;
    while (i >= ini && v[i] >= v[i + 1]) i--;
    if (i < ini) return 0;
    int j = fim - 1;
    while (v[j] <= v[i]) j--;
    int t = v[i];
    v[i] = v[j];
    v[j] = t;
    for (int a = i + 1, b = fim - 1; a < b; a++, b--) {
        t = v[a];
        v[a] = v[b];
        v[b] = t;
    }
    return 1;
}

int tsp_forca_bruta(const MatrizCustos *mc, int k, TspResultado *r) {
    if (!parametros_validos(mc, k, TSP_FORCA_BRUTA_MAX, r)) return -1;
    iniciar_resultado(r, k);

    /* O depósito fica fixo em ordem[0]; permutam-se as paradas 1..k-1,
     * começando da ordem crescente (primeira em ordem lexicográfica). */
    int ordem[PONTOS_MAX];
    for (int i = 0; i < k; i++) ordem[i] = i;

    do {
        r->avaliados++;
        long long custo = custos_rota(mc, ordem, k);
        if (custo < r->custo) {
            r->custo = custo;
            memcpy(r->ordem, ordem, (size_t)k * sizeof(int));
        }
    } while (proxima_permutacao(ordem, 1, k));

    return r->custo == CUSTO_INFINITO ? 1 : 0;
}

typedef struct {
    const MatrizCustos *mc;
    int k;
    int parcial[PONTOS_MAX];
    char visitado[PONTOS_MAX];
    TspResultado *r;
} EstadoBacktracking;

/* Estende a rota parcial parcial[0..prof-1], de custo acumulado custo. */
static void backtracking(EstadoBacktracking *e, int prof, long long custo) {
    TspResultado *r = e->r;
    r->avaliados++;
    int atual = e->parcial[prof - 1];

    if (prof == e->k) {
        long long volta = e->mc->custo[atual][0];
        /* volta < r->custo - custo equivale a custo + volta < r->custo,
         * sem risco de estouro (custo < r->custo sempre vale aqui). */
        if (volta == CUSTO_INFINITO || volta >= r->custo - custo) return;
        {
            r->custo = custo + volta;
            memcpy(r->ordem, e->parcial, (size_t)e->k * sizeof(int));
        }
        return;
    }

    for (int prox = 1; prox < e->k; prox++) {
        if (e->visitado[prox]) continue;
        long long trecho = e->mc->custo[atual][prox];
        if (trecho == CUSTO_INFINITO) continue;
        /* Poda: os custos são não negativos, então um prefixo que já custa
         * tanto quanto a melhor rota não pode levar a uma rota melhor. */
        if (trecho >= r->custo - custo) continue;

        e->visitado[prox] = 1;
        e->parcial[prof] = prox;
        backtracking(e, prof + 1, custo + trecho);
        e->visitado[prox] = 0;
    }
}

int tsp_backtracking(const MatrizCustos *mc, int k, TspResultado *r) {
    if (!parametros_validos(mc, k, PONTOS_MAX, r)) return -1;
    iniciar_resultado(r, k);

    EstadoBacktracking e;
    memset(&e, 0, sizeof(e));
    e.mc = mc;
    e.k = k;
    e.r = r;
    e.parcial[0] = 0;
    e.visitado[0] = 1;
    backtracking(&e, 1, 0);

    return r->custo == CUSTO_INFINITO ? 1 : 0;
}

int tsp_guloso(const MatrizCustos *mc, int k, TspResultado *r) {
    if (!parametros_validos(mc, k, PONTOS_MAX, r)) return -1;
    iniciar_resultado(r, k);

    int ordem[PONTOS_MAX] = {0}; /* ordem[0] = depósito */
    char visitado[PONTOS_MAX] = {0};
    visitado[0] = 1;

    for (int prof = 1; prof < k; prof++) {
        int atual = ordem[prof - 1];
        int escolhido = -1;
        long long menor = CUSTO_INFINITO;
        for (int prox = 1; prox < k; prox++) {
            if (visitado[prox]) continue;
            r->avaliados++;
            if (mc->custo[atual][prox] < menor) {
                menor = mc->custo[atual][prox];
                escolhido = prox;
            }
        }
        if (escolhido < 0) return 1; /* nenhuma parada alcançável */
        visitado[escolhido] = 1;
        ordem[prof] = escolhido;
    }

    /* custos_rota soma todos os trechos, inclusive o retorno ao depósito */
    long long custo = custos_rota(mc, ordem, k);
    if (custo == CUSTO_INFINITO) return 1;
    r->custo = custo;
    memcpy(r->ordem, ordem, (size_t)k * sizeof(int));
    return 0;
}

size_t tsp_memoria(int k) {
    size_t n = k > 0 ? (size_t)k : 0;
    return sizeof(TspResultado) + sizeof(EstadoBacktracking) +
           n * (sizeof(int) + sizeof(long long)); /* pilha da recursão */
}

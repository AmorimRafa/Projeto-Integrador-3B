/*
 * custos.c — Matriz de custos entre os pontos de interesse via Dijkstra.
 */
#include "custos.h"

#include "dijkstra.h"

int custos_calcular(const Grafo *g, const PontosInteresse *p, MatrizCustos *mc) {
    if (!g || !g->dados || !p || !mc) return -1;
    if (g->repr != REPR_LISTA && g->repr != REPR_MATRIZ) return -1;
    if (pontos_validar(p, g->n_vertices) != 0) return -1;

    mc->k = p->qtd;
    int inalcancavel = 0;

    for (int i = 0; i < p->qtd; i++) {
        /* Um Dijkstra a partir do ponto i fornece a linha i inteira. */
        Dijkstra *d = dijkstra_iniciar(g->n_vertices, p->vertices[i]);
        if (!d) return -1;
        if (dijkstra_executar(d, g) != 0) {
            dijkstra_liberar(d);
            return -1;
        }
        for (int j = 0; j < p->qtd; j++) {
            long long dist = d->dist[p->vertices[j]];
            mc->custo[i][j] = (dist == LLONG_MAX) ? CUSTO_INFINITO : dist;
            if (mc->custo[i][j] == CUSTO_INFINITO) inalcancavel = 1;
        }
        dijkstra_liberar(d);
    }
    return inalcancavel;
}

long long custos_rota_acumulado(const MatrizCustos *mc, const int *ordem,
                                int q, long long *acumulado) {
    if (!mc || !ordem || q < 1 || mc->k < 1 || mc->k > PONTOS_MAX) return -1;
    for (int i = 0; i < q; i++)
        if (ordem[i] < 0 || ordem[i] >= mc->k) return -1;

    long long total = 0;
    for (int i = 0; i < q; i++) {
        int de = ordem[i];
        int para = ordem[(i + 1) % q];
        long long trecho = mc->custo[de][para];
        /* Uma vez infinito, o acumulado permanece infinito. */
        if (total == CUSTO_INFINITO || trecho == CUSTO_INFINITO ||
            total > CUSTO_INFINITO - trecho)
            total = CUSTO_INFINITO;
        else
            total += trecho;
        if (acumulado) acumulado[i] = total;
    }
    return total;
}

long long custos_rota(const MatrizCustos *mc, const int *ordem, int q) {
    return custos_rota_acumulado(mc, ordem, q, NULL);
}

int custos_pares_assimetricos(const MatrizCustos *mc,
                              long long *maior_diferenca) {
    if (!mc || mc->k < 1 || mc->k > PONTOS_MAX) return -1;
    int pares = 0;
    long long maior = 0;
    for (int i = 0; i < mc->k; i++) {
        for (int j = i + 1; j < mc->k; j++) {
            long long ida = mc->custo[i][j];
            long long volta = mc->custo[j][i];
            if (ida == volta) continue;
            pares++;
            if (ida != CUSTO_INFINITO && volta != CUSTO_INFINITO) {
                long long dif = ida > volta ? ida - volta : volta - ida;
                if (dif > maior) maior = dif;
            }
        }
    }
    if (maior_diferenca) *maior_diferenca = maior;
    return pares;
}

size_t custos_memoria(int n_vertices) {
    size_t n = n_vertices > 0 ? (size_t)n_vertices : 0;
    return sizeof(MatrizCustos) + sizeof(Dijkstra) +
           n * (sizeof(long long) + sizeof(int) + sizeof(char));
}

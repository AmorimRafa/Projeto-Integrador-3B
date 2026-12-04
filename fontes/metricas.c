/* fontes/metricas.c */
#include "metricas.h"

void cronometro_iniciar(Cronometro *c) {
    if (!c) return;
#if defined(CLOCK_MONOTONIC)
    if (clock_gettime(CLOCK_MONOTONIC, &c->ts_inicio) == 0) {
        c->usando_monotonic = 1;
        return;
    }
#endif
    c->usando_monotonic = 0;
    c->clk_inicio = clock();
}

double cronometro_ms(const Cronometro *c) {
    if (!c) return 0.0;
#if defined(CLOCK_MONOTONIC)
    if (c->usando_monotonic) {
        struct timespec agora;
        clock_gettime(CLOCK_MONOTONIC, &agora);
        double seg = (double)(agora.tv_sec - c->ts_inicio.tv_sec);
        double nseg = (double)(agora.tv_nsec - c->ts_inicio.tv_nsec);
        return seg * 1000.0 + nseg / 1.0e6;
    }
#endif
    return ((double)(clock() - c->clk_inicio)) * 1000.0 / CLOCKS_PER_SEC;
}

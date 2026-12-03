/* cabecalhos/metricas.h */
#ifndef METRICAS_H
#define METRICAS_H

#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 199309L
#endif
#include <time.h>

typedef struct {
    struct timespec ts_inicio;
    clock_t clk_inicio;
    int usando_monotonic;
} Cronometro;

void cronometro_iniciar(Cronometro *c);
double cronometro_ms(const Cronometro *c);

#endif /* METRICAS_H */

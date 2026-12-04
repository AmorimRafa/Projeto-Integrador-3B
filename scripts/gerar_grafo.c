/*
 * gerar_grafo.c — Gera grafos direcionados aleatórios para testes de
 * escalabilidade (Fases I e II).
 * Uso: gerar_grafo <V> <E> <semente> [ponderado: 0|1]
 */
#include <stdio.h>
#include <stdlib.h>

static double peso_aleatorio(void) {
    return 10.0 + ((double)(rand() % 4901)) / 10.0; /* [10.0, 500.0] */
}

int main(int argc, char **argv) {
    if (argc < 4 || argc > 5) {
        fprintf(stderr, "uso: %s <V> <E> <semente> [ponderado]\n", argv[0]);
        return 2;
    }
    int V = atoi(argv[1]);
    int E = atoi(argv[2]);
    unsigned semente = (unsigned)atol(argv[3]);
    int ponderado = (argc == 5) ? atoi(argv[4]) : 0;
    if (V <= 1 || E <= 0) return 2;

    srand(semente);
    printf("%d %d\n", V, E);

    int em_ciclos = (int)(E * 0.8);
    int u = 0;
    for (int i = 0; i < em_ciclos; i++) {
        int v = (u + 1) % V;
        if (ponderado) printf("%d %d %.1f\n", u, v, peso_aleatorio());
        else           printf("%d %d\n", u, v);
        u = v;
        if (rand() % 25 == 0)
            u = rand() % V;
    }

    for (int i = em_ciclos; i < E; i++) {
        int a = rand() % V;
        int b = rand() % V;
        if (ponderado) printf("%d %d %.1f\n", a, b, peso_aleatorio());
        else           printf("%d %d\n", a, b);
    }

    return 0;
}

#ifndef CUSTOS_H
#define CUSTOS_H

#include <limits.h>
#include <stddef.h>

#include "graph.h"
#include "pontos.h"

/*
 * custos.h — Modelo de custos entre os pontos de parada (Fase II).
 *
 * O Caixeiro Viajante da frota é resolvido sobre o grafo completo dirigido
 * H = (P, P x P) dos pontos de interesse. O custo c[i][j] é o menor tempo de
 * viagem (ms) do ponto i ao ponto j na malha viária, obtido pelo Dijkstra.
 * Como a malha tem vias de mão única, em geral c[i][j] != c[j][i]
 * (TSP assimétrico). Ver documentacao/modelo_custos.md.
 */

/* Custo de um par sem caminho na malha. */
#define CUSTO_INFINITO LLONG_MAX

typedef struct {
    int k;                                   /* quantidade de pontos */
    long long custo[PONTOS_MAX][PONTOS_MAX]; /* custo[i][j] em ms */
} MatrizCustos;

/* Calcula a matriz de custos executando um Dijkstra a partir de cada ponto
 * (K execuções, não K²). custo[i][i] = 0; pares sem caminho recebem
 * CUSTO_INFINITO. Funciona com lista ou matriz de adjacência.
 * Retorna 0 se todos os pares têm caminho; 1 se algum par é inalcançável
 * (a matriz fica preenchida mesmo assim); -1 em caso de parâmetros
 * inválidos ou falha de alocação. */
int custos_calcular(const Grafo *g, const PontosInteresse *p, MatrizCustos *mc);

/* Custo da rota fechada que visita os pontos na ordem dada e volta ao
 * primeiro: c[o0][o1] + c[o1][o2] + ... + c[o(q-1)][o0].
 * ordem contém índices de pontos em [0, mc->k). É a função objetivo do
 * Caixeiro Viajante. Retorna CUSTO_INFINITO se algum trecho não tem caminho;
 * -1 se os parâmetros forem inválidos (q < 1 ou índice fora do intervalo). */
long long custos_rota(const MatrizCustos *mc, const int *ordem, int q);

/* Mesmo circuito de custos_rota, registrando o custo acumulado do percurso:
 * acumulado[t] é o tempo gasto desde o primeiro ponto até o fim do trecho t,
 * para t = 0 .. q-1. O último trecho é o retorno à origem, logo
 * acumulado[q-1] é o custo total. A partir de um trecho sem caminho, as
 * posições recebem CUSTO_INFINITO. acumulado pode ser NULL; se não for,
 * precisa ter q posições. Mesmos retornos de custos_rota; com parâmetros
 * inválidos, acumulado não é alterado. */
long long custos_rota_acumulado(const MatrizCustos *mc, const int *ordem,
                                int q, long long *acumulado);

/* Conta os pares i < j com c[i][j] != c[j][i] e devolve em *maior_diferenca
 * a maior diferença |c[i][j] - c[j][i]| entre pares alcançáveis.
 * Retorna -1 se os parâmetros forem inválidos. */
int custos_pares_assimetricos(const MatrizCustos *mc,
                              long long *maior_diferenca);

/* Pico de memória do cálculo: a matriz de custos mais as estruturas
 * auxiliares de um Dijkstra sobre n_vertices vértices (dist, pred,
 * visitado). Só um Dijkstra fica alocado por vez. */
size_t custos_memoria(int n_vertices);

#endif /* CUSTOS_H */

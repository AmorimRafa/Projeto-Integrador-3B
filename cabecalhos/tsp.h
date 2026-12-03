#ifndef TSP_H
#define TSP_H

#include <stddef.h>

#include "custos.h"

/*
 * tsp.h — Solução exata do Caixeiro Viajante assimétrico da frota (Fase II).
 *
 * Entrada: a matriz de custos entre os pontos de interesse (custos.h).
 * A rota começa e termina no depósito (ponto 0) e visita cada um dos
 * pontos 1 .. k-1 exatamente uma vez. São usados os k primeiros pontos da
 * matriz, o que permite medir o crescimento do tempo com k.
 *
 * Duas soluções exatas:
 *   - força bruta: avalia todas as (k-1)! permutações das paradas;
 *   - backtracking: constrói a rota parada a parada e abandona um ramo
 *     quando o custo parcial já não é menor que a melhor rota encontrada.
 * Ver documentacao/tsp.md.
 */

/* Acima disso a força bruta ((k-1)! rotas) fica impraticável:
 * 11! ≈ 4·10⁷ rotas; 13! ≈ 6·10⁹. */
#define TSP_FORCA_BRUTA_MAX 12

typedef struct {
    int k;                        /* pontos considerados (0 = depósito) */
    long long custo;              /* custo da melhor rota (ms) */
    int ordem[PONTOS_MAX];        /* ordem[0] = 0, depois as paradas */
    unsigned long long avaliados; /* força bruta: rotas completas avaliadas;
                                     backtracking: nós (rotas parciais)
                                     expandidos */
} TspResultado;

/* Força bruta sobre os k primeiros pontos de mc.
 * Retorna 0 se encontrou rota; 1 se nenhuma rota fechada existe
 * (custo = CUSTO_INFINITO); -1 para parâmetros inválidos
 * (k < 2, k > mc->k ou k > TSP_FORCA_BRUTA_MAX). */
int tsp_forca_bruta(const MatrizCustos *mc, int k, TspResultado *r);

/* Backtracking com poda (branch and bound) sobre os k primeiros pontos.
 * Mesmos retornos de tsp_forca_bruta; aceita k até PONTOS_MAX. */
int tsp_backtracking(const MatrizCustos *mc, int k, TspResultado *r);

/* Memória auxiliar de uma execução: resultado, rota parcial e vetor de
 * visitados (a recursão do backtracking tem profundidade k). */
size_t tsp_memoria(int k);

#endif /* TSP_H */

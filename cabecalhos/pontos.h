#ifndef PONTOS_H
#define PONTOS_H

#include "graph.h"

/*
 * pontos.h — Pontos de interesse da roteirização (Fase II).
 *
 * Os pontos de interesse são os vértices que a frota precisa visitar.
 * O ponto de índice 0 é o depósito (garagem): início e fim da rota do
 * Caixeiro Viajante. Os demais são as paradas.
 *
 * Formato do arquivo (ver documentacao/pontos_interesse.md):
 *   # comentários e linhas em branco são ignorados
 *   K                  quantidade de pontos
 *   vertice nome       K linhas; o nome é o restante da linha
 */

/* Limite de pontos: a solução exata do Caixeiro Viajante testa (K-1)!
 * permutações, o que fica inviável muito acima disso. */
#define PONTOS_MAX 16
#define PONTOS_MIN 2
#define PONTOS_NOME_MAX 64

typedef struct {
    int qtd;                                  /* quantidade de pontos K */
    int vertices[PONTOS_MAX];                 /* vértice do grafo de cada ponto */
    char nomes[PONTOS_MAX][PONTOS_NOME_MAX];  /* nome legível de cada ponto */
} PontosInteresse;

/* Lê os pontos de interesse do arquivo. Verifica apenas o formato
 * (quantidade, linhas, nomes). Retorna 0 em sucesso, != 0 em erro. */
int pontos_ler(const char *caminho, PontosInteresse *p);

/* Valida os pontos contra um grafo de n_vertices vértices:
 * quantidade em [PONTOS_MIN, PONTOS_MAX], vértices em [0, n_vertices) e
 * nenhum vértice repetido. Retorna 0 se ok, != 0 se inválido. */
int pontos_validar(const PontosInteresse *p, int n_vertices);

/* Verifica se todos os pontos estão na mesma Componente Fortemente Conexa
 * (Tarjan), ou seja, se cada ponto alcança e é alcançado por todos os outros.
 * É a condição para existir uma rota fechada que visite todos.
 * Funciona com lista ou matriz de adjacência.
 * Retorna 0 se todos são mutuamente alcançáveis, 1 se não são, -1 em caso
 * de parâmetros inválidos ou falha de alocação. */
int pontos_validar_alcance(const PontosInteresse *p, const Grafo *g);

#endif /* PONTOS_H */

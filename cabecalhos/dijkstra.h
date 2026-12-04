#ifndef DIJKSTRA_H
#define DIJKSTRA_H

#include <stddef.h>

#include "graph.h"

/*
 * dijkstra.h — Estruturas auxiliares para o algoritmo de Dijkstra.
 *
 * As distâncias usam long long para acomodar a soma dos pesos sem overflow.
 * LLONG_MAX representa um vértice ainda não alcançado.
 */

typedef struct {
    int n;           /* quantidade de vértices */
    int origem;      /* vértice de partida */
    long long *dist; /* dist[v] = menor distância conhecida até v */
    int *pred;       /* pred[v] = predecessor de v, -1 se nenhum */
    char *visitado;  /* visitado[v] != 0 quando v já foi fechado */
} Dijkstra;

/* Inicializa distâncias, predecessores e visitados para a origem indicada.
 * Retorna NULL em caso de parâmetros inválidos ou falha de alocação. */
Dijkstra *dijkstra_iniciar(int n, int origem);

/* Retorna o vértice não visitado com a menor distância acumulada.
 * Em caso de empate, retorna o menor índice. Retorna -1 se todos os vértices
 * estiverem visitados ou se os restantes forem inalcançáveis. */
int dijkstra_menor_vertice(const Dijkstra *d);

/* Relaxa todas as arestas de saída de u, atualizando dist e pred dos
 * vizinhos ainda não visitados. Funciona com lista ou matriz de adjacência.
 * Retorna 0 em sucesso; 1 em caso de parâmetros inválidos. Se u já foi
 * visitado ou é inalcançável, a função não altera nada e retorna 0. */
int dijkstra_relaxar_vizinhos(Dijkstra *d, const Grafo *g, int u);

/* Marca u como visitado e relaxa suas arestas de saída. Deve ser chamada com
 * o vértice devolvido por dijkstra_menor_vertice. Chamadas repetidas para o
 * mesmo vértice não o reprocessam. Retorna 0 em sucesso; 1 em caso de
 * parâmetros inválidos. Se u já foi visitado ou é inalcançável, não altera
 * nada e retorna 0. */
int dijkstra_processar_vertice(Dijkstra *d, const Grafo *g, int u);

/* Executa o algoritmo até fechar todos os vértices alcançáveis a partir da
 * origem. Retorna 0 em sucesso; 1 em caso de parâmetros inválidos. */
int dijkstra_executar(Dijkstra *d, const Grafo *g);

/* Reconstrói o caminho de d->origem até destino usando os predecessores.
 * Escreve até capacidade vértices em caminho, da origem ao destino.
 * O vetor caminho deve ser independente de d->pred.
 * Retorna a quantidade de vértices do caminho; -1 se destino for inválido,
 * inalcançável ou se capacidade for insuficiente. */
int dijkstra_reconstruir_caminho(const Dijkstra *d, int destino, int *caminho,
                                 int capacidade);

/* Executa o Dijkstra de origem até destino e devolve o custo total e o
 * percurso. Escreve até capacidade vértices em caminho, da origem ao destino.
 * Retorna a quantidade de vértices do caminho; -1 se origem/destino forem
 * inválidos, o destino for inalcançável, a capacidade for insuficiente ou
 * ocorrer falha de alocação. Em sucesso, *custo recebe a distância total;
 * em falha, recebe LLONG_MAX. */
int dijkstra_consultar_caminho(const Grafo *g, int origem, int destino,
                               long long *custo, int *caminho, int capacidade);

/* Libera as estruturas auxiliares. Aceita NULL. */
void dijkstra_liberar(Dijkstra *d);

/* Memória das estruturas do Dijkstra para n vértices (struct + dist, pred e
 * visitado), em bytes. */
size_t dijkstra_memoria(int n);

#endif /* DIJKSTRA_H */

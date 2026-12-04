/*
 * test_dijkstra_validacao.c — Valida custos e caminhos do Dijkstra contra
 * Floyd-Warshall em diferentes configurações de grafo.
 * Uso: test_dijkstra_validacao
 */
#include <limits.h>
#include <stdio.h>

#include "dijkstra.h"
#include "graph.h"

#define MAX_V 16

static int erros = 0;

#define VERIFICAR(condicao, mensagem)                    \
    do {                                                 \
        if (!(condicao)) {                               \
            fprintf(stderr, "FAIL: %s\n", mensagem);     \
            erros++;                                     \
        }                                                \
    } while (0)

typedef struct {
    const char *nome;
    int n;
    const int (*arestas)[3];
    int m;
} Caso;

static int construir(Grafo *g, int n, const int arestas[][3], int m,
                     Representacao repr) {
    if (grafo_iniciar(g, n, repr) != 0) return 1;
    for (int i = 0; i < m; i++) {
        if (grafo_adicionar_aresta_peso(g, arestas[i][0], arestas[i][1],
                                        arestas[i][2]) != 0)
            return 1;
    }
    return 0;
}

static void calcular_floyd(const Grafo *g, long long fw[MAX_V][MAX_V]) {
    int n = g->n_vertices;
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++)
            fw[i][j] = (i == j) ? 0 : LLONG_MAX;
    }

    for (int u = 0; u < n; u++) {
        for (int v = 0; v < n; v++) {
            int peso = grafo_peso_aresta(g, u, v);
            if (peso > 0 && u != v && peso < fw[u][v])
                fw[u][v] = peso;
        }
    }

    for (int k = 0; k < n; k++) {
        for (int i = 0; i < n; i++) {
            if (fw[i][k] == LLONG_MAX) continue;
            for (int j = 0; j < n; j++) {
                if (fw[k][j] == LLONG_MAX) continue;
                long long candidato = fw[i][k] + fw[k][j];
                if (candidato < fw[i][j])
                    fw[i][j] = candidato;
            }
        }
    }
}

static int caminho_valido(const Grafo *g, const int *caminho, int qtd,
                          int origem, int destino, long long custo) {
    if (qtd <= 0 || qtd > g->n_vertices) return 0;
    if (caminho[0] != origem || caminho[qtd - 1] != destino) return 0;

    long long soma = 0;
    for (int i = 1; i < qtd; i++) {
        int u = caminho[i - 1];
        int v = caminho[i];
        if (u < 0 || u >= g->n_vertices || v < 0 || v >= g->n_vertices)
            return 0;
        int peso = grafo_peso_aresta(g, u, v);
        if (peso <= 0) return 0;
        soma += peso;
    }
    return soma == custo;
}

static void validar_grafo(const Grafo *g) {
    int n = g->n_vertices;
    if (n <= 0 || n > MAX_V) {
        fprintf(stderr, "FAIL: tamanho de grafo invalido (%d)\n", n);
        erros++;
        return;
    }

    long long fw[MAX_V][MAX_V];
    calcular_floyd(g, fw);

    for (int origem = 0; origem < n; origem++) {
        for (int destino = 0; destino < n; destino++) {
            long long custo = -1;
            int caminho[MAX_V];
            int qtd = dijkstra_consultar_caminho(g, origem, destino, &custo,
                                                 caminho, n);

            if (fw[origem][destino] == LLONG_MAX) {
                VERIFICAR(qtd == -1, "destino inalcancavel deve retornar -1");
                VERIFICAR(custo == LLONG_MAX,
                          "custo inalcancavel deve ser LLONG_MAX");
            } else {
                VERIFICAR(qtd > 0, "destino alcancavel deve ter caminho");
                VERIFICAR(custo == fw[origem][destino],
                          "custo deve coincidir com Floyd-Warshall");
                VERIFICAR(caminho_valido(g, caminho, qtd, origem, destino,
                                         custo),
                          "percurso deve ser valido e somar o custo");
            }
        }
    }
}

static void validar_caso(const Caso *caso) {
    if (caso->n > MAX_V) {
        fprintf(stderr, "FAIL: caso %s excede MAX_V\n", caso->nome);
        erros++;
        return;
    }

    for (int repr = REPR_LISTA; repr <= REPR_MATRIZ; repr++) {
        Grafo g = {0};
        if (construir(&g, caso->n, caso->arestas, caso->m,
                      (Representacao)repr) != 0) {
            fprintf(stderr, "FAIL: construcao do caso %s (repr %d)\n",
                    caso->nome, repr);
            erros++;
            grafo_liberar(&g);
            continue;
        }
        validar_grafo(&g);
        grafo_liberar(&g);
    }
}

static unsigned int semente = 12345u;

static int aleatorio(void) {
    semente = semente * 1103515245u + 12345u;
    return (int)((semente >> 16) & 0x7fffu);
}

static int gerar_aleatorio(int arestas[][3], int max, int n) {
    int m = 0;
    for (int u = 0; u < n; u++) {
        for (int v = 0; v < n; v++) {
            if (u == v || m >= max) continue;
            if (aleatorio() % 100 < 30) {
                arestas[m][0] = u;
                arestas[m][1] = v;
                arestas[m][2] = 1 + aleatorio() % 20;
                m++;
            }
        }
    }
    return m;
}

static void testar_parametros(void) {
    const int arestas[][3] = {
        {0, 1, 10},
        {1, 2, 10},
        {2, 3, 10},
        {0, 3, 100},
    };
    Grafo g = {0};
    if (construir(&g, 4, arestas, 4, REPR_LISTA) != 0) {
        fprintf(stderr, "FAIL: montagem do grafo de parametros\n");
        erros++;
        grafo_liberar(&g);
        return;
    }

    long long custo = 0;
    int caminho[4];

    VERIFICAR(dijkstra_consultar_caminho(&g, 0, 3, &custo, caminho, 4) == 4,
              "consulta valida deve retornar o caminho");
    VERIFICAR(custo == 30, "consulta valida deve retornar o custo");
    VERIFICAR(caminho[0] == 0 && caminho[3] == 3,
              "consulta valida deve retornar extremos corretos");

    VERIFICAR(dijkstra_consultar_caminho(&g, 0, 3, &custo, caminho, 3) == -1,
              "capacidade insuficiente");
    VERIFICAR(custo == LLONG_MAX, "custo deve ser infinito em falha");

    VERIFICAR(dijkstra_consultar_caminho(NULL, 0, 3, &custo, caminho, 4) == -1,
              "grafo NULL");
    VERIFICAR(dijkstra_consultar_caminho(&g, 0, 3, NULL, caminho, 4) == -1,
              "custo NULL");
    VERIFICAR(dijkstra_consultar_caminho(&g, 0, 3, &custo, NULL, 4) == -1,
              "caminho NULL");
    VERIFICAR(dijkstra_consultar_caminho(&g, 0, 3, &custo, caminho, 0) == -1,
              "capacidade zero");
    VERIFICAR(dijkstra_consultar_caminho(&g, -1, 3, &custo, caminho, 4) == -1,
              "origem negativa");
    VERIFICAR(dijkstra_consultar_caminho(&g, 0, -1, &custo, caminho, 4) == -1,
              "destino negativo");
    VERIFICAR(dijkstra_consultar_caminho(&g, 0, 4, &custo, caminho, 4) == -1,
              "destino fora do intervalo");

    VERIFICAR(dijkstra_consultar_caminho(&g, 0, 0, &custo, caminho, 4) == 1,
              "origem igual ao destino");
    VERIFICAR(custo == 0 && caminho[0] == 0,
              "caminho trivial deve ter custo zero");

    grafo_liberar(&g);

    const int arestas_inalcancavel[][3] = {{0, 1, 7}};
    Grafo g2 = {0};
    if (construir(&g2, 3, arestas_inalcancavel, 1, REPR_LISTA) != 0) {
        fprintf(stderr, "FAIL: montagem do grafo inalcancavel\n");
        erros++;
        grafo_liberar(&g2);
        return;
    }
    VERIFICAR(dijkstra_consultar_caminho(&g2, 0, 2, &custo, caminho, 3) == -1,
              "destino inalcancavel na consulta");
    VERIFICAR(custo == LLONG_MAX, "custo inalcancavel na consulta");
    grafo_liberar(&g2);
}

int main(void) {
    const int arestas_linha[][3] = {
        {0, 1, 3},
        {1, 2, 4},
        {2, 3, 5},
        {3, 4, 6},
    };
    const int arestas_alternativo[][3] = {
        {0, 1, 10},
        {0, 2, 3},
        {2, 1, 4},
        {1, 3, 2},
        {2, 3, 20},
        {0, 3, 50},
        {3, 4, 1},
        {4, 5, 2},
        {5, 0, 1},
    };
    const int arestas_desconexo[][3] = {
        {0, 1, 5},
        {1, 2, 5},
        {3, 4, 2},
        {4, 5, 2},
        {5, 3, 1},
        {6, 6, 7},
    };
    const int arestas_ciclo[][3] = {
        {0, 1, 1},
        {1, 2, 2},
        {2, 3, 3},
        {3, 4, 4},
        {4, 5, 5},
        {5, 0, 6},
    };
    const int arestas_estrela[][3] = {
        {0, 1, 1},
        {0, 2, 2},
        {0, 3, 3},
        {0, 4, 4},
        {0, 5, 5},
        {0, 6, 6},
        {0, 7, 7},
    };
    const int arestas_empate[][3] = {
        {0, 1, 5},
        {1, 3, 5},
        {0, 2, 5},
        {2, 3, 5},
    };
    const int arestas_pesos_altos[][3] = {
        {0, 1, 2000000000},
        {1, 2, 2000000000},
    };

    const Caso casos[] = {
        {"unico", 1, NULL, 0},
        {"linha", 5, arestas_linha, 4},
        {"alternativo", 6, arestas_alternativo, 9},
        {"desconexo", 7, arestas_desconexo, 6},
        {"ciclo", 6, arestas_ciclo, 6},
        {"estrela", 8, arestas_estrela, 7},
        {"empate", 4, arestas_empate, 4},
        {"pesos_altos", 3, arestas_pesos_altos, 2},
    };

    for (int i = 0; i < (int)(sizeof(casos) / sizeof(casos[0])); i++)
        validar_caso(&casos[i]);

    int arestas_aleatorias[200][3];
    for (int t = 0; t < 3; t++) {
        int n = 8 + 2 * t;
        semente = 12345u + (unsigned int)t * 7919u;
        int m = gerar_aleatorio(arestas_aleatorias, 200, n);
        Caso caso = {"aleatorio", n, arestas_aleatorias, m};
        validar_caso(&caso);
    }

    testar_parametros();

    if (erros != 0) {
        printf("FAIL: %d verificacao(oes) falharam\n", erros);
        return 1;
    }
    printf("PASS: validacao do Dijkstra contra Floyd-Warshall\n");
    return 0;
}

/*
 * test_custos.c — Testa o modelo de custos entre os pontos de parada:
 * valores conhecidos no grafo toy, comparação com Floyd-Warshall e com a
 * consulta de menor caminho, custo de rota e parâmetros inválidos.
 * Uso: test_custos
 */
#include <stdio.h>
#include <string.h>

#include "custos.h"
#include "dijkstra.h"
#include "graph.h"
#include "pontos.h"

#define MAX_V 20

static int erros = 0;

#define VERIFICAR(condicao, mensagem)                    \
    do {                                                 \
        if (!(condicao)) {                               \
            fprintf(stderr, "FAIL: %s\n", mensagem);     \
            erros++;                                     \
        }                                                \
    } while (0)

static void definir_pontos(PontosInteresse *p, const int *vertices, int qtd) {
    memset(p, 0, sizeof(*p));
    p->qtd = qtd;
    for (int i = 0; i < qtd; i++) {
        p->vertices[i] = vertices[i];
        snprintf(p->nomes[i], PONTOS_NOME_MAX, "P%d", i);
    }
}

/* Grafo toy (rotas_valoradas.txt): ciclo 0->1->2->0, 2->3, 3->4, 4->4. */
static int montar_toy(Grafo *g, Representacao repr) {
    const int arestas[][3] = {{0, 1, 1250}, {1, 2, 900}, {2, 0, 1500},
                              {2, 3, 700},  {3, 4, 1100}, {4, 4, 500}};
    if (grafo_iniciar(g, 5, repr) != 0) return 1;
    for (int i = 0; i < 6; i++)
        if (grafo_adicionar_aresta_peso(g, arestas[i][0], arestas[i][1],
                                        arestas[i][2]) != 0)
            return 1;
    return 0;
}

static void testar_toy(void) {
    for (int repr = REPR_LISTA; repr <= REPR_MATRIZ; repr++) {
        Grafo g = {0};
        if (montar_toy(&g, (Representacao)repr) != 0) {
            fprintf(stderr, "FAIL: montagem do toy (repr %d)\n", repr);
            erros++;
            grafo_liberar(&g);
            continue;
        }

        PontosInteresse p;
        const int v1[] = {0, 1, 2};
        definir_pontos(&p, v1, 3);
        MatrizCustos mc;
        VERIFICAR(custos_calcular(&g, &p, &mc) == 0,
                  "pontos da mesma CFC devem ter todos os pares alcancaveis");
        VERIFICAR(mc.k == 3, "k da matriz");
        const long long esperado[3][3] = {
            {0, 1250, 2150},
            {2400, 0, 900},
            {1500, 2750, 0},
        };
        for (int i = 0; i < 3; i++)
            for (int j = 0; j < 3; j++)
                VERIFICAR(mc.custo[i][j] == esperado[i][j],
                          "custo conhecido do toy");

        long long dif = -1;
        VERIFICAR(custos_pares_assimetricos(&mc, &dif) == 3,
                  "os tres pares do toy sao assimetricos");
        /* |900 - 2750| no par (1, 2) */
        VERIFICAR(dif == 1850, "maior diferenca ida/volta do toy");

        const int ordem_a[] = {0, 1, 2};
        const int ordem_b[] = {0, 2, 1};
        VERIFICAR(custos_rota(&mc, ordem_a, 3) == 3650,
                  "rota 0-1-2-0 segue o ciclo");
        VERIFICAR(custos_rota(&mc, ordem_b, 3) == 7300,
                  "rota 0-2-1-0 contra o ciclo");
        VERIFICAR(custos_rota(&mc, ordem_a, 1) == 0,
                  "rota com um ponto tem custo zero");
        const int ordem_c[] = {1, 2};
        VERIFICAR(custos_rota(&mc, ordem_c, 2) == 900 + 2750,
                  "rota parcial ida e volta");

        /* 3 é alcançável a partir de 0, mas não volta. */
        const int v2[] = {0, 3};
        definir_pontos(&p, v2, 2);
        VERIFICAR(custos_calcular(&g, &p, &mc) == 1,
                  "par inalcancavel deve retornar 1");
        VERIFICAR(mc.custo[0][1] == 2850, "ida 0->3 existe");
        VERIFICAR(mc.custo[1][0] == CUSTO_INFINITO, "volta 3->0 nao existe");
        const int ordem_d[] = {0, 1};
        VERIFICAR(custos_rota(&mc, ordem_d, 2) == CUSTO_INFINITO,
                  "rota com trecho inalcancavel e infinita");
        VERIFICAR(custos_pares_assimetricos(&mc, &dif) == 1 && dif == 0,
                  "par com volta infinita conta como assimetrico sem "
                  "diferenca finita");

        grafo_liberar(&g);
    }
}

static void calcular_floyd(const Grafo *g, long long fw[MAX_V][MAX_V]) {
    int n = g->n_vertices;
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++)
            fw[i][j] = (i == j) ? 0 : CUSTO_INFINITO;
    for (int u = 0; u < n; u++)
        for (int v = 0; v < n; v++) {
            int peso = grafo_peso_aresta(g, u, v);
            if (peso > 0 && u != v && peso < fw[u][v]) fw[u][v] = peso;
        }
    for (int k = 0; k < n; k++)
        for (int i = 0; i < n; i++) {
            if (fw[i][k] == CUSTO_INFINITO) continue;
            for (int j = 0; j < n; j++) {
                if (fw[k][j] == CUSTO_INFINITO) continue;
                if (fw[i][k] + fw[k][j] < fw[i][j])
                    fw[i][j] = fw[i][k] + fw[k][j];
            }
        }
}

static unsigned int semente = 2024u;

static int aleatorio(void) {
    semente = semente * 1103515245u + 12345u;
    return (int)((semente >> 16) & 0x7fffu);
}

static void testar_aleatorios(void) {
    for (int t = 0; t < 6; t++) {
        int n = 10 + t * 2;
        int k = 3 + t;
        int densidade = 15 + 5 * t;

        for (int repr = REPR_LISTA; repr <= REPR_MATRIZ; repr++) {
            semente = 2024u + (unsigned int)t * 31u;
            Grafo g = {0};
            if (grafo_iniciar(&g, n, (Representacao)repr) != 0) {
                fprintf(stderr, "FAIL: grafo aleatorio\n");
                erros++;
                continue;
            }
            for (int u = 0; u < n; u++)
                for (int v = 0; v < n; v++)
                    if (u != v && aleatorio() % 100 < densidade)
                        grafo_adicionar_aresta_peso(&g, u, v,
                                                    1 + aleatorio() % 5000);

            /* k pontos distintos, escolhidos de forma espaçada */
            int vertices[PONTOS_MAX];
            for (int i = 0; i < k; i++) vertices[i] = (i * n / k + t) % n;
            PontosInteresse p;
            definir_pontos(&p, vertices, k);
            if (pontos_validar(&p, n) != 0) {
                fprintf(stderr, "FAIL: pontos aleatorios invalidos\n");
                erros++;
                grafo_liberar(&g);
                continue;
            }

            long long fw[MAX_V][MAX_V];
            calcular_floyd(&g, fw);

            MatrizCustos mc;
            int rc = custos_calcular(&g, &p, &mc);
            int algum_infinito = 0;
            for (int i = 0; i < k; i++) {
                for (int j = 0; j < k; j++) {
                    long long esperado = fw[vertices[i]][vertices[j]];
                    if (esperado == CUSTO_INFINITO) algum_infinito = 1;
                    VERIFICAR(mc.custo[i][j] == esperado,
                              "custo deve coincidir com Floyd-Warshall");

                    long long consulta = 0;
                    int caminho[MAX_V];
                    dijkstra_consultar_caminho(&g, vertices[i], vertices[j],
                                               &consulta, caminho, n);
                    VERIFICAR(mc.custo[i][j] == consulta,
                              "custo deve coincidir com a consulta");
                }
                VERIFICAR(mc.custo[i][i] == 0, "diagonal deve ser zero");
            }
            VERIFICAR(rc == algum_infinito,
                      "retorno deve indicar pares inalcancaveis");

            /* desigualdade triangular: o menor caminho não pode ser
             * melhorado passando por outro ponto */
            for (int a = 0; a < k; a++)
                for (int b = 0; b < k; b++)
                    for (int c = 0; c < k; c++) {
                        if (mc.custo[a][b] == CUSTO_INFINITO ||
                            mc.custo[b][c] == CUSTO_INFINITO)
                            continue;
                        VERIFICAR(mc.custo[a][c] <=
                                      mc.custo[a][b] + mc.custo[b][c],
                                  "desigualdade triangular");
                    }

            grafo_liberar(&g);
        }
    }
}

static void testar_parametros(void) {
    Grafo g = {0};
    if (montar_toy(&g, REPR_LISTA) != 0) {
        fprintf(stderr, "FAIL: montagem do toy\n");
        erros++;
        grafo_liberar(&g);
        return;
    }
    PontosInteresse p;
    const int v[] = {0, 1, 2};
    definir_pontos(&p, v, 3);
    MatrizCustos mc;

    VERIFICAR(custos_calcular(NULL, &p, &mc) == -1, "grafo NULL");
    VERIFICAR(custos_calcular(&g, NULL, &mc) == -1, "pontos NULL");
    VERIFICAR(custos_calcular(&g, &p, NULL) == -1, "matriz NULL");

    p.vertices[2] = 1;
    VERIFICAR(custos_calcular(&g, &p, &mc) == -1, "pontos repetidos");
    p.vertices[2] = 7;
    VERIFICAR(custos_calcular(&g, &p, &mc) == -1, "ponto fora do grafo");
    grafo_liberar(&g);

    memset(&mc, 0, sizeof(mc));
    mc.k = 3;
    const int ordem[] = {0, 1, 2};
    const int fora[] = {0, 3};
    const int negativo[] = {0, -1};
    VERIFICAR(custos_rota(NULL, ordem, 3) == -1, "rota com matriz NULL");
    VERIFICAR(custos_rota(&mc, NULL, 3) == -1, "rota com ordem NULL");
    VERIFICAR(custos_rota(&mc, ordem, 0) == -1, "rota vazia");
    VERIFICAR(custos_rota(&mc, fora, 2) == -1, "indice fora do intervalo");
    VERIFICAR(custos_rota(&mc, negativo, 2) == -1, "indice negativo");
    VERIFICAR(custos_pares_assimetricos(NULL, NULL) == -1,
              "assimetria com matriz NULL");

    /* soma que estouraria long long vira infinito */
    mc.custo[0][1] = CUSTO_INFINITO - 10;
    mc.custo[1][2] = 100;
    mc.custo[2][0] = 1;
    VERIFICAR(custos_rota(&mc, ordem, 3) == CUSTO_INFINITO,
              "overflow na soma da rota deve virar infinito");

    VERIFICAR(custos_memoria(1000) > sizeof(MatrizCustos),
              "memoria inclui as estruturas do Dijkstra");
}

static void testar_acumulado(void) {
    MatrizCustos mc;
    memset(&mc, 0, sizeof(mc));
    mc.k = 3;
    mc.custo[0][1] = 5;
    mc.custo[1][2] = 7;
    mc.custo[2][0] = 11;
    const int ordem[] = {0, 1, 2};
    long long ac[3] = {-7, -7, -7};

    VERIFICAR(custos_rota_acumulado(&mc, ordem, 3, ac) == 23,
              "total inclui o retorno a origem");
    VERIFICAR(ac[0] == 5 && ac[1] == 12 && ac[2] == 23,
              "acumulado trecho a trecho");
    VERIFICAR(custos_rota_acumulado(&mc, ordem, 3, NULL) == 23,
              "acumulado NULL e aceito");

    mc.custo[1][2] = CUSTO_INFINITO;
    VERIFICAR(custos_rota_acumulado(&mc, ordem, 3, ac) == CUSTO_INFINITO,
              "trecho sem caminho torna o total infinito");
    VERIFICAR(ac[0] == 5 && ac[1] == CUSTO_INFINITO &&
                  ac[2] == CUSTO_INFINITO,
              "acumulado fica infinito a partir do trecho sem caminho");

    ac[0] = -7;
    VERIFICAR(custos_rota_acumulado(&mc, ordem, 0, ac) == -1 && ac[0] == -7,
              "parametros invalidos nao alteram o vetor");
}

int main(void) {
    testar_toy();
    testar_aleatorios();
    testar_parametros();
    testar_acumulado();

    if (erros != 0) {
        printf("FAIL: %d verificacao(oes) falharam\n", erros);
        return 1;
    }
    printf("PASS: modelo de custos entre os pontos\n");
    return 0;
}

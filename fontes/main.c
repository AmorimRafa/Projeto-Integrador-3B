/*
 * main.c — Ponto de entrada do programa (Fases I e II).
 * Uso: grafo <arquivo.txt> [--matriz] [--comparar]
 *      grafo <arquivo.txt> [--matriz] --origem N --destino M
 *      grafo <arquivo.txt> [--matriz] --pontos <pontos.txt> [--tsp]
 *      grafo <arquivo.txt> [--matriz] [--comparar] --fase2
 *            [--origem U] [--destino V] [--repeticoes N]
 *      (qualquer modo aceita --sem-csv: só imprime, sem gravar em resultados/)
 * Carrega a malha viária. Com --origem/--destino, consulta o menor caminho;
 * com --pontos, carrega e valida os pontos de interesse da roteirização e
 * calcula a matriz de custos entre eles; com --tsp, resolve o Caixeiro
 * Viajante de forma exata (força bruta e backtracking) e compara com a
 * heurística gulosa;
 * caso contrário, roda Tarjan (CFCs) e análise de armadilhas. Com --fase2,
 * após a Fase I, compara Dijkstra (heap/vetor/matriz), Bellman-Ford,
 * Kruskal e Prim em N repetições (média e desvio padrão) e registra em
 * resultados/resultados_fase2.csv; --origem/--destino passam a definir a
 * origem e o destino desse experimento.
 */
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "graph.h"
#include "lista_adj.h"
#include "matriz_adj.h"
#include "io.h"
#include "scc.h"
#include "armadilha.h"
#include "metricas.h"
#include "registro.h"
#include "dijkstra.h"
#include "pontos.h"
#include "custos.h"
#include "tsp.h"
#include "caminho_minimo.h"
#include "agm.h"

#define ARQ_TSP_CSV "resultados/tsp.csv"

/* Com --sem-csv, o programa só imprime no console e não grava nos arquivos
 * de resultados/ (usado por "make run" para não alterar os experimentos). */
static int registrar_csv = 1;

static void calcular_estatisticas(const double *amostras, int n, double *media, double *dp) {
    if (n <= 0) {
        *media = 0.0;
        *dp = 0.0;
        return;
    }
    double soma = 0.0;
    for (int i = 0; i < n; i++) soma += amostras[i];
    *media = soma / n;
    double var = 0.0;
    for (int i = 0; i < n; i++) {
        double d = amostras[i] - *media;
        var += d * d;
    }
    *dp = (n > 1) ? sqrt(var / (n - 1)) : 0.0;
}

/* Registro das etapas executadas (RF03): cada algoritmo anota seu tempo em
 * ms e a memória que usa; ao final, o resumo é impresso no console. */
#define LOG_MAX 32
#define LOG_NOME_MAX 64
typedef struct
{
    char etapa[LOG_NOME_MAX];
    double ms;
    size_t bytes;
} LogEtapa;

static LogEtapa log_etapas[LOG_MAX];
static int n_log = 0;

static void log_registrar(const char *etapa, double ms, size_t bytes)
{
    if (n_log >= LOG_MAX)
        return;
    snprintf(log_etapas[n_log].etapa, LOG_NOME_MAX, "%s", etapa);
    log_etapas[n_log].ms = ms;
    log_etapas[n_log].bytes = bytes;
    n_log++;
}

static void log_imprimir(void)
{
    printf("\n=== Resumo de desempenho (RF03: tempo em ms, memoria em bytes) ===\n");
    printf("%-44s %14s %16s\n", "Etapa / algoritmo", "tempo (ms)",
           "memoria (bytes)");
    for (int i = 0; i < n_log; i++)
        printf("%-44s %14.6f %16zu\n", log_etapas[i].etapa, log_etapas[i].ms,
               log_etapas[i].bytes);
}

/* Operações abaixo de TEMPO_MIN_MS (Tarjan e armadilhas levam frações de
 * milissegundo) são repetidas até acumular esse tempo; o valor informado é a
 * média por execução, e não uma única medição dominada pelo ruído. */
#define TEMPO_MIN_MS 5.0
#define MAX_EXECUCOES 10000

typedef int (*FnTsp)(const MatrizCustos *, int, TspResultado *);

/* Mede um método do TSP repetindo-o até acumular TEMPO_MIN_MS (instâncias
 * pequenas levam microssegundos); retorna o tempo médio por execução e o
 * número de execuções em *execucoes. */
static double medir_tsp(FnTsp f, const MatrizCustos *mc, int k,
                        TspResultado *r, int *rc, int *execucoes)
{
    double total = 0.0;
    int n = 0;
    Cronometro t;
    do
    {
        cronometro_iniciar(&t);
        *rc = f(mc, k, r);
        total += cronometro_ms(&t);
        n++;
    } while (*rc == 0 && total < TEMPO_MIN_MS && n < MAX_EXECUCOES);
    if (execucoes)
        *execucoes = n;
    return total / n;
}

/* Resolve o Caixeiro Viajante para k = 3 .. K com força bruta e
 * backtracking, registra tempos em CSV e imprime a rota ótima completa.
 * Retorna 0 em sucesso. */
static int executar_tsp(const MatrizCustos *mc, const PontosInteresse *p)
{
    FILE *csv = registrar_csv ? fopen(ARQ_TSP_CSV, "w") : NULL;
    if (csv)
        fprintf(csv, "k,custo_ms,ms_forca_bruta,rotas_forca_bruta,"
                     "ms_backtracking,nos_backtracking,memoria_bytes\n");
    else if (registrar_csv)
        fprintf(stderr, "aviso: nao foi possivel gravar %s\n", ARQ_TSP_CSV);

    printf("\nCaixeiro Viajante (solucao exata, deposito = ponto 0):\n");
    printf("(tempos: media por execucao, repetindo ate acumular %.0f ms)\n",
           TEMPO_MIN_MS);
    printf("%3s %12s %14s %14s %14s %14s %10s\n", "k", "custo (s)", "FB (ms)",
           "FB rotas", "BT (ms)", "BT nos", "mem (B)");

    int status = 0;
    TspResultado melhor;
    memset(&melhor, 0, sizeof(melhor));
    for (int k = 3; k <= mc->k; k++)
    {
        TspResultado fb, bt;

        double ms_fb = -1.0;
        int rc_fb = -1;
        if (k <= TSP_FORCA_BRUTA_MAX)
            ms_fb = medir_tsp(tsp_forca_bruta, mc, k, &fb, &rc_fb, NULL);

        int rc_bt;
        double ms_bt = medir_tsp(tsp_backtracking, mc, k, &bt, &rc_bt, NULL);

        if (rc_bt != 0 || (rc_fb >= 0 && (rc_fb != 0 || fb.custo != bt.custo)))
        {
            fprintf(stderr, "erro: TSP sem rota ou metodos divergentes "
                            "(k=%d)\n", k);
            status = 1;
            break;
        }

        if (rc_fb >= 0)
            printf("%3d %12.1f %14.4f %14llu %14.4f %14llu %10zu\n", k,
                   bt.custo / 1000.0, ms_fb, fb.avaliados, ms_bt,
                   bt.avaliados, tsp_memoria(k));
        else
            printf("%3d %12.1f %14s %14s %14.4f %14llu %10zu\n", k,
                   bt.custo / 1000.0, "-", "-", ms_bt, bt.avaliados,
                   tsp_memoria(k));

        if (k == mc->k)
        {
            char nome[LOG_NOME_MAX];
            if (rc_fb >= 0)
            {
                snprintf(nome, sizeof(nome), "TSP forca bruta (k=%d)", k);
                log_registrar(nome, ms_fb, tsp_memoria(k));
            }
            snprintf(nome, sizeof(nome), "TSP backtracking (k=%d)", k);
            log_registrar(nome, ms_bt, tsp_memoria(k));
        }

        if (csv)
        {
            if (rc_fb >= 0)
                fprintf(csv, "%d,%lld,%.6f,%llu,%.6f,%llu,%zu\n", k, bt.custo,
                        ms_fb, fb.avaliados, ms_bt, bt.avaliados,
                        tsp_memoria(k));
            else
                fprintf(csv, "%d,%lld,,,%.6f,%llu,%zu\n", k, bt.custo, ms_bt,
                        bt.avaliados, tsp_memoria(k));
        }
        melhor = bt;
    }
    if (csv)
    {
        fclose(csv);
        printf("Tempos registrados em %s\n", ARQ_TSP_CSV);
    }

    if (status == 0 && melhor.k >= 2)
    {
        printf("\nRota otima com %d pontos (%.1f s = %.1f min):\n", melhor.k,
               melhor.custo / 1000.0, melhor.custo / 60000.0);
        long long acumulado[PONTOS_MAX];
        custos_rota_acumulado(mc, melhor.ordem, melhor.k, acumulado);
        for (int i = 0; i < melhor.k; i++)
        {
            int de = melhor.ordem[i];
            int para = melhor.ordem[(i + 1) % melhor.k];
            printf("  %2d. %-32s -> %-32s %7.1f s  (acumulado %7.1f s)\n",
                   i + 1, p->nomes[de], p->nomes[para],
                   mc->custo[de][para] / 1000.0, acumulado[i] / 1000.0);
        }
        printf("Memoria auxiliar do TSP: %zu bytes\n", tsp_memoria(melhor.k));
    }
    return status;
}

/* Compara a heurística gulosa com o ótimo (backtracking) para k = 3 .. K e
 * imprime a rota gulosa com todos os pontos. Retorna 0 em sucesso. */
static int executar_guloso(const MatrizCustos *mc, const PontosInteresse *p)
{
    printf("\nHeuristica gulosa (vizinho mais proximo) x otimo:\n");
    printf("(tempos: media por execucao, repetindo ate acumular %.0f ms)\n",
           TEMPO_MIN_MS);
    printf("%3s %12s %12s %12s %14s %14s %10s\n", "k", "guloso (s)",
           "otimo (s)", "gap (%)", "guloso (ms)", "otimo BT (ms)", "mem (B)");

    TspResultado guloso;
    memset(&guloso, 0, sizeof(guloso));
    for (int k = 3; k <= mc->k; k++)
    {
        TspResultado otimo;
        int rc, rc_bt;
        double ms = medir_tsp(tsp_guloso, mc, k, &guloso, &rc, NULL);
        double ms_bt = medir_tsp(tsp_backtracking, mc, k, &otimo, &rc_bt, NULL);

        if (rc != 0 || rc_bt != 0)
        {
            fprintf(stderr, "erro: heuristica gulosa sem rota (k=%d)\n", k);
            return 1;
        }
        double gap = otimo.custo > 0
                         ? 100.0 * (guloso.custo - otimo.custo) / otimo.custo
                         : 0.0;
        printf("%3d %12.1f %12.1f %12.1f %14.6f %14.4f %10zu\n", k,
               guloso.custo / 1000.0, otimo.custo / 1000.0, gap, ms, ms_bt,
               tsp_memoria(k));

        if (k == mc->k)
        {
            char nome[LOG_NOME_MAX];
            snprintf(nome, sizeof(nome), "TSP guloso (k=%d, media)", k);
            log_registrar(nome, ms, tsp_memoria(k));
        }
    }

    if (guloso.k >= 2)
    {
        long long acumulado[PONTOS_MAX];
        custos_rota_acumulado(mc, guloso.ordem, guloso.k, acumulado);
        printf("\nRota gulosa com %d pontos (%.1f s = %.1f min):\n", guloso.k,
               guloso.custo / 1000.0, guloso.custo / 60000.0);
        for (int i = 0; i < guloso.k; i++)
        {
            int de = guloso.ordem[i];
            int para = guloso.ordem[(i + 1) % guloso.k];
            printf("  %2d. %-32s -> %-32s %7.1f s  (acumulado %7.1f s)\n",
                   i + 1, p->nomes[de], p->nomes[para],
                   mc->custo[de][para] / 1000.0, acumulado[i] / 1000.0);
        }
    }
    return 0;
}

static int ler_inteiro_nao_negativo(const char *texto, int *saida) {
    char *fim = NULL;
    long valor = strtol(texto, &fim, 10);
    if (fim == texto || *fim != '\0') return 1;
    if (valor < 0 || valor > INT_MAX) return 1;
    *saida = (int)valor;
    return 0;
}

int main(int argc, char **argv)
{
    if (argc < 2)
    {
        fprintf(stderr,
                "uso: %s <arquivo.txt> [--matriz] [--comparar] "
                "[--origem N --destino N] [--pontos arquivo [--tsp]] "
                "[--fase2 [--repeticoes N]] [--sem-csv]\n",
                argv[0]);
        return 2;
    }
    Representacao repr = REPR_LISTA;
    int comparar = 0;
    int fase2 = 0;
    int repeticoes = 10;
    const char *arquivo_pontos = NULL;
    int resolver_tsp = 0;
    int origem = -1, destino = -1;
    int tem_origem = 0, tem_destino = 0;
    for (int i = 2; i < argc; i++)
    {
        if (strcmp(argv[i], "--matriz") == 0)
            repr = REPR_MATRIZ;
        else if (strcmp(argv[i], "--comparar") == 0)
            comparar = 1;
        else if (strcmp(argv[i], "--origem") == 0)
        {
            if (i + 1 >= argc ||
                ler_inteiro_nao_negativo(argv[++i], &origem) != 0)
            {
                fprintf(stderr, "erro: --origem exige um inteiro nao negativo\n");
                return 2;
            }
            tem_origem = 1;
        }
        else if (strcmp(argv[i], "--destino") == 0)
        {
            if (i + 1 >= argc ||
                ler_inteiro_nao_negativo(argv[++i], &destino) != 0)
            {
                fprintf(stderr, "erro: --destino exige um inteiro nao negativo\n");
                return 2;
            }
            tem_destino = 1;
        }
        else if (strcmp(argv[i], "--pontos") == 0)
        {
            if (i + 1 >= argc)
            {
                fprintf(stderr, "erro: --pontos exige o caminho do arquivo\n");
                return 2;
            }
            arquivo_pontos = argv[++i];
        }
        else if (strcmp(argv[i], "--tsp") == 0)
            resolver_tsp = 1;
        else if (strcmp(argv[i], "--fase2") == 0)
            fase2 = 1;
        else if (strcmp(argv[i], "--sem-csv") == 0)
            registrar_csv = 0;
        else if (strcmp(argv[i], "--repeticoes") == 0)
        {
            if (i + 1 >= argc ||
                ler_inteiro_nao_negativo(argv[++i], &repeticoes) != 0 ||
                repeticoes < 1)
            {
                fprintf(stderr, "erro: --repeticoes exige um inteiro positivo\n");
                return 2;
            }
        }
        else
        {
            fprintf(stderr, "erro: opcao desconhecida: %s\n", argv[i]);
            return 2;
        }
    }

    if (resolver_tsp && !arquivo_pontos)
    {
        fprintf(stderr, "erro: --tsp exige --pontos <arquivo>\n");
        return 2;
    }
    if (fase2 && arquivo_pontos)
    {
        fprintf(stderr, "erro: --fase2 nao pode ser combinado com --pontos\n");
        return 2;
    }

    Cronometro t_leitura, t_tarjan, t_armadilha;

    cronometro_iniciar(&t_leitura);
    int n, m, loops, dups, *U, *V, *P = NULL;
    if (io_ler_arestas_valoradas(argv[1], &n, &m, &U, &V, &P) != 0)
        return 2;
    if (io_validar_vertices(U, V, m, n) != 0)
    {
        free(U);
        free(V);
        free(P);
        return 2;
    }
    if (io_validar_pesos(P, m) != 0 ||
        io_validar_duplicadas_valoradas(U, V, P, m) != 0)
    {
        free(U);
        free(V);
        free(P);
        return 2;
    }
    io_processar_arestas(U, V, m, &loops, &dups);
    double ms_leitura = cronometro_ms(&t_leitura);
    size_t mem_leitura = (size_t)m * 3 * sizeof(int); /* vetores U, V e P */
    printf("Dataset: %s | representacao: %s\n", argv[1],
           repr == REPR_LISTA ? "lista de adjacencia" : "matriz de adjacencia");
    printf("Leitura+validacao: %.2f ms\n", ms_leitura);
    printf("V=%d E=%d auto-lacos=%d duplicadas=%d\n", n, m, loops, dups);
    printf("RF01 (dataset com >= 1000 vertices): %s\n",
           n >= 1000 ? "atendido" : "NAO (dataset de teste)");
    log_registrar("Leitura e validacao do dataset", ms_leitura, mem_leitura);

    Cronometro t_construcao;
    cronometro_iniciar(&t_construcao);
    Grafo g;
    if (grafo_iniciar(&g, n, repr) != 0)
    {
        free(U);
        free(V);
        free(P);
        return 1;
    }
    for (int i = 0; i < m; i++)
    {
        if (grafo_adicionar_aresta_peso(&g, U[i], V[i], P[i]) != 0)
        {
            fprintf(stderr, "erro: aresta %d invalida (%d -> %d, peso %d)\n",
                    i, U[i], V[i], P[i]);
            grafo_liberar(&g);
            free(U);
            free(V);
            free(P);
            return 1;
        }
    }

    double ms_construcao = cronometro_ms(&t_construcao);

    /* mede a memória da estrutura construída pelo Grafo */
    size_t memoria_bytes;

    if (repr == REPR_LISTA)
    {
        memoria_bytes = lista_memoria((ListaAdj *)g.dados);
        printf("Construcao da lista: %.2f ms\n", ms_construcao);
        printf("Memoria lista: %zu bytes\n", memoria_bytes);
        log_registrar("Construcao da lista de adjacencia", ms_construcao,
                      memoria_bytes);
    }
    else
    {
        memoria_bytes = matriz_memoria((MatrizAdj *)g.dados);
        printf("Construcao da matriz: %.2f ms\n", ms_construcao);
        printf("Memoria matriz: %zu bytes\n", memoria_bytes);
        log_registrar("Construcao da matriz de adjacencia", ms_construcao,
                      memoria_bytes);
    }

    /* modo pontos: carrega e valida os pontos de interesse da roteirização */
    if (arquivo_pontos)
    {
        if (tem_origem || tem_destino)
        {
            fprintf(stderr, "erro: --pontos nao pode ser combinado com "
                            "--origem/--destino\n");
            grafo_liberar(&g);
            free(U);
            free(V);
            free(P);
            return 2;
        }

        Cronometro t_pontos;
        cronometro_iniciar(&t_pontos);
        PontosInteresse pontos;
        int rc = pontos_ler(arquivo_pontos, &pontos);
        if (rc == 0)
            rc = pontos_validar(&pontos, n);
        int alcance = (rc == 0) ? pontos_validar_alcance(&pontos, &g) : -1;
        double ms_pontos = cronometro_ms(&t_pontos);

        if (rc == 0)
        {
            printf("\nPontos de interesse: %d (deposito + %d paradas)\n",
                   pontos.qtd, pontos.qtd - 1);
            for (int i = 0; i < pontos.qtd; i++)
                printf("  [%2d] vertice %5d  %s%s\n", i, pontos.vertices[i],
                       pontos.nomes[i], i == 0 ? "  (deposito)" : "");
            if (alcance == 0)
                printf("Alcance: todos os pontos estao na mesma CFC "
                       "(rota fechada possivel)\n");
            else if (alcance == 1)
                printf("Alcance: ha pontos nao mutuamente alcancaveis\n");
            else
                printf("Alcance: erro ao verificar\n");
            printf("Leitura+validacao dos pontos: %.2f ms | memoria: %zu bytes\n",
                   ms_pontos, sizeof(PontosInteresse));
            log_registrar("Pontos de interesse (leitura + alcance)",
                          ms_pontos, sizeof(PontosInteresse));
        }

        /* modelo de custos: matriz K x K de menores tempos entre os pontos */
        int rc_custos = -1;
        if (rc == 0 && alcance == 0)
        {
            Cronometro t_custos;
            cronometro_iniciar(&t_custos);
            MatrizCustos custos;
            rc_custos = custos_calcular(&g, &pontos, &custos);
            double ms_custos = cronometro_ms(&t_custos);

            if (rc_custos >= 0)
            {
                printf("\nMatriz de custos (segundos; linha = origem, "
                       "coluna = destino):\n     ");
                for (int j = 0; j < custos.k; j++)
                    printf("%7d", j);
                printf("\n");
                for (int i = 0; i < custos.k; i++)
                {
                    printf("  %2d ", i);
                    for (int j = 0; j < custos.k; j++)
                    {
                        if (custos.custo[i][j] == CUSTO_INFINITO)
                            printf("%7s", "inf");
                        else
                            printf("%7.1f", custos.custo[i][j] / 1000.0);
                    }
                    printf("\n");
                }

                long long maior_dif = 0;
                int assim = custos_pares_assimetricos(&custos, &maior_dif);
                int total_pares = custos.k * (custos.k - 1) / 2;
                printf("Pares assimetricos (ida != volta): %d de %d "
                       "(maior diferenca: %.1f s)\n",
                       assim, total_pares, maior_dif / 1000.0);
            }
            else
            {
                fprintf(stderr, "erro ao calcular a matriz de custos\n");
            }
            printf("Matriz de custos: %.2f ms (%d execucoes do Dijkstra)\n",
                   ms_custos, pontos.qtd);
            printf("Memoria da matriz de custos (pico): %zu bytes\n",
                   custos_memoria(n));
            char nome[LOG_NOME_MAX];
            snprintf(nome, sizeof(nome), "Matriz de custos (%d x Dijkstra)",
                     pontos.qtd);
            log_registrar(nome, ms_custos, custos_memoria(n));

            if (resolver_tsp && rc_custos == 0 &&
                (executar_tsp(&custos, &pontos) != 0 ||
                 executar_guloso(&custos, &pontos) != 0))
                rc_custos = 1;
        }

        log_imprimir();
        grafo_liberar(&g);
        free(U);
        free(V);
        free(P);
        return (rc == 0 && alcance == 0 && rc_custos == 0) ? 0 : 1;
    }

    /* modo consulta: menor caminho entre dois vértices (sem --fase2) */
    if (!fase2 && (tem_origem || tem_destino))
    {
        if (!tem_origem || !tem_destino)
        {
            fprintf(stderr, "erro: use --origem e --destino juntos\n");
            grafo_liberar(&g);
            free(U);
            free(V);
            free(P);
            return 2;
        }
        if (origem < 0 || origem >= n || destino < 0 || destino >= n)
        {
            fprintf(stderr, "erro: origem/destino fora do intervalo [0, %d)\n",
                    n);
            grafo_liberar(&g);
            free(U);
            free(V);
            free(P);
            return 2;
        }

        int *caminho = malloc((size_t)n * sizeof(int));
        if (!caminho)
        {
            fprintf(stderr, "erro: memoria insuficiente para o caminho\n");
            grafo_liberar(&g);
            free(U);
            free(V);
            free(P);
            return 1;
        }

        long long custo = 0;
        Cronometro t_dijkstra;
        cronometro_iniciar(&t_dijkstra);
        int qtd = dijkstra_consultar_caminho(&g, origem, destino, &custo,
                                             caminho, n);
        double ms_dijkstra = cronometro_ms(&t_dijkstra);
        size_t mem_dijkstra = dijkstra_memoria(n) + (size_t)n * sizeof(int);
        if (qtd < 0)
        {
            printf("\nSem caminho de %d para %d\n", origem, destino);
        }
        else
        {
            printf("\nMenor caminho %d -> %d: %lld ms = %.1f s (%d vertices)\n",
                   origem, destino, custo, custo / 1000.0, qtd);
            printf("Percurso:");
            for (int i = 0; i < qtd; i++)
                printf("%s%d", i == 0 ? " " : " -> ", caminho[i]);
            printf("\n");
        }
        printf("Dijkstra (%s): %.4f ms | memoria auxiliar: %zu bytes\n",
               repr == REPR_LISTA ? "lista" : "matriz", ms_dijkstra,
               mem_dijkstra);
        log_registrar(repr == REPR_LISTA ? "Dijkstra - consulta (lista)"
                                         : "Dijkstra - consulta (matriz)",
                      ms_dijkstra, mem_dijkstra);
        log_imprimir();

        free(caminho);
        grafo_liberar(&g);
        free(U);
        free(V);
        free(P);
        return 0;
    }

    /* modo comparação: constrói as duas e imprime memória lado a lado */
    if (comparar)
    {
        Cronometro t_cmp;
        cronometro_iniciar(&t_cmp);
        ListaAdj *lcmp = lista_criar(n);
        for (int i = 0; i < m; i++)
            lista_inserir_peso(lcmp, U[i], V[i], P[i]);
        double ms_lista = cronometro_ms(&t_cmp);

        cronometro_iniciar(&t_cmp);
        MatrizAdj *mcmp = matriz_criar(n);
        for (int i = 0; i < m; i++)
            matriz_inserir_peso(mcmp, U[i], V[i], P[i]);
        double ms_matriz = cronometro_ms(&t_cmp);

        size_t mem_l = lista_memoria(lcmp);
        size_t mem_m = matriz_memoria(mcmp);
        printf("\n--- Comparacao lista x matriz (RF02) ---\n");
        printf("Lista de adjacencia  : %14zu bytes | construcao %10.2f ms\n",
               mem_l, ms_lista);
        printf("Matriz de adjacencia : %14zu bytes | construcao %10.2f ms\n",
               mem_m, ms_matriz);
        if (mem_l > 0)
            printf("A matriz usa %.1fx a memoria da lista "
                   "(densidade do grafo: %.5f%%)\n",
                   (double)mem_m / (double)mem_l,
                   n > 0 ? 100.0 * m / ((double)n * n) : 0.0);
        printf("\n--- Memoria auxiliar dos algoritmos ---\n");
        printf("Aux. Dijkstra Heap   : %zu bytes\n", dijkstra_heap_memoria(n));
        printf("Aux. Dijkstra Vetor  : %zu bytes\n", dijkstra_vetor_memoria(n));
        printf("Aux. Bellman-Ford    : %zu bytes\n", bellman_ford_memoria(n));
        printf("Aux. Kruskal (DSU)   : %zu bytes\n", kruskal_memoria(n, m));
        printf("Aux. Prim Heap       : %zu bytes\n", prim_heap_memoria(n));
        printf("Aux. Prim Matriz     : %zu bytes\n", prim_matriz_memoria(n));
        printf("Aux. Dijkstra (proj.): %zu bytes\n", dijkstra_memoria(n));
        lista_liberar(lcmp);
        matriz_liberar(mcmp);
    }

    /* CFC e armadilhas exigem a lista de adjacência */
    ListaAdj *l = (repr == REPR_LISTA) ? (ListaAdj *)g.dados : NULL;
    ListaAdj *l_tmp = NULL;
    if (repr == REPR_MATRIZ)
    {
        l_tmp = lista_criar(n);
        MatrizAdj *mz = (MatrizAdj *)g.dados;
        for (int u = 0; u < n; u++)
            for (int v = 0; v < n; v++)
            {
                int peso = matriz_peso(mz, u, v);
                if (peso > 0)
                    lista_inserir_peso(l_tmp, u, v, peso);
            }
        l = l_tmp;
    }

    SCC *s = NULL;
    double total_tarjan = 0.0;
    int exec_tarjan = 0;
    do
    {
        if (s)
            scc_liberar(s);
        cronometro_iniciar(&t_tarjan);
        s = scc_tarjan(l);
        total_tarjan += cronometro_ms(&t_tarjan);
        exec_tarjan++;
    } while (s && total_tarjan < TEMPO_MIN_MS && exec_tarjan < MAX_EXECUCOES);
    if (!s)
    {
        fprintf(stderr, "erro no tarjan\n");
        if (l_tmp)
            lista_liberar(l_tmp);
        grafo_liberar(&g);
        free(U);
        free(V);
        free(P);
        return 1;
    }
    double ms_tarjan = total_tarjan / exec_tarjan;
    size_t mem_tarjan = scc_memoria(n, s->n_comp);
    printf("\nTarjan: %.4f ms (media de %d execucoes) | memoria auxiliar: %zu bytes\n",
           ms_tarjan, exec_tarjan, mem_tarjan);
    log_registrar("Tarjan (CFCs)", ms_tarjan, mem_tarjan);
    printf("CFCs encontradas: %d\n", s->n_comp);
    int limite = s->n_comp < 10 ? s->n_comp : 10;
    for (int c = 0; c < limite; c++)
        printf("  CFC %d: tamanho %d\n", c, s->tam[c]);
    if (s->n_comp > 10)
    {
        int maior = 0;
        for (int c = 0; c < s->n_comp; c++)
            if (s->tam[c] > maior)
                maior = s->tam[c];
        printf("  ... (%d CFCs omitidas; maior CFC tem %d vertices)\n",
               s->n_comp - 10, maior);
    }

    AnaliseArmadilhas *a = NULL;
    double total_arm = 0.0;
    int exec_arm = 0;
    do
    {
        if (a)
            armadilha_liberar(a);
        cronometro_iniciar(&t_armadilha);
        a = armadilha_analisar(l, s);
        total_arm += cronometro_ms(&t_armadilha);
        exec_arm++;
    } while (a && total_arm < TEMPO_MIN_MS && exec_arm < MAX_EXECUCOES);
    double ms_arm = total_arm / exec_arm;
    size_t mem_arm = armadilha_memoria(s->n_comp);
    printf("Analise de armadilhas: %.4f ms (media de %d execucoes) | memoria "
           "auxiliar: %zu bytes\n",
           ms_arm, exec_arm, mem_arm);
    log_registrar("Analise de armadilhas (CFCs terminais)", ms_arm, mem_arm);
    if (a)
    {
        printf("\nArmadilhas de transito (CFCs terminais): %d\n", a->n_terminais);
        int mostradas = 0;
        for (int c = 0; c < a->n_comp && mostradas < 20; c++)
            if (a->terminal[c])
            {
                printf("  -> CFC %d (tamanho %d)\n", c, s->tam[c]);
                mostradas++;
            }
        if (a->n_terminais > 20)
            printf("  ... (%d armadilhas omitidas)\n", a->n_terminais - 20);
        printf("CFCs unitarias sem laco: %d | com laco: %d | com >1 vertice: %d\n",
               a->n_tamanho1_sem_laco, a->n_tamanho1_com_laco, a->n_tamanho_maior1);

        Resultado r;

        r.dataset = argv[1];
        r.repr = (repr == REPR_LISTA) ? "lista" : "matriz";
        r.n_vertices = n;
        r.n_arestas = m;
        r.n_cfc = s->n_comp;
        r.n_armadilhas = a->n_terminais;
        r.memoria_bytes = memoria_bytes;
        r.ms_leitura = ms_leitura;
        r.ms_tarjan = ms_tarjan;
        r.ms_armadilha = ms_arm;
        
        if (registrar_csv)
        {
            resultado_registrar("resultados/resultados.csv", &r);
            printf("Resultado registrado em resultados/resultados.csv\n");
        }
        armadilha_liberar(a);
    }

    /* Fase II: Caminhos Mínimos (Dijkstra / Bellman-Ford) e AGM (Kruskal / Prim) */
    if (fase2)
    {
        if (!tem_origem) origem = 0;
        if (!tem_destino) destino = (n > 1) ? n - 1 : 0;
        if (origem >= n || destino >= n)
        {
            fprintf(stderr, "erro: origem/destino fora do intervalo [0, %d)\n", n);
            scc_liberar(s);
            if (l_tmp) lista_liberar(l_tmp);
            grafo_liberar(&g);
            free(U); free(V); free(P);
            return 2;
        }

        double *t_dj_heap = malloc((size_t)repeticoes * sizeof(double));
        double *t_dj_vet  = malloc((size_t)repeticoes * sizeof(double));
        double *t_bf      = malloc((size_t)repeticoes * sizeof(double));
        double *t_kruskal = malloc((size_t)repeticoes * sizeof(double));
        double *t_prim    = malloc((size_t)repeticoes * sizeof(double));
        if (!t_dj_heap || !t_dj_vet || !t_bf || !t_kruskal || !t_prim)
        {
            fprintf(stderr, "erro: memoria insuficiente para as amostras\n");
            free(t_dj_heap); free(t_dj_vet); free(t_bf);
            free(t_kruskal); free(t_prim);
            scc_liberar(s);
            if (l_tmp) lista_liberar(l_tmp);
            grafo_liberar(&g);
            free(U); free(V); free(P);
            return 1;
        }

        ResultadoCaminho *rc_heap = NULL, *rc_vet = NULL, *rc_bf = NULL;
        ResultadoAGM *agm_k = NULL, *agm_p = NULL;
        Cronometro cr;

        for (int rep = 0; rep < repeticoes; rep++) {
            caminho_liberar(rc_heap);
            cronometro_iniciar(&cr);
            rc_heap = dijkstra_lista_heap(l, origem);
            t_dj_heap[rep] = cronometro_ms(&cr);

            caminho_liberar(rc_vet);
            cronometro_iniciar(&cr);
            rc_vet = (repr == REPR_MATRIZ)
                ? dijkstra_matriz((MatrizAdj *)g.dados, origem)
                : dijkstra_lista_vetor(l, origem);
            t_dj_vet[rep] = cronometro_ms(&cr);

            caminho_liberar(rc_bf);
            cronometro_iniciar(&cr);
            rc_bf = bellman_ford_lista(l, origem);
            t_bf[rep] = cronometro_ms(&cr);

            agm_liberar(agm_k);
            cronometro_iniciar(&cr);
            agm_k = kruskal_lista(l);
            t_kruskal[rep] = cronometro_ms(&cr);

            agm_liberar(agm_p);
            cronometro_iniciar(&cr);
            agm_p = (repr == REPR_MATRIZ)
                ? prim_matriz((MatrizAdj *)g.dados, origem)
                : prim_lista_heap(l, origem);
            t_prim[rep] = cronometro_ms(&cr);
        }

        double m_dj_h, dp_dj_h, m_dj_v, dp_dj_v, m_bf, dp_bf;
        double m_kr, dp_kr, m_pr, dp_pr;
        calcular_estatisticas(t_dj_heap, repeticoes, &m_dj_h, &dp_dj_h);
        calcular_estatisticas(t_dj_vet,  repeticoes, &m_dj_v, &dp_dj_v);
        calcular_estatisticas(t_bf,      repeticoes, &m_bf,   &dp_bf);
        calcular_estatisticas(t_kruskal, repeticoes, &m_kr,   &dp_kr);
        calcular_estatisticas(t_prim,    repeticoes, &m_pr,   &dp_pr);

        printf("\n=== [Fase II] Resultados Experimentais (%d repeticoes, origem=%d, destino=%d) ===\n",
               repeticoes, origem, destino);
        if (rc_heap) {
            printf("Vertices alcancaveis a partir de %d: %d de %d\n",
                   origem, rc_heap->alcancaveis, n);
            if (isfinite(rc_heap->dist[destino]))
                printf("Menor custo (%d -> %d): %.0f ms = %.1f s\n", origem,
                       destino, rc_heap->dist[destino],
                       rc_heap->dist[destino] / 1000.0);
            else
                printf("Destino %d inalcancavel a partir de %d\n", destino, origem);
        }
        printf("Dijkstra (Min-Heap) : %.4f +- %.4f ms | Mem. aux: %zu B\n",
               m_dj_h, dp_dj_h, dijkstra_heap_memoria(n));
        printf("Dijkstra (%s)   : %.4f +- %.4f ms | Mem. aux: %zu B\n",
               (repr == REPR_MATRIZ) ? "Matriz   " : "Vetor    ",
               m_dj_v, dp_dj_v, dijkstra_vetor_memoria(n));
        printf("Bellman-Ford        : %.4f +- %.4f ms | Mem. aux: %zu B | Ciclo neg.: %s\n",
               m_bf, dp_bf, bellman_ford_memoria(n),
               (rc_bf && rc_bf->ciclo_negativo) ? "SIM" : "NAO");

        if (agm_k && agm_p) {
            printf("Kruskal (Union-Find): %.4f +- %.4f ms | Mem. aux: %zu B | Custo AGM: %.0f ms (arestas=%d, comp=%d)\n",
                   m_kr, dp_kr, kruskal_memoria(n, m),
                   agm_k->custo_total, agm_k->arestas_agm, agm_k->componentes_conexas);
            printf("Prim (%s)     : %.4f +- %.4f ms | Mem. aux: %zu B | Custo AGM: %.0f ms\n",
                   (repr == REPR_MATRIZ) ? "Matriz   " : "Min-Heap ",
                   m_pr, dp_pr,
                   (repr == REPR_MATRIZ) ? prim_matriz_memoria(n) : prim_heap_memoria(n),
                   agm_p->custo_total);
        }

        ResultadoFase2 r2 = {
            .dataset = argv[1],
            .repr = (repr == REPR_LISTA) ? "lista" : "matriz",
            .n_vertices = n,
            .n_arestas = m,
            .repeticoes = repeticoes,
            .mem_estrutura_bytes = memoria_bytes,
            .mem_dijkstra_heap_bytes = dijkstra_heap_memoria(n),
            .mem_dijkstra_vetor_bytes = dijkstra_vetor_memoria(n),
            .mem_bellman_ford_bytes = bellman_ford_memoria(n),
            .mem_kruskal_bytes = kruskal_memoria(n, m),
            .mem_prim_heap_bytes = (repr == REPR_MATRIZ) ? prim_matriz_memoria(n)
                                                         : prim_heap_memoria(n),
            .ms_dijkstra_heap_media = m_dj_h,
            .ms_dijkstra_heap_dp = dp_dj_h,
            .ms_dijkstra_vetor_media = m_dj_v,
            .ms_dijkstra_vetor_dp = dp_dj_v,
            .ms_bellman_ford_media = m_bf,
            .ms_bellman_ford_dp = dp_bf,
            .ms_kruskal_media = m_kr,
            .ms_kruskal_dp = dp_kr,
            .ms_prim_heap_media = m_pr,
            .ms_prim_heap_dp = dp_pr,
            .custo_agm = agm_k ? agm_k->custo_total : 0.0
        };
        if (registrar_csv)
        {
            resultado_fase2_registrar("resultados/resultados_fase2.csv", &r2);
            printf("Resultado registrado em resultados/resultados_fase2.csv\n");
        }

        log_registrar("Dijkstra Min-Heap (media)", m_dj_h,
                      dijkstra_heap_memoria(n));
        log_registrar(repr == REPR_MATRIZ ? "Dijkstra Matriz (media)"
                                          : "Dijkstra Vetor (media)",
                      m_dj_v, dijkstra_vetor_memoria(n));
        log_registrar("Bellman-Ford (media)", m_bf, bellman_ford_memoria(n));
        log_registrar("Kruskal Union-Find (media)", m_kr,
                      kruskal_memoria(n, m));
        log_registrar(repr == REPR_MATRIZ ? "Prim Matriz (media)"
                                          : "Prim Min-Heap (media)",
                      m_pr,
                      (repr == REPR_MATRIZ) ? prim_matriz_memoria(n)
                                            : prim_heap_memoria(n));

        caminho_liberar(rc_heap);
        caminho_liberar(rc_vet);
        caminho_liberar(rc_bf);
        agm_liberar(agm_k);
        agm_liberar(agm_p);
        free(t_dj_heap); free(t_dj_vet); free(t_bf);
        free(t_kruskal); free(t_prim);
    }

    log_imprimir();
    scc_liberar(s);
    if (l_tmp)
        lista_liberar(l_tmp);
    grafo_liberar(&g);
    free(U);
    free(V);
    free(P);
    return 0;
}

/*
 * escalabilidade.c — Testes de estresse/escalabilidade (protocolo experimental).
 *
 * Executa os algoritmos do projeto em subconjuntos do grafo real
 * (N = 100, 250, 500, 1.000, 2.000, 3.000, 4.000, 5.000 e o grafo inteiro)
 * e mede tempo (ms) e memória (bytes) de cada um.
 *
 * Subconjuntos: os N primeiros vértices descobertos por uma BFS (sobre as
 * ruas sem considerar o sentido) a partir de um vértice semente — por padrão
 * a garagem da frota (5598). O subgrafo induzido mantém todas as arestas
 * entre esses vértices, com seus pesos: é um recorte contíguo da malha real,
 * e não um grafo sintético. Se a BFS esgotar a componente, continua do menor
 * vértice ainda não visitado.
 *
 * Protocolo de medição:
 *   - o cronômetro (monotônico) envolve somente a chamada do algoritmo; a
 *     liberação do resultado fica fora da região medida;
 *   - uma execução de aquecimento é descartada antes das medições;
 *   - cada amostra soma execuções consecutivas até acumular >= 1 ms e
 *     informa o tempo médio por execução (operações de microssegundos não
 *     ficam abaixo da resolução útil do relógio);
 *   - as amostras são intercaladas: cada rodada mede todos os algoritmos em
 *     todos os tamanhos, de modo que uma interferência passageira do sistema
 *     se espalha por todos os pontos em vez de distorcer um único N;
 *   - são coletadas R rodadas (padrão 30); a estatística principal é a
 *     mediana, com quartis (P25-P75), média, desvio padrão e mínimo.
 *
 * Saída: tabela no console e resultados/escalabilidade.csv (formato longo).
 * Ao final, imprime o expoente empírico (inclinação de log t x log N) e a
 * razão t/f(N), em que f é a complexidade teórica de cada algoritmo.
 *
 * Uso: escalabilidade <grafo_valorado.txt> [repeticoes] [vertice_semente]
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "agm.h"
#include "armadilha.h"
#include "caminho_minimo.h"
#include "dijkstra.h"
#include "graph.h"
#include "io.h"
#include "lista_adj.h"
#include "matriz_adj.h"
#include "metricas.h"
#include "scc.h"

#define ARQ_CSV "resultados/escalabilidade.csv"
#define MS_MIN_AMOSTRA 1.0
#define MAX_INTERNAS 100000

static const int TAMANHOS[] = {100, 250, 500, 1000, 2000, 3000, 4000, 5000};
#define N_TAMANHOS ((int)(sizeof(TAMANHOS) / sizeof(TAMANHOS[0])))
#define MAX_PONTOS (N_TAMANHOS + 1)

/* ---------------------------------------------------------------------- */
/* Contexto de um subconjunto                                              */
/* ---------------------------------------------------------------------- */

typedef struct
{
    int n, m;
    int *U, *V, *P;
    Grafo g_lista;  /* estruturas já construídas, usadas pelos algoritmos */
    Grafo g_matriz;
    const ListaAdj *l;
    const MatrizAdj *mz;
    SCC *scc;       /* entrada da análise de armadilhas */
} Contexto;

/* Funções de complexidade teórica, avaliadas em (V, E). */
typedef enum
{
    F_V_MAIS_E,   /* V + E */
    F_V2,         /* V^2 */
    F_V2_MAIS_E,  /* V^2 + E */
    F_VE_LOGV,    /* (V + E) log V */
    F_E_LOGE,     /* E log E */
    F_V_VEZES_E   /* V * E (pior caso do Bellman-Ford) */
} Complexidade;

typedef struct
{
    const char *nome;
    const char *estrutura;
    Complexidade comp;
    void *(*executar)(Contexto *c);
    void (*liberar)(void *r);
    size_t (*memoria)(const Contexto *c);
} Algoritmo;

static const char *texto_complexidade(Complexidade f)
{
    switch (f)
    {
    case F_V_MAIS_E: return "O(V+E)";
    case F_V2: return "O(V^2)";
    case F_V2_MAIS_E: return "O(V^2+E)";
    case F_VE_LOGV: return "O((V+E)logV)";
    case F_E_LOGE: return "O(E logE)";
    case F_V_VEZES_E: return "O(V*E)";
    }
    return "?";
}

static double avaliar_complexidade(Complexidade f, int n, int m)
{
    double v = n, e = m;
    double logv = n > 1 ? log2(v) : 1.0;
    double loge = m > 1 ? log2(e) : 1.0;
    switch (f)
    {
    case F_V_MAIS_E: return v + e;
    case F_V2: return v * v;
    case F_V2_MAIS_E: return v * v + e;
    case F_VE_LOGV: return (v + e) * logv;
    case F_E_LOGE: return e * loge;
    case F_V_VEZES_E: return v * e;
    }
    return 1.0;
}

/* ---------------------------------------------------------------------- */
/* Execução de cada algoritmo (retorna o resultado a liberar)              */
/* ---------------------------------------------------------------------- */

static void *construir(Contexto *c, Representacao repr)
{
    Grafo *g = malloc(sizeof(Grafo));
    if (!g || grafo_iniciar(g, c->n, repr) != 0)
    {
        free(g);
        return NULL;
    }
    for (int i = 0; i < c->m; i++)
        grafo_adicionar_aresta_peso(g, c->U[i], c->V[i], c->P[i]);
    return g;
}
static void *exec_construir_lista(Contexto *c) { return construir(c, REPR_LISTA); }
static void *exec_construir_matriz(Contexto *c) { return construir(c, REPR_MATRIZ); }
static void lib_grafo(void *r)
{
    if (!r) return;
    grafo_liberar((Grafo *)r);
    free(r);
}

static void *exec_tarjan(Contexto *c) { return scc_tarjan(c->l); }
static void lib_scc(void *r) { scc_liberar((SCC *)r); }

static void *exec_armadilhas(Contexto *c) { return armadilha_analisar(c->l, c->scc); }
static void lib_armadilhas(void *r) { armadilha_liberar((AnaliseArmadilhas *)r); }

static void *dijkstra_projeto(const Grafo *g, int n)
{
    Dijkstra *d = dijkstra_iniciar(n, 0);
    if (d)
        dijkstra_executar(d, g);
    return d;
}
static void *exec_dijkstra_lista(Contexto *c) { return dijkstra_projeto(&c->g_lista, c->n); }
static void *exec_dijkstra_matriz(Contexto *c) { return dijkstra_projeto(&c->g_matriz, c->n); }
static void lib_dijkstra(void *r) { dijkstra_liberar((Dijkstra *)r); }

static void *exec_dijkstra_heap(Contexto *c) { return dijkstra_lista_heap(c->l, 0); }
static void *exec_bellman_ford(Contexto *c) { return bellman_ford_lista(c->l, 0); }
static void lib_caminho(void *r) { caminho_liberar((ResultadoCaminho *)r); }

static void *exec_kruskal(Contexto *c) { return kruskal_lista(c->l); }
static void *exec_prim_heap(Contexto *c) { return prim_lista_heap(c->l, 0); }
static void *exec_prim_matriz(Contexto *c) { return prim_matriz(c->mz, 0); }
static void lib_agm(void *r) { agm_liberar((ResultadoAGM *)r); }

/* Memória (bytes) usada por cada algoritmo no subconjunto. */
static size_t mem_lista(const Contexto *c) { return lista_memoria(c->l); }
static size_t mem_matriz(const Contexto *c) { return matriz_memoria(c->mz); }
static size_t mem_tarjan(const Contexto *c) { return scc_memoria(c->n, c->scc->n_comp); }
static size_t mem_armadilhas(const Contexto *c) { return armadilha_memoria(c->scc->n_comp); }
static size_t mem_dijkstra(const Contexto *c) { return dijkstra_memoria(c->n); }
static size_t mem_dijkstra_heap(const Contexto *c) { return dijkstra_heap_memoria(c->n); }
static size_t mem_bellman_ford(const Contexto *c) { return bellman_ford_memoria(c->n); }
static size_t mem_kruskal(const Contexto *c) { return kruskal_memoria(c->n, c->m); }
static size_t mem_prim_heap(const Contexto *c) { return prim_heap_memoria(c->n); }
static size_t mem_prim_matriz(const Contexto *c) { return prim_matriz_memoria(c->n); }

static const Algoritmo ALGORITMOS[] = {
    {"Construcao", "lista", F_V_MAIS_E, exec_construir_lista, lib_grafo, mem_lista},
    {"Construcao", "matriz", F_V2, exec_construir_matriz, lib_grafo, mem_matriz},
    {"Tarjan (CFCs)", "lista", F_V_MAIS_E, exec_tarjan, lib_scc, mem_tarjan},
    {"Armadilhas", "lista", F_V_MAIS_E, exec_armadilhas, lib_armadilhas, mem_armadilhas},
    {"Dijkstra (selecao linear)", "lista", F_V2_MAIS_E, exec_dijkstra_lista, lib_dijkstra, mem_dijkstra},
    {"Dijkstra (selecao linear)", "matriz", F_V2, exec_dijkstra_matriz, lib_dijkstra, mem_dijkstra},
    {"Dijkstra (min-heap)", "lista", F_VE_LOGV, exec_dijkstra_heap, lib_caminho, mem_dijkstra_heap},
    {"Bellman-Ford", "lista", F_V_VEZES_E, exec_bellman_ford, lib_caminho, mem_bellman_ford},
    {"Kruskal (union-find)", "lista", F_E_LOGE, exec_kruskal, lib_agm, mem_kruskal},
    {"Prim (min-heap)", "lista", F_VE_LOGV, exec_prim_heap, lib_agm, mem_prim_heap},
    {"Prim (varredura)", "matriz", F_V2, exec_prim_matriz, lib_agm, mem_prim_matriz},
};
#define N_ALGORITMOS ((int)(sizeof(ALGORITMOS) / sizeof(ALGORITMOS[0])))

/* ---------------------------------------------------------------------- */
/* Medição                                                                 */
/* ---------------------------------------------------------------------- */

typedef struct
{
    double mediana, p25, p75, media, dp, minimo;
} Medida;

/* Mede uma execução: o cronômetro cobre só a chamada; a liberação fica fora. */
static double medir_uma(const Algoritmo *a, Contexto *c, int *ok)
{
    Cronometro t;
    cronometro_iniciar(&t);
    void *r = a->executar(c);
    double ms = cronometro_ms(&t);
    if (!r)
        *ok = 0;
    a->liberar(r);
    return ms;
}

/* Aquecimento (descartado) e calibração: quantas execuções somar em cada
 * amostra para acumular pelo menos MS_MIN_AMOSTRA. Retorna 0 em erro. */
static int calibrar(const Algoritmo *a, Contexto *c)
{
    int ok = 1;
    double aquecimento = medir_uma(a, c, &ok);
    if (!ok)
        return 0;
    if (aquecimento >= MS_MIN_AMOSTRA)
        return 1;
    double estimado = aquecimento > 1e-6 ? MS_MIN_AMOSTRA / aquecimento : MAX_INTERNAS;
    int internas = (int)ceil(estimado);
    if (internas > MAX_INTERNAS) internas = MAX_INTERNAS;
    return internas < 1 ? 1 : internas;
}

/* Uma amostra: tempo médio por execução em 'internas' execuções. */
static double amostrar(const Algoritmo *a, Contexto *c, int internas, int *ok)
{
    double total = 0.0;
    for (int i = 0; i < internas; i++)
        total += medir_uma(a, c, ok);
    return total / internas;
}

static int cmp_double(const void *x, const void *y)
{
    double a = *(const double *)x, b = *(const double *)y;
    return (a > b) - (a < b);
}

/* Percentil (0..1) de um vetor ordenado, com interpolação linear. */
static double percentil(const double *ord, int n, double q)
{
    double pos = q * (n - 1);
    int i = (int)pos;
    double f = pos - i;
    return (i + 1 < n) ? ord[i] * (1 - f) + ord[i + 1] * f : ord[n - 1];
}

static Medida estatisticas(const double *amostras, int n)
{
    Medida md;
    double *ord = malloc((size_t)n * sizeof(double));
    double soma = 0.0;
    for (int i = 0; i < n; i++)
    {
        soma += amostras[i];
        if (ord) ord[i] = amostras[i];
    }
    md.media = soma / n;
    double var = 0.0;
    for (int i = 0; i < n; i++)
        var += (amostras[i] - md.media) * (amostras[i] - md.media);
    md.dp = n > 1 ? sqrt(var / (n - 1)) : 0.0;
    if (ord)
    {
        qsort(ord, (size_t)n, sizeof(double), cmp_double);
        md.mediana = percentil(ord, n, 0.50);
        md.p25 = percentil(ord, n, 0.25);
        md.p75 = percentil(ord, n, 0.75);
        md.minimo = ord[0];
        free(ord);
    }
    else
    {
        md.mediana = md.p25 = md.p75 = md.minimo = md.media;
    }
    return md;
}

/* ---------------------------------------------------------------------- */
/* Subconjunto por BFS                                                     */
/* ---------------------------------------------------------------------- */

/* Ordem de descoberta da BFS (ignorando o sentido das vias) a partir da
 * semente; ao esgotar a componente, continua do menor vértice não visitado. */
static int *ordem_bfs(int n, int m, const int *U, const int *V, int semente)
{
    int *grau = calloc((size_t)n + 1, sizeof(int));
    int *viz = malloc((size_t)(2 * (size_t)m + 1) * sizeof(int));
    int *ordem = malloc((size_t)n * sizeof(int));
    char *visto = calloc((size_t)n, 1);
    if (!grau || !viz || !ordem || !visto)
    {
        free(grau); free(viz); free(ordem); free(visto);
        return NULL;
    }
    for (int i = 0; i < m; i++)
    {
        grau[U[i] + 1]++;
        grau[V[i] + 1]++;
    }
    for (int v = 0; v < n; v++)
        grau[v + 1] += grau[v];
    int *pos = malloc((size_t)n * sizeof(int));
    if (!pos)
    {
        free(grau); free(viz); free(ordem); free(visto);
        return NULL;
    }
    memcpy(pos, grau, (size_t)n * sizeof(int));
    for (int i = 0; i < m; i++)
    {
        viz[pos[U[i]]++] = V[i];
        viz[pos[V[i]]++] = U[i];
    }
    free(pos);

    int cab = 0, cauda = 0, proximo_livre = 0;
    int inicio = (semente >= 0 && semente < n) ? semente : 0;
    visto[inicio] = 1;
    ordem[cauda++] = inicio;
    while (cauda < n)
    {
        if (cab == cauda)
        {
            while (visto[proximo_livre]) proximo_livre++;
            visto[proximo_livre] = 1;
            ordem[cauda++] = proximo_livre;
        }
        int u = ordem[cab++];
        for (int k = grau[u]; k < grau[u + 1]; k++)
        {
            int w = viz[k];
            if (!visto[w])
            {
                visto[w] = 1;
                ordem[cauda++] = w;
            }
        }
    }
    free(grau); free(viz); free(visto);
    return ordem;
}

/* Monta o subgrafo induzido pelos N primeiros vértices da ordem BFS. O
 * vértice 0 do subgrafo é a semente (origem do Dijkstra/Bellman-Ford). */
static int montar_subconjunto(int n_total, int m_total, const int *U, const int *V,
                              const int *P, const int *ordem, int N, Contexto *c)
{
    int *novo = malloc((size_t)n_total * sizeof(int));
    if (!novo) return 1;
    for (int v = 0; v < n_total; v++) novo[v] = -1;
    for (int i = 0; i < N; i++) novo[ordem[i]] = i;

    int m = 0;
    for (int i = 0; i < m_total; i++)
        if (novo[U[i]] >= 0 && novo[V[i]] >= 0) m++;

    memset(c, 0, sizeof(*c));
    c->n = N;
    c->m = m;
    c->U = malloc((size_t)(m > 0 ? m : 1) * sizeof(int));
    c->V = malloc((size_t)(m > 0 ? m : 1) * sizeof(int));
    c->P = malloc((size_t)(m > 0 ? m : 1) * sizeof(int));
    if (!c->U || !c->V || !c->P)
    {
        free(novo);
        return 1;
    }
    int k = 0;
    for (int i = 0; i < m_total; i++)
        if (novo[U[i]] >= 0 && novo[V[i]] >= 0)
        {
            c->U[k] = novo[U[i]];
            c->V[k] = novo[V[i]];
            c->P[k] = P[i];
            k++;
        }
    free(novo);

    Grafo *gl = construir(c, REPR_LISTA);
    Grafo *gm = construir(c, REPR_MATRIZ);
    if (!gl || !gm)
    {
        lib_grafo(gl);
        lib_grafo(gm);
        return 1;
    }
    c->g_lista = *gl;
    c->g_matriz = *gm;
    free(gl);
    free(gm);
    c->l = (const ListaAdj *)c->g_lista.dados;
    c->mz = (const MatrizAdj *)c->g_matriz.dados;
    c->scc = scc_tarjan(c->l);
    return c->scc ? 0 : 1;
}

static void liberar_subconjunto(Contexto *c)
{
    scc_liberar(c->scc);
    grafo_liberar(&c->g_lista);
    grafo_liberar(&c->g_matriz);
    free(c->U);
    free(c->V);
    free(c->P);
}

/* Inclinação da reta de mínimos quadrados de log(y) x log(x). */
static double expoente(const double *x, const double *y, int k)
{
    double sx = 0, sy = 0, sxx = 0, sxy = 0;
    int usados = 0;
    for (int i = 0; i < k; i++)
    {
        if (x[i] <= 0 || y[i] <= 0) continue;
        double lx = log(x[i]), ly = log(y[i]);
        sx += lx; sy += ly; sxx += lx * lx; sxy += lx * ly;
        usados++;
    }
    double den = usados * sxx - sx * sx;
    return (usados >= 2 && den != 0) ? (usados * sxy - sx * sy) / den : NAN;
}

/* ---------------------------------------------------------------------- */

int main(int argc, char **argv)
{
    if (argc < 2 || argc > 4)
    {
        fprintf(stderr, "uso: %s <grafo_valorado.txt> [repeticoes] [vertice_semente]\n",
                argv[0]);
        return 2;
    }
    int repeticoes = argc >= 3 ? atoi(argv[2]) : 30;
    int semente = argc >= 4 ? atoi(argv[3]) : 5598;
    if (repeticoes < 1)
    {
        fprintf(stderr, "erro: repeticoes deve ser >= 1\n");
        return 2;
    }

    int n_total, m_total, *U, *V, *P;
    if (io_ler_arestas_valoradas(argv[1], &n_total, &m_total, &U, &V, &P) != 0)
        return 2;
    if (io_validar_vertices(U, V, m_total, n_total) != 0 ||
        io_validar_pesos(P, m_total) != 0)
    {
        free(U); free(V); free(P);
        return 2;
    }
    if (semente < 0 || semente >= n_total)
        semente = 0;

    int *ordem = ordem_bfs(n_total, m_total, U, V, semente);
    if (!ordem)
    {
        fprintf(stderr, "erro: memoria insuficiente na BFS\n");
        free(U); free(V); free(P);
        return 1;
    }

    int tamanhos[MAX_PONTOS], n_pontos = 0;
    for (int i = 0; i < N_TAMANHOS; i++)
        if (TAMANHOS[i] < n_total)
            tamanhos[n_pontos++] = TAMANHOS[i];
    tamanhos[n_pontos++] = n_total;

    printf("Testes de escalabilidade — %s\n", argv[1]);
    printf("Grafo completo: V=%d E=%d | subconjuntos por BFS a partir do vertice %d\n",
           n_total, m_total, semente);
    printf("Protocolo: %d rodadas intercaladas (todos os N e algoritmos em cada rodada),\n"
           "           1 aquecimento descartado, cada amostra com execucoes somadas ate "
           ">= %.0f ms;\n           cronometro so na chamada; estatistica: mediana e "
           "quartis.\n",
           repeticoes, MS_MIN_AMOSTRA);

    double xs[MAX_PONTOS];
    double tempos[N_ALGORITMOS][MAX_PONTOS];
    int ns[MAX_PONTOS], es[MAX_PONTOS];
    int internas[N_ALGORITMOS][MAX_PONTOS];
    Contexto ctx[MAX_PONTOS];
    int montados = 0;
    int status = 0;
    double *amostras = malloc((size_t)N_ALGORITMOS * MAX_PONTOS * (size_t)repeticoes *
                              sizeof(double));
    if (!amostras)
        status = 1;
#define AMOSTRA(a, p, r) amostras[(((size_t)(a) * MAX_PONTOS) + (size_t)(p)) * (size_t)repeticoes + (size_t)(r)]

    /* 1) monta todos os subconjuntos e calibra cada (algoritmo, N) */
    for (int p = 0; p < n_pontos && status == 0; p++)
    {
        if (montar_subconjunto(n_total, m_total, U, V, P, ordem, tamanhos[p], &ctx[p]) != 0)
        {
            fprintf(stderr, "erro: falha ao montar o subconjunto N=%d\n", tamanhos[p]);
            status = 1;
            break;
        }
        montados++;
        ns[p] = ctx[p].n;
        es[p] = ctx[p].m;
        xs[p] = ctx[p].n;
        for (int a = 0; a < N_ALGORITMOS && status == 0; a++)
        {
            internas[a][p] = calibrar(&ALGORITMOS[a], &ctx[p]);
            if (internas[a][p] == 0)
            {
                fprintf(stderr, "erro: %s falhou em N=%d\n", ALGORITMOS[a].nome, ns[p]);
                status = 1;
            }
        }
    }

    /* 2) rodadas intercaladas */
    for (int r = 0; r < repeticoes && status == 0; r++)
    {
        for (int p = 0; p < n_pontos && status == 0; p++)
            for (int a = 0; a < N_ALGORITMOS && status == 0; a++)
            {
                int ok = 1;
                AMOSTRA(a, p, r) = amostrar(&ALGORITMOS[a], &ctx[p], internas[a][p], &ok);
                if (!ok)
                    status = 1;
            }
        fprintf(stderr, "\rrodada %d/%d", r + 1, repeticoes);
    }
    fprintf(stderr, "\n");

    /* 3) estatísticas, console e CSV */
    FILE *csv = NULL;
    if (status == 0)
    {
        csv = fopen(ARQ_CSV, "w");
        if (!csv)
            fprintf(stderr, "aviso: nao foi possivel gravar %s\n", ARQ_CSV);
        else
            fprintf(csv, "N,E,algoritmo,estrutura,complexidade,repeticoes,"
                         "execucoes_por_amostra,ms_mediana,ms_p25,ms_p75,"
                         "ms_media,ms_dp,ms_min,memoria_bytes\n");
    }
    for (int p = 0; p < n_pontos && status == 0; p++)
    {
        Contexto *c = &ctx[p];
        ResultadoCaminho *alc = dijkstra_lista_heap(c->l, 0);
        printf("\n=== N = %d vertices | E = %d arestas | CFCs = %d | alcancaveis da origem: %d ===\n",
               c->n, c->m, c->scc->n_comp, alc ? alc->alcancaveis : -1);
        caminho_liberar(alc);
        printf("%-27s %-7s %-13s %14s %25s %16s\n", "algoritmo", "estrut.",
               "complexidade", "mediana (ms)", "P25 - P75 (ms)", "memoria (bytes)");
        for (int a = 0; a < N_ALGORITMOS; a++)
        {
            const Algoritmo *alg = &ALGORITMOS[a];
            Medida md = estatisticas(&AMOSTRA(a, p, 0), repeticoes);
            size_t mem = alg->memoria(c);
            tempos[a][p] = md.mediana;
            printf("%-27s %-7s %-13s %14.6f %12.6f - %10.6f %16zu\n", alg->nome,
                   alg->estrutura, texto_complexidade(alg->comp), md.mediana,
                   md.p25, md.p75, mem);
            if (csv)
                fprintf(csv, "%d,%d,%s,%s,%s,%d,%d,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%zu\n",
                        c->n, c->m, alg->nome, alg->estrutura,
                        texto_complexidade(alg->comp), repeticoes, internas[a][p],
                        md.mediana, md.p25, md.p75, md.media, md.dp, md.minimo, mem);
        }
    }
    for (int p = 0; p < montados; p++)
        liberar_subconjunto(&ctx[p]);
    free(amostras);
#undef AMOSTRA

    if (status == 0)
    {
        /* Verificação assintótica: expoente empírico em N (a partir de
         * N = 500, onde o custo fixo deixa de dominar) e razão t/f(N)
         * normalizada pelo grafo inteiro (valores próximos de 1 indicam que
         * o crescimento segue a complexidade teórica). */
        int ini = 0;
        while (ini < n_pontos && ns[ini] < 500) ini++;
        printf("\n=== Verificacao assintotica (N >= 500) ===\n");
        printf("expoente empirico: inclinacao de log(tempo) x log(N); "
               "E/V do recorte ~ %.2f\n", (double)es[n_pontos - 1] / ns[n_pontos - 1]);
        printf("razao: [t/f(N)] / [t/f(N_total)] (constante ~1 => segue a complexidade)\n");
        printf("%-27s %-7s %-13s %9s", "algoritmo", "estrut.", "complexidade", "expoente");
        for (int p = ini; p < n_pontos; p++)
            printf(" %7d", ns[p]);
        printf("\n");
        for (int a = 0; a < N_ALGORITMOS; a++)
        {
            const Algoritmo *alg = &ALGORITMOS[a];
            double ex = expoente(xs + ini, tempos[a] + ini, n_pontos - ini);
            printf("%-27s %-7s %-13s %9.2f", alg->nome, alg->estrutura,
                   texto_complexidade(alg->comp), ex);
            int u = n_pontos - 1;
            double ref = tempos[a][u] / avaliar_complexidade(alg->comp, ns[u], es[u]);
            for (int p = ini; p < n_pontos; p++)
            {
                double r = tempos[a][p] / avaliar_complexidade(alg->comp, ns[p], es[p]);
                printf(" %7.2f", ref > 0 ? r / ref : 0.0);
            }
            printf("\n");
        }
        if (csv)
            printf("\nResultados registrados em %s\n", ARQ_CSV);
    }

    if (csv)
        fclose(csv);
    free(ordem);
    free(U);
    free(V);
    free(P);
    return status;
}

#include "agm.h"

#include <math.h>
#include <stdlib.h>

static int cmp_aresta_agm(const void *a, const void *b) {
    double pa = ((const ArestaAGM *)a)->peso;
    double pb = ((const ArestaAGM *)b)->peso;
    return (pa > pb) - (pa < pb);
}

static int uf_find(int *pai, int x) {
    while (pai[x] != x) {
        pai[x] = pai[pai[x]];
        x = pai[x];
    }
    return x;
}

static int uf_union(int *pai, int *rank, int a, int b) {
    int ra = uf_find(pai, a);
    int rb = uf_find(pai, b);
    if (ra == rb) return 0;
    if (rank[ra] < rank[rb]) {
        pai[ra] = rb;
    } else if (rank[ra] > rank[rb]) {
        pai[rb] = ra;
    } else {
        pai[rb] = ra;
        rank[ra]++;
    }
    return 1;
}

ResultadoAGM *kruskal_lista(const ListaAdj *l) {
    if (!l || l->n <= 0) return NULL;

    size_t total_arestas = 0;
    for (int u = 0; u < l->n; u++)
        for (const NoViz *p = lista_vizinhos(l, u); p; p = p->prox)
            if (u != p->v) total_arestas++;

    ArestaAGM *todas = malloc((total_arestas > 0 ? total_arestas : 1) * sizeof(ArestaAGM));
    int *pai = malloc((size_t)l->n * sizeof(int));
    int *rank = calloc((size_t)l->n, sizeof(int));
    ResultadoAGM *r = malloc(sizeof(ResultadoAGM));
    if (!todas || !pai || !rank || !r) {
        free(todas); free(pai); free(rank); free(r);
        return NULL;
    }

    r->n = l->n;
    r->arestas_agm = 0;
    r->componentes_conexas = l->n;
    r->custo_total = 0.0;
    r->arestas = malloc((size_t)(l->n > 1 ? l->n - 1 : 1) * sizeof(ArestaAGM));
    if (!r->arestas) {
        free(todas); free(pai); free(rank); free(r);
        return NULL;
    }

    size_t k = 0;
    for (int u = 0; u < l->n; u++) {
        pai[u] = u;
        for (const NoViz *p = lista_vizinhos(l, u); p; p = p->prox) {
            if (u != p->v) {
                todas[k].u = u;
                todas[k].v = p->v;
                todas[k].peso = p->peso;
                k++;
            }
        }
    }

    qsort(todas, k, sizeof(ArestaAGM), cmp_aresta_agm);

    for (size_t i = 0; i < k && r->arestas_agm < l->n - 1; i++) {
        if (uf_union(pai, rank, todas[i].u, todas[i].v)) {
            r->arestas[r->arestas_agm++] = todas[i];
            r->custo_total += todas[i].peso;
            r->componentes_conexas--;
        }
    }

    free(todas);
    free(pai);
    free(rank);
    return r;
}

typedef struct {
    int v;
    double chave;
} NoHeapPrim;

typedef struct {
    NoHeapPrim *dados;
    int *pos;
    int tam;
} MinHeapPrim;

static MinHeapPrim *prim_heap_criar(int n) {
    MinHeapPrim *h = malloc(sizeof(MinHeapPrim));
    if (!h) return NULL;
    h->dados = malloc((size_t)n * sizeof(NoHeapPrim));
    h->pos = malloc((size_t)n * sizeof(int));
    if (!h->dados || !h->pos) {
        free(h->dados);
        free(h->pos);
        free(h);
        return NULL;
    }
    h->tam = 0;
    for (int i = 0; i < n; i++) h->pos[i] = -1;
    return h;
}

static void prim_heap_trocar(MinHeapPrim *h, int i, int j) {
    NoHeapPrim tmp = h->dados[i];
    h->dados[i] = h->dados[j];
    h->dados[j] = tmp;
    h->pos[h->dados[i].v] = i;
    h->pos[h->dados[j].v] = j;
}

static void prim_heap_subir(MinHeapPrim *h, int i) {
    while (i > 0) {
        int p = (i - 1) / 2;
        if (h->dados[i].chave < h->dados[p].chave) {
            prim_heap_trocar(h, i, p);
            i = p;
        } else break;
    }
}

static void prim_heap_descer(MinHeapPrim *h, int i) {
    for (;;) {
        int menor = i, esq = 2 * i + 1, dir = 2 * i + 2;
        if (esq < h->tam && h->dados[esq].chave < h->dados[menor].chave) menor = esq;
        if (dir < h->tam && h->dados[dir].chave < h->dados[menor].chave) menor = dir;
        if (menor != i) {
            prim_heap_trocar(h, i, menor);
            i = menor;
        } else break;
    }
}

static void prim_heap_inserir_ou_diminuir(MinHeapPrim *h, int v, double chave) {
    int idx = h->pos[v];
    if (idx < 0) {
        idx = h->tam++;
        h->dados[idx].v = v;
        h->dados[idx].chave = chave;
        h->pos[v] = idx;
        prim_heap_subir(h, idx);
    } else if (chave < h->dados[idx].chave) {
        h->dados[idx].chave = chave;
        prim_heap_subir(h, idx);
    }
}

static NoHeapPrim prim_heap_extrair_min(MinHeapPrim *h) {
    NoHeapPrim topo = h->dados[0];
    h->pos[topo.v] = -1;
    h->tam--;
    if (h->tam > 0) {
        h->dados[0] = h->dados[h->tam];
        h->pos[h->dados[0].v] = 0;
        prim_heap_descer(h, 0);
    }
    return topo;
}

/* Constrói lista simetrizada (não-direcionada) para executar Prim */
static ListaAdj *simetrizar_lista(const ListaAdj *l) {
    ListaAdj *sim = lista_criar(l->n);
    if (!sim) return NULL;
    for (int u = 0; u < l->n; u++) {
        for (const NoViz *p = lista_vizinhos(l, u); p; p = p->prox) {
            if (u == p->v) continue;
            if (lista_inserir_ponderada(sim, u, p->v, p->peso) != 0 ||
                lista_inserir_ponderada(sim, p->v, u, p->peso) != 0) {
                lista_liberar(sim);
                return NULL;
            }
        }
    }
    return sim;
}

ResultadoAGM *prim_lista_heap(const ListaAdj *l, int raiz) {
    if (!l || l->n <= 0 || raiz < 0 || raiz >= l->n) return NULL;

    ListaAdj *sim = simetrizar_lista(l);
    if (!sim) return NULL;

    double *chave = malloc((size_t)l->n * sizeof(double));
    int *pai = malloc((size_t)l->n * sizeof(int));
    char *na_agm = calloc((size_t)l->n, sizeof(char));
    MinHeapPrim *h = prim_heap_criar(l->n);
    ResultadoAGM *r = malloc(sizeof(ResultadoAGM));
    if (!chave || !pai || !na_agm || !h || !r) {
        free(chave); free(pai); free(na_agm);
        if (h) { free(h->dados); free(h->pos); free(h); }
        free(r);
        lista_liberar(sim);
        return NULL;
    }

    r->n = l->n;
    r->arestas_agm = 0;
    r->componentes_conexas = 0;
    r->custo_total = 0.0;
    r->arestas = malloc((size_t)(l->n > 1 ? l->n - 1 : 1) * sizeof(ArestaAGM));
    if (!r->arestas) {
        free(chave); free(pai); free(na_agm);
        free(h->dados); free(h->pos); free(h);
        free(r);
        lista_liberar(sim);
        return NULL;
    }

    for (int i = 0; i < l->n; i++) {
        chave[i] = INFINITY;
        pai[i] = -1;
    }

    /* Inicia pela raiz informada e cobre eventuais componentes desconexas */
    for (int passo = 0; passo < l->n; passo++) {
        int inicio = (passo == 0) ? raiz : passo - 1;
        if (na_agm[inicio]) continue;

        r->componentes_conexas++;
        chave[inicio] = 0.0;
        prim_heap_inserir_ou_diminuir(h, inicio, 0.0);

        while (h->tam > 0) {
            NoHeapPrim min_no = prim_heap_extrair_min(h);
            int u = min_no.v;
            if (na_agm[u]) continue;
            na_agm[u] = 1;

            if (pai[u] >= 0) {
                r->arestas[r->arestas_agm].u = pai[u];
                r->arestas[r->arestas_agm].v = u;
                r->arestas[r->arestas_agm].peso = chave[u];
                r->arestas_agm++;
                r->custo_total += chave[u];
            }

            for (const NoViz *p = lista_vizinhos(sim, u); p; p = p->prox) {
                if (!na_agm[p->v] && p->peso < chave[p->v]) {
                    chave[p->v] = p->peso;
                    pai[p->v] = u;
                    prim_heap_inserir_ou_diminuir(h, p->v, p->peso);
                }
            }
        }
    }

    free(chave);
    free(pai);
    free(na_agm);
    free(h->dados);
    free(h->pos);
    free(h);
    lista_liberar(sim);
    return r;
}

ResultadoAGM *prim_matriz(const MatrizAdj *m, int raiz) {
    if (!m || m->n <= 0 || raiz < 0 || raiz >= m->n) return NULL;

    double *chave = malloc((size_t)m->n * sizeof(double));
    int *pai = malloc((size_t)m->n * sizeof(int));
    char *na_agm = calloc((size_t)m->n, sizeof(char));
    ResultadoAGM *r = malloc(sizeof(ResultadoAGM));
    if (!chave || !pai || !na_agm || !r) {
        free(chave); free(pai); free(na_agm); free(r);
        return NULL;
    }

    r->n = m->n;
    r->arestas_agm = 0;
    r->componentes_conexas = 0;
    r->custo_total = 0.0;
    r->arestas = malloc((size_t)(m->n > 1 ? m->n - 1 : 1) * sizeof(ArestaAGM));
    if (!r->arestas) {
        free(chave); free(pai); free(na_agm); free(r);
        return NULL;
    }

    for (int i = 0; i < m->n; i++) {
        chave[i] = INFINITY;
        pai[i] = -1;
    }

    for (int it = 0; it < m->n; it++) {
        int u = -1;
        double melhor = INFINITY;

        if (it == 0) {
            u = raiz;
            chave[u] = 0.0;
            r->componentes_conexas++;
        } else {
            for (int i = 0; i < m->n; i++) {
                if (!na_agm[i] && chave[i] < melhor) {
                    melhor = chave[i];
                    u = i;
                }
            }
            if (u < 0) {
                for (int i = 0; i < m->n; i++) {
                    if (!na_agm[i]) {
                        u = i;
                        chave[u] = 0.0;
                        r->componentes_conexas++;
                        break;
                    }
                }
            }
        }
        if (u < 0) break;
        na_agm[u] = 1;

        if (pai[u] >= 0) {
            r->arestas[r->arestas_agm].u = pai[u];
            r->arestas[r->arestas_agm].v = u;
            r->arestas[r->arestas_agm].peso = chave[u];
            r->arestas_agm++;
            r->custo_total += chave[u];
        }

        for (int v = 0; v < m->n; v++) {
            if (u == v || na_agm[v]) continue;
            double w = INFINITY;
            /* m->m[u][v] > 0 é o peso da aresta; 0 indica ausência */
            if (m->m[u][v] > 0 && m->m[u][v] < w) w = m->m[u][v];
            if (m->m[v][u] > 0 && m->m[v][u] < w) w = m->m[v][u];
            if (w < chave[v]) {
                chave[v] = w;
                pai[v] = u;
            }
        }
    }

    free(chave);
    free(pai);
    free(na_agm);
    return r;
}

void agm_liberar(ResultadoAGM *r) {
    if (!r) return;
    free(r->arestas);
    free(r);
}

size_t kruskal_memoria(int n, int m) {
    size_t vn = (size_t)n;
    size_t em = (size_t)(m > 0 ? m : 1);
    return sizeof(ResultadoAGM) + vn * sizeof(ArestaAGM)
         + em * sizeof(ArestaAGM) + 2 * vn * sizeof(int);
}

size_t prim_heap_memoria(int n) {
    size_t vn = (size_t)n;
    return sizeof(ResultadoAGM) + vn * sizeof(ArestaAGM)
         + vn * (sizeof(double) + sizeof(int) + sizeof(char))
         + sizeof(MinHeapPrim) + vn * (sizeof(NoHeapPrim) + sizeof(int));
}

size_t prim_matriz_memoria(int n) {
    size_t vn = (size_t)n;
    return sizeof(ResultadoAGM) + vn * sizeof(ArestaAGM)
         + vn * (sizeof(double) + sizeof(int) + sizeof(char));
}

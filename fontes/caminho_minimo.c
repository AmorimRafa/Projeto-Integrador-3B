#include "caminho_minimo.h"

#include <math.h>
#include <stdlib.h>

typedef struct {
    int v;
    double dist;
} NoHeap;

typedef struct {
    NoHeap *dados;
    int *pos;
    int tam;
} MinHeap;

static MinHeap *heap_criar(int n) {
    MinHeap *h = malloc(sizeof(MinHeap));
    if (!h) return NULL;
    h->dados = malloc((size_t)n * sizeof(NoHeap));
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

static void heap_trocar(MinHeap *h, int i, int j) {
    NoHeap tmp = h->dados[i];
    h->dados[i] = h->dados[j];
    h->dados[j] = tmp;
    h->pos[h->dados[i].v] = i;
    h->pos[h->dados[j].v] = j;
}

static void heap_subir(MinHeap *h, int i) {
    while (i > 0) {
        int p = (i - 1) / 2;
        if (h->dados[i].dist < h->dados[p].dist) {
            heap_trocar(h, i, p);
            i = p;
        } else {
            break;
        }
    }
}

static void heap_descer(MinHeap *h, int i) {
    for (;;) {
        int menor = i;
        int esq = 2 * i + 1;
        int dir = 2 * i + 2;
        if (esq < h->tam && h->dados[esq].dist < h->dados[menor].dist)
            menor = esq;
        if (dir < h->tam && h->dados[dir].dist < h->dados[menor].dist)
            menor = dir;
        if (menor != i) {
            heap_trocar(h, i, menor);
            i = menor;
        } else {
            break;
        }
    }
}

static void heap_inserir_ou_atualizar(MinHeap *h, int v, double dist) {
    int idx = h->pos[v];
    if (idx < 0) {
        idx = h->tam++;
        h->dados[idx].v = v;
        h->dados[idx].dist = dist;
        h->pos[v] = idx;
        heap_subir(h, idx);
    } else if (dist < h->dados[idx].dist) {
        h->dados[idx].dist = dist;
        heap_subir(h, idx);
    }
}

static NoHeap heap_extrair_min(MinHeap *h) {
    NoHeap raiz = h->dados[0];
    h->pos[raiz.v] = -1;
    h->tam--;
    if (h->tam > 0) {
        h->dados[0] = h->dados[h->tam];
        h->pos[h->dados[0].v] = 0;
        heap_descer(h, 0);
    }
    return raiz;
}

static void heap_liberar(MinHeap *h) {
    if (!h) return;
    free(h->dados);
    free(h->pos);
    free(h);
}

static ResultadoCaminho *resultado_criar(int n, int origem) {
    if (n <= 0 || origem < 0 || origem >= n) return NULL;
    ResultadoCaminho *r = malloc(sizeof(ResultadoCaminho));
    if (!r) return NULL;
    r->n = n;
    r->origem = origem;
    r->ciclo_negativo = 0;
    r->alcancaveis = 0;
    r->dist = malloc((size_t)n * sizeof(double));
    r->pai = malloc((size_t)n * sizeof(int));
    if (!r->dist || !r->pai) {
        free(r->dist);
        free(r->pai);
        free(r);
        return NULL;
    }
    for (int i = 0; i < n; i++) {
        r->dist[i] = INFINITY;
        r->pai[i] = -1;
    }
    r->dist[origem] = 0.0;
    return r;
}

ResultadoCaminho *dijkstra_lista_heap(const ListaAdj *l, int origem) {
    if (!l) return NULL;
    ResultadoCaminho *r = resultado_criar(l->n, origem);
    if (!r) return NULL;

    MinHeap *h = heap_criar(l->n);
    if (!h) {
        caminho_liberar(r);
        return NULL;
    }

    heap_inserir_ou_atualizar(h, origem, 0.0);

    while (h->tam > 0) {
        NoHeap atual = heap_extrair_min(h);
        int u = atual.v;
        if (atual.dist > r->dist[u]) continue;

        for (const NoViz *p = lista_vizinhos(l, u); p; p = p->prox) {
            if (p->peso < 0.0) continue; /* Dijkstra exige pesos não negativos */
            double nd = r->dist[u] + p->peso;
            if (nd < r->dist[p->v]) {
                r->dist[p->v] = nd;
                r->pai[p->v] = u;
                heap_inserir_ou_atualizar(h, p->v, nd);
            }
        }
    }

    for (int i = 0; i < l->n; i++)
        if (isfinite(r->dist[i])) r->alcancaveis++;

    heap_liberar(h);
    return r;
}

ResultadoCaminho *dijkstra_lista_vetor(const ListaAdj *l, int origem) {
    if (!l) return NULL;
    ResultadoCaminho *r = resultado_criar(l->n, origem);
    if (!r) return NULL;

    char *fechado = calloc((size_t)l->n, sizeof(char));
    if (!fechado) {
        caminho_liberar(r);
        return NULL;
    }

    for (int it = 0; it < l->n; it++) {
        int u = -1;
        double melhor = INFINITY;
        for (int i = 0; i < l->n; i++) {
            if (!fechado[i] && r->dist[i] < melhor) {
                melhor = r->dist[i];
                u = i;
            }
        }
        if (u < 0) break;
        fechado[u] = 1;

        for (const NoViz *p = lista_vizinhos(l, u); p; p = p->prox) {
            if (p->peso < 0.0) continue;
            double nd = r->dist[u] + p->peso;
            if (!fechado[p->v] && nd < r->dist[p->v]) {
                r->dist[p->v] = nd;
                r->pai[p->v] = u;
            }
        }
    }

    for (int i = 0; i < l->n; i++)
        if (isfinite(r->dist[i])) r->alcancaveis++;

    free(fechado);
    return r;
}

ResultadoCaminho *dijkstra_matriz(const MatrizAdj *m, int origem) {
    if (!m) return NULL;
    ResultadoCaminho *r = resultado_criar(m->n, origem);
    if (!r) return NULL;

    char *fechado = calloc((size_t)m->n, sizeof(char));
    if (!fechado) {
        caminho_liberar(r);
        return NULL;
    }

    for (int it = 0; it < m->n; it++) {
        int u = -1;
        double melhor = INFINITY;
        for (int i = 0; i < m->n; i++) {
            if (!fechado[i] && r->dist[i] < melhor) {
                melhor = r->dist[i];
                u = i;
            }
        }
        if (u < 0) break;
        fechado[u] = 1;

        for (int v = 0; v < m->n; v++) {
            /* m->m[u][v] > 0 é o peso da aresta; 0 indica ausência */
            if (m->m[u][v] > 0 && !fechado[v]) {
                double nd = r->dist[u] + m->m[u][v];
                if (nd < r->dist[v]) {
                    r->dist[v] = nd;
                    r->pai[v] = u;
                }
            }
        }
    }

    for (int i = 0; i < m->n; i++)
        if (isfinite(r->dist[i])) r->alcancaveis++;

    free(fechado);
    return r;
}

ResultadoCaminho *bellman_ford_lista(const ListaAdj *l, int origem) {
    if (!l) return NULL;
    ResultadoCaminho *r = resultado_criar(l->n, origem);
    if (!r) return NULL;

    /* Até V - 1 passadas com parada antecipada quando não há relaxamentos */
    for (int it = 0; it < l->n - 1; it++) {
        int houve_melhora = 0;
        for (int u = 0; u < l->n; u++) {
            if (!isfinite(r->dist[u])) continue;
            for (const NoViz *p = lista_vizinhos(l, u); p; p = p->prox) {
                double nd = r->dist[u] + p->peso;
                if (nd < r->dist[p->v]) {
                    r->dist[p->v] = nd;
                    r->pai[p->v] = u;
                    houve_melhora = 1;
                }
            }
        }
        if (!houve_melhora) break;
    }

    /* V-ésima passada para verificar ciclo negativo alcançável */
    for (int u = 0; u < l->n && !r->ciclo_negativo; u++) {
        if (!isfinite(r->dist[u])) continue;
        for (const NoViz *p = lista_vizinhos(l, u); p; p = p->prox) {
            if (r->dist[u] + p->peso < r->dist[p->v]) {
                r->ciclo_negativo = 1;
                break;
            }
        }
    }

    for (int i = 0; i < l->n; i++)
        if (isfinite(r->dist[i])) r->alcancaveis++;

    return r;
}

int caminho_reconstruir(const ResultadoCaminho *r, int destino, int *caminho, int max_tam) {
    if (!r || !caminho || max_tam <= 0 || destino < 0 || destino >= r->n)
        return 0;
    if (!isfinite(r->dist[destino]))
        return 0;

    int k = 0;
    int atual = destino;
    while (atual >= 0 && k < r->n) {
        if (k < max_tam) caminho[k] = atual;
        k++;
        if (atual == r->origem) break;
        atual = r->pai[atual];
    }
    if (k > max_tam) return 0;

    for (int i = 0; i < k / 2; i++) {
        int tmp = caminho[i];
        caminho[i] = caminho[k - 1 - i];
        caminho[k - 1 - i] = tmp;
    }
    return k;
}

void caminho_liberar(ResultadoCaminho *r) {
    if (!r) return;
    free(r->dist);
    free(r->pai);
    free(r);
}

size_t dijkstra_heap_memoria(int n) {
    size_t vn = (size_t)n;
    return sizeof(ResultadoCaminho) + vn * (sizeof(double) + sizeof(int))
         + sizeof(MinHeap) + vn * (sizeof(NoHeap) + sizeof(int));
}

size_t dijkstra_vetor_memoria(int n) {
    size_t vn = (size_t)n;
    return sizeof(ResultadoCaminho) + vn * (sizeof(double) + sizeof(int) + sizeof(char));
}

size_t bellman_ford_memoria(int n) {
    size_t vn = (size_t)n;
    return sizeof(ResultadoCaminho) + vn * (sizeof(double) + sizeof(int));
}

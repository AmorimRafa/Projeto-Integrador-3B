#include "lista_adj.h"

#include <limits.h>
#include <math.h>
#include <stdlib.h>

/* Garante que o novo campo não aumente o tamanho do nó em 64 bits. */
_Static_assert(sizeof(NoViz) == 2 * sizeof(int) + sizeof(void *),
               "NoViz deve manter dois inteiros e um ponteiro");

size_t lista_memoria(const ListaAdj *l)
{
    if (!l)
        return 0;
    size_t total = sizeof(ListaAdj) + (size_t)l->n * sizeof(NoViz *);
    for (int i = 0; i < l->n; i++)
        for (const NoViz *p = l->adj[i]; p; p = p->prox)
            total += sizeof(NoViz);
    return total;
}

ListaAdj *lista_criar(int n)
{
    if (n <= 0)
        return NULL;
    ListaAdj *l = malloc(sizeof(ListaAdj));
    if (!l)
        return NULL;
    l->n = n;
    l->adj = calloc((size_t)n, sizeof(NoViz *));
    if (!l->adj)
    {
        free(l);
        return NULL;
    }
    return l;
}

/* Insere sem validar o sinal do peso. */
static int inserir_no(ListaAdj *l, int u, int v, int peso)
{
    if (!l || u < 0 || u >= l->n || v < 0 || v >= l->n)
        return 1;
    NoViz *no = malloc(sizeof(NoViz));
    if (!no)
        return 1;
    no->v = v;
    no->peso = peso;
    no->prox = l->adj[u];
    l->adj[u] = no;
    return 0;
}

int lista_inserir_peso(ListaAdj *l, int u, int v, int peso)
{
    if (peso <= 0)
        return 1;
    return inserir_no(l, u, v, peso);
}

int lista_inserir_ponderada(ListaAdj *l, int u, int v, double peso)
{
    if (!isfinite(peso) || peso > (double)INT_MAX || peso < (double)INT_MIN)
        return 1;
    return inserir_no(l, u, v, (int)lround(peso));
}

int lista_inserir(ListaAdj *l, int u, int v)
{
    return lista_inserir_peso(l, u, v, 1);
}

const NoViz *lista_vizinhos(const ListaAdj *l, int u)
{
    if (!l || u < 0 || u >= l->n)
        return NULL;
    return l->adj[u];
}

void lista_liberar(ListaAdj *l)
{
    if (!l)
        return;
    for (int i = 0; i < l->n; i++)
    {
        NoViz *p = l->adj[i];
        while (p)
        {
            NoViz *tmp = p;
            p = p->prox;
            free(tmp);
        }
    }
    free(l->adj);
    free(l);
}

#include "armadilha.h"

#include <stdlib.h>

AnaliseArmadilhas *armadilha_analisar(const ListaAdj *l, const SCC *s) {
    if (!l || !s) return NULL;

    AnaliseArmadilhas *a = malloc(sizeof(AnaliseArmadilhas));
    if (!a) return NULL;
    a->n_comp = s->n_comp;
    a->terminal = malloc((size_t)s->n_comp * sizeof(int));
    int *rep = malloc((size_t)s->n_comp * sizeof(int));
    a->n_terminais = 0;
    a->n_tamanho1_sem_laco = 0;
    a->n_tamanho1_com_laco = 0;
    a->n_tamanho_maior1 = 0;
    if (!a->terminal || !rep) {
        free(a->terminal);
        free(rep);
        free(a);
        return NULL;
    }

    for (int c = 0; c < s->n_comp; c++) {
        a->terminal[c] = 1;
        rep[c] = -1;
    }

    /* Mapeia um representante por CFC em O(V) */
    for (int u = 0; u < l->n; u++) {
        int cu = s->comp[u];
        if (rep[cu] < 0) rep[cu] = u;
        for (const NoViz *p = lista_vizinhos(l, u); p; p = p->prox) {
            int cv = s->comp[p->v];
            if (cu != cv)
                a->terminal[cu] = 0;
        }
    }

    /* Classifica componentes unitários em O(1) por componente */
    for (int c = 0; c < s->n_comp; c++) {
        if (s->tam[c] > 1) {
            a->n_tamanho_maior1++;
            continue;
        }
        int u = rep[c];
        int tem_laco = 0;
        if (u >= 0) {
            for (const NoViz *p = lista_vizinhos(l, u); p; p = p->prox) {
                if (p->v == u) {
                    tem_laco = 1;
                    break;
                }
            }
        }
        if (tem_laco) a->n_tamanho1_com_laco++;
        else          a->n_tamanho1_sem_laco++;
    }

    for (int c = 0; c < s->n_comp; c++)
        if (a->terminal[c])
            a->n_terminais++;

    free(rep);
    return a;
}

void armadilha_liberar(AnaliseArmadilhas *a) {
    if (!a) return;
    free(a->terminal);
    free(a);
}

size_t armadilha_memoria(int n_comp) {
    size_t nc = n_comp > 0 ? (size_t)n_comp : 0;
    /* terminal[] e rep[] (representante de cada CFC) */
    return sizeof(AnaliseArmadilhas) + 2 * nc * sizeof(int);
}

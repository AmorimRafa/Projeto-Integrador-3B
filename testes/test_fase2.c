/*
 * test_fase2.c — Valida corretude e consistência dos algoritmos da Fase II:
 *   - Dijkstra (Min-Heap) vs Dijkstra (Vetor) vs Dijkstra (Matriz) vs Bellman-Ford
 *   - Detecção de ciclos negativos no Bellman-Ford
 *   - Kruskal (Union-Find) vs Prim (Min-Heap) vs Prim (Matriz)
 * Uso: test_fase2 [arquivo_grafo.txt]
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "io.h"
#include "lista_adj.h"
#include "matriz_adj.h"
#include "caminho_minimo.h"
#include "agm.h"

static int quase_igual(double a, double b) {
    if (!isfinite(a) && !isfinite(b)) return 1;
    if (!isfinite(a) || !isfinite(b)) return 0;
    return fabs(a - b) < 1e-6;
}

static int testar_grafo_sintetico_interno(void) {
    /* Grafo dirigido ponderado com 5 vértices:
     * 0->1 (4.0), 0->2 (1.0), 2->1 (2.0), 1->3 (1.0), 2->3 (5.0), 3->4 (3.0)
     * Menores distâncias a partir de 0: d[0]=0, d[1]=3, d[2]=1, d[3]=4, d[4]=7
     * AGM não-direcionada: arestas (0,2)=1, (1,3)=1, (2,1)=2, (3,4)=3 -> custo = 7.0 */
    ListaAdj *l = lista_criar(5);
    MatrizAdj *m = matriz_criar(5);
    int U[] = {0, 0, 2, 1, 2, 3};
    int V[] = {1, 2, 1, 3, 3, 4};
    double W[] = {4.0, 1.0, 2.0, 1.0, 5.0, 3.0};
    for (int i = 0; i < 6; i++) {
        lista_inserir_ponderada(l, U[i], V[i], W[i]);
        matriz_inserir_ponderada(m, U[i], V[i], W[i]);
    }

    ResultadoCaminho *dh = dijkstra_lista_heap(l, 0);
    ResultadoCaminho *dv = dijkstra_lista_vetor(l, 0);
    ResultadoCaminho *dm = dijkstra_matriz(m, 0);
    ResultadoCaminho *bf = bellman_ford_lista(l, 0);

    double esperado[5] = {0.0, 3.0, 1.0, 4.0, 7.0};
    int ok = (dh && dv && dm && bf && !bf->ciclo_negativo);
    for (int i = 0; ok && i < 5; i++) {
        if (!quase_igual(dh->dist[i], esperado[i]) ||
            !quase_igual(dv->dist[i], esperado[i]) ||
            !quase_igual(dm->dist[i], esperado[i]) ||
            !quase_igual(bf->dist[i], esperado[i])) {
            ok = 0;
        }
    }

    int rota[8];
    int tam_rota = caminho_reconstruir(dh, 4, rota, 8);
    if (tam_rota != 5 || rota[0] != 0 || rota[1] != 2 || rota[2] != 1 || rota[3] != 3 || rota[4] != 4)
        ok = 0;

    ResultadoAGM *ak = kruskal_lista(l);
    ResultadoAGM *ph = prim_lista_heap(l, 0);
    ResultadoAGM *pm = prim_matriz(m, 0);
    if (!ak || !ph || !pm ||
        !quase_igual(ak->custo_total, 7.0) ||
        !quase_igual(ph->custo_total, 7.0) ||
        !quase_igual(pm->custo_total, 7.0)) {
        ok = 0;
    }

    caminho_liberar(dh); caminho_liberar(dv); caminho_liberar(dm); caminho_liberar(bf);
    agm_liberar(ak); agm_liberar(ph); agm_liberar(pm);
    lista_liberar(l); matriz_liberar(m);

    /* Teste de detecção de ciclo negativo no Bellman-Ford */
    ListaAdj *lneg = lista_criar(3);
    lista_inserir_ponderada(lneg, 0, 1, 1.0);
    lista_inserir_ponderada(lneg, 1, 2, -3.0);
    lista_inserir_ponderada(lneg, 2, 1, 1.0);
    ResultadoCaminho *bf_neg = bellman_ford_lista(lneg, 0);
    if (!bf_neg || !bf_neg->ciclo_negativo) ok = 0;
    caminho_liberar(bf_neg);
    lista_liberar(lneg);

    return ok;
}

int main(int argc, char **argv) {
    if (!testar_grafo_sintetico_interno()) {
        printf("FAIL: teste unitario interno Fase II\n");
        return 1;
    }
    printf("PASS: teste unitario interno (Dijkstra Heap/Vetor/Matriz, Bellman-Ford, ciclo negativo, Kruskal/Prim)\n");

    if (argc == 2) {
        int n, m, *U = NULL, *V = NULL;
        double *W = NULL;
        if (io_ler_arestas_ponderadas(argv[1], &n, &m, &U, &V, &W, NULL) != 0) return 2;
        if (io_validar_vertices(U, V, m, n) != 0) {
            free(U); free(V); free(W);
            return 2;
        }
        ListaAdj *l = lista_criar(n);
        for (int i = 0; i < m; i++)
            lista_inserir_ponderada(l, U[i], V[i], W[i]);

        ResultadoCaminho *dh = dijkstra_lista_heap(l, 0);
        ResultadoCaminho *bf = bellman_ford_lista(l, 0);
        ResultadoAGM *ak = kruskal_lista(l);
        ResultadoAGM *ph = prim_lista_heap(l, 0);

        int ok = (dh && bf && ak && ph && quase_igual(ak->custo_total, ph->custo_total));
        for (int i = 0; ok && i < n; i++)
            if (!quase_igual(dh->dist[i], bf->dist[i])) ok = 0;

        printf("Validacao cruzada %s: %s (custo AGM = %.2f)\n",
               argv[1], ok ? "PASS" : "FAIL", ak ? ak->custo_total : 0.0);

        caminho_liberar(dh); caminho_liberar(bf);
        agm_liberar(ak); agm_liberar(ph);
        lista_liberar(l);
        free(U); free(V); free(W);
        return ok ? 0 : 1;
    }

    return 0;
}

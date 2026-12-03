/*
 * pontos.c — Leitura e validação dos pontos de interesse da roteirização.
 */
#include "pontos.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "lista_adj.h"
#include "matriz_adj.h"
#include "scc.h"

#define LINHA_MAX 256

/* Remove espaços e quebras de linha das pontas, no próprio buffer. */
static char *aparar(char *s) {
    while (isspace((unsigned char)*s)) s++;
    size_t n = strlen(s);
    while (n > 0 && isspace((unsigned char)s[n - 1])) s[--n] = '\0';
    return s;
}

/* Lê a próxima linha útil (não vazia e não comentário). Retorna NULL no fim
 * do arquivo; *longa != 0 se a linha não coube no buffer. */
static char *proxima_linha(FILE *f, char *buf, int *longa) {
    *longa = 0;
    while (fgets(buf, LINHA_MAX, f)) {
        if (!strchr(buf, '\n') && !feof(f)) {
            *longa = 1;
            return NULL;
        }
        char *s = aparar(buf);
        if (*s == '\0' || *s == '#') continue;
        return s;
    }
    return NULL;
}

/* Converte texto em inteiro; *resto aponta para o que vem depois. */
static int ler_inteiro(char *s, int *valor, char **resto) {
    errno = 0;
    long v = strtol(s, resto, 10);
    if (*resto == s || errno != 0 || v < INT_MIN || v > INT_MAX) return 1;
    *valor = (int)v;
    return 0;
}

int pontos_ler(const char *caminho, PontosInteresse *p) {
    if (!caminho || !p) return 1;
    memset(p, 0, sizeof(*p));

    FILE *f = fopen(caminho, "r");
    if (!f) {
        fprintf(stderr, "pontos: nao foi possivel abrir %s\n", caminho);
        return 1;
    }

    char buf[LINHA_MAX];
    int longa = 0;
    char *linha = proxima_linha(f, buf, &longa);
    char *resto = NULL;
    int qtd = 0;
    if (!linha || ler_inteiro(linha, &qtd, &resto) != 0 ||
        *aparar(resto) != '\0') {
        fprintf(stderr, "pontos: quantidade de pontos ausente ou invalida\n");
        fclose(f);
        return 1;
    }
    if (qtd < PONTOS_MIN || qtd > PONTOS_MAX) {
        fprintf(stderr, "pontos: quantidade %d fora de [%d, %d]\n", qtd,
                PONTOS_MIN, PONTOS_MAX);
        fclose(f);
        return 1;
    }

    for (int i = 0; i < qtd; i++) {
        linha = proxima_linha(f, buf, &longa);
        if (!linha) {
            fprintf(stderr, "pontos: %s na linha do ponto %d\n",
                    longa ? "linha longa demais" : "faltam pontos", i);
            fclose(f);
            return 1;
        }
        int vertice = 0;
        if (ler_inteiro(linha, &vertice, &resto) != 0 ||
            !isspace((unsigned char)*resto)) {
            fprintf(stderr, "pontos: vertice invalido no ponto %d\n", i);
            fclose(f);
            return 1;
        }
        char *nome = aparar(resto);
        if (*nome == '\0' || strlen(nome) >= PONTOS_NOME_MAX) {
            fprintf(stderr, "pontos: nome ausente ou longo demais no ponto %d\n",
                    i);
            fclose(f);
            return 1;
        }
        p->vertices[i] = vertice;
        strcpy(p->nomes[i], nome);
    }

    if (proxima_linha(f, buf, &longa) || longa) {
        fprintf(stderr, "pontos: ha mais linhas do que os %d pontos declarados\n",
                qtd);
        fclose(f);
        return 1;
    }

    fclose(f);
    p->qtd = qtd;
    return 0;
}

int pontos_validar(const PontosInteresse *p, int n_vertices) {
    if (!p || n_vertices <= 0) return 1;
    if (p->qtd < PONTOS_MIN || p->qtd > PONTOS_MAX) {
        fprintf(stderr, "pontos: quantidade %d fora de [%d, %d]\n", p->qtd,
                PONTOS_MIN, PONTOS_MAX);
        return 1;
    }
    for (int i = 0; i < p->qtd; i++) {
        if (p->vertices[i] < 0 || p->vertices[i] >= n_vertices) {
            fprintf(stderr, "pontos: vertice %d (%s) fora de [0, %d)\n",
                    p->vertices[i], p->nomes[i], n_vertices);
            return 1;
        }
        for (int j = 0; j < i; j++) {
            if (p->vertices[i] == p->vertices[j]) {
                fprintf(stderr, "pontos: vertice %d repetido (%s e %s)\n",
                        p->vertices[i], p->nomes[j], p->nomes[i]);
                return 1;
            }
        }
    }
    return 0;
}

int pontos_validar_alcance(const PontosInteresse *p, const Grafo *g) {
    if (!p || !g || !g->dados) return -1;
    if (pontos_validar(p, g->n_vertices) != 0) return -1;

    /* O Tarjan opera sobre a lista; a matriz é convertida temporariamente. */
    const ListaAdj *l = NULL;
    ListaAdj *l_tmp = NULL;
    if (g->repr == REPR_LISTA) {
        l = (const ListaAdj *)g->dados;
    } else if (g->repr == REPR_MATRIZ) {
        const MatrizAdj *m = (const MatrizAdj *)g->dados;
        l_tmp = lista_criar(g->n_vertices);
        if (!l_tmp) return -1;
        for (int u = 0; u < g->n_vertices; u++) {
            for (int v = 0; v < g->n_vertices; v++) {
                int peso = matriz_peso(m, u, v);
                if (peso > 0 && lista_inserir_peso(l_tmp, u, v, peso) != 0) {
                    lista_liberar(l_tmp);
                    return -1;
                }
            }
        }
        l = l_tmp;
    } else {
        return -1;
    }

    SCC *s = scc_tarjan(l);
    if (!s) {
        if (l_tmp) lista_liberar(l_tmp);
        return -1;
    }

    int resultado = 0;
    int comp_deposito = s->comp[p->vertices[0]];
    for (int i = 1; i < p->qtd; i++) {
        if (s->comp[p->vertices[i]] != comp_deposito) {
            fprintf(stderr,
                    "pontos: %s (vertice %d) nao e mutuamente alcancavel a "
                    "partir do deposito\n",
                    p->nomes[i], p->vertices[i]);
            resultado = 1;
        }
    }

    scc_liberar(s);
    if (l_tmp) lista_liberar(l_tmp);
    return resultado;
}

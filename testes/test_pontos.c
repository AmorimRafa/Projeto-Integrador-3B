/*
 * test_pontos.c — Testa a leitura e a validação dos pontos de interesse.
 * Uso: test_pontos
 */
#include <stdio.h>
#include <string.h>

#include "graph.h"
#include "pontos.h"

#define ARQ_TMP "test_pontos_tmp.txt"

static int erros = 0;

#define VERIFICAR(condicao, mensagem)                    \
    do {                                                 \
        if (!(condicao)) {                               \
            fprintf(stderr, "FAIL: %s\n", mensagem);     \
            erros++;                                     \
        }                                                \
    } while (0)

/* Grava o conteúdo num arquivo temporário e tenta lê-lo. */
static int ler_texto(const char *conteudo, PontosInteresse *p) {
    FILE *f = fopen(ARQ_TMP, "w");
    if (!f) return -1;
    fputs(conteudo, f);
    fclose(f);
    int rc = pontos_ler(ARQ_TMP, p);
    remove(ARQ_TMP);
    return rc;
}

static void testar_leitura(void) {
    PontosInteresse p;

    VERIFICAR(ler_texto("# comentario\n\n3\n0 Deposito\n1 Parada A\n"
                        "  2   Parada B  \n",
                        &p) == 0,
              "arquivo valido deve ser lido");
    VERIFICAR(p.qtd == 3, "quantidade lida");
    VERIFICAR(p.vertices[0] == 0 && p.vertices[1] == 1 && p.vertices[2] == 2,
              "vertices lidos");
    VERIFICAR(strcmp(p.nomes[0], "Deposito") == 0, "nome do deposito");
    VERIFICAR(strcmp(p.nomes[1], "Parada A") == 0,
              "nome com espaco deve ser preservado");
    VERIFICAR(strcmp(p.nomes[2], "Parada B") == 0,
              "espacos das pontas devem ser removidos");

    VERIFICAR(ler_texto("2\r\n0 A\r\n1 B\r\n", &p) == 0,
              "quebras de linha CRLF devem ser aceitas");
    VERIFICAR(strcmp(p.nomes[1], "B") == 0, "nome sem \\r");

    VERIFICAR(pontos_ler("arquivo_inexistente.txt", &p) != 0,
              "arquivo inexistente");
    VERIFICAR(pontos_ler(NULL, &p) != 0, "caminho NULL");
    VERIFICAR(ler_texto("", &p) != 0, "arquivo vazio");
    VERIFICAR(ler_texto("abc\n0 A\n", &p) != 0, "quantidade nao numerica");
    VERIFICAR(ler_texto("2 3\n0 A\n1 B\n", &p) != 0,
              "lixo apos a quantidade");
    VERIFICAR(ler_texto("1\n0 A\n", &p) != 0, "menos que PONTOS_MIN");
    VERIFICAR(ler_texto("17\n", &p) != 0, "mais que PONTOS_MAX");
    VERIFICAR(ler_texto("3\n0 A\n1 B\n", &p) != 0, "faltam pontos");
    VERIFICAR(ler_texto("2\n0 A\n1 B\n2 C\n", &p) != 0, "pontos a mais");
    VERIFICAR(ler_texto("2\n0 A\nx B\n", &p) != 0, "vertice nao numerico");
    VERIFICAR(ler_texto("2\n0 A\n1\n", &p) != 0, "nome ausente");
    VERIFICAR(ler_texto("2\n0 A\n1B\n", &p) != 0,
              "vertice colado ao nome");
    VERIFICAR(ler_texto("2\n0 A\n1 "
                        "NomeMuitoLongoNomeMuitoLongoNomeMuitoLongoNomeMuito"
                        "LongoNomeMuitoLongo\n",
                        &p) != 0,
              "nome longo demais");
}

static void testar_validacao(void) {
    PontosInteresse p = {0};
    p.qtd = 3;
    p.vertices[0] = 0;
    p.vertices[1] = 2;
    p.vertices[2] = 4;
    strcpy(p.nomes[0], "D");
    strcpy(p.nomes[1], "A");
    strcpy(p.nomes[2], "B");

    VERIFICAR(pontos_validar(&p, 5) == 0, "pontos validos");
    VERIFICAR(pontos_validar(&p, 4) != 0, "vertice fora do intervalo");
    VERIFICAR(pontos_validar(NULL, 5) != 0, "pontos NULL");
    VERIFICAR(pontos_validar(&p, 0) != 0, "grafo vazio");

    p.vertices[2] = -1;
    VERIFICAR(pontos_validar(&p, 5) != 0, "vertice negativo");

    p.vertices[2] = 2;
    VERIFICAR(pontos_validar(&p, 5) != 0, "vertice repetido");

    p.vertices[2] = 3;
    p.qtd = 1;
    VERIFICAR(pontos_validar(&p, 5) != 0, "quantidade abaixo do minimo");
    p.qtd = PONTOS_MAX + 1;
    VERIFICAR(pontos_validar(&p, 5) != 0, "quantidade acima do maximo");
}

/* Grafo toy: ciclo 0->1->2->0, 2->3, 3->4, 4->4.
 * CFCs: {0,1,2}, {3}, {4}. */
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

static void testar_alcance(void) {
    for (int repr = REPR_LISTA; repr <= REPR_MATRIZ; repr++) {
        Grafo g = {0};
        if (montar_toy(&g, (Representacao)repr) != 0) {
            fprintf(stderr, "FAIL: montagem do grafo toy (repr %d)\n", repr);
            erros++;
            grafo_liberar(&g);
            continue;
        }

        PontosInteresse p = {0};
        p.qtd = 3;
        p.vertices[0] = 0;
        p.vertices[1] = 1;
        p.vertices[2] = 2;
        strcpy(p.nomes[0], "D");
        strcpy(p.nomes[1], "A");
        strcpy(p.nomes[2], "B");
        VERIFICAR(pontos_validar_alcance(&p, &g) == 0,
                  "pontos na mesma CFC sao mutuamente alcancaveis");

        /* 3 é alcançável a partir de 0, mas não volta: sem rota fechada. */
        p.vertices[2] = 3;
        VERIFICAR(pontos_validar_alcance(&p, &g) == 1,
                  "ponto alcancavel so em um sentido deve ser rejeitado");

        /* depósito fora da CFC dos demais */
        p.vertices[0] = 4;
        p.vertices[2] = 2;
        VERIFICAR(pontos_validar_alcance(&p, &g) == 1,
                  "deposito em outra CFC deve ser rejeitado");

        p.vertices[0] = 0;
        p.vertices[2] = 1;
        VERIFICAR(pontos_validar_alcance(&p, &g) == -1,
                  "pontos repetidos sao parametro invalido");
        VERIFICAR(pontos_validar_alcance(NULL, &g) == -1, "pontos NULL");
        VERIFICAR(pontos_validar_alcance(&p, NULL) == -1, "grafo NULL");

        grafo_liberar(&g);
    }
}

static void testar_arquivo_toy(void) {
    PontosInteresse p;
    VERIFICAR(pontos_ler("dados/toy/pontos_rotas.txt", &p) == 0,
              "arquivo toy deve ser lido");
    VERIFICAR(p.qtd == 3 && pontos_validar(&p, 5) == 0,
              "arquivo toy deve ser valido");

    Grafo g = {0};
    if (montar_toy(&g, REPR_LISTA) == 0)
        VERIFICAR(pontos_validar_alcance(&p, &g) == 0,
                  "pontos do arquivo toy na mesma CFC");
    grafo_liberar(&g);
}

int main(void) {
    testar_leitura();
    testar_validacao();
    testar_alcance();
    testar_arquivo_toy();

    if (erros != 0) {
        printf("FAIL: %d verificacao(oes) falharam\n", erros);
        return 1;
    }
    printf("PASS: pontos de interesse\n");
    return 0;
}

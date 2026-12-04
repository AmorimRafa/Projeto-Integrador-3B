/*
 * test_validacao_pesos.c — Valida as verificações de consistência do grafo
 * valorado (pesos positivos e duplicadas coerentes).
 * Uso: test_validacao_pesos
 */
#include <stdio.h>

#include "io.h"

static int erros = 0;

#define VERIFICAR(condicao, mensagem)                    \
    do {                                                 \
        if (!(condicao)) {                               \
            fprintf(stderr, "FAIL: %s\n", mensagem);     \
            erros++;                                     \
        }                                                \
    } while (0)

int main(void) {
    const int U[] = {0, 1, 2, 2};
    const int V[] = {1, 2, 0, 3};
    const int P_ok[] = {1250, 900, 1500, 700};

    VERIFICAR(io_validar_pesos(P_ok, 4) == 0, "pesos positivos");
    VERIFICAR(io_validar_pesos(NULL, 0) == 0, "vetor vazio");

    const int P_zero[] = {1250, 0, 1500, 700};
    VERIFICAR(io_validar_pesos(P_zero, 4) != 0, "peso zero rejeitado");

    const int P_neg[] = {1250, -1, 1500, 700};
    VERIFICAR(io_validar_pesos(P_neg, 4) != 0, "peso negativo rejeitado");
    VERIFICAR(io_validar_pesos(NULL, 4) != 0, "vetor ausente rejeitado");

    VERIFICAR(io_validar_duplicadas_valoradas(U, V, P_ok, 4) == 0,
              "sem duplicadas");

    const int U_dup[] = {0, 0, 2};
    const int V_dup[] = {1, 1, 0};
    const int P_dup_ok[] = {1250, 1250, 1500};
    const int P_dup_ruim[] = {1250, 900, 1500};
    VERIFICAR(io_validar_duplicadas_valoradas(U_dup, V_dup, P_dup_ok, 3) == 0,
              "duplicadas com mesmo peso sao aceitas");
    VERIFICAR(io_validar_duplicadas_valoradas(U_dup, V_dup, P_dup_ruim, 3) != 0,
              "duplicadas com pesos diferentes sao rejeitadas");

    if (erros != 0) {
        printf("FAIL: %d verificacao(oes) falharam\n", erros);
        return 1;
    }
    printf("PASS: validacao de pesos e duplicadas\n");
    return 0;
}

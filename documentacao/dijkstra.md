# Dijkstra — Estruturas e Inicialização

## Objetivo

O algoritmo de Dijkstra encontra o menor caminho, em tempo de viagem, entre um
vértice de origem e os demais vértices alcançáveis do grafo valorado. Esta
etapa implementa apenas a inicialização das estruturas; seleção do menor
vértice, relaxamento, controle de visitados, reconstrução do caminho e consulta
entram nas issues #50 a #54.

## Estrutura

`Dijkstra` (`cabecalhos/dijkstra.h`) mantém:

| Campo | Tipo | Significado |
|---|---|---|
| `n` | `int` | quantidade de vértices |
| `origem` | `int` | vértice de partida |
| `dist` | `long long *` | menor distância conhecida até cada vértice |
| `pred` | `int *` | predecessor no caminho atual, `-1` se ainda não existe |
| `visitado` | `char *` | indica se o vértice já foi fechado |

As distâncias usam `long long` porque a soma dos pesos pode ultrapassar o
intervalo de `int`. `LLONG_MAX` representa um vértice ainda não alcançado.

## Inicialização

`dijkstra_iniciar(n, origem)`:

1. valida `n > 0` e `0 <= origem < n`;
2. aloca `dist`, `pred` e `visitado`;
3. define `dist[v] = LLONG_MAX` para todo vértice;
4. define `pred[v] = -1` e `visitado[v] = 0`;
5. define `dist[origem] = 0`.

Retorna `NULL` se os parâmetros forem inválidos ou se alguma alocação falhar.
`dijkstra_liberar` aceita `NULL` e libera todos os vetores.

## Complexidade

- Inicialização: `O(V)` no tempo e `O(V)` na memória.
- A busca completa, nas próximas etapas, será `O(V² + E)` com seleção linear
  do menor vértice, adequada à matriz e à lista para o tamanho do dataset.

## Teste

```bash
gcc -Wall -Wextra -Icabecalhos -o /tmp/t7 testes/test_dijkstra_init.c \
  fontes/dijkstra.c
/tmp/t7
```

O teste verifica origem, distâncias iniciais, predecessores, vetor de
visitados e rejeição de parâmetros inválidos.

## Próximas issues

- **#50** — selecionar o vértice de menor distância;
- **#51** — relaxar as arestas;
- **#52** — controlar os vértices visitados;
- **#53** — reconstruir o menor caminho;
- **#54** — expor a consulta de menor caminho entre dois pontos.

# Dijkstra — Estruturas, Execução e Caminho

## Objetivo

O algoritmo de Dijkstra encontra o menor caminho, em tempo de viagem, entre um
vértice de origem e os demais vértices alcançáveis do grafo valorado. Esta
etapa implementa a inicialização das estruturas, a seleção do menor vértice, o
relaxamento das arestas, o controle de visitados, a reconstrução do caminho e a
consulta de menor caminho entre dois pontos. A validação dos resultados é feita
contra Floyd-Warshall em `testes/test_dijkstra_validacao.c`.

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

## Seleção do menor vértice

`dijkstra_menor_vertice(d)` percorre todos os vértices, ignora os já visitados
e devolve aquele com menor `dist`. Em caso de empate, escolhe o menor índice,
o que mantém a execução determinística. Retorna `-1` quando:

- todos os vértices já foram visitados; ou
- os vértices restantes ainda estão com `dist == LLONG_MAX`, ou seja, são
  inalcançáveis a partir da origem.

A função não altera o estado: marcar o vértice como visitado é feito por
`dijkstra_processar_vertice`.

## Relaxamento das arestas

`dijkstra_relaxar_vizinhos(d, g, u)` percorre as arestas de saída de `u` e, para
cada vizinho `v` ainda não visitado, verifica se:

```text
dist[u] + peso(u, v) < dist[v]
```

Quando a condição é verdadeira, atualiza `dist[v]` e define `pred[v] = u`. A
função funciona tanto com lista quanto com matriz de adjacência:

- na lista, percorre os sucessores de `u` em `O(grau(u))`;
- na matriz, percorre a linha `u` em `O(V)`.

O relaxamento ignora:

- vizinhos já visitados, pois suas distâncias são definitivas;
- arestas ausentes ou com peso não positivo;
- somas que ultrapassariam `LLONG_MAX`.

Se `u` já foi visitado ou ainda está inalcançável, a função não altera nada.

## Controle de visitados e execução

`dijkstra_processar_vertice(d, g, u)` implementa o controle de vértices
processados. Ela deve receber o vértice escolhido por `dijkstra_menor_vertice`:

1. valida o estado e o grafo;
2. se `u` já foi visitado ou é inalcançável, retorna sem reprocessar;
3. caso contrário, marca `visitado[u] = 1`;
4. relaxa as arestas de saída de `u`.

Chamadas repetidas para o mesmo vértice são idempotentes: a distância não é
recalculada e as arestas não são relaxadas novamente.

`dijkstra_executar(d, g)` fecha o laço principal:

```text
enquanto dijkstra_menor_vertice(d) != -1:
    u = menor vértice não visitado
    dijkstra_processar_vertice(d, g, u)
```

O laço termina quando todos os vértices alcançáveis foram visitados; vértices
inalcançáveis permanecem com `dist == LLONG_MAX` e `visitado == 0`.

## Reconstrução do caminho

Após `dijkstra_executar`, `dijkstra_reconstruir_caminho(d, destino, caminho,
capacidade)` percorre `pred` de `destino` até `d->origem` e grava a sequência
em `caminho`, da origem para o destino. O retorno é a quantidade de vértices do
caminho, ou `-1` se:

- `destino` é inválido ou inalcançável;
- o vetor `caminho` é `NULL` ou `capacidade <= 0`;
- a capacidade é menor que o tamanho do caminho;
- os predecessores formam um ciclo.

O caminho trivial `origem == destino` retorna `1` e grava apenas a origem. A
função não aloca memória e não altera a estrutura do Dijkstra.

## Consulta entre dois pontos

`dijkstra_consultar_caminho(g, origem, destino, &custo, caminho, capacidade)`
encapsula o fluxo completo:

1. valida o grafo, os vértices e o buffer de saída;
2. inicializa o Dijkstra com `dijkstra_iniciar`;
3. executa a busca com `dijkstra_executar`;
4. reconstrói o percurso com `dijkstra_reconstruir_caminho`;
5. devolve a quantidade de vértices e grava o custo total em `*custo`.

O retorno é a quantidade de vértices do caminho, ou `-1` se o destino for
inalcançável, houver parâmetros inválidos, a capacidade for insuficiente ou
ocorrer falha de alocação. Em sucesso, `*custo` recebe a distância total; em
falha, recebe `LLONG_MAX`. O caso `origem == destino` é resolvido diretamente
com custo `0` e caminho de um vértice.

No programa principal, a consulta pode ser feita pela linha de comando:

```bash
./grafo dados/toy/rotas_valoradas.txt --origem 0 --destino 3
./grafo dados/toy/rotas_valoradas.txt --matriz --origem 0 --destino 3
```

A saída apresenta o custo total em milissegundos e a sequência de vértices do
percurso.

## Complexidade

- Inicialização: `O(V)` no tempo e `O(V)` na memória.
- Seleção do menor vértice: `O(V)` por chamada, com busca linear.
- Relaxamento: `O(grau(u))` na lista e `O(V)` na matriz.
- Execução completa: `O(V² + E)` com seleção linear do menor vértice,
  adequada à matriz e à lista para o tamanho do dataset.
- Reconstrução do caminho: `O(V)` no pior caso, pois percorre a cadeia de
  predecessores uma vez.
- Consulta entre dois pontos: `O(V² + E)` por par, pois executa o Dijkstra
  completo, com memória `O(V)`.

## Testes

```bash
gcc -Wall -Wextra -Icabecalhos -o /tmp/t7 testes/test_dijkstra_init.c \
  fontes/dijkstra.c fontes/lista_adj.c fontes/matriz_adj.c
/tmp/t7

gcc -Wall -Wextra -Icabecalhos -o /tmp/t8 testes/test_dijkstra_selecao.c \
  fontes/dijkstra.c fontes/lista_adj.c fontes/matriz_adj.c
/tmp/t8

gcc -Wall -Wextra -Icabecalhos -o /tmp/t9 testes/test_dijkstra_relaxamento.c \
  fontes/dijkstra.c fontes/graph.c fontes/lista_adj.c fontes/matriz_adj.c
/tmp/t9

gcc -Wall -Wextra -Icabecalhos -o /tmp/t10 testes/test_dijkstra_execucao.c \
  fontes/dijkstra.c fontes/graph.c fontes/lista_adj.c fontes/matriz_adj.c
/tmp/t10

gcc -Wall -Wextra -Icabecalhos -o /tmp/t11 testes/test_dijkstra_caminho.c \
  fontes/dijkstra.c fontes/graph.c fontes/lista_adj.c fontes/matriz_adj.c
/tmp/t11

gcc -Wall -Wextra -Icabecalhos -o /tmp/t12 testes/test_dijkstra_validacao.c \
  fontes/dijkstra.c fontes/graph.c fontes/lista_adj.c fontes/matriz_adj.c
/tmp/t12
```

O primeiro teste verifica origem, distâncias iniciais, predecessores, vetor de
visitados e rejeição de parâmetros inválidos. O segundo cobre a seleção do
menor vértice, empates, vértices visitados e o caso sem alcançáveis. O terceiro
compara o relaxamento nas representações por lista e matriz, cobre vizinhos já
visitados, parâmetros inválidos e proteção contra overflow. O quarto valida a
execução completa, a não repetição de vértices já processados e o tratamento de
inalcançáveis. O quinto verifica a reconstrução dos caminhos, o caminho
trivial, capacidade insuficiente, destino inalcançável, ciclo de predecessores
e parâmetros inválidos. O sexto compara todos os pares de vértices com
Floyd-Warshall em grafos de teste variados, incluindo linha, ciclo, estrela,
empates, pesos que ultrapassam `int` e grafos aleatórios; também confere se o
percurso usa arestas existentes e soma exatamente o custo retornado.

## Próxima issue

- **#56** — concluída: pontos de interesse definidos em
  `documentacao/pontos_interesse.md`.
- **#57** — concluída: matriz de custos entre os pontos de interesse, com uma
  execução do Dijkstra por origem (`documentacao/modelo_custos.md`).

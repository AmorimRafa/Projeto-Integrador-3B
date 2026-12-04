# Formato de Entrada

Arquivo de texto (`.txt`), uma aresta por linha, no formato **edge list**:

```
<n_vertices> <n_arestas>
<u1> <v1> [peso1]
<u2> <v2> [peso2]
...
```

A terceira coluna é opcional. Sem ela, a aresta recebe peso `1`, preservando os
arquivos e resultados da Fase I. Na Fase II, o peso é o tempo estimado de
viagem em milissegundos, conforme `documentacao/modelo_pesos.md`.

## Exemplo sem pesos

```
4 5
0 1
1 2
2 0
2 3
3 3
```

Grafo: `0 -> 1 -> 2 -> 0` (CFC de tamanho 3), `2 -> 3`, auto-laço `3 -> 3`.

## Exemplo valorado

```
5 6
0 1 1250
1 2 900
2 0 1500
2 3 700
3 4 1100
4 4 500
```

O mesmo grafo toy, agora com pesos inteiros positivos em milissegundos.

## Regras

- Vértices são inteiros em `[0, n_vertices)`.
- Cada linha de aresta representa uma direção `u -> v`.
- Rua de mão dupla: duas linhas, `u v [peso]` e `v u [peso]`.
- Linhas em branco ou começando com `#` são ignoradas (comentários).
- Pesos são inteiros positivos; `0` é reservado para “aresta ausente” na
  matriz e não deve aparecer como peso de uma aresta existente.
- Pesos negativos, `NaN` e infinito são inválidos.
- Arestas duplicadas são permitidas na entrada; a implementação pode
  deduplicar ou contar multiplicidade (documentar na implementação). Duplicatas
  do mesmo par `(u, v)` com pesos diferentes são inconsistentes para a Fase II.
- A unidade do peso é definida pelo modelo de ponderação; no dataset real da
  Fase II, é milissegundos.
- O leitor aceita duas ou três colunas por aresta; campos extras ou valores
  não inteiros tornam a linha inválida.
- Pesos devem ser inteiros positivos. Duplicatas do mesmo par `(u, v)` só são
  aceitas com o mesmo peso; caso contrário, o grafo é inconsistente.

## Arquivos

- `dados/toy/` — grafos pequenos com CFCs conhecidos, para testes.
- `dados/toy/rotas_valoradas.txt` — versão valorada do grafo toy.
- `dados/real/sp_centro.txt` — malha real sem pesos (Fase I).
- `dados/real/sp_centro_valorado.txt` — malha real com pesos em ms (Fase II).

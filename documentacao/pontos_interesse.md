# Pontos de Interesse para Roteirização — Fase II

## Objetivo

O problema de otimização NP-difícil da Fase II é o **Caixeiro Viajante (TSP)
para a frota**: um veículo sai de um depósito, visita um conjunto de paradas
exatamente uma vez e retorna ao depósito, minimizando o tempo total de viagem.

Esta etapa (issue #56) define **quais vértices do grafo são as paradas**. O
custo entre cada par de paradas (matriz de custos via Dijkstra) está em
`documentacao/modelo_custos.md` (issue #57); a solução exata do TSP está em
`documentacao/tsp.md` (issue #58).

## Modelagem

Seja `G = (V, E, w)` o grafo valorado da malha viária
(`dados/real/sp_centro_valorado.txt`, pesos em milissegundos). O conjunto de
pontos de interesse é

```text
P = { p0, p1, ..., p(K-1) } ⊆ V,   2 ≤ K ≤ 16
```

- `p0` é o **depósito** (garagem da frota): início e fim da rota;
- `p1 ... p(K-1)` são as **paradas** que a frota precisa visitar;
- os pontos são distintos (`pi ≠ pj` para `i ≠ j`).

O TSP é resolvido sobre o **grafo completo dirigido** `H = (P, P × P)`, cujo
peso `c(pi, pj)` é o menor tempo de `pi` até `pj` em `G` (Dijkstra). Como `G`
é dirigido (vias de mão única), em geral `c(pi, pj) ≠ c(pj, pi)`: trata-se de
um **TSP assimétrico**.

### Condição de existência da rota

Uma rota fechada só existe se cada ponto alcança e é alcançado por todos os
outros em `G`. Isso equivale a exigir que **todos os pontos estejam na mesma
Componente Fortemente Conexa**. A Fase I já mostrou que o recorte possui
armadilhas de trânsito (CFCs terminais), então essa condição não é garantida
para pontos escolhidos ao acaso. A verificação reaproveita o Tarjan da Fase I
(`pontos_validar_alcance`).

### Limite de pontos

A solução exata por força bruta avalia `(K-1)!` ordens de visita, pois o
depósito é fixo. O limite `PONTOS_MAX = 16` mantém o problema dentro do
alcance de backtracking com poda nos experimentos:

| K | Permutações `(K-1)!` |
|---:|---:|
| 5 | 24 |
| 8 | 5.040 |
| 10 | 362.880 |
| 12 | 39.916.800 |
| 16 | ≈ 1,3 × 10¹² |

O arquivo real usa `K = 12`. Os experimentos de crescimento podem usar os
primeiros `k` pontos do arquivo (`k = 3 ... 12`).

## Pontos escolhidos (`dados/pontos/sp_centro_pontos.txt`)

O extrato OSM contém apenas as vias (não há tags de `amenity` ou `tourism`).
Por isso, os pontos são locais reais da região do recorte (Paulista /
Consolação / Bela Vista), dados por coordenadas aproximadas, e associados à
**interseção mais próxima que pertence à maior CFC** do grafo (4.786 dos 6.039
vértices). O depósito é uma garagem hipotética na Bela Vista.

| # | Ponto | Vértice | Distância ao vértice |
|---:|---|---:|---:|
| 0 | Garagem da frota (Bela Vista) — **depósito** | 5598 | 4 m |
| 1 | MASP | 5384 | 38 m |
| 2 | Parque Trianon | 3716 | 49 m |
| 3 | Estação Consolação | 2865 | 8 m |
| 4 | Hospital Sírio-Libanês | 4370 | 11 m |
| 5 | Teatro Sérgio Cardoso | 2463 | 14 m |
| 6 | Shopping Frei Caneca | 1453 | 24 m |
| 7 | Teatro Renault | 502 | 12 m |
| 8 | Universidade Mackenzie | 140 | 1 m |
| 9 | Praça Roosevelt | 1576 | 59 m |
| 10 | Cemitério da Consolação | 5902 | 39 m |
| 11 | Instituto Moreira Salles | 2202 | 20 m |

Todas as associações ficam a menos de 60 m do local. Locais próximos à borda
sul do recorte (Hospital Alemão Oswaldo Cruz, Shopping Pátio Paulista, Estação
Brigadeiro) foram descartados: a interseção mais próxima na maior CFC ficava a
380–580 m, pois o corte do extrato cria componentes pequenas perto da borda.

### Geração

```bash
python3 scripts/gerar_pontos_interesse.py \
  dados/real/sp_centro.osm dados/pontos/sp_centro_pontos.txt
```

O script reutiliza `extrair_arestas` de `scripts/osm_para_grafo.py`, de modo
que a numeração dos vértices é exatamente a do arquivo valorado. Para cada
local, escolhe o vértice da maior CFC com menor distância Haversine, sem
repetir vértices. O script é apenas preparação de dados; a validação usada
pelo programa é feita em C.

## Formato do arquivo

```text
# comentários e linhas em branco são ignorados
K
vertice nome do ponto
...
```

- `K` é a quantidade de pontos, em `[2, 16]`;
- cada uma das `K` linhas tem o vértice e o nome (restante da linha, até 63
  caracteres, pode conter espaços);
- o primeiro ponto é o depósito;
- linhas a mais ou a menos que `K` são erro.

Exemplo toy (`dados/toy/pontos_rotas.txt`, sobre `rotas_valoradas.txt`):

```text
3
0 Deposito
1 Parada A
2 Parada B
```

## Implementação (`cabecalhos/pontos.h`, `fontes/pontos.c`)

```c
typedef struct {
    int qtd;
    int vertices[PONTOS_MAX];
    char nomes[PONTOS_MAX][PONTOS_NOME_MAX];
} PontosInteresse;

int pontos_ler(const char *caminho, PontosInteresse *p);
int pontos_validar(const PontosInteresse *p, int n_vertices);
int pontos_validar_alcance(const PontosInteresse *p, const Grafo *g);
```

- `pontos_ler`: valida o formato (quantidade, linhas, nomes, CRLF).
- `pontos_validar`: quantidade em `[2, 16]`, vértices em `[0, V)` e sem
  repetição.
- `pontos_validar_alcance`: executa Tarjan e confere se todos os pontos estão
  na CFC do depósito. Funciona com lista e matriz de adjacência; no caso da
  matriz, uma lista temporária é derivada (como já ocorre no `main`).

Uso no programa:

```bash
./grafo dados/real/sp_centro_valorado.txt --pontos dados/pontos/sp_centro_pontos.txt
./grafo dados/real/sp_centro_valorado.txt --matriz --pontos dados/pontos/sp_centro_pontos.txt
```

Saída (lista):

```text
Pontos de interesse: 12 (deposito + 11 paradas)
  [ 0] vertice  5598  Garagem da frota (Bela Vista)  (deposito)
  ...
Alcance: todos os pontos estao na mesma CFC (rota fechada possivel)
Leitura+validacao dos pontos: 1.47 ms
```

O programa retorna `1` se os pontos forem inválidos ou não mutuamente
alcançáveis.

## Complexidade

- Leitura: `O(K)`; validação de repetição: `O(K²)`, com `K ≤ 16`.
- Alcance: `O(V + E)` na lista (Tarjan). Na matriz, `O(V²)` para derivar a
  lista temporária, mais `O(V + E)` do Tarjan. No recorte real, ≈ 1,5 ms na
  lista e ≈ 99 ms na matriz.
- Memória: `O(1)` para os pontos (vetores estáticos) e `O(V)` para o Tarjan.

## Testes

```bash
gcc -Wall -Wextra -Icabecalhos -o /tmp/t13 testes/test_pontos.c fontes/pontos.c \
  fontes/scc.c fontes/graph.c fontes/lista_adj.c fontes/matriz_adj.c
/tmp/t13
```

O teste cobre a leitura válida (comentários, nomes com espaço, CRLF), arquivos
malformados (vazio, quantidade inválida, pontos a mais ou a menos, vértice não
numérico, nome ausente ou longo demais), a validação de intervalo e repetição,
e o alcance em lista e matriz: pontos na mesma CFC são aceitos; ponto
alcançável em um só sentido e depósito em outra CFC são rejeitados.

## Limitações

1. As coordenadas dos locais são aproximadas; o ponto é a interseção mais
   próxima, não a porta do estabelecimento.
2. O depósito é hipotético.
3. Não há janelas de tempo, capacidade do veículo ou tempo de parada: o custo
   é apenas o tempo de deslocamento.

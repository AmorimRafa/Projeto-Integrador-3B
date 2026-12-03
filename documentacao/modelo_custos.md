# Modelo de Custos entre Pontos de Parada — Fase II

## Objetivo

A issue #57 define o **custo de deslocamento entre cada par de pontos de
interesse** (depósito e paradas, ver `documentacao/pontos_interesse.md`) e a
**função objetivo** do Caixeiro Viajante da frota. A solução exata do TSP
(issue #58, `documentacao/tsp.md`) usa apenas este modelo, sem voltar à malha
viária.

## Definição

Seja `G = (V, E, w)` a malha valorada (pesos em ms, ver
`documentacao/modelo_pesos.md`) e `P = {p0, ..., p(K-1)}` os pontos de
interesse, com `p0` o depósito. O custo entre dois pontos é

```text
c(i, j) = dist_G(p_i, p_j)     menor tempo de viagem de p_i até p_j em G
c(i, i) = 0
c(i, j) = ∞                    se não existe caminho
```

calculado pelo Dijkstra da Fase II. Isso transforma a malha de 6.039 vértices
num **grafo completo dirigido** `H = (P, P × P, c)` com `K` vértices.

### Propriedades

- **Assimetria:** em geral `c(i, j) ≠ c(j, i)`, por causa das vias de mão
  única. O problema é um **TSP assimétrico (ATSP)**.
- **Desigualdade triangular:** `c(i, k) ≤ c(i, j) + c(j, k)`, pois `c` é uma
  distância de menor caminho. Passar por um ponto intermediário nunca encurta
  a viagem.
- **Finitude:** como `pontos_validar_alcance` garante que todos os pontos
  estão na mesma CFC, todo `c(i, j)` é finito no arquivo real.

### Função objetivo

Uma rota é uma permutação `π` dos pontos que começa no depósito
(`π(0) = 0`). Seu custo é o tempo total do circuito fechado:

```text
C(π) = Σ_{t=0}^{K-1} c(π(t), π((t+1) mod K))
```

O TSP busca `π* = argmin C(π)` entre as `(K-1)!` permutações com o depósito
fixo. `custos_rota` implementa `C(π)` e serve tanto para a força bruta quanto
para comparar heurísticas.

### Custo acumulado do percurso

`custos_rota_acumulado` percorre o mesmo circuito e guarda, para cada trecho
`t`, o tempo gasto desde a origem:

```text
A(0) = c(π(0), π(1))
A(t) = A(t-1) + c(π(t), π((t+1) mod K))
A(K-1) = C(π)                  (inclui o retorno à origem)
```

Se um trecho não tem caminho (ou a soma estouraria), esse valor e os seguintes
são `CUSTO_INFINITO`. Com `--tsp`, o programa imprime o acumulado ao lado de
cada trecho da rota.

## Cálculo

Em vez de `K²` consultas origem-destino, o Dijkstra é executado **uma vez por
ponto de origem**: a execução a partir de `p_i` já contém a distância a todos
os vértices, de onde se lê a linha `i` inteira da matriz.

| Estratégia | Execuções do Dijkstra | Tempo |
|---|---:|---|
| `K²` consultas par a par | `K²` (144 com K = 12) | `O(K² · V²)` |
| **uma execução por origem (adotada)** | `K` (12) | `O(K · V²)` |

O Dijkstra do projeto seleciona o menor vértice por varredura linear, logo
cada execução custa `O(V² + E)` na lista e `O(V²)` na matriz.

## Implementação (`cabecalhos/custos.h`, `fontes/custos.c`)

```c
#define CUSTO_INFINITO LLONG_MAX

typedef struct {
    int k;
    long long custo[PONTOS_MAX][PONTOS_MAX]; /* ms */
} MatrizCustos;

int custos_calcular(const Grafo *g, const PontosInteresse *p, MatrizCustos *mc);
long long custos_rota(const MatrizCustos *mc, const int *ordem, int q);
long long custos_rota_acumulado(const MatrizCustos *mc, const int *ordem,
                                int q, long long *acumulado);
int custos_pares_assimetricos(const MatrizCustos *mc, long long *maior_diferenca);
size_t custos_memoria(int n_vertices);
```

- `custos_calcular`: retorna `0` se todos os pares têm caminho, `1` se algum
  é inalcançável (a matriz fica preenchida, com `CUSTO_INFINITO` nesses
  pares) e `-1` para parâmetros inválidos ou falha de alocação.
- `custos_rota`: custo do circuito que visita `ordem[0..q-1]` e volta a
  `ordem[0]`. Retorna `CUSTO_INFINITO` se algum trecho não existe ou se a
  soma estouraria `long long`, e `-1` para parâmetros inválidos.
- `custos_rota_acumulado`: igual a `custos_rota`, preenchendo também o
  vetor com o custo acumulado após cada trecho.
- `custos_pares_assimetricos`: número de pares `i < j` com ida ≠ volta e a
  maior diferença entre eles (indicador para o artigo).
- `custos_memoria`: pico de memória, isto é, a matriz `K × K` mais as
  estruturas de **um** Dijkstra (`dist`, `pred`, `visitado`), pois cada
  execução é liberada antes da próxima.

Os custos são `long long` em ms: somar 16 trechos de até ~36 s não chega perto
do limite, e manter inteiros evita erro de arredondamento na comparação de
rotas.

## Resultado no recorte real

```bash
./grafo dados/real/sp_centro_valorado.txt --pontos dados/pontos/sp_centro_pontos.txt
```

Matriz em segundos (linha = origem, coluna = destino; índices conforme
`documentacao/pontos_interesse.md`, 0 = depósito):

```text
           0      1      2      3      4      5      6      7      8      9     10     11
   0     0.0  171.6  202.9  216.9  157.6  191.7  190.4   93.6  303.5  139.7  266.1  279.3
   1   144.2    0.0   31.2   45.2  116.9  276.1  118.1  166.2  260.8  198.1  125.5  107.7
   2   166.6   24.0    0.0   69.2  140.8  300.1  142.1  190.2  284.8  222.0  149.5  131.7
   3   208.6   66.0   68.4    0.0  115.7  342.1  107.9  232.2  223.3  174.4   80.3   62.4
   4   119.6   93.4  107.4  114.8    0.0  251.5  142.9  141.6  284.1  175.1  170.6  177.2
   5    98.0  213.3  244.5  258.5  237.0    0.0  258.9  103.8  331.0  164.9  293.5  320.9
   6   134.8  176.3  178.7  130.6  137.8  266.6    0.0  156.8  198.6  101.2  161.1  193.1
   7   142.4  218.8  250.0  264.1  281.4  159.4  302.1    0.0  362.8  208.1  325.3  326.5
   8   253.4  295.4  297.9  248.1  274.8  350.1  263.5  240.3    0.0  255.3  180.2  251.1
   9   178.7  246.8  249.2  201.1  208.3  258.7  197.0  120.7  212.1    0.0  174.6  214.5
  10   238.3  158.2  160.6  110.8  137.5  338.7  126.2  228.9  157.8  183.8    0.0  106.0
  11   214.8   72.2   74.7   27.9  121.9  348.3  114.1  238.4  243.4  180.7  108.2    0.0
```

| Métrica | Lista | Matriz |
|---|---:|---:|
| Tempo da matriz de custos (12 Dijkstras) | ≈ 620 ms | ≈ 1.760 ms |
| Memória de pico do cálculo | 80.595 B | 80.595 B |
| Pares assimétricos | 66 de 66 | 66 de 66 |
| Maior diferença ida × volta | 145,4 s | 145,4 s |

Observações para o artigo:

- **Todos os 66 pares são assimétricos.** O caso mais extremo é Shopping Frei
  Caneca → Teatro Renault (156,8 s) contra 302,1 s na volta, quase o dobro,
  reflexo das vias de mão única. Um modelo simétrico (TSP clássico) erraria a
  estimativa da rota.
- Lista e matriz produzem a mesma matriz de custos; a matriz é ≈ 2,8× mais
  lenta porque o relaxamento percorre a linha inteira (`O(V)`) de cada vértice.
- Os tempos são de deslocamento em fluxo livre (ver limitações em
  `documentacao/modelo_pesos.md`): não incluem tempo de parada, semáforos ou
  trânsito.

## Testes

```bash
gcc -Wall -Wextra -Icabecalhos -o /tmp/t14 testes/test_custos.c fontes/custos.c \
  fontes/pontos.c fontes/scc.c fontes/dijkstra.c fontes/graph.c \
  fontes/lista_adj.c fontes/matriz_adj.c
/tmp/t14
```

O teste cobre, em lista e matriz:

- valores conhecidos no grafo toy (matriz 3 × 3, assimetria, custo das duas
  rotas possíveis, par inalcançável);
- grafos aleatórios com 3 a 8 pontos: cada `c(i, j)` é comparado com
  Floyd-Warshall e com `dijkstra_consultar_caminho`, a diagonal é zero e a
  desigualdade triangular vale para todas as triplas;
- custo acumulado trecho a trecho, incluindo o retorno e trecho inexistente;
- parâmetros inválidos e proteção contra overflow em `custos_rota`.

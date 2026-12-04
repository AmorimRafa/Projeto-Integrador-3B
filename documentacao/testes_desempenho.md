# Testes de Desempenho e Escalabilidade — Protocolo

Este documento define **como** os tempos e a memória são medidos. Os números
obtidos e a sua discussão estão em `documentacao/resultados.md`.

## 1. Objetivos

- Verificar empiricamente a complexidade de cada algoritmo (testes de
  estresse em subconjuntos N = 100, 250, 500, 1.000, … do grafo real).
- Comparar a memória de **lista × matriz de adjacência** (RF02).
- Comparar o tempo das soluções **exatas × heurística** do Caixeiro Viajante.
- Registrar tempo (ms) e memória (bytes) de cada algoritmo executado (RF03).

## 2. Comando padrão

Em qualquer ambiente com `gcc` e `make` (por exemplo, o container
`docker compose run --rm app bash`, imagem `gcc:15`):

```bash
make experimentos   # regenera todos os CSVs de resultados/ (~1 a 2 min)
make graficos       # regenera os PNGs de resultados/graficos/ (python3 + matplotlib + pandas)
```

Sem Python instalado, os gráficos podem ser gerados num container próprio:

```bash
docker run --rm -v "$PWD:/app" -w /app python:3.12-slim \
  sh -c "pip install -q matplotlib pandas && python3 scripts/gerar_graficos.py && \
         python3 scripts/gerar_graficos_tsp.py && python3 scripts/gerar_graficos_escalabilidade.py"
```

| Etapa do `make experimentos` | Programa | Saída |
|---|---|---|
| Fase I: leitura, Tarjan e armadilhas em t1..t5 e no grafo real, lista e matriz | `./grafo` | `resultados/resultados.csv` |
| Fase II: Dijkstra (heap e varredura), Bellman-Ford, Kruskal e Prim, 30 repetições, lista e matriz | `./grafo --fase2` | `resultados/resultados_fase2.csv` |
| TSP exato (força bruta × backtracking) para k = 3..12 | `./grafo --pontos … --tsp` | `resultados/tsp.csv` |
| TSP exato × guloso para k = 2..12 | `./comparar_tsp` | `resultados/comparacao_tsp.csv` |
| **Escalabilidade** de 11 algoritmos em 9 tamanhos, 30 rodadas | `./escalabilidade` | `resultados/escalabilidade.csv` |

Para só **ver** o estudo no terminal, sem alterar nenhum CSV, use `make run`
(todas as execuções usam a opção `--sem-csv`).

## 3. Regras de medição (valem para todos os programas)

Estas regras existem para evitar os erros clássicos de medição (cronômetro
mal posicionado, contador não reiniciado, medição única abaixo da resolução
do relógio), que produzem resultados incoerentes com a teoria.

1. **Relógio monotônico** (`clock_gettime(CLOCK_MONOTONIC)`, em `metricas.c`),
   reiniciado imediatamente antes de cada chamada medida.
2. **O cronômetro envolve só o algoritmo.** Alocação do grafo, impressão e
   liberação do resultado ficam fora da região medida.
3. **Operações muito rápidas são repetidas.** Uma única execução de
   microssegundos fica perto da resolução útil do relógio. Por isso:
   - Tarjan, armadilhas e os métodos do TSP repetem a chamada até somar
     **5 ms** e informam a **média por execução**;
   - no `escalabilidade`, cada amostra soma execuções até acumular **1 ms**
     (coluna `execucoes_por_amostra` do CSV).
4. **Aquecimento descartado.** O `escalabilidade` faz uma execução de
   aquecimento por (algoritmo, N) antes de medir; o `make experimentos`
   executa cada arquivo uma vez com `--sem-csv` antes da medição, para que a
   leitura medida seja a do *parser*, e não a do disco frio.
5. **Rodadas intercaladas e mediana.** O `escalabilidade` mede, em cada uma
   das 30 rodadas, todos os algoritmos em todos os tamanhos. Uma interferência
   passageira do sistema operacional se espalha por todos os pontos em vez de
   distorcer um único N. A estatística principal é a **mediana**, com os
   quartis **P25–P75** (barras de erro dos gráficos), média, desvio padrão e
   mínimo.
6. **Contagem exata da carga.** Todo resultado informa V e E efetivamente
   carregados (o programa imprime e grava os dois; a leitura rejeita linhas
   malformadas, vértices fora do intervalo e pesos inválidos).
7. **Memória** é calculada pelas funções `*_memoria()` de cada módulo a partir
   do que foi efetivamente alocado (estrutura + vetores auxiliares).

## 4. Testes de escalabilidade (`scripts/escalabilidade.c`)

### Subconjuntos do grafo real

Os subconjuntos **não são sintéticos**: são recortes contíguos da malha real
do centro de São Paulo (`dados/real/sp_centro_valorado.txt`).

- Uma BFS parte da garagem da frota (vértice 5598) e percorre as ruas **sem
  considerar o sentido**; os **N primeiros vértices descobertos** formam o
  subconjunto.
- O subgrafo **induzido** mantém todas as arestas entre esses vértices, com
  seus pesos. A densidade se mantém estável (E/V ≈ 1,35, como no grafo
  inteiro).
- Tamanhos: N = 100, 250, 500, 1.000, 2.000, 3.000, 4.000, 5.000 e 6.039
  (grafo completo).

### Algoritmos medidos

| Algoritmo | Estrutura | Complexidade teórica usada na verificação |
|---|---|---|
| Construção da estrutura | lista | O(V + E) |
| Construção da estrutura | matriz | O(V²) |
| Tarjan (CFCs) | lista | O(V + E) |
| Armadilhas (CFCs terminais) | lista | O(V + E) |
| Dijkstra do projeto (seleção linear) | lista | O(V² + E) |
| Dijkstra do projeto (seleção linear) | matriz | O(V²) |
| Dijkstra com min-heap | lista | O((V + E) log V) |
| Bellman-Ford | lista | O(V · E) |
| Kruskal (union-find) | lista | O(E log E) |
| Prim com min-heap | lista | O((V + E) log V) |
| Prim por varredura | matriz | O(V²) |

### Verificação assintótica

Ao final, o programa imprime duas medidas que comparam o tempo com a teoria:

- **Expoente empírico:** inclinação da reta de mínimos quadrados de
  log(tempo) × log(N), para N ≥ 500. Um algoritmo linear tende a 1; um
  quadrático, a 2.
- **Razão normalizada:** `[t(N)/f(N)] / [t(N_total)/f(N_total)]`, em que f é a
  complexidade teórica. Se o algoritmo segue f, a razão fica perto de 1 em
  todos os N.

Uso direto (fora do `make`):

```bash
make escalabilidade
./escalabilidade dados/real/sp_centro_valorado.txt [repeticoes=30] [semente=5598]
```

### Gráficos gerados (`scripts/gerar_graficos_escalabilidade.py`)

| Arquivo | Conteúdo |
|---|---|
| `escalabilidade_linear.png` | algoritmos O(V+E), O(E log E) e O((V+E) log V), com barras P25–P75 |
| `escalabilidade_quadratica.png` | algoritmos O(V²) e Bellman-Ford |
| `dijkstra_heap_vs_linear.png` | Dijkstra com min-heap × seleção linear (lista e matriz) |
| `escalabilidade_loglog.png` | todos em escala log-log, com retas de inclinação 1 e 2 |
| `escalabilidade_memoria.png` | memória da lista × matriz e das estruturas auxiliares |

## 5. Grafos sintéticos da Fase I (`dados/gerados/`)

Mantidos para a comparação lista × matriz em grafos mais densos (E ≈ 4·V):

| Teste | V | E |
|---|---|---|
| T1 | 100 | 400 |
| T2 | 500 | 2.000 |
| T3 | 1.000 | 4.000 |
| T4 | 5.000 | 20.000 |
| T5 | 10.000 | 40.000 |

Gerados por `scripts/gerar_grafo.c`: 80% das arestas em ciclos (formam CFCs e
armadilhas) e 20% aleatórias. Os gráficos `tempo_leitura.png`,
`tempo_tarjan.png`, `tempo_armadilhas.png` e `memoria_lista.png` usam esses
arquivos.

> Tarjan e a análise de armadilhas percorrem os vizinhos de cada vértice. No
> modo `--matriz`, o programa deriva uma lista da matriz (fora do tempo
> medido) e roda os dois algoritmos sobre ela. A diferença entre as curvas
> "lista" e "modo matriz" vem só da ordem e da localidade dos nós, não de
> algoritmos diferentes.

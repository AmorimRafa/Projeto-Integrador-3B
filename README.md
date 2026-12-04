# 🚇 Projeto Integrador 3B — Transportes Urbanos

Projeto desenvolvido para a disciplina **CCO096 — Projeto Integrador 3B (Teoria dos Grafos)**, do **Centro Universitário IESB** (Turma **CCODM3B**, Prof. **José Reginaldo de Sousa Mendes Júnior**), com o objetivo de aplicar conceitos de grafos na análise de problemas relacionados aos transportes urbanos e tráfego.

## 🎯 Objetivo

Modelar uma rede de transportes urbanos utilizando grafos e desenvolver soluções computacionais em linguagem C para analisar sua conectividade, suas propriedades estruturais e a otimização de rotas.

## 📦 Escopo do Projeto

O projeto foi desenvolvido em duas fases:

- **Fase I — Topologia e Conectividade:** construção das estruturas de dados, representação do grafo e análise de conectividade.
- **Fase II — Análise de Rotas e Otimização:** inclusão de pesos e custos para análise de rotas e problemas de otimização.

O problema específico: **malha viária como grafo direcionado, com detecção de "armadilhas de trânsito" via CFCs (Tarjan)** na Fase I, e **roteirização de uma frota (Caixeiro Viajante) sobre a malha valorada** na Fase II.

## 🧩 Tecnologias

- Linguagem C (C11)
- Python 3 (scripts de preparação de dados e gráficos)
- Docker / docker compose (imagem `gcc:15`)
- Git e GitHub
- GitHub Issues e branches
- Dados do OpenStreetMap (extrato do centro de São Paulo)

## 🚀 Início rápido

Guia completo, passo a passo: [`COMO_EXECUTAR.md`](COMO_EXECUTAR.md).

Em **qualquer ambiente com `gcc` e `make`** (Linux, WSL, ou o container do
projeto), dentro da pasta do repositório:

```bash
make          # compila o programa (./grafo) e os testes
make run      # executa o estudo completo no dataset real e mostra tudo no terminal
```

Sem Docker nem `make` instalados na máquina? Suba o container do projeto
(imagem `gcc:15`, que já tem os dois):

```bash
git clone https://github.com/AmorimRafa/Projeto-Integrador-3B.git
cd Projeto-Integrador-3B
docker compose run --rm app bash   # abre um terminal no container, em /app
make && make run
```

Com `gcc` mas sem `make`, o programa compila com um único comando:

```bash
gcc -std=c11 -O2 -Icabecalhos -o grafo fontes/*.c -lm
```

| Comando | O que faz |
|---|---|
| `make` | compila `./grafo` e os programas de teste |
| `make run` | Fase I (lista × matriz), menor caminho, Caixeiro Viajante e comparação de algoritmos no grafo real, **só no console** (não altera `resultados/`) |
| `make check` | roda toda a suíte de testes (Fases I e II) |
| `make experimentos` | regenera **todos** os CSVs de `resultados/`, incluindo os testes de escalabilidade (~1 a 2 min) |
| `make graficos` | regenera os gráficos de `resultados/graficos/` (requer `python3`, `matplotlib` e `pandas`) |
| `make clean` | apaga os executáveis |

Sem Python na máquina, os gráficos podem ser gerados num container:

```bash
docker run --rm -v "$PWD:/app" -w /app python:3.12-slim \
  sh -c "pip install -q matplotlib pandas && python3 scripts/gerar_graficos.py && \
         python3 scripts/gerar_graficos_tsp.py && python3 scripts/gerar_graficos_escalabilidade.py"
```

## ▶️ Uso detalhado

### Fase I — Topologia e conectividade

```bash
./grafo dados/toy/cfc_simples.txt            # lista de adjacência
./grafo dados/toy/cfc_simples.txt --matriz   # matriz de adjacência
./grafo dados/toy/cfc_simples.txt --comparar # memória lado a lado

# dataset real (centro de SP)
./grafo dados/real/sp_centro.txt
```

### Fase II — Rotas e otimização

```bash
# dataset real valorado (tempo de viagem em milissegundos)
./grafo dados/real/sp_centro_valorado.txt

# menor caminho entre dois vértices (custo em ms e percurso)
./grafo dados/toy/rotas_valoradas.txt --origem 0 --destino 3
./grafo dados/toy/rotas_valoradas.txt --matriz --origem 0 --destino 3

# carrega e valida os pontos de interesse da roteirização (depósito + paradas)
# e calcula a matriz de custos (menor tempo entre cada par de pontos)
./grafo dados/real/sp_centro_valorado.txt --pontos dados/pontos/sp_centro_pontos.txt

# resolve o Caixeiro Viajante da frota (força bruta x backtracking, k = 3..12)
# e grava os tempos em resultados/tsp.csv; compara com a heurística gulosa
./grafo dados/real/sp_centro_valorado.txt --pontos dados/pontos/sp_centro_pontos.txt --tsp

# experimento comparativo: Dijkstra (Min-Heap x Vetor/Matriz), Bellman-Ford,
# Kruskal e Prim, com média e desvio padrão em N repetições
# (registrado em resultados/resultados_fase2.csv). A origem 5598 (garagem da
# frota) e o destino 140 (Mackenzie) estão na maior CFC do recorte.
./grafo dados/real/sp_centro_valorado.txt --fase2 --origem 5598 --destino 140 --repeticoes 10 --comparar
```

Em todos os modos, o programa mostra no terminal:
- o dataset, a representação usada e a quantidade de vértices e arestas carregados (RF01);
- o tempo de leitura e de construção da estrutura e a memória ocupada;
- o tempo (ms) e a memória auxiliar de cada algoritmo executado;
- ao final, um **resumo de desempenho** com todas as etapas executadas (RF03).

Com `--comparar`, mostra também a memória e o tempo de construção da lista e da matriz lado a lado (RF02).

Opções da linha de comando:

| Opção | Efeito |
|---|---|
| `--matriz` | usa matriz de adjacência (padrão: lista de adjacência) |
| `--comparar` | compara a memória de lista x matriz e das estruturas auxiliares dos algoritmos |
| `--origem N --destino M` | menor caminho entre dois vértices (Dijkstra); devem ser usadas juntas |
| `--fase2` | após a Fase I, compara Dijkstra, Bellman-Ford, Kruskal e Prim (aceita `--origem`, `--destino`, `--repeticoes`) |
| `--repeticoes N` | número de repetições do experimento `--fase2` (padrão 10) |
| `--pontos <arquivo>` | carrega e valida os pontos de interesse e calcula a matriz de custos |
| `--tsp` | resolve o Caixeiro Viajante, exato e guloso (exige `--pontos`) |
| `--sem-csv` | mostra tudo no terminal, mas não grava nada em `resultados/` |

### Testes de escalabilidade

```bash
make escalabilidade
./escalabilidade dados/real/sp_centro_valorado.txt 30   # 30 rodadas (padrão)
```

Mede 11 algoritmos (construção lista/matriz, Tarjan, armadilhas, Dijkstra
com seleção linear e com min-heap, Bellman-Ford, Kruskal e Prim) em
subconjuntos do grafo real com **N = 100, 250, 500, 1.000, 2.000, 3.000,
4.000, 5.000 e 6.039** vértices. Imprime a mediana, os quartis e a memória
de cada um, e no final o **expoente empírico** de crescimento comparado à
complexidade teórica. Os dados vão para `resultados/escalabilidade.csv`.
Protocolo em `documentacao/testes_desempenho.md`; resultados e discussão em
`documentacao/resultados.md`.

### Geração dos dados

```bash
# versão valorada da Fase II (tempo em milissegundos)
python3 scripts/osm_para_grafo.py dados/real/sp_centro.osm \
  dados/real/sp_centro_valorado.txt --valorado

# métrica alternativa com pesos reais: distância (m) ou tempo (s)
python3 scripts/osm_para_grafo.py dados/real/sp_centro.osm \
  dados/real/sp_centro_ponderado.txt --ponderado distancia

# arquivo de pontos de interesse a partir do extrato OSM
python3 scripts/gerar_pontos_interesse.py dados/real/sp_centro.osm \
  dados/pontos/sp_centro_pontos.txt
```

### Testes

Todos os testes rodam com `make check`. Individualmente:

```bash
# Fase I
gcc -Wall -Wextra -Icabecalhos -o /tmp/t1 testes/test_cfc.c fontes/io.c fontes/lista_adj.c fontes/matriz_adj.c fontes/graph.c fontes/scc.c fontes/dfs.c
/tmp/t1 dados/toy/cfc_simples.txt 3
gcc -Wall -Wextra -Icabecalhos -o /tmp/t2 testes/test_armadilha.c fontes/io.c fontes/lista_adj.c fontes/scc.c fontes/armadilha.c
/tmp/t2 dados/toy/cfc_simples.txt

# Fase II — grafo valorado (lista, matriz, leitura e validação de pesos)
gcc -Wall -Wextra -Icabecalhos -o /tmp/t3 testes/test_lista_peso.c fontes/lista_adj.c
/tmp/t3
gcc -Wall -Wextra -Icabecalhos -o /tmp/t4 testes/test_matriz_peso.c fontes/matriz_adj.c
/tmp/t4
gcc -Wall -Wextra -Icabecalhos -o /tmp/t5 testes/test_io_valorado.c \
  fontes/io.c fontes/graph.c fontes/lista_adj.c fontes/matriz_adj.c
/tmp/t5
gcc -Wall -Wextra -Icabecalhos -o /tmp/t6 testes/test_validacao_pesos.c \
  fontes/io.c
/tmp/t6

# Fase II — Dijkstra (inicialização, seleção, relaxamento, execução, caminho, validação)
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

# Fase II — roteirização (pontos, matriz de custos, TSP)
gcc -Wall -Wextra -Icabecalhos -o /tmp/t13 testes/test_pontos.c fontes/pontos.c \
  fontes/scc.c fontes/graph.c fontes/lista_adj.c fontes/matriz_adj.c
/tmp/t13
gcc -Wall -Wextra -Icabecalhos -o /tmp/t14 testes/test_custos.c fontes/custos.c \
  fontes/pontos.c fontes/scc.c fontes/dijkstra.c fontes/graph.c \
  fontes/lista_adj.c fontes/matriz_adj.c
/tmp/t14
gcc -Wall -Wextra -Icabecalhos -o /tmp/t15 testes/test_tsp.c fontes/tsp.c \
  fontes/custos.c fontes/pontos.c fontes/scc.c fontes/dijkstra.c \
  fontes/graph.c fontes/lista_adj.c fontes/matriz_adj.c
/tmp/t15

# Fase II — Dijkstra (heap/vetor/matriz), Bellman-Ford, Kruskal e Prim
gcc -Wall -Wextra -Icabecalhos -o /tmp/t16 testes/test_fase2.c fontes/caminho_minimo.c \
  fontes/agm.c fontes/io.c fontes/lista_adj.c fontes/matriz_adj.c -lm
/tmp/t16 dados/toy/rotas_valoradas.txt
```

Gerar gráficos:

```bash
gcc -o /tmp/graf scripts/gerar_graficos.c
/tmp/graf resultados/resultados.csv resultados/graficos/tarjan.svg
```

## 📁 Estrutura

```
cabecalhos/   headers (.h): graph, lista_adj, matriz_adj, io, dfs, scc,
              armadilha, dijkstra, pontos, custos, tsp, caminho_minimo, agm,
              metricas, registro
fontes/       implementações (.c) + main.c
testes/       programas de teste (Fase I: test_cfc, test_armadilha;
              Fase II: pesos, Dijkstra, pontos, custos, TSP e test_fase2)
dados/        toy/ (grafos pequenos e pontos de teste), gerados/ (desempenho),
              real/ (dataset OSM de SP, com versão valorada),
              pontos/ (pontos de interesse da roteirização)
documentacao/ modelo, formato_entrada, datasets, armadilha, metodologia,
              analise_complexidade, testes_desempenho, resultados,
              analise_variaveis_pesos, modelo_pesos, dijkstra,
              pontos_interesse, modelo_custos, tsp,
              comparacao_estruturas_otimizacao
resultados/   resultados.csv (Fase I), resultados_fase2.csv, tsp.csv,
              comparacao_tsp.csv, escalabilidade.csv + graficos/
scripts/      escalabilidade.c (testes de estresse), comparar_tsp.c,
              gerar_grafo.c, gerar_graficos.py, gerar_graficos_tsp.py,
              gerar_graficos_escalabilidade.py, analise_sp.c,
              osm_para_grafo.py, gerar_pontos_interesse.py
Makefile      make, make run, make check, make experimentos, make graficos
compose.yml   ambiente docker (imagem gcc:15)
```

## 🔬 Fase I — Topologia e Conectividade

- Definição do problema e do dataset.
- Modelagem da rede de transportes como um grafo direcionado.
- Implementação de lista e matriz de adjacência.
- Implementação de algoritmos de busca (DFS).
- Análise de conectividade forte utilizando o algoritmo de Tarjan.
- Detecção de **armadilhas de trânsito** (CFCs terminais).
- Comparação de desempenho e consumo de memória.

## 🛣️ Fase II — Análise de Rotas e Otimização

A Fase II reaproveita a topologia da Fase I e acrescenta **pesos nas arestas**, **menor caminho** e um **problema de otimização NP-difícil** sobre a malha viária.

### 1. Modelo de pesos

- As arestas são valoradas pelo **tempo estimado de viagem**, em **milissegundos inteiros** (`w(e) ≥ 1`).
- Cálculo: distância Haversine entre nós consecutivos da via ÷ velocidade (`maxspeed` do OSM, ou velocidade padrão da classe `highway`).
- O arquivo valorado (`dados/real/sp_centro_valorado.txt`) tem **os mesmos 6.039 vértices e 8.154 arestas** do grafo da Fase I.
- Lista e matriz de adjacência passaram a armazenar pesos; a leitura e a validação de consistência dos pesos foram implementadas.
- Detalhes em `documentacao/analise_variaveis_pesos.md` e `documentacao/modelo_pesos.md`.

### 2. Algoritmo de Dijkstra

- Estruturas de distância, predecessores e visitados; seleção do menor vértice; relaxamento de arestas; controle de visitados; reconstrução do caminho.
- Funciona com **lista e matriz de adjacência**.
- Consulta de menor caminho entre dois pontos via `--origem` e `--destino` (custo em ms e percurso).
- Resultados **validados contra Floyd-Warshall** (`testes/test_dijkstra_validacao.c`).
- Detalhes em `documentacao/dijkstra.md`.

### 3. Pontos de interesse da roteirização

- Conjunto `P` de **K pontos** (`2 ≤ K ≤ 16`): um **depósito** (garagem da frota) e as **paradas** a visitar.
- O arquivo real usa **K = 12** locais da região da Paulista / Consolação / Bela Vista (MASP, Parque Trianon, Estação Consolação, Mackenzie, etc.), associados à interseção mais próxima da maior CFC.
- Todos os pontos precisam estar na **mesma CFC** para que exista rota fechada. Essa condição é verificada reaproveitando o **Tarjan da Fase I**.
- Detalhes em `documentacao/pontos_interesse.md`.

### 4. Modelo de custos

- O custo entre dois pontos é o **menor tempo de viagem** entre eles, calculado pelo Dijkstra.
- Executa-se **um Dijkstra por ponto de origem** (K execuções, e não K²) para montar a matriz de custos `K × K`.
- Como há vias de mão única, `c(i, j) ≠ c(j, i)`: o problema é um **TSP assimétrico (ATSP)**.
- Função objetivo: minimizar o tempo total do circuito fechado que sai do depósito, visita todas as paradas uma vez e retorna.
- Detalhes em `documentacao/modelo_custos.md`.

### 5. Caixeiro Viajante da frota (solução exata)

Duas soluções exatas, com o depósito fixo (`(K-1)!` rotas candidatas):

| Método | Ideia | Limite |
|---|---|---|
| **Força bruta** | enumera todas as permutações (próxima permutação lexicográfica, sem recursão) | `k ≤ 12` |
| **Backtracking com poda** (branch and bound) | constrói a rota parada a parada e descarta ramos que já não superam a melhor rota conhecida | `k ≤ 16` |

Os dois métodos retornam o **mesmo custo ótimo**, o que é conferido pelo programa. Detalhes em `documentacao/tsp.md`.

#### Resultados no recorte real (lista de adjacência)

| k | Custo ótimo | Força bruta (ms) | Rotas (FB) | Backtracking (ms) | Nós (BT) |
|---:|---:|---:|---:|---:|---:|
| 3 | 369,4 s | 0,0001 | 2 | 0,0001 | 5 |
| 4 | 451,9 s | 0,0002 | 6 | 0,0001 | 16 |
| 5 | 507,4 s | 0,0005 | 24 | 0,0004 | 63 |
| 6 | 737,2 s | 0,0027 | 120 | 0,0015 | 192 |
| 7 | 806,8 s | 0,018 | 720 | 0,009 | 876 |
| 8 | 856,3 s | 0,153 | 5.040 | 0,038 | 3.259 |
| 9 | 1.138,4 s | 1,36 | 40.320 | 0,63 | 21.114 |
| 10 | 1.253,0 s | 13,47 | 362.880 | 4,56 | 127.433 |
| 11 | 1.315,1 s | 160,15 | 3.628.800 | 28,48 | 677.050 |
| 12 | 1.405,4 s | 1.830,67 | 39.916.800 | 213,90 | 4.742.443 |

Principais conclusões:

- **Crescimento fatorial:** passar de `k` para `k + 1` multiplica o trabalho por ≈ `k + 1` (medido: ×11,9 de 10 para 11 e ×11,4 de 11 para 12); `k = 13` levaria ≈ 24 s e `k = 16` levaria dias, o que justifica o limite adotado e motiva heurísticas para instâncias maiores.
- **Efeito da poda:** em `k = 12`, o backtracking expande 4,7 milhões de nós contra 39,9 milhões de rotas da força bruta e é ≈ 8,6× mais rápido. A poda reduz a base, mas não muda a classe de complexidade.
- **Assimetria:** a rota ótima e o seu sentido inverso têm custos diferentes; um modelo simétrico daria uma estimativa errada.
- **Memória:** desprezível (≈ 340 bytes de estruturas auxiliares em `k = 12`). O gargalo é o tempo, não a memória.
- **Rota ótima com 12 pontos:** 1.405,4 s (≈ 23,4 min). Os tempos por trecho estão em `documentacao/tsp.md`.

Os tempos medidos ficam em `resultados/tsp.csv`.

### 6. Heurística gulosa (vizinho mais próximo)

A partir do depósito, vai sempre à parada não visitada mais próxima e retorna ao final. Roda em `O(k²)`, sem garantia de otimalidade: em `k = 12` a rota custa **1.559,2 s**, **10,9% acima** do ótimo (1.405,4 s). Detalhes em `documentacao/tsp.md`.

### 7. Algoritmos complementares de caminho mínimo e AGM

Para a análise comparativa de estruturas e estratégias (`--fase2`):

- **Dijkstra** com Min-Heap binário (`O((V + E) log V)`), com varredura linear sobre a lista (`O(V² + E)`) e sobre a matriz (`O(V²)`);
- **Bellman-Ford** (`O(V · E)`), com detecção de ciclos negativos;
- **Kruskal** com *Union-Find* (`O(E log E)`) e **Prim** com Min-Heap (`O((V + E) log V)`) e sobre a matriz (`O(V²)`), sobre a topologia não direcionada subjacente.

Cada algoritmo é executado `N` vezes; tempos (média ± desvio padrão) e memória auxiliar ficam em `resultados/resultados_fase2.csv`. Detalhes em `documentacao/comparacao_estruturas_otimizacao.md` e `documentacao/analise_complexidade.md`.

## 👥 Integrantes

| Integrante | GitHub |
|---|---|
| Pedro Rocha | [Pedr-ol](https://github.com/Pedr-ol) |
| Rafael Amorim | [AmorimRafa](https://github.com/AmorimRafa) |
| Caio Leandro | [CFLeandro](https://github.com/CFLeandro) |
| Mauricio da Paixão | [maumaukkj](https://github.com/maumaukkj) |

## 📌 Status do Projeto

✅ Fase I concluída.
✅ Fase II concluída — modelagem de pesos, Dijkstra, pontos de interesse, matriz de custos e Caixeiro Viajante da frota (força bruta x backtracking x heurística gulosa).

## 📄 Documentação

A documentação técnica está em `documentacao/`. Para a Fase II, veja em especial `modelo_pesos.md`, `dijkstra.md`, `pontos_interesse.md`, `modelo_custos.md` e `tsp.md`. O protocolo de medição está em `testes_desempenho.md`, e todos os resultados experimentais (Fase I, escalabilidade, Fase II e TSP) em `resultados.md`.

Artigos científicos no padrão SBC: Fase I em `artigo_armadilhas_de_transito_fase_1.pdf` e Fase II em `testes/artigo_transportes_urbanos_fase_2.pdf`.

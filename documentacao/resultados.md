# Resultados Experimentais — Fases I e II

Todos os números abaixo foram gerados por `make experimentos` (protocolo em
`documentacao/testes_desempenho.md`) e estão nos CSVs de `resultados/`. Os
gráficos estão em `resultados/graficos/` (`make graficos`).

## Ambiente

- Compilador: gcc 15 (container `gcc:15`), `-std=c11 -O2 -Wall -Wextra -Werror`.
- Sistema: Linux (container Docker sobre Windows 11). Os tempos absolutos
  dependem da máquina; o que se compara são as **tendências** e as
  **proporções** entre algoritmos e estruturas.
- Dataset real: centro de São Paulo (OpenStreetMap), **6.039 vértices e
  8.154 arestas** dirigidas (RF01). Grafo valorado: tempo de viagem em ms.

## 1. Fase I — conectividade forte

### 1.1 Dataset real (`resultados/resultados.csv`)

| Métrica | Lista | Matriz |
|---|---:|---:|
| Vértices / arestas carregados | 6.039 / 8.154 | 6.039 / 8.154 |
| Leitura + validação (ms) | 7,38 | 7,93 |
| Memória da estrutura (bytes) | 178.792 | 145.926.412 |
| Tarjan (ms, média de execuções) | 0,34 | 0,43 |
| Armadilhas (ms, média de execuções) | 0,11 | 0,17 |
| CFCs / armadilhas terminais | 979 / 60 | 979 / 60 |

- A maior CFC tem 4.786 vértices (~79% da rede): o centro de SP é
  essencialmente uma região coesa para dirigir.
- As **60 CFCs terminais** são as armadilhas de trânsito: quem entra não
  consegue sair respeitando o sentido das vias.
- A matriz ocupa **816×** a memória da lista. A densidade do grafo é de apenas
  0,022% (E ≪ V²).

### 1.2 Grafos sintéticos (E ≈ 4·V)

| Teste | V | E | Leitura lista (ms) | Tarjan lista (ms) | Armadilhas lista (ms) | Memória lista (B) | Memória matriz (B) |
|---|---:|---:|---:|---:|---:|---:|---:|
| T1 | 100 | 400 | 0,23 | 0,003 | 0,0008 | 7.216 | 40.816 |
| T2 | 500 | 2.000 | 0,80 | 0,018 | 0,0044 | 36.016 | 1.004.016 |
| T3 | 1.000 | 4.000 | 1,46 | 0,038 | 0,0085 | 72.016 | 4.008.016 |
| T4 | 5.000 | 20.000 | 7,50 | 0,355 | 0,1447 | 360.016 | 100.040.016 |
| T5 | 10.000 | 40.000 | 15,80 | 0,972 | 0,2815 | 720.016 | 400.080.016 |

| Teste | CFCs | Armadilhas terminais |
|---|---:|---:|
| T1 | 1 | 1 |
| T2 | 39 | 23 |
| T3 | 18 | 7 |
| T4 | 114 | 66 |
| T5 | 233 | 129 |

- A **leitura** cresce linearmente: de T3 para T5 (10× os dados) o tempo sobe
  10,8×. A validação de arestas duplicadas, que era O(E²), passou a O(E log E)
  (ordenação), e por isso a curva deixou de ser quadrática.
- Tarjan e armadilhas crescem com V + E, e todos os tempos aumentam de forma
  monotônica com o tamanho (gráficos `tempo_tarjan.png` e
  `tempo_armadilhas.png`).
- Memória: a lista cresce com V + E (16 + 8V + 16E bytes) e a matriz com V²
  (16 + 8V + 4V² bytes). Em T5 a matriz já ocupa ~400 MB, **556×** a lista.
- Os grafos sintéticos têm muitas CFCs pequenas porque 80% das arestas formam
  ciclos curtos: é um cenário pensado para exercitar o algoritmo, diferente da
  cidade real (uma CFC gigante).

> No modo matriz, Tarjan e armadilhas rodam sobre a lista derivada da matriz
> (ver `testes_desempenho.md`); a diferença de tempo entre "lista" e "modo
> matriz" nessas duas colunas não reflete algoritmos diferentes.

## 2. Testes de escalabilidade (`resultados/escalabilidade.csv`)

Subconjuntos contíguos do grafo real (BFS a partir da garagem), 30 rodadas
intercaladas, **mediana** em ms.

### 2.1 Tempo por tamanho (mediana, ms)

| Algoritmo | Estrutura | N=100 | N=500 | N=1.000 | N=2.000 | N=4.000 | N=6.039 |
|---|---|---:|---:|---:|---:|---:|---:|
| Construção | lista | 0,0024 | 0,023 | 0,047 | 0,097 | 0,198 | 0,268 |
| Construção | matriz | 0,0031 | 0,461 | 2,511 | 11,16 | 49,07 | 113,51 |
| Tarjan (CFCs) | lista | 0,0017 | 0,011 | 0,024 | 0,059 | 0,163 | 0,230 |
| Armadilhas | lista | 0,0008 | 0,0034 | 0,0072 | 0,016 | 0,049 | 0,083 |
| Dijkstra (seleção linear) | lista | 0,0097 | 0,292 | 1,049 | 4,246 | 17,87 | 38,40 |
| Dijkstra (seleção linear) | matriz | 0,0270 | 0,784 | 3,039 | 12,69 | 50,62 | 107,11 |
| Dijkstra (min-heap) | lista | 0,0029 | 0,020 | 0,049 | 0,163 | 0,413 | 0,564 |
| Bellman-Ford | lista | 0,0029 | 0,050 | 0,165 | 0,572 | 1,829 | 3,644 |
| Kruskal (union-find) | lista | 0,0116 | 0,105 | 0,259 | 0,567 | 1,334 | 2,054 |
| Prim (min-heap) | lista | 0,0124 | 0,111 | 0,202 | 0,512 | 1,162 | 1,825 |
| Prim (varredura) | matriz | 0,0333 | 0,999 | 4,646 | 27,70 | 150,79 | 367,59 |

(Os tamanhos 250, 3.000 e 5.000, os quartis, a média e o desvio padrão estão
no CSV.)

### 2.2 Verificação assintótica (N ≥ 500)

| Algoritmo | Estrutura | Teórica | Expoente empírico | Leitura |
|---|---|---|---:|---|
| Construção | lista | O(V+E) | 1,01 | linear, como previsto |
| Construção | matriz | O(V²) | 2,21 | quadrática (+ efeito de cache) |
| Tarjan (CFCs) | lista | O(V+E) | 1,27 | quase linear (ver 2.3) |
| Armadilhas | lista | O(V+E) | 1,30 | quase linear (ver 2.3) |
| Dijkstra (seleção linear) | lista | O(V²+E) | 1,99 | quadrática, como previsto |
| Dijkstra (seleção linear) | matriz | O(V²) | 2,01 | quadrática, como previsto |
| Dijkstra (min-heap) | lista | O((V+E) log V) | 1,41 | quase linear |
| Bellman-Ford | lista | O(V·E) | 1,72 | abaixo de V·E (ver 2.3) |
| Kruskal | lista | O(E log E) | 1,21 | E log E, como previsto |
| Prim (min-heap) | lista | O((V+E) log V) | 1,18 | (V+E) log V, como previsto |
| Prim (varredura) | matriz | O(V²) | 2,40 | quadrática (+ efeito de cache) |

Com E/V ≈ 1,35, O(V+E) equivale a O(N), e O(V²) a O(N²). O grupo linear
(expoente entre 1,0 e 1,4) e o grupo quadrático (entre 2,0 e 2,4) ficam
claramente separados: veja `escalabilidade_loglog.png`, com as retas de
referência de inclinação 1 e 2.

### 2.3 Discussão dos desvios

- **Algoritmos lineares com expoente um pouco acima de 1 (Tarjan,
  armadilhas, Dijkstra com heap).** Em N ≤ 1.000 todos os vetores cabem nas
  caches L1/L2 e cada operação é mais barata. Conforme N cresce, os dados vão
  para níveis de memória mais lentos e o custo por vértice sobe até
  estabilizar: a razão normalizada vai de ~0,5 (N = 500) para ~1,0 a partir de
  N ≈ 3.000. É um efeito de constante (hierarquia de memória), não de
  complexidade: o expoente segue muito abaixo de 2.
- **Matriz com expoente acima de 2 (construção 2,21; Prim 2,40).** A matriz
  ocupa 4V² bytes: 4 MB em N = 1.000 e 146 MB em N = 6.039. Ela deixa de
  caber em cache e cada acesso passa a depender da memória principal, o que
  soma um fator crescente ao custo quadrático.
- **Bellman-Ford abaixo de V·E (1,72).** A implementação para assim que uma
  rodada não relaxa nenhuma aresta. O número de rodadas é limitado pela
  quantidade de arestas do caminho mínimo mais longo, e não por V. Por isso a
  razão normalizada cai de 2,0 para 1,0 ao longo dos tamanhos: o pior caso
  O(V·E) não ocorre numa malha viária.

### 2.4 Lista × matriz e estratégias (N = 6.039)

- **Memória:** lista 178.792 B × matriz 145.926.412 B (**816×**). As
  estruturas auxiliares de todos os algoritmos ficam entre 7,8 KB e 296 KB
  (`escalabilidade_memoria.png`).
- **Construção:** lista 0,27 ms × matriz 113,5 ms (**~420×**).
- **Dijkstra:** min-heap 0,56 ms × seleção linear na lista 38,4 ms (**68×**)
  × seleção linear na matriz 107,1 ms (**190×**) — `dijkstra_heap_vs_linear.png`.
  O Dijkstra do projeto usa seleção linear porque foi implementado passo a
  passo pelas issues da Fase II; a versão com heap mostra o ganho de trocar a
  estrutura de seleção.
- **AGM:** Prim com heap 1,8 ms × Prim na matriz 367,6 ms (**~200×**); Kruskal
  2,1 ms.

## 3. Fase II — comparação no grafo inteiro (`resultados/resultados_fase2.csv`)

Origem 5598 (garagem), destino 140 (Mackenzie), 30 repetições, média ± desvio
padrão em ms.

| Algoritmo | Modo lista | Modo matriz |
|---|---:|---:|
| Dijkstra (min-heap) | 1,11 ± 0,33 | 0,69 ± 0,13 |
| Dijkstra (seleção linear: lista / matriz) | 64,64 ± 14,85 | 85,07 ± 11,34 |
| Bellman-Ford | 6,30 ± 1,70 | 5,28 ± 1,02 |
| Kruskal | 2,37 ± 0,61 | 2,20 ± 0,32 |
| Prim (heap na lista / varredura na matriz) | 2,15 ± 0,72 | 404,50 ± 65,05 |
| Custo da AGM (ms de viagem) | 10.786.181 | 10.786.181 |

- Os dois Dijkstra dão o mesmo menor caminho de 5598 a 140: **303.523 ms**
  (≈ 5 min), em lista e em matriz. Kruskal e Prim dão a mesma AGM.
- Os valores absolutos diferem um pouco da seção 2 porque aqui cada
  repetição é uma execução única com a média, enquanto lá a estatística é a
  mediana de amostras calibradas. As proporções entre os algoritmos são as
  mesmas.

## 4. Caixeiro Viajante da frota

### 4.1 Exatos (`resultados/tsp.csv`, lista de adjacência)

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

- **Crescimento fatorial:** de k = 10 para 11 a força bruta fica 11,9× mais
  lenta, e de 11 para 12, 11,4×, perto do fator teórico k − 1 (10 e 11).
- **Poda:** em k = 12 o backtracking expande 4,7 milhões de nós contra 39,9
  milhões de rotas e é **8,6× mais rápido**. A vantagem cresce com k, mas a
  classe de complexidade continua exponencial.

### 4.2 Exato × heurística gulosa (`resultados/comparacao_tsp.csv`)

| k | Ótimo (s) | Guloso (s) | Gap | Backtracking (ms) | Guloso (ms) |
|---:|---:|---:|---:|---:|---:|
| 4 | 451,9 | 480,7 | 6,4% | 0,0002 | 0,0001 |
| 6 | 737,2 | 791,6 | 7,4% | 0,0019 | 0,0001 |
| 8 | 856,3 | 932,0 | 8,8% | 0,045 | 0,0002 |
| 10 | 1.253,0 | 1.521,0 | 21,4% | 5,65 | 0,0002 |
| 12 | 1.405,4 | 1.559,2 | 10,9% | 270,43 | 0,0003 |

- O guloso (vizinho mais próximo, O(k²)) roda em **décimos de microssegundo**
  em qualquer k testado; em k = 12 é ~10⁶ vezes mais rápido que o
  backtracking.
- O preço é a qualidade: a rota gulosa fica de 0% a 21% acima do ótimo
  (10,9% em k = 12). Para frotas com poucas paradas, o exato é viável; para
  dezenas de paradas, só a heurística responde em tempo útil.
- Gráficos: `tsp_tempo_execucao.png`, `tsp_custo_comparacao.png`,
  `tsp_complexidade.png` e `tsp_memoria.png`.

## 5. Conclusões

1. Os algoritmos seguem a complexidade teórica nos testes de estresse: o
   grupo linear tem expoente entre 1,0 e 1,4 e o quadrático entre 2,0 e 2,4,
   com os desvios explicados por cache e pela parada antecipada do
   Bellman-Ford.
2. Em uma malha viária (E ≈ 1,35V), a lista de adjacência é a escolha certa: a
   matriz custa 816× mais memória e torna quadráticos algoritmos que seriam
   quase lineares.
3. Trocar a seleção linear do Dijkstra por um min-heap reduz o tempo em 68×
   no grafo inteiro, mantendo o mesmo resultado.
4. O Caixeiro Viajante exato só é viável até k ≈ 12; o backtracking com poda
   adia o limite, e a heurística gulosa troca 10–20% de custo por uma
   resposta instantânea.

# Comparação de Estruturas de Dados e Estratégias de Otimização

## 1. Lista de Adjacência vs. Matriz de Adjacência (Grafos Ponderados)

Na Fase II, cada aresta armazena um peso de ponto flutuante (`double`, 8 bytes):
- **Lista de Adjacência:** cada nó `NoViz` ocupa 24 bytes (`int v` com alinhamento de 8 bytes + `double peso` + `NoViz *prox`). Para $V = 10.000$ e $E = 40.000$ (`T5`), a lista consome **1.040.016 bytes (~0,99 MiB)**; para o centro de São Paulo ($V = 6.039, E = 8.154$), consome **244.024 bytes (~0,23 MiB)**.
- **Matriz de Adjacência:** mantém uma matriz `int` (4 bytes) e uma matriz `double` (8 bytes), totalizando $12V^2$ bytes. Em `T5`, exige **1.200.160.016 bytes (~1.144,6 MiB)** — **1.154 vezes mais memória** que a lista. No centro de São Paulo, exige **437.778.640 bytes (~417,5 MiB)** — **1.794 vezes mais memória**.

## 2. Estratégias de Otimização nos Algoritmos

1. **Fila de Prioridade (Min-Heap Binário) vs. Varredura Linear (`Dijkstra` e `Prim`):**
   - A substituição da busca linear pelo mínimo ($O(V)$ por extração) por um **Min-Heap Binário** indexado (`pos[v]`, $O(\log V)$ por atualização/extração) reduz o custo total de $O(V^2)$ para $O((V + E) \log V)$ com acréscimo de apenas $20V$ bytes de memória auxiliar.
2. **Dijkstra vs. Bellman-Ford:**
   - Embora o Bellman-Ford com parada antecipada tenha melhor caso $\Omega(E)$ em grafos acíclicos rasos, em malhas viárias cíclicas seu custo cresce como $O(V \cdot E)$, tornando-se dezenas a centenas de vezes mais lento que o Dijkstra com Min-Heap. O Bellman-Ford permanece indispensável apenas quando há pesos negativos (penalidades/bônus) ou necessidade de certificar ausência de ciclos negativos.
3. **Kruskal (Orientado a Arestas) vs. Prim (Orientado a Vértices):**
   - Em grafos esparsos, **Kruskal** ordena um vetor contíguo de arestas via `qsort` (alta localidade de cache) e resolve ciclos em tempo quase constante amortizado $O(\alpha(V))$ via *Union-Find* com compressão de caminho e união por posto, evitando o custo de simetrizar a lista de adjacência exigido pelo Prim.
4. **Otimizações Estruturais Aplicadas da Fase I para a Fase II:**
   - **Leitura e contagem de duplicadas (`io.c`):** substituição dos laços aninhados $O(E^2)$ por ordenação `qsort` em $O(E \log E)$, reduzindo o tempo em `T5` ($E = 40.000$) de segundos para poucos milissegundos.
   - **Detecção de armadilhas (`armadilha.c`):** substituição da busca linear $O(V \cdot C)$ pelo mapeamento direto `rep[c]` em $O(V + E)$, eliminando o pico anômalo observado no grafo de São Paulo ($C = 979$).
   - **Instrumentação (`metricas.c`):** adoção de `clock_gettime(CLOCK_MONOTONIC)` e média/desvio padrão em 10 repetições, eliminando o ruído de resolução de `clock()`.

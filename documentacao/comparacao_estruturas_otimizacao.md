# Comparação de Estruturas de Dados e Estratégias de Otimização

## 1. Lista de Adjacência vs. Matriz de Adjacência (Grafos Ponderados)

Na Fase II, cada aresta armazena o tempo de viagem como inteiro em milissegundos (`int`, 4 bytes):
- **Lista de Adjacência:** cada nó `NoViz` ocupa 16 bytes (`int v` + `int peso` + `NoViz *prox`), total $16 + 8V + 16E$ bytes. Para $V = 10.000$ e $E = 40.000$ (`T5`), a lista consome **720.016 bytes (~0,69 MiB)**; para o centro de São Paulo ($V = 6.039, E = 8.154$), consome **178.792 bytes (~0,17 MiB)**.
- **Matriz de Adjacência:** guarda o peso direto na matriz `int` (0 = sem aresta), total $16 + 8V + 4V^2$ bytes. Em `T5`, exige **400.080.016 bytes (~381,5 MiB)** — **556 vezes mais memória** que a lista. No centro de São Paulo, exige **145.926.412 bytes (~139,2 MiB)** — **816 vezes mais memória**.
- **Tempo:** nos testes de escalabilidade, a matriz também torna quadráticos os algoritmos que a percorrem: no grafo inteiro, construir a matriz leva 113,5 ms contra 0,27 ms da lista, e o Prim na matriz leva 367,6 ms contra 1,8 ms do Prim com heap na lista (`documentacao/resultados.md`, seção 2).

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
   - **Instrumentação (`metricas.c`):** adoção de `clock_gettime(CLOCK_MONOTONIC)` e média/desvio padrão em várias repetições, eliminando o ruído de resolução de `clock()`. Operações de microssegundos (Tarjan, armadilhas, TSP pequeno) são repetidas até somar 5 ms, e os testes de escalabilidade usam rodadas intercaladas com mediana (`documentacao/testes_desempenho.md`).
5. **Exato × heurística no Caixeiro Viajante:**
   - Em `k = 12`, a força bruta leva 1,83 s, o backtracking com poda 0,21 s e o guloso (vizinho mais próximo) ≈ 0,3 µs, com rota 10,9% acima do ótimo (`documentacao/resultados.md`, seção 4).

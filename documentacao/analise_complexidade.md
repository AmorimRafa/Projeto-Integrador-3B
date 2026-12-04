# Análise de Complexidade — Fases I e II

## 1. Estruturas de Dados (Grafo Direcionado Ponderado)

| Operação / Métrica | Lista de Adjacência (`ListaAdj`) | Matriz de Adjacência (`MatrizAdj`) |
|---|---|---|
| Alocação inicial | $O(V)$ | $O(V^2)$ |
| Inserção de aresta $(u, v, w)$ | $O(1)$ (inserção na cabeça) | $O(1)$ |
| Consulta de existência / peso $(u, v)$ | $O(\text{grau}^+(u))$ | $O(1)$ |
| Iteração sobre sucessores de $u$ | $O(\text{grau}^+(u))$ | $O(V)$ |
| Consumo de memória (bytes, 64 bits) | $16 + 8V + 24E \in \Theta(V + E)$ | $16 + 16V + 12V^2 \in \Theta(V^2)$ |

## 2. Algoritmos Implementados (Fases I e II)

| Etapa / Algoritmo | Estrutura Base | Complexidade de Tempo | Espaço Auxiliar | Observações |
|---|---|---|---|---|
| Leitura e contagem de duplicadas (`io.c`) | Vetor de pares + `qsort` | $O(E \log E)$ | $O(E)$ | Otimizado (era $O(E^2)$ na Fase I) |
| Componentes Fortemente Conexas (Tarjan) | `ListaAdj` | $\Theta(V + E)$ | $\Theta(V)$ | Uma única DFS |
| Análise de Armadilhas (`armadilha.c`) | `ListaAdj` + vetor `rep[]` | $\Theta(V + E)$ | $\Theta(C)$ | Otimizado (era $O(V \cdot C)$ na Fase I) |
| Dijkstra (Min-Heap Binário) | `ListaAdj` + `MinHeap` | $O((V + E) \log V)$ | $\Theta(V)$ ($36V$ B) | Exige $w(u, v) \ge 0$ |
| Dijkstra (Varredura Linear em Lista) | `ListaAdj` + vetor | $O(V^2 + E)$ | $\Theta(V)$ ($16V$ B) | Sem fila de prioridade |
| Dijkstra (Matriz de Adjacência) | `MatrizAdj` + vetor | $\Theta(V^2)$ | $\Theta(V)$ ($16V$ B) | Melhor apenas para $E \approx V^2$ |
| Bellman-Ford (Relaxamento + Ciclo Negativo) | `ListaAdj` | $O(V \cdot E)$ ($\Omega(E)$) | $\Theta(V)$ ($12V$ B) | Suporta $w(u, v) < 0$; parada antecipada |
| Árvore Geradora Mínima — Kruskal | `ListaAdj` + `qsort` + DSU | $O(E \log E)$ | $\Theta(V + E)$ ($8V + 16E$ B) | Union-Find com compressão e rank |
| Árvore Geradora Mínima — Prim (Min-Heap) | `ListaAdj` + `MinHeap` | $O((V + E) \log V)$ | $\Theta(V)$ ($36V$ B) | Opera sobre rede simetrizada |
| Árvore Geradora Mínima — Prim (Matriz) | `MatrizAdj` + vetor | $\Theta(V^2)$ | $\Theta(V)$ ($16V$ B) | Varredura quadrática de chaves |

## 3. Conclusão Assintótica para Malhas Viárias

Em redes viárias urbanas ($E \approx 1,35V$ no recorte real do centro de São Paulo e $E = 4V$ nos cenários sintéticos), o grafo é altamente esparso ($E \ll V^2$). Consequentemente, as abordagens baseadas em **lista de adjacência com estruturas logarítmicas** — **Dijkstra com Min-Heap** ($O((V + E)\log V)$), **Kruskal com Union-Find** ($O(E \log E)$) e **Prim com Min-Heap** ($O((V + E)\log V)$) — superam assintoticamente as variantes quadráticas ($O(V^2)$ e $O(V \cdot E)$), mantendo consumo de memória linear em $V + E$.

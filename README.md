# 🚇 Projeto Integrador 3B — Análise Topológica e Otimização de Rotas em Malhas Viárias

Projeto desenvolvido para a disciplina **CCO096 — Projeto Integrador 3B (Teoria dos Grafos)**, do **Centro Universitário IESB** (Turma **CCODM3B**, Prof. **José Reginaldo de Sousa Mendes Júnior**).

## 🎯 Objetivo e Escopo

Modelar a malha viária urbana como um grafo direcionado $G = (V, E)$ em linguagem **C11** e resolver problemas reais de mobilidade urbana em duas fases:

- **Fase I — Topologia e Conectividade:** representação em lista e matriz de adjacência, detecção de Componentes Fortemente Conexas (CFCs) via algoritmo de **Tarjan** e identificação de **armadilhas de trânsito** (CFCs terminais no DAG de condensação).
- **Fase II — Caminhos Mínimos, Árvore Geradora Mínima e Otimização:** extensão para grafos ponderados (distância geodésica em metros e tempo de percurso), implementação de **Dijkstra** (Min-Heap Binário, Vetor e Matriz), **Bellman-Ford** (com detecção de ciclos negativos), **Kruskal** (*Union-Find*) e **Prim** (Min-Heap Binário e Matriz), instrumentação de memória e tempo multi-repetição e análise comparativa de complexidade.

## 🚀 Como Compilar e Executar

```bash
# Compilar o programa principal, gerador de grafos e testes
make all

# Executar suíte de testes unitários e validação cruzada (Fases I e II)
make check

# Executar análise da Fase I
./grafo dados/real/sp_centro.txt --comparar

# Executar análise completa das Fases I e II (com 10 repetições e comparação de memória)
./grafo dados/real/sp_centro_ponderado.txt --fase2 --origem 0 --destino 1500 --repeticoes 10 --comparar

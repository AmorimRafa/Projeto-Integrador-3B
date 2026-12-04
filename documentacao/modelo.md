# Modelo do Grafo — Malha Viária

## Grafo direcionado

A malha viária da cidade é modelada como um grafo direcionado **G = (V, E)**:

- **Vértices (V):** interseções/cruzamentos da cidade. Cada vértice recebe um
  identificador inteiro `0 .. n-1`.
- **Arestas (E):** trechos de rua *direcionados* entre duas interseções.
  - **Mão única:** uma aresta `u → v`.
  - **Mão dupla:** duas arestas, `u → v` e `v → u`.
- **Pesos:** na Fase II, cada aresta recebe o tempo estimado de viagem em
  milissegundos. As variáveis disponíveis para a conversão são analisadas em
  `documentacao/analise_variaveis_pesos.md` e o modelo adotado está em
  `documentacao/modelo_pesos.md`.

## Representações

O grafo será representado de duas formas, para comparação de desempenho e
memória:

1. **Lista de adjacência** — `cabecalhos/lista_adj.h`. Na Fase II, cada nó
   `NoViz` armazena o vértice destino e o peso da aresta.
2. **Matriz de adjacência** — `cabecalhos/matriz_adj.h`. Na Fase II, `0`
   indica aresta ausente e um valor positivo indica o peso da aresta.

Ambas implementam as mesmas operações básicas (inserir/remover vértice e
aresta, consultar vizinhos, liberar memória), o que permite comparar resultados
do algoritmo de CFC sobre as duas representações.

## Estruturas auxiliares

- `Grafo` (`cabecalhos/graph.h`): contêiner com contagem de vértices/arestas e a
  representação escolhida.
- Tarjan (`cabecalhos/scc.h`): encontra as Componentes Fortemente Conexas.
- Dijkstra (`cabecalhos/dijkstra.h`): mantém distâncias, predecessores e
  vértices visitados, executa a busca de menor caminho valorada, reconstrói a
  sequência de vértices e consulta custo/percurso entre pares origem-destino.
- Pontos de interesse (`cabecalhos/pontos.h`): depósito e paradas da frota
  para o Caixeiro Viajante, validados quanto ao intervalo, à repetição e ao
  alcance mútuo (mesma CFC). Ver `documentacao/pontos_interesse.md`.
- Matriz de custos (`cabecalhos/custos.h`): menor tempo entre cada par de
  pontos (Dijkstra) e custo de uma rota fechada, função objetivo do Caixeiro
  Viajante. Ver `documentacao/modelo_custos.md`.
- Caixeiro Viajante (`cabecalhos/tsp.h`): solução exata por força bruta e por
  backtracking com poda. Ver `documentacao/tsp.md`.

## Perguntas de negócio atendidas

- **"Armadilhas de trânsito":** identificadas via CFCs — bairros (conjuntos de
  vértices) dos quais não é possível sair e voltar ao ponto de origem. A
  definição formal de armadilha será detalhada na issue
  "DEFINIR O QUE É UMA ARMADILHA DE TRÂNSITO".
- **Roteirização da frota (Fase II):** qual a ordem de visita às paradas que
  minimiza o tempo total, saindo e voltando ao depósito (Caixeiro Viajante
  assimétrico sobre os pontos de interesse).

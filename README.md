
# 🚇 Projeto Integrador 3B — Transportes Urbanos

Projeto desenvolvido para a disciplina de **Teoria dos Grafos**, com o objetivo de aplicar conceitos de grafos na análise de problemas relacionados aos transportes urbanos e tráfego.

## 🎯 Objetivo

Modelar uma rede de transportes urbanos utilizando grafos e desenvolver soluções computacionais em linguagem C para analisar sua conectividade e propriedades estruturais.

## 📦 Escopo do Projeto

O projeto será desenvolvido em duas fases:

- **Fase I — Topologia e Conectividade:** construção das estruturas de dados, representação do grafo e análise de conectividade.
- **Fase II — Análise de Rotas e Otimização:** inclusão de pesos e custos para análise de rotas e problemas de otimização.

O problema específico está definido: **malha viária como grafo direcionado, com detecção de "armadilhas de trânsito" via CFCs (Tarjan)**.

## 🧩 Tecnologias

- Linguagem C (C11)
- Docker / docker compose (imagem `gcc:15`)
- Git e GitHub
- GitHub Issues e branches

## 🚀 Como compilar e executar (do zero)

Pré-requisito: **Docker** instalado e rodando.

```bash
git clone https://github.com/AmorimRafa/Projeto-Integrador-3B.git
cd Projeto-Integrador-3B

# sobe um container gcc:15 com o repositório montado em /app
docker compose run --rm app bash
```

Dentro do container:

```bash
# compila o programa principal
gcc -Wall -Wextra -std=c11 -Icabecalhos -o grafo \
  fontes/main.c fontes/io.c fontes/graph.c fontes/lista_adj.c fontes/matriz_adj.c \
  fontes/scc.c fontes/armadilha.c fontes/dfs.c fontes/metricas.c fontes/registro.c \
  fontes/dijkstra.c fontes/pontos.c fontes/custos.c fontes/tsp.c

# executa (grafo toy)
./grafo dados/toy/cfc_simples.txt            # lista de adjacência
./grafo dados/toy/cfc_simples.txt --matriz   # matriz de adjacência
./grafo dados/toy/cfc_simples.txt --comparar # memória lado a lado

# executa no dataset real (centro de SP)
./grafo dados/real/sp_centro.txt

# executa no dataset real valorado (tempo em milissegundos)
./grafo dados/real/sp_centro_valorado.txt

# consulta o menor caminho entre dois vértices (custo em ms e percurso)
./grafo dados/toy/rotas_valoradas.txt --origem 0 --destino 3
./grafo dados/toy/rotas_valoradas.txt --matriz --origem 0 --destino 3

# carrega e valida os pontos de interesse da roteirização (depósito + paradas)
# e calcula a matriz de custos (menor tempo entre cada par de pontos)
./grafo dados/real/sp_centro_valorado.txt --pontos dados/pontos/sp_centro_pontos.txt

# resolve o Caixeiro Viajante da frota (força bruta x backtracking, k = 3..12)
# e grava os tempos em resultados/tsp.csv
./grafo dados/real/sp_centro_valorado.txt --pontos dados/pontos/sp_centro_pontos.txt --tsp

# regenera o arquivo de pontos de interesse a partir do extrato OSM
python3 scripts/gerar_pontos_interesse.py dados/real/sp_centro.osm \
  dados/pontos/sp_centro_pontos.txt

# gera a versão valorada da Fase II (tempo em milissegundos)
python3 scripts/osm_para_grafo.py dados/real/sp_centro.osm \
  dados/real/sp_centro_valorado.txt --valorado
```

Testes:

```bash
gcc -Wall -Wextra -Icabecalhos -o /tmp/t1 testes/test_cfc.c fontes/io.c fontes/lista_adj.c fontes/matriz_adj.c fontes/graph.c fontes/scc.c fontes/dfs.c
/tmp/t1 dados/toy/cfc_simples.txt 3
gcc -Wall -Wextra -Icabecalhos -o /tmp/t2 testes/test_armadilha.c fontes/io.c fontes/lista_adj.c fontes/scc.c fontes/armadilha.c
/tmp/t2 dados/toy/cfc_simples.txt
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
```

Gerar gráfico:

```bash
gcc -o /tmp/graf scripts/gerar_graficos.c
/tmp/graf resultados/resultados.csv resultados/graficos/tarjan.svg
```

## 📁 Estrutura

```
cabecalhos/   headers (.h): graph, lista_adj, matriz_adj, io, dfs, scc,
              armadilha, dijkstra, pontos, custos, tsp, metricas, registro
fontes/       implementações (.c) + main.c
testes/       programas de teste (test_cfc, test_armadilha)
dados/        toy/, gerados/ (desempenho), real/ (dataset OSM de SP),
              pontos/ (pontos de interesse da roteirização)
documentacao/ modelo, formato, datasets, analise_variaveis_pesos, modelo_pesos,
              armadilha, testes, complexidade, metodologia, resultados,
              dijkstra, pontos_interesse, modelo_custos, tsp
resultados/   resultados.csv, tsp.csv + graficos/
scripts/      gerar_grafo.c, gerar_graficos.c, osm_para_grafo.py,
              gerar_pontos_interesse.py
compose.yml   ambiente docker (imagem gcc:15)
```

## 🔬 Fase I — Atividades Previstas

- Definição do problema e do dataset.
- Modelagem da rede de transportes como um grafo.
- Implementação de lista e matriz de adjacência.
- Implementação de algoritmos de busca.
- Análise de conectividade forte utilizando o algoritmo de Tarjan.
- Comparação de desempenho e consumo de memória.

## 👥 Integrantes

| Integrante | GitHub |
|---|---|
| Pedro Rocha | [Pedr-ol](https://github.com/Pedr-ol) |
| Rafael Amorim | [AmorimRafa](https://github.com/AmorimRafa) |
| Caio Leandro | [CFLeandro](https://github.com/CFLeandro) |
| Mauricio da Paixão | [maumaukkj](https://github.com/maumaukkj) |

## 📌 Status do Projeto

✅ Fase I concluída. 🚧 Fase II em andamento — modelagem de pesos, Dijkstra e
roteirização da frota.

## 📄 Documentação

O projeto contará com um artigo científico no padrão SBC, conforme as exigências da disciplina.

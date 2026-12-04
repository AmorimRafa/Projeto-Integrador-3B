# Projeto Integrador 3B — Transportes Urbanos
#
# Uso rápido (em qualquer ambiente com gcc e make, ex.: container gcc:15):
#   make              compila o programa (./grafo) e os testes
#   make run          executa o estudo completo no dataset real (só console)
#   make check        roda todos os testes
#   make experimentos regenera todos os CSVs de resultados/
#   make graficos     regenera os gráficos (requer python3 + matplotlib + pandas)
#
# Sem make, o programa compila com um único comando:
#   gcc -std=c11 -O2 -Icabecalhos -o grafo fontes/*.c -lm

CC = gcc
CFLAGS = -Wall -Wextra -Werror -std=c11 -O2 -Icabecalhos
LDLIBS = -lm

TARGET = grafo
LIB_SRC = fontes/io.c fontes/graph.c fontes/lista_adj.c fontes/matriz_adj.c \
          fontes/scc.c fontes/armadilha.c fontes/dfs.c fontes/caminho_minimo.c \
          fontes/agm.c fontes/metricas.c fontes/registro.c \
          fontes/dijkstra.c fontes/pontos.c fontes/custos.c fontes/tsp.c

# Testes sem argumentos (Fase II: pesos, Dijkstra, roteirização e TSP)
TESTES_SIMPLES = test_lista_peso test_matriz_peso test_io_valorado \
                 test_validacao_pesos test_dijkstra_init test_dijkstra_selecao \
                 test_dijkstra_relaxamento test_dijkstra_execucao \
                 test_dijkstra_caminho test_dijkstra_validacao test_pontos \
                 test_custos test_tsp test_validacao_roteirizacao

# Dados e parâmetros dos experimentos
GRAFO_REAL  = dados/real/sp_centro_valorado.txt
GRAFO_FASE1 = dados/real/sp_centro.txt
PONTOS      = dados/pontos/sp_centro_pontos.txt
GERADOS     = dados/gerados/t1.txt dados/gerados/t2.txt dados/gerados/t3.txt \
              dados/gerados/t4.txt dados/gerados/t5.txt
ORIGEM      = 5598
DESTINO     = 140
REPETICOES  = 30

all: $(TARGET) testes

$(TARGET): fontes/main.c $(LIB_SRC)
	$(CC) $(CFLAGS) -o $(TARGET) fontes/main.c $(LIB_SRC) $(LDLIBS)

escalabilidade: scripts/escalabilidade.c $(LIB_SRC)
	$(CC) $(CFLAGS) -o escalabilidade scripts/escalabilidade.c $(LIB_SRC) $(LDLIBS)

comparar_tsp: scripts/comparar_tsp.c $(LIB_SRC)
	$(CC) $(CFLAGS) -o comparar_tsp scripts/comparar_tsp.c $(LIB_SRC) $(LDLIBS)

testes: $(LIB_SRC)
	$(CC) $(CFLAGS) -o test_cfc testes/test_cfc.c $(LIB_SRC) $(LDLIBS)
	$(CC) $(CFLAGS) -o test_armadilha testes/test_armadilha.c $(LIB_SRC) $(LDLIBS)
	$(CC) $(CFLAGS) -o test_fase2 testes/test_fase2.c $(LIB_SRC) $(LDLIBS)
	for t in $(TESTES_SIMPLES); do \
		$(CC) $(CFLAGS) -o $$t testes/$$t.c $(LIB_SRC) $(LDLIBS) || exit 1; \
	done
	$(CC) $(CFLAGS) -o gerar_grafo scripts/gerar_grafo.c $(LDLIBS)

check: testes
	./test_cfc dados/toy/cfc_simples.txt 3
	./test_armadilha dados/toy/cfc_simples.txt
	./test_fase2 dados/toy/cfc_simples.txt
	./test_fase2 dados/toy/rotas_valoradas.txt
	for t in $(TESTES_SIMPLES); do ./$$t || exit 1; done

# Estudo completo no dataset real, só no console (--sem-csv não altera
# os arquivos de resultados/).
run: $(TARGET)
	@echo "=============== Fase I: conectividade forte e armadilhas (lista x matriz) ==============="
	./$(TARGET) $(GRAFO_REAL) --comparar --sem-csv
	@echo "=============== Fase II: menor caminho (Dijkstra) garagem -> Mackenzie ==============="
	./$(TARGET) $(GRAFO_REAL) --origem $(ORIGEM) --destino $(DESTINO) --sem-csv
	@echo "=============== Fase II: Caixeiro Viajante da frota (exato x guloso) ==============="
	./$(TARGET) $(GRAFO_REAL) --pontos $(PONTOS) --tsp --sem-csv
	@echo "=============== Fase II: Dijkstra, Bellman-Ford, Kruskal e Prim (10 repeticoes) ==============="
	./$(TARGET) $(GRAFO_REAL) --fase2 --origem $(ORIGEM) --destino $(DESTINO) --repeticoes 10 --sem-csv

# Regenera todos os resultados experimentais (CSV) a partir do zero. Antes
# de medir cada arquivo, uma execução de aquecimento (descartada, --sem-csv)
# coloca o arquivo no cache do sistema: a leitura medida é a do parser, e não
# a do disco frio.
experimentos: $(TARGET) escalabilidade comparar_tsp
	rm -f resultados/resultados.csv resultados/resultados_fase2.csv
	for f in $(GERADOS) $(GRAFO_FASE1) $(GRAFO_REAL); do \
		./$(TARGET) $$f --sem-csv > /dev/null || exit 1; \
	done
	for f in $(GERADOS) $(GRAFO_FASE1); do \
		./$(TARGET) $$f > /dev/null || exit 1; \
		./$(TARGET) $$f --matriz > /dev/null || exit 1; \
	done
	./$(TARGET) $(GRAFO_REAL) --fase2 --origem $(ORIGEM) --destino $(DESTINO) --repeticoes $(REPETICOES) > /dev/null
	./$(TARGET) $(GRAFO_REAL) --matriz --fase2 --origem $(ORIGEM) --destino $(DESTINO) --repeticoes $(REPETICOES) > /dev/null
	./$(TARGET) $(GRAFO_REAL) --pontos $(PONTOS) --tsp > /dev/null
	./comparar_tsp $(GRAFO_REAL) $(PONTOS) > /dev/null
	./escalabilidade $(GRAFO_REAL) $(REPETICOES)

graficos:
	python3 scripts/gerar_graficos.py
	python3 scripts/gerar_graficos_tsp.py
	python3 scripts/gerar_graficos_escalabilidade.py

clean:
	rm -f $(TARGET) a.out test_cfc test_armadilha test_fase2 gerar_grafo \
	      escalabilidade comparar_tsp $(TESTES_SIMPLES)

.PHONY: all testes check run experimentos graficos clean

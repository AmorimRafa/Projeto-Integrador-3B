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

all: $(TARGET) testes

$(TARGET): fontes/main.c $(LIB_SRC)
	$(CC) $(CFLAGS) -o $(TARGET) fontes/main.c $(LIB_SRC) $(LDLIBS)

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

clean:
	rm -f $(TARGET) a.out test_cfc test_armadilha test_fase2 gerar_grafo \
	      $(TESTES_SIMPLES)

.PHONY: all testes check clean

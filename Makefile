CC = gcc
CFLAGS = -Wall -Wextra -Werror -std=c11 -O2 -Icabecalhos
LDLIBS = -lm

TARGET = grafo
LIB_SRC = fontes/io.c fontes/graph.c fontes/lista_adj.c fontes/matriz_adj.c \
          fontes/scc.c fontes/armadilha.c fontes/dfs.c fontes/caminho_minimo.c \
          fontes/agm.c fontes/metricas.c fontes/registro.c

all: $(TARGET) testes

$(TARGET): fontes/main.c $(LIB_SRC)
	$(CC) $(CFLAGS) -o $(TARGET) fontes/main.c $(LIB_SRC) $(LDLIBS)

testes: testes/test_cfc.c testes/test_armadilha.c testes/test_fase2.c $(LIB_SRC)
	$(CC) $(CFLAGS) -o test_cfc testes/test_cfc.c $(LIB_SRC) $(LDLIBS)
	$(CC) $(CFLAGS) -o test_armadilha testes/test_armadilha.c $(LIB_SRC) $(LDLIBS)
	$(CC) $(CFLAGS) -o test_fase2 testes/test_fase2.c $(LIB_SRC) $(LDLIBS)
	$(CC) $(CFLAGS) -o gerar_grafo scripts/gerar_grafo.c $(LDLIBS)

check: testes
	./test_cfc dados/toy/cfc_simples.txt 3
	./test_armadilha dados/toy/cfc_simples.txt
	./test_fase2 dados/toy/cfc_simples.txt

clean:
	rm -f $(TARGET) a.out test_cfc test_armadilha test_fase2 gerar_grafo

.PHONY: all testes check clean

# Como executar o projeto

Guia passo a passo para compilar, executar e reproduzir os resultados do
Projeto Integrador 3B (Transportes Urbanos). O programa é escrito em C11 e
precisa apenas de `gcc` e `make`; os gráficos usam Python.

## 1. Pré-requisitos

Escolha **uma** das opções:

| Ambiente | O que é preciso |
|---|---|
| Linux ou WSL | `gcc` e `make` (`sudo apt install build-essential`) |
| Windows ou macOS sem compilador | Docker Desktop (usa a imagem `gcc:15`, que já tem `gcc` e `make`) |
| Qualquer ambiente com `gcc`, sem `make` | só o `gcc` (veja a seção 3) |

Para gerar os gráficos (opcional): `python3` com `matplotlib` e `pandas`, ou
Docker.

## 2. Obter o código

```bash
git clone https://github.com/AmorimRafa/Projeto-Integrador-3B.git
cd Projeto-Integrador-3B
```

## 3. Compilar e executar

### Com `gcc` e `make` (Linux, WSL ou container)

```bash
make          # compila o programa ./grafo e os programas de teste
make run      # executa o estudo completo no dataset real
```

### Com Docker (Windows ou macOS)

Na pasta do repositório, abra um terminal dentro do container do projeto e
rode os mesmos comandos:

```bash
docker compose run --rm app bash   # abre um terminal no container, em /app
make
make run
exit                               # sai do container
```

Sem abrir o terminal do container, tudo em um único comando:

```bash
docker compose run --rm app sh -c "make && make run"
```

### Só com `gcc`

```bash
gcc -std=c11 -O2 -Icabecalhos -o grafo fontes/*.c -lm
./grafo dados/real/sp_centro_valorado.txt --comparar
```

## 4. O que o `make run` mostra

O `make run` executa quatro etapas no grafo real do centro de São Paulo
(6.039 vértices e 8.154 arestas) e mostra tudo no terminal, sem alterar os
arquivos de `resultados/`:

1. **Fase I:** componentes fortemente conexas (Tarjan) e armadilhas de
   trânsito, com a memória da lista e da matriz de adjacência lado a lado.
2. **Menor caminho:** Dijkstra da garagem (vértice 5598) até a Universidade
   Mackenzie (vértice 140), com o custo em milissegundos e o percurso.
3. **Caixeiro Viajante da frota:** matriz de custos entre os 12 pontos de
   interesse, solução exata (força bruta e *backtracking*) e heurística
   gulosa, de k = 3 a 12 pontos.
4. **Comparação de algoritmos:** Dijkstra (seleção linear e *heap*),
   Bellman-Ford, Kruskal e Prim, com média e desvio padrão em 10 repetições.

Em cada etapa aparecem a quantidade de vértices e arestas carregados, o tempo
de execução (ms) e a memória de cada algoritmo, e no final um **resumo de
desempenho** com todas as etapas.

## 5. Executar casos específicos

```bash
# Fase I no grafo sem pesos, com lista ou com matriz de adjacência
./grafo dados/real/sp_centro.txt
./grafo dados/real/sp_centro.txt --matriz

# menor caminho entre dois vértices
./grafo dados/real/sp_centro_valorado.txt --origem 5598 --destino 140

# pontos de interesse e matriz de custos
./grafo dados/real/sp_centro_valorado.txt --pontos dados/pontos/sp_centro_pontos.txt

# Caixeiro Viajante (exato x guloso)
./grafo dados/real/sp_centro_valorado.txt --pontos dados/pontos/sp_centro_pontos.txt --tsp

# exemplo pequeno, fácil de conferir à mão
./grafo dados/toy/rotas_valoradas.txt --origem 0 --destino 3
```

Opções da linha de comando:

| Opção | Efeito |
|---|---|
| `--matriz` | usa matriz de adjacência (padrão: lista de adjacência) |
| `--comparar` | compara a memória da lista e da matriz e das estruturas auxiliares |
| `--origem N --destino M` | menor caminho entre dois vértices (usadas juntas) |
| `--pontos <arquivo>` | carrega os pontos de interesse e calcula a matriz de custos |
| `--tsp` | resolve o Caixeiro Viajante (exige `--pontos`) |
| `--fase2` | compara Dijkstra, Bellman-Ford, Kruskal e Prim |
| `--repeticoes N` | repetições do `--fase2` (padrão 10) |
| `--sem-csv` | mostra tudo no terminal sem gravar em `resultados/` |

Sem `--sem-csv`, cada execução acrescenta uma linha aos CSVs de `resultados/`.

## 6. Rodar os testes

```bash
make check
```

Compila e executa toda a suíte (Fases I e II). Cada programa imprime `PASS`
ou `FAIL`; o comando para no primeiro erro.

## 7. Reproduzir os resultados do artigo

```bash
make experimentos   # regenera todos os CSVs de resultados/ (cerca de 1 a 2 min)
make graficos       # regenera os gráficos de resultados/graficos/
```

O `make experimentos` refaz as medições da Fase I, da Fase II, do Caixeiro
Viajante e dos testes de escalabilidade (N = 100 a 6.039 vértices, 30
rodadas). Os tempos absolutos variam de máquina para máquina; as proporções
e os expoentes de crescimento se mantêm. O protocolo está em
`documentacao/testes_desempenho.md`.

Sem Python instalado, os gráficos podem ser gerados com Docker:

```bash
docker run --rm -v "$PWD:/app" -w /app python:3.12-slim \
  sh -c "pip install -q matplotlib pandas && python3 scripts/gerar_graficos.py && \
         python3 scripts/gerar_graficos_tsp.py && python3 scripts/gerar_graficos_escalabilidade.py"
```

No PowerShell, troque `"$PWD:/app"` por `"${PWD}:/app"` e junte o comando em
uma linha só.

## 8. Limpar

```bash
make clean   # apaga os executáveis gerados
```

## Problemas comuns

| Sintoma | Causa e solução |
|---|---|
| `make: command not found` | instale `make` ou use o Docker (seção 3) |
| `docker compose` não reconhecido | atualize o Docker Desktop ou use `docker-compose` |
| `Permission denied` ao rodar `./grafo` | rode `make` de novo dentro do mesmo ambiente em que vai executar |
| `make` falha com aviso tratado como erro | o projeto compila com `-Werror`; use `gcc` 11 ou mais novo (a imagem `gcc:15` é a referência) |

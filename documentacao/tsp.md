# Caixeiro Viajante da Frota (Fase II)

## Problema

Um veículo da frota sai do depósito, visita cada parada exatamente uma vez e
retorna ao depósito. O objetivo é **minimizar o tempo total de viagem**.

Sobre a matriz de custos `c` entre os `K` pontos de interesse
(`documentacao/modelo_custos.md`), com o depósito no índice `0`:

```text
minimizar  C(π) = Σ_{t=0}^{K-1} c(π(t), π((t+1) mod K))
sujeito a  π é uma permutação de {0, ..., K-1} com π(0) = 0
```

Como `c(i, j) ≠ c(j, i)` em todos os pares do recorte (vias de mão única),
trata-se do **Caixeiro Viajante Assimétrico (ATSP)**, problema NP-difícil.
Com o depósito fixo, há `(K-1)!` rotas candidatas. No caso assimétrico, uma
rota e o seu sentido inverso têm custos diferentes e precisam ser avaliadas
separadamente.

## Soluções exatas (`cabecalhos/tsp.h`, `fontes/tsp.c`)

### Força bruta

`tsp_forca_bruta(mc, k, &r)` enumera **todas** as permutações das paradas
`1 .. k-1` em ordem lexicográfica (algoritmo da próxima permutação, sem
recursão) e avalia cada rota completa com `custos_rota`.

- Rotas avaliadas: exatamente `(k-1)!`.
- Tempo: `O((k-1)! · k)`. Memória auxiliar: `O(k)`.
- Limitada a `k ≤ TSP_FORCA_BRUTA_MAX = 12` (13 pontos já exigiriam
  ≈ 4,8 · 10⁸ rotas, ou cerca de 40 s).

### Backtracking com poda (branch and bound)

`tsp_backtracking(mc, k, &r)` constrói a rota parada a parada em profundidade,
marcando as paradas visitadas. Um ramo é **podado** quando o custo parcial
mais o próximo trecho já não é menor que a melhor rota completa conhecida:

```text
se custo_parcial + c(atual, próxima) ≥ melhor_custo:  não expandir
```

A poda é segura porque todos os custos são não negativos: estender uma rota
parcial nunca a torna mais barata. Por isso o backtracking devolve **o mesmo
ótimo** da força bruta. Trechos sem caminho (`CUSTO_INFINITO`) também são
descartados. A comparação é feita como `trecho ≥ melhor − parcial`, para não
estourar `long long`.

- Pior caso: `O((k-1)!)` nós, igual à força bruta.
- Na prática, a poda elimina a maior parte da árvore (ver resultados).
- Memória auxiliar: `O(k)`, já que a recursão tem profundidade `k`.
- Aceita até `PONTOS_MAX = 16`.

Os dois métodos retornam `0` (rota encontrada), `1` (não existe rota fechada,
custo `CUSTO_INFINITO`) ou `-1` (parâmetros inválidos). Ambos operam sobre os
`k` primeiros pontos da matriz, o que permite medir o crescimento com `k`.

## Heurística gulosa (vizinho mais próximo)

`tsp_guloso(mc, k, &r)` parte do depósito, escolhe sempre a parada não
visitada de menor custo a partir da posição atual (empate: menor índice) e, ao
final, retorna ao depósito.

- Candidatos examinados: `k(k-1)/2`. Tempo: `O(k²)`. Memória auxiliar: `O(k)`.
- Não explora alternativas nem volta atrás, logo **não garante o ótimo**.
- Retorna `1` se chega a um beco sem saída ou não consegue voltar ao
  depósito, mesmo que exista outra rota fechada.

### Guloso x ótimo no recorte real

| k | Guloso (s) | Ótimo (s) | Gap |
|---:|---:|---:|---:|
| 3 | 369,4 | 369,4 | 0,0% |
| 4 | 480,7 | 451,9 | 6,4% |
| 5 | 560,1 | 507,4 | 10,4% |
| 6 | 791,6 | 737,2 | 7,4% |
| 7 | 824,0 | 806,8 | 2,1% |
| 8 | 932,0 | 856,3 | 8,8% |
| 9 | 1.349,8 | 1.138,4 | 18,6% |
| 10 | 1.521,0 | 1.253,0 | 21,4% |
| 11 | 1.536,2 | 1.315,1 | 16,8% |
| 12 | 1.559,2 | 1.405,4 | 10,9% |

Em `k = 12`, a rota gulosa custa 153,8 s (≈ 2,6 min) a mais que a ótima, mas é
obtida examinando 66 candidatos, contra 4,7 milhões de nós do backtracking.

## Execução

```bash
./grafo dados/real/sp_centro_valorado.txt --pontos dados/pontos/sp_centro_pontos.txt --tsp
```

Para `k = 3 .. K`, o programa executa os dois métodos, confere se o custo
ótimo coincide, imprime a tabela de tempos, grava `resultados/tsp.csv` e
mostra a rota ótima com todos os pontos. Em seguida, compara a heurística
gulosa com o ótimo e mostra a rota gulosa. Com `--matriz`, a matriz de custos é
calculada sobre a matriz de adjacência; o TSP em si é idêntico, pois depende
só da matriz de custos `K × K`.

Colunas de `resultados/tsp.csv`: `k`, `custo_ms`, `ms_forca_bruta`,
`rotas_forca_bruta`, `ms_backtracking`, `nos_backtracking` e `memoria_bytes`.

## Resultados no recorte real (lista de adjacência)

| k | Custo ótimo | Força bruta (ms) | Rotas (FB) | Backtracking (ms) | Nós (BT) |
|---:|---:|---:|---:|---:|---:|
| 3 | 369,4 s | 0,0001 | 2 | 0,0001 | 5 |
| 4 | 451,9 s | 0,0002 | 6 | 0,0001 | 16 |
| 5 | 507,4 s | 0,0005 | 24 | 0,0004 | 63 |
| 6 | 737,2 s | 0,0027 | 120 | 0,0015 | 192 |
| 7 | 806,8 s | 0,018 | 720 | 0,009 | 876 |
| 8 | 856,3 s | 0,153 | 5.040 | 0,038 | 3.259 |
| 9 | 1.138,4 s | 1,36 | 40.320 | 0,63 | 21.114 |
| 10 | 1.253,0 s | 13,47 | 362.880 | 4,56 | 127.433 |
| 11 | 1.315,1 s | 160,15 | 3.628.800 | 28,48 | 677.050 |
| 12 | 1.405,4 s | 1.830,67 | 39.916.800 | 213,90 | 4.742.443 |

Cada tempo é a média por execução: o programa repete o método até somar 5 ms
(instâncias pequenas levam microssegundos e ficariam abaixo da resolução útil
do relógio numa medição única). Os tempos variam alguns por cento entre
execuções.

### Rota ótima com os 12 pontos (1.405,4 s ≈ 23,4 min)

| # | De | Para | Tempo |
|---:|---|---|---:|
| 1 | Garagem da frota (Bela Vista) | Hospital Sírio-Libanês | 157,6 s |
| 2 | Hospital Sírio-Libanês | Parque Trianon | 107,4 s |
| 3 | Parque Trianon | MASP | 24,0 s |
| 4 | MASP | Estação Consolação | 45,2 s |
| 5 | Estação Consolação | Instituto Moreira Salles | 62,4 s |
| 6 | Instituto Moreira Salles | Cemitério da Consolação | 108,2 s |
| 7 | Cemitério da Consolação | Universidade Mackenzie | 157,8 s |
| 8 | Universidade Mackenzie | Shopping Frei Caneca | 263,5 s |
| 9 | Shopping Frei Caneca | Praça Roosevelt | 101,2 s |
| 10 | Praça Roosevelt | Teatro Renault | 120,7 s |
| 11 | Teatro Renault | Teatro Sérgio Cardoso | 159,4 s |
| 12 | Teatro Sérgio Cardoso | Garagem da frota (Bela Vista) | 98,0 s |

### Discussão para o artigo

- **Crescimento fatorial:** pelo modelo `O((k-1)! · k)`, passar de `k` para
  `k + 1` multiplica o trabalho por ≈ `k + 1`. As medições mostram ×11,9 de
  10 para 11 e ×11,4 de 11 para 12, praticamente o previsto (×11 e ×12).
  Extrapolando, `k = 13` levaria ≈ 24 s e `k = 16` levaria dias, o que
  justifica o limite de `K = 12` e motiva o uso de heurísticas em instâncias
  maiores.
- **Efeito da poda:** em `k = 12`, o backtracking expande 4,7 milhões de nós
  contra 39,9 milhões de rotas completas da força bruta, e roda ≈ 8,6×
  mais rápido. A vantagem cresce com `k`: 2,2× em `k = 9`, 3,0× em `k = 10`,
  5,6× em `k = 11`. O crescimento continua exponencial; a poda reduz a base,
  mas não muda a classe de complexidade.
- **Assimetria:** a rota ótima e o seu sentido inverso têm custos diferentes;
  um modelo simétrico daria uma estimativa errada.
- **Memória:** desprezível (≈ 340 bytes de estruturas auxiliares em `k = 12`),
  frente à matriz de custos (≈ 80 KB no pico) e ao grafo (≈ 179 KB na lista).
  O gargalo do problema é o tempo, não a memória.

## Testes

```bash
gcc -Wall -Wextra -Icabecalhos -o /tmp/t15 testes/test_tsp.c fontes/tsp.c \
  fontes/custos.c fontes/pontos.c fontes/scc.c fontes/dijkstra.c \
  fontes/graph.c fontes/lista_adj.c fontes/matriz_adj.c
/tmp/t15
```

O teste cobre:

- instância com ótimo conhecido e assimétrico (ida = 4, volta = 40), também
  em subconjuntos `k = 2` e `k = 3`;
- 40 matrizes aleatórias com `k = 2 .. 9`, algumas com trechos inexistentes:
  força bruta e backtracking devem concordar no custo e na existência de
  rota; a rota devolvida deve começar no depósito, ser uma permutação e somar
  exatamente o custo informado; a força bruta deve avaliar exatamente
  `(k-1)!` rotas;
- instância sem rota fechada (custo infinito, retorno `1`);
- custos próximos do limite de `long long` (sem estouro na poda);
- heurística gulosa: instância em que ela não é ótima, becos sem saída,
  rotas válidas e nunca melhores que o ótimo em matrizes aleatórias;
- parâmetros inválidos (`NULL`, `k < 2`, `k > K`, força bruta acima do
  limite).

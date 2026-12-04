# Modelo de Ponderação das Arestas — Fase II

## Decisão

As arestas do grafo de transportes são valoradas pelo **tempo estimado de
viagem**, em **milissegundos inteiros**. A escolha foi baseada na análise de
variáveis de `documentacao/analise_variaveis_pesos.md`: distância e tempo são
as únicas grandezas disponíveis para todo o extrato, e o tempo representa
melhor o custo percebido por um motorista ou pela frota.

A distância permanece como alternativa metodológica. O modelo escolhido não
altera a topologia da Fase I: o arquivo valorado tem exatamente os mesmos
vértices e as mesmas arestas de `dados/real/sp_centro.txt`.

## Definição formal

Seja `G = (V, E)` o grafo direcionado da malha viária. Cada aresta `e = (u, v)`
recebe um peso inteiro positivo:

```text
w(e) ∈ Z,  w(e) ≥ 1
```

A unidade é **milissegundos**. A restrição `w(e) ≥ 1` é importante porque a
matriz de adjacência usa `0` para indicar ausência de aresta.

## Cálculo do peso

Para cada par de nós consecutivos de uma via de carro:

```text
d(u, v) = distância Haversine entre as coordenadas de u e v  (metros)

v_kmh = maxspeed, se existir e for numérica
        caso contrário, velocidade padrão da classe `highway`

w(u, v) = max(1, round(1000 · d(u, v) / (v_kmh / 3,6)))
```

- `1000` converte segundos em milissegundos.
- `v_kmh / 3,6` converte km/h em m/s.
- `round` arredonda para o inteiro mais próximo.
- `max(1, ...)` evita peso zero em trechos muito curtos.

### Exemplo

Um trecho de `10,46 m` em uma via de `30 km/h`:

```text
30 km/h = 8,333 m/s
tempo = 10,46 / 8,333 = 1,255 s
w = round(1000 · 1,255) = 1.255 ms
```

Um trecho de `0,26 m` a `50 km/h` resultaria em cerca de `19 ms`; sem o limite
inferior, trechos menores que `0,5 ms` poderiam arredondar para zero e quebrar
a semântica da matriz.

## Velocidades padrão

Aplicadas somente quando `maxspeed` está ausente ou não é numérico:

| Classe `highway` | Velocidade (km/h) |
|---|---:|
| `motorway` | 80 |
| `trunk` | 60 |
| `primary` | 50 |
| `secondary` | 40 |
| `tertiary` | 40 |
| `unclassified` / `road` | 30 |
| `residential` | 30 |
| `service` | 20 |
| `living_street` | 10 |
| `motorway_link` | 60 |
| `trunk_link` | 50 |
| `primary_link` | 40 |
| `secondary_link` / `tertiary_link` | 30 |

No extrato analisado, 40,9% das vias de carro possuem `maxspeed` numérico;
as demais usam a tabela acima. Todos os valores de `maxspeed` presentes são
numéricos (50, 40, 30, 60, 20 e 10 km/h).

## Direção das arestas

A conversão preserva a semântica da Fase I:

- `oneway=yes`, `oneway=true`, `oneway=1` ou `junction=roundabout`:
  apenas `u → v`;
- `oneway=-1`: apenas `v → u`;
- `oneway=no` ou ausente: duas arestas, `u → v` e `v → u`;
- arestas reversas recebem o mesmo comprimento e o mesmo peso.

## Geração do arquivo valorado

O conversor `scripts/osm_para_grafo.py` recebeu a opção `--valorado`:

```bash
python3 scripts/osm_para_grafo.py \
  dados/real/sp_centro.osm \
  dados/real/sp_centro_valorado.txt \
  --valorado
```

Sem a opção, o script continua gerando a edge list sem pesos, preservando os
comandos e resultados da Fase I.

### Resultado gerado

| Métrica | Valor |
|---|---:|
| Vértices | 6.039 |
| Arestas dirigidas | 8.154 |
| Peso mínimo | 25 ms |
| Peso máximo | 36.057 ms |
| Peso mediano | 1.136 ms |
| Peso médio | 2.236,05 ms |
| Soma dos pesos | 18.232.720 ms (≈ 5 h 04 min) |
| Arestas com peso ≤ 100 ms | 39 |
| Arestas com peso ≤ 1.000 ms | 3.540 |
| Arestas com peso zero ou negativo | 0 |

A soma dos pesos não representa uma rota: é apenas a soma de todas as arestas
dirigidas do recorte. O tempo de uma rota depende do caminho escolhido.

## Formato no arquivo

O cabeçalho continua `V E`. Cada linha de aresta passa a ser:

```text
u v peso
```

O peso é opcional na leitura da Fase I: linhas `u v` recebem peso `1` por
padrão. O formato completo está em `documentacao/formato_entrada.md`.

## Leitura pelo programa

- `io_ler_arestas_valoradas` lê `u v [peso]` e devolve também o vetor `P`.
- `io_ler_arestas` continua disponível para os testes e arquivos da Fase I;
  a terceira coluna, se existir, é ignorada.
- `grafo_adicionar_aresta_peso` insere a aresta valorada na lista ou na matriz.
- Ao converter uma matriz para lista para executar Tarjan, os pesos são
  preservados com `matriz_peso` + `lista_inserir_peso`.

## Invariantes e validação

O grafo valorado deve satisfazer:

1. Todo peso é um inteiro finito e positivo.
2. Não existem pesos negativos, zero, `NaN` ou infinito.
3. Todos os extremos pertencem a `[0, V)`.
4. Arestas duplicadas `(u, v)` com pesos diferentes são inconsistentes.
5. A lista e a matriz devem representar o mesmo conjunto de arestas e pesos.
6. A matriz usa `0` para aresta ausente; por isso o peso nunca pode ser zero.
7. O grafo pode ser desconexo; isso não é inconsistência, apenas limita o
   conjunto de rotas alcançáveis.

A validação é feita em duas etapas, antes de construir o grafo:

- `io_validar_pesos` rejeita vetor de pesos ausente, pesos zero ou negativos;
- `io_validar_duplicadas_valoradas` rejeita o mesmo par `(u, v)` com pesos
  diferentes.

A validação dos extremos continua em `io_validar_vertices`. As demais
condições são consequência dessas verificações e das estruturas escolhidas:
a matriz usa `0` para ausência, e lista e matriz são construídas a partir dos
mesmos vetores `U`, `V` e `P`. O grafo pode ser desconexo, o que apenas limita
as rotas alcançáveis.

## Complexidade da validação

- `io_validar_pesos`: `O(E)`.
- `io_validar_duplicadas_valoradas`: `O(E log E)`. As arestas são ordenadas
  por `(u, v, posição no arquivo)` com `qsort`, de modo que as repetições de
  um mesmo par ficam vizinhas e basta uma varredura linear para comparar seus
  pesos. A versão anterior comparava todos os pares (`O(E²)`), e a leitura
  crescia ≈ 4× quando `E` dobrava (`t4` → `t5`); com a ordenação, cresce
  ≈ 2×, como esperado para um custo quase linear.

## Complexidade da conversão

- Leitura do XML e das coordenadas: O(V + E).
- Cálculo de cada segmento: O(1) por aresta.
- Escrita da edge list: O(V + E).
- Memória adicional: O(V + E) para coordenadas e arestas.

## Limitações do modelo

1. **Sem tráfego em tempo real:** o peso é uma estimativa estática.
2. **`maxspeed` incompleto:** 59,1% das vias usam velocidade padrão.
3. **Sem restrições de conversão:** o grafo não representa proibições de virar.
4. **Sem pedágio, combustível ou estacionamento:** o custo é temporal, não
   monetário.
5. **Sem tempos de semáforo, filas ou acidentes.**
6. **Geometria OSM:** o comprimento é a distância entre nós consecutivos, não
   a curva exata da via.
7. **Recorte geográfico:** rotas que saem do recorte não são consideradas.

Essas limitações devem constar na seção de ameaças à validade do artigo.

## Impacto na memória das representações

O nó da lista passa a ser:

```c
typedef struct NoViz
{
    int v;    /* vértice destino */
    int peso; /* peso da aresta */
    struct NoViz *prox;
} NoViz;
```

Em arquitetura de 64 bits, os dois inteiros ocupam 8 bytes e o ponteiro ocupa
8 bytes, totalizando os mesmos **16 bytes** por aresta da Fase I. Assim, as
métricas de memória da lista continuam comparáveis entre as duas fases.

A matriz já usava células `int`; portanto, armazenar o peso não altera sua
memória de `O(V²)`. A convenção é `0` para aresta ausente e um inteiro positivo
para aresta presente. A consulta booleana continua disponível em
`matriz_tem_aresta`, e `matriz_peso` devolve `0` quando a aresta não existe.

## Implementação nas issues

- **#45** — concluída: `NoViz` armazena `int peso` e a lista oferece
  `lista_inserir_peso`; `lista_inserir` mantém o peso padrão `1` da Fase I.
- **#46** — concluída: a matriz armazena pesos positivos, usa `0` para
  ausência e oferece `matriz_inserir_peso` e `matriz_peso`.
- **#47** — concluída: o leitor carrega a terceira coluna, o grafo aceita
  arestas valoradas e o programa preserva os pesos ao construir lista/matriz.
- **#48** — concluída: pesos positivos e duplicadas coerentes são validados
  antes da construção do grafo.

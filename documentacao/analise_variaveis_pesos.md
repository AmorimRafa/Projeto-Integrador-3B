# Análise das Variáveis para Atribuição de Pesos

## Objetivo

Esta análise antecede a definição do modelo de ponderação da Fase II. O objetivo
é identificar quais informações do extrato OpenStreetMap (OSM) podem ser
convertidas em pesos numéricos para as arestas do grafo de transportes urbanos,
comparando distância, tempo de viagem e outros critérios possíveis.

O resultado serve de base para as issues seguintes:

- **#44** — definir o modelo de ponderação das arestas;
- **#45/#46** — armazenar os pesos na lista e na matriz de adjacência;
- **#47** — ler os pesos dos arquivos de entrada;
- **#48** — validar a consistência do grafo valorado.

## Fonte analisada

- Arquivo: `dados/real/sp_centro.osm`
- Origem: extrator do OpenStreetMap via Overpass API (base de 2026-05-06)
- Região: centro de São Paulo
- Regra de filtragem: mesmos tipos de via de carro usados por
  `scripts/osm_para_grafo.py`
- Comprimentos calculados pela fórmula de Haversine entre nós consecutivos
- Grafo resultante de referência: `dados/real/sp_centro.txt`
  (6.039 vértices e 8.154 arestas dirigidas)

## Variáveis disponíveis no dataset

| Variável OSM | Disponibilidade | O que representa | Uso potencial |
|---|---|---|---|
| `lat` / `lon` dos nós | Todos os nós usados | Geometria do trecho | Calcular comprimento em metros |
| `highway` | Todas as vias de carro | Classe funcional da via | Velocidade padrão quando não há `maxspeed` |
| `maxspeed` | 528 de 1.291 vias de carro (40,9%) | Velocidade máxima regulamentada | Tempo de viagem mais fiel |
| `oneway` | 852 vias `yes`, 123 `no`, 316 ausentes | Sentido permitido | Direção das arestas |
| `junction=roundabout` | Presente em rotatórias | Circulação em sentido único | Direção das arestas |
| `lanes` | 691 vias de carro | Capacidade física da via | Estudos de capacidade, não usada no menor caminho |
| `surface` | 1.119 vias de carro | Pavimento | Ajuste fino de velocidade, não usado nesta fase |
| `bridge` / `tunnel` | Parcial | Obra de arte | Contexto, não usado nesta fase |
| `access` | Parcial | Restrições de acesso | Validação futura, não usado nesta fase |
| Tráfego em tempo real | Ausente | Congestionamento, acidentes, obras | Não modelável com este extrato |
| Pedágio / combustível | Ausente | Custo monetário | Não modelável com este extrato |
| Restrições de conversão | Ausente no extrato | Proibições de virar | Limitação do modelo |

## Diagnóstico quantitativo do extrato

### Tamanho e cobertura

| Métrica | Valor |
|---|---:|
| Nós OSM no arquivo | 12.166 |
| Vértices usados no grafo | 6.039 |
| Vias totais no arquivo | 2.653 |
| Vias de carro | 1.291 |
| Segmentos viários (pares consecutivos) | 6.430 |
| Arestas dirigidas no grafo | 8.154 |
| Comprimento total dirigido | 167,2 km |
| Tempo estimado total dirigido | 18.232,8 s (≈ 5 h 04 min) |
| Velocidade média implícita | ≈ 33,0 km/h |

A diferença entre 6.430 segmentos e 8.154 arestas vem da expansão das vias de
mão dupla e das rotatórias no grafo dirigido.

### Distribuição das vias de carro por classe

| `highway` | Vias |
|---|---:|
| `residential` | 418 |
| `service` | 313 |
| `secondary` | 196 |
| `primary` | 130 |
| `tertiary` | 126 |
| `trunk` | 36 |
| `trunk_link` | 26 |
| `secondary_link` | 18 |
| `primary_link` | 13 |
| `living_street` | 11 |
| `tertiary_link` | 4 |
| **Total** | **1.291** |

### Sentido de circulação

| `oneway` | Vias | Percentual |
|---|---:|---:|
| `yes` | 852 | 66,0% |
| ausente | 316 | 24,5% |
| `no` | 123 | 9,5% |

A ausência de `oneway` foi tratada como mão dupla, mesma decisão já adotada na
Fase I. Rotatórias foram tratadas como mão única.

### Cobertura de `maxspeed`

| Situação | Vias | Arestas dirigidas |
|---|---:|---:|
| Com `maxspeed` numérico | 528 (40,9%) | 3.185 (39,1%) |
| Sem `maxspeed` | 763 (59,1%) | 4.969 (60,9%) |

Valores encontrados: 50 km/h (293 vias), 40 km/h (211), 30 km/h (11),
60 km/h (6), 20 km/h (5) e 10 km/h (2). Todos os valores presentes no extrato
são numéricos; não houve casos como `walk` ou `none`.

A baixa cobertura mostra que o tempo não pode depender apenas de `maxspeed`.
É necessário um valor padrão por classe de via.

### Comprimento e tempo dos segmentos

| Estatística | Comprimento (m) | Tempo estimado (s) |
|---|---:|---:|
| Mínimo | 0,26 | 0,025 |
| 25% | 5,61 | 0,63 |
| Mediana | 10,46 | 1,10 |
| 75% | 23,07 | 2,36 |
| 90% | 56,59 | 5,71 |
| 99% | — | 13,63 |
| Máximo | 242,88 | 36,06 |

Observação importante: **1.196 segmentos têm tempo estimado inferior a 0,5 s**.
Se o peso fosse armazenado em segundos inteiros com arredondamento comum, esses
segmentos receberiam peso zero, o que quebraria a validação de pesos positivos e
a distinção entre aresta existente e ausente na matriz. Por isso, a
recomendação é usar **milissegundos inteiros** ou arredondar para cima com peso
mínimo 1.

## Comparação dos critérios de custo

| Critério | Dados necessários | Vantagens | Limitações | Decisão sugerida |
|---|---|---|---|---|
| Distância | `lat`/`lon` | Disponível para 100% dos trechos; estável; útil para combustível e emissões | Não representa tempo, trânsito ou velocidade da via | Custo secundário / cenário alternativo |
| Tempo de viagem | Distância + velocidade | Representa o custo percebido pelo motorista e pela frota; usa `maxspeed` quando existe | 60,9% das arestas dependem de velocidade padrão; não há tráfego em tempo real | **Custo principal recomendado** |
| Custo monetário | Pedágio, combustível, tarifa | Interessante para frota | Dados ausentes no extrato | Descartado nesta fase |
| Congestionamento | Tráfego em tempo real | Mais realista | Sem fonte de dados | Descartado nesta fase |
| Segurança / capacidade | `lanes`, `surface`, acidentes | Poderia apoiar planejamento | Sem modelo validado e dados incompletos | Não usado no menor caminho |

## Modelo recomendado para a issue #44

Adotar o **tempo estimado de viagem** como peso principal:

```text
comprimento_m = haversine(no_origem, no_destino)

velocidade_kmh = maxspeed, se existir e for numérico
                 caso contrário, velocidade_padrao(highway)

peso_ms = max(1, round(1000 * comprimento_m / (velocidade_kmh / 3,6)))
```

Propriedades desejadas do peso:

- inteiro positivo, compatível com `int` na lista e na matriz;
- `0` reservado para “aresta inexistente” na matriz;
- sem valores negativos, `NaN` ou infinito;
- arestas reversas de uma via de mão dupla recebem o mesmo peso;
- a unidade fica documentada como **milissegundos** (conversão para segundos
  apenas na apresentação).

### Velocidades padrão sugeridas

Usadas somente quando `maxspeed` não estiver disponível:

| Classe | Velocidade padrão (km/h) |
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

Esses valores são premissas do modelo, não medições de campo. Devem ser
explicitados no artigo e, se possível, avaliados em análise de sensibilidade.

## Limitações e ameaças à validade

1. **`maxspeed` incompleto:** 59,1% das vias de carro não informam velocidade.
   O tempo depende da tabela de velocidades padrão.
2. **Sem tráfego dinâmico:** não há dados de congestionamento, acidentes ou obras.
3. **Sem restrições de conversão:** o grafo representa trechos, não manobras;
   virar à esquerda ou fazer retorno pode ser proibido no mundo real.
4. **Sem custo monetário:** pedágios, combustível e estacionamento não estão no
   extrato.
5. **Geometria simplificada:** o comprimento é calculado entre nós consecutivos
   do OSM; a distância real percorrida pode ser ligeiramente maior.
6. **Recorte geográfico:** vértices na borda podem ter rotas de fuga fora do
   extrato que não aparecem no grafo.
7. **Data do extrato:** os dados representam a base de 2026-05-06; mudanças
   viárias posteriores não são capturadas.

## Consequências para as próximas issues

- A lista de adjacência deve armazenar `int peso` junto ao vértice de destino.
- A matriz deve usar `0` para ausência e o peso positivo para presença,
  preservando o custo O(V²) de memória já documentado na Fase I.
- O leitor deve aceitar linhas no formato `u v peso` e manter compatibilidade
  com `u v` (peso padrão 1) para os arquivos da Fase I.
- A validação deve rejeitar pesos menores ou iguais a zero, embora o modelo
  recomendado nunca os produza.
- O Dijkstra pode ser implementado com pesos inteiros e distâncias em
  `long long`, sem risco de ponto flutuante no relaxamento.

## Próximo passo

A issue #44 formaliza a escolha acima em `documentacao/modelo_pesos.md`,
incluindo a unidade do peso, a tabela de velocidades padrão e a geração do
arquivo valorado do centro de São Paulo em
`dados/real/sp_centro_valorado.txt`.

#!/usr/bin/env python3
"""
gerar_pontos_interesse.py — Define os pontos de interesse da roteirização
(Fase II) sobre o grafo gerado por osm_para_grafo.py.

Cada ponto é um local real da região do extrato (Paulista / Consolação /
Bela Vista), dado por coordenadas aproximadas. O script associa cada local ao
vértice (interseção) mais próximo que pertença à maior Componente Fortemente
Conexa do grafo, garantindo que todo ponto alcance e seja alcançado por todos
os outros. Dois locais nunca recebem o mesmo vértice.

Uso:
    python3 scripts/gerar_pontos_interesse.py \
        dados/real/sp_centro.osm dados/pontos/sp_centro_pontos.txt

O primeiro ponto da lista é o depósito (garagem da frota): início e fim da
rota do Caixeiro Viajante. Ver documentacao/pontos_interesse.md.
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from osm_para_grafo import carregar_xml, comprimento_metros, extrair_arestas, \
    ler_coordenadas  # noqa: E402

# (nome, latitude, longitude). O primeiro é o depósito da frota.
# Coordenadas aproximadas; o vértice final é a interseção mais próxima.
LOCAIS = [
    ("Garagem da frota (Bela Vista)", -23.5580, -46.6480),
    ("MASP", -23.5614, -46.6559),
    ("Parque Trianon", -23.5627, -46.6577),
    ("Estacao Consolacao", -23.5578, -46.6604),
    ("Hospital Sirio-Libanes", -23.5571, -46.6545),
    ("Teatro Sergio Cardoso", -23.5604, -46.6446),
    ("Shopping Frei Caneca", -23.5532, -46.6527),
    ("Teatro Renault", -23.5560, -46.6418),
    ("Universidade Mackenzie", -23.5475, -46.6521),
    ("Praca Roosevelt", -23.5487, -46.6447),
    ("Cemiterio da Consolacao", -23.5497, -46.6597),
    ("Instituto Moreira Salles", -23.5560, -46.6624),
]


def maior_cfc(n, arestas_idx):
    """Devolve o conjunto de vértices da maior CFC (Kosaraju iterativo)."""
    adj = [[] for _ in range(n)]
    radj = [[] for _ in range(n)]
    for u, v in arestas_idx:
        adj[u].append(v)
        radj[v].append(u)

    visitado = [False] * n
    ordem = []
    for s in range(n):
        if visitado[s]:
            continue
        visitado[s] = True
        pilha = [(s, 0)]
        while pilha:
            u, i = pilha.pop()
            if i < len(adj[u]):
                pilha.append((u, i + 1))
                w = adj[u][i]
                if not visitado[w]:
                    visitado[w] = True
                    pilha.append((w, 0))
            else:
                ordem.append(u)

    comp = [-1] * n
    tamanhos = []
    for s in reversed(ordem):
        if comp[s] != -1:
            continue
        c = len(tamanhos)
        comp[s] = c
        pilha = [s]
        tam = 0
        while pilha:
            u = pilha.pop()
            tam += 1
            for w in radj[u]:
                if comp[w] == -1:
                    comp[w] = c
                    pilha.append(w)
        tamanhos.append(tam)

    maior = max(range(len(tamanhos)), key=lambda c: tamanhos[c])
    return {v for v in range(n) if comp[v] == maior}, tamanhos[maior]


def main():
    if len(sys.argv) != 3:
        print("uso: gerar_pontos_interesse.py <entrada.osm> <saida.txt>",
              file=sys.stderr)
        return 2

    entrada, saida = sys.argv[1], sys.argv[2]
    raiz = carregar_xml(entrada)
    coordenadas = ler_coordenadas(raiz)
    arestas, mapa = extrair_arestas(raiz, coordenadas)

    n = len(mapa)
    arestas_idx = [(mapa[a], mapa[b]) for a, b, _ in arestas]
    candidatos, tam_maior = maior_cfc(n, arestas_idx)
    coord_vertice = {i: coordenadas[osm_id] for osm_id, i in mapa.items()}

    usados = set()
    linhas = []
    for nome, lat, lon in LOCAIS:
        ordenados = sorted(
            candidatos,
            key=lambda v: comprimento_metros((lat, lon), coord_vertice[v]),
        )
        vertice = next(v for v in ordenados if v not in usados)
        usados.add(vertice)
        distancia = comprimento_metros((lat, lon), coord_vertice[vertice])
        linhas.append((vertice, nome, distancia))

    pasta = os.path.dirname(saida)
    if pasta:
        os.makedirs(pasta, exist_ok=True)
    with open(saida, "w", encoding="utf-8", newline="\n") as f:
        f.write("# Pontos de interesse da roteirizacao (Fase II)\n")
        f.write("# Gerado por scripts/gerar_pontos_interesse.py a partir de "
                f"{os.path.basename(entrada)}\n")
        f.write(f"# Grafo: V={n}; maior CFC com {tam_maior} vertices\n")
        f.write("# Formato: quantidade K; depois K linhas 'vertice nome'.\n")
        f.write("# O primeiro ponto e o deposito (inicio e fim da rota).\n")
        f.write("# Distancia entre a coordenada do local e o vertice escolhido:\n")
        for vertice, nome, distancia in linhas:
            f.write(f"#   {nome}: {distancia:.0f} m\n")
        f.write(f"{len(linhas)}\n")
        for vertice, nome, _ in linhas:
            f.write(f"{vertice} {nome}\n")

    print(f"{len(linhas)} pontos de interesse -> {saida} "
          f"(maior CFC: {tam_maior} de {n} vertices)")
    for vertice, nome, distancia in linhas:
        print(f"  {vertice:5d}  {nome}  ({distancia:.0f} m)")
    return 0


if __name__ == "__main__":
    sys.exit(main())

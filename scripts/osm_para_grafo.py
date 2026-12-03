#!/usr/bin/env python3
"""
osm_para_grafo.py — Converte um extrato .osm (XML do Overpass) para o
formato edge list do projeto (Fases I e II).

Uso:
  python3 scripts/osm_para_grafo.py entrada.osm saida.txt
  python3 scripts/osm_para_grafo.py entrada.osm saida_pond.txt --ponderado [distancia|tempo]
"""
import math
import sys
import xml.etree.ElementTree as ET

VIAS_CARRO = {
    "motorway", "trunk", "primary", "secondary", "tertiary",
    "unclassified", "residential", "service", "road", "living_street",
    "motorway_link", "trunk_link", "primary_link", "secondary_link",
    "tertiary_link",
}

VELOCIDADE_PADRAO_KMH = {
    "motorway": 90.0, "motorway_link": 60.0,
    "trunk": 70.0, "trunk_link": 50.0,
    "primary": 60.0, "primary_link": 40.0,
    "secondary": 50.0, "secondary_link": 35.0,
    "tertiary": 40.0, "tertiary_link": 30.0,
    "residential": 30.0, "unclassified": 30.0,
    "living_street": 20.0, "service": 20.0, "road": 30.0,
}


def haversine_metros(lat1, lon1, lat2, lon2):
    r = 6371000.0
    p1, p2 = math.radians(lat1), math.radians(lat2)
    dp = math.radians(lat2 - lat1)
    dl = math.radians(lon2 - lon1)
    a = math.sin(dp / 2.0) ** 2 + math.cos(p1) * math.cos(p2) * math.sin(dl / 2.0) ** 2
    return 2.0 * r * math.atan2(math.sqrt(a), math.sqrt(1.0 - a))


def eh_mao_unica(tags, junction):
    ow = tags.get("oneway", "").lower()
    if ow in ("yes", "true", "1") or junction == "roundabout":
        return "frente"
    if ow == "-1":
        return "tras"
    return "ambos"


def velocidade_ms(tags):
    hw = tags.get("highway", "residential")
    kmh = VELOCIDADE_PADRAO_KMH.get(hw, 30.0)
    ms_tag = tags.get("maxspeed", "").strip().split()[0] if tags.get("maxspeed") else ""
    if ms_tag.isdigit():
        kmh = float(ms_tag)
    return max(kmh / 3.6, 1.0)


def main():
    if len(sys.argv) < 3:
        print("Uso: osm_para_grafo.py <entrada.osm> <saida.txt> [--ponderado [distancia|tempo]]", file=sys.stderr)
        sys.exit(2)

    entrada, saida = sys.argv[1], sys.argv[2]
    ponderado = "--ponderado" in sys.argv
    metrica = "tempo" if "tempo" in sys.argv else "distancia"

    with open(entrada, "r", encoding="utf-8") as f:
        conteudo = f.read().lstrip()
    raiz = ET.fromstring(conteudo)

    coords = {}
    for node in raiz.iter("node"):
        nid = node.get("id")
        if nid and node.get("lat") and node.get("lon"):
            coords[nid] = (float(node.get("lat")), float(node.get("lon")))

    arestas = []
    vertices_usados = set()

    for way in raiz.iter("way"):
        tags = {t.get("k"): t.get("v") for t in way.iter("tag")}
        if tags.get("highway") not in VIAS_CARRO:
            continue
        nos = [nd.get("ref") for nd in way.iter("nd")]
        direcao = eh_mao_unica(tags, tags.get("junction"))
        vel = velocidade_ms(tags)
        for a, b in zip(nos, nos[1:]):
            dist_m = 1.0
            if a in coords and b in coords:
                dist_m = max(haversine_metros(*coords[a], *coords[b]), 0.1)
            peso = (dist_m / vel) if metrica == "tempo" else dist_m

            if direcao in ("frente", "ambos"):
                arestas.append((a, b, peso))
                vertices_usados.update((a, b))
            if direcao in ("tras", "ambos"):
                arestas.append((b, a, peso))
                vertices_usados.update((a, b))

    mapa = {osm_id: i for i, osm_id in enumerate(sorted(vertices_usados))}

    with open(saida, "w", encoding="utf-8") as f:
        f.write(f"{len(mapa)} {len(arestas)}\n")
        for a, b, peso in arestas:
            if ponderado:
                f.write(f"{mapa[a]} {mapa[b]} {peso:.2f}\n")
            else:
                f.write(f"{mapa[a]} {mapa[b]}\n")

    print(f"Vertices: {len(mapa)} | Arestas: {len(arestas)} -> {saida}")


if __name__ == "__main__":
    main()

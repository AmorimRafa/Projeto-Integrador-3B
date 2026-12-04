#!/usr/bin/env python3
# Arquivo para converter o arquivo sp_centro.osm
"""
osm_para_grafo.py — Converte um extrato .osm (XML do Overpass) para o
formato edge list do projeto (ver documentacao/formato_entrada.md).

Uso:
    python3 scripts/osm_para_grafo.py entrada.osm saida.txt
    python3 scripts/osm_para_grafo.py entrada.osm saida.txt --valorado
    python3 scripts/osm_para_grafo.py entrada.osm saida.txt --ponderado [distancia|tempo]

Sem --valorado, o arquivo gerado é a edge list da Fase I ("u v").
Com --valorado, cada aresta recebe o tempo estimado de viagem em
milissegundos inteiros ("u v peso"), conforme documentacao/modelo_pesos.md.
Este é o formato do dataset oficial da Fase II.
Com --ponderado, o peso é real com duas casas: a distância em metros
(padrão) ou o tempo em segundos ("tempo"). É uma métrica alternativa para
experimentos com os algoritmos de caminho_minimo/agm.
"""
import math
import re
import sys
import xml.etree.ElementTree as ET

VIAS_CARRO = {
    "motorway", "trunk", "primary", "secondary", "tertiary",
    "unclassified", "residential", "service", "road", "living_street",
    "motorway_link", "trunk_link", "primary_link", "secondary_link",
    "tertiary_link",
}

# Velocidades padrão (km/h) usadas quando a via não tem maxspeed numérico.
VELOCIDADE_PADRAO = {
    "motorway": 80,
    "trunk": 60,
    "primary": 50,
    "secondary": 40,
    "tertiary": 40,
    "unclassified": 30,
    "road": 30,
    "residential": 30,
    "service": 20,
    "living_street": 10,
    "motorway_link": 60,
    "trunk_link": 50,
    "primary_link": 40,
    "secondary_link": 30,
    "tertiary_link": 30,
}


def eh_mao_unica(tags, junction):
    """Retorna 'frente', 'tras' ou 'ambos' para o sentido da via."""
    ow = (tags.get("oneway") or "").lower()
    if ow == "-1":
        return "tras"
    if ow in ("yes", "true", "1") or junction == "roundabout":
        return "frente"
    return "ambos"


def carregar_xml(caminho):
    """Lê o .osm tolerando comentários antes da declaração XML."""
    with open(caminho, "r", encoding="utf-8") as f:
        texto = f.read()
    inicio = texto.find("<osm")
    if inicio < 0:
        raise SystemExit(f"arquivo OSM invalido: {caminho}")
    return ET.fromstring(texto[inicio:])


def ler_coordenadas(raiz):
    """Lê os nós do .osm e devolve {id_osm: (lat, lon)}."""
    coordenadas = {}
    for no in raiz.iter("node"):
        try:
            coordenadas[no.get("id")] = (
                float(no.get("lat")),
                float(no.get("lon")),
            )
        except (TypeError, ValueError):
            continue
    return coordenadas


def comprimento_metros(a, b):
    """Distância em metros entre dois pares (lat, lon), via Haversine."""
    raio_terra = 6371000.0
    lat1, lon1 = math.radians(a[0]), math.radians(a[1])
    lat2, lon2 = math.radians(b[0]), math.radians(b[1])
    dlat = lat2 - lat1
    dlon = lon2 - lon1
    h = (math.sin(dlat / 2.0) ** 2
         + math.cos(lat1) * math.cos(lat2) * math.sin(dlon / 2.0) ** 2)
    return 2.0 * raio_terra * math.asin(math.sqrt(h))


def velocidade_maxima(tags):
    """Extrai a velocidade de maxspeed; devolve None se não for numérica."""
    valor = (tags.get("maxspeed") or "").strip().lower()
    if not valor:
        return None
    achado = re.match(r"^(\d+(?:[.,]\d+)?)", valor)
    if not achado:
        return None
    numero = float(achado.group(1).replace(",", "."))
    if "mph" in valor:
        numero *= 1.609344
    return numero if numero > 0 else None


def velocidade_kmh(tags):
    """Velocidade da via: maxspeed numérico ou padrão pela classe."""
    velocidade = velocidade_maxima(tags)
    if velocidade is not None:
        return velocidade
    return VELOCIDADE_PADRAO.get(tags.get("highway"), 30.0)


def peso_ms(comprimento, velocidade):
    """Tempo de viagem em milissegundos inteiros, sempre positivo."""
    metros_por_segundo = velocidade / 3.6
    return max(1, int(round(1000.0 * comprimento / metros_por_segundo)))


def extrair_arestas(raiz, coordenadas, metrica="tempo_ms"):
    """Extrai as arestas dirigidas das vias de carro.

    Devolve (arestas, mapa): arestas é a lista de (id_osm_u, id_osm_v, peso)
    e mapa associa cada id OSM usado ao índice do vértice em [0, V).
    metrica: "tempo_ms" (inteiro, modelo oficial), "tempo" (segundos, real)
    ou "distancia" (metros, real).
    """
    arestas = []
    vertices_usados = set()

    for way in raiz.iter("way"):
        tags = {t.get("k"): t.get("v") for t in way.iter("tag")}
        if tags.get("highway") not in VIAS_CARRO:
            continue

        nos = [nd.get("ref") for nd in way.iter("nd")]
        direcao = eh_mao_unica(tags, tags.get("junction"))
        velocidade = velocidade_kmh(tags)

        for a, b in zip(nos, nos[1:]):
            if a not in coordenadas or b not in coordenadas:
                raise SystemExit(
                    f"no sem coordenadas no extrato: {a if a not in coordenadas else b}"
                )
            comprimento = comprimento_metros(coordenadas[a], coordenadas[b])
            if metrica == "distancia":
                peso = max(comprimento, 0.1)
            elif metrica == "tempo":
                peso = max(comprimento, 0.1) / (velocidade / 3.6)
            else:
                peso = peso_ms(comprimento, velocidade)

            if direcao in ("frente", "ambos"):
                arestas.append((a, b, peso))
                vertices_usados.update((a, b))
            if direcao in ("tras", "ambos"):
                arestas.append((b, a, peso))
                vertices_usados.update((a, b))

    # Mapeia ids OSM -> 0..n-1
    mapa = {osm_id: i for i, osm_id in enumerate(sorted(vertices_usados))}
    return arestas, mapa


def main():
    opcoes = ("--valorado", "--com-pesos", "--ponderado", "distancia", "tempo")
    argumentos = [a for a in sys.argv[1:] if a not in opcoes]
    valorado = any(a in ("--valorado", "--com-pesos") for a in sys.argv[1:])
    ponderado = "--ponderado" in sys.argv[1:]
    metrica_real = "tempo" if "tempo" in sys.argv[1:] else "distancia"

    if len(argumentos) != 2 or (valorado and ponderado):
        print("uso: osm_para_grafo.py <entrada.osm> <saida.txt> "
              "[--valorado | --ponderado [distancia|tempo]]",
              file=sys.stderr)
        return 2

    entrada, saida = argumentos
    raiz = carregar_xml(entrada)
    coordenadas = ler_coordenadas(raiz)
    metrica = metrica_real if ponderado else "tempo_ms"
    arestas, mapa = extrair_arestas(raiz, coordenadas, metrica)

    with open(saida, "w", encoding="utf-8", newline="\n") as f:
        f.write(f"{len(mapa)} {len(arestas)}\n")
        for a, b, peso in arestas:
            if valorado:
                f.write(f"{mapa[a]} {mapa[b]} {peso}\n")
            elif ponderado:
                f.write(f"{mapa[a]} {mapa[b]} {peso:.2f}\n")
            else:
                f.write(f"{mapa[a]} {mapa[b]}\n")

    if valorado:
        tipo = "valorado (tempo em ms)"
    elif ponderado:
        tipo = ("ponderado (tempo em s)" if metrica_real == "tempo"
                else "ponderado (distancia em m)")
    else:
        tipo = "sem pesos"
    print(f"Vertices: {len(mapa)} | Arestas: {len(arestas)} | {tipo} -> {saida}")


if __name__ == "__main__":
    sys.exit(main())

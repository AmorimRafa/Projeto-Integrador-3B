#!/usr/bin/env python3
"""
gerar_graficos.py — Gráficos da Fase I a partir de resultados/resultados.csv.

Usa os grafos gerados (dados/gerados/t1..t5) e separa lista e matriz:
  - tempo_tarjan.png, tempo_armadilhas.png, tempo_leitura.png
  - memoria_lista.png (memória da lista x matriz, escala log)

Uso: python3 scripts/gerar_graficos.py  (requer matplotlib)
"""
import csv
import os

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt  # noqa: E402

arquivo = "resultados/resultados.csv"
pasta = "resultados/graficos"

os.makedirs(pasta, exist_ok=True)

dados = {"lista": [], "matriz": []}
with open(arquivo, newline="", encoding="utf-8") as f:
    for linha in csv.DictReader(f):
        if "dados/gerados/" not in linha["dataset"]:
            continue
        dados.setdefault(linha["repr"], []).append({
            "V": int(linha["V"]),
            "E": int(linha["E"]),
            "memoria": int(linha["memoria_bytes"]),
            "leitura": float(linha["ms_leitura"]),
            "tarjan": float(linha["ms_tarjan"]),
            "armadilha": float(linha["ms_armadilha"]),
        })
for repr_ in dados:
    dados[repr_].sort(key=lambda x: x["V"])


def grafico(campo, titulo, ylabel, nome, log=False,
            rotulo_matriz="Matriz de adjacência"):
    plt.figure()
    for repr_, rotulo in (("lista", "Lista de adjacência"),
                          ("matriz", rotulo_matriz)):
        pts = dados.get(repr_, [])
        if not pts:
            continue
        xs = [d["V"] for d in pts]
        ys = [d[campo] for d in pts]
        if log:
            plt.semilogy(xs, ys, marker="o", label=rotulo)
        else:
            plt.plot(xs, ys, marker="o", label=rotulo)
    plt.xlabel("Número de vértices (V), E ≈ 4V")
    plt.ylabel(ylabel)
    plt.title(titulo)
    plt.grid(True, linestyle="--", alpha=0.6)
    plt.legend()
    plt.savefig(f"{pasta}/{nome}", dpi=300, bbox_inches="tight")
    plt.close()


# Tarjan e armadilhas percorrem vizinhos, então no modo matriz o programa
# roda sobre a lista derivada da matriz (a derivação não entra no tempo):
# a diferença entre as curvas é só de ordem/localidade dos nós.
DERIVADA = "Modo matriz (lista derivada da matriz)"
grafico("tarjan", "Tempo de execução de Tarjan (média de execuções)",
        "Tempo (ms)", "tempo_tarjan.png", rotulo_matriz=DERIVADA)
grafico("armadilha", "Tempo da análise de armadilhas de trânsito",
        "Tempo (ms)", "tempo_armadilhas.png", rotulo_matriz=DERIVADA)
grafico("leitura", "Tempo de leitura e validação", "Tempo (ms)",
        "tempo_leitura.png")
grafico("memoria", "Consumo de memória: lista x matriz", "Memória (bytes, log)",
        "memoria_lista.png", log=True)

print("Gráficos gerados com sucesso.")

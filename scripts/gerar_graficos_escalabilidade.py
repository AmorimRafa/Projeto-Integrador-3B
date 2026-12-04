#!/usr/bin/env python3
"""
gerar_graficos_escalabilidade.py — Gráficos dos testes de escalabilidade.

Lê resultados/escalabilidade.csv (gerado por scripts/escalabilidade.c) e
grava em resultados/graficos/:
  - escalabilidade_linear.png      algoritmos O(V+E) e O((V+E) log V)
  - escalabilidade_quadratica.png  algoritmos O(V^2) e Bellman-Ford
  - escalabilidade_loglog.png      todos em escala log-log, com retas de
                                   inclinação 1 e 2 como referência
  - escalabilidade_memoria.png     memória da lista x matriz x auxiliares
  - dijkstra_heap_vs_linear.png    Dijkstra com min-heap x seleção linear

Uso: python3 scripts/gerar_graficos_escalabilidade.py  (requer matplotlib)
"""
import csv
import os

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt  # noqa: E402

ARQ = "resultados/escalabilidade.csv"
PASTA = "resultados/graficos"

# Uma cor e um marcador fixos por série, iguais em todos os gráficos.
CORES = plt.get_cmap("tab20").colors
MARCADORES = "osD^v<>phX*"


def carregar():
    series = {}
    with open(ARQ, newline="", encoding="utf-8") as f:
        for linha in csv.DictReader(f):
            chave = f"{linha['algoritmo']} [{linha['estrutura']}]"
            if chave not in series:
                i = len(series)
                series[chave] = {"N": [], "E": [], "ms": [], "p25": [],
                                 "p75": [], "mem": [],
                                 "comp": linha["complexidade"],
                                 # tons escuros do tab20 primeiro, depois os claros
                                 "cor": CORES[(2 * i) % 20 + (i // 10) % 2],
                                 "marcador": MARCADORES[i % len(MARCADORES)]}
            s = series[chave]
            s["N"].append(int(linha["N"]))
            s["E"].append(int(linha["E"]))
            s["ms"].append(float(linha["ms_mediana"]))
            s["p25"].append(float(linha["ms_p25"]))
            s["p75"].append(float(linha["ms_p75"]))
            s["mem"].append(int(linha["memoria_bytes"]))
    return series


def grafico_tempo(series, chaves, titulo, arquivo):
    plt.figure(figsize=(8, 5))
    for c in chaves:
        if c not in series:
            continue
        s = series[c]
        erro = [[m - a for m, a in zip(s["ms"], s["p25"])],
                [b - m for m, b in zip(s["ms"], s["p75"])]]
        plt.errorbar(s["N"], s["ms"], yerr=erro, marker=s["marcador"],
                     color=s["cor"], capsize=3, label=f"{c} — {s['comp']}")
    plt.title(titulo)
    plt.xlabel("Número de vértices do subconjunto (N)")
    plt.ylabel("Tempo (ms) — mediana, barras P25–P75")
    plt.grid(True, linestyle="--", alpha=0.6)
    plt.legend(fontsize=8)
    plt.tight_layout()
    plt.savefig(os.path.join(PASTA, arquivo), dpi=300)
    plt.close()


def grafico_loglog(series):
    plt.figure(figsize=(9, 6))
    n_min = n_max = None
    for c, s in series.items():
        plt.loglog(s["N"], s["ms"], marker=s["marcador"], markersize=4,
                   color=s["cor"], label=c)
        n_min = min(s["N"]) if n_min is None else min(n_min, min(s["N"]))
        n_max = max(s["N"]) if n_max is None else max(n_max, max(s["N"]))
    # retas de referência ancoradas em N mínimo (formas de crescimento)
    base = 1e-3
    xs = [n_min, n_max]
    plt.loglog(xs, [base, base * (n_max / n_min)], "k--", linewidth=1,
               label="referência: inclinação 1 (linear)")
    plt.loglog(xs, [base, base * (n_max / n_min) ** 2], "k:", linewidth=1,
               label="referência: inclinação 2 (quadrático)")
    plt.title("Crescimento do tempo (escala log-log)")
    plt.xlabel("N (log)")
    plt.ylabel("Tempo (ms, log) — mediana")
    plt.grid(True, which="both", linestyle="--", alpha=0.4)
    plt.legend(fontsize=7, ncol=2)
    plt.tight_layout()
    plt.savefig(os.path.join(PASTA, "escalabilidade_loglog.png"), dpi=300)
    plt.close()


def grafico_memoria(series):
    plt.figure(figsize=(8, 5))
    for c in ["Construcao [lista]", "Construcao [matriz]",
              "Dijkstra (min-heap) [lista]", "Tarjan (CFCs) [lista]",
              "Kruskal (union-find) [lista]"]:
        if c not in series:
            continue
        rotulo = {"Construcao [lista]": "Lista de adjacência",
                  "Construcao [matriz]": "Matriz de adjacência"}.get(
                      c, f"Auxiliar: {c}")
        s = series[c]
        plt.semilogy(s["N"], s["mem"], marker=s["marcador"], color=s["cor"],
                     label=rotulo)
    plt.title("Memória: lista x matriz de adjacência e estruturas auxiliares")
    plt.xlabel("Número de vértices do subconjunto (N)")
    plt.ylabel("Memória (bytes, log)")
    plt.grid(True, which="both", linestyle="--", alpha=0.4)
    plt.legend(fontsize=8)
    plt.tight_layout()
    plt.savefig(os.path.join(PASTA, "escalabilidade_memoria.png"), dpi=300)
    plt.close()


def main():
    os.makedirs(PASTA, exist_ok=True)
    series = carregar()
    grafico_tempo(series,
                  ["Construcao [lista]", "Tarjan (CFCs) [lista]",
                   "Armadilhas [lista]", "Dijkstra (min-heap) [lista]",
                   "Kruskal (union-find) [lista]", "Prim (min-heap) [lista]"],
                  "Algoritmos lineares e quase lineares (lista de adjacência)",
                  "escalabilidade_linear.png")
    grafico_tempo(series,
                  ["Construcao [matriz]", "Dijkstra (selecao linear) [lista]",
                   "Dijkstra (selecao linear) [matriz]",
                   "Prim (varredura) [matriz]", "Bellman-Ford [lista]"],
                  "Algoritmos quadráticos e Bellman-Ford",
                  "escalabilidade_quadratica.png")
    grafico_tempo(series,
                  ["Dijkstra (min-heap) [lista]",
                   "Dijkstra (selecao linear) [lista]",
                   "Dijkstra (selecao linear) [matriz]"],
                  "Dijkstra: min-heap x seleção linear",
                  "dijkstra_heap_vs_linear.png")
    grafico_loglog(series)
    grafico_memoria(series)
    print(f"Graficos de escalabilidade gerados em {PASTA}/")


if __name__ == "__main__":
    main()

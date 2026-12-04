import os
import pandas as pd
import matplotlib.pyplot as plt

CSV_PATH = "resultados/comparacao_tsp.csv"
OUT_DIR = "resultados/graficos"
os.makedirs(OUT_DIR, exist_ok=True)

df = pd.read_csv(CSV_PATH)
df_fb = df[df["tempo_fb_ms"] >= 0]

# 1. Tempo de Execução (escala logarítmica para ver o crescimento exponencial)
plt.figure(figsize=(8, 5))
plt.plot(df_fb["k"], df_fb["tempo_fb_ms"], marker="o", label="Força Bruta")
plt.plot(df["k"], df["tempo_bt_ms"], marker="s", label="Backtracking (Branch & Bound)")
plt.plot(df["k"], df["tempo_guloso_ms"], marker="^", label="Heurística Gulosa")
plt.title("Tempo de Execução TSP vs. Quantidade de Pontos (k)")
plt.xlabel("Quantidade de Pontos (k)")
plt.ylabel("Tempo (ms)")
plt.yscale("log")
plt.grid(True, linestyle="--", alpha=0.6)
plt.legend()
plt.tight_layout()
plt.savefig(f"{OUT_DIR}/tsp_tempo_execucao.png", dpi=300)
plt.close()

# 2. Comparação de Custo (Exata vs Heurística)
plt.figure(figsize=(8, 5))
plt.plot(df["k"], df["custo_bt"], marker="o", label="Solução Exata (Ótimo)")
plt.plot(df["k"], df["custo_guloso"], marker="s", label="Heurística Gulosa")
plt.title("Qualidade da Solução: Custo Exato vs. Heurística")
plt.xlabel("Quantidade de Pontos (k)")
plt.ylabel("Custo Total (ms)")
plt.grid(True, linestyle="--", alpha=0.6)
plt.legend()
plt.tight_layout()
plt.savefig(f"{OUT_DIR}/tsp_custo_comparacao.png", dpi=300)
plt.close()

# 3. Crescimento / Complexidade (Rotas ou Nós Avaliados)
plt.figure(figsize=(8, 5))
plt.plot(df_fb["k"], df_fb["aval_fb"], marker="o", label="Força Bruta (rotas)")
plt.plot(df["k"], df["aval_bt"], marker="s", label="Backtracking (nós expandidos)")
plt.plot(df["k"], df["aval_guloso"], marker="^", label="Guloso (candidatos)")
plt.title("Crescimento de Complexidade: Estados Avaliados")
plt.xlabel("Quantidade de Pontos (k)")
plt.ylabel("Quantidade Avaliada")
plt.yscale("log")
plt.grid(True, linestyle="--", alpha=0.6)
plt.legend()
plt.tight_layout()
plt.savefig(f"{OUT_DIR}/tsp_complexidade.png", dpi=300)
plt.close()

# 4. Consumo de Memória
plt.figure(figsize=(8, 5))
plt.plot(df["k"], df["memoria_bytes"], marker="o", color="purple", label="Memória Auxiliar TSP")
plt.title("Consumo de Memória Auxiliar vs. Pontos (k)")
plt.xlabel("Quantidade de Pontos (k)")
plt.ylabel("Memória (bytes)")
plt.grid(True, linestyle="--", alpha=0.6)
plt.legend()
plt.tight_layout()
plt.savefig(f"{OUT_DIR}/tsp_memoria.png", dpi=300)
plt.close()

print("Graficos gerados em resultados/graficos/!")
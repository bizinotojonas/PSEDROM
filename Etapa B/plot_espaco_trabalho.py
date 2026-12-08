import pandas as pd
import matplotlib.pyplot as plt
from pathlib import Path

# ==========================================
# 1. LEITURA DOS DADOS
# ==========================================



# Caminho da pasta onde está o próprio script
pasta = Path(__file__).parent

# Caminho completo do CSV
arquivo = pasta / "espaco_trabalho.csv"

# Leitura dos dados
dados = pd.read_csv(arquivo)

x = dados["x"]
z = dados["z"]
phi = dados["phi"]

# ==========================================
# 2. CONFIGURAÇÃO DO GRÁFICO
# ==========================================

fig, ax = plt.subplots(figsize=(10, 8))

# Gráfico de dispersão
grafico = ax.scatter(
    x,
    z,
    c=phi,
    cmap="twilight",
    s=8,
    alpha=0.65,
    linewidths=0
)

# ==========================================
# 3. PERSONALIZAÇÃO
# ==========================================

ax.set_title(
    "Espaço de Trabalho do Robô",
    fontsize=15
)

ax.set_xlabel("X (m)", fontsize=12)
ax.set_ylabel("Z (m)", fontsize=12)

# Mantém a mesma proporção entre X e Z
ax.set_aspect("equal", adjustable="box")

# Grade
ax.grid(True, alpha=0.3)

# Barra de cores
barra = fig.colorbar(grafico, ax=ax)
barra.set_label("Orientação φ (graus)", fontsize=11)

# Ajusta espaçamentos
plt.tight_layout()

# ==========================================
# 4. EXIBIÇÃO E SALVAMENTO
# ==========================================

plt.savefig(
    pasta / "grafico_espaco_trabalho.png",
    dpi=300,
    bbox_inches="tight"
)

plt.show()

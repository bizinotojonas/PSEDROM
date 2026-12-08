import pandas as pd
import matplotlib.pyplot as plt
from pathlib import Path

pasta = Path(__file__).parent
dados = pd.read_csv(pasta / "espaco_restrito.csv")

fig, ax = plt.subplots(figsize=(10, 8))
grafico = ax.scatter(dados["x"], dados["z"], c=dados["theta3"], cmap="viridis",
                     s=8, alpha=0.65, linewidths=0)
ax.scatter([0], [0], s=45, marker="s", color="red", label="Base do robô")

ax.set_title("Espaço de Trabalho Restrito (pé paralelo ao solo)", fontsize=15)
ax.set_xlabel("X (m)", fontsize=12)
ax.set_ylabel("Z (m)", fontsize=12)
ax.set_aspect("equal", adjustable="box")
ax.grid(True, alpha=0.3)
ax.legend()

barra = fig.colorbar(grafico, ax=ax)
barra.set_label("θ3 (graus)", fontsize=11)

plt.tight_layout()
plt.savefig(pasta / "grafico_espaco_restrito.png", dpi=300, bbox_inches="tight")
plt.show()

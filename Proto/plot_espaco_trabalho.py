import csv
import os
import matplotlib.pyplot as plt

base = os.path.dirname(os.path.abspath(__file__))
caminho_csv = os.path.join(base, 'espaco_trabalho.csv')
caminho_png = os.path.join(base, 'espaco_trabalho.png')

x, z = [], []
with open(caminho_csv, newline='', encoding='utf-8') as arquivo:
    leitor = csv.DictReader(arquivo)
    for linha in leitor:
        x.append(float(linha['x']))
        z.append(float(linha['z']))

plt.figure(figsize=(9, 8))
plt.scatter(x, z, s=2, alpha=0.35, linewidths=0, label='Posicoes alcancaveis')
plt.scatter([0], [0], s=45, marker='s', color='red', label='Base do robo')
plt.title(f'Espaco de trabalho alcancavel ({len(x):,} amostras)')
plt.xlabel('Posicao X (m)')
plt.ylabel('Posicao Z (m)')
plt.axis('equal')
plt.grid(True, alpha=0.3)
plt.legend()
plt.tight_layout()
plt.savefig(caminho_png, dpi=300)
print('Grafico salvo em:', caminho_png)
plt.show()

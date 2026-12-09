"""Entrada e grafico interativo. Todo o calculo e feito por consulta.cpp."""
import math
import os
import re
import subprocess
import sys
from pathlib import Path

import matplotlib.pyplot as plt
from matplotlib.widgets import Button, TextBox

PASTA = Path(__file__).resolve().parent
EXE = PASTA / ("consulta.exe" if os.name == "nt" else "consulta")


def compilar():
    """Recompila se o executavel nao existe ou se o codigo C++ mudou."""
    fontes = [PASTA / "consulta.cpp", PASTA / "cinematica.hpp"]
    if EXE.exists() and EXE.stat().st_mtime >= max(f.stat().st_mtime for f in fontes):
        return
    print("Compilando consulta.cpp...")
    try:
        subprocess.run(["g++", "-std=c++17", str(fontes[0]), "-o", str(EXE)], check=True)
    except (FileNotFoundError, subprocess.CalledProcessError):
        sys.exit("Nao foi possivel compilar. Verifique se o g++ esta no PATH.")


compilar()
cpp = subprocess.Popen([str(EXE)], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)


def enviar(comando):
    cpp.stdin.write(comando + "\n")
    cpp.stdin.flush()


def ler():
    linha = cpp.stdout.readline()
    if not linha:
        sys.exit("O programa C++ foi encerrado.")
    return linha.strip()


fig, ax = plt.subplots(figsize=(9, 8))
fig.subplots_adjust(bottom=0.20)

# Fronteira (condicoes de contorno), calculada pelo C++.
enviar("F")
curvas = [([], []) for _ in range(6)]
while (linha := ler()) != "FIM":
    _, i, x, z = linha.split()
    curvas[int(i)][0].append(float(x))
    curvas[int(i)][1].append(float(z))
for i, (xs, zs) in enumerate(curvas):
    ax.plot(xs, zs, lw=2, label=f"C{i + 1}")

ax.set_title("Digite 'x z' abaixo ou clique no gráfico")
ax.set_xlabel("X (m)")
ax.set_ylabel("Z (m)")
ax.set_xlim(-0.35, 0.60)
ax.set_ylim(-0.55, 0.35)
ax.set_aspect("equal", adjustable="box")
ax.grid(True, alpha=0.3)
ax.legend(loc="upper left")
desenhos = []  # itens apagados pelo botao Limpar


def consultar(x, z):
    enviar(f"{x:.10f} {z:.10f}")
    while not (linha := ler()).startswith("R "):
        print(linha)  # avisos do C++
    px, pz, dentro, t1, t2, t3 = linha.split()[1:]
    px, pz = float(px), float(pz)
    angulos = f"θ = ({float(t1):.2f}°, {float(t2):.2f}°, {float(t3):.2f}°)"

    if dentro == "1":
        desenhos.extend(ax.plot(x, z, "o", color="green", zorder=5))
        texto = f"Dentro: ({x:.4f}, {z:.4f})  {angulos}"
    else:
        # Reta entre o ponto solicitado (X) e o ponto retornado (circulo).
        desenhos.extend(ax.plot([x, px], [z, pz], "k--", lw=1, zorder=4))
        desenhos.extend(ax.plot(x, z, "x", color="red", ms=9, mew=2, zorder=5))
        desenhos.extend(ax.plot(px, pz, "o", color="black", zorder=5))
        texto = (f"Fora: ({x:.4f}, {z:.4f}) → ({px:.4f}, {pz:.4f})  "
                 f"d = {math.hypot(px - x, pz - z):.4f} m  {angulos}")

    # Amplia os eixos se o ponto solicitado cair fora da area visivel.
    (x0, x1), (z0, z1) = ax.get_xlim(), ax.get_ylim()
    ax.set_xlim(min(x0, x - 0.05), max(x1, x + 0.05))
    ax.set_ylim(min(z0, z - 0.05), max(z1, z + 0.05))
    print(texto)
    resultado.set_text(texto)
    fig.canvas.draw_idle()


def ao_digitar(texto):
    if not texto.strip():
        return
    numeros = re.findall(r"-?\d+(?:[.,]\d+)?", texto.replace("−", "-"))
    if len(numeros) != 2:
        resultado.set_text("Entrada inválida. Exemplo: 0.10 -0.45")
        fig.canvas.draw_idle()
        return
    caixa.set_val("")
    consultar(*(float(n.replace(",", ".")) for n in numeros))


def ao_clicar(evento):
    barra = fig.canvas.toolbar
    if evento.inaxes is ax and evento.button == 1 and not (barra and barra.mode):
        consultar(evento.xdata, evento.ydata)


def limpar(_):
    while desenhos:
        desenhos.pop().remove()
    resultado.set_text("")
    fig.canvas.draw_idle()


resultado = fig.text(0.5, 0.095, "", ha="center", fontsize=9)
caixa = TextBox(fig.add_axes([0.28, 0.025, 0.35, 0.05]), "Ponto (x z): ")
caixa.on_submit(ao_digitar)
botao = Button(fig.add_axes([0.68, 0.025, 0.14, 0.05]), "Limpar")
botao.on_clicked(limpar)
fig.canvas.mpl_connect("button_press_event", ao_clicar)

plt.show()
cpp.stdin.close()

"""SimTrag: escolha P0 e Pf (clique ou digitando) e gere theta(t) e omega(t).
Todo o calculo e feito por SimTrag_consulta.cpp (usa cinematica.hpp e trajetoria.hpp)."""
import hashlib
import math
import os
import re
import subprocess
import sys
from pathlib import Path

import matplotlib.pyplot as plt
from matplotlib.widgets import Button, TextBox

PASTA = Path(__file__).resolve().parent
EXE = PASTA / ("SimTrag_consulta.exe" if os.name == "nt" else "SimTrag_consulta")
DT = 0.01  # passo de amostragem pedido no enunciado [s]


def compilar():
    """Recompila se o executavel nao existe ou se o CONTEUDO dos fontes mudou
    (assim editar PHI_ALVO em cinematica.hpp sempre gera um novo executavel)."""
    fontes = [PASTA / "SimTrag_consulta.cpp", PASTA / "cinematica.hpp", PASTA / "trajetoria.hpp"]
    hash_atual = hashlib.sha256(b"".join(f.read_bytes() for f in fontes)).hexdigest()
    arq_hash = PASTA / (EXE.name + ".hash")
    if EXE.exists() and arq_hash.exists() and arq_hash.read_text() == hash_atual:
        return
    print("Compilando SimTrag_consulta.cpp...")
    try:
        subprocess.run(["g++", "-std=c++17", str(fontes[0]), "-o", str(EXE)], check=True)
    except FileNotFoundError:
        sys.exit("g++ nao encontrado. Verifique se ele esta no PATH.")
    except subprocess.CalledProcessError:
        sys.exit("Falha ao compilar (se o executavel ainda estiver aberto em outro "
                 "processo, feche-o e tente de novo).")
    arq_hash.write_text(hash_atual)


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


# ---------------------------------------------------------------- fronteira
enviar("F")
phi = ""
curvas = {}
while (linha := ler()) != "FIM":
    if linha.startswith("PHI "):
        phi = linha.split()[1]
        continue
    _, i, x, z = linha.split()
    xs, zs = curvas.setdefault(int(i), ([], []))
    xs.append(float(x))
    zs.append(float(z))
if not curvas:
    sys.exit(f"phi = {phi} nao tem nenhuma configuracao valida.")
todos_x = [v for xs, _ in curvas.values() for v in xs]
todos_z = [v for _, zs in curvas.values() for v in zs]

# ---------------------------------------------------------------- figuras
fig, ax = plt.subplots(figsize=(9, 8), num="SimTrag - escolha dos pontos")
fig.subplots_adjust(bottom=0.34)
for i, (xs, zs) in sorted(curvas.items()):
    ax.plot(xs, zs, lw=2, label=f"C{i + 1}")
ax.set_title(f"φ = {phi}° — clique para definir P0 e Pf (alternando) ou digite abaixo")
ax.set_xlabel("X (m)")
ax.set_ylabel("Z (m)")
ax.set_xlim(min(todos_x) - 0.15, max(todos_x) + 0.15)
ax.set_ylim(min(todos_z) - 0.15, max(todos_z) + 0.15)
ax.set_aspect("equal", adjustable="box")
ax.grid(True, alpha=0.3)
ax.legend(loc="upper left")

fig2 = plt.figure("SimTrag - juntas", figsize=(14, 7))
fig2.text(0.5, 0.5, "Defina P0 e Pf e clique em 'Gerar'", ha="center", fontsize=14)

marcadores = []   # P0 / Pf desenhados
trajetoria = []   # caminho desenhado
estado = {"proximo": "p0"}


# ---------------------------------------------------------------- utilidades
def numeros(texto, n):
    achados = re.findall(r"-?\d+(?:[.,]\d+)?", texto.replace("−", "-"))
    if len(achados) != n:
        raise ValueError(texto)
    return [float(v.replace(",", ".")) for v in achados]


def na_area(x, z):
    enviar(f"P {x:.10f} {z:.10f}")
    while not (linha := ler()).startswith("R "):
        print(linha)
    return linha.split()[3] == "1"


def status(msg):
    resultado.set_text(msg)
    fig.canvas.draw_idle()


def expandir_eixos(pontos):
    (x0, x1), (z0, z1) = ax.get_xlim(), ax.get_ylim()
    for x, z in pontos:
        x0, x1 = min(x0, x - 0.05), max(x1, x + 0.05)
        z0, z1 = min(z0, z - 0.05), max(z1, z + 0.05)
    ax.set_xlim(x0, x1)
    ax.set_ylim(z0, z1)


def atualizar_marcadores():
    while marcadores:
        marcadores.pop().remove()
    for caixa, nome, forma, cor in ((caixa_p0, "P0", "o", "green"), (caixa_pf, "Pf", "s", "blue")):
        try:
            x, z = numeros(caixa.text, 2)
        except ValueError:
            continue
        dentro = na_area(x, z)
        marcadores.extend(ax.plot(x, z, forma, color=cor, ms=9, zorder=6,
                                  mfc=cor if dentro else "none", mew=2))
        marcadores.append(ax.annotate(nome + ("" if dentro else " (fora)"), (x, z),
                                      textcoords="offset points", xytext=(8, 8), color=cor,
                                      fontsize=10, zorder=7))
        expandir_eixos([(x, z)])
    fig.canvas.draw_idle()


# ---------------------------------------------------------------- geracao
def desenhar_juntas(d, titulo):
    t = [r[0] for r in d]
    fig2.clf()
    eixos = fig2.subplots(2, 3, sharex=True)
    sat_t = [r[0] for r in d if r[11] == 1]
    for j in range(3):
        ang = [r[5 + j] for r in d]
        vel = [r[8 + j] for r in d]
        a, b = eixos[0][j], eixos[1][j]
        a.plot(t, ang, color=f"C{j}", lw=2)
        a.scatter(sat_t, [r[5 + j] for r in d if r[11] == 1], s=14, color="red", zorder=3,
                  label="alvo saturado" if j == 0 and sat_t else None)
        a.set_title(f"θ{j + 1}(t)")
        a.set_ylabel("graus")
        b.plot(t, vel, color=f"C{j}", lw=2)
        b.axhline(0, color="gray", lw=0.8)
        b.set_title(f"ω{j + 1}(t)")
        b.set_ylabel("graus/s")
        b.set_xlabel("t (s)")
        a.grid(True, alpha=0.3)
        b.grid(True, alpha=0.3)
    if sat_t:
        eixos[0][0].legend()
    fig2.suptitle(titulo, fontsize=13)
    fig2.tight_layout(rect=(0, 0, 1, 0.95))
    fig2.canvas.draw_idle()


def gerar(_=None):
    try:
        x0, z0 = numeros(caixa_p0.text, 2)
        xf, zf = numeros(caixa_pf.text, 2)
        T = numeros(caixa_T.text, 1)[0]
        zt = caixa_z.text.strip()
        zmax = numeros(zt, 1)[0] if zt else max(z0, zf) + 0.06
    except ValueError:
        status("Entrada inválida. Exemplos: P0 = -0.08 -0.35 | z_max = -0.29 | T = 1.0")
        return
    if T < 2 * DT:
        status(f"T precisa ser pelo menos {2 * DT:g} s.")
        return

    enviar(f"T {x0:.10f} {z0:.10f} {xf:.10f} {zf:.10f} {zmax:.10f} {T:.10f} {DT}")
    dados = []
    while (linha := ler()) != "FIM":
        if linha.startswith("S "):
            dados.append([float(v) for v in linha.split()[1:]])
        else:
            print(linha)  # avisos do C++
    if not dados:
        status("Nenhuma trajetória gerada (veja o terminal).")
        return

    atualizar_marcadores()
    while trajetoria:
        trajetoria.pop().remove()
    trajetoria.extend(ax.plot([r[1] for r in dados], [r[2] for r in dados], "--", color="gray", lw=1.5,
                              zorder=3, label="_desejada"))
    trajetoria.extend(ax.plot([r[3] for r in dados], [r[4] for r in dados], lw=2.5,
                              color="black", zorder=4))
    sat = [r for r in dados if r[11] == 1]
    if sat:
        trajetoria.append(ax.scatter([r[3] for r in sat], [r[4] for r in sat], s=14,
                                     color="red", zorder=5))
    expandir_eixos([(r[1], r[2]) for r in dados])

    wmax = [max(abs(r[8 + j]) for r in dados) for j in range(3)]
    texto = (f"{len(dados)} amostras | saturadas: {len(sat)} | "
             f"|ω|máx = ({wmax[0]:.1f}, {wmax[1]:.1f}, {wmax[2]:.1f}) °/s | z_max = {zmax:.3f} m")
    print(texto)
    status(texto)
    desenhar_juntas(dados, f"SimTrag — φ = {phi}° | P0 = ({x0:.3f}, {z0:.3f}) → "
                           f"Pf = ({xf:.3f}, {zf:.3f}) | T = {T:g} s")


def ao_clicar(evento):
    barra = fig.canvas.toolbar
    if evento.inaxes is not ax or evento.button != 1 or (barra and barra.mode):
        return
    caixa = caixa_p0 if estado["proximo"] == "p0" else caixa_pf
    caixa.eventson = False  # set_val nao deve disparar on_submit
    caixa.set_val(f"{evento.xdata:.4f} {evento.ydata:.4f}")
    caixa.eventson = True
    estado["proximo"] = "pf" if estado["proximo"] == "p0" else "p0"
    atualizar_marcadores()
    status(f"Próximo clique define {'P0' if estado['proximo'] == 'p0' else 'Pf'}.")


def limpar(_=None):
    while trajetoria:
        trajetoria.pop().remove()
    while marcadores:
        marcadores.pop().remove()
    estado["proximo"] = "p0"
    status("")


# ---------------------------------------------------------------- widgets
resultado = fig.text(0.5, 0.248, "", ha="center", fontsize=9)
caixa_p0 = TextBox(fig.add_axes([0.14, 0.17, 0.28, 0.04]), "P0 (x z): ", initial="-0.08 -0.35")
caixa_pf = TextBox(fig.add_axes([0.62, 0.17, 0.28, 0.04]), "Pf (x z): ", initial="0.08 -0.35")
caixa_z = TextBox(fig.add_axes([0.14, 0.10, 0.28, 0.04]), "z_max (m): ", initial="-0.29")
caixa_T = TextBox(fig.add_axes([0.62, 0.10, 0.28, 0.04]), "T (s): ", initial="1.0")
for c in (caixa_p0, caixa_pf):
    c.on_submit(lambda _t: atualizar_marcadores())
caixa_z.on_submit(gerar)
caixa_T.on_submit(gerar)
botao_gerar = Button(fig.add_axes([0.30, 0.025, 0.18, 0.05]), "Gerar")
botao_gerar.on_clicked(gerar)
botao_limpar = Button(fig.add_axes([0.52, 0.025, 0.18, 0.05]), "Limpar")
botao_limpar.on_clicked(limpar)
fig.canvas.mpl_connect("button_press_event", ao_clicar)

atualizar_marcadores()
status("z_max vazio = 0,06 m acima do ponto mais alto. Clique no gráfico para trocar P0/Pf.")
plt.show()
cpp.stdin.close()

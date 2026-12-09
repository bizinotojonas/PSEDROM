// espaco_restrito.cpp - espaco de trabalho com o pe paralelo ao solo (phi = PHI_ALVO, ver cinematica.hpp).
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <filesystem>
#include <fstream>
#include <random>
#include <string>

#include "cinematica.hpp"

// Script de plotagem, gravado ao lado do executavel.
static const char *SCRIPT_MODELO = R"PY(import pandas as pd
import matplotlib.pyplot as plt
from pathlib import Path

pasta = Path(__file__).parent
dados = pd.read_csv(pasta / "espaco_restrito.csv")

fig, ax = plt.subplots(figsize=(10, 8))
grafico = ax.scatter(dados["x"], dados["z"], c=dados["theta3"], cmap="viridis",
                     s=8, alpha=0.65, linewidths=0)
ax.scatter([0], [0], s=45, marker="s", color="red", label="Base do robô")

ax.set_title("Espaço de Trabalho Restrito (φ = @PHI@°)", fontsize=15)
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
)PY";

int main(int, char *argv[])
{
    const int META = 10000; // quantidade de pontos validos desejada

    // Arquivos de saida na mesma pasta do executavel.
    const std::filesystem::path pasta = std::filesystem::absolute(argv[0]).parent_path();
    const std::string caminho_csv = (pasta / "espaco_restrito.csv").string();
    const std::string caminho_py  = (pasta / "plot_espaco_restrito.py").string();

    std::ofstream csv(caminho_csv);
    if (!csv.is_open()) {
        printf("Erro ao criar %s\n", caminho_csv.c_str());
        return 1;
    }
    csv << "x,z,theta1,theta2,theta3\n";
    csv.precision(10);

    // Sorteia ALVOS (x, z) em um retangulo que contem toda a regiao alcancavel.
    std::random_device rd;
    std::mt19937 gerador(rd());
    // Retangulo = caixa envolvente da fronteira (depende so de PHI_ALVO).
    const Caixa cx = caixa_fronteira();
    if (fronteira().arestas == 0) {
        printf("PHI_ALVO = %g nao tem nenhuma configuracao valida.\n", PHI_ALVO);
        return 1;
    }
    std::uniform_real_distribution<double> sorteio_x(cx.xmin, cx.xmax);
    std::uniform_real_distribution<double> sorteio_z(cx.zmin, cx.zmax);

    int validos = 0;
    long tentativas = 0;
    while (validos < META) {
        const double x = sorteio_x(gerador);
        const double z = sorteio_z(gerador);
        ++tentativas;

        const theta t = cinematica_inversa(x, z);
        if (isnan(t.t1)) continue; // alvo sem solucao: sorteia outro

        csv << x << ',' << z << ',' << t.t1 << ',' << t.t2 << ',' << t.t3 << '\n';
        ++validos;
    }
    csv.close();

    printf("%d pontos validos em %ld tentativas (%.1f%% aceitos).\n",
           validos, tentativas, 100.0 * validos / tentativas);

    char phi_txt[32];
    snprintf(phi_txt, sizeof phi_txt, "%g", PHI_ALVO);
    std::string script = SCRIPT_MODELO;
    script.replace(script.find("@PHI@"), 5, phi_txt);
    std::ofstream py(caminho_py);
    py << script;
    py.close();
    if (!py) {
        printf("Erro ao criar %s\n", caminho_py.c_str());
        return 1;
    }

#ifdef _WIN32
    const std::string interpretador = "py -3";
#else
    const std::string interpretador = "python3";
#endif
    if (system((interpretador + " \"" + caminho_py + "\"").c_str()) != 0) {
        printf("Falha ao executar o Python. Rode manualmente: %s\n", caminho_py.c_str());
        return 1;
    }
    return 0;
}
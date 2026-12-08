// main.cpp - sorteio dos angulos, amostragem do espaco de trabalho e grafico.
#include <stdio.h>
#include <stdlib.h>
#include <fstream>
#include <filesystem>
#include <random>
#include <algorithm>
#include <string>

#include "cinematica.hpp"

// Os limites mecanicos (em cinematica.hpp) permanecem FIXOS: eles definem apenas o
// intervalo permitido de cada junta. Os valores aleatorios sao os tres ARGUMENTOS
// (theta1, theta2 e theta3) enviados para cinematica_direta().
struct Angulos {
    double theta1;
    double theta2;
    double theta3;
};

// Sorteia uma configuracao de entrada para a funcao cinematica_direta().
Angulos gerar_angulos_aleatorios(std::mt19937 &gerador)
{
    // As distribuicoes usam os limites mecanicos como fronteiras do sorteio;
    // os limites em si nao sao alterados nem sorteados.
    static std::uniform_real_distribution<double> sorteio_theta1(T1_MIN, T1_MAX);
    static std::uniform_real_distribution<double> sorteio_theta2(T2_MIN, T2_MAX);
    static std::uniform_real_distribution<double> sorteio_theta3(T3_MIN, T3_MAX);

    return {
        sorteio_theta1(gerador),
        sorteio_theta2(gerador),
        sorteio_theta3(gerador)
    };
}

// Gera pelo menos 10.000 conjuntos aleatorios de argumentos da cinematica direta,
// calcula a ponta do robo e salva as posicoes X/Z na pasta do executavel.
bool gerar_amostragem_espaco_trabalho(const std::string &pasta_saida, int quantidade = 10000)
{
    quantidade = std::max(quantidade, 10000); // garante o minimo solicitado

    const std::string caminho_csv = pasta_saida + "\\espaco_trabalho.csv";
    std::ofstream csv(caminho_csv);
    if (!csv.is_open()) {
        printf("Erro: nao foi possivel criar espaco_trabalho.csv em: %s\n", pasta_saida.c_str());
        return false;
    }

    csv << "theta1,theta2,theta3,x,z,phi\n";
    csv.precision(10);

    // Um unico gerador sorteia os ARGUMENTOS da cinematica direta.
    std::random_device rd;
    std::mt19937 gerador(rd());

    int pontos_validos = 0;
    for (int i = 0; i < quantidade; ++i) {
        const Angulos q = gerar_angulos_aleatorios(gerador);

        // Os tres valores sorteados sao passados como parametros da funcao.
        const Resultado r = cinematica_direta(q.theta1, q.theta2, q.theta3);
        if (!r.ok) continue;

        csv << q.theta1 << ',' << q.theta2 << ',' << q.theta3 << ','
            << r.ponta.x << ',' << r.ponta.z << ',' << r.phi << '\n';
        ++pontos_validos;
    }
    csv.close();

    if (pontos_validos == 0) {
        printf("Nenhuma configuracao valida foi gerada.\n");
        return false;
    }

    printf("\nAmostragem concluida: %d configuracoes validas.\n", pontos_validos);
    printf("Coordenadas salvas em: %s\n", caminho_csv.c_str());

    // O C++ gera o script Python na mesma pasta do executavel.
    const std::string caminho_python = pasta_saida + "\\plot_espaco_trabalho.py";
    std::ofstream python(caminho_python);
    if (!python.is_open()) {
        printf("Nao foi possivel criar o script de plotagem. O CSV foi preservado em: %s\n", caminho_csv.c_str());
        return false;
    }

    python << R"PY(import pandas as pd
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
)PY";
    python.close();

    const char *python_exe = getenv("PYTHON_EXE");
    int status = -1;

    if (python_exe != nullptr && python_exe[0] != '\0') {
        const std::string comando = std::string("\"") + python_exe +
            "\" \"" + caminho_python + "\"";
        status = system(comando.c_str());
    } else {
#ifdef _WIN32
        status = system((std::string("py -3 \"") + caminho_python + "\"").c_str());
        if (status != 0) status = system((std::string("python \"") + caminho_python + "\"").c_str());
        if (status != 0) status = system((std::string("python3 \"") + caminho_python + "\"").c_str());
#else
        status = system((std::string("python3 \"") + caminho_python + "\"").c_str());
        if (status != 0) status = system((std::string("python \"") + caminho_python + "\"").c_str());
#endif
    }

    if (status != 0) {
        printf("Nao foi possivel localizar/executar o interpretador Python.\n");
        printf("O CSV e o script foram gerados em: %s\n", pasta_saida.c_str());
#ifdef _WIN32
        printf("No PowerShell, consulte o caminho com: (Get-Command python).Source\n");
        printf("Depois defina PYTHON_EXE com o caminho completo do python.exe.\n");
#else
        printf("Instale o Matplotlib com: python3 -m pip install matplotlib pandas\n");
#endif
    }

    return true;
}

int main(int argc, char *argv[])
{
    // A pasta de saida sera a mesma pasta do executavel .exe.
    std::string pasta_saida;
    std::error_code erro;
    const std::filesystem::path exe = std::filesystem::absolute(argv[0], erro);
    if (!erro) {
        pasta_saida = exe.parent_path().string();
    } else {
        pasta_saida = ".";
    }

    // Padrao: 10.000 amostras. Um argumento permite solicitar mais pontos.
    int quantidade = 10000;
    if (argc > 1) {
        char *fim = nullptr;
        const long valor = strtol(argv[1], &fim, 10);
        if (fim != argv[1] && *fim == '\0' && valor > 0 && valor <= 100000000L) {
            quantidade = static_cast<int>(valor);
        } else {
            printf("Quantidade invalida; sera usado o padrao de 10.000 amostras.\n");
        }
    }

    gerar_amostragem_espaco_trabalho(pasta_saida, quantidade);
    return 0;
}

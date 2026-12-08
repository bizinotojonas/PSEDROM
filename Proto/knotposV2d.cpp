#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <fstream>
#include <filesystem>
#include <random>
#include <algorithm>
#include <string>

struct Ponto { double x, z; };

struct Resultado {
    Ponto base;   // origem (0, 0)
    Ponto junta1; // fim da coxa  (início da canela)
    Ponto junta2; // fim da canela (início do pé)
    Ponto ponta;  // ponta do efetuador final
    double phi;   // φ = θ1 + θ2 + θ3 [graus], medido a partir de z
    int ok;       // 1 = ângulos válidos, 0 = fora dos limites
};

static const double L1 = 0.20, L2 = 0.20, L3 = 0.05;
static const double T1_MIN = -90, T1_MAX = 90;
static const double T2_MIN =   0, T2_MAX = 130;
static const double T3_MIN = -60, T3_MAX = 60;
static const double PI = 3.14159265358979323846;

static int dentro(double v, double lo, double hi) {
    return v >= lo && v <= hi;
}

Resultado cinematica_direta(double theta1, double theta2, double theta3)
{
    Resultado r = {};
    r.ok = 0;

    if (!dentro(theta1, T1_MIN, T1_MAX)) {
        printf("theta1 = %.2f invalido. Use entre %.0f e %.0f graus.\n", theta1, T1_MIN, T1_MAX);
        return r;
    }
    if (!dentro(theta2, T2_MIN, T2_MAX)) {
        printf("theta2 = %.2f invalido. Use entre %.0f e %.0f graus.\n", theta2, T2_MIN, T2_MAX);
        return r;
    }
    if (!dentro(theta3, T3_MIN, T3_MAX)) {
        printf("theta3 = %.2f invalido. Use entre %.0f e %.0f graus.\n", theta3, T3_MIN, T3_MAX);
        return r;
    }

    const double d2r = PI / 180.0;

    // Angulos absolutos (acumulados), medidos a partir da vertical para baixo (-Z).
    const double a1 = theta1 * d2r;
    const double a2 = (theta1 + theta2) * d2r;
    const double a3 = (theta1 + theta2 + theta3) * d2r;

    r.base   = {0.0, 0.0};
    r.junta1 = { L1 * sin(a1),              -L1 * cos(a1) };
    r.junta2 = { r.junta1.x + L2 * sin(a2), r.junta1.z - L2 * cos(a2) };
    r.ponta  = { r.junta2.x + L3 * sin(a3), r.junta2.z - L3 * cos(a3) };
    r.phi    = theta1 + theta2 + theta3;
    r.ok     = 1;
    return r;
}

// Os limites mecanicos acima permanecem FIXOS: eles definem apenas o intervalo
// permitido de cada junta. Os valores aleatorios sao os tres ARGUMENTOS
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

    python << R"PY(import csv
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
        printf("Instale o Matplotlib com: python3 -m pip install matplotlib\n");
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

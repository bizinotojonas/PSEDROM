// SimTrag_consulta.cpp - processamento do SimTrag (Parte C) para o SimTrag_interativo.py.
// Entrada (uma por linha):
//   "F"                              -> fronteira (PHI, pontos "F aresta x z", FIM)
//   "P x z"                          -> "R x z dentro" (1 se o ponto esta na area de trabalho)
//   "T x0 z0 xf zf zmax T dt"        -> trajetoria: linhas "S ..." e FIM
#include <iostream>
#include <sstream>
#include <string>

#include "trajetoria.hpp"

// A fronteira vem de cinematica.hpp (depende apenas de PHI_ALVO): 101 pontos por aresta.
static void enviar_fronteira()
{
    const Fronteira &F = fronteira();
    printf("PHI %g\n", PHI_ALVO);
    const int passo = FRONT_PASSOS / 100;
    for (int e = 0; e < F.arestas; ++e)
        for (int k = 0; k <= FRONT_PASSOS; k += passo)
            printf("F %d %.10f %.10f\n", e, F.p[e][k].x, F.p[e][k].z);
    printf("FIM\n");
}

static void enviar_trajetoria(std::istringstream &in)
{
    double x0, z0, xf, zf, zmax, T, dt;
    if (!(in >> x0 >> z0 >> xf >> zf >> zmax >> T >> dt)) {
        printf("Aviso: comando T invalido.\n");
    } else {
        for (const Amostra &a : gerar_trajetoria({x0, z0}, {xf, zf}, zmax, T, dt))
            printf("S %.8f %.8f %.8f %.8f %.8f %.6f %.6f %.6f %.6f %.6f %.6f %d\n",
                   a.t, a.x_des, a.z_des, a.x, a.z, a.t1, a.t2, a.t3, a.w1, a.w2, a.w3, a.saturado);
    }
    printf("FIM\n");
}

int main()
{
    std::string linha;
    while (std::getline(std::cin, linha)) {
        std::istringstream in(linha);
        std::string cmd;
        in >> cmd;
        if (cmd == "F") {
            enviar_fronteira();
        } else if (cmd == "P") {
            double x, z;
            if (in >> x >> z)
                printf("R %.10f %.10f %d\n", x, z, (int)!isnan(cinematica_inversa(x, z).t1));
        } else if (cmd == "T") {
            enviar_trajetoria(in);
        }
        fflush(stdout); // o Python esta esperando a resposta
    }
}

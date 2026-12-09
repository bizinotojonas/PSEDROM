// consulta.cpp - processamento para o grafico_interativo.py, usando cinematica.hpp.
// Entrada (uma por linha):  "F"    -> pontos da fronteira
//                           "x z"  -> consulta de um ponto
#include <iostream>
#include <sstream>
#include <string>

#include "cinematica.hpp"

static void enviar_fronteira()
{
    // Vertices A..F no espaco das juntas (theta1, theta2).
    const double v[7][2] = { {30, 0}, {90, 0}, {90, 60}, {20, 130},
                             {-90, 130}, {-90, 120}, {30, 0} };
    for (int i = 0; i < 6; ++i) {
        for (int k = 0; k <= 100; ++k) {
            const double s = k / 100.0;
            const double t1 = v[i][0] + (v[i+1][0] - v[i][0]) * s;
            const double t2 = v[i][1] + (v[i+1][1] - v[i][1]) * s;
            const double t3 = fmax(T3_MIN, fmin(T3_MAX, 90 - t1 - t2));
            const Resultado r = cinematica_direta(t1, t2, t3);
            printf("F %d %.10f %.10f\n", i, r.ponta.x, r.ponta.z);
        }
    }
    printf("FIM\n");
}

int main()
{
    std::string linha;
    while (std::getline(std::cin, linha)) {
        if (linha == "F") {
            enviar_fronteira();
        } else {
            std::istringstream entrada(linha);
            double x, z;
            if (!(entrada >> x >> z)) continue;

            const int dentro_da_area = !isnan(cinematica_inversa(x, z).t1);
            const Ponto p = backinside(x, z);              // imprime o aviso
            const theta t = cinematica_inversa(p.x, p.z);

            printf("R %.10f %.10f %d %.4f %.4f %.4f\n",
                   p.x, p.z, dentro_da_area, t.t1, t.t2, t.t3);
        }
        fflush(stdout); // o Python esta esperando a resposta
    }
}

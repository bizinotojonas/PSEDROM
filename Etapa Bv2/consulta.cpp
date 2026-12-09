// consulta.cpp - processamento para o grafico_interativo.py, usando cinematica.hpp.
// Entrada (uma por linha):  "F"    -> pontos da fronteira
//                           "x z"  -> consulta de um ponto
#include <iostream>
#include <sstream>
#include <string>

#include "cinematica.hpp"

static void enviar_fronteira()
{
    // A fronteira vem de cinematica.hpp (depende apenas de PHI_ALVO).
    // Envia 101 pontos por aresta: "F <aresta> x z".
    const Fronteira &F = fronteira();
    printf("PHI %g\n", PHI_ALVO);
    const int passo = FRONT_PASSOS / 100;
    for (int e = 0; e < F.arestas; ++e)
        for (int k = 0; k <= FRONT_PASSOS; k += passo)
            printf("F %d %.10f %.10f\n", e, F.p[e][k].x, F.p[e][k].z);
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

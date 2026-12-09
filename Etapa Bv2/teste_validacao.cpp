// teste_validacao.cpp - Parte B.3: IK -> FK com 500 pontos validos (erro < 1e-5 m)
// e conferencia da projecao na fronteira por forca bruta.
#include <random>
#include "cinematica.hpp"

int main()
{
    std::mt19937 g(42);
    std::uniform_real_distribution<double> ux(-(L1+L2+L3), L1+L2+L3), uz(-(L1+L2+L3), L1+L2+L3);

    int ok = 0; double pior = 0;
    while (ok < 500) {
        const double x = ux(g), z = uz(g);
        const theta t = cinematica_inversa(x, z);
        if (isnan(t.t1)) continue;
        const Resultado r = cinematica_direta(t.t1, t.t2, t.t3);
        const double e = hypot(r.ponta.x - x, r.ponta.z - z);
        const double ephi = fabs(r.phi - PHI_ALVO);
        if (!r.ok || e >= 1e-5 || ephi > 1e-6) { printf("FALHA em (%f, %f): e=%g\n", x, z, e); return 1; }
        pior = fmax(pior, e); ++ok;
    }
    printf("IK->FK: 500 pontos, maior erro = %.3e m (limite 1e-5)\n", pior);

    // Projecao: o ponto devolvido deve ter solucao e nao pode haver ponto valido mais perto.
    int n = 0; double maior_viol = 0;
    while (n < 200) {
        const double x = ux(g) * 1.5, z = uz(g) * 1.5;
        if (!isnan(cinematica_inversa(x, z).t1)) continue;
        const Ponto p = ponto_mais_proximo(x, z);
        if (isnan(cinematica_inversa(p.x, p.z).t1)) { printf("FALHA: projecao fora (%f,%f)\n", x, z); return 1; }
        const double d = hypot(p.x - x, p.z - z);
        for (int i = 0; i < 20000; ++i) { // busca aleatoria nas juntas
            const double a = std::uniform_real_distribution<double>(T1_MIN, T1_MAX)(g);
            const double b = std::uniform_real_distribution<double>(T2_MIN, T2_MAX)(g);
            const double c = PHI_ALVO - a - b;
            if (c < T3_MIN || c > T3_MAX) continue;
            const Resultado r = cinematica_direta(a, b, c);
            maior_viol = fmax(maior_viol, d - hypot(r.ponta.x - x, r.ponta.z - z));
        }
        ++n;
    }
    printf("Projecao: 200 alvos fora; ponto valido mais perto que a projecao por no maximo %.2e m\n", maior_viol);
    return maior_viol < 1e-5 ? 0 : 1;
}

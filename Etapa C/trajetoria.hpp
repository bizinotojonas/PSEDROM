// trajetoria.hpp - SimTrag (Parte C): trajetoria suave no plano XZ e analise das juntas.
// Depende apenas de cinematica.hpp (cinematica_inversa, fronteira e ponto_mais_proximo),
// portanto segue o PHI_ALVO definido la.
#pragma once

#include <math.h>
#include <stdio.h>
#include <vector>

#include "cinematica.hpp"

// Uma linha da tabela da trajetoria (tudo no mesmo instante t).
struct Amostra {
    double t;
    double x_des, z_des;   // alvo ideal da trajetoria
    double x, z;           // ponto efetivamente usado (= desejado, ou projetado se fora da area)
    double t1, t2, t3;     // angulos [graus] pela cinematica inversa
    double w1, w2, w3;     // velocidades angulares estimadas [graus/s]
    int saturado;          // 1 = alvo fora da area de trabalho e foi projetado na fronteira
};

// ---------------------------------------------------------------------------
// Ponto instantaneo da trajetoria (bloco base; o No 1 da Parte E chama esta).
//   s(t) = (1 - cos(pi t / T)) / 2   -> 0..1 com s' = 0 em t = 0 e t = T
//   x = x0 + (xf - x0) s
//   z = linha reta de z0 a zf + A sin(pi s), com A escolhido para z(T/2) = z_max
// ---------------------------------------------------------------------------
inline Ponto ponto_trajetoria(double t, Ponto p0, Ponto pf, double z_max, double T)
{
    t = fmax(0.0, fmin(T, t));
    const double s = 0.5 * (1.0 - cos(PI * t / T));
    const double A = z_max - 0.5 * (p0.z + pf.z);   // em s = 0.5, sin(pi s) = 1
    return { p0.x + (pf.x - p0.x) * s,
             p0.z + (pf.z - p0.z) * s + A * sin(PI * s) };
}

// ---------------------------------------------------------------------------
// Trajetoria completa amostrada a cada dt, ja com angulos e velocidades.
// Alvos fora da area de trabalho sao projetados na fronteira SEM aviso por
// amostra (o backinside avisaria centenas de vezes); sai um unico resumo no
// final. Velocidade: diferenca central nos pontos internos e unilateral de
// 3 pontos nas pontas (da ~0 onde a trajetoria para).
// ---------------------------------------------------------------------------
inline std::vector<Amostra> gerar_trajetoria(Ponto p0, Ponto pf, double z_max,
                                             double T = 1.0, double dt = 0.01)
{
    std::vector<Amostra> v;
    if (fronteira().arestas == 0) {
        printf("Aviso: PHI_ALVO = %g nao tem nenhuma configuracao valida.\n", PHI_ALVO);
        return v;
    }
    if (!(T > 0) || !(dt > 0) || (int)llround(T / dt) < 2) {
        printf("Aviso: T e dt invalidos (precisa de T > 0, dt > 0 e ao menos 2 passos).\n");
        return v;
    }
    const int n = (int)llround(T / dt);
    v.resize(n + 1);
    int saturados = 0;

    for (int i = 0; i <= n; ++i) {
        Amostra &a = v[i];
        a.t = i * dt;
        const Ponto d = ponto_trajetoria(a.t, p0, pf, z_max, T);
        a.x_des = d.x; a.z_des = d.z;

        Ponto p = d;
        theta ang = cinematica_inversa(p.x, p.z);
        a.saturado = 0;
        if (isnan(ang.t1)) {                       // fora da area: projeta na fronteira
            p = ponto_mais_proximo(d.x, d.z);
            ang = cinematica_inversa(p.x, p.z);
            a.saturado = 1;
            ++saturados;
        }
        a.x = p.x; a.z = p.z;
        a.t1 = ang.t1; a.t2 = ang.t2; a.t3 = ang.t3;
    }

    auto deriv = [&](double Amostra::*c, int i) {
        if (i == 0) return (-3 * v[0].*c + 4 * v[1].*c - v[2].*c) / (2 * dt);
        if (i == n) return ( 3 * v[n].*c - 4 * v[n-1].*c + v[n-2].*c) / (2 * dt);
        return (v[i+1].*c - v[i-1].*c) / (2 * dt);
    };
    for (int i = 0; i <= n; ++i) {
        v[i].w1 = deriv(&Amostra::t1, i);
        v[i].w2 = deriv(&Amostra::t2, i);
        v[i].w3 = deriv(&Amostra::t3, i);
    }

    if (saturados > 0)
        printf("Aviso: %d de %d pontos da trajetoria ficaram fora da area de trabalho "
               "(PHI_ALVO = %g) e foram projetados na fronteira.\n", saturados, n + 1, PHI_ALVO);
    return v;
}

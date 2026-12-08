// cinematica.hpp - biblioteca base: tipos, parametros do robo e cinematica direta.
#pragma once

#include <math.h>
#include <stdio.h>

struct Ponto { double x, z; };

struct Resultado {
    Ponto base;   // origem (0, 0)
    Ponto junta1; // fim da coxa  (início da canela)
    Ponto junta2; // fim da canela (início do pé)
    Ponto ponta;  // ponta do efetuador final
    double phi;   // φ = θ1 + θ2 + θ3 [graus], medido a partir de z
    int ok;       // 1 = ângulos válidos, 0 = fora dos limites
};

// Comprimentos dos elos [m] e limites mecanicos das juntas [graus].
inline constexpr double L1 = 0.20, L2 = 0.20, L3 = 0.05;
inline constexpr double T1_MIN = -90, T1_MAX = 90;
inline constexpr double T2_MIN =   0, T2_MAX = 130;
inline constexpr double T3_MIN = -60, T3_MAX = 60;
inline constexpr double PI = 3.14159265358979323846;

inline int dentro(double v, double lo, double hi) {
    return v >= lo && v <= hi;
}

inline Resultado cinematica_direta(double theta1, double theta2, double theta3)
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
    r.junta1 = { -L1 * sin(a1),              -L1 * cos(a1) };
    r.junta2 = { -r.junta1.x + L2 * sin(a2), r.junta1.z - L2 * cos(a2) };
    r.ponta  = { -r.junta2.x + L3 * sin(a3), r.junta2.z - L3 * cos(a3) };
    r.phi    = theta1 + theta2 + theta3;
    r.ok     = 1;
    return r;
}

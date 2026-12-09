// cinematica.hpp - biblioteca base: tipos, parametros do robo e cinematica direta/inversa.
#pragma once

#include <math.h>
#include <stdio.h>


struct theta { double t1, t2, t3; };
struct Ponto { double x, z; };

struct Resultado {
    Ponto base;   // origem (0, 0)
    Ponto junta1; // fim da coxa  (início da canela)
    Ponto junta2; // fim da canela (início do pé)
    Ponto ponta;  // ponta do efetuador final
    double phi;   // φ = θ1 + θ2 + θ3 [graus], medido a partir de -Z
    int ok;       // 1 = ângulos válidos, 0 = fora dos limites
};

// Comprimentos dos elos [m] e limites mecanicos das juntas [graus].
inline constexpr double L1 = 0.20, L2 = 0.20, L3 = 0.05;
inline constexpr double T1_MIN = -90, T1_MAX = 90;
inline constexpr double T2_MIN =   0, T2_MAX = 130;
inline constexpr double T3_MIN = -60, T3_MAX = 60;
inline constexpr double PI = 3.14159265358979323846;

// ===========================================================================
// Orientacao global desejada do pe: phi = t1 + t2 + t3 [graus], medido a partir de -Z.
// E o UNICO valor a editar: cinematica inversa, fronteira, projecao, nuvem de
// pontos (espaco_restrito) e grafico interativo dependem apenas dele.
// ===========================================================================
inline constexpr double PHI_ALVO = 0;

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
    r.junta1 = { L1 * sin(a1),              -L1 * cos(a1) };
    r.junta2 = { r.junta1.x + L2 * sin(a2), r.junta1.z - L2 * cos(a2) };
    r.ponta  = { r.junta2.x + L3 * sin(a3), r.junta2.z - L3 * cos(a3) };
    r.phi    = theta1 + theta2 + theta3;
    r.ok     = 1;
    return r;
}

// ---------------------------------------------------------------------------
// Cinematica inversa (orientacao do pe fixa: phi = PHI_ALVO)
// ---------------------------------------------------------------------------

inline theta cinematica_inversa(double x_d, double z_d)
{
    theta t = { NAN, NAN, NAN };
    // NAN significa "sem solucao"; so e substituido se tudo der certo.

    const double fi = PHI_ALVO * PI / 180.0;
    double xw = x_d - L3 * sin(fi);
    double zw = z_d + L3 * cos(fi);
    // (xw, zw) e a junta2: a ponta e junta2 + L3*(sin phi, -cos phi), entao basta recuar esse vetor.
    // phi = -90: o pe aponta para -X, logo xw = x_d + L3.   phi = +90: xw = x_d - L3.

    double r2 = xw*xw + zw*zw;
    // Distancia ao quadrado da base ate a junta2 (Pitagoras).
    if (r2 < 1e-12) return t; // junta2 sobre a base: theta1 indefinido

    double c2 = (r2 - L1*L1 - L2*L2) / (2*L1*L2);
    // Cosseno de theta2, pela Lei dos Cossenos.
    // O sinal e invertido porque o angulo interno do triangulo e 180 - theta2.

    if (!dentro(c2, -1 - 1e-9, 1 + 1e-9)) return t;
    // Cosseno fora de [-1, 1]: os elos 1 e 2 nao alcancam a junta2.

    double t2 = acos(fmax(-1.0, fmin(1.0, c2))) * 180/PI;
    // A solucao positiva e a unica que respeita 0 <= theta2 <= 130.

    double gamma = atan2(xw, -zw);
    // Direcao da base ate a junta2, medida a partir de -Z [radianos].

    double cb    = (L1*L1 + r2 - L2*L2) / (2*L1*sqrt(r2));
    double beta  = acos(fmax(-1.0, fmin(1.0, cb)));
    // Angulo entre o elo 1 e a reta base-junta2 (Lei dos Cossenos) [radianos].

    double t1    = (gamma - beta) * 180/PI;
    // O elo 1 fica "atras" da reta base-junta2 porque theta2 dobra para +.

    double t3 = PHI_ALVO - (t1 + t2);
    // Como phi = t1 + t2 + t3 = PHI_ALVO, theta3 e o que falta para o pe ficar na orientacao pedida.

    const double f = 1e-5; // folga [graus] para pontos exatamente na fronteira
    if (!dentro(t1, T1_MIN - f, T1_MAX + f) || !dentro(t2, T2_MIN - f, T2_MAX + f) ||
        !dentro(t3, T3_MIN - f, T3_MAX + f)) return t;
    // Mesmo alcancavel na geometria, o alvo e rejeitado se violar um limite.

    t = { fmax(T1_MIN, fmin(T1_MAX, t1)), fmax(T2_MIN, fmin(T2_MAX, t2)),
          fmax(T3_MIN, fmin(T3_MAX, t3)) };
    return t;
}

// ---------------------------------------------------------------------------
// Fronteira do espaco de trabalho restrito (calculada a partir dos limites)
//
// Com phi fixo, theta3 = PHI_ALVO - t1 - t2 e o conjunto valido no plano
// (t1, t2) e o retangulo [T1] x [T2] cortado por
//     PHI_ALVO + T3_MIN <= t1 + t2 <= PHI_ALVO + T3_MAX.
// Cada aresta desse poligono mantem t1, t2 ou t1+t2 constante, e a ponta
// descreve um arco de circulo. Nenhuma curva e escrita a mao: mudar PHI_ALVO
// ja refaz toda a fronteira.
// ---------------------------------------------------------------------------

inline constexpr int FRONT_PASSOS = 2000;  // amostras por aresta
inline constexpr int FRONT_MAX_ARESTAS = 8;

struct Fronteira {
    int arestas = 0;
    double t1[FRONT_MAX_ARESTAS][FRONT_PASSOS + 1];
    double t2[FRONT_MAX_ARESTAS][FRONT_PASSOS + 1];
    Ponto  p [FRONT_MAX_ARESTAS][FRONT_PASSOS + 1];
};

// Ponta para (t1, t2) com t3 = PHI_ALVO - t1 - t2 (t3 limitado so contra ruido numerico).
inline Ponto ponta_restrita(double t1, double t2)
{
    t1 = fmax(T1_MIN, fmin(T1_MAX, t1));
    t2 = fmax(T2_MIN, fmin(T2_MAX, t2));
    const double t3 = fmax(T3_MIN, fmin(T3_MAX, PHI_ALVO - t1 - t2));
    return cinematica_direta(t1, t2, t3).ponta;
}

// Sutherland-Hodgman: mantem a parte do poligono com a*t1 + b*t2 <= c.
inline int recortar(const double in[][2], int n, double a, double b, double c, double out[][2])
{
    int m = 0;
    for (int i = 0; i < n; ++i) {
        const double *cur = in[i], *prv = in[(i + n - 1) % n];
        const double fc = a*cur[0] + b*cur[1] - c, fp = a*prv[0] + b*prv[1] - c;
        auto cruza = [&] {
            const double s = fp / (fp - fc);
            out[m][0] = prv[0] + (cur[0] - prv[0]) * s;
            out[m][1] = prv[1] + (cur[1] - prv[1]) * s;
            ++m;
        };
        if (fc <= 0) { if (fp > 0) cruza(); out[m][0] = cur[0]; out[m][1] = cur[1]; ++m; }
        else if (fp <= 0) cruza();
    }
    return m;
}

inline const Fronteira& fronteira()
{
    static const Fronteira F = [] {
        Fronteira f;
        double A[FRONT_MAX_ARESTAS][2] = { {T1_MIN, T2_MIN}, {T1_MAX, T2_MIN},
                                           {T1_MAX, T2_MAX}, {T1_MIN, T2_MAX} };
        double B[FRONT_MAX_ARESTAS][2];
        int n = 4;
        n = recortar(A, n,  1,  1, PHI_ALVO + T3_MAX, B);  // t1+t2 <= phi + T3_MAX
        n = recortar(B, n, -1, -1, -(PHI_ALVO + T3_MIN), A); // t1+t2 >= phi + T3_MIN

        for (int i = 0; i < n; ++i) {
            const double *v0 = A[i], *v1 = A[(i + 1) % n];
            if (fabs(v1[0] - v0[0]) + fabs(v1[1] - v0[1]) < 1e-9) continue; // aresta degenerada
            const int e = f.arestas++;
            for (int k = 0; k <= FRONT_PASSOS; ++k) {
                const double s = double(k) / FRONT_PASSOS;
                f.t1[e][k] = v0[0] + (v1[0] - v0[0]) * s;
                f.t2[e][k] = v0[1] + (v1[1] - v0[1]) * s;
                f.p [e][k] = ponta_restrita(f.t1[e][k], f.t2[e][k]);
            }
        }
        return f;
    }();
    return F;
}

// Caixa envolvente da fronteira: {xmin, xmax, zmin, zmax}. Zeros se nao houver espaco de trabalho.
struct Caixa { double xmin, xmax, zmin, zmax; };
inline Caixa caixa_fronteira()
{
    const Fronteira &F = fronteira();
    if (F.arestas == 0) return {0, 0, 0, 0};
    Caixa c = { INFINITY, -INFINITY, INFINITY, -INFINITY };
    for (int e = 0; e < F.arestas; ++e)
        for (int k = 0; k <= FRONT_PASSOS; ++k) {
            c.xmin = fmin(c.xmin, F.p[e][k].x); c.xmax = fmax(c.xmax, F.p[e][k].x);
            c.zmin = fmin(c.zmin, F.p[e][k].z); c.zmax = fmax(c.zmax, F.p[e][k].z);
        }
    return c;
}

// Ponto da fronteira mais proximo de (px, pz). O ponto final e recalculado pela
// cinematica direta (junta interpolada), entao cai exatamente sobre o arco.
inline Ponto ponto_mais_proximo(double px, double pz)
{
    const Fronteira &F = fronteira();
    if (F.arestas == 0) return { NAN, NAN }; // phi sem nenhuma configuracao valida
    Ponto melhor = F.p[0][0];
    double dmin = INFINITY;
    for (int e = 0; e < F.arestas; ++e) {
        for (int k = 0; k < FRONT_PASSOS; ++k) {
            const Ponto a = F.p[e][k], b = F.p[e][k + 1];
            const double dx = b.x - a.x, dz = b.z - a.z, len2 = dx*dx + dz*dz;
            double s = len2 > 0 ? ((px - a.x)*dx + (pz - a.z)*dz) / len2 : 0.0;
            s = fmax(0.0, fmin(1.0, s));
            const Ponto q = ponta_restrita(F.t1[e][k] + (F.t1[e][k+1] - F.t1[e][k]) * s,
                                           F.t2[e][k] + (F.t2[e][k+1] - F.t2[e][k]) * s);
            const double d = hypot(q.x - px, q.z - pz);
            if (d < dmin) { dmin = d; melhor = q; }
        }
    }
    return melhor;
}

// ---------------------------------------------------------------------------
// Devolve (x, z) se estiver na area de trabalho restrita; caso contrario,
// avisa e devolve o ponto mais proximo da fronteira.
// ---------------------------------------------------------------------------
inline Ponto backinside(double x, double z)
{
    if (!isnan(cinematica_inversa(x, z).t1)) return { x, z }; // ha solucao: dentro

    printf("Aviso: um ponto fora dos limites foi solicitado.\n");
    if (fronteira().arestas == 0) printf("Aviso: PHI_ALVO = %g nao tem nenhuma configuracao valida.\n", PHI_ALVO);
    return ponto_mais_proximo(x, z);
}
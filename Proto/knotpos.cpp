#include <math.h>
#include <stdio.h>
#include <stdlib.h>

float E1lim[2] = {-90, 90}; //limites para angulos de E1
float E2lim[2] = {0, 130}; //limites para angulos de E2
float E3lim[2] = {-60, 60}; //limites para angulos de E3
float E1[2] = {0.2 , -69.49}; //Base/coxa
float E2[2] = {0.2 , 129.83}; //Intermediario/canela
float E3[2] = {0.05 , 22.75}; //pé/extremidade
float Er2[2]; //resultante de E2 considerando a variação oriunda de E1
float Er3[2]; //resultante de E2 considerando a variação oriunda de Er2
float Ei[2]; //soma dos vetores 1 e 2 
float Et[2]; //soma dos vetores Ei e Et

void setvalue(float Elim[2], float Esize, float Eangle, float E[2])
{
    E[0] = Esize;
    if (Eangle >= Elim[0] and Eangle <= Elim[1])
    { 
        E[1] = Eangle * 2 * M_PI/180;
        printf("\nvalores registrados: %.3f; %.3f", E[0], E[1]*180/(2*M_PI));
    }
    else 
    {
        printf("valor %.3f não permitido para ângulo de E1 \n", Eangle);
        printf("utilize valores entre %.2f e %.2f graus.", Elim[0], Elim[1]);
        exit(0);
    }
}
void vecsum(float V1[2], float V2[2], float Vs[2])
{
    float d = V2[1] - V1[1];                       // theta2 - theta1

    Vs[0] = sqrt(V1[0]*V1[0] + V2[0]*V2[0] + 2*V1[0]*V2[0]*cos(d));
    Vs[1] = V1[1] + atan2(V2[0]*sin(d), V1[0] + V2[0]*cos(d));
}
void rcalc(float ang1, float V2[2], float Vr2[2])
{
    Vr2[0] = V2[0];
    Vr2[1] = ang1 + V2[1];
}
int main (void)
{
    setvalue(E1lim, E1[0], E1[1], E1);
    setvalue(E2lim, E2[0], E2[1], E2);
    setvalue(E3lim, E3[0], E3[1], E3); //sessão que verifica os valores inseridos   FAZER APLICAÇÃO PARA INSERIR ELES
    rcalc(E1[1], E2, Er2);
    rcalc(Er2[1], E3, Er3);
    //printf("\nEr2: %0.2f, %0.2f.", Er2[0], Er2[1]*180/(2*M_PI));
    //printf("\nEr3: %0.2f, %0.2f.", Er3[0], Er3[1]*180/(2*M_PI));
    vecsum(E1, Er2, Ei);
    //printf("\nSoma vetorial intermediaria: %.2f, %.2f", Ei[0], Ei[1]*180/(2*M_PI));
    vecsum(Ei, Er3, Et);
    printf("\nSoma vetorial final: %.2f, %.2f", Et[0], Et[1]*180/(2*M_PI));
}

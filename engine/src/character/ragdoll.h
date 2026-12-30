#pragma once
#include "model.h"
enum { B_QUEDA, B_EQUIL };
int bonecoNasce(const Modelo *m, Pose *s, float x, float y, float z, float *r, const float *v, int modo, int vivo); /* 0: sem vaga, o chamador usa a animacao de sempre */
int bonecoSegue(Pose *s, float *x, float *y, float *z, float *r, float dt); void bonecoPose(const Modelo *m, Pose *s); void bonecoErgue(Pose *s, const Modelo *m, int c, float mist, float *x, float *y, float *z, float *r); void bonecoLarga(Pose *s);
void bonecoGolpe(Pose *s, int parte, float ix, float iy, float iz); void bonecoLanca(Pose *s, float vx, float vy, float vz, float giro); void bonecoFerida(Pose *s, int parte, float tonus); void bonecoTonus(Pose *s, float t); void bonecoVira(Pose *s, float vx, float vz);
int bonecosAtivos(void), bonecoModo(const Pose *s), bonecoPassos(const Pose *s); void bonecoMede(const Pose *s, float *entra, float *estica, float *vel); extern int bonecosNasc, bonecosCheio; extern float bonecoPassoMs;
/* as situacoes do jogo; todas devolvem 0 se nao ha vaga (fica a animacao de sempre). r vira 0 enquanto o corpo manda */
int bonecoTiro(const Modelo *m, Pose *s, float x, float y, float z, float *r, float dx, float dz, int morre, int parte), bonecoAtropela(const Modelo *m, Pose *s, float x, float y, float z, float *r, float vx, float vz, int vivo), bonecoJoga(const Modelo *m, Pose *s, float x, float y, float z, float *r, float vx, float vy, float vz, float giro, int vivo), bonecoEmpurra(const Modelo *m, Pose *s, float x, float y, float z, float *r, float vx, float vz);
int carroAtinge(float x, float y, float z, float *vx, float *vz); /* cars.c: carro em cima de quem esta em pe aqui; devolve indice + 1 */
/* r85: corpo no chao: quem anda em cima sobe nele e o empurra; carro que passa o arrasta. Chamar todo quadro para quem ja assentou */
void bonecoCorpo(const Modelo *m, Pose *s, float x, float y, float z, float *r, int vivo); float corpoAltura(void); int bonecoAngulos(const Pose *s, int *o);
int atropeloMeu(int c); float carroPiso(float x, float z, float teto, int *qual); void carroLeva(int i, float *x, float *z, float *r);

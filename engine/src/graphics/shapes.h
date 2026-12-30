#pragma once
#include "../character/model.h"
enum { F_BRANCO, F_PRETO, F_VERMELHO, F_VINHO, F_DOURADO, F_LARANJA, F_AMARELO, F_VERDE, F_AZUL, F_MARINHO, F_ROXO, F_MADEIRA, F_MADEIRA2, F_CINZA, F_CLARO, F_CREME };
void formasInicia(void); void fComeca(void); void fMostra(const float *L); void fMatriz(float *L, float x, float y, float z, float r);
void fCaixa(float x0, float y0, float z0, float x1, float y1, float z1, int c); void fPlaca(const float *a, const float *b, const float *c, const float *d, int cor, float l);
void fCilindro(float x, float y, float z0, float z1, float r0, float r1, int n, int tampa, int c); void fDisco(float x, float y, float z, float r0, float r1, int n, int c); void fBola(float x, float y, float z, float r, int c);

#ifndef FISICA_H
#define FISICA_H
/* L: entre eixos; a, b: do centro de massa ao eixo da frente e de tras; h: altura do centro de massa; mu: aderencia em m/s2; iz: raio de giro ao quadrado;
   Bf, Br: rigidez dos pneus; tras: aderencia da traseira em relacao a frente; trac: parte do motor na frente; ester: esterco maximo; arr, rola: ar e rolagem */
typedef struct { float L, a, b, h, mu, iz, Bf, Br, tras, trac, ester, arr, rola; } CarroFis;
typedef struct { float u, v, r, rumo, ax, ay, toqueF, toqueR, solta, frente, livre; /* livre: angulo de deriva que o carro pode ter sem ser corrigido */ } CarroEst;
float fisicaEstercoMax(const CarroFis *f, float u); void fisicaPasso(const CarroFis *f, CarroEst *e, float del, float motor, float freio, int mao, float dt);
#endif

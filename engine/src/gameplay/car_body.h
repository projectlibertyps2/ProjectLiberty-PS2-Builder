#ifndef CORPO_H
#define CORPO_H
/* r84: carro como corpo rigido de verdade (car_body.c). Eixos do carro: a (lado), b (frente), e (cima), os mesmos da malha; forcas divididas pela massa */
typedef struct { float ra[4], rb[4]; /* onde fica cada roda */ float L, h, cb; /* entre eixos, altura do centro de massa, onde ele fica na frente */ float mu, cai, Bf, Br, gf, gr; /* aderencia, quanto sobra dela com o pneu arrastando, rigidez, parte da frente e de tras */
    float trac, freioF, ester, k, cC, cV, sobe, desce; /* tracao na frente, freio na frente, esterco maximo, mola, amortecedor na compressao e na volta, curso */ float ip, ig, ir; /* inercia: arfagem, guinada, rolagem */ float arr, rola, a0, a1, l, hC, hT; /* ar, rolagem, caixa: tras, frente, meia largura, capo, teto */ } Chassi;
typedef struct { float p[3], v[3], w[3], R[9]; /* centro de massa, velocidade, giro (mundo), eixos a b e em colunas */ float g[4], gs[2], gc[8], comp[4], vN; int toque, bate, medido; float ar, solta, frente, ax, ay, forte, fx, fz, parado, trava; int flat; /* r88: burst tyres */ } Corpo;
typedef struct { float ester, motor, freio, livre, rola; int mao; } Pedais;
void corpoPoe(Corpo *c, const Chassi *q, float x, float y, float z, float rumo, float arfa); void corpoPasso(const Chassi *q, Corpo *c, const Pedais *d, float dt); void corpoImpulso(const Chassi *q, Corpo *c, const float *onde, const float *J); void corpoGira(Corpo *c, float dr);
float corpoEstercoMax(const Chassi *q, float u); int corpoTombado(const Corpo *c);
#endif

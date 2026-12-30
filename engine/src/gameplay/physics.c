/* r83: dinamica do carro em modelo de bicicleta (dois eixos), o mesmo que os livros de dinamica veicular usam (Milliken; Pacejka para a curva do pneu;
   Marco Monster, "Car Physics for Games"). Cada eixo tem o proprio pneu: a forca lateral cresce com o angulo de deriva, chega ao pico e cai um pouco;
   frear, acelerar e fazer curva dividem a mesma aderencia (circulo de atrito); o peso anda para a frente na freada e para tras na arrancada.
   Daqui saem sozinhos o subesterco (a frente passa do pico primeiro), o sobresterco (a traseira passa, por gas, freio de mao ou freada no meio da curva) e a distancia de frenagem.
   Unidades: metro, segundo, radiano; forcas ja divididas pela massa. u: para a frente, v: para o lado do guidao positivo, r: giro */
#include "engine.h"
#include "physics.h"
/* curva do pneu: sobe em arco ate 1 no pico (perto de 8 graus) e cai devagar ate 0,8 com o pneu muito de lado. O mesmo formato da formula magica, sem seno nem arco-tangente */
#define PICO 1.654f /* B * alfa no pico */
static float pneu(float alfa, float B) { float x = fabsf(alfa * B), g; if (x < PICO) { g = 1 - x / PICO; g = 1 - g * g; } else { g = 1 - (x - PICO) * .045f; if (g < .80f) g = .80f; } return alfa < 0 ? -g : g; }
float fisicaEstercoMax(const CarroFis *f, float u) { /* volante todo virado pede um pouco mais que o pico do pneu da frente em qualquer velocidade: perto do limite ele avisa, nao trava nem some */
    float g = f->L * f->mu / (u * u + 1) + PICO / f->Bf * 1.18f; return g > f->ester ? f->ester : g; }
void fisicaPasso(const CarroFis *f, CarroEst *e, float del, float motor, float freio, int mao, float dt) {
    int n = (int)(dt / .008f) + 1, k; float h = dt / n, sd = sinf(del), cd = cosf(del); if (n > 10) { n = 10; h = dt / 10; }
    for (k = 0; k < n; k++) {
        float u = e->u, v = e->v, r = e->r, au = fabsf(u), den = au > 3 ? au : 3, sg = u < 0 ? -1 : 1;
        float ta = e->ax * (e->ax < 0 ? .62f : .9f) /* o distribuidor de freio poupa a traseira */, nf = (f->b * 9.8f - f->h * ta) / f->L, nr = (f->a * 9.8f + f->h * ta) / f->L; if (nf < .8f) nf = .8f; if (nr < .8f) nr = .8f;
        float gf = f->mu / 9.8f * nf * e->toqueF, gr = f->mu / 9.8f * nr * e->toqueR; /* quanto cada eixo segura agora; roda no ar nao segura nada */
        float xf = motor * f->trac, xr = motor * (1 - f->trac), yf, yr, lf, lr, w = au > 1 ? 1 : au, m;
        m = .92f * gf; if (xf > m) xf = m; if (xf < -m) xf = -m; m = .92f * gr; if (xr > m) xr = m; if (xr < -m) xr = -m; /* roda patina: passa so o que o chao aceita */
        if (freio > 0) { float a = freio * .70f, b = freio * .30f; if (a > .94f * gf) a = .94f * gf; if (b > .90f * gr) b = .90f * gr; xf -= sg * a * w; xr -= sg * b * w; }
        if (mao) xr = -sg * .55f * gr * w; /* freio de mao: a traseira arrasta e quase nao segura de lado */
        m = gf * gf - xf * xf * .85f; lf = m > 0 ? sqrtf(m) : 0; m = gr * gr - xr * xr * .70f; m = m > 0 ? sqrtf(m) : 0; lr = (mao && m > gr * .24f ? gr * .24f : m) * f->tras;
        { float af = atan2f(v + f->a * r, den) - del * sg, ar = atan2f(v - f->b * r, den); yf = -lf * pneu(af, f->Bf); yr = -lr * pneu(ar, f->Br); e->solta = fabsf(ar * f->Br) - PICO; e->frente = fabsf(af * f->Bf) - PICO; }
        float ax = xf * cd - yf * sd + xr, ay = yf * cd + xf * sd + yr, dr = (f->a * (yf * cd + xf * sd) - f->b * yr) / f->iz;
        ax -= f->arr * u * au + f->rola * u;
        /* o que falta do motorista de verdade (e do controle de estabilidade): passando do angulo de deriva permitido, um momento puxa o nariz de volta para onde o carro vai.
           Andando normal o limite e pequeno; com freio de mao, ou gas num carro de traseira solta, ele abre e a derrapagem fica na mao do jogador */
        { float b = v / (au + 1.5f), ex = b > e->livre ? b - e->livre : b < -e->livre ? b + e->livre : 0; if (ex != 0 && au > 3) { if (ex > .5f) ex = .5f; if (ex < -.5f) ex = -.5f; dr += sg * ex * 46; dr -= r * 3.2f; } dr -= r * .3f; }
        e->u += (ax + v * r) * h; e->v += (ay - u * r) * h; e->r += dr * h;
        if (freio > 0 && u * e->u < 0 && motor == 0) e->u = 0;
        /* devagar o pneu nao tem deriva: as rodas so rolam (manobra, vaga). Mistura entre 2 e 5 m/s */
        if (au < 5) { float t = au < 2 ? 1 : (5 - au) / 3, rk = e->u / f->L * sd / cd, dv = f->b * rk - e->v, mx = f->mu * h * (mao ? .5f : 1); if (dv > mx) dv = mx; if (dv < -mx) dv = -mx; e->v += dv * t; dv = rk - e->r; mx = f->mu * h / f->b * 1.6f; if (dv > mx) dv = mx; if (dv < -mx) dv = -mx; e->r += dv * t; }
        e->ax += ((ax) - e->ax) * (h * 9 > 1 ? 1 : h * 9); e->ay += (ay - e->ay) * (h * 12 > 1 ? 1 : h * 12); /* o peso leva um instante para chegar ao outro eixo */
        e->rumo += e->r * h;
    }
}

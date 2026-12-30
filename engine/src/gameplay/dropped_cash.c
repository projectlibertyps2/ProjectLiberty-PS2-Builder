/* dinheiro que cai de quem morre (policia e socorro nao soltam): um maco de notas no chao, pego ao passar por cima */
#include "../character/model.h"
#define NN 14
extern int vida; static struct { float x, y, z, t; int v; } N[NN]; static float tMais; static int mais;
void notasPoe(float x, float y, float z) { int i, m = 0; u32 r = ciclos() >> 5; float g = (r & 63) * .098f; for (i = 0; i < NN; i++) { if (N[i].t <= 0) { m = i; break; } if (N[i].t < N[m].t) m = i; } N[m].x = x + sinf(g) * .55f; N[m].z = z + cosf(g) * .55f; { float c = interior ? y : chao(N[m].x, N[m].z, y + 1); N[m].y = c > -1e8f && fabsf(c - y) < 1.2f ? c : y; } N[m].t = 60; N[m].v = 10 + r % 71; }
void notasAnda(float dt) { int i; if (tMais > 0) tMais -= dt; for (i = 0; i < NN; i++) if (N[i].t > 0) { float a = N[i].x - px, b = N[i].z - pz; N[i].t -= dt; if (dirigindo < 0 && vida > 0 && N[i].t < 59.2f && a * a + b * b < 1 && fabsf(N[i].y - py) < 1.4f) { dinheiro += N[i].v; mais = (tMais > 0 ? mais : 0) + N[i].v; tMais = 2.5f; N[i].t = 0; som("dinheiro", 80); } } }
void notasDesenha(void) { int i; for (i = 0; i < NN; i++) if (N[i].t > 0 && (N[i].t > 5 || (quadroN >> 2 & 1))) { static const float G_[12] = {1.5f, 0, 0, 0, 0, 1.5f, 0, 0, 0, 0, 1.5f, .02f}; float a = N[i].x - cx, b = N[i].z - cz; if (a * a + b * b < 40 * 40) propDesenha(4, G_, N[i].x, N[i].y - 1, N[i].z, i * 1.3f); } }
void notasHud(void) { char s[16]; if (tMais <= 0) return; sprintf(s, "+$%d", mais); escreve(LARG - 190 - larguraTexto(s), 42, 1, 0x8060c060, s); }
int notasN(void) { int i, k = 0; for (i = 0; i < NN; i++) k += N[i].t > 0; return k; } void notasLugar(float *x, float *y, float *z) { int i; for (i = 0; i < NN; i++) if (N[i].t > 0) { *x = N[i].x; *y = N[i].y; *z = N[i].z; return; } } /* bancada */

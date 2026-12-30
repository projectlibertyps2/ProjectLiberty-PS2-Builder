/* r86: TVs e monitores que quebram. SCREENS.DAT diz onde fica cada tela (engine/tools/interiors.py com SCREENS=1): so entram os
   aparelhos que tem a tela rachada no arquivo do jogo. A imagem rachada, tambem do jogo, cobre so a superficie da tela; o aparelho fica. */
#include "../character/model.h"
#define HOLD 512
typedef struct { float c[3], u[3], v[3], n[3]; s16 room, lcd; } Screen;
static Screen *sc; static int nsc, room_ = -1; static u8 broken[HOLD]; static float flashT, flashP[3]; int screensBroken; /* bancada */
int salaDentro(void); int salaVisao(float x, float z); void decalQuad(int tex, float u0, float v0, float du, const float *c, const float *u, const float *v, u32 rgba); void brilho(float, float, float, float, int, int, int, int); void shardsWorld(const float *p, const float *n, int q);
static void ready(void) { int r = salaDentro(); static int tried; if (!tried) { u8 *d = leTudo("SCREENS.DAT"); tried = 1; if (d) { nsc = *(u32 *)d; if (nsc > HOLD) nsc = HOLD; sc = (Screen *)(d + 16); } } if (r != room_) { room_ = r; memset(broken, 0, sizeof broken); } } /* saiu da sala: volta inteira, como os objetos do jogo */
static float dot3(const float *a, const float *b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
/* raio (o, d unitario) contra as telas da sala. 1: acertou uma tela inteira e ela quebrou */
int screenShot(const float *o, const float *d, float max) {
    int i, k, m = -1; float best = max, p[3], q[3]; ready(); if (room_ < 0) return 0;
    for (i = 0; i < nsc; i++) { const Screen *s = &sc[i]; float dn, t; if (s->room != room_ || (dn = dot3(d, s->n)) > -.05f) continue; for (k = 0; k < 3; k++) q[k] = s->c[k] - o[k]; t = dot3(q, s->n) / dn; if (t < 0 || t > best) continue; for (k = 0; k < 3; k++) p[k] = o[k] + d[k] * t - s->c[k]; if (fabsf(dot3(p, s->u)) > dot3(s->u, s->u) || fabsf(dot3(p, s->v)) > dot3(s->v, s->v)) continue; if (max > 2 && !salaVisao(s->c[0] + s->n[0] * .5f, s->c[2] + s->n[2] * .5f)) continue; best = t; m = i; }
    if (m < 0) return 0; if (broken[m]) return 1; broken[m] = 1; screensBroken++; for (k = 0; k < 3; k++) flashP[k] = o[k] + d[k] * best; flashT = .22f; shardsWorld(flashP, sc[m].n, sc[m].lcd ? 8 : 12); som(m & 1 ? "tela1" : "tela0", 100); return 1;
}
int screenBat(const float *p, float dx, float dz) { float o[3] = {p[0] - dx * .3f, p[1], p[2] - dz * .3f}, d[3] = {dx, 0, dz}; return screenShot(o, d, .55f); }
void screensDraw(void) { /* logo depois da malha da sala */
    int i; ready(); for (i = 0; i < nsc; i++) if (broken[i] && sc[i].room == room_) { float dx = cx - sc[i].c[0], dy = cy - sc[i].c[1], dz = cz - sc[i].c[2]; if (dx * sc[i].n[0] + dy * sc[i].n[1] + dz * sc[i].n[2] < 0 || dx * dx + dz * dz > 900) continue; decalQuad(6 + sc[i].lcd, 0, 0, 1, sc[i].c, sc[i].u, sc[i].v, 0x80707070u); }
    if (flashT > 0) { flashT -= dtQuadro; brilho(flashP[0], flashP[1], flashP[2], .9f, 150, 190, 255, (int)(500 * (flashT > 0 ? flashT : 0))); }
}
int screenAt(int k, float *o) { int i; ready(); for (i = 0; i < nsc; i++) if (sc[i].room == room_ && !k--) { memcpy(o, sc[i].c, 12); memcpy(o + 3, sc[i].n, 12); return 1; } return 0; } /* bancada */

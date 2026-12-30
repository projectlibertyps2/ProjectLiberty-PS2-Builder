/* gestos feitos por alcance das maos: comer o hamburguer e jogar fora, poses de quem esta parado; e falas em legenda escritas para este projeto */
#include "../character/model.h"
#include "stats.h"
static float tCome, tParado, tGesto; static int qualGesto, ultimo = -1, bebe; /* bebe: o gesto de comer e com a lata (maquina de refrigerante) */
static struct { float x, y, z, vx, vy, vz, t; } joga;
/* ---- hamburguer: solido de revolucao com uma textura de 16 faixas de cor */
#define ANEIS 8
#define GOMOS 10
static float hv[ANEIS * (GOMOS + 1)][6]; static u16 ht[(ANEIS - 1) * GOMOS * 2][4]; static int htex = -1;
static void hamburguerFaz(void) {
    static struct { TexD t; u8 px[16 * 8]; } b __attribute__((aligned(16))); static const u8 COR[8][3] = {{206, 146, 74}, {186, 120, 52}, {92, 168, 62}, {86, 46, 26}, {70, 36, 20}, {206, 52, 38}, {214, 156, 82}, {196, 132, 60}};
    static const float PERFIL[ANEIS][3] = {{.001f, -.030f, 0}, {.050f, -.028f, 1}, {.054f, -.012f, 1}, {.058f, -.008f, 2}, {.056f, .004f, 3}, {.057f, .010f, 5}, {.050f, .030f, 6}, {.001f, .044f, 7}};
    int i, j, n = 0; memset(&b, 0, sizeof b); b.t.id = htex = texNovo(); b.t.w = b.t.h = 16;
    for (i = 0; i < 8; i++) { memcpy(b.t.pal + i * 4, COR[i], 3); b.t.pal[i * 4 + 3] = 128; }
    for (i = 0; i < 16; i++) for (j = 0; j < 8; j++) b.px[i * 8 + j] = j * 0x11;
    texPega(&b.t); manda(); espera();
    for (i = 0; i < ANEIS; i++) for (j = 0; j <= GOMOS; j++) { float a = j * 2 * PI / GOMOS, *v = hv[i * (GOMOS + 1) + j]; v[0] = cosf(a) * PERFIL[i][0]; v[1] = sinf(a) * PERFIL[i][0]; v[2] = PERFIL[i][1]; v[3] = (PERFIL[i][2] * 2 + 1) / 16; v[4] = .5f; v[5] = .82f + .22f * sinf(a) + i * .03f; }
    for (i = 0; i + 1 < ANEIS; i++) for (j = 0; j < GOMOS; j++) { u16 a = i * (GOMOS + 1) + j, c = a + GOMOS + 1; u16 x[2][4] = {{a, a + 1, c, 0}, {a + 1, c + 1, c, 0}}; memcpy(ht[n], x, sizeof x); n += 2; }
}
/* ---- lata de Sprunk: cilindro verde com tampa e fundo prateados */
static float lv[6 * (GOMOS + 1)][6]; static u16 lt[5 * GOMOS * 2][4]; static int ltex = -1;
static void lataFaz(void) {
    static struct { TexD t; u8 px[16 * 8]; } b __attribute__((aligned(16))); static const u8 COR[4][3] = {{200, 204, 208}, {40, 170, 70}, {230, 240, 230}, {30, 120, 50}};
    static const float PERFIL[6][3] = {{.001f, -.06f, 0}, {.033f, -.06f, 0}, {.033f, -.05f, 1}, {.033f, .045f, 3}, {.033f, .055f, 0}, {.001f, .06f, 0}};
    int i, j, n = 0; memset(&b, 0, sizeof b); b.t.id = ltex = texNovo(); b.t.w = b.t.h = 16;
    for (i = 0; i < 4; i++) { memcpy(b.t.pal + i * 4, COR[i], 3); b.t.pal[i * 4 + 3] = 128; }
    for (i = 0; i < 16; i++) for (j = 0; j < 8; j++) b.px[i * 8 + j] = j * 0x11;
    texPega(&b.t); manda(); espera();
    for (i = 0; i < 6; i++) for (j = 0; j <= GOMOS; j++) { float a = j * 2 * PI / GOMOS, *v = lv[i * (GOMOS + 1) + j]; v[0] = cosf(a) * PERFIL[i][0]; v[1] = sinf(a) * PERFIL[i][0]; v[2] = PERFIL[i][1]; v[3] = ((i == 3 && (j & 1) ? 2 : PERFIL[i][2]) * 2 + 1) / 16; v[4] = .5f; v[5] = .85f + .2f * sinf(a); }
    for (i = 0; i + 1 < 6; i++) for (j = 0; j < GOMOS; j++) { u16 a = i * (GOMOS + 1) + j, c = a + GOMOS + 1; u16 x[2][4] = {{a, a + 1, c, 0}, {a + 1, c + 1, c, 0}}; memcpy(lt[n], x, sizeof x); n += 2; }
}
static void lata(const float *L) { if (ltex < 0) lataFaz(); luzFator = 1; projeta(L, lv[0], 6, 6 * (GOMOS + 1), 1); triTela(ltex, 5 * GOMOS * 2, lt[0], -3); }
void gestoBebe(void) { statAdd(ST_DRINKS, 1); tCome = 6; joga.t = 0; bebe = 1; }
static void hamburguer(const float *L) { if (bebe) { lata(L); return; } if (htex < 0) hamburguerFaz(); luzFator = 1; projeta(L, hv[0], 6, ANEIS * (GOMOS + 1), 1); triTela(htex, (ANEIS - 1) * GOMOS * 2, ht[0], -3); }
void gestoCome(void) { statAdd(ST_BURGERS, 1); tCome = 6; joga.t = 0; bebe = 0; fala_(5); }
int comendo(void) { return tCome > 0; }
static float suave(float t, float a, float b) { t = (t - a) / (b - a); return t < 0 ? 0 : t > 1 ? 1 : t * t * (3 - 2 * t); }
static void mao(Pose *s, int k, float x, float y, float z, float peso) { if (peso < s->ik[k].peso) return; s->ik[k].alvo[0] = x; s->ik[k].alvo[1] = y; s->ik[k].alvo[2] = z; s->ik[k].peso = peso; }
/* soma os gestos a pose do jogador; parado = de pe, sem arma, sem fazer nada */
int bilharPose(Pose *s, float x, float y, float z, float r);
void gestosPose(Pose *s, int parado) {
    if (bilharPose(s, px, py, pz, rumo)) return;
    float dt = dtQuadro;
    if (tCome > 0) {
        float t = 6 - tCome, w = suave(t, 0, .4f) * (1 - suave(t, 5.5f, 5.9f)), b = 0; int i; tCome -= dt; tParado = 0;
        if (bebe) b = suave(t, .6f, 1.1f) * (1 - suave(t, 3.9f, 4.4f)); /* um gole longo, cabeca para tras */
        else for (i = 0; i < 3; i++) b += suave(t, .6f + i * 1.4f, .95f + i * 1.4f) * (1 - suave(t, 1.3f + i * 1.4f, 1.65f + i * 1.4f));
        float l = suave(t, 4.8f, 5.0f) * (1 - suave(t, 5.0f, 5.18f)), f = suave(t, 5.0f, 5.18f); /* leva atras e arremessa */
        mao(s, 1, .20f - .17f * b + .12f * l, .26f - .04f * b - .30f * l + .30f * f, .20f + .34f * b + .12f * l + .10f * f, w);
        s->gOlhaP += bebe ? .38f * b : -.16f * b; s->torce += .3f * f * (1 - suave(t, 5.3f, 5.8f)) - .25f * l; return;
    }
    if (!parado) { tParado = 0; if (tGesto > 0) tGesto -= dt * 3; } else tParado += dt;
    if (tParado > 7 && tGesto <= 0) { tParado = 0; do qualGesto = (ciclos() >> 9) % 6; while (qualGesto == ultimo); ultimo = qualGesto; tGesto = 3.4f; }
    if (tGesto <= 0) return;
    float t = 3.4f - tGesto, w = suave(t, 0, .55f) * (1 - suave(t, 2.8f, 3.4f)); tGesto -= dt;
    switch (qualGesto) {
        case 0: s->gOlha += .85f * sinf(t * 1.85f) * w; break;                                                                     /* olha em volta */
        case 1: mao(s, 1, .11f + .015f * sinf(t * 11), -.02f, .60f + .02f * sinf(t * 11), w); s->gOlha -= .2f * w; s->gOlhaP -= .22f * w; break; /* coca a nuca */
        case 2: mao(s, 0, .13f, .23f, .22f, w); mao(s, 1, -.12f, .27f, .18f, w); s->inclina -= .05f * w; break;                  /* bracos cruzados */
        case 3: mao(s, 0, -.04f, .28f, .26f, w); s->gOlhaP -= .45f * w; s->gOlha += .15f * w; break;                                /* ve as horas */
        case 5: mao(s, 1, .05f + .015f * sinf(t * 13), .14f, -.10f + .02f * sinf(t * 13), w); s->gOlha += .35f * w; s->gOlhaP -= .1f * w; break;          /* coca la embaixo, olhando de lado */
        default: s->torce += .38f * sinf(t * 1.85f) * w; s->inclina -= .10f * w; break;                                           /* solta os ombros */
    }
}
void lataMao(const Pose *s, const Modelo *m, float x, float y, float z, float r) { /* a lata na mao direita (banca de jornal) */
    float sh = sinf(r), ch_ = cosf(r), q[3]; const float *g = s->G[m->memb[1][2]]; int i; for (i = 0; i < 3; i++) q[i] = g[i * 4] * .085f + g[i * 4 + 1] * .035f + g[i * 4 + 2] * .03f + g[i * 4 + 3];
    { float L[12] = {-ch_, sh, 0, x - ch_ * q[0] + sh * q[1], 0, 0, 1, y + 1 + q[2], sh, ch_, 0, z + sh * q[0] + ch_ * q[1]}; lata(L); }
}
int tacoLiga; /* sinuca: o taco na mao direita, apontando para a frente */
/* depois da pose pronta: o hamburguer na mao ou voando */
void gestosDesenha(const Pose *s, const Modelo *m, float x, float y, float z, float r) {
    float sh = sinf(r), ch_ = cosf(r); int b = m->memb[1][2];
    if (tacoLiga) { void bilharTacos(void); bilharTacos(); return; }
    if (tCome > 1.0f) {
        const float *g = s->G[b]; float q[3], L[12]; int i; for (i = 0; i < 3; i++) q[i] = g[i * 4] * .085f + g[i * 4 + 1] * .035f + g[i * 4 + 2] * .03f + g[i * 4 + 3];
        float k = bebe ? 1 : tCome > 4.4f ? 1 : tCome > 3 ? .86f : .7f; /* o hamburguer diminui a cada mordida; a lata nao */
        L[0] = -ch_ * k; L[1] = sh * k; L[2] = 0; L[3] = x - ch_ * q[0] + sh * q[1]; L[4] = L[5] = 0; L[6] = k; L[7] = y + 1 + q[2]; L[8] = sh * k; L[9] = ch_ * k; L[10] = 0; L[11] = z + sh * q[0] + ch_ * q[1];
        hamburguer(L); joga.x = L[3]; joga.y = L[7]; joga.z = L[11]; joga.vx = sh * 3.6f - ch_ * .7f; joga.vz = ch_ * 3.6f + sh * .7f; joga.vy = 2.4f; joga.t = 5;
    } else if (joga.t > 0) {
        float c = interior ? 0 : chao(joga.x, joga.z, joga.y + .5f); joga.t -= dtQuadro;
        if (joga.y > c + .04f || joga.vy > 0) { joga.vy -= 9.8f * dtQuadro; joga.x += joga.vx * dtQuadro; joga.y += joga.vy * dtQuadro; joga.z += joga.vz * dtQuadro; if (joga.y < c + .03f) joga.y = c + .03f; }
        float a = joga.t * 9 * (joga.y > c + .05f), ca = cosf(a) * .7f, sa = sinf(a) * .7f, L[12] = {.7f, 0, 0, joga.x, 0, sa, ca, joga.y, 0, ca, -sa, joga.z}; hamburguer(L);
    }
}
/* falas do Niko, em audio: 0 empurrao, 1 briga, 2 apanhou, 3 tiro, 4 toma um carro; as outras ficam caladas */
void fala_(int ev) { static const s8 S_[8] = {3, 4, 9, 4, 11, -1, 8, -1}; static u32 antes; if (S_[ev] < 0 || (ev != 2 && ciclos() - antes < 294912000u * 3u)) return; if (fala(15, S_[ev], 0, ev == 2 ? 3 : 2)) antes = ciclos(); }
void gestosHud(void) {
    float e = LARG / 512.0f;
    if (nadando) { static const char *A_ = "Square: climb out   (hold: nearest shore)"; escreve((LARG - larguraTexto(A_) * .8f * e) / 2, ALT - 34, .8f * e, 0x80707070, A_); }
}

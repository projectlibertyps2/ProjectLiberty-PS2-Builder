/* motos, barcos e helicopteros parados em pontos fixos da cidade */
#include "../character/model.h"
#include "../graphics/shapes.h"
extern float M[3][4];
enum { MOTO, TRILHA, MOTO_PRETA, MOTO_PRATA, CHOPPER, SCOOTER, MOTO_NRG, MOTO_ZOMBIE, MOTO_HEXER, MOTO_BOBBER, BARCO, HELI, TOUR, ANNI, NTIPO }; /* a ordem do VEIC.DAT (tools/vehicles.py); tudo antes de BARCO e moto */
#include "bike_body.h"
typedef struct { float solo, banco[3]; u32 nv, nt; float *v; u16 *t; int tex0; u32 nvB, ntB, nvR, ntR, nvC, ntC; float rc[2][2], rr; struct { u16 t0, n, v0, nv; u8 id, ac; float c[3]; } lp[14]; int nlp; } Tipo; /* C: o corpo sem a parte que gira com o guidao (garfo, paralama, farol, punhos), que vem depois dela (tools/handlebars.py) */ /* B: corpo; R: cada roda; rc: centro (frente, altura) */
typedef struct { int tipo, achou; float ax, az, x, y, z, r, v, vy, roll; float emp, incl, sobe, lado, vr, helice, mola, vmola; int caida; float funda, gira, vira, q[3], solta, tomb; int luz; float falha; float wn, wl; /* r84: quanto o nariz e a inclinacao estao girando */ } Veic; /* luz: 1 farol quebrado, 2 lanterna; falha: segundos ainda piscando */ int luzFalha(int luz, float falha); int voa(float *x, float *y, float *z, float *v, float dt); int carroNaMoto(float *x, float y, float *z, float r, float *v, float *n, float *forca); float carroNaFrente(float x, float y, float z, float r, float alcance); int quedaDe(float r, float dx, float dz); /* r76: q: velocidade da moto solta (batida ou jogada); solta: segundos ainda se mexendo; tomb: para que lado esta deitada */ /* vira: roda da frente com o guidao, em radianos */ /* gira: angulo das rodas */ /* funda: segundos afundando */
#define VOA(t) ((t) >= HELI) /* helicoptero comum e o dos passeios */
#define QX 1.2f /* quiosque do cais do sul */
#define QZ 1452.0f
static float qY = -1e9f;
int aguaEm(float x, float z), aguaPiso(float x, float z, float y); void ondas(float x, float z, int forte);
 /* emp: empinada (ou nariz do helicoptero); incl: ladeira; helice: giro do rotor 0 a 1; mola: suspensao */
/* r85: a 24 rad/s e 30 quadros a helice de quatro pas andava meio vao por quadro e parecia parada, piscando entre dois lugares */
#define GIRO_H 10.5f
static float giraH; static Tipo T_[NTIPO]; static int n_, montado = -1;
static Veic V[] = {
    {MOTO, 0, -40, 118}, {TRILHA, 0, -40, 124}, {MOTO, 0, 1055, 1070}, {TRILHA, 0, 860, -1060},
    {BARCO, 0, 1064, -923}, {BARCO, 0, -880, 420},
    {BARCO, 0, -532, 36}, {BARCO, 0, 932, 1212}, {BARCO, 0, 1668, 636}, {BARCO, 0, -1396, -764}, {BARCO, 0, 876, -644}, {BARCO, 0, -476, -924}, {BARCO, 0, 740, 436}, {BARCO, 0, 324, -764}, /* barcos pela costa de cada ilha */
    {MOTO_PRETA, 0, 300, 400}, {MOTO_PRATA, 0, -300, -300}, {MOTO, 0, 1200, 600}, {SCOOTER, 0, -150, 50}, {SCOOTER, 0, 1080, 1000}, {SCOOTER, 0, -200, -600}, /* motos e scooters pela cidade */
    {CHOPPER, 0, 720, -860}, {CHOPPER, 0, 724, -860}, {MOTO_PRETA, 0, 728, -860}, {CHOPPER, 0, 700, -800}, {MOTO_PRATA, 0, 704, -800}, {CHOPPER, 0, 780, -900}, /* motoclube em Bohan */
    {TOUR, 0, -674, -204}, {HELI, 0, 2284, 134}, {HELI, 0, 2315, -269}, {TOUR, 0, -12, 1452}, /* helitours: heliponto de Alderney e o cais do sul de Algonquin, de frente para a ilha da estatua */
    {MOTO_NRG, 0, 120, -200}, {MOTO_NRG, 0, 1300, 300}, {MOTO_ZOMBIE, 0, 716, -864}, {MOTO_HEXER, 0, 784, -900}, {MOTO_BOBBER, 0, 1010, 960}, {MOTO_HEXER, 0, -900, -300}, /* r66 */
    {ANNI, 0, -9000, -9000}, /* so pelo menu de debug (ou o da NOOSE, abaixo) */
    {HELI, 0, -561, 212}, /* pier de Westminster: helicoptero comum */
    {MOTO, 0, -9000, -9100}, {MOTO, 0, -9000, -9200}, {MOTO, 0, -9000, -9300}, {MOTO, 0, -9000, -9400}, {MOTO, 0, -9000, -9500}, /* r88: the ones the missions ask for */
};
#define NV ((int)(sizeof V / sizeof *V))
#define NMISS 5
static u8 bound_[NV]; /* r88: 1 a mission holds it, 2 somebody of the mission rides it */
static BikeBody VB[NV], MB[4]; /* r85: corpo rigido da moto caida: da cidade e do transito */ static float empina_;
/* le um tipo do VEIC.DAT ja na memoria (q: os 16 bytes da medida dele); id0 < 0: numeros de textura novos. Devolve onde o tipo acaba */
static u8 *veicMonta(int i, u8 *d, u8 *q, int id0, int liga) {
    u32 j; Tipo *t = &T_[i]; memcpy(t, q, 16); q += 16;
    u32 *h = (u32 *)q; t->nv = h[0]; t->nt = h[1]; t->v = (float *)(q + 16); t->t = (u16 *)(t->v + t->nv * 6);
    u32 ntF_ = h[2] >> 16, ntx_ = h[2] & 0xffff; t->nvB = h[3] & 0xffff; t->ntB = h[3] >> 16; if (!t->nvB) { t->nvB = t->nv; t->ntB = t->nt; } t->nvR = (t->nv - t->nvB) / 2; t->ntR = (t->nt - t->ntB) / 2;
    t->ntC = t->ntB - ntF_; t->nvC = t->nvB; if (ntF_ && liga) { u16 *q_ = t->t + t->ntC * 4; u32 e; for (e = 0; e < ntF_ * 4; e++) if ((e & 3) < 3 && q_[e] < t->nvC) t->nvC = q_[e]; for (e = 0; e < ntF_ * 4; e++) if ((e & 3) < 3) q_[e] -= t->nvC; }
    /* r87: lampadas da moto (tools/vehicles.py): vertices com luz 10 + numero */
    if (i < BARCO && liga) { u32 a, b; t->nlp = 0; for (a = 0; a < t->ntB; a++) { u16 *w = t->t + a * 4; u32 bs = a >= t->ntC ? t->nvC : 0; float *v = t->v + (w[0] + bs) * 6; int id; if (v[5] < 10) continue; id = (int)(v[5] - 9.5f);
            if (!t->nlp || t->lp[t->nlp - 1].id != id || t->lp[t->nlp - 1].t0 + t->lp[t->nlp - 1].n != a) { if (t->nlp == 14) continue; t->lp[t->nlp].id = id; t->lp[t->nlp].t0 = a; t->lp[t->nlp].n = 0; t->lp[t->nlp].v0 = 0xffff; t->lp[t->nlp].nv = 0; t->lp[t->nlp].ac = 0; t->nlp++; }
            { typeof(t->lp[0]) *l = &t->lp[t->nlp - 1]; l->n++; for (b = 0; b < 3; b++) { u32 k = w[b] + bs; if (k < l->v0) { l->nv += l->v0 == 0xffff ? 0 : l->v0 - k; if (!l->nv) l->nv = 1; l->v0 = k; } else if (k - l->v0 + 1 > l->nv) l->nv = k - l->v0 + 1; } } }
        for (a = 0; a < (u32)t->nlp; a++) { typeof(t->lp[0]) *l = &t->lp[a]; int e; l->c[0] = l->c[1] = l->c[2] = 0; for (b = 0; b < l->nv; b++) { float *v = t->v + (l->v0 + b) * 6; for (e = 0; e < 3; e++) l->c[e] += v[e] / l->nv; v[5] = .95f; } } }
    if (t->nvR && liga) { int w; u32 a; for (w = 0; w < 2; w++) { float y0 = 1e9f, y1 = -1e9f, z0 = 1e9f, z1 = -1e9f, *v = t->v + (t->nvB + w * t->nvR) * 6; for (a = 0; a < t->nvR; a++, v += 6) { if (v[1] < y0) y0 = v[1]; if (v[1] > y1) y1 = v[1]; if (v[2] < z0) z0 = v[2]; if (v[2] > z1) z1 = v[2]; } t->rc[w][0] = (y0 + y1) / 2; t->rc[w][1] = (z0 + z1) / 2; t->rr = (z1 - z0) / 2;
        for (a = 0; a < t->ntR; a++) { u16 *q_ = t->t + (t->ntB + w * t->ntR + a) * 4; int e; for (e = 0; e < 3; e++) q_[e] -= t->nvB + w * t->nvR; } } }
    if (i >= HELI && liga) { /* r85: as pas vinham soldadas na cabine e nao giravam; agora sao desenhadas a parte, girando (as de cima e as da cauda sao as ultimas da malha) */ u32 nc_ = i == ANNI ? 16 : 8, e; u16 *w; t->nvC = t->nv - 16 - nc_; t->ntC = t->nt - 16 - nc_; w = t->t + t->ntC * 4; for (e = 0; e < (16 + nc_) * 4; e++) if ((e & 3) < 3) w[e] -= t->nvC; }
    q = d + ((((u8 *)(t->t + t->nt * 4) - d) + 15) & ~15);
    for (j = 0; j < ntx_; j++) { TexD *x = (TexD *)q; int id = id0 < 0 ? texNovo() : id0 + (int)j; if (!j) t->tex0 = id; if (liga) { x->id = id; q += texPega(x); manda(); } else q += (sizeof(TexD) + x->w * x->h / 2 + 15) & ~15; }
    return q;
}
/* motos novas (NRG 900, Zombie, Hexer, Bobber): na memoria so enquanto alguma esta por perto; o resto do VEIC.DAT fica sempre */
#define PEDIDA(t) (((t) >= MOTO_NRG && (t) <= MOTO_BOBBER) || (t) == ANNI)
static struct { u32 off, tam, pos; u8 *b; int est, id0, ntx; volatile int pv; float ocio, quer; } vm[NTIPO]; /* est: 0 fora, 1 lendo, 2 pronta */
void heliFere(int i, int dano);
static void semPiloto_(int i);
static void veicVazio(int i) { Tipo *t = &T_[i]; t->nv = t->nt = t->nvB = t->ntB = t->nvR = t->ntR = t->nvC = t->ntC = 0; t->nlp = 0; t->v = 0; t->t = 0; }
int veicTem(int t) { if (!PEDIDA(t)) return t < n_; vm[t].quer = 3; return vm[t].est == 2; }
static void veicSolta(int i) { int j; espera(); for (j = 0; j < vm[i].ntx; j++) texSolta(vm[i].id0 + j); free(vm[i].b); vm[i].b = 0; vm[i].est = 0; veicVazio(i); }
static void veicPronta(int i) { veicMonta(i, vm[i].b, vm[i].b, vm[i].id0, 1); espera(); vm[i].est = 2; vm[i].ocio = 0; }
int veicJa(int i) { /* precisa agora (menu, teste): le direto */
    if (i < 0 || i >= n_) return 0; if (!PEDIDA(i) || vm[i].est == 2) return 1; if (vm[i].est == 1) { u32 t0 = ciclos(); while (vm[i].pv == 1 && ciclos() - t0 < 294912000u * 3) ioQuadro(); if (vm[i].pv == 1) return 0; free(vm[i].b); vm[i].b = 0; vm[i].est = 0; }
    { extern int mapaAbre(u32); u32 z = (vm[i].tam + 63) & ~63, p = 0; if (!(vm[i].b = memalign(64, z)) && mapaAbre(z)) vm[i].b = memalign(64, z); if (!vm[i].b) return 0;
      while (p < vm[i].tam) { u32 n = vm[i].tam - p, l = 49152 - (vm[i].off + p) % 2048; if (n > l) n = l; if (!lePedaco("VEIC.DAT", vm[i].off + p, n, vm[i].b + p)) { free(vm[i].b); vm[i].b = 0; return 0; } p += n; } } veicPronta(i); return 1;
}
static int veicPerto(int i) { int k; if (montado >= 0 && V[montado].tipo == i) return 1; for (k = 0; k < NV; k++) if (V[k].tipo == i) { float a = (V[k].achou ? V[k].x : V[k].ax) - px, b = (V[k].achou ? V[k].z : V[k].az) - pz; if (a * a + b * b < 110 * 110) return 1; } return 0; }
static int veicMQ(int i);
static void veicAnda(float dt) {
    int i, le = 0; extern float velFoco; for (i = MOTO_NRG; i < n_; i++) if (PEDIDA(i) && vm[i].est == 1) { le = 1; if (vm[i].pv == 1) break;
        if (vm[i].pos && vm[i].pv != 2) { free(vm[i].b); vm[i].b = 0; vm[i].est = 0; break; } if (vm[i].pos >= vm[i].tam) { veicPronta(i); break; }
        { u32 n = vm[i].tam - vm[i].pos, l = 16384 - (vm[i].off + vm[i].pos) % 2048; if (n > l) n = l; if (pedePedaco("VEIC.DAT", vm[i].off + vm[i].pos, n, vm[i].b + vm[i].pos, &vm[i].pv)) vm[i].pos += n; } break; }
    for (i = MOTO_NRG; i < n_; i++) { if (!PEDIDA(i)) continue; int q = veicPerto(i) || veicMQ(i); if (vm[i].quer > 0) { vm[i].quer -= dt; q = 1; }
        if (vm[i].est == 2) { if (q) vm[i].ocio = 0; else if ((vm[i].ocio += dt) > 6) veicSolta(i); }
        else if (!vm[i].est && q && !le && velFoco < 18) { { extern int mapaAbre(u32); u32 z_ = (vm[i].tam + 63) & ~63; if (!(vm[i].b = memalign(64, z_)) && i == ANNI && mapaAbre(z_)) vm[i].b = memalign(64, z_); if (!vm[i].b) continue; } vm[i].est = 1; vm[i].pos = 0; vm[i].pv = 0; le = 1; } }
}
static void matriz(float *L, const Tipo *t, float x, float y, float z, float r, float roll, float arf, float ef), desenhaV(const float *L, const Tipo *t, float ang), rotor(const float *L, const Tipo *t, float vel);
/* ---- NOOSE: com 5 estrelas o Annihilator chega voando, da voltas em volta do jogador e atira rajadas da porta; cai com tiros (ou um foguete) */
static struct { int est; float x, y, z, r, v, roll, emp, ang, cad, vida, clar, t, d, sx, sy, sz, gx; int raj, tiros; } AN; /* est: 0 fora, 1 cacando, 2 indo embora, 3 caindo; s: onde a ultima bala bateu */
int anniEstado(float *x, float *y, float *z) { *x = AN.x; *y = AN.y; *z = AN.z; return AN.est; } int anniTiros(void) { return AN.tiros; } void anniJa(void) { AN.t = 99; }
int anniAlvo(int i, float *x, float *y, float *z) { (void)i; if (AN.est != 1 || interior) return 0; *x = AN.x; *y = AN.y - .4f; *z = AN.z; return (int)(AN.vida / 5) + 1; }
void anniFere(int dano) { if (AN.est != 1 && AN.est != 2) return; AN.vida -= dano; if (AN.vida <= 0) { AN.est = 3; AN.t = 0; } }
int anniPerto(float x, float y, float z, float r) { return (AN.est == 1 || AN.est == 2) && (AN.x - x) * (AN.x - x) + (AN.y - y) * (AN.y - y) + (AN.z - z) * (AN.z - z) < r * r; }
void anniAnda(float dt) { /* chamado pela policia todo quadro, mesmo com o Niko preso ou caido */
    extern int vida, buscaVisto; extern float buscaX, buscaZ; int visao(float, float, float), policiaMorto(void); void explode(float, float, float), furoPoe(float, float, float, float, float, float), som(const char *, int), carroBate(int, float, float, float); int quer = estrelas >= 5 && !policiaMorto() && !interior;
    if (n_ <= ANNI) return; if (AN.clar > 0) AN.clar -= dt; if (interior) { AN.est = 0; return; }
    if (!AN.est) { if (!quer) { AN.t = 0; return; } AN.t += dt; if (!veicTem(ANNI) || AN.t < 5) return; { float a = yaw + PI + 1; AN.est = 1; AN.x = px + sinf(a) * 150; AN.z = pz + cosf(a) * 150; AN.y = py + 55; AN.r = a + PI; AN.v = 25; AN.vida = 500; AN.ang = a; AN.cad = 1.5f; AN.raj = 0; AN.roll = AN.emp = 0; } }
    veicTem(ANNI); float dx = px - AN.x, dz = pz - AN.z, d = sqrtf(dx * dx + dz * dz) + .01f, g; AN.d = sqrtf(d * d + (AN.y - py) * (AN.y - py)); giraH += GIRO_H * dt; g = chao(AN.x, AN.z, 400); if (g < -1e8f) g = py;
    { void somHeli(float, float, float); if (montado < 0) somHeli(1, .7f, AN.d * .55f); }
    if (AN.est == 3) { AN.t += dt; AN.r += (1.5f + AN.t) * dt; AN.roll = .35f * sinf(AN.t * 2); AN.emp = -.2f; AN.x += sinf(AN.gx) * AN.v * dt; AN.z += cosf(AN.gx) * AN.v * dt; AN.y -= (2 + AN.t * 7) * dt; { void fumacaPoe(float, float, float); static float f_; if ((f_ += dt) > .12f) { f_ = 0; fumacaPoe(AN.x, AN.y + 1.5f, AN.z); } } if (AN.y < g + 1.4f || AN.t > 8) { explode(AN.x, AN.y < g + 1.4f ? g + .3f : AN.y, AN.z); AN.est = 0; AN.t = -25; } return; }
    if (AN.est == 1 && !quer) AN.est = 2; if (AN.est == 2 && quer) AN.est = 1;
    float bx = buscaVisto ? px : buscaX, bz = buscaVisto ? pz : buscaZ, tx, tz, ex, ez, e, alvo, q, vmax = dirigindo >= 0 ? 38 : 26; AN.ang += (dirigindo >= 0 ? .1f : .2f) * dt; float R_ = dirigindo >= 0 ? 18 : 27; tx = bx + sinf(AN.ang) * R_; tz = bz + cosf(AN.ang) * R_;
    if (AN.est == 2) { tx = AN.x - dx; tz = AN.z - dz; if (d > 190) { AN.est = 0; AN.t = 0; return; } }
    ex = tx - AN.x; ez = tz - AN.z; e = sqrtf(ex * ex + ez * ez) + .01f; alvo = AN.est == 2 ? 26 : e * .7f; if (alvo > vmax) alvo = vmax; AN.v += (alvo - AN.v) * (1 - expf(-1.1f * dt)); AN.gx = atan2f(ex, ez); AN.x += ex / e * AN.v * dt; AN.z += ez / e * AN.v * dt;
    { float h = py + 17, g2 = chao(AN.x + ex / e * 14, AN.z + ez / e * 14, 400); if (g2 > g) g = g2; if (h < g + 9) h = g + 9; if (AN.est == 2) h = py + 60; q = (h - AN.y) * .9f; if (q > 9) q = 9; if (q < -5) q = -5; AN.y += q * dt; }
    { float frente = d < 60 && AN.est == 1 ? atan2f(dx, dz) + .9f : AN.gx, dr = frente - AN.r, f, l; dr = atan2f(sinf(dr), cosf(dr)); if (dr > 1.4f) dr = 1.4f; if (dr < -1.4f) dr = -1.4f; AN.r += dr * (1 - expf(-1.8f * dt)); /* de lado para o jogador: o atirador fica na porta */
      f = (ex * sinf(AN.r) + ez * cosf(AN.r)) / e * AN.v; l = (ex * cosf(AN.r) - ez * sinf(AN.r)) / e * AN.v; AN.emp += (-f * .011f - AN.emp) * (1 - expf(-2 * dt)); AN.roll += (-l * .013f - AN.roll) * (1 - expf(-2 * dt)); }
    if (AN.est != 1 || AN.d > 62 || !buscaVisto || vida <= 0) return;
    if ((AN.cad -= dt) > 0) return; if (AN.raj <= 0) { if (!visao(AN.x, AN.y - 1, AN.z)) { AN.cad = .6f; return; } AN.raj = 9; }
    AN.cad = --AN.raj ? .1f : 1.9f; AN.clar = .06f; AN.tiros++; som("ak47", (int)(100 - AN.d)); { u32 k = ciclos() >> 4; float ex_ = ((k & 31) - 15.5f) * .07f, ez_ = ((k >> 5 & 31) - 15.5f) * .07f; int acerta = (k >> 10) % 100 < (dirigindo >= 0 ? 30 : coberto ? 10 : 36); if (acerta) { ex_ = ez_ = 0; if (dirigindo >= 0) { vida -= 2; carroBate(dirigindo, 1.2f, px + 1, pz); } else if (montado >= 0 && VOA(V[montado].tipo)) heliFere(montado, 24); else { jogadorTiro(AN.x, AN.z); vida -= 5; } } AN.sx = px + ex_; AN.sz = pz + ez_; AN.sy = acerta ? py + 1 : py; if (!acerta) { float c = chao(AN.sx, AN.sz, py + 1); if (c > -1e8f) { AN.sy = c; furoPoe(AN.sx, c, AN.sz, 0, 1, 0); } } }
}
static void anniDesenha(void) {
    float L[12], W0, X0; const Tipo *t; int k; if (!AN.est || n_ <= ANNI || vm[ANNI].est != 2) return; t = &T_[ANNI]; W0 = M[2][0] * AN.x + M[2][1] * AN.y + M[2][2] * AN.z + M[2][3]; X0 = M[0][0] * AN.x + M[0][1] * AN.y + M[0][2] * AN.z + M[0][3];
    if (W0 < -8 || W0 > 220 || (W0 > 8 && fabsf(X0) > (LARG / 2) * W0 + 3500)) return; matriz(L, t, AN.x, AN.y, AN.z, AN.r, AN.roll, AN.emp, 0); desenhaV(L, t, 0); rotor(L, t, AN.est < 3 ? 1 : .7f);
    if (AN.clar > 0) { float s = sinf(AN.r), c = cosf(AN.r), x = AN.x - c * -1.4f * -1 * 0 + (px - AN.x) / AN.d * 1.7f, y = AN.y - .3f, z = AN.z + (pz - AN.z) / AN.d * 1.7f; (void)s; (void)c; brilho(x, y, z, .55f, 255, 220, 150, 128); for (k = 1; k < 9; k++) { float u = (k + (quadroN & 1) * .5f) / 9.0f; brilho(x + (AN.sx - x) * u, y + (AN.sy - y) * u, z + (AN.sz - z) * u, .09f, 255, 220, 140, 100); } }
}
void veiculosInicia(void) {
    u8 *d = leTudo("VEIC.DAT"), *q; int i, k; if (!d) return;
    n_ = *(u32 *)d; if (n_ > NTIPO) n_ = NTIPO; q = d + 16; u8 *ini[NTIPO + 1];
    for (i = 0; i < n_; i++) { ini[i] = q; int a = texNovo(); vm[i].ntx = ((u32 *)(q + 16))[2] & 0xffff; for (k = 1; k < vm[i].ntx; k++) texNovo(); vm[i].id0 = a; q = veicMonta(i, d, q, a, 0); vm[i].off = ini[i] - d; vm[i].tam = q - ini[i]; }
    for (i = 0; i < n_; i++) { veicVazio(i); if (PEDIDA(i)) continue; if (!(vm[i].b = memalign(64, (vm[i].tam + 63) & ~63))) continue; memcpy(vm[i].b, ini[i], vm[i].tam); veicMonta(i, vm[i].b, vm[i].b, vm[i].id0, 1); vm[i].est = 2; }
    espera(); free(d);
}
void veiculoMontaHeli(int i) { montado = i; V[i].helice = 1; semPiloto_(i); } /* teste */
void veiculoMontaTeste(void) { int i, m = -1; float md = 1e9f; for (i = 0; i < NV; i++) if (V[i].achou && V[i].tipo < BARCO) { float a = V[i].x - px, b = V[i].z - pz; if (a * a + b * b < md) { md = a * a + b * b; m = i; } } montado = m; } /* teste */
int veiculoTipoDe(int i) { return i < NV ? V[i].tipo : -1; }
void veiculoPoe(float x, float y, float z) { if (montado < 0) return; Veic *c = &V[montado]; c->x = x; c->y = y; c->z = z; c->v = c->vy = c->roll = 0; }
int motoCria(int tipo) {
    float d, y, md = -1; int k, i, m = -1;
    for (i = 0; i < NV; i++) if (V[i].tipo == tipo && i != montado && !bound_[i]) { float dx = V[i].x - px, dz = V[i].z - pz, q = V[i].achou ? dx * dx + dz * dz : 1e12f; if (q > md) { md = q; m = i; } }
    if (m < 0 || tipo >= n_ || !veicJa(tipo)) return 0;
    for (d = VOA(tipo) ? 9 : 3; d < (VOA(tipo) ? 34 : 20); d += 1) for (k = 0; k < 16; k++) {
        float g = yaw + ((k & 1) ? 1 : -1) * ((k + 1) >> 1) * PI / 8, x = px + sinf(g) * d, z = pz + cosf(g) * d, ax = x, az = z; y = chao(x, z, py + 1.2f); if (y < -1e8 || fabsf(y - py) > 1) continue;
        paredes(&ax, y, &az); carrosEmpurra(&ax, y, &az); if (fabsf(ax - x) + fabsf(az - z) > .01f) continue;
        Veic *c = &V[m]; c->x = c->ax = x; c->z = c->az = z; c->y = y; c->r = yaw + PI / 2; c->achou = 1; c->v = c->vy = c->roll = 0; return 1;
    }
    return 0;
}
/* angulo da helice */
/* matriz do veiculo: rumo, inclinacao lateral e arfagem. eixo: ponto (frente, altura) que fica parado quando arfa: a roda de tras na empinada, a da frente na freada */
static void matriz(float *L, const Tipo *t, float x, float y, float z, float r, float roll, float arf, float ef) {
    float sh = sinf(r), co = cosf(r), sr = sinf(roll), cr = cosf(roll), se = sinf(arf), ce = cosf(arf); int k;
    const float d[3] = {-co * cr, sr, sh * cr}, f[3] = {sh, 0, co}, u[3] = {co * sr, cr, -sh * sr}, o[3] = {x, y, z}; /* direita, frente e cima da moto inclinada */
    for (k = 0; k < 3; k++) { float f2 = f[k] * ce + u[k] * se, u2 = u[k] * ce - f[k] * se; L[k * 4] = d[k]; L[k * 4 + 1] = f2; L[k * 4 + 2] = u2; L[k * 4 + 3] = o[k] + f[k] * ef - f2 * ef - u2 * t->solo; }
}
/* r77: o guidao gira em volta do eixo do garfo, que e inclinado e passa pela roda da frente. R (3x3) e D levam um ponto parado ao ponto virado */
static const u8 GARFO[BARCO] = {26, 32, 26, 26, 30, 23, 23, 26, 36, 34}; /* graus, medidos em cada modelo */
static void eixoGuidao(const Tipo *t, float vi, float *R, float *D) {
    float A = GARFO[t - T_ < BARCO ? t - T_ : 0] * PI / 180, y = -sinf(A), z = cosf(A), c = cosf(vi), s = -sinf(vi), q = 1 - c, y0 = t->rc[0][0], z0 = t->rc[0][1];
    R[0] = c; R[1] = -z * s; R[2] = y * s; R[3] = z * s; R[4] = c + q * y * y; R[5] = q * y * z; R[6] = -y * s; R[7] = q * y * z; R[8] = c + q * z * z;
    D[0] = -R[1] * y0 - R[2] * z0; D[1] = y0 - R[4] * y0 - R[5] * z0; D[2] = z0 - R[7] * y0 - R[8] * z0;
}
/* corpo e, nas motos, as duas rodas girando em volta do eixo delas */
float viraTeste; /* bancada */ static float viraV; /* do proximo desenho */
/* acende e apaga as lampadas do proximo desenho deste tipo. liga: farol, lanterna, freio, painel (bits 0 a 3), pisca da esquerda e da direita (4 e 5) */
static void lampadasMoto(Tipo *t, int liga) {
    static const u8 Q[16] = {8, 1, 1, 2, 2, 16, 32, 16, 32, 4, 4, 4, 0, 0, 8, 0}; int a; u32 b; float cheia = 255 / ((noite ? 0x38 : 0x78) * luzFator); if (liga & 4) liga |= 2;
    for (a = 0; a < t->nlp; a++) { typeof(t->lp[0]) *l = &t->lp[a]; int ac = (liga & Q[l->id & 15]) != 0; float z = !ac ? .95f : (Q[l->id & 15] == 2 && !(liga & 4)) ? cheia * .72f : cheia; float *v = t->v + l->v0 * 6; if (ac != l->ac) { u16 *w = t->t + l->t0 * 4 + 3; for (b = 0; b < l->n; b++, w += 4) *w += ac - l->ac; l->ac = ac; }
        if (v[5] != z) for (b = 0; b < l->nv; b++, v += 6) v[5] = z; }
}
static int estadoLuz(int luz, float falha, int acesa, int freia, float vira) { extern int luzFalha(int, float); int m = luzFalha(luz, falha), r = 0; if (acesa) r = 8 | (m & 1 ? 0 : 1) | (m & 2 ? 0 : 2); if (freia && !(m & 2)) r |= 4; if (fabsf(vira) > .16f && (ciclos() / (294912000 / 3) & 1)) r |= vira > 0 ? 32 : 16; return r; }
static void desenhaV(const float *L0, const Tipo *t, float ang) {
    const float *L = L0; float F[12], vi = viraV; viraV = 0;
    projeta(L, t->v, 6, t->nvC, 1); triTela(t->tex0, t->ntC, t->t, -3); if (!t->nvR) return;
    float c = cosf(ang), s = sinf(ang); int w, k; { float G[9], D[3]; int e; eixoGuidao(t, vi, G, D); for (k = 0; k < 3; k++) { const float *l = L0 + k * 4; for (e = 0; e < 3; e++) F[k * 4 + e] = l[0] * G[e] + l[1] * G[3 + e] + l[2] * G[6 + e]; F[k * 4 + 3] = l[0] * D[0] + l[1] * D[1] + l[2] * D[2] + l[3]; } }
    if (t->ntB > t->ntC) { projeta(F, t->v + t->nvC * 6, 6, t->nvB - t->nvC, 1); triTela(t->tex0, t->ntB - t->ntC, t->t + t->ntC * 4, -3); }
    for (w = 0; w < 2; w++) { float R[12], y = t->rc[w][0], z = t->rc[w][1]; L = w ? L0 : F; for (k = 0; k < 3; k++) { float a = L[k * 4 + 1], b = L[k * 4 + 2]; R[k * 4] = L[k * 4]; R[k * 4 + 1] = a * c - b * s; R[k * 4 + 2] = a * s + b * c; R[k * 4 + 3] = L[k * 4 + 3] + a * y + b * z - R[k * 4 + 1] * y - R[k * 4 + 2] * z; }
        projeta(R, t->v + (t->nvB + w * t->nvR) * 6, 6, t->nvR, 1); triTela(t->tex0, t->ntR, t->t + (t->ntB + w * t->ntR) * 4, -3); }
}
/* farol e lanterna das motos: o vidro aceso visto de frente ou de tras e a luz no asfalto. A quebrada pisca e apaga */
static void luzesMoto(const float *L, const Tipo *t, float vi, int luz, float falha, int acesa, int freia, float chaoA) {
    static const float FA[BARCO][3] = {{0, .695f, .36f}, {0, .635f, .47f}, {0, .695f, .36f}, {0, .695f, .36f}, {0, .785f, .435f}, {0, .76f, .20f}, {0, .92f, .32f}, {.065f, .63f, .32f}, {0, .745f, .475f}, {0, .72f, .355f}};
    int k = t - T_, j, m = luzFalha(luz, falha); float p[3], w[3], fx, fy, fz, d; if (k < 0 || k >= BARCO) return; if (!acesa && !freia) return;
#define NOMUNDO(o, q) for (j = 0; j < 3; j++) o[j] = L[j * 4] * q[0] + L[j * 4 + 1] * q[1] + L[j * 4 + 2] * q[2] + L[j * 4 + 3]
    fx = cx - L[3]; fy = cy - L[7]; fz = cz - L[11]; d = (fx * L[1] + fy * L[5] + fz * L[9]) / (sqrtf(fx * fx + fy * fy + fz * fz) + .01f); /* de que lado se ve */
    if (acesa && !(m & 1)) {
        if (d > .12f) { int g; for (g = 0; g < (FA[k][0] > 0 ? 2 : 1); g++) { float a[3] = {g ? -FA[k][0] : FA[k][0], FA[k][1], FA[k][2]}, R[9], D[3]; if (k != SCOOTER && k != MOTO_NRG) { eixoGuidao(t, vi, R, D); for (j = 0; j < 3; j++) p[j] = R[j * 3] * a[0] + R[j * 3 + 1] * a[1] + R[j * 3 + 2] * a[2] + D[j]; } else memcpy(p, a, 12); NOMUNDO(w, p); d = d > 1 ? 1 : d; brilho(w[0], w[1], w[2], FA[k][0] > 0 ? .09f : .13f, 255, 246, 220, 128); brilho(w[0], w[1], w[2], .38f, 255, 226, 170, (int)(52 * d)); } }
        if (chaoA > 0) { float r = atan2f(L[1], L[9]) + vi * .8f, s = sinf(r), c = cosf(r), l_[12] = {-c, s, 0, L[3] + L[2] * t->solo, 0, L[5], 1, L[7] + L[6] * t->solo, s, c, 0, L[11] + L[10] * t->solo}; farolChao(l_, .5f, 1.1f, 13, chaoA > 1 ? .95f : .75f); }
    }
    if (d < -.12f && !(m & 2)) for (k = 0; k < t->nlp; k++) if (t->lp[k].id == 3 || t->lp[k].id == 4) { const float *a = t->lp[k].c; NOMUNDO(w, a); brilho(w[0], w[1], w[2], freia ? .09f : .065f, 255, 40, 28, freia ? 128 : 110); brilho(w[0], w[1], w[2], freia ? .32f : .2f, 255, 24, 16, freia ? 60 : 34); }
#undef NOMUNDO
}
/* n: para onde a pancada empurrou. De frente quebra o farol, por tras a lanterna */
static void motoLuz(int *luz, float *falha, float r, float nx, float nz, float forca) { float f = nx * sinf(r) + nz * cosf(r); int b = forca < 4.5f ? 0 : f < -.55f ? 1 : f > .55f ? 2 : 0; if (b & ~*luz) { *luz |= b; *falha = 1.3f; } }
static int freiaM;
static float giraRoda(float g, const Tipo *t, float v, float dt) { if (t->nvR && t->rr > .05f) { float p_ = v / t->rr * dt; if (p_ > .52f) p_ = .52f; if (p_ < -.52f) p_ = -.52f; /* mais que isso por quadro e a roda parece girar para tras */ g += p_; if (g > 2 * PI || g < -2 * PI) g = fmodf(g, 2 * PI); } return g; }
#define EIXO .68f /* meia distancia entre as rodas */
static void matrizDe(float *L, const Veic *c) { if (c->tipo < BARCO && c->caida && VB[c - V].on && c->funda <= 0) { bikeMatrix(&VB[c - V], L, T_[c->tipo].solo); return; } float a = c->emp + c->incl; matriz(L, &T_[c->tipo], c->x, c->y + (c->tipo < BARCO ? c->mola : 0), c->z, c->r, c->roll, a, c->tipo >= BARCO ? 0 : c->emp > .01f ? -EIXO : c->emp < -.01f ? EIXO : 0); }
void veiculoLarga(void); int veiculoMontado(void) { return montado < 0 ? -1 : V[montado].tipo; }
/* r70: o piloto senta no osso do banco do modelo e segura no meio de cada manopla. Antes o recuo era a olho e ele ia quase no lugar da garupa */
static const float GUIDAO[BARCO][3] = {{.279f, .345f, .385f}, {.363f, .28f, .68f}, {.279f, .345f, .385f}, {.279f, .345f, .385f}, {.365f, .195f, .46f}, {.29f, .37f, .465f}, {.285f, .325f, .375f}, {.37f, .12f, .67f}, {.365f, .24f, .495f}, {.365f, .24f, .49f}}; /* meio da manopla na malha */
static const float GARUPA[BARCO][2] = {{-.799f, .505f}, {-.648f, .483f}, {-.799f, .505f}, {-.799f, .505f}, {-.736f, .262f}, {-.578f, .337f}, {-.799f, .505f}, {-.770f, .300f}, {-.770f, .276f}, {-.849f, .277f}}; /* osso seat_r: frente, altura */
const char *motoClasse(int t) { static const char *C_[BARCO] = {"spt", "dirt", "spt", "spt", "free", "scoot", "spt", "chop", "free", "free"}; return C_[t < 0 || t >= BARCO ? 0 : t]; } /* o jogo tem um conjunto de poses para cada tipo de moto */
typedef struct { float x, y, z, r, bx, by, bz, gy, gz; int tipo; } MotoD;
int motoDados(int i, MotoD *d) { if (i < 0 || i >= NV || V[i].tipo >= BARCO || V[i].tipo >= n_) return 0; Veic *c = &V[i]; Tipo *t = &T_[c->tipo]; *d = (MotoD){c->x, c->y, c->z, c->r, t->banco[0], t->banco[1], t->banco[2] - t->solo, GARUPA[c->tipo][0], GARUPA[c->tipo][1] - t->solo, c->tipo}; return 1; }
int motoMontada(void) { return montado >= 0 && V[montado].tipo < BARCO ? montado : -1; }
void motoMonta(int i) { Veic *c = &V[i]; montado = i; c->v = c->vy = c->roll = c->emp = c->incl = c->lado = c->vr = 0; c->caida = 0; c->solta = 0; c->q[0] = c->q[1] = c->q[2] = 0; arma = 0; som("partida", 70); }
int montariaSobe(int i), montariaDesce(int i);
int veiculoBanco(float *x, float *y, float *z, float *r) {
    if (montado < 0 || V[montado].tipo >= BARCO) return 0;
    Veic *c = &V[montado]; Tipo *t = &T_[c->tipo]; float s = sinf(c->r), co = cosf(c->r);
    float b_ = t->banco[1];
    *x = c->x - co * t->banco[0] + s * b_; *z = c->z + s * t->banco[0] + co * b_; *y = c->y + t->banco[2] - t->solo - 1; *r = c->r; return 1;
}
/* punhos: os pontos mais afastados do meio, no alto da metade da frente; calculados uma vez por moto */
static float punho[NTIPO][3]; static int temP[NTIPO];
static float *punhoDe(int tipo) { /* punhos do guidao: os pontos mais afastados do meio, no alto da metade da frente; uma vez por tipo */
    Tipo *t = &T_[tipo]; float *p_ = punho[tipo]; u32 j; int k;
    static const float G_[4][3] = {{.28f, .54f, .37f}, {.37f, .184f, .714f}, {.37f, .322f, .563f}, {.36f, .25f, .42f}}; if (tipo >= MOTO_NRG && tipo <= MOTO_BOBBER) { for (k = 0; k < 3; k++) p_[k] = G_[tipo - MOTO_NRG][k]; p_[0] += .05f; return p_; } /* motos da r66: os ossos hbgrip do modelo, com o garfo inclinado 25 graus */
    if (!temP[tipo]) {
        float topo = -9, larga = 0; int n = 0; temP[tipo] = 1;
        for (j = 0; j < t->nv; j++) if (t->v[j * 6 + 1] > .15f && t->v[j * 6 + 2] > topo) topo = t->v[j * 6 + 2];
        for (j = 0; j < t->nv; j++) { float *v = t->v + j * 6; if (v[1] > .1f && v[2] > topo - .34f && v[2] < topo - .04f && fabsf(v[0]) > larga) larga = fabsf(v[0]); }
        for (j = 0; j < t->nv; j++) { float *v = t->v + j * 6; if (v[1] > .1f && v[2] > topo - .34f && v[2] < topo - .04f && fabsf(v[0]) > larga - .10f) { p_[0] += fabsf(v[0]); p_[1] += v[1]; p_[2] += v[2]; n++; } }
        for (k = 0; k < 3 && n; k++) p_[k] /= n;
    }
    return p_;
}
static void maosNoGuidao(Pose *s, int tipo, float vi) { Tipo *t = &T_[tipo]; const float *p_ = GUIDAO[tipo]; int k, j; float R[9], D[3]; eixoGuidao(t, vi, R, D);
    for (k = 0; k < 2; k++) { float a[3] = {(k ? 1 : -1) * (p_[0] - .02f), p_[1], p_[2]}, o[3]; for (j = 0; j < 3; j++) o[j] = R[j * 3] * a[0] + R[j * 3 + 1] * a[1] + R[j * 3 + 2] * a[2] + D[j]; s->ik[k].alvo[0] = o[0] - t->banco[0]; s->ik[k].alvo[1] = o[1] - t->banco[1] - .06f; s->ik[k].alvo[2] = o[2] - t->banco[2] + .04f; s->ik[k].peso = 1; } /* o pulso fica atras e acima do punho */ }
void veiculoMaos(Pose *s, float *rola, float *eixo) {
    float bx, by, bz, br; if (montado < 0 || V[montado].tipo >= BARCO) return;
    Veic *c = &V[montado]; veiculoBanco(&bx, &by, &bz, &br); poseLimpa(s); maosNoGuidao(s, c->tipo, c->vira + viraTeste);
    *rola = c->roll; *eixo = by - c->y;
}
/* o lugar do piloto preso a moto: a mesma matriz dela, no ponto do banco */
static float baseP[12]; static void basePiloto(const float *L, const Tipo *t, int tipo, int garupa) { float a = t->banco[0], b = garupa ? GARUPA[tipo][0] : t->banco[1], h = garupa ? GARUPA[tipo][1] : t->banco[2]; int k; memcpy(baseP, L, sizeof baseP); for (k = 0; k < 3; k++) baseP[k * 4 + 3] = L[k * 4] * a + L[k * 4 + 1] * b + L[k * 4 + 2] * h + L[k * 4 + 3]; }
const float *veiculoMatriz(void) { float L[12]; if (montado < 0 || V[montado].tipo >= BARCO) return 0; matrizDe(L, &V[montado]); basePiloto(L, &T_[V[montado].tipo], V[montado].tipo, 0); return baseP; }
const float *garupaMatriz(void) { float L[12]; if (motoMontada() < 0) return 0; matrizDe(L, &V[montado]); basePiloto(L, &T_[V[montado].tipo], V[montado].tipo, 1); return baseP; }
static int agua(float x, float z) { float y = chao(x, z, 2.5f); return y < .45f; }
static void acha(Veic *c) { c->luz = 0; c->falha = 0;
    float d; int k;
    { int chaoEmVolta(float, float); if (!chaoEmVolta(c->ax, c->az)) return; }
    if (VOA(c->tipo)) { float y = chao(c->ax, c->az, c->tipo == TOUR ? 8 : 90); if (y > -1e8) { c->x = c->ax; c->z = c->az; c->y = y; c->achou = 1; } return; }
    for (d = 0; d < (c->tipo == BARCO ? 150 : 50); d += 3) for (k = 0; k < 16; k++) {
        float x = c->ax + sinf(k * PI / 8) * d, z = c->az + cosf(k * PI / 8) * d, y;
        if (c->tipo == BARCO) {
            if (!agua(x, z) || !agua(x + 3, z) || !agua(x - 3, z) || !agua(x, z + 3) || !agua(x, z - 3)) continue;
            y = 0;
        } else if (!naCalcada(x, z, 12, &y)) continue;
        c->x = x; c->z = z; c->y = y; c->r = k * PI / 8; c->achou = 1; return;
    }
}
static u8 torrada[NV]; /* moto queimada por explosao */
/* helicoptero: aguenta uns 25 tiros de fuzil; batida forte, foguete ou queda sem piloto e ele explode, com quem estiver dentro */
static s16 hDano[NV]; static u8 semPiloto[NV]; void explode(float, float, float); int policiaMorto(void); static void motoPerto(int nossa); void jogadorArremessa(float dx, float dz, float f, int dano); static int turB;
#define PANE 560 /* dano em que o motor ou o rotor de cauda param */
int heliEstouros; static void semPiloto_(int i) { semPiloto[i] = 0; }
static void heliEstoura(int i) { Veic *c = &V[i]; float x = c->x, y = c->y + .8f, z = c->z; if (torrada[i] || !c->achou || c->tipo == BARCO) return; torrada[i] = 1; semPiloto[i] = 1; hDano[i] = 0; heliEstouros++; c->helice = 0; c->v = c->lado = 0; if (c->vy > 0) c->vy = 0;
    if (montado == i) { void somHeli(float, float, float); somHeli(0, 0, 0); montado = -1; turB = -1; persPoeY(x, c->y + .4f, z, c->r); explode(x, y, z); jogadorApanha(200); } else explode(x, y, z); }
void heliZera(int i) { hDano[i] = 0; } /* teste */
void heliFere(int i, int dano) { if (i < 0 || i >= NV || !VOA(V[i].tipo) || torrada[i]) return; hDano[i] += dano; { void fumacaPoe(float, float, float); if (hDano[i] > 480) fumacaPoe(V[i].x, V[i].y + 1.6f, V[i].z); } if (hDano[i] >= 800) heliEstoura(i); }
int heliPerto(float x, float y, float z, float r) { int i; for (i = 0; i < NV; i++) if (VOA(V[i].tipo) && V[i].achou && i != montado && !torrada[i] && (V[i].x - x) * (V[i].x - x) + (V[i].z - z) * (V[i].z - z) < r * r && y > V[i].y - .4f && y < V[i].y + 3.2f) return 1; return 0; }
/* bala do jogador que nao achou ninguem: ve se a linha dela cruza um helicoptero */
int heliTiro(float x, float y, float z, float dx, float dy, float dz, int dano) { int i, m = -1; float md = 90; for (i = 0; i < NV; i++) { float a, b, c, t, e; if (!VOA(V[i].tipo) || !V[i].achou || i == montado || torrada[i]) continue; a = V[i].x - x; b = V[i].y + 1.2f - y; c = V[i].z - z; t = a * dx + b * dy + c * dz; if (t < 0 || t > md) continue; a -= dx * t; b -= dy * t; c -= dz * t; e = a * a + b * b + c * c; if (e < 2.4f * 2.4f) { md = t; m = i; } } if (m < 0) return 0; heliFere(m, dano); return 1; }
/* solto no ar (o piloto pulou) ou ja queimado: cai girando ate o chao */
static void heliCai(int i, float dt) { Veic *c = &V[i]; float g; if (!VOA(c->tipo) || !c->achou || i == montado || !semPiloto[i]) return; g = chao(c->x, c->z, c->y + 2.5f);
    if (torrada[i] && (c->x - px) * (c->x - px) + (c->z - pz) * (c->z - pz) > 170 * 170) { torrada[i] = semPiloto[i] = 0; hDano[i] = 0; c->achou = 0; c->funda = 0; c->roll = c->emp = 0; return; } /* os restos somem longe do jogador; outro volta ao heliponto */
    if (g < -1e8f) { g = -1; if (c->y < .4f && aguaEm(c->x, c->z)) { semPiloto[i] = 0; torrada[i] = 0; c->funda = .01f; som("agua", 100); return; } }
    if (c->y > g + .05f) { /* r84: cai girando, cada vez mais rapido, e a cabine vai deitando; o embalo que tinha continua */
        float s = sinf(c->r), co = cosf(c->r), wx = s * c->v - co * c->lado, wz = co * c->v + s * c->lado, k = expf(-.25f * dt), lim = torrada[i] ? 5.5f : 3.8f; c->vy -= (9.81f + c->vy * .30f) * dt; c->vr += (lim - c->vr) * (1 - expf(-.7f * dt)); c->wn += ((-.55f - c->emp) * .8f - c->wn * .5f) * dt; c->wl += ((.45f * sinf(c->r * .5f) - c->roll) * 1.2f - c->wl * .4f) * dt; c->emp += c->wn * dt; c->roll += c->wl * dt;
        wx = wx * k; wz = wz * k; { float x_ = c->x + wx * dt, z_ = c->z + wz * dt, ax = x_, az = z_; paredes(&ax, c->y, &az); if (fabsf(ax - x_) + fabsf(az - z_) > .02f) { wx *= -.3f; wz *= -.3f; } c->x = ax; c->z = az; } c->r += c->vr * dt; s = sinf(c->r); co = cosf(c->r); c->v = wx * s + wz * co; c->lado = wz * s - wx * co;
        c->y += c->vy * dt; if (c->y <= g) { float v = -c->vy; c->y = g; c->vy = 0; c->v = c->lado = c->vr = c->wn = c->wl = 0; c->emp = -.08f; c->roll = .10f; if (v > 5 && !torrada[i]) heliEstoura(i); else if (!torrada[i]) { semPiloto[i] = 0; c->emp = c->roll = 0; } } }
    else if (!torrada[i]) semPiloto[i] = 0; }
static void motosJoga(float x, float y, float z); int motoqueiroPos(int k, float *x, float *y, float *z, float *r); int motoqueiroDado(int k, float *q);
void veiculosExplode(float x, float y, float z) { int i; for (i = 0; i < NV; i++) if (VOA(V[i].tipo) && V[i].achou && !torrada[i] && (V[i].x - x) * (V[i].x - x) + (V[i].z - z) * (V[i].z - z) < 6.5f * 6.5f && fabsf(V[i].y + 1 - y) < 5) heliEstoura(i); for (i = 0; i < NV; i++) if (V[i].achou && V[i].tipo < BARCO && i != montado && (V[i].x - x) * (V[i].x - x) + (V[i].z - z) * (V[i].z - z) < 16 && fabsf(V[i].y - y) < 3) torrada[i] = 1; motosJoga(x, y, z); }
/* afundar: a moto ou o helicoptero que cai na agua desce devagar; no fundo, volta ao ponto de origem */
static void afundaV(float dt) { int i; for (i = 0; i < NV; i++) { Veic *c = &V[i]; float a, x_ = c->ax - c->x, z_ = c->az - c->z; heliCai(i, dt);
        if (c->tipo == TOUR && c->achou && i != montado && x_ * x_ + z_ * z_ > 900 && (c->x - px) * (c->x - px) + (c->z - pz) * (c->z - pz) > 200 * 200) { c->achou = 0; c->funda = 0; c->helice = 0; } /* roubado e largado longe: a empresa busca */
        if (c->funda <= 0) continue; c->funda += dt; a = VOA(c->tipo) ? .6f : 1; c->helice *= 1 - .8f * dt; c->y += ((c->funda < 1.2f / a ? -.3f : -.3f - (c->funda * a - 1.2f) * (c->funda * a - 1.2f) * .32f) - c->y) * (1 - expf(-2.5f * dt)); c->roll += (.5f - c->roll) * (1 - expf(-.5f * dt)); c->emp += (-.25f - c->emp) * (1 - expf(-.6f * dt)); c->v = c->vy = 0;
        if (c->y > -2.4f && (quadroN + i) % 16 == 0) ondas(c->x + sinf(quadroN * .7f), c->z + cosf(quadroN * .9f), c->funda < 3); if (c->y < -8) { c->funda = 0; c->achou = 0; c->roll = c->emp = c->incl = 0; c->y = 0; } } }
/* helitours: Triangulo na guarita paga o passeio; o helicoptero faz o caminho sozinho e volta ao heliponto. Alturas da rota tiradas do mapa de alturas (predios + 16 m) */
extern int dinheiro; static const struct { float x, z; int v; const char *nome; } GUARITA[2] = {{-689.8f, -207.1f, 26, "Alderney"}, {-1.6f, 1452, 29, "Statue bay"}}; /* Alderney: cj_security_hut_1; cais do sul: quiosque proprio (shapes.c) */
static const s16 ROTA_A[][3] = {{-674, -204, 4}, {-640, -230, 42}, {-628, -380, 52}, {-650, -540, 58}, {-690, -720, 60}, {-820, -930, 60}, {-1100, -980, 58}, {-1330, -880, 56}, {-1450, -640, 50}, {-1530, -300, 62}, {-1640, 40, 94}, {-1700, 420, 94}, {-1560, 860, 94}, {-1250, 1120, 66}, {-900, 1150, 58}, {-620, 1210, 42}, {-590, 1010, 42}, {-730, 760, 42}, {-690, 420, 42}, {-660, 60, 42}, {-640, -130, 42}, {-674, -204, 4}};
static const s16 ROTA_P[][3] = {{-12, 1452, 4}, {-60, 1440, 30}, {-190, 1400, 46}, {-330, 1430, 46}, {-460, 1430, 48}, {-565, 1370, 48}, {-575, 1270, 48}, {-480, 1212, 50}, {-370, 1180, 52}, {-370, 1060, 58}, {-400, 930, 60}, {-480, 950, 60}, {-480, 1090, 56}, {-370, 1190, 50}, {-240, 1290, 46}, {-150, 1395, 40}, {-70, 1440, 26}, {-12, 1452, 4}};
#define PRECO_T 150
static int turB = -1, turS; static float turU, turV_, turT, turY, avT; static const char *turMsg;
void veiculoLarga(void) { if (montado >= 0) { V[montado].v = V[montado].vy = 0; if (turB >= 0) { V[montado].achou = 0; V[montado].helice = 0; } } montado = -1; turB = -1; } /* o jogador saiu dali (jogo carregado) */
int passeioAtivo(void) { return turB >= 0; } void passeioPula(int s) { turS = s; turU = 0; turV_ = 20; V[montado].helice = 1; } int passeioTrecho(void) { return turB < 0 ? -1 : turS; }
static int motoRouba(void); int guaritaPerto(void) { int i; for (i = 0; i < 2; i++) if ((GUARITA[i].x - px) * (GUARITA[i].x - px) + (GUARITA[i].z - pz) * (GUARITA[i].z - pz) < 3.6f * 3.6f && py < 9) return i; return -1; }
static void rota(int b, int i, float u, float *p, float *q) { const s16 (*R)[3] = b ? ROTA_P : ROTA_A; int n = b ? sizeof ROTA_P / 6 : sizeof ROTA_A / 6, k; for (k = 0; k < 3; k++) { float a = R[i ? i - 1 : 0][k], b_ = R[i][k], c = R[i + 1][k], d = R[i + 2 < n ? i + 2 : n - 1][k]; if (k == 2) { float e = u * u * (3 - 2 * u); if (!i) b_ = turY; if (i + 2 >= n) c = turY; p[1] = b_ + (c - b_) * e; continue; }
        p[k * 2] = .5f * (2 * b_ + (c - a) * u + (2 * a - 5 * b_ + 4 * c - d) * u * u + (3 * b_ - a - 3 * c + d) * u * u * u); q[k] = .5f * ((c - a) + 2 * (2 * a - 5 * b_ + 4 * c - d) * u + 3 * (3 * b_ - a - 3 * c + d) * u * u); } }
static void passeioFim(void) { void amigoTourFim(void); Veic *c = &V[GUARITA[turB].v]; float x = GUARITA[turB].x, z = GUARITA[turB].z, h = 1e9f, y; int k; c->x = c->ax; c->z = c->az; c->y = turY; c->v = c->lado = c->vy = c->emp = c->roll = c->vr = 0; montado = -1; { void acaoLiga(int); acaoLiga(0); }
    { float a = c->ax - x, b = c->az - z, d = sqrtf(a * a + b * b); x = c->ax - a / d * 5.5f; z = c->az - b / d * 5.5f; (void)h; (void)k; } if (turB == 1) { x = -4; z = 1452; } telaPisca(); cx = x; cz = z; cy = turY + 3; atualiza(); enche(); y = chao(x, z, turY + 2); persPoeY(x, y > -1e8f ? y : turY, z, c->r + PI); turB = -1; amigoTourFim(); }
static int passeioComeca(int b) { Veic *c = &V[GUARITA[b].v]; float dx = c->x - c->ax, dz = c->z - c->az; avT = 4;
    if (!c->achou || c->funda > 0 || dx * dx + dz * dz > 400) { turMsg = "The tour helicopter is gone. Come back later."; som("menu_mexe", 70); return 0; }
    { int amigoTour(void); if (amigoTour()) dinheiro += PRECO_T; } /* com o Brucie, ele paga */
    if (dinheiro < PRECO_T) { turMsg = "Not enough money for the tour"; som("menu_mexe", 70); return 0; }
    dinheiro -= PRECO_T; som("dinheiro", 80); turB = b; turS = 0; turU = 0; turV_ = 0; turT = 0; c->x = c->ax; c->z = c->az; turY = c->y; montado = GUARITA[b].v; c->v = c->vy = c->roll = c->emp = c->lado = c->vr = 0; yaw = c->r; avT = 0; { void acaoLiga(int); acaoLiga(1); } telaPisca(); return 1; }
static int passeioAnda(float dt, float rx, u16 novo) {
    Veic *c = &V[montado]; int n = turB ? sizeof ROTA_P / 6 : sizeof ROTA_A / 6; float p[3], q[2], l, alvo, falta; void somHeli(float, float, float); turT += dt; c->helice += .35f * dt; if (c->helice > 1) c->helice = 1;
    if ((novo & PAD_CROSS) && turT > 1.5f) { passeioFim(); return 0; }
    if (c->helice > .95f) { /* o caminho e uma curva pelos pontos; perto do heliponto anda devagar */
        rota(turB, turS, turU, p, q); l = sqrtf(q[0] * q[0] + q[1] * q[1]) + .01f; falta = turS >= n - 2 ? (1 - turU) * l : 999; alvo = turS == 0 ? 5 + 24 * turU : 29; if (falta < 90 && alvo > 2.5f + falta * .28f) alvo = 2.5f + falta * .28f; turV_ += (alvo - turV_) * (1 - expf(-.7f * dt));
        turU += turV_ * dt / l; if (turU >= 1) { turU -= 1; if (++turS >= n - 1) { passeioFim(); return 0; } }
        rota(turB, turS, turU, p, q); c->x = p[0]; c->y = p[1]; c->z = p[2]; if (turV_ > 1) { float d = atan2f(q[0], q[1]) - c->r, v; d = atan2f(sinf(d), cosf(d)); v = d * 1.1f; if (v > .5f) v = .5f; if (v < -.5f) v = -.5f; c->vr += (v - c->vr) * (1 - expf(-2 * dt)); c->r += c->vr * dt; }
        c->roll += (-c->vr * turV_ * .022f - c->roll) * (1 - expf(-1.5f * dt)); c->emp += (-.0042f * turV_ - c->emp) * (1 - expf(-1.2f * dt)); c->v = turV_; }
    giraH += c->helice * GIRO_H * dt; somHeli(c->helice, .5f, 0); yaw -= rx * 2.6f * sens * dt; if (fabsf(rx) < .12f) { float d = c->r - yaw; yaw += atan2f(sinf(d), cosf(d)) * (1 - expf(-.9f * dt)); pit += (-.22f - pit) * (1 - expf(-.8f * dt)); }
    px = c->x; py = c->y; pz = c->z; rumo = c->r; { float cp = cosf(pit); cx = px - sinf(yaw) * cp * 14; cy = py + 3.5f - sinf(pit) * 14; cz = pz - cosf(yaw) * cp * 14; } return 1;
}
void passeioHud(void) { const char *zonaNome(float, float); char s[80]; int g; if (interior || pausado) return;
    if (avT > 0 && turMsg) { avT -= dtQuadro; texto(LARG / 2 - larguraTexto(turMsg) / 2, ALT - 122, turMsg); return; }
    if (turB >= 0) { const char *z = zonaNome(px, pz); escreve(LARG / 2 - larguraTexto(z) * .65f, 46, 1.3f, 0x80D0D0D0, z); if (turT < 6 || fmodf(turT, 30) < 4) { strcpy(s, "X: skip     O: change camera"); texto(LARG / 2 - larguraTexto(s) / 2, ALT - 60, s); } return; }
    if (montado < 0 && dirigindo < 0 && (g = guaritaPerto()) >= 0) { sprintf(s, "Triangle: %s helicopter tour ($%d)", GUARITA[g].nome, PRECO_T); texto(LARG / 2 - larguraTexto(s) / 2, ALT - 122, s); } }
int passeioMarca(Marca *m) { int i; for (i = 0; i < 2; i++) if ((GUARITA[i].x - px) * (GUARITA[i].x - px) + (GUARITA[i].z - pz) * (GUARITA[i].z - pz) < 260 * 260) { *m = (Marca){GUARITA[i].x, GUARITA[i].z, "H", 90, 150, 230}; return 1; } return 0; }
void passeioTeste(int b, float *x, float *z) { *x = GUARITA[b].x; *z = GUARITA[b].z; }
/* ---- r76: moto que leva pancada. A batida derruba a moto parada, empurra a que esta andando e, se for forte, joga o piloto no chao */
int motoQuedas; float motoForca; /* teste */
/* n: para onde foi empurrada; a moto tomba para esse lado */
static void motoTomba(Veic *c, const float *v, const float *n, float forca) { float s = sinf(c->r), co = cosf(c->r); c->q[0] = v[0]; c->q[2] = v[2]; c->q[1] = v[1] != 0 ? v[1] : forca > 9 ? (forca - 9) * .22f : 0; if (c->q[1] > 5 && v[1] == 0) c->q[1] = 5; c->v = c->emp = 0; { BikeBody *b = &VB[c - V]; if (c->caida && b->on) { const float dv[3] = {c->q[0] - b->v[0], c->q[1], c->q[2] - b->v[2]}; bikePush(b, dv, -.1f); } else bikeStart(b, c->x, c->y, c->z, c->r, c->roll, c->q, n, forca, empina_); empina_ = 0; } c->caida = 1; c->solta = 4; c->tomb = n[0] * co - n[1] * s >= 0 ? 1.25f : -1.25f; }
/* tira o Niko da moto e o joga: segue com o embalo que tinha mais o empurrao do carro */
static void nikoCai(Veic *c, float vx, float vz, const float *n, float forca, int dano) { void somVeiculo(int, float, float, float, int); float dx = vx * .6f + n[0] * forca * .55f, dz = vz * .6f + n[1] * forca * .55f, f = forca / 24; if (f > 1.1f) f = 1.1f; if (fabsf(dx) + fabsf(dz) < .1f) { dx = n[0]; dz = n[1]; }
    montado = -1; motoQuedas++; somVeiculo(0, 0, 0, 0, 0); som("batida", 110); persPoeY(c->x + n[0] * .5f, c->y + .6f, c->z + n[1] * .5f, c->r); if (dano >= 0) jogadorArremessa(dx, dz, f, dano); }
/* r88, for mission_bikes.h */
int bikeNew(int t, float x, float y, float z, float r) { int i, m = -1; float md = -1; Veic *c; if (t < 0 || t == BARCO || t >= n_ || !veicJa(t)) return -1; for (i = NV - NMISS; i < NV; i++) { float a = V[i].x - px, b = V[i].z - pz, d = V[i].achou ? a * a + b * b : 1e12f; if (!bound_[i] && i != montado && d > md) { md = d; m = i; } } if (m < 0) return -1;
    c = &V[m]; { float ax = c->ax, az = c->az; memset(c, 0, sizeof *c); c->ax = ax; c->az = az; } VB[m].on = 0; torrada[m] = 0; hDano[m] = 0; semPiloto[m] = 0; c->tipo = t; c->x = x; c->y = y; c->z = z; c->r = r; c->achou = 1; return m; }
void bikeBind(int i, int on) { if (i >= 0 && i < NV) bound_[i] = on; } void bikeHide(int i) { if (i != montado) V[i].achou = 0; } void bikeWreck(int i) { if (i != montado) torrada[i] = 1; }
void heliCrew(int i, int on) { if (on) { V[i].helice = 1; semPiloto[i] = 0; } else semPiloto[i] = 1; } void bikeDims(int t, float *o) { o[0] = T_[t].solo; memcpy(o + 1, T_[t].banco, 12); }
void bikeGet(int i, float *q) { Veic *c = &V[i]; q[0] = c->x; q[1] = c->y; q[2] = c->z; q[3] = c->r; q[4] = c->v; q[5] = c->roll; q[6] = torrada[i] || c->funda > 0; }
void bikeSet(int i, float x, float y, float z, float r, float v, float roll, float arfa, float dt) { Veic *c = &V[i]; c->x = x; c->y = y; c->z = z; c->r = r; c->roll = roll; c->incl = arfa; c->emp = 0; c->caida = 0; c->solta = 0; c->v = 0; c->achou = 1; c->gira = giraRoda(c->gira, &T_[c->tipo], v, dt); }
static void motoTomba(Veic *c, const float *v, const float *n, float forca); void bikeFall(int i, float r, float vx, float vz) { float v[3] = {vx, .4f, vz}, n[2] = {cosf(r), -sinf(r)}; motoTomba(&V[i], v, n, 3 + sqrtf(vx * vx + vz * vz) * .3f); }
const float *bikeBase(int i, int behind) { float L[12]; matrizDe(L, &V[i]); basePiloto(L, &T_[V[i].tipo], V[i].tipo, behind); return baseP; }
static u32 soltasQ; static void motosSoltas(float dt) { int i; if (dt <= 0 || soltasQ == quadroN) return; soltasQ = quadroN; for (i = 0; i < NV; i++) { Veic *c = &V[i]; float d2, v[3], n[2], f; if (c->tipo >= BARCO || !c->achou || i == montado || c->funda > 0) continue; d2 = (c->x - px) * (c->x - px) + (c->z - pz) * (c->z - pz); if (d2 > 90 * 90) continue;
        memcpy(v, c->q, sizeof v); { float x0_ = c->x, z0_ = c->z; if (carroNaMoto(&c->x, c->y, &c->z, c->r, v, n, &f)) { if (c->caida && VB[i].on) { VB[i].p[0] += c->x - x0_; VB[i].p[2] += c->z - z0_; } motoLuz(&c->luz, &c->falha, c->r, n[0], n[1], f); if (f > 2.5f) { motoTomba(c, v, n, f); if (d2 < 35 * 35) som("batida", (int)((40 + f * 4 > 100 ? 100 : 40 + f * 4) * (1 - d2 / (35 * 35)))); } else { memcpy(c->q, v, sizeof v); if (c->solta < 1) c->solta = 1; } } }
        if (c->solta <= 0) continue; if (c->caida && VB[i].on) { BikeBody *b = &VB[i]; float y_; int mexe = bikeStep(b, dt); y_ = c->y; bikePose(b, &c->x, &c->y, &c->z, &c->r, &c->roll); (void)y_; memcpy(c->q, b->v, sizeof b->v); c->emp = c->incl = 0; if (mexe) { c->solta = 4; if (c->y < .3f && b->p[1] < .1f && aguaEm(c->x, c->z)) { c->solta = 0; b->on = 0; c->y = -.2f; c->funda = .01f; if (d2 < 45 * 45) som("agua", 90); ondas(c->x, c->z, 1); } } else { c->solta = 0; c->q[0] = c->q[1] = c->q[2] = 0; } continue; }
        c->solta -= dt; { int ar = voa(&c->x, &c->y, &c->z, c->q, dt); if (ar && c->solta < .5f) c->solta = .5f; if (c->caida) { c->roll += (c->tomb - c->roll) * (1 - expf(-5 * dt)); c->r += (c->tomb > 0 ? 1 : -1) * sqrtf(c->q[0] * c->q[0] + c->q[2] * c->q[2]) * .16f * dt; if (ar) c->emp += (.5f - c->emp) * (1 - expf(-2 * dt)); else c->emp *= expf(-8 * dt); } }
        if (c->solta <= 0) { c->solta = 0; c->q[0] = c->q[1] = c->q[2] = 0; c->emp = 0; } } }
static void mqCai(int k, const float *v, const float *n, float forca);
/* r85: helicoptero e moto parada sao solidos para quem anda, para os carros e para a moto. Cada um e uma fila de circulos (frente, raio, altura de baixo e de cima) */
static const float SH_[5][4] = {{1.5f, .95f, 0, 2.5f}, {0, 1.1f, 0, 2.7f}, {-1.5f, .8f, .3f, 2.5f}, {-3.3f, .4f, .8f, 2.3f}, {-5.1f, .4f, .8f, 3.0f}}, SM_[3][4] = {{.7f, .24f, 0, 1.1f}, {0, .3f, 0, 1.1f}, {-.7f, .24f, 0, 1.0f}};
int solidoN(void) { return NV; }
/* circulos do solido i perto de (x, z): devolve quantos; o: x, z, raio, y baixo, y alto de cada um */
int solidoDado(int i, float x, float z, float (*o)[5]) { Veic *c = &V[i]; int h = VOA(c->tipo), n, k; const float (*s)[4] = h ? SH_ : SM_; float a, b, sr, co; if (!c->achou || c->tipo == BARCO || c->funda > 0 || (!h && c->caida)) return 0; a = c->x - x; b = c->z - z; if (a * a + b * b > 144) return 0; n = h ? 5 : 3; sr = sinf(c->r); co = cosf(c->r); for (k = 0; k < n; k++) { o[k][0] = c->x + sr * s[k][0]; o[k][1] = c->z + co * s[k][0]; o[k][2] = s[k][1]; o[k][3] = c->y + s[k][2]; o[k][4] = c->y + s[k][3]; } return n; }
/* empurra um circulo de raio r para fora de todos; devolve o ultimo tocado + 1 e a normal */
static int solidosTira(float *x, float y, float *z, float r, float alto, float *nx, float *nz) { int i, k, n, m = 0; float o[5][5]; for (i = 0; i < NV; i++) { if (i == montado) continue; n = solidoDado(i, *x, *z, o); for (k = 0; k < n; k++) { float a = *x - o[k][0], b = *z - o[k][1], R = r + o[k][2], d = a * a + b * b; if (d >= R * R || y + alto < o[k][3] || y + .3f > o[k][4]) continue; d = sqrtf(d) + 1e-3f; *nx = a / d; *nz = b / d; *x = o[k][0] + *nx * R; *z = o[k][1] + *nz * R; m = i + 1; } } return m; }
void solidosEmpurra(float *x, float y, float *z) { float a, b; solidosTira(x, y, z, .24f, 1.75f, &a, &b); }
/* um carro (caixa) bateu no solido i com a forca f, empurrando para (nx, nz) */
void solidoBate(int i, float nx, float nz, float f, int meu) { Veic *c = &V[i]; if (VOA(c->tipo)) { if (f > 3) heliFere(i, (int)((f - 3) * (meu ? 24 : 10))); if (i != montado && f > 1) { float x = c->x + nx * f * .02f, z = c->z + nz * f * .02f; paredes(&x, c->y, &z); if (chao(x, z, c->y + 1) > c->y - .5f) { c->x = x; c->z = z; } } else if (i == montado) { c->v += (nx * sinf(c->r) + nz * cosf(c->r)) * f * .25f; c->lado += (nz * sinf(c->r) - nx * cosf(c->r)) * f * .25f; } } }
/* r85: a moto do jogador atropela: quem esta na frente dela leva a pancada, ela perde embalo e balanca */
int motosAtinge(float x, float y, float z, float *vx, float *vz) { Veic *c; float a, b, s, co, f, l; int k; if (montado >= 0 && V[montado].tipo < BARCO && fabsf(V[montado].v) > 3) { c = &V[montado]; s = sinf(c->r); co = cosf(c->r); a = x - c->x; b = z - c->z; f = (a * s + b * co) * (c->v < 0 ? -1 : 1); l = a * co - b * s; if (fabsf(y - c->y) < 1.4f && f > -.6f && f < 1.15f + fabsf(c->v) * .035f && fabsf(l) < .55f) { *vx = s * c->v; *vz = co * c->v; return 500; } }
    for (k = 0; k < NV; k++) if (V[k].caida && VB[k].on && !VB[k].rest) { const BikeBody *q = &VB[k]; a = x - q->p[0]; b = z - q->p[2]; if (a * a + b * b < .9f && fabsf(y + .5f - q->p[1]) < 1 && q->v[0] * q->v[0] + q->v[2] * q->v[2] > 16) { *vx = q->v[0] * .6f; *vz = q->v[2] * .6f; return 501; } } return 0; }
int motoAtropelou; static float cambaleia; void motoSentiu(void) { Veic *c; if (montado < 0) return; c = &V[montado]; motoAtropelou++; cambaleia = (quadroN & 1 ? 1 : -1) * (.5f + fabsf(c->v) * .05f); c->v *= .80f; }
static void motosJoga(float x, float y, float z) { int i; if (interior) return; for (i = 0; i < NV; i++) { Veic *c = &V[i]; float a, b, d, f, v[3], n[2]; if (c->tipo >= BARCO || !c->achou || fabsf(c->y - y) > 4) continue; a = c->x - x; b = c->z - z; d = sqrtf(a * a + b * b) + .05f; if (d > 7) continue; f = 1 - d / 8; n[0] = a / d; n[1] = b / d; v[0] = n[0] * 11 * f; v[2] = n[1] * 11 * f; v[1] = 2 + 6.5f * f; if (i == montado) nikoCai(c, 0, 0, n, 10 * f, -1); motoTomba(c, v, n, 20 * f); }
    for (i = 0; i < 4; i++) { float a, b, c_, r, d, f, v[3], n[2]; if (motoqueiroPos(i, &a, &b, &c_, &r) < 0 || fabsf(b - y) > 4) continue; a -= x; c_ -= z; d = sqrtf(a * a + c_ * c_) + .05f; if (d > 7) continue; f = 1 - d / 8; n[0] = a / d; n[1] = c_ / d; v[0] = n[0] * 11 * f; v[2] = n[1] * 11 * f; v[1] = 2 + 6.5f * f; mqCai(i, v, n, 12 + 14 * f); } }
/* foguete: a moto tambem para o tiro */
int motosPerto(float x, float y, float z, float r) { int i; float a, b, c, d; for (i = 0; i < NV; i++) if (V[i].tipo < BARCO && V[i].achou && i != montado && (V[i].x - x) * (V[i].x - x) + (V[i].z - z) * (V[i].z - z) < r * r && y > V[i].y - .3f && y < V[i].y + 1.3f) return 1; for (i = 0; i < 4; i++) if (motoqueiroPos(i, &a, &b, &c, &d) >= 0 && (a - x) * (a - x) + (c - z) * (c - z) < r * r && y > b - .3f && y < b + 1.9f) return 1; return 0; }
/* r83: a primeira moto parada (ou a do jogador) no caminho de um pedestre: distancia, 999 sem nenhuma */
float motoNoCaminho(float x, float z, float y, float s, float co, float alcance, float folga) { int i; float m = 999, a, b, c, d; for (i = 0; i < NV + 4; i++) { if (i < NV) { if (V[i].tipo >= BARCO || !V[i].achou) continue; a = V[i].x; b = V[i].y; c = V[i].z; } else if (motoqueiroPos(i - NV, &a, &b, &c, &d) < 0) continue; if (fabsf(b - y) > 1.5f) continue; a -= x; c -= z; float f = a * s + c * co, l = fabsf(a * co - c * s), R = .75f + folga, h; if (f <= 0 || f > alcance + R || l > R) continue; if (a * a + c * c < R * R) { if (f > .3f * R) return 0; continue; } h = f - sqrtf(R * R - l * l); if (h < 0) h = 0; if (h < m) m = h; } return m; }
/* ha moto (de pe, na rua) logo a frente deste carro? */
int motoNaFrente(float x, float y, float z, float s, float co, float alcance) { int i; float a, b, c, r; if (montado >= 0 && V[montado].tipo < BARCO) { a = V[montado].x - x; c = V[montado].z - z; r = a * s + c * co; if (r > 0 && r < alcance && fabsf(a * co - c * s) < 1.4f && fabsf(V[montado].y - y) < 2) return 1; } for (i = 0; i < 4; i++) { if (motoqueiroPos(i, &a, &b, &c, &r) < 0 || fabsf(b - y) > 2) continue; if (s * sinf(r) + co * cosf(r) < -.3f && motoqueiroDado(i, 0) == 0) continue; a -= x; c -= z; b = a * s + c * co; if (b > 0 && b < alcance && fabsf(a * co - c * s) < 1.3f) return 1; } return 0; }
void motoVel(float r, float v) { if (montado >= 0) { V[montado].r = r; V[montado].v = v; V[montado].x = px; V[montado].z = pz; V[montado].y = py; } } /* teste */
int motoSoltaDado(int i, float *q) { Veic *c = &V[i]; q[0] = c->x; q[1] = c->y; q[2] = c->z; q[3] = c->roll; q[4] = c->caida && VB[i].on ? VB[i].R[5] : c->q[1]; return c->caida; } /* teste */
/* r83: cada moto tem motor, final, inclinacao e aderencia proprios. acel e pega em m/s2; fim: parte da velocidade maxima; deita: inclinacao maxima em radianos; agil: rapidez para deitar e levantar */
typedef struct { float acel, fim, deita, agil, pega; } MotoFis;
static const MotoFis MF[BARCO] = {[MOTO] = {12.5f, 1, .98f, 5.4f, 13}, [MOTO_PRETA] = {12.5f, 1, .98f, 5.4f, 13}, [MOTO_PRATA] = {12.5f, 1, .98f, 5.4f, 13}, [MOTO_NRG] = {14, 1, 1.02f, 5.8f, 13.6f}, [TRILHA] = {11, .84f, .90f, 6.2f, 11.4f}, [SCOOTER] = {7.2f, .60f, .80f, 6, 10.4f}, [CHOPPER] = {9.6f, .88f, .70f, 3.6f, 10.4f}, [MOTO_ZOMBIE] = {10, .90f, .72f, 3.8f, 10.6f}, [MOTO_HEXER] = {9.8f, .90f, .70f, 3.6f, 10.4f}, [MOTO_BOBBER] = {10, .88f, .74f, 4, 10.8f}};
/* r85: com a ficha da copia do jogador, os numeros de cada moto sao os dela: forca do motor, final, pneu e inclinacao maxima */
static const MotoFis *motoFis(int t) { static MotoFis M_[BARCO]; static u8 ok[BARCO]; const float *f; const float *fichaVeic(int); if (t < 0 || t >= BARCO) return &MF[MOTO]; if (ok[t]) return &M_[t]; M_[t] = MF[t]; if ((f = fichaVeic(t))) { M_[t].acel = f[8] * 50; M_[t].fim = f[10] / 150; if (M_[t].fim > 1) M_[t].fim = 1; M_[t].pega = f[15] * 8.6f; if (f[32] > 10) M_[t].deita = f[32] * 1.25f * PI / 180; } M_[t].agil *= 1.2f; ok[t] = 1; return &M_[t]; }
int veiculosAnda(float dt, float lx, float rx, u16 t, u16 novo, int aPe) {
    static int vez; int i; vez++; void somHeli(float, float, float), somMoto(int, float, float, int);
    if (!n_) return 0; afundaV(dt); if (!interior) motosSoltas(dt); if (turB >= 0 && montado >= 0) return passeioAnda(dt, rx, novo);
    if (montado < 0) {
        if (aPe && fabsf(px - QX) < 1.5f && fabsf(pz - QZ) < 1.75f && fabsf(py - qY) < 2) { float a = 1.5f - fabsf(px - QX), b = 1.75f - fabsf(pz - QZ); if (a < b) px += px < QX ? -a : a; else pz += pz < QZ ? -b : b; } /* corpo do quiosque */
        if (aPe && (novo & PAD_TRIANGLE)) { int g = guaritaPerto(); if (g >= 0) return passeioComeca(g); if ((g = motoRouba()) >= 0) { int montariaDerruba(int); arma = 0; if (montariaDerruba(g)) return 1; } }
        { int h = -1; for (i = 0; i < NV; i++) if (VOA(V[i].tipo) && V[i].helice > 0) { V[i].helice -= .22f * dt; if (V[i].helice < 0) V[i].helice = 0; giraH += V[i].helice * GIRO_H * dt; h = i; } if (h >= 0) somHeli(V[h].helice, 0, sqrtf((V[h].x - px) * (V[h].x - px) + (V[h].z - pz) * (V[h].z - pz))); else if (!AN.est) motoPerto(0); }
        int perto_ = -1; float mdM = 2.2f * 2.2f; if (aPe && (novo & PAD_TRIANGLE)) for (i = 0; i < NV; i++) if (V[i].achou && V[i].tipo < BARCO && !torrada[i] && bound_[i] < 2 && V[i].funda <= 0 && fabsf(V[i].y - py) < 5) { float a = V[i].x - px, b = V[i].z - pz; a = a * a + b * b; if (a < mdM) { mdM = a; perto_ = i; } } /* varias motos juntas: a mais perto */
        for (i = 0; i < NV; i++) {
            Veic *c = &V[i]; float dx = c->ax - px, dz = c->az - pz;
            if (!c->achou && dx * dx + dz * dz < 110 * 110 && (vez + i * 5) % 45 == 0) acha(c);
            if (!c->achou || !aPe || !(novo & PAD_TRIANGLE) || torrada[i] || bound_[i] > 1 || c->funda > 0 || (perto_ >= 0 && i != perto_)) continue;
            dx = c->x - px; dz = c->z - pz; float raio = VOA(c->tipo) ? 4.5f : c->tipo == BARCO ? 9 : 2.2f;
            if (dx * dx + dz * dz < raio * raio && fabsf(c->y - py) < 5) { if (c->tipo < BARCO) { arma = 0; if (montariaSobe(i)) return 1; } montado = i; c->v = c->vy = c->roll = c->emp = c->incl = c->lado = c->vr = 0; c->caida = 0; yaw = c->r; arma = 0; som("partida", 70); return 1; }
        }
        return 0;
    }
    u16 pedais(u16 t); void somVeiculo(int, float, float, float, int); extern float tCam, lyG; const u16 bruto = t; if (!VOA(V[montado].tipo)) t = (u16)((pedais(t) & ~PAD_TRIANGLE) | (t & PAD_TRIANGLE));
    Veic *c = &V[montado]; float s = sinf(c->r), co = cosf(c->r), dist = 4.6f, alto = 1.5f;
    float g = c->tipo == BARCO ? chao(c->x, c->z, c->y + 1.2f) : chaoPasso(c->x, c->z, c->y + 1.2f); /* moto: na rua a altura da pista vale enquanto a colisao nao chega */
    int sai = 0;
    if (VOA(c->tipo)) { /* R2 sobe, L2 desce, L1 e R1 viram, direcional inclina: e a inclinacao que leva o helicoptero, com inercia */
        /* r84: voo pela forca do rotor. Ela sai pelo eixo da cabine, sempre para cima dela: inclinar e o que empurra, e o que falta para segurar o peso faz descer. Peso, arrasto, inercia de giro,
           colchao de ar perto do chao, vento relativo que alinha a cauda. Direcional solto: o piloto nivela e freia com o nariz para cima, como se faz de verdade */
        float piso, forca, alt; int noAr = g < -1e8 || c->y - g > .12f, n_, k_; const int pane = hDano[montado] >= PANE;
        const float peso = c->tipo == ANNI ? .82f : 1; float V_[3] = {s * c->v - co * c->lado, c->vy, co * c->v + s * c->lado}, col = (pane || c->helice > .75f) ? (t & PAD_R2 ? .56f : 0) - (t & PAD_L2 ? .46f : 0) : 0;
        if (pane) { /* motor ou cauda parou: o rotor so gira com o ar que sobe pela queda. Descer embala, puxar R2 gasta o embalo: e o que segura o pouso */
            c->helice += ((-c->vy) * .035f - .16f - (t & PAD_R2 ? .34f : 0) + (t & PAD_L2 ? .08f : 0)) * dt; if (c->helice < .30f) c->helice = .30f; if (c->helice > .92f) c->helice = .92f; { static float fu_; void fumacaPoe(float, float, float); fu_ += dt; if (fu_ > .12f) { fu_ = 0; fumacaPoe(c->x - s * 1.5f, c->y + 2, c->z - co * 1.5f); } } }
        else { c->helice += (t & (PAD_R2 | PAD_L2) || noAr ? .4f : .12f) * dt; if (c->helice > 1) c->helice = 1; if (noAr && c->helice < .8f) c->helice = .8f; }
        forca = (t & PAD_R2 ? 1 : 0) - (t & PAD_L2 ? .6f : 0); c->sobe += (col - c->sobe) * (1 - expf(-3.2f * dt)); /* o coletivo demora a responder */
        n_ = (int)(dt / .017f) + 1; if (n_ > 6) n_ = 6; piso = g; alt = g < -1e8f ? 99 : c->y - g;
        for (k_ = 0; k_ < n_; k_++) { const float h = dt / n_; float sh = sinf(c->r), ch = cosf(c->r), sr = sinf(c->roll), cr = cosf(c->roll), se = sinf(c->emp), ce = cosf(c->emp), up = cr * ce, vh2 = V_[0] * V_[0] + V_[2] * V_[2], vh = sqrtf(vh2), vf = V_[0] * sh + V_[2] * ch, vl = V_[2] * sh - V_[0] * ch, T_f, F[3], tx, tz, solto = fabsf(lyG) < .15f && fabsf(lx) < .15f;
            /* eixo do rotor no mundo (o mesmo de matriz()) */ const float e[3] = {ch * sr * ce - sh * se, cr * ce, -sh * sr * ce - ch * se};
            T_f = 9.81f * (1 + c->sobe) / (1 - .88f * (1 - (up < .55f ? .55f : up))); { float gr = pane ? c->helice * c->helice * 1.30f : c->helice > .75f ? 1 : c->helice * c->helice * .9f; T_f *= gr; } { float tl = vh / 18; T_f *= 1 + (tl > 1 ? 1 : tl) * .05f; } /* andando o rotor pega ar limpo */
            if (alt < 7) { float q = 1 - (alt < 0 ? 0 : alt) / 7; if (!pane || (t & PAD_R2)) T_f *= 1 + .14f * q * q; if (c->vy < 0 || V_[1] < 0) T_f += -V_[1] * (pane ? (t & PAD_R2 ? 1.7f : .15f) : 2.4f) * q * q; } /* colchao de ar */
            F[0] = e[0] * T_f; F[1] = e[1] * T_f - 9.81f - V_[1] * (pane ? .26f : col == 0 ? 1.15f : .58f); F[2] = e[2] * T_f; { float d = .0026f * vh + .012f, dl = .22f; F[0] -= V_[0] * d; F[2] -= V_[2] * d; F[0] -= -ch * vl * dl; F[2] -= sh * vl * dl; }
            if (noAr) { /* comando: direcional pede um angulo; a cabine chega la com o peso dela, passa um pouco e volta */
                if (solto) { tx = vf * .052f; tz = vl * .052f; if (tx > .34f) tx = .34f; if (tx < -.30f) tx = -.30f; if (tz > .36f) tz = .36f; if (tz < -.36f) tz = -.36f; if (alt < 3) { tx *= .35f + .2f * alt; tz *= .35f + .2f * alt; } } else { tx = (lyG < 0 ? .46f : .36f) * lyG; tz = -lx * .46f; }
                { float kp = 7.5f * peso, kd = 4.3f; if (pane) kp *= .6f; c->wn += ((tx - c->emp) * kp - c->wn * kd) * h; c->wl += ((tz - c->roll) * kp - c->wl * kd) * h; } c->emp += c->wn * h; c->roll += c->wl * h;
                { float vf_ = fabsf(vf) > 11 ? fabsf(vf) : 11, quer = ((t & PAD_L1 ? 1.25f : 0) - (t & PAD_R1 ? 1.25f : 0)) * peso + tanf(c->roll) * 9.81f / vf_ * (vh > 4 ? 1 : vh * .25f) - (vh > 4 ? lx * .30f : 0), lem = vh > 5 ? -vl * vf_ * .0022f : 0; /* curva coordenada; de lado para o vento, a cauda alinha */ if (pane) { quer += 2.6f * (1.1f - c->helice); if (hDano[montado] > PANE + 90) quer += 1.4f; } c->vr += ((quer - c->vr) * (pane ? 1.1f : 2.2f) + lem) * h; } c->r += c->vr * h; }
            else { float k2 = expf(-7 * h); c->emp *= k2; c->roll *= k2; c->wn *= k2; c->wl *= k2; c->vr *= expf(-6 * h); { float at = expf(-(4 + 6 * (T_f < 8 ? 1 : 0)) * h); V_[0] *= at; V_[2] *= at; } } /* esqui no chao: arrasta e para */
            V_[0] += F[0] * h; V_[1] += F[1] * h; V_[2] += F[2] * h; if (!noAr && V_[1] < 0) V_[1] = 0; if (vh > 44) { V_[0] *= 44 / vh; V_[2] *= 44 / vh; } }
        c->vy = V_[1]; if (c->y > 315 && c->vy > 0) c->vy *= .5f;
        float nx = c->x + V_[0] * dt, nz = c->z + V_[2] * dt, bx = nx, bz = nz; paredes(&bx, c->y, &bz); if (noAr) { float cx_ = nx - sinf(c->r) * 5.2f, cz_ = nz - cosf(c->r) * 5.2f, ax_ = cx_, az_ = cz_; paredes(&ax_, c->y + .9f, &az_); if (fabsf(ax_ - cx_) + fabsf(az_ - cz_) > .02f && bx == nx && bz == nz) { /* a cauda bateu */ bx += ax_ - cx_; bz += az_ - cz_; c->vr += ((ax_ - cx_) * cosf(c->r) - (az_ - cz_) * sinf(c->r) > 0 ? -1 : 1) * 1.2f; { static u32 qb; if (quadroN - qb > 20) { qb = quadroN; som("batida", 60); heliFere(montado, 30 + (int)(6 * (fabsf(c->v) + fabsf(c->lado) + fabsf(c->vr) * 5))); if (montado < 0) return 0; } } } }
        if (fabsf(bx - nx) + fabsf(bz - nz) > .02f) { float ux = bx - nx, uz = bz - nz, l = sqrtf(ux * ux + uz * uz), vn = (V_[0] * ux + V_[2] * uz) / l; if (vn < 0) { float f_ = -vn; ux /= l; uz /= l; V_[0] -= 1.35f * vn * ux; V_[2] -= 1.35f * vn * uz;
                if (f_ > 15) { heliEstoura(montado); return 0; } if (f_ > 5) { int m_ = montado; som("batida", (int)(f_ * 9)); c->vr += (ux * cosf(c->r) - uz * sinf(c->r)) * f_ * .11f; c->wl += f_ * .05f; heliFere(m_, (int)(f_ * 26)); if (montado < 0) return 0; if (f_ > 9) jogadorApanha((int)((f_ - 9) * 1.5f)); } } }
        c->x = bx; c->z = bz; c->y += c->vy * dt; if (c->y > 320) c->y = 320; s = sinf(c->r); co = cosf(c->r); c->v = V_[0] * s + V_[2] * co; c->lado = V_[2] * s - V_[0] * co;
        piso = chao(c->x, c->z, c->y + 2.5f); if (piso < -1e8) piso = 0;
        if (c->y < piso) { float tomb_ = fabsf(c->roll) + fabsf(c->emp), vh = sqrtf(V_[0] * V_[0] + V_[2] * V_[2]); if (c->vy < -9.5f || (noAr && vh > 17 && c->vy < -3) || (noAr && tomb_ > .75f && vh > 8)) { c->y = piso; heliEstoura(montado); return 0; } if (c->vy < -5) { int m_ = montado; som("batida", 100); jogadorApanha((int)((-c->vy - 5) * 7)); heliFere(m_, (int)((-c->vy - 5) * 45)); if (montado < 0) return 0; } c->y = piso; if (c->vy < 0) c->vy = c->vy < -2 ? -c->vy * .18f : 0; }
        if (noAr) { static float tb; tb += dt; c->y += sinf(tb * 1.7f) * .05f * dt; } /* balanca de leve parado no ar */
        giraH += c->helice * GIRO_H * dt; somHeli(c->helice, forca + fabsf(c->v) * .012f, 0);
        dist = 13; alto = 3.5f;
        sai = (novo & PAD_TRIANGLE) != 0; if (sai && c->y - piso >= 1) { /* pula do helicoptero: cai com o embalo dele e se machuca conforme a altura */ int h_ = montado; semPiloto[h_] = 1; c->wn = c->wl = 0; px = c->x + co * 3.0f; pz = c->z - s * 3.0f; montado = -1; persPoeY(px, c->y + .2f, pz, c->r); somHeli(0, 0, 0); return 0; }
    } else {
        int barco = c->tipo == BARCO; float vmax = barco ? 20 : 36; /* r87: nem a moto perde velocidade por setor atrasado */ const MotoFis *mf = motoFis(barco ? 0 : c->tipo); float latA = 0, livreF = 18, v0_ = c->v; if (!barco) { float m_ = 36 * mf->fim; if (vmax > m_) vmax = m_; latA = 1.6f * 9.8f * tanf(fabsf(c->roll)) * (fabsf(c->v) > 5 ? 1 : fabsf(c->v) / 5); livreF = mf->pega * mf->pega - latA * latA * .8f; livreF = livreF > 9 ? sqrtf(livreF) : 3; } /* circulo de atrito: deitada na curva sobra menos pneu para frear e acelerar */
        float motor = t & PAD_CROSS ? (barco ? 7 : mf->acel < livreF ? mf->acel : livreF) * (1 - fabsf(c->v) / vmax) : t & PAD_CIRCLE ? (c->v > .3f ? barco ? -18 : -livreF : 0) : t & PAD_SQUARE ? (c->v > 1 ? barco ? -16 : -livreF * .85f : -4) : barco ? -c->v * .6f : fabsf(c->v) < .5f ? -c->v * 1.2f : (c->v > 0 ? -1 : 1) * (.8f + c->v * c->v * .0012f); /* r87: solta o acelerador e a moto roda; antes perdia 35% da velocidade por segundo */
        int gas = (t & PAD_CROSS) != 0, freio = (t & PAD_CIRCLE) && c->v > 3, noAr_ = 0; freiaM = (t & PAD_CIRCLE) != 0 || ((t & PAD_SQUARE) && c->v > 1);
        if (!barco && c->incl != 0 && (fabsf(c->v) > .6f || gas)) motor -= 7 * sinf(c->incl); /* ladeira */
        if (!barco && g > -1e8 && c->y - g > .25f) { motor = 0; noAr_ = 1; }
        c->v += motor * dt; if (c->v < -5) c->v = -5;
        float giro = lx * 1.1f * (fabsf(c->v) / (fabsf(c->v) + 4)) * (c->v < 0 ? -1 : 1);
        if (!barco) { /* moto: devagar vira no guidao; rapido, quem faz a curva e a inclinacao */
            float av = fabsf(c->v), k_ = av > 4 ? 1 : av / 4, ag = c->tipo == CHOPPER || (c->tipo >= MOTO_ZOMBIE && c->tipo <= MOTO_BOBBER) ? .8f : c->tipo == SCOOTER ? .9f : 1; giro = 2.1f * lx * (av / (av + 3)); { float inc = 1.6f * 9.8f * tanf(-c->roll) / (av > 5 ? av : 5); /* curva coordenada: raio pela inclinacao e pela velocidade */ giro += (inc - giro) * k_ * (av > 7 ? 1 : av / 7); }
            if (c->v < 0) giro = -giro; giro *= ag * (c->emp > .1f ? .35f : 1) * (noAr_ ? 0 : 1);
            /* empinar: direcional para tras com a moto andando; quanto mais para tras e mais gas, mais alto. Soltar baixa a frente. Freada forte com o direcional para a frente levanta a traseira */
            float alvo = 0; if (lyG > .45f && c->v > 2.5f && !freio && !noAr_ && (gas || c->v > 5 || c->emp > .2f)) alvo = (c->tipo == CHOPPER || (c->tipo >= MOTO_ZOMBIE && c->tipo <= MOTO_BOBBER) ? .5f : .78f) * (lyG - .2f) / .8f * (gas ? 1 : .8f) + sinf(quadroN * .11f) * .03f; else if (freio && lyG < -.6f && c->v > 7) alvo = -.38f;
            { float e0 = c->emp; c->emp += (alvo - c->emp) * (1 - expf(-(alvo > c->emp ? 3.2f : 4.5f) * dt)); if (alvo == 0) { float q_ = 1.1f * dt; c->emp = c->emp > q_ ? c->emp - q_ : c->emp < -q_ ? c->emp + q_ : 0; } if (e0 > .12f && c->emp <= .12f) { c->vmola = -.9f; som("batida", 22); } }
        }
        if (!barco && dt > 0 && !noAr_) { float ax_ = (c->v - v0_) / dt; if (ax_ > 14) ax_ = 14; if (ax_ < -14) ax_ = -14; c->vmola += (ax_ < 0 ? ax_ * .055f : -ax_ * .03f) * dt * 9; } /* o garfo afunda na freada, a traseira na arrancada */
        c->r -= giro * dt; s = sinf(c->r); co = cosf(c->r);
        float nx = c->x + s * c->v * dt, nz = c->z + co * c->v * dt;
        if (barco) {
            if (agua(nx + s * 3.5f, nz + co * 3.5f)) { c->x = nx; c->z = nz; } else c->v *= .3f;
            c->y = sinf(quadroN * .05f) * .08f; dist = 10; alto = 3;
        } else {
            float bx = nx, bz = nz; if (fabsf(c->v) > 4) { float k_ = objetosBate(nx, c->y, nz, c->r, 1.1f, .4f, s * c->v, co * c->v); if (fabsf(c->v) * (1 - k_ * k_) > 9) { /* r87: poste ou arvore que segura */ const float n_[2] = {-s, -co}; float v_[3] = {-s * c->v * .1f, 0, -co * c->v * .1f}, va_ = fabsf(c->v); motoTomba(c, v_, n_, va_ * .5f); motoQuedas++; som("batida", 110); montado = -1; persPoeY(c->x - s * .6f, c->y + .6f, c->z - co * .6f, c->r); jogadorArremessa(s, co, va_ / 26, (int)((va_ - 8) * 1.6f)); semObjetos = 0; return 1; } c->v *= k_ * k_; semObjetos = 1; } { extern int ultC, paredeDeFaixa(float, float, float, float, float); 
                /* r78: antes so o meio da moto era testado, uma vez por quadro: a 90 km/h ela pulava quase 1 m e atravessava a parede do predio. Agora anda em passos de 18 cm (menos que os 28 cm de alcance da colisao, senao pulava parede fina) e a roda da frente tambem bate */
                float L_ = c->v * dt, fx_ = c->v > .5f ? .75f : c->v < -.5f ? -.75f : 0; int np_ = (int)(fabsf(L_) / .18f) + 1, q_, w_; if (np_ > 12) np_ = 12; bx = c->x; bz = c->z;
                for (q_ = 0; q_ < np_; q_++) { bx += s * L_ / np_; bz += co * L_ / np_; for (w_ = fx_ != 0; w_ >= 0; w_--) { float ax_ = bx + s * fx_ * w_, az_ = bz + co * fx_ * w_, x_ = ax_, z_ = az_; ultC = -9; paredes(&x_, c->y, &z_); if ((x_ != ax_ || z_ != az_) && !paredeDeFaixa(ax_, c->y, az_, x_ - ax_, z_ - az_)) { bx += x_ - ax_; bz += z_ - az_; } } } } semObjetos = 0;
            if (fabsf(bx - nx) + fabsf(bz - nz) > .02f) { float va = fabsf(c->v), tx = bx - c->x, tz = bz - c->z, fi = (tx * s + tz * co) / (c->v * dt + (c->v < 0 ? -1e-5f : 1e-5f)); if (fi < 0) fi = 0; if (fi > 1) fi = 1; motoLuz(&c->luz, &c->falha, c->r, c->v > 0 ? -s : s, c->v > 0 ? -co : co, va * (1 - fi)); /* de raspao perde pouco; de frente para */
                { /* r87: a forca e a parte da velocidade que ia contra a parede, pela direcao em que ela empurrou. Antes contava so quanto a moto afundou no quadro: batia rapido e as vezes nada acontecia */ float ex_ = bx - nx, ez_ = bz - nz, el_ = sqrtf(ex_ * ex_ + ez_ * ez_) + 1e-6f, vb_ = -(s * c->v * ex_ + co * c->v * ez_) / el_, k_ = vb_ / (va + .01f); if (vb_ > motoForca) motoForca = vb_;
                    if (vb_ > 7.5f && k_ < .75f) { /* de lado: cai para longe da parede e escorrega */ const float n_[2] = {ex_ / el_, ez_ / el_}; float v_[3] = {(s * c->v + n_[0] * vb_) * .7f, 0, (co * c->v + n_[1] * vb_) * .7f}; nikoCai(c, s * c->v, co * c->v, n_, vb_, (int)((vb_ - 5) * 2)); motoTomba(c, v_, n_, vb_); return 1; }
                    if (vb_ > 3.5f && vb_ <= 9 && k_ < .95f) { cambaleia = (ex_ * co - ez_ * s > 0 ? 1 : -1) * (.35f + vb_ * .09f); som("batida", 40 + (int)(vb_ * 5)); } if (k_ >= .75f && vb_ > 9) fi = 0; }
                if (va * (1 - fi) > 9) { /* de frente e rapido: Niko voa por cima do guidao e a moto cai */ float dx_ = s, dz_ = co, y_ = c->y; { float v_[3] = {-s * va * .12f, 0, -co * va * .12f}, n_[2] = {co, -s}; v_[1] = va * .10f; empina_ = va * .22f; motoTomba(c, v_, n_, va * .5f); } motoQuedas++; som("batida", 110); montado = -1; persPoeY(c->x - s * .6f, y_ + .6f, c->z - co * .6f, c->r); jogadorArremessa(dx_, dz_, va / 26, (int)((va - 9) * 1.6f)); return 1; }
                c->v *= .35f + .62f * fi; }
            c->x = bx; c->z = bz; if (g < -1e8f && c->y > -.5f && aguaEm(c->x, c->z) && aguaEm(c->x + s * 4, c->z + co * 4) && aguaEm(c->x + s * 8, c->z + co * 8)) { c->vy -= 14 * dt; c->y += c->vy * dt; } /* caiu do cais */
            { /* r76: contra os carros. De leve so empurra; media balanca e perde velocidade; forte, o Niko cai */
                float v_[3] = {s * c->v + c->q[0], 0, co * c->v + c->q[2]}, v0[2] = {v_[0], v_[2]}, n_[2], f_; if (carroNaMoto(&c->x, c->y, &c->z, c->r, v_, n_, &f_)) { if (f_ > motoForca) motoForca = f_; motoLuz(&c->luz, &c->falha, c->r, n_[0], n_[1], f_);
                    if (f_ > 8) { v_[1] = 0; nikoCai(c, v0[0], v0[1], n_, f_, (int)((f_ - 6) * 2.2f)); motoTomba(c, v_, n_, f_); return 1; }
                    c->v = v_[0] * s + v_[2] * co; { float l_ = v_[0] * co - v_[2] * s; c->q[0] = co * l_; c->q[2] = -s * l_; } if (f_ > 3.5f) { extern int vida; som("batida", (int)(f_ * 9)); c->roll += (n_[0] * co - n_[1] * s > 0 ? 1 : -1) * .07f * f_; if (f_ > 5 && vida > 3) vida -= 2; } }
                if (c->q[0] != 0 || c->q[2] != 0) { float ax_ = c->x + c->q[0] * dt, az_ = c->z + c->q[2] * dt, k_ = expf(-5 * dt); paredes(&ax_, c->y, &az_); c->x = ax_; c->z = az_; c->q[0] *= k_; c->q[2] *= k_; if (c->q[0] * c->q[0] + c->q[2] * c->q[2] < .01f) c->q[0] = c->q[2] = 0; } }
            { /* r85: contra helicoptero e moto parada */ float nx_ = 0, nz_ = 0; int k_, q_; for (k_ = -1; k_ <= 1; k_++) { float ax_ = c->x + s * .7f * k_, az_ = c->z + co * .7f * k_, bx_ = ax_, bz_ = az_, vn_; if (!(q_ = solidosTira(&bx_, c->y, &bz_, .26f, 1.5f, &nx_, &nz_))) continue; c->x += bx_ - ax_; c->z += bz_ - az_; vn_ = -(s * c->v * nx_ + co * c->v * nz_); if (vn_ <= 0) continue; { const float n2[2] = {-nx_, -nz_}, v2[3] = {s * c->v * .5f, 0, co * c->v * .5f}, n3[2] = {nx_, nz_}; if (V[q_ - 1].tipo < BARCO) { if (vn_ > 2) motoTomba(&V[q_ - 1], v2, n2, vn_); } else solidoBate(q_ - 1, -nx_, -nz_, vn_ * .4f, 1); som("batida", vn_ > 9 ? 100 : 30 + (int)(vn_ * 6)); motoLuz(&c->luz, &c->falha, c->r, nx_, nz_, vn_); if (vn_ > 10) { float v3[3] = {s * c->v * .2f, 0, co * c->v * .2f}; nikoCai(c, s * c->v, co * c->v, n3, vn_, (int)((vn_ - 7) * 2)); motoTomba(c, v3, n3, vn_); return 1; } } { float ta_ = 1 - vn_ / (fabsf(c->v) + .1f); c->v *= ta_ < .1f ? .1f : ta_; } } }
            if (cambaleia != 0) { c->roll += cambaleia * dt * 3; cambaleia *= expf(-5 * dt); if (fabsf(cambaleia) < .02f) cambaleia = 0; }
            { /* ladeira, salto e suspensao */
                float ga = chao(c->x + s * EIXO, c->z + co * EIXO, c->y + 1.2f), gb = chao(c->x - s * EIXO, c->z - co * EIXO, c->y + 1.2f), ai = 0; if (ga > -1e8 && gb > -1e8 && fabsf(ga - gb) < 1.6f) ai = atan2f(ga - gb, 2 * EIXO);
                if (g > -1e8) { if (c->y - g > .25f || c->vy > 1.5f) { c->vy -= 10.5f * dt; c->y += c->vy * dt; ai = c->vy * .03f; if (ai > .3f) ai = .3f; if (ai < -.35f) ai = -.35f; if (c->y <= g) { if (c->vy < -3) { som("batida", 40); c->vmola = c->vy * .25f; } c->y = g; c->vy = 0; c->sobe = 0; } }
                    else { float y0 = c->y; c->y += (g - c->y) * (1 - expf(-26 * dt)); float sb = c->v * tanf(c->incl); c->sobe += (sb - c->sobe) * (1 - expf(-10 * dt)); c->vy = 0; if (y0 - g > .10f && c->sobe > 2 && fabsf(c->v) > 9) { c->vy = c->sobe; c->y = y0; } } } /* rampa: sai voando com a velocidade da subida */
                c->incl += (ai - c->incl) * (1 - expf(-9 * dt)); c->vmola += (-c->mola * 160 - c->vmola * 13) * dt; c->mola += c->vmola * dt; if (c->mola < -.09f) c->mola = -.09f; if (c->mola > .05f) c->mola = .05f;
            }
        }
        { float av = fabsf(c->v); c->roll += ((barco ? -lx * .22f : -lx * motoFis(c->tipo)->deita * (freiaM ? .82f : 1)) * av / (av + (barco ? 8 : 6)) * (c->emp > .1f ? .4f : 1) - c->roll) * (1 - expf(-(barco ? 3 : motoFis(c->tipo)->agil * (fabsf(lx) < .1f ? 1.15f : 1) / (1 + av * .012f)) * dt)); /* rapida, a moto pesa mais para deitar (as rodas giram como giroscopio); solta, ela levanta sozinha; freando, levanta um pouco */ } if (barco) { float q_ = c->v * .008f + sinf(quadroN * .06f) * .02f; c->emp += (q_ - c->emp) * (1 - expf(-2 * dt)); }
        sai = (novo & PAD_TRIANGLE) && fabsf(c->v) < (barco ? 6 : 4);
    }
    if (c->tipo < BARCO) c->vira += (lx * .42f / (1 + fabsf(c->v) * .12f) - c->vira) * (1 - expf(-9 * dt)); /* parado vira bastante; correndo, quase nada: ai quem faz a curva e a inclinacao */
    if (c->tipo < BARCO) c->gira = giraRoda(c->gira, &T_[c->tipo], (t & PAD_R1) && fabsf(c->v) > 5 ? 0 : c->v, dt); /* freio de mao trava as rodas */
    if (c->tipo < BARCO) { if (t & PAD_R1) { c->r -= lx * 1.1f * dt * (fabsf(c->v) > 4); c->v *= 1 - .5f * dt; } somVeiculo(2 + c->tipo, fabsf(c->v), bruto & PAD_R2 ? 1 : 0, (t & PAD_R1) && fabsf(c->v) > 5 && c->emp < .1f ? .8f : 0, (bruto & PAD_L3) != 0); motoPerto(1); } else if (c->tipo == BARCO) { somVeiculo(2 + BARCO, fabsf(c->v), bruto & PAD_R2 ? 1 : 0, 0, (bruto & PAD_L3) != 0); somMoto(-1, 0, 0, 1); }
    yaw -= rx * 2.6f * sens * dt;
    if (tCam > .55f) { float d = c->r - yaw, k_ = tCam - .55f > 1 ? 1 : tCam - .55f; yaw += atan2f(sinf(d), cosf(d)) * 3 * k_ * dt; pit += (-.12f - pit) * 1.6f * k_ * dt; }
    if (c->tipo < BARCO && c->y > 1.2f) { float lakeLevel(float, float, float), lakeDepth(float, float, float), l_ = lakeLevel(c->x, c->z, c->y), h_ = l_ - c->y; /* r85: lago */
        if (l_ > -1e8f && h_ > .1f && lakeDepth(c->x, c->z, c->y) > .1f) { c->v *= expf(-(h_ > 1 ? 1 : h_) * 1.6f * dt); if ((quadroN & 7) == 0 && fabsf(c->v) > 1.5f) ondas(c->x + s, c->z + co, 1);
            if (h_ > .8f) { float v_[3] = {s * c->v * .4f, 0, co * c->v * .4f}, n_[2] = {co, -s}; som("agua", 110); ondas(c->x, c->z, 1); montado = -1; persPoeY(c->x + co * 1.1f, c->y, c->z - s * 1.1f, c->r); motoTomba(c, v_, n_, 1.5f); somVeiculo(0, 0, 0, 0, 0); return 0; } } }
    if (c->tipo != BARCO && c->y < .7f && aguaPiso(c->x, c->z, c->y) && aguaEm(c->x + 3, c->z) && aguaEm(c->x - 3, c->z)) { c->funda = .01f; som("agua", 110); ondas(c->x, c->z, 1); ondas(c->x + s, c->z + co, 1); montado = -1; persPoeY(c->x + co * 1.6f, -.5f, c->z - s * 1.6f, c->r); somVeiculo(0, 0, 0, 0, 0); return 0; } /* agua: afunda e o Niko sai nadando */
    px = c->x; py = c->y; pz = c->z; rumo = c->r;
    float cp = cosf(pit);
    cx = px - sinf(yaw) * cp * dist; cy = py + alto - sinf(pit) * dist; cz = pz - cosf(yaw) * cp * dist;
    if (sai) {
        if (c->tipo == BARCO) {
            float d; int k;
            for (d = 3; d < 22; d += 1.5f) for (k = 0; k < 16; k++) {
                float x = c->x + sinf(k * PI / 8) * d, z = c->z + cosf(k * PI / 8) * d, y = chao(x, z, 12);
                if (y > .5f) { persPoeY(x, y, z, k * PI / 8); montado = -1; c->v = 0; return 1; }
            }
            return 1;
        }
        if (!VOA(c->tipo)) { int m_ = montado; c->v = c->roll = c->emp = c->incl = 0; somVeiculo(0, 0, 0, 0, 0); if (montariaDesce(m_)) { montado = -1; return 1; } }
        float off = VOA(c->tipo) ? 2.6f : 1.1f, x = c->x + co * off, z = c->z - s * off, y = chao(x, z, c->y + 2);
        persPoeY(x, y > -1e8 ? y : c->y, z, c->r); montado = -1; c->v = c->roll = c->emp = 0; if (!VOA(c->tipo)) c->incl = 0;
    }
    return 1;
}
/* motoqueiros no transito: motos (vermelha, preta, prata), trilha e scooter pela malha de ruas; em Bohan, choppers do motoclube. Um pedestre senta e pilota */
int ruaComeca(void *e, float x, float z, float dmin, float dmax); int ruaAnda(void *e, float anda, float lado, float *x, float *y, float *z, float *r); Modelo *pedModelo(int i); float telaEscura(void);
#define NMQ 4
static Modelo MQM[4]; static int temMQ; /* MOTQ0: motoqueiro gordo (m_m_gbik_lo_03); 1-3: Angels of Death (m_y_gbik_hi_01, hi_02, gbik02_lo_02) */
/* na partida, antes de a cidade ocupar a memoria: lidos na primeira moto, tres dos quatro nao cabiam mais e as motos andavam sem ninguem ate desligar */
static int mqTex(int i) { int k; Modelo *m = &MQM[i]; if (!m->ncl) return 0; for (k = 0; k < (int)m->ntx; k++) if (tblk[m->tex0 + k] < 0) return 0; return 1; }
void motoqueirosInicia(void) { int i; char a[16]; if (temMQ) return; temMQ = 1; for (i = 0; i < 4; i++) { sprintf(a, "MOTQ%d.DAT", i); if (!modeloLe(&MQM[i], a, "MOTQA.DAT") || !MQM[i].ncl) MQM[i].ncl = 0; MQM[i].semVerso = 1; } }
int motoqueirosProntos(void) { int i, n = 0; for (i = 0; i < 4; i++) n |= mqTex(i) << i; return n; }
static struct { int viva, tipo, ped; struct { int de, no; float u; } e; float x, y, z, r, v, roll, gira; Pose p, p2; int carona; int est, morto, levou, sem, luz, freia; float vira, falha; float q[3], roll2, t, volta[2]; struct { float x, y, z, r, q[3], t; int est, clipe; } corpo[2]; } MQ[NMQ]; static Modelo MQC[4]; /* est: 0 pilotando, 1 no chao, 2 a pe de volta para a moto; volta: sobra do lugar onde caiu, some aos poucos */ /* MQC: o mesmo corpo com os clipes dos pedestres (cair, levantar, andar) */
  int motoqueiroCarona(int k) { return k >= 0 && k < NMQ && MQ[k].viva ? MQ[k].carona : -1; } /* carona: quem vai na garupa (-1 ninguem) */
static int seguraM = -1; int motoqueirosPara; /* teste: parados para a foto */
static int veicMQ(int t) { int k; for (k = 0; k < (int)(sizeof MQ / sizeof *MQ); k++) if (MQ[k].viva && MQ[k].tipo == t) return 1; return 0; }
/* r76: o motoqueiro derrubado. A moto escorrega deitada, o corpo voa; pancada fraca ele levanta e volta para ela, forte fica no chao */
static void mqModelos(void) { static int foi; int i; if (foi) return; foi = 1; for (i = 0; i < 4; i++) { MQC[i] = MQM[i]; if (MQM[i].ncl) modeloAnim(&MQC[i], "PED0A.DAT"); } }
static int mqClipe(int ped, const char *n) { return modeloClipe(&MQC[ped & 3], n); }
int mqQuedas; static int mudo_;
static void mqCai(int k, const float *v, const float *n, float forca) { typeof(MQ[0]) *q = &MQ[k]; int g; float vx = sinf(q->r) * q->v, vz = cosf(q->r) * q->v; if (!q->viva || q->est == 1) { if (q->viva) { memcpy(q->q, v, 12); } return; } if (q->est == 2) { q->est = 1; }
    mqModelos(); mqQuedas++; q->est = 1; q->t = 0; q->morto = forca > 15; memcpy(q->q, v, 12); bikeStart(&MB[k], q->x, q->y, q->z, q->r, q->roll, v, n, forca, 0); q->roll2 = n[0] * cosf(q->r) - n[1] * sinf(q->r) >= 0 ? 1.25f : -1.25f; { float a = q->x - px, b = q->z - pz, d = a * a + b * b; if (d < 40 * 40 && !mudo_) som("batida", (int)(100 * (1 - d / 1600))); }
    for (g = 0; g < (q->carona >= 0 ? 2 : 1); g++) { typeof(q->corpo[0]) *c = &q->corpo[g]; float sx = vx * .55f + n[0] * forca * .5f, sz = vz * .55f + n[1] * forca * .5f, m = sqrtf(sx * sx + sz * sz); static const char *K_[4] = {"cai", "cai_t", "cai_e", "cai_d"}; if (m > 15) { sx *= 15 / m; sz *= 15 / m; }
        c->x = q->x - sinf(q->r) * (g ? .7f : .1f) + n[0] * .4f; c->z = q->z - cosf(q->r) * (g ? .7f : .1f) + n[1] * .4f; c->y = q->y + .5f; c->r = q->r; c->q[0] = sx * (g ? .85f : 1); c->q[2] = sz * (g ? .85f : 1); c->q[1] = 1.2f + forca * .2f + v[1] * .4f; if (c->q[1] > 7) c->q[1] = 7; c->t = 0; c->est = 0; c->clipe = mqClipe(g ? q->carona : q->ped, K_[quedaDe(c->r, -sx, -sz)]); (g ? &q->p2 : &q->p)->clipe = -1; }
    if (q->morto) { void socorroChama(int, float, float); socorroChama(0, q->x, q->z); } }
static void mqChao(int k, float dt) { typeof(MQ[0]) *q = &MQ[k]; int g, n = q->carona >= 0 ? 2 : 1, prontos = 0; float n_[2], f; q->t += dt; q->v = 0;
    if (q->sem) { q->x = q->corpo[0].x; q->z = q->corpo[0].z; } else if (q->est == 1) { if (carroNaMoto(&q->x, q->y, &q->z, q->r, q->q, n_, &f) && f > 1.5f) { const float dv[3] = {q->q[0] - MB[k].v[0], f * .1f, q->q[2] - MB[k].v[2]}; MB[k].p[0] = q->x; MB[k].p[2] = q->z; bikePush(&MB[k], dv, -.1f); } bikeStep(&MB[k], dt); bikePose(&MB[k], &q->x, &q->y, &q->z, &q->r, &q->roll); memcpy(q->q, MB[k].v, 12); }
    for (g = 0; g < n; g++) { typeof(q->corpo[0]) *c = &q->corpo[g]; int ped = (g ? q->carona : q->ped) & 3; Pose *p = g ? &q->p2 : &q->p; const Modelo *m = &MQC[ped]; c->t += dt;
        if (c->est == 0) { int ar = voa(&c->x, &c->y, &c->z, c->q, dt); if (ar && c->t > 1.5f) c->t = 1.5f; if (c->t > 4.5f + g * .7f && !q->morto) { float a, b, s = sinf(c->r), o = cosf(c->r); modeloRaiz(m, c->clipe, &a, &b); c->x += s * b - o * a; c->z += o * b + s * a; p->temPose = 0; c->est = 1; c->t = 0; c->clipe = mqClipe(ped, "levanta"); } }
        else if (c->est == 1) { if (c->t > m->cl[c->clipe].dur) { c->est = 2; c->t = 0; } }
        else if (q->sem) { /* roubado: levanta e vai embora correndo */ float a = c->x - px, b = c->z - pz, al = atan2f(a, b), nx, nz, y; int cl_ = mqClipe(ped, "run"), corre = cl_ > 0; c->r += atan2f(sinf(al - c->r), cosf(al - c->r)) * (1 - expf(-4 * dt)); nx = c->x + sinf(c->r) * (corre ? 4 : 1.5f) * dt; nz = c->z + cosf(c->r) * (corre ? 4 : 1.5f) * dt; paredes(&nx, c->y, &nz); carrosEmpurra(&nx, c->y, &nz); c->x = nx; c->z = nz; c->clipe = corre ? cl_ : mqClipe(ped, "walk"); if ((y = chao(c->x, c->z, c->y + .8f)) > -1e8f) c->y += (y - c->y) * .4f; if (!g && (a * a + b * b > 45 * 45 || (q->t > 20 && a * a + b * b > 900))) q->viva = 0; }
        else { float a = q->x - sinf(q->r) * .7f * g - c->x, b = q->z - cosf(q->r) * .7f * g - c->z, d = sqrtf(a * a + b * b), y; if (d > .9f && c->t < 14) { float al = atan2f(a, b), nx, nz; c->r += atan2f(sinf(al - c->r), cosf(al - c->r)) * (1 - expf(-7 * dt)); nx = c->x + sinf(c->r) * 1.5f * dt; nz = c->z + cosf(c->r) * 1.5f * dt; paredes(&nx, c->y, &nz); carrosEmpurra(&nx, c->y, &nz); c->x = nx; c->z = nz; c->clipe = mqClipe(ped, "walk"); if ((y = chao(c->x, c->z, c->y + .8f)) > -1e8f) c->y += (y - c->y) * .4f; } else { prontos++; c->clipe = mqClipe(ped, "idle"); } } }
    if (prontos == n && !q->sem) { float x = q->x, y, z = q->z, r = q->r; q->est = 2; q->roll -= q->roll * (1 - expf(-4 * dt)); if (fabsf(q->roll) < .06f) { /* moto em pe: monta e segue; a sobra ate a faixa some andando */ if (!ruaAnda(&q->e, 0, 1.5f, &x, &y, &z, &r)) { q->viva = 0; return; } q->volta[0] = q->x - x; q->volta[1] = q->z - z; if (fabsf(q->volta[0]) + fabsf(q->volta[1]) > 25) { q->viva = 0; return; } q->est = 0; q->roll = 0; q->v = 0; q->p.clipe = q->p2.clipe = -1; } }
    if (q->t > 45 && (q->x - px) * (q->x - px) + (q->z - pz) * (q->z - pz) > 35 * 35) q->viva = 0; }
int motoqueiroDado(int k, float *o) { typeof(MQ[0]) *q = &MQ[k]; if (!q->viva) return -1; if (o) { o[0] = q->corpo[0].x; o[1] = q->corpo[0].y; o[2] = q->corpo[0].z; o[3] = q->roll; o[4] = q->morto; o[5] = q->corpo[0].est; } return q->est; }
static void motoqueiros(float dt) {
    static float tNovo; int k; extern int interior; if (interior || motoqueirosPara) return; motoqueirosInicia(); tNovo -= dt;
    for (k = 0; k < NMQ; k++) {
        typeof(MQ[0]) *q = &MQ[k];
        if (!q->viva) {
            if (tNovo > 0) continue; tNovo = 2.5f; if (!ruaComeca(&q->e, px, pz, 55, 95)) continue;
            int bohan = px > 560 && pz < -500; static const s8 R_[8] = {MOTO, MOTO_NRG, MOTO_PRETA, SCOOTER, MOTO_BOBBER, MOTO_PRATA, TRILHA, MOTO_NRG}, B_[5] = {CHOPPER, MOTO_ZOMBIE, MOTO_HEXER, MOTO_BOBBER, MOTO_PRETA};
            q->est = 0; q->sem = q->luz = q->freia = 0; q->falha = q->vira = 0; q->volta[0] = q->volta[1] = 0; q->tipo = bohan ? B_[(k + segundos) % 5] : R_[(k * 3 + segundos) % 8]; if (!veicTem(q->tipo)) q->tipo = bohan ? CHOPPER : MOTO; /* a nova ainda vem do disco: pedido feito */ if (q->tipo >= n_) continue;
            q->ped = bohan ? (k == 0 ? 0 : 1 + (k + segundos) % 3) : ((k + segundos) % 4); { int t_; for (t_ = 0; t_ < 4 && !mqTex(q->ped); t_++) q->ped = (q->ped + 1) & 3; if (t_ == 4) continue; } /* sem ninguem para pilotar, a moto nao aparece */ q->v = q->tipo == SCOOTER ? 7.5f : 10.5f; q->r = 0; q->roll = 0; memset(&q->p, 0, sizeof q->p); q->p.sobre = -1; q->p.mistura = 1;
            if (!ruaAnda(&q->e, 0, 1.5f, &q->x, &q->y, &q->z, &q->r)) continue; q->viva = 1; { static int vezC; int a = (q->ped + 1 + vezC % 3) & 3; q->carona = vezC++ % 3 == 0 && a != q->ped && mqTex(a) ? a : -1; memset(&q->p2, 0, sizeof q->p2); q->p2.sobre = -1; q->p2.mistura = 1; } continue;
        }
        float dx = q->x - px, dz = q->z - pz; if (dx * dx + dz * dz > 120 * 120) { q->viva = 0; continue; } if (k == seguraM) { q->v = 0; q->freia = 1; continue; }
        if (q->est) { mqChao(k, dt); continue; }
        float s_ = sinf(q->r), c_ = cosf(q->r), f_ = -dx * s_ - dz * c_, l_ = fabsf(-dx * c_ + dz * s_), alvo = q->tipo == SCOOTER ? 7.5f : 10.5f; if (f_ > 0 && f_ < 7 && l_ < 1.6f) alvo = 0; /* nao atropela quem esta na frente */ { float w_ = carroNaFrente(q->x, q->y, q->z, q->r, 3 + q->v * .55f); if (w_ < alvo) alvo = w_ * .9f; } /* r76: freia atras dos carros */
        q->freia = alvo < q->v - .8f || q->v < .5f; q->v += (alvo - q->v) * (1 - expf(-3 * dt)); float r0 = q->r; q->gira = giraRoda(q->gira, &T_[q->tipo], q->v, dt);
        if (!ruaAnda(&q->e, q->v * dt, 1.5f, &q->x, &q->y, &q->z, &q->r)) { q->viva = 0; continue; } if (q->volta[0] != 0 || q->volta[1] != 0) { float k_ = expf(-1.2f * dt); q->volta[0] *= k_; q->volta[1] *= k_; if (fabsf(q->volta[0]) + fabsf(q->volta[1]) < .02f) q->volta[0] = q->volta[1] = 0; q->x += q->volta[0]; q->z += q->volta[1]; }
        { float v_[3] = {sinf(q->r) * q->v, 0, cosf(q->r) * q->v}, n_[2], f2, x_ = q->x, z_ = q->z; if (carroNaMoto(&x_, q->y, &z_, q->r, v_, n_, &f2)) { motoLuz(&q->luz, &q->falha, q->r, n_[0], n_[1], f2); if (f2 > 6.5f) { q->x = x_; q->z = z_; v_[1] = f2 > 9 ? (f2 - 9) * .22f : 0; if (v_[1] > 5) v_[1] = 5; mqCai(k, v_, n_, f2); continue; } if (f2 > 1) { q->v = v_[0] * sinf(q->r) + v_[2] * cosf(q->r); if (q->v < 0) q->v = 0; q->roll += .05f * f2; } q->volta[0] += x_ - q->x; q->volta[1] += z_ - q->z; q->x = x_; q->z = z_; } }
        { float g = chao(q->x, q->z, q->y + 2); if (g > -1e8f && fabsf(g - q->y) < 2.5f) q->y = g; }
        float gira = atan2f(sinf(q->r - r0), cosf(q->r - r0)) / (dt > 1e-4f ? dt : 1e-4f); { float a_ = atanf(-1.5f * gira / (q->v > 2.5f ? q->v : 2.5f)); a_ = a_ > .4f ? .4f : a_ < -.4f ? -.4f : a_; q->vira += (a_ - q->vira) * (1 - expf(-6 * dt)); } /* o guidao acompanha a curva */ q->roll += (-gira * q->v * .06f - q->roll) * (1 - expf(-4 * dt)); if (q->roll > .45f) q->roll = .45f; if (q->roll < -.45f) q->roll = -.45f;
    }
}
int motoqueiroPos(int k, float *x, float *y, float *z, float *r) { if (k < 0 || k >= NMQ || !MQ[k].viva || MQ[k].sem) return -1; *x = MQ[k].x; *y = MQ[k].y; *z = MQ[k].z; *r = MQ[k].r; return MQ[k].tipo; } /* teste */
void motoqueiroFreia(int k) { MQ[k].v = 0; } /* teste */
/* r77: Triangulo ao lado de um motoqueiro parado ou devagar: Niko o empurra para o outro lado, a moto fica em pe e ele monta */
int motoRoubos;
int motoSegura(int k, float *x, float *y, float *z, float *r) { typeof(MQ[0]) *q; if (k < 0 || k >= NMQ) return -1; q = &MQ[k]; if (!q->viva || q->est || q->sem) return -1; seguraM = k; q->v = 0; *x = q->x; *y = q->y; *z = q->z; *r = q->r; return q->tipo; } void motoLibera(void) { seguraM = -1; }
static int motoRouba(void) { int k, i; float x, z; for (k = 0; k < NMQ; k++) { typeof(MQ[0]) *a = &MQ[k]; if (!a->viva || a->est || a->sem || a->v > 5 || fabsf(a->y - py) > 1.5f) continue; x = a->x - px; z = a->z - pz; if (x * x + z * z < 2.6f * 2.6f) for (i = 0; i < NV; i++) if (V[i].tipo == a->tipo && i != montado && (!V[i].achou || (V[i].x - px) * (V[i].x - px) + (V[i].z - pz) * (V[i].z - pz) > 25 * 25)) return k; } return -1; }
int motoDerruba(int k) {
    int i, m = -1; float md = 25 * 25, x, z; Veic *c; typeof(MQ[0]) *q = &MQ[k];
    for (i = 0; i < NV; i++) if (V[i].tipo == q->tipo && i != montado && !bound_[i]) { float d; x = V[i].x - px; z = V[i].z - pz; d = V[i].achou ? x * x + z * z : 1e12f; if (d > md) { md = d; m = i; } } if (m < 0) return -1; /* a moto parada mais longe do mesmo tipo passa a ser esta */
    c = &V[m]; torrada[m] = 0; c->x = q->x; c->y = q->y; c->z = q->z; c->r = q->r; c->achou = 1; c->v = c->vy = c->roll = c->emp = c->incl = c->lado = c->vr = c->mola = c->vmola = c->solta = c->tomb = 0; c->caida = 0; c->funda = 0; c->q[0] = c->q[1] = c->q[2] = 0; c->luz = q->luz; c->falha = 0; c->vira = q->vira; c->gira = q->gira;
    { float l_ = cosf(q->r) * (px - q->x) - sinf(q->r) * (pz - q->z) >= 0 ? 1 : -1, n[2] = {-cosf(q->r) * l_, sinf(q->r) * l_}, v[3] = {0, 0, 0}; int g; mudo_ = 1; q->v = 0; mqCai(k, v, n, 3.4f); mudo_ = 0; q->sem = 1; q->morto = 0; for (g = 0; g < 2; g++) { typeof(q->corpo[0]) *b = &q->corpo[g]; b->q[0] = n[0] * 2.4f; b->q[2] = n[1] * 2.4f; b->q[1] = 1.0f; b->x -= n[0] * .1f; b->z -= n[1] * .1f; } som("soco", 60); motoRoubos++; } return m;
}
static void motoqueirosDesenha(void) {
    int k;
    for (k = 0; k < NMQ; k++) {
        typeof(MQ[0]) *q = &MQ[k]; if (!q->viva) continue; Tipo *tp = &T_[q->tipo]; if (tp->nv > 6144 || !tp->nt) continue;
        float W0 = M[2][0] * q->x + M[2][1] * q->y + M[2][2] * q->z + M[2][3], X0 = M[0][0] * q->x + M[0][1] * q->y + M[0][2] * q->z + M[0][3];
        if (W0 < -5 || W0 > 88 || (W0 > 8 && fabsf(X0) > (LARG / 2) * W0 + 1800)) continue;
        float sh = sinf(q->r), co = cosf(q->r), L[12]; if (q->est == 1 && !q->sem && MB[k].on) bikeMatrix(&MB[k], L, tp->solo); else matriz(L, tp, q->x, q->y, q->z, q->r, q->roll, 0, 0);
        if (!q->sem) { extern float viraTeste; int esc_ = ((noite && !luzDia) || chuva > .5f); viraV = q->vira; lampadasMoto(tp, q->est && q->falha <= 0 ? 0 : estadoLuz(q->luz, q->falha, esc_ && !q->est, q->freia && !q->est, q->est ? 0 : q->vira)); desenhaV(L, tp, q->gira); if (q->falha > 0) q->falha -= dtQuadro; if (!q->est || q->falha > 0) luzesMoto(L, tp, q->vira, q->luz, q->falha, esc_ && !q->est, q->freia && !q->est, W0 < 40 ? 1 : 0); }
        Modelo *m = &MQM[q->ped & 3]; if (!m->ncl) continue;
        if (q->est) { int g; for (g = 0; g < (q->carona >= 0 ? 2 : 1); g++) { typeof(q->corpo[0]) *c = &q->corpo[g]; Pose *p = g ? &q->p2 : &q->p; Modelo *w = &MQC[(g ? q->carona : q->ped) & 3]; if (!w->ncl) continue; poseLimpa(p); poseToca(p, c->clipe, dtQuadro, c->est == 2, w); modeloPose(w, p); modeloDesenha(w, p, c->x, c->y, c->z, c->r); } continue; }
        { char n_[16]; int c, g; for (g = 0; g < 2; g++) { Pose *p = g ? &q->p2 : &q->p; if (g) { if (q->carona < 0 || W0 > 60) break; m = &MQM[q->carona & 3]; if (!m->ncl) break; }
          sprintf(n_, g ? "garupa_%s" : "moto_%s", motoClasse(q->tipo)); c = modeloClipe(m, n_); if (g && !c) break; poseToca(p, c, dtQuadro, 1, m); poseLimpa(p); if (!g) maosNoGuidao(p, q->tipo, q->vira); modeloPose(m, p);
          basePiloto(L, tp, q->tipo, g); modeloBase = baseP; modeloDesenha(m, p, q->x, q->y, q->z, q->r); modeloBase = 0; } }
    }
}
/* cais do sul: heliponto pintado, quiosque e quem vende o passeio */
static void quiosque(void) {
    float dx = QX - px, dz = QZ - pz, d2 = dx * dx + dz * dz, L[12]; int k; if (d2 > 120 * 120) { qY = -1e9f; return; } if (qY < -1e8f) { if (quadroN % 20) return; qY = chao(QX, QZ, 8); if (qY < -1e8f) return; }
    { float W = M[2][0] * QX + M[2][1] * qY + M[2][2] * QZ + M[2][3]; if (W < -16) return; }
    fComeca(); fDisco(0, 0, .05f, 5.4f, 5.9f, 24, F_BRANCO); fCaixa(-1.7f, -2.2f, .03f, -1.1f, 2.2f, .06f, F_BRANCO); fCaixa(1.1f, -2.2f, .03f, 1.7f, 2.2f, .06f, F_BRANCO); fCaixa(-1.1f, -.3f, .03f, 1.1f, .3f, .06f, F_BRANCO);
    fMatriz(L, -12, chaoPasso(-12, QZ, 8), QZ, 0); if (L[7] > -1e8f) fMostra(L); if (d2 > 90 * 90) return;
    /* quiosque: a frente (y+) olha o heliponto, a oeste */
    fComeca(); fCaixa(-1.3f, -1, 0, 1.3f, 1, 1.05f, F_MARINHO); fCaixa(-1.4f, .95f, 1.05f, 1.4f, 1.3f, 1.13f, F_CREME); fCaixa(-1.3f, -1, 1.05f, 1.3f, -.9f, 2.5f, F_CREME);
    for (k = -1; k <= 1; k += 2) { fCaixa(k * 1.25f - .05f, -1, 1.05f, k * 1.25f + .05f, 1, 2.5f, F_CREME); }
    fCaixa(-1.55f, -1.2f, 2.5f, 1.55f, 1.2f, 2.62f, F_CLARO); for (k = 0; k < 8; k++) { float a[3] = {-1.55f + k * .3875f, 1.2f, 2.6f}, b[3] = {a[0] + .3875f, 1.2f, 2.6f}, c[3] = {b[0], 2.0f, 2.2f}, d[3] = {a[0], 2.0f, 2.2f}; fPlaca(a, b, c, d, k & 1 ? F_BRANCO : F_AZUL, 1.05f); }
    fCaixa(-1.1f, -.1f, 2.7f, 1.1f, .05f, 3.3f, F_LARANJA); fCaixa(-.75f, .05f, 2.95f, .75f, .1f, 3.05f, F_BRANCO); fCaixa(-.1f, .05f, 2.8f, .1f, .1f, 3.2f, F_BRANCO); /* placa: um helicoptero estilizado */
    fMatriz(L, QX, qY, QZ, -PI / 2); fMostra(L);
    { void funcionarioSolta(int); static int had; if (d2 < 90 * 90) had = 1; else if (had && d2 > 120 * 120) { had = 0; funcionarioSolta(6); } }
    if (d2 < 90 * 90) { int c_[3]; Modelo *funcionario(int, int *), *m = funcionario(6, c_); if (d2 > 45 * 45) m = 0; static Pose s; if (m) { s.sobre = -1; poseToca(&s, c_[segundos % 11 < 4 ? 1 : 0], dtQuadro, 1, m); modeloPose(m, &s); modeloDesenha(m, &s, QX + .1f, qY, QZ, -PI / 2); } }
}
static void rotor(const float *L, const Tipo *t, float vel); static void anniDesenha(void);
void veiculosDesenha(void) {
    anniDesenha();
    { void bocasDesenha(void); bocasDesenha(); } quiosque();
    int i; veicAnda(dtQuadro); if (!interior && !pausado) motosSoltas(dtQuadro); /* r85: com o Niko caido ninguem chamava: a moto ficava parada em pe */ motoqueiros(dtQuadro); motoqueirosDesenha();
    for (i = 0; i < NV; i++) {
        Veic *c = &V[i]; if (!c->achou || c->tipo >= n_) continue;
        Tipo *tp = &T_[c->tipo]; if (tp->nv > 6144 || !tp->nt) continue;
        float W0 = M[2][0] * c->x + M[2][1] * c->y + M[2][2] * c->z + M[2][3], X0 = M[0][0] * c->x + M[0][1] * c->y + M[0][2] * c->z + M[0][3];
        if (W0 < -5 || W0 > 110 || (W0 > 8 && fabsf(X0) > (LARG / 2) * W0 + 1800)) continue;
        float L[12]; if (VOA(c->tipo)) { matriz(L, tp, c->x, c->y, c->z, c->r, c->roll, c->emp, 0); } else matrizDe(L, c);
        if (c->tipo < BARCO) { static const float CX[1][5] = {{.16f, -.95f, 1.0f, .03f, .95f}}; float l_[12]; matriz(l_, tp, c->x, c->y, c->z, c->r, 0, c->incl, 0); /* a sombra fica no chao: nao empina nem deita com a moto */ l_[3] = c->x; l_[7] = c->y; l_[11] = c->z; if (sombraRedonda) { sombraMancha(l_, .34f, 1.12f, 1.12f, 1 - c->emp * .5f); } else sombraCaixas(l_, CX, 1); }
        luzFator = torrada[i] ? .13f : 1; viraV = c->tipo < BARCO ? c->vira + (i == montado ? viraTeste : 0) : 0; if (c->tipo < BARCO) lampadasMoto(tp, i == montado && !torrada[i] ? estadoLuz(c->luz, c->falha, (noite && !luzDia) || chuva > .5f, freiaM, 0) : 0); desenhaV(L, tp, c->gira); luzFator = 1;
        if (c->tipo < BARCO && !torrada[i]) { if (c->falha > 0) c->falha -= dtQuadro; if (i == montado) luzesMoto(L, tp, c->vira + viraTeste, c->luz, c->falha, (noite && !luzDia) || chuva > .5f, freiaM, 2); }
        if (VOA(c->tipo)) rotor(L, tp, c->helice);
    }
}
static void rotor(const float *L, const Tipo *t, float vel) {
    const int an_ = t == &T_[ANNI]; const float alt = (an_ ? 2.95f : 2.73f) + .02f, R_ = an_ ? 6.3f : 5.1f; if (!t->nvC || t->nvC >= t->nv) return;
    { /* as pas do modelo: as de cima giram no eixo vertical, as da cauda no eixo de lado */ const float C_[2][3] = {{0, an_ ? 0 : .01f, an_ ? 2.95f : 2.73f}, {an_ ? .34f : -.33f, an_ ? -9.97f : -7.45f, an_ ? 2.9f : 1.44f}}; int w, k; for (w = 0; w < 2; w++) { const float a = w ? giraH * 1.3f : giraH, c = cosf(a), s = sinf(a); float G[12]; for (k = 0; k < 3; k++) { const float *l = L + k * 4, *o = C_[w]; if (!w) { G[k * 4] = l[0] * c - l[1] * s; G[k * 4 + 1] = l[0] * s + l[1] * c; G[k * 4 + 2] = l[2]; } else { G[k * 4] = l[0]; G[k * 4 + 1] = l[1] * c - l[2] * s; G[k * 4 + 2] = l[1] * s + l[2] * c; } G[k * 4 + 3] = l[3] + l[0] * o[0] + l[1] * o[1] + l[2] * o[2] - G[k * 4] * o[0] - G[k * 4 + 1] * o[1] - G[k * 4 + 2] * o[2]; }
        projeta(G, t->v + t->nvC * 6, 6, t->nv - t->nvC, 1); if (!w) triTela(t->tex0, 16, t->t + t->ntC * 4, -3); else triTela(t->tex0, t->nt - t->ntC - 16, t->t + (t->ntC + 16) * 4, -3); } }
    if (vel > .25f) { {
            int k; (void)0; /* a helice acompanha a inclinacao da cabine */
            cabe(32); ad(3 + 4 * 4); REG(0x00, 4 | (1 << 6)); REG(0x01, 0x3f80000000181818ull | (u64)(u32)(vel * 58) << 24);
            for (k = 0; k < 4; k++) {
                float an = giraH + k * PI / 2, vx[4], vz[4]; int e;
                const float b_ = .42f * vel; /* rastro atras da pa */ vx[0] = sinf(an) * .4f; vz[0] = cosf(an) * .4f; vx[1] = sinf(an - b_) * .4f; vz[1] = cosf(an - b_) * .4f; vx[2] = sinf(an) * R_; vz[2] = cosf(an) * R_; vx[3] = sinf(an - b_) * R_; vz[3] = cosf(an - b_) * R_;
                for (e = 0; e < 4; e++) {
                    float x = L[0] * vx[e] + L[1] * vz[e] + L[2] * alt + L[3], y = L[4] * vx[e] + L[5] * vz[e] + L[6] * alt + L[7], z = L[8] * vx[e] + L[9] * vz[e] + L[10] * alt + L[11];
                    float X = M[0][0] * x + M[0][1] * y + M[0][2] * z + M[0][3], Y = M[1][0] * x + M[1][1] * y + M[1][2] * z + M[1][3], W = M[2][0] * x + M[2][1] * y + M[2][2] * z + M[2][3];
                    int fora = W < PERTO || fabsf(X / W) > GUARDA || fabsf(Y / W) > GUARDA; if (W < PERTO) W = PERTO;
                    u64 zz = (u64)(u32)(16000000.0f * PERTO / W) << 32, pos_ = (u64)(u16)((2048 + (fora ? 0 : X / W)) * 16) | (u64)(u16)((2048 + (fora ? 0 : Y / W)) * 16) << 16 | zz;
                    REG(e < 2 || fora ? 0x0D : 0x05, pos_);
                }
            }
            REG(0x00, 3 | (1 << 3) | (1 << 4));
        }
    }
}
/* perto de um heliponto? carro estacionado nao nasce ali (nascia por dentro do helicoptero do passeio) */
int heliponto(float x, float z) { int i; for (i = 0; i < NV; i++) if (VOA(V[i].tipo) && (V[i].ax - x) * (V[i].ax - x) + (V[i].az - z) * (V[i].az - z) < 13 * 13) return 1; return 0; }
void veiculoMuda(int i, float x, float y, float z) { V[i].x = x; V[i].y = y; V[i].z = z; } /* so no teste */
void veiculoTeste(int i, float *x, float *y, float *z) { *x = V[i].achou ? V[i].x : V[i].ax; *y = V[i].achou ? V[i].y : -999; *z = V[i].achou ? V[i].z : V[i].az; }
/* som do motoqueiro mais perto; com o Niko na moto, os outros usam o motor que ja esta na memoria */
static void motoPerto(int nossa) { void somMoto(int, float, float, int); int k, m = -1; float md = 38 * 38; for (k = 0; k < NMQ; k++) if (MQ[k].viva) { float a = MQ[k].x - px, b = MQ[k].z - pz; a = a * a + b * b; if (a < md) { md = a; m = k; } } if (m < 0 || interior) somMoto(-1, 0, 0, 1); else somMoto(MQ[m].tipo, sqrtf(md), MQ[m].v, nossa); }
void veiculoEstado(float *q) { if (montado < 0) { q[0] = -99; return; } Veic *c = &V[montado]; q[0] = c->v; q[1] = c->emp; q[2] = c->incl; q[3] = c->roll; q[4] = c->vy; q[5] = c->helice; } /* teste */

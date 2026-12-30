/* bancas de jornal (r74): Triangulo compra uma lata. O Niko abre a geladeira, abaixa, pega e paga (amb@kiosk, CUSTOMER_JUICE); depois bebe. Porta e lugares do magvendor.sco, em BANCA.DAT */
#include "../character/model.h"
typedef struct { float px, py, pz, r, cx, cz, vx, vz, ox, oy, oz, inteira; } Banca;
extern int dinheiro, vida, arma; void cameraFixa(float, float, float, float, float); void lataMao(const Pose *, const Modelo *, float, float, float, float); void gestoBebe(void); int temVendedor(void); void vendedorPoe(float, float, float, float, float); void avisoTela(const char *, float);
static Banca *bk; static int nb_, tentou, qual = -1, pediu; static float *vt; static u16 *tr; static int nv_, nt_, ntx_, tex_[4]; static float tB, durB = 9.03f, yawA; static u16 tl[4][160][4]; static int ntl[4];
/* a banca inteira (BANCAM.DAT, formato das salas): a do mapa chega estragada. So na memoria com o jogador por perto */
void malhaObjeto(u8 *, int, float, const float *); static u8 *dM, *mM; static int npM, tnM, t0M = -1; static float y0M;
static void malhaPega(void) {
    u32 *cab, j; u8 *p; if (dM || !(dM = leTudo("BANCAM.DAT"))) return; cab = (u32 *)dM; p = dM + 32; tnM = cab[7]; if (t0M < 0) { t0M = texNovo(); for (j = 1; j < (u32)tnM; j++) texNovo(); }
    for (j = 0; j < (u32)tnM; j++) { TexD *x = (TexD *)p; x->id = t0M + j; p += texPega(x); manda(); }
    { u32 *c_ = (u32 *)p; Parte *q; npM = c_[1]; y0M = ((float *)c_)[3]; mM = p + 32; q = (Parte *)mM; for (j = 0; j < (u32)npM; j++) q[j].tex += t0M; }
}
static void malhaLarga(void) { u8 *p; int j; if (!dM) return; espera(); p = dM + 32; for (j = 0; j < tnM; j++) { TexD *x = (TexD *)p; texSolta(x->id); p += (sizeof(TexD) + x->w * x->h / 2 + 15) & ~15; } free(dM); dM = mM = 0; }
static void abre_(void) {
    u8 *d; u32 *c; int i; if (tentou) return; tentou = 1; if (!(d = leTudo("BANCA.DAT"))) return; c = (u32 *)d; nb_ = c[0]; nv_ = c[1]; nt_ = c[2]; ntx_ = c[3]; bk = (Banca *)(d + 16); vt = (float *)(bk + nb_); tr = (u16 *)(vt + nv_ * 6);
    for (i = 0; i < nt_; i++) { int k = tr[i * 4 + 3] & 3; if (ntl[k] < 160) { memcpy(tl[k][ntl[k]], &tr[i * 4], 6); tl[k][ntl[k]++][3] = 0; } }
    d = (u8 *)(((u32)(tr + nt_ * 4) + 15) & ~15u); for (i = 0; i < ntx_ && i < 4; i++) { TexD *t = (TexD *)d; t->id = tex_[i] = texNovo(); d += texPega(t); manda(); espera(); }
}
int bancaTotal(void) { abre_(); return nb_; }
void bancaPos(int i, float *x, float *y, float *z, float *r) { *x = bk[i].cx; *y = bk[i].py; *z = bk[i].cz; *r = bk[i].r + PI; } /* teste */
extern int bancaSem;
static int perto(void) { int i; if (interior || dirigindo >= 0) return -1; abre_(); for (i = 0; i < nb_; i++) { float a = bk[i].cx - px, b = bk[i].cz - pz; if (a * a + b * b < 1.9f * 1.9f && fabsf(bk[i].py - .3f - py) < 2.5f) return i; } return -1; }
int bancaDiz[4], bancaSem = 0; /* teste: 1 sem a banca inteira, 2 sem a porta, 4 sem o vendedor, 16.. so uma parte */
int bancaAtiva(void) { return qual >= 0; }
int bancaNiko(float *r, float *t) { if (qual < 0) return 0; *r = bk[qual].r + PI; *t = tB; return 1; }
/* 1 enquanto a compra corre: os controles ficam com ela */
int bancaAnda(float dt, u16 novo, int livre, float dur) {
    int i; if (dur > 1) durB = dur; if (novo & PAD_TRIANGLE) { bancaDiz[0]++; bancaDiz[1] = livre; bancaDiz[2] = perto(); }
    if (qual < 0) {
        if (!livre || !(novo & PAD_TRIANGLE) || (i = perto()) < 0) return 0;
        if (dinheiro < 1) { avisoTela("Not enough money", 2.5f); som("menu_erro", 80); return 1; }
        qual = i; tB = 0; pediu = 0; arma = 0; yawA = yaw; return 1;
    }
    tB += dt; { float k = 1 - expf(-9 * dt); px += (bk[qual].cx - px) * k; pz += (bk[qual].cz - pz) * k; }
    if (!pediu && tB > 6.9f) { pediu = 1; dinheiro -= 1; vida += 20; if (vida > 100) vida = 100; avisoTela("Cold drink: +20 health", 3); som("dinheiro", 70); }
    if (tB >= durB - .05f || vida <= 0) { if (!pediu && vida > 0) dinheiro -= 1; { const Banca *b = &bk[qual]; px = b->cx + sinf(b->r) * .7f; pz = b->cz + cosf(b->r) * .7f; } qual = -1; yaw = yawA; /* um passo para tras: fora da caixa da banca */ if (vida > 0) gestoBebe(); return 0; }
    return 1;
}
void bancaCamera(void) { /* de lado, por cima do ombro, vendo a geladeira e a mao */
    const Banca *b; float s, c, ox, oy, oz, ax, az, d; if (qual < 0) return; b = &bk[qual]; s = sinf(b->r); c = cosf(b->r); /* direita (c, -s); fundo (-s, -c) */
    ox = b->cx + c * 1.15f + s * 2.15f; oz = b->cz - s * 1.15f + c * 2.15f; oy = b->py + .95f - .25f * (tB > 2.6f && tB < 5.6f); ax = b->cx - c * .75f; az = b->cz + s * .75f; d = sqrtf((ax - ox) * (ax - ox) + (az - oz) * (az - oz));
    cameraFixa(ox, oy, oz, atan2f(ax - ox, az - oz), atan2f(b->py - .05f - oy, d));
}
static float suave(float a, float b) { float t = (tB - a) / (b - a); return t < 0 ? 0 : t > 1 ? 1 : t * t * (3 - 2 * t); }
void bancaDesenha(const Pose *s, const Modelo *m, float x, float y, float z, float r, float dt) {
    int i, k; float md = 1e18f; abre_(); for (i = 0; i < nb_; i++) if (bk[i].inteira) { float a = bk[i].ox - px, b = bk[i].oz - pz; a = a * a + b * b; if (a < md) md = a; } if (interior || md > 150 * 150) { malhaLarga(); if (interior) return; } else if (md < 130 * 130) malhaPega();
    if (mM && !(bancaSem & 1)) for (i = 0; i < nb_; i++) if (bk[i].inteira) { const Banca *b = &bk[i]; float dx = b->ox - cx, dz = b->oz - cz, c_ = cosf(b->r), s_ = sinf(b->r); if (dx * dx + dz * dz < 130 * 130) { float W[12] = {c_, 0, s_, b->ox, 0, 1, 0, b->oy, -s_, 0, c_, b->oz}; malhaObjeto(mM, npM, y0M, W); } }
    for (i = 0; i < nb_; i++) {
        const Banca *b = &bk[i]; float dx = b->px - cx, dz = b->pz - cz, a, s_, c_; if (dx * dx + dz * dz > 40 * 40) continue;
        a = b->r; if (i == qual) a -= 1.38f * suave(1.15f, 2.0f) * (1 - suave(5.6f, 6.35f)); s_ = sinf(a); c_ = cosf(a);
        { float L[12] = {c_, -s_, 0, b->px, 0, 0, 1, b->py, -s_, -c_, 0, b->pz}; luzFator = 1; projeta(L, vt, 6, nv_, 1); for (k = 0; k < ntx_ && k < 4 && !(bancaSem & 2); k++) if (ntl[k]) triTela(tex_[k], ntl[k], tl[k][0], -3); }
        if (!(bancaSem & 4) && temVendedor() && dx * dx + dz * dz < 28 * 28) { float g = chao(b->vx, b->vz, b->py + .5f); if (g < -1e8f || fabsf(g - b->py) > 2) g = b->py - 1.05f; vendedorPoe(b->vx, g, b->vz, b->r, dt); }
    }
    if (qual >= 0 && tB > 4.5f && s) lataMao(s, m, x, y, z, r);
}
void bancaHud(void) { if (pausado || interior || qual >= 0 || perto() < 0) return; { const char *q = "Triangle: buy a cold drink ($1)"; texto(LARG / 2 - larguraTexto(q) / 2, ALT - 122, q); } }

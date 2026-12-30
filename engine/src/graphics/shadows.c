/* sol pela hora, cor do dia, sombras projetadas no chao e reflexo do asfalto molhado */
#include "../character/model.h"
extern float M[3][4]; extern int minutos;
float solDir[3] = {.3f, .8f, -.5f}, solK = 1, molhado; int corDia[4] = {9, 6, 0, 141}; /* tom somado (r g b) e contraste / 128 */
static float sx = -.4f, sz = .6f; static int escura;
static float mist(float a, float b, float k) { return a + (b - a) * k; }
static float hora(void) { static int m0 = -1, s0; if (m0 != minutos) { m0 = minutos; s0 = segundos; } float f = (segundos - s0) * .5f; return (minutos + (f > 1 ? 1 : f)) / 60.0f; }
/* chaves do dia: hora, tom, contraste, ceu */
void diaAnda(float dt) {
    static const float K[][8] = {{0, 2, 5, 12, 160, 15, 19, 37}, {5.2f, 2, 5, 12, 160, 18, 20, 40}, {6, 20, 6, -4, 96, 150, 104, 100}, {6.8f, 40, 17, -20, 126, 224, 150, 100}, {8.7f, 15, 8, -2, 139, 160, 174, 190}, {12.5f, 7, 6, 2, 145, 146, 174, 204}, {16.3f, 14, 7, -3, 141, 160, 170, 184}, {18, 42, 17, -22, 130, 232, 146, 88}, {19.2f, 24, 8, -4, 110, 168, 92, 92}, {19.99f, 3, 4, 12, 88, 56, 62, 92}, {20, 2, 5, 12, 160, 24, 26, 50}, {21.5f, 2, 5, 12, 160, 15, 19, 37}, {24, 2, 5, 12, 160, 14, 17, 34}};
    float h = hora(), a, l; int i, j; for (i = 0; i < 11 && h >= K[i + 1][0]; i++);
    float k = (h - K[i][0]) / (K[i + 1][0] - K[i][0]); if (k > 1) k = 1;
    for (j = 0; j < 4; j++) corDia[j] = (int)mist(K[i][1 + j], K[i + 1][1 + j], k);
    for (j = 0; j < 3; j++) { float c = mist(K[i][5 + j], K[i + 1][5 + j], k) * (1 - .42f * chuva); ceu[0][j] = ceu[1][j] = (u8)c; }
    if (chuva > 0) corDia[3] -= (int)(9 * chuva);
    escura = noite && !luzDia;
    if (h > 5.6f && h < 20.2f) { a = (h - 5.6f) / 14.6f * PI; solDir[0] = cosf(a) * .95f; solDir[1] = sinf(a) * .85f + .05f; solDir[2] = -.48f; solK = sinf(a) * 4; if (solK > 1) solK = 1; }
    else { solDir[0] = .25f; solDir[1] = .75f; solDir[2] = -.6f; solK = .35f; }
    l = 1 / sqrtf(solDir[0] * solDir[0] + solDir[1] * solDir[1] + solDir[2] * solDir[2]); for (j = 0; j < 3; j++) solDir[j] *= l;
    if (interior) { sx = .25f; sz = .15f; } else {
        sx = -solDir[0] / solDir[1]; sz = -solDir[2] / solDir[1]; l = sqrtf(sx * sx + sz * sz); if (l > 2.1f) { sx *= 2.1f / l; sz *= 2.1f / l; }
    }
    molhado += ((chuva > .25f) - molhado) * dt * (chuva > .25f ? .25f : .03f); if (molhado < .004f) molhado = 0;
}
static int tom(void) { return interior ? 44 : (int)((escura ? 60 : 78) * solK * (1 - .75f * chuva)); }
/* liga o estado das sombras: cada ponto da tela escurece uma vez so (o bit de alfa do quadro marca onde ja ha sombra) */
static int abreSombra(void) {
    int a = tom(); if (a < 8) return 0;
    cabe(8); ad(5); REG(0x42, 0x44); REG(0x47, (1ull << 14) | (1ull << 15) | (1ull << 16) | (2ull << 17)); REG(0x4E, 112ull | (1ull << 24) | (1ull << 32)); REG(0x00, 3 | (1 << 6)); REG(0x01, (u64)a << 24 | 0x3f80000000000000ull); return 1;
}
static void fechaSombra(void) { cabe(4); ad(3); REG(0x42, 0x48); REG(0x4E, 112ull | (1ull << 24)); REG(0x47, 1ull | (5 << 1) | (0x40 << 4) | (1ull << 16) | (2ull << 17)); }
typedef struct { u64 v; int ok; } Pt;
/* ponto do mundo -> chao na altura y0, um pouco adiantado no z para nao brigar com o asfalto */
static Pt chaoTela(float x, float y, float z, float y0) {
    float h = y - y0; if (h < 0) h = 0; x += sx * h; z += sz * h; y = y0 + .015f + h * .05f; /* a rua sobe um pouco para o meio */ Pt p_ = {0, 0};
    float W = M[2][0] * x + M[2][1] * y + M[2][2] * z + M[2][3]; if (W < PERTO) return p_;
    float q = 1 / W, X = (M[0][0] * x + M[0][1] * y + M[0][2] * z + M[0][3]) * q, Y = (M[1][0] * x + M[1][1] * y + M[1][2] * z + M[1][3]) * q; if (fabsf(X) > GUARDA || fabsf(Y) > GUARDA) return p_;
    q *= 1.02f; if (q > 1 / PERTO) q = 1 / PERTO;
    p_.v = (u64)(u16)(int)((2048 + X) * 16) | (u64)(u16)(int)((2048 + Y) * 16) << 16 | (u64)(u32)(16000000.0f * PERTO * q) << 32; p_.ok = 1; return p_;
}
static void tri(Pt a, Pt b, Pt c) { if (!(a.ok & b.ok & c.ok)) return; cabe(5); ad(3); REG(0x05, a.v); REG(0x05, b.v); REG(0x05, c.v); }
static void faixa(const float *a, const float *b, float l, float y0) { /* membro: retangulo que sobra meia largura nas pontas */
    float ax = a[0] + sx * (a[1] - y0), az = a[2] + sz * (a[1] - y0), bx = b[0] + sx * (b[1] - y0), bz = b[2] + sz * (b[1] - y0), dx = bx - ax, dz = bz - az, d = sqrtf(dx * dx + dz * dz) + 1e-4f;
    dx *= l / d; dz *= l / d; ax -= dx * .7f; az -= dz * .7f; bx += dx * .7f; bz += dz * .7f;
    Pt p0 = chaoTela(ax - dz, y0, az + dx, y0), p1 = chaoTela(ax + dz, y0, az - dx, y0), p2 = chaoTela(bx - dz, y0, bz + dx, y0), p3 = chaoTela(bx + dz, y0, bz - dx, y0); tri(p0, p1, p2); tri(p1, p2, p3);
}
int sombraRedonda = 1; void sombraMancha(const float *L, float la, float tr, float fr, float forca);
/* silhueta pelos ossos: barata e acompanha qualquer pose */
void sombraModelo(const Modelo *m, const Pose *s, const float *R, float y0) {
    static const u8 LIG[][2] = {{0, 1}, {1, 2}}; float P[4][3][3], T_[3][3]; int k, j, i; static const int TR[3] = {1, 15, 17};
    if (sombraRedonda) { const float *g = s->G[1]; float x_ = R[0] * g[3] + R[1] * g[7] + R[2] * g[11] + R[3], z_ = R[8] * g[3] + R[9] * g[7] + R[10] * g[11] + R[11], y_ = R[4] * g[3] + R[5] * g[7] + R[6] * g[11] + R[7] - y0, L[12] = {1, 0, 0, x_, 0, 0, 1, y0, 0, 1, 0, z_}, f = y_ < 1.3f ? 1 : 1 - (y_ - 1.3f) * .5f, d_ = y_ < .5f ? .62f : .40f; if (f > 0) sombraMancha(L, d_, d_, d_, f); return; }
    if (!abreSombra()) return;
#define MUNDO_(o, b) do { const float *g = s->G[b]; for (i = 0; i < 3; i++) (o)[i] = R[i * 4] * g[3] + R[i * 4 + 1] * g[7] + R[i * 4 + 2] * g[11] + R[i * 4 + 3]; } while (0)
    for (k = 0; k < 4; k++) { if (m->memb[k][0] < 0) continue; for (j = 0; j < 3; j++) MUNDO_(P[k][j], m->memb[k][j]); for (j = 0; j < 2; j++) faixa(P[k][LIG[j][0]], P[k][LIG[j][1]], k < 2 ? .055f : .085f - j * .02f, y0); }
    for (j = 0; j < 3; j++) MUNDO_(T_[j], TR[j]);
    faixa(T_[0], T_[1], .19f, y0); T_[2][1] += .09f; faixa(T_[1], T_[2], .07f, y0);
    {   float cx_ = T_[2][0] + sx * (T_[2][1] - y0), cz_ = T_[2][2] + sz * (T_[2][1] - y0); Pt c = chaoTela(cx_, y0, cz_, y0), a = {0, 0}, b;
        for (j = 0; j <= 8; j++) { float t = j * PI / 4, e = .125f; b = chaoTela(cx_ + cosf(t) * e + sx * sinf(t) * e * .6f, y0, cz_ + sinf(t) * e + sz * sinf(t) * e * .6f, y0); if (j) tri(c, a, b); a = b; }
    }
    fechaSombra();
}
/* caixas (meia largura, tras, frente, baixo, cima) no espaco do veiculo; o chao e o plano em que ele esta apoiado */
void sombraCaixas(const float *L, const float (*cx_)[5], int n) {
    static const u8 F_[12][3] = {{0, 1, 2}, {1, 3, 2}, {4, 5, 6}, {5, 7, 6}, {0, 1, 4}, {1, 5, 4}, {2, 3, 6}, {3, 7, 6}, {0, 2, 4}, {2, 6, 4}, {1, 3, 5}, {3, 7, 5}}; int k, i, j;
    if (!abreSombra()) return;
    /* direcao do sol no espaco do veiculo: cai 1 em altura, anda (la, lb) no plano dele */
    float d[3] = {sx, -1, sz}, l[3]; for (j = 0; j < 3; j++) l[j] = L[j] * d[0] + L[4 + j] * d[1] + L[8 + j] * d[2]; if (l[2] > -.2f) l[2] = -.2f;
    float la = -l[0] / l[2], lb = -l[1] / l[2];
    for (k = 0; k < n; k++) {
        Pt p_[8]; for (i = 0; i < 8; i++) { float a = i & 1 ? cx_[k][0] : -cx_[k][0], b = i & 2 ? cx_[k][2] : cx_[k][1], h = i & 4 ? cx_[k][4] : cx_[k][3]; a += la * h; b += lb * h; float y = L[4] * a + L[5] * b + L[7]; p_[i] = chaoTela(L[0] * a + L[1] * b + L[3], y, L[8] * a + L[9] * b + L[11], y); }
        for (i = 0; i < 12; i++) tri(p_[F_[i][0]], p_[F_[i][1]], p_[F_[i][2]]);
    }
    fechaSombra();
}
/* sombra de contato: mancha escura e macia embaixo do veiculo ou da pessoa, com a opacidade pedida (0 a 1); some aos poucos com a altura do chao.
   L: matriz do corpo com o ponto de apoio; la, tr, fr: meia largura, para tras e para a frente. As sombras projetadas continuam acima, para quem quiser usar */
void sombraMancha(const float *L, float la, float tr, float fr, float forca) {
    int i, a = (int)(tom() * 1.05f * forca), e; float ox_ = sx, oz_ = sz, sol = interior ? 0 : .10f, alto_ = interior || escura || forca < .7f ? 0 : (la < 1 && fr < 1 ? 1.25f : .85f) * solK; /* r78: de dia a mancha estica para o lado contrario ao sol: comprida de manha e de tarde, curta ao meio-dia */ Pt in[16], fo[16], c; static const float RI = .62f, RO = 1.22f; if (a < 6) return; if (a > 108) a = 108;
    { float dx = L[3] - cx, dz = L[11] - cz, d = sqrtf(dx * dx + dz * dz); if (d > 26) { a = (int)(a * (1 - (d - 26) / 16)); if (a < 6) return; } }
    cabe(6); ad(4); REG(0x42, 0x44); REG(0x47, (1ull << 16) | (2ull << 17)); REG(0x4E, 112ull | (1ull << 24) | (1ull << 32)); REG(0x00, 3 | (1 << 3) | (1 << 6));
    sx = sz = 0;
#define PONTO_(o, u, v) do { float a_ = (u), b_ = (v), y_ = L[4] * a_ + L[5] * b_ + L[7], wx_ = L[0] * a_ + L[1] * b_, wz_ = L[8] * a_ + L[9] * b_, k_ = sol; if (alto_ > 0) { float q_ = (wx_ * ox_ + wz_ * oz_) / (la * (fabsf(ox_) + fabsf(oz_)) + .01f); if (q_ > 1) q_ = 1; if (q_ > 0) k_ += alto_ * q_ * q_ * (3 - 2 * q_); } o = chaoTela(wx_ + L[3] + ox_ * k_, y_, wz_ + L[11] + oz_ * k_, y_); } while (0)
    for (i = 0; i < 16; i++) { /* quadrado de cantos redondos */
        float t = i * PI / 8 + PI / 16, s = sinf(t), k = cosf(t), m = 1 / powf(k * k * k * k + s * s * s * s, .25f), u = k * m * la, v = s * m; v = v > 0 ? v * fr : v * tr; PONTO_(in[i], u * RI, v * (la < 1 && fr < 1 ? RI : .84f)); PONTO_(fo[i], u * RO, v * (la < 1 && fr < 1 ? RO : 1.10f)); }
    PONTO_(c, 0, (fr - tr) * .5f); sx = ox_; sz = oz_;
    { u64 ce = (u64)a << 24 | 0x3f80000000000000ull, ne = 0x3f80000000000000ull;
      for (i = 0; i < 16; i++) { e = (i + 1) & 15; if (!(in[i].ok & in[e].ok & c.ok)) continue; cabe(20); ad(4); REG(0x01, ce); REG(0x05, c.v); REG(0x05, in[i].v); REG(0x05, in[e].v);
        if (!(fo[i].ok & fo[e].ok)) continue; ad(10); REG(0x01, ce); REG(0x05, in[i].v); REG(0x05, in[e].v); REG(0x01, ne); REG(0x05, fo[i].v); REG(0x05, fo[i].v); REG(0x01, ce); REG(0x05, in[e].v); REG(0x01, ne); REG(0x05, fo[e].v); } }
    cabe(4); ad(2); REG(0x42, 0x48); REG(0x4E, 112ull | (1ull << 24));
}
/* r78: pessoa em pe: mancha no pe, esticada pelo sol. Estava pronta (sombraModelo), mas ninguem a chamava: gente andava sem sombra. y: chao; alto: quanto a pessoa esta acima dele */
void sombraPessoa(float x, float y, float z, float alto) {
    float dx = x - cx, dz = z - cz, L[12] = {1, 0, 0, x, 0, 0, 1, y, 0, 1, 0, z}; if (alto > 3 || dx * dx + dz * dz > 30 * 30) return; if (alto < 0) alto = 0;
    sombraMancha(L, .38f, .38f, .38f, alto < .15f ? 1 : .68f - alto * .2f);
}
/* farois: a luz multiplica a cor do chao (o asfalto aparece mais claro, com a textura) e soma um pouco de amarelo. A frente do veiculo e o +b da matriz L */
typedef struct { Pt p; int a; } PtLuz;
static void luzMalha(const PtLuz *G, int nc, int nl, u32 cor, int soma) { /* multiplica o que ja esta na tela (a textura do chao aparece) e soma um pouco da cor */
    int i, j, vz_; cabe(6); ad(3); REG(0x47, (1ull << 16) | (2ull << 17)); REG(0x4E, 112ull | (1ull << 24) | (1ull << 32)); REG(0x00, 3 | (1 << 3) | (1 << 6));
    for (vz_ = soma < 0 ? 1 : 0; vz_ < 2; vz_++) { cabe(3); ad(1); REG(0x42, vz_ ? 0x48 : 0x49); /* 0x49: Cd * (1 + As); 0x48: soma */
        for (j = 0; j + 1 < nl; j++) for (i = 0; i + 1 < nc; i++) { static const u8 O[6][2] = {{0, 0}, {0, 1}, {1, 0}, {0, 1}, {1, 0}, {1, 1}}; int k; const PtLuz *g = G + j * nc + i; if (!(g[0].p.ok & g[1].p.ok & g[nc].p.ok & g[nc + 1].p.ok) || !(g[0].a | g[1].a | g[nc].a | g[nc + 1].a)) continue; cabe(14); ad(12);
            for (k = 0; k < 6; k++) { const PtLuz *q = g + O[k][0] * nc + O[k][1]; REG(0x01, 0x3f80000000000000ull | (u64)(vz_ ? soma < 0 ? q->a : q->a / soma : q->a) << 24 | cor); REG(0x05, q->p.v); } } }
    cabe(4); ad(2); REG(0x42, 0x48); REG(0x4E, 112ull | (1ull << 24)); }
/* r87: o facho segue a mascara do jogo (lights_occluders, "headlights": dois lobulos lado a lado), a cor e o alcance do visualSettings.dat (1, 1, 0,8; 20 m) */
void farolChao(const float *L, float la, float ini, float fim, float forca) {
#define FL 7
#define FC 6
    static const float LU[FC] = {.10f, .80f, 1, .72f, .34f, 0}, LA_[FL] = {0, .72f, 1, .70f, 1, .72f, 0}; int i, j; PtLuz G_[FC * FL]; float ox_ = sx, oz_ = sz; sx = sz = 0;
    for (j = 0; j < FC; j++) for (i = 0; i < FL; i++) { PtLuz *q = &G_[j * FL + i]; float u = j / (FC - 1.0f), b = ini + (fim - ini) * u * (.45f + .55f * u), l = (la + u * fim * .30f) * (i - 3) / 3.0f, y = L[4] * l + L[5] * b + L[7], x = L[0] * l + L[1] * b + L[3], z = L[8] * l + L[9] * b + L[11], g; if (j > 1 && (g = chao(x, z, y + .9f)) > -1e8f && fabsf(g - y) < 1.4f) y = g; q->p = chaoTela(x, y, z, y); q->a = (int)(forca * 135 * LU[j] * LA_[i]); if (q->a > 255) q->a = 255; }
    sx = ox_; sz = oz_; luzMalha(G_, FL, FC, 0x86b4d8u, 5);
}
/* o vermelho das lanternas e o claro da re no asfalto atras do carro */
void lanternaChao(const float *L, float la, float ini, float fim, float forca, u32 cor) {
    PtLuz G_[12]; int i, j; float ox_ = sx, oz_ = sz; static const float LA_[4] = {0, 1, 1, 0}, LU[3] = {.35f, 1, 0}; sx = sz = 0;
    for (j = 0; j < 3; j++) for (i = 0; i < 4; i++) { PtLuz *q = &G_[j * 4 + i]; float b = ini + fim * (j == 1 ? .28f : j * .5f), l = (la + .3f + j * fim * .16f) * (i - 1.5f) / 1.5f, y = L[4] * l + L[5] * b + L[7]; q->p = chaoTela(L[0] * l + L[1] * b + L[3], y, L[8] * l + L[9] * b + L[11], y); q->a = (int)(forca * 128 * LU[j] * LA_[i]); }
    sx = ox_; sz = oz_; luzMalha(G_, 4, 3, cor, -1);
}
/* parede (ou carro... so o mapa) na frente do jogador: a mancha dos dois farois, mais fraca com a distancia. Um raio por quadro */
float raioMapa(const float *o, const float *d, float max, float *n);
void farolParede(const float *L, float ini, float alt, float forca) {
    static const float LA_[7] = {0, .72f, 1, .70f, 1, .72f, 0}, LV[4] = {0, 1, .62f, 0}, HV[4] = {-.55f, -.12f, .25f, 1}; float o[3] = {L[3] + L[1] * ini, alt, L[11] + L[9] * ini}, d[3], n[3] = {0, 0, 0}, t, u[3], r, q_; int i, j; PtLuz G_[28]; float ox_ = sx, oz_ = sz;
    q_ = 1 / sqrtf(L[1] * L[1] + L[9] * L[9] + 1e-6f); d[0] = L[1] * q_; d[1] = 0; d[2] = L[9] * q_; t = raioMapa(o, d, 14, n); if (t >= 14 || t < .3f || fabsf(n[1]) > .6f) return; q_ = sqrtf(n[0] * n[0] + n[2] * n[2]); if (q_ < .1f) return; n[0] /= q_; n[2] /= q_; if (n[0] * d[0] + n[2] * d[2] > 0) { n[0] = -n[0]; n[2] = -n[2]; }
    u[0] = n[2]; u[1] = 0; u[2] = -n[0]; r = .9f + t * .34f; forca *= 1 - t / 14; sx = sz = 0; o[0] += d[0] * t + n[0] * .05f; o[2] += d[2] * t + n[2] * .05f;
    for (j = 0; j < 4; j++) for (i = 0; i < 7; i++) { PtLuz *q = &G_[j * 7 + i]; float a = (i - 3) / 3.0f * r * 1.15f, y = alt + HV[j] * r; q->p = chaoTela(o[0] + u[0] * a, y, o[2] + u[2] * a, y); q->a = (int)(forca * 190 * LA_[i] * LV[j]); }
    sx = ox_; sz = oz_; luzMalha(G_, 7, 4, 0x86b4d8u, 5);
}
/* chao molhado: malha de 3,5 m colada no chao, pintada com o proprio quadro (ainda sem o HUD) virado na linha do horizonte */
#define NM 11
#define PM 3.5f
void molhadoDesenha(int pag) {
    static float H[NM][NM]; static int gx = 1 << 20, gz, vez; int i, j, k; if (molhado < .05f || interior) return;
    int nx = (int)floorf((px + sinf(yaw) * 9) / PM) - NM / 2, nz = (int)floorf((pz + cosf(yaw) * 9) / PM) - NM / 2;
    if (nx != gx || nz != gz) {
        static float V[NM][NM]; memcpy(V, H, sizeof V); int dx = nx - gx, dz = nz - gz;
        for (j = 0; j < NM; j++) for (i = 0; i < NM; i++) { int a = i + dx, b = j + dz; H[j][i] = a >= 0 && b >= 0 && a < NM && b < NM ? V[b][a] : 1e9f; }
        gx = nx; gz = nz;
    }
    for (k = 0; k < 9; k++) { vez = (vez + 1) % (NM * NM); for (i = 0; i < NM * NM && k < 8; i++) { int e = (vez + i) % (NM * NM); if (H[e / NM][e % NM] > 9e8f) { vez = e; break; } } float x = (gx + vez % NM) * PM, z = (gz + vez / NM) * PM; H[vez / NM][vez % NM] = chao(x, z, py + 1.4f); }
    float hy = ALT / 2 + M[1][1] * 0 + 388.0f * tanf(pit); /* linha do horizonte na tela */
    struct { u64 uv, v; int a, ok; } T_[NM][NM];
    for (j = 0; j < NM; j++) for (i = 0; i < NM; i++) {
        float x = (gx + i) * PM, z = (gz + j) * PM, y = H[j][i]; T_[j][i].ok = 0; if (y > 9e8f || y < -1e8f) continue;
        Pt p_ = chaoTela(x, y, z, y); if (!p_.ok) continue;
        float X = (int)(p_.v & 0xffff) / 16.0f - 2048 + LARG / 2, Y = (int)(p_.v >> 16 & 0xffff) / 16.0f - 2048 + ALT / 2, v = 2 * hy - Y, u = X, d = sqrtf((x - px) * (x - px) + (z - pz) * (z - pz)), b = 1 - fabsf(i - (NM - 1) * .5f) / ((NM - 1) * .5f), b2 = 1 - fabsf(j - (NM - 1) * .5f) / ((NM - 1) * .5f); if (b2 < b) b = b2; b *= 3; if (b > 1) b = 1;
        if (u < 2) u = 2; if (u > LARG - 2) u = LARG - 2; if (v < 2) v = 2; if (v > ALT - 2) v = ALT - 2;
        T_[j][i].uv = (u64)(u32)(u * 16) | (u64)(u32)(v * 16) << 16; T_[j][i].v = p_.v; T_[j][i].ok = 1; float dc = (sqrtf((x - cx) * (x - cx) + (z - cz) * (z - cz)) - 2) / 3; if (dc < 0) dc = 0; if (dc < 1) b *= dc;
        T_[j][i].a = (int)(molhado * b * (26 + 44 * (d > 16 ? 1 : d / 16)));
    }
    cabe(12); ad(8); REG(0x3F, 0); REG(0x08, 5); REG(0x06, (u64)(pag * 32) | (8ull << 14) | (0x0Aull << 20) | (9ull << 26) | (9ull << 30)); REG(0x14, (1ull << 5) | (1ull << 6)); REG(0x42, 0x44); REG(0x47, (1ull << 16) | (2ull << 17)); REG(0x4E, 112ull | (1ull << 24) | (1ull << 32)); REG(0x00, 3 | (1 << 3) | (1 << 4) | (1 << 6) | (1 << 8));
    for (j = 0; j + 1 < NM; j++) for (i = 0; i + 1 < NM; i++) {
        if (!(T_[j][i].ok & T_[j][i + 1].ok & T_[j + 1][i].ok & T_[j + 1][i + 1].ok) || fabsf(H[j][i] - H[j + 1][i + 1]) > 1.2f || fabsf(H[j][i + 1] - H[j + 1][i]) > 1.2f) continue;
        static const u8 O[6][2] = {{0, 0}, {0, 1}, {1, 0}, {0, 1}, {1, 0}, {1, 1}}; cabe(20); ad(18);
        for (k = 0; k < 6; k++) { int b = j + O[k][0], a = i + O[k][1]; REG(0x01, 0x3f80000000000000ull | (u64)T_[b][a].a << 24 | 0x707478); REG(0x03, T_[b][a].uv); REG(0x05, T_[b][a].v); }
    }
    cabe(5); ad(4); REG(0x08, 0); REG(0x42, 0x48); REG(0x4E, 112ull | (1ull << 24)); REG(0x47, (1ull << 16) | (2ull << 17));
}
/* aneis na agua em volta de quem nada */
static struct { float x, z, t, y; int f; } O_[8]; static int vezO;
void ondas(float x, float z, int forte) { vezO = (vezO + 1) & 7; float lakeLevel(float, float, float), y_ = lakeLevel(x, z, py); O_[vezO].x = x; O_[vezO].z = z; O_[vezO].y = y_ > -1e8f ? y_ + .02f : .02f; O_[vezO].t = .01f; O_[vezO].f = forte; }
void ondasDesenha(void) {
    int i, k, algum = 0; for (i = 0; i < 8; i++) algum |= O_[i].t > 0; if (!algum || interior) return;
    cabe(6); ad(4); REG(0x42, 0x44); REG(0x47, (1ull << 16) | (2ull << 17)); REG(0x4E, 112ull | (1ull << 24) | (1ull << 32)); REG(0x00, 3 | (1 << 3) | (1 << 6));
    for (i = 0; i < 8; i++) {
        if (O_[i].t <= 0) continue;
        float u = O_[i].t / 1.8f, ra = .3f + u * (O_[i].f ? 1.3f : .8f), rb = ra + .06f + .07f * u; int a = (int)((1 - u) * (O_[i].f ? 84 : 52)); Pt a0 = {0, 0}, b0 = {0, 0}; O_[i].t += dtQuadro; if (O_[i].t > 1.8f) { O_[i].t = 0; continue; }
        for (k = 0; k <= 16; k++) {
            float t = k * PI / 8, ox_ = sx, oz_ = sz; sx = sz = 0; Pt a1 = chaoTela(O_[i].x + cosf(t) * ra, O_[i].y, O_[i].z + sinf(t) * ra, O_[i].y), b1 = chaoTela(O_[i].x + cosf(t) * rb, O_[i].y, O_[i].z + sinf(t) * rb, O_[i].y); sx = ox_; sz = oz_;
            if (k && a0.ok && b0.ok && a1.ok && b1.ok) { u64 c = (u64)a << 24 | 0x3f80000000e0d8d0ull; cabe(14); ad(12); REG(0x01, c); REG(0x05, a0.v); REG(0x01, c & ~0xff000000ull); REG(0x05, b0.v); REG(0x01, c); REG(0x05, a1.v); REG(0x01, c); REG(0x05, a1.v); REG(0x01, c & ~0xff000000ull); REG(0x05, b0.v); REG(0x05, b1.v); REG(0x01, c); }
            a0 = a1; b0 = b1;
        }
    }
    cabe(4); ad(2); REG(0x42, 0x48); REG(0x4E, 112ull | (1ull << 24));
}

/* marcas de pneu: faixas escuras no asfalto (queimar pneu, derrapar), 160 pedacos que somem devagar */
#define NMARCA 160
static struct { float ax, az, bx, bz, y, t; } MK[NMARCA]; static int vezM;
void marcaPneu(float ax, float az, float bx, float bz, float y) { MK[vezM].ax = ax; MK[vezM].az = az; MK[vezM].bx = bx; MK[vezM].bz = bz; MK[vezM].y = y; MK[vezM].t = 40; vezM = (vezM + 1) % NMARCA; }
void marcasDesenha(void) {
    int i, algum = 0; for (i = 0; i < NMARCA; i++) algum |= MK[i].t > 0; if (!algum || interior) return;
    cabe(6); ad(4); REG(0x42, 0x44); REG(0x47, (1ull << 16) | (2ull << 17)); REG(0x4E, 112ull | (1ull << 24) | (1ull << 32)); REG(0x00, 3 | (1 << 6));
    for (i = 0; i < NMARCA; i++) {
        float dx, dz, d, ox_ = sx, oz_ = sz; int a; if (MK[i].t <= 0) continue; MK[i].t -= dtQuadro; a = (int)(MK[i].t > 10 ? 70 : MK[i].t * 7);
        dx = MK[i].bx - MK[i].ax; dz = MK[i].bz - MK[i].az; d = sqrtf(dx * dx + dz * dz) + 1e-4f; dx *= .11f / d; dz *= .11f / d; sx = sz = 0;
        { Pt p0 = chaoTela(MK[i].ax - dz, MK[i].y, MK[i].az + dx, MK[i].y), p1 = chaoTela(MK[i].ax + dz, MK[i].y, MK[i].az - dx, MK[i].y), p2 = chaoTela(MK[i].bx - dz, MK[i].y, MK[i].bz + dx, MK[i].y), p3 = chaoTela(MK[i].bx + dz, MK[i].y, MK[i].bz - dx, MK[i].y);
          sx = ox_; sz = oz_; cabe(3); ad(1); REG(0x01, (u64)a << 24 | 0x3f80000000101012ull); tri(p0, p1, p2); tri(p1, p2, p3); }
    }
    cabe(4); ad(2); REG(0x42, 0x48); REG(0x4E, 112ull | (1ull << 24));
}

/* marcas de tiro: quadradinho escuro na parede ou no chao onde a bala bateu (as 48 ultimas) */
#define NFURO 48
static struct { float x, y, z, nx, ny, nz; } FU[NFURO]; static int vezF, nFuro;
static Pt pontoTela(float x, float y, float z) {
    Pt p_ = {0, 0}; float W = M[2][0] * x + M[2][1] * y + M[2][2] * z + M[2][3]; if (W < PERTO) return p_;
    float q = 1 / W, X = (M[0][0] * x + M[0][1] * y + M[0][2] * z + M[0][3]) * q, Y = (M[1][0] * x + M[1][1] * y + M[1][2] * z + M[1][3]) * q; if (fabsf(X) > GUARDA || fabsf(Y) > GUARDA) return p_;
    q *= 1.01f; if (q > 1 / PERTO) q = 1 / PERTO; p_.v = (u64)(u16)(int)((2048 + X) * 16) | (u64)(u16)(int)((2048 + Y) * 16) << 16 | (u64)(u32)(16000000.0f * PERTO * q) << 32; p_.ok = 1; return p_;
}
void furoPoe(float x, float y, float z, float nx, float ny, float nz) { FU[vezF].x = x + nx * .02f; FU[vezF].y = y + ny * .02f; FU[vezF].z = z + nz * .02f; FU[vezF].nx = nx; FU[vezF].ny = ny; FU[vezF].nz = nz; vezF = (vezF + 1) % NFURO; if (nFuro < NFURO) nFuro++; }
int furosInfo(float *x, float *y, float *z) { int k = (vezF + NFURO - 1) % NFURO; *x = FU[k].x; *y = FU[k].y; *z = FU[k].z; return nFuro; } /* teste */
void furosDesenha(void) {
    int i; if (!nFuro || interior) return;
    cabe(6); ad(4); REG(0x42, 0x44); REG(0x47, (1ull << 16) | (2ull << 17)); REG(0x4E, 112ull | (1ull << 24) | (1ull << 32)); REG(0x00, 3 | (1 << 6));
    for (i = 0; i < nFuro; i++) {
        float ux, uy, uz, vx, vy, vz, r = .075f, dx = FU[i].x - cx, dz = FU[i].z - cz; Pt a, b, c, d;
        if (dx * dx + dz * dz > 40 * 40) continue;
        if (fabsf(FU[i].ny) > .7f) { ux = r; uy = 0; uz = 0; vx = 0; vy = 0; vz = r; } else { float l = sqrtf(FU[i].nx * FU[i].nx + FU[i].nz * FU[i].nz) + 1e-5f; ux = -FU[i].nz / l * r; uy = 0; uz = FU[i].nx / l * r; vx = 0; vy = r; vz = 0; }
        a = pontoTela(FU[i].x - ux - vx, FU[i].y - uy - vy, FU[i].z - uz - vz); b = pontoTela(FU[i].x + ux - vx, FU[i].y + uy - vy, FU[i].z + uz - vz); c = pontoTela(FU[i].x - ux + vx, FU[i].y - uy + vy, FU[i].z - uz + vz); d = pontoTela(FU[i].x + ux + vx, FU[i].y + uy + vy, FU[i].z + uz + vz);
        (void)a; (void)b; (void)c; (void)d; { /* r73: borda lascada clara, irregular, e o furo escuro no meio (antes era um quadrado) */
            static const float R_[8] = {1, .72f, .95f, .66f, 1.05f, .78f, .9f, .7f}; int camada, e, longe = dx * dx + dz * dz > 14 * 14; Pt m_ = pontoTela(FU[i].x, FU[i].y, FU[i].z), v0, v1; if (!m_.ok) continue;
            for (camada = longe; camada < 2; camada++) { float k = camada ? .42f : .95f; int nl = longe ? 4 : 8; cabe(3); ad(1); REG(0x01, camada ? (u64)120 << 24 | 0x3f800000000c0c0cull : (u64)70 << 24 | 0x3f800000006c6a66ull);
                for (e = 0; e <= nl; e++) { float t = e * 2 * PI / nl + i * .7f, q = k * (camada ? .85f + .15f * R_[(e + i) % nl & 7] : R_[(e % nl + i) & 7]), co = cosf(t) * q, si = sinf(t) * q; v1 = pontoTela(FU[i].x + ux * co + vx * si, FU[i].y + uy * co + vy * si, FU[i].z + uz * co + vz * si); if (e && v0.ok && v1.ok) tri(m_, v0, v1); v0 = v1; } } }
    }
    cabe(4); ad(2); REG(0x42, 0x48); REG(0x4E, 112ull | (1ull << 24));
}

/* fachadas: o vidro e a sala atras do vao agora vem do mapa (EXTRA.DAT, tools/storefronts.py) */
void paineisDesenha(void) {}

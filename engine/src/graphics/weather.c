#include "engine.h"
extern float M[3][4];
int chovendo = 0; float chuva = 0; u8 ceu[2][3] = {{150, 172, 196}, {14, 17, 34}};
static float relogio;
static u32 xyz(float x, float y) { return (u32)(u16)((2048 + x) * 16) | (u32)(u16)((2048 + y) * 16) << 16; }
/* chuva bem menos frequente: ceu limpo por 10 a 20 minutos; ao fim, so 1 vez em 3 vira chuva (de 1,5 a 3 minutos); a mudanca leva uns 10 segundos */
static float duracao = 600; static u32 sorte_ = 12345;
static float sorteia(void) { sorte_ = sorte_ * 1103515245u + 12345u; return (sorte_ >> 8 & 0xffff) / 65536.0f; }
void climaAnda(float dt) {
    relogio += dt;
    if (relogio > duracao) { relogio = 0; if (chovendo) { chovendo = 0; duracao = 600 + sorteia() * 600; } else if (sorteia() < .34f) { chovendo = 1; duracao = 90 + sorteia() * 90; } else duracao = 300 + sorteia() * 300; }
    chuva += (chovendo - chuva) * (1 - expf(-.35f * dt));
}
void climaForca(int c) { chovendo = c; chuva = c; relogio = 0; duracao = c ? 120 : 600; climaAnda(0); }
static u64 zDisco;
static void disco(float x, float y, float raio, int r, int g, int b, int a) {
    extern int cinza; int i, L_ = raio < 14 ? 8 : raio < 40 ? 14 : 24; cabe(L_ * 7 + 4); /* halo pequeno: menos lados */ if (cinza) r = g = b = (r * 77 + g * 151 + b * 28) >> 8;
    for (i = 0; i < L_; i++) {
        float a0 = i * 2 * PI / L_, a1 = (i + 1) * 2 * PI / L_;
        ad(6);
        REG(0x01, (u64)r | (u64)g << 8 | (u64)b << 16 | (u64)a << 24 | 0x3f80000000000000ull); REG(0x05, xyz(x, y) | zDisco);
        REG(0x01, (u64)r | (u64)g << 8 | (u64)b << 16 | 0x3f80000000000000ull); REG(0x05, xyz(x + cosf(a0) * raio * telaX, y + sinf(a0) * raio * .9f) | zDisco);
        REG(0x01, (u64)r | (u64)g << 8 | (u64)b << 16 | 0x3f80000000000000ull); REG(0x05, xyz(x + cosf(a1) * raio * telaX, y + sinf(a1) * raio * .9f) | zDisco);
    }
}
void brilho(float x, float y, float z, float raio, int r, int g, int b, int a) {
    float W = M[2][0] * x + M[2][1] * y + M[2][2] * z + M[2][3]; if (W < 1 || W > 140) return;
    float X = (M[0][0] * x + M[0][1] * y + M[0][2] * z + M[0][3]) / W, Y = (M[1][0] * x + M[1][1] * y + M[1][2] * z + M[1][3]) / W, rr = raio * 340 / W; if (rr < 3) rr = 3;
    if (fabsf(X) > 600 || fabsf(Y) > 600) return;
    zDisco = (u64)(u32)(16000000.0f * PERTO / (W > 1.8f ? W - .6f : W)) << 32;
    cabe(8); ad(4); REG(0x00, 3 | (1 << 3) | (1 << 6)); REG(0x42, 0x48); REG(0x47, (1ull << 16) | (2ull << 17)); REG(0x4E, 112ull | (1ull << 24) | (1ull << 32));
    disco(X, Y, rr, r, g, b, a); zDisco = 0; cabe(3); ad(1); REG(0x4E, 112ull | (1ull << 24));
}
/* nuvens: um plano la no alto com o ruido do jogo, em perspectiva, andando com o vento. Vai logo depois do sol e antes do mapa, sem z */
int texNovo(void); void paredes(float *x, float y, float *z); float chao(float x, float z, float teto);
static int nuvBlk = -1, nuvPronta;
void nuvemInicia(void) { u8 *d = leTudo("NUVEM.DAT"); TexD *x = (TexD *)d; nuvPronta = 1; if (!d) return; x->id = texNovo(); texPega(x); manda(); espera(); nuvBlk = tblk[x->id] >= 0 ? tblk[x->id] + BLOCO_TEX : -1; free(d); }
typedef struct { u64 st, xy; float q; int a, ok; } PNuv;
void nuvemDesenha(void) {
#define NA_ 13
#define NE_ 7
    static const float EL[NE_] = {.035f, .09f, .17f, .30f, .55f, 1.05f, 2.4f}, AL[NE_] = {0, .45f, .85f, 1, 1, 1, .9f}; static float vento, vento2, vida_; int cam; static PNuv P_[NE_][NA_]; int i, j; extern float dtQuadro, solDir[3];
    if (nuvBlk <= 0) return; vento += dtQuadro * (.0085f + .008f * chuva); if (vento > 64) vento -= 64; vento2 += dtQuadro * .0032f; if (vento2 > 64) vento2 -= 64; vida_ += dtQuadro * .021f; if (vida_ > 2 * PI) vida_ -= 2 * PI; /* duas camadas em rumos e tamanhos diferentes: onde se cruzam a nuvem muda de forma */
    /* cor: a do ceu puxada para o claro; no amanhecer e no entardecer pega o laranja do sol; de noite fica azul-escura, com o clarao da cidade */
    const u8 *c = ceu[noite]; int cr, cg, cb, op; float baixo = solDir[1] < .45f ? 1 - solDir[1] / .45f : 0; if (noite && !luzDia) { cr = 38 + c[0]; cg = 34 + c[1]; cb = 40 + c[2]; op = 74; }
    else { cr = (c[0] + 150) / 2 + (int)(24 * baixo); cg = (c[1] + 146) / 2 - (int)(10 * baixo); cb = (c[2] + 146) / 2 - (int)(40 * baixo); op = 92; }
    cr = (int)(cr * (1 - .35f * chuva)) / 1; cg = (int)(cg * (1 - .33f * chuva)); cb = (int)(cb * (1 - .28f * chuva)); if (cr > 200) cr = 200; if (cb < 20) cb = 20; { extern int cinza; if (cinza) cr = cg = cb = (cr + cg + cb) / 3; }
    for (cam = 0; cam < 2; cam++) { float es_ = cam ? .031f : .075f, ou = cam ? .37f - vento2 : vento, ov = cam ? vento2 * .5f : 0, fo = (cam ? .62f - .3f * sinf(vida_) : .8f + .2f * sinf(vida_)) * (1 + .25f * chuva);
    for (j = 0; j < NE_; j++) for (i = 0; i < NA_; i++) { PNuv *p_ = &P_[j][i]; float a = yaw + (i - (NA_ - 1) / 2) * (EL[j] > 1 ? .26f : .13f), dx = sinf(a), dz = cosf(a), dy = EL[j], W = M[2][0] * dx + M[2][1] * dy + M[2][2] * dz, X, Y, R = 1 / dy; p_->ok = 0; if (W < .08f) continue;
        X = (M[0][0] * dx + M[0][1] * dy + M[0][2] * dz) / W; Y = (M[1][0] * dx + M[1][1] * dy + M[1][2] * dz) / W; if (fabsf(X) > 1500 || fabsf(Y) > 1500) continue;
        { float q = 1 / (W * R), u = dx * R * es_ + cx * .0002f + ou, v = dz * R * es_ + cz * .0002f + ov; union { float f; u32 i; } s, t; s.f = u * q; t.f = v * q; p_->st = (u64)s.i | (u64)t.i << 32; p_->q = q; } p_->a = (int)(op * AL[j] * fo); p_->xy = (u64)(u16)(int)((2048 + X) * 16) | (u64)(u16)(int)((2048 + Y) * 16) << 16; p_->ok = 1; }
    cabe(12); ad(6); REG(0x3F, 0); REG(0x08, 0); REG(0x42, 0x44); REG(0x47, (1ull << 16) | (1ull << 17)); REG(0x4E, 112ull | (1ull << 24) | (1ull << 32)); REG(0x06, (u64)nuvBlk | (2ull << 14) | (0x14ull << 20) | (7ull << 26) | (7ull << 30) | (1ull << 34) | ((u64)(nuvBlk + vaoT4(128, 128) - 1) << 37) | (1ull << 61));
    cabe(4); ad(1); REG(0x00, 3 | (1 << 3) | (1 << 4) | (1 << 6));
    for (j = 0; j + 1 < NE_; j++) for (i = 0; i + 1 < NA_; i++) { static const u8 O[6][2] = {{0, 0}, {0, 1}, {1, 0}, {0, 1}, {1, 0}, {1, 1}}; int k, t; for (t = 0; t < 2; t++) { PNuv *v[3]; for (k = 0; k < 3; k++) v[k] = &P_[j + O[t * 3 + k][0]][i + O[t * 3 + k][1]]; if (!(v[0]->ok & v[1]->ok & v[2]->ok)) continue; cabe(12); ad(9); for (k = 0; k < 3; k++) { union { float f; u32 i; } q; q.f = v[k]->q; REG(0x02, v[k]->st); REG(0x01, (u64)cr | (u64)cg << 8 | (u64)cb << 16 | (u64)v[k]->a << 24 | (u64)q.i << 32); REG(0x05, v[k]->xy); } } } }
    cabe(6); ad(3); REG(0x08, 0); REG(0x42, 0x48); REG(0x4E, 112ull | (1ull << 24));
}
/* r76: mar aberto de noite em volta de um navio. Aneis em volta da camera, com ondas que andam, clareando ate o horizonte; por cima, o ruido das nuvens faz a espuma e o brilho da lua */
void marNoite(float nivel) {
#define MA_ 15
#define MR_ 17
    typedef struct { u64 xyz, st; u32 cor; float q; int a, ok; } PM; static PM P_[MR_][MA_]; static float tm_; extern float dtQuadro, solDir[3]; const u8 *c = ceu[noite]; int i, j, k, t, passo; float r = 2.5f, h = cy - nivel, lua = atan2f(solDir[0], solDir[2]); if (h < .5f) return; tm_ += dtQuadro; if (tm_ > 2000) tm_ = 0;
    static const u8 O[6][2] = {{0, 0}, {0, 1}, {1, 0}, {0, 1}, {1, 0}, {1, 1}};
    for (j = 0; j < MR_; j++, r *= 1.46f) for (i = 0; i < MA_; i++) { PM *p = &P_[j][i]; float a = yaw + (i - (MA_ - 1) / 2) * (r < 12 ? .42f : .12f), s = sinf(a), o = cosf(a), x = cx + s * r, z = cz + o * r, longe = r / 260, y = nivel, W, X, Y, on, br; if (longe > 1) longe = 1; p->ok = 0;
        on = sinf(x * .21f + z * .13f + tm_ * 1.1f) * .5f + sinf(z * .33f - x * .09f + tm_ * 1.5f) * .3f + sinf((x + z) * .62f - tm_ * 2.1f) * .2f; y += on * .22f * (1 - longe);
        W = M[2][0] * x + M[2][1] * y + M[2][2] * z + M[2][3]; if (W < PERTO + .2f) continue; X = (M[0][0] * x + M[0][1] * y + M[0][2] * z + M[0][3]) / W; Y = (M[1][0] * x + M[1][1] * y + M[1][2] * z + M[1][3]) / W; if (fabsf(X) > 1700 || fabsf(Y) > 1700) continue;
        br = cosf(a - lua); br = br > .9f ? (br - .9f) * 10 : 0; { float e = (12 + 12 * on) * (1 - longe), l = br * (.35f + .3f * on) * 46; int cr = (int)(c[0] * longe + 12 * (1 - longe) + e * .7f + l), cg = (int)(c[1] * longe + 27 * (1 - longe) + e + l), cb = (int)(c[2] * longe + 40 * (1 - longe) + e * 1.4f + l * 1.1f); if (cr < 0) cr = 0; if (cg < 0) cg = 0; if (cb < 0) cb = 0; if (cr > 255) cr = 255; if (cg > 255) cg = 255; if (cb > 255) cb = 255; p->cor = cr | cg << 8 | cb << 16; }
        p->a = (int)((40 + 34 * on + 50 * br) * (1 - longe)); if (p->a < 0) p->a = 0; p->q = 1 / W; { union { float f; u32 i; } u, v; u.f = (x * .055f + tm_ * .021f) * p->q; v.f = (z * .055f - tm_ * .013f) * p->q; p->st = (u64)u.i | (u64)v.i << 32; }
        p->xyz = (u64)(u16)(int)((2048 + X) * 16) | (u64)(u16)(int)((2048 + Y) * 16) << 16 | (u64)(u32)(16000000.0f * PERTO / W) << 32; p->ok = 1; }
    cabe(12); ad(5); REG(0x3F, 0); REG(0x08, 0); REG(0x42, 0x44); REG(0x47, (1ull << 16) | (2ull << 17)); REG(0x4E, 112ull | (1ull << 24));
    for (passo = 0; passo < (nuvBlk > 0 ? 2 : 1); passo++) { cabe(6); if (passo) { ad(3); REG(0x06, (u64)nuvBlk | (2ull << 14) | (0x14ull << 20) | (7ull << 26) | (7ull << 30) | (1ull << 34) | ((u64)(nuvBlk + vaoT4(128, 128) - 1) << 37) | (1ull << 61)); REG(0x4E, 112ull | (1ull << 24) | (1ull << 32)); REG(0x00, 3 | (1 << 3) | (1 << 4) | (1 << 6)); } else { ad(1); REG(0x00, 3 | (1 << 3)); }
        for (j = 0; j + 1 < MR_; j++) for (i = 0; i + 1 < MA_; i++) for (t = 0; t < 2; t++) { PM *v[3]; for (k = 0; k < 3; k++) v[k] = &P_[j + O[t * 3 + k][0]][i + O[t * 3 + k][1]]; if (!(v[0]->ok & v[1]->ok & v[2]->ok) || (passo && !(v[0]->a | v[1]->a | v[2]->a))) continue;
            cabe(12); if (passo) { ad(9); for (k = 0; k < 3; k++) { union { float f; u32 i; } q; q.f = v[k]->q; REG(0x02, v[k]->st); REG(0x01, 96ull | 112ull << 8 | 128ull << 16 | (u64)v[k]->a << 24 | (u64)q.i << 32); REG(0x05, v[k]->xyz); } } else { ad(6); for (k = 0; k < 3; k++) { REG(0x01, (u64)v[k]->cor | 0x3f80000080000000ull); REG(0x05, v[k]->xyz); } } } }
    cabe(6); ad(3); REG(0x08, 0); REG(0x42, 0x48); REG(0x4E, 112ull | (1ull << 24));
}
/* reflexos da lente: aparecem quando a camera olha para o sol e nada o cobre. O caminho ate o sol e conferido a cada 6 quadros, contra as paredes e tetos perto da camera */
static float lente;
/* o raio ate o sol passa por cima de tudo? telhado ou piso mais alto que o raio (ate 130 m) ou parede perto */
static int solLivre(const float *d) { float t, h = sqrtf(d[0] * d[0] + d[2] * d[2]) + .001f; float a, b; for (t = 1; t < 12; t += 1.5f) { float x = cx + d[0] * t, z = cz + d[2] * t; a = x; b = z; paredes(&a, cy + d[1] * t, &b); if (fabsf(a - x) + fabsf(b - z) > .02f) return 0; } for (t = 5 / h; t < 130 / h; t *= 1.12f) { float y = cy + d[1] * t; if (y > 160) break; if (chao(cx + d[0] * t, cz + d[2] * t, 400) > y) return 0; } return 1; }
void lenteDesenha(void) {
    extern float solDir[3], dtQuadro; const float *d = solDir; float X, Y, W, quer = 0; static int livre_;
    if (interior || (noite && !luzDia) || chuva > .5f || d[1] < .06f) { lente = 0; return; }
    X = M[0][0] * d[0] + M[0][1] * d[1] + M[0][2] * d[2]; Y = M[1][0] * d[0] + M[1][1] * d[1] + M[1][2] * d[2]; W = M[2][0] * d[0] + M[2][1] * d[1] + M[2][2] * d[2];
    if (W > .2f) { X /= W; Y /= W; if (fabsf(X) < LARG / 2 + 20 && fabsf(Y) < ALT / 2 + 20) { if (quadroN % 6 == 0) livre_ = solLivre(d); if (livre_) quer = 1 - chuva * 2; } } else { X = Y = 0; }
    lente += (quer - lente) * (1 - expf(-(quer > lente ? 5 : 9) * dtQuadro)); if (lente < .03f || W <= .2f) return;
    { static const struct { float t, r; u8 cr, cg, cb, a; } E_[7] = {{1, 120, 255, 214, 150, 34}, {.62f, 14, 120, 200, 255, 26}, {.38f, 30, 255, 170, 90, 16}, {.16f, 9, 160, 255, 190, 24}, {-.28f, 22, 255, 140, 120, 20}, {-.55f, 46, 130, 150, 255, 14}, {-.85f, 16, 255, 220, 140, 24}}; int k; float bordo = 1 - (fabsf(X) / LARG + fabsf(Y) / ALT) * .5f;
      cabe(8); ad(4); REG(0x00, 3 | (1 << 3) | (1 << 6)); REG(0x42, 0x48); REG(0x47, (1ull << 16) | (1ull << 17)); REG(0x4E, 112ull | (1ull << 24) | (1ull << 32)); for (k = 0; k < 7; k++) disco(X * E_[k].t, Y * E_[k].t, E_[k].r, E_[k].cr, E_[k].cg, E_[k].cb, (int)(E_[k].a * lente * bordo)); cabe(3); ad(2); REG(0x47, (1ull << 16) | (2ull << 17)); REG(0x4E, 112ull | (1ull << 24)); }
}
/* antes do mapa, sem escrever no z: os predios cobrem o sol */
void solDesenha(void) {
    extern float solDir[3]; const float *d = solDir;
    if (chuva > .95f) return;
    float X = M[0][0] * d[0] + M[0][1] * d[1] + M[0][2] * d[2], Y = M[1][0] * d[0] + M[1][1] * d[1] + M[1][2] * d[2], W = M[2][0] * d[0] + M[2][1] * d[1] + M[2][2] * d[2];
    if (W < .15f) return;
    float x = X / W, y = Y / W, k = 1 - chuva;
    if (x < -520 || x > 520 || y < -460 || y > 460) return;
    cabe(8); ad(5); REG(0x00, 3 | (1 << 3) | (1 << 6)); REG(0x42, 0x48); REG(0x47, (1ull << 16) | (1ull << 17)); REG(0x4E, 112ull | (1ull << 24) | (1ull << 32)); REG(0x08, 0);
    if (noite) { disco(x, y, 46, 120, 130, 160, (int)(50 * k)); disco(x, y, 13, 215, 222, 235, (int)(125 * k)); }
    else { disco(x, y, 190, 255, 225, 150, (int)(46 * k)); disco(x, y, 66, 255, 240, 190, (int)(90 * k)); disco(x, y, 22, 255, 253, 235, (int)(128 * k)); }
    cabe(3); ad(1); REG(0x4E, 112ull | (1ull << 24));
}
void chuvaDesenha(void) {
    static float g[260][3]; static int pronto; static u32 antes; int i, n;
    u32 agora = ciclos(); float dt = (agora - antes) / 294912000.0f; antes = agora; if (dt > .05f) dt = .05f;
    if (chuva < .03f) return;
    if (!pronto) { u32 s = 777; pronto = 1; for (i = 0; i < 260 * 3; i++) { s = s * 1664525 + 1013904223; g[i / 3][i % 3] = (s >> 8) / 16777216.0f; } }
    n = (int)(260 * chuva);
    cabe(n * 5 + 8); ad(4); REG(0x00, 1 | (1 << 3) | (1 << 6)); REG(0x42, 0x44); REG(0x47, (1ull << 16) | (2ull << 17)); REG(0x4E, 112ull | (1ull << 24) | (1ull << 32));
    for (i = 0; i < n; i++) {
        float *q = g[i]; q[1] -= dt * 1.15f; if (q[1] < 0) q[1] += 1;
        float fx = q[0] * 24 - cx, fz = q[2] * 24 - cz; fx -= floorf(fx / 24) * 24; fz -= floorf(fz / 24) * 24;
        float x = cx + fx - 12, z = cz + fz - 12, y = cy - 5 + q[1] * 13;
        float W = M[2][0] * x + M[2][1] * y + M[2][2] * z + M[2][3], W2 = W + M[2][1] * .75f;
        if (W < .6f || W2 < .6f) continue;
        float X = M[0][0] * x + M[0][1] * y + M[0][2] * z + M[0][3], Y = M[1][0] * x + M[1][1] * y + M[1][2] * z + M[1][3];
        float X2 = X + M[0][1] * .75f, Y2 = Y + M[1][1] * .75f;
        if (fabsf(X) > 300 * W || fabsf(Y) > 300 * W) continue;
        u64 za = (u64)(u32)(16000000.0f * PERTO / W) << 32, zb = (u64)(u32)(16000000.0f * PERTO / W2) << 32;
        ad(4);
        REG(0x01, 0x3f80000000000000ull | 0x00e0d0c0ull); REG(0x05, xyz(X2 / W2, Y2 / W2) | zb);
        REG(0x01, 0x3f80000000000000ull | 0x58e0d0c0ull); REG(0x05, xyz(X / W, Y / W) | za);
    }
    cabe(4); ad(2); REG(0x42, 0x48); REG(0x4E, 112ull | (1ull << 24));
}

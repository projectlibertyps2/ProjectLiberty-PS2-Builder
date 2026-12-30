#include "engine.h"
#include "stats.h"
float chao(float x, float z, float teto); float telaEscura(void);
static int rblk = -1, rn;
static float rox, roz, rlado;
int vida = 100, colete = 0, dinheiro = 1500, minutos = 14 * 60 + 30; int diaSemana = 3; /* 0 = segunda; o jogo comeca na quinta */
const char *DIAS[7] = {"MON", "TUE", "WED", "THU", "FRI", "SAT", "SUN"};
void semanaAnda(void) { static int ant_ = -1; if (ant_ >= 0 && minutos < ant_ - 600) diaSemana = (diaSemana + 1) % 7; ant_ = minutos; } /* passou da meia-noite (andando o relogio, dormindo, no taxi...) */
int solo(float x, float z); int texNovo(void);
static u8 rpix[2][64 * 32]; static float nx_, nz_; static int linha = -1, lado_;
/* visor do celular: a foto esta de lado, entao linhas e letras descem junto com ela */
float foneV[8], inclX, inclY, inclH, inclS; static float incl(float x, float y) { return inclS ? (x - inclX) * inclS * (1 - (y - inclY) / inclH) : 0; }
static struct { int blk, w, h; } G_[39]; static u8 avanco[96]; int fonteOk;
void hudInicia(void) {
    static struct { TexD t; u8 px[64 * 32]; } b __attribute__((aligned(16)));
    static const u8 pal[16] = {34, 36, 40, 128, 96, 99, 104, 128, 172, 174, 176, 128, 128, 131, 136, 128};
    b.t.id = texNovo(); b.t.w = b.t.h = 64; memcpy(b.t.pal, pal, 16); texPega(&b.t); manda(); espera();
    if (tblk[b.t.id] >= 0) { rn = vaoT4(64, 64); lado_ = tblk[b.t.id] + BLOCO_TEX; }
    rlado = 192; rox = roz = 1e9;
    u8 *d = leTudo("HUD.DAT"), *q; int i; if (!d) return;
    memcpy(avanco, d, 96); q = d + 96;
    for (i = 0; i < 24; i++) {
        TexD *x = (TexD *)q; x->id = texNovo(); G_[i].w = x->w; G_[i].h = x->h; if (i >= 4) { q += (sizeof(TexD) + x->w * x->h / 2 + 15) & ~15; G_[i].blk = -1; continue; } /* r87: os logos vem do LOGOS.DAT e o mapa do MENU.DAT; estes so ocupavam a memoria de video */ q += texPega(x); manda(); espera();
        G_[i].blk = tblk[x->id] >= 0 ? tblk[x->id] + BLOCO_TEX : -1;
    }
    { u8 *e = leTudo("FONE.DAT"), *r = e; for (i = 24; e && i < 28; i++) { TexD *x = (TexD *)r; x->id = texNovo(); G_[i].w = x->w; G_[i].h = x->h; r += texPega(x); manda(); espera(); G_[i].blk = tblk[x->id] >= 0 ? tblk[x->id] + BLOCO_TEX : -1; } if (e) memcpy(foneV, r, 32); free(e); }
    { u8 *e = leTudo("FOGO.DAT"), *r = e; for (i = 28; e && i < 32; i++) { TexD *x = (TexD *)r; x->id = texNovo(); G_[i].w = x->w; G_[i].h = x->h; r += texPega(x); manda(); espera(); G_[i].blk = tblk[x->id] >= 0 ? tblk[x->id] + BLOCO_TEX : -1; } free(e); }
    { u8 *e = leTudo("GLASS.DAT"), *r = e; for (i = 32; e && i < 39; i++) { TexD *x = (TexD *)r; x->id = texNovo(); G_[i].w = x->w; G_[i].h = x->h; r += texPega(x); manda(); espera(); G_[i].blk = tblk[x->id] >= 0 ? tblk[x->id] + BLOCO_TEX : -1; } free(e); }
    free(d); fonteOk = G_[0].blk > 0 && G_[1].blk > 0; { void uiInicia(void); uiInicia(); }
}
/* logo da radio (LOGOS.DAT, preto e branco): so o da estacao de agora fica na memoria, no lugar do 4 do HUD.DAT. 1 = na tela */
int hudLogo(int r) {
    static struct { TexD t; u8 px[4096]; } lg __attribute__((aligned(64))); static int de = -1, ped = -1, id = -1; static volatile int est;
    if (de == r) return 1; if (est == 1) return 0;
    if (est == 2 && ped == r && lg.t.w == 128 && lg.t.h == 64) { if (id < 0) id = texNovo(); else texSolta(id); lg.t.id = id; texPega(&lg.t); G_[4].w = 128; G_[4].h = 64; G_[4].blk = tblk[id] >= 0 ? tblk[id] + BLOCO_TEX : -1; est = 0; de = G_[4].blk > 0 ? r : -1; return de == r; }
    ped = r; est = 0; pedePedaco("LOGOS.DAT", r * 6144, 80 + 4096, &lg, &est); return 0;
}
/* o minimapa e desenhado a partir da grade de ruas e calcadas, poucas linhas por quadro */
static float jx, jz; static int jb, jOk; int radarMapa(float *, float *, int *);
static void minimapa(void) {
    int k, i; if ((jOk = radarMapa(&jx, &jz, &jb))) return; /* r87: o mapa do radar do jogo; sem o RADAR.DAT vale o de antes */
    if (!lado_) return;
    if (linha < 0) {
        if (rblk >= 0 && fabsf(px - (rox + 96)) < 24 && fabsf(pz - (roz + 96)) < 24) return;
        nx_ = floorf(px / 3) * 3 - 96; nz_ = floorf(pz / 3) * 3 - 96; linha = 0;
    }
    for (k = 0; k < (rblk < 0 ? 16 : 3) && linha < 64; k++, linha++) {
        soloFalta = 0; for (i = 0; i < 64; i += 2) rpix[0][linha * 32 + i / 2] = solo(nx_ + i * 3 + 1.5f, nz_ + linha * 3 + 1.5f) | solo(nx_ + i * 3 + 4.5f, nz_ + linha * 3 + 1.5f) << 4;
        if (soloFalta) return; /* o pedaco do mapa ainda vem do disco: tenta de novo no proximo quadro */
    }
    if (linha == 64) {
        memcpy(rpix[1], rpix[0], sizeof rpix[0]); manda(); espera(); FlushCache(0);
        sobe(lado_, 2, 0x14, 64, 64, rpix[1], 2048); manda(); espera();
        rox = nx_; roz = nz_; rblk = lado_; linha = -1;
    }
}
/* texturas do HUD.DAT: 0-1 fonte, 2 anel do radar, 3 mira, 4-7 logos das radios, 8-23 mapa */
static inline u64 xy(float x, float y);
void desenhaB(int bl, int tw_, int th_, float x, float y, float w, float h, float u0, float v0, float u1, float v1, u32 rgba);
void sprite(int k, float x, float y, float w, float h, float u0, float v0, float u1, float v1, u32 rgba) {
    if (k >= 0 && k <= 27 && G_[k].blk > 0) desenhaB(G_[k].blk, G_[k].w, G_[k].h, x, y, w, h, u0, v0, u1, v1, rgba);
}
void desenhaB(int bl, int tw_, int th_, float x, float y, float w, float h, float u0, float v0, float u1, float v1, u32 rgba) {
    union { float f; u32 i; } a, b, c, d; a.f = u0 / tw_; b.f = v0 / th_; c.f = u1 / tw_; d.f = v1 / th_;
    cabe(14); ad(11); REG(0x3F, 0); REG(0x08, 5); REG(0x42, 0x44);
    REG(0x06, (u64)bl | (2ull << 14) | (0x14ull << 20) | ((u64)lg(tw_) << 26) | ((u64)lg(th_) << 30) | (1ull << 34) | ((u64)(bl + vaoT4(tw_, th_) - 1) << 37) | (1ull << 61));
    REG(0x00, 6 | (1 << 4) | (1 << 6)); REG(0x01, (u64)rgba | 0x3f80000000000000ull);
    REG(0x02, (u64)a.i | (u64)b.i << 32); REG(0x05, xy(x, y)); REG(0x02, (u64)c.i | (u64)d.i << 32); REG(0x05, xy(x + w, y + h)); REG(0x08, 0);
}
/* quadro de explosao, chama ou fumaca, de frente para a camera e atras do que estiver na frente */
extern float M[3][4];
void quadroFogo(int tex, int q, float x, float y, float z, float raio, u32 rgba, int soma) {
    int k = 28 + tex; float W = M[2][0] * x + M[2][1] * y + M[2][2] * z + M[2][3]; if (G_[k].blk <= 0 || W < 1 || W > 130) return;
    float X = (M[0][0] * x + M[0][1] * y + M[0][2] * z + M[0][3]) / W, Y = (M[1][0] * x + M[1][1] * y + M[1][2] * z + M[1][3]) / W, rr = raio * 340 / W, rx = rr * telaX * LARG / 512.0f; if (fabsf(X) > 800 + rx || fabsf(Y) > 700 + rr || rr > 900) return;
    float x0 = LARG / 2 + X - rx, x1 = x0 + 2 * rx, y0 = ALT / 2 + Y - rr, y1 = y0 + 2 * rr, u0 = (q & 1) * .5f + .004f, u1 = u0 + .492f, v0 = (q >> 1) * .5f + .004f, v1 = v0 + .492f; const float lx = -700, hx = LARG + 700, ly = -700, hy = ALT + 700; /* recorta no que o GS aceita */
    if (x0 < lx) { u0 += (u1 - u0) * (lx - x0) / (x1 - x0); x0 = lx; } if (x1 > hx) { u1 -= (u1 - u0) * (x1 - hx) / (x1 - x0); x1 = hx; } if (y0 < ly) { v0 += (v1 - v0) * (ly - y0) / (y1 - y0); y0 = ly; } if (y1 > hy) { v1 -= (v1 - v0) * (y1 - hy) / (y1 - y0); y1 = hy; }
    union { float f; u32 i; } a = {u0}, b = {v0}, c = {u1}, d = {v1}; int bl = G_[k].blk; u64 Z = (u64)(u32)(16000000.0f * PERTO / (W > 2.2f ? W - 1 : W)) << 32;
    cabe(18); ad(14); REG(0x3F, 0); REG(0x08, 5); REG(0x42, soma ? 0x48 : 0x44); REG(0x47, (1ull << 16) | (2ull << 17)); REG(0x4E, 112ull | (1ull << 24) | (1ull << 32));
    REG(0x06, (u64)bl | (2ull << 14) | (0x14ull << 20) | ((u64)lg(G_[k].w) << 26) | ((u64)lg(G_[k].h) << 30) | (1ull << 34) | ((u64)(bl + vaoT4(G_[k].w, G_[k].h) - 1) << 37) | (1ull << 61));
    REG(0x00, 6 | (1 << 4) | (1 << 6)); REG(0x01, (u64)rgba | 0x3f80000000000000ull); REG(0x02, (u64)a.i | (u64)b.i << 32); REG(0x05, xy(x0, y0) | Z); REG(0x02, (u64)c.i | (u64)d.i << 32); REG(0x05, xy(x1, y1) | Z); REG(0x08, 0); REG(0x4E, 112ull | (1ull << 24));
}
/* r86: quadrado com textura preso a uma superficie do mundo (trinca no vidro, furo na lata, tela quebrada). c: centro; u, v: meio lado de cada eixo */
void decalQuad2(int tex, float u0, float v0, float du, float dv, const float *c, const float *u, const float *v, u32 rgba); void decalQuad(int tex, float u0, float v0, float du, const float *c, const float *u, const float *v, u32 rgba) { decalQuad2(tex, u0, v0, du, du, c, u, v, rgba); }
void decalQuad2(int tex, float u0, float v0, float du, float dv, const float *c, const float *u, const float *v, u32 rgba) {
    static const s8 SG[4][2] = {{-1, -1}, {1, -1}, {-1, 1}, {1, 1}}; int k = 28 + tex, i, bl; u64 st[4], q_[4], v_[4]; if (G_[k].blk <= 0) return;
    for (i = 0; i < 4; i++) { float a = SG[i][0], b = SG[i][1], x = c[0] + u[0] * a + v[0] * b, y = c[1] + u[1] * a + v[1] * b, z = c[2] + u[2] * a + v[2] * b, W = M[2][0] * x + M[2][1] * y + M[2][2] * z + M[2][3], q, X, Y; union { float f; u32 i; } s, t, w; if (W < PERTO + .05f) return; q = 1 / W; X = (M[0][0] * x + M[0][1] * y + M[0][2] * z + M[0][3]) * q; Y = (M[1][0] * x + M[1][1] * y + M[1][2] * z + M[1][3]) * q; if (fabsf(X) > 1500 || fabsf(Y) > 1500) return;
        s.f = (u0 + du * (a * .5f + .5f)) * q; t.f = (v0 + dv * (b * .5f + .5f)) * q; w.f = q; st[i] = (u64)s.i | (u64)t.i << 32; q_[i] = (u64)rgba | (u64)w.i << 32; q *= 1.006f; if (q > 1 / PERTO) q = 1 / PERTO; v_[i] = (u64)(u16)(int)((2048 + X) * 16) | (u64)(u16)(int)((2048 + Y) * 16) << 16 | (u64)(u32)(16000000.0f * PERTO * q) << 32; }
    bl = G_[k].blk; cabe(24); ad(21); REG(0x3F, 0); REG(0x08, 5); REG(0x42, 0x44); REG(0x47, (1ull << 16) | (2ull << 17)); REG(0x4E, 112ull | (1ull << 24) | (1ull << 32));
    REG(0x06, (u64)bl | (2ull << 14) | (0x14ull << 20) | ((u64)lg(G_[k].w) << 26) | ((u64)lg(G_[k].h) << 30) | (1ull << 34) | ((u64)(bl + vaoT4(G_[k].w, G_[k].h) - 1) << 37) | (1ull << 61)); REG(0x00, 4 | (1 << 4) | (1 << 6));
    for (i = 0; i < 4; i++) { REG(0x02, st[i]); REG(0x01, q_[i]); REG(0x05, v_[i]); } REG(0x08, 0); REG(0x4E, 112ull | (1ull << 24));
}
/* pecas do mapa com zoom: janela de recorte do GS, quadro de textura cortado na janela e trecho de rua */
void corta_(float x, float y, float w, float h) { cabe(4); ad(1); REG(0x40, (u64)(int)x | (u64)(int)(x + w - 1) << 16 | (u64)(int)y << 32 | (u64)(int)(y + h - 1) << 48); }
void spriteCorta(int k, float x, float y, float w, float h, float x0, float y0, float x1, float y1, u32 c) { float u0 = .5f, v0 = .5f, u1 = 127.5f, v1 = 127.5f, du = 127 / w, dv = 127 / h, X1 = x + w, Y1 = y + h; if (x < x0) { u0 += (x0 - x) * du; x = x0; } if (y < y0) { v0 += (y0 - y) * dv; y = y0; } if (X1 > x1) { u1 -= (X1 - x1) * du; X1 = x1; } if (Y1 > y1) { v1 -= (Y1 - y1) * dv; Y1 = y1; } if (X1 > x && Y1 > y) sprite(k, x, y, X1 - x, Y1 - y, u0, v0, u1, v1, c); }
void linhaMapa(float x0, float y0, float x1, float y1, float l, u32 c) { float dx = x1 - x0, dy = y1 - y0, d = sqrtf(dx * dx + dy * dy); if (d < .5f || fabsf(x0) > 1500 || fabsf(x1) > 1500 || fabsf(y0) > 1500 || fabsf(y1) > 1500) return; float ax = dx / d * l * .35f, ay = dy / d * l * .35f, nx = -dy / d * l * .5f, ny = dx / d * l * .5f; x0 -= ax; y0 -= ay; x1 += ax; y1 += ay; cabe(8); ad(6); REG(0x00, 4 | (1 << 6)); REG(0x01, (u64)c | 0x3f80000000000000ull); REG(0x05, xy(x0 + nx, y0 + ny)); REG(0x05, xy(x0 - nx, y0 - ny)); REG(0x05, xy(x1 + nx, y1 + ny)); REG(0x05, xy(x1 - nx, y1 - ny)); }
static int largura0(const char *t);
int larguraTexto(const char *t) { if (!t) return 0; return (int)(largura0(t) * telaX + .5f); }
static int largura0(const char *t) {
    int w = 0; if (!fonteOk) return (int)strlen(t) * 8;
    for (; *t; t++) { int n = (u8)*t - 32; w += n >= 0 && n < 96 ? avanco[n] : 6; }
    return w;
}
int semSombra; /* 1: letra escura sobre fundo claro */
void escreve(float x, float y, float e, u32 rgba, const char *t) {
    float x0 = x; int passo; if (!t) return;
    for (passo = semSombra; passo < 2; passo++) {
        const char *q = t; x = x0 + (passo ? 0 : 1.5f);
        for (; *q; q++) {
            int n = (u8)*q - 32; if (n < 0 || n >= 96) { x += 6 * e * telaX; continue; }
            if (n) { int w = avanco[n] - 1, u = n % 8 * 16, v = n % 64 / 8 * 16; sprite(n / 64, x, y + incl(x, y) + (passo ? 0 : 1.5f), w * e * telaX, 16 * e, u + .5f, v + .5f, u + w, v + 15.5f, passo ? rgba : 0x70000000u); }
            x += avanco[n] * e * telaX;
        }
    }
}
void escreveM(float x, float y, float sx, float sy, u32 rgba, const char *t) { /* small capitals of the menu (help, clock, names of the buttons), sizes of frontend.dat */
    float k = sx * LARG / 204.8f, h = .0955f * sy * ALT; for (; *t; t++) { int n = (u8)*t - 32; if (n < 0 || n >= 96) { x += 6 * k; continue; } if (n) { int w = avanco[n] - 1, u = n % 8 * 16, v = n % 64 / 8 * 16; sprite(n / 64, x, y, w * k, h, u + .3f, v + .3f, u + w, v + 15.7f, rgba); } x += avanco[n] * k; }
}
float larguraM(float sx, const char *t) { return largura0(t) * sx * LARG / 204.8f; }
static inline u64 xy(float x, float y) { return (u64)(u16)((2048 - LARG / 2 + x) * 16) | ((u64)(u16)((2048 - ALT / 2 + y) * 16) << 16); }
static void ret(int x, int y, int w, int h, u8 r, u8 g, u8 b, u8 a) {
    cabe(6); ad(4); REG(0x00, 6 | (1 << 6)); REG(0x01, (u64)r | (u64)g << 8 | (u64)b << 16 | (u64)a << 24 | 0x3f80000000000000ull);
    REG(0x05, xy(x, y)); REG(0x05, xy(x + w, y + h));
}
void retangulo(float x, float y, float w, float h, int r_, int g_, int b_, int a_) {
    if (inclS && w > 13) { float s_ = inclS, i; for (i = 0; i < w; i += 12) { float y_ = y + incl(x + i, y); inclS = 0; retangulo(x + i, y_, i + 12 > w ? w - i : 12, h, r_, g_, b_, a_); inclS = s_; } return; }
    cabe(8); ad(2); REG(0x42, 0x44); REG(0x47, (1ull << 16) | (1ull << 17)); ret((int)x, (int)y, (int)w, (int)h, r_, g_, b_, a_);
}
void caixa(int x, int y, int w, int h, int a) {
    cabe(4); ad(2); REG(0x42, 0x44); REG(0x47, (1ull << 16) | (1ull << 17)); ret(x, y, w, h, 0, 0, 0, a);
}
void disco_(float x, float y, float rx, float ry, int r, int g, int b) {
    int i; cabe(40); ad(3 + 18); REG(0x42, 0x44); REG(0x00, 5 | (1 << 6)); REG(0x01, (u64)r | (u64)g << 8 | (u64)b << 16 | 0x3f80000080000000ull); REG(0x05, xy(x, y));
    for (i = 0; i <= 16; i++) REG(0x05, xy(x + cosf(i * PI / 8) * rx, y + sinf(i * PI / 8) * ry));
}
/* marcador: disco com contorno e a letra do lugar ou do amigo */
void bolha(float x, float y, float raio, const Marca *m) {
    float k = LARG / 512.0f * telaX, e = raio / 10 * k * (m->nome[1] ? .78f : 1); int claro = m->r + m->g + m->b > 380;
    disco_(x, y, (raio + 1.6f) * k, raio + 1.6f, 8, 10, 14); disco_(x, y, raio * k, raio, m->r, m->g, m->b);
    if (raio > 5) { float gap = m->nome[1] ? 1.6f * k : 0, w = largura0(m->nome) * e + gap, x0 = x - w / 2; const char *q = m->nome; for (; *q; q++) { int n = (u8)*q - 32, u = n % 8 * 16, v = n % 64 / 8 * 16, a = avanco[n] - 1; sprite(n / 64, x0, y - 8 * e / k, a * e, 16 * e / k, u + .5f, v + .5f, u + a, v + 15.5f, claro ? 0x80101010 : 0x80808080); x0 += avanco[n] * e + gap; } }
}
/* o jogador: ponta para onde a camera olha; ang 0 = para cima */
void seta(float x, float y, float raio, float ang) {
    static const float F_[4][2] = {{0, -1.15f}, {.8f, .9f}, {0, .45f}, {-.8f, .9f}}; int i, p_; float s = sinf(ang), c = cosf(ang), k = LARG / 512.0f * telaX;
    for (p_ = 0; p_ < 2; p_++) {
        float r = p_ ? raio : raio * 1.45f; cabe(12); ad(6); REG(0x00, 5); REG(0x01, p_ ? 0x3f80000080ffffffull : 0x3f800000800e0a08ull);
        for (i = 0; i < 4; i++) { int j = (i + 2) & 3; float a = F_[j][0] * r, b = F_[j][1] * r; REG(0x05, xy(x + (a * c - b * s) * k, y + a * s + b * c)); }
    }
}
static void radar(int ex, int ey, int rx, int ry, float alcance) {
    float s = sinf(yaw), c = cosf(yaw); int i; union { float f; u32 i; } S, T;
    cabe(48); ad(36); REG(0x00, 5 | (1 << 6)); REG(0x01, 0x3f80000058000000ull); REG(0x05, xy(ex, ey));
    for (i = 0; i <= 32; i++) REG(0x05, xy(ex + cosf(i * PI / 16) * (rx + 3), ey + sinf(i * PI / 16) * (ry + 3)));
    int bl_ = jOk > 0 ? jb : rblk; float ox_ = jOk > 0 ? jx : rox, oz_ = jOk > 0 ? jz : roz; if (bl_ < 0) return;
    cabe(82); ad(73);
    REG(0x3F, 0); REG(0x08, 5);
    REG(0x06, (u64)bl_ | (2ull << 14) | (0x14ull << 20) | ((jOk ? 7ull : 6ull) << 26) | ((jOk ? 7ull : 6ull) << 30) | (1ull << 34) | ((u64)(bl_ + (jOk ? vaoT4(128, 128) : rn) - 1) << 37) | (1ull << 61));
    REG(0x00, 5 | (1 << 4) | (1 << 6)); REG(0x01, jOk ? 0x3f8000006ca0a0a0ull : 0x3f80000080808080ull);
    for (i = -1; i <= 32; i++) {
        float dx = i < 0 ? 0 : cosf(i * PI / 16), dy = i < 0 ? 0 : sinf(i * PI / 16);
        float wx = px + alcance * (-dx * c - dy * s), wz = pz + alcance * (dx * s - dy * c);
        S.f = (wx - ox_) / rlado; T.f = (wz - oz_) / rlado;
        REG(0x02, (u64)S.i | (u64)T.i << 32); REG(0x05, xy(ex + dx * rx, ey + dy * ry));
    }
    cabe(4); ad(1); REG(0x08, 0);
    {   Marca m[12]; int n = marcas(m, 12);
        for (i = 0; i < n; i++) { /* longe demais fica preso na borda */
            float wx = m[i].x - px, wz = m[i].z - pz, dx = (wz * s - wx * c) / alcance, dy = (-wx * s - wz * c) / alcance, d = sqrtf(dx * dx + dy * dy), raio = m[i].nome[0] ? 9 : 4;
            if (d > .86f) { if (!m[i].nome[0]) continue; dx *= .86f / d; dy *= .86f / d; }
            bolha(ex + dx * rx, ey + dy * ry, raio, &m[i]);
        }
    }
    seta(ex, ey, 7, atan2f(sinf(yaw - rumo), cosf(yaw - rumo)));
}
static void arco(float ex, float ey, float rx, float ry, float a0, float a1, int sent, u8 r, u8 g, u8 b) {
    int i, n = 20; (void)sent; if (fabsf(a1 - a0) < .01f) return;
    cabe(n * 2 + 8); ad(2 + (n + 1) * 2); REG(0x00, 4 | (1 << 6)); REG(0x01, (u64)r | (u64)g << 8 | (u64)b << 16 | 0x3f80000078000000ull);
    for (i = 0; i <= n; i++) { float t = a0 + (a1 - a0) * i / n, c = cosf(t), si = sinf(t); REG(0x05, xy(ex + c * rx, ey + si * ry)); REG(0x05, xy(ex + c * (rx + 6), ey + si * (ry + 6))); }
}
void estrela(float x, float y, float raio, int cheia) {
    int i; cabe(48); ad(2 + 12); REG(0x00, 5 | (1 << 6)); REG(0x01, cheia ? 0x3f80000080f0f0f0ull : 0x3f80000048101010ull); REG(0x05, xy(x, y));
    for (i = 0; i <= 10; i++) { float t = i * PI / 5 - PI / 2, k = i & 1 ? raio * .46f : raio; REG(0x05, xy(x + cosf(t) * k, y + sinf(t) * k * 1.07f)); }
}
int filtroFrio = 1; /* filtro de cor frio, sutil: um veu azul translucido por cima da cena (uma passada do GS, sem tocar nas texturas) */
#include "zones.h"
float zonaMostra; /* D-pad para baixo: bairro (e o carro) no canto direito por 4 s */
int zonaQual(float x, float z) { int i, m = -1; float ma = 1e12f; for (i = 0; i < (int)(sizeof ZONA / sizeof *ZONA); i++) if (x >= ZONA[i][0] && x <= ZONA[i][2] && z >= ZONA[i][1] && z <= ZONA[i][3]) { float a = (float)(ZONA[i][2] - ZONA[i][0]) * (ZONA[i][3] - ZONA[i][1]); if (a < ma) { ma = a; m = ZONA[i][4]; } } return m; }
const char *zonaNome(float x, float z) { int i, m = -1; float ma = 1e12f; for (i = 0; i < (int)(sizeof ZONA / sizeof *ZONA); i++) if (x >= ZONA[i][0] && x <= ZONA[i][2] && z >= ZONA[i][1] && z <= ZONA[i][3]) { float a = (float)(ZONA[i][2] - ZONA[i][0]) * (ZONA[i][3] - ZONA[i][1]); if (a < ma) { ma = a; m = i; } } return m < 0 ? "Liberty City" : ZNOME[ZONA[m][4]]; }
static const char *CARRO_[] = {"Admiral", "Taxi", "Banshee", "Bobcat", "Police Cruiser", "Oracle", "Merit", "Roman's Cab", "Sabre GT", "Dukes", "Emperor", "Stratum", "Sentinel", "PMP 600", "Cavalcade", "Washington", "Esperanto", "Futo", "Sultan", "Ingot", "Pony", "Ambulance", "Fire Truck", "Infernus", "Comet", "Minivan", "Patriot", "Landstalker", "Schafter", "Vigero", "Burrito", "Feroci", "Cabby", "Primo", "Mule",
    "Turismo", "Super GT", "Coquette", "Sultan RS", "Feltzer", "Cognoscenti", "Stretch", "Huntley Sport", "Habanero", "Rancher", "Rebla", "Premier", "Presidente", "Perennial", "Manana", "Marbella", "Lokus", "Hakumai", "Dilettante", "Intruder", "Uranus", "Willard", "Vincent", "Virgo", "Voodoo", "Ruiner", "Peyote", "Blista Compact", "DF8-90", "Buccaneer", "Faction", "Fortune", "Solair", "Pinnacle", "Chavos", "Stallion", "Speedo", "Moonbeam", "Steed", "Boxville", "Benson", "Yankee", "Biff", "Packer", "Phantom", "Flatbed", "Trashmaster", "Securicar", "Mr Tasty", "Romero", "NOOSE Cruiser", "Bus", "NOOSE Stockade"};
const char *carroNome(int t) { return t >= 0 && t < (int)(sizeof CARRO_ / sizeof *CARRO_) ? CARRO_[t] : "Car"; }
static void zonaHud(void) {
    extern int dirigindo; int carroTipo(int); float a; const char *n; if (zonaMostra <= 0 || interior) return; zonaMostra -= dtQuadro; a = zonaMostra > .5f ? 1 : zonaMostra * 2;
    { float e = LARG / 512.0f, R = LARG * (tela169 ? .929f : .905f); void titulo(float, float, float, u32, const char *); float larguraTitulo(const char *); n = zonaNome(px, pz); titulo(R - larguraTitulo(n) * .85f * e, ALT * .835f - 8, .85f * e, ((u32)(a * 128) << 24) | 0x707070, n);
    if (dirigindo >= 0) { int t_ = carroTipo(dirigindo); const char *c_ = carroNome(t_); escreve(R - larguraTexto(c_) * e, ALT * .795f - 14, e, ((u32)(a * 128) << 24) | 0x9a9a9a, c_); } }
}
/* r87: canto de cima, nas medidas do hud.dat do jogo para televisao de tubo: hora, dinheiro nos algarismos contornados, o que entrou ou saiu, estrelas, arma e municao, um embaixo do outro */
float hudDir(void) { return LARG * (tela169 ? .929f : .905f); } float hudY;
static void hudCanto(void) {
    static int ant = -1 << 30, dif; static float tDif; char s[32]; float R = hudDir(), e = LARG / 512.0f; void digitos(float, float, float, u32, const char *);
    sprintf(s, "%s %02d:%02d", DIAS[diaSemana], minutos / 60, minutos % 60); escreve(R - larguraTexto(s) * .85f * e, 15, .85f * e, 0x70c8c8c8, s); hudY = 31;
    if (ant == -1 << 30) ant = dinheiro; if (dinheiro != ant) { dif = tDif > 0 ? dif + dinheiro - ant : dinheiro - ant; tDif = 3.5f; ant = dinheiro; } sprintf(s, dinheiro < 0 ? "-$%d" : "$%d", dinheiro < 0 ? -dinheiro : dinheiro); digitos(R, hudY, .72f * e, 0x80787878, s); hudY += 23;
    if (tDif > 0) { int a; tDif -= dtQuadro; a = tDif > .5f ? 128 : (int)(tDif * 256); if (a < 0) a = 0; sprintf(s, "%c$%d", dif < 0 ? '-' : '+', dif < 0 ? -dif : dif); if (dif) digitos(R, hudY, .58f * e, (u32)a << 24 | (dif < 0 ? 0x3c3c86 : 0x5a7e54), s); hudY += 19; }
    policiaHud(); armasHud();
}
void hud(void) {
    { void statsAnda(void); if (!pausado) statsAnda(); }
    { int showParte(void); void showHud(void); if (showParte() >= 0 && !pausado) { showHud(); return; } } /* cena do Perestroika: tela limpa, como no jogo */
    char s[32]; static int q; /* o filtro frio agora e uma passada de cor no acabamento da imagem (renderer.c, posTela) */ if (pausado) { float menuFade(void), f_; menuHud(); if ((f_ = menuFade()) > 0) caixa(0, 0, LARG, ALT, (int)(f_ * 128)); return; }
    extern int hudOn, radarOn; if (!interior && radarOn) minimapa();
    if (segundos - q >= 2) { q = segundos; minutos = (minutos + 1) % 1440; }
    /* noite das 20h as 6h; dentro dos tuneis o mapa continua com a luz do dia */
    {   static const s16 TUN[][2] = {{1013,-1307},{1506,338},{2273,277},{2313,229},{2198,289},{996,-8},{-427,189},{-756,-168},{-1075,-74},{161,1416},{24,1443},{-57,1395},{75,1403},{-384,-592},{-483,20},{-555,-150},{-213,-721}};
        static int f;
        if (terceira) noite = minutos < 6 * 60 || minutos >= 20 * 60;
        if (!noite) luzDia = 0;
        else if (++f % 10 == 0) {
            int i; luzDia = 0;
            for (i = 0; i < 17 && !luzDia; i++) if (fabsf(px - TUN[i][0]) < 130 && fabsf(pz - TUN[i][1]) < 130) luzDia = chao(px, pz, py + 14) > py + 2.6f;
        }
    }
    cabe(6); ad(2); REG(0x42, 0x44); REG(0x47, (1ull << 16) | (1ull << 17));
    { int storyCine(void); void missionHud(void); if (storyCine()) { missionHud(); semanaAnda(); goto fades; } }
    int storyNoRadar(void); if (radarOn && !storyNoRadar()) {   float ex = (29 + 49 * telaX) * LARG / 512.0f, ey = ALT - 86, rx = 49 * telaX * LARG / 512.0f, ry = 52;
        if (!interior) radar((int)ex, (int)ey, (int)rx, (int)ry, 70);
        extern int estrelas; if (!interior && estrelas) { /* area de busca: para cada direcao do radar, o trecho que cai dentro do circulo */
            extern float buscaX, buscaZ, buscaRaio(void); float A_ = 70, R = buscaRaio(), s_ = sinf(yaw), c_ = cosf(yaw), ox = px - buscaX, oz = pz - buscaZ, a0_ = 0, b0_ = 0; int i_, azul = quadroN >> 4 & 1;
            for (i_ = 0; i_ <= 32; i_++) {
                float dx = cosf(i_ * PI / 16), dy = sinf(i_ * PI / 16), wx = -dx * c_ - dy * s_, wz = dx * s_ - dy * c_, b = ox * wx + oz * wz, q = b * b - (ox * ox + oz * oz - R * R), a1_ = 0, b1_ = 0;
                if (q > 0) { q = sqrtf(q); a1_ = -b - q; b1_ = -b + q; if (a1_ < 0) a1_ = 0; if (b1_ > A_) b1_ = A_; if (b1_ < a1_) a1_ = b1_ = 0; }
                if (i_ && b0_ + b1_ > a0_ + a1_) { float ax_ = cosf((i_ - 1) * PI / 16), ay_ = sinf((i_ - 1) * PI / 16); cabe(8); ad(7); REG(0x42, 0x44); REG(0x00, 4 | (1 << 6)); REG(0x01, azul ? 0x3f80000038e06028ull : 0x3f800000382828e0ull);
                    REG(0x05, xy(ex + ax_ * rx * a0_ / A_, ey + ay_ * ry * a0_ / A_)); REG(0x05, xy(ex + ax_ * rx * b0_ / A_, ey + ay_ * ry * b0_ / A_)); REG(0x05, xy(ex + dx * rx * a1_ / A_, ey + dy * ry * a1_ / A_)); REG(0x05, xy(ex + dx * rx * b1_ / A_, ey + dy * ry * b1_ / A_)); }
                a0_ = a1_; b0_ = b1_;
            }
        }
        int minijogo(void); if (!minijogo()) {
        arco(ex, ey, rx + 1, ry + 1, PI / 2 + .12f, PI * 1.5f - .12f, 1, 30, 60, 26);
        arco(ex, ey, rx + 1, ry + 1, PI / 2 + .12f, PI / 2 + .12f + (PI - .24f) * vida / 100.0f, 1, 110, 190, 84);
        arco(ex, ey, rx + 1, ry + 1, PI / 2 - .12f, -PI / 2 + .12f, -1, 22, 46, 66);
        if (colete > 0) arco(ex, ey, rx + 1, ry + 1, PI / 2 - .12f, PI / 2 - .12f - (PI - .24f) * colete / 100.0f, -1, 86, 160, 224);
        sprite(2, ex - rx * 1.24f, ey - ry * 1.24f, rx * 2.48f, ry * 2.48f, 0, 0, G_[2].w, G_[2].h, 0x80808080); }
    }
    zonaHud(); { void lavagemHud(void), bancaHud(void); lavagemHud(); bancaHud(); } { void armariaDesenha(void); armariaDesenha(); } { extern void gestosHud(void); gestosHud(); } somHud(); vidaHud(); { void acaoHud(void), passeioHud(void); acaoHud(); passeioHud(); } interiorHud();
    semanaAnda(); { int minijogo(void); if (!minijogo() && hudOn) hudCanto(); } { void ajudaDesenha(void), arteAnda(void); ajudaDesenha(); arteAnda(); }
    { void webDesenha(void); webDesenha(); }
    fades:
    { float a = telaEscura(); extern float taxiEscuro(void); float menuFade(void); if (taxiEscuro() > a) a = taxiEscuro(); if (menuFade() > a) a = menuFade(); { float missionFade(void); if (missionFade() > a) a = missionFade(); } { extern float cenaEscuro; if (cenaEscuro > a) a = cenaEscuro; } if (a > 0) caixa(0, 0, LARG, ALT, (int)(a * 128)); }
}

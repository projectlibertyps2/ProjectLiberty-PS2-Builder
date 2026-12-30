/* r87: art of the interface (UI.DAT, WICON.DAT, BOWL.DAT, RADAR.DAT, all made by engine/tools/interface.py from the player's copy).
   Every group is read when something asks for it, lives only in the video memory and leaves a second after the last use; the digits of the money and the buttons stay. */
#include "engine.h"
#define BIG (80 + 8192)
#define A64 __attribute__((aligned(64)))
int texNovo(void); void desenhaB(int bl, int tw_, int th, float x, float y, float w, float h, float u0, float v0, float u1, float v1, u32 rgba);
typedef struct { const char *file; u32 off, step; int size, nt, keep; int id; s16 blk[8]; u8 *b; volatile int st; u32 last; int have, ask; } Art;
static Art A_[] = {
    {"UI.DAT", 64, 0, 2 * BIG, 2, 0}, /* 0 letters of the titles */
    {"UI.DAT", 64 + 2 * BIG, 0, 80 + 4096, 1, 1}, /* 1 digits */
    {"UI.DAT", 64 + 2 * BIG + 4176, 0, BIG, 1, 0}, /* 2 icons */
    {"UI.DAT", 64 + 3 * BIG + 4176, 0, 80 + 2048, 1, 1}, /* 3 buttons */
    {"MENU.DAT", 2048, 0, 6 * BIG, 6, 0}, /* 4 pause menu: letters, blips, buttons (menu_art.py) */
    {"WICON.DAT", 0, 6144, 4176, 1, 0}, /* 5 weapon */
    {"BOWL.DAT", 0, 18432, 2 * BIG, 2, 0}, /* 6 screen of the bowling alley */
    {"MENU.DAT", 2048 + 6 * BIG, 0, 2 * BIG + 2 * 4176, 4, 0}, /* 7 the pad */
#define MAPT (2048 + 8 * BIG + 2 * 4176)
    {"MENU.DAT", MAPT, 0, 8 * BIG, 8, 0}, {"MENU.DAT", MAPT + 8 * BIG, 0, 8 * BIG, 8, 0}, {"MENU.DAT", MAPT + 16 * BIG, 0, 8 * BIG, 8, 0}, {"MENU.DAT", MAPT + 24 * BIG, 0, 8 * BIG, 8, 0}, /* 8 to 11 the map of the menu */
    {"SCOPE.DAT", 0, 0, 2 * BIG, 2, 0}, /* 12 marks of the rifle scope */
};
#define NA ((int)(sizeof A_ / sizeof *A_))
static u8 adv[64]; static u8 onde[96]; int uiOk;
static void sobeArte(Art *a) {
    int i; u8 *q = a->b; if (a->have >= 0) for (i = 0; i < a->nt; i++) texSolta(a->id + i); else if (a->id < 0) { a->id = texNovo(); for (i = 1; i < a->nt; i++) texNovo(); }
    for (i = 0; i < a->nt; i++) { TexD *x = (TexD *)q; x->id = a->id + i; q += texPega(x); a->blk[i] = tblk[x->id] >= 0 ? tblk[x->id] + BLOCO_TEX : -1; } manda(); espera(); free(a->b); a->b = 0; a->have = a->ask; a->st = 0;
}
int arte(int g, int which) { /* 1: on the video memory, ready to draw */
    Art *a = &A_[g]; if (!uiOk || which < 0) return 0; a->last = quadroN;
    if (a->st == 2) { if (a->ask == which) sobeArte(a); else { free(a->b); a->b = 0; a->st = 0; } }
    if (a->have == which) return a->blk[0] > 0; if (a->st == 1) return 0; if (a->b) { free(a->b); a->b = 0; } /* the reader gave up */
    if (!(a->b = memalign(64, (a->size + 2111) & ~63))) return 0; a->ask = which; a->st = 0; if (!pedePedaco(a->file, a->off + which * a->step, a->size, a->b, &a->st)) { free(a->b); a->b = 0; a->st = 0; } return 0;
}
void arteJa(int g, int which) { /* for the loading screens: waits for it */
    int leParte(const char *, u32, u32, u8 *); Art *a = &A_[g]; if (!uiOk || a->have == which || a->st == 1) return; free(a->b); if (!(a->b = memalign(64, (a->size + 2111) & ~63))) return; a->ask = which; if (leParte(a->file, a->off + which * a->step, a->size, a->b)) sobeArte(a); else { free(a->b); a->b = 0; } a->last = quadroN;
}
void arteAnda(void) { int g, i; for (g = 0; g < NA; g++) { Art *a = &A_[g]; if (a->keep || a->have < 0 || a->st == 1 || quadroN - a->last < 45) continue; for (i = 0; i < a->nt; i++) texSolta(a->id + i); a->have = -1; } }
static const char TIT[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789!$&'().:?-,/%+", DIN[] = "$0123456789:+-";
void uiInicia(void) { static u8 s_[2048] A64; int i, leParte(const char *, u32, u32, u8 *); for (i = 0; i < NA; i++) A_[i].id = A_[i].have = -1; if (!leParte("UI.DAT", 0, 64, s_)) return; memcpy(adv, s_, 64); memset(onde, 255, 96); for (i = 0; TIT[i]; i++) onde[TIT[i] - 32] = i; uiOk = 1; arteJa(1, 0); arteJa(3, 0); }
float larguraTitulo(const char *t) { float w = 0; for (; *t; t++) { int c = *t >= 'a' && *t <= 'z' ? *t - 32 : *t; c = c < 32 || c > 127 ? 255 : onde[c - 32]; w += c == 255 ? 8 : adv[c]; } return w * telaX; }
/* title in the condensed face of the game, 32 dots high at scale 1 */
void titulo(float x, float y, float e, u32 rgba, const char *t) {
    if (!arte(0, 0)) return; for (; *t; t++) { int c = *t >= 'a' && *t <= 'z' ? *t - 32 : *t; c = c < 32 || c > 127 ? 255 : onde[c - 32]; if (c == 255) { x += 8 * e * telaX; continue; }
        { int w = adv[c] - 1, u = c % 8 * 16, v = c % 32 / 8 * 32; if (A_[0].blk[c / 32] > 0) desenhaB(A_[0].blk[c / 32], 128, 128, x, y, w * e * telaX, 32 * e, u + .3f, v + .3f, u + w, v + 31.7f, rgba); x += adv[c] * e * telaX; } }
}
/* outlined digits of the money ($ 0-9 : + -); xr is the right edge */
void digitos(float xr, float y, float e, u32 rgba, const char *t) {
    float w = 0; const char *q, *p_; if (!arte(1, 0)) { escreve(xr - larguraTexto(t) * e * 1.6f, y, e * 1.6f, rgba, t); return; }
    for (q = t; *q; q++) w += (p_ = strchr(DIN, *q)) ? adv[50 + (p_ - DIN)] - 1.5f : 6; xr -= w * e * telaX;
    for (q = t; *q; q++) { if (!(p_ = strchr(DIN, *q))) { xr += 6 * e * telaX; continue; } { int c = p_ - DIN, a = adv[50 + c]; desenhaB(A_[1].blk[0], 128, 64, xr, y, a * e * telaX, 32 * e, c % 8 * 16, c / 8 * 32 + .3f, c % 8 * 16 + a, c / 8 * 32 + 31.7f, rgba); xr += (a - 1.5f) * e * telaX; } }
}
int estrelaArte(float x, float y, float l, int cheia, u32 rgba) { if (!arte(1, 0)) return 0; desenhaB(A_[1].blk[0], 128, 64, x, y, l * telaX, l, cheia ? 112 : 96, 32, cheia ? 128 : 112, 48, rgba); return 1; }
void icone(int k, float x, float y, float l, u32 rgba) { if (arte(2, 0)) desenhaB(A_[2].blk[0], 128, 128, x, y, l * telaX, l, k % 4 * 32 + .5f, k / 4 * 32 + .5f, k % 4 * 32 + 31.5f, k / 4 * 32 + 31.5f, rgba); }
void botao(int k, float x, float y, float l, u32 rgba) { if (arte(3, 0)) desenhaB(A_[3].blk[0], 128, 32, x, y, l * telaX, l, k * 32, 0, k * 32 + 32, 32, rgba); }
int armaIcone(int k, float x, float y, float w, float h, u32 rgba) { if (!arte(5, k)) return 0; desenhaB(A_[5].blk[0], 128, 64, x, y, w * telaX, h, 0, 0, 128, 64, rgba); return 1; }
int scopeArt(void) { float W = LARG, H = ALT; if (!arte(12, 0)) return 0; desenhaB(A_[12].blk[0], 128, 128, .264f * W, .585f * H, .173f * W, .233f * H, .5f, .5f, 127.5f, 127.5f, 0x80000000u); desenhaB(A_[12].blk[1], 128, 128, .410f * W, .500f * H, .180f * W, .210f * H, .5f, .5f, 127.5f, 127.5f, 0x80000000u); return 1; } /* places of hud.dat: HUD_WEAPON_SCOPE_BIT_1 and 2 */
int cartao(int k, float x, float y, float w, float h, u32 rgba) { if (!arte(6, k)) return 0; desenhaB(A_[6].blk[0], 128, 128, x, y, w / 2, h, 0, 0, 128, 128, rgba); desenhaB(A_[6].blk[1], 128, 128, x + w / 2, y, w / 2, h, 0, 0, 128, 128, rgba); return 1; }
/* pause menu of the game: letters (Helvetica Bold), blips, buttons, pad and map of MENU.DAT. x, y, w, h in dots of the screen; sx, sy are the text sizes written in frontend.dat */
static u8 mh[2048] A64; static int mhOk;
int menuPronto(void) { int leParte(const char *, u32, u32, u8 *); if (!mhOk) mhOk = leParte("MENU.DAT", 0, 2048, mh) && !memcmp(mh, "MENU", 4) ? 1 : -1; return mhOk > 0 && arte(4, 0); }
float menuLargura(float sx, const char *t) { float w = 0; for (; *t; t++) { int n = (u8)*t - 32; w += n >= 0 && n < 96 ? mh[8 + n] : 10; } return w * sx * LARG / 512; }
#define LINHA_ .0955f /* height of a cell of the letters, in screens, for size 1 */
float menuEscreve(float x, float y, float sx, float sy, u32 rgba, const char *t) {
    float k = sx * LARG / 512, h = LINHA_ * sy * ALT; for (; *t; t++) { int n = (u8)*t - 32, a; if (n < 0 || n > 95) n = 0; a = mh[8 + n]; if (n && A_[4].blk[n / 32] > 0) { float w = a < 31 ? a + 1 : 32; desenhaB(A_[4].blk[n / 32], 128, 128, x, y, w * k, h, n % 8 * 16 + .2f, n % 32 / 8 * 32 + .3f, n % 8 * 16 + w / 2 - .2f, n % 32 / 8 * 32 + 31.7f, rgba); } x += a * k; } return x;
}
void menuBlip(int i, float x, float y, float h, u32 rgba) { float w = h * .857f * telaX * LARG / 512; int u = i % 4 * 32, v = i % 16 / 4 * 32; if (A_[4].blk[3 + i / 16] > 0) desenhaB(A_[4].blk[3 + i / 16], 128, 128, x - w / 2, y - h / 2, w, h, u + .5f, v + .5f, u + 31.5f, v + 31.5f, rgba); } /* centred */
float menuBotao(int i, float x, float y, float h, u32 rgba) { float w = h * .857f * telaX * LARG / 512; int u = i % 4 * 32, v = i / 4 * 32; if (A_[4].blk[5] > 0) desenhaB(A_[4].blk[5], 128, 128, x, y - h / 2, w, h, u + .5f, v + .5f, u + 31.5f, v + 31.5f, rgba); return w; }
int menuPad(float x, float y, float w, float h, u32 rgba) { int i; if (!*(u16 *)(mh + 6) || !arte(7, 0)) return 0; for (i = 0; i < 4; i++) desenhaB(A_[7].blk[i], 128, i < 2 ? 128 : 64, x + (i & 1) * w / 2, y + (i >> 1) * h * 2 / 3, w / 2 + .3f, (i < 2 ? h * 2 / 3 : h / 3) + .3f, .5f, .5f, 127.5f, i < 2 ? 127.5f : 63.5f, rgba); return 1; }
/* the map: 5.8268 m a dot, aligned with the radar; x0..y1 is the window, e = dots of the screen for each dot of the map */
void menuMapa(float mx, float mz, float cx_, float cy_, float ex, float ey, float x0, float y0, float x1, float y1, u32 rgba) {
    int i, n = *(u16 *)(mh + 4); float ou = (mx + 2807) / 5.8268f, ov = (mz + 2385) / 5.8268f; for (i = 0; i < n && i < 32; i++) { float x = cx_ + (116 + mh[104 + i * 2] * 128 - ou) * ex, y = cy_ + (128 + mh[105 + i * 2] * 128 - ov) * ey, X = x + 128 * ex, Y = y + 128 * ey, a = 0, b = 0, c = 128, d = 128;
        if (!arte(8 + i / 8, 0)) continue; if (X <= x0 || Y <= y0 || x >= x1 || y >= y1 || A_[8 + i / 8].blk[i % 8] <= 0) continue;
        if (x < x0) { a = (x0 - x) / ex; x = x0; } if (y < y0) { b = (y0 - y) / ey; y = y0; } if (X > x1) { c = 128 - (X - x1) / ex; X = x1; } if (Y > y1) { d = 128 - (Y - y1) / ey; Y = y1; } if (a < .5f) a = .5f; if (b < .5f) b = .5f; if (c > 127.5f) c = 127.5f; if (d > 127.5f) d = 127.5f; desenhaB(A_[8 + i / 8].blk[i % 8], 128, 128, x, y, X - x, Y - y, a, b, c, d, rgba); }
}
/* help text of the game: dark box at the top left, with the picture of the button */
static char help[4][72]; static int nHelp;
void ajuda(const char *s) { int i; if (!*s) return; for (i = 0; i < nHelp; i++) if (!strcmp(help[i], s)) return; if (nHelp < 4) { strncpy(help[nHelp], s, 71); nHelp++; } }
/* line of text where "X:" "O:" "Square:" "Triangle:" become the picture of the button; returns where it ended */
float dicaBotoes(float X, float y, float s, int a, u32 cor, const char *q) {
    static const struct { const char *t; int k; } B[] = {{"X:", 0}, {"O:", 1}, {"Square:", 2}, {"Triangle:", 3}}; float e = LARG / 512.0f; int k; u32 c = (u32)a << 24 | (cor & 0xffffff);
    while (*q) { int d = 1 << 30, m = -1; const char *f = 0; char b[96]; for (k = 0; k < 4; k++) { const char *z = strstr(q, B[k].t); if (z && z - q < d && (z == q || z[-1] == ' ')) { d = z - q; m = k; f = z; } }
        if (m < 0) { escreve(X, y, s * e, c, q); return X + larguraTexto(q) * s * e; } if (d) { if (d > 95) d = 95; memcpy(b, q, d); b[d] = 0; escreve(X, y, s * e, c, b); X += larguraTexto(b) * s * e; } botao(B[m].k, X, y - 2 * s, 20 * s, (u32)a << 24 | 0x808080); X += 23 * s * telaX * e; q = f + strlen(B[m].t); } return X;
}
void dicaMeio(float y, float s, const char *q) { float e = LARG / 512.0f, w = larguraTexto(q) * s * e; caixa((int)(LARG / 2 - w / 2 - 12 * e), (int)y - 5, (int)(w + 24 * e), 26, 0x48); dicaBotoes(LARG / 2 - w / 2, y, s, 0x80, 0xb8b8b8, q); } /* one line at the bottom, for the games inside a room */
/* strength of a throw or of a shot: n marks, the ones from 'ruim' on are red (0: none) */
void medidor(float x, float y, float w, float v, int n, int ruim) { int k, lit = (int)(v * n + .5f); float p = w / n; for (k = 0; k < n; k++) { int c = ruim && k >= ruim, l = k < lit; retangulo(x + k * p, y, p * .76f, 10, c ? (l ? 214 : 90) : l ? 230 : 60, c ? (l ? 40 : 34) : l ? 160 : 60, c ? (l ? 60 : 40) : l ? 92 : 60, l ? 0x80 : 0x60); } }
void ajudaDesenha(void) {
    static float a; static char ult[72]; float e = LARG / 512.0f, x = .098f * LARG, y = .084f * ALT; int i;
    if (nHelp && strcmp(ult, help[0])) { strcpy(ult, help[0]); a = 0; } a += dtQuadro * 7; if (a > 1) a = 1; if (!nHelp) { ult[0] = 0; return; }
    { float w = 0, h = nHelp * 21 + 13; for (i = 0; i < nHelp; i++) { float q = larguraTexto(help[i]) * .95f; if (q > w) w = q; } caixa(x - 9 * e, y - 8, w * e + 20 * e, h, (int)(66 * a)); retangulo(x - 9 * e, y - 8, 2 * e, h, 188, 130, 74, (int)(110 * a)); }
    for (i = 0; i < nHelp; i++, y += 21) dicaBotoes(x, y, .95f, (int)(128 * a), 0xd8d8d8, help[i]);
    nHelp = 0;
}
/* radar with the map of the game: squares of 192 m come from the disc one at a time, four at most in memory; the window of 128 x 128 is put together again every few metres */
static u8 (*cel)[8192], win[8192] A64, pal_[64] A64; static u16 *lugar; static s16 tem[4], quer[4]; static volatile int est[4]; static int rb, rOk = -1; static float wx = 1e9f, wz = 1e9f;
int radarMapa(float *ox, float *oz, int *bl) { /* 0: there is no RADAR.DAT */
    int leParte(const char *, u32, u32, u8 *); if (!rOk) return 0;
    if (rOk < 0) { u8 *d = memalign(64, 4096); static struct { TexD t; u8 px[8192]; } z A64; int i; rOk = 0; if (!d) return 0; if (!leParte("RADAR.DAT", 0, 4096, d)) { free(d); return 0; } if (!(cel = memalign(64, 4 * 8192)) || !(lugar = malloc(2048))) { free(cel); free(d); return 0; }
        memcpy(pal_, d, 64); memcpy(lugar, d + 64, 2048); free(d); memset(&z, 0, sizeof z); z.t.id = texNovo(); z.t.w = z.t.h = 128; memcpy(z.t.pal, pal_, 64); texPega(&z.t); manda(); espera(); if (tblk[z.t.id] < 0) { free(cel); free(lugar); return 0; } rb = tblk[z.t.id] + BLOCO_TEX; for (i = 0; i < 4; i++) tem[i] = quer[i] = -1; rOk = 1; }
    if (fabsf(px - wx - 96) > 13 || fabsf(pz - wz - 96) > 13) { float nx = floorf((px - 96) / 12) * 12, nz = floorf((pz - 96) / 12) * 12; int c0 = (int)floorf((nx + 3072) / 192), r0 = (int)floorf((nz + 3072) / 192), i, k, ok = 1, y;
        for (i = 0; i < 4; i++) { int c = c0 + (i & 1), r = r0 + (i >> 1), q = (c & 31) | (r & 31) << 5, in = c >= 0 && c < 32 && r >= 0 && r < 32; k = (c & 1) | (r & 1) << 1; if (tem[k] == q) continue; ok = 0;
            if (est[k] == 1) continue; if (est[k] == 2 && quer[k] == q) { tem[k] = q; est[k] = 0; continue; } tem[k] = -1; if (!in || !lugar[q]) { memset(cel[k], 0, 8192); tem[k] = q; continue; } quer[k] = q; est[k] = 0; pedePedaco("RADAR.DAT", 4096 + (lugar[q] - 1) * 8192, 8192, cel[k], &est[k]); }
        if (ok) { int X = (int)((nx + 3072) / 1.5f + .5f), Z = (int)((nz + 3072) / 1.5f + .5f); for (y = 0; y < 128; y++) { int gy = Z + y, a = (X & 127) >> 1, s = gy >> 7 & 1; u8 *A = cel[(X >> 7 & 1) | s << 1] + (gy & 127) * 64, *B = cel[((X >> 7) + 1 & 1) | s << 1] + (gy & 127) * 64; memcpy(win + y * 64, A + a, 64 - a); if (a) memcpy(win + y * 64 + 64 - a, B, a); }
            FlushCache(0); sobe(rb, 2, 0x14, 128, 128, win, 8192); manda(); espera(); wx = nx; wz = nz; } }
    if (wx > 1e8f) return -1; *ox = wx; *oz = wz; *bl = rb; return 1;
}
/* the arrow of the player, turned */
void menuSeta(float x, float y, float h, float ang, u32 rgba) {
    float s = sinf(ang), c = cosf(ang), k = .857f * telaX * LARG / 512; int i, bl = A_[4].blk[4], n = 128; static const s8 Q[4][2] = {{-1, -1}, {1, -1}, {-1, 1}, {1, 1}}; if (bl <= 0) return; h /= 2; /* cell 24: second sheet, column 0, row 2 */
    cabe(20); ad(18); REG(0x3F, 0); REG(0x08, 5); REG(0x42, 0x44); REG(0x47, (1ull << 16) | (1ull << 17)); REG(0x06, (u64)bl | (2ull << 14) | (0x14ull << 20) | (7ull << 26) | (7ull << 30) | (1ull << 34) | ((u64)(bl + vaoT4(n, n) - 1) << 37) | (1ull << 61)); REG(0x00, 4 | (1 << 4) | (1 << 6) | (1 << 8)); REG(0x01, (u64)rgba | 0x3f80000000000000ull);
    for (i = 0; i < 4; i++) { float a = Q[i][0] * h, b = Q[i][1] * h, X = x + (a * c - b * s) * k, Y = y + a * s + b * c; REG(0x03, (u64)((Q[i][0] > 0 ? 31.5f : .5f) * 16) | (u64)((64 + (Q[i][1] > 0 ? 31.5f : .5f)) * 16) << 16); REG(0x05, (u64)(u16)((2048 - LARG / 2 + X) * 16) | ((u64)(u16)((2048 - ALT / 2 + Y) * 16) << 16)); }
    REG(0x08, 0); REG(0x14, (1ull << 5) | (1ull << 6)); REG(0x14, (1ull << 5) | (1ull << 6));
}

/* r87: the computers of the TW@ internet cafe. Triangle at a free one: Niko sits and types, the camera goes to the monitor and the browser opens with the
   game's own sites. INTERNET.DAT (engine/tools/internet.py) has the picture of every page in tiles of 128 x 64 and the rectangle of every link; only the page
   being read is in memory, and only the tiles on the screen are in the video memory. Nothing of this exists outside the cafe. */
#include "../character/model.h"
typedef struct { char url[56]; u32 sector, bytes; u16 height, links, tiles, z; } Page;
typedef struct { s16 x, y, w, h, page, z; } Link;
#define ROOM 7
#define TILE (sizeof(TexD) + 4096)
#define ROWS 8
#define TOP 48 /* the bar of the browser */
#define VIEW (ALT - TOP - 24)
#define BACK 24
int salaDentro(void), screenAt(int k, float *o), salaLugarOcupado(float x, float z); void cameraFixa(float, float, float, float, float); extern int vida; int texNovo(void);
enum { OFF, SIT, OPEN, READ, LIST, LEAVE }; static int st, hist[BACK], nh, fwd[BACK], nf, mail, cur, over, sel, noteOn; static float t, mx, my, scroll, seat[3], face, scr[6]; static const char *note;
static Page *pg; typedef struct { s16 a[2]; struct { u16 g; s16 v; } c[3]; } Extra; typedef struct { u16 g; s16 v; } Act; static Extra *ex; static Act *acts_; static u32 nact; /* the pages the scripts of the game fill in: their arguments, the state of the story each picture is of and what a button leaves written */
static u32 np_; static int inner(int k) { return strchr(pg[k].url, '/') || pg[k].z; } static int pages_, open_m = -1, sent_, icon_; static float typed; static u8 *body, *bar_; static int id0 = -1, rowIn[ROWS], barIn; int webPages, webShow; /* bench; webShow 1: the screen stays out of the way to photograph Niko */
static inline u64 xy_(float x, float y) { return (u64)(u16)(int)((2048 - LARG / 2 + x) * 16) | (u64)(u16)(int)((2048 - ALT / 2 + y) * 16) << 16; }
static void quad(int id, float x, float y, float w, float h, float u0, float v0, float u1, float v1) {
    int b; if (tblk[id] < 0) return; b = tblk[id] + BLOCO_TEX; cabe(15); ad(12); REG(0x3F, 0); REG(0x08, 5); REG(0x42, 0x44);
    REG(0x06, (u64)b | (2ull << 14) | (0x14ull << 20) | (7ull << 26) | (6ull << 30) | (1ull << 34) | ((u64)(b + vaoT4(128, 64) - 1) << 37) | (1ull << 61));
    REG(0x00, 6 | (1 << 4) | (1 << 6) | (1 << 8)); REG(0x01, 0x3f80000080808080ull); REG(0x14, 0);
    REG(0x03, (u64)(int)(u0 * 16 + 8) | (u64)(int)(v0 * 16 + 8) << 16); REG(0x05, xy_(x, y)); REG(0x03, (u64)(int)(u1 * 16 + 8) | (u64)(int)(v1 * 16 + 8) << 16); REG(0x05, xy_(x + w, y + h)); REG(0x08, 0);
}
static void dropRows(void) { int i, k; for (i = 0; i < ROWS; i++) if (rowIn[i] >= 0) { for (k = 0; k < 4; k++) texSolta(id0 + i * 4 + k); rowIn[i] = -1; } }
static void put(int id, u8 *d) { TexD *x = (TexD *)d; x->id = id; texPega(x); }
static void closeAll(void) { espera(); if (id0 >= 0) { dropRows(); if (barIn) { int k; for (k = 0; k < 5; k++) texSolta(id0 + ROWS * 4 + k); barIn = 0; } } free(body); free(bar_); free(pg); body = bar_ = 0; pg = 0; st = OFF; }
static Link *links(void) { return (Link *)body; } static u8 *tiles(void) { return body + ((pg[cur].links * sizeof(Link) + 15) & ~15); }
static int load(int k) { /* one page; the previous one leaves first */
    int leParte(const char *, u32, u32, u8 *); if (k < 0 || k >= (int)np_) return 0; espera(); dropRows(); free(body); body = memalign(64, (pg[k].bytes + 2047) & ~2047u);
    if (!body || !leParte("INTERNET.DAT", pg[k].sector * 2048, pg[k].bytes, body)) { free(body); body = 0; note = "This page could not be displayed"; return 0; }
    FlushCache(0); cur = k; pages_++; scroll = 0; note = 0; webPages++; return 1;
}
static int open_(void) {
    static u32 h[4] __attribute__((aligned(64))); static u8 sec[2048] __attribute__((aligned(64))); int i, leParte(const char *, u32, u32, u8 *); if (!leParte("INTERNET.DAT", 0, 2048, sec)) return 0; memcpy(h, sec, 16); if (memcmp(h, "WEB2", 4)) return 0;
    np_ = h[1]; { u8 *d = memalign(64, (h[2] + 2047) & ~2047u); if (!d) return 0; if (!leParte("INTERNET.DAT", 0, h[2], d)) { free(d); return 0; } memmove(d, d + 16, h[2] - 16); pg = (Page *)d; ex = (Extra *)(pg + np_); nact = *(u32 *)(ex + np_); acts_ = (Act *)((u32 *)(ex + np_) + 1); { int k; for (i = 1; i < (int)np_; i++) for (k = i - 1; k >= 0 && !pg[i].z; k--) if (!strcmp(pg[k].url, pg[i].url)) pg[i].z = 1; } }
    if (id0 < 0) { id0 = texNovo(); for (i = 1; i < ROWS * 4 + 5; i++) texNovo(); } for (i = 0; i < ROWS; i++) rowIn[i] = -1;
    bar_ = memalign(64, 5 * TILE + 2048); if (!bar_ || !leParte("INTERNET.DAT", h[3] * 2048, 5 * TILE, bar_)) { closeAll(); return 0; } FlushCache(0); for (i = 0; i < 5; i++) put(id0 + ROWS * 4 + i, bar_ + i * TILE); barIn = 1;
    nh = nf = 0; mail = -1; open_m = -1; pages_ = icon_ = sent_ = 0; for (i = 0; i < (int)np_; i++) if (!strcmp(pg[i].url, "mail.eyefind.info")) mail = i; mx = 256; my = 200; if (!load(0)) { closeAll(); return 0; } return 1;
}
#include "script.h"
int storyOn(void); static int pageNow(int k) { /* the picture of the page for the present state of the story */ int i, c, first = -1; if (k < 0) return k; for (i = 0; i < (int)np_; i++) if (!strcmp(pg[i].url, pg[k].url) && ex[i].a[0] == ex[k].a[0] && ex[i].a[1] == ex[k].a[1]) { if (first < 0) first = i; if (!storyOn()) break; for (c = 0; c < 3; c++) if (ex[i].c[c].g && scGlobal(ex[i].c[c].g)->i != ex[i].c[c].v) break; if (c == 3) return i; } return first < 0 ? k : first; }
static void goBack(void); static void go(int k, int keep) { int was = cur; k = pageNow(k); if (k == cur || k < 0) return; if (load(k)) { if (keep) { if (nh == BACK) memmove(hist, hist + 1, sizeof hist - sizeof *hist), nh--; hist[nh++] = was; nf = 0; } som("menu_ok", 60); } else if (body == 0) { const char *n_ = note; load(was); note = n_; noteOn = 90; } }
#include "web_mail.h"
static void goBack(void) { if (!nh) return; if (nf < BACK) fwd[nf++] = cur; go(hist[--nh], 0); }
static void goForward(void) { if (!nf) return; if (nh < BACK) hist[nh++] = cur; go(fwd[--nf], 0); }
/* the chair in front of a screen: floor of the room, height and middle of its seat, read from the collision of the room (never from where Niko stands: he may be on top of the chair) */
static float chairY;
static int chair(const float *q, float *o) {
    float chao(float, float, float); float l = sqrtf(q[3] * q[3] + q[5] * q[5]), h[16], fl = 1e9f, s = 0, y = 0; int i, n = 0; if (l < .1f) return 0;
    for (i = 0; i < 16; i++) { float d = .2f + i * .08f; h[i] = chao(q[0] + q[3] / l * d, q[2] + q[5] / l * d, q[1] + .1f); if (h[i] < fl) fl = h[i]; }
    for (i = 0; i < 16; i++) if (h[i] - fl > .38f && h[i] - fl < .6f) { s += .2f + i * .08f; y += h[i]; n++; } else if (n >= 2) break; else n = 0, s = y = 0;
    if (n < 2) return 0; s /= n; o[0] = q[0] + q[3] / l * s; o[1] = fl; o[2] = q[2] + q[5] / l * s; o[3] = y / n; return 1;
}
static int nearPc(float *o) { int k, m = 0; float md = 1.5f * 1.5f, q[6]; if (salaDentro() != ROOM) return 0; for (k = 0; screenAt(k, q); k++) { float x = q[0] + q[3] * .86f, z = q[2] + q[5] * .86f, d, c[4]; if (fabsf(q[4]) > .6f || q[1] - py > 1.6f || q[1] < py) continue; if ((x - px) * (x - px) + (z - pz) * (z - pz) > 4 || !chair(q, c)) continue; x = c[0]; z = c[2]; d = (x - px) * (x - px) + (z - pz) * (z - pz); if (d < md && !salaLugarOcupado(x, z)) { md = d; memcpy(o, q, 24); m = 1; } } return m; }
int webAtiva(void) { return st != OFF; } int webTela(void) { return st >= READ && st <= LIST; }
/* body of Niko while he uses the computer: same interface as the chairs of the shows */
int webNiko(float *x, float *floor_, float *z, float *seat_, float *r) { if (st == OFF) return 0; *x = seat[0]; *floor_ = seat[1]; *z = seat[2]; *seat_ = chairY; *r = face; return 1; }
static int webStep(float dt, float lx, float ly, float ry, u16 b, u16 novo, int onFoot); int webAnda(float dt, float lx, float ly, float ry, u16 b, u16 novo, int onFoot) { int r = webStep(dt, lx, ly, ry, b, novo, onFoot); webShare(); return r; }
static int webStep(float dt, float lx, float ly, float ry, u16 b, u16 novo, int onFoot) {
    int i, max; if (st == OFF) {
        if (!onFoot || !(novo & PAD_TRIANGLE) || !nearPc(scr)) return 0; if (dinheiro < 1) { note = "Not enough money"; noteOn = 60; return 1; } dinheiro -= 1; { float l = sqrtf(scr[3] * scr[3] + scr[5] * scr[5]); face = atan2f(-scr[3] / l, -scr[5] / l); { float c[4]; chair(scr, c); seat[0] = c[0]; seat[1] = c[1]; seat[2] = c[2]; chairY = c[3]; } } st = SIT; t = 0; som("menu_ok", 60); return 1; }
    t += dt; if (salaDentro() != ROOM || vida <= 0) { closeAll(); webShare(); return 0; }
    { float u = st == SIT ? t / 1.6f : 1, a, c, s_; if (u > 1) u = 1; u = u * u * (3 - 2 * u); a = scr[0] + scr[3] * (1.15f - .75f * u); c = scr[2] + scr[5] * (1.15f - .75f * u); s_ = (1 - u) * 1.1f; float X = a + scr[5] * s_, Z = c - scr[3] * s_, Y = scr[1] + .6f - .5f * u; cameraFixa(X, Y, Z, atan2f(scr[0] - X, scr[2] - Z), atan2f(scr[1] - Y, sqrtf((scr[0] - X) * (scr[0] - X) + (scr[2] - Z) * (scr[2] - Z)))); }
    if (webShow) return 1;
    if (st == SIT) { if (novo & PAD_CIRCLE) { closeAll(); return 1; } if (t > 1.7f) { st = OPEN; if (open_()) st = READ; else { closeAll(); note = "The computer is out of order"; noteOn = 90; } } return 1; }
    if (st == LIST) { int step = novo & PAD_DOWN ? 1 : novo & PAD_UP ? -1 : novo & PAD_R1 ? 12 : novo & PAD_L1 ? -12 : 0; while (step) { int d = step > 0 ? 1 : -1, k = sel; do k += d; while (k > 0 && k < (int)np_ && inner(k)); if (k < 0 || k >= (int)np_) break; sel = k; step -= d; }
        if (novo & (PAD_CIRCLE | PAD_SQUARE)) st = READ; else if (novo & PAD_CROSS) { st = READ; go(sel, 1); } return 1; }
    max = pg[cur].height - VIEW; if (max < 0) max = 0; if (inMail()) max = open_m >= 0 ? 200 : 0;
    { float v = 330 * dt, a = fabsf(lx) < .2f ? 0 : lx, c = fabsf(ly) < .2f ? 0 : ly; mx += a * fabsf(a) * v; my -= c * fabsf(c) * v; if (b & PAD_LEFT) mx -= v * .6f; if (b & PAD_RIGHT) mx += v * .6f; if (b & PAD_UP) my -= v * .6f; if (b & PAD_DOWN) my += v * .6f; }
    if (fabsf(ry) > .2f) scroll -= ry * 700 * dt; if (novo & PAD_R1) scroll += VIEW * .8f; if (novo & PAD_L1) scroll -= VIEW * .8f;
    if (mx < 0) mx = 0; if (mx > 508) mx = 508; if (my < 0) my = 0; if (my > ALT - 30) { scroll += (my - (ALT - 30)) * 1.5f; my = ALT - 30; } if (my < TOP + 6 && my > TOP - 10 && scroll > 0 && (ly > .2f || b & PAD_UP)) { scroll -= 330 * dt; my = TOP + 6; }
    if (scroll > max) scroll = max; if (scroll < 0) scroll = 0;
    over = -1; if (inMail()) { if (mailStep(dt, novo)) return 1; } else if (my >= TOP) { Link *l = links(); float y = my - TOP + (int)scroll; for (i = 0; i < pg[cur].links; i++) if (mx >= l[i].x && mx < l[i].x + l[i].w && y >= l[i].y && y < l[i].y + l[i].h) over = i; }
    if (novo & PAD_CROSS) { if (over >= 0) { Link w = links()[over]; if (w.z > 0 && w.z <= (int)nact && storyOn()) scGlobal(acts_[w.z - 1].g)->i = acts_[w.z - 1].v; if (w.page == -2) goBack(); else go(w.page, 1); } else if (my < TOP) { if (mx < 42) goBack(); else if (mx < 80) goForward(); else if (mx < 133) go(0, 1); else if (mx < 186) go(mail, 1); else if (mx > 468) closeAll(); } }
    else if (novo & PAD_CIRCLE) { if (nh) goBack(); else closeAll(); }
    else if (novo & PAD_SQUARE) { st = LIST; sel = 0; for (i = 1; i < (int)np_; i++) if (!inner(i)) { sel = i; break; } }
    else if (novo & PAD_TRIANGLE) closeAll();
    return 1;
}
void webDesenha(void) {
    float e = LARG / 512.0f; int i, k, r0, r1; if (noteOn > 0 && note) { noteOn--; if (!webTela()) texto(LARG / 2 - larguraTexto(note) / 2, ALT - 150, note); }
    if (st == OFF) { float q[6]; if (interior && salaDentro() == ROOM && nearPc(q)) { const char *s = "Triangle: use the computer"; texto(LARG / 2 - larguraTexto(s) / 2, ALT - 122, s); } return; }
    if (st == SIT) { if (t > 1.3f && !webShow) caixa(0, 0, LARG, ALT, (int)((t - 1.3f) / .4f * 128) > 128 ? 128 : (int)((t - 1.3f) / .4f * 128)); return; } if (!webTela()) return;
    retangulo(0, 0, LARG, ALT, 236, 236, 236, 0x80); { int s = (int)scroll, n = pg[cur].tiles / 4; u8 *d = tiles(); r0 = s / 64; r1 = (s + VIEW + 63) / 64; if (r1 > n) r1 = n;
      for (i = r0; i < r1; i++) { int w = i % ROWS; if (rowIn[w] != i) { if (rowIn[w] >= 0) for (k = 0; k < 4; k++) texSolta(id0 + w * 4 + k); rowIn[w] = i; for (k = 0; k < 4; k++) put(id0 + w * 4 + k, d + (i * 4 + k) * TILE); }
          { float y = TOP + i * 64 - s, v0 = 0, v1 = 64; if (y < TOP) { v0 = TOP - y; y = TOP; } if (y + (v1 - v0) > ALT - 24) v1 = v0 + ALT - 24 - y; if (v1 > v0) for (k = 0; k < 4; k++) quad(id0 + w * 4 + k, k * 128 * e, y, 128 * e, v1 - v0, 0, v0, 128, v1); } }
      if (inMail()) mailDraw(); else if (pg[cur].height > VIEW) { float h = VIEW * (float)VIEW / pg[cur].height; retangulo(LARG - 6 * e, TOP, 6 * e, VIEW, 200, 200, 204, 0x80); retangulo(LARG - 6 * e, TOP + (VIEW - h) * scroll / (pg[cur].height - VIEW), 6 * e, h, 110, 110, 120, 0x80); } }
    for (k = 0; k < 4; k++) quad(id0 + ROWS * 4 + k, k * 128 * e, 0, 128 * e, TOP, 0, 0, 128, TOP);
    { char s[72]; sprintf(s, "%.36s", pg[cur].url); extern int semSombra; semSombra = 1; escreve(198 * e, 17, .72f * e, 0x80202020, s); semSombra = 0; }
    retangulo(0, ALT - 24, LARG, 24, 40, 40, 44, 0x80); escreve(8 * e, ALT - 21, .72f * e, 0x80909090, noteOn > 0 && note ? note : over >= 0 && links()[over].page >= 0 ? pg[links()[over].page].url : "X: open   O: back   R1/L1: scroll   Square: sites   Triangle: leave");
    if (st == LIST) { int n = 0, a = sel, y; for (i = 0; i < 6 && a > 0;) { int q = a - 1; while (q > 0 && inner(q)) q--; if (q <= 0) break; a = q; i++; } caixa(70 * e, 70, 372 * e, 330, 0x70); escreve(86 * e, 78, .9f * e, 0x8040c8ff, "Sites"); for (y = 104; a < (int)np_ && n < 13; a++) { if (inner(a)) continue; if (a == sel) retangulo(78 * e, y - 2, 356 * e, 20, 210, 130, 30, 0x60); escreve(86 * e, y, .75f * e, 0x80909090, pg[a].url); y += 21; n++; } escreve(86 * e, 382, .7f * e, 0x80606060, "X: open     O: close"); }
    else quad(id0 + ROWS * 4 + 4, mx * e, my, 32 * e, 32, over >= 0 ? 64 : 0, 0, over >= 0 ? 96 : 32, 32);
}
#ifndef LEVE
/* bench only: sits at a computer, opens the mail, reads what is new, answers yes and gets up; the pointer goes where a player would take it */
static u16 benchLink(const char *want, int act_) { Link *l = links(); int i, max = pg[cur].height - VIEW; for (i = 0; i < pg[cur].links; i++) if (act_ ? l[i].z > 0 : l[i].page >= 0 && strstr(pg[l[i].page].url, want)) { scroll = l[i].y - VIEW / 2; if (scroll > max) scroll = max; if (scroll < 0) scroll = 0; mx = l[i].x + l[i].w / 2; my = TOP + l[i].y + l[i].h / 2 - (int)scroll; return PAD_CROSS; } return 0; }
static int benchSite(const char *s) { int i; for (i = 0; i < (int)np_; i++) if (strstr(pg[i].url, s)) return i; return -1; }
static u16 benchPages(void) { /* the two sites the missions send him to: applies for the job at the lawyers, or asks the men of the list out */ const char *u = pg[cur].url; int i; u16 r;
    if (scGlobal(965)->i == 1 && scGlobal(966)->i != 2) { if (!strstr(u, "goldberg")) { go(benchSite("goldberg"), 1); return 0; } if ((r = benchLink(0, 1))) return r; if (strstr(u, "careers") && (r = benchLink("resume", 0))) return r; return benchLink("careers", 0); }
    for (i = 0; i < 3; i++) if (scGlobal(1431 + i)->i == 1 && scGlobal(1414 + i)->i <= 0) { if (!strstr(u, "love-meet")) { go(benchSite("love-meet"), 1); return 0; } if (strstr(u, "/profile") && ex[cur].a[0] == 1 && ex[cur].a[1] == i) return benchLink(0, 1); if (!strstr(u, "maleprofiles") || strstr(u, "female")) { go(benchSite("net/maleprofiles"), 1); return 0; } { Link *l = links(); int k, max = pg[cur].height - VIEW; for (k = 0; k < pg[cur].links; k++) if (l[k].page >= 0 && strstr(pg[l[k].page].url, "/profile") && ex[l[k].page].a[0] == 1 && ex[l[k].page].a[1] == i) { scroll = l[k].y - VIEW / 2; if (scroll > max) scroll = max; if (scroll < 0) scroll = 0; mx = l[k].x + l[k].w / 2; my = TOP + l[k].y + l[k].h / 2 - (int)scroll; return PAD_CROSS; } } return 0; } return 0; }
u16 benchWeb(void) { int k, n; float q[6], c[4]; static float w; if ((w -= dtQuadro) > 0) return 0; w = 1.6f;
    if (st == OFF) { for (k = 0; screenAt(k, q); k++) if (fabsf(q[4]) < .6f && chair(q, c) && !salaLugarOcupado(c[0], c[2])) { int a_, ok = 0, interiorCabe(float, float); for (a_ = 0; a_ < 48 && !ok; a_++) { float r_ = .6f + a_ / 16 * .25f, x_ = c[0] + sinf(a_ * PI / 8) * r_, z_ = c[2] + cosf(a_ * PI / 8) * r_; if (!interiorCabe(x_, z_)) continue; px = x_; pz = z_; py = c[1]; ok = nearPc(q); } if (ok) break; } return PAD_TRIANGLE; }
    if (st < READ) return 0; { u16 r = benchPages(); if (r) { w = 3; return r; } if (scGlobal(965)->i == 1 && scGlobal(966)->i != 2) return 0; for (k = 0; k < 3; k++) if (scGlobal(1431 + k)->i == 1 && scGlobal(1414 + k)->i <= 0) return 0; } if (cur != mail) { mx = 160; my = TOP - 8; return PAD_CROSS; } n = mails(); if (open_m >= 0 && msg(open_m)[9].i && !sent_) { mx = WX + WW + 30; my = WY + 40; w = 3; return PAD_CROSS; }
    for (k = 0; k < 4 && k < n; k++) if (fld(msg(n - 1 - k), M_STATE) < 3) { mx = WX + 60; my = LY + k * 20 + 9; w = 4; return PAD_CROSS; } w = 4; return sent_ && typed < 200 ? 0 : PAD_TRIANGLE; }
#endif

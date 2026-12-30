/* The computer of the police cars: L1 with the car stopped. The records (name, last place, crime) are the ones main.sco writes in the memory of the scripts, and the words on the screen are the ones of
   the original "policetest": SEARCH DATABASE, Search by Name, the record, Locate. The scripts see it as the program "policetest" running, read the record chosen (global 8085) and the mark of the place (global 8074). */
#include "script.h"
#include "script_world.h"
#include "script_scene.h"
#include <libpad.h>
#include <stdio.h>
#include <string.h>
#define DATA 2273 /* array of 58-word records: surname +0, name +4, place +8, x y z +12, crime +37, not in the system +52 */
#define FOUND 8085
#define PLACE 8074
#define ROWS 9
extern int dirigindo, pausado; void escreve(float x, float y, float e, u32 rgba, const char *t), retangulo(float x, float y, float w, float h, int r, int g, int b, int a), som(const char *n, int v);
int carroTipo(int c), blipPlace(float x, float y, float z), blipLives(int h); void blipKill(int h); float carroVel(int c);
static int screen, at, top, n; static u8 list[100]; /* screen: 0 off, 1 the names, 2 one record */
int policeComputerOn(void) { return screen != 0; }
static Val *record(int k) { return scGlobal(DATA) + 1 + 58 * k; }
static const char *word(const Val *v) { const char *s = scText((const char *)v); return s ? s : ""; }
static void names(void) { int i, k = scGlobal(DATA)->i; n = 0; for (i = 0; i < k && i < 100; i++) { const Val *r = record(i); if (*word(r) && *word(r + 4) && !r[52].i) list[n++] = i; }
    for (i = 1; i < n; i++) { int j = i, v = list[i]; while (j > 0 && strcmp(word(record(list[j - 1])), word(record(v))) > 0) { list[j] = list[j - 1]; j--; } list[j] = v; } }
const char *policeComputerAt(void) { return screen && n ? word(record(list[at])) : ""; }
/* 1 while the pad belongs to the computer */
int policeComputerStep(u16 pad) {
    static u16 was; u16 now = pad & ~was; int t; was = pad; t = dirigindo < 0 ? -1 : carroTipo(dirigindo); if (!st.on || !(t == 4 || t == 85 || (t >= 87 && t <= 91))) { screen = 0; return 0; }
    if (!screen) { if (!(now & PAD_L1) || st.hold || carroVel(dirigindo) > .5f) return 0; names(); if (!n) return 0; screen = 1; at = top = 0; som("menu_ok", 60); return 1; }
    if (screen == 1) { if (now & PAD_DOWN) at = (at + 1) % n; if (now & PAD_UP) at = (at + n - 1) % n; if (now & PAD_RIGHT) at = at + ROWS < n ? at + ROWS : n - 1; if (now & PAD_LEFT) at = at > ROWS ? at - ROWS : 0; if (at < top) top = at; if (at >= top + ROWS) top = at - ROWS + 1;
        if (now & PAD_CROSS) { screen = 2; scGlobal(FOUND)->i = list[at]; som("menu_ok", 60); } else if (now & PAD_CIRCLE) { screen = 0; som("menu_ok", 40); } return 1; }
    if (now & PAD_CIRCLE) screen = 1; else if (now & PAD_CROSS) { const Val *r = record(list[at]); if (r[12].f != 0 || r[13].f != 0) { Val *b = scGlobal(PLACE); if (blipLives(b->i)) blipKill(b->i); b->i = blipPlace(r[12].f, r[13].f, r[14].f); screen = 0; som("menu_ok", 70); } } return 1; }
void policeComputerDraw(void) {
    int i; char b[96]; const float x = 70, y = 70; const u32 W = 0x80F0F0F0, D = 0x80C8A890, S = 0x8060E0FF; const char *t; if (!screen || pausado) return; retangulo(x - 14, y - 14, 512, 308, 8, 16, 44, 118); retangulo(x - 14, y - 14, 512, 26, 30, 60, 130, 120);
    #define T(k, other) ((t = scText(k)) ? t : other)
    escreve(x, y - 9, .8f, W, T("PC_SSL_TT0", "SEARCH DATABASE"));
    if (screen == 1) { escreve(x, y + 20, .7f, D, T("PC_SSL_OP1", "Search by Name")); for (i = top; i < n && i < top + ROWS; i++) { const Val *r = record(list[i]); float yy = y + 46 + (i - top) * 23; if (i == at) retangulo(x - 6, yy - 3, 490, 22, 40, 80, 160, 100); snprintf(b, 96, "%s, %s", word(r), word(r + 4)); escreve(x, yy, .75f, i == at ? S : W, b); } snprintf(b, 96, "%d / %d", at + 1, n); escreve(x + 410, y + 20, .7f, D, b); escreve(x, y + 266, .65f, D, "X  Select     O  Quit"); }
    else { const Val *r = record(list[at]); escreve(x, y + 26, .65f, D, T("PC_CSW_TT0", "NAME")); snprintf(b, 96, "%s %s", word(r + 4), word(r)); escreve(x, y + 44, .85f, W, b); escreve(x, y + 84, .65f, D, T("PC_CSW_TT1", "HANGOUT")); escreve(x, y + 102, .8f, W, word(r + 8)); escreve(x, y + 142, .65f, D, T("PC_CSW_TT3", "WANTED FOR")); escreve(x, y + 160, .8f, W, word(r + 37)); escreve(x, y + 266, .65f, D, r[12].f != 0 || r[13].f != 0 ? "X  Locate     O  Back" : "O  Back"); } }

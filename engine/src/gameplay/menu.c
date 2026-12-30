/* pause menu: a reproduction of the one of the game. Places, sizes and colours are the ones of frontend.dat ([CRT] section for 4:3, [HD] for 16:9) and hudColor.dat, in parts of the screen;
   letters, blips, buttons, pad and map come from MENU.DAT (tools/menu_art.py). Two levels: the row of titles, where left and right show each page, and the page itself, entered with X and left with O */
#include "../character/model.h"
#include "stats.h"
int menuPronto(void), menuPad(float, float, float, float, u32); float menuLargura(float, const char *), menuEscreve(float, float, float, float, u32, const char *), menuBotao(int, float, float, float, u32), larguraM(float, const char *); void escreveM(float, float, float, float, u32, const char *);
void menuBlip(int, float, float, float, u32), menuMapa(float, float, float, float, float, float, float, float, float, float, u32), menuJanela(int, int, int, int), corta_(float, float, float, float), guiaPoe(float, float);
extern int vida, dinheiro, minutos, filtroFrio, vibraLiga, brilhoTela, contrasteTela, diaSemana; int guiaMarcada(float *, float *); extern float lyG; extern const char *DIAS[7]; float lxG; u16 botoesG;
int mostraFps = 0, subOn = 1, radarOn = 1, hudOn = 1;
enum { MAPA, BRIEF, STATS, CONTROLES, AUDIO, DISPLAY, JOGO, NABA };
static const char *ABAS[] = {"Map", "Brief", "Stats", "Controls", "Audio", "Display", "Game"};
static int aba, nivel, item, sub, cat, tipoC, missaoB, rolaB, perg, legendaOn = 1; static float alfa; static char msg_[80];
#define FX(v) ((v) * LARG)
#define FY(v) ((v) * ALT)
#define HD(c, h) (tela169 ? (h) : (c))
#define COR(r, g, b) ((u32)(((r) + 1) / 2 | ((g) + 1) / 2 << 8 | ((b) + 1) / 2 << 16)) /* MENU_* of hudColor.dat */
#define AMARELO COR(240, 160, 0)
#define CINZA COR(140, 140, 140)
#define BRANCO COR(255, 255, 255)
static u32 tintaM(u32 c) { return (u32)(128 * alfa) << 24 | c; }
/* saved game */
static int temSave, vaiCarregar; static char textoSave[64]; int salvaEspia(char *s), salvaJogo(int sala), carregaJogo(void), salaDentro(void); const char *salvaTexto(void); void jogadorSolta(void);
static int emCasa(void) { int s = interior ? salaDentro() : -1; return s == 3 || s == 4 || s == 10 || s == 15 || s == 16; }
static void carregaAgora(void) { int s = carregaJogo(); vaiCarregar = 0; if (s < 0) return; jogadorSolta(); estrelas = 0; interiorComeca((s >= 3 && s <= 16) || s == 24 ? s : 3); telaPisca(); }
void menuInicia(void) {}
static float prende(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
/* Brief: the last lines of dialogue (0) and of mission text (1) */
#define NB 14
static char brief[2][NB][112]; static int nBrief[2];
void briefAdd(int k, const char *t) { char *u; if (!t || !*t) return; if (nBrief[k] && !strncmp(brief[k][(nBrief[k] - 1) % NB], t, 111)) return; u = brief[k][nBrief[k]++ % NB]; strncpy(u, t, 111); u[111] = 0; }
/* options: the ones of the game where the engine has them, in the pages and with the names of the game; Graphics (a page of the PC version) holds the ones that are ours */
enum { O_NADA, O_CONFIG, O_VIBRA, O_SENS, O_SFX, O_MUS, O_BRI, O_CON, O_SUB, O_RAD, O_HUD, O_GRAF, O_DEF, O_RES, O_FORM, O_AA, O_LUZ, O_BLOOM, O_TRILHA, O_FRIO, O_FOG, O_FPS, O_LOAD, O_SAVE };
static const char *NOME[] = {"", "Configuration", "Vibration", "Aim Sensitivity", "SFX Level", "Music Level", "Brightness", "Contrast", "Subtitles", "Radar", "HUD", "Graphics", "Default", "Resolution", "Screen Format", "Anti-Aliasing", "Lighting Effects", "Bloom", "Trails", "Cold Filter", "Fog", "Show FPS", "Load", "Save"};
static const u8 L_CTRL[] = {O_CONFIG, O_VIBRA, O_SENS, 255}, L_AUD[] = {O_SFX, O_MUS, 255}, L_DIS[] = {O_BRI, O_CON, O_SUB, O_RAD, O_HUD, O_NADA, O_GRAF, O_NADA, O_DEF, 255}, L_GRAF[] = {O_RES, O_FORM, O_AA, O_LUZ, O_BLOOM, O_TRILHA, O_FRIO, O_FOG, O_FPS, 255}, L_JOGO[] = {O_LOAD, O_SAVE, 255};
static const u8 *lista(void) { return aba == CONTROLES ? L_CTRL : aba == AUDIO ? L_AUD : aba == DISPLAY ? sub ? L_GRAF : L_DIS : aba == JOGO ? L_JOGO : 0; }
static float valor(int o, char *s) { /* text of the second column; 0 to 1: a bar */
    static const char *F_[] = {"Off", "Near", "Normal", "Far"}, *R_[] = {"High", "Medium", "Low"}, *A_[] = {"Off", "Low", "High"}; int on = -1; s[0] = 0;
    switch (o) { case O_VIBRA: on = vibraLiga; break; case O_SENS: return (sens - .6f) / 2.4f; case O_SFX: return volEfeitos; case O_MUS: return volMusica; case O_BRI: return (brilhoTela + 5) / 10.0f; case O_CON: return (contrasteTela + 5) / 10.0f;
        case O_SUB: on = subOn; break; case O_RAD: on = radarOn; break; case O_HUD: on = hudOn; break; case O_RES: strcpy(s, R_[resModo]); break; case O_FORM: strcpy(s, tela169 ? "16:9" : "4:3"); break; case O_AA: strcpy(s, A_[aaModo]); break; case O_LUZ: on = efeitoLuz != 0; break; case O_BLOOM: on = efeitoBloom != 0; break;
        case O_TRILHA: on = efeitoTrilha != 0; break; case O_FRIO: on = filtroFrio != 0; break; case O_FOG: strcpy(s, F_[fogModo]); break; case O_FPS: on = mostraFps; break; case O_LOAD: strcpy(s, temSave ? textoSave : "Not Present"); break; }
    if (on >= 0) strcpy(s, on ? "On" : "Off"); return -1;
}
static void ajusta(int o, int d) {
    void vibra(float, float); switch (o) { case O_VIBRA: vibraLiga ^= 1; if (vibraLiga) vibra(.7f, .3f); break; case O_SENS: sens = prende(sens + d * .24f, .6f, 3.0f); break; case O_SFX: volEfeitos = prende(volEfeitos + d * .1f, 0, 1); break; case O_MUS: volMusica = prende(volMusica + d * .1f, 0, 1); break;
        case O_BRI: brilhoTela = (int)prende(brilhoTela + d, -5, 5); break; case O_CON: contrasteTela = (int)prende(contrasteTela + d, -5, 5); break; case O_SUB: subOn ^= 1; break; case O_RAD: radarOn ^= 1; break; case O_HUD: hudOn ^= 1; break; case O_RES: resolucao((resModo + d + 3) % 3); break; case O_FORM: telaFormato(!tela169); break;
        case O_AA: aaModo = (aaModo + d + 3) % 3; break; case O_LUZ: efeitoLuz ^= 1; break; case O_BLOOM: efeitoBloom ^= 1; break; case O_TRILHA: efeitoTrilha ^= 1; break; case O_FRIO: filtroFrio ^= 1; break; case O_FOG: fogModo = (fogModo + d + 4) % 4; break; case O_FPS: mostraFps ^= 1; break; default: return; }
    som("menu_ok", 60);
}
/* fade of 200 ms to black and back when the pause comes and goes */
static int fAlvo = -1; static u32 fT0;
float menuFade(void) { float t; if (fAlvo < 0) return 0; t = (ciclos() - fT0) / 294912000.0f; return t < .2f ? t / .2f : t < .4f ? 1 - (t - .2f) / .2f : 0; }
static float zm = 1, mzx, mzz_; static int mapaNovo = 1;
float mapaZoom(void) { return zm; }
#define PONTO 5.8268f /* metres in a dot of the map */
#define CIDX 473.0f
#define CIDZ 21.0f
static void mapaAnda(u16 novo) {
    float dt = dtQuadro; if (botoesG & PAD_R2) zm *= 1 + 1.6f * dt; if (botoesG & PAD_L2) zm /= 1 + 1.6f * dt; zm = prende(zm, 1, 4); mzx = prende(mzx + lxG * dt * 1700 / zm, CIDX - 2650, CIDX + 2650); mzz_ = prende(mzz_ + lyG * dt * 1700 / zm, CIDZ - 1700, CIDZ + 1700);
    if (novo & PAD_CROSS) { guiaPoe(mzx, mzz_); som("menu_ok", 70); } if (novo & PAD_SQUARE) { legendaOn ^= 1; som("menu_mexe", 70); } if ((novo & PAD_TRIANGLE) && !interior) { mzx = px; mzz_ = pz; som("menu_mexe", 70); }
}
static void trocaAba(int a) { aba = a; nivel = item = sub = perg = rolaB = 0; alfa = 0; if (aba == JOGO) temSave = salvaEspia(textoSave); }
int menuAnda(u16 novo) {
    static u16 dAnt; static float rep; u16 dir; const u8 *l; int n, o;
    if (fAlvo >= 0) { float t = (ciclos() - fT0) / 294912000.0f; if (t >= .2f && pausado != fAlvo) { pausado = fAlvo; if (pausado) { trocaAba(aba); mapaNovo = 1; } else if (vaiCarregar) { carregaAgora(); fT0 = ciclos() - (u32)(.21f * 294912000.0f); } } if (t >= .4f) fAlvo = -1; return 1; }
    if ((novo & PAD_START) || (pausado && !nivel && !perg && (novo & PAD_CIRCLE))) { vaiCarregar = 0; fAlvo = !pausado; fT0 = ciclos(); som("menu_ok", 70); return 1; }
    if (!pausado) return 0;
    if (nivel == 1 && aba == MAPA) { mapaAnda(novo); if (novo & PAD_CIRCLE) { nivel = 0; som("menu_mexe", 70); } return 1; }
    dir = botoesG & (PAD_UP | PAD_DOWN | PAD_LEFT | PAD_RIGHT); if (lxG > .6f) dir |= PAD_RIGHT; if (lxG < -.6f) dir |= PAD_LEFT; if (lyG > .6f) dir |= PAD_DOWN; if (lyG < -.6f) dir |= PAD_UP;
    novo |= dir & ~dAnt; if (dir && dir == dAnt) { if ((rep -= dtQuadro) < 0) { novo |= dir; rep = .11f; } } else rep = .4f; dAnt = dir;
    if (perg) { /* a question or a warning over everything */
        if ((novo & PAD_CROSS) && perg == 1) { perg = 0; vaiCarregar = 1; fAlvo = 0; fT0 = ciclos(); som("menu_ok", 70); }
        else if ((novo & PAD_CROSS) && perg == 2) { salvaJogo(salaDentro()); snprintf(msg_, sizeof msg_, "%s", salvaTexto()); temSave = salvaEspia(textoSave); perg = 3; som("menu_ok", 70); }
        else if (novo & (PAD_CIRCLE | (perg == 3 ? PAD_CROSS : 0))) { perg = 0; som("menu_mexe", 70); } return 1; }
    if (!nivel) { if (novo & (PAD_LEFT | PAD_RIGHT)) { trocaAba((aba + (novo & PAD_RIGHT ? 1 : NABA - 1)) % NABA); som("menu_mexe", 70); } else if (novo & PAD_CROSS) { nivel = 1; som("menu_ok", 70); if (aba == MAPA && mapaNovo) { mapaNovo = 0; zm = 1; mzx = interior ? CIDX : px; mzz_ = interior ? CIDZ : pz; } } return 1; }
    if (novo & PAD_CIRCLE) { som("menu_mexe", 70); if (sub) { item = aba == DISPLAY ? 6 : 0; sub = 0; alfa = 0; } else nivel = 0; return 1; }
    if (aba == BRIEF) { if (novo & PAD_SQUARE) { missaoB ^= 1; rolaB = 0; alfa = 0; som("menu_mexe", 70); } if (novo & PAD_UP) rolaB++; if ((novo & PAD_DOWN) && rolaB) rolaB--; return 1; }
    if (aba == STATS) { if (novo & (PAD_UP | PAD_DOWN)) { cat = (cat + (novo & PAD_DOWN ? 1 : 7)) % 8; som("menu_mexe", 70); } return 1; }
    if (aba == CONTROLES && sub) { if (novo & (PAD_SQUARE | PAD_LEFT | PAD_RIGHT)) { tipoC = (tipoC + (novo & PAD_LEFT ? 2 : 1)) % 3; som("menu_mexe", 70); } return 1; }
    l = lista(); for (n = 0; l[n] != 255; n++); if (novo & (PAD_UP | PAD_DOWN)) { do item = (item + (novo & PAD_DOWN ? 1 : n - 1)) % n; while (l[item] == O_NADA); som("menu_mexe", 70); return 1; }
    o = l[item]; if (novo & (PAD_LEFT | PAD_RIGHT)) { ajusta(o, novo & PAD_RIGHT ? 1 : -1); return 1; } if (!(novo & PAD_CROSS)) return 1;
    if (o == O_CONFIG || o == O_GRAF) { sub = 1; item = 0; alfa = 0; som("menu_ok", 70); }
    else if (o == O_DEF) { brilhoTela = contrasteTela = 0; subOn = radarOn = hudOn = 1; som("menu_ok", 70); }
    else if (o == O_LOAD) { som("menu_ok", 70); temSave = salvaEspia(textoSave); perg = temSave ? 1 : 3; if (!temSave) strcpy(msg_, "Save File 1 Not Present"); }
    else if (o == O_SAVE) { som("menu_ok", 70); perg = emCasa() ? 2 : 3; if (perg == 3) strcpy(msg_, "You can only save at one of your homes."); }
    else { char s[64]; if (valor(o, s) < 0) ajusta(o, 1); }
    return 1;
}
/* ---- drawing ---- */
typedef struct { signed char a, b; const char *t; signed char c; } Dica; /* pictures before the word, word, picture after */
enum { B_X, B_O, B_QUAD, B_TRI, B_L2, B_R2, B_L1, B_R1, B_ANA, B_ANAV, B_START, B_ESQ, B_DIR, B_CIMA, B_BAIXO };
static void dicas(int linha, const Dica *d, int n) { /* the help, against the right edge */
    float sx = HD(.286f, .246f), sy = HD(.390f, .350f), y = FY(.838f + linha * .042f), m = y + .0955f * sy * ALT * .5f, h = 16, q = h * .857f * telaX * LARG / 512, x = FX(.951f); int i;
    for (i = n - 1; i >= 0; i--) { if (d[i].c >= 0) { x -= q; menuBotao(d[i].c, x, m, h, 0x80000000 | BRANCO); x -= FX(.010f); } x -= larguraM(sx, d[i].t); escreveM(x, y, sx, sy, 0x80000000 | CINZA, d[i].t); if (d[i].b >= 0) { x -= q + FX(.004f); menuBotao(d[i].b, x, m, h, 0x80000000 | BRANCO); } if (d[i].a >= 0) { x -= q + (d[i].b >= 0 ? 0 : FX(.004f)); menuBotao(d[i].a, x, m, h, 0x80000000 | BRANCO); } x -= FX(.034f); }
}
static void linhas_(int i, const u8 *l) { /* a row: name and value or bar; the chosen one all in yellow */
    int o = l[i], on = nivel && i == item; char s[64]; float y = FY(.2125f + i * .047f), v = valor(o, s), sy = HD(.580f, .645f), sx = HD(.396f, .436f), x1 = FX(aba == JOGO ? .280f : .375f); u32 c = tintaM(on ? AMARELO : CINZA);
    if (o == O_NADA) return; menuEscreve(FX(.095f), y, sx, sy, c, NOME[o]); if (v >= 0) { float h = FY(.021f), w = FX(.160f), yb = y + .0955f * sy * ALT * .5f - h * .5f; int a = (int)(128 * alfa), g = on ? 240 : 140; retangulo(x1, yb, w, h, 40, 40, 40, a); if (v > .005f) retangulo(x1, yb, w * v, h, g, on ? 160 : 140, on ? 0 : 140, a); }
    else if (*s) menuEscreve(x1, y + (aba == JOGO ? FY(.003f) : 0), aba == JOGO ? .348f : sx, aba == JOGO ? .514f : sy, c, s);
}
static float quebra(float x, float y, float sx, float sy, float larg_, float passo, u32 c, const char *t, int desenha, int meio) { /* text in lines; returns the height */
    char l[112]; int n = 0; float y0 = y; while (*t) { int w = 0, m; while (*t == '~' && t[1] && t[2] == '~') t += 3; while (t[w] && t[w] != ' ' && t[w] != '~') w++; if (w > 60) w = 60; m = n; if (n) l[n++] = ' '; if (n + w > 110) w = 110 - n; memcpy(l + n, t, w); l[n + w] = 0; if (m && menuLargura(sx, l) > larg_) { l[m] = 0; if (desenha) menuEscreve(meio ? x - menuLargura(sx, l) / 2 : x, y, sx, sy, c, l); y += passo; memcpy(l, t, w); l[w] = 0; n = w; } else n += w; t += w; while (*t == ' ') t++; }
    if (n) { if (desenha) menuEscreve(meio ? x - menuLargura(sx, l) / 2 : x, y, sx, sy, c, l); y += passo; } return y - y0;
}
int portaN(void); int portaSala(int i, float *x, float *z);
int portaMarca(int i, Marca *m) { static const struct { const char *s; u8 r, g, b; } M_[21] = {{"B", 230, 150, 50}, {"C", 235, 200, 40}, {"M", 180, 90, 200}, {"R", 70, 130, 220}, {"N", 90, 200, 120}, {"S", 160, 110, 70}, {"H", 220, 70, 70}, {"@", 60, 190, 200}, {"", 120, 130, 140}, {"K", 200, 50, 90}, {"N", 90, 200, 120}, {"", 120, 130, 140}, {"G", 240, 190, 40}, {"A", 200, 60, 50}, {"V", 210, 120, 200}, {"CC", 235, 80, 200}, {"HT", 240, 200, 120}, {"PB", 80, 190, 110}, {"L", 220, 110, 50}, {"MU", 190, 170, 140}, {"NC", 235, 90, 150}}; int q = portaSala(i, &m->x, &m->z), k = q < 0 ? 8 : q < 13 ? q : q == 14 ? 3 : q == 15 || q == 16 ? 4 : q >= 17 && q <= 19 ? 14 : q == 20 ? 3 : q == 23 ? 15 : q == 24 ? 16 : q == 25 || q == 27 || q == 29 ? 17 : q == 28 ? 18 : q == 26 ? 19 : q >= 30 ? 20 : q >= 21 ? 13 : 8; m->nome = M_[k].s; m->r = M_[k].r; m->g = M_[k].g; m->b = M_[k].b; return q; } /* the letters of the round radar */
/* order of the blips in MENU.DAT */
enum { I_BURGER, I_CHICKEN, I_REST, I_BAR, I_CLUB, I_BOWL, I_COMEDY, I_CABARET, I_NET, I_POL, I_HOSP, I_CASA, I_EST, I_HELI, I_TAXI, I_SPRAY, I_LAVA, I_ROUPA, I_ARMA, I_ROMAN, I_JACOB, I_BRUCIE, I_MICH, I_DEST, I_EU, I_OBJ, I_PONTO = 31 };
static const s8 SALA_[] = {I_BURGER, I_CHICKEN, I_BOWL, I_CASA, I_CASA, I_REST, I_HOSP, I_NET, I_EST, I_CABARET, I_CASA, -1, I_TAXI, -1, I_REST, I_CASA, I_CASA, I_ROUPA, I_ROUPA, I_ROUPA, I_BAR, I_ARMA, I_ARMA, I_COMEDY, -1, I_BAR, -1, I_BAR, I_BAR, I_CLUB, I_CLUB, I_CLUB, -1, -1, -1, -1, I_TAXI, I_BAR}; /* blip of each room; -1: a place without one in the game, a small dot */
static float vA, vB, vCx, vCz, vE, vEy, vY0, vY1; static u8 viu[32];
static int ponto_(float x, float z, float *u, float *v) { *u = vA + (x - vCx) / PONTO * vE; *v = vB + (z - vCz) / PONTO * vEy; return *u > -8 && *u < LARG + 8 && *v > vY0 - 7 && *v < vY1 + 7; }
static void bl_(int i, float x, float z, u32 cor) { float u, v; if (!ponto_(x, z, &u, &v)) return; if (i < 0) { menuBlip(I_PONTO, u, v, 5, tintaM(CINZA)); return; } viu[i] = 1; menuBlip(i, u, v, 13, tintaM(cor)); }
static void mapa_(void) {
    static const struct { s16 x, z; u8 i; } FIXOS[] = {{140, -551, I_HOSP}, {-265, -727, I_HOSP}, {-755, -719, I_POL}, {749, -989, I_POL}, {1480, 444, I_JACOB}, {2284, 134, I_HELI}, {-674, -204, I_HELI}}; static const struct { const char *s; u8 i; } SIG[] = {{"R", I_ROMAN}, {"LJ", I_JACOB}, {"BK", I_BRUCIE}, {"M", I_MICH}, {"P", I_SPRAY}, {"W", I_LAVA}, {"X", I_DEST}};
    int i, k, n; Marca m[12]; float z = nivel ? zm : 1, h, x, y; const char *zonaNome(float, float); int paradaAberta(int, float *, float *, float *), lavagemPonto(int, float *, float *);
    vY0 = FY(.192f) + 1; vY1 = FY(.808f); vA = LARG / 2; vB = (vY0 + vY1) / 2; vEy = .001046f * ALT * z; vE = vEy * .857f * telaX * LARG / 512; vCx = CIDX; vCz = CIDZ; memset(viu, 0, sizeof viu);
    if (nivel) { h = 2700 - LARG / 2 / vE * PONTO; vCx = h > 0 ? prende(mzx, CIDX - h, CIDX + h) : CIDX; h = 1750 - (vY1 - vY0) / 2 / vEy * PONTO; vCz = h > 0 ? prende(mzz_, CIDZ - h, CIDZ + h) : CIDZ; }
    menuMapa(vCx, vCz, vA, vB, vE, vEy, 0, vY0, LARG, vY1, tintaM(BRANCO)); corta_(0, vY0, LARG, vY1 - vY0);
    for (i = 0; i < portaN(); i++) { k = portaSala(i, &x, &y); if (k == 8 && z <= 1.5f) continue; /* the stations come with the zoom */ bl_(k >= 0 && k < (int)sizeof SALA_ ? SALA_[k] : -1, x, y, BRANCO); }
    if (z > 1.5f) for (i = 0; i < 28; i++) { float w; if (paradaAberta(i, &x, &w, &y)) bl_(I_EST, x, y, BRANCO); } for (i = 0; (k = lavagemPonto(i, &x, &y)) >= 0; i++) bl_(k ? I_SPRAY : I_LAVA, x, y, BRANCO);
    for (i = 0; i < (int)(sizeof FIXOS / sizeof *FIXOS); i++) bl_(FIXOS[i].i, FIXOS[i].x, FIXOS[i].z, BRANCO);
    n = marcas(m, 12); for (i = 0; i < n; i++) { for (k = 0; k < 7 && strcmp(SIG[k].s, m[i].nome); k++); if (k < 7) bl_(SIG[k].i, m[i].x, m[i].z, BRANCO); else if (!m[i].nome[0] || m[i].nome[0] == ' ' || (m[i].r == 240 && m[i].g == 190)) { float u, v; if (ponto_(m[i].x, m[i].z, &u, &v)) menuBlip(m[i].nome[0] ? I_OBJ : I_PONTO, u, v, m[i].nome[0] ? 11 : 7, tintaM(COR(m[i].r, m[i].g, m[i].b))); } }
    if (guiaMarcada(&x, &y)) bl_(I_DEST, x, y, BRANCO);
    if (!interior && ponto_(px, pz, &x, &y)) { void menuSeta(float, float, float, float, u32); viu[I_EU] = 1; menuSeta(x, y, 18, PI - rumo, tintaM(AMARELO)); }
    if (nivel) { ponto_(mzx, mzz_, &x, &y); for (i = 0; i < 16; i++) { int a = i < 8 ? i + 1 : 16 - i; a = a * a * 2; if (a > 128) a = 128; retangulo(i * LARG / 16, y, LARG / 16, 1, 240, 160, 0, a); retangulo(x, vY0 + i * (vY1 - vY0) / 16, 1, (vY1 - vY0) / 16 + 1, 240, 160, 0, a); } } corta_(0, 0, LARG, ALT);
    if (nivel) { const char *q = zonaNome(mzx, mzz_); char s[48]; float sx = HD(.286f, .246f); for (i = 0; q && q[i] && i < 47; i++) s[i] = q[i] >= 'a' && q[i] <= 'z' ? q[i] - 32 : q[i]; s[i] = 0; escreveM(FX(.900f) - larguraM(sx, s), FY(.231f), sx, HD(.390f, .350f), 0x80000000 | BRANCO, s); }
    if (nivel && legendaOn) { static const char *NB_[] = {"Burger Shot", "Cluckin' Bell", "Restaurant", "Bar", "Club", "Bowling", "Comedy Club", "Cabaret Club", "Internet", "Police Station", "Hospital", "Safehouse", "Station", "Helitour", "Taxi", "Pay 'n' Spray", "Car Wash", "Clothes Shop", "Weapons", "Roman", "Little Jacob", "Brucie", "Michelle", "Waypoint", "Player Position"}; float p_, e;
        for (i = n = 0; i < 25; i++) n += viu[i]; p_ = n > 13 ? .575f / n : .045f; e = p_ / .045f; if (e < .84f) e = .84f; for (i = k = 0; i < 25; i++) if (viu[i]) { y = FY(.216f + k++ * p_); if (i == I_EU) { void menuSeta(float, float, float, float, u32); menuSeta(FX(.106f), y + FY(p_) / 2, 17 * e, 0, 0x80000000 | AMARELO); } else menuBlip(i, FX(.106f), y + FY(p_) / 2, 15 * e, 0x80000000 | BRANCO); menuEscreve(FX(.127f), y + FY(p_ - .0955f * .514f * e) / 2, .348f * e, .514f * e, 0x80000000 | CINZA, NB_[i]); } }
}
static void controle_(void) { /* the pad with what each button does: ON FOOT, IN VEHICLE, and flying */
    static const s16 LE[10] = {106, 160, 220, 272, 324, 380, 432, 487, 542, 596}, LD[10] = {106, 160, 598, 269, 326, 380, 434, 487, 542, 0}; static const char *T_[] = {"ON FOOT", "IN VEHICLE", "IN HELICOPTER"};
    static const char *E_[3][10] = {{"Aim Weapon", "", "", "", "Crouch", "Move", "Phone", "Previous Weapon", "Area Name", "Next Weapon"}, {"Brake / Reverse", "Fire", "", "", "Horn", "Steer", "Phone", "Previous Station", "Area Name", "Next Station"}, {"Descend", "Turn Left", "", "", "", "Fly", "Phone", "", "Area Name", ""}},
        *D_[3][9] = {{"Fire", "Cover", "Pause", "Enter / Action", "Reload", "Sprint", "Jump / Climb", "Look Behind", "Camera"}, {"Accelerate", "Handbrake", "Pause", "Exit Vehicle", "", "Brake", "", "Look Behind", "Camera"}, {"Climb", "Turn Right", "Pause", "Exit Vehicle", "", "", "", "Look Behind", "Camera"}};
    float w = HD(.410f, .445f), h = HD(.548f, .584f), x0 = .5f - w / 2, y0 = HD(.447f, .433f) - h / 2 + .03f, sx = .245f, sy = .345f, dy = .0955f * sy / 2; int i; menuPad(FX(x0), FY(y0), FX(w), FY(h * .75f), tintaM(BRANCO));
    escreveM(LARG / 2 - larguraM(.286f, T_[tipoC]) / 2, FY(.200f), .286f, .390f, tintaM(AMARELO), T_[tipoC]); for (i = 0; i < 10; i++) escreveM(FX(x0 + .004f) - larguraM(sx, E_[tipoC][i]), FY(y0 + LE[i] / 1024.0f * h - dy), sx, sy, tintaM(BRANCO), E_[tipoC][i]); for (i = 0; i < 9; i++) escreveM(FX(1 - x0 - .004f), FY(y0 + LD[i] / 1024.0f * h - dy), sx, sy, tintaM(BRANCO), D_[tipoC][i]);
}
void menuHud(void) {
    static const char *CAT[] = {"General", "Crimes", "Vehicles", "Money", "Player", "Combat", "Score", "Misc"}; int i, janela = aba == DISPLAY && !perg; char s[80]; const u8 *l = lista(); float dt = dtQuadro, x;
    alfa += dt * 5; if (alfa > 1) alfa = 1; if (janela) { int a = FX(HD(.574f, .595f)), b = FX(HD(.900f, .902f)), c = FY(.227f), d = FY(.773f); menuJanela(a, c, b - a, d - c); caixa(0, 0, LARG, c, 128); caixa(0, d, LARG, ALT - d, 128); caixa(0, c, a, d - c, 128); caixa(b, c, LARG - b, d - c, 128); } else caixa(0, 0, LARG, ALT, 128);
    if (!menuPronto()) { alfa = 0; return; }
    if (perg) { static const char *P_[] = {"Are you sure you want to load this save game data? Doing so will lose any unsaved game progress.", "Are you sure you want to save your current game progress in slot 1?"}; static const Dica SN[] = {{-1, -1, "YES", B_X}, {-1, -1, "NO", B_O}}, OK_[] = {{-1, -1, "BACK", B_O}}; const char *q = perg == 3 ? msg_ : P_[perg - 1]; float h = quebra(0, 0, .368f, .504f, FX(.62f), FY(.046f), 0, q, 0, 0); quebra(FX(.5f), FY(.45f) - h / 2, .368f, .504f, FX(.62f), FY(.046f), 0x80000000 | CINZA, q, 1, 1); if (perg == 3) dicas(0, OK_, 1); else dicas(0, SN, 2); return; }
    for (i = 0, x = FX(HD(.094f, .070f)); i < NABA; i++) x = menuEscreve(x, FY(HD(.119f, .101f)) - FY(.002f), HD(.496f, .512f), .725f, 0x80000000 | (i == aba ? AMARELO : CINZA), ABAS[i]) + FX(HD(.023f, .028f));
    sprintf(s, "%s", DIAS[diaSemana]); for (i = 0; s[i]; i++) if (s[i] >= 'a' && s[i] <= 'z') s[i] -= 32; escreveM(FX(.097f), FY(.837f), .310f, .420f, 0x80000000 | AMARELO, s); sprintf(s, "%02d:%02d", minutos / 60, minutos % 60); escreveM(FX(.097f), FY(.837f + .040f), .310f, .420f, 0x80000000 | AMARELO, s); sprintf(s, dinheiro < 0 ? "-$%d" : "$%d", abs(dinheiro)); escreveM(FX(.097f), FY(.837f + .080f), .310f, .420f, 0x80000000 | AMARELO, s);
    if (aba == MAPA) mapa_();
    else if (aba == BRIEF) { float y = FY(.790f), p_ = FY(.047f), tot = 0; int k = nBrief[missaoB], n = k < NB ? k : NB; if (rolaB > n - 1) rolaB = n > 0 ? n - 1 : 0; menuEscreve(FX(.094f), FY(.208f), .392f, .580f, tintaM(COR(95, 95, 95)), missaoB ? "Mission Text" : "Dialogue");
        for (i = rolaB; i < n; i++) tot += quebra(0, 0, .328f, .514f, FX(.80f), p_, 0, brief[missaoB][(k - 1 - i) % NB], 0, 0) + FY(.010f); if (tot < y - FY(.275f)) y = FY(.275f) + tot; /* few lines: from the top */
        for (i = rolaB; i < n; i++) { const char *t = brief[missaoB][(k - 1 - i) % NB]; float h = quebra(0, 0, .328f, .514f, FX(.80f), p_, 0, t, 0, 0); if (y - h < FY(.265f)) break; y -= h; quebra(FX(.096f), y, .328f, .514f, FX(.80f), p_, tintaM(CINZA), t, 1, 0); y -= FY(.010f); } }
    else if (aba == STATS) { const char *n; for (i = 0; i < 8; i++) menuEscreve(FX(.095f), FY(.214f + i * .047f), HD(.348f, .392f), HD(.514f, .618f), tintaM(nivel && i == cat ? AMARELO : CINZA), CAT[i]);
        for (i = 0; i < 13 && statsRow(cat, i, &n, s); i++) { float y = FY(HD(.224f, .226f) + i * .0425f), sx = .328f, sy = .478f, ty = y + FY(.0425f - .0955f * sy) / 2; if (!(i & 1)) retangulo(FX(.368f), y, FX(.533f), FY(.040f), 30, 30, 30, (int)(110 * alfa)); menuEscreve(FX(.376f), ty, sx, sy, tintaM(CINZA), n); menuEscreve(FX(.893f) - menuLargura(sx, s), ty, sx, sy, tintaM(CINZA), s); } }
    else if (aba == CONTROLES && sub) controle_();
    else for (i = 0; l[i] != 255; i++) linhas_(i, l);
    retangulo(0, FY(.192f), LARG, 1, 70, 70, 70, 128); retangulo(0, FY(.808f), LARG, 1, 70, 70, 70, 128);
    {   static const Dica M0[] = {{B_ESQ, B_DIR, "MOVE", -1}, {-1, -1, "SELECT", B_X}, {-1, -1, "BACK", B_O}}, LI[] = {{B_CIMA, B_BAIXO, "MOVE", -1}, {B_ESQ, B_DIR, "ADJUST", -1}, {-1, -1, "BACK", B_O}}, SE[] = {{B_CIMA, B_BAIXO, "MOVE", -1}, {-1, -1, "SELECT", B_X}, {-1, -1, "BACK", B_O}}, ST[] = {{B_CIMA, B_BAIXO, "MOVE", -1}, {-1, -1, "BACK", B_O}}, CT[] = {{-1, -1, "CONTROL TYPE", B_QUAD}, {-1, -1, "BACK", B_O}};
        Dica d[3]; if (!nivel) dicas(0, M0, 3);
        else if (aba == MAPA) { d[0] = (Dica){B_L2, B_R2, "ZOOM", -1}; d[1] = (Dica){B_ANA, -1, "MOVE", -1}; d[2] = (Dica){-1, -1, "PLAYER", B_TRI}; dicas(0, d, 3); d[0] = (Dica){-1, -1, legendaOn ? "LEGEND OFF" : "LEGEND ON", B_QUAD}; d[1] = (Dica){-1, -1, guiaMarcada(&x, &x) ? "WAYPOINT OFF" : "WAYPOINT ON", B_X}; d[2] = (Dica){-1, -1, "BACK", B_O}; dicas(1, d, 3); }
        else if (aba == BRIEF) { d[0] = (Dica){B_CIMA, B_BAIXO, "SCROLL", -1}; d[1] = (Dica){-1, -1, missaoB ? "DIALOGUE" : "MISSION TEXT", B_QUAD}; d[2] = (Dica){-1, -1, "BACK", B_O}; dicas(0, d, 3); }
        else if (aba == STATS) dicas(0, ST, 2); else if (aba == CONTROLES && sub) dicas(0, CT, 2); else { int o = l[item]; if (o == O_CONFIG || o == O_GRAF || o == O_DEF || o == O_LOAD || o == O_SAVE) dicas(0, SE, 3); else dicas(0, LI, 3); } }
}

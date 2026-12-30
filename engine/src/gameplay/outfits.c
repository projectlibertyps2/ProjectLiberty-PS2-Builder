/* guarda-roupa por pecas: jaqueta, calca, sapato, chapeu e oculos em qualquer combinacao. As lojas vendem o que vendem no jogo (PECAS.DAT, tools/clothes.py)
   e o armario de cada casa mostra tudo o que ja foi comprado. O corpo e montado na memoria, no formato do PERS.DAT, com as pecas escolhidas. */
#include "../character/model.h"
typedef struct { u8 tipo, loja, piece, colour; u32 ini, nv, nt, tex, tam; s16 preco, conj; char nome[36]; } Item;
int leParte(const char *nome, u32 off, u32 n, u8 *dest);
#define MAXI 96
static u8 cab_[2048 * 4] __attribute__((aligned(64))); static Item *it; static int nIt, baseTam, baseIni;
int veste[5] = {-1, -1, -1, -1, -1}; static u8 tem[MAXI / 8]; extern int roupaAtual, dinheiro; int persCorpo(u8 *d); void caixa(int x, int y, int w, int h, int a); void escreve(float x, float y, float e, u32 cor, const char *t); int larguraTexto(const char *t); void retangulo(float x, float y, float w, float h, int r_, int g_, int b_, int a_);
#define TEM(i) (tem[(i) >> 3] >> ((i) & 7) & 1)
#define GANHA(i) (tem[(i) >> 3] |= 1 << ((i) & 7))
static int abre(void) {
    int i, t; if (nIt) return 1; if (!leParte("PECAS.DAT", 0, sizeof cab_, cab_) || ((u32 *)cab_)[0] != 0x31434550) return 0; /* "PEC1" */
    i = ((u32 *)cab_)[1]; if (i > MAXI) return 0; it = (Item *)(cab_ + 16); baseTam = ((u32 *)cab_)[2]; baseIni = (16 + 64 * i + 2047) & ~2047; nIt = i;
    for (t = 0; t < 3; t++) for (i = 0; i < nIt; i++) if (it[i].tipo == t) { GANHA(i); if (veste[t] < 0) veste[t] = i; break; } /* a roupa com que ele chega */
    return 1;
}
/* monta o corpo com as cinco pecas; so troca o Niko quando tudo ja foi lido */
static int monta(const int *q) {
    static const u8 ORD[5] = {2, 3, 5, 6, 7}; u8 *b, *pc_[5] = {0}, *d = 0, *o; int k, i, ok = 0; u32 nv, nt, nx = 6, tam, bv, bt, nb, os;
    if (!abre() || !(b = memalign(64, baseTam))) return 0;
    if (!leParte("PECAS.DAT", baseIni, baseTam, b)) goto fim;
    nb = ((u32 *)b)[0]; bv = nv = ((u32 *)b)[1]; bt = nt = ((u32 *)b)[2]; os = nb * sizeof(Osso); tam = 0;
    for (k = 0; k < 5; k++) if (q[k] >= 0) { Item *a = &it[q[k]]; if (!(pc_[k] = memalign(64, a->tam)) || !leParte("PECAS.DAT", a->ini, a->tam, pc_[k])) goto fim; nv += a->nv; nt += a->nt; if (k > 2) nx++; }
    for (tam = 16 + os + nv * sizeof(VertP) + nt * 8 + 16, k = 0; k < 8; k++) tam += 128 * 64 + 96;
    if (!(d = memalign(64, tam))) goto fim;
    ((u32 *)d)[0] = nb; ((u32 *)d)[1] = nv; ((u32 *)d)[2] = nt; ((u32 *)d)[3] = nx; memcpy(d + 16, b + 16, os + bv * sizeof(VertP));
    {   u8 *v = d + 16 + os + bv * sizeof(VertP); u16 *t = (u16 *)(d + 16 + os + nv * sizeof(VertP)), *s = (u16 *)(b + 16 + os + bv * sizeof(VertP)); u32 n = bv; int hx = 6;
        u8 *tx[8] = {0}, *x = b + ((16 + os + bv * sizeof(VertP) + bt * 8 + 15) & ~15); static const u8 B_[3] = {0, 1, 4};
        for (i = 0; i < 3; i++) { tx[B_[i]] = x; x += (sizeof(TexD) + ((TexD *)x)->w * ((TexD *)x)->h / 2 + 15) & ~15; }
        for (i = 0; i < (int)bt; i++, t += 4, s += 4) { t[0] = s[0]; t[1] = s[1]; t[2] = s[2]; t[3] = B_[s[3]]; }
        for (k = 0; k < 5; k++) if (pc_[k]) { Item *a = &it[q[k]]; int tn = k < 3 ? ORD[k] : hx++; memcpy(v, pc_[k], a->nv * sizeof(VertP)); s = (u16 *)(pc_[k] + a->nv * sizeof(VertP));
            for (i = 0; i < (int)a->nt; i++, t += 4, s += 4) { t[0] = s[0] + n; t[1] = s[1] + n; t[2] = s[2] + n; t[3] = tn; }
            v += a->nv * sizeof(VertP); n += a->nv; tx[tn] = pc_[k] + a->tex; }
        o = d + ((((u8 *)t - d) + 15) & ~15);
        for (i = 0; i < (int)nx; i++) { int z; if (!tx[i]) goto fim; z = (sizeof(TexD) + ((TexD *)tx[i])->w * ((TexD *)tx[i])->h / 2 + 15) & ~15; memcpy(o, tx[i], z); o += z; }
    }
    for (k = 0; k < 5; k++) { free(pc_[k]); pc_[k] = 0; } free(b); b = 0;
    ok = persCorpo(d); d = 0; if (ok) roupaAtual = -1;
fim: for (k = 0; k < 5; k++) if (pc_[k]) free(pc_[k]); if (b) free(b); if (d) free(d);
    return ok;
}
/* memoria do jogo salvo: 24 bytes */
void roupaGuarda(u8 *r) { int k; abre(); r[0] = 0xA5; for (k = 0; k < 5; k++) r[1 + k] = veste[k] + 1; memcpy(r + 6, tem, sizeof tem); }
void roupaVolta(const u8 *r) { int k; if (r[0] != 0xA5 || !abre()) return; for (k = 0; k < 5; k++) { int i = r[1 + k] - 1; if (i < nIt && (i < 0 ? k > 2 : it[i].tipo == k)) veste[k] = i; } memcpy(tem, r + 6, sizeof tem); if (roupaAtual < 0) monta(veste); }
/* what the scripts ask about: the number of the piece (what 0) and of its colour (1) in the game; part 0 jacket, 1 trousers, 2 shoes, 3 hat, 4 glasses. -1 nothing there */
int suitAsked; int nikoWears(int part, int what) { int i; if (part < 0 || part > 4 || !abre()) return -1; i = veste[part]; if (part < 3) suitAsked = 1; return i < 0 ? -1 : what ? it[i].colour : it[i].piece; }
int nikoDress(int part, int piece) { int i; if (!abre()) return 0; for (i = 0; i < nIt; i++) if (it[i].tipo == part && it[i].piece == piece) { veste[part] = i; return 1; } if (piece < 0) veste[part] = -1; return 0; }
int roupaCasa(void) { return monta(veste); } /* de volta a roupa escolhida (tira a de medico) */
/* ---- menu: esquerda e direita trocam o tipo, cima e baixo a peca; o Niko veste na hora para ver */
static int aberto, loja, tipo, sel, lista[MAXI], nl, prova[5], visto; static float espera_, giro; static const char *msg; static float tMsg;
static void enche_(void) { int i; nl = 0; if (tipo > 2) lista[nl++] = -1; for (i = 0; i < nIt; i++) if (it[i].tipo == tipo && ((it[i].loja & loja) || TEM(i))) lista[nl++] = i; for (sel = 0, i = 0; i < nl; i++) if (lista[i] == prova[tipo]) sel = i; }
int roupasMenu(void) { return aberto; }
int roupasAbre(int l) { int k; if (!abre()) return 0; loja = l; tipo = 0; for (k = 0; k < 5; k++) prova[k] = veste[k]; if (roupaAtual >= 0) monta(veste); aberto = 1; visto = 1; tMsg = 0; giro = 0; enche_(); som("menu_ok", 70); return 1; }
static void prova_(void) { int i = lista[sel]; prova[tipo] = i; if (i >= 0 && it[i].conj >= 0) prova[1] = it[i].conj; visto = 0; espera_ = .3f; }
int roupasAnda(float dt, float rx, u16 novo) {
    extern float rumo; if (!aberto) return 0; if (tMsg > 0) tMsg -= dt; rumo += rx * 2.5f * dt;
    if (novo & (PAD_LEFT | PAD_RIGHT | PAD_L1 | PAD_R1)) { int k; for (k = 0; k < 5; k++) if (prova[k] != veste[k]) { prova[k] = veste[k]; visto = 0; espera_ = .3f; } tipo = (tipo + (novo & (PAD_RIGHT | PAD_R1) ? 1 : 4)) % 5; enche_(); som("menu_mexe", 70); }
    if ((novo & (PAD_UP | PAD_DOWN)) && nl > 1) { int k; for (k = 0; k < 5; k++) prova[k] = veste[k]; sel = (sel + (novo & PAD_DOWN ? 1 : nl - 1)) % nl; prova_(); som("menu_mexe", 70); }
    if (!visto && (espera_ -= dt) <= 0) { visto = 1; if (!monta(prova)) { msg = "Not in your size today"; tMsg = 2; } }
    if (novo & PAD_CROSS) { int i = lista[sel], c = i >= 0 ? it[i].conj : -1, pr = i < 0 || TEM(i) ? 0 : it[i].preco; tMsg = 2;
        if (dinheiro < pr) msg = "Not enough money"; else { int k; dinheiro -= pr; { void storyShop(int, int); storyShop(loja, 1); } if (i >= 0) { GANHA(i); if (c >= 0) GANHA(c); } prova[tipo] = i; if (pr && c >= 0) prova[1] = c; for (k = 0; k < 5; k++) veste[k] = prova[k]; monta(veste); visto = 1; msg = pr ? "Bought. Looking sharp" : "Wearing it"; som(pr ? "dinheiro" : "menu_ok", 80); } }
    if (novo & PAD_CIRCLE) { int k, d = 0; for (k = 0; k < 5; k++) d |= prova[k] != veste[k]; if (d) monta(veste); aberto = 0; som("menu_ok", 60); }
    return 1;
}
void roupasDesenha(float e) {
    static const char *T_[5] = {"Jackets", "Pants", "Shoes", "Hats", "Glasses"}; char s[24]; int i, a, x = LARG - 262 * e; if (!aberto) return;
    caixa(x, 84, 250 * e, 262, 0x68); escreve(x + 12 * e, 92, 1.05f * e, 0x8040c8ff, loja == 1 ? "Russian clothes" : loja == 2 ? "MODO" : loja == 4 ? "Perseus" : "Wardrobe");
    sprintf(s, "< %s >", T_[tipo]); escreve(x + (238 - larguraTexto(s) * .9f) * e, 94, .9f * e, 0x80C0C0C0, s);
    a = sel - 3; if (a > nl - 8) a = nl - 8; if (a < 0) a = 0;
    for (i = a; i < nl && i < a + 8; i++) { int y = 120 + (i - a) * 24, q = lista[i];
        if (i == sel) retangulo(x + 5 * e, y - 3, 240 * e, 22, 210, 130, 30, 0x60);
        escreve(x + 12 * e, y, .78f * e, q == veste[tipo] ? 0x8060E0FF : 0x80808080, q < 0 ? tipo == 3 ? "No hat" : "No glasses" : it[q].nome);
        if (q >= 0) { if (TEM(q)) strcpy(s, q == veste[tipo] ? "Worn" : "Yours"); else sprintf(s, "$%d", it[q].preco); escreve(x + (238 - larguraTexto(s) * .78f) * e, y, .78f * e, 0x80609860, s); } }
    escreve(x + 12 * e, 322, .75f * e, tMsg > 0 ? 0x8040c8ff : 0x80606060, tMsg > 0 ? msg : loja ? "X: buy or wear   O: leave" : "X: wear   O: close");
}

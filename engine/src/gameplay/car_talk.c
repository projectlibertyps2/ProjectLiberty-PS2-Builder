/* conversas do Niko com o Roman e o Little Jacob no carro (CONVERSA.DAT, feito da copia do jogador por tools/conversations.py).
   Uma conversa por vez, sem repetir; o radio abaixa enquanto ela dura e volta ao normal no fim (sound.c le trajetoAtivo). */
#include "../character/model.h"
typedef struct { u16 quem, bebado; u32 setor, falas, bytes; } Conv; typedef struct { u32 pos, bytes; float dur; u32 txt; } Fala;
int falaConversa(u32 pos, u32 bytes), falando(void); float bebadoNivel(void);
static u32 cab_[512] __attribute__((aligned(64))); static u8 blo[4096] __attribute__((aligned(64)));
static int n, est, atual, li, ultimo = -1; static volatile int pv; static float t, espera_ = 5, gap; static u8 usada[96]; static const char *leg;
int trajetoPede; /* menu de debug: comeca ja */
#define C_ ((Conv *)(cab_ + 2))
void trajetoInicia(void) { if (!lePedaco("CONVERSA.DAT", 0, 2048, cab_) || cab_[0] != 0x31564E43) { n = 0; return; } n = cab_[1]; if (n > 96) n = 96; }
int missionTalking(void); int trajetoAtivo(void) { return est >= 1 || missionTalking(); }
static void acaba(void) { est = 0; t = 0; espera_ = 22; leg = 0; }
static int sorteia(int quem, int beb) { int i, v, k, c = -1; for (v = 0; v < 2 && c < 0; v++) { for (k = 0, i = 0; i < n; i++) k += C_[i].quem == quem && C_[i].bebado == beb && !usada[i]; if (k) { k = (ciclos() >> 7) % k; for (i = 0; i < n; i++) if (C_[i].quem == quem && C_[i].bebado == beb && !usada[i] && !k--) { c = i; break; } } else for (i = 0; i < n; i++) if (C_[i].quem == quem && C_[i].bebado == beb) usada[i] = 0; } return c; }
int trajetoComeca(int quem) { /* ja (menu de teste) */ int c; if (!n || est || quem < 0) return 0; c = sorteia(quem, bebadoNivel() > .45f); if (c < 0) return 0; usada[c] = 1; atual = c; pv = 0; if (!pedePedaco("CONVERSA.DAT", C_[c].setor * 2048, (C_[c].bytes + 2047) & ~2047u, blo, &pv)) { usada[c] = 0; return 0; } est = 1; li = 0; gap = .4f; return 1; }
/* quem: 0 Roman, 1 Jacob sentado ao lado; -1 ninguem */
void trajetoAnda(float dt, int quem) {
    if (!n) return; if (quem != ultimo) { ultimo = quem; if (!est) { t = 0; espera_ = 5; } }
    if (!est) { leg = 0; if (quem >= 0 && trajetoPede) { trajetoPede = 0; trajetoComeca(quem); return; } if (quem < 0 || estrelas) { t = 0; return; } if (carroVel(dirigindo) > 2) t += dt; if (t > espera_ && !falando()) trajetoComeca(quem); return; }
    if (est == 1) { if (pv == 2) est = 2; else if (!pv) acaba(); return; }
    if (falando()) { gap = .22f; return; }
    leg = 0; if (quem < 0 || li >= (int)C_[atual].falas) { acaba(); return; } /* desceu do carro: a frase termina e a conversa para */
    if ((gap -= dt) > 0) return;
    { Fala *f = (Fala *)blo + li++; if (falaConversa(f->pos, f->bytes)) leg = (const char *)blo + f->txt; gap = .22f; }
}
void legenda(const char *p) { /* legenda em ate quatro linhas */
    char l[4][56]; int k = 0, m = 0, i; extern int subOn; void briefAdd(int, const char *); if (!p || pausado) return; briefAdd(0, p); if (!subOn) return; memset(l, 0, sizeof l);
    while (*p && k < 4) { int q = 0; while (p[q] && p[q] != ' ' && q < 50) q++; if (m + q > 46 && m) { k++; m = 0; if (k == 4) break; } if (m) l[k][m++] = ' '; memcpy(l[k] + m, p, q); m += q; p += q; while (*p == ' ') p++; }
    if (k > 3) k = 3; for (i = 0; i <= k; i++) texto(LARG / 2 - larguraTexto(l[i]) / 2, ALT - 40 - (k - i) * 20, l[i]);
}
void trajetoHud(void) { legenda(leg); }
int trajetoEstado(int *linha) { *linha = li; return est ? atual : -1; } /* bancada */

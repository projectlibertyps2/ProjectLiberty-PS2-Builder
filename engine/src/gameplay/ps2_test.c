/* Debug > PS2 Test: o jogo roda sozinho por um roteiro de uns 5 minutos e termina numa tela parada com os numeros de cada trecho, para fotografar no console.
   EE = trabalho da CPU por quadro; GS = quanto a CPU ainda esperou o video terminar depois disso (0 = o video sobra). MIN = o pior segundo do trecho. */
#include "engine.h"
int ps2Olha; static char *ol_; int ps2Pede; const char *ps2Trecho; int ps2N, ps2Total; float ps2Dur = 1; int ps2De, ps2Ate = 99; /* ps2De, ps2Ate: so estes trechos (bancada); */ /* ps2Dur: a bancada encurta os trechos */
extern int minutos, estrelas, vida, dinheiro, buscaVisto, dirigindo, vibraLiga, explosoes, aaModo; extern float buscaX, buscaZ; extern u64 perf[16]; extern u32 regOcup, regQ;
void persAnda(float, float, float, float, u16), carroPiloto(float *, u16 *), carrosLimpa(void), persPoeNoCarro(int), carroPoe(int, float, float, float), carroRumo(int, float), interiorFecha(void), climaForca(int), explode(float, float, float), escreve(float, float, float, u32, const char *), vibraPara(void), caixa(int, int, int, int, int), grava(const char *, const char *);
float chao(float, float, float); int levaPara(float, float), carroCria(int), carroUltimo(void), salaDentro(void), policiaMorto(void), rotaPasso(float, float *, float *, float *, float *); u32 ramLivre(void); int padLe(u16 *);
enum { A_PE, VOLANTE, PARADO, SALA, POLICIA };
typedef struct { const char *nome; u8 modo, sala, chuva, bloom, aa, seg; short hora; float x, z; } Trecho;
static const Trecho R_[] = {
    {"Centre, day", A_PE, 0, 0, 1, 0, 20, 14 * 60, -48, 112}, {"Centre, night", A_PE, 0, 0, 1, 0, 20, 22 * 60, -48, 112}, {"Bloom off", PARADO, 0, 0, 0, 0, 10, 22 * 60, -48, 112},
    {"Anti-alias low", PARADO, 0, 0, 1, 1, 10, 22 * 60, -48, 112}, {"Anti-alias high", PARADO, 0, 0, 1, 2, 10, 22 * 60, -48, 112}, {"Drive, city", VOLANTE, 0, 0, 1, 0, 40, 13 * 60, -48, 700},
    {"Drive, Bohan", VOLANTE, 0, 0, 1, 0, 30, 17 * 60, 600, -900}, {"Drive, Broker", VOLANTE, 0, 0, 1, 0, 40, 12 * 60, 1000, 1000}, {"Drive, rain", VOLANTE, 0, 1, 1, 0, 25, 21 * 60, -48, 330},
    {"Museum", SALA, 26, 0, 1, 0, 15, 13 * 60, 0, 0}, {"Bahama Mamas", SALA, 31, 0, 1, 0, 15, 22 * 60, 0, 0}, {"Comedy show", SALA, 23, 0, 1, 0, 20, 21 * 60, 0, 0}, {"5 stars, blasts", POLICIA, 0, 0, 1, 0, 35, 15 * 60, -48, 112}};
#define NT (int)(sizeof R_ / sizeof *R_)
typedef struct { float fps, min, ee, gs, pior, mb, ocup, andou; int erros, livre; u8 fez; } Res;
static Res V[NT]; static int mostra_, livreFim, errosT; static float carga_, tTotal; static const char *vazio_[] = {0}; static char *txt_; static char trava_[1300]; static u32 bq_; static u64 pa_[16];
/* linha do canto durante o teste e a tela final; chamado pelo quadro */
void ps2Desenha(void) {
    float e = larg / 512.0f; char s[64]; int i, k; if (!mostra_ && !ps2Trecho) return;
    cabe(4); ad(1); REG(0x47, (1ull << 16) | (1ull << 17)); /* por cima de tudo */
    if (!mostra_) { sprintf(s, "PS2 TEST %d/%d  %s", ps2N, ps2Total, ps2Trecho); escreve(22 * e, 26, .9f * e, 0x8060e0ff, s); escreve(22 * e, 46, .75f * e, 0x80c0c0c0, "Hold SELECT to stop"); return; }
    static const char *T_[8] = {"PART", "FPS", "MIN", "EE ms", "GS ms", "MB/s", "ERR", "FREE KB"}; static const short X_[8] = {22, 160, 205, 250, 304, 356, 404, 440};
    caixa(0, 0, LARG, ALT, 128); caixa(0, 0, LARG, ALT, 128); sprintf(s, "PS2 TEST  r79  %s  %s  %d min %02d s", doDisco ? "DISC/USB" : "HOST", larg == 512 ? "512" : larg == 426 ? "426" : "320", (int)tTotal / 60, (int)tTotal % 60); escreve(22 * e, 24, e, 0x80ffffff, s);
    for (k = 0; k < 8; k++) escreve(X_[k] * e, 50, .78f * e, 0x8060e0ff, T_[k]);
    for (i = 0; i < NT; i++) { const Res *r = &V[i]; float y = 70 + i * 22; u32 c = !r->fez ? 0x80707070 : r->fps < 20 || r->min < 15 ? 0x805060ff : r->fps < 27 ? 0x8050d0ff : 0x80e0e0e0; escreve(22 * e, y, .82f * e, c, R_[i].nome); if (!r->fez) { escreve(160 * e, y, .82f * e, c, "not run"); continue; }
        for (k = 1; k < 8; k++) { if (k == 1) sprintf(s, "%.1f", r->fps); else if (k == 2) sprintf(s, "%.0f", r->min); else if (k == 3) sprintf(s, "%.1f", r->ee); else if (k == 4) sprintf(s, "%.1f", r->gs); else if (k == 5) sprintf(s, "%.2f", r->mb); else if (k == 6) sprintf(s, "%d", r->erros); else sprintf(s, "%d", r->livre); escreve(X_[k] * e, y, .82f * e, c, s); } }
    sprintf(s, "Loading %.2f MB/s   disc errors %d   free at the end %d KB", carga_, errosT, livreFim); escreve(22 * e, 362, .82f * e, 0x80ffffff, s);
    escreve(22 * e, 388, .9f * e, 0x8060e0ff, "Take a photo of this screen. Press X to go back.");
}
static int passo(float lx, float ly, float rx, float ry, u16 b) { /* um quadro; 1 = o jogador segura SELECT para parar */
    static float seg_; u16 t = 0; persAnda(lx, ly, rx, ry, b); if (!interior) { atualiza(); carrega(); } quadro(0); seg_ = padLe(&t) && (t & PAD_SELECT) ? seg_ + dtQuadro : 0; return seg_ > 1; }
static int espera_(int n) { while (n-- > 0) if (passo(0, 0, 0, 0, 0)) return 1; return 0; }
static void vaiCarro(void) {
    float x = px, y = py, z = pz, g = 0; int j, k; rotaPasso(0, &x, &y, &z, 0); rotaPasso(3, &x, &y, &z, &g); for (j = 0; j < 30; j++) rotaPasso(.05f, &x, &y, &z, &g);
    { float c = chao(x, z, y + 2); persPoeY(x, c > -1e8f ? c : y, z, g); } yaw = rumo = g; carrosLimpa(); espera_(3); for (k = 0; k < 40 && !carroCria(1); k++) espera_(5);
    if (k < 40) { persPoeNoCarro(carroUltimo()); carroPoe(dirigindo, x, py, z); carroRumo(dirigindo, g); } espera_(5);
}
void ps2Roda(void) {
    float px0 = px, pz0 = pz; int i, sala0 = salaDentro(), min0 = minutos, est0 = estrelas, vida0 = vida, din0 = dinheiro, bl0 = efeitoBloom, aa0 = aaModo, vib0 = vibraLiga, err0 = errosDisco, para = 0; u32 cb = 0; float cs = 0, livreF;
    ps2Pede = 0; memset(V, 0, sizeof V); ps2Total = NT; tTotal = 0; vibraLiga = 0; vibraPara();
    for (i = ps2De; i < NT && i < ps2Ate && !para; i++) {
        const Trecho *q = &R_[i]; Res *r = &V[i]; u32 b0, ant, m0, bytes0; u64 p0[4]; u32 oc0, qq0; float t = 0, tS = 0, tE = 0, y0; int n = 0, nS = 0, e0, livre = 1 << 30, l_;
        ps2N = i + 1; ps2Trecho = q->nome; estrelas = 0; vida = 100; { void jogadorSolta(void); jogadorSolta(); } /* sem isto ele seguia "dentro" do carro do trecho anterior e o proximo comecava embaixo do mapa */ carrosLimpa(); minutos = q->hora; efeitoBloom = q->bloom; aaModo = q->aa;
        b0 = bytesLidos; m0 = ciclos();
        if (q->modo == SALA) { cargaInicia(0); interiorComeca(q->sala); cargaFim(); }
        else if (interior || fabsf(px - q->x) + fabsf(pz - q->z) > 1) { if (interior) { cargaInicia(0); interiorFecha(); levaPara(q->x, q->z); cargaFim(); } else levaPara(q->x, q->z); }
        { float s_ = (ciclos() - m0) / 294912000.0f; if (bytesLidos - b0 > 500000 && s_ < 13) { cb += bytesLidos - b0; cs += s_; } }
        climaForca(q->chuva); if (q->modo == VOLANTE) vaiCarro(); para = espera_(20); y0 = yaw;
        e0 = errosDisco; bytes0 = bytesLidos; memcpy(p0, perf, sizeof p0); oc0 = regOcup; qq0 = regQ; r->min = 99; ant = ciclos();
        while (t < q->seg * ps2Dur && !para) {
            float lx = 0, ly = 0, dt; u16 b = 0; u32 a;
            if (q->modo == VOLANTE) carroPiloto(&lx, &b); else if (q->modo == A_PE || q->modo == POLICIA) { /* parado com 5 estrelas ele se rende e e preso */ yaw = y0 + sinf(t * .35f) * 1.6f; ly = -1; } else yaw = y0 + t * .4f;
            if (q->modo == POLICIA) { estrelas = 5; vida = 100; buscaX = px; buscaZ = pz; buscaVisto = 1; if (tE > 3.5f) { tE = 0; explode(px + sinf(yaw) * 18, py + .5f, pz + cosf(yaw) * 18); } }
            vida = 100; para = passo(lx, ly, 0, 0, b); a = ciclos(); dt = (a - ant) / 294912000.0f; ant = a; t += dt; tS += dt; tE += dt; n++; nS++; if (dt > r->pior) r->pior = dt; if (!doDisco && dt > .1f) { extern u32 bloqT; extern const char *bloqN; int l = strlen(trava_); if (l < 1100) { extern u32 suspT[]; int z_; l += sprintf(trava_ + l, "perf"); for (z_ = 0; z_ < 15; z_++) l += sprintf(trava_ + l, " %.0f", (float)(perf[z_] - pa_[z_]) / 294912); l += sprintf(trava_ + l, " susp"); for (z_ = 0; z_ < 8; z_++) l += sprintf(trava_ + l, " %.0f", suspT[z_] / 294912.0f); l += sprintf(trava_ + l, "\n"); } if (l < 1100) sprintf(trava_ + l, "%d: %.0f ms em %.1f s, leitura presa %.0f ms em %s, ultimo %s\n", i + 1, dt * 1000, t, (bloqT - bq_) / 294912.0f, bloqN, lendoNome); } { extern u32 bloqT, suspT[]; bq_ = bloqT; memcpy(pa_, perf, sizeof pa_); memset(suspT, 0, 32); } { static float ax_, az_; float d_ = sqrtf((px - ax_) * (px - ax_) + (pz - az_) * (pz - az_)); if (d_ < 5) r->andou += d_; ax_ = px; az_ = pz; }
#ifndef SEM_TESTE
            if (ps2Olha == 2) { /* batidas secas do carro contra o mapa: velocidade antes e depois, triangulo e altura dele em relacao ao carro */
                extern int paredeN, paredeFonteC, paredeFonteB; extern float paredeT[9], paredeX, paredeZ, paredeV; float carroVel(int); extern float pilotoFora; static int n0_, no_; static float va_, tq_; float v_ = dirigindo >= 0 ? carroVel(dirigindo) : 0; tq_ += dt; if (!ol_) ol_ = calloc(1, 12000);
                if (paredeN != n0_ && ol_ && va_ - v_ > 2.5f && tq_ > .4f && no_ < 11600) { tq_ = 0; no_ += sprintf(ol_ + no_, "BATE %d t%.1f carro %.1f %.1f %.1f rumo %.2f v %.1f>%.1f ponto %.1f %.1f setor %d tri %d y %.1f %.1f %.1f xz %.1f %.1f %.1f %.1f %.1f %.1f fora %.1f\n", i + 1, t, px, py, pz, rumo, va_, v_, paredeX, paredeZ, paredeFonteC, paredeFonteB, paredeT[1] - py, paredeT[4] - py, paredeT[7] - py, paredeT[0], paredeT[2], paredeT[3], paredeT[5], paredeT[6], paredeT[8], pilotoFora); grava("host:olha.txt", ol_); }
                n0_ = paredeN; va_ = v_; }
            else if (ps2Olha) { static float to_; static int no_; int carroNoAr(int), persNoCarro(int *); extern int resgates; int nc_, noCarro = persNoCarro(&nc_); float chaoPasso(float, float, float); if (!ol_) ol_ = calloc(1, 12000); if (ol_ && (to_ += dt) > .5f && no_ < 11800) { to_ = 0; no_ += sprintf(ol_ + no_, "%d t%.1f p %.0f %.1f %.0f chao %.1f alto %.1f noCarro %d dir %d ar %d resg %d\n", i + 1, t, px, py, pz, chaoPasso(px, pz, py + 1.2f), chao(px, pz, py + 30), noCarro, dirigindo, dirigindo >= 0 ? carroNoAr(dirigindo) : -1, resgates); if (no_ % 7 == 0 || t < 3) grava("host:olha.txt", ol_); } }
#endif
            if (tS >= 1) { float f = nS / tS; if (f < r->min) r->min = f; nS = 0; tS = 0; l_ = ramLivre() >> 10; if (l_ < livre) livre = l_; }
        }
        r->fps = t > 0 ? n / t : 0; if (n) { r->ee = (perf[0] - p0[0] + perf[1] - p0[1]) / (n * 294912.0f); r->gs = (perf[2] - p0[2]) / (n * 294912.0f); } r->mb = t > 0 ? (bytesLidos - bytes0) / t / 1e6f : 0; r->ocup = regQ > qq0 ? (float)(regOcup - oc0) / (regQ - qq0) : 0;
        if (!doDisco) { char g_[80]; static char tudo_[900]; sprintf(g_, "%d %s %d quadros %.1f s, preparo %.1f s\n", i + 1, q->nome, n, t, (ant - m0) / 294912000.0f - t); if (strlen(tudo_) < 800) strcat(tudo_, g_); grava("host:ps2teste.txt", tudo_); }
        r->erros = errosDisco - e0; r->livre = livre == 1 << 30 ? (int)(ramLivre() >> 10) : livre; r->fez = t > 2 && !para; tTotal += t;
        etapa("ps2 test: next part");
    }
    ps2Trecho = 0; carga_ = cs > 0 ? cb / cs / 1e6f : 0; errosT = errosDisco - err0; livreF = ramLivre() >> 10; livreFim = livreF; estrelas = 0; vida = vida0 > 1 ? vida0 : 100; dinheiro = din0; efeitoBloom = bl0; aaModo = aa0; { void jogadorSolta(void); jogadorSolta(); } carrosLimpa(); climaForca(0); minutos = min0; (void)est0;
    { char *s = malloc(ol_ ? 16000 : 4200); int o = 0; if (s) { for (i = 0; i < NT; i++) if (V[i].fez || !ol_) o += sprintf(s + o, "%-16s fps %.1f min %.0f ee %.1f gs %.1f pior %.0f ms, %.2f MB/s disco %.0f%% erros %d livre %d KB, andou %.0f m%s\n", R_[i].nome, V[i].fps, V[i].min, V[i].ee, V[i].gs, V[i].pior * 1000, V[i].mb, V[i].ocup * 100, V[i].erros, V[i].livre, V[i].andou, V[i].fez ? "" : " (nao rodou)"); o += sprintf(s + o, "%s", trava_); o += sprintf(s + o, "carga %.2f MB/s, erros %d, livre no fim %d KB\n", carga_, errosT, livreFim); if (ol_) strcpy(s + o, ol_); } txt_ = s; }
    mostra_ = 1; { const char **av0 = aviso; int solto = 0; u16 t = 0; etapa("ps2 test: result"); aviso = vazio_; int q_ = 0; for (;;) { quadro(0); if (!doDisco) { if (++q_ == 40) grava("host:foto.txt", "fim"); if (q_ == 110 && txt_) grava("host:resultado.txt", txt_); } t = 0; padLe(&t); if (!(t & PAD_CROSS)) solto = 1; else if (solto) break; { extern int ps2Sai; if (ps2Sai) break; } } aviso = av0; } mostra_ = 0; free(txt_); txt_ = 0;
    if (sala0 >= 0) { cargaInicia(0); interiorComeca(sala0); cargaFim(); } else { cargaInicia(0); if (interior) interiorFecha(); levaPara(px0, pz0); cargaFim(); } vibraLiga = vib0;
}
int ps2Sai; /* bancada: sai da tela final sem botao */

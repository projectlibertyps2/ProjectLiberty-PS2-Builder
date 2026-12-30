/* As apresentacoes originais do Perestroika (cenas show_1 a show_8 do jogo do jogador, tools/cutscenes.py -> CABARE.DAT e SHOW.DAT).
   Comecam quando o Niko senta numa cadeira: artistas, cortinas e objetos seguem a animacao do jogo e a camera segue a camera da cena.
   O arquivo vem do disco aos pedacos: os modelos de cada parte e a animacao em blocos de 2 s; o relogio da cena segue o som. */
#include "../character/model.h"
#include "stats.h"
/* clube 3: cenas avulsas do menu de debug (CENA1.DAT a CENA6.DAT). cenaN: qual; cenaMundo: na cidade (senao, na sala do navio) */
int cenaN, cenaMundo; static char arqC[16] = "CENA1.DAT"; float cenaBase[3];
#define ARQ (clube == 3 ? arqC : clube == 2 ? "MANSAO.DAT" : clube ? "COMEDIA.DAT" : "CABARE.DAT")
#define NSHOW (clube >= 2 ? 1 : clube ? 6 : 8)
static int clube, sentaJa; /* clube de comedia (sala 23): os stand-ups do Ricky Gervais e do Katt Williams, no mesmo formato; ao entrar pela porta o Niko ja senta e o show comeca */
#define NSET (clube == 3 ? 40 : clube == 2 ? 16 : 10) /* setores de um bloco de animacao: a cena do apartamento tem mais ossos em cena */
#define NM 32 /* modelos na memoria: os da parte em cena e os da proxima */
#define NID 160
typedef struct { u32 setor, bytes; } ArqM; typedef struct { u32 show; float ini, dur; u32 n, nobj, by, por, se, setor, off; } ParteC; typedef struct { u32 f; s16 q[4]; float p[3]; } OssoP;
int salaMedo(void); float showSomTempo(void); void cameraFixa(float x, float y, float z, float yaw_, float pit_); int ioAnda(void); extern float camZoom, camRola; extern int modeloSempre, modeloIdFixo;
static u32 *cab; static ArqM *am; static ParteC *pt; static int nm, np_, kNiko = -1; /* kNiko: o "player" da cena; quem aparece e o Niko do jogo, com a roupa que estiver vestindo */
extern Modelo niko; static s16 deNiko[96]; static int mapaNiko; static float dedoN[96][12]; void jogadorPosePadrao(float (*L)[12]);
static struct { int k, est, id0, nid; u8 *b; u32 pos; volatile int pv; Modelo m; } md[NM]; /* est: 0 livre, 1 lendo, 2 pronto */
static u8 idUso[NID]; static int idBase = -1;
static struct { u8 *d; int parte, bloco; volatile int pv; } bl[2];
enum { FORA, SENTADO, CENA }; static int fase, vezShow = -1, parte = -1, cadeira = -1; static int teste_; static float t, tFase, volta[4], parado; static Pose P;
/* cadeiras com lugar (as outras tem plateia): x, y da sala, assento, rumo */
static const float CAD[][4] = {
#include "chairs.h"
};
/* clube: a primeira e a da porta; x, y da sala, assento, rumo (ab_clubchair, de frente para o palco) */
static const float CADC[][4] = {{-11.63f, 9.63f, 4.73f, 0.26f}, {-8.56f, 7.73f, 4.73f, -0.17f}, {-16.28f, 10.71f, 4.22f, 0.17f}, {-7.05f, 10.43f, 4.22f, 0.00f}, {-10.23f, 12.32f, 4.22f, -0.70f}, {-7.01f, 7.22f, 4.73f, -0.79f}, {-12.46f, 12.34f, 4.22f, 0.70f}};
#define CAD_(i) (clube ? CADC[i] : CAD[i])
#define NCAD (clube ? (int)(sizeof CADC / sizeof *CADC) : (int)(sizeof CAD / sizeof *CAD))
static int perto(void) { int i, k = -1; float m = .95f * .95f; for (i = 0; i < NCAD; i++) { float a = CAD_(i)[0] - px, b = -CAD_(i)[1] - pz, d = a * a + b * b; if (d < m && fabsf(CAD_(i)[2] - .5f - py) < .6f) { m = d; k = i; } } return k; }
static void espera_(volatile int *pv) { u32 t0 = ciclos(); while (*pv == 1 && ciclos() - t0 < 294912000u * 5) ioAnda(); }
static void solta(int i) { u32 j; if (!md[i].est) return; if (md[i].est == 1) { espera_(&md[i].pv); free(md[i].b); } else { espera(); for (j = 0; j < md[i].m.ntx; j++) texSolta(md[i].m.tex0 + j); modeloSolta(&md[i].m); } for (j = 0; (int)j < md[i].nid; j++) idUso[md[i].id0 + j] = 0; md[i].est = 0; md[i].nid = 0; md[i].b = 0; }
static void zeraBlocos(void) { int i; for (i = 0; i < 2; i++) { if (bl[i].d) espera_(&bl[i].pv); bl[i].parte = -1; bl[i].pv = 0; } }
static void soltaTudo(void) { int i; for (i = 0; i < NM; i++) solta(i); zeraBlocos(); for (i = 0; i < 2; i++) { free(bl[i].d); bl[i].d = 0; } }
void showPara(void) { soltaTudo(); free(cab); cab = 0; fase = FORA; parte = -1; camZoom = 1; camRola = 0; }
void showComeca(void) { /* ao entrar na sala: so o indice (23 KB) */
    u32 h[4] __attribute__((aligned(64))); int salaDentro(void); showPara(); { int c_ = cenaN ? 3 : salaDentro() == 23 ? 1 : salaDentro() == 3 ? 2 : 0; if (c_ != clube) vezShow = -1; clube = c_; sprintf(arqC, "CENA%d.DAT", cenaN); } sentaJa = clube; if (!lePedaco(ARQ, 0, 16, h) || h[0] != 0x42414331) return; if (!(cab = memalign(64, (h[3] + 2111) & ~63))) return; if (!lePedaco(ARQ, 0, h[3], cab)) { free(cab); cab = 0; return; }
    nm = h[1] & 0xffff; kNiko = (int)(h[1] >> 16) - 1; np_ = h[2]; am = (ArqM *)(cab + 4); pt = (ParteC *)(am + nm); if (idBase < 0) { int i; idBase = texNovo(); for (i = 1; i < NID; i++) texNovo(); }
    if (vezShow < 0) vezShow = (ciclos() >> 10) % NSHOW; else if (clube) vezShow = (vezShow + 1) % NSHOW;
}
int showAtivo(void) { return fase != FORA; }
int showFaixa(void) { return fase == CENA ? (cenaN ? cenaN - 1 : (int)pt[parte].show) : -1; }
static int primeiraParte(int s) { int i; for (i = 0; i < np_ && (int)pt[i].show != s; i++); return i; }
/* ---- modelos */
static int acha(int k) { int i; for (i = 0; i < NM; i++) if (md[i].est && md[i].k == k) return i; return -1; }
static const u8 *objetos(int p) { return (const u8 *)cab + pt[p].off; }
static int usa(int p, int k) { const u8 *o; u32 j; if (p < 0 || p >= np_) return 0; for (o = objetos(p), j = 0; j < pt[p].nobj; j++) { const u16 *h = (const u16 *)o; if (h[0] == k) return 1; o += 4 + h[1] * sizeof(OssoP); } return 0; }
static void carregaAnda(void) { /* um pedaco de cada vez */
    int i; for (i = 0; i < NM; i++) if (md[i].est == 1) { u32 tot = am[md[i].k].bytes;
        if (md[i].pv == 1) return; if (md[i].pos && md[i].pv != 2) { free(md[i].b); md[i].b = 0; md[i].est = 0; return; }
        if (md[i].pos < tot) { u32 n = tot - md[i].pos; if (n > 32768) n = 32768; if (pedePedaco(ARQ, am[md[i].k].setor * 2048 + md[i].pos, n, md[i].b + md[i].pos, &md[i].pv)) md[i].pos += n; return; }
        { extern int ossosTodos; int n = ((u32 *)md[i].b)[3], a, j, r, era = modeloIdFixo; for (a = 0; a + n <= NID; a++) { for (j = 0; j < n && !idUso[a + j]; j++); if (j == n) break; } if (a + n > NID) return;
          for (j = 0; j < n; j++) idUso[a + j] = 1; md[i].id0 = a; md[i].nid = n; modeloIdFixo = idBase + a; ossosTodos = 1; r = modeloLeMem(&md[i].m, md[i].b, 0); ossosTodos = 0; modeloIdFixo = era; md[i].b = 0; md[i].est = 2; if (!r) { md[i].m.ntx = 0; solta(i); } else md[i].m.semVerso = 1; }
        return; }
}
static int pede(int p) { /* garante os modelos da parte; 1 = todos prontos */
    const u8 *o = objetos(p); u32 j; int tudo = 1, i;
    for (j = 0; j < pt[p].nobj; j++) { const u16 *h = (const u16 *)o; int k = h[0]; o += 4 + h[1] * sizeof(OssoP); if (!am[k].bytes || k == kNiko) continue; /* carro: modelo do proprio jogo */ if ((i = acha(k)) >= 0) { if (md[i].est != 2) tudo = 0; continue; } tudo = 0; for (i = 0; i < NM; i++) if (md[i].est == 1) break; if (i < NM) continue; /* um por vez */
        for (i = 0; i < NM && md[i].est; i++); if (i == NM) continue; { u32 z_ = (am[k].bytes + 2111) & ~63; extern int mapaAbre(u32); if (!(md[i].b = memalign(64, z_)) && cenaMundo && mapaAbre(z_)) md[i].b = memalign(64, z_); if (!md[i].b) continue; } md[i].k = k; md[i].est = 1; md[i].pos = 0; md[i].pv = 0; }
    return tudo;
}
static void limpa(int a, int b) { int i; for (i = 0; i < NM; i++) if (md[i].est == 2 && !usa(a, md[i].k) && !usa(b, md[i].k)) solta(i); }
/* ---- animacao */
static const s16 *qA, *qB; static float qU; static int qParte = -1;
static u8 *bloco(int p, int b) { /* o bloco pronto, ou 0 (e pede) */
    int i, v; for (i = 0; i < 2; i++) if (bl[i].d && bl[i].parte == p && bl[i].bloco == b) { if (bl[i].pv == 2) return bl[i].d; if (bl[i].pv == 0) bl[i].parte = -1; return 0; }
    v = qParte >= 0 && qA && bl[0].d && (const u8 *)qA >= bl[0].d && (const u8 *)qA < bl[0].d + NSET * 2048 ? 1 : qParte >= 0 ? 0 : b & 1; if (bl[v].pv == 1) return 0; /* nunca por cima do quadro que esta na tela */ if (!bl[v].d && !(bl[v].d = memalign(64, NSET * 2048))) return 0; if (pt[p].se > NSET) return 0;
    if (pedePedaco(ARQ, (pt[p].setor + b * pt[p].se) * 2048, pt[p].se * 2048, bl[v].d, &bl[v].pv)) { bl[v].parte = p; bl[v].bloco = b; } return 0;
}
static int quadroEm(int p, float s) { /* os dois quadros em volta do instante; nao mistura os dois lados de um corte de camera */
    float f = s * 15; int n = (int)f, b; u8 *d; if (n < 0) { n = 0; f = 0; } if (n > (int)pt[p].n - 1) { n = pt[p].n - 1; f = n; } b = n / pt[p].por; d = bloco(p, b); if (!d) return 0;
    qA = (const s16 *)(d + (n - b * pt[p].por) * pt[p].by); qB = (const s16 *)((const u8 *)qA + pt[p].by); qU = f - n; if (qB[0]) qU = 0; qParte = p; if ((b + 1) * pt[p].por < pt[p].n) bloco(p, b + 1); /* so depois de sair do bloco velho */ return 1; }
static void monta(float *m, const float *q, const float *p) {
    float x = q[0], y = q[1], z = q[2], w = q[3]; m[0] = 1 - 2 * (y * y + z * z); m[1] = 2 * (x * y - z * w); m[2] = 2 * (x * z + y * w); m[3] = p[0]; m[4] = 2 * (x * y + z * w); m[5] = 1 - 2 * (x * x + z * z); m[6] = 2 * (y * z - x * w); m[7] = p[1]; m[8] = 2 * (x * z - y * w); m[9] = 2 * (y * z + x * w); m[10] = 1 - 2 * (x * x + y * y); m[11] = p[2]; }
static void vezes(float *o, const float *a, const float *b) { int i, j; for (i = 0; i < 3; i++) for (j = 0; j < 4; j++) o[i * 4 + j] = a[i * 4] * b[j] + a[i * 4 + 1] * b[4 + j] + a[i * 4 + 2] * b[8 + j] + (j == 3 ? a[i * 4 + 3] : 0); }
#define MIS(k) (qA[k] + (qB[k] - qA[k]) * qU)
/* cenas avulsas: posicao de raiz e da camera em 1/512 m, relativa a uma base em metros que vem em cada quadro (o navio tem 170 m) */
static float misR(int c, int e) { float a = qA[c] / 512.0f + qA[8 + e], b = qB[c] / 512.0f + qB[8 + e]; return a + (b - a) * qU; }
/* bancada: cenaRetrato = quem aparece de perto (1 = o primeiro da parte), cenaLado = de que lado */
int cenaRetrato; float cenaLado; static int nCab; static float cab_[16][6];
static void guardaCabeca(const float (*G)[12], int h, int f) { float bx = clube == 3 ? cenaBase[0] : 0, by = clube == 3 ? cenaBase[1] : 0, bz = clube == 3 ? cenaBase[2] : 0, *c; if (nCab >= 16 || h < 0 || f < 0) return; c = cab_[nCab++]; c[0] = bx - G[h][3]; c[1] = by + G[h][11] - .1638f; c[2] = bz + G[h][7]; c[3] = bx - G[f][3] - c[0]; c[5] = bz + G[f][7] - c[2]; }
static void camera(void) {
    if (cenaRetrato == 50) { extern float peOnde[4]; float a = peOnde[3] + cenaLado; camRola = 0; camZoom = 1.6f; cameraFixa(peOnde[0] + sinf(a) * 1.1f, peOnde[1] + .45f, peOnde[2] + cosf(a) * 1.1f, a + PI, -.3f); return; }
    if (cenaRetrato > 0 && cenaRetrato <= nCab) { const float *c = cab_[cenaRetrato - 1]; float a = atan2f(c[3], c[5]) + cenaLado; camRola = 0; camZoom = 1.6f; cameraFixa(c[0] + sinf(a) * .75f, c[1] + .06f, c[2] + cosf(a) * .75f, a + PI, 0); return; }
    if (clube == 3) { float a = qA[4] / 10430.0f, d = qB[4] / 10430.0f - a; d = atan2f(sinf(d), cosf(d)); cameraFixa(misR(1, 0) + cenaBase[0], misR(2, 1) + cenaBase[1], misR(3, 2) + cenaBase[2], a + d * qU, MIS(5) / 10430); camRola = MIS(6) / 10430; camZoom = .57735f / tanf(MIS(7) / 100 * PI / 360); return; }
    float a = qA[4] / 10430.0f, d = qB[4] / 10430.0f - a; d = atan2f(sinf(d), cosf(d)); cameraFixa(MIS(1) / 1024, MIS(2) / 1024, MIS(3) / 1024, a + d * qU, MIS(5) / 10430); camRola = MIS(6) / 10430; camZoom = .57735f / tanf(MIS(7) / 100 * PI / 360);
}
static int carroDe(int k) { return am[k].setor & 0x80000000 ? (int)(am[k].setor & 255) : cenaN == 6 ? (k == nm - 1 ? 28 : 7) : cenaN == 3 ? 4 : 30; } /* Schafter e o carro do Roman no cais; viatura; furgao */
/* os ossos da cena vem na ordem do modelo gravado (NOMES_N); os que ela nao tem (dedos) ficam relaxados, como no Niko parado */
static float locN[96][12]; static const struct { const char *nome; s8 pai; } NOMES_N[] = {
#include "niko_bones.h"
};
/* r77: portas e porta-malas do carro do Roman no cais, pelos segundos em que as maos encostam neles */
static float abre_(float s, float a, float b) { s = (s - a) / (b - a); s = s < 0 ? 0 : s > 1 ? 1 : s; return s * s * (3 - 2 * s); }
static void portasCais(int k) { void carroCenaAbre(int, float, float, float); float s = pt[parte].ini + t; carroCenaAbre(k, abre_(s, 60.6f, 61.5f) - abre_(s, 64, 65.6f) + abre_(s, 146, 146.7f) - abre_(s, 147.7f, 148.3f), abre_(s, 147.3f, 148) - abre_(s, 149.5f, 150), abre_(s, 97.5f, 98.6f) - abre_(s, 141.2f, 142.2f)); }
int peVelho; float peGiro, peOnde[4]; void cenaPe(int v) { peVelho = v; mapaNiko = 0; } /* bancada */
static void nikoCena(int nb) {
    int b, k; u32 j; static s8 pai_[96]; if (mapaNiko != nb) { mapaNiko = nb; /* os dedos ficam no fim da lista: arquivo antigo, sem eles, tem menos ossos */ jogadorPosePadrao(dedoN); for (j = 0; j < niko.nb && j < 96; j++) if (strstr(niko.os[j].nome, "Toe")) { float r_[12]; int i_; monta(r_, niko.os[j].q, niko.os[j].pos); peGiro = 0; for (i_ = 0; i_ < 11; i_++) if ((i_ & 3) != 3) peGiro += (r_[i_] - dedoN[j][i_]) * (r_[i_] - dedoN[j][i_]); if (!peVelho) memcpy(dedoN[j], r_, 48); } /* r83: os dedos do pe ficam no repouso do esqueleto, como nas cenas do jogo; com os do Niko parado o pe saia torto */ for (j = 0; j < niko.nb && j < 96; j++) { deNiko[j] = -1; for (b = 0; b < (int)(sizeof NOMES_N / sizeof *NOMES_N) && b < nb; b++) if (!strcmp(niko.os[j].nome, NOMES_N[b].nome)) deNiko[j] = b; } }
    static float gc[96][12]; (void)pai_; for (b = 0; b < nb && b < 96; b++) { k = NOMES_N[b].pai; if (k < 0) memcpy(gc[b], locN[b], 48); else vezes(gc[b], gc[k], locN[b]); }
    for (j = 0; j < niko.nb && j < 96; j++) if (deNiko[j] >= 0) memcpy(P.G[j], gc[deNiko[j]], 48); else if (niko.os[j].pai >= 0) vezes(P.G[j], P.G[niko.os[j].pai], dedoN[j]);
    if (cenaRetrato == 50) for (j = 0; j < niko.nb && j < 96; j++) if (!strcmp(niko.os[j].nome, "Char_L_Toe0")) { const float *g = P.G[niko.os[j].pai], *d = P.G[j]; int m_ = clube == 3; peOnde[0] = -g[3] + (m_ ? cenaBase[0] : 0); peOnde[1] = g[11] - .1638f + (m_ ? cenaBase[1] : 0); peOnde[2] = g[7] + (m_ ? cenaBase[2] : 0); peOnde[3] = atan2f(-d[3] + g[3], d[7] - g[7]); }
}
static void confere(void); static int teste2_;
void showDesenha(void) {
    if (teste2_ && fase == CENA) confere();
    const u8 *o; u32 j; int i, b, c = clube == 3 ? 11 : 8, carro_ = 0; if (fase != CENA || qParte != parte || !qA) return; modeloSempre = 1; nCab = 0;
    for (o = objetos(parte), j = 0; j < pt[parte].nobj; j++) {
        const u16 *h = (const u16 *)o; const OssoP *r = (const OssoP *)(o + 4); int nb = h[1]; o += 4 + nb * sizeof(OssoP); i = acha(h[0]);
        for (b = 0; b < nb; b++, r++) { float q[4], p[3], L[12], l = 0; int k;
            if (r->f & 1) { for (k = 0; k < 4; k++, c++) q[k] = MIS(c) / 32767; } else for (k = 0; k < 4; k++) q[k] = r->q[k] / 32767.0f;
            if (clube == 3 && b == 0) { p[0] = -misR(c, 0); p[2] = misR(c + 1, 1); p[1] = misR(c + 2, 2); c += 3; } else if (r->f & 2) { for (k = 0; k < 3; k++, c++) p[k] = MIS(c) / 1024; } else for (k = 0; k < 3; k++) p[k] = r->p[k];
            if (!am[h[0]].bytes) { void carroCena(int, int, float, float, float, float); float fx_ = 2 * (q[0] * q[1] - q[2] * q[3]), fy_ = 1 - 2 * (q[0] * q[0] + q[2] * q[2]); if (cenaMundo) { carroCena(carro_, carroDe(h[0]), cenaBase[0] - p[0], cenaBase[1] + p[2] - .1638f, cenaBase[2] + p[1], atan2f(-fx_, fy_)); if (cenaN == 6 && carroDe(h[0]) == 7) portasCais(carro_); carro_++; } continue; }
            if (h[0] == kNiko) { if (b < 96) { for (k = 0; k < 4; k++) l += q[k] * q[k]; l = 1 / sqrtf(l + 1e-9f); for (k = 0; k < 4; k++) q[k] *= l; monta(locN[b], q, p); } continue; }
            if (i < 0 || md[i].est != 2) continue; for (k = 0; k < 4; k++) l += q[k] * q[k]; l = 1 / sqrtf(l + 1e-9f); for (k = 0; k < 4; k++) q[k] *= l; monta(L, q, p); k = md[i].m.os[b].pai; if (k < 0) memcpy(P.G[b], L, sizeof L); else vezes(P.G[b], P.G[k], L); }
        if (h[0] == kNiko) { nikoCena(nb); if (cenaRetrato) { int a_ = -1, b_ = -1; for (b = 0; b < (int)niko.nb; b++) { if (!strcmp(niko.os[b].nome, "Char_Head")) a_ = b; if (!strcmp(niko.os[b].nome, "C_forehead")) b_ = b; } guardaCabeca((const float (*)[12])P.G, a_, b_); } if (clube == 3) modeloDesenha(&niko, &P, cenaBase[0], cenaBase[1] - 1.1638f, cenaBase[2], 0); else modeloDesenha(&niko, &P, 0, -1.1638f, 0, 0); continue; }
        if (cenaRetrato && i >= 0 && md[i].est == 2) { int a_ = -1, b_ = -1; for (b = 0; b < (int)md[i].m.nb; b++) { const char *s_ = md[i].m.os[b].nome; if (!strcmp(s_, "Char_Head")) a_ = b; if (!strcmp(s_, "C_forehead") || !strcmp(s_, "FB_C_Brow")) b_ = b; } guardaCabeca((const float (*)[12])P.G, a_, b_); }
        if (i >= 0 && md[i].est == 2) { if (clube == 3) modeloDesenha(&md[i].m, &P, cenaBase[0], cenaBase[1] - 1.1638f, cenaBase[2], 0); else modeloDesenha(&md[i].m, &P, 0, -1.1638f, 0, 0); }
    }
    modeloSempre = 0;
}
/* ---- roteiro */
static void levanta(void) { px = volta[0]; py = volta[1]; pz = volta[2]; rumo = volta[3]; yaw = rumo; pit = -.1f; cx = px - sinf(yaw) * 2; cy = py + 1.6f; cz = pz - cosf(yaw) * 2; fase = FORA; camZoom = 1; camRola = 0; soltaTudo(); parte = -1; telaPisca(); }
static void proximo(void) { vezShow = (vezShow + 1) % NSHOW; fase = SENTADO; tFase = -1; camZoom = 1; camRola = 0; qParte = -1; zeraBlocos(); telaPisca(); }
static void vistaSentado(void) { const float *c = CAD_(cadeira); float x = c[0], z = -c[1], a = clube ? atan2f(-11.06f - x, -1.3f - z) : atan2f(.25f - x, 13 - z); cameraFixa(x - sinf(a) * 1.5f + cosf(a) * .5f, c[2] + 1.25f, z - cosf(a) * 1.5f - sinf(a) * .5f, a, -.10f); }
/* cadeira para o player.c: 1 = sentado */
int showNiko(float *x, float *piso, float *z, float *assento, float *r) { const float *c; if (clube >= 2 || fase == FORA || cadeira < 0) return 0; c = CAD_(cadeira); *x = c[0]; *z = -c[1]; *piso = clube ? c[2] - .42f : volta[1]; *assento = c[2] - .02f; *r = c[3]; return 1; }
/* tudo que a primeira parte usa, com a tela de carga no ar */
void showCarrega(void) { u32 t0 = ciclos(); int k; if (!cab) return; for (k = 0; k < nm; k++) if (!am[k].bytes && cenaMundo) { void carroCenaPede(int); carroCenaPede(carroDe(k)); } for (k = 0; k < 2; k++) if (!bl[k].d) bl[k].d = memalign(64, NSET * 2048); while ((!pede(0) || !quadroEm(0, 0)) && ciclos() - t0 < 294912000u * 12) { carregaAnda(); ioAnda(); } }
float cenaEscuro; static float saiCena, escuro_, pretoT; /* escurece: 1 = preto; escuro_ anda reto e a curva suaviza as pontas; pretoT: quanto ficou no preto antes de sair */
#define ENTRA_F 1.6f
#define SAI_F 1.2f
/* so nos testes: a cena correndo de verdade; conta quadros sem dados e quadros com a camera fora do lugar pedido */
int cenaSem, cenaTorta, cenaQuadros; float cenaOnde[8]; static float pedida[7]; extern float cx, cy, cz, yaw, pit;
void showSolta(void) { teste_ = 0; teste2_ = 1; parado = 9; cenaSem = cenaTorta = cenaQuadros = 0; } float showAgora(void) { return parte >= 0 && pt ? pt[parte].ini + t : -1; }
static void confere(void) { float v[7] = {cx, cy, cz, yaw, pit, camZoom, camRola}; int i, r = 0; cenaQuadros++; for (i = 0; i < 7; i++) if (fabsf(v[i] - pedida[i]) > .002f) r = 1; if (r) { if (!cenaTorta) { memcpy(cenaOnde + 1, v, 28); cenaOnde[0] = showAgora(); } cenaTorta++; } }
static int cenaAnda(float dt, u16 novo) { /* a cena inteira, uma vez; X ou triangulo pula */
    void cenaVolta(void); int p, fim_ = 0; if (!cab) { cenaVolta(); return 1; } if (fase == FORA) { if (!sentaJa) return 0; sentaJa = 0; vezShow = 0; fase = SENTADO; tFase = 0; parte = -1; return 1; }
    carregaAnda(); tFase += dt; if (teste_ == 1 && fase == CENA) { if (quadroEm(parte, t)) camera(); return 1; }
    if (fase == SENTADO) { int ok = pede(0), q = quadroEm(0, 0); cameraFixa(px, py + 60, pz, 0, 0); cenaEscuro = escuro_ = 1; pretoT = 0; if (ok && q) { fase = CENA; parte = 0; t = 0; parado = 0; tFase = 0; saiCena = 0; camera(); } else if (tFase > 20) fim_ = 1; }
    else { float s = teste2_ ? -1 : showSomTempo(), a = pt[parte].ini; t += dt; if (s >= 0) { float e = s - (t + a); parado = 0; if (e > .4f || e < -.4f) t = s - a > 0 ? s - a : 0; else t += e * (dt < .1f ? dt * 2 : .2f); if (t < 0) t = 0; } else if (parado < 1.5f && !parte && t > .1f) { parado += dt; t = 0; } /* espera o som sair */
        p = parte + 1; if (p >= np_) p = -1; else if (t > 4) { pede(p); if (t * 15 >= (pt[parte].n - 1) / pt[parte].por * pt[parte].por + 1) bloco(p, 0); } if (t >= pt[parte].dur) { if (p < 0) fim_ = 1; else if (pede(p) && bloco(p, 0)) { /* so troca de parte com o primeiro bloco dela pronto: antes a gente sumia ate ele chegar do disco */ t -= pt[parte].dur; parte = p; limpa(p, -1); } }
        if (!fim_) { if (quadroEm(parte, t)) camera(); else cenaSem++; pedida[0] = cx; pedida[1] = cy; pedida[2] = cz; pedida[3] = yaw; pedida[4] = pit; pedida[5] = camZoom; pedida[6] = camRola; } if (tFase > .25f && (novo & (PAD_CROSS | PAD_TRIANGLE)) && !saiCena) saiCena = 1; if (parte == np_ - 1 && t > pt[parte].dur - SAI_F - .1f && !saiCena) saiCena = 1;
        { float d_ = dt > .05f ? .05f : dt; if (saiCena > 0) { escuro_ += d_ / SAI_F; if (escuro_ >= 1 && (pretoT += dt) > .2f) fim_ = 1; } else if (t > 0 || parte > 0) escuro_ -= d_ / ENTRA_F; } /* r77: parte do escuro que ja houver (X no meio da entrada nao pula) */ if (escuro_ < 0) escuro_ = 0; if (escuro_ > 1) escuro_ = 1; cenaEscuro = escuro_ * escuro_ * (3 - 2 * escuro_); if (t <= 0 && !parte) tFase = 0; }
    if (fim_) { soltaTudo(); fase = FORA; parte = -1; camZoom = 1; camRola = 0; cenaEscuro = 0; cenaVolta(); telaPisca(); } return 1;
}
int showAndaSala(float dt, u16 novo, int aPe) {
    int p; if (clube >= 2) return cenaAnda(dt, novo); if (!cab) return 0;
    if (fase == FORA) { if (sentaJa) { sentaJa = 0; if (salaMedo() || teste_) return 0; cadeira = 0; } else if (!aPe || salaMedo() || !(novo & PAD_TRIANGLE) || (cadeira = perto()) < 0) return 0; volta[0] = px; volta[1] = py; volta[2] = pz; volta[3] = rumo; fase = SENTADO; statAdd(ST_SHOWS, 1); tFase = 0; parte = -1; telaPisca(); vistaSentado(); return 1; }
    px = CAD_(cadeira)[0]; pz = -CAD_(cadeira)[1]; if (novo & PAD_TRIANGLE) { levanta(); return 1; }
    carregaAnda();
    if (fase == SENTADO) { p = primeiraParte(vezShow); tFase += dt; vistaSentado(); limpa(p, -1); { int ok = pede(p), q = quadroEm(p, 0); if (ok && q && tFase > 3) { fase = CENA; parte = p; t = 0; parado = 0; tFase = 0; camera(); telaPisca(); } } return 1; }
    if (novo & PAD_CROSS) { proximo(); vistaSentado(); return 1; }
    tFase += dt; { float s = teste_ ? -1 : showSomTempo(), a = pt[parte].ini; if (s < 0) { if ((parado += dt) > 4 || teste_) t += dt; } /* espera o som sair; sem som, a cena anda sozinha */ else { float e = s - (t + a); parado = 0; t += dt; e -= dt; if (e > .4f || e < -.4f) t = s - a > 0 || !parte ? s - a : t; else t += e * (dt < .1f ? dt * 2 : .2f); if (t < 0) t = 0; } }
    p = parte + 1; if (p < np_ && pt[p].show == pt[parte].show && t > 6) pede(p); else p = -1;
    if (t >= pt[parte].dur) { if (p < 0) { proximo(); vistaSentado(); return 1; } if (pede(p)) { t -= pt[parte].dur; parte = p; limpa(p, -1); } }
    if (quadroEm(parte, t)) camera(); return 1;
}
const char *showDica(void) { return cab && clube < 2 && fase == FORA && perto() >= 0 && !salaMedo() ? "Triangle: sit down and watch the show" : 0; }
void showHud(void) { const char *s = 0; float e = LARG / 512.0f; if (clube >= 2) s = fase == SENTADO ? "Loading..." : fase == CENA && tFase < 5 ? "Cross: skip scene" : 0; else if (fase == SENTADO) s = "Triangle: stand up"; else if (fase == CENA && tFase < 6) s = !clube ? "Cross: next show     Triangle: stand up" : vezShow & 1 ? "Katt Williams     Cross: next act     Triangle: stand up" : "Ricky Gervais     Cross: next act     Triangle: stand up"; if (s) escreve(LARG / 2 - larguraTexto(s) * .4f * e, ALT - 44, .8f * e, 0x60909090, s); }
/* bancada */
int showTeste(int s, float seg) { int i; if (!cab) return -1; cadeira = 0; teste_ = 1; if (fase == FORA) { volta[0] = px; volta[1] = py; volta[2] = pz; volta[3] = rumo; } vezShow = s; parte = primeiraParte(s); while (parte + 1 < np_ && (int)pt[parte + 1].show == s && seg >= pt[parte + 1].ini) parte++; fase = CENA; tFase = 9; t = seg - pt[parte].ini; limpa(parte, -1); for (i = 0; i < 3000 && !pede(parte); i++) { carregaAnda(); ioAnda(); } for (i = 0; i < 3000000 && !quadroEm(parte, t); i++) ioAnda(); camera(); return parte; }
float showT(void) { return parte >= 0 ? t + pt[parte].ini : -1; } int showParte(void) { return fase == CENA ? parte : -1; } float showDur(int p) { return pt[p].dur; } float showTotal(void) { return cab ? pt[np_ - 1].ini + pt[np_ - 1].dur : 0; } int showCabecas(void) { return nCab; }

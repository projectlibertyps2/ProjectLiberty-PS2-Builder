#include "engine.h"
float perto3d = .4f; int interior = 0, noite = 0, luzDia = 0, usaFog = 1, quadroN = 0, trisTela, chTela; const char **aviso = 0;
static float FOG0 = 45, FOG1 = 145;
float fogVista(void) { return FOG1; } /* o streaming pede a vista ate pouco alem daqui */
u64 testExtra; static int pI_ = 0, pF_ = -1; /* dissolve: teste do bit de alpha da tela; faixa de partes de uma celula */
extern int mzCel; extern float trocaAgora; int texNovo(void);
int segundos, folga = 4; float dtQuadro;
int larg = 512, fogModo = 2, /* nevoa padrao mais longe (45-145 m); o menu ainda troca */ efeitoLuz = 1, efeitoTrilha = 0, resModo = 0;
int tela169; float telaX = 1; void telaFormato(int largo) { tela169 = largo != 0; telaX = largo ? .75f : 1; }
void resolucao(int m) {
    static const int L[] = {512, 426, 320}; resModo = m; larg = L[m];
    espera(); graph_set_screen(0, 0, larg, ALT);
}
// ---- desenho
float M[3][4]; // linhas X, Y (ja em pixels * w) e w
u64 *tagv; static int nvt;
static inline void abre(void) { cabe(600); tagv = p; p += 2; nvt = 0; }
static inline void fecha(void) { if (!nvt) { p = tagv; return; } if ((nvt * 3) & 1) *p++ = 0; tagv[0] = (u64)nvt | (1ull << 15) | (1ull << 58) | (3ull << 60); tagv[1] = 0x412; }
float fogA, fogB;
static inline void poe(float X, float Y, float w, float u, float v, u32 rgba, float kf) {
    float q = 1.0f / w; int F = (int)(fogA - w * fogB); if (F > 255) F = 255; if (F < 0) F = 0; int x = (int)((2048.0f + X * q) * 16), y = (int)((2048.0f + Y * q) * 16), z = (int)(16000000.0f * PERTO * q);
    union { float f; u32 i; } s, t, Q; s.f = u * q; t.f = v * q; Q.f = q; if (kf > 0) { int c = F; u32 r = ((rgba & 255) * c) >> 8, g = ((rgba >> 8 & 255) * c) >> 8, b = ((rgba >> 16 & 255) * c) >> 8; rgba = r | g << 8 | b << 16 | 0x80000000u; F = 255; }
    p[0] = (u64)s.i | ((u64)t.i << 32); p[1] = (u64)rgba | ((u64)Q.i << 32); p[2] = (u64)(u16)x | ((u64)(u16)y << 16) | ((u64)(u32)z << 32) | ((u64)F << 56); p += 3; nvt++;
}
static inline float plano(const VC *a, int k) { switch (k) { case 0: return a->w - PERTO; case 1: return GUARDA * a->w - a->X; case 2: return GUARDA * a->w + a->X; case 3: return GUARDA * a->w - a->Y; default: return GUARDA * a->w + a->Y; } }
void recorta(VC *t, float kf) { VC a[12], b[12]; int n = 3, k, i; memcpy(a, t, sizeof(VC) * 3);
    for (k = 0; k < 5 && n >= 3; k++) { int m = 0; for (i = 0; i < n; i++) { VC *A = &a[i], *B = &a[(i + 1) % n]; float da = plano(A, k), db = plano(B, k); if (da >= 0) b[m++] = *A; if ((da >= 0) != (db >= 0)) { float s = da / (da - db), *fa = (float *)A, *fb = (float *)B, *fo = (float *)&b[m++]; int j; for (j = 0; j < 8; j++) fo[j] = fa[j] + (fb[j] - fa[j]) * s; } } memcpy(a, b, sizeof(VC) * m); n = m; }
    for (i = 1; i + 1 < n; i++) { VC *q[3] = {&a[0], &a[i], &a[i + 1]}; int j; for (j = 0; j < 3; j++) poe(q[j]->X, q[j]->Y, q[j]->w, q[j]->u, q[j]->v, (u32)q[j]->r | (u32)q[j]->g << 8 | (u32)q[j]->b << 16 | 0x80000000u, kf); trisTela++; } }
int salaCobre(float x, float z), salaDentro(void);
// programa da VU1 e lotes por referencia (o DMA le direto do chunk, sem copia)
void vuCodigo(void) { int n = ((u8 *)VuFim - (u8 *)VuIni) / 8, i, m; const u8 *o = (const u8 *)VuIni; for (i = 0; i < n; i += m, o += m * 8) { int q; m = n - i > 128 ? 128 : n - i; q = (m + 1) / 2; cabeVU(q + 8); p[2 + q * 2 - 1] = 0; *p++ = DMAT(q, 1, 0); *p++ = 0x11000000ull | ((u64)(0x4A000000u | (m << 16) | i) << 32); memcpy(p, o, m * 8); if (m & 1) p[m] = 0; /* sobra vira NOP, nao lixo */ p += q * 2; } *p++ = DMAT(0, 1, 0); *p++ = 0x03000008ull | (0x020001F4ull << 32); *p++ = DMAT(0, 1, 0); *p++ = 0x01000101ull; manda(); espera(); }
#define UNP(cmd, num, addr) ((u64)(((u32)(cmd) << 24) | ((num) & 255) << 16 | 0x8000 | (addr)))
int lotesVU, lotesEE;
float tetoRua(float x, float z, float y); int emTunel;
static const float *objM; /* pedaco solto: matriz 3x4 do objeto para o mundo */
static int deSala; /* a malha da sala: ja no lugar, sem vidro nem corte pela casca do predio */
#if 1
#ifdef AMOSTRA
int odModo; /* bancada: 1 = cada ponto gravado soma 1 na tela (sobreposicao real), 2 = sem teste de z (tudo que o GS percorre), 3 = como 1, com os setores da frente para tras */
#endif
int wRuim; /* bancada: lote de lista com o w da posicao diferente de 0 (sumiria um triangulo) */
#define ALERTA_W if (!tira) { int w_; for (w_ = 0; w_ < nv; w_++) if (((s16 *)d)[w_ * 4 + 3]) { wRuim++; break; } }
#else
#define ALERTA_W
#endif
/* r81: caixa de cada celula de 16 m (tirada dos lotes, guardada por malha): a celula toda fora da tela sai com um teste so, e a toda dentro nao testa lote por lote */
typedef struct { const u8 *base; int id; s16 b[4][6]; } CaixaC; static CaixaC cxC[512]; int blocoLiga = 1; static const CaixaC *celC; static const u32 *celT; static int celM = 15;
static const CaixaC *caixaCel(int c, int k, u8 *base) {
    CaixaC *x = &cxC[(c * 2 + k) & 511]; int id = c * 2 + k + 1, q, j; if (x->base == base && x->id == id) return x; const MalhaI *m = &ci[c].m[k]; const Parte *a = (const Parte *)base; const Lote *L = (const Lote *)(a + m->np); const u32 *t = (const u32 *)(base + m->geo - 16); u32 n, l; x->base = base; x->id = id;
    for (q = 0; q < 4; q++) { float mn[3] = {1e9f, 1e9f, 1e9f}, mx[3] = {-1e9f, -1e9f, -1e9f}; for (n = t[q] & 0xFFFF; n < t[q] >> 16; n++) for (l = a[n].ini; l < a[n].ini + a[n].n; l++) for (j = 0; j < 3; j++) { float p0 = L[l].c[j] - L[l].m[j], p1 = L[l].c[j] + L[l].m[j]; if (p0 < mn[j]) mn[j] = p0; if (p1 > mx[j]) mx[j] = p1; }
        for (j = 0; j < 3; j++) { x->b[q][j] = mn[j] < -32767 ? -32768 : (int)(mn[j] - 1.5f); x->b[q][3 + j] = mx[j] > 32766 ? 32767 : (int)(mx[j] + 1.5f); if (mx[j] < mn[j]) x->b[q][j] = x->b[q][3 + j] = 0; } } return x; }
/* r81: tapadores. Cada malha traz ate 4 paredes cheias e opacas (tools/occluders.py). As 8 que mais tapam nesta camera viram 5 planos cada (a parede e as 4 bordas vistas do olho);
   um lote cuja caixa esta inteira do lado de la dos 5 nao aparece em pixel nenhum e nao vai para a VU1. Vale so para o desenho: pedir, guardar e soltar pedacos do mapa nao olha para isto.
   So conta a parede de malha que sera desenhada inteira neste quadro (sem dissolve) e que nao perdeu triangulos */
typedef struct { float p[5][4]; float nota; } Tapa; static Tapa tapa[8]; static int ntapa; int tapaLiga = 0 /* desligado: em 156 cameras uma mudou 1 a 2 pontos (fresta entre triangulos) e o corte medio foi de 3 a 7% */, tapaCorta, tapaSempre; float tapaMin = .06f; /* angulo solido minimo: parede pequena na tela nao paga o teste */
static void tapaPoe(int c, int k, int cels, float ex, float ey, float ez) {
    const s16 *w = (const s16 *)(ch[c].d[k] + ci[c].m[k].geo - 80); int q, i, j; const float sy = ci[c].b[4] - ci[c].y0 > 254 ? 1 / 64.0f : 1 / 128.0f, ox = ci[c].ix * T, oz = -ci[c].iy * T;
    for (q = 0; q < 4; q++, w += 8) { if (!w[6] || (w[6] & ~cels)) continue;
        float ax = ox + w[0] / 512.0f - ex, az = oz + w[1] / 512.0f - ez, bx = ox + w[2] / 512.0f - ex, bz = oz + w[3] / 512.0f - ez, dx = bx - ax, dz = bz - az, l = sqrtf(dx * dx + dz * dz), y0 = ci[c].y0 + w[4] * sy - ey + .12f, y1 = ci[c].y0 + w[5] * sy - ey - .12f; if (l < 2 || y1 - y0 < 1.5f) continue;
        dx /= l; dz /= l; ax += dx * .12f; az += dz * .12f; bx -= dx * .12f; bz -= dz * .12f; float nx = -dz, nz = dx, d = ax * nx + az * nz, mx = (ax + bx) / 2, mz = (az + bz) / 2, my = (y0 + y1) / 2, r2 = mx * mx + my * my + mz * mz; if (d < 0) { d = -d; nx = -nx; nz = -nz; } if (d < 1) continue;
        float nota = l * (y1 - y0) * d / (r2 * sqrtf(r2)); if (nota < tapaMin) continue; if (ntapa < 4) i = ntapa++; else { for (i = 0, j = 1; j < 4; j++) if (tapa[j].nota < tapa[i].nota) i = j; if (tapa[i].nota >= nota) continue; }
        Tapa *t = &tapa[i]; t->nota = nota; float P_[5][4] = {{nx, 0, nz, -d - .06f}, {-az, 0, ax, 0}, {-bz, 0, bx, 0}, {nx * y1, -d, nz * y1, 0}, {-nx * y0, d, -nz * y0, 0}};
        if (P_[1][0] * bx + P_[1][2] * bz < 0) { P_[1][0] = az; P_[1][2] = -ax; } if (P_[2][0] * ax + P_[2][2] * az < 0) { P_[2][0] = bz; P_[2][2] = -bx; }
        for (i = 0; i < 5; i++) { float *p_ = P_[i], m = 1 / sqrtf(p_[0] * p_[0] + p_[1] * p_[1] + p_[2] * p_[2]); for (j = 0; j < 3; j++) t->p[i][j] = p_[j] * m; t->p[i][3] = p_[3] * m - (t->p[i][0] * ex + t->p[i][1] * ey + t->p[i][2] * ez); } }
}
/* r82: os 9 planos (tela, plano perto e area do GS) contra a caixa do lote na VU0, quatro de cada vez. Os planos entram deitados: x de quatro planos num registrador, y noutro...
   Devolve 0 fora da tela, 1 dentro, 2 encosta na camera ou passa da area do GS (vai para o recorte) */
#ifdef PROVA
int provaL, provaLErro;
#endif
static void planosVU(const float P[9][4], const float A[9][3]) {
    static float q[3][7][4] __attribute__((aligned(16))); int g, i, j; for (g = 0; g < 3; g++) for (j = 0; j < 4; j++) { const int k = g == 0 ? 1 + j : g == 1 ? 5 + j : 0; for (i = 0; i < 4; i++) q[g][i][j] = P[k][i]; for (i = 0; i < 3; i++) q[g][4 + i][j] = A[k][i]; }
    asm volatile("lqc2 $vf1, 0(%0)\n lqc2 $vf2, 16(%0)\n lqc2 $vf3, 32(%0)\n lqc2 $vf4, 48(%0)\n lqc2 $vf5, 64(%0)\n lqc2 $vf6, 80(%0)\n lqc2 $vf7, 96(%0)\n"
        "lqc2 $vf8, 112(%0)\n lqc2 $vf9, 128(%0)\n lqc2 $vf10, 144(%0)\n lqc2 $vf11, 160(%0)\n lqc2 $vf12, 176(%0)\n lqc2 $vf13, 192(%0)\n lqc2 $vf14, 208(%0)\n"
        "lqc2 $vf15, 224(%0)\n lqc2 $vf16, 240(%0)\n lqc2 $vf17, 256(%0)\n lqc2 $vf18, 272(%0)\n lqc2 $vf19, 288(%0)\n lqc2 $vf20, 304(%0)\n lqc2 $vf21, 320(%0)\n" : : "r"(q) : "memory"); }
#define DIST_(a, b, c, d, e, f, g, dd, rr) "vmulax $ACC, $vf" #a ", $vf22x\n vmadday $ACC, $vf" #b ", $vf22y\n vmaddaz $ACC, $vf" #c ", $vf22z\n vmaddw $vf" #dd ", $vf" #d ", $vf0w\n vmulaw $ACC, $vf" #e ", $vf22w\n vmaddax $ACC, $vf" #f ", $vf23x\n vmaddy $vf" #rr ", $vf" #g ", $vf23y\n"
static inline int loteTela(const Lote *o) { int a, b;
    asm volatile("lqc2 $vf22, 0(%2)\n lqc2 $vf23, 16(%2)\n" DIST_(1, 2, 3, 4, 5, 6, 7, 24, 25) DIST_(15, 16, 17, 18, 19, 20, 21, 26, 27) "vadd $vf28, $vf24, $vf25\n vadd $vf29, $vf26, $vf27\n"
        "qmfc2 %0, $vf28\n qmfc2 %1, $vf29\n por %0, %0, %1\n pcpyud %1, %0, %0\n or %0, %0, %1\n dsrl32 %1, %0, 0\n or %0, %0, %1\n sll %0, %0, 0\n" : "=&r"(a), "=&r"(b) : "r"(o)); if (a < 0) return 0;
    asm volatile(DIST_(8, 9, 10, 11, 12, 13, 14, 24, 25) "vsub $vf28, $vf24, $vf25\n vsub $vf29, $vf26, $vf27\n"
        "qmfc2 %0, $vf28\n qmfc2 %1, $vf29\n por %0, %0, %1\n pcpyud %1, %0, %0\n or %0, %0, %1\n dsrl32 %1, %0, 0\n or %0, %0, %1\n sll %0, %0, 0\n" : "=&r"(a), "=&r"(b) : : "memory"); return a < 0 ? 2 : 1; }
static void malhaEm(const ChunkI *I, const MalhaI *m, u8 *base, int k) {
    Parte *a = (Parte *)base; Lote *L = (Lote *)(a + m->np); float ox = I->ix * T, oz = -I->iy * T, N[3][4], P[9][4], A[9][3]; int i, j; u32 n, l;
    const float lim[9][2] = {{0, 0}, {-1, LARG / 2}, {1, LARG / 2}, {-1, ALT / 2}, {1, ALT / 2}, {-1, GUARDA}, {1, GUARDA}, {-1, GUARDA}, {1, GUARDA}}; static const u8 eixo[9] = {0, 0, 0, 1, 1, 0, 0, 1, 1};
    for (i = 0; i < 3; i++) { N[i][0] = M[i][0] / 512; N[i][1] = M[i][1] / (I->b[4] - I->y0 > 254 ? 64 : 128); N[i][2] = M[i][2] / 512; N[i][3] = M[i][3] + M[i][0] * ox + M[i][1] * I->y0 + M[i][2] * oz; if (objM) for (j = 0; j < 4; j++) N[i][j] = (M[i][0] * objM[j] + M[i][1] * objM[4 + j] + M[i][2] * objM[8 + j]) / (j == 3 ? 1 : j == 1 ? 128 : 512) + (j == 3 ? M[i][3] : 0); }
    for (i = 0; i < 9; i++) for (j = 0; j < 4; j++) { P[i][j] = i ? N[2][j] * lim[i][1] + N[eixo[i]][j] * lim[i][0] : N[2][j] - (j == 3 ? PERTO : 0); if (j < 3) A[i][j] = fabsf(P[i][j]); }
    planosVU((const float (*)[4])P, (const float (*)[3])A);
    cabeVU(10); *p++ = DMAT(6, 1, 0); *p++ = 0x10000000ull | (((u64)0x6C060000u) << 32); { float *f = (float *)p; for (j = 0; j < 4; j++) { f[j * 4] = N[0][j] + 2048 * N[2][j]; f[j * 4 + 1] = N[1][j] + 2048 * N[2][j]; f[j * 4 + 2] = usaFog ? (j == 3 ? fogA : 0) - fogB * N[2][j] : j == 3 ? 1e6f : 0; f[j * 4 + 3] = N[2][j]; } f[16] = f[17] = f[19] = f[20] = f[21] = f[22] = 0; f[18] = 16000000.0f * PERTO; f[23] = 255; p += 12; } *p++ = DMAT(0, 1, 0); *p++ = 0x14000000ull;
    float TP_[8][5][7]; int nt_ = 0, na_ = 0, ta_[8]; if (celC && ntapa) { const float sy = I->b[4] - I->y0 > 254 ? 1 / 64.0f : 1 / 128.0f, bx_ = (I->b[0] + I->b[3]) / 2, by_ = (I->b[1] + I->b[4]) / 2, bz_ = (I->b[2] + I->b[5]) / 2, hx_ = (I->b[3] - I->b[0]) / 2, hy_ = (I->b[4] - I->b[1]) / 2, hz_ = (I->b[5] - I->b[2]) / 2; for (i = 0; i < ntapa; i++) { /* planos na escala desta malha; o tapador que nem encosta no setor sai aqui */
        for (j = 0; j < 5; j++) { float *q_ = tapa[i].p[j]; if (q_[0] * bx_ + q_[1] * by_ + q_[2] * bz_ + q_[3] + fabsf(q_[0]) * hx_ + fabsf(q_[1]) * hy_ + fabsf(q_[2]) * hz_ < 0) break; } if (j < 5) continue;
        for (j = 0; j < 5; j++) { float *q_ = tapa[i].p[j], *o_ = TP_[nt_][j]; o_[0] = q_[0] / 512; o_[1] = q_[1] * sy; o_[2] = q_[2] / 512; o_[3] = q_[3] + q_[0] * ox + q_[1] * I->y0 + q_[2] * oz; o_[4] = fabsf(o_[0]); o_[5] = fabsf(o_[1]); o_[6] = fabsf(o_[2]); } nt_++; } }
    int cq, est; u32 nf_; for (cq = 0; cq < (celC ? 4 : 1); cq++) { est = 1; n = pI_; nf_ = pF_ < 0 ? m->np : (u32)pF_;
    if (celC) { if (!(celM >> cq & 1)) continue; n = celT[cq] & 0xFFFF; nf_ = celT[cq] >> 16; if (n >= nf_) continue; const s16 *b = celC->b[cq]; float c_[3], h_[3]; for (j = 0; j < 3; j++) { c_[j] = (b[j] + b[3 + j]) * .5f; h_[j] = (b[3 + j] - b[j]) * .5f; }
        for (est = 2, i = 0; i < 5; i++) { float d = P[i][0] * c_[0] + P[i][1] * c_[1] + P[i][2] * c_[2] + P[i][3], r = A[i][0] * h_[0] + A[i][1] * h_[1] + A[i][2] * h_[2]; if (d + r < 0) { est = 0; break; } if (d - r < 0) est = 1; } if (!est) continue;
        for (na_ = i = 0; i < nt_; i++) { int de_ = 1; for (j = 0; j < 5; j++) { float *q_ = TP_[i][j], d = q_[0] * c_[0] + q_[1] * c_[1] + q_[2] * c_[2] + q_[3], r = q_[4] * h_[0] + q_[5] * h_[1] + q_[6] * h_[2]; if (d + r < 0) break; if (d - r < 0) de_ = 0; } if (j < 5) continue; if (de_) { na_ = -1; break; } ta_[na_++] = i; } if (na_ < 0) { tapaCorta += 1000; continue; } }
    for (; n < nf_; n++) {
        Parte *q = &a[n]; int vd = !deSala && vidroTex && (vidroTex[q->tex] == 2 || (k == 0 && vidroTex[q->tex])); if (vd != passeVidro) continue;
        int br = (q->fl & 2) || vd, estado = 0, naEE = 0; if (q->fl & 8) { int s = (segundos + (q->fl & 64 ? 10 : 0)) % 20, acesa = s < 8 ? 2 : s < 10 ? 1 : 0; if ((q->fl >> 4 & 3) != acesa) continue; } else if ((q->fl & 6) && !noite && !emTunel) continue; static u16 pert[4096]; const int tira = q->fl >> 15; u64 prim_ = 3; int b = tblk[q->tex]; /* tira: malha do mapa em tiras (tools/tristrips.cs) */ int W2 = tw[q->tex], H2 = th_[q->tex]; if (b >= 0) b += BLOCO_TEX; float e = q->uv;
        for (l = q->ini; l < q->ini + q->n; l++) {
            Lote *o = &L[l]; int rec = br, fora = 0; if (interior && !deSala && salaDentro() >= 3 && salaCobre(ox + o->c[0] / 512, oz + o->c[2] / 512)) continue; if (est != 2) { const int v_ = loteTela(o); if (!v_) fora = 1; else if (v_ == 2) rec = 1;
#ifdef PROVA
                { extern int provaL, provaLErro; int f_ = 0, r_ = br; for (i = 0; i < 9; i++) { float d = P[i][0] * o->c[0] + P[i][1] * o->c[1] + P[i][2] * o->c[2] + P[i][3], r = A[i][0] * o->m[0] + A[i][1] * o->m[1] + A[i][2] * o->m[2]; if (i < 5 && d + r < 0) { f_ = 1; break; } if ((i == 0 || i > 4) && d - r < 0) r_ = 1; } provaL++; if (f_ != fora || (!f_ && r_ != rec)) provaLErro++; }
#endif
            } if (fora) continue;
            if (na_) { int t_; for (t_ = 0; t_ < na_; t_++) { for (i = 0; i < 5; i++) { float *q_ = TP_[ta_[t_]][i]; if (q_[0] * o->c[0] + q_[1] * o->c[1] + q_[2] * o->c[2] + q_[3] - (q_[4] * o->m[0] + q_[5] * o->m[1] + q_[6] * o->m[2]) < 0) break; } if (i == 5) break; } if (t_ < na_) { tapaCorta++; continue; } }
            if (q->fl & 128 && N[2][0] * o->c[0] + N[2][1] * o->c[1] + N[2][2] * o->c[2] + N[2][3] > 8.5f + folga * 2) continue; /* miudezas da sala so de perto */
            if (!estado) { estado = 1; cabe(12); ad(4); REG(0x06, b < 0 ? 0 : (u64)b | (2ull << 14) | (0x14ull << 20) | ((u64)lg(W2) << 26) | ((u64)lg(H2) << 30) | (1ull << 34) | ((u64)(b + vaoT4(W2, H2) - 1) << 37) | (1ull << 61)); prim_ = 3ull | (1 << 3) | ((b >= 0) << 4) | ((usaFog && !br) << 5) | ((br ? 1 : 0) << 6); 
#ifdef AMOSTRA
                if (odModo) prim_ = (prim_ | 32 | 64);
#endif
                REG(0x00, prim_ + tira); REG(0x47, (br ? 0ull : 1ull | (5 << 1) | (0x40 << 4)) | (1ull << 16) |
#ifdef AMOSTRA
                    (odModo == 2 ? 1ull << 17 : 2ull << 17)
#else
                    (2ull << 17)
#endif
                    | testExtra); REG(0x4E, 112ull | (1ull << 24) | ((br ? 1ull : 0ull) << 32)); }
            if (rec) { if (naEE < 4096) pert[naEE++] = l; continue; }
            int nv = o->n, qp = (nv * 8 + 15) >> 4, qu = (nv * 4 + 15) >> 4, qc = (nv * 2 + 15) >> 4; u8 *d = base + o->off; cabeVU(8);
            *p++ = DMAT(2, 1, 0); *p++ = UNP(0x6C, 2, 0) << 32; ((float *)p)[0] = e; ((float *)p)[1] = ((float *)p)[2] = 0; ((u32 *)p)[3] = nv; p += 2; *p++ = (u64)nv | (1ull << 15) | (3ull << 60); *p++ = 0x412;
            *p++ = DMAT(qp, 3, d); *p++ = UNP(0x6D, nv, 2) << 32; *p++ = DMAT(qu, 3, d + qp * 16); *p++ = UNP(0x65, nv, 80) << 32; *p++ = DMAT(qc, 3, d + (qp + qu + (noite && !luzDia ? qc : 0)) * 16); *p++ = UNP(0x6F, nv, 158) << 32; *p++ = DMAT(0, 1, 0); *p++ = 0x17000000ull; lotesVU++; trisTela += tira ? nv / 2 : nv / 3; ALERTA_W
        }
        if (!naEE) continue; float kf = br ? 1 : 0; if (tira) { cabe(4); ad(1); REG(0x00, prim_); } /* o recorte sai em triangulos soltos */ abre(); lotesEE += naEE;
        for (i = 0; i < naEE; i++) {
            Lote *o = &L[pert[i]]; int nv = o->n, qp = (nv * 8 + 15) & ~15, qu = (nv * 4 + 15) & ~15, s; s16 *v = (s16 *)(base + o->off), *u = (s16 *)((u8 *)v + qp); u16 *r = (u16 *)((u8 *)u + qu + (noite && !luzDia ? (nv * 2 + 15) & ~15 : 0));
            static VC tv[80]; static u8 cv[80]; if (nv > 80) nv = 80; /* cada vertice e projetado uma vez; cv: de que lado da tela ele cai */
            for (j = 0; j < nv; j++) { s16 *V = v + j * 4; float x = V[0], y = V[1], z = V[2]; VC *h = &tv[j]; h->X = N[0][0] * x + N[0][1] * y + N[0][2] * z + N[0][3]; h->Y = N[1][0] * x + N[1][1] * y + N[1][2] * z + N[1][3]; float w = h->w = N[2][0] * x + N[2][1] * y + N[2][2] * z + N[2][3], g = GUARDA * w;
                cv[j] = (w < PERTO ? 33 : 0) | (h->X < -(LARG / 2) * w) << 1 | (h->X > (LARG / 2) * w) << 2 | (h->Y < -(ALT / 2) * w) << 3 | (h->Y > (ALT / 2) * w) << 4 | (h->X > g || h->X < -g || h->Y > g || h->Y < -g ? 32 : 0);
                h->u = u[j * 2] * e; h->v = u[j * 2 + 1] * e; int C = r[j]; h->r = (C & 31) << 3; h->g = (C >> 5 & 31) << 3; h->b = (C >> 10 & 31) << 3; }
            for (s = 0; s + 2 < nv; s += tira ? 1 : 3) {
                if ((tira && v[s * 4 + 11]) || cv[s] & cv[s + 1] & cv[s + 2] & 31) continue; VC *t3 = &tv[s];
                if ((cv[s] | cv[s + 1] | cv[s + 2]) & 32) recorta(t3, kf); else { for (j = 0; j < 3; j++) { VC *h = &t3[j]; poe(h->X, h->Y, h->w, h->u, h->v, (u32)h->r | (u32)h->g << 8 | (u32)h->b << 16 | 0x80000000u, kf); } trisTela++; }
                if (nvt > 150) { fecha(); abre(); }
            }
        }
        fecha();
    } }
}
/* ---- carros pela VU1: os lotes ja vem prontos da RAM pela DMA; a EE so manda a matriz, a cor e os amassados.
   Antes a EE projetava cada vertice (11 a 14 ms por quadro com o transito): era o que mais pesava na rua */
extern u32 VuCarro[], VuAmassado[];
#define ENTRA_VU(x) ((u64)(0x14000000u | (u32)(((u8 *)(x) - (u8 *)VuIni) / 8)))
static int carroTextura(int id); static u32 alfaV = 0x80000000u; extern int passeCarro, texLama; extern float alfaLama; static void carroPerto(const LoteC *l, int nl, u8 *base, const float N[3][4], const float *cor, const float *cor0, float am[6][4], int nam, int costas) { /* encostado na camera: recorta na EE */
    int i, j, k, s, tex = -1; const float *K = cor;
    for (i = 0; i < nl; i++, l++) { s16 *v = (s16 *)(base + l->off), *u = (s16 *)(base + l->off + ((l->n * 8 + 15) & ~15));
        if (passeCarro == 1 && !l->tinta) continue; if (l->tex != tex) { if (tex >= 0) fecha(); tex = l->tex; if (!carroTextura(passeCarro == 1 ? texLama : tex)) { tex = -1; continue; } K = l->tinta ? cor0 : cor; abre(); }
        for (s = 0; s < l->n; s += 3) { VC t[3]; int cl = 0, w0 = 0, oE = 0, oD = 0, oC = 0, oB = 0;
            for (j = 0; j < 3; j++) { s16 *V = v + (s + j) * 4; float x = V[0], y = V[1], z = V[2], z0 = z, w, g, luz = V[3], c; VC *h = &t[j];
                if (nam) { float ax = x, ay = y, dz = 0, f = (z0 - am[5][1]) * am[5][2]; if (f < 0) f = 0; if (f > 1) f = 1; for (k = 0; k < 5; k++) { float ex = ax - am[k][0], ey = ay - am[k][1], q = 1 - (ex * ex + ey * ey) * am[5][0]; if (q <= 0) continue; q *= q * am[k][3]; x -= am[k][0] * q; y -= am[k][1] * q; dz += am[k][2] * q; } z -= dz * f; }
                h->X = N[0][0] * x + N[0][1] * y + N[0][2] * z + N[0][3]; h->Y = N[1][0] * x + N[1][1] * y + N[1][2] * z + N[1][3]; w = h->w = N[2][0] * x + N[2][1] * y + N[2][2] * z + N[2][3]; g = GUARDA * w; if (w < PERTO) { w0++; cl = 1; }
                if (h->X < -(LARG / 2) * w) oE++; if (h->X > (LARG / 2) * w) oD++; if (h->Y < -(ALT / 2) * w) oC++; if (h->Y > (ALT / 2) * w) oB++; if (h->X > g || h->X < -g || h->Y > g || h->Y < -g) cl = 1;
                h->u = u[(s + j) * 2] * (1 / 2048.0f); h->v = u[(s + j) * 2 + 1] * (1 / 2048.0f); c = K[0] * luz; h->r = c > 255 ? 255 : c; c = K[1] * luz; h->g = c > 255 ? 255 : c; c = K[2] * luz; h->b = c > 255 ? 255 : c; }
            if (w0 == 3 || oE == 3 || oD == 3 || oC == 3 || oB == 3) continue;
            if (costas) { float x1 = t[1].X * t[0].w - t[0].X * t[1].w, y1 = t[1].Y * t[0].w - t[0].Y * t[1].w, x2 = t[2].X * t[0].w - t[0].X * t[2].w, y2 = t[2].Y * t[0].w - t[0].Y * t[2].w; if (!w0 && x1 * y2 - x2 * y1 > 0) continue; }
            if (cl) { if (passeCarro != 1) recorta(t, 0); } else { for (j = 0; j < 3; j++) { VC *h = &t[j]; poe(h->X, h->Y, h->w, h->u, h->v, (u32)h->r | (u32)h->g << 8 | (u32)h->b << 16 | alfaV, 0); } trisTela++; }
            if (nvt > 150) { fecha(); abre(); } } }
    if (tex >= 0) fecha();
}
/* L: 3x4 do carro para o mundo; cor: cor por unidade de luz; cor0: a dos lotes pintados; am: amassados ja na escala dos lotes, 0 se nao ha */
static int vidroC;
static int carroTextura(int id) { int b = tblk[id]; if (b < 0) return 0; b += BLOCO_TEX; cabe(12); ad(6); REG(0x3F, 0); REG(0x06, (u64)b | (2ull << 14) | (0x14ull << 20) | ((u64)lg(tw[id]) << 26) | ((u64)lg(th_[id]) << 30) | (1ull << 34) | ((u64)(b + vaoT4(tw[id], th_[id]) - 1) << 37) | (1ull << 61));
    REG(0x08, 0); REG(0x00, 3 | (1 << 3) | (1 << 4) | ((u64)(usaFog != 0) << 5) | (vidroC << 6)); REG(0x47, (vidroC ? 0ull : 1ull | (5 << 1) | (0x40 << 4)) | (1ull << 16) | (2ull << 17)); REG(0x4E, 112ull | (1ull << 24) | ((u64)vidroC << 32)); return 1; }
void loteLimites(LoteC *l, u8 *base) { const s16 *v = (s16 *)(base + l->off); int i, j; float r = 0; int a[3] = {32767, 32767, 32767}, b[3] = {-32768, -32768, -32768}; for (i = 0; i < l->n; i++) for (j = 0; j < 3; j++) { int k = v[i * 4 + j]; if (k < a[j]) a[j] = k; if (k > b[j]) b[j] = k; }
    for (j = 0; j < 3; j++) { float m = (b[j] - a[j]) * (.5f / 4096); l->c[j] = (a[j] + b[j]) * .5f; r += m * m; } l->r = sqrtf(r); } /* centro na escala do lote, raio em metros */
int passeCarro, texLama = -1; float alfaLama; /* r87: 0 o desenho normal; 1 sujeira: so a lataria pintada, com a mascara de barro do jogo por cima; 2 luz: a mesma peca somada, para a lampada passar do branco da textura */
void carroPeca(const LoteC *l, int nl, u8 *base, const float *L, const float *cor, const float *cor0, int vidro_, float am[6][4], int perto_, int costas) {
    float N[3][4]; int i, j, tex = -1, vale = 0; if (!nl) return; vidroC = vidro_ || passeCarro; alfaV = passeCarro == 1 ? (u32)(alfaLama * 128) << 24 : 0x80000000u; if (passeCarro) { cabe(3); ad(1); REG(0x42, passeCarro == 1 ? 0x44 : 0x68 | (0x80ull << 32)); }
    for (i = 0; i < 3; i++) for (j = 0; j < 4; j++) N[i][j] = (M[i][0] * L[j] + M[i][1] * L[4 + j] + M[i][2] * L[8 + j]) * (j < 3 ? 1 / 4096.0f : 1) + (j == 3 ? M[i][3] : 0);
    cabeVU(20); *p++ = DMAT(7, 1, 0); *p++ = 0x10000000ull | (((u64)0x6C070000u) << 32); { float *f = (float *)p; for (j = 0; j < 4; j++) { f[j * 4] = N[0][j] + 2048 * N[2][j]; f[j * 4 + 1] = N[1][j] + 2048 * N[2][j]; f[j * 4 + 2] = usaFog ? (j == 3 ? fogA : 0) - fogB * N[2][j] : j == 3 ? 1e6f : 0; f[j * 4 + 3] = N[2][j]; }
        f[16] = f[17] = f[19] = f[20] = f[21] = f[22] = 0; f[18] = 16000000.0f * PERTO; f[23] = 255; f[24] = 1 / 2048.0f; f[25] = f[26] = 0; ((u32 *)f)[27] = alfaV >> 24; p += 14; }
    if (am) { *p++ = DMAT(6, 1, 0); *p++ = ((u64)0x6C060000u | 1008) << 32; memcpy(p, am, 96); p += 12; }
    *p++ = DMAT(0, 1, 0); *p++ = am ? ENTRA_VU(VuAmassado) : ENTRA_VU(VuCarro);
    for (i = 0; i < nl; i++, l++) { int nv = l->n, qp = (nv * 8 + 15) >> 4, qu = (nv * 4 + 15) >> 4; const float *K; if (passeCarro == 1 && !l->tinta) continue;
        { float x = N[0][0] * l->c[0] + N[0][1] * l->c[1] + N[0][2] * l->c[2] + N[0][3], y = N[1][0] * l->c[0] + N[1][1] * l->c[1] + N[1][2] * l->c[2] + N[1][3], w = N[2][0] * l->c[0] + N[2][1] * l->c[1] + N[2][2] * l->c[2] + N[2][3], R = l->r + (am ? .35f : 0); /* so o lote que encosta na camera passa pela EE; o que esta fora da tela nem vai */
          if (w + R < PERTO || fabsf(x) - 420 * R > (LARG / 2) * (w + R) || fabsf(y) - 460 * R > (ALT / 2) * (w + R)) continue;
          if (perto_ && (w - R < PERTO + .02f || fabsf(x) + 340 * R > GUARDA * (w - R) || fabsf(y) + 390 * R > GUARDA * (w - R))) { carroPerto(l, 1, base, (const float (*)[4])N, cor, cor0, am, am != 0, costas); tex = -1; continue; } }
        if (l->tex != tex) { tex = l->tex; vale = carroTextura(passeCarro == 1 ? texLama : tex); } if (!vale) continue; K = l->tinta ? cor0 : cor; cabeVU(8);
        *p++ = DMAT(2, 1, 0); *p++ = UNP(0x6C, 2, 0) << 32; ((float *)p)[0] = K[0]; ((float *)p)[1] = K[1]; ((float *)p)[2] = K[2]; ((u32 *)p)[3] = nv | (costas ? 4096 : 0); p += 2; *p++ = (u64)nv | (1ull << 15) | (3ull << 60); *p++ = 0x412;
        *p++ = DMAT(qp, 3, base + l->off); *p++ = UNP(0x6D, nv, 2) << 32; *p++ = DMAT(qu, 3, base + l->off + qp * 16); *p++ = UNP(0x65, nv, 80) << 32; *p++ = DMAT(0, 1, 0); *p++ = 0x17000000ull; lotesVU++; trisTela += nv / 3; }
    if (passeCarro) { cabe(3); ad(1); REG(0x42, 0x48); } alfaV = 0x80000000u;
}
void malhaSolta(u8 *base, int np, const float *W) { ChunkI I; MalhaI m; memset(&I, 0, sizeof I); memset(&m, 0, sizeof m); I.b[4] = 50; m.np = np; objM = W; malhaEm(&I, &m, base, 1); objM = 0; }
void malhaExtra(int c, int np, u8 *base) { MalhaI m; memset(&m, 0, sizeof m); m.np = np; malhaEm(&ci[c], &m, base, 1); }
void malhaExtraVidro(int c, int np, u8 *base) { MalhaI m; memset(&m, 0, sizeof m); m.np = np; malhaEm(&ci[c], &m, base, 0); }
void malha(int c, int k) { extern int mzCel; if (mzCel && blocoLiga && !objM && pF_ < 0) { celC = caixaCel(c, k, ch[c].d[k]); celT = (const u32 *)(ch[c].d[k] + ci[c].m[k].geo - 16); } malhaEm(&ci[c], &ci[c].m[k], ch[c].d[k], k); celC = 0; }
void malhaSala(u8 *base, int np, float y0);
/* trem: malha de sala posta no mundo por uma matriz 3x4 */
/* parte de uma sala, em outro lugar (a proa do navio da abertura) */
void malhaSalaFaixa(u8 *base, int np, float y0, int j0, int j1, float dz) { float W[12] = {1, 0, 0, 0, 0, 1, 0, y0, 0, 0, 1, dz}; if (j1 <= j0) return; pI_ = j0; pF_ = j1; objM = W; malhaSala(base, np, 0); objM = 0; pI_ = 0; pF_ = -1; }
void malhaTrem(u8 *base, int np, float y0, const float *W) { float w[12]; int i; memcpy(w, W, sizeof w); for (i = 0; i < 3; i++) w[i * 4 + 3] += w[i * 4 + 1] * y0; objM = w; malhaSala(base, np, 0); objM = 0; }
/* partes j0..j1-1 de uma malha no formato do mapa (a cidade simples: uma parte por chunk) */
void malhaFaixa(const ChunkI *I, int np, u8 *base, int j0, int j1) { MalhaI m; memset(&m, 0, sizeof m); m.np = np; pI_ = j0; pF_ = j1; deSala = 1; malhaEm(I, &m, base, 1); deSala = 0; pI_ = 0; pF_ = -1; }
/* objeto solto na cidade (avioes do aeroporto): malha no formato das salas, posta por uma matriz 3x4, com neblina */
void malhaObjeto(u8 *base, int np, float y0, const float *W) { float w[12]; int i; ChunkI I; MalhaI m; memcpy(w, W, sizeof w); for (i = 0; i < 3; i++) w[i * 4 + 3] += w[i * 4 + 1] * y0; objM = w; memset(&I, 0, sizeof I); memset(&m, 0, sizeof m); I.b[4] = 50; m.np = np; deSala = 1; malhaEm(&I, &m, base, 0); deSala = 0; objM = 0; }
void malhaSala(u8 *base, int np, float y0) {
    ChunkI I; MalhaI m; int f_ = usaFog, l_ = luzDia; memset(&I, 0, sizeof I); memset(&m, 0, sizeof m); I.y0 = y0; I.b[4] = y0 + 50; m.np = np; deSala = 1; usaFog = 0; luzDia = 1; malhaEm(&I, &m, base, 0); deSala = 0; usaFog = f_; luzDia = l_;
}
void texto(int x, int y, const char *s) { int i, j, n = 0; if (fonteOk) { extern int uiOk; void ajuda(const char *); if (uiOk && y >= ALT - 150 && y <= ALT - 122) { ajuda(s); return; } /* r87: as dicas de botao vao para a caixa de ajuda, em cima a esquerda, como no jogo */ escreve(x, y, 1, 0x80808080, s); return; } cabe(4); ad(2); REG(0x00, 6ull); REG(0x47, (1ull << 16) | (1ull << 17)); cabe(1400); u64 *t = p; p += 2; for (; *s; s++, x += 8) for (i = 0; i < 8; i++) { u8 l = msx[(u8)*s * 8 + i]; for (j = 0; j < 8; j++) if (l & (128 >> j)) { int e = j; while (j < 8 && (l & (128 >> j))) j++; int X = (2048 - LARG / 2 + x) * 16, Y = (2048 - ALT / 2 + y + i * 2) * 16; *p++ = 0x80FFFFFFull | (0x3f800000ull << 32); *p++ = (u64)(X + e * 16) | ((u64)Y << 16); *p++ = 0x80FFFFFFull | (0x3f800000ull << 32); *p++ = (u64)(X + j * 16) | ((u64)(Y + 32) << 16); n++; if (p >= fimb - 8) goto fim; } } fim: t[0] = (u64)(n * 2) | (1ull << 15) | (1ull << 58) | (2ull << 60); t[1] = 0x51; if (!n) p = t; }
static float fps = 0; u32 tEE, tGS; static int fbv = 0;
static inline u64 xyT(int x, int y) { return (u64)(u16)((2048 - LARG / 2 + x) * 16) | ((u64)(u16)((2048 - ALT / 2 + y) * 16) << 16); }
static void cor_(int w, int h, int r_, int g_, int b_, u64 mistura) {
    cabe(8); ad(5); REG(0x42, mistura); REG(0x00, 6 | (1 << 6)); REG(0x01, (u64)r_ | (u64)g_ << 8 | (u64)b_ << 16 | 0x3f80000080000000ull); REG(0x05, xyT(0, 0)); REG(0x05, xyT(w, h));
}
static void copia_(int tbp, int tbw, int lw, int lh, int sw, int sh, int dw, int dh, u64 mistura, int abe) {
    cabe(14); ad(10); REG(0x3F, 0); REG(0x08, 5);
    REG(0x06, (u64)tbp | ((u64)tbw << 14) | (0x0Aull << 20) | ((u64)lw << 26) | ((u64)lh << 30) | (1ull << 35));
    REG(0x42, mistura); REG(0x00, 6 | (1 << 4) | (1 << 8) | (abe << 6));
    REG(0x03, 8 | 8 << 16); REG(0x05, xyT(0, 0)); REG(0x03, (u64)(sw * 16 - 8) | (u64)(sh * 16 - 8) << 16); REG(0x05, xyT(dw, dh)); REG(0x08, 0);
}
#define MIST(a, b, c, d, fix) ((u64)(a) | (b) << 2 | (c) << 4 | (d) << 6 | (u64)(fix) << 32)
/* acabamento da imagem no GS: contraste e tom pela hora, brilho espalhado das luzes e rastro do quadro anterior */
/* bebado: o quadro anterior por cima deste, um pouco aproximado: rastro e visao dupla */
static void bebadoTela(void) { extern float bebadoNivel(void); float k = bebadoNivel(); int f = (int)(k * 78); if (f < 4) return; cabe(4); ad(3); REG(0x45, 0); REG(0x4E, 112ull | (1ull << 24) | (1ull << 32)); REG(0x47, (1ull << 16) | (1ull << 17)); copia_((fbv ? 0 : 56) * 32, 8, 9, 9, LARG - (int)(k * 9), ALT - (int)(k * 8), LARG, ALT, MIST(0, 1, 2, 1, f), 1); }
/* anti-aliasing (menu Display): 0 desligado; 1 suaviza os serrilhados; 2 tambem junta dois quadros deslocados meio ponto quando a camera esta parada (o dobro de amostras).
   A tela passa em pedacos pelo buffer do brilho: nenhuma memoria de video a mais */
int aaModo; static int aaPeso, aaVez; /* aaPeso: quanto do quadro anterior entra, 0 com a camera andando */
static void peca_(int tbp, int tbw, int lw, int lh, int x0, int y0, int x1, int y1, int u, int v, u64 mistura, int abe) { /* copia 1 para 1; u, v em 1/16 de ponto */
    cabe(14); ad(10); REG(0x3F, 0); REG(0x08, 5); REG(0x06, (u64)tbp | ((u64)tbw << 14) | (0x0Aull << 20) | ((u64)lw << 26) | ((u64)lh << 30) | (1ull << 35)); REG(0x42, mistura); REG(0x00, 6 | (1 << 4) | (1 << 8) | (abe << 6));
    REG(0x03, (u64)u | (u64)v << 16); REG(0x05, xyT(x0, y0)); REG(0x03, (u64)(u + (x1 - x0) * 16) | (u64)(v + (y1 - y0) * 16) << 16); REG(0x05, xyT(x1, y1)); REG(0x08, 0);
}
static void aaSuave(int pag) {
    int x, y; for (y = 0; y < ALT; y += 110) for (x = 0; x < LARG; x += 126) {
        int sx = x ? x - 1 : 0, sy = y ? y - 1 : 0, x1 = x + 126 < LARG ? x + 126 : LARG, y1 = y + 110 < ALT ? y + 110 : ALT; if (sx > LARG - 128) sx = LARG - 128; if (sy > ALT - 112) sy = ALT - 112;
        cabe(8); ad(2); REG(0x4C, (u64)(BLOCO_BRILHO / 32) | (2ull << 16) | (0x0Aull << 24)); REG(0x40, (127ull << 16) | (111ull << 48)); peca_(pag * 32, 8, 9, 9, 0, 0, 128, 112, sx * 16 + 8, sy * 16 + 8, 0, 0);
        cabe(8); ad(2); REG(0x4C, (u64)pag | (8ull << 16) | (0x0Aull << 24)); REG(0x40, ((u64)(LARG - 1) << 16) | ((u64)(ALT - 1) << 48));
        peca_(BLOCO_BRILHO, 2, 7, 7, x, y, x1, y1, (x - sx) * 16 + 16, (y - sy) * 16 + 16, MIST(0, 1, 2, 1, 64), 1); /* media com o vizinho de baixo a direita e com o de cima a esquerda: o ponto fica com metade do peso e a imagem nao sai do lugar */
        peca_(BLOCO_BRILHO, 2, 7, 7, x, y, x1, y1, (x - sx) * 16, (y - sy) * 16, MIST(0, 1, 2, 1, 43), 1); }
}
static void aaCamera(void) { /* antes do desenho: a camera esta parada? */
    static float a_[5]; float d = fabsf(cx - a_[0]) + fabsf(cy - a_[1]) + fabsf(cz - a_[2]) + 6 * (fabsf(yaw - a_[3]) + fabsf(pit - a_[4])); a_[0] = cx; a_[1] = cy; a_[2] = cz; a_[3] = yaw; a_[4] = pit;
    if (aaModo != 2 || d > .02f) aaPeso = 0; else if (aaPeso < 72) aaPeso += 12; aaVez ^= 1; if (!aaPeso) aaVez = 0; }
int efeitoBloom = 1; /* menu Display: brilho largo em volta das luzes e do que esta claro */
static void bloom_(int pag, int escuro) { /* a tela reduzida a 128x112 (o mesmo buffer do brilho), so o que passa do corte, somada em 5 posicoes: um borrao de ~20 pontos. Com o quadro apertado, so 1 */
    static const signed char D_[5][2] = {{0, 0}, {-7, -5}, {7, 5}, {-6, 6}, {6, -6}}; int i, n = folga >= 2 ? 5 : 1, corte = interior ? 150 : escuro ? 108 : 150, f = escuro ? 28 : 24;
    cabe(8); ad(3); REG(0x4C, (u64)(BLOCO_BRILHO / 32) | (2ull << 16) | (0x0Aull << 24)); REG(0x40, (127ull << 16) | (111ull << 48)); REG(0x1A, 1);
    copia_(pag * 32, 8, 9, 9, LARG, ALT, 128, 112, 0, 0); cor_(128, 112, corte, corte, corte, MIST(2, 0, 2, 1, 128));
    cabe(8); ad(2); REG(0x4C, (u64)pag | (8ull << 16) | (0x0Aull << 24)); REG(0x40, ((u64)(LARG - 1) << 16) | ((u64)(ALT - 1) << 48));
    for (i = 0; i < n; i++) { cabe(14); ad(10); REG(0x3F, 0); REG(0x08, 5); REG(0x06, (u64)BLOCO_BRILHO | (2ull << 14) | (0x0Aull << 20) | (7ull << 26) | (7ull << 30) | (1ull << 35)); REG(0x42, MIST(0, 2, 2, 1, n == 1 ? f * 3 : f)); REG(0x00, 6 | (1 << 4) | (1 << 8) | (1 << 6));
        REG(0x03, 8 | 8 << 16); REG(0x05, xyT(D_[i][0], D_[i][1])); REG(0x03, (u64)(128 * 16 - 8) | (u64)(112 * 16 - 8) << 16); REG(0x05, xyT(LARG + D_[i][0], ALT + D_[i][1])); REG(0x08, 0); }
}
int brilhoTela, contrasteTela; /* Display: -5 to 5, 0 = as the game was made */
/* Display page of the pause: the middle of the picture goes to the window on the right, column by column from the right so that nothing is read after being covered */
void menuJanela(int x, int y, int w, int h) { int pag = fbv ? 56 : 0, sx = (LARG - w) / 2, c; cabe(8); ad(3); REG(0x45, 0); REG(0x4E, 112ull | (1ull << 24) | (1ull << 32)); REG(0x47, (1ull << 16) | (1ull << 17)); for (c = (w - 1) / 32 * 32; c >= 0; c -= 32) peca_(pag * 32, 8, 9, 9, x + c, y, x + (c + 32 < w ? c + 32 : w), y + h, (sx + c) * 16 + 8, y * 16 + 8, 0, 0); cabe(8); ad(4); REG(0x4E, 112ull | (1ull << 24)); REG(0x3B, 0x80); REG(0x42, 0x44); REG(0x3F, 0); }
static void posTela(void) {
    extern int cinza, filtroFrio; if (!efeitoLuz && !efeitoBloom && !efeitoTrilha && !cinza && !filtroFrio && !aaModo && !brilhoTela && !contrasteTela) return;
    int pag = fbv ? 56 : 0; if (aaVez) { cabe(4); ad(1); REG(0x18, (u64)((2048 - LARG / 2) * 16) | ((u64)((2048 - ALT / 2) * 16) << 32)); }
    cabe(10); ad(4); REG(0x45, 0); REG(0x4E, 112ull | (1ull << 24) | (1ull << 32)); REG(0x47, (1ull << 16) | (1ull << 17)); REG(0x3B, 0x80ull | 0x80ull << 32);
    if (aaModo) aaSuave(pag);
    if (cinza) { cor_(LARG, ALT, 58, 58, 58, MIST(2, 0, 2, 1, 128)); cor_(LARG, ALT, 0, 0, 0, MIST(1, 2, 2, 2, 255)); cor_(LARG, ALT, 0, 0, 0, MIST(1, 2, 2, 2, 156)); } /* contraste forte: some com os tons escuros e dobra o resto */
    else if (efeitoLuz) {
        int escuro = noite && !luzDia && !interior; extern int corDia[4];
        cor_(LARG, ALT, escuro ? 3 : 9, escuro ? 3 : 9, escuro ? 3 : 9, MIST(2, 0, 2, 1, 128));
        { int salaDentro(void); cor_(LARG, ALT, 0, 0, 0, MIST(1, 2, 2, 2, interior ? (salaDentro() == 9 ? 122 : 141) : corDia[3])); } /* Perestroika: casa noturna, um pouco mais escura; a luz laranja vem assada nos lustres (lighting.py) */
        { int salaDentro(void); if (interior && salaDentro() == 3) cor_(LARG, ALT, 9, 3, 0, MIST(0, 2, 2, 1, 128)); } /* apartamento do Roman: um toque morno tambem nas pessoas */
        if (!interior && corDia[2] < 0) { cor_(LARG, ALT, 0, corDia[2] < -14 ? (-corDia[2] - 14) / 3 : 0, -corDia[2], MIST(2, 0, 2, 1, 128)); cor_(LARG, ALT, corDia[0], corDia[1], 0, MIST(0, 2, 2, 1, 128)); } /* sol baixo: tira azul da imagem toda antes de somar o laranja, assim as sombras tambem ficam mornas */
        else if (!interior) cor_(LARG, ALT, corDia[0], corDia[1], corDia[2], MIST(0, 2, 2, 1, 128));
        cabe(8); ad(3); REG(0x4C, (u64)(BLOCO_BRILHO / 32) | (2ull << 16) | (0x0Aull << 24)); REG(0x40, (127ull << 16) | (111ull << 48)); REG(0x1A, 1);
        copia_(pag * 32, 8, 9, 9, LARG, ALT, 128, 112, 0, 0);
        { int corte = escuro ? 105 : 168; cor_(128, 112, corte, corte, corte, MIST(2, 0, 2, 1, 128)); }
        cabe(8); ad(2); REG(0x4C, (u64)pag | (8ull << 16) | (0x0Aull << 24)); REG(0x40, ((u64)(LARG - 1) << 16) | ((u64)(ALT - 1) << 48));
        copia_(BLOCO_BRILHO, 2, 7, 7, 128, 112, LARG, ALT, MIST(0, 2, 2, 1, escuro ? 120 : 72), 1);
    }
    if (efeitoBloom && !cinza) bloom_(pag, noite && !luzDia && !interior);
    if (filtroFrio && !cinza) { int salaDentro(void); int ns_ = noite && !luzDia || (interior && salaDentro() == 9); /* no Perestroika o filtro e leve: a luz laranja dos lustres aparece */ cor_(LARG, ALT, ns_ ? 9 : 17, ns_ ? 4 : 8, 0, MIST(2, 0, 2, 1, 128)); cor_(LARG, ALT, 0, ns_ ? 1 : 3, ns_ ? 6 : 11, MIST(0, 2, 2, 1, 128)); } /* filtro frio de verdade: tira vermelho e amarelo e soma um pouco de azul, na rua e dentro */
    if (contrasteTela) { int c = contrasteTela * 9; cor_(LARG, ALT, 0, 0, 0, MIST(1, 2, 2, 2, 128 + c)); c = abs(c) * 7 / 10; cor_(LARG, ALT, c, c, c, contrasteTela > 0 ? MIST(2, 0, 2, 1, 128) : MIST(0, 2, 2, 1, 128)); }
    if (brilhoTela) { int c = abs(brilhoTela) * 9; cor_(LARG, ALT, c, c, c, brilhoTela < 0 ? MIST(2, 0, 2, 1, 128) : MIST(0, 2, 2, 1, 128)); }
    if (aaPeso) peca_((56 - pag) * 32, 8, 9, 9, 0, 0, LARG, ALT, 8, 8, MIST(0, 1, 2, 1, aaPeso), 1);
    else if (efeitoTrilha) copia_((56 - pag) * 32, 8, 9, 9, LARG, ALT, LARG, ALT, MIST(0, 1, 2, 1, 50), 1);
    cabe(8); ad(4); REG(0x4E, 112ull | (1ull << 24)); REG(0x3B, 0x80); REG(0x42, 0x44); REG(0x3F, 0);
}
/* termina o quadro anterior: o GS desenhou enquanto a EE cuidava do jogo */
float trocaMs; /* bancada: tempo entre duas imagens na tela */ static int pendente; u32 tJogo, fimQ; u64 perf[16];
int perfTexto(char *s) {
    float n = perf[4] ? perf[4] * 294912.0f : 1; int o = sprintf(s, "ms por quadro: jogo %.1f  desenho %.1f (gente e carros %.1f)  espera do GS %.1f\n", perf[0] / n, perf[1] / n, perf[3] / n, perf[2] / n); o += sprintf(s + o, "  jogo: carros %.1f  pedestres %.1f  resto do jogador %.1f  mapa %.1f  carros(desenho) %.1f  hud %.1f\n", perf[8] / n, perf[9] / n, perf[10] / n - perf[8] / n - perf[9] / n, perf[0] / n - perf[10] / n, perf[11] / n, perf[12] / n); memset(perf, 0, sizeof perf); return o;
}
void quadroTroca(void) {
    if (!pendente) return;
    pendente = 0; u32 t = ciclos(); espera(); tGS = ciclos() - t;
    { volatile u64 *csr_ = (volatile u64 *)0x12001000; static u32 ultimo_; void mapaOcioso(float), ociosoFim(void); /* o vblank vem a cada 16,68 ms desde o ultimo */
#define RESTA_ ({ float q_ = (ciclos() - ultimo_) / 294912.0f; q_ > 100 ? 0 : 16.68f - (q_ - 16.68f * (int)(q_ / 16.68f)); })
      /* quadro que passou so um pouco dos 33 ms: troca ja, com um corte nos primeiros 25% da tela, em vez de esperar o vblank seguinte (seriam 50 ms, 20 fps). A cada 12 seguidos acerta com o vblank de verdade */
      static int soltos_; static float per_; if (per_ == 0) per_ = graph_get_region() == GRAPH_MODE_PAL ? 20.0f : 16.683f; { float e_ = (ciclos() - ultimo_) / 294912.0f, fase_ = e_ - per_ * (int)(e_ / per_);
        if (!interior && per_ < 18 && e_ > 2 * per_ && e_ < 100 && fase_ < 5 && soltos_ < 12) { soltos_++; ultimo_ += (u32)(294912.0f * per_ * (int)(e_ / per_)); graph_set_framebuffer_filtered(fbv ? 0 : 56 * 2048, 512, 0x0A, 0, 0); ociosoFim(); goto trocou_; } soltos_ = 0; }
      *csr_ = 8; while (!(*csr_ & 8)) { ioQuadro(); mapaOcioso(RESTA_); }
      if (!interior && ciclos() - ultimo_ < 294912u * 24) { *csr_ = 8; while (!(*csr_ & 8)) { ioQuadro(); mapaOcioso(RESTA_); } } ociosoFim(); /* na cidade, ritmo fixo de 30 quadros (como os GTA de PS2): sem oscilar entre 60 e 25 */
      ultimo_ = ciclos(); } /* esperando o vblank: descompacta o mapa no tempo que sobraria */ /* espera o vblank conferindo o disco */ graph_set_framebuffer_filtered(fbv ? 0 : 56 * 2048, 512, 0x0A, 0, 0);
    trocou_:; { extern float trocaMs; static u32 u_; u32 a_ = ciclos(); trocaMs = (a_ - u_) / 294912.0f; u_ = a_; }
    { static u32 t1; static int n; u32 a = ciclos(); n++; if (a - t1 > 294912000u) { fps = n * 294912000.0f / (a - t1); n = 0; t1 = a; } }
}
#define FADEQ 16 /* quadros da troca de nivel (~0,3 s) */
static void malhaCel(int i, int k, int q) { if (q >= 0 && mzCel && blocoLiga) { celM = 1 << q; malha(i, k); celM = 15; } else if (q >= 0 && mzCel) { u32 t = ((u32 *)(ch[i].d[k] + ci[i].m[k].geo - 16))[q]; pI_ = t & 0xFFFF; pF_ = t >> 16; if (pI_ < pF_) malha(i, k); pI_ = 0; pF_ = -1; } else malha(i, k); }
static int texPad = -1;
/* dissolve: grava no bit de alpha da tela um padrao Bayer 4x4 com nivel/16 dos pontos ligados. Depois o nivel que sai desenha onde o bit e 0
   e o que entra onde e 1, os dois opacos e com z normal: nada de transparencia, ordem ou interior aparecendo */
static void padrao(int nivel) {
    u64 fr = (u64)(fbv ? 56 : 0) | (8ull << 16) | (0x0Aull << 24); int b;
    if (texPad < 0) { static u8 buf[80 + 32] __attribute__((aligned(16))); static const u8 B4[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5}; TexD *t = (TexD *)buf; int k;
        t->id = texNovo(); t->w = 8; t->h = 8; for (k = 0; k < 16; k++) { t->pal[k * 4] = t->pal[k * 4 + 1] = t->pal[k * 4 + 2] = 0x80; t->pal[k * 4 + 3] = k * 8; }
        for (k = 0; k < 32; k++) { int x = k * 2 % 8, y = k * 2 / 8; t->px[k] = B4[(y & 3) * 4 + (x & 3)] | B4[(y & 3) * 4 + ((x + 1) & 3)] << 4; } texPega(t); texPad = t->id; }
    b = tblk[texPad]; if (b < 0) return; b += BLOCO_TEX;
    cabe(30); ad(22); REG(0x4C, fr | (0x00FFFFFFull << 32)); REG(0x4E, 112ull | (1ull << 24) | (1ull << 32)); REG(0x47, (1ull << 16) | (1ull << 17)); REG(0x4A, 0);
    REG(0x00, 6); REG(0x01, 0x3f80000000000000ull); REG(0x05, xyT(0, 0)); REG(0x05, xyT(LARG, ALT));
    REG(0x06, (u64)b | (2ull << 14) | (0x14ull << 20) | (3ull << 26) | (3ull << 30) | (1ull << 34) | ((u64)(b + vaoT4(8, 8) - 1) << 37) | (1ull << 61)); REG(0x14, 0); REG(0x08, 0);
    REG(0x47, 1ull | (2ull << 1) | ((u64)(nivel * 8) << 4) | (1ull << 16) | (1ull << 17)); REG(0x4A, 1);
    REG(0x00, 6 | (1 << 4) | (1 << 8)); REG(0x01, 0x3f80000080808080ull); REG(0x03, 0); REG(0x05, xyT(0, 0)); REG(0x03, (u64)(LARG * 16) | ((u64)(ALT * 16) << 16)); REG(0x05, xyT(LARG, ALT));
    REG(0x4A, 0); REG(0x4C, fr | (0x80000000ull << 32)); REG(0x4E, 112ull | (1ull << 24));
}
static void cidade_(float cx, float cy, float cz, float yaw, float th, float tv, float nh, float nv) { /* chunks que a camera ve; numa sala com janelas, so a versao simples */
    float cp = cosf(pit), sp = sinf(pit), sy = sinf(yaw), cyw = cosf(yaw), F[3] = {sy * cp, sp, cyw * cp}, R[3] = {-cyw, 0, sy}, U[3] = {-sy * sp, cp, -cyw * sp}; int i, k, vi, nv_ = 0, lv_[24], nf = 0, j; signed char lq_[24]; static int fi[64]; static u8 fq[64], fn[64]; int cidadeSimplesUm(int), nn_ = 0; extern int mzTapa, mzCel; ntapa = 0; static int tEspera, tTestou; if (tTestou) tEspera = tapaCorta < 25 ? 7 : 0; else if (tEspera > 0) tEspera--; tapaCorta = 0; tTestou = mzTapa && tapaLiga && !interior && (tEspera <= 0 || tapaSempre); /* onde nada tapa (avenida, ponte), so confere 1 quadro em cada 8 */
    if (tTestou) for (vi = 0; vi < nviv; vi++) { i = vivos[vi]; Chunk *h = &ch[i]; if (h->dist > 60 || h->nasce || !(h->ok[0] || h->ok[1])) continue; { float *b = ci[i].b, ex = (b[0] + b[3]) / 2 - cx, ez = (b[2] + b[5]) / 2 - cz; if (ex * F[0] + ez * F[2] + (b[3] - b[0] + b[5] - b[2]) / 2 < 0) continue; } k = h->ok[0] ? 0 : 1; int m0 = k ? 0 : 15, m1 = k ? 15 : 0, q;
        if (h->ok[0] && h->ok[1]) for (m0 = m1 = q = 0; q < 4; q++) { int quer_ = h->cel[q] ? h->dist < trocaAgora + 26 : h->dist < trocaAgora + 20; if (quer_ != h->cel[q] || h->fd[q]) continue; if (quer_) m0 |= 1 << q; else m1 |= 1 << q; }
        if (m0) tapaPoe(i, 0, m0, cx, cy, cz); if (m1) tapaPoe(i, 1, m1, cx, cy, cz); }
    for (vi = 0; vi < nviv; vi++) { i = vivos[vi]; Chunk *h = &ch[i]; if (h->dist > (interior ? 85 : FOG1)) { h->nasce = 0; continue; } if (h->ok[0] && !interior) k = 0; else if (h->ok[1]) k = 1; else continue;
        float *b = ci[i].b, ex = (b[0] + b[3]) / 2 - cx, ey = (b[1] + b[4]) / 2 - cy, ez = (b[2] + b[5]) / 2 - cz, dx = (b[3] - b[0]) / 2, dy = (b[4] - b[1]) / 2, dz = (b[5] - b[2]) / 2; int q, fora = 0; float P[5][3]; for (q = 0; q < 3; q++) { P[0][q] = F[q]; P[1][q] = (F[q] * th + R[q]) / nh; P[2][q] = (F[q] * th - R[q]) / nh; P[3][q] = (F[q] * tv + U[q]) / nv; P[4][q] = (F[q] * tv - U[q]) / nv; }
        for (q = 0; q < 5 && !fora; q++) if (P[q][0] * ex + P[q][1] * ey + P[q][2] * ez + fabsf(P[q][0]) * dx + fabsf(P[q][1]) * dy + fabsf(P[q][2]) * dz < 0) fora = 1; if (fora) { h->nasce = 0; continue; } chTela++;
        if (h->nasce) { h->nasce--; if (!interior && nf < 64 && nn_ < 10 && !(h->ok[0] && h->ok[1])) { for (q = 0; q < 4; q++) { h->cel[q] = !k; h->fd[q] = 0; } nn_++; fi[nf] = i; fq[nf] = 128 | k; fn[nf++] = (12 - h->nasce) * (FADEQ - 1) / 12; continue; } h->nasce = 0; } /* acabou de chegar: entra por cima da cidade simples com dissolve, em vez de aparecer de uma vez */
        if (!(h->ok[0] && h->ok[1] && !interior && mzCel)) { for (q = 0; q < 4; q++) { h->cel[q] = !k; h->fd[q] = 0; } malha(i, k); if (k == 0 && vidroCh && vidroCh[i] && h->dist < 45 && nv_ < 24) { lv_[nv_] = i; lq_[nv_++] = -1; } continue; }
        /* os dois niveis prontos: cada celula de 16 m escolhe pela distancia e troca com dissolve */
        for (q = 0; q < 4; q++) {
            float qx = fabsf((ci[i].ix + (q & 1 ? .75f : .25f)) * T - cx) - T * .25f, qz = fabsf(-(ci[i].iy + (q & 2 ? .75f : .25f)) * T - cz) - T * .25f, dc; int quer_;
            if (qx < 0) qx = 0; if (qz < 0) qz = 0; dc = sqrtf(qx * qx + qz * qz); quer_ = h->cel[q] ? h->dist < trocaAgora + 26 : h->dist < trocaAgora + 20; (void)dc; /* o chunk inteiro troca junto: predio nao fica metade detalhe, metade vista; detalhe ja carregado aparece ate ~70 m */
            if (quer_ != h->cel[q]) { h->cel[q] = quer_; h->fd[q] = FADEQ; PF(pf.trocas++); }
            if (h->fd[q] && nf < 64) { fi[nf] = i; fq[nf] = q; fn[nf++] = FADEQ - h->fd[q]; h->fd[q]--; } else { h->fd[q] = 0; malhaCel(i, h->cel[q] ? 0 : 1, q); }
            if (h->cel[q] && vidroCh && vidroCh[i] && h->dist < 45 && nv_ < 24) { lv_[nv_] = i; lq_[nv_++] = q; }
        }
    }
    if (nf) { u64 fr = (u64)(fbv ? 56 : 0) | (8ull << 16) | (0x0Aull << 24); int b_; /* ate 4 niveis de dissolve por quadro, cada um com seu padrao */
        for (b_ = 0; b_ < 4; b_++) { for (j = 0; j < nf && fn[j] * 4 / FADEQ != b_; j++); if (j == nf) continue; padrao(b_ * 4 + 2);
            testExtra = 1ull << 14; for (j = 0; j < nf; j++) if (fn[j] * 4 / FADEQ == b_) { if (fq[j] & 128) cidadeSimplesUm(fi[j]); else malhaCel(fi[j], ch[fi[j]].cel[fq[j]] ? 1 : 0, fq[j]); } /* o que sai */
            testExtra = 3ull << 14; for (j = 0; j < nf; j++) if (fn[j] * 4 / FADEQ == b_) { if (fq[j] & 128) malha(fi[j], fq[j] & 1); else malhaCel(fi[j], ch[fi[j]].cel[fq[j]] ? 0 : 1, fq[j]); } /* o que entra */ }
        testExtra = 0; cabe(4); ad(1); REG(0x4C, fr); }
    ntapa = 0; if (nv_) { cabe(4); ad(1); REG(0x42, 0x44); passeVidro = 1; while (nv_) { nv_--; malhaCel(lv_[nv_], 0, lq_[nv_]); } passeVidro = 0; cabe(4); ad(2); REG(0x42, 0x48); REG(0x4E, 112ull | (1ull << 24)); }
}
extern float bebRola, bebZoom; float camZoom = 1, camRola; /* cenas com camera propria: aproximacao e tombo */
const char *autoTexto, *autoTexto2; /* linha do piloto automatico de teste */
int fotoPede; static u8 *fotoB; /* bancada: 1 = so o mundo, sem ceu, serrilhado de quadro par e efeitos, e a imagem vem da memoria de video para fotoGS() */
int ps2_screenshot(void *, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int);
void fotoIni(void) { if (!fotoB) fotoB = memalign(64, 512 * 448 * 2 + 64); }
static void fotoLe(void) { manda(); espera(); if (fotoB) { FlushCache(0); ps2_screenshot((void *)((u32)fotoB | 0x20000000), (fbv ? 56 : 0) * 32, 0, 0, 512, 448, 0x0A); FlushCache(0); } }
const u8 *fotoGS(void) { return fotoB; }
void quadro(const char *nome) {
    pulso++; ioQuadro(); etapa("drawing");
    { u32 a = ciclos(); tJogo = a - fimQ; { static int bom; float ms = (tJogo + tEE + tGS) / 294912.0f; /* com a espera do GS: no console, quando quem atrasa e o video, o desenho tambem alivia (o emulador nao mostra isso) */ if (ms > (interior ? 25 : 31) && ms < 80) { bom = 0; folga -= ms > (interior ? 28.5f : 36) ? 3 : 1; if (folga < 0) folga = 0; } else if (ms < (interior ? 20 : 25) && ++bom > 30) { bom = 0; if (folga < 4) folga++; } } quadroTroca(); perf[0] += tJogo; perf[2] += tGS; perf[4]++; }
    u32 t0 = ciclos(); { static u32 ant; float dt = (t0 - ant) / 294912000.0f; ant = t0; if (dt > .1f) dt = .1f; dtQuadro = dt; { static float f_; if (!pausado) f_ += dt; if (f_ >= 1) { f_ -= 1; segundos++; } } climaAnda(dt); { extern void diaAnda(float); diaAnda(pausado ? 0 : dt); } somPausa(dt); { static const float F_[4][2] = {{400, 900}, {22, 95}, {70, 145}, {75, 215}}; /* padrao (2): nevoa comeca mais longe (70 m) e fecha em 145 m, onde a vista alcanca */ usaFog = fogModo != 0; FOG0 = F_[fogModo][0] - F_[fogModo][0] * .49f * chuva; FOG1 = F_[fogModo][1] - F_[fogModo][1] * .26f * chuva; } }
    { extern int policiaMorto(void); extern void cinzaLiga(int); cinzaLiga(policiaMorto()); }
    float cp = cosf(pit), sp = sinf(pit), sy = sinf(yaw), cyw = cosf(yaw), fx = 332.5f * larg / 512 * camZoom * bebZoom * telaX, fy = 388.0f * camZoom * bebZoom; float F[3] = {sy * cp, sp, cyw * cp}, R[3] = {-cyw, 0, sy}, U[3] = {-sy * sp, cp, -cyw * sp}; int i; char s[120]; if (camRola + bebRola != 0) { float c_ = cosf(camRola + bebRola), s_ = sinf(camRola + bebRola); for (i = 0; i < 3; i++) { float a_ = R[i], b_ = U[i]; R[i] = a_ * c_ + b_ * s_; U[i] = b_ * c_ - a_ * s_; } }
    for (i = 0; i < 3; i++) { M[0][i] = R[i] * fx; M[1][i] = -U[i] * fy; M[2][i] = F[i]; } for (i = 0; i < 3; i++) M[i][3] = -(M[i][0] * cx + M[i][1] * cy + M[i][2] * cz); fogB = 255.0f / (FOG1 - FOG0); fogA = FOG1 * fogB; static const u8 breu[3] = {4, 4, 5}; extern int salaAtual(void); static float tunel; static u8 mistura[3]; { /* dentro de um tunel de rodovia o fundo e a neblina escurecem, e as luminarias ficam acesas */
        static int q_; static float alvo; if (interior) alvo = 0; else if (++q_ % 12 == 0) { extern int nadando; alvo = cy < 1.5f && !nadando && tetoRua(cx, cz, cy + .3f) < cy + 9 ? 1 : 0;
            if (alvo) { int k_, n_ = 0; for (k_ = 0; k_ < 4; k_++) { float a_ = yaw + k_ * PI / 2; n_ += tetoRua(cx + sinf(a_) * 14, cz + cosf(a_) * 14, cy + .3f) < cy + 9; } if (n_ < 3) alvo = 0; } /* tunel de verdade tem teto tambem dos lados; debaixo da linha do trem elevado (Schottler, Broker) nao escurece */ } tunel += (alvo - tunel) * (1 - expf(-2.2f * dtQuadro)); int j; for (j = 0; j < 3; j++) mistura[j] = (u8)(ceu[noite][j] * (1 - tunel) + (j == 2 ? 34 : 38) * tunel); emTunel = tunel > .5f; }
    static u8 mt_[3]; const u8 *c = mistura; if (interior && salaAtual() == 8) { /* metro: tunel escuro, mas olhando para cima (saida da escada) aparece o ceu */ float t_ = (pit - .05f) / .25f; int j; if (t_ < 0) t_ = 0; if (t_ > 1) t_ = 1; for (j = 0; j < 3; j++) mt_[j] = (u8)(breu[j] * (1 - t_) + ceu[noite][j] * t_); c = mt_; } extern int cinza; static u8 cz_[3]; 
#ifdef AMOSTRA
    static const u8 zero_[3]; if (odModo) c = zero_;
#endif
    if (cinza) { cz_[0] = cz_[1] = cz_[2] = (u8)((c[0] * 77 + c[1] * 151 + c[2] * 28) >> 8); c = cz_; } trisTela = chTela = lotesVU = lotesEE = 0;
    cabe(40); ad(14); REG(0x4C, (u64)(fbv ? 56 : 0) | (8ull << 16) | (0x0Aull << 24)); REG(0x4E, 112ull | (1ull << 24)); REG(0x18, (u64)((2048 - LARG / 2) * 16) | ((u64)((2048 - ALT / 2) * 16) << 32)); REG(0x40, ((u64)(LARG - 1) << 16) | ((u64)(ALT - 1) << 48)); REG(0x1A, 1); REG(0x14, (1ull << 5) | (1ull << 6)); REG(0x08, 0); REG(0x42, 0ull | (2 << 2) | (0 << 4) | (1 << 6)); REG(0x3D, (u64)c[0] | (u64)c[1] << 8 | (u64)c[2] << 16); REG(0x45, 1); REG(0x44, 0x6071243571603524ull /* Bayer 4x4; a tabela antiga repetia as colunas e riscava a tela na vertical */); REG(0x46, 1); REG(0x3B, 0x80); REG(0x47, (1ull << 16) | (1ull << 17));
    ad(4); REG(0x00, 6); REG(0x01, (u64)c[0] | (u64)c[1] << 8 | (u64)c[2] << 16 | 0x3f80000080000000ull); REG(0x05, (u64)((2048 - LARG / 2) * 16) | ((u64)((2048 - ALT / 2) * 16) << 16)); REG(0x05, (u64)((2048 + LARG / 2) * 16) | ((u64)((2048 + ALT / 2) * 16) << 16));
    aaCamera(); if (aaVez && !aviso) { cabe(4); ad(1); REG(0x18, (u64)((2048 - LARG / 2) * 16 + 8) | ((u64)((2048 - ALT / 2) * 16 + 8) << 32)); } else aaVez = 0; if (fotoPede && aaVez) { aaVez = 0; cabe(4); ad(1); REG(0x18, (u64)((2048 - LARG / 2) * 16) | ((u64)((2048 - ALT / 2) * 16) << 32)); }
    if (!aviso && interior && salaAtual() == 32) { void nuvemDesenha(void); solDesenha(); nuvemDesenha(); } /* r76: o ceu da noite por cima do navio */
    if (!aviso && !interior && !emTunel && !fotoPede) { void nuvemDesenha(void); solDesenha(); nuvemDesenha(); }
    float th = larg / 2 / fx, tv = 224 / fy, nh = sqrtf(1 + th * th), nv = sqrtf(1 + tv * tv);
#ifdef AMOSTRA
    if (odModo) { extern s16 vivos[]; extern int nviv; int j; fogA = -1e7f; fogB = 0; cabe(8); ad(5); REG(0x45, 0); REG(0x3D, 8 | 8 << 8 | 8 << 16); REG(0x42, 0ull | (2 << 2) | (2 << 4) | (1 << 6) | (128ull << 32)); REG(0x01, 0x3f80000080000000ull); REG(0x18, (u64)((2048 - LARG / 2) * 16) | ((u64)((2048 - ALT / 2) * 16) << 32));
        if (odModo == 3) for (i = 1; i < nviv; i++) { int c_ = vivos[i]; for (j = i; j > 0 && ch[vivos[j - 1]].dist > ch[c_].dist; j--) vivos[j] = vivos[j - 1]; vivos[j] = c_; } }
#endif
    u32 tm_ = ciclos(); if (!interior) { extraDesenha(FOG1); cidade_(cx, cy, cz, yaw, th, tv, nh, nv); { extern void cidadeSimplesDesenha(float); u32 t_cs = ciclos(); cidadeSimplesDesenha(FOG1); perf[14] += ciclos() - t_cs; } { extern void avioesDesenha(void), arvoresDesenha(float); avioesDesenha(); arvoresDesenha(FOG1 < 500 ? FOG1 : 500); } extern void extraVidros(float); cabe(4); ad(1); REG(0x42, 0x44); passeVidro = 1; extraVidros(FOG1); passeVidro = 0; cabe(4); ad(2); REG(0x42, 0x48); REG(0x4E, 112ull | (1ull << 24)); }
    else if (interior == 2) { /* a rua pelas janelas: mesma camera, levada para o lugar da sala na cidade */
        extern void salaCamera(float *, float *, float *, float *); float gM[3][4], X_, Y_, Z_, A_; memcpy(gM, M, sizeof M); salaCamera(&X_, &Y_, &Z_, &A_);
        float s_ = sinf(A_), c_ = cosf(A_), F2[3] = {s_ * cp, sp, c_ * cp}, R2[3] = {-c_, 0, s_}, U2[3] = {-s_ * sp, cp, -c_ * sp}; for (i = 0; i < 3; i++) { M[0][i] = R2[i] * fx; M[1][i] = -U2[i] * fy; M[2][i] = F2[i]; } for (i = 0; i < 3; i++) M[i][3] = -(M[i][0] * X_ + M[i][1] * Y_ + M[i][2] * Z_);
        for (i = 0; i < nviv; i++) { int c_2 = vivos[i]; float ax = (ci[c_2].b[0] + ci[c_2].b[3]) / 2 - X_, az = (ci[c_2].b[2] + ci[c_2].b[5]) / 2 - Z_; ch[c_2].dist = sqrtf(ax * ax + az * az) - T * .5f; }
        cidade_(X_, Y_, Z_, A_, th, tv, nh, nv); memcpy(M, gM, sizeof M);
    }
    perf[13] += ciclos() - tm_; if (fotoPede) fotoLe();
    if (aviso) { if (visor) persDesenha(); for (i = 0; aviso[i]; i++) texto(24, (visor ? 24 : 120) + i * 28, aviso[i]); } else {
    int hd = 0, lod = 0; for (i = 0; i < nviv; i++) { hd += ch[vivos[i]].ok[0]; lod += ch[vivos[i]].ok[1]; } struct mallinfo mi = mallinfo();
    if (mostraFps) { sprintf(s, "%d FPS  EE %d ms GS %d ms RAM %d KB malhas %d KB", (int)(fps + .5f), (int)(tEE / 294912), (int)(tGS / 294912), mi.uordblks >> 10, usado >> 10); texto(16, 16, s); sprintf(s, "chunk %d_%d hd %d lod %d tela %d tris %d vram %d%%", (int)floorf(cx / T), (int)floorf(-cz / T), hd, lod, chTela, trisTela, blocosUsados * 100 / NBLOCOS); texto(16, 34, s); if (nome) texto(16, 52, nome); }
    }
    if (!aviso) { u32 tp_ = ciclos(); persDesenha(); perf[3] += ciclos() - tp_; if (!interior) { soltosDesenha(dtQuadro); extern void molhadoDesenha(int); molhadoDesenha(fbv ? 56 : 0); { extern void portasBrilham(void); portasBrilham(); } chuvaDesenha(); { void lenteDesenha(void); lenteDesenha(); } } posTela(); bebadoTela(); { u32 th_ = ciclos(); extern int policiaMorto(void); if (!policiaMorto() || pausado) hud(); else { extern float telaEscura(void); extern void caixa(int, int, int, int, int); float a = telaEscura(); if (a > 0) caixa(0, 0, LARG, ALT, (int)(a * 128)); } perf[12] += ciclos() - th_; } }
#ifdef AUTO
    if (autoTexto) texto(16, 60, autoTexto); if (autoTexto2) { char l_[60]; int k_; for (k_ = 0; k_ < 4 && (int)strlen(autoTexto2) > k_ * 46; k_++) { strncpy(l_, autoTexto2 + k_ * 46, 46); l_[46] = 0; texto(16, 82 + k_ * 20, l_); } }
#endif
    { extern int salvando; void salvaHud(void); if (salvando) salvaHud(); } { void ps2Desenha(void); ps2Desenha(); }
    manda(); etapa("game logic"); tEE = ciclos() - t0; perf[1] += tEE; fimQ = ciclos(); fbv ^= 1; quadroN++; pendente = 1;
}
void gsInicia(void) {
    dma_channel_initialize(DMA_CHANNEL_GIF, 0, 0); graph_initialize(0, 512, ALT, 0x0A, 0, 0); p = bufs[0]; fimb = p + BUFQ * 2 - 128;
    *(volatile u32 *)0x10003000 = 1; *(volatile u32 *)0x10003C10 = 1; { volatile int k; for (k = 0; k < 1000; k++); }
    dma_channel_initialize(DMA_CHANNEL_VIF1, 0, 0); { extern void vifMascara(void); vifMascara(); } vuCodigo();
}

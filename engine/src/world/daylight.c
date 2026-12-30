#include "engine.h"
/* Luz do sol assada nas cores de dia da cidade, sem mexer nos arquivos do mapa: quando um pedaco chega do disco, cada vertice
   ganha o sol pela hora (direcao) e pelo clima (forca): de frente para o sol fica claro, de costas ou na sombra de um predio fica escuro
   (um pouco azulado, como a luz do ceu). A sombra vem do mapa de alturas da cidade inteira (ALTURA.DAT, tools/heights.py, 8 m por celula):
   do vertice, anda na direcao do sol e ve se algum predio passa da altura do raio. As cores de noite nao mudam. */
extern int minutos; extern float chuva;
static u8 *alt_; static float X0, Z0, CEL, BASE, PASSO; static int W, H;
u32 luzDiaMax, luzDiaSoma; int luzDiaLiga = 1, luzDiaConta[2]; float luzDiaForca = -1; /* luzDiaConta: vertices de frente para o sol na sombra / no sol (teste) */ /* teste: < 0 usa o clima */
void luzDiaInicia(void) {
    u8 *d = leTudo("ALTURA.DAT"); float *f = (float *)d; if (!d) return;
    X0 = f[0]; Z0 = f[1]; CEL = f[2]; W = ((u32 *)d)[3]; H = ((u32 *)d)[4]; BASE = f[5]; PASSO = f[6]; alt_ = d + 32;
}
/* direcao para o sol (x leste, y cima, z sul) e forca; 0 de noite */
static float sol(float *L) {
    float h = minutos / 60.0f, t = (h - 6) / 13.5f, el, az, s; if (t <= 0 || t >= 1) return 0;
    el = .12f + .9f * sinf(PI * t); if (el > 1.0f) el = 1.0f; az = (h - 12.5f) / 12 * PI;
    L[0] = -sinf(az) * cosf(el); L[1] = sinf(el); L[2] = cosf(az) * cosf(el);
    s = sinf(PI * t); s = s < .3f ? s / .3f : 1; /* amanhecer e fim de tarde: sombra mais fraca */
    return s * (luzDiaForca >= 0 ? luzDiaForca : 1 - .75f * chuva);
}
/* altura da sombra de cada celula em volta do pedaco: abaixo dela o sol nao chega (uma conta por celula, nao por vertice) */
#define LS 20
static float somb_[LS * LS]; static int sg0, sz0; static const float *sL_;
static float sombra(int gx, int gz) {
    float d, passo = CEL * .9f, k, lx, lz, n_, m = -1e9f, cx_, cz_; const float *L = sL_;
    n_ = sqrtf(L[0] * L[0] + L[2] * L[2]) + 1e-6f; k = L[1] / n_; lx = L[0] / n_; lz = L[2] / n_; cx_ = X0 + (gx + .5f) * CEL; cz_ = Z0 + (gz + .5f) * CEL;
    for (d = CEL * .8f; d < 150; d += passo) { int x_ = (int)((cx_ + lx * d - X0) / CEL), z_ = (int)((cz_ + lz * d - Z0) / CEL); u8 v; float h;
        if (x_ < 0 || z_ < 0 || x_ >= W || z_ >= H) break; v = alt_[z_ * W + x_]; if (!v) continue; h = BASE + v * PASSO - k * d; if (h > m) m = h; if (BASE + 255 * PASSO - k * d < m) break; }
    return m;
}
static int veSol2(float x, float y, float z) {
    int gx = (int)((x - X0) / CEL), gz = (int)((z - Z0) / CEL), i = gx - sg0, j = gz - sz0; float s;
    if (i < 0 || j < 0 || i >= LS || j >= LS) s = sombra(gx, gz); else { float *q = &somb_[j * LS + i]; if (*q < -1.5e9f) *q = sombra(gx, gz); s = *q; }
    return y + 1.5f > s;
}
/* fila: cada pedaco que chega entra aqui; a cada quadro ilumina lotes ate o orcamento (o pedaco aparece e escurece em poucos quadros, sem travar) */
#define NFILA 96
static struct { const ChunkI *I; u8 *g; int np, p, c, k; u32 l; } fila[NFILA]; static int nfila; void luzPronta(int c, int k); /* streaming.c: o pedaco fica visivel ja iluminado (o fade do LOD mostra a versao certa) */
static float fL[3], fS, fox, foz, foy, fsy; static int fVira, fPronto, fEst; static float estX, estY, estZ; /* estado do pedaco da frente da fila */
int luzDiaAplica(int c, int k, const ChunkI *I, int np, u8 *g) { float L_[3]; if (!alt_ || !luzDiaLiga || nfila >= NFILA || sol(L_) < .03f) return 0; fila[nfila].I = I; fila[nfila].g = g; fila[nfila].np = np; fila[nfila].c = c; fila[nfila].k = k; fila[nfila].p = -1; fila[nfila].l = 0; nfila++; return 1; }
int luzDiaMuda(u8 *de, u8 *para) { int i, n = 0; for (i = 0; i < nfila; i++) if (fila[i].g == de) { fila[i].g = para; n++; } return n; } /* o pedaco mudou de lugar na memoria (streaming.c, junta) */
int luzDiaCancela(u8 *g) { int i, achou = 0; for (i = 0; i < nfila; i++) if (fila[i].g == g) { if (i == 0) fPronto = 0; memmove(&fila[i], &fila[i + 1], (nfila - i - 1) * sizeof *fila); nfila--; i--; achou = 1; } return achou; }
static int comeca(void) { /* prepara o pedaco da frente: sol, sentido dos triangulos e o cache de sombra */
    const ChunkI *I = fila[0].I; u8 *g = fila[0].g; int np = fila[0].np, p; u32 l; Parte *a = (Parte *)g; Lote *Lo = (Lote *)(a + np); float giro = 0, sy;
    if ((fS = sol(fL)) < .03f) return 0;
    fox = I->ix * T; foz = -I->iy * T; foy = I->y0; fsy = sy = I->b[4] - I->y0 > 254 ? 1.0f / 64 : 1.0f / 128;
    if (fila[0].k == 2) giro = 1; else for (p = 0; p < np; p++) { if (a[p].fl & 6) continue; for (l = a[p].ini; l < a[p].ini + a[p].n; l++) { Lote *o = &Lo[l]; s16 *v = (s16 *)(g + o->off); u32 t, tira = a[p].fl >> 15, nv = tira ? o->n - 2 : o->n - o->n % 3; int g_ = tira ? (v[3] >> 13 & 1) ^ (v[7] >> 13 & 1) : 1; /* o chao tem de olhar para cima */
        for (t = 0; t < nv && t < 120; t += tira ? 1 : 3) { s16 *A = v + t * 4, *B = A + 4, *C = B + 4; if (tira) { g_ ^= 1 ^ (C[3] >> 13 & 1); if (C[3]) continue; } float ax = (B[0] - A[0]) * (1 / 512.0f), ay = (B[1] - A[1]) * sy, az = (B[2] - A[2]) * (1 / 512.0f), bx = (C[0] - A[0]) * (1 / 512.0f), by = (C[1] - A[1]) * sy, bz = (C[2] - A[2]) * (1 / 512.0f), nx = ay * bz - az * by, ny = az * bx - ax * bz, nz = ax * by - ay * bx, m = nx * nx + ny * ny + nz * nz;
            if (m > 1e-6f && ny * ny > .8f * m) giro += (ny > 0) == g_ ? sqrtf(m) : -sqrtf(m); } } }
    { int paradaAberta(int, float *, float *, float *); float x_, y_, z_; fEst = 0; for (p = 0; p < 28 && !fEst; p++) if (paradaAberta(p, &x_, &y_, &z_) && fabsf(x_ - fox - T / 2) < 40 + T / 2 && fabsf(z_ - foz - T / 2) < 40 + T) { fEst = 1; estX = x_; estY = y_; estZ = z_; } } /* estacao de trem ao ar livre */
    fVira = giro < 0; sL_ = fL; sg0 = (int)((fox + 16 - X0) / CEL) - LS / 2; sz0 = (int)((foz + 16 - Z0) / CEL) - LS / 2; { int i_; for (i_ = 0; i_ < LS * LS; i_++) somb_[i_] = -2e9f; }
    return 1;
}
/* tira: as faces de uma tira sao do mesmo plano; cada vertice e iluminado uma vez, pela primeira face que o usa. g_: sentido da face (tools/tristrips.cs) */
static void lote(const Lote *o, u8 *g, int tira) {
    u32 nv = tira ? o->n - 2 : o->n - o->n % 3, t, j, feito = 0; int g_ = 1; s16 *v = (s16 *)(g + o->off); u16 *c = (u16 *)(g + o->off + ((o->n * 8 + 15) & ~15) + ((o->n * 4 + 15) & ~15)); const float *L = fL, s = fS, sy = fsy;
    if (tira) g_ = (v[3] >> 13 & 1) ^ (v[7] >> 13 & 1);
    for (t = 0; t < nv; t += tira ? 1 : 3) {
        s16 *A = v + t * 4, *B = A + 4, *C = B + 4; if (tira) { g_ ^= 1 ^ (C[3] >> 13 & 1); if (C[3] && C[3] != 6144) continue; } float ax = (B[0] - A[0]) * (1 / 512.0f), ay = (B[1] - A[1]) * sy, az = (B[2] - A[2]) * (1 / 512.0f), bx = (C[0] - A[0]) * (1 / 512.0f), by = (C[1] - A[1]) * sy, bz = (C[2] - A[2]) * (1 / 512.0f);
        float nx = ay * bz - az * by, ny = az * bx - ax * bz, nz = ax * by - ay * bx, m = sqrtf(nx * nx + ny * ny + nz * nz), ndl, im;
        if (m < 1e-6f) continue; im = (fVira == g_ ? -1 : 1) / m; nx *= im; ny *= im; nz *= im; ndl = nx * L[0] + ny * L[1] + nz * L[2];
        for (j = 0; j < 3; j++) { if (tira) { if (t + j < feito) continue; feito = t + j + 1; }
            s16 *V = v + (t + j) * 4; float lit = ndl > 0 ? ndl : 0; int f, fb, r, gg, b; u16 q = c[t + j];
            if (lit > .02f) { float x = fox + V[0] * (1 / 512.0f), y = foy + V[1] * sy, z = foz + V[2] * (1 / 512.0f); if (!veSol2(x + nx * .8f, y + ny * .8f + .3f, z + nz * .8f)) { lit = 0; luzDiaConta[0]++; } else luzDiaConta[1]++; }
            lit *= 1.15f; if (lit > 1) lit = 1;
            f = (int)(256 * (1 - s * .36f * (1 - lit) + s * .06f * lit)); fb = f + ((256 - f) * 38 >> 8); /* a sombra fica um pouco azul (o ceu) */
            r = ((q & 31) * f + 128) >> 8; gg = ((q >> 5 & 31) * f + 128) >> 8; b = ((q >> 10 & 31) * fb + 128) >> 8;
            if (fEst) { /* a plataforma coberta vinha quase preta de dia: as cores escuras sobem (a claridade que entra pelos lados e as lampadas da cobertura) */
                float y = foy + V[1] * sy - estY; int mx = r > gg ? r : gg; if (b > mx) mx = b;
                if (mx < 12 && y > -1.8f && y < 9) { float x = fox + V[0] * (1 / 512.0f) - estX, z = foz + V[2] * (1 / 512.0f) - estZ; if (x * x + z * z < 48 * 48) { int q_ = q & 31, g_ = q >> 5 & 31, b_ = q >> 10 & 31, m0 = q_ > g_ ? q_ : g_; if (b_ > m0) m0 = b_; if (m0 < 1) { q_ = g_ = b_ = m0 = 1; } { int al = mx + (12 - mx) * 3 / 4; r = (q_ * al + m0 / 2) / m0; gg = (g_ * al + m0 / 2) / m0; b = (b_ * al + m0 / 2) / m0; } } } }
            c[t + j] = (q & 0x8000) | (r > 31 ? 31 : r) | (gg > 31 ? 31 : gg) << 5 | (b > 31 ? 31 : b) << 10;
        }
    }
}
static u32 limOc; int luzDiaFalta(void) { return nfila; }
void luzDiaAnda(void); void luzDiaOcioso(void) { limOc = 294912; luzDiaAnda(); limOc = 0; } /* ~1 ms no tempo parado antes do vblank */
void luzDiaAnda(void) { /* chamado a cada quadro: ~2 ms de luz */
    int cargaAtiva(void), mapaFolgado(void); u32 t0_ = ciclos(), lim = 294912 * (cargaAtiva() ? 12 : mapaFolgado() ? 2 : 1); if (limOc) lim = limOc; /* na tela de carregamento a luz anda mais depressa */
    while (nfila && ciclos() - t0_ < lim) {
        if (!fPronto && nfila > 1) { int i_, m_ = 0; for (i_ = 1; i_ < nfila; i_++) if (ch[fila[i_].c].dist < ch[fila[m_].c].dist) m_ = i_; if (m_) { __typeof__(fila[0]) t_ = fila[0]; fila[0] = fila[m_]; fila[m_] = t_; } } /* o pedaco mais perto da camera primeiro */
        Parte *a = (Parte *)fila[0].g; Lote *Lo = (Lote *)(a + fila[0].np);
        if (!fPronto) { if (!comeca()) { int c_ = fila[0].c, k_ = fila[0].k; luzDiaCancela(fila[0].g); luzPronta(c_, k_); continue; } fPronto = 1; fila[0].p = 0; fila[0].l = a[0].ini; }
        while (fila[0].p < fila[0].np && (a[fila[0].p].fl & 6 || (fila[0].k == 2 && !(a[fila[0].p].fl & 512)) /* EXTRA: so as paredes novas da rua */ || fila[0].l >= a[fila[0].p].ini + a[fila[0].p].n)) { fila[0].p++; if (fila[0].p < fila[0].np) fila[0].l = a[fila[0].p].ini; }
        if (fila[0].p >= fila[0].np) { int c_ = fila[0].c, k_ = fila[0].k; fPronto = 0; memmove(&fila[0], &fila[1], (nfila - 1) * sizeof *fila); nfila--; luzPronta(c_, k_); continue; }
        lote(&Lo[fila[0].l++], fila[0].g, a[fila[0].p].fl >> 15);
    }
    { u32 d_ = ciclos() - t0_; luzDiaSoma += d_; if (d_ > luzDiaMax) luzDiaMax = d_; }
}

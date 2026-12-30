#include <stdio.h>
/* chao, paredes e objetos de rua. A colisao vem do COLIS.DAT, separada da malha visual e lida antes dela;
   dentro das salas usa a propria malha da sala, e por isso o jogador tem la os mesmos movimentos da rua. */
#include "../character/model.h"
#define RAIO .28f
typedef struct { s16 x, z; float y; u8 nv, nt, cls, _; u16 pxz, py; } Bloco;
typedef struct { s16 x, z; float y; u8 h, hx, hz, r, tipo; s8 dx, dz; u8 _; } Obj;
static float EXC[32][6]; static int temEXC; /* r85: caixas dos objetos extras ja derrubados */
typedef struct { u16 nb, no; Bloco b[]; } Col;
u8 **col; u8 *colEst; /* por chunk: 1 pedido, 2 pronto. Depois do arquivo, um bit por objeto ja derrubado */
static u32 *colIdx; int semObjetos; /* o carro trata os objetos por conta propria */
/* grades e cercas (GRADES.DAT, tools/railings.py): hastes finas que o COLIS nao tem; pilares de 25 cm a cada 0,5 m, so para quem anda a pe */
static u8 *buD; static s32 *buI; static u8 *grD; static s32 *grI; static int grN_;
static void gradesMapa(void) { int k; u32 n; if (grI || !grD) return; grI = malloc(nch * 4); if (!grI) { grD = 0; return; } memset(grI, 0xff, nch * 4); n = *(u32 *)grD; for (k = 0; k < (int)n; k++) { s16 *r = (s16 *)(grD + 4 + 16 * k); int c = chunkEm(r[0], r[1]); if (c >= 0) grI[c] = k; } grN_ = n; }
extern int ultC, ultB; extern float ultT[9]; int gradeCarro; float gradeCx, gradeCz; /* carro testando: o meio dele diz de que lado da grade ele esta (rapido, o para-choque ja passou da linha) */
/* alambrado derrubado pelo carro: o trecho aberto. Vale ate o trecho ficar longe */
#define NRASGO 32
static struct { float x0, z0, x1, z1, y0, y1; int vale; } RG[NRASGO]; static int nRG, temRG;
static int noRasgo(float x, float y, float z, float folga) { int i; if (temRG) for (i = 0; i < NRASGO; i++) { if (!RG[i].vale || y > RG[i].y1 || y < RG[i].y0 - 1.5f) continue; float ux = RG[i].x1 - RG[i].x0, uz = RG[i].z1 - RG[i].z0, l = sqrtf(ux * ux + uz * uz) + 1e-4f, t = ((x - RG[i].x0) * ux + (z - RG[i].z0) * uz) / l, d = ((x - RG[i].x0) * -uz + (z - RG[i].z0) * ux) / l; if (t > -folga && t < l + folga && fabsf(d) < .45f) return i + 1; } return 0; }
static void grades(int c, float *x, float y, float *z) { /* segmentos de cerca: empurra para fora da linha (raio do corpo + 12 cm) */
    if (!grI) gradesMapa(); if (!grI || grI[c] < 0) return;
    const u8 *r = grD + 4 + 16 * grI[c]; float gy = *(const float *)(r + 4) - 20; u32 ini = *(const u32 *)(r + 8), n = *(const u32 *)(r + 12), i; const u8 *e = grD + 4 + 16 * grN_ + ini * 8;
    float ox = ci[c].ix * T, oz = -ci[c].iy * T - T, rr = .12f + RAIO; int X_ = (int)((*x - ox) * 8), Z_ = (int)((*z - oz) * 8);
    for (i = 0; i < n; i++, e += 8) {
        if ((e[0] > X_ + 28 && e[2] > X_ + 28) || (e[0] < X_ - 28 && e[2] < X_ - 28) || (e[1] > Z_ + 28 && e[3] > Z_ + 28) || (e[1] < Z_ - 28 && e[3] < Z_ - 28)) continue; /* r79: a mais de 3,5 m: sai em inteiros, sem as contas (os guarda-corpos novos dobraram a lista de alguns pedacos) */
        float ax = ox + e[0] * .125f, az = oz + e[1] * .125f, bx = ox + e[2] * .125f, bz = oz + e[3] * .125f, y0_ = gy + (e[6] | e[7] ? e[6] | e[7] << 8 : e[4]) * .1f, y1_ = y0_ + e[5] * .05f; if (y0_ > y + 1.84f || y1_ < y + .25f) continue; /* topo a partir de 25 cm acima do pe ja barra (cerca em chao mais baixo) */
        if (gradeCarro && e[5] < 11) continue; /* barra de menos de 55 cm: o carro passa por cima */
        float ux = bx - ax, uz = bz - az, l2 = ux * ux + uz * uz, t = l2 > 1e-6f ? ((*x - ax) * ux + (*z - az) * uz) / l2 : 0; if (t < 0) t = 0; if (t > 1) t = 1;
        if (gradeCarro && l2 > 1e-4f) { float s0 = (ux * (gradeCz - az) - uz * (gradeCx - ax)), s1 = (ux * (*z - az) - uz * (*x - ax));
            if (s0 * s1 < 0) { float w = s0 / (s0 - s1), ix_ = gradeCx + (*x - gradeCx) * w, iz_ = gradeCz + (*z - gradeCz) * w, ti = ((ix_ - ax) * ux + (iz_ - az) * uz) / l2, l = sqrtf(l2), k = (fabsf(s1) / l + rr) * (s0 > 0 ? 1 : -1);
                if (ti >= 0 && ti <= 1) { if (e[4] == 1 && (e[6] | e[7]) && noRasgo(ix_, y, iz_, .5f)) continue; if (fabsf(k) < 1.8f) { *x += -uz / l * k; *z += ux / l * k; ultC = c; ultB = 9999; memset(ultT, 0, sizeof ultT); } continue; } } }
        float qx = ax + ux * t, qz = az + uz * t, dx = *x - qx, dz = *z - qz, d2 = dx * dx + dz * dz; if (d2 >= rr * rr) continue; if (e[4] == 1 && (e[6] | e[7]) && noRasgo(qx, y, qz, .1f)) continue;
        if (gradeCarro) { ultC = c; ultB = 9999; memset(ultT, 0, sizeof ultT); } if (d2 > 1e-6f) { float d = sqrtf(d2), k = (rr - d) / d; *x += dx * k; *z += dz * k; } else { *x += -uz * rr; *z += ux * rr; }
    }
}
static u32 *pilD; int colisaoInicia(int n) { pilD = leTudo("PILHAS.DAT"); grD = leTudo("GRADES.DAT"); buD = leTudo("BUEIROS.DAT"); colIdx = leTudo("COLIS.IDX"); col = calloc(n, 4); colEst = calloc(n, 1); return colIdx != 0; }
void colisaoOnde(int c, u32 *ini, u32 *tam) { *ini = colIdx ? colIdx[c * 2] : 0; *tam = colIdx ? colIdx[c * 2 + 1] : 0; }
static inline Obj *objs(int c) { u32 t = colIdx[c * 2 + 1]; return (Obj *)(col[c] + t) - ((Col *)col[c])->no; }
static inline u8 *caidos(int c) { return col[c] + colIdx[c * 2 + 1]; }
typedef struct { float x, y, z; } V3;
static inline V3 sub3(V3 a, V3 b) { return (V3){a.x - b.x, a.y - b.y, a.z - b.z}; }
static inline float dot3(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline V3 lin(V3 a, V3 b, float t) { return (V3){a.x + b.x * t, a.y + b.y * t, a.z + b.z * t}; }
static V3 maisPerto(V3 p, V3 a, V3 b, V3 c) {
    V3 ab = sub3(b, a), ac = sub3(c, a), ap = sub3(p, a);
    float d1 = dot3(ab, ap), d2 = dot3(ac, ap); if (d1 <= 0 && d2 <= 0) return a;
    V3 bp = sub3(p, b); float d3 = dot3(ab, bp), d4 = dot3(ac, bp); if (d3 >= 0 && d4 <= d3) return b;
    float vc = d1 * d4 - d3 * d2; if (vc <= 0 && d1 >= 0 && d3 <= 0) return lin(a, ab, d1 / (d1 - d3));
    V3 cp = sub3(p, c); float d5 = dot3(ab, cp), d6 = dot3(ac, cp); if (d6 >= 0 && d5 <= d6) return c;
    float vb = d5 * d2 - d1 * d6; if (vb <= 0 && d2 >= 0 && d6 <= 0) return lin(a, ac, d2 / (d2 - d6));
    float va = d3 * d6 - d5 * d4; if (va <= 0 && d4 - d3 >= 0 && d5 - d6 >= 0) return lin(b, sub3(c, b), (d4 - d3) / ((d4 - d3) + (d5 - d6)));
    float den = 1 / (va + vb + vc); return lin(lin(a, ab, vb * den), ac, vc * den);
}
/* altura do triangulo em (x, z), com folga de 4 cm nas bordas: cobre as lascas que o conversor tirou */
static inline int dentroTri(const V3 *t, float x, float z, float *y) {
    const V3 *A = t, *B = t + 1, *C = t + 2; float d = (B->z - C->z) * (A->x - C->x) + (C->x - B->x) * (A->z - C->z); if (fabsf(d) < 1e-4f) return 0;
    float i = 1 / d, u = ((B->z - C->z) * (x - C->x) + (C->x - B->x) * (z - C->z)) * i, w = ((C->z - A->z) * (x - C->x) + (A->x - C->x) * (z - C->z)) * i, k = 1 - u - w;
    if (u < 0 || w < 0 || k < 0) {
        float l = fabsf(A->x - B->x) + fabsf(B->x - C->x) + fabsf(C->x - A->x) + fabsf(A->z - B->z) + fabsf(B->z - C->z) + fabsf(C->z - A->z), e = .02f * l * fabsf(i); if (e > .3f) e = .3f;
        if (u < -e || w < -e || k < -e) return 0;
    }
    *y = u * A->y + w * B->y + k * C->y; return 1;
}
#define ABRE(v_, p_) (V3){ox + b->x * (1 / 256.0f) + ((v_)[p_] & 1023) * sx, b->y + ((v_)[p_] >> 10 & 4095) * sy, oz + b->z * (1 / 256.0f) + ((v_)[p_] >> 22) * sx}
static inline u8 *depois(const Bloco *b, u8 *d) { return d + (((b->nv + 1) * 4 + b->nt * 3 + 3) & ~3); }
/* ---- sala: lotes da malha */
static u8 *sBase; static int sNp; static float sY0;
void salaColisao(u8 *base, int np, float y0) { sBase = base; sNp = np; sY0 = y0; }
static float chaoSala(float x, float z, float teto) {
    float melhor = -1e9, y, lx = x * 512, lz = z * 512; int k; u32 l, s; Parte *a = (Parte *)sBase; Lote *lt = (Lote *)(a + sNp); if (!sBase) return melhor;
    for (k = 0; k < sNp; k++) for (l = a[k].ini; l < a[k].ini + a[k].n; l++) {
        Lote *o = &lt[l]; if (fabsf(lx - o->c[0]) > o->m[0] + 20 || fabsf(lz - o->c[2]) > o->m[2] + 20 || sY0 + (o->c[1] - o->m[1]) / 128 > teto) continue;
        s16 *v = (s16 *)(sBase + o->off);
        for (s = 0; s + 2 < o->n; s += 3, v += 12) {
            if ((v[0] < lx - 21 && v[4] < lx - 21 && v[8] < lx - 21) || (v[0] > lx + 21 && v[4] > lx + 21 && v[8] > lx + 21) || (v[2] < lz - 21 && v[6] < lz - 21 && v[10] < lz - 21) || (v[2] > lz + 21 && v[6] > lz + 21 && v[10] > lz + 21)) continue;
            V3 t[3]; int j; for (j = 0; j < 3; j++) t[j] = (V3){v[j * 4] / 512.0f, sY0 + v[j * 4 + 1] / 128.0f, v[j * 4 + 2] / 512.0f};
            if (dentroTri(t, x, z, &y) && y < teto && y > melhor) melhor = y;
        }
    }
    return melhor;
}
/* superficie mais baixa acima de y: o teto da sala, para a camera e para o pulo */
float tetoSala(float x, float z, float y) {
    float menor = 1e9, h, lx = x * 512, lz = z * 512; int k; u32 l, s; Parte *a = (Parte *)sBase; Lote *lt = (Lote *)(a + sNp); if (!interior || !sBase) return menor;
    for (k = 0; k < sNp; k++) for (l = a[k].ini; l < a[k].ini + a[k].n; l++) {
        Lote *o = &lt[l]; if (fabsf(lx - o->c[0]) > o->m[0] || fabsf(lz - o->c[2]) > o->m[2] || sY0 + (o->c[1] + o->m[1]) / 128 < y) continue;
        s16 *v = (s16 *)(sBase + o->off); for (s = 0; s + 2 < o->n; s += 3, v += 12) { V3 t[3]; int j; for (j = 0; j < 3; j++) t[j] = (V3){v[j * 4] / 512.0f, sY0 + v[j * 4 + 1] / 128.0f, v[j * 4 + 2] / 512.0f}; if (dentroTri(t, x, z, &h) && h > y && h < menor) menor = h; }
    }
    return menor;
}
/* confere um bloco de chao recem-lido: no PS2 de verdade um erro de leitura do DVD pode entregar lixo, e andar por ele saia da memoria (tela de erro em chaoNo) */
int colValida(const u8 *d, u32 tam) { const Col *q = (const Col *)d; const u8 *p, *fim = d + tam; u32 i; if (tam < 4 || 4 + (u32)q->nb * sizeof(Bloco) > tam) return 0; p = (const u8 *)(q->b + q->nb); for (i = 0; i < q->nb; i++) { p = depois(&q->b[i], (u8 *)p); if (p > fim) return 0; } return 1; }
static float chaoNo(int c, float x, float z, float teto, float melhor);
/* o chao de um ponto pode estar na colisao do chunk vizinho (a pista cruza a divisa): sem isso a beirada virava parede invisivel na divisa */
/* trilhos dos elevados: entre os dormentes a colisao do mapa e furada e quem pisava ali caia ate a rua. Perto de uma estacao, buraco com trilho dos dois lados vale como trilho */
static float chaoMapa(float x, float z, float teto);
static float bueiro(float x, float z, float teto);
float chao(float x, float z, float teto) {
    if (interior) return chaoSala(x, z, teto);
    float m = chaoMapa(x, z, teto), h; int k; float vaoEstacao(float, float); if (m < teto - .3f && (h = bueiro(x, z, teto)) > m) m = h; /* piso de grelha: passarela, cais, ponte, respiro; vale para todo mundo */ if (teto < 12) return m; h = vaoEstacao(x, z);
    if (h > 0 && m < h - 1.6f && teto > h - 1.4f) { static const float E_[4][2] = {{1, 0}, {0, 1}, {.71f, .71f}, {.71f, -.71f}}; float d; for (d = .6f; d < 2; d += .6f) for (k = 0; k < 4; k++) { float a = chaoMapa(x + E_[k][0] * d, z + E_[k][1] * d, teto), b = a > h - 1.6f ? chaoMapa(x - E_[k][0] * d, z - E_[k][1] * d, teto) : -1e9f; if (a > h - 1.6f && b > h - 1.6f && fabsf(a - b) < .5f) return (a + b) * .5f; } }
    return m;
}
/* r82: ate onde os blocos de cada pedaco de fato chegam (com a folga de 5 cm de chaoNo). Perto da divisa a consulta varria os 8 vizinhos inteiros; quase nenhum chega ate o ponto */
static struct { const u8 *d; int c; float x0, x1, z0, z1; } alcance[256];
static int alcanca(int c, float x, float z) {
    __typeof__(alcance[0]) *a = &alcance[c & 255]; if (a->d != col[c] || a->c != c) { const Col *q = (const Col *)col[c]; int i; a->d = col[c]; a->c = c; a->x0 = a->z0 = 1e9f; a->x1 = a->z1 = -1e9f; float ox = ci[c].ix * T, oz = -ci[c].iy * T;
        for (i = 0; i < q->nb; i++) { const Bloco *b = &q->b[i]; float L = 1023 * (b->pxz * (1 / 4096.0f)) + .07f, bx = ox + b->x * (1 / 256.0f), bz = oz + b->z * (1 / 256.0f); if (b->cls == 2) continue; if (bx - .07f < a->x0) a->x0 = bx - .07f; if (bz - .07f < a->z0) a->z0 = bz - .07f; if (bx + L > a->x1) a->x1 = bx + L; if (bz + L > a->z1) a->z1 = bz + L; } }
    return x >= a->x0 && x <= a->x1 && z >= a->z0 && z <= a->z1; }
#ifdef PROVA
int provaN, provaErro, provaNo, provaNoV; static float chaoMapaV(float x, float z, float teto) { int ix = (int)floorf(x / T), iy = (int)floorf(-z / T), c = chunkEm(ix, iy), a, b; float m = -1e9f, fx, fz; if (!colEst) return m;
    if (c >= 0 && colEst[c] == 2) m = chaoNo(c, x, z, teto, m); fx = x - ix * T; fz = -z - iy * T; if (m > -1e8f && fx > 8 && fx < T - 8 && fz > 8 && fz < T - 8) return m;
    for (b = -1; b <= 1; b++) for (a = -1; a <= 1; a++) { int n; if (!a && !b) continue; n = chunkEm(ix + a, iy + b); if (n >= 0 && colEst[n] == 2) { provaNoV++; m = chaoNo(n, x, z, teto, m); } } return m; }
static float chaoMapaN(float x, float z, float teto);
static float chaoMapa(float x, float z, float teto) { float a = chaoMapaV(x, z, teto), b = chaoMapaN(x, z, teto); provaN++; if (memcmp(&a, &b, 4)) provaErro++; return b; }
#define chaoMapa chaoMapaN
#define PROVA_(x) x
#else
#define PROVA_(x)
#endif
static float chaoMapa(float x, float z, float teto) {
    int ix = (int)floorf(x / T), iy = (int)floorf(-z / T), c = chunkEm(ix, iy), a, b; float m = -1e9f, fx, fz; if (!colEst) return m;
    if (c >= 0 && colEst[c] == 2) m = chaoNo(c, x, z, teto, m);
    fx = x - ix * T; fz = -z - iy * T;
    if (m > -1e8f && fx > 8 && fx < T - 8 && fz > 8 && fz < T - 8) return m;
    for (b = -1; b <= 1; b++) for (a = -1; a <= 1; a++) { int n; if (!a && !b) continue; n = chunkEm(ix + a, iy + b); if (n >= 0 && colEst[n] == 2 && alcanca(n, x, z)) { PROVA_(provaNo++;) m = chaoNo(n, x, z, teto, m); } }
    return m;
}
#undef chaoMapa
/* chao para andar: na divisa de dois chunks a colisao de cada lado foi gravada com precisao de centimetros e sobra uma fresta fina sem chao;
   o passo que caia nela era recusado sempre no mesmo ponto (parede invisivel na divisa). Sem chao no ponto exato, procura a ate 20 cm em volta */
/* grades de chao (BUEIROS.DAT, tools/manholes.py): respiro do metro e grelha, desenho vazado que o COLIS nao conta como chao */
static u64 *buM; /* por pedaco, casas de 4 m que tem grelha: quase toda consulta termina aqui */
static float bueiro(float x, float z, float teto) {
    int c, k; float m = -1e9f; const u8 *r, *e; if (!buD) return m; if (!buI) { u32 n = *(u32 *)buD; buI = malloc(nch * 4); if (!buI) { buD = 0; return m; } memset(buI, 0xff, nch * 4); for (k = 0; k < (int)n; k++) { s16 *q = (s16 *)(buD + 4 + 12 * k); c = chunkEm(q[0], q[1]); if (c >= 0) buI[c] = k; }
        if ((buM = malloc(n * 8))) for (k = 0; k < (int)n; k++) { const u8 *q = buD + 4 + 12 * k, *t = buD + 4 + 12 * n + 20 * *(const u32 *)(q + 4); int j = *(const u32 *)(q + 8), a, b, i; buM[k] = 0; for (; j > 0; j--, t += 20) { const s16 *p = (const s16 *)t; int v[4] = {99999, 99999, -99999, -99999}; for (i = 0; i < 6; i++) { if (p[i] < v[i & 1]) v[i & 1] = p[i]; if (p[i] > v[2 + (i & 1)]) v[2 + (i & 1)] = p[i]; }
            for (i = 0; i < 4; i++) { v[i] = (v[i] + (i > 1 ? 80 : -80)) >> 10; if (i & 1) v[i] += 8; if (v[i] < 0) v[i] = 0; if (v[i] > 7) v[i] = 7; } for (b = v[1]; b <= v[3]; b++) for (a = v[0]; a <= v[2]; a++) buM[k] |= 1ull << (b * 8 + a); } } }
    c = chunkEm((int)floorf(x / T), (int)floorf(-z / T)); if (c < 0 || buI[c] < 0) return m; r = buD + 4 + 12 * buI[c]; e = buD + 4 + 12 * *(u32 *)buD + 20 * *(const u32 *)(r + 4); x -= ci[c].ix * T; z += ci[c].iy * T; if (buM) { int a = (int)(x / 4), b = (int)(z / 4 + 8); a = a < 0 ? 0 : a > 7 ? 7 : a; b = b < 0 ? 0 : b > 7 ? 7 : b; if (!(buM[buI[c]] >> (b * 8 + a) & 1)) return m; }
    int X_ = (int)(x * 256), Z_ = (int)(z * 256);
    for (k = *(const u32 *)(r + 8); k > 0; k--, e += 20) { const s16 *p = (const s16 *)e; if ((p[0] < X_ - 40 && p[2] < X_ - 40 && p[4] < X_ - 40) || (p[0] > X_ + 40 && p[2] > X_ + 40 && p[4] > X_ + 40) || (p[1] < Z_ - 40 && p[3] < Z_ - 40 && p[5] < Z_ - 40) || (p[1] > Z_ + 40 && p[3] > Z_ + 40 && p[5] > Z_ + 40)) continue; float ax = p[0] / 256.0f, az = p[1] / 256.0f, bx = p[2] / 256.0f - ax, bz = p[3] / 256.0f - az, dx = p[4] / 256.0f - ax, dz = p[5] / 256.0f - az, D = bx * dz - dx * bz, u, w, y; if (fabsf(D) < 1e-6f) continue;
        u = ((x - ax) * dz - dx * (z - az)) / D; w = (bx * (z - az) - (x - ax) * bz) / D; if (u < -.05f || w < -.05f || u + w > 1.05f) continue; y = *(const float *)(e + 12) + (e[16] + (e[17] - e[16]) * u + (e[18] - e[16]) * w) * .01f; if (y < teto && y > m) m = y; }
    return m;
}
int semRuaChao; /* buscas com milhares de pontos (achaEscada): so o chao de verdade, sem consultar a malha das ruas a cada buraco */
float chaoPasso(float x, float z, float teto) {
    static const float D[8][2] = {{.08f, 0}, {-.08f, 0}, {0, .08f}, {0, -.08f}, {.2f, 0}, {-.2f, 0}, {0, .2f}, {0, -.2f}}; float m = chao(x, z, teto), g; int k;
    if (!interior && m < teto - .3f && (g = bueiro(x, z, teto)) > m) return g; /* grade de chao com poco, tunel ou laje embaixo: pisa na grade, nao no fundo (antes so valia sem chao nenhum e o Niko afundava) */
    if (m > -1e8f) return m; for (k = 0; k < 8; k++) if ((g = chao(x + D[k][0], z + D[k][1], teto)) > m) m = g; if (m > -1e8f || interior) return m; if ((g = bueiro(x, z, teto)) > -1e8f) return g;
    { /* grade de esgoto e de ventilacao na calcada: o desenho e uma textura vazada, sem chao na colisao. Buraco pequeno com chao na mesma altura dos dois lados vale como chao */
      static const float E_[4][2] = {{.9f, 0}, {0, .9f}, {.64f, .64f}, {.64f, -.64f}}; for (k = 0; k < 4; k++) { float a = chao(x + E_[k][0], z + E_[k][1], teto), b = chao(x - E_[k][0], z - E_[k][1], teto); if (a > -1e8f && b > -1e8f && fabsf(a - b) < .25f) return (a + b) * .5f; } }
    { /* a colisao do GTA IV tem buracos em alguns trechos de rua (chao que veio junto de um predio que nao entrou na conversao, como perto do hospital de Schottler):
         sem chao nenhum, vale a altura da rua do transito, se estiver na altura de quem anda (senao continua sendo beirada de verdade) */
      if (semRuaChao) return m; extern float alturaRuaPerto(float, float, float, float); float r = alturaRuaPerto(x, z, teto - .6f, 10); if (r > -1e8f && r < teto && r > teto - 2.2f) return r; }
    return m; }
/* a colisao de tudo em volta do ponto (ate 8 m, os chunks vizinhos) ja chegou? Sem isso, "sem chao" pode ser so o vizinho ainda vindo do disco */
int chaoTodoPronto(float x, float z) { int a, b; for (b = -1; b <= 1; b++) for (a = -1; a <= 1; a++) { int c = chunkEm((int)floorf((x + a * 8) / T), (int)floorf((-z + b * 8) / T)); if (c >= 0 && colEst[c] != 2) return 0; } return 1; }
static float chaoNo(int c, float x, float z, float teto, float melhor) {
    float y; int i, k;
    Col *q = (Col *)col[c]; u8 *d = (u8 *)(q->b + q->nb); float ox = ci[c].ix * T, oz = -ci[c].iy * T;
    for (i = 0; i < q->nb; i++) {
        Bloco *b = &q->b[i]; u8 *d0 = d; d = depois(b, d); if (b->cls == 2 || b->y > teto) continue;
        float sx = b->pxz * (1 / 4096.0f), sy = b->py * (1 / 4096.0f), rx = x - ox - b->x * (1 / 256.0f), rz = z - oz - b->z * (1 / 256.0f), L = 1023 * sx + .05f; if (rx < -.05f || rz < -.05f || rx > L || rz > L) continue;
        if (b->y + 4095 * sy < melhor) continue;
        u32 *v = (u32 *)d0; u8 *t = d0 + (b->nv + 1) * 4; float is = 1 / sx; int X = (int)(rx * is), Z = (int)(rz * is), f = (int)(.04f * is) + 1;
        for (k = 0; k < b->nt; k++, t += 3) {
            int a0 = v[t[0]] & 1023, a1 = v[t[1]] & 1023, a2 = v[t[2]] & 1023; if ((a0 < X - f && a1 < X - f && a2 < X - f) || (a0 > X + f && a1 > X + f && a2 > X + f)) continue;
            a0 = v[t[0]] >> 22; a1 = v[t[1]] >> 22; a2 = v[t[2]] >> 22; if ((a0 < Z - f && a1 < Z - f && a2 < Z - f) || (a0 > Z + f && a1 > Z + f && a2 > Z + f)) continue;
            V3 w[3] = {ABRE(v, t[0]), ABRE(v, t[1]), ABRE(v, t[2])}; if (dentroTri(w, x, z, &y) && y < teto && y > melhor) melhor = y;
        }
    }
    return melhor;
}
/* superficie mais baixa acima de y, na rua (viaduto, tunel) */
float tetoRua(float x, float z, float y) {
    float menor = 1e9, h; int c = chunkEm((int)floorf(x / T), (int)floorf(-z / T)), i, k; if (c < 0 || !colEst || colEst[c] != 2) return menor;
    Col *q = (Col *)col[c]; u8 *d = (u8 *)(q->b + q->nb); float ox = ci[c].ix * T, oz = -ci[c].iy * T;
    for (i = 0; i < q->nb; i++) {
        Bloco *b = &q->b[i]; u8 *d0 = d; d = depois(b, d); float sx = b->pxz * (1 / 4096.0f), sy = b->py * (1 / 4096.0f), rx = x - ox - b->x * (1 / 256.0f), rz = z - oz - b->z * (1 / 256.0f), L = 1023 * sx; if (b->cls == 2 || b->y + 4095 * sy < y || b->y > menor || rx < 0 || rz < 0 || rx > L || rz > L) continue;
        u32 *v = (u32 *)d0; u8 *t = d0 + (b->nv + 1) * 4; for (k = 0; k < b->nt; k++, t += 3) { V3 w[3] = {ABRE(v, t[0]), ABRE(v, t[1]), ABRE(v, t[2])}; if (dentroTri(w, x, z, &h) && h > y && h < menor) menor = h; }
    }
    return menor;
}
/* empurra uma coluna de tres esferas para fora do triangulo */
static const float ALTURA[3] = {.75f, 1.15f, 1.55f};
static inline void empurra(const V3 *t, float *x, float y, float *z) {
    V3 e1 = sub3(t[1], t[0]), e2 = sub3(t[2], t[0]), n = {e1.y * e2.z - e1.z * e2.y, e1.z * e2.x - e1.x * e2.z, e1.x * e2.y - e1.y * e2.x}; int e;
    float nn = dot3(n, n); if (nn < 1e-10f || n.y * n.y > .36f * nn) return;
    for (e = 0; e < 3; e++) {
        V3 p = {*x, y + ALTURA[e], *z}, d = sub3(p, maisPerto(p, t[0], t[1], t[2])); float dd = dot3(d, d); if (dd >= RAIO * RAIO) continue;
        float h = sqrtf(d.x * d.x + d.z * d.z); if (h < 1e-4f) continue;
        float push = (RAIO - sqrtf(dd)) / h; *x += d.x * push; *z += d.z * push;
    }
}
static void paredesSala(float *x, float y, float *z) {
    int k, j; u32 l, s; Parte *a = (Parte *)sBase; Lote *lt = (Lote *)(a + sNp); float ly = (y - sY0) * 128; if (!sBase) return;
    for (k = 0; k < sNp; k++) for (l = a[k].ini; l < a[k].ini + a[k].n; l++) {
        Lote *o = &lt[l]; if (fabsf(*x * 512 - o->c[0]) > o->m[0] + 200 || fabsf(*z * 512 - o->c[2]) > o->m[2] + 200) continue;
        if (ly + 1.9f * 128 < o->c[1] - o->m[1] || ly + .47f * 128 > o->c[1] + o->m[1]) continue;
        s16 *q = (s16 *)(sBase + o->off); int X = (int)(*x * 512), Z = (int)(*z * 512), R = (int)(RAIO * 512) + 2, lo = (int)(ly + .39f * 128), hi = (int)(ly + 1.91f * 128);
        for (s = 0; s + 2 < o->n; s += 3, q += 12) {
            if ((q[0] < X - R && q[4] < X - R && q[8] < X - R) || (q[0] > X + R && q[4] > X + R && q[8] > X + R) || (q[2] < Z - R && q[6] < Z - R && q[10] < Z - R) || (q[2] > Z + R && q[6] > Z + R && q[10] > Z + R) || (q[1] < lo && q[5] < lo && q[9] < lo) || (q[1] > hi && q[5] > hi && q[9] > hi)) continue;
            V3 t[3]; for (j = 0; j < 3; j++) t[j] = (V3){q[j * 4] / 512.0f, sY0 + q[j * 4 + 1] / 128.0f, q[j * 4 + 2] / 512.0f}; empurra(t, x, y, z);
        }
    }
}
/* caixa que barra a passagem: o poste so pelo pe, o resto inteiro */
static int extraFora(const V3 *w);
static inline void caixaObj(const Obj *o, float ox, float oz, float *mx, float *mz, float *hx, float *hz) {
    *mx = ox + o->x * (1 / 256.0f); *mz = oz + o->z * (1 / 256.0f); if (!o->tipo) { *mx += o->dx * .04f; *mz += o->dz * .04f; *hx = *hz = o->r * .01f * .8f; } else { *hx = o->hx * .02f; *hz = o->hz * .02f; }
}
/* colisao sem nada desenhado no lugar, no meio de ruas (achada por tools/walls.py andando todas as faixas): parede invisivel. So as paredes saem; o chao fica */
static const u32 INV_P[] = {1690146u,1890947u,1890980u,1891475u,1891476u,1892938u,2013249u,2013761u,2124865u,2140240u,2222278u,2303037u,2303043u,2304064u,2304070u,2304555u,2390577u,2390581u,2390585u,2390587u,2391105u,2391115u,2563653u,2982533u,2982566u,3380834u,3583051u,3650592u,3733120u,3733122u,3821136u,4143145u,4225610u,4226121u,4308562u,4308575u,4308577u,4313168u,4313686u,4313687u,4313689u,4396107u,4396620u,4398148u,4398676u,4880960u,5091873u,5091874u,5091880u,5363876u,5449383u,5450853u,5450855u,5450860u,5451393u,5538339u,5538341u,5538890u,5538891u,5538892u,5538893u,5538899u,5538906u,5960258u,6050352u,6050355u,6131796u,6131797u,6131798u,6214230u,7297634u,7298118u,7368802u,7579220u,7704111u,7891025u,8014383u}, INV_O[] = {0};
static int invisivel(const u32 *l, int n, int c, int i) { u32 k = (u32)c << 9 | i; int a = 0, b = n - 1; while (a <= b) { int m = (a + b) / 2; if (l[m] == k) return 1; if (l[m] < k) a = m + 1; else b = m - 1; } return 0; }
/* a conversao do mapa deixou faces verticais exatamente sobre as divisas dos chunks (saias e cortes): ~0,8% das paredes. Elas viravam parede invisivel entre chunks */
static inline int naDivisa(const V3 *w, float ox, float oz) { const float e = .15f; float x1 = ox + T, z1 = oz - T;
    if (fabsf(w[0].x - ox) < e && fabsf(w[1].x - ox) < e && fabsf(w[2].x - ox) < e) return 1; if (fabsf(w[0].x - x1) < e && fabsf(w[1].x - x1) < e && fabsf(w[2].x - x1) < e) return 1;
    if (fabsf(w[0].z - oz) < e && fabsf(w[1].z - oz) < e && fabsf(w[2].z - oz) < e) return 1; if (fabsf(w[0].z - z1) < e && fabsf(w[1].z - z1) < e && fabsf(w[2].z - z1) < e) return 1; return 0; }
float paredeAltMin = 2; /* sem o detalhe na tela, parede mais baixa que isso nao segura (o carro usa 3,5 m: mureta, grade e base de pilar sem desenho nao seguram; parede de predio e mais alta) */
extern int ultC, ultB; extern float ultT[9]; int ultC = -9, ultB; float ultT[9]; /* registro: ultimo empurrao de verdade (sem filtro) */
int paredeFonteC = -1, paredeFonteB = -1; int paredeC = -1, paredeB = -1, paredeAnota; float paredeT[9]; /* registro: chunk e bloco da ultima parede que empurrou */
#ifdef PROVA
int provaP, provaPE, provaPErro; static int ordemV; /* 1: a busca na lista antes das contas, como na r81 */
#endif
void paredes_(float *x, float y, float *z);
void paredes(float *x, float y, float *z) { float x0 = *x, z0 = *z; int c0 = paredeC, b0 = paredeB; if (paredeAnota) paredeC = paredeB = -9;
#ifdef PROVA
    float vx_ = *x, vz_ = *z; ordemV = 1; paredes_(&vx_, y, &vz_); ordemV = 0;
#endif
    paredes_(x, y, z);
#ifdef PROVA
    provaP++; if (vx_ != x0 || vz_ != z0) provaPE++; if (memcmp(&vx_, x, 4) || memcmp(&vz_, z, 4)) provaPErro++;
#endif
    if (paredeAnota) { if ((x0 != *x || z0 != *z) && paredeC == -9) paredeC = -5; else if (x0 == *x && z0 == *z) { paredeC = c0; paredeB = b0; } } }
/* predios fechados sem sala por dentro (a parede da frente era da sala, que nao entra na conversao): a fachada fica, a porta nao abre.
   x, z do meio, direcao da calcada, meia profundidade ate a frente, meia largura, alturas */
static const float FECHADOS[][8] = {{1032.5f, 1059.2f, 0, -1, 3.4f, 8.5f, 12, 22}}; /* lanchonete de Hove Beach (ss_dinermilo01): o casco vazio ate a fachada; a porta da frente leva a sala de verdade (sala 14) */
static void fechados(float *x, float y, float *z) { int i; for (i = 0; i < (int)(sizeof FECHADOS / sizeof *FECHADOS); i++) { const float *f = FECHADOS[i]; if (y < f[6] || y > f[7]) continue;
    float dx = *x - f[0], dz = *z - f[1], a = dx * f[2] + dz * f[3], l = dx * -f[3] + dz * f[2], pa = f[4] + RAIO - fabsf(a), pl = f[5] + RAIO - fabsf(l); if (pa <= 0 || pl <= 0) continue;
    if (pa < pl) { float s = a < 0 ? -pa : pa; *x += f[2] * s; *z += f[3] * s; } else { float s = l < 0 ? -pl : pl; *x += -f[3] * s; *z += f[2] * s; } } }
/* hospitais: o predio e oco; um bloco logo atras da porta (a porta continua levando a sala de verdade) */
static void fechaHospitais(float *x, float y, float *z) { int portaN(void), portaInfo(int, float *, float *, float *, float *), i; extern int interior; if (interior) return;
    for (i = 0; i < portaN(); i++) { float dx_, dy_, dz_, f_, nx, nz; if (portaInfo(i, &dx_, &dy_, &dz_, &f_) != 6) continue; if ((dx_ - *x) * (dx_ - *x) + (dz_ - *z) * (dz_ - *z) > 30 * 30 || y < dy_ - 2 || y > dy_ + 8) continue;
        nx = sinf(f_); nz = cosf(f_); { float cx_ = dx_ - nx * 7.7f, cz_ = dz_ - nz * 7.7f, ddx = *x - cx_, ddz = *z - cz_, a = ddx * nx + ddz * nz, l = ddx * -nz + ddz * nx, pa = 6 + RAIO - fabsf(a), pl = 6 + RAIO - fabsf(l); if (pa <= 0 || pl <= 0) continue;
            if (pa < pl) { float s_ = a < 0 ? -pa : pa; *x += nx * s_; *z += nz * s_; } else { float s_ = l < 0 ? -pl : pl; *x += -nz * s_; *z += nx * s_; } } } }
/* portas abertas a forca: as faces de colisao com o meio dentro da caixa nao seguram (x, z do meio, meia largura em x e z, alturas) */
static const float FUROS[][6] = {{260.6f, -269.8f, .9f, 1.7f, 13.0f, 17.5f}}; /* saguao do predio do apartamento de Middle Park East (a entrada fechava; o elevador la dentro leva a sala 15) */
static int furoPerto(float x, float y, float z) { int i; for (i = 0; i < (int)(sizeof FUROS / sizeof *FUROS); i++) if (fabsf(x - FUROS[i][0]) < FUROS[i][2] + 2 && fabsf(z - FUROS[i][1]) < FUROS[i][3] + 2 && y > FUROS[i][4] - 2 && y < FUROS[i][5]) return i + 1; return 0; }
static int noFuro(int f, const V3 *w) { const float *F = FUROS[f - 1]; float mx = (w[0].x + w[1].x + w[2].x) * (1 / 3.0f), my = (w[0].y + w[1].y + w[2].y) * (1 / 3.0f), mz = (w[0].z + w[1].z + w[2].z) * (1 / 3.0f); return fabsf(mx - F[0]) < F[2] && fabsf(mz - F[1]) < F[3] && my > F[4] && my < F[5]; }
void paredes_(float *x, float y, float *z) {
    if (semColisao) return;
    if (interior) { paredesSala(x, y, z); return; }
    fechados(x, y, z); fechaHospitais(x, y, z); int furo = furoPerto(*x, y, *z), rasgo = temRG ? noRasgo(*x, y, *z, .3f) : 0; if (!rasgo && temRG) { /* encostando: a linha do trecho aberto a menos de 1 m */ int q_; for (q_ = 0; q_ < 4 && !rasgo; q_++) rasgo = noRasgo(*x + (q_ == 0 ? .7f : q_ == 1 ? -.7f : 0), y, *z + (q_ == 2 ? .7f : q_ == 3 ? -.7f : 0), .3f); }
    int ix, iy, i, k, ix1 = (int)floorf((*x + .6f) / T), iy1 = (int)floorf((-*z + .6f) / T), ix0 = (int)floorf((*x - .6f) / T), iy0 = (int)floorf((-*z - .6f) / T); if (!colEst) return;
    for (iy = iy0; iy <= iy1; iy++) for (ix = ix0; ix <= ix1; ix++) {
        int c = chunkEm(ix, iy); if (c < 0 || colEst[c] != 2) continue;
        Col *q = (Col *)col[c]; u8 *d = (u8 *)(q->b + q->nb); float ox = ci[c].ix * T, oz = -ci[c].iy * T; int semDet = !ch[c].ok[0], nadaV = semDet && !ch[c].ok[1] && paredeAltMin > 2.5f; /* detalhe do chunk ainda nao esta na tela; nadaV: nem a cidade de longe (so o chao simplificado): para o carro, nenhuma parede desse pedaco existe */
        for (i = 0; i < q->nb; i++) {
            Bloco *b = &q->b[i]; u8 *d0 = d; d = depois(b, d); if (!b->cls || nadaV) continue; PROVA_(if (ordemV && invisivel(INV_P, sizeof INV_P / 4, c, i)) continue;)
            float sx = b->pxz * (1 / 4096.0f), sy = b->py * (1 / 4096.0f), rx = *x - ox - b->x * (1 / 256.0f), rz = *z - oz - b->z * (1 / 256.0f), L = 1023 * sx + RAIO; if (rx < -RAIO || rz < -RAIO || rx > L || rz > L || b->y > y + 1.9f || b->y + 4095 * sy < y + .47f || invisivel(INV_P, sizeof INV_P / 4, c, i)) continue; /* a busca na lista so para o bloco que encosta */
            u32 *v = (u32 *)d0; u8 *t = d0 + (b->nv + 1) * 4; float is = 1 / sx, iv = 1 / sy; int X = (int)(rx * is), Z = (int)(rz * is), R = (int)(RAIO * is) + 1, lo = (int)((y + .46f - b->y) * iv), hi = (int)((y + 1.84f - b->y) * iv);
            for (k = 0; k < b->nt; k++, t += 3) {
                u32 v0 = v[t[0]], v1 = v[t[1]], v2 = v[t[2]]; int a0 = v0 & 1023, a1 = v1 & 1023, a2 = v2 & 1023; if ((a0 < X - R && a1 < X - R && a2 < X - R) || (a0 > X + R && a1 > X + R && a2 > X + R)) continue;
                a0 = v0 >> 22; a1 = v1 >> 22; a2 = v2 >> 22; if ((a0 < Z - R && a1 < Z - R && a2 < Z - R) || (a0 > Z + R && a1 > Z + R && a2 > Z + R)) continue;
                a0 = v0 >> 10 & 4095; a1 = v1 >> 10 & 4095; a2 = v2 >> 10 & 4095; if ((a0 < lo && a1 < lo && a2 < lo) || (a0 > hi && a1 > hi && a2 > hi)) continue;
                if (semDet) { int mx_ = a0 > a1 ? (a0 > a2 ? a0 : a2) : (a1 > a2 ? a1 : a2), mn_ = a0 < a1 ? (a0 < a2 ? a0 : a2) : (a1 < a2 ? a1 : a2); if ((mx_ - mn_) * sy < paredeAltMin) continue; } /* "nao bate no que nao ve": sem o detalhe na tela, mureta, grade e banco (parede baixa) nao seguram; predio (alto) segura sempre */
                V3 w[3] = {ABRE(v, t[0]), ABRE(v, t[1]), ABRE(v, t[2])};
                if (furo && noFuro(furo, w)) continue; /* porta aberta a forca */
                if (rasgo) { int q_, d_ = 0; float ux = RG[rasgo - 1].x1 - RG[rasgo - 1].x0, uz = RG[rasgo - 1].z1 - RG[rasgo - 1].z0, l_ = sqrtf(ux * ux + uz * uz) + 1e-4f; for (q_ = 0; q_ < 3; q_++) if (fabsf(((w[q_].x - RG[rasgo - 1].x0) * -uz + (w[q_].z - RG[rasgo - 1].z0) * ux) / l_) < .4f) d_++; if (d_ == 3) continue; } /* parede do alambrado derrubado */
                if (temEXC && extraFora(w)) continue;
                if (naDivisa(w, ox, oz)) continue; /* face colada na divisa do chunk: "saia" da conversao do mapa, nao parede de verdade (a parede invisivel entre chunks) */
                { float x_ = *x, z_ = *z; empurra(w, x, y, z); if (x_ != *x || z_ != *z) { int q_; ultC = c; ultB = i; for (q_ = 0; q_ < 3; q_++) { ultT[q_ * 3] = w[q_].x; ultT[q_ * 3 + 1] = w[q_].y; ultT[q_ * 3 + 2] = w[q_].z; } } if ((x_ != *x || z_ != *z) && paredeAnota) { paredeC = c; paredeB = i; paredeT[0] = w[0].x; paredeT[1] = w[0].y; paredeT[2] = w[0].z; paredeT[3] = w[1].x; paredeT[4] = w[1].y; paredeT[5] = w[1].z; paredeT[6] = w[2].x; paredeT[7] = w[2].y; paredeT[8] = w[2].z; } }
            }
        }
        if ((!semDet || (!gradeCarro && ch[c].ok[1])) && (paredeAltMin < 2.5f || gradeCarro) && grD) grades(c, x, y, z); /* grade e cerca: a pe, de moto e o carro do jogador, com o detalhe na tela */
        if (semObjetos || !q->no || semDet) continue; /* poste e lixeira sem o detalhe na tela estao invisiveis: nao seguram */
        Obj *o = objs(c); u8 *cai = caidos(c);
        for (i = 0; i < q->no; i++, o++) {
            PROVA_(if (ordemV && (cai[i >> 3] >> (i & 7) & 1 || invisivel(INV_O, sizeof INV_O / 4, c, i))) continue;)
            if (o->y > y + 1.6f || o->y + o->h * .05f < y + .42f || cai[i >> 3] >> (i & 7) & 1) continue;
            float mx, mz, hx, hz; caixaObj(o, ox, oz, &mx, &mz, &hx, &hz); float dx = *x - mx, dz = *z - mz, qx = dx < -hx ? -hx : dx > hx ? hx : dx, qz = dz < -hz ? -hz : dz > hz ? hz : dz, ex = dx - qx, ez = dz - qz, dd = ex * ex + ez * ez; if (dd >= RAIO * RAIO || invisivel(INV_O, sizeof INV_O / 4, c, i)) continue;
            ultC = c; ultB = 10000 + i; ultT[0] = mx; ultT[1] = o->y; ultT[2] = mz;
            if (paredeAnota) { paredeC = c; paredeB = 10000 + i; paredeT[0] = mx; paredeT[1] = o->y; paredeT[2] = mz; paredeT[3] = hx; paredeT[4] = o->h * .05f; paredeT[5] = hz; paredeT[6] = o->tipo; paredeT[7] = paredeT[8] = 0; } /* registro: objeto de rua */
            if (dd > 1e-6f) { float h = sqrtf(dd), p_ = (RAIO - h) / h; *x += ex * p_; *z += ez * p_; }
            else if (hx - fabsf(dx) < hz - fabsf(dz)) *x = mx + (dx < 0 ? -hx - RAIO : hx + RAIO); else *z = mz + (dz < 0 ? -hz - RAIO : hz + RAIO);
        }
    }
}
/* r87: raio exato (o, d unitario) contra os triangulos da colisao: chao, parede, telhado e objeto de rua, ou a malha da sala. Devolve a distancia (max se nada) e a normal.
   Antes a bala andava de meio em meio metro empurrando um corpo de 28 cm: parava em quina que ela nem encostava. Grade fina nao segura bala */
static float raioTri(const V3 *w, const float *o, const float *d, float best, float *n) {
    V3 e1 = sub3(w[1], w[0]), e2 = sub3(w[2], w[0]), D = {d[0], d[1], d[2]}, s = {o[0] - w[0].x, o[1] - w[0].y, o[2] - w[0].z}, h = {D.y * e2.z - D.z * e2.y, D.z * e2.x - D.x * e2.z, D.x * e2.y - D.y * e2.x}, q; float a = dot3(e1, h), u, v, t; if (fabsf(a) < 1e-7f) return best; a = 1 / a; u = dot3(s, h) * a; if (u < -.002f || u > 1.002f) return best;
    q = (V3){s.y * e1.z - s.z * e1.y, s.z * e1.x - s.x * e1.z, s.x * e1.y - s.y * e1.x}; v = dot3(D, q) * a; if (v < -.002f || u + v > 1.002f) return best; t = dot3(e2, q) * a; if (t < 0 || t >= best) return best;
    h = (V3){e1.y * e2.z - e1.z * e2.y, e1.z * e2.x - e1.x * e2.z, e1.x * e2.y - e1.y * e2.x}; a = 1 / (sqrtf(dot3(h, h)) + 1e-12f); if (dot3(h, D) > 0) a = -a; n[0] = h.x * a; n[1] = h.y * a; n[2] = h.z * a; return t; }
static int raioCaixa(const float *o, const float *d, const float *a, const float *b, float max) { float t0 = 0, t1 = max; int k; for (k = 0; k < 3; k++) { if (fabsf(d[k]) < 1e-6f) { if (o[k] < a[k] || o[k] > b[k]) return 0; continue; } float i = 1 / d[k], u = (a[k] - o[k]) * i, v = (b[k] - o[k]) * i; if (u > v) { float w = u; u = v; v = w; } if (u > t0) t0 = u; if (v < t1) t1 = v; if (t0 > t1) return 0; } return 1; }
float raioMapa(const float *o, const float *d, float max, float *n) {
    float best = max; int k, j, i, ix, iy; n[0] = n[2] = 0; n[1] = 1;
    if (interior) { u32 l, s; Parte *a = (Parte *)sBase; Lote *lt = (Lote *)(a + sNp); if (!sBase) return max;
        for (k = 0; k < sNp; k++) for (l = a[k].ini; l < a[k].ini + a[k].n; l++) { Lote *q = &lt[l]; float A[3] = {(q->c[0] - q->m[0]) / 512 - .02f, sY0 + (q->c[1] - q->m[1]) / 128 - .02f, (q->c[2] - q->m[2]) / 512 - .02f}, B[3] = {(q->c[0] + q->m[0]) / 512 + .02f, sY0 + (q->c[1] + q->m[1]) / 128 + .02f, (q->c[2] + q->m[2]) / 512 + .02f}; if (!raioCaixa(o, d, A, B, best)) continue;
            s16 *v = (s16 *)(sBase + q->off); for (s = 0; s + 2 < q->n; s += 3, v += 12) { V3 t[3]; for (j = 0; j < 3; j++) t[j] = (V3){v[j * 4] / 512.0f, sY0 + v[j * 4 + 1] / 128.0f, v[j * 4 + 2] / 512.0f}; best = raioTri(t, o, d, best, n); } }
        return best; }
    if (!colEst) return max; float ex = o[0] + d[0] * max, ez = o[2] + d[2] * max; int X0 = (int)floorf(((ex < o[0] ? ex : o[0]) - 8) / T), X1 = (int)floorf(((ex > o[0] ? ex : o[0]) + 8) / T), Y0 = (int)floorf((-(ez > o[2] ? ez : o[2]) - 8) / T), Y1 = (int)floorf((-(ez < o[2] ? ez : o[2]) + 8) / T);
    for (iy = Y0; iy <= Y1; iy++) for (ix = X0; ix <= X1; ix++) { int c = chunkEm(ix, iy); if (c < 0 || colEst[c] != 2) continue; float ox = ix * T, oz = -iy * T; { float A[3] = {ox - 8, -500, oz - T - 8}, B[3] = {ox + T + 8, 900, oz + 8}; if (!raioCaixa(o, d, A, B, best)) continue; }
        Col *q = (Col *)col[c]; u8 *p = (u8 *)(q->b + q->nb);
        for (i = 0; i < q->nb; i++) { Bloco *b = &q->b[i]; u8 *d0 = p; p = depois(b, p); float sx = b->pxz * (1 / 4096.0f), sy = b->py * (1 / 4096.0f), A[3] = {ox + b->x * (1 / 256.0f) - .02f, b->y - .02f, oz + b->z * (1 / 256.0f) - .02f}, B[3] = {A[0] + 1023 * sx + .04f, A[1] + 4095 * sy + .04f, A[2] + 1023 * sx + .04f}; if (!raioCaixa(o, d, A, B, best) || (b->cls && invisivel(INV_P, sizeof INV_P / 4, c, i))) continue;
            u32 *v = (u32 *)d0; u8 *t = d0 + (b->nv + 1) * 4; for (k = 0; k < b->nt; k++, t += 3) { V3 w[3] = {ABRE(v, t[0]), ABRE(v, t[1]), ABRE(v, t[2])}; float m[3], r = raioTri(w, o, d, best, m); if (r >= best || (fabsf(m[1]) < .5f && (naDivisa(w, ox, oz) || (temEXC && extraFora(w))))) continue; { int f = furoPerto(o[0] + d[0] * r, o[1] + d[1] * r, o[2] + d[2] * r); if (f && noFuro(f, w)) continue; } best = r; memcpy(n, m, 12); } }
        if (q->no && ch[c].ok[0]) { Obj *s = objs(c); u8 *cai = caidos(c); for (i = 0; i < q->no; i++, s++) { float mx, mz, hx, hz; if (cai[i >> 3] >> (i & 7) & 1) continue; caixaObj(s, ox, oz, &mx, &mz, &hx, &hz); if (!s->tipo && hx > .16f) hx = hz = .16f; { float A[3] = {mx - hx, s->y, mz - hz}, B[3] = {mx + hx, s->y + s->h * .05f, mz + hz}; if (!raioCaixa(o, d, A, B, best)) continue;
            /* face de entrada da caixa */ { float t0 = 0; int e = -1; for (k = 0; k < 3; k++) if (fabsf(d[k]) > 1e-6f) { float u = ((d[k] > 0 ? A[k] : B[k]) - o[k]) / d[k]; if (u > t0) { t0 = u; e = k; } } if (e >= 0 && t0 < best) { best = t0; n[0] = n[1] = n[2] = 0; n[e] = d[e] > 0 ? -1 : 1; } } } } } }
    return best;
}
/* ---- objetos derrubados: os triangulos saem da malha do chunk e viram um pedaco solto com a fisica dele */
#define NSOLTO 12
static struct { u8 *d; int np, tipo, chao; float x, y, z, vx, vy, vz, dx, dz, ang, giro, h, t; u16 tex[12]; int ntex; float hx, hz, q[4], w[3], quieto; float bx, bz, W[12]; int par; } S[NSOLTO]; /* r85: tipo 4: poste e semaforo, tambem rigidos; bx bz: ponta do braco; par: pedaco do mesmo objeto que estava no chunk vizinho (numero do dono + 1) */ /* leves e pesados sao caixas rigidas: x y z e o meio, q a rotacao, w o giro */
void malhaSolta(u8 *base, int np, const float *W);
static int extraFora(const V3 *w) { int i, k; for (i = 0; i < temEXC; i++) { const float *e = EXC[i]; for (k = 0; k < 3; k++) if (w[k].x < e[0] || w[k].x > e[1] || w[k].z < e[2] || w[k].z > e[3] || w[k].y > e[5] || w[k].y < e[4] - .6f) break; if (k == 3 && (w[0].y > e[4] || w[1].y > e[4] || w[2].y > e[4])) return 1; } return 0; }
static void larga(int k) { int i; if (!S[k].d) return; for (i = 0; i < NSOLTO; i++) if (S[i].d && S[i].par == k + 1) { S[i].par = 0; larga(i); } S[k].par = 0; espera(); for (i = 0; i < S[k].ntex; i++) texSolta(S[k].tex[i]); free(S[k].d); S[k].d = 0; }
void soltosLimpa(void) { int k; for (k = 0; k < NSOLTO; k++) larga(k); }
/* quais triangulos sao do objeto: os grupos ligados por vertice que cabem inteiros na caixa dele. Antes ia triangulo por triangulo: um pedaco ficava para tras e outro do vizinho vinha junto, e a caixa se desmontava */
#define NCAND 640
static struct { s16 *t; s16 pai; } cand[NCAND]; static int ncand;
static int raizC(int i) { while (cand[i].pai != i) i = cand[i].pai = cand[cand[i].pai].pai; return i; }
static void juntaTri(s16 *t, s16 *mesa) { int j, i = ncand++; cand[i].t = t; cand[i].pai = i;
    for (j = 0; j < 12; j += 4) { u32 h = ((u32)(u16)t[j] * 73u ^ (u32)(u16)t[j + 1] * 179u ^ (u32)(u16)t[j + 2] * 283u) & 1023; int n; for (n = 0; n < 24; n++, h = (h + 1) & 1023) { s16 m = mesa[h]; if (m < 0) { mesa[h] = i * 3 + j / 4; break; } s16 *w = cand[m / 3].t + (m % 3) * 4; if (w[0] == t[j] && w[1] == t[j + 1] && w[2] == t[j + 2]) { int a = raizC(m / 3), b = raizC(i); if (a != b) cand[b].pai = a; break; } } } }
static void escolheTris(const Parte *a, int np, const Lote *lt, u8 *base, float x0, float x1, float y0, float y1, float z0, float z1, float yb, float mg, float mgy) {
    static s16 mesa[1024]; static u8 bom[NCAND]; int i, j; u32 l, s; memset(mesa, -1, sizeof mesa); ncand = 0;
    for (i = 0; i < np; i++) { if (a[i].fl & 12) continue; for (l = a[i].ini; l < a[i].ini + a[i].n; l++) { const Lote *q = &lt[l]; if (q->c[0] + q->m[0] < x0 || q->c[0] - q->m[0] > x1 || q->c[2] + q->m[2] < z0 || q->c[2] - q->m[2] > z1 || q->c[1] + q->m[1] < y0 || q->c[1] - q->m[1] > y1) continue; s16 *v = (s16 *)(base + q->off);
        for (s = 0; s + 2 < q->n; s += a[i].fl >> 15 ? 1 : 3) { s16 *t = v + s * 4; if (a[i].fl >> 15 && t[11]) continue; /* tira: triangulo que nao se desenha */ int mnx = 32767, mxx = -32768, mny = 32767, mxy = -32768, mnz = 32767, mxz = -32768; for (j = 0; j < 12; j += 4) { if (t[j] < mnx) mnx = t[j]; if (t[j] > mxx) mxx = t[j]; if (t[j + 1] < mny) mny = t[j + 1]; if (t[j + 1] > mxy) mxy = t[j + 1]; if (t[j + 2] < mnz) mnz = t[j + 2]; if (t[j + 2] > mxz) mxz = t[j + 2]; }
            if (mxx < x0 || mnx > x1 || mxz < z0 || mnz > z1 || mxy < y0 || mny > y1 || (t[0] == t[4] && t[1] == t[5] && t[2] == t[6])) continue; if (ncand < NCAND) juntaTri(t, mesa); } } }
    memset(bom, 2, sizeof bom); /* 2: tudo rente ao chao (tampa de bueiro, papel), fica; 1: objeto */ for (i = 0; i < ncand; i++) { s16 *t = cand[i].t; if (t[1] > yb || t[5] > yb || t[9] > yb) { int q_ = raizC(i); if (bom[q_] == 2) bom[q_] = 1; } } for (i = 0; i < ncand; i++) { s16 *t = cand[i].t; for (j = 0; j < 12; j += 4) if (t[j] < x0 - mg || t[j] > x1 + mg || t[j + 2] < z0 - mg || t[j + 2] > z1 + mg || t[j + 1] < y0 - mgy || t[j + 1] > y1 + mgy) { bom[raizC(i)] = 0; break; } }
    { /* fica so com os bons, em ordem de endereco (a mesma ordem da varredura) */ int n = 0; static u8 ok[NCAND]; static s16 rz_[NCAND]; for (i = 0; i < ncand; i++) { rz_[i] = raizC(i); ok[i] = bom[rz_[i]] == 1; } for (i = 0; i < ncand; i++) if (ok[i]) { cand[n].t = cand[i].t; cand[n].pai = rz_[i]; n++; } ncand = n; } /* pai passa a ser o numero do grupo */
}
/* trecho de alambrado: os triangulos em pe colados na linha (a tela, e canos e postes finos), perto da batida */
static const float *linhaC; /* x0, z0, x1, z1 (512 por metro, dentro do chunk) */
static void escolheCerca(const Parte *a, int np, const Lote *lt, u8 *base, float x0, float x1, float y0, float y1, float z0, float z1) {
    float ux = linhaC[2] - linhaC[0], uz = linhaC[3] - linhaC[1], L = sqrtf(ux * ux + uz * uz) + 1e-3f; int i, j; u32 l, s; ux /= L; uz /= L; ncand = 0;
    for (i = 0; i < np; i++) { if (a[i].fl & 12) continue; for (l = a[i].ini; l < a[i].ini + a[i].n; l++) { const Lote *q = &lt[l]; if (q->c[0] + q->m[0] < x0 || q->c[0] - q->m[0] > x1 || q->c[2] + q->m[2] < z0 || q->c[2] - q->m[2] > z1 || q->c[1] + q->m[1] < y0 || q->c[1] - q->m[1] > y1) continue; s16 *v = (s16 *)(base + q->off);
        for (s = 0; s + 2 < q->n; s += a[i].fl >> 15 ? 1 : 3) { s16 *t = v + s * 4; if (a[i].fl >> 15 && t[11]) continue; /* tira: triangulo que nao se desenha */ float mn = 1e9f, mx = -1e9f, my = -1e9f, ny = 1e9f; int ok = 1; for (j = 0; j < 12 && ok; j += 4) { float dx = t[j] - linhaC[0], dz = t[j + 2] - linhaC[1], e = dx * ux + dz * uz; if (fabsf(dz * ux - dx * uz) > .24f * 512 || t[j + 1] < y0 || t[j + 1] > y1) ok = 0; if (e < mn) mn = e; if (e > mx) mx = e; if (t[j + 1] > my) my = t[j + 1]; if (t[j + 1] < ny) ny = t[j + 1]; }
            if (!ok || mx < 0 || mn > L || (t[0] == t[4] && t[1] == t[5] && t[2] == t[6])) continue; if (!(a[i].fl & 1) && (mx - mn) * (my - ny) > .5f * 512 * 128 * 2 && mx - mn > 200 && my - ny > 50) continue; /* parede cheia encostada: fica */
            if (ncand < NCAND) { cand[ncand].t = t; cand[ncand++].pai = 0; } } } }
}
/* tira da malha visual do chunk os triangulos inteiros dentro da caixa do objeto; com k >= 0, guarda a copia */
static void arranca(int c, const Obj *o, int k) {
    MalhaI *m = &ci[c].m[0]; u8 *base = ch[c].d[0]; if (!ch[c].ok[0] || !base) return;
    float ey = ci[c].b[4] - ci[c].y0 > 254 ? 64 : 128, mx = o->x * 2, mz = o->z * 2, hx = (o->hx * .02f + (o->hx > 249 ? .2f : .06f)) * 512, hz = (o->hz * .02f + (o->hz > 249 ? .2f : .06f)) * 512, y0 = (o->y - ci[c].y0 - .04f) * ey, y1 = (o->y - ci[c].y0 + o->h * .05f + .08f) * ey, yb = (o->y - ci[c].y0 + .07f) * ey;
    Parte *a = (Parte *)base; Lote *lt = (Lote *)(a + m->np); int i, j, nt = 0, np = 0, passo; u32 l, s; u8 *nd = 0; Parte *np_ = 0; Lote *nl = 0; u32 off = 0; int nlt = 0;
    int px0 = (int)(mx - hx), px1 = (int)(mx + hx), pz0 = (int)(mz - hz), pz1 = (int)(mz + hz); float bx = o->tipo ? mx : mx + o->dx * .04f * 512, bz = o->tipo ? mz : mz + o->dz * .04f * 512;
    if (linhaC) escolheCerca(a, m->np, lt, base, px0, px1, y0 - .15f * ey, y1 + .3f * ey, pz0, pz1); else escolheTris(a, m->np, lt, base, px0, px1, y0, y1, pz0, pz1, yb, 80, .12f * ey); int prox;
    for (passo = k >= 0 ? 0 : 1; passo < 2; passo++) { prox = 0;
        if (passo && k >= 0) { if (!nt || !np) return; if (np > 12) np = 12; int nlot = nt / 26 + np; nd = memalign(64, np * 16 + nlot * 32 + nlot * (26 * 3 * 16 + 64)); if (!nd) return; memset(nd, 0, np * 16 + nlot * 32 + nlot * (26 * 3 * 16 + 64)); np_ = (Parte *)nd; nl = (Lote *)(np_ + np); off = np * 16 + nlot * 32; S[k].np = 0; S[k].ntex = 0; }
        for (i = 0; i < m->np; i++) {
            int aberta = 0, cheio = 26; Lote *L = 0; s16 *P = 0, *U = 0; u16 *C = 0; if (a[i].fl & 12) continue;
            for (l = a[i].ini; l < a[i].ini + a[i].n; l++) {
                Lote *q = &lt[l]; if (q->c[0] + q->m[0] < px0 || q->c[0] - q->m[0] > px1 || q->c[2] + q->m[2] < pz0 || q->c[2] - q->m[2] > pz1 || q->c[1] + q->m[1] < y0 || q->c[1] - q->m[1] > y1) continue;
                int nv = q->n, qp = (nv * 8 + 15) & ~15, qu = (nv * 4 + 15) & ~15, qc = (nv * 2 + 15) & ~15; s16 *v = (s16 *)(base + q->off), *u = (s16 *)((u8 *)v + qp); u16 *r = (u16 *)((u8 *)u + qu);
                for (s = 0; s + 2 < q->n; s += a[i].fl >> 15 ? 1 : 3) {
                    s16 *t = v + s * 4; if (prox >= ncand || cand[prox].t != t) continue; prox++;
                    if (!aberta) { aberta = 1; if (!passo) np++; else if (nd) { if (S[k].np == np) { aberta = 2; } else { Parte *w = &np_[S[k].np++]; *w = a[i]; w->fl &= 0x7FFD; /* derrubado: o vidro da lampada apaga */ w->ini = nlt; w->n = 0; cheio = 26; int id = a[i].tex; tref[id]++; S[k].tex[S[k].ntex++] = id; } } }
                    if (!passo) { nt++; continue; }
                    if (nd && aberta == 1) {
                        if (cheio == 26) { L = &nl[nlt++]; np_[S[k].np - 1].n++; L->off = off; L->n = 78; L->c[0] = L->c[1] = L->c[2] = 0; L->m[0] = L->m[1] = L->m[2] = 9000; P = (s16 *)(nd + off); U = P + 26 * 3 * 4; C = (u16 *)((u8 *)U + 320); off += 26 * 3 * 16 + 32; cheio = 0; }
                        for (j = 0; j < 3; j++) { s16 *w = P + (cheio * 3 + j) * 4; w[0] = (s16)(t[j * 4] - bx); w[1] = (s16)((t[j * 4 + 1] / ey + ci[c].y0 - o->y) * 128); w[2] = (s16)(t[j * 4 + 2] - bz); w[3] = 0; U[(cheio * 3 + j) * 2] = u[(s + j) * 2]; U[(cheio * 3 + j) * 2 + 1] = u[(s + j) * 2 + 1]; C[cheio * 3 + j] = r[s + j]; C[80 + cheio * 3 + j] = *(u16 *)((u8 *)r + qc + (s + j) * 2); }
                        cheio++;
                    }
                    { extern int mzTapa; if (mzTapa) memset(base + m->geo - 80, 0, 64); } /* a malha mudou: as paredes dela deixam de valer como tapadores */ if (a[i].fl >> 15) t[11] = 6144; else for (j = 4; j < 12; j += 4) { t[j] = t[0]; t[j + 1] = t[1]; t[j + 2] = t[2]; }
                }
            }
        }
    }
    if (nd) S[k].d = nd;
}
/* r85: o brilho da lampada (e as cores do semaforo) sai junto com o poste: sao retangulos soltos nas partes de luz, com o meio dentro da caixa do objeto. k: 0 detalhe, 1 cidade de longe */
/* r85: esconde (e depois devolve) as faces do mapa dentro de uma caixa: a porta da oficina, enquanto a porta de verdade sobe e desce */
static struct { int c; u8 *d; s16 *t, v[12]; u8 tira; } esc_[48]; static int nEsc;
void mapaDevolve(void) { int i; for (i = nEsc - 1; i >= 0; i--) if (ch[esc_[i].c].ok[0] && ch[esc_[i].c].d[0] == esc_[i].d) { espera(); memcpy(esc_[i].t, esc_[i].v, 24); } nEsc = 0; }
int mapaEsconde(float x, float y0, float y1, float z, float hx, float hz) {
    int a_, b_, i, j; u32 l, s; mapaDevolve(); espera(); for (b_ = -1; b_ <= 1; b_++) for (a_ = -1; a_ <= 1; a_++) { int c = chunkEm((int)floorf(x / T) + a_, (int)floorf(-z / T) + b_); MalhaI *m; u8 *base; Parte *a; Lote *lt; float ey, mx, mz; if (c < 0 || !ch[c].ok[0] || !(base = ch[c].d[0])) continue;
        m = &ci[c].m[0]; a = (Parte *)base; lt = (Lote *)(a + m->np); ey = ci[c].b[4] - ci[c].y0 > 254 ? 64 : 128; mx = (x - ci[c].ix * T) * 512; mz = (z + ci[c].iy * T) * 512; if (fabsf(mx) > 90000 || fabsf(mz) > 90000) continue;
        for (i = 0; i < m->np; i++) for (l = a[i].ini; l < a[i].ini + a[i].n; l++) { const Lote *q = &lt[l]; if (q->c[0] + q->m[0] < mx - hx * 512 || q->c[0] - q->m[0] > mx + hx * 512 || q->c[2] + q->m[2] < mz - hz * 512 || q->c[2] - q->m[2] > mz + hz * 512) continue;
            for (s = 0; s + 2 < q->n; s += a[i].fl >> 15 ? 1 : 3) { s16 *t = (s16 *)(base + q->off) + s * 4; int fora = 0; if (a[i].fl >> 15 && t[11]) continue;
                for (j = 0; j < 12; j += 4) if (fabsf(t[j] - mx) > hx * 512 || fabsf(t[j + 2] - mz) > hz * 512 || t[j + 1] < (y0 - ci[c].y0) * ey || t[j + 1] > (y1 - ci[c].y0) * ey) fora = 1;
                if (fora || nEsc >= 48) continue; esc_[nEsc].c = c; esc_[nEsc].d = base; esc_[nEsc].t = t; memcpy(esc_[nEsc].v, t, 24); nEsc++; if (a[i].fl >> 15) t[11] = 6144; else for (j = 4; j < 12; j += 4) { t[j] = t[0]; t[j + 1] = t[1]; t[j + 2] = t[2]; } } } }
    return nEsc; }
int luzesApagadas, objetosCaidos;
static int contaLuz; /* bancada: so conta as luzes destas marcas */
static void apagaLuz(int c, const Obj *o, int k) {
    MalhaI *m = &ci[c].m[k]; u8 *base = ch[c].d[k]; if (!ch[c].ok[k] || !base) return; int i, j; u32 l, s; Parte *a = (Parte *)base; Lote *lt = (Lote *)(a + m->np);
    float ey = ci[c].b[4] - ci[c].y0 > 254 ? 64 : 128, mx = o->x * 2, mz = o->z * 2, hx = (o->hx * .02f + .35f) * 512, hz = (o->hz * .02f + .35f) * 512, y0 = (o->y - ci[c].y0 + .8f) * ey, y1 = (o->y - ci[c].y0 + o->h * .05f + .5f) * ey;
    for (i = 0; i < m->np; i++) { if (!(a[i].fl & (contaLuz ? contaLuz : 12))) continue; for (l = a[i].ini; l < a[i].ini + a[i].n; l++) { const Lote *q = &lt[l]; if (q->c[0] + q->m[0] < mx - hx || q->c[0] - q->m[0] > mx + hx || q->c[2] + q->m[2] < mz - hz || q->c[2] - q->m[2] > mz + hz) continue; s16 *v = (s16 *)(base + q->off);
        for (s = 0; s + 2 < q->n; s += a[i].fl >> 15 ? 1 : 3) { s16 *t = v + s * 4; float e[3]; if (a[i].fl >> 15 && t[11]) continue; for (j = 0; j < 3; j++) { int p = t[j], r = t[j]; if (t[4 + j] < p) p = t[4 + j]; if (t[4 + j] > r) r = t[4 + j]; if (t[8 + j] < p) p = t[8 + j]; if (t[8 + j] > r) r = t[8 + j]; e[j] = (p + r) * .5f; } if (fabsf(e[0] - mx) > hx || fabsf(e[2] - mz) > hz || e[1] < y0 || e[1] > y1) continue; luzesApagadas++; if (contaLuz) continue; if (a[i].fl >> 15) t[11] = 6144; else for (j = 4; j < 12; j += 4) { t[j] = t[0]; t[j + 1] = t[1]; t[j + 2] = t[2]; } } } }
}
static void apagaTodas(int c, const Obj *o, int k) { int a_, b_; for (a_ = -1; a_ <= 1; a_++) for (b_ = -1; b_ <= 1; b_++) { int c2 = a_ || b_ ? chunkEm(ci[c].ix + a_, ci[c].iy + b_) : c; Obj o2 = *o; float X = o->x / 256.0f - a_ * T, Z = o->z / 256.0f + b_ * T; if (c2 < 0 || X + o->hx * .02f < -1 || X - o->hx * .02f > T + 1 || Z - o->hz * .02f > 1 || Z + o->hz * .02f < -T - 1) continue; if (fabsf(X) > 126 || fabsf(Z) > 126) continue; o2.x = (s16)(X * 256); o2.z = (s16)(Z * 256); if (k != 1) apagaLuz(c2, &o2, 0); if (k != 0) apagaLuz(c2, &o2, 1); } }
/* a cidade de longe de um chunk chegou (ou o detalhe): as lampadas do que ja caiu, neste chunk e nos vizinhos, continuam apagadas */
void objetosLuz(int c, int k) { int a_, b_, i; if (!colEst || !objetosCaidos) return; for (a_ = -1; a_ <= 1; a_++) for (b_ = -1; b_ <= 1; b_++) { int c2 = a_ || b_ ? chunkEm(ci[c].ix + a_, ci[c].iy + b_) : c; if (c2 < 0 || colEst[c2] != 2) continue; { Col *q = (Col *)col[c2]; Obj *o = objs(c2); u8 *cai = caidos(c2); for (i = 0; i < q->no; i++) if (!o[i].tipo && cai[i >> 3] >> (i & 7) & 1) apagaTodas(c2, &o[i], k); } } }
/* r85: objetos que entraram depois na lista (tools/extra_objects.py) ainda tem as faces na colisao parada: derrubados, elas deixam de valer */
#define NEXTRA 32
static int nEXC;
static void extraCaiu(const Obj *o, float ox, float oz) { float *e = EXC[nEXC++ % NEXTRA], x = ox + o->x / 256.0f, z = oz + o->z / 256.0f; e[0] = x - o->hx * .02f - .2f; e[1] = x + o->hx * .02f + .2f; e[2] = z - o->hz * .02f - .2f; e[3] = z + o->hz * .02f + .2f; e[4] = o->y + .1f; e[5] = o->y + o->h * .05f + .1f; if (temEXC < NEXTRA) temEXC++; }
static int ehPilha(int c, int i) { u32 k = (u32)c << 8 | i; int a = 0, b; if (!pilD) return 0; b = (int)pilD[0]; while (a < b) { int m = (a + b) >> 1; if (pilD[1 + m] < k) a = m + 1; else b = m; } return a < (int)pilD[0] && pilD[1 + a] == k; } /* PILHAS.DAT (tools/piles.py) */
/* pilha de caixas: a caixa de cada grupo do modelo (no maximo max, as maiores); o que sobra fica dentro da vizinha ou some com a pilha */
static int separa(int c, const Obj *o, Obj *f, int max) {
    MalhaI *m = &ci[c].m[0]; u8 *base = ch[c].d[0]; if (!ch[c].ok[0] || !base) return 0; float ey = ci[c].b[4] - ci[c].y0 > 254 ? 64 : 128, mx = o->x * 2, mz = o->z * 2, hx = (o->hx * .02f + .06f) * 512, hz = (o->hz * .02f + .06f) * 512, y0 = (o->y - ci[c].y0 - .04f) * ey, y1 = (o->y - ci[c].y0 + o->h * .05f + .08f) * ey, yb = (o->y - ci[c].y0 + .07f) * ey;
    static struct { int g; float a[3], b[3], v; } G[40]; int ng = 0, i, j, k, n = 0; Parte *a = (Parte *)base; escolheTris(a, m->np, (Lote *)(a + m->np), base, mx - hx, mx + hx, y0, y1, mz - hz, mz + hz, yb, 80, .12f * ey);
    for (i = 0; i < ncand; i++) { for (k = 0; k < ng && G[k].g != cand[i].pai; k++); if (k == ng) { if (ng == 40) continue; ng++; G[k].g = cand[i].pai; for (j = 0; j < 3; j++) { G[k].a[j] = 1e9f; G[k].b[j] = -1e9f; } } for (j = 0; j < 12; j++) { if (j % 4 == 3) continue; float v = cand[i].t[j]; if (v < G[k].a[j % 4]) G[k].a[j % 4] = v; if (v > G[k].b[j % 4]) G[k].b[j % 4] = v; } }
    for (k = 0; k < ng; k++) { float x = (G[k].b[0] - G[k].a[0]) / 512, y = (G[k].b[1] - G[k].a[1]) / ey, z = (G[k].b[2] - G[k].a[2]) / 512; G[k].v = (x + .02f) * (y + .02f) * (z + .02f); if ((x < .12f) + (y < .06f) + (z < .12f) > 1) G[k].v = 0; }
    while (n < max) { int q = -1; for (k = 0; k < ng; k++) if (G[k].v > .0015f && (q < 0 || G[k].v > G[q].v)) q = k; if (q < 0) break; Obj *w = &f[n++]; *w = *o; w->x = (G[q].a[0] + G[q].b[0]) / 4; w->z = (G[q].a[2] + G[q].b[2]) / 4; w->y = ci[c].y0 + G[q].a[1] / ey; { float h = (G[q].b[1] - G[q].a[1]) / ey * 20, x = (G[q].b[0] - G[q].a[0]) / 1024 * 50, z = (G[q].b[2] - G[q].a[2]) / 1024 * 50; w->h = h < 1 ? 1 : h > 255 ? 255 : h + .5f; w->hx = x + .5f; w->hz = z + .5f; }
        for (k = 0; k < ng; k++) if (k != q && G[k].v > 0 && G[k].a[0] > G[q].a[0] - 25 && G[k].b[0] < G[q].b[0] + 25 && G[k].a[2] > G[q].a[2] - 25 && G[k].b[2] < G[q].b[2] + 25 && G[k].a[1] > G[q].a[1] - 4 && G[k].b[1] < G[q].b[1] + 8) G[k].v = 0; /* tampa e fita da mesma caixa vao junto */ G[q].v = 0; }
    return n;
}
/* chamada quando o detalhe de um chunk chega: o que ja caiu continua caido */
static void rasgaMalha(int i, int c, int k); void somEm(const char *n, int vol, float x, float z);
void objetosConfere(int c) { int i; if (temRG) for (i = 0; i < NRASGO; i++) if (RG[i].vale) rasgaMalha(i, c, -1); if (!colEst || colEst[c] != 2) return; Col *q = (Col *)col[c]; Obj *o = objs(c); u8 *cai = caidos(c); for (i = 0; i < q->no; i++) if (cai[i >> 3] >> (i & 7) & 1) arranca(c, &o[i], -1); objetosLuz(c, 0); }
/* bancada: tira da malha todos os objetos a menos de r metros, sem fisica; devolve quantos */
int objetosArranca(float x, float z, float r) { int c, i, n = 0; for (c = 0; c < nch; c++) { if (!colEst || colEst[c] != 2 || !ch[c].ok[0]) continue; Col *q = (Col *)col[c]; Obj *o = objs(c); u8 *cai = caidos(c); float ox = ci[c].ix * T, oz = -ci[c].iy * T; for (i = 0; i < q->no; i++) { float mx, mz, hx, hz; caixaObj(&o[i], ox, oz, &mx, &mz, &hx, &hz); if (fabsf(mx - x) > r || fabsf(mz - z) > r || cai[i >> 3] >> (i & 7) & 1) continue; cai[i >> 3] |= 1 << (i & 7); arranca(c, &o[i], -1); n++; } } return n; }
/* tira o trecho i da malha do chunk c; k >= 0: guarda o pedaco para ele cair */
static void rasgaMalha(int i, int c, int k) {
    float ox = ci[c].ix * T, oz = -ci[c].iy * T, lx = (RG[i].x0 + RG[i].x1) / 2, lz = (RG[i].z0 + RG[i].z1) / 2, ln[4], hx = fabsf(RG[i].x1 - RG[i].x0) / 2 + .3f, hz = fabsf(RG[i].z1 - RG[i].z0) / 2 + .3f; Obj o;
    if (lx + hx < ox || lx - hx > ox + T || lz - hz > oz || lz + hz < oz - T) return; ln[0] = (RG[i].x0 - ox) * 512; ln[1] = (RG[i].z0 - oz) * 512; ln[2] = (RG[i].x1 - ox) * 512; ln[3] = (RG[i].z1 - oz) * 512;
    memset(&o, 0, sizeof o); { float a = (lx - ox) * 256, b = (lz - oz) * 256; o.x = a > 32000 ? 32000 : a < -32000 ? -32000 : a; o.z = b > 32000 ? 32000 : b < -32000 ? -32000 : b; } o.tipo = 1; o.y = RG[i].y0; o.h = (RG[i].y1 - RG[i].y0) * 20 > 255 ? 255 : (RG[i].y1 - RG[i].y0) * 20; o.hx = hx * 50 > 255 ? 255 : hx * 50; o.hz = hz * 50 > 255 ? 255 : hz * 50; linhaC = ln; arranca(c, &o, k); linhaC = 0;
}
int cercasRompidas;
/* carro contra alambrado, a mais de 6 m/s: abre uns 6 m em volta do ponto da batida, e o painel tomba para a frente */
float cercaRompe(float x, float y, float z, float r, float hc, float hl, float vx, float vz) {
    float v = sqrtf(vx * vx + vz * vz), s = sinf(r), co = cosf(r), sobra = 1; int ix, iy, k; u32 i; if (v < 6 || interior || !colEst || !grD) return 1; if (!grI) gradesMapa(); if (!grI) return 1;
    for (iy = (int)floorf((-z - hc) / T); iy <= (int)floorf((-z + hc) / T); iy++) for (ix = (int)floorf((x - hc) / T); ix <= (int)floorf((x + hc) / T); ix++) {
        int c = chunkEm(ix, iy); if (c < 0 || !ch[c].ok[0] || grI[c] < 0) continue;
        const u8 *g = grD + 4 + 16 * grI[c]; float gy = *(const float *)(g + 4) - 20, ox = ci[c].ix * T, oz = -ci[c].iy * T - T; u32 ini = *(const u32 *)(g + 8), n = *(const u32 *)(g + 12); const u8 *e = grD + 4 + 16 * grN_ + ini * 8;
        for (i = 0; i < n; i++, e += 8) {
            if (e[4] != 1 || !(e[6] | e[7])) continue; float ax = ox + e[0] * .125f, az = oz + e[1] * .125f, ux = (e[2] - e[0]) * .125f, uz = (e[3] - e[1]) * .125f, y0 = gy + (e[6] | e[7] << 8) * .1f, y1 = y0 + e[5] * .05f, l = sqrtf(ux * ux + uz * uz); if (l < .1f || y0 > y + 1.6f || y1 < y + .3f) continue; ux /= l; uz /= l;
            /* frente do carro (hc para a frente, hl para os lados) cruza a linha? */
            { float sd = vx * s + vz * co < 0 ? -1 : 1, melhor = -1, t_ = 0; int q; for (q = -2; q <= 2; q++) { float bx = x + co * hl * q * .5f, bz = z - s * hl * q * .5f, px_ = bx + s * sd * (hc + .25f), pz_ = bz + co * sd * (hc + .25f), d0 = (bx - ax) * -uz + (bz - az) * ux, d1 = (px_ - ax) * -uz + (pz_ - az) * ux, w, t; if (d0 * d1 > 0) continue; w = d0 / (d0 - d1 + 1e-9f); t = (bx + (px_ - bx) * w - ax) * ux + (bz + (pz_ - bz) * w - az) * uz; if (t < -.1f || t > l + .1f || noRasgo(ax + ux * t, y, az + uz * t, .2f)) continue; melhor = 1; t_ = t; break; } if (melhor < 0) continue; if (fabsf(vx * -uz + vz * ux) < 4) continue; /* raspando de lado: segura */
              k = nRG; nRG = (nRG + 1) % NRASGO; temRG = 1; RG[k].vale = 1; RG[k].x0 = ax + ux * (t_ - 3 < 0 ? 0 : t_ - 3); RG[k].z0 = az + uz * (t_ - 3 < 0 ? 0 : t_ - 3); RG[k].x1 = ax + ux * (t_ + 3 > l ? l : t_ + 3); RG[k].z1 = az + uz * (t_ + 3 > l ? l : t_ + 3); RG[k].y0 = y0; RG[k].y1 = y1; }
            { int m = 0, a_, b_; float velho = -1; for (a_ = 0; a_ < NSOLTO; a_++) { if (!S[a_].d) { m = a_; break; } if (S[a_].t > velho) { velho = S[a_].t; m = a_; } } larga(m);
              rasgaMalha(k, c, m); for (a_ = -1; a_ <= 1; a_++) for (b_ = -1; b_ <= 1; b_++) { int c2 = a_ || b_ ? chunkEm(ix + a_, iy + b_) : -1; if (c2 >= 0 && ch[c2].ok[0]) rasgaMalha(k, c2, -1); }
              if (S[m].d) { S[m].tipo = 0; S[m].x = (RG[k].x0 + RG[k].x1) / 2; S[m].z = (RG[k].z0 + RG[k].z1) / 2; S[m].y = y0; S[m].h = y1 - y0; { float sn = vx * -uz + vz * ux > 0 ? 1 : -1; S[m].dx = -uz * sn; S[m].dz = ux * sn; } S[m].ang = 0; S[m].t = 0; S[m].chao = 0; S[m].giro = 1 + v * .12f; S[m].vx = S[m].vy = S[m].vz = 0; } }
            somEm("poste", 95, x, z); somEm("lixeira", 70, x, z); cercasRompidas++; sobra *= .90f;
        }
    }
    return sobra;
}
/* carro (ou quem for) com caixa orientada e velocidade: derruba o que tocar. Devolve quanto da velocidade sobra */
void somEm(const char *n, int vol, float x, float z); int soLeves; /* a pe: so o que uma pessoa empurra */
/* batida num objeto solto: impulso (jx, jy, jz) no ponto (rx, ry, rz) em relacao ao meio dele */
static float invI(int k) { float a = S[k].hx, b = S[k].h * .5f, c = S[k].hz; if (S[k].tipo == 4) return 2.6f / (b * b + .3f);  return 2.2f / (a * a + b * b + c * c + .02f); }
static void impulso(int k, float rx, float ry, float rz, float jx, float jy, float jz) { float i_ = invI(k); S[k].vx += jx; S[k].vy += jy; S[k].vz += jz; S[k].w[0] += (ry * jz - rz * jy) * i_; S[k].w[1] += (rz * jx - rx * jz) * i_; S[k].w[2] += (rx * jy - ry * jx) * i_; { int e; for (e = 0; e < 3; e++) { if (S[k].w[e] > 14) S[k].w[e] = 14; if (S[k].w[e] < -14) S[k].w[e] = -14; } } S[k].chao = 0; S[k].quieto = 0; }
/* a pe, empurra o que ja esta solto: na altura do quadril, com a forca de quem anda */
void soltosEmpurra(float x, float y, float z, float vx, float vz) { int k; for (k = 0; k < NSOLTO; k++) { if (!S[k].d || !S[k].tipo || S[k].tipo == 4 || fabsf(S[k].y - S[k].h * .5f - y) > 1.2f) continue; float a = S[k].x - x, b = S[k].z - z, d = a * a + b * b, r_ = (S[k].hx > S[k].hz ? S[k].hx : S[k].hz) + .28f; if (d > r_ * r_ || a * vx + b * vz <= 0) continue; float kf = S[k].tipo == 1 ? 1 : .45f, dx = vx * kf - S[k].vx, dz = vz * kf - S[k].vz, alt = y + .75f - S[k].y; if (dx * vx + dz * vz <= 0) continue; if (alt > S[k].h * .4f) alt = S[k].h * .4f; d = sqrtf(d) + .01f; if (S[k].chao) som("lixeira", 34); impulso(k, -a / d * S[k].hx, alt * .5f, -b / d * S[k].hz, dx * .5f, 0, dz * .5f); S[k].t = 0; } }
static void rotQ(const float *q, float *R);
float objetosBate(float x, float y, float z, float r, float hc, float hl, float vx, float vz) {
    float v = sqrtf(vx * vx + vz * vz), s = sinf(r), co = cosf(r), sobra = 1; int ix, iy, i, k; if (v < (soLeves ? .8f : 2) || interior || !colEst) return 1;
    if (!soLeves) for (k = 0; k < NSOLTO; k++) { /* carro contra o que ja esta solto */ if (S[k].d && S[k].tipo == 4 && !S[k].par && S[k].t > .5f) { /* poste: cinco pontos ao longo dele */ float R[9]; int e; rotQ(S[k].q, R); for (e = -2; e <= 2; e++) { float a_ = e * .48f * S[k].h * .5f, rx = R[1] * a_, ry = R[4] * a_, rz = R[7] * a_, dx = S[k].x + rx - x, dz = S[k].z + rz - z, f = dx * s + dz * co, l = dx * co - dz * s, dy = S[k].y + ry - y; if (dy < -.4f || dy > 1.5f || fabsf(f) > hc + .15f || fabsf(l) > hl + .1f) continue; { float ex = vx * .55f - S[k].vx, ez = vz * .55f - S[k].vz; if (ex * vx + ez * vz <= 0) break; impulso(k, rx, ry, rz, ex * .5f, .5f + v * .03f, ez * .5f); if (S[k].t > 1) somEm("poste", 45, S[k].x, S[k].z); S[k].t = .3f; } break; } continue; }
        if (!S[k].d || !S[k].tipo || S[k].tipo == 4 || fabsf(S[k].y - y - .5f) > 1.3f) continue; float dx = S[k].x - x, dz = S[k].z - z, f = dx * s + dz * co, l = dx * co - dz * s, rr = (S[k].hx + S[k].hz) * .5f; if (fabsf(f) > hc + rr || fabsf(l) > hl + rr) continue; float ex = vx * 1.1f - S[k].vx, ez = vz * 1.1f - S[k].vz; if (ex * vx + ez * vz <= 0) continue; impulso(k, -vx / v * rr, y + .45f - S[k].y, -vz / v * rr, ex * (S[k].tipo == 1 ? 1 : .8f), .6f + v * .08f, ez * (S[k].tipo == 1 ? 1 : .8f)); S[k].t = 0; somEm("lixeira", 60, S[k].x, S[k].z); }
    for (iy = (int)floorf((-z - hc) / T); iy <= (int)floorf((-z + hc) / T); iy++) for (ix = (int)floorf((x - hc) / T); ix <= (int)floorf((x + hc) / T); ix++) {
        int c = chunkEm(ix, iy); if (c < 0 || colEst[c] != 2 || !ch[c].ok[0]) continue; /* sem o detalhe na tela o objeto nao aparece: nao bate */
        Col *q = (Col *)col[c]; Obj *o = objs(c); u8 *cai = caidos(c); float ox = ci[c].ix * T, oz = -ci[c].iy * T;
        for (i = 0; i < q->no; i++, o++) {
            if (cai[i >> 3] >> (i & 7) & 1 || o->y > y + 1.4f || o->y + o->h * .05f < y + .15f) continue;
            float mx, mz, hx, hz; caixaObj(o, ox, oz, &mx, &mz, &hx, &hz); float dx = mx - x, dz = mz - z, f = dx * s + dz * co, l = dx * co - dz * s, rr = (hx > hz ? hx : hz) * .9f; if (fabsf(f) > hc + rr || fabsf(l) > hl + rr) continue;
            if (soLeves && (o->tipo != 1 || o->h > 24)) continue; /* a pe: so caixa e lixeira pequenas; banco, poste e objeto grande nao se mexem */
            cai[i >> 3] |= 1 << (i & 7); if (o->_) extraCaiu(o, ox, oz); objetosCaidos++; sobra *= o->tipo == 0 ? .93f : o->tipo == 1 ? .98f : .94f; /* derrubar poste tira pouco da velocidade, como no GTA */
            Obj pil[8]; const Obj *todo = o; int ip, npil = ehPilha(c, i) ? separa(c, o, pil, soLeves ? 5 : 8) : 0;
            for (ip = 0; ip < (npil > 1 ? npil : 1); ip++) { const Obj *o = npil > 1 ? &pil[ip] : todo;
            int m = 0; float velho = -1; for (k = 0; k < NSOLTO; k++) { if (!S[k].d) { m = k; break; } if (S[k].t > velho) { velho = S[k].t; m = k; } } larga(m);
            arranca(c, o, m); if (!ip) somEm(o->tipo == 1 ? "lixeira" : "poste", soLeves ? 55 : 90, mx, mz); if (!S[m].d) continue; if (npil > 1) { caixaObj(o, ox, oz, &mx, &mz, &hx, &hz); dx = mx - x; dz = mz - z; l = dx * co - dz * s; }
            S[m].tipo = o->tipo; S[m].x = mx; S[m].z = mz; S[m].y = o->y; S[m].h = o->h * .05f; S[m].dx = vx / v; S[m].dz = vz / v; S[m].ang = 0; S[m].t = 0; S[m].chao = 0;
            S[m].par = 0; if (o->tipo == 0) { /* r85: poste quebra no pe e cai como corpo rigido, com o braco e tudo; a base sai com o carro e o alto vem atras */ S[m].tipo = 4; S[m].hx = S[m].hz = .11f; S[m].bx = -2 * o->dx * .04f; S[m].bz = -2 * o->dz * .04f; S[m].y = o->y + S[m].h * .5f + .02f; S[m].q[0] = S[m].q[1] = S[m].q[2] = 0; S[m].q[3] = 1; S[m].quieto = 0; { float w_ = .45f + v * .035f, u_ = v > 24 ? 24 : v; S[m].w[0] = S[m].dz * w_; S[m].w[1] = l * .15f; S[m].w[2] = -S[m].dx * w_; S[m].vx = S[m].dx * u_ * .22f; S[m].vz = S[m].dz * u_ * .22f; S[m].vy = .3f + u_ * .03f; }
                apagaTodas(c, o, 2); { int a_, b_, n_; for (a_ = -1; a_ <= 1; a_++) for (b_ = -1; b_ <= 1; b_++) { /* o braco que passa da divisa do chunk cai junto */ int c2; float X = o->x / 256.0f - a_ * T, Z = o->z / 256.0f + b_ * T; Obj o2 = *o; if ((!a_ && !b_) || X + o->hx * .02f < 0 || X - o->hx * .02f > T || Z - o->hz * .02f > 0 || Z + o->hz * .02f < -T) continue; c2 = chunkEm(ix + a_, iy + b_); if (c2 < 0 || !ch[c2].ok[0] || fabsf(X) > 126 || fabsf(Z) > 126) continue; o2.x = (s16)(X * 256); o2.z = (s16)(Z * 256); for (n_ = 0; n_ < NSOLTO && S[n_].d; n_++); if (n_ == NSOLTO) { arranca(c2, &o2, -1); continue; } arranca(c2, &o2, n_); if (S[n_].d) { S[n_].par = m + 1; S[n_].tipo = 4; S[n_].t = 0; S[n_].chao = 0; } } } }
            else { /* vira uma caixa rigida: a batida empurra no ponto de contato e ela roda conforme a altura desse ponto */
                float kf = soLeves ? .7f : o->tipo == 1 ? 1.1f : .75f, alt = (soLeves ? .8f : .45f) + y - (o->y + S[m].h * .5f), lim = S[m].h * .45f; if (alt > lim) alt = lim; if (alt < -lim) alt = -lim;
                S[m].hx = o->hx * .02f; S[m].hz = o->hz * .02f; if (S[m].hx < .05f) S[m].hx = .05f; if (S[m].hz < .05f) S[m].hz = .05f; S[m].y = o->y + S[m].h * .5f; S[m].q[0] = S[m].q[1] = S[m].q[2] = 0; S[m].q[3] = 1; S[m].w[0] = S[m].w[1] = S[m].w[2] = 0; S[m].quieto = 0; S[m].vx = S[m].vy = S[m].vz = 0;
                impulso(m, -S[m].dx * S[m].hx + co * l * -.35f, alt, -S[m].dz * S[m].hz + s * l * .35f, vx * kf + l * co * .8f, soLeves ? .4f : (o->tipo == 1 ? 1.4f : .6f) + v * .1f + ip * .25f, vz * kf - l * s * .8f);
                { /* a parte que ficou na malha do chunk vizinho some junto */ int a_, b_; for (a_ = -1; a_ <= 1; a_++) for (b_ = -1; b_ <= 1; b_++) { int c2; if ((!a_ && !b_) || (a_ && (a_ < 0 ? mx - ox - S[m].hx > .1f : mx - ox + S[m].hx < T - .1f)) || (b_ && (b_ > 0 ? oz - mz + S[m].hz < T - .1f : oz - mz - S[m].hz > .1f))) continue; c2 = chunkEm(ix + a_, iy + b_); if (c2 >= 0 && ch[c2].ok[0]) { Obj o2 = *o; o2.x = o->x - a_ * (int)(T * 256); o2.z = o->z + b_ * (int)(T * 256); arranca(c2, &o2, -1); } } }
            }
            }
            if (npil > 1) arranca(c, todo, -1); /* restos miudos da pilha */
        }
    }
    return sobra;
}
/* r76: explosao: arranca o que esta em volta e joga para longe e para cima, mais forte quanto mais perto; caixa leve voa mais que banco e poste */
int objetosVoaram;
int objetoPerto(float x, float y, float z, int tipo, float *o_) { int c, i; float md = 60 * 60, d; int ix, iy, a_, b_, tem = 0; ix = (int)floorf(x / T); iy = (int)floorf(-z / T); for (a_ = -1; a_ <= 1; a_++) for (b_ = -1; b_ <= 1; b_++) { c = chunkEm(ix + a_, iy + b_); if (c < 0 || colEst[c] != 2 || !ch[c].ok[0]) continue; { Col *q = (Col *)col[c]; Obj *o = objs(c); float ox = ci[c].ix * T, oz = -ci[c].iy * T, mx, mz, hx, hz; for (i = 0; i < q->no; i++, o++) { if (o->tipo != tipo || fabsf(o->y - y) > 1.5f) continue; caixaObj(o, ox, oz, &mx, &mz, &hx, &hz); d = (mx - x) * (mx - x) + (mz - z) * (mz - z); if (d < md) { md = d; o_[0] = mx; o_[1] = o->y; o_[2] = mz; tem = 1; } } } } return tem; } /* teste */
/* bancada: luzes de semaforo perto e o objeto dono de cada uma */
int luzesLista(float x, float z, char *r) { int c, i, j, n = 0, o_ = 0; u32 l, s; for (c = 0; c < nch; c++) { MalhaI *m = &ci[c].m[0]; u8 *b = ch[c].d[0]; float ox = ci[c].ix * T, oz = -ci[c].iy * T; if (!ch[c].ok[0] || !b || fabsf(ox + T / 2 - x) > 90 || fabsf(oz - T / 2 - z) > 90) continue; { float ey = ci[c].b[4] - ci[c].y0 > 254 ? 64 : 128; Parte *a = (Parte *)b; Lote *lt = (Lote *)(a + m->np); int np8 = 0, nt = 0; for (i = 0; i < m->np; i++) { if (!(a[i].fl & 8)) continue; np8++; for (l = a[i].ini; l < a[i].ini + a[i].n; l++) { s16 *v = (s16 *)(b + lt[l].off); for (s = 0; s + 2 < lt[l].n; s += a[i].fl >> 15 ? 1 : 3) { s16 *t = v + s * 4; float e[3]; nt++; for (j = 0; j < 3; j++) { int p = t[j], q = t[j]; if (t[4 + j] < p) p = t[4 + j]; if (t[4 + j] > q) q = t[4 + j]; if (t[8 + j] < p) p = t[8 + j]; if (t[8 + j] > q) q = t[8 + j]; e[j] = (p + q) * .5f; } e[0] = ox + e[0] / 512; e[1] = ci[c].y0 + e[1] / ey; e[2] = oz + e[2] / 512; if (n < 14 && s % 6 == 0 && (e[0] - x) * (e[0] - x) + (e[2] - z) * (e[2] - z) < 3600) { n++; o_ += sprintf(r + o_, "luz %.1f %.1f %.1f\n", e[0], e[1], e[2]); } } } } o_ += sprintf(r + o_, "chunk %d: partes 8: %d, triangulos %d, estado col %d objetos %d\n", c, np8, nt, colEst[c], colEst[c] == 2 ? ((Col *)col[c])->no : -1);
    if (colEst[c] == 2) { Obj *o = objs(c); for (i = 0; i < ((Col *)col[c])->no; i++, o++) if (!o->tipo && o->h > 130 && o->h < 150 && (o->hx > 90 || o->hz > 90) && n < 40) { n++; o_ += sprintf(r + o_, "  sem? %.1f %.1f %.1f h %.1f hx %.1f hz %.1f extra %d\n", ox + o->x / 256.0f, o->y, oz + o->z / 256.0f, o->h * .05f, o->hx * .02f, o->hz * .02f, o->_); } } } } return o_; }
/* bancada: o poste ainda de pe mais perto com braco de pelo menos b metros */
int objetosGrande(float x, float y, float z, float b, float *o_) { int c, i, n = 0; float md = 1e9f; for (c = 0; c < nch; c++) { if (!colEst || colEst[c] != 2 || !ch[c].ok[0]) continue; Col *q = (Col *)col[c]; Obj *o = objs(c); u8 *cai = caidos(c); float ox = ci[c].ix * T, oz = -ci[c].iy * T, mx, mz, hx, hz, d, l; for (i = 0; i < q->no; i++, o++) { if (o->tipo || cai[i >> 3] >> (i & 7) & 1 || fabsf(o->y - y) > 2) continue; caixaObj(o, ox, oz, &mx, &mz, &hx, &hz); l = 2 * .04f * sqrtf(o->dx * o->dx + o->dz * o->dz); if (l < b || o->h < 60) continue; if (b < 0) { int n0 = luzesApagadas, n1; contaLuz = 8; apagaTodas(c, o, 0); contaLuz = 0; n1 = luzesApagadas - n0; luzesApagadas = n0; if (!n1) continue; } d = (mx - x) * (mx - x) + (mz - z) * (mz - z); if (d < md) { md = d; o_[0] = mx; o_[1] = o->y; o_[2] = mz; o_[3] = o->h * .05f; o_[4] = l; o_[5] = 0; n = 1; } } } return n; }
void objetosJoga(float x, float y, float z, float raio) {
    int k; if (interior) return; for (k = 0; k < 8; k++) { float a = k * PI / 4, s = sinf(a), c = cosf(a); objetosBate(x + s * 2.1f, y, z + c * 2.1f, a, 1.7f, .85f, s * 9, c * 9); }
    for (k = 0; k < NSOLTO; k++) { float dx, dz, d, f; if (!S[k].d || !S[k].tipo || S[k].par) continue; dx = S[k].x - x; dz = S[k].z - z; d = sqrtf(dx * dx + dz * dz) + .05f; if (d > raio || fabsf(S[k].y - y) > 4) continue; f = (1 - d / (raio + 1.5f)) * (S[k].tipo == 1 ? 1 : .6f);
        S[k].vx = S[k].vy = S[k].vz = 0; impulso(k, -dx / d * S[k].hx, -S[k].h * .3f, -dz / d * S[k].hz, dx / d * 10 * f, 2 + 8 * f, dz / d * 10 * f); S[k].t = 0; objetosVoaram++; }
}
static void rotQ(const float *q, float *R) { float x = q[0], y = q[1], z = q[2], w = q[3]; R[0] = 1 - 2 * (y * y + z * z); R[1] = 2 * (x * y - z * w); R[2] = 2 * (x * z + y * w); R[3] = 2 * (x * y + z * w); R[4] = 1 - 2 * (x * x + z * z); R[5] = 2 * (y * z - x * w); R[6] = 2 * (x * z - y * w); R[7] = 2 * (y * z + x * w); R[8] = 1 - 2 * (x * x + y * y); }
/* caixa rigida: gravidade, os oito cantos contra o chao com atrito, paredes, e umas contra as outras; dorme quando para */
static void rigidoAnda(int k, float dt) {
    typeof(S[0]) *o = &S[k]; float hx = o->hx, hy = o->h * .5f, hz = o->hz, ii = invI(k), g, R[9]; int p, e, n;
    { float nx = o->x + o->vx * dt, nz = o->z + o->vz * dt, ax = nx, az = nz; semObjetos = 1; paredes(&ax, o->tipo == 4 ? o->y - .8f : o->y - hy, &az); semObjetos = 0; if (fabsf(ax - nx) + fabsf(az - nz) > .02f) { float ex = ax - nx, ez = az - nz, l = sqrtf(ex * ex + ez * ez), vn = (o->vx * ex + o->vz * ez) / l; if (vn < 0) { if (vn < -2) somEm("lixeira", 45, o->x, o->z); impulso(k, -ex / l * hx, 0, -ez / l * hz, -1.3f * vn * ex / l, 0, -1.3f * vn * ez / l); } } o->x = ax; o->z = az; }
    for (n = 0; n < NSOLTO && o->tipo != 4; n++) { /* encosta nas outras soltas */ if (n == k || !S[n].d || !S[n].tipo || S[n].tipo == 4) continue; float a = S[n].x - o->x, b = S[n].z - o->z, c = S[n].y - o->y, r_ = (hx + hz + S[n].hx + S[n].hz) * .5f, d = a * a + b * b; if (d > r_ * r_ || fabsf(c) > (o->h + S[n].h) * .45f) continue; d = sqrtf(d) + .01f; a /= d; b /= d; float vn = (o->vx - S[n].vx) * a + (o->vz - S[n].vz) * b, pen = (r_ - d) * .25f; o->x -= a * pen; o->z -= b * pen; if (vn > .1f) { impulso(n, -a * S[n].hx, 0, -b * S[n].hz, a * vn * .6f, vn * .05f, b * vn * .6f); impulso(k, a * hx, 0, b * hz, -a * vn * .6f, 0, -b * vn * .6f); } }
    g = chao(o->x, o->z, o->y + .6f); if (g < -1e8f) g = -1e9f;
    for (p = 0; p < 2; p++) {
        float h = dt * .5f, fundo = 0; int toca = 0; const int braco = o->tipo == 4 && o->bx * o->bx + o->bz * o->bz > .3f; o->vy -= 10.5f * h; o->y += o->vy * h;
        { float *q = o->q, a = o->w[0] * h * .5f, b = o->w[1] * h * .5f, c = o->w[2] * h * .5f, x = q[0], y = q[1], z = q[2], w = q[3], l; q[0] += a * w + b * z - c * y; q[1] += b * w + c * x - a * z; q[2] += c * w + a * y - b * x; q[3] -= a * x + b * y + c * z; l = 1 / sqrtf(q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3]); for (e = 0; e < 4; e++) q[e] *= l; }
        rotQ(o->q, R);
        for (e = 0; e < 8 + braco; e++) {
            float a = e == 8 ? o->bx : e & 1 ? hx : -hx, b = e == 8 ? hy * .9f : e & 2 ? hy : -hy, c = e == 8 ? o->bz : e & 4 ? hz : -hz, rx = R[0] * a + R[1] * b + R[2] * c, ry = R[3] * a + R[4] * b + R[5] * c, rz = R[6] * a + R[7] * b + R[8] * c, pen = g - (o->y + ry); if (pen < 0) continue; toca++; if (pen > fundo) fundo = pen;
            float ux = o->vx + o->w[1] * rz - o->w[2] * ry, uy = o->vy + o->w[2] * rx - o->w[0] * rz, uz = o->vz + o->w[0] * ry - o->w[1] * rx; if (uy >= 0) continue;
            float jn = -(uy < -1.2f ? 1.28f : 1) * uy / (1 + ii * (rx * rx + rz * rz)), ut = sqrtf(ux * ux + uz * uz), jt = 0; if (uy < -2.2f && p == 0) somEm(o->tipo == 4 ? "poste" : "lixeira", uy < -5 ? 60 : 30, o->x, o->z);
            if (ut > 1e-3f) { jt = ut / (1 + ii * (ry * ry + .5f * (rx * rx + rz * rz))); if (jt > .55f * jn) jt = .55f * jn; jt /= ut; }
            { float jx = -ux * jt, jz = -uz * jt; o->vx += jx; o->vy += jn; o->vz += jz; o->w[0] += (ry * jz - rz * jn) * ii; o->w[1] += (rz * jx - rx * jz) * ii; o->w[2] += (rx * jn - ry * jx) * ii; }
        }
        if (toca) { float a = 1 - 2.5f * h; o->y += fundo * .6f; o->vx *= a; o->vz *= a; for (e = 0; e < 3; e++) o->w[e] *= 1 - 3 * h; }
        if (o->vx * o->vx + o->vy * o->vy + o->vz * o->vz + (o->w[0] * o->w[0] + o->w[1] * o->w[1] + o->w[2] * o->w[2]) * .2f < .08f) o->quieto += h; else o->quieto = 0;
    }
    if (o->quieto > .35f) { o->chao = 1; o->vx = o->vy = o->vz = o->w[0] = o->w[1] = o->w[2] = 0; }
}
void soltosDesenha(float dt) {
    int k; if (interior) return;
    for (k = 0; k < NSOLTO; k++) {
        if (!S[k].d) continue; if (S[k].par) { S[k].x = S[S[k].par - 1].x; S[k].z = S[S[k].par - 1].z; } S[k].t += dt; float ex = S[k].x - cx, ez = S[k].z - cz; if (ex * ex + ez * ez > 90 * 90 || S[k].t > 120) { larga(k); continue; }
        if (S[k].par) { if (!S[S[k].par - 1].d) larga(k); else malhaSolta(S[k].d, S[k].np, S[S[k].par - 1].W); continue; }
        if (S[k].tipo == 0) { if (S[k].ang < 1.5f) { S[k].giro += 4.5f * sinf(S[k].ang + .05f) * dt; S[k].ang += S[k].giro * dt; if (S[k].ang >= 1.5f) { S[k].ang = 1.5f; somEm("poste", 60, S[k].x, S[k].z); } } }
        else { if (!S[k].chao) rigidoAnda(k, dt); if (S[k].y < -60) { larga(k); continue; }
            float R[9]; rotQ(S[k].q, R); float hm = S[k].h * .5f, W[12] = {R[0], R[1], R[2], S[k].x - R[1] * hm, R[3], R[4], R[5], S[k].y - R[4] * hm, R[6], R[7], R[8], S[k].z - R[7] * hm}; memcpy(S[k].W, W, sizeof W); malhaSolta(S[k].d, S[k].np, W); continue; }
        /* gira em torno do eixo deitado perpendicular a batida; os leves giram pelo meio */
        float c = cosf(S[k].ang), s = sinf(S[k].ang), ux = S[k].dz, uz = -S[k].dx, i_ = 1 - c, hm = 0;
        float R[9] = {c + ux * ux * i_, -uz * s, ux * uz * i_, uz * s, c, -ux * s, ux * uz * i_, ux * s, c + uz * uz * i_};
        float W[12] = {R[0], R[1], R[2], S[k].x - R[1] * hm, R[3], R[4], R[5], S[k].y - R[4] * hm, R[6], R[7], R[8], S[k].z - R[7] * hm};
        malhaSolta(S[k].d, S[k].np, W);
    }
}
int soltosN(float *w) { int k, n = 0; w[0] = w[1] = 0; w[2] = 1e9f; w[3] = -1e9f; for (k = 0; k < NSOLTO; k++) if (S[k].d && S[k].tipo && !S[k].par) { float g = fabsf(S[k].w[0]) + fabsf(S[k].w[1]) + fabsf(S[k].w[2]); n++; w[0] += S[k].chao; if (g > w[1]) w[1] = g; if (S[k].y < w[2]) w[2] = S[k].y; if (S[k].y > w[3]) w[3] = S[k].y; } return n; } /* teste */
/* teste: o objeto de um tipo mais perto do jogador, na rua */
int objetoTeste(int tipo, float *x, float *y, float *z, int *t) {
    int c, i; float md = 60 * 60; *t = tipo; for (c = 0; c < nch; c++) { if (colEst[c] != 2) continue; Col *q = (Col *)col[c]; Obj *o = objs(c); for (i = 0; i < q->no; i++, o++) { float mx, mz, a, b; if (o->tipo != tipo || fabsf(o->y - py) > 1.5f || caidos(c)[i >> 3] >> (i & 7) & 1) continue; caixaObj(o, ci[c].ix * T, -ci[c].iy * T, &mx, &mz, &a, &b); float d = (mx - px) * (mx - px) + (mz - pz) * (mz - pz); if (d < md) { md = d; *x = mx; *y = o->y; *z = mz; } } } return md < 3600;
}

#include "engine.h"
/* arvores de longe: onde o pedaco da cidade ainda nao tem o detalhe (a arvore de verdade), uma imagem da arvore virada para a camera.
   ARVORES.DAT (tools/trees.py): as imagens sao fotos de lado dos modelos do jogo; as posicoes, as do mapa. */
int texNovo(void); extern float fogA, fogB, trocaAgora, M[3][4];
typedef struct { float alt, larg, base, _; } TipoA; typedef struct { float x, y, z; u32 tipo; } Arv;
static u8 *dados; static TipoA *tipo_; static Arv *arv; static u32 *ini, ntipo, narv, nx, nz; static float gx0, gz0, gcel; static int blk[16], tw_[16], th2[16];
int arvoresVistas, arvoresDesliga;
void arvoresInicia(void) {
    u32 k; u8 *p; if (!(dados = leTudo("ARVORES.DAT"))) return; { u32 *h = (u32 *)dados; float *f = (float *)dados; ntipo = h[0]; narv = h[1]; gx0 = f[2]; gz0 = f[3]; nx = h[4]; nz = h[5]; gcel = f[6]; }
    if (ntipo > 16) { ntipo = 0; return; }
    tipo_ = (TipoA *)(dados + 32); p = (u8 *)(tipo_ + ntipo);
    for (k = 0; k < ntipo; k++) { TexD *x = (TexD *)p; x->id = texNovo(); tw_[k] = x->w; th2[k] = x->h; p += texPega(x); manda(); espera(); blk[k] = tblk[x->id] >= 0 ? tblk[x->id] + BLOCO_TEX : -1; }
    ini = (u32 *)p; arv = (Arv *)(ini + nx * nz + 1);
}
static void umA(const Arv *a, float W) {
    const TipoA *t = &tipo_[a->tipo]; float y0 = a->y + t->base, y1 = y0 + t->alt; int b = blk[a->tipo]; if (b < 0) return;
    float X = (M[0][0] * a->x + M[0][1] * y0 + M[0][2] * a->z + M[0][3]) / W, Yb = (M[1][0] * a->x + M[1][1] * y0 + M[1][2] * a->z + M[1][3]) / W, Yt = (M[1][0] * a->x + M[1][1] * y1 + M[1][2] * a->z + M[1][3]) / W;
    float rx = t->larg * .5f * 332.5f * telaX * LARG / 512 / W, x0 = LARG / 2 + X - rx, x1 = LARG / 2 + X + rx, ya = ALT / 2 + Yt, yb = ALT / 2 + Yb;
    if (x1 < 0 || x0 > LARG || yb < 0 || ya > ALT || yb - ya < 2) return;
    int F = (int)(fogA - W * fogB); if (F > 255) F = 255; if (F < 0) F = 0;
    union { float f; u32 i; } u0 = {.5f / tw_[a->tipo]}, v0 = {.5f / th2[a->tipo]}, u1 = {1 - .5f / tw_[a->tipo]}, v1 = {1 - .5f / th2[a->tipo]}; u64 Z = (u64)(u32)(16000000.0f * PERTO / W) << 32 | (u64)F << 56;
#define XY_(x, y) ((u64)(u16)((2048 - LARG / 2 + (x)) * 16) | ((u64)(u16)((2048 - ALT / 2 + (y)) * 16) << 16))
    cabe(16); ad(11); REG(0x3F, 0); REG(0x08, 5); REG(0x47, 1 | (6 << 1) | (0x40 << 4) | (1ull << 16) | (2ull << 17)); /* so o que tem folha (alfa) entra, e escreve profundidade */
    REG(0x06, (u64)b | (2ull << 14) | (0x14ull << 20) | ((u64)lg(tw_[a->tipo]) << 26) | ((u64)lg(th2[a->tipo]) << 30) | (1ull << 34) | ((u64)(b + vaoT4(tw_[a->tipo], th2[a->tipo]) - 1) << 37) | (1ull << 61));
    REG(0x00, 6 | (1 << 4) | (1 << 5)); REG(0x01, 0x80808080ull | 0x3f80000000000000ull); REG(0x02, (u64)u0.i | (u64)v0.i << 32); REG(0x04, XY_(x0, ya) | Z); REG(0x02, (u64)u1.i | (u64)v1.i << 32); REG(0x04, XY_(x1, yb) | Z); REG(0x08, 0);
    arvoresVistas++;
}
void arvoresDesenha(float longe) {
    int i, j, i0, i1, j0, j1, n = 0; u32 k; float perto2 = (trocaAgora > 40 ? trocaAgora : 40) * (trocaAgora > 40 ? trocaAgora : 40) * .5f, longe2 = longe * longe; arvoresVistas = 0; if (!arv || interior || arvoresDesliga) return;
    i0 = (int)((cx - longe - gx0) / gcel); i1 = (int)((cx + longe - gx0) / gcel); j0 = (int)((cz - longe - gz0) / gcel); j1 = (int)((cz + longe - gz0) / gcel);
    if (i0 < 0) i0 = 0; if (j0 < 0) j0 = 0; if (i1 >= (int)nx) i1 = nx - 1; if (j1 >= (int)nz) j1 = nz - 1;
    for (j = j0; j <= j1; j++) for (i = i0; i <= i1; i++) for (k = ini[j * nx + i]; k < ini[j * nx + i + 1] && n < 400; k++) {
        const Arv *a = &arv[k]; float dx = a->x - cx, dz = a->z - cz, d2 = dx * dx + dz * dz; if (d2 < perto2 || d2 > longe2) continue;
        float W = M[2][0] * a->x + M[2][1] * (a->y + 4) + M[2][2] * a->z + M[2][3]; if (W < 20) continue;
        int c = chunkEm((int)floorf(a->x / T), (int)floorf(-a->z / T)); if (c < 0 || !ch[c].ok[1] || ch[c].ok[0]) continue; /* so onde a cidade simplificada (o chao de longe) ja esta e o detalhe (a arvore de verdade) ainda nao */
        umA(a, W); n++;
    }
    cabe(3); ad(1); REG(0x47, (1ull << 16) | (2ull << 17));
}

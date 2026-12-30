/* reacao a tiro: clipes aditivos do proprio jogo (dam_ad: frente, costas, esquerda e direita), somados ao movimento que a pessoa ja esta fazendo.
   Quem leva o tiro continua andando, mirando e atirando; a fisica do corpo inteiro (ragdoll.c) fica para morte, explosao, atropelamento e tiro muito forte */
#include "model.h"
static struct { u32 nc, nq, no; float dur; char nome[9][16]; s16 q[4][11][9][4]; } *F;
void flinchInicia(void) { F = (void *)leTudo("FLINCH.DAT"); if (F && (F->nc != 4 || F->nq != 11 || F->no != 9)) { free(F); F = 0; } }
int flinchTem(void) { return F != 0; }
/* (dx, dz): para onde a bala vai, no mundo; r: rumo do corpo; k: forca (1 = a do jogo) */
void flinchPoe(Pose *s, float r, float dx, float dz, float k) {
    float l = sqrtf(dx * dx + dz * dz) + 1e-6f, f = -(dx * sinf(r) + dz * cosf(r)) / l, d = -(-dx * cosf(r) + dz * sinf(r)) / l; if (!F || s->boneco) return; /* f > 0: atingido pela frente; d > 0: pela direita */
    if (s->fliK > 0 && s->fliT < .10f) { if (k > s->fliK) s->fliK = k; return; } /* rajada: nao recomeca a cada bala, senao o corpo treme */
    s->fliC = fabsf(f) >= fabsf(d) ? (f > 0 ? 0 : 1) : d < 0 ? 2 : 3; s->fliK = k > 1.5f ? 1.5f : k; s->fliT = 0; s->fliN = quadroN;
}
/* prepara o quadro: devolve 0 se nao ha reacao; senao deixa em o[] o osso de cada desvio (em ordem) e em q[] o desvio */
int flinchQuadro(const Modelo *m, Pose *s, u8 *o, float (*q)[4]) {
    int i, j, k, n = 0; float u, f; if (!F || s->fliK <= 0) return 0;
    if (s->fliN != (u32)quadroN) { s->fliT += dtQuadro; s->fliN = quadroN; } if (s->fliT >= F->dur) { s->fliK = 0; return 0; }
    u = s->fliT / F->dur * 10; k = (int)u; if (k > 9) k = 9; f = u - k;
    for (i = 0; i < (int)m->nb && n < 9; i++) for (j = 0; j < 9; j++) if (m->usa[i] && !strcmp(m->os[i].nome, F->nome[j])) {
        const s16 *a = F->q[s->fliC][k][j], *b = a + 9 * 4; float v[4], l = 0; int c; for (c = 0; c < 4; c++) v[c] = (a[c] * (1 - f) + b[c] * f) * (c < 3 ? s->fliK : 1); for (c = 0; c < 4; c++) l += v[c] * v[c]; l = 1 / sqrtf(l + 1e-6f);
        for (c = 0; c < 4; c++) q[n][c] = v[c] * l; o[n++] = i; break;
    }
    return n;
}

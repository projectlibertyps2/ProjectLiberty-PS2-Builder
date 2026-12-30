#include "engine.h"
/* cidade simples permanente (etapa A): a cidade inteira numa versao bem grossa, comprimida na RAM (CIDADE.DAT, tools/city.py),
   como os modelos de ilha do GTA III. E uma camada a mais: so aparece nos chunks que ainda nao tem nem a malha de longe nem o detalhe,
   e some sozinha quando eles chegam do disco. Os bairros perto da camera sao abertos num cache pequeno; nada e lido do disco depois da partida. */
int texNovo(void); int lzDescomprime(const u8 *s, u32 cs, u8 *d, u32 rs); void malhaFaixa(const ChunkI *I, int np, u8 *base, int j0, int j1); extern float M[3][4];
typedef struct { s16 ix, iy; float y0, y1; u32 ini, cs, rs, chunk[16]; } BairroS;
/* r87: so a tabela e os blocos de 512 m em volta da camera ficam na memoria (o arquivo inteiro eram 2,4 MB parados, que agora vao para o detalhe perto do jogador) */
int pedePedaco(const char *nome, u32 off, int n, void *dest, volatile int *estado), leParte(const char *nome, u32 off, u32 n, u8 *dest);
#define NBLK 160
static struct { s16 x, y; u32 a, z, pos; u8 *d; int est; volatile int pv; } bk[NBLK]; static int nbk; static u32 blobIni; static s16 *deBk; /* est: 0 fora, 1 lendo, 2 pronto */
static u8 *dados, *blob; static int texBranca; static BairroS *br; static int nbr, bx0, by0, nbx, nby; static s16 *grade_;
#define NCACHE 72
static struct { int b; u8 *d; u32 uso; } cache[NCACHE]; static u32 relogio;
int cidadeSimplesVistas;
void cidadeSimplesInicia(void) {
    int i; TexD *t; static u32 cab_[512] __attribute__((aligned(64))); if (!leParte("CIDADE.DAT", 0, 2048, (u8 *)cab_)) return;
    if (cab_[1] == 0x454C4954) { u32 n_ = (cab_[2] + 63) & ~63; blobIni = cab_[2]; if (!(dados = memalign(64, n_ + 64)) || !leParte("CIDADE.DAT", 0, blobIni, dados)) { dados = 0; return; } } else if (!(dados = leTudo("CIDADE.DAT"))) return;
    nbr = ((u32 *)dados)[0]; t = (TexD *)(dados + 16); t->id = texBranca = texNovo(); texPega(t); manda(); espera();
    br = (BairroS *)(dados + 16 + ((sizeof(TexD) + 32 + 15) & ~15)); blob = (u8 *)(((u32)(br + nbr) + 15) & ~15);
    { int a0 = 1 << 30, a1 = -(1 << 30), b0 = 1 << 30, b1 = -(1 << 30); for (i = 0; i < nbr; i++) { int x = (br[i].ix - 2) >> 2, y = (br[i].iy - 2) >> 2; if (x < a0) a0 = x; if (x > a1) a1 = x; if (y < b0) b0 = y; if (y > b1) b1 = y; }
      bx0 = a0; by0 = b0; nbx = a1 - a0 + 1; nby = b1 - b0 + 1; if (nbr <= 0 || nbx <= 0 || nby <= 0 || !(grade_ = malloc(nbx * nby * 2))) { nbr = 0; return; } memset(grade_, 0xFF, nbx * nby * 2);
      for (i = 0; i < nbr; i++) grade_[(((br[i].iy - 2) >> 2) - by0) * nbx + (((br[i].ix - 2) >> 2) - bx0)] = i; }
    for (i = 0; i < NCACHE; i++) cache[i].b = -1;
    if (blobIni && (deBk = malloc(nbr * 2))) for (i = 0; i < nbr; i++) { int x = (br[i].ix - 2) >> 4, y = (br[i].iy - 2) >> 4, k; for (k = 0; k < nbk && (bk[k].x != x || bk[k].y != y); k++); if (k == nbk) { if (nbk == NBLK) { deBk[i] = -1; continue; } nbk++; bk[k].x = x; bk[k].y = y; bk[k].a = ~0u; } deBk[i] = k; if (br[i].ini < bk[k].a) bk[k].a = br[i].ini; if (br[i].ini + br[i].cs > bk[k].z) bk[k].z = br[i].ini + br[i].cs; }
}
/* um pedido por vez; o bloco entra a 300 m e sai a 460 m */
static void blocosAnda(void) {
    int i, m = -1; float md = 300; for (i = 0; i < nbk; i++) { float h = T * 8.0f, a = fabsf((bk[i].x * 16 + 8) * T - cx) - h, b = fabsf(-(bk[i].y * 16 + 8) * T - cz) - h, d; if (a < 0) a = 0; if (b < 0) b = 0; d = sqrtf(a * a + b * b);
        if (bk[i].est == 1) { m = i; md = -1; if (bk[i].pv == 1) continue; if (!bk[i].pv && bk[i].pos) { free(bk[i].d); bk[i].d = 0; bk[i].est = 0; m = -2; continue; } if (bk[i].pos >= bk[i].z - bk[i].a) { bk[i].est = 2; m = -2; } }
        else if (bk[i].est == 2) { if (d > 460) { free(bk[i].d); bk[i].d = 0; bk[i].est = 0; } } else if (d < md) { md = d; m = i; } }
    if (m < 0) return; if (!bk[m].est) { if (!(bk[m].d = memalign(64, (bk[m].z - bk[m].a + 2047) & ~2047))) return; bk[m].pos = 0; bk[m].pv = 0; bk[m].est = 1; }
    if (bk[m].pv != 1) { u32 n = bk[m].z - bk[m].a - bk[m].pos; if (n > 65536) n = 65536; if (pedePedaco("CIDADE.DAT", blobIni + bk[m].a + bk[m].pos, n, bk[m].d + bk[m].pos, &bk[m].pv)) bk[m].pos += n; }
}
static const u8 *fonteB(int b) { int k; if (!blobIni) return blob + br[b].ini; if (!deBk || (k = deBk[b]) < 0 || bk[k].est != 2) return 0; return bk[k].d + (br[b].ini - bk[k].a); }
static u8 *abreB(int b, int *novos) { /* malha aberta do bairro, do cache ou descompactada agora (ate 6 por quadro) */
    int i, m = 0; for (i = 0; i < NCACHE; i++) { if (cache[i].b == b) { cache[i].uso = relogio; return cache[i].d; } if (cache[i].uso < cache[m].uso || cache[i].b < 0) m = i; }
    const u8 *f_ = fonteB(b); if (!f_ || *novos >= 6) return 0; (*novos)++;
    if (cache[m].b >= 0) { free(cache[m].d); cache[m].d = 0; cache[m].b = -1; }
    if (!(cache[m].d = memalign(64, br[b].rs))) return 0;
    if (!lzDescomprime(f_, br[b].cs, cache[m].d, br[b].rs)) { free(cache[m].d); cache[m].d = 0; return 0; }
    { Parte *q = (Parte *)cache[m].d; int j; for (j = 0; j < 16; j++) q[j].tex = texBranca; } /* uma parte por chunk, todas com a textura branca */
    cache[m].b = b; cache[m].uso = relogio; return cache[m].d;
}
void cidadeSimplesDesenha(float FOG1) {
    int x, y, X0, X1, Y0, Y1, novos = 0, j; float lim = FOG1 < 700 ? FOG1 : 700, s = sinf(yaw), k = cosf(yaw); cidadeSimplesVistas = 0; if (!nbr) return; if (!interior && blobIni) blocosAnda(); relogio++; { static int v_; int q_; for (q_ = 0; q_ < 4; q_++) { v_ = (v_ + 1) % NCACHE; if (cache[v_].b >= 0 && relogio - cache[v_].uso > 90) { free(cache[v_].d); cache[v_].d = 0; cache[v_].b = -1; cache[v_].uso = 0; } } } /* r83: bairro que ha 3 s nao aparece sai: eram ate 700 KB parados, agora vao para a cidade perto do jogador */ if (interior) return;
    X0 = ((int)floorf((cx - lim) / (T * 4))) - bx0; X1 = ((int)floorf((cx + lim) / (T * 4))) - bx0; Y0 = ((int)floorf((-cz - lim) / (T * 4))) - by0; Y1 = ((int)floorf((-cz + lim) / (T * 4))) - by0;
    if (X0 < 0) X0 = 0; if (Y0 < 0) Y0 = 0; if (X1 >= nbx) X1 = nbx - 1; if (Y1 >= nby) Y1 = nby - 1;
    for (y = Y0; y <= Y1; y++) for (x = X0; x <= X1; x++) {
        int b = grade_[y * nbx + x], quer = 0; if (b < 0) continue; BairroS *B = &br[b];
        float ex = B->ix * T - cx, ez = -B->iy * T - cz, d = sqrtf(ex * ex + ez * ez); if (d > lim + 90) continue; if (d > 100 && ex * s + ez * k < -90) continue; /* atras da camera */
        for (j = 0; j < 16; j++) { u32 c = B->chunk[j]; if (c != 0xFFFFFFFFu && c < (u32)nch && !ch[c].ok[0] && !ch[c].ok[1]) { quer = 1; break; } }
        if (!quer) continue;
        u8 *m = abreB(b, &novos); if (!m) continue;
        ChunkI I; memset(&I, 0, sizeof I); I.ix = B->ix; I.iy = B->iy; I.y0 = B->y0; I.b[4] = B->y1;
        for (j = 0; j < 16; j++) { u32 c = B->chunk[j]; if (c == 0xFFFFFFFFu || c >= (u32)nch || ch[c].ok[0] || ch[c].ok[1]) continue;
            I.ix = B->ix - 2 + (j & 3); I.iy = B->iy - 2 + (j >> 2); malhaFaixa(&I, 16, m, j, j + 1); cidadeSimplesVistas++; } /* cada parte e relativa ao proprio chunk */
    }
}

/* so o pedaco c da cidade simples, para o dissolve de quando ele chega do disco; 0 se nao houver malha aberta */
int cidadeSimplesUm(int c) {
    int novos = 0, j, b, x = (ci[c].ix >> 2) - bx0, y = (ci[c].iy >> 2) - by0; if (!nbr || x < 0 || y < 0 || x >= nbx || y >= nby || (b = grade_[y * nbx + x]) < 0) return 0; BairroS *B = &br[b];
    for (j = 0; j < 16 && B->chunk[j] != (u32)c; j++); if (j == 16) return 0; u8 *m = abreB(b, &novos); if (!m) return 0;
    ChunkI I; memset(&I, 0, sizeof I); I.ix = B->ix - 2 + (j & 3); I.iy = B->iy - 2 + (j >> 2); I.y0 = B->y0; I.b[4] = B->y1; malhaFaixa(&I, 16, m, j, j + 1); return 1; }

/* entrar numa sala: o cache da cidade simplificada sai (ate 72 bairros abertos, espalhados na memoria); reabre sozinho na rua */
void cidadeSimplesSolta(void) { int i; for (i = 0; i < NCACHE; i++) if (cache[i].d) { free(cache[i].d); cache[i].d = 0; cache[i].b = -1; } }

#include "model.h"
extern float M[3][4];
TelaV telaV[8192]; float luzFator = 1; int vidro = 0;
/* numbers of the textures of models, screens and rooms: after the ones of EXTRA.DAT (ntex + 1200 on). Before r88 they started at ntex + 1, went past 1200 and a square of the pause map showed a shop front */
int texNovos; int texNovo(void) { return ntex + 1200 + texExtra + texNovos++; }
/* dedos e rosto de quem nao e o jogador seguem a mao e a cabeca: de 80 ossos sobram uns 25, e mais vertices ficam com um osso so */
/* membros para alcance: braco/antebraco/mao e coxa/canela/pe; parte diz o que cada osso acompanha (1+k segmento de cima, 5+k o de baixo) */
static void membros(Modelo *m) {
    static const char *N_[4][3] = {{"Char_L_UpperArm", "Char_L_Forearm", "Char_L_Hand"}, {"Char_R_UpperArm", "Char_R_Forearm", "Char_R_Hand"}, {"Char_L_Thigh", "Char_L_Calf", "Char_L_Foot"}, {"Char_R_Thigh", "Char_R_Calf", "Char_R_Foot"}};
    static const char *SOLTO[][2] = {{"L_UpperArmRoll", "1"}, {"L_ArmRoll", "1"}, {"R_UpperArmRoll", "2"}, {"R_ArmRoll", "2"}, {"Char_L_ForeTwist", "5"}, {"Char_R_ForeTwist", "6"}};
    u32 i; int k, j;
    for (k = 0; k < 4; k++) for (j = 0; j < 3; j++) { m->memb[k][j] = -1; for (i = 0; i < m->nb; i++) if (!strcmp(m->os[i].nome, N_[k][j])) m->memb[k][j] = i; }
    for (i = 0; i < m->nb; i++) {
        int p_ = m->os[i].pai; m->parte[i] = p_ >= 0 ? m->parte[p_] : 0;
        for (k = 0; k < 4; k++) { if ((int)i == m->memb[k][0]) m->parte[i] = 1 + k; if ((int)i == m->memb[k][1]) m->parte[i] = 5 + k; }
        for (k = 0; k < 6; k++) if (!strcmp(m->os[i].nome, SOLTO[k][0])) m->parte[i] = SOLTO[k][1][0] - '0';
    }
}
/* gira os ossos marcados em torno de c pela menor rotacao que leva a em b */
static void leva(const Modelo *m, Pose *s, int p1, int p2, const float *c, const float *a, const float *b) {
    float la = sqrtf(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]) + 1e-6f, lb = sqrtf(b[0] * b[0] + b[1] * b[1] + b[2] * b[2]) + 1e-6f, u[3], v[3], w[3], R[9]; int i, j; u32 k;
    for (i = 0; i < 3; i++) { u[i] = a[i] / la; v[i] = b[i] / lb; }
    w[0] = u[1] * v[2] - u[2] * v[1]; w[1] = u[2] * v[0] - u[0] * v[2]; w[2] = u[0] * v[1] - u[1] * v[0];
    float d = u[0] * v[0] + u[1] * v[1] + u[2] * v[2], f = 1 / (1.0001f + d); if (d < -.98f) return;
    R[0] = d + w[0] * w[0] * f; R[1] = w[0] * w[1] * f - w[2]; R[2] = w[0] * w[2] * f + w[1]; R[3] = w[0] * w[1] * f + w[2]; R[4] = d + w[1] * w[1] * f; R[5] = w[1] * w[2] * f - w[0]; R[6] = w[0] * w[2] * f - w[1]; R[7] = w[1] * w[2] * f + w[0]; R[8] = d + w[2] * w[2] * f;
    for (k = 0; k < m->nb; k++) {
        if (!m->usa[k] || (m->parte[k] != p1 && m->parte[k] != p2)) continue;
        float *g = s->G[k], n[12]; for (i = 0; i < 3; i++) g[i * 4 + 3] -= c[i];
        for (i = 0; i < 3; i++) for (j = 0; j < 4; j++) n[i * 4 + j] = R[i * 3] * g[j] + R[i * 3 + 1] * g[4 + j] + R[i * 3 + 2] * g[8 + j];
        for (i = 0; i < 3; i++) n[i * 4 + 3] += c[i];
        memcpy(g, n, sizeof n);
    }
}
static void alcanca(const Modelo *m, Pose *s, int k) {
    const s16 *b = m->memb[k]; float S[3], E_[3], H[3], T_[3], x[3], y[3], z[3]; int i; float w = s->ik[k].peso, a = 0, c = 0, d = 0, pr = 0; if (b[0] < 0 || b[1] < 0 || b[2] < 0) return;
    if (w > 1) w = 1;
    for (i = 0; i < 3; i++) { S[i] = s->G[b[0]][i * 4 + 3]; E_[i] = s->G[b[1]][i * 4 + 3]; H[i] = s->G[b[2]][i * 4 + 3]; T_[i] = H[i] + (s->ik[k].alvo[i] - H[i]) * w; }
    for (i = 0; i < 3; i++) { x[i] = E_[i] - S[i]; a += x[i] * x[i]; c += (H[i] - E_[i]) * (H[i] - E_[i]); y[i] = T_[i] - S[i]; d += y[i] * y[i]; }
    a = sqrtf(a); c = sqrtf(c); d = sqrtf(d) + 1e-5f; for (i = 0; i < 3; i++) y[i] /= d;
    if (d > (a + c) * .995f) d = (a + c) * .995f;
    if (d < fabsf(a - c) + .02f) d = fabsf(a - c) + .02f;
    for (i = 0; i < 3; i++) T_[i] = S[i] + y[i] * d;
    /* cotovelo para baixo e para fora; joelho para a frente */
    float polo[3] = {k == 0 ? -.45f : k == 1 ? .45f : 0, k < 2 ? -.25f : 1, k < 2 ? -.85f : .1f}, l = 0; for (i = 0; i < 3; i++) { polo[i] = polo[i] * w + x[i] / a * (1 - w); pr += polo[i] * y[i]; }
    for (i = 0; i < 3; i++) { z[i] = polo[i] - pr * y[i]; l += z[i] * z[i]; }
    l = sqrtf(l) + 1e-5f;
    float p_ = (a * a - c * c + d * d) / (2 * d), h = a * a - p_ * p_; h = h > 0 ? sqrtf(h) : 0;
    float N_[3], e1[3], e2[3]; for (i = 0; i < 3; i++) { N_[i] = S[i] + y[i] * p_ + z[i] / l * h; e1[i] = N_[i] - S[i]; }
    leva(m, s, 1 + k, 5 + k, S, x, e1);
    for (i = 0; i < 3; i++) { N_[i] = s->G[b[1]][i * 4 + 3]; e1[i] = s->G[b[2]][i * 4 + 3] - N_[i]; e2[i] = T_[i] - N_[i]; }
    leva(m, s, 5 + k, 5 + k, N_, e1, e2);
}
int ossosTodos;
static void simplifica(Modelo *m) {
    u32 i; int j, k; u8 para[96];
    for (i = 0; i < m->nb; i++) {
        int p_ = m->os[i].pai; const char *n = m->os[i].nome; para[i] = i;
        if (p_ >= 0 && para[p_] != p_) para[i] = para[p_];
        else if (strstr(n, "_Finger")) ; /* r78: os dedos se mexem em todo mundo */
        else if (p_ >= 0 && (!strcmp(m->os[p_].nome, "Char_Head") || !strcmp(m->os[p_].nome, "Char_L_Hand") || !strcmp(m->os[p_].nome, "Char_R_Hand"))) para[i] = p_;
        m->usa[i] = ossosTodos || i < 18 || !strcmp(n, "Char_L_Hand") || !strcmp(n, "Char_R_Hand");
    }
    if (!ossosTodos) for (i = 0; i < m->nv; i++) {
        VertP *v = &m->vs[i];
        for (j = 0; j < 4; j++) if (v->w[j]) { v->b[j] = para[v->b[j]]; for (k = 0; k < j; k++) if (v->w[k] && v->b[k] == v->b[j]) { v->w[k] += v->w[j]; v->w[j] = 0; break; } }
        for (j = 1; j < 4; j++) if (v->w[j] > v->w[0]) { u8 a = v->w[0], b = v->b[0]; v->w[0] = v->w[j]; v->b[0] = v->b[j]; v->w[j] = a; v->b[j] = b; }
        for (j = 1; j < 4; j++) if (v->w[j] && v->w[j] < 8) { v->w[0] += v->w[j]; v->w[j] = 0; }
        for (j = 0; j < 4; j++) if (v->w[j]) m->usa[v->b[j]] = 1;
    }
    for (i = m->nb; i-- > 0;) if (m->usa[i] && m->os[i].pai >= 0) m->usa[m->os[i].pai] = 1;
}
/* corpos com o mesmo esqueleto dividem as animacoes: o arquivo repetido traz so "IGUAL" e o nome do original */
static u8 *leAnim_(const char *nome, void *T__, int *n_);
static struct { char nome[16]; u8 *d; } T_[32], P_[64]; static int nT_, np_;
static u8 *leAnim(const char *nome) {
    int i; u8 *d;
    for (i = 0; i < np_; i++) if (!strcmp(P_[i].nome, nome)) return P_[i].d; /* ja pedido antes por este nome (inclusive os "IGUAL"): sem ler de novo */
    d = leAnim_(nome, T_, &nT_); if (d && np_ < 64) { strncpy(P_[np_].nome, nome, 15); P_[np_++].d = d; } return d;
}
/* animacao enxuta: ossos que nunca se mexem ficam uma vez so, e os que nenhum corpo do transito usa (dedos e rosto seguem a mao e a cabeca) nao ficam na RAM.
   A imagem e a mesma; de ~8 MB sobram ~4, e a diferenca vira cidade carregada */
static struct Enx { u8 *d; int na, nd; u8 mp[96], di[96]; s16 fixo[96][4]; s8 *ded; struct { u32 off; u16 n; u8 vivo; } *dc; } *enx[56]; static int nenx;
/* r78: os dedos (43 a 54 e 62 a 73 no esqueleto de 80 ossos) vao a parte, em 4 bytes por osso e metade dos quadros; clipe em que eles nao se mexem guarda um quadro so.
   vivo: andar e ficar parado, onde o jogo trava os dedos: abrem e fecham de leve */
int dedosVelho; /* bancada: 1 = a conta errada da r78 */
#define EDEDO(b) (dedosVelho ? ((b) >= 43 && (b) <= 57) || ((b) >= 65 && (b) <= 76) : ((b) >= 43 && (b) <= 54) || ((b) >= 62 && (b) <= 73)) /* r79: 55 a 57 e 74 a 76 sao as torcoes do braco, nao dedos: abriam e fechavam junto e o braco esticava e torcia */
static void dedosGuarda(struct Enx *e, const u8 *d, const Clipe *c, u32 n, u32 passo) {
    u32 b, i, q, j, tam = 0; int k; s8 *o; static const char *V_[] = {"idle", "walk", "espera", "conversa1", "apressado"};
    e->nd = 0; e->ded = 0; e->dc = 0; for (b = 0; b < 80; b++) if (EDEDO(b)) for (i = 0; i < n && e->mp[b] != 254; i++) for (q = 0; q < c[i].quadros; q++) if (memcmp(d + c[i].off + q * passo + b * 8, e->fixo[b], 8)) { e->mp[b] = 254; e->di[b] = e->nd++; break; }
    if (!e->nd || !(e->dc = calloc(n, sizeof *e->dc))) goto nada;
    for (i = 0; i < n; i++) { int mexe = 0; const u8 *p0 = d + c[i].off;
        for (q = 1; q < c[i].quadros && !mexe; q++) for (b = 43; b < 77; b++) if (e->mp[b] == 254) { const s16 *A = (const s16 *)(p0 + b * 8), *B = (const s16 *)(p0 + q * passo + b * 8); float s_ = 0; for (k = 0; k < 4; k++) s_ += (float)A[k] * B[k]; if (fabsf(s_) < .9994f * 32767 * 32767) { mexe = 1; break; } }
        e->dc[i].off = tam; e->dc[i].n = mexe ? (c[i].quadros + 2) / 2 : 1; if (!mexe) for (k = 0; k < 5; k++) if (!strcmp(c[i].nome, V_[k])) e->dc[i].vivo = 1; tam += e->dc[i].n * e->nd * 4; }
    if (!(e->ded = malloc(tam))) goto nada;
    for (o = e->ded, i = 0; i < n; i++) for (j = 0; j < e->dc[i].n; j++) { q = e->dc[i].n > 1 ? (j * (c[i].quadros - 1) + (e->dc[i].n - 1) / 2) / (e->dc[i].n - 1) : 0;
        for (b = 43; b < 77; b++) if (e->mp[b] == 254) { const s16 *A = (const s16 *)(d + c[i].off + q * passo + b * 8); for (k = 0; k < 4; k++) *o++ = (s8)(A[k] * 127 / 32767); } }
    return;
nada: free(e->dc); e->dc = 0; e->nd = 0; for (b = 0; b < 80; b++) if (e->mp[b] == 254) e->mp[b] = 255; /* sem memoria: ficam parados, como antes */
}
static u8 *enxuga(u8 *d, const char *nome) {
    u32 *h = (u32 *)d, n = h[0], nb = h[1], i, q, b; Clipe *c = (Clipe *)(d + 8); u32 passo = nb * 8 + 24, fim = 0, dst; int k = nenx; u8 *r; if (n < 1 || n > 400 || nb > 96 || nenx >= 56) return d;
    static u32 was[400]; /* r88: a clip may share the block of an earlier one */ for (i = 0; i < n; i++) { was[i] = c[i].off; if (c[i].off < fim) { for (q = 0; q < i && was[q] != was[i]; q++); if (q == i) return d; continue; } if (c[i].off & 3) return d; fim = c[i].off + c[i].quadros * passo; }
    if (!(enx[k] = memalign(16, sizeof **enx))) return d; { const s16 *a = (s16 *)(d + c[0].off); memset(enx[k]->mp, 255, 96); memcpy(enx[k]->fixo, a, nb * 8);
        const int divide = nb == 80 && strcmp(nome, "ANIM.DAT"); if (divide) dedosGuarda(enx[k], d, c, n, passo); else { enx[k]->nd = 0; enx[k]->ded = 0; enx[k]->dc = 0; }
        for (b = 0; b < nb; b++) { if (divide && (EDEDO(b) || (b >= 21 && b <= 37))) continue; /* so os ossos que simplifica() deixa em algum corpo */
            for (i = 0; i < n && enx[k]->mp[b] == 255; i++) for (q = 0; q < c[i].quadros; q++) if (memcmp(d + c[i].off + q * passo + b * 8, a + b * 4, 8)) { enx[k]->mp[b] = 0; break; } } }
    enx[k]->na = 0; for (b = 0; b < nb; b++) if (!enx[k]->mp[b]) enx[k]->mp[b] = enx[k]->na++;
    dst = c[0].off; for (i = 0; i < n; i++) { u32 o = c[i].off; for (q = 0; q < i && was[q] != o; q++); if (q < i) { c[i].off = c[q].off; continue; } c[i].off = dst; for (q = 0; q < c[i].quadros; q++, o += passo) { for (b = 0; b < nb; b++) if (enx[k]->mp[b] < 254) { memmove(d + dst, d + o + b * 8, 8); dst += 8; } memmove(d + dst, d + o + nb * 8, 24); dst += 24; } }
    r = realloc(d, dst); enx[k]->d = r ? r : d; nenx++; return enx[k]->d;
}
static u8 *leAnim_(const char *nome, void *T__, int *n_) {
    struct T__s { char nome[16]; u8 *d; } *T_ = T__; int n = *n_; int i; u8 *d = leTudo(nome); if (!d) return 0;
    for (i = 0; i < n; i++) if (!strcmp(T_[i].nome, nome)) { free(d); return T_[i].d; } /* arquivo completo ja lido antes como original de um "IGUAL" */
    if (!memcmp(d, "IGUAL", 5)) { char o[16]; memcpy(o, d + 16, 16); free(d); for (i = 0; i < n; i++) if (!strcmp(T_[i].nome, o)) return T_[i].d; nome = strcpy(T_[n].nome, o); d = leTudo(nome); } else strcpy(T_[n].nome, nome);
    if (d) d = enxuga(d, nome); if (n < 31) T_[n++].d = d;
    *n_ = n; return d;
}
int modeloTexDepois, modeloSemTex /* the file has no textures: they are the ones of modeloIdFixo, already loaded */, modeloIdFixo = -1; /* modeloIdFixo >= 0: as texturas usam numeros fixos a partir dele (modelo que entra e sai da memoria varias vezes) */
static int modeloLeDe(Modelo *m, u8 *d, const char *anim);
#ifdef MEMWHO
int movesWho(char *o) { int i, k, w = sprintf(o, "MOVES"); for (i = 0; i < nT_; i++) { u32 z = malloc_usable_size(T_[i].d) >> 10, x = 0; for (k = 0; k < nenx; k++) if (enx[k]->d == T_[i].d) x = (sizeof **enx + (enx[k]->ded ? malloc_usable_size(enx[k]->ded) : 0) + (enx[k]->dc ? malloc_usable_size(enx[k]->dc) : 0)) >> 10; w += sprintf(o + w, " %s=%u+%u(%u clips)", T_[i].nome, (unsigned)z, (unsigned)x, T_[i].d ? (unsigned)*(u32 *)T_[i].d : 0); } return w + sprintf(o + w, "\n"); }
#endif
/* r87: the movements of one place leave the memory with it (before, every pack read stayed until the end) */
void animLarga(const char *nome) { int i, k; u8 *d = 0; for (i = 0; i < np_; i++) if (!strcmp(P_[i].nome, nome)) { d = P_[i].d; P_[i] = P_[--np_]; break; } if (!d) return; for (i = 0; i < np_; i++) if (P_[i].d == d) P_[i--] = P_[--np_];
    for (i = 0; i < nT_; i++) if (T_[i].d == d) { T_[i] = T_[--nT_]; break; } for (k = 0; k < nenx; k++) if (enx[k]->d == d) { free(enx[k]->ded); free(enx[k]->dc); free(enx[k]); enx[k] = enx[--nenx]; break; } free(d); }
/* r88: the same, a little each frame: 1 ready, 0 still coming, -1 there is no such file */
int animWant(const char *nome) {
    static struct { char nome[16]; u8 *d; u32 pos, tam; volatile int pv; } W; u32 arqTamanho(const char *); int mapaAbre(u32), i, e = nenx; u8 *d; for (i = 0; i < np_; i++) if (!strcmp(P_[i].nome, nome)) return 1;
    if (W.pv == 1) return 0; if (W.d && W.pos && W.pv != 2) { free(W.d); W.d = 0; return 0; }
    if (W.d && strcmp(W.nome, nome)) { if (W.pos < W.tam) { free(W.d); W.d = 0; } else return 0; }
    if (!W.d) { u32 z; W.tam = arqTamanho(nome); if (!W.tam || np_ >= 64 || nT_ >= 31) return -1; z = (W.tam + 2111) & ~63; if (!(W.d = memalign(64, z)) && mapaAbre(z)) W.d = memalign(64, z); if (!W.d) return 0; strncpy(W.nome, nome, 15); W.pos = 0; W.pv = 0; }
    if (W.pos < W.tam) { u32 n = W.tam - W.pos; if (n > 32768) n = 32768; if (pedePedaco(nome, W.pos, n, W.d + W.pos, &W.pv)) W.pos += n; return 0; }
    d = W.d; W.d = 0; W.pv = 0; if (!memcmp(d, "IGUAL", 5)) { free(d); return leAnim(nome) ? 1 : -1; }
    d = enxuga(d, nome); (void)e; strncpy(T_[nT_].nome, nome, 15); T_[nT_].nome[15] = 0; T_[nT_++].d = d; strncpy(P_[np_].nome, nome, 15); P_[np_].nome[15] = 0; P_[np_++].d = d; return 1;
}
void animPrepara(const char *nome) { leAnim(nome); } /* na partida: as animacoes (e os bilhetes "IGUAL") ficam prontas, sem leitura quando um corpo entra depois */
/* r88: movements that come in a block of memory (mission packs); the block becomes theirs. m receives only the movements */
u8 *animBlock(Modelo *m, u8 *d, const char *name) { int k; static u8 all[96]; if (!d) return 0; d = enxuga(d, name); memset(m, 0, sizeof *m); m->an = d; m->ncl = ((u32 *)d)[0]; m->nb = ((u32 *)d)[1]; m->cl = (Clipe *)(d + 8); for (k = 0; k < 96; k++) all[k] = k; m->na = m->nb; m->mp = all; for (k = 0; k < nenx; k++) if (enx[k]->d == d) { m->na = enx[k]->na; m->mp = enx[k]->mp; m->fixo = enx[k]->fixo[0]; m->enx = enx[k]->nd ? enx[k] : 0; } return d; }
void animBlockFree(u8 *d) { int k; for (k = 0; k < nenx; k++) if (enx[k]->d == d) { free(enx[k]->ded); free(enx[k]->dc); free(enx[k]); enx[k] = enx[--nenx]; break; } free(d); }
int modeloLe(Modelo *m, const char *pers, const char *anim) { u8 *d = leTudo(pers); memset(m, 0, sizeof *m); if (!d) return 0; return modeloLeDe(m, d, anim); }
/* o mesmo, com o arquivo do corpo ja lido num bloco de memoria (leitura em pedacos, sem parar o jogo); o bloco passa a ser do modelo */
int modeloLeMem(Modelo *m, u8 *d, const char *anim) { memset(m, 0, sizeof *m); if (!d) return 0; return modeloLeDe(m, d, anim); }
/* devolve a memoria do corpo (as animacoes sao divididas e ficam); as texturas na VRAM saem antes, por quem as subiu */
void modeloSolta(Modelo *m) { if (!m->os) return; free(m->pos); free(m->inv); free(m->nor); free(m->txb); free((u8 *)m->os - 16); memset(m, 0, sizeof *m); }
/* os movimentos de outro corpo ja carregado (mesmo esqueleto), com a tabela dos dedos */
void modeloAnimDe(Modelo *m, const Modelo *o) { m->an = o->an; m->cl = o->cl; m->ncl = o->ncl; m->na = o->na; m->mp = o->mp; m->fixo = o->fixo; m->enx = o->enx; }
/* troca o arquivo de animacoes de um corpo (mesmo esqueleto) */
int animFalha; /* bancada: 1 = o proximo arquivo de animacao "nao cabe" */
void modeloAnim(Modelo *m, const char *anim) {
    u8 *a_ = anim && !animFalha ? leAnim(anim) : 0; if (!a_ && anim && m->an) return; /* nao coube na memoria: fica com os movimentos que ja tinha. Antes so o ponteiro era zerado e o console travava (Bahama Mamas, foto do usuario, r78) */
    m->an = a_; if (!a_) m->ncl = 0;
    if (m->an && ((u32 *)m->an)[1] == m->nb) { m->ncl = ((u32 *)m->an)[0]; m->cl = (Clipe *)(m->an + 8); { static u8 todos[96]; int k_; for (k_ = 0; k_ < 96; k_++) todos[k_] = k_; m->na = m->nb; m->mp = todos; m->fixo = 0; m->enx = 0; for (k_ = 0; k_ < nenx; k_++) if (enx[k_]->d == m->an) { m->na = enx[k_]->na; m->mp = enx[k_]->mp; m->fixo = enx[k_]->fixo[0]; m->enx = enx[k_]->nd ? enx[k_] : 0; } } }
}
static int modeloLeDe(Modelo *m, u8 *d, const char *anim) {
    u32 i;
    u32 *h = (u32 *)d; if (h[0] > 96 || h[1] > 8192 || h[3] < 1 || h[3] > 8) { free(d); return 0; }
    m->nb = h[0]; m->nv = h[1]; m->nt = h[2]; m->ntx = h[3];
    m->os = (Osso *)(d + 16); m->vs = (VertP *)(m->os + m->nb); m->ts = (u16 *)(m->vs + m->nv);
    u8 *t = d + ((((u8 *)(m->ts + m->nt * 4) - d) + 15) & ~15);
    u8 *t0 = t; if (modeloSemTex) m->tex0 = modeloIdFixo; else if (modeloTexDepois) { for (i = 0; i < m->ntx; i++) { TexD *x = (TexD *)t; x->id = modeloIdFixo >= 0 ? modeloIdFixo + (int)i : texNovo(); if (!i) m->tex0 = x->id; t += (sizeof(TexD) + x->w * x->h / 2 + 15) & ~15; } if ((m->txb = memalign(16, t - t0))) { memcpy(m->txb, t0, t - t0); m->txn = m->ntx; } else for (t = t0, i = 0; i < m->ntx; i++) { t += texPega((TexD *)t); manda(); } }
    else for (i = 0; i < m->ntx; i++) { TexD *x = (TexD *)t; x->id = modeloIdFixo >= 0 ? modeloIdFixo + (int)i : texNovo(); if (!i) m->tex0 = x->id; t += texPega(x); manda(); }
    espera(); if (realloc(d, t0 - d) != d) for (;;) ; /* as texturas ja estao na VRAM para sempre: a copia no fim do arquivo sai da RAM (encolher nao muda o endereco) */
    simplifica(m); membros(m); m->cab = 17; for (i = 0; i < m->nb; i++) if (!strcmp(m->os[i].nome, "Char_Head")) m->cab = i;
    m->pos = memalign(16, m->nv * 16); for (i = 0; i < m->nv; i++) { memcpy(m->pos[i], m->vs[i].p, 12); m->pos[i][3] = 1; }
    m->inv = memalign(16, m->nb * 48); for (i = 0; i < m->nb; i++) memcpy(m->inv[i], m->os[i].inv, 48);
    {   /* normais na pose do arquivo, para a luz do sol */
        u32 k; int j; float soma = 0, c[3] = {0, 0, 0}; m->nor = calloc(m->nv, 12);
        for (k = 0; k < m->nt; k++) { const u16 *f = m->ts + k * 4; const float *A = m->pos[f[0]], *B = m->pos[f[1]], *C = m->pos[f[2]], e[3] = {B[0] - A[0], B[1] - A[1], B[2] - A[2]}, g[3] = {C[0] - A[0], C[1] - A[1], C[2] - A[2]}, n[3] = {e[1] * g[2] - e[2] * g[1], e[2] * g[0] - e[0] * g[2], e[0] * g[1] - e[1] * g[0]}; for (j = 0; j < 3; j++) { int v; for (v = 0; v < 3; v++) m->nor[f[j]][v] += n[v]; } }
        for (i = 0; i < m->nv; i++) for (j = 0; j < 3; j++) c[j] += m->pos[i][j] / m->nv;
        for (i = 0; i < m->nv; i++) { float *n = m->nor[i], l = 1 / (sqrtf(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]) + 1e-12f); for (j = 0; j < 3; j++) { n[j] *= l; if (j < 2) soma += n[j] * (m->pos[i][j] - c[j]); } }
        if (soma < 0) for (i = 0; i < m->nv; i++) for (j = 0; j < 3; j++) m->nor[i][j] = -m->nor[i][j];
    }
    modeloAnim(m, anim);
    return 1;
}
/* quanto a raiz andou ate o fim do clipe (as quedas deslocam o corpo) */
void modeloRaiz(const Modelo *m, int clipe, float *x, float *y) { *x = *y = 0; if (!m->ncl) return; const Clipe *c = &m->cl[clipe]; const float *p_ = (const float *)(m->an + c->off + (c->quadros - 1) * (m->na * 8 + 24) + m->na * 8); *x = p_[0]; *y = p_[1]; }
int modeloClipe(const Modelo *m, const char *n) { u32 i; for (i = 0; i < m->ncl; i++) if (!strcmp(m->cl[i].nome, n)) return i; return 0; }
void poseToca(Pose *s, int c, float dt, int repete, const Modelo *m) {
    if (s->boneco) return; if (s->mistura >= 1) s->ajuste[0] = s->ajuste[1] = s->ajuste[2] = 0;
    if (!m->ncl) return;
    if (c < 0) c = 0; /* clipe que o corpo nao tem: fica parado */
    if (c != s->clipe) { s->clipe = c; s->tempo = 0; memcpy(s->deQ, s->atQ, sizeof s->deQ); s->mistura = s->temPose ? 0 : 1; }
    s->tempo += dt; s->mistura += dt / (s->tMist > 0 ? s->tMist : .18f); if (s->mistura > 1) s->mistura = 1;
    float dur = m->cl[c].dur;
    if (repete) while (s->tempo >= dur) s->tempo -= dur;
    else if (s->tempo > dur) s->tempo = dur;
}
static void matriz(float *m, float x, float y, float z, float w, const float *t) {
    m[0] = 1 - 2 * (y * y + z * z); m[1] = 2 * (x * y - z * w); m[2] = 2 * (x * z + y * w); m[3] = t[0];
    m[4] = 2 * (x * y + z * w); m[5] = 1 - 2 * (x * x + z * z); m[6] = 2 * (y * z - x * w); m[7] = t[1];
    m[8] = 2 * (x * z - y * w); m[9] = 2 * (y * z + x * w); m[10] = 1 - 2 * (x * x + y * y); m[11] = t[2];
}
/* o = a x b, matrizes 3x4 por linhas, na VU0; as tres alinhadas em 16 */
static inline void mul(float *o, const float *a, const float *b) {
    asm volatile("lqc2 $vf16, 0(%2)\n lqc2 $vf17, 16(%2)\n lqc2 $vf18, 32(%2)\n lqc2 $vf19, 0(%1)\n lqc2 $vf20, 16(%1)\n lqc2 $vf21, 32(%1)\n"
        "vmulax $ACC, $vf16, $vf19x\n vmadday $ACC, $vf17, $vf19y\n vmaddz $vf22, $vf18, $vf19z\n"
        "vmulax $ACC, $vf16, $vf20x\n vmadday $ACC, $vf17, $vf20y\n vmaddz $vf23, $vf18, $vf20z\n"
        "vmulax $ACC, $vf16, $vf21x\n vmadday $ACC, $vf17, $vf21y\n vmaddz $vf24, $vf18, $vf21z\n"
        "vadd.w $vf22, $vf22, $vf19\n vadd.w $vf23, $vf23, $vf20\n vadd.w $vf24, $vf24, $vf21\n"
        "sqc2 $vf22, 0(%0)\n sqc2 $vf23, 16(%0)\n sqc2 $vf24, 32(%0)" : : "r"(o), "r"(a), "r"(b) : "memory");
}
/* colunas prontas para projetar: C (camera x corpo, em colunas) x a (osso, por linhas) */
static inline void cola(float o[4][4], const float C[4][4], const float *a) {
    asm volatile("lqc2 $vf16, 0(%1)\n lqc2 $vf17, 16(%1)\n lqc2 $vf18, 32(%1)\n lqc2 $vf19, 48(%1)\n lqc2 $vf20, 0(%2)\n lqc2 $vf21, 16(%2)\n lqc2 $vf22, 32(%2)\n"
        "vmulax $ACC, $vf16, $vf20x\n vmaddax $ACC, $vf17, $vf21x\n vmaddx $vf23, $vf18, $vf22x\n sqc2 $vf23, 0(%0)\n"
        "vmulay $ACC, $vf16, $vf20y\n vmadday $ACC, $vf17, $vf21y\n vmaddy $vf23, $vf18, $vf22y\n sqc2 $vf23, 16(%0)\n"
        "vmulaz $ACC, $vf16, $vf20z\n vmaddaz $ACC, $vf17, $vf21z\n vmaddz $vf23, $vf18, $vf22z\n sqc2 $vf23, 32(%0)\n"
        "vmulaw $ACC, $vf16, $vf20w\n vmaddaw $ACC, $vf17, $vf21w\n vmaddaw $ACC, $vf18, $vf22w\n vmaddw $vf23, $vf19, $vf0w\n sqc2 $vf23, 48(%0)" : : "r"(o), "r"(C), "r"(a) : "memory");
}
static void qmul(float *o, const float *a, const float *b) {
    float x = a[3] * b[0] + a[0] * b[3] + a[1] * b[2] - a[2] * b[1], y = a[3] * b[1] - a[0] * b[2] + a[1] * b[3] + a[2] * b[0], z = a[3] * b[2] + a[0] * b[1] - a[1] * b[0] + a[2] * b[3];
    o[3] = a[3] * b[3] - a[0] * b[0] - a[1] * b[1] - a[2] * b[2]; o[0] = x; o[1] = y; o[2] = z;
}
typedef struct { s16 *A, *B; float f; int c; float u; } Amostra; /* c, u: clipe e fracao dele (dedos) */
static void dedo(const Modelo *m, const Osso *o, int i, const Amostra *a, float *q) { /* o giro de um dedo no clipe */
    const struct Enx *e = m->enx; int n = e->dc[a->c].n, k = 0, j; float f = 0, s = 0, g; const s8 *A, *B; if (n > 1) { f = a->u * (n - 1); k = (int)f; if (k > n - 2) k = n - 2; f -= k; }
    A = e->ded + e->dc[a->c].off + (k * e->nd + e->di[i]) * 4; B = n > 1 ? A + e->nd * 4 : A; for (j = 0; j < 4; j++) s += (float)A[j] * B[j]; g = s < 0 ? -f : f;
    for (j = 0; j < 4; j++) q[j] = A[j] * (1 - f) + B[j] * g;
    if (e->dc[a->c].vivo) { float w = .22f + .22f * sinf(2 * PI * a->u + (i % 5) * .35f), t = 0; for (j = 0; j < 4; j++) t += q[j] * o->q[j]; for (j = 0; j < 4; j++) q[j] = q[j] * (1 - w) + o->q[j] * (t < 0 ? -127 * w : 127 * w); }
}
static Amostra amostra(const Modelo *m, int clipe, float tempo) {
    Clipe *c = &m->cl[clipe]; u32 passo = m->na * 8 + 24, k = 0, k2 = 0; float f = 0;
    if (c->quadros > 1) { if (!(tempo > 0)) tempo = 0; if (tempo > c->dur) tempo = c->dur; f = tempo / c->dur * (c->quadros - 1); k = (u32)f; if (k > c->quadros - 2) k = c->quadros - 2; f -= k; if (f > 1) f = 1; k2 = k + 1; }
    return (Amostra){(s16 *)(m->an + c->off + k * passo), (s16 *)(m->an + c->off + k2 * passo), f, clipe, c->dur > 0 ? (tempo > 0 ? tempo < c->dur ? tempo / c->dur : 1 : 0) : 0};
}
void bonecoPose(const Modelo *m, Pose *s);
void modeloPose(const Modelo *m, Pose *s) {
    if (s->boneco) { bonecoPose(m, s); return; }
    u32 i; float L[12] __attribute__((aligned(16)));
    Amostra base = {0}, cima = {0}; const Modelo *ma = m;
    /* clipe -1 quer dizer "recomece": sem esta guarda lia lixo fora do arquivo, e num PS2 de verdade isso trava */
    if (m->ncl) { int c_ = (u32)s->clipe < m->ncl ? s->clipe : 0, so_ = (u32)s->sobre < m->ncl ? s->sobre : -1; base = amostra(m, c_, s->tempo); cima = so_ >= 0 ? amostra(m, so_, s->tSobre) : base; if (so_ < 0 && s->alto && s->alto->ncl) { ma = s->alto; cima = amostra(ma, 0, s->tSobre); } }
    int flinchQuadro(const Modelo *, Pose *, u8 *, float (*)[4]); u8 fo_[9]; float fq_[9][4]; int fn_ = m->ncl && s->fliK > 0 ? flinchQuadro(m, s, fo_, fq_) : 0, fi_ = 0;
    for (i = 0; i < m->nb; i++) {
        Osso *o = &m->os[i]; if (!m->usa[i]) continue;
        if (m->ncl) {
            Amostra *u = i >= 13 ? &cima : &base; const Modelo *mi = i >= 13 ? ma : m;
            s16 meu_[4]; if (mi->mp[i] == 255 && o->nome[0] == 'E') { int j_; for (j_ = 0; j_ < 4; j_++) meu_[j_] = (s16)(o->q[j_] * 32767); } /* cabelo e chapeu (Extra_0n): o encaixe e de cada corpo, as animacoes sao divididas */
            const int ded_ = mi->mp[i] == 254; const s16 *a = mi->mp[i] >= 254 ? (o->nome[0] == 'E' ? meu_ : mi->fixo + i * 4) : u->A + mi->mp[i] * 4, *b = mi->mp[i] >= 254 ? a : u->B + mi->mp[i] * 4; float f = u->f;
            float k = (float)a[0] * b[0] + (float)a[1] * b[1] + (float)a[2] * b[2] + (float)a[3] * b[3] < 0 ? -f : f;
            float x = a[0] * (1 - f) + b[0] * k, y = a[1] * (1 - f) + b[1] * k, z = a[2] * (1 - f) + b[2] * k, w = a[3] * (1 - f) + b[3] * k; if (ded_) { float d_[4]; dedo(mi, o, i, u, d_); x = d_[0]; y = d_[1]; z = d_[2]; w = d_[3]; }
            float n = 1 / sqrtf(x * x + y * y + z * z + w * w);
            if (i == 13 && (s->sobre >= 0 || ma != m)) { /* o tronco de quem mira ou telefona guarda o rumo do clipe de cima, qualquer que seja o passo das pernas */
                float t[4] = {x * n, y * n, z * n, w * n}, r[4], e[4], b_[4], c_[4]; int j; const s16 *r0 = ma->mp[0] == 255 ? ma->fixo : cima.A + ma->mp[0] * 4, *r12 = ma->mp[12] == 255 ? ma->fixo + 48 : cima.A + ma->mp[12] * 4;
                for (j = 0; j < 4; j++) { r[j] = r0[j] / 32767.0f; e[j] = r12[j] / 32767.0f; }
                qmul(c_, r, e); qmul(c_, c_, t); qmul(b_, s->atQ[0], s->atQ[12]); b_[0] = -b_[0]; b_[1] = -b_[1]; b_[2] = -b_[2];
                qmul(t, b_, c_); x = t[0]; y = t[1]; z = t[2]; w = t[3]; n = 1 / sqrtf(x * x + y * y + z * z + w * w);
            }
            if (s->mistura < 1) {
                float *d = s->deQ[i], k1 = s->mistura, k0 = d[0] * x + d[1] * y + d[2] * z + d[3] * w < 0 ? k1 - 1 : 1 - k1;
                x = x * n * k1 + d[0] * k0; y = y * n * k1 + d[1] * k0; z = z * n * k1 + d[2] * k0; w = w * n * k1 + d[3] * k0;
                n = 1 / sqrtf(x * x + y * y + z * z + w * w);
            }
            float *q = s->atQ[i]; q[0] = x * n; q[1] = y * n; q[2] = z * n; q[3] = w * n;
            const float *t = o->pos; float tp[3];
            if (i < 2) { float *pa = (float *)(base.A + m->na * 4), *pb = (float *)(base.B + m->na * 4); int j; for (j = 0; j < 3; j++) tp[j] = pa[i * 3 + j] * (1 - base.f) + pb[i * 3 + j] * base.f + (i ? 0 : s->ajuste[j] * (1 - s->mistura)); t = tp; }
            if (fi_ < fn_ && fo_[fi_] == i) { float v_[4]; qmul(v_, q, fq_[fi_++]); matriz(L, v_[0], v_[1], v_[2], v_[3], t); } else matriz(L, q[0], q[1], q[2], q[3], t); /* tiro: desvio do osso por cima do movimento; atQ guarda o movimento limpo */
        } else matriz(L, o->q[0], o->q[1], o->q[2], o->q[3], o->pos);
        if (o->pai < 0) memcpy(s->G[i], L, sizeof L); else mul(s->G[i], s->G[o->pai], L);
    }
    if (fabsf(s->torce) + fabsf(s->inclina) > .01f) { /* tronco gira e inclina em torno da cintura */
        float ct = cosf(s->torce), st = sinf(s->torce), ci_ = cosf(s->inclina), si = sinf(s->inclina), Y0 = s->G[1][7], X0 = s->G[1][3], Z0 = s->G[1][11]; int j;
        for (i = 12; i < m->nb; i++) {
            if (!m->usa[i]) continue;
            float *g = s->G[i]; g[3] -= X0; g[7] -= Y0; g[11] -= Z0;
            for (j = 0; j < 4; j++) { float a = g[j] * ct - g[4 + j] * st, b = g[j] * st + g[4 + j] * ct, c = g[8 + j]; g[j] = a; g[4 + j] = b * ci_ + c * si; g[8 + j] = c * ci_ - b * si; }
            g[3] += X0; g[7] += Y0; g[11] += Z0;
        }
    }
    float oY = s->olha + s->gOlha, oP = s->olhaP + s->gOlhaP; if (oP > .6f) oP = .6f;
    if (oP < -.7f) oP = -.7f;
    if (fabsf(oY) + fabsf(oP) > .02f) { /* vira a cabeca (Char_Head e os filhos) em torno do pescoco; em alguns corpos ela nao e o osso 17, e o que girava era a coluna */
        int hc = m->cab;
        u32 filho[3] = {0, 0, 0}; float c = cosf(oY), q = sinf(oY), cp = cosf(oP), sp = sinf(oP), X0 = s->G[hc][3], Y0 = s->G[hc][7], Z0 = s->G[hc][11]; int j;
        for (i = hc; i < m->nb; i++) {
            if (!m->usa[i]) continue;
            int p_ = m->os[i].pai; if ((int)i != hc && !(p_ >= hc && filho[p_ >> 5] >> (p_ & 31) & 1)) continue;
            filho[i >> 5] |= 1u << (i & 31); float *g = s->G[i]; g[3] -= X0; g[7] -= Y0; g[11] -= Z0;
            for (j = 0; j < 4; j++) { float a = g[j], b = g[4 + j], d = g[8 + j], b2 = b * cp - d * sp; g[8 + j] = b * sp + d * cp; g[j] = a * c - b2 * q; g[4 + j] = a * q + b2 * c; }
            g[3] += X0; g[7] += Y0; g[11] += Z0;
        }
    }
    if (fabsf(s->baixa) + s->coice > .01f && m->memb[1][0] >= 0) { /* arma abaixada (ou o coice): o braco direito gira no ombro e a mao esquerda vai atras do cano */
        float p_ = s->baixa - s->coice, cp = cosf(p_), sp = sinf(p_), g_ = s->baixa * .55f, cg = cosf(g_), sg = sinf(g_), *o_ = s->G[m->memb[1][0]], c[3] = {o_[3], o_[7], o_[11]}; int j;
        for (i = 0; i < m->nb; i++) {
            if (!m->usa[i] || (m->parte[i] != 2 && m->parte[i] != 6)) continue;
            float *g = s->G[i]; g[3] -= c[0]; g[7] -= c[1]; g[11] -= c[2];
            for (j = 0; j < 4; j++) { float x = g[j], y = g[4 + j], z = g[8 + j], y2 = y * cp + z * sp, z2 = z * cp - y * sp; g[j] = x * cg - y2 * sg; g[4 + j] = x * sg + y2 * cg; g[8 + j] = z2; }
            g[3] += c[0]; g[7] += c[1]; g[11] += c[2];
        }
        if (s->apoio[0] != 0) { const float *h = s->G[m->memb[1][2]]; for (j = 0; j < 3; j++) s->ik[0].alvo[j] = h[j * 4] * s->apoio[0] + h[j * 4 + 1] * s->apoio[1] + h[j * 4 + 2] * s->apoio[2] + h[j * 4 + 3]; s->ik[0].peso = 1; }
    }
    { int k; for (k = 0; k < 4; k++) if (s->ik[k].peso > .01f) alcanca(m, s, k); }
    if (s->nada > .01f) { /* nadando: o corpo inteiro deita em torno do quadril, depois das bracadas */
        float c = cosf(s->nada), q = sinf(s->nada), Z0 = s->G[1][11], Y0 = s->G[1][7]; int j;
        for (i = 0; i < m->nb; i++) { if (!m->usa[i]) continue; float *g = s->G[i]; g[7] -= Y0; g[11] -= Z0; for (j = 0; j < 4; j++) { float y = g[4 + j], z = g[8 + j]; g[4 + j] = y * c + z * q; g[8 + j] = z * c - y * q; } g[7] += Y0; g[11] += Z0; }
    }
    s->temPose = 1;
}
/* ---- projecao na VU0: M (camera) x L (objeto, linhas x y z do mundo) em colunas, com z ja na escala do z-buffer */
static void colunas(float C[4][4], const float *L) {
    int j; for (j = 0; j < 4; j++) {
        float f = j == 3; C[j][0] = M[0][0] * L[j] + M[0][1] * L[4 + j] + M[0][2] * L[8 + j] + M[0][3] * f;
        C[j][1] = M[1][0] * L[j] + M[1][1] * L[4 + j] + M[1][2] * L[8 + j] + M[1][3] * f;
        C[j][2] = j == 3 ? 16000000.0f * PERTO : 0;
        C[j][3] = M[2][0] * L[j] + M[2][1] * L[4 + j] + M[2][2] * L[8 + j] + M[2][3] * f;
    }
}
static const float centro[4] __attribute__((aligned(16))) = {2048, 2048, 0, 0};
#define CARREGA(C) asm volatile("lqc2 $vf1, 0(%0)\n lqc2 $vf2, 16(%0)\n lqc2 $vf3, 32(%0)\n lqc2 $vf4, 48(%0)\n" : : "r"(C) : "memory")
/* $vf11 = posicao x camera -> grava x, y, z inteiros e q */
#define GRAVA(o) asm volatile("vdiv $Q, $vf0w, $vf11w\n vwaitq\n vmulq.xyz $vf12, $vf11, $Q\n vmulq.w $vf13, $vf0, $Q\n vadd.xy $vf12, $vf12, $vf5\n vftoi4.xy $vf13, $vf12\n vftoi0.z $vf13, $vf12\n sqc2 $vf13, 0(%0)\n" : : "r"(o) : "memory")
#ifdef PROVA
int provaV, provaVErro;
#endif
static u32 iqMax; /* bits de 1 / PERTO: comparar os bits como inteiro da o mesmo que 0 < q <= 1 / PERTO, sem refazer a divisao em cada vertice */
static inline void iqPoe(void) { union { float f; u32 i; } a; a.f = 1 / PERTO; iqMax = a.i; }
static inline void acaba(TelaV *o, float u, float v, u32 l, u32 iq) {
    union { float f; u32 i; } s, t, Q; float q = o->q; s.f = u * q; t.f = v * q; Q.f = q;
    o->st = (u64)s.i | (u64)t.i << 32; o->luz = l; o->cq = (u64)(l * 0x010101u | 0x80000000u) | (u64)Q.i << 32; o->xyz = (u64)(u16)o->x | (u64)(u16)o->y << 16 | (u64)(u32)o->z << 32;
    o->ok = (Q.i - 1 < iq) & ((u32)(o->x - (int)((2048 - GUARDA) * 16)) <= (u32)(GUARDA * 32)) & ((u32)(o->y - (int)((2048 - GUARDA) * 16)) <= (u32)(GUARDA * 32));
#ifdef PROVA
    { extern int provaV, provaVErro; u32 k_ = q > 0 && q <= 1 / PERTO && (u32)(o->x - (int)((2048 - GUARDA) * 16)) <= (u32)(GUARDA * 32) && (u32)(o->y - (int)((2048 - GUARDA) * 16)) <= (u32)(GUARDA * 32); provaV++; if (k_ != o->ok) provaVErro++; }
#endif
}
const float *cortaV; static float cortaC[4][4]; static int cortaPasso;
void projeta(const float *L, const float *v, int passo, int n, int temLuz) {
    float C[4][4] __attribute__((aligned(16))); int i; u32 base = noite ? 0x38 : 0x78; float luz = base * luzFator; TelaV *o = telaV;
    colunas(C, L); if (cortaV) { memcpy(cortaC, C, sizeof C); cortaPasso = passo; } CARREGA(C); asm volatile("lqc2 $vf5, 0(%0)" : : "r"(centro)); iqPoe(); const u32 iq = iqMax;
    for (i = 0; i < n; i++, v += passo, o++) {
        u32 t0, t1, t2;
        asm volatile("lw %0, 0(%3)\n lw %1, 4(%3)\n lw %2, 8(%3)\n pextlw %0, %1, %0\n pcpyld %0, %2, %0\n qmtc2 %0, $vf10\n"
            "vmulax $ACC, $vf1, $vf10x\n vmadday $ACC, $vf2, $vf10y\n vmaddaz $ACC, $vf3, $vf10z\n vmaddw $vf11, $vf4, $vf0w\n" : "=&r"(t0), "=&r"(t1), "=&r"(t2) : "r"(v));
        GRAVA(o); int l = temLuz ? (int)(luz * v[5]) : (int)base; acaba(o, v[3], v[4], l > 255 ? 255 : l, iq);
    }
}
int tintaTex = -1; float tinta[3];
static u64 *lote_; static int nlote;
static void loteAbre(void) { lote_ = p; p += 2; nlote = 0; }
static void loteFecha(void) { if (!lote_) return; if (!nlote) p = lote_; else { if (nlote & 1) *p++ = 0; lote_[0] = (u64)(nlote * 3) | (1ull << 15) | (1ull << 58) | (3ull << 60); lote_[1] = 0x512; } lote_ = 0; }
typedef struct { float X, Y, W, u, v, l; } Corta;
/* recorte no plano perto e nos lados da area do GS; devolve os triangulos ja na lista aberta */
static u32 pinta[256];
static int recortaTri(const u16 *f, int tingida) {
    static const float P_[5][3] = {{0, 0, 0}, {-1, 0, GUARDA - 4}, {1, 0, GUARDA - 4}, {0, -1, GUARDA - 4}, {0, 1, GUARDA - 4}};
    Corta a[10], b[10]; int i, k, j, n = 3, feitos = 0;
    for (i = 0; i < 3; i++) { const float *v = cortaV + f[i] * cortaPasso; Corta *c = &a[i];
        c->X = cortaC[0][0] * v[0] + cortaC[1][0] * v[1] + cortaC[2][0] * v[2] + cortaC[3][0]; c->Y = cortaC[0][1] * v[0] + cortaC[1][1] * v[1] + cortaC[2][1] * v[2] + cortaC[3][1]; c->W = cortaC[0][3] * v[0] + cortaC[1][3] * v[1] + cortaC[2][3] * v[2] + cortaC[3][3];
        c->u = v[3]; c->v = v[4]; c->l = telaV[f[i]].luz; }
    {   float m_ = LARG * .5f + 2; int fora = 15; for (i = 0; i < 3; i++) { Corta *c = &a[i]; fora &= (c->X > m_ * c->W) | (c->X < -m_ * c->W) << 1 | (c->Y > 226 * c->W) << 2 | (c->Y < -226 * c->W) << 3; } if (fora) return 0; } /* os tres para fora do mesmo lado da tela */
    for (k = 0; k < 5; k++) {
        int m = 0;
        for (i = 0; i < n; i++) {
            Corta *A = &a[i], *B = &a[(i + 1) % n]; float da = k ? P_[k][0] * A->X + P_[k][1] * A->Y + P_[k][2] * A->W : A->W - PERTO * 1.01f, db = k ? P_[k][0] * B->X + P_[k][1] * B->Y + P_[k][2] * B->W : B->W - PERTO * 1.01f;
            if (da >= 0) b[m++] = *A;
            if ((da >= 0) != (db >= 0)) { float s = da / (da - db), *x = (float *)A, *y = (float *)B, *o = (float *)&b[m++]; for (j = 0; j < 6; j++) o[j] = x[j] + (y[j] - x[j]) * s; }
        }
        if (m < 3) return 0;
        n = m; memcpy(a, b, sizeof(Corta) * n);
    }
    for (i = 1; i + 1 < n; i++) {
        Corta *q[3] = {&a[0], &a[i], &a[i + 1]};
        for (j = 0; j < 3; j++) {
            float w = 1 / q[j]->W; union { float f; u32 i; } s, t, Q; s.f = q[j]->u * w; t.f = q[j]->v * w; Q.f = w;
            p[0] = (u64)s.i | (u64)t.i << 32; p[1] = (u64)(tingida ? pinta[(u32)q[j]->l & 255] : ((u32)q[j]->l * 0x010101u | 0x80000000u)) | (u64)Q.i << 32;
            p[2] = (u64)(u16)(int)((2048 + q[j]->X * w) * 16) | (u64)(u16)(int)((2048 + q[j]->Y * w) * 16) << 16 | (u64)(u32)(16000000.0f * PERTO * w) << 32; p += 3;
        }
        feitos++;
    }
    return feitos;
}
void triTela(int tex, int n, const u16 *ts, int verso) {
    int i, j, atual = -1, tingida = 0; static float ult[3] = {-1}; 
    if (tintaTex >= 0 && (ult[0] != tinta[0] || ult[1] != tinta[1] || ult[2] != tinta[2])) {
        for (i = 0; i < 256; i++) { u32 c = 0; for (j = 0; j < 3; j++) { int k = (int)(i * tinta[j]); c |= (u32)(k > 255 ? 255 : k) << (8 * j); } pinta[i] = c | 0x80000000u; }
        memcpy(ult, tinta, sizeof ult);
    }
    const TelaV *const tv = telaV; const u16 *f = ts, *const fim = ts + n * 4;
    for (; f < fim; f += 4) {
        /* r82: caminho curto: triangulo inteiro na area do GS, mesma textura do anterior. Ponteiros em registradores, sem reler as variaveis globais a cada triangulo */
        if (lote_ && !tingida) { u64 *d = p; const u64 *lim = fimb - 80; int k = nlote; const int k0 = k;
            for (; f < fim; f += 4) { const TelaV *A = &tv[f[0]], *B = &tv[f[1]], *C = &tv[f[2]]; if (!(A->ok & B->ok & C->ok)) { if (cortaV) break; continue; }
                if (verso != -3 && f[3] != verso) { const int ax = A->x, ay = A->y; if (((B->x - ax) >> 2) * ((C->y - ay) >> 2) - ((C->x - ax) >> 2) * ((B->y - ay) >> 2) > 0) continue; }
                if (f[3] != atual || d >= lim || k >= 5000) break;
                { u64 a0 = A->st, a1 = A->cq, a2 = A->xyz, b0 = B->st, b1 = B->cq, b2 = B->xyz, c0 = C->st, c1 = C->cq, c2 = C->xyz; d[0] = a0; d[1] = a1; d[2] = a2; d[3] = b0; d[4] = b1; d[5] = b2; d[6] = c0; d[7] = c1; d[8] = c2; } d += 9; k++; }
            p = d; nlote = k; trisTela += k - k0; if (f >= fim) break; }
        const TelaV *A = &telaV[f[0]], *B = &telaV[f[1]], *C = &telaV[f[2]];
        int inteiro = A->ok & B->ok & C->ok; if (!inteiro && !cortaV) continue;
        if (inteiro && verso != -3 && f[3] != verso && ((B->x - A->x) >> 2) * ((C->y - A->y) >> 2) - ((C->x - A->x) >> 2) * ((B->y - A->y) >> 2) > 0) continue;
        if (f[3] != atual || p + 80 >= fimb || nlote >= 5000) {
            loteFecha(); atual = f[3]; int id = tex + atual, b = tblk[id]; if (b < 0) return; b += BLOCO_TEX; tingida = atual == tintaTex;
            cabe(160); ad(6); REG(0x3F, 0); REG(0x06, (u64)b | (2ull << 14) | (0x14ull << 20) | ((u64)lg(tw[id]) << 26) | ((u64)lg(th_[id]) << 30) | (1ull << 34) | ((u64)(b + vaoT4(tw[id], th_[id]) - 1) << 37) | (1ull << 61));
            REG(0x08, 0); REG(0x00, 3 | (1 << 3) | (1 << 4) | (vidro << 6)); REG(0x47, (vidro ? 0ull : 1ull | (5 << 1) | (0x40 << 4)) | (1ull << 16) | (2ull << 17)); REG(0x4E, 112ull | (1ull << 24) | ((u64)vidro << 32));
            loteAbre();
        }
        if (!inteiro && !(A->q > 0 && A->q <= 1 / PERTO) && !(B->q > 0 && B->q <= 1 / PERTO) && !(C->q > 0 && C->q <= 1 / PERTO)) continue; /* todo atras da camera */
        if (!inteiro) { int q = recortaTri(f, tingida); nlote += q; trisTela += q; continue; }
        {   u64 *d = p; p = d + 9;
            d[0] = A->st; d[2] = A->xyz; d[3] = B->st; d[5] = B->xyz; d[6] = C->st; d[8] = C->xyz;
            if (!tingida) { d[1] = A->cq; d[4] = B->cq; d[7] = C->cq; }
            else { d[1] = (A->cq >> 32 << 32) | pinta[A->luz]; d[4] = (B->cq >> 32 << 32) | pinta[B->luz]; d[7] = (C->cq >> 32 << 32) | pinta[C->luz]; }
        }
        nlote++; trisTela++;
    }
    loteFecha();
}
const float *modeloBase; /* matriz pronta (quem vai na moto acompanha a moto inteira: inclinada, empinada ou na ladeira) */
float modeloRola, modeloEixo; /* inclinacao lateral (moto) em torno de uma linha modeloEixo abaixo da origem */
int modeloSempre; /* 1: desenha sem o corte rapido pela posicao (cenas: a raiz do objeto fica longe dele) */
void modeloDesenha(const Modelo *m, const Pose *s, float px_, float py_, float pz_, float r) {
    static float S[96][4][4] __attribute__((aligned(16))); static float peso[256]; u32 i; int j;
    float sh = sinf(r), ch_ = cosf(r);
    float W0 = M[2][0] * px_ + M[2][1] * (py_ + 1) + M[2][2] * pz_ + M[2][3]; if (!modeloSempre && (W0 < -1.5f || W0 > 90)) return;
    if (!modeloSempre && W0 > 2 && (fabsf(M[0][0] * px_ + M[0][1] * (py_ + 1) + M[0][2] * pz_ + M[0][3]) > (LARG / 2 + 260) * W0)) return;
    if (peso[255] == 0) for (i = 0; i < 256; i++) peso[i] = i / 255.0f;
    float R[12] = {-ch_, sh, 0, px_, 0, 0, 1, py_ + 1, sh, ch_, 0, pz_};
    if (modeloRola != 0) { float cr = cosf(modeloRola), sr = sinf(modeloRola), h = 1 + modeloEixo; R[0] = -ch_ * cr; R[2] = ch_ * sr; R[3] = px_ + ch_ * sr * h; R[4] = sr; R[6] = cr; R[7] = py_ - modeloEixo + cr * h; R[8] = sh * cr; R[10] = -sh * sr; R[11] = pz_ - sh * sr * h; }
    if (modeloBase) memcpy(R, modeloBase, sizeof R);
    float C[4][4] __attribute__((aligned(16))), a[12] __attribute__((aligned(16))); colunas(C, R); C[3][2] = 0;
    static float LB[96][3]; float k_ = interior ? .55f : solK * (1 - .6f * chuva), Ls[3] = {solDir[0], solDir[1], solDir[2]}; if (interior) { Ls[0] = .3f; Ls[1] = .9f; Ls[2] = .3f; }
    const float Lm[3] = {R[0] * Ls[0] + R[4] * Ls[1] + R[8] * Ls[2], R[1] * Ls[0] + R[5] * Ls[1] + R[9] * Ls[2], R[2] * Ls[0] + R[6] * Ls[1] + R[10] * Ls[2]};
    for (i = 0; i < m->nb; i++) { if (!m->usa[i]) continue; mul(a, s->G[i], m->inv[i]); cola(S[i], (const float (*)[4])C, a); S[i][3][2] = 16000000.0f * PERTO; LB[i][0] = a[0] * Lm[0] + a[4] * Lm[1] + a[8] * Lm[2]; LB[i][1] = a[1] * Lm[0] + a[5] * Lm[1] + a[9] * Lm[2]; LB[i][2] = a[2] * Lm[0] + a[6] * Lm[1] + a[10] * Lm[2]; }
    float claraoTiro(void); const float base = (noite && !interior ? 0x4a : 0x78) * (m == &niko ? 1 + .45f * claraoTiro() : 1), amb = base * (1 - .24f * k_), dif = base * .46f * k_; const float (*Nn)[3] = (const float (*)[3])m->nor;
    asm volatile("lqc2 $vf5, 0(%0)" : : "r"(centro));
    const VertP *v = m->vs; const float (*P)[4] = (const float (*)[4])m->pos; TelaV *o = telaV; int osso = -1; iqPoe(); const u32 iq = iqMax, nv_ = m->nv;
    for (i = 0; i < nv_; i++, v++, P++, o++) {
        asm volatile("lqc2 $vf10, 0(%0)" : : "r"(P));
        if (v->w[0] == 255) {
            if (osso != v->b[0]) { osso = v->b[0]; CARREGA(S[osso]); }
            asm volatile("vmulax $ACC, $vf1, $vf10x\n vmadday $ACC, $vf2, $vf10y\n vmaddaz $ACC, $vf3, $vf10z\n vmaddw $vf11, $vf4, $vf0w");
        } else {
            osso = -1; asm volatile("vsub $vf11, $vf0, $vf0");
            for (j = 0; j < 4; j++) {
                if (!v->w[j]) continue;
                CARREGA(S[v->b[j]]);
                asm volatile("mfc1 $8, %0\n qmtc2 $8, $vf14\n vmulax $ACC, $vf1, $vf10x\n vmadday $ACC, $vf2, $vf10y\n vmaddaz $ACC, $vf3, $vf10z\n vmaddw $vf12, $vf4, $vf0w\n vmulx $vf12, $vf12, $vf14x\n vadd $vf11, $vf11, $vf12" : : "f"(peso[v->w[j]]) : "$8");
            }
        }
        { const float *l_ = LB[v->b[0]], *n_ = Nn[i]; float d_; asm volatile("vdiv $Q, $vf0w, $vf11w"); /* a luz e calculada enquanto a divisao anda */
            d_ = n_[0] * l_[0] + n_[1] * l_[1] + n_[2] * l_[2]; asm("max.s %0, %0, %1" : "+f"(d_) : "f"(0.0f));
            asm volatile("vwaitq\n vmulq.xyz $vf12, $vf11, $Q\n vmulq.w $vf13, $vf0, $Q\n vadd.xy $vf12, $vf12, $vf5\n vftoi4.xy $vf13, $vf12\n vftoi0.z $vf13, $vf12\n sqc2 $vf13, 0(%0)\n" : : "r"(o) : "memory");
            acaba(o, v->u, v->v, (u32)(int)(amb + dif * d_), iq); }
    }
    triTela(m->tex0, m->nt, m->ts, m->semVerso);
}
/* ---- motoristas: refazer a pele do Niko todo quadro, sentado atras do vidro, custava 5 ms. A pose muda so com o volante */
int assaComeca(const Modelo *m, Assado *a, int chave) { /* 1: pose nova, o chamador calcula os ossos e chama assaAnda */
    u32 j, r; int n = 0, tam = 0, k = 0;
    if (!a->base) { for (j = 0; j < m->nt; j = r) { for (r = j; r < m->nt && r - j < 26 && m->ts[r * 4 + 3] == m->ts[j * 4 + 3]; r++); n++; tam += (((r - j) * 24 + 15) & ~15) + (((r - j) * 12 + 15) & ~15); }
        k = (n * sizeof(LoteC) + 63) & ~63; if (!(a->base = memalign(64, k + tam))) return 0; memset(a->base, 0, k + tam); a->l = (LoteC *)a->base; a->nl = n; a->feito = 0; a->prox = n; a->chave = -999; n = 0;
        for (j = 0; j < m->nt; j = r, n++) { LoteC *l = &a->l[n]; for (r = j; r < m->nt && r - j < 26 && m->ts[r * 4 + 3] == m->ts[j * 4 + 3]; r++); l->off = k; l->n = (r - j) * 3; l->tex = m->tex0 + m->ts[j * 4 + 3]; l->tinta = m == &niko && tintaTex >= 0 && m->ts[j * 4 + 3] == tintaTex; k += ((l->n * 8 + 15) & ~15) + ((l->n * 4 + 15) & ~15); } }
    if (a->chave == chave || a->prox < a->nl) return 0;
    a->chave = chave; a->prox = 0; return 1;
}
void assaAnda(const Modelo *m, const Pose *s, Assado *a, int tris) {
    static float S[96][12] __attribute__((aligned(16))); u32 i; int j, k, q, t = 0; if (!a->base || a->prox >= a->nl) return;
    for (i = 0; i < m->nb; i++) if (m->usa[i]) mul(S[i], s->G[i], m->inv[i]);
    for (q = 0; q < a->prox; q++) t += a->l[q].n / 3;
    for (; a->prox < a->nl && tris > 0; a->prox++) { LoteC *l = &a->l[a->prox]; s16 *P = (s16 *)(a->base + l->off), *U = (s16 *)(a->base + l->off + ((l->n * 8 + 15) & ~15)); int nt = l->n / 3; tris -= nt;
        for (q = 0; q < nt; q++, t++) { const u16 *f = m->ts + t * 4; float u0 = 1e9f, v0 = 1e9f; for (j = 0; j < 3; j++) { const VertP *v = &m->vs[f[j]]; if (v->u < u0) u0 = v->u; if (v->v < v0) v0 = v->v; } u0 = floorf(u0); v0 = floorf(v0);
            for (j = 0; j < 3; j++, P += 4, U += 2) { const VertP *v = &m->vs[f[j]]; const float *p_ = m->pos[f[j]], *n_ = m->nor[f[j]], *g = S[v->b[0]]; float x = 0, y = 0, z = 0, d, c;
                for (k = 0; k < 4; k++) { const float *h = S[v->b[k]]; float w = v->w[k] * (4096 / 255.0f); if (!v->w[k]) continue; x += w * (h[0] * p_[0] + h[1] * p_[1] + h[2] * p_[2] + h[3]); y += w * (h[4] * p_[0] + h[5] * p_[1] + h[6] * p_[2] + h[7]); z += w * (h[8] * p_[0] + h[9] * p_[1] + h[10] * p_[2] + h[11]); }
                P[0] = (s16)x; P[1] = (s16)y; P[2] = (s16)z; d = .35f * (g[4] * n_[0] + g[5] * n_[1] + g[6] * n_[2]) + .85f * (g[8] * n_[0] + g[9] * n_[1] + g[10] * n_[2]); P[3] = (s16)(128 * (.84f + (d > 0 ? .3f * d : 0)));
                c = (v->u - u0) * 2048; U[0] = (s16)(c > 32767 ? 32767 : c); c = (v->v - v0) * 2048; U[1] = (s16)(c > 32767 ? 32767 : c); } } loteLimites(l, a->base); }
    if (a->prox > a->feito) a->feito = a->prox;
}
void assaDesenha(const Assado *a, float x, float y, float z, float r, int perto) {
    float sh = sinf(r), co = cosf(r), b = (noite ? 0x4a : 0x78) / 128.0f, c[3] = {b, b, b}, c0[3] = {b * tinta[0], b * tinta[1], b * tinta[2]}, L[12] = {-co, sh, 0, x, 0, 0, 1, y + 1, sh, co, 0, z}; if (modeloBase) memcpy(L, modeloBase, sizeof L); if (a->base) carroPeca(a->l, a->feito, a->base, L, c, c0, 0, 0, perto, 0);
}
void assaSolta(Assado *a) { if (a->base) { espera(); free(a->base); } memset(a, 0, sizeof *a); }

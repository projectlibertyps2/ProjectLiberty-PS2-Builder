#include "engine.h"

#ifdef LENTO /* teste: o chao de cada pedaco fica pronto 1,5 s depois de chegar, como num disco mais lento que o do emulador */
static int lpC[64], lpN; static u32 lpT[64]; static u8 *lpD[64];
#define LENTO_POE(c, d) do { if (lpN < 64) { lpC[lpN] = c; lpD[lpN] = d; lpT[lpN++] = ciclos(); colEst[c] = 1; } else colEst[c] = 2; } while (0)
#define LENTO_ANDA() do { int j_, m_ = 0; for (j_ = 0; j_ < lpN; j_++) { if (ciclos() - lpT[j_] > 442368000u) { if (col[lpC[j_]] == lpD[j_] && colEst[lpC[j_]] == 1) colEst[lpC[j_]] = 2; } else { lpC[m_] = lpC[j_]; lpD[m_] = lpD[j_]; lpT[m_++] = lpT[j_]; } } lpN = m_; } while (0)
#else
#define LENTO_POE(c, d) (colEst[c] = 2)
#define LENTO_ANDA()
#endif
#ifdef MEDIDOR /* saldo de memoria do mapa: tudo que o streaming aloca menos o que libera */
#include <malloc.h>
int smSaldo; static void *smA(size_t a, size_t n) { void *p = memalign(a, n); if (p) smSaldo += malloc_usable_size(p); return p; }
static void *smM(size_t n) { void *p = malloc(n); if (p) smSaldo += malloc_usable_size(p); return p; }
static void *smC(size_t n, size_t m) { void *p = calloc(n, m); if (p) smSaldo += malloc_usable_size(p); return p; }
static void smF(void *p) { if (p) smSaldo -= malloc_usable_size(p); free(p); }
static void *smR(void *p, size_t n) { int a = p ? malloc_usable_size(p) : 0; void *q = realloc(p, n); if (q) smSaldo += malloc_usable_size(q) - a; return q; }
#define memalign smA
#define malloc smM
#define calloc smC
#define free smF
#define realloc smR
#endif
int porqueSemDet(int c); extern u32 regPkSo, regInutil, regCede; u32 regPena[16]; /* bancada: quem pos pedacos de castigo (cada lugar do codigo tem um numero) */
#define PENA(c, k, n) (regPena[n]++, pend[c] |= 4 << (k))
#define cedeu(c, k, n) (regPena[n]++, pend[c] |= (k) ? 64 : 4) /* saiu para dar lugar: a cidade de longe pode voltar em ~0,5 s se fizer falta na tela */
u32 usadoV; static void orcamento(void); /* parte do orcamento que e vista */
int exper = 33; /* r83: 32 = a cidade de longe que saiu da tela so e solta quando falta lugar (na proxima curva ela volta sem nova leitura). leitura em velocidade: 1 = o detalhe do corredor a frente (ate 60 m) nao espera; 2, 4 e 8 sao so de teste */
float fogVista(void); extern float trocaAgora; extern u8 *jaVeio; void perto(int c); u32 *eleg_; /* eleg_: quando o detalhe ficou pronto para pedir (so no medidor) */
int nch, ntex, T, nviv, cargas, barrados; s16 vivos[1024]; ChunkI *ci; Chunk *ch;
float RAIO_HD = 50, RAIO_LOD = 150; u32 orc = 13 * 1024 * 1024, usado = 0, pico = 0;
static int gx0, gy0, gnx, gny; static s16 *grade;
/* ---- pedacos do MZ (tools/disc_layout.py): cada bairro de 4x4 chunks fica junto no disco (vista, chao, texturas do bairro, detalhe),
   os bairros seguem uma curva de Hilbert e cada pedaco vem em LZ4. Uma leitura traz varios pedacos vizinhos de uma vez. */
static int *bA, *bB, *bF; /* por bairro: inicio da vista+chao, inicio das texturas+detalhe, fim */
#define NPK 224 /* pacotes de texturas na memoria: do detalhe e, desde o r86, da cidade de longe */
/* bairros numerados so onde ha cidade (dens: grade -> numero, bGrade: numero -> grade); antes as tabelas tinham uma casa para cada quadrado vazio do mar (635 KB, agora ~90) */
static u16 *dens, *bGrade; static int NB; static u32 *un, *colU, *pkU, *pkT; static int sB; static int nu, bx0, by0, nbx, nby, npk; static u8 **pk, *pkP, *pend, *tx, *grFixo; static u16 pkV[NPK]; static float *pkAte; /* texturas recem-chegadas esperam o detalhe por 4 s */
#define U_OFF(u) ((un[(u) * 3] & 0x0FFFFFFF) << 4)
#define U_K(u) ((int)(un[(u) * 3] >> 28 & 3)) /* 0 detalhe, 1 vista, 2 chao, 3 texturas do bairro */
#define U_CT(u) (un[(u) * 3 + 1] & 0x7FFFFF)
#define U_CG(u) (un[(u) * 3 + 2] & 0x7FFFFF)
#define U_C(u) ((int)(un[(u) * 3 + 1] >> 23 | (un[(u) * 3 + 2] >> 23) << 9))
#define GFIXO (768 * 1024) /* buffer de leitura fixo: um segmento de bairro inteiro, sem alocar a cada pedido */
#define GMAX 64
static u16 *somaU; static u32 *somaE; u32 mapaRuim, mapaRelido; /* somas dos pedacos do mapa (SOMA.DAT, tools/checksums.py): leitura com dado errado e refeita, nao vira buraco */
u32 somaDe(const u8 *p, u32 n); void ioCuidado(void); void ioPedeSeguro(int extra, u32 setor, u32 tam, u8 *p); int leMapa(u32 setor, int ns, u8 *d); extern u32 lsnM; static u16 soma16(const u8 *p, u32 n) { u32 a = somaDe(p, n); return a ^ a >> 16; }
static inline int bairroDe(int c) { return dens[((ci[c].ix >> 2) - bx0) + ((ci[c].iy >> 2) - by0) * nbx]; }
static inline int pacoteDe(int c, int k) { int b = bairroDe(c); return k ? NB + b * 4 + (ci[c].ix >> 1 & 1) + (ci[c].iy >> 1 & 1) * 2 : b; } /* texturas repartidas entre chunks: um pacote por bairro no detalhe e um por quadra de 2x2 na vista (r86) */
static inline int bairroPk(int p) { return p < NB ? p : (p - NB) >> 2; }
static inline int semPacote(int c, int k) { int p = pacoteDe(c, k); return pkU[p] != ~0u && !pk[p]; }
/* LZ4 em bloco, por fatias: para no fim da cota e continua no quadro seguinte */
typedef struct { const u8 *ip, *ie; u8 *o0, *op, *oe; } Lz;
static void lzIni(Lz *z, const u8 *s, u32 cs, u8 *d, u32 rs) { z->ip = s; z->ie = s + cs; z->o0 = z->op = d; z->oe = d + rs; if (cs == rs) { memcpy(d, s, rs); z->ip = z->ie; z->op = z->oe; } } /* tamanho igual: gravado cru */
/* 8 bytes de cada vez, de qualquer endereco (ldl/ldr): os trechos do LZ4 tem ~5 a 20 bytes e a chamada do memcpy custava mais que a copia */
typedef struct { u64 v; } __attribute__((packed, may_alias)) U8_;
static inline void copia8(u8 *d, const u8 *s, const u8 *f) { do { ((U8_ *)d)->v = ((const U8_ *)s)->v; d += 8; s += 8; } while (d < f); } /* passa ate 7 bytes do fim: so com folga no destino e na origem */
static int lzAnda(Lz *z, int *cota) { /* 1 pronto, 0 falta, -1 dado ruim */
    const u8 *ip = z->ip; u8 *op = z->op, *op0 = op, *fim = op + *cota;
    while (ip < z->ie) {
        if (op >= fim) { z->ip = ip; z->op = op; *cota = 0; return 0; }
        u32 t = *ip++, l = t >> 4, s, o, m; const u8 *r;
        if (l == 15) do { s = *ip++; l += s; } while (s == 255 && ip < z->ie);
        if (ip + l > z->ie || op + l > z->oe) return -1;
        if (l) { if (op + l + 8 <= z->oe && ip + l + 8 <= z->ie) copia8(op, ip, op + l); else memcpy(op, ip, l); } op += l; ip += l; if (ip >= z->ie) break;
        o = ip[0] | ip[1] << 8; m = t & 15; ip += 2;
        if (m == 15) do { s = *ip++; m += s; } while (s == 255 && ip < z->ie);
        m += 4; r = op - o; if (!o || r < z->o0 || op + m > z->oe) return -1;
        if (op + m + 8 > z->oe) { while (m--) *op++ = *r++; continue; }
        { u8 *f = op + m; if (o < 8) { u32 i, p = o; for (i = 0; i < 8; i++) op[i] = r[i]; while (p < 8) p += o; op += 8; r = op - p; if (op >= f) { op = f; continue; } } copia8(op, r, f); op = f; } /* repeticao curta: os 8 primeiros um a um, depois a distancia vira um multiplo de pelo menos 8 */
    }
    *cota -= op - op0; z->ip = ip; z->op = op; return op == z->oe ? 1 : -1;
}
int colValida(const u8 *d, u32 tam);
static int lzTudo(const u8 *s, u32 cs, u8 *d, u32 rs) { Lz z; int c = 1 << 30; lzIni(&z, s, cs, d, rs); return lzAnda(&z, &c) == 1; }
int lzDescomprime(const u8 *s, u32 cs, u8 *d, u32 rs) { return lzTudo(s, cs, d, rs); } /* para a cidade simples permanente */
// ---- chunks
static int vive(int c) { if (ch[c].d[0] || ch[c].d[1]) return 1; if (nviv >= 1024) return 0; vivos[nviv++] = c; return 1; }
static int mzTiras; int mzTapa;
/* fachadas refeitas (tools/storefronts.py): os triangulos estragados destes pedacos somem ao carregar; a parede original vem no EXTRA */
static void apaga(int c, u8 *g, u32 tam) {
    static u32 *ap; static int leu; u32 i, j, n, *q; if (!leu) { leu = 1; ap = leTudo("APAGA.DAT"); } if (!ap) return;
    for (q = ap + 1, i = 0; i < ap[0]; i++, q += n) { /* 4 bytes por triangulo: posicao / 8 e uma conta do primeiro vertice, para conferir */ n = q[1]; if ((int)*q != c) { q += 2; continue; } q += 2;
        for (j = 0; j < n; j++) { u32 e = (q[j] & 0xFFFFF) << 3; s16 *v; if (e + 24 > tam) continue; v = (s16 *)(g + e); if (((v[0] * 7 ^ v[1] * 131 ^ v[2] * 8209) & 0xFFF) != q[j] >> 20) continue; memcpy(v + 4, v, 6); memcpy(v + 8, v, 6); } return; }
}
extern u32 regCai[10]; static void malhaPronta(int c, int k, u8 *g) { /* geometria em g, texturas em tx */
    MalhaI *m = &ci[c].m[k]; u32 *h = (u32 *)tx, i; u8 *p = tx + 16; int b = pacoteDe(c, k);
    pend[c] &= ~(1 << k); if (h[1] && !pk[b]) regCai[7]++; if ((h[1] && !pk[b]) || ch[c].d[k] || !vive(c)) { free(g); return; } /* nunca sobrescreve o que ja esta carregado */ /* sem as texturas do bairro: fica para o proximo pedido */
    for (i = 0; i < h[0]; i++) p += texPega((TexD *)p);
    for (i = 0; i < h[1]; i++) texPega((TexD *)(pk[b] + ((u32 *)p)[i]));
    { int luzDiaAplica(int, int, const ChunkI *, int, u8 *); if (!k && !mzTiras) apaga(c, g, m->geo); ch[c].d[k] = g; ch[c].ok[k] = !luzDiaAplica(c, k, &ci[c], m->np, g); } /* sol e sombra nas cores de dia (world/daylight.c): o pedaco so aparece depois de iluminado */ usado += m->geo; if (k) usadoV += m->geo; PF(if (!k) { perto(c); pf.dFim += ch[c].dist; pf.nFimD++; }); if (!k && jaVeio[c] < 255) jaVeio[c]++; if (usado > pico) pico = usado; cargas++;
    if (!k && vidroTex) { Parte *q = (Parte *)g; if (!vidroCh) vidroCh = calloc(nch, 1); vidroCh[c] = 0; for (i = 0; i < m->np; i++) if (vidroTex[q[i].tex]) vidroCh[c] = 1; }
    if (!k) objetosConfere(c); else { void objetosLuz(int, int); objetosLuz(c, 1); }
}
void luzPronta(int c, int k) { if (k < 2 && ch[c].d[k]) { if (!ch[c].ok[0] && !ch[c].ok[1]) ch[c].nasce = 12; if (!ch[c].ok[k]) { ch[c].ok[k] = 1; if (!k) objetosConfere(c); else { void objetosLuz(int, int); objetosLuz(c, 1); } } } } /* r85: a malha que esperou a luz do dia tambem perde o que ja foi derrubado */
static int motS; static u8 *motC; u32 motKB[2][8]; /*MOT*/
void solta(int c, int k) { Chunk *h = &ch[c]; if (!h->d[k]) return; { extern u8 *vezes; if (!motC && vezes) motC = calloc(nch, 2); } if (motC) motC[c * 2 + k] = motS; { int luzDiaCancela(u8 *); if (luzDiaCancela(h->d[k])) h->ok[k] = 1; } /* a luz deste pedaco nao termina: sai da fila (e as texturas saem como as de um pedaco pronto) */ MalhaI *m = &ci[c].m[k]; u8 *d = h->d[k]; int i; if (h->ok[k]) { Parte *q = (Parte *)d; static u16 fe[1024]; int n = 0, j; for (i = 0; i < m->np; i++) { for (j = 0; j < n && fe[j] != q[i].tex; j++); if (j == n) { fe[n++] = q[i].tex; texSolta(q[i].tex); } } } espera(); free(d); h->d[k] = 0; h->ok[k] = 0; usado -= m->geo; if (k) usadoV -= m->geo; if (!h->d[0] && !h->d[1]) for (i = 0; i < nviv; i++) if (vivos[i] == c) { vivos[i] = vivos[--nviv]; break; } }
static inline int acha(int x, int y) { x -= gx0; y -= gy0; return x < 0 || y < 0 || x >= gnx || y >= gny ? -1 : grade[y * gnx + x]; }
int chunkEm(int ix, int iy) { return acha(ix, iy); }
/* o chao de verdade em volta de (x, z) ja chegou? Sem isto quem nasce num lugar fixo (helicoptero, barco) achava so a agua, em y 0 */
int chaoEmVolta(float x, float z) { int a, b; for (a = -1; a <= 1; a++) for (b = -1; b <= 1; b++) { int c = acha((int)floorf(x / T) + a, (int)floorf(-z / T) + b); if (c >= 0 && colU[c] != ~0u && colEst[c] != 2) return 0; } return 1; }
/* foco: de onde se esta ate onde se vai chegar. O mapa e pedido ao longo desse caminho, nao em circulo; quanto mais rapido, mais longe se olha */
CfgStream cfgS = {110, 130, 5, 2.5f, 70}; /* detalhe pedido ate 110 m e mantido ate 130 m, em todas as direcoes */ /* vista atras e dos lados ate 70 m (era 100): a memoria vai para o detalhe perto */
extern int exper; float velFoco, HD0 = 50; int rapido; static float vfx, vfz, fxA, fzA, prevX[3], prevZ[3], dirX, dirZ = 1; static int nPrev; /* pontos previstos do caminho (seguem a curva) e direcao do movimento */
static float ate(int c, float x, float z) { float h = T * .5f, dx = fabsf((ci[c].ix + .5f) * T - x) - h, dz = fabsf(-(ci[c].iy + .5f) * T - z) - h; if (dx < 0) dx = 0; if (dz < 0) dz = 0; return sqrtf(dx * dx + dz * dz); }
static float caixaAte(int c, float x, float z) { const float *b = ci[c].b; float dx = x < b[0] ? b[0] - x : x > b[3] ? x - b[3] : 0, dz = z < b[2] ? b[2] - z : z > b[5] ? z - b[5] : 0; return b[3] > b[0] ? sqrtf(dx * dx + dz * dz) : 1e9f; }
void perto(int c) { float a = ate(c, cx, cz), b = caixaAte(c, cx, cz); ch[c].dist = b < a ? b : a; } /* o mais perto entre o quadrado do chunk e a caixa real (predio que avanca sobre o vizinho conta pela parte mais proxima) */
extern int dirigindo; static float ramo[4][3]; static int nRamo; int semRuas; /* semRuas: bancada, previsao so pelo movimento como na r85 */
static float caminho(int c) { float d = ate(c, cx, cz), e; int i; for (i = 0; i < nPrev; i++) { e = ate(c, prevX[i], prevZ[i]) + 4 * (i + 1); if (e < d) d = e; } for (i = 0; i < nRamo; i++) { e = ate(c, ramo[i][0], ramo[i][1]) + 48 - 26 * ramo[i][2]; if (e < d) d = e; } return d; } /* outra saida do cruzamento a frente: conta, com desconto pela chance */
static void foco(void) {
    static float ax, az, tr; static u32 ant; u32 a = ciclos(); float dt = (a - ant) / 294912000.0f, vx, vz, k, h; ant = a; if (dt <= 0 || dt > .2f) { ax = px; az = pz; return; }
    vx = (px - ax) / dt; vz = (pz - az) / dt; ax = px; az = pz; if (vx * vx + vz * vz > 80 * 80) return; /* teleporte */
    k = 1 - expf(-3 * dt); vfx += (vx - vfx) * k; vfz += (vz - vfz) * k; velFoco = sqrtf(vfx * vfx + vfz * vfz);
    h = cfgS.antecipaMin + velFoco / 15; if (h > cfgS.antecipa) h = cfgS.antecipa; { extern float ioMsKB; if (ioMsKB > .5f) h *= ioMsKB > 1.1f ? 1.2f : 1 + (ioMsKB - .5f) / 3; } /* aparelho lento: olha mais longe, o pedido demora mais para chegar */
    { /* previsao em curva: o caminho segue a velocidade de giro, nao uma reta */ static float angA, w; float ang = atan2f(vfx, vfz), da = ang - angA, s = velFoco; int i; angA = ang; if (da > PI) da -= 2 * PI; if (da < -PI) da += 2 * PI; if (velFoco > 2) w += (da / dt - w) * k; else w = 0; if (w > 1.2f) w = 1.2f; if (w < -1.2f) w = -1.2f;
      nPrev = velFoco < 2 ? 0 : 3; if (velFoco > 2) { dirX = vfx / velFoco; dirZ = vfz / velFoco; }
      for (i = 0; i < nPrev; i++) { float t = h * (i + 1) / 3, a1 = ang + w * t; if (fabsf(w) < .02f) { prevX[i] = cx + vfx * t; prevZ[i] = cz + vfz * t; } else { prevX[i] = cx + s / w * (cosf(ang) - cosf(a1)); prevZ[i] = cz + s / w * (sinf(a1) - sinf(ang)); } }
      { /* r86: dirigindo, a curva que vale e a da rua (e as outras saidas do proximo cruzamento entram com menos peso); sem rua por perto fica a do movimento */
        int ruaPreve(float, float, float, float, float, float, float, const float *, int, float (*)[2], float (*)[3], int *); static float P_[3][2]; static int tem_, vez_; float D_[3]; nRamo = tem_ ? nRamo : 0;
        if (nPrev && dirigindo >= 0 && velFoco > 5 && !interior && !semRuas) { if (++vez_ % 3 == 0 || !tem_) { for (i = 0; i < 3; i++) D_[i] = s * h * (i + 1) / 3; tem_ = ruaPreve(px, pz, py, dirX, dirZ, s, w, D_, 3, P_, ramo, &nRamo); } } else { tem_ = 0; nRamo = 0; }
        if (tem_) for (i = 0; i < 3; i++) { prevX[i] = P_[i][0] + cx - px; prevZ[i] = P_[i][1] + cz - pz; } }
      fxA = nPrev ? prevX[2] - cx : 0; fzA = nPrev ? prevZ[2] - cz : 0; }
    /* correndo de carro o chao e a vista vem primeiro; o detalhe entra quando o disco sobra */
    if (velFoco > 11) { rapido = 1; tr = 0; } else if (velFoco < 8 && rapido && (tr += dt) > 1) rapido = 0;
    static const float H_[4] = {65, 34, 65, 65}, L_[4] = {150, 106, 150, 177}; HD0 = H_[fogModo & 3]; RAIO_LOD = L_[fogModo & 3]; { float f_ = fogVista() + 12; if (f_ < 60) f_ = 60; if (f_ < RAIO_LOD) RAIO_LOD = f_; if (exper & 8 && rapido && RAIO_LOD > 86) RAIO_LOD = 86; } trocaAgora = HD0; /* a vista vai ate pouco alem da nevoa */
}
/* metros de chao ja lido a frente, na direcao em que se anda */
int chaoFaltaC = -1; /* ultimo chunk sem chao a frente (medidor) */
float chaoFrente(void) { float d = 0, n = velFoco + .01f, x = px, z = pz, ux = vfx / n, uz = vfz / n; int i = 0; chaoFaltaC = -1; if (velFoco < 1) return 199;
    while (d < 160) { int c = acha((int)floorf(x / T), (int)floorf(-z / T)); if (c >= 0 && colU[c] != ~0u && colEst[c] != 2) { chaoFaltaC = c; return d; }
        if (i < nPrev) { float tx_ = prevX[i] + (px - cx), tz_ = prevZ[i] + (pz - cz), ex = tx_ - x, ez = tz_ - z, l = sqrtf(ex * ex + ez * ez); if (l < 8) { i++; continue; } ux = ex / l; uz = ez / l; } /* segue os pontos previstos (curva); depois deles, reto */
        x += ux * 8; z += uz * 8; d += 8; }
    return 199; }
/* metros de vista (simples ou detalhada) ja carregada a frente */
float vistaFrente(void) { float d, n = velFoco + .01f; if (velFoco < 1) return 99; for (d = 0; d < 96; d += 8) { int c = acha((int)floorf((px + vfx / n * d) / T), (int)floorf(-(pz + vfz / n * d) / T)); if (c >= 0 && ci[c].m[1].nl && !ch[c].ok[1] && !ch[c].ok[0]) return d; } return 99; }
#define RAIO_COL 62
static s16 colV[256]; static int ncolV;
u32 regColFora[4]; /* bancada: chao lido e jogado fora (tabela cheia, sem memoria), solto por distancia */
static void colSolta(int i) { regColFora[2]++; int c = colV[i]; free(col[c]); col[c] = 0; colEst[c] = 0; colV[i] = colV[--ncolV]; }
/* camada extra: pecas que o GTA IV guarda como sala e faltavam no mapa (piso de tunel, terreo de loja, fachada) */
typedef struct { u32 c, setor, tam, geo, np; } Ext; static Ext *ex; static int nex, extC = -1, nev; static u8 **exD; static s16 exV[96]; static float relogioR; static u8 *exBuf, *exRuim; static int exTent; static float exFoco = 1e9f, exZ;
static float extAte(int e) { return caminho(ex[e].c); }
static int orcaJa; /* etapa C: algo grande saiu da memoria; o orcamento do mapa e refeito ja (antes so a cada ~30 quadros, e o mapa ficava sem pedir detalhe com memoria sobrando) */
static void extSolta(int i) { int e = exV[i], k; orcaJa = 1; Parte *q = (Parte *)exD[e]; espera(); { int luzDiaCancela(u8 *); luzDiaCancela(exD[e]); } for (k = 0; k < (int)ex[e].np; k++) texSolta(q[k].tex); free(exD[e]); exD[e] = 0; exV[i] = exV[--nev]; }
static void extChegou(void) { Ext *e = &ex[extC]; if (somaE && somaDe(exBuf, e->tam) != somaE[extC]) { mapaRuim++; errosDisco++; ioCuidado(); if (exTent++ < 3) { ioPedeSeguro(1, e->setor, e->tam, exBuf); return; } free(exBuf); exBuf = 0; exRuim[extC] = 1; extC = -1; return; } u8 *t = exBuf + e->geo, *d; u32 n = *(u32 *)t; t += 16; while (n--) t += texPega((TexD *)t); d = realloc(exBuf, e->geo); exD[extC] = d ? d : exBuf; { int luzDiaAplica(int, int, const ChunkI *, int, u8 *); int k_; Parte *q_ = (Parte *)exD[extC]; for (k_ = 0; k_ < (int)e->np && !(q_[k_].fl & 512); k_++); if (k_ < (int)e->np) luzDiaAplica(e->c, 2, &ci[e->c], e->np, exD[extC]); } exV[nev++] = extC; extC = -1; exBuf = 0; }
/* a fachada perto do jogador nao pode faltar: se nao couber, sai a peca extra mais longe e depois o pedaco de mapa menos util */
int extPq[4]; static int abreEspaco(int c, u32 n, int k);
static u8 *extLugar(int m, float md) {
    u32 n = (ex[m].tam + 2047) & ~2047; u8 *d = memalign(64, n); int i, v;
    while (!d) { float pd = md + 8; for (v = -1, i = 0; i < nev; i++) { float a = extAte(exV[i]); if (a > pd) { pd = a; v = i; } } if (v < 0) break; extSolta(v); extPq[0]++; d = memalign(64, n); }
    if (!d && md < 40 && abreEspaco(ex[m].c, n, 0)) { extPq[1]++; d = memalign(64, n); }
    for (i = 0; !d && md < 40 && i < 10; i++) { int k = 0, j; float pd = 44; for (v = -1, j = 0; j < nviv; j++) { int q = vivos[j]; float a = ate(q, px, pz); if (a > pd) { pd = a; v = q; } } if (v < 0) break; k = ch[v].d[1] ? 1 : 0; solta(v, k); cedeu(v, k, 1); extPq[1]++; d = memalign(64, n); }
    if (!d) extPq[2]++; return d;
}
/* so varre a lista quando se andou um pouco */
static int extPede(float lim) { /* fachadas e pecas extras (a porta do apartamento de Bohan esta numa delas) */
    static s16 perto_[128]; static int np_; int i, m = -1; float md = lim; if (!nex || nev >= 96) return 0;
    if ((cx - exFoco) * (cx - exFoco) + (cz - exZ) * (cz - exZ) > 100) { exFoco = cx; exZ = cz; np_ = 0; memset(exRuim, 0, nex); for (i = 0; i < nex && np_ < 128; i++) if (ate(ex[i].c, cx, cz) < 150) perto_[np_++] = i; }
    { static float t_; if (relogioR - t_ > 1 || relogioR < t_) { t_ = relogioR; for (i = 0; i < np_; i++) if (exRuim[perto_[i]] == 2) exRuim[perto_[i]] = 0; } }
    for (i = 0; i < np_; i++) if (!exD[perto_[i]] && !exRuim[perto_[i]]) { float d = extAte(perto_[i]); if (d < md) { md = d; m = perto_[i]; } }
    if (m < 0) return 0;
    { u32 tot = 0; for (i = 0; i < nev; i++) tot += ex[exV[i]].geo; /* pecas grandes (tuneis, ate 3,7 MB) tiravam o lugar do detalhe do mapa: so de perto, e com teto para todas juntas */
      if ((ex[m].tam > 800 * 1024 && md > 25) || (tot + ex[m].tam > 2560 * 1024 && md > 15)) return 0; }
    if (!(exBuf = extLugar(m, md))) { barrados++; exRuim[m] = 2; return 0; } /* sem lugar: a vez passa para a proxima, e esta tenta de novo em 1 s */ extC = m; exTent = 0; ioPedeCol(1, ex[m].setor, ex[m].tam, exBuf); return 1;
}
void malhaExtraVidro(int c, int np, u8 *base);
void extraDesenha(float ate_) { int i; for (i = 0; i < nev; i++) { Ext *e = &ex[exV[i]]; if (ate(e->c, cx, cz) < (ate_ < 70 ? ate_ : 70)) malhaExtra(e->c, e->np, exD[exV[i]]); } }
int extraEstado(char *r) { int i, o = 0; for (i = 0; i < nex; i++) if (ate(ex[i].c, px, pz) < 40) { int k, f = 0; Parte *q = (Parte *)exD[i]; for (k = 0; q && k < (int)ex[i].np; k++) if (tblk[q[k].tex] < 0) f++; o += sprintf(r + o, " [%d,%d %.0fm %s partes %d sem textura %d]", ci[ex[i].c].ix, ci[ex[i].c].iy, ate(ex[i].c, px, pz), q ? "ok" : "FALTA", (int)ex[i].np, f); } o += sprintf(r + o, " barrados %d; extras: trocadas %d, mapa cedeu %d, sem lugar %d", barrados, extPq[0], extPq[1], extPq[2]); return o; }
int vidroExtra; void extraVidros(float ate_) { int i; if (vidroExtra) for (i = 0; i < nev; i++) { Ext *e = &ex[exV[i]]; float d = ate(e->c, cx, cz); if (d < (ate_ < 55 ? ate_ : 55)) malhaExtraVidro(e->c, e->np, exD[exV[i]]); } }
static void extInicia(void) { u32 *d = leTudo("EXTRA.IDX"); if (!d) return; texExtra = d[0] & 0xFFFF; vidroExtra = d[0] >> 31 ? 1 + (d[0] >> 16 & 1023) : 0; nex = d[1]; ex = (Ext *)(d + 2); exD = calloc(nex, 4); exRuim = calloc(nex, 1); }
/* ---- grupo: uma leitura do disco com varios pedacos vizinhos; depois cada um e descompactado, por fatias */
u32 regCai[10]; /* bancada: por que o que foi lido (ou pedido) nao ficou */ u32 regDeNovo[4]; u8 *vezes; int unidades(void) { return nu; } /* bancada: o que foi lido mais de uma vez */
u32 regUtil[4], regLeit, regBytes, regOcup, regQ, regAbrindo, regEspera, regK[4], regKn[4]; /* regK: bytes por tipo do pedido principal: 0 detalhe, 1 cidade de longe, 2 chao, 3 texturas */ /* registro: leituras, bytes, quadros com o disco ocupado, quadros com algo descompactando, quadros com leitura pronta esperando a descompressao */
typedef struct { int u[GMAX], n, i, k0, vivo, tent, tentI; u8 *d; u32 b0, tam; } Gr; static Gr G_[2], *grA = G_; static struct { Lz z; u8 *d; } dz;
#define gr (*grA) /* o grupo em uso: um pode ler do disco enquanto o outro e descompactado */
static u32 fimLeitura; /* onde o leitor parou no disco */ static struct { float n; int c, k; } cand_[12]; static int ncand_;
static void candPoe(float n, int c, int k) { int i, p = -1; if (ncand_ < 12) p = ncand_++; else { for (i = 0; i < 12; i++) if (p < 0 || cand_[i].n > cand_[p].n) p = i; if (cand_[p].n <= n) return; } cand_[p].n = n; cand_[p].c = c; cand_[p].k = k; }
static u32 livre(void); static int nUrg_, descUrg; static int lendo = -1, abrindo = -1; static float credV, credD; float trocaAgora = 34; int mzCel;
static int ocupado_(void) { return lendo >= 0 || G_[0].vivo || G_[1].vivo; }
static void desiste(int u) { int k = U_K(u), c = U_C(u); if (k == 2) colEst[c] = 0; else if (k == 3) pkP[c] = 0; else pend[c] &= ~(1 << k); }
/* pedacos que o aparelho nao consegue ler: 30 s de fora, para nao prender a fila tentando sem parar */
static struct { int u; float ate; } ruim_[32]; static int nRuim;
static void ruimPoe(int u) { int i; for (i = 0; i < nRuim && ruim_[i].u != u; i++); if (i == nRuim) { if (nRuim < 32) nRuim++; else i = u & 31; } ruim_[i].u = u; ruim_[i].ate = relogioR + 30; }
static void ruimAplica(void) { int i; for (i = nRuim - 1; i >= 0; i--) { int u = ruim_[i].u, k = U_K(u), c = U_C(u); if (ruim_[i].ate < relogioR) { ruim_[i] = ruim_[--nRuim]; continue; } if (k == 3) { if (!pk[c] && pkP[c] != 1) pkP[c] = 3; } else if (k < 2) PENA(c, k, 2); } }
static void castigo(int u) { int k = U_K(u), c = U_C(u); desiste(u); if (k == 3) pkP[c] = 3; else if (k < 2) PENA(c, k, 3); } /* sem memoria ou dado ruim: nao rele ate a proxima conta do orcamento */
static int chegou_, naCarga; static float notaDet(int c, float v, float troca); static int naTela(int c, float sy, float cyw);
/* quem sai quando falta memoria, do menos para o mais util: vista escondida pelo detalhe; vista fora da tela a mais de 60 m; detalhe atras ou fora do caminho.
   So sai quem tem nota maior que 'acima'. Devolve o setor e em *k o nivel */
static int vitVista; /* o pedido que precisa de lugar e de vista */
static u8 *vitJa; static int vitPerto; /* vitJa: ja contado nesta conta; vitPerto: o pedido esta embaixo do jogador, detalhe a mais de 36 m pode ceder */
/* r87: o detalhe mais perto da camera sempre pode tomar o lugar do mais longe (pelo menos 12 m a mais, para nao ficarem trocando). Antes, detalhe a menos de 60 m nunca saia:
   em lugar cheio os setores a 40 m, que chegaram antes, ocupavam tudo e o setor embaixo da camera ficava para sempre na versao de longe, com a divisa cortando o chao ao meio.
   Quem sai estando na tela so sai com a versao de longe ja pronta: preV pede essa versao antes */
static float *preV; static int vitDet; u32 regTroca; /* vitDet: o pedido e de detalhe perto; regTroca: bancada */
static int vitima(int c0, float acima, int *k) { int i, pi = -1; float pn = acima, v = velFoco > 6 ? velFoco : 6, sy = sinf(yaw), cyw = cosf(yaw), fv = fogVista();
    for (i = 0; i < nviv; i++) { int q = vivos[i]; float s_, d; int tl; if (q == c0) continue; u8 ja_ = vitJa ? vitJa[q] : 0; perto(q); d = ch[q].dist; if (vitDet && ch[q].d[0] && ch[q].ok[0] && !(ja_ & 1) && d < 60 && d > ch[c0].dist + 12 && ate(q, px, pz) > ate(c0, px, pz) + 8) { tl = naTela(q, sy, cyw); if (tl && ci[q].m[1].nl && !ch[q].ok[1]) { if (!preV) preV = calloc(nch, 4); if (preV) preV[q] = relogioR + 2; } else { s_ = d + (tl ? 0 : 10); if (s_ > pn) { pn = s_; pi = q; *k = 0; } } } if (ate(q, px, pz) < 36) continue; /* distancia de agora (a guardada podia ser de segundos atras) e nada a menos de 36 m do jogador sai: o pedaco embaixo do carro ficava sem detalhe e sem cidade, com os pilares invisiveis segurando */ tl = naTela(q, sy, cyw);
        if (ch[q].d[1] && !(ja_ & 2) && ch[q].ok[0] && d < trocaAgora) { s_ = 60; if (s_ > pn) { pn = s_; pi = q; *k = 1; } }
        else if (ch[q].d[1] && !(ja_ & 2) && ((!tl && d > 60) || d > fv * .85f)) { s_ = 25 + d / 10 + (tl ? 0 : 10); if (exper & 16 && velFoco > 3 && d < fv) { float ex_ = (ci[q].ix + .5f) * T - cx, ez_ = -(ci[q].iy + .5f) * T - cz, al_ = ex_ * dirX + ez_ * dirZ; if (al_ > -10) s_ -= 32; } /* r83: a cidade de longe do lado ou a frente volta a tela na proxima esquina: so cede lugar para pedido urgente */ if (s_ > pn) { pn = s_; pi = q; *k = 1; } }
        if (ja_ & 1) continue; if (ch[q].d[0] && velFoco > 11 && d > 30 && !tl && caminho(q) > 30) { s_ = 70 + d / 10; if (s_ > pn) { pn = s_; pi = q; *k = 0; } continue; } /* em velocidade: detalhe que ficou para tras, fora da tela, sai primeiro (lugar para a cidade da frente) */
        if (ch[q].d[0] && !(d < 60 || (d < trocaAgora && (tl || caminho(q) < 20)))) { s_ = notaDet(q, v, trocaAgora); /* detalhe perto, na tela ou no caminho, nunca sai (nem para outro detalhe: evita trocar um pelo outro sem parar) */ if (s_ >= 99) s_ = 50 + d / 10; if (s_ > pn) { pn = s_; pi = q; *k = 0; } }
        else if (vitPerto == 1 && ch[q].d[0] && d > 40 && (ch[q].ok[1] || (!tl && caminho(q) > 20))) { s_ = -40 + d / 10 + (tl ? 0 : 20); if (s_ > pn) { pn = s_; pi = q; *k = 0; } } /* ultimo recurso, so para o pedaco embaixo do jogador */
        else if (vitPerto == 2 && ch[q].d[0] && ((!tl && caminho(q) > 20) || (d > 44 && ch[q].ok[1]))) { s_ = d / 10 + (tl ? 0 : 10); if (s_ > pn) { pn = s_; pi = q; *k = 0; } } } /* buraco na tela (nem cidade de longe): o detalhe que a camera nao ve e que nao esta no caminho cede; depois o de mais de 44 m que ja tem a cidade de longe pronta */
    return pi; }
/* ---- memoria picada: ha 2 a 3 MB livres, mas em buracos pequenos, e um predio de 600 KB nao cabe em nenhum. Antes ele era lido, jogado fora
   (e lido de novo) e ainda tirava a versao simples de outros. Aqui os pedacos do mapa trocam de lugar ate sobrar um buraco inteiro de n bytes.
   Le os cabecalhos do alocador do newlib: 8 bytes antes de cada bloco (tamanho do anterior se livre; tamanho | bit 0 = anterior em uso). */
extern void *__malloc_av_[]; u32 regJunta[4]; /* tentativas, conseguidas, KB movidos, pior tempo em us */
#define BL_(p) ((u32 *)((u8 *)(p) - 8))
#define BT_(h) ((h)[1] & ~3u)
static int junta(u32 n) {
    static struct { u32 *h; u8 **l; u8 luz; } mv[960]; static struct { u32 *h; u32 t; s16 m; } el[2000]; int i, j, nm = 0, ne = 0, a, ma = -1, mb = -1; u32 mc = 1024 * 1024 + 1, t0 = ciclos(), top = (u32)__malloc_av_[2], quer = n + 256; int luzDiaMuda(u8 *, u8 *);
#ifdef MEDIDOR
    return 0;
#endif
    regJunta[0]++;
    for (i = 0; i < nviv; i++) for (j = 0; j < 2; j++) if (ch[vivos[i]].d[j] && nm < 400) { mv[nm].l = &ch[vivos[i]].d[j]; mv[nm++].luz = 1; }
    for (i = 0; i < ncolV; i++) if (col[colV[i]]) { mv[nm].l = &col[colV[i]]; mv[nm++].luz = 0; }
    for (i = 0; i < nev; i++) if (exD[exV[i]]) { mv[nm].l = &exD[exV[i]]; mv[nm++].luz = 1; }
    for (i = 0; i < npk; i++) if (pk[pkV[i]]) { mv[nm].l = &pk[pkV[i]]; mv[nm++].luz = 0; }
    for (i = 0; i < nm; i++) mv[i].h = BL_(*mv[i].l);
    for (i = 1; i < nm; i++) { __typeof__(mv[0]) x = mv[i]; for (j = i; j > 0 && mv[j - 1].h > x.h; j--) mv[j] = mv[j - 1]; mv[j] = x; }
    /* trechos seguidos de livre + mapa; el.m = -2 separa um trecho do outro */
    for (i = 0; i < nm && ne < 1990; i++) { u32 *h = mv[i].h, *p;
        if (!ne || el[ne - 1].h + el[ne - 1].t / 4 != h) { el[ne].h = 0; el[ne].t = 0; el[ne++].m = -2; if (!(h[1] & 1)) { el[ne].h = h - h[0] / 4; el[ne].t = h[0]; el[ne++].m = -1; } }
        el[ne].h = h; el[ne].t = BT_(h); el[ne++].m = i; p = h + BT_(h) / 4;
        if ((u32)p == top) { el[ne].h = p; el[ne].t = BT_(p); el[ne++].m = -1; } else if (!((p + BT_(p) / 4)[1] & 1)) { el[ne].h = p; el[ne].t = BT_(p); el[ne++].m = -1; } }
    { u32 tot = 0, cus = 0; for (a = 0, i = 0; i < ne; i++) { if (el[i].m == -2) { a = i + 1; tot = cus = 0; continue; } tot += el[i].t; if (el[i].m >= 0) cus += el[i].t;
        while (tot - el[a].t >= quer && a < i) { tot -= el[a].t; if (el[a].m >= 0) cus -= el[a].t; a++; }
        if (tot >= quer && cus < mc) { mc = cus; ma = a; mb = i; } } }
    if (ma < 0) return 0;
    { u8 *A = (u8 *)el[ma].h, *B = (u8 *)el[mb].h + el[mb].t; int ok = 1; espera();
      for (i = ma; i <= mb && ok; i++) if (el[i].m >= 0) { u8 **l_ = mv[el[i].m].l, *v = *l_, *q, *tr[24]; u32 g = el[i].t - 4; int nt = 0;
          while ((q = memalign(64, g)) && q >= A && q < B && nt < 24) tr[nt++] = q; /* caiu dentro do buraco que se quer abrir: segura e pede outro */
          if (q && q >= A && q < B) { free(q); q = 0; }
          if (q) { memcpy(q, v, g); *l_ = q; if (mv[el[i].m].luz) luzDiaMuda(v, q); regJunta[2] += g >> 10; } else ok = 0;
          while (nt) free(tr[--nt]); if (q) free(v); }
      { u32 us = (ciclos() - t0) / 295; if (us > regJunta[3]) regJunta[3] = us; } if (ok) regJunta[1]++; return ok; }
}
/* a leitura ja chegou e falta memoria para montar: solta o detalhe menos util (atras, fora do caminho) e a vista escondida na nevoa, ate 6 setores */
static int abreEspaco(int c0, u32 rs, int kq) { int t, solto = 0, k = 0; if (junta(rs)) return 1; vitVista = kq == 1;
    for (t = 0; t < 8; t++) { int pi = vitima(c0, 8, &k); void *x; if (pi < 0) break; motS = 4; solta(pi, k); motS = 0; cedeu(pi, k, 4); solto++; if ((x = memalign(64, rs))) { free(x); break; } if (junta(rs)) break; }
    vitVista = 0; return solto; }
/* r78: o chao nunca pode faltar (sem ele o carro cai por baixo do mapa). Nao coube: junta os buracos, tira o menos util do mapa, depois a peca extra
   e o pedaco mais longe (a mais de 44 m). Antes ele era jogado fora e pedido de novo na mesma hora, sem parar: o "Loading" de Bohan nao acabava */
u32 regChao[3]; static u8 *chaoLugar(int c, u32 n) { u8 *d = memalign(16, n); int t, i, v; float md, a; if (d) return d; regChao[0]++;
    if (ate(c, px, pz) > RAIO_COL + 20 && ate(c, cx, cz) > RAIO_COL + 20) return 0; /* chao longe, que so veio de carona: nao vale tirar nada */
    if (abreEspaco(c, n, 0) && (d = memalign(16, n))) return d;
    for (t = 0; t < 12; t++) { for (v = -1, md = 25, i = 0; i < nev; i++) if ((a = extAte(exV[i])) > md) { md = a; v = i; } if (v >= 0) extSolta(v); else { for (md = 44, i = 0; i < nviv; i++) if ((ch[vivos[i]].d[0] || ch[vivos[i]].d[1]) && (a = ate(vivos[i], px, pz)) > md) { md = a; v = vivos[i]; } if (v < 0) break; i = ch[v].d[1] ? 1 : 0; motS = 4; solta(v, i); motS = 0; cedeu(v, i, 5); }
        orcaJa = 1; if ((d = memalign(16, n))) return d; }
    regChao[1]++; return 0; }
/* para os modelos de carro e de moto: tira pedacos do mapa longe do jogador ate caber n bytes seguidos */
int mapaAbre(u32 n) { int c = chunkEm((int)floorf(px / T), (int)floorf(-pz / T)); void *x; if (c < 0) return 0; if (!(x = memalign(64, n))) { abreEspaco(c, n, 0); x = memalign(64, n); }
    { extern int vitPressa, pressaIo; int t, i; for (t = 0; !x && (vitPressa || pressaIo) && t < 6; t++) { int m = -1, k; float md = 45; for (i = 0; i < nviv; i++) { float d = ate(vivos[i], px, pz); if (d > md && (ch[vivos[i]].d[0] || ch[vivos[i]].d[1])) { md = d; m = vivos[i]; } } if (m < 0) break; k = ch[m].d[0] ? 0 : 1; solta(m, k); cedeu(m, k, 6); x = memalign(64, n); } } /* na loja de luxo, faltando carro: sai o setor mais longe, mesmo a vista */
    if (!x) return 0; free(x); orcaJa = 1; return 1; }
/* chamado enquanto o quadro espera o vblank ou o GS: o processador estaria parado, entao a geometria em curso descompacta aqui.
   So a descompressao (memoria pura); texturas e malhas prontas continuam no laco do jogo */
void streamOcioso(void) { { static u32 q_; if (ciclos() - q_ > 294912u) { q_ = ciclos(); ioQuadro(); } } /* a leitura seguinte sai assim que a anterior termina, sem esperar o proximo quadro (no console cada fatia custava um quadro) */ int cota = 16 * 1024; u32 t_ = ciclos(); (void)t_; if (naCarga || abrindo < 0 || !dz.d || dz.z.op == dz.z.oe) return; lzAnda(&dz.z, &cota); PF(pf.ocioso += ciclos() - t_); }
static u32 t0_ __attribute__((unused));
static u32 tAbre_; static float limAbre = 4; static int ocOk;
/* quanto do quadro sobra para o mapa: 30 quadros por segundo dao 33,3 ms; desconta o que o jogo ja gastou neste quadro e o que o desenho gastou no anterior. Quadro cheio: 1,5 ms (o resto vai no tempo ocioso do vblank); folgado: ate 12 */
static void sobraDoQuadro(void) { extern u32 tEE, fimQ; limAbre = 28.5f - (ciclos() - fimQ + tEE) / 294912.0f; if (limAbre < 1.5f) limAbre = 1.5f; if (limAbre > 12) limAbre = 12; tAbre_ = 0; ocOk = 1; }
int mapaFolgado(void) { return limAbre > 6; }
static void abre_(void); static void abre(void) { u32 t = ciclos(); abre_(); tAbre_ += ciclos() - t; }
u32 abT[8];
#define AB(i, x) ({ u32 q_ = ciclos(); __typeof__(x) w_ = (x); abT[i] += ciclos() - q_; w_; })
static void abre_(void) {
    int cota = 1 << 30; const u32 lim_ = carregaRapido ? ~0u : (u32)(294912 * limAbre); PF(if (descUrg) pf.qUrg++); u32 tq0 = ciclos() - tAbre_; /* tAbre_: carrega() pode abrir duas vezes no mesmo quadro */ /* no maximo ~4 ms por quadro: o resto fica para o proximo ou para o tempo ocioso */ /* aceita alguns FPS a menos para o detalhe chegar antes */ PF(t0_ = ciclos());
    LENTO_ANDA();
    while (gr.i < gr.n) {
        int u = gr.u[gr.i], k, c, r; if (u < 0) { gr.i++; continue; }
        if (ciclos() - tq0 > lim_) return;
        k = U_K(u); c = U_C(u); const u8 *s = gr.d + (U_OFF(u) - gr.b0); u32 ct = U_CT(u), cg = k >= 2 ? ct : U_CG(u);
        if (somaU && !dz.d && AB(0, soma16(s, ct)) != somaU[u]) { /* veio errado do aparelho: le so ele de novo, em fatias seguras */
            if (gr.tentI != gr.i + 1) { gr.tentI = gr.i + 1; gr.tent = 0; }
            if (gr.tent < 2 && (lendo >= 0 || extC >= 0)) return; mapaRuim++; errosDisco++; ioCuidado();
            if (gr.tent < 2) { u32 a_ = (U_OFF(u) - gr.b0) / 2048 * 2048, z_ = U_OFF(u) - gr.b0 + ct; gr.tent++; mapaRelido++; gr.vivo = 1; lendo = grA - G_; ioPedeSeguro(0, (gr.b0 + a_) / 2048, z_ - a_, gr.d + a_); return; }
            castigo(u); if (k != 2) ruimPoe(u); gr.i++; continue; }
        u32 tk_ = ciclos(); if (k == 2) { /* chao: pequeno, de uma vez */
            u32 ini, tam; colisaoOnde(c, &ini, &tam); gr.i++; cota -= tam;
            if (ncolV < 256 && lzTudo(s, ct, tx, tam) && colValida(tx, tam)) { int no = ((u16 *)tx)[1]; u8 *d = chaoLugar(c, tam + 32 + no / 8); if (d) { memcpy(d, tx, tam); memset(d + tam, 0, 32 + no / 8); col[c] = d; colV[ncolV++] = c; LENTO_POE(c, d); abT[1] += ciclos() - tk_; continue; } }
            { extern u32 regColFora[4]; regColFora[ncolV >= 256 ? 0 : 1]++; } colEst[c] = 0; pend[c] |= 32; barrados++; continue;
        }
        if (!dz.d) { u32 rs = k == 3 ? U_CG(u) : ci[c].m[k].geo; if (!(dz.d = memalign(64, rs)) && abreEspaco(c, rs, k)) dz.d = memalign(64, rs); if (!dz.d) { regCai[k & 3]++; regCai[8] += rs >> 10; { u32 l_ = livre(); regCai[9] += l_ >> 10; } PF(pf.falhaMem++; pf.cast[2]++); orcamento(); castigo(u); barrados++; gr.i++; continue; } lzIni(&dz.z, s, cg, dz.d, rs); abT[2] += ciclos() - tk_; }
        tk_ = ciclos(); while (1) { int fatia = carregaRapido ? 1 << 30 : 12 * 1024; if ((r = lzAnda(&dz.z, &fatia)) || ciclos() - tq0 > lim_) break; } /* fatias de ~1 ms, com o relogio na mao: antes 144 KB de uma vez levavam 14 ms */
        abT[3] += ciclos() - tk_; tk_ = ciclos(); if (!r) { PF(u32 p_ = ciclos() - t0_; pf.pr[gr.k0] += p_; if (p_ > pf.prM[gr.k0]) pf.prM[gr.k0] = p_); return; }
        u8 *g = dz.d; dz.d = 0; gr.i++;
        if (r < 0) { free(g); castigo(u); errosDisco++; continue; }
        if (k == 3) { if (npk < NPK && !pk[c]) { pk[c] = g; pkT[c] = U_CG(u); usado += pkT[c]; pkV[npk++] = c; if (!pkAte) pkAte = calloc(5 * NB, 4); if (pkAte) pkAte[c] = relogioR + 4; } else free(g); pkP[c] = 0; continue; }
        if (!lzTudo(s + cg, ct - cg, tx, ci[c].m[k].tam - ci[c].m[k].geo)) { free(g); castigo(u); errosDisco++; continue; }
        abT[4] += ciclos() - tk_; tk_ = ciclos(); malhaPronta(c, k, g); abT[5] += ciclos() - tk_;
    }
    PF(u32 p_ = ciclos() - t0_; pf.pr[gr.k0] += p_; if (p_ > pf.prM[gr.k0]) pf.prM[gr.k0] = p_);
    if (gr.d != grFixo) free(gr.d); gr.d = 0; usado -= gr.tam; gr.vivo = 0; chegou_ = 1;
}
/* o GS ja terminou e faltam `resta` ms para o vblank: abre os pedacos seguintes inteiros (malha e textura tambem), nao so a descompactacao do atual.
   Antes o processador ficava parado ate 14 ms por quadro com pedacos lidos esperando. So quando o laco do jogo chamou carrega() neste quadro */
void mapaOcioso(float resta) {
    int i, luzDiaFalta(void); void luzDiaOcioso(void); static int vez_; if (resta >= 3.5f && !naCarga && ocOk && !carregaRapido && luzDiaFalta() && (abrindo < 0 || ++vez_ & 1)) { luzDiaOcioso(); return; }
    if (resta < 3.5f || naCarga || !ocOk || carregaRapido || abrindo < 0) { if (resta > 1.2f || resta < 0) streamOcioso(); return; }
    float l_ = limAbre; u32 a_ = tAbre_; naCarga = 1; grA = &G_[abrindo]; limAbre = 1; tAbre_ = 0; abre_(); limAbre = l_; tAbre_ = a_; naCarga = 0;
    if (gr.vivo != 2) { abrindo = -1; for (i = 0; i < 2; i++) if (G_[i].vivo == 2) abrindo = i; }
}
void ociosoFim(void) { ocOk = 0; }
/* nota do detalhe em segundos (menor = antes), pela direcao do movimento:
   1 trajetoria imediata, 2 frente (mesmo a 10-20 m), 3 laterais perto, 4 longe ou atras. Acima de 8 nao vale pedir agora */
int lodTam = 1; static float alUlt; /* quanto o setor da ultima nota esta a frente (m) */
static float notaDet(int c, float v, float troca) {
    float ex = (ci[c].ix + .5f) * T - cx, ez = -(ci[c].iy + .5f) * T - cz, dx_ = velFoco > 2 ? dirX : sinf(yaw), dz_ = velFoco > 2 ? dirZ : cosf(yaw), al = ex * dx_ + ez * dz_, la = fabsf(ex * dz_ - ez * dx_), d = ch[c].dist, w = caminho(c), n;
    if (lodTam && d > 50) { float h = ci[c].b[4] - ci[c].b[1]; d = 50 + (d - 50) * (h < 9 ? 1.8f : h > 40 ? .75f : 1); } /* r81: alem de 50 m conta o tamanho na tela: predio alto pede o detalhe de mais longe, lote baixo de mais perto (a memoria vai para o que aparece) */
    alUlt = al;
    if (d > cfgS.pedeHD && !(w < 20 && al > 0 && d < cfgS.pedeHD + velFoco * 1.5f)) return 99; /* na trajetoria pede mais longe quanto mais rapido (130 km/h: ~134 m) */
    if (w < 20 && al > -16) n = (al > 0 ? al : 0) / v;
    else if (al > 0 && la < al * .8f + 16) n = d / v + 1.5f;
    else if (d < troca + 10) n = d / v + 3;
    else return d < troca + 30 ? d / v + 8 : 99;
    return d < troca ? n - 20 : n;
}
static inline int naTela(int c, float sy, float cyw) { float ex = (ci[c].ix + .5f) * T - cx, ez = -(ci[c].iy + .5f) * T - cz, d = ex * ex + ez * ez; if (d < 28 * 28) return 1; return ex * sy + ez * cyw > sqrtf(d) * .42f; }
/* vista: ate a nevoa na frente e no caminho; dos lados e atras so ate cfgS.vistaTras (o que a camera nao ve gasta memoria a toa) */
/* o detalhe ja esta na memoria e continua sendo o que aparece: a cidade de longe deste pedaco nao faz falta agora. Antes ela era solta com o detalhe perto
   e lida de novo assim que o predio ficava para tras: metade de toda a leitura de vista era repetida */
static inline int vistaDemais(int c, float d, int tl) { if (preV && preV[c] > relogioR) return 0; return ch[c].ok[0] && (d < trocaAgora + 18 || !tl); }
/* memoria apertada: a vista de tras era pedida, tirada para abrir lugar e pedida de novo sem parar */
static float vistaTras_(void) { return usado > orc / 100 * 72 ? 38 : cfgS.vistaTras; }
static int vistaQuer(int c, float w, float d, int tl) { return tl || w < d - 5 ? w <= RAIO_LOD : d <= vistaTras_(); }
static float hdAgora; u8 *jaVeio; /* jaVeio: quantas vezes o detalhe de cada setor chegou (o medidor conta as recargas) */
/* vale trazer junto? So o que nao vai ser solto logo: sem carregar e descarregar o mesmo bairro */
static int quer(int u) {
    int k = U_K(u), c = U_C(u), b;
    if (k == 3) return 0;
    if (k == 2) return !colEst[c] && !(pend[c] & 32) && ncolV < 240 && (ate(c, cx, cz) < RAIO_COL + 40 || caminho(c) < RAIO_COL + 16);
    if (ch[c].d[k] || pend[c] >> k & 5 || pend[c] & (k ? 64 : 16)) return 0; perto(c);
    if (k == 1) { float w; int tl_; b = pacoteDe(c, 1); if ((semPacote(c, 1) && pkP[b] != 2) || pkP[b] == 3) return 0; w = caminho(c); tl_ = naTela(c, sinf(yaw), cosf(yaw)); return !vistaDemais(c, ch[c].dist, tl_) && (tl_ || w < ch[c].dist - 5 ? w <= RAIO_LOD + 4 : ch[c].dist <= vistaTras_() + 10); }
    b = bairroDe(c); return notaDet(c, velFoco > 6 ? velFoco : 6, trocaAgora) < 8 && (pkU[b] == ~0u || pk[b] || pkP[b] == 2) && pkP[b] != 3;
}
/* uma leitura fisica por segmento de bairro: no disco cada bairro e [vista][chao][texturas][detalhe], tudo junto.
   O segmento inteiro vem de uma vez (o que nao e preciso passa direto, sem nova busca); so encolhe se nao couber */
static int juntaPk = -1; u32 regPkSo, regInutil, regCede; /* bancada: texturas pedidas sozinhas; solturas evitadas; detalhe longe que cedeu lugar */
static int grupo(int u0, u32 cru) {
    int fixoLivre = grFixo && G_[0].d != grFixo && G_[1].d != grFixo; u32 teto = fixoLivre ? GFIXO : 256 * 1024, falta; /* cabe no buffer fixo; com ele ocupado, so um pedido pequeno (sem precisar de um bloco grande de memoria) */ int k0 = U_K(u0), b = k0 == 3 ? bairroPk(U_C(u0)) : bairroDe(U_C(u0)), det = k0 == 0 || (k0 == 3 && U_C(u0) < NB), vb = k0 == 3 ? U_C(u0) : k0 == 2 ? -1 : pacoteDe(U_C(u0), k0), L0, lo, hi, j, i, n; static signed char q[GMAX];
#define SPAN(a, z) (U_OFF(z) + U_CT(z) - (U_OFF(a) & ~2047u))
#define Q(j) q[(j) - L0]
    lo = det ? bB[b] : bA[b]; hi = (det ? bF[b] : bB[b]) - 1; if (lo < 0 || hi < lo || u0 < lo || u0 > hi) lo = hi = u0;
    if (sB) { int a0 = det ? sB : 0, z0 = det ? nu - 1 : sB - 1; lo = u0 - GMAX / 2; hi = u0 + GMAX / 2 - 1; if (lo < a0) lo = a0; if (hi > z0) hi = z0; } /* disco em ordem de ruas: a leitura atravessa bairros vizinhos na rua (o que nao e preciso e cortado pelas lacunas) */
    if (hi - lo >= GMAX) { if (u0 - lo >= GMAX / 2) lo = u0 - GMAX / 2; if (hi > lo + GMAX - 1) hi = lo + GMAX - 1; }
    { /* etapa D: lendo a cidade de longe de um bairro, o detalhe e as texturas do mesmo bairro vem na mesma busca (sao vizinhos no disco), se forem queridos e couberem */
      int junta = !det && !sB && bF[b] > hi + 1 && bF[b] - 1 - lo < GMAX; if (junta) { hi = bF[b] - 1; if (pkU[b] != ~0u && !pk[b] && pkP[b] == 0 && npk < NPK - 18) { pkP[b] = 2; juntaPk = b; } } }
    L0 = lo; (void)cru;
    /* r81: as texturas do bairro podem estar longe do pedaco no disco; os dois juntos nao cabiam na leitura, ela falhava e o pedaco ficava de castigo para sempre (rua sem detalhe com o jogador parado em cima). Agora as texturas vem antes, sozinhas */
    if (k0 < 2 && pkU[vb] != ~0u && !pk[vb] && !pkP[vb] && npk < NPK - 8) { int u1 = pkU[vb]; u32 vao = u1 < u0 ? U_OFF(u0) + U_CT(u0) - (U_OFF(u1) & ~2047u) : U_OFF(u1) + U_CT(u1) - (U_OFF(u0) & ~2047u); if (u1 < lo || u1 > hi || u1 > u0 || vao > teto) { regPkSo++; return grupo(u1, 0); } }
    if (k0 != 2 && pkU[vb] != ~0u && !pk[vb]) { if (npk >= NPK - 8 || pkP[vb] == 3 || pkP[vb] == 1 || (int)pkU[vb] < lo) { barrados++; if (juntaPk >= 0) { if (pkP[juntaPk] == 2) pkP[juntaPk] = 0; juntaPk = -1; } return 0; } pkP[vb] = 2; } /* pkP 1: as texturas do bairro ja estao a caminho na outra leitura */
    static int mk_[GMAX]; int nmk = 0; if (!det) for (j = lo; j <= hi; j++) if (U_K(j) == 3 && U_C(j) >= NB) { int b2 = U_C(j); if (b2 != vb && !pk[b2] && !pkP[b2] && npk + nmk < NPK - 18) { pkP[b2] = 2; mk_[nmk++] = b2; } } /* vista: as quadras vizinhas do bairro podem vir juntas, cada uma com as suas texturas */
    if (sB && det) for (j = lo; j <= hi; j++) if (U_K(j) == 3) { int b2 = U_C(j); if (b2 != b && !pk[b2] && !pkP[b2] && npk + nmk < NPK - 18) { pkP[b2] = 2; mk_[nmk++] = b2; } } /* bairros vizinhos na mesma leitura: as texturas deles podem vir junto */
    for (j = lo; j <= hi; j++) Q(j) = j == u0 || quer(j) || (U_K(j) == 2 && !colEst[U_C(j)] && !(pend[U_C(j)] & 32) && ncolV < 200 && ate(U_C(j), cx, cz) < RAIO_COL + 66); /* o chao do bairro e vizinho da cidade de longe no disco: vem na mesma busca, antes de ser preciso (busca e o que custa no DVD) */
    for (j = lo; j <= hi; j++) if (U_K(j) == 3 && j != u0) { Q(j) = 0; if (!pk[U_C(j)] && pkP[U_C(j)] != 1) for (i = j + 1; i <= hi; i++) if (Q(i) && U_K(i) < 2 && pacoteDe(U_C(i), U_K(i)) == U_C(j)) { Q(j) = 1; break; } }
    if (vb >= 0 && pkP[vb] == 2) pkP[vb] = 0;
    if (juntaPk >= 0) { if (pkP[juntaPk] == 2) pkP[juntaPk] = 0; juntaPk = -1; }
    while (nmk) { nmk--; if (pkP[mk_[nmk]] == 2) pkP[mk_[nmk]] = 0; }
    /* sem lugar no buffer ou na memoria: tira das pontas o que esta mais longe do pedido; nunca o pedido nem as texturas que ele usa */
    for (n = 0; n < 2 * GMAX; n++) {
        while (hi > lo && !Q(hi)) hi--; while (lo < hi && !Q(lo)) lo++;
        for (falta = 0, j = lo; j <= hi; j++) if (Q(j) && U_K(j) != 2) falta += U_K(j) == 3 ? U_CG(j) : ci[U_C(j)].m[U_K(j)].geo;
        if (SPAN(lo, hi) <= teto && usado + falta + SPAN(lo, hi) <= orc) break;
        { int fixo_ = vb >= 0 && !pk[vb] && lo == (int)pkU[vb]; if (hi > u0 && (hi - u0 >= u0 - lo || fixo_)) Q(hi) = 0; else if (lo < u0 && !fixo_) Q(lo) = 0; else break; }
    }
    if (!Q(u0)) return 0;
    { extern float ioMsKB, ioBusca; int a_ = u0, z_ = u0; u32 g_, vale_ = ioMsKB > 0 ? (u32)(ioBusca / ioMsKB) * 1024 : 48 * 1024; if (vale_ < 24 * 1024) vale_ = 24 * 1024; if (vale_ > 160 * 1024) vale_ = 160 * 1024; /* r86: ler o trecho sem uso so vale enquanto custa menos que outra busca, medido no proprio aparelho */ /* so junta o que esta perto no disco: um trecho curto sem uso passa direto; um comprido corta a leitura (as texturas do bairro sempre vem) */
      for (j = u0 + 1, g_ = 0; j <= hi; j++) { if (Q(j)) { if (g_ > vale_) break; z_ = j; g_ = 0; } else g_ += U_CT(j); }
      for (j = u0 - 1, g_ = 0; j >= lo; j--) { if (Q(j)) { if (g_ > vale_) break; a_ = j; g_ = 0; } else g_ += U_CT(j); }
      if (vb >= 0 && pkU[vb] != ~0u && !pk[vb] && (int)pkU[vb] >= lo && (int)pkU[vb] < a_) a_ = pkU[vb]; /* as texturas do pedido vem sempre; antes, com um pedaco querido no meio, a leitura parava nele e o pedido caia */
      for (j = lo; j < a_; j++) Q(j) = 0; for (j = z_ + 1; j <= hi; j++) Q(j) = 0; lo = a_; hi = z_; }
    for (j = lo; j <= hi; j++) if (Q(j) && U_K(j) < 2) { int p_ = pacoteDe(U_C(j), U_K(j)); if (pkU[p_] != ~0u && !pk[p_] && !((int)pkU[p_] >= lo && Q(pkU[p_]))) Q(j) = 0; } /* pedaco sem as texturas do bairro: fica */
    if (!Q(u0)) return 0; /* o pedido principal caiu: nada a ler (testar antes de alocar, senao o buffer vaza) */
    u32 s0 = U_OFF(lo) / 2048, tam = (U_OFF(hi) + U_CT(hi) + 2047) / 2048 * 2048 - s0 * 2048;
    u8 *d = tam <= GFIXO && fixoLivre ? grFixo : memalign(64, tam); if (!d) { barrados++; pend[U_K(u0) < 2 ? U_C(u0) : 0] |= U_K(u0) < 2 ? 4 << U_K(u0) : 0; return 0; } /* sem memoria: nao repete o mesmo pedido a cada quadro */
    PF({ u32 u_ = 0; for (j = lo; j <= hi; j++) if (Q(j)) u_ += U_CT(j); pf.utilKB += u_ >> 10; }); /* bytes que serao usados, contra os lidos */
    for (gr.n = 0, j = lo; j <= hi; j++) { int u = Q(j) ? j : -1, k = U_K(j), c = U_C(j); gr.u[gr.n++] = u; if (u < 0) continue; if (k == 2) colEst[c] = 1; else if (k == 3) pkP[c] = 1; else { pend[c] |= 1 << k; PF(if (!k) { perto(c); pf.dPede += ch[c].dist; pf.nPedeD++; if (eleg_ && eleg_[c]) { pf.tFila += ciclos() - eleg_[c]; pf.nFila++; eleg_[c] = 0; } }); } }
    { extern u8 *vezes; for (j = lo; j <= hi; j++) if (Q(j)) { regUtil[U_K(j)] += U_CT(j); if (vezes) { if (vezes[j]) { regDeNovo[U_K(j)] += U_CT(j); if (U_K(j) < 2 && motC) { motKB[U_K(j)][motC[U_C(j) * 2 + U_K(j)] & 7] += U_CT(j); motC[U_C(j) * 2 + U_K(j)] = 0; } } vezes[j] = 1; } } }
    regLeit++; regBytes += tam; regK[k0 & 3] += tam; regKn[k0 & 3]++; lendo = grA - G_; fimLeitura = U_OFF(hi) + U_CT(hi); gr.d = d; gr.b0 = s0 * 2048; gr.tam = tam; gr.tentI = 0; gr.vivo = 1; gr.i = 0; gr.k0 = k0 == 1 ? 0 : k0 == 2 ? 2 : 1; usado += tam; if (usado > pico) pico = usado; ioPede(s0, tam, d); return 1;
#undef Q
#undef SPAN
}
static void pkSolta(int i);
/* r87: texturas de um bairro cujo detalhe perto ja chegou todo (as imagens ja estao na memoria de video): 100 a 400 KB que so serviam para um pedaco futuro. Saem antes de qualquer malha */
static void pkSobra(float d0) { int i, x, y; for (i = npk - 1; i >= 0 && usado > orc / 100 * 80; i--) { int b = pkV[i], g_, falta = 0; if (b >= NB || pkP[b] == 1 || (pkAte && pkAte[b] > relogioR)) continue; g_ = bGrade[b]; for (y = 0; y < 4 && !falta; y++) for (x = 0; x < 4; x++) { int c = acha((g_ % nbx + bx0) * 4 + x, (g_ / nbx + by0) * 4 + y); if (c >= 0 && ci[c].m[0].nl && ((pend[c] & 1) || (!ch[c].d[0] && ate(c, cx, cz) < (d0 > 30 ? d0 : 30) + 6))) falta = 1; } if (!falta) pkSolta(i); } }
static int carrega1(void);
int carrega(void) { { void luzDiaAnda(void); u32 q_ = ciclos(); luzDiaAnda(); abT[6] += ciclos() - q_; } sobraDoQuadro(); naCarga = 1; int r = carrega1(); if (chegou_) { chegou_ = 0; r = carrega1(); chegou_ = 0; } naCarga = 0; return r; } /* terminou uma leitura: a proxima sai ja, sem esperar o quadro */
float fogVista(void);
static int carrega1(void) { // devolve 0 quando nao ha nada a fazer
    int i, x, y, trab = 0; regQ++; if (lendo >= 0 || extC >= 0) regOcup++; if (abrindo >= 0) regAbrindo++; if (G_[0].vivo == 2 && G_[1].vivo == 2) regEspera++;
    if (extC >= 0) { if (ioAnda()) { PF(u32 l_ = ciclos() - pf.tPede; pf.n[3]++; pf.by[3] += ex[extC].tam; pf.lat[3] += l_; if (l_ > pf.latM[3]) pf.latM[3] = l_); chegou_ = 1; extChegou(); } }
    else if (lendo >= 0 && ioAnda()) { grA = &G_[lendo]; PF(u32 l_ = ciclos() - pf.tPede; pf.n[gr.k0]++; pf.by[gr.k0] += gr.tam; pf.lat[gr.k0] += l_; if (l_ > pf.latM[gr.k0]) pf.latM[gr.k0] = l_); gr.vivo = 2; lendo = -1; chegou_ = 1; }
    if (abrindo < 0) for (i = 0; i < 2; i++) if (G_[i].vivo == 2 && abrindo < 0) abrindo = i;
    if (abrindo >= 0) { grA = &G_[abrindo]; MEDE(6, abre()); trab = 1; if (gr.vivo != 2) { abrindo = -1; for (i = 0; i < 2; i++) if (G_[i].vivo == 2) abrindo = i; } }
    if (lendo >= 0 || extC >= 0) return 1;
    for (i = 0; i < 2 && G_[i].vivo; i++); if (i == 2) return 1; grA = &G_[i]; /* ha espaco: o proximo pedido sai ja, mesmo com outro grupo descompactando */
    { static int pulo_; if (limAbre <= 1.5f && !carregaRapido && !pulo_ && !interior) { pulo_ = 1; return 1; } pulo_ = 0; } /* r81: quadro ja cheio: a escolha do proximo pedido (~1,5 ms) espera um quadro */
    /* uma fila so, em camadas (menor nota sai antes): chao no caminho; detalhe onde o jogador esta (< 20 m); buraco na tela ate 80 m;
       detalhe ate a troca; buraco mais longe; vista a frente pelo tempo ate chegar; detalhe de 50 a 80 m a frente; o resto */
    u32 tv_ = ciclos(); float v = velFoco > 6 ? velFoco : 6, sy = sinf(yaw), cyw = cosf(yaw), troca = trocaAgora, nv = 1e9, nd = 1e9, nc = 1e9, fv = fogVista(); int mv = -1, md = -1, mc = -1, r = (int)((RAIO_LOD + sqrtf(fxA * fxA + fzA * fzA)) / T) + 1, X = (int)floorf(cx / T), Y = (int)floorf(-cz / T); barrados = 0; hdAgora = troca + 10;
    ncand_ = 0; nUrg_ = 0; int rapido_ = velFoco > 11; /* ~40 km/h */
    for (y = Y - r; y <= Y + r; y++) for (x = X - r; x <= X + r; x++) {
        int c = acha(x, y); if (c < 0) continue; perto(c); float w = caminho(c), d = ch[c].dist, n; int tl = naTela(c, sy, cyw), nada = !ch[c].ok[0] && !ch[c].ok[1];
        if (!colEst[c] && !(pend[c] & 32) && colU[c] != ~0u && w < RAIO_COL && w < nc) { nc = w; mc = c; }
        int lado_ = 0; if (rapido_) { float ex_ = (ci[c].ix + .5f) * T - cx, ez_ = -(ci[c].iy + .5f) * T - cz; lado_ = ex_ * dirX + ez_ * dirZ < -20 ? 2 : fabsf(ex_ * dirZ - ez_ * dirX) > 56 ? 1 : 0; }
        if (ci[c].m[1].nl && !ch[c].d[1] && !(exper & 2 && lado_ && w > 45) && !(pend[c] >> 1 & 5) && !(pend[c] & 64) && vistaQuer(c, w, d, tl) && !vistaDemais(c, d, tl) && !(pkP[pacoteDe(c, 1)] & 1) && (usadoV + ci[c].m[1].geo < orc * (rapido_ ? 65 : 40) / 100 || (nada && tl && w < fv))) { /* vista ate 40% do orcamento; acima disso so tapando buraco na tela */
            n = nada && tl && w < fv ? (w < 80 ? -35 : -25) + w / v : w / v * (tl ? 1 : 1.6f) * (d > fv * .7f ? 1.5f : 1);
            if (rapido_ && nada && (tl || w < d - 5)) n = (w < 35 ? -66 : w < 48 ? -62 : -42) + w / v; /* em velocidade, a cidade de longe no caminho ate 35 m vem antes ate do detalhe embaixo do carro (a leitura e 4x menor: aparece algo logo, o detalhe vem depois) */ /* em velocidade (como no GTA de PS2): a cidade simplificada a frente vem antes do detalhe que nao esta embaixo do carro */
            if (preV && preV[c] > relogioR && ch[c].ok[0]) n = -58; candPoe(n, c, 1); if (n < nv) { nv = n; mv = c; } }
        if (RAIO_HD > 0 && ci[c].m[0].nl && !ch[c].d[0] && !(pend[c] & 21) && (n = notaDet(c, v, troca)) < 8 && !(exper & 4 && lado_ == 2 && !tl && d > 4)) {
            if (d < 20) n = -60 + d / v; else if (d < 60) n = -50 + d / 10 - (w < 20 ? 4 : 0) - (tl ? 2 : 0); /* vizinhanca: frente, lados, atras e diagonais ate 40 m; trajetoria e tela so somam prioridade */ else if (n < 0) n += tl || w < 20 ? -20 : -8; /* perto: na tela ou no caminho primeiro; dos lados e atras depois do buraco perto */ else if (w < 20 && alUlt > 0) n -= 32; /* trajetoria a frente alem da troca: antes da vista longe */ else if (!tl) n += 1;
            if (!ci[c].m[1].nl && (tl || w < d - 5) && w < 60) n = (w < 35 ? -68 : -45) + w / v; /* pedaco sem cidade de longe (so detalhe, como debaixo do trem elevado): sem o detalhe nao aparece nada; vem como a cidade de longe dos outros */
            else if (rapido_ && d > 25 && n > -55 && !(exper & 1 && w < 14 && d < 60 && lado_ == 0)) n += 30; /* em velocidade o detalhe longe do carro espera a cidade simplificada */
            if (n < -30) nUrg_++;
            PF(if (eleg_ && !eleg_[c]) eleg_[c] = ciclos() | 1); candPoe(n, c, 0); if (n < nd) { nd = n; md = c; } }
    }
    abT[7] += ciclos() - tv_; descUrg = nUrg_ >= 2 || velFoco > 15;
    if (mc >= 0 && (nc < 34 || (nv > -30 && nd > -45))) return grupo(colU[mc], 0) || trab; /* o chao longe espera a cidade que falta na tela: na pista a altura da rua segura o carro */
    if (interior != 2 && !trab && (extPede(30) || (nd >= 0 && nv >= 0 && extPede(58)))) return 1; /* peca extra a menos de 30 m vem antes do detalhe e da vista: fachada e porta perto do jogador nao podem faltar */
    if (md < 0 && mv < 0) return mc >= 0 ? grupo(colU[mc], 0) || trab : trab;
    int mk = md < 0 ? 1 : mv < 0 ? 0 : nv < nd ? 1 : 0, c;
    { /* como o elevador: entre os pedidos quase tao urgentes quanto o primeiro (ate 1,5 s), le o que esta mais perto de onde o disco parou */
      float nb_ = mk ? nv : nd, lim_; { extern float ioBusca; float b_ = ioBusca / 65; if (b_ > 1.5f) b_ = 1.5f; if (b_ < .25f) b_ = .25f; lim_ = nb_ + (nb_ < -15 ? b_ / 3 : b_); } /* busca cara (DVD, ~100 ms): junta mais; pendrive e HD: a ordem de urgencia manda */ u32 md_ = ~0u; int i_;
      for (i_ = 0; i_ < ncand_; i_++) if (cand_[i_].n <= lim_) { u32 o_ = U_OFF(ci[cand_[i_].c].m[cand_[i_].k].setor), dd_ = o_ > fimLeitura ? o_ - fimLeitura : (fimLeitura - o_) * 2; if (dd_ < md_) { md_ = dd_; if (cand_[i_].k) { mv = cand_[i_].c; nv = cand_[i_].n; mk = 1; } else { md = cand_[i_].c; nd = cand_[i_].n; mk = 0; } } } }
    c = mk ? mv : md; u32 tam = ci[c].m[mk].geo;
    if (!(mk && preV && preV[c] > relogioR && usado + tam < orc + 160 * 1024) && (usado + tam > orc || (!mk && blocosUsados > NBLOCOS * 9 / 10))) { /* sem lugar: solta o detalhe menos util (fora da tela, atras, longe) */
        /* sem lugar: sai o menos relevante (nota maior), so se for bem menos relevante que o pedido; quem sai fica 2 s fora */
        float nq = mk ? nv : nd; int tent, solto = 0, i_, nl_ = 0, cheioT = !mk && blocosUsados > NBLOCOS * 9 / 10; static struct { s16 c, k; } sai_[12]; u32 abre_n = 0;
        /* r81: primeiro faz a conta de quem sairia; so solta se der para caber. Antes soltava e mesmo assim nao cabia: cidade perdida e lida de novo */
        if (!vitJa) vitJa = calloc(nch, 1); vitVista = mk; vitPerto = mk ? (nq < -5 && !ch[c].ok[0] ? 2 : 0) : ch[c].dist < 20; vitDet = !mk && ch[c].dist < 44; if (!mk && usado + tam > orc) pkSobra(ch[c].dist);
        for (tent = 0; vitJa && tent < 12 && (usado + tam > orc + abre_n || (cheioT && tent < 3)); tent++) { int pk_ = 0, pi = vitima(c, nq + 2, &pk_); if (pi < 0) break; if (pk_ == 0 && ch[pi].dist < 60) regCede++; vitJa[pi] |= 1 << pk_; sai_[nl_].c = pi; sai_[nl_++].k = pk_; abre_n += ci[pi].m[pk_].geo; }
        vitVista = vitPerto = vitDet = 0; for (i_ = 0; i_ < nl_; i_++) vitJa[sai_[i_].c] = 0;
        if (usado + tam > orc + abre_n) { regInutil += nl_; nl_ = 0; }
        for (i_ = 0; i_ < nl_; i_++) { int pi = sai_[i_].c, pk_ = sai_[i_].k; motS = 3; solta(pi, pk_); motS = 0; cedeu(pi, pk_, 7); /* r86: a cidade de longe que cedeu lugar volta em ~0,5 s se fizer falta na tela; eram ate 4 s de buraco */ PF(pf.soltas++; pf.cast[3]++); solto++; }
        if (solto && usado + tam <= orc && (mk || blocosUsados <= NBLOCOS * 9 / 10)) goto cabe_;
        if (!mk) regCai[nd < -30 ? 4 : 5]++; if (mk ? nv < -5 : nd < -30 || ch[c].dist < 60) { pend[c] |= mk ? 64 : 16; PF(pf.cast[4]++); } /* r81: buraco na tela e detalhe perto tentam de novo em ~0,25 s, nao em 4 */ else { PENA(c, mk, 8); PF(pf.cast[0]++); } /* nao cabe agora: o detalhe perto tenta de novo em ~0,25 s; o resto espera a proxima conta do orcamento */
        barrados++; PF(pf.barra++); if (mk || mv < 0) return solto || trab; mk = 1; c = mv; tam = ci[c].m[1].geo; if (usado + tam > orc) return solto || trab;
    }
cabe_:
    /* lugar garantido antes de ler: sem isto o predio grande vinha do disco (0,6 s de pendrive) e era jogado fora */
    if (!mk) { void *x_ = memalign(64, tam + 64); if (!x_ && !junta(tam + 64)) { if (ch[c].dist < 24) { abreEspaco(c, tam + 64, 0); x_ = memalign(64, tam + 64); } } else if (!x_) x_ = memalign(64, tam + 64);
        if (!x_) { regCai[4]++; pend[c] |= nd < -30 ? 16 : 4; barrados++; if (mv < 0) return trab; mk = 1; c = mv; tam = ci[c].m[1].geo; if (usado + tam > orc) return trab; } else free(x_); }
    if (grupo(ci[c].m[mk].setor, tam)) { if (mk) credV += gr.tam; else credD += gr.tam; return 1; }
    if (!mk) { regCai[6]++; pend[c] |= 16; PF(pf.cast[4]++); } else if (semPacote(c, 1)) pend[c] |= 64; else { PENA(c, mk, 9); PF(pf.cast[1]++); } return trab; /* nao deu agora (texturas do bairro a caminho, sem buffer): o detalhe tenta de novo em ~0,25 s */
}
/* E7: o orcamento acompanha a memoria que sobra de verdade, deixando folga para o resto do jogo */
#ifdef MEDIDOR
#undef malloc
#undef free
#endif
static u32 livre(void) { static void *p[48]; int n = 0; u32 t = 0, s = 1 << 20; while (n < 48 && s >= 64 * 1024) { void *q = malloc(s); if (q) { p[n++] = q; t += s; } else s >>= 1; } while (n) free(p[--n]); return t; }
#ifdef MEDIDOR
#define malloc smM
#define free smF
#endif
/* r88: people, cars and big pieces that came in after the map had left less than the margin; the budget only stopped growing and the margin stayed eaten (64 KB free). Now the far pieces that nobody sees give the difference back */
static u32 short_; u32 regGave; static void giveBack(void) { u32 u0 = usado; int n = 0; while (usado + short_ > u0 && n++ < 6) { int k = 0, i; vitVista = vitPerto = vitDet = 0; i = vitima(-1, 20, &k); if (i < 0) break; motS = 3; solta(i, k); motS = 0; cedeu(i, k, 7); } regGave += u0 - usado; }
/* nearly nothing left (a mission makes its people and cars all at once): even while something is being read, the pieces behind the camera and the ones beyond 44 m whose far version is there make room */
static void giveUrgent(void) { u32 l = livre(), u0 = usado; int n = 0; if (l >= 448 * 1024) return; l = 768 * 1024 - l; while (u0 - usado < l && n++ < 6) { int k = 0, i; vitVista = vitDet = 0; vitPerto = 0; i = vitima(-1, 20, &k); if (i < 0) { vitPerto = 2; i = vitima(-1, -60, &k); vitPerto = 0; } if (i < 0) break; motS = 3; solta(i, k); motS = 0; cedeu(i, k, 7); } regGave += u0 - usado; }
/* a mission is about to start: it makes its people, cars and movements in the first frames, so the map gives the room back before and not after */
void mapMakeRoom(u32 want) { int n = 0; while (livre() < want && n++ < 12) { u32 u0 = usado; short_ = want - livre(); giveBack(); if (usado == u0) break; } short_ = 0; orcaJa = 1; }
static void orcamento(void) { extern int vitPressa; int storyOn(void); u32 l = livre(), o, r = (vitPressa || storyOn() ? 1664 : 1152) * 1024 /* r88: was 1152 and 768; a mission brings cars, people and movements at any moment */, f = 0; int i; for (i = 0; i < nex; i++) if (!exD[i] && ate(ex[i].c, cx, cz) < 45 && ex[i].tam < 800 * 1024) f += ex[i].tam; r += f > 1024 * 1024 ? 1024 * 1024 : f; /* lugar para as fachadas que ainda vao chegar */
    /* r88: back from a cutscene or a room the city used to fill the memory before the people and the cars of the street were there again, and nothing was left for them (0 KB free). What they took a moment ago is kept for them; it is given back little by little */
    { extern int interior; static int peak; int rest = (24 << 20) - (int)l - (int)usado, k; if (!interior && !carregaRapido) { peak -= 48 * 1024; if (rest > peak) peak = rest; } k = peak - rest; if (k > 0 && !interior) r += k > 1536 * 1024 ? 1536 * 1024 : k; }
    { u32 least = (storyOn() ? 768 : 512) * 1024; short_ = l < least ? least - l : 0; } o = usado + (l > r ? l - r : 0); if (short_ && o > short_) o -= short_; orc = o > 13 * 1024 * 1024 ? 13 * 1024 * 1024 : o < 2 * 1024 * 1024 ? 2 * 1024 * 1024 : o; } /* a memoria livre de verdade, sem piso inventado: o que nao cabe nao e lido */
u32 ramLivre(void) { return livre(); } u32 mapaUsado(void) { return usado; }
void memMapa(u32 *e, u32 *c, int *ne, int *nc) { int i; u32 t; *e = *c = 0; for (i = 0; i < nev; i++) *e += ex[exV[i]].geo; for (i = 0; i < ncolV; i++) { u32 a; colisaoOnde(colV[i], &a, &t); *c += t; } *ne = nev; *nc = ncolV; }
static void pkSolta(int i) { int b = pkV[i]; orcaJa = 1; free(pk[b]); pk[b] = 0; usado -= pkT[b]; pkV[i] = pkV[--npk]; }
void cidadeSolta(void) {
    void cidadeSimplesSolta(void); int n = 0; cidadeSimplesSolta(); while ((ocupado_() || extC >= 0) && n++ < 2000000) carrega();
    soltosLimpa(); while (ncolV) colSolta(ncolV - 1); while (nev) extSolta(nev - 1); exFoco = 1e9f; while (npk) pkSolta(npk - 1);
    while (nviv > 0) { int c = vivos[nviv - 1], a = nviv; solta(c, 0); solta(c, 1); if (nviv == a) nviv--; }
}
void atualiza(void) {
    int i; static int q = 0, o_ = 0; foco(); if (RAIO_HD > HD0) RAIO_HD = HD0; if (++q > 30) { q = 0; if (RAIO_HD < HD0) { RAIO_HD += 8; if (RAIO_HD > HD0) RAIO_HD = HD0; } }
    relogioR += dtQuadro; credV *= .97f; credD *= .97f; { static int c_; if ((++o_ > 30 || orcaJa) && !ocupado_()) { o_ = 0; orcaJa = 0; orcamento(); if (short_) giveBack(); } { static int u_; if (++u_ > 5) { u_ = 0; giveUrgent(); } } { static int e_; if (++e_ > 15) { e_ = 0; for (i = 0; i < nch; i++) pend[i] &= ~112; } } if (++c_ > 120) c_ = 0; else goto semCastigo_; } for (i = 0; i < nch; i++) pend[i] &= 3; for (i = 0; i < 5 * NB; i++) if (pkP[i] == 3) pkP[i] = 0; ruimAplica();
    semCastigo_:;
    /* solta com folga, para ida e volta na mesma esquina nao reler tudo */
    /* r85: com memoria sobrando (menos de 68% do orcamento) o que ficou para tras continua guardado: um quinto de tudo o que o disco lia a 120 km/h era repetido.
       Se faltar lugar, quem pede tira o menos util (vitima), como antes */
    extern float ioMsKB; int guarda = !(exper & 8) && usado < orc / 100 * (ioMsKB > .6f ? 76 : 68); float mais = guarda ? 70 : 0;
    for (i = nviv - 1; i >= 0; i--) { int c = vivos[i]; perto(c); float d = ch[c].dist; float nd_ = ch[c].d[0] && d > HD0 + 30 ? notaDet(c, velFoco > 6 ? velFoco : 6, HD0) : 0; if (ch[c].d[0] && ((d > cfgS.retemHD + mais && nd_ >= 8) || (d > HD0 + 30 + mais && nd_ >= 99))) { PF(pf.soltas++); motS = 5; solta(c, 0); motS = 0; } /* fica ate o raio de retencao; antes disso so sai o que ficou para tras */ else if (!guarda && mzCel && ch[c].ok[0] && ch[c].d[1] && d < HD0 - 18) { motS = 1; solta(c, 1); motS = 0; } /* bem dentro do detalhe a vista nao aparece: libera a memoria para mais detalhe */ /* detalhe fica enquanto esta no caminho */ if ((d > RAIO_LOD + 14 + mais && caminho(c) > RAIO_LOD + 8 + mais) || (!guarda && !(exper & 32) && d > cfgS.vistaTras + 30 && !naTela(c, sinf(yaw), cosf(yaw)) && caminho(c) > d - 5)) { motS = 2; solta(c, 1); motS = 0; } }
    for (i = nev - 1; i >= 0; i--) { float a_ = ate(ex[exV[i]].c, cx, cz), w_ = extAte(exV[i]); if ((a_ > 90 && w_ > 70) || (ex[exV[i]].geo > 800 * 1024 && a_ > 45 && w_ > 35)) extSolta(i); }
    for (i = ncolV - 1; i >= 0; i--) if (ate(colV[i], cx, cz) > RAIO_COL + (guarda && ncolV < 170 ? 130 : 70) && caminho(colV[i]) > RAIO_COL + 20) colSolta(i);
    for (i = npk - 1; i >= 0; i--) { int b = pkV[i], vi_ = b >= NB, g_ = bGrade[bairroPk(b)], n_ = vi_ ? 2 : 4, x, y, usa = 0, X0 = (g_ % nbx + bx0) * 4 + (vi_ ? (b - NB & 1) * 2 : 0), Y0 = (g_ / nbx + by0) * 4 + (vi_ ? (b - NB & 2) : 0); for (y = Y0; y < Y0 + n_ && !usa; y++) for (x = X0; x < X0 + n_; x++) { int c = acha(x, y); if (c >= 0 && (vi_ ? pend[c] & 2 || (ci[c].m[1].nl && !ch[c].d[1] && !ch[c].ok[0] && vistaQuer(c, caminho(c), ate(c, cx, cz), naTela(c, sinf(yaw), cosf(yaw)))) : ch[c].d[0] || pend[c] & 1)) usa = 1; } if (!usa && !(pkAte && pkAte[b] > relogioR) && !(!vi_ && guarda && npk < 70 && fabsf((X0 + 2) * T - cx) < 260 && fabsf(-(Y0 + 2) * T - cz) < 260)) pkSolta(i); } /* texturas do bairro: so enquanto algum detalhe dele esta vivo; as da vista, enquanto falta chegar algum pedaco (depois elas ja estao na VRAM) */
}

/* enche so termina quando tudo em volta chegou; enquanto o disco anda nao ha limite de tempo */
void enche(void) {
    int n = 0, seg = 0, antes = carregaRapido; u32 b0 = bytesLidos, t0 = ciclos(); float total = 0; int nt = 0; carregaRapido = 1; etapa("loading the city"); if (!ocupado_()) orcamento();
    velFoco = fxA = fzA = 0; rapido = 0;
    while (carrega()) {
        carregando(); pulso += !cargaAtiva() && bytesLidos != b0;
        if (bytesLidos != b0) { b0 = bytesLidos; t0 = ciclos(); seg = 0; } else if (ciclos() - t0 > 294912000u) { t0 = ciclos(); seg++; if (seg > 4 && !ioOcupado()) break; }
        { u32 a_ = ciclos(); static u32 ant_; if (!nt) ant_ = a_; nt = 1; total += (a_ - ant_) / 294912000.0f; ant_ = a_; } if (total > 75) break; /* ciclos() da a volta a cada 14 s: soma os trechos. No maximo 75 s: o resto chega jogando */
        if (!ocupado_() && extC < 0 && ++n % 64 == 0) manda();
#ifndef SEM_TESTE
        { static int d_; if (!doDisco && total > 6 && !d_) { static char s_[900]; int o_ = 0, i_; d_ = 1; void grava(const char *, const char *); extern u32 regK[4], regKn[4], regCai[10]; o_ = sprintf(s_, "enche %.0f s em %.0f %.0f: lidos MB d %u v %u c %u t %u, pedidos %u %u %u %u, cai", total, cx, cz, (unsigned)(regK[0] >> 20), (unsigned)(regK[1] >> 20), (unsigned)(regK[2] >> 20), (unsigned)(regK[3] >> 20), (unsigned)regKn[0], (unsigned)regKn[1], (unsigned)regKn[2], (unsigned)regKn[3]); for (i_ = 0; i_ < 10; i_++) o_ += sprintf(s_ + o_, " %u", (unsigned)regCai[i_]); sprintf(s_ + o_, "; livre %u KB usado %u orc %u; ncol %d nev %d nviv %d npk %d barrados %d ruim %d\n", (unsigned)(livre() >> 10), (unsigned)(usado >> 10), (unsigned)(orc >> 10), ncolV, nev, nviv, npk, barrados, mapaRuim); grava("host:olha.txt", s_); } }
#endif
    }
    manda(); carregaRapido = antes;
}
/* a ISO esta inteira no aparelho? Le 16 pedacos do mapa espalhados pelo disco e confere as somas. Com a ISO partida (fragmentada) no pendrive, OPLs
   antigos leem como se fosse uma peca so: do fim do primeiro pedaco em diante chega dado de outro arquivo, sem erro nenhum */
int isoPartida; u32 isoPartidaEm;
static int isoInteira(void) {
#if defined(PARTIDA) && (PARTIDA & 1)
    return 1; /* teste: ver o defeito sem o aviso */
#endif
    int i, ruins = 0, lidos = 0; u8 *d; if (!doDisco || !somaU || !(d = memalign(64, 66 * 2048))) return 1;
    for (i = 0; i < 16; i++) { int u = (int)((long long)(nu - 1) * i / 15), t, ok = 0; while (u > 0 && (U_CT(u) > 128 * 1024 || !U_CT(u))) u--; u32 o = U_OFF(u), s0 = o / 2048; int ns = (o % 2048 + U_CT(u) + 2047) / 2048; if (ns > 66) continue;
        for (t = 0; t < 2 && !ok; t++) { if (!leMapa(s0, ns, d)) break; ok = soma16(d + o % 2048, U_CT(u)) == somaU[u]; }
        lidos++; if (!ok) { ruins++; if (!isoPartidaEm || lsnM + s0 < isoPartidaEm) isoPartidaEm = lsnM + s0; } }
    free(d); return ruins < 3 || lidos < 6;
}
int mundoAbre(void) {
    int *cab = leTudo("MZ.IDX"), i, *e; if (!cab || cab[7] < 0x5A4D0002 || cab[7] > 0x5A4D0006 || !fsAbreMundo()) return 0;
    nch = cab[0]; ntex = cab[1]; T = cab[2]; gx0 = cab[3]; gy0 = cab[4]; gnx = cab[5]; gny = cab[6]; ci = (ChunkI *)(cab + 8);
    mzCel = cab[7] >= 0x5A4D0003; mzTiras = cab[7] >= 0x5A4D0004; mzTapa = cab[7] >= 0x5A4D0005; /* 5: 4 paredes que tapam a vista em cada malha */ /* 4: malhas em tiras, ja sem os triangulos do APAGA.DAT */ e = (int *)(ci + nch); nu = e[0]; bx0 = e[1]; by0 = e[2]; nbx = e[3]; nby = e[4]; sB = e[6] > 0 && e[6] < nu ? e[6] : 0; un = (u32 *)(e + 8); colU = un + 3 * nu; if (nbx < 1 || nby < 1) return 0;
    { int g = nbx * nby; dens = malloc(g * 2); if (!dens) return 0; memset(dens, 0xFF, g * 2); for (NB = i = 0; i < nch; i++) { int b = ((ci[i].ix >> 2) - bx0) + ((ci[i].iy >> 2) - by0) * nbx; if (dens[b] == 0xFFFF) dens[b] = NB++; } bGrade = malloc(NB * 2); pkU = malloc(NB * 20); if (!bGrade || !pkU) return 0; for (i = 0; i < g; i++) if (dens[i] != 0xFFFF) bGrade[dens[i]] = i; memset(pkU, 0xFF, NB * 20); }
    tx = memalign(64, e[5] + 64); grFixo = memalign(64, GFIXO); pk = calloc(NB * 5, 4); pkT = calloc(NB * 5, 4); pkP = calloc(NB * 5, 1); pend = calloc(nch, 1); jaVeio = calloc(nch, 1); bA = malloc(NB * 12); if (!tx || !pk || !pkT || !pkP || !pend || !jaVeio || !bA) return 0;
    bB = bA + NB; bF = bB + NB; memset(bA, 0xFF, NB * 12);
    extInicia(); { u32 *d = leTudo("SOMA.DAT"); if (d && d[0] == (u32)nu && d[1] == (u32)nex && d[2] == somaDe((u8 *)cab, d[3])) { somaE = d + 4; somaU = (u16 *)(somaE + nex); } else { free(d); etapa("no SOMA.DAT"); } } /* antes de mexer na tabela */
    for (i = 0; i < nu; i++) { int k = U_K(i), g = nbx * nby, c = U_C(i), v = 0, b; if (k == 3) { v = c >= g; b = dens[v ? (c - g) >> 2 : c]; c = v ? NB + b * 4 + ((c - g) & 3) : b; un[i * 3 + 1] = (un[i * 3 + 1] & 0x7FFFFF) | (c & 511) << 23; un[i * 3 + 2] = (un[i * 3 + 2] & 0x7FFFFF) | (c >> 9) << 23; pkU[c] = i; } else b = bairroDe(c); /* o pacote passa a ter o numero do bairro */
        if (bA[b] < 0) bA[b] = i; if ((k == 0 || (k == 3 && !v)) && bB[b] < 0) bB[b] = i; bF[b] = i + 1; }
    for (i = 0; i < NB; i++) if (bB[i] < 0) bB[i] = bF[i];
    ch = calloc(nch, sizeof(Chunk)); grade = malloc(gnx * gny * 2); memset(grade, 0xFF, gnx * gny * 2);
    for (i = 0; i < nch; i++) grade[(ci[i].iy - gy0) * gnx + ci[i].ix - gx0] = i;
    if (!colisaoInicia(nch)) return 0;
    if (!isoInteira()) { isoPartida = 1; return 0; }
    texInicia(ntex); orcamento(); return 1;
}
/* teste (cena varre): poe na memoria o chao de um chunk, sem fila; os mais antigos saem */
int colJa(int c) { u32 u, ini, tam, s0; u8 *b; if (c < 0) return 0; if (colEst[c] == 2) return 1; u = colU[c]; if (u == ~0u) return 0; if (ncolV >= 200) { int i; for (i = 0; i < 60; i++) { int k = colV[0], j; free(col[k]); col[k] = 0; colEst[k] = 0; for (j = 1; j < ncolV; j++) colV[j - 1] = colV[j]; ncolV--; } }
    s0 = U_OFF(u) / 2048; colisaoOnde(c, &ini, &tam); b = memalign(64, (U_OFF(u) % 2048 + U_CT(u) + 2047) / 2048 * 2048); if (!b) return 0; if (leMapa(s0, (U_OFF(u) % 2048 + U_CT(u) + 2047) / 2048, b) && lzTudo(b + U_OFF(u) % 2048, U_CT(u), tx, tam) && colValida(tx, tam)) { int no = ((u16 *)tx)[1]; u8 *d = memalign(16, tam + 32 + no / 8); if (d) { memcpy(d, tx, tam); memset(d + tam, 0, 32 + no / 8); col[c] = d; colV[ncolV++] = c; colEst[c] = 2; } } free(b); return colEst[c] == 2; }
/* the pieces of the street around the camera already have their detail */
int streetReady(void) { int i; for (i = 0; i < nch; i++) if (ci[i].m[0].nl && !ch[i].ok[0]) { perto(i); if (ch[i].dist < 25) return 0; } return 1; }
int faltaPerto(char *r) { int i, o = 0, n = 0; o += sprintf(r, "   ruim %u, fora %d, pena", (unsigned)mapaRuim, nRuim); for (i = 1; i < 16; i++) o += sprintf(r + o, " %u", (unsigned)regPena[i]); o += sprintf(r + o, "; tex so %u inutil %u cedeu %u; usado %u orc %u livre %u\n", (unsigned)regPkSo, (unsigned)regInutil, (unsigned)regCede, (unsigned)(usado >> 10), (unsigned)(orc >> 10), (unsigned)(livre() >> 10));
    for (i = 0; i < nch && n < 14; i++) { perto(i); if (ch[i].dist < 50 && ci[i].m[0].nl && !ch[i].ok[0]) { n++; if (n == 1) { int q_, a_ = 0, b_ = 0; u32 ka = 0, kb = 0; for (q_ = 0; q_ < npk; q_++) if (pkV[q_] >= NB) { b_++; kb += pkT[pkV[q_]]; } else { a_++; ka += pkT[pkV[q_]]; } o += sprintf(r + o, "   pacotes: detalhe %d (%u KB) vista %d (%u KB) vistaV %u KB\n", a_, (unsigned)(ka >> 10), b_, (unsigned)(kb >> 10), (unsigned)(usadoV >> 10)); } o += sprintf(r + o, "   c%d a %.0f m pend %x geo %u cru, no disco %u, tex do bairro %d %u, motivo %d, nota %.0f\n", i, ch[i].dist, pend[i], (unsigned)ci[i].m[0].geo, (unsigned)U_CT(ci[i].m[0].setor), pkP[bairroDe(i)], pk[bairroDe(i)] ? 0 : (unsigned)(pkU[bairroDe(i)] == ~0u ? 0 : U_CG(pkU[bairroDe(i)])), porqueSemDet(i), notaDet(i, 6, trocaAgora)); } } return o; }
/* para o medidor e o carro */
int estadoStream(char *s) { return sprintf(s, "L%d A%d G%d%d ext%d orc%uK uso%uK bar%d", lendo, abrindo, G_[0].vivo, G_[1].vivo, extC, (unsigned)(orc >> 10), (unsigned)(usado >> 10), barrados); }
int temSomas(void) { return somaU != 0; }
float caminhoDe(int c) { return caminho(c); }
int naTelaDe(int c) { return naTela(c, sinf(yaw), cosf(yaw)); }
float distQuadrado(int c) { return ate(c, cx, cz); }
int discoEmRuas(void) { return sB; }
/* por que um chunk nao tem o detalhe: 0 tem (ou nao existe), 1 lendo, 2 castigo (falhou ha pouco), 3 sem as texturas do bairro, 4 nao cabe no orcamento, 5 nota alta (nao pedido), 6 na fila */
int porqueSemDet(int c) { int b = bairroDe(c); if (!ci[c].m[0].nl || ch[c].ok[0]) return 0; if (pend[c] & 1) return 1; if (pend[c] & 4) return 2; if (pkU[b] != ~0u && !pk[b] && (pkP[b] == 3 || npk >= NPK - 8)) return 3; if (usado + ci[c].m[0].geo > orc) return 4; if (notaDet(c, velFoco > 6 ? velFoco : 6, trocaAgora) >= 8) return 5; return 6; }
/* por que um chunk na tela esta vazio: 0 tem algo, 1 vista lendo, 2 castigo, 3 teto da vista, 4 nao pedido, 5 na fila, 6 sem vista no mapa (so detalhe), 7 detalhe lendo */
int porqueBuraco(int c) { float w = caminho(c), d = ch[c].dist; int tl = naTela(c, sinf(yaw), cosf(yaw)); if (ch[c].ok[0] || ch[c].ok[1]) return 0; if (pend[c] & 1) return 7; if (!ci[c].m[1].nl) return 6; if (pend[c] & 2) return 1; if (pend[c] & 8) return 2; if (pend[c] & 64) return 8; if (pkP[pacoteDe(c, 1)] == 1) return 9; if (pkP[pacoteDe(c, 1)] == 3) return 10; if (!vistaQuer(c, w, d, tl)) return 4; if (!(usadoV + ci[c].m[1].geo < orc * 40 / 100 || (tl && w < fogVista()))) return 3; return 5; }
/* estado do chunk num ponto (registro do modo AUTO): chao, detalhe, vista, peca extra (-1 nao tem) */
void estadoEm(float x, float z, int *c_, int *col_, int *det, int *vis, int *ext) { int c = acha((int)floorf(x / T), (int)floorf(-z / T)), i; *c_ = c; *col_ = *det = *vis = *ext = -1; if (c < 0) return; *col_ = colEst[c]; *det = ch[c].ok[0]; *vis = ch[c].ok[1]; for (i = 0; i < nex; i++) if ((int)ex[i].c == c) { *ext = exD[i] != 0; break; } }
#if 1 /* bancada: estado do mapa em volta de um ponto */
int medePerto(char *r, float x, float z) { int i, o = 0; for (i = 0; i < nch && o < 1800; i++) { float d = ate(i, x, z); if (d < 24) o += sprintf(r + o, "  c%d dist %.0f det %d(%u) ok%d d%d | vista %d(%u) ok%d d%d | col %d pend %d nl %d %d\n", i, d, ci[i].m[0].nl, (unsigned)ci[i].m[0].geo, ch[i].ok[0], ch[i].d[0] != 0, ci[i].m[1].nl, (unsigned)ci[i].m[1].geo, ch[i].ok[1], ch[i].d[1] != 0, colEst[i], pend[i], ci[i].m[0].nl, ci[i].m[1].nl); if (d < 14 && ch[i].d[0]) { Parte *q = (Parte *)ch[i].d[0]; int k, f = 0; for (k = 0; k < (int)ci[i].m[0].np; k++) if (tblk[q[k].tex] < 0) { if (f++ < 8) o += sprintf(r + o, "   sem textura: parte %d tex %d lotes %d fl %x\n", k, q[k].tex, (int)q[k].n, q[k].fl); } o += sprintf(r + o, "   partes %d sem textura %d\n", (int)ci[i].m[0].np, f); } } return o; }
#endif
/* bancada: descompacta pedacos de todo o mapa e compara, byte a byte, com um decodificador simples */
int lzConfere(char *r, int passo_, int ini) {
    int u, n = 0, ruins = 0, dif = 0; u32 kb = 0, t0 = ciclos(), tn = 0, tt = 0; u8 *a = memalign(64, 1600 * 1024), *b = memalign(64, 1024 * 1024), *c = memalign(64, 1024 * 1024); if (!a || !b || !c) return sprintf(r, "sem memoria\n"); float seg = 0;
    for (u = ini; u < nu && seg < 45; u += passo_) { int k = U_K(u); u32 ct = U_CT(u), cg = k >= 2 ? ct : U_CG(u), rs, i0; if (k == 3) { rs = U_CG(u); cg = ct; } else if (k == 2) { colisaoOnde(U_C(u), &i0, &rs); } else rs = ci[U_C(u)].m[k].geo; if (rs > 1024 * 1024 - 64 || ct > 1500 * 1024 || !ct) continue;
        if (!leMapa(U_OFF(u) / 2048, (U_OFF(u) % 2048 + ct + 2047) / 2048, a)) continue; const u8 *s = a + U_OFF(u) % 2048; Lz z; int e = 0, v = 0; memset(b, 0x55, rs + 32); memset(c, 0x55, rs + 32); u32 q_ = ciclos(); lzIni(&z, s, cg, b, rs); while (!e) { int cota = 700 + (v++ * 977) % 9000; e = lzAnda(&z, &cota); } tn += ciclos() - q_;
        { const u8 *p = s, *pe = s + cg; u8 *o = c, *oe = c + rs; int bom = 1; if (cg == rs) { memcpy(c, s, rs); o = oe; } else while (p < pe) { u32 t = *p++, l = t >> 4, x, m; if (l == 15) do { x = *p++; l += x; } while (x == 255); if (o + l > oe) { bom = 0; break; } while (l--) *o++ = *p++; if (p >= pe) break; x = p[0] | p[1] << 8; p += 2; m = t & 15; { u32 y; if (m == 15) do { y = *p++; m += y; } while (y == 255); } m += 4; if (o + m > oe) { bom = 0; break; } while (m--) { *o = o[-(int)x]; o++; } }
          if (e != 1) ruins++; if (!bom || memcmp(b, c, rs + 32)) dif++; } n++; kb += rs >> 10; { u32 h = ciclos(); seg += (h - t0) / 294912000.0f; t0 = h; } tt = u; }
    free(a); free(b); free(c); return sprintf(r, "pedacos %d (ate %u de %d), %u KB; recusados %d, diferentes %d; %.0f ms = %.1f MB/s\n", n, (unsigned)tt, nu, (unsigned)kb, ruins, dif, tn / 294912.0f, kb / 1024.0f / (tn / 294912000.0f)); }


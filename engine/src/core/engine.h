#pragma once
#ifdef PARTIDA /* teste: ISO partida em pedacos no pendrive, lida como se fosse inteira: dali em diante vem dado de outro arquivo, sem erro */
#define AUTO
#endif
#ifdef FALHA /* teste: piloto automatico com leitura ruim (filesystem.c); o valor e o primeiro setor de um trecho que nunca le */
#define AUTO
#endif
#ifdef AUTOLENTO /* teste: piloto automatico com disco lento simulado */
#define AUTO
#define LENTO
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <malloc.h>
#include <math.h>
#include <fcntl.h>
#include <unistd.h>
#include <kernel.h>
#include <sifrpc.h>
#include <loadfile.h>
#include <libpad.h>
#include <dma.h>
#include <graph.h>
#include <gs_psm.h>
#include <libcdvd.h>
extern int efeitoBloom, larg, fogModo, efeitoLuz, efeitoTrilha, resModo;
void resolucao(int m);
extern int aaModo; /* anti-aliasing: 0, 1 ou 2 */ extern int tela169; extern float telaX; void telaFormato(int largo); /* 16:9: imagem espremida na horizontal, a TV estica; telaX = .75 */
#define LARG larg
#define ALT 448
extern float perto3d; /* plano de perto: .4 m no jogo, .1 m nas cenas (a camera delas chega a um palmo do rosto) */
#define PERTO perto3d
#define GUARDA 1700.0f
#define BLOCO_TEX 7168
#define BLOCO_BRILHO 16256
#define NBLOCOS (BLOCO_BRILHO - BLOCO_TEX)
#define BUFQ 16384
#define PI 3.14159265f
typedef struct { u16 id, w, h, r[5]; u8 pal[64]; u8 px[]; } TexD;
typedef struct { u32 setor, tam, geo; u16 nl, np; } MalhaI;
typedef struct { s16 ix, iy; float y0, b[6]; MalhaI m[2]; } ChunkI;
typedef struct { u16 tex, fl; u32 ini, n; float uv; } Parte;
typedef struct { float c[3], m[3]; u32 off, n; } Lote;
typedef struct { u32 off; u16 n, tex, tinta, _; float c[3], r; } LoteC; /* lote de carro: posicao s16 / 4096 com a luz no w (1 = 128), uv s16 / 2048 */
void loteLimites(LoteC *l, u8 *base); void carroPeca(const LoteC *l, int nl, u8 *base, const float *L, const float *cor, const float *cor0, int vidro_, float am[6][4], int perto_, int costas);
typedef struct { u8 *d[2]; u8 ok[2]; float dist; u8 cel[4], fd[4], nasce; } Chunk; /* nasce: quadros que faltam para o pedaco recem-chegado tomar o lugar da cidade simples */ /* cel: celula de 16 m mostrando o detalhe; fd: quadros de dissolve que faltam */
typedef struct { float X, Y, w, u, v, r, g, b; } VC;
extern u32 VuIni[], VuFim[];
extern u8 msx[];

extern u64 bufs[2][BUFQ * 2]; extern int bi; extern u64 *p, *fimb;
void espera(void); void abreGS(void); void fechaGS(void); void manda(void);
void sobe(int blk, int bw, int psm, int w, int h, const void *d, int bytes);
#define DMAT(q, id, end) ((u64)(q) | ((u64)(id) << 28) | ((u64)(u32)(end) << 32))
#define REG(r, v) (*p++ = (v), *p++ = (r))
static inline u32 ciclos(void) { u32 c; asm volatile("mfc0 %0, $9" : "=r"(c)); return c; }
static inline void cabe(int q) { if (p + q * 2 >= fimb) manda(); abreGS(); }
static inline void cabeVU(int q) { fechaGS(); if (p + q * 2 >= fimb) manda(); }
static inline void ad(int n) { *p++ = (u64)n | (1ull << 15) | (1ull << 60); *p++ = 0xE; }
static inline int lg(int v) { int n = 0; while ((1 << n) < v) n++; return n; }

extern u8 *vidroTex, *vidroCh; extern int passeVidro; /* vidros do mapa: translucidos, depois de tudo */
extern u16 *tref; extern s16 *tblk; extern u8 *tw, *th_; extern int blocosUsados, semVram;
extern int texExtra; void texInicia(int ntex); int vaoT4(int w, int h); int texPega(const TexD *d); void texSolta(int t);

extern int doDisco, fdm[4]; extern u32 lsnM;
void fsInicia(int argc, char **argv); int fsAbreMundo(void);
void ioPede(u32 setor, u32 tam, u8 *p); void ioPedeCol(int arq, u32 setor, u32 tam, u8 *p); int ioAnda(void); void *leTudo(const char *nome); int lePedaco(const char *nome, u32 off, int n, void *dest); int pedePedaco(const char *nome, u32 off, int n, void *dest, volatile int *estado); void ioQuadro(void); int ioOcupado(void);
extern u32 bytesLidos; extern int errosDisco, carregaRapido; extern const char *lendoNome;
extern volatile u32 pulso; extern const char *volatile etapaNome; void vigiaInicia(void); /* pulso: prova de vida do jogo; etapa: o que ele faz agora */
#define etapa(s) (etapaNome = (s))

extern int nch, ntex, T, nviv, cargas, barrados; extern s16 vivos[1024];
extern ChunkI *ci; extern Chunk *ch; extern float RAIO_HD, RAIO_LOD; extern u32 orc, usado, pico;
void extraDesenha(float ate); void malhaExtra(int c, int np, u8 *base); extern u8 **col, *colEst; extern int semObjetos, objetosCaidos, rapido; extern float velFoco, HD0; int colisaoInicia(int n); void colisaoOnde(int c, u32 *ini, u32 *tam); void salaColisao(u8 *base, int np, float y0); void objetosConfere(int c); float objetosBate(float x, float y, float z, float r, float hc, float hl, float vx, float vz); void soltosDesenha(float dt); void soltosLimpa(void); float chaoFrente(void);
int mundoAbre(void); int carrega(void); void atualiza(void); void enche(void); void streamOcioso(void);
/* regras do detalhe (m[0]) num lugar so: raio de pedido, de retencao e antecipacao em segundos */
typedef struct { float pedeHD, retemHD, antecipa, antecipaMin, vistaTras; } CfgStream; extern CfgStream cfgS;

extern float cx, cy, cz, yaw, pit;
void cameraMove(float lx, float ly, float rx, float ry, u16 t);

void persPoeY(float x, float y, float z, float r);
extern int pausado; extern float volMusica, volEfeitos;
int fala(int quem, int sit, float dist, int prio); int falando(void); void somInicia(void); void som(const char *nome, int vol); void somAnda(float dt, unsigned short novo); void somHud(void); int somTem(void); extern int radioBytes;
extern int chovendo; extern float chuva; extern u8 ceu[2][3];
void climaAnda(float dt); void climaForca(int c); void solDesenha(void); void chuvaDesenha(void);
extern int folga; /* 0 a 4: quanto do detalhe de gente e carros cabe no quadro de 33 ms */
extern int segundos; void jogadorTiro(float x, float z); extern float dtQuadro; void somPausa(float dt); int chunkEm(int ix, int iy);
extern int noite, luzDia, usaFog, quadroN, trisTela, chTela, lotesVU, lotesEE; extern u32 tEE, tGS;
extern const char **aviso;
void gsInicia(void); void vuCodigo(void); void quadro(const char *nome);

void texto(int x, int y, const char *s); void somLoading(void); extern int musicaEstado; extern int fonteOk; int larguraTexto(const char *t); void escreve(float x, float y, float e, unsigned rgba, const char *t); void sprite(int k, float x, float y, float w, float h, float u0, float v0, float u1, float v1, unsigned rgba); void estrela(float x, float y, float raio, int cheia); void retangulo(float x, float y, float w, float h, int r, int g, int b, int a); void caixa(int x, int y, int w, int h, int a); void vidaHud(void); void menuHud(void); extern int mostraFps; void interiorHud(void); extern int interior;
typedef struct { float x, z; const char *nome; u8 r, g, b; } Marca;
int marcas(Marca *m, int max); void bolha(float x, float y, float raio, const Marca *m); void seta(float x, float y, float raio, float ang);
void hudInicia(void); void hud(void); void armasHud(void); void policiaHud(void);
extern float sens; extern int coberto, agachado, estado, cerca, baixa; extern float nX, nZ, eA[3], eB[3], eTopo, salto; int escalaTenta(void); int cobreTenta(void);
extern int terceira, visor, semColisao; extern float px, py, pz, rumo;
void persVisor(void); void persPoe(float x, float z, float r);
int persInicia(void); void persAnda(float lx, float ly, float rx, float ry, u16 t); void persDesenha(void);
void demo(void);
void carregando(void); void cargaInicia(int imagens); void cargaFim(void); int cargaAtiva(void); void somCarga(int liga); void somPrepara(void); void somLoadingAnda(void); int texReserva(int liga);
extern int soloEspera, soloFalta; void interiorComeca(int sala);
int abrePad(void); void anda(void);
void teste(void);
extern u64 perf[16];
#ifdef MEDIDOR
typedef struct { int lento, fimSeq, seqL, nl, bl, n[4], txN, txR, txNB, txRB, barra, tipo, marcado, pqN[8], pqB[8]; char pq[8][12]; volatile u32 fimReal; u32 tPede, by[4], latM[4], prM[4], strMax; u64 voo, real, lat[4], pr[4], strSoma, tPrim, tCont, ocioso, tFila; u32 nPrim, nsPrim, nsCont, nPed, bPed, nPedeD, nFimD, nFila, soltas, utilKB, trocas, falhaMem, qUrg, cast[5]; float dPede, dFim; } Perfil; void texEstat(int *unicas, int *compart, int *economiaKB); extern Perfil pf; void perfilInicia(void); void perfilRoda(void); void memo(const char *n);
#define MEMO(n) memo(n)
#define PF(x) do { x; } while (0)
#else
#define MEMO(n)
#define PF(x) do { } while (0)
#endif
extern u32 suspT[8]; /* medidor: quem segurou o quadro */
#define SUSP(k, x) do { u32 t_s = ciclos(); x; suspT[k] += ciclos() - t_s; } while (0)
void ioQuadro(void);
#define MEDE(k, x) do { u32 t_m = ciclos(); x; perf[k] += ciclos() - t_m; ioQuadro(); } while (0) /* r86: o disco e olhado tambem entre as partes do jogo: a fatia seguinte sai logo, sem esperar o desenho */

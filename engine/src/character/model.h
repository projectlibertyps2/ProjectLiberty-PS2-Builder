#pragma once
#include "engine.h"
void vidaInicia(void); int vidaAnda(float dt, u16 t, u16 novo); void vidaDesenha(void); int vidaEscondido(void); int celularAberto(void); int celularFase(float *t); int taxiBotao(float dt, u16 t); int levaPara(float x, float z); void vidaTeste(int qual, float *x, float *y, float *z);
void bandidosInicia(void); void bandidosAnda(float dt); void bandidosDesenha(void); int bandidosN(int armados);
int invalido(float v); void veiculoPoe(float x, float y, float z); void veiculosInicia(void); int veiculosAnda(float dt, float lx, float rx, u16 t, u16 novo, int aPe); void veiculosDesenha(void); int veiculoMontado(void); int veiculoBanco(float *x, float *y, float *z, float *r); void veiculoTeste(int i, float *x, float *y, float *z);
void interioresInicia(void); int interiorAnda(float dt, float lx, float ly, float rx, u16 t, u16 novo, int aPe); void interiorDesenha(void); int interiorPorta(int i, float *x, float *y, float *z); int interiorEsconde(void); void vendedoresDesenha(void);
void menuInicia(void); int menuAnda(u16 novo);
extern int tintaTex; extern float tinta[3]; extern int dinheiro, estrelas; int carrosPortas(void);
float sireneForca(float *pan); float alturaRua(float x, float z, float y); int naCalcada(float x, float z, float ref, float *y); void brilho(float x, float y, float z, float raio, int r, int g, int b, int a);
void carrosPersegue(int n); int viaturaPerto(float *x, float *z);
void policiaInicia(void); int policiaAnda(float dt); void policiaDesenha(void); void policiaHud(void); int policiais(void);
typedef struct { float pos[3], q[4], inv[12]; int pai; char nome[24]; } Osso;
typedef struct { float p[3], u, v; u8 b[4], w[4]; } VertP;
/* ponto ja na tela: posicao do GS, 1/w, os tres registradores prontos (ST, RGBAQ, XYZ2), luz 0..255 e se pode ser desenhado */
typedef struct { s32 x, y, z; float q; u64 st, cq, xyz; u32 luz, ok; } __attribute__((aligned(16))) TelaV;
extern TelaV telaV[8192];
extern const float *cortaV; /* com isto, triTela recorta os triangulos que cruzam o plano da camera */
void projeta(const float *L, const float *v, int passo, int n, int temLuz);
typedef struct { char nome[20]; float dur; u32 quadros, off; } Clipe;
typedef struct { u32 nb, nv, nt, ntx, ncl; Osso *os; VertP *vs; float (*pos)[4], (*inv)[12], (*nor)[3]; u8 usa[96], parte[96]; s16 memb[4][3]; u16 *ts; int tex0, semVerso; u8 *txb; int txn; u8 *an; Clipe *cl; int na, cab; const u8 *mp; const s16 *fixo; const struct Enx *enx; } Modelo; /* na: ossos gravados por quadro na animacao; mp: posicao de cada osso no quadro (255 = parado, vale fixo) */
extern int modeloTexDepois; /* 1: as texturas ficam numa copia na RAM e sobem para a VRAM so quando o modelo e usado */
typedef struct { int clipe, sobre; float tempo, tSobre, mistura, deQ[96][4], atQ[96][4], G[96][12] __attribute__((aligned(16))); int temPose; float olha, olhaP, gOlha, gOlhaP, baixa, coice, apoio[3], nada, torce, inclina, tMist; struct { float alvo[3], peso; } ik[4]; int boneco; float ajuste[3]; float fliT, fliK; int fliC; u32 fliN; const Modelo *alto; /* r88: the movement of the body from the waist up comes from another block (its first clip, at tSobre) */ } Pose; void flinchInicia(void); int flinchTem(void); void flinchPoe(Pose *s, float r, float dx, float dz, float k); /* r86: reacao aditiva a tiro (flinch.c) */ /* r84: boneco: > 0 quem manda nos ossos e a fisica (ragdoll.c), -1 assentou e fica como parou; ajuste: o quadril volta do lugar da fisica para o do clipe junto com a mistura */ /* ik: mao E, mao D, pe E, pe D, no espaco do corpo (direita, frente, cima) */
extern int ossosTodos, modeloIdFixo; int modeloLe(Modelo *m, const char *pers, const char *anim); int modeloLeMem(Modelo *m, u8 *d, const char *anim); typedef struct { Modelo *m; const char *file, *anim; int est, ids, has; u8 *b; u32 pos, size; volatile int pv; } Late; int lateStep(Late *), lateNow(Late *), animWant(const char *); void lateDrop(Late *); void modeloSolta(Modelo *m); void modeloAnim(Modelo *m, const char *anim); void modeloAnimDe(Modelo *m, const Modelo *o); void animPrepara(const char *nome); Modelo *funcionario(int i, int *clipes);
/* corpo parado numa pose (motoristas): a pose vira lotes prontos para a VU1, refeitos aos poucos so quando ela muda */
typedef struct { LoteC *l; u8 *base; int nl, feito, prox, chave; } Assado;
int assaComeca(const Modelo *m, Assado *a, int chave); void assaAnda(const Modelo *m, const Pose *s, Assado *a, int tris); void assaDesenha(const Assado *a, float x, float y, float z, float r, int perto); void assaSolta(Assado *a);
void modeloRaiz(const Modelo *m, int clipe, float *x, float *y); int modeloClipe(const Modelo *m, const char *nome);
void poseToca(Pose *s, int c, float dt, int repete, const Modelo *m);
void modeloPose(const Modelo *m, Pose *s);
extern float modeloRola, modeloEixo; extern const float *modeloBase; void modeloDesenha(const Modelo *m, const Pose *s, float x, float y, float z, float r);
int texNovo(void); void propsInicia(void); void propDesenha(int k, const float *G, float x, float y, float z, float r); int pedsConversando(void); void pedsVitrine(void); float alturaRuaPerto(float x, float z, float y, float r); extern float luzFator; extern int sombraRedonda; void lanternaChao(const float *L, float la, float ini, float fim, float forca, u32 cor), farolParede(const float *L, float ini, float alt, float forca), sombraMancha(const float *L, float la, float tr, float fr, float forca), farolChao(const float *L, float la, float ini, float fim, float forca); extern int vidro;
void carroAbre(int i, int aberta); void carroTeste(int i, int tipo, float x, float z, float r); int carroTipo(int i); extern int carrosParados; int carrosDiag(char *s); void carroBanco(int i, float *x, float *y, float *z);
int carrosN(void); void carrosEmpurra(float *x, float y, float *z); void carroEstado(int i, float *x, float *z, float *vx, float *vz); float carroDano(void);
void pedsTeste(float x, float z, float r); int pedsDerrubados(void); int pedsPulando(void);
void triTela(int tex, int n, const u16 *tris, int verso);
float chao(float x, float z, float teto); float chaoPasso(float x, float z, float teto); int chaoTodoPronto(float x, float z);
void paredes(float *x, float y, float *z);
extern Modelo niko; extern int scoped; void scopeZoom(float ly, float dt); float scopeNow(void); extern int arma, mirando, atirando, tiros;
void batStep(const Modelo *m, float dt, u16 t, u16 fresh, int can, int running); int batPose(Pose *s, const Modelo *m, int gait, float dt, float step), batBusy(void), batSteps(int clip), batBlocks(void), armaPronta(void); void batHurt(void); /* melee_bat.c */
void armasInicia(const Modelo *m); void armasAnda(const Modelo *m, Pose *s, float dt, u16 t, u16 novo, int livre);
int pedAlvo(int i, float *x, float *y, float *z); void pedFere(int i, int dano, int bala); int copAlvo(int i, float *x, float *y, float *z); void copFere(int i, int dano); int bandidoAlvo(int i, float *x, float *y, float *z); void bandidoFere(int i, int dano);
void miraAnda(float dt, float rx, u16 novo, int podeAgir); void miraPose(Pose *s); void miraHud(void); int miraPresa(void); int golpeando(void); void golpePose(Pose *s, int tipo, float u, float guarda); void poseLimpa(Pose *s); extern int brigando; extern float tEmpurra; float telaEscura(void); void telaPisca(void); void veiculoMaos(Pose *s, float *rola, float *eixo); void jogadorApanha(int dano);
extern float solDir[3], solK, molhado; extern int corDia[4]; void diaAnda(float dt); void sombraPessoa(float x, float y, float z, float alto); void sombraModelo(const Modelo *m, const Pose *s, const float *R, float y0); void sombraCaixas(const float *L, const float (*cx_)[5], int n); void molhadoDesenha(int pagAnterior);
extern int nadando; void ondas(float x, float z, int forte); void ondasDesenha(void); void fala_(int ev); void falaPed(int ev); void gestoCome(void); int comendo(void); void gestosPose(Pose *s, int parado); void gestosDesenha(const Pose *s, const Modelo *m, float x, float y, float z, float r); void gestosHud(void);
void pedsInicia(void); void pedsAnda(float dt); void pedsDesenha(void); extern int pedsVivos, pedsFugindo, pedsNaRua; int solo(float x, float z);
void carrosInicia(void); void carrosAnda(float dt); void carrosDesenha(void); int carrosPerto(float x, float z);
void carroPorta(int i, float *x, float *z, float *y, float *r); float carroVel(int i); void carroDirige(int i, float lx, float rx, u16 t, float dt);
extern int dirigindo;
void armasDesenha(const Pose *s, float x, float y, float z, float r);
void armaDesenha(int k, const float *G, float x, float y, float z, float r);

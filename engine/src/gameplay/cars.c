#include "../character/model.h"
#include "stats.h"
#include "physics.h"
#include "car_body.h"
static void fichasLe(void);
extern float M[3][4];
typedef struct { int nl; LoteC *l; u8 *base; int tex0; u8 g[12]; } Malha; /* r87: nas luzes, g separa cada lampada (tools/cars.py, LAMPADA) */ /* g: r86, onde comeca cada peca movel nos lotes da carroceria (1 porta-malas, 2 e 3 portas de tras) e dos vidros (1 para-brisa, 2 tras, 3 e 4 laterais de tras) */ /* nl2: quantos dos ultimos lotes foram marcados na montagem: tampa do porta-malas (carro do Roman) ou farol e lanterna do lado direito */ /* lotes prontos para a VU1 */
enum { CORPO, DENTRO, PORTA, VIDRO, VIDROPORTA, RODA, LONGE, FAROL, LANTERNA, PORTA2, VIDROPORTA2, NPECA };
typedef struct { float solo, raio, dobra[3], banco[3], roda[4][3]; Malha m[NPECA]; float hc, hl, meio, hinge[12]; } Tipo; /* hinge: HINGES.DAT, dobradicas e banco de tras */ /* hc, hl: meia largura e meio comprimento medidos na lataria */
typedef struct { int tipo, cor, trafego, vivo, no, de, vaga, caca; float preso, x, y, z, rumo, vx, vz, vy, ester, arfa, giro, dano, porta, porta2, rola, tranca, balR, balP, balRv, balPv, vAnt; int aberta, aberta2, namassa; float am[5][3]; float funda; int fora, usado; float susp, suspV, sobe, rolaT, desl; int noAr, molhou; float bloq, tomba; int luz; float falha, mala, pouso, roA[4]; float irrita, tBuz, buz, contorna, esperou; int culpa, toques; /* r83, buzina: segundos parado por causa do jogador; quanto falta para o proximo toque; quanto falta do toque de agora; segundos contornando; 1 se quem fecha a rua e o jogador (vale para a fila atras) */ u8 rig; Corpo cp; float ox, oy, oz, orumo, vyA; /* r84: rig: 1 corpo rigido com mola (car_body.c), 2 parado tombado, fica como esta; o*: o que ele devolveu no ultimo quadro (quem mexeu no carro depois disso move o corpo junto) */ float porta3, porta4, pv[5], vL; int aberta3, aberta4, vid, solta, sem, marcas, tras; float vh[7]; float lama, brk, vF; int estacao; /* r87: vh: energia que cada vidro ja levou; estacao: a do radio deste carro + 1 (0 = ninguem ligou ainda) */ /* r86 (car_parts.h): portas de tras; vid: vidros quebrados; solta: trincos que cederam; sem: pecas que cairam; marcas: tem trinca ou furo; tras: o passageiro usa a porta de tras */ float tank; u8 flat, noBurst; /* r88: what the bullets took from the petrol tank (1 = it burns); burst tyres, a bit for each wheel */ float fax, fay, drif; /* aceleracao que os pneus deram, para a transferencia de peso; drif: derrapagem pedida pelo jogador (freio de mao), 0 a 1 */ } Carro; /* pouso: segundos desde que as rodas voltaram ao chao (conta para zero); roA: altura de cada roda em relacao ao carro */ /* luz: farois e lanternas quebrados (1 e 2 na frente, 4 e 8 atras; esquerda e direita); falha: segundos ainda piscando antes de apagar; mala: porta-malas aberto, 0 a 1 */ int motoNaFrente(float x, float y, float z, float s, float co, float alcance); /* bloq: segundos que a viatura ainda fica atravessada na rua */ /* susp: mola da carroceria; sobe: subida da rampa em m/s; rolaT: giro das rodas de tras; desl: derrapagem em curso (0 a 1); molhou: motor afogado */ /* usado: o jogador ja dirigiu; nao some no rodizio */ /* fora: policiais que desceram (1 motorista, 2 carona) */
 /* funda: -1 caindo na agua, > 0 segundos afundando */
#define NC 24
#define NT 10 /* 8 no transito e 2 de folga */
enum { T_ADMIRAL, T_TAXI, T_BANSHEE, T_BOBCAT, T_POLICIA, T_ORACLE, T_MERIT, T_ROMAN, T_SABRE, T_DUKES, T_EMPEROR, T_STRATUM, T_SENTINEL, T_PMP600, T_CAVALCADE, T_WASHINGTON, T_ESPERANTO, T_FUTO, T_SULTAN, T_INGOT, T_PONY, T_AMBUL, T_BOMBEIRO, T_INFERNUS, T_COMET, T_MINIVAN, T_PATRIOT, T_LANDSTALKER, T_SCHAFTER, T_VIGERO, T_BURRITO, T_FEROCI, T_CABBY, T_PRIMO, T_MULE,
    /* r66 */ T_TURISMO, T_SUPERGT, T_COQUETTE, T_SULTANRS, T_FELTZER, T_COGNOSCENTI, T_STRETCH, T_HUNTLEY, T_HABANERO, T_RANCHER, T_REBLA, T_PREMIER, T_PRES, T_PERENNIAL, T_MANANA, T_MARBELLA, T_LOKUS, T_HAKUMAI, T_DILETTANTE, T_INTRUDER, T_URANUS, T_WILLARD, T_VINCENT, T_VIRGO, T_VOODOO, T_RUINER, T_PEYOTE, T_BLISTA, T_DF8, T_BUCCANEER, T_FACTION, T_FORTUNE, T_SOLAIR, T_PINNACLE, T_CHAVOS, T_STALION, T_SPEEDO, T_MOONBEAM, T_STEED, T_BOXVILLE, T_BENSON, T_YANKEE, T_BIFF, T_PACKER, T_PHANTOM, T_FLATBED, T_TRASH, T_STOCKADE, T_MRTASTY, T_ROMERO, T_NOOSE, T_BUS, T_BLINDADO, /* r87 */ T_POLICIA2, T_POLPATRIOT, T_FIB, T_BLINDPOL, /* r88: the carriage of the elevated line */ T_SUBWAY, NTIPO }; int carroQueima(int i); void fogoCarro(int i); void fogoCarroNovo(int i); static int freando; static float derrapa; float carroDerrapa(void) { return derrapa; }
#define NBK 14 /* r88: the motorcycles, the boat and the helicopters, after the cars: mission_bikes.h */
#define BIKE0 NTIPO
#define BIKE(i) (car[i].tipo >= BIKE0)
#define FLIES(i) (car[i].tipo > BIKE0 + 10)
static struct { int v; u8 dead; float x, y, z, r, vx, vz, roll, arfa; } bk[NC];
int bikeNew(int t, float x, float y, float z, float r), motoMontada(void), veicTem(int t), veiculoTipoDe(int i); void bikeBind(int i, int on), bikeHide(int i), bikeWreck(int i), bikeDims(int t, float *o), bikeGet(int i, float *q), bikeSet(int i, float x, float y, float z, float r, float v, float roll, float arfa, float dt), bikeFall(int i, float r, float vx, float vz), motoMonta(int i), veiculoLarga(void), bikePut(int i, float x, float y, float z), bikeKill(int i), heliCrew(int i, int on); static void heliDrive(int i, float dt); const float *bikeBase(int i, int behind); static void bikeDrive(int i, float lx, u16 t, float dt);
static Tipo tipos[NTIPO + NBK]; static int nmal, posto, teste_; static Carro car[NC]; static u8 mCar[NC], frozen_[NC]; static u16 carGen_[NC]; static u8 proof_[NC], siren_[NC]; /* what a script made the vehicle proof against, in the order of SET_CAR_PROOFS (1 bullet, 2 fire, 4 blast, 8 crash, 16 blows); the siren it turned on */ void carDriveStop(int i); /* r88: mission_cars.h */
typedef struct { s16 x, z, y; u16 n; u32 ini; } No;
typedef struct { s16 x, z, y, r; } Vaga;
typedef struct { s16 x, z, y; u16 eixo; } Sem;
static No *nos; static u16 *lig; static Vaga *vagas; static Sem *sems; static int nnos, nvagas, nsems; static u8 *rodov, *viela, *faixas; /* faixas: por ligacao, ida (3 bits) e volta (3 bits); viela: o transito nao entra (r87, do paths.img) */
static u32 semente_ = 0x2545F491; void acasoSemente(u32 s) { semente_ = s; } /* bancada: trajeto repetivel */
static u32 acaso(void) {
#define s semente_
    s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
#undef s
int carrosParados; static int diagPerto, diagQuadros;
int dirigindo = -1; static float tremor; float carroTreme(void) { return tremor; } extern int vida;
/* modelos de carro sob demanda, como no GTA de PS2: no maximo MAXRES modelos na RAM (geometria e texturas, ~170 KB cada).
   Admiral, taxi, policia e o carro do Roman ficam sempre; os outros entram quando o transito os quer e saem quando nenhum carro os usa.
   A leitura vem do DVD em pedacos de 16 KB, sem parar o jogo, e espera o carro do jogador andar devagar para nao disputar o disco com o mapa.
   As texturas so vao para a VRAM enquanto existe um carro do modelo; 5 s sem uso, saem. */
#define MAXRES 8
#define TXTAM(x) ((sizeof(TexD) + (x)->w * (x)->h / 2 + 15) & ~15)
static struct { u32 off, tam, pos; u8 *b; int est, res, ntx, id0; float ocio, uso, idade; TexD *tx[40]; volatile int pv; } mc[NTIPO + NBK]; /* est: 0 fora, 1 lendo, 2 pronto */
static int texCom[8] = {-1, -1, -1, -1, -1, -1, -1, -1}; static u8 lamaTipo[NTIPO + NBK]; /* CARTEX.DAT: detalhes, roda, barro de carro, barro de caminhao, e os quatro quadros dos detalhes em tamanho cheio */
static int lendoM = -1; extern float velFoco;
static int fixo(int t) { return t == T_ADMIRAL || t == T_TAXI || t == T_POLICIA || t == T_ROMAN; }
static int monta(int i) { /* o bloco lido (malha indexada e texturas) vira lotes prontos para a VU1 e as mesmas texturas; o bloco lido sai. Numeros de textura sempre os mesmos */
    u8 *d = mc[i].b, *q = d + 80, *n, *o; int k, id = mc[i].id0, nlt = 0, a, b; u32 j, tam = 0, r; mc[i].ntx = 0;
    for (k = 0; k < NPECA; k++) { u32 *h = (u32 *)q; u16 *t = (u16 *)(q + 16 + h[0] * 24); for (j = 0; j < h[1]; ) { for (r = j; r < h[1] && r - j < 26 && t[r * 4 + 3] == t[j * 4 + 3]; r++); nlt++; tam += (((r - j) * 24 + 15) & ~15) + (((r - j) * 12 + 15) & ~15); j = r; }
        q = d + ((((u8 *)(t + h[1] * 4) - d) + 15) & ~15); for (j = 0; j < h[2]; j++) { TexD *x = (TexD *)q; tam += TXTAM(x); q += TXTAM(x); } }
    tam += (nlt * sizeof(LoteC) + 63) & ~63; { extern int vitPressa, pressaIo, mapaAbre(u32); if (!(n = memalign(64, tam)) && (vitPressa || pressaIo) && mapaAbre(tam)) n = memalign(64, tam); } if (!n) return 0; memset(n, 0, tam); /* a sobra de cada bloco vai para a VIF: tem de ser zero */
    { LoteC *l = (LoteC *)n; o = n + ((nlt * sizeof(LoteC) + 63) & ~63); q = d + 80;
      for (k = 0; k < NPECA; k++) { static s16 mapa_[64]; u32 *h = (u32 *)q; Malha *m = &tipos[i].m[k]; const float *v = (float *)(q + 16); u16 *t = (u16 *)(v + h[0] * 6); m->l = l; m->base = n; m->nl = 0; m->tex0 = id; memset(m->g, 0, sizeof m->g); 
          if (k == CORPO) { float a_ = 0, b0 = 9, b1 = -9; for (j = 0; j < h[0]; j++) { const float *w = v + j * 6; if (fabsf(w[0]) > a_ && w[2] < tipos[i].solo + .75f) a_ = fabsf(w[0]); if (w[1] < b0) b0 = w[1]; if (w[1] > b1) b1 = w[1]; } tipos[i].hl = a_ < .7f ? .92f : a_ > 1.3f ? 1.3f : a_; tipos[i].hc = (b1 - b0) / 2; tipos[i].meio = (b1 + b0) / 2; if (tipos[i].hc < 1.8f || tipos[i].hc > 4.8f) { tipos[i].hc = 2.25f; tipos[i].meio = 0; } }
          for (j = 0; j < h[1]; j = r, l++) { s16 *P, *U; for (r = j; r < h[1] && r - j < 26 && t[r * 4 + 3] == t[j * 4 + 3]; r++); l->off = o - n; l->n = (r - j) * 3; l->tex = t[j * 4 + 3] & 0xff; l->tinta = t[j * 4 + 3] >> 14 & 1; for (a = (t[j * 4 + 3] >> 8 & 15) + 1; a < 12; a++) m->g[a]++; l->_ = 0; m->nl++; P = (s16 *)o; o += (l->n * 8 + 15) & ~15; U = (s16 *)o; o += (l->n * 4 + 15) & ~15;
              for (a = 0; a < (int)(r - j); a++) { float u0 = 1e9f, v0 = 1e9f; for (b = 0; b < 3; b++) { const float *w = v + t[(j + a) * 4 + b] * 6; if (w[3] < u0) u0 = w[3]; if (w[4] < v0) v0 = w[4]; } u0 = floorf(u0); v0 = floorf(v0); for (b = 0; b < 3; b++, P += 4, U += 2) { const float *w = v + t[(j + a) * 4 + b] * 6; float lz = w[5] * 128 + .5f; P[0] = (s16)(w[0] * 4096); P[1] = (s16)(w[1] * 4096); P[2] = (s16)(w[2] * 4096); P[3] = lz > 32000 ? 32000 : (s16)lz; { float x_ = (w[3] - u0) * 2048, y_ = (w[4] - v0) * 2048; U[0] = (s16)(x_ > 32767 ? 32767 : x_); U[1] = (s16)(y_ > 32767 ? 32767 : y_); } } } loteLimites(l, n); }
          q = d + ((((u8 *)(t + h[1] * 4) - d) + 15) & ~15);
          for (j = 0; j < h[2]; j++) { TexD *x = (TexD *)q, *y = (TexD *)o; u32 z = TXTAM(x); if (j < 64) mapa_[j] = x->w ? id : texCom[x->r[0] & 7]; if (!x->w) { q += z; continue; } /* r87: textura de todos os veiculos */ memcpy(y, x, z); y->id = id++; if (mc[i].ntx < 40) mc[i].tx[mc[i].ntx++] = y; q += z; o += z; } for (j = 0; j < (u32)m->nl; j++) m->l[j].tex = mapa_[m->l[j].tex & 63]; } }
    free(d); mc[i].b = n; mc[i].est = 2; mc[i].uso = mc[i].idade = 0; return 1;
}
static void carroTexGarante(int t) { int j; if (t < 0 || t >= nmal || mc[t].est != 2) return; mc[t].ocio = 0; mc[t].uso = 0; if (mc[t].res) return; for (j = 0; j < mc[t].ntx; j++) { texPega(mc[t].tx[j]); manda(); } mc[t].res = 1; }
static int debrisUses(int t); static u8 heldM[NTIPO + NBK]; void carModelHold(int t, int on) { if (t < 0) memset(heldM, 0, sizeof heldM); else if (t < NTIPO) heldM[t] = on; } /* r88: a mission asked for it */
static int emUso(int t) { int i; if (debrisUses(t) || heldM[t]) return 1; for (i = 0; i < NC; i++) if (car[i].vivo && car[i].tipo == t) return 1; return 0; }
static void soltaModelo(int t) { int j; espera(); if (mc[t].res) for (j = 0; j < mc[t].ntx; j++) texSolta(mc[t].tx[j]->id); mc[t].res = 0; free(mc[t].b); mc[t].b = 0; mc[t].est = 0; }
static int residentes(void) { int t, n = 0; for (t = 0; t < nmal; t++) n += mc[t].est != 0; return n; }
extern int pressaIo, vitPressa;
/* pede um modelo; devolve 1 se ja esta pronto */
static int pqNao; /* bancada: por que o ultimo modelo nao entrou */ static int carSai = -1; /* rodizio: o modelo ha mais tempo na memoria para de nascer; quando o ultimo some, outro entra */
static int vitMais; /* a loja de luxo pode ter um modelo a mais na memoria */
#define FORCA(t) ((t) == T_POLICIA || (t) == T_NOOSE || (t) == T_BLINDADO || ((t) >= T_POLICIA2 && (t) <= T_BLINDPOL))
int storyOn(void); static int carroPede(int t) {
    if (t < 0 || t >= nmal) return 0; if (mc[t].est == 2) return 1; if (mc[t].est == 1 || lendoM >= 0 || velFoco > (estrelas >= 4 && FORCA(t) ? 26 : 14)) return 0;
    if (residentes() >= MAXRES - (storyOn() && !pressaIo ? 2 : 0) + vitMais + (pressaIo ? 1 : 0)) { int u, m = -1; float mu = -1; for (u = 0; u < nmal; u++) if (mc[u].est == 2 && !fixo(u) && !emUso(u) && mc[u].uso > mu) { mu = mc[u].uso; m = u; } if (carSai >= 0 && mc[carSai].est == 2 && !emUso(carSai) && mc[carSai].uso > 1) { m = carSai; mu = 9; } if (m < 0 && pressaIo) { float md = 30 * 30; int q; /* o jogador pediu um veiculo e o transito usa todos: sai o tipo mais longe dele */
            for (u = 0; u < nmal; u++) if (mc[u].est == 2 && !fixo(u) && !heldM[u]) { float d_ = 1e18f; for (q = 0; q < NC; q++) if (car[q].vivo && car[q].tipo == u) { float a = car[q].x - px, b = car[q].z - pz; a = car[q].trafego && !car[q].caca && q != dirigindo ? a * a + b * b : 0; if (a < d_) d_ = a; } if (d_ > md) { md = d_; m = u; } }
            if (m >= 0) for (q = 0; q < NC; q++) if (car[q].tipo == m) car[q].vivo = 0; }
        if (m < 0 || (mu < 4 && !pressaIo)) { pqNao = 1; return 0; } soltaModelo(m); }
    { extern int mapaAbre(u32); u32 z = (mc[t].tam + 63) & ~63; if (!(mc[t].b = memalign(64, z)) && (vitMais || pressaIo) && mapaAbre(z)) mc[t].b = memalign(64, z); if (!mc[t].b) { pqNao = 2; return 0; } } mc[t].est = 1; mc[t].pos = 0; mc[t].pv = 0; lendoM = t; return 0;
}
extern int vitPressa;
static void carroLeAnda(void) { /* a leitura em curso: um pedaco de ate 16 KB por vez */
    int t = lendoM; if (t < 0) return; if (mc[t].pv == 1) return;
    if (mc[t].pos && mc[t].pv != 2) { pqNao = 3; free(mc[t].b); mc[t].b = 0; mc[t].est = 0; lendoM = -1; return; } /* a leitura falhou: desiste, o transito tenta de novo depois */
    if (mc[t].pos >= mc[t].tam) { if (!monta(t)) { pqNao = 4; free(mc[t].b); mc[t].b = 0; mc[t].est = 0; } lendoM = -1; return; }
    { u32 n = mc[t].tam - mc[t].pos, l = (vitPressa ? 49152 : 16384) - (mc[t].off + mc[t].pos) % 2048; if (n > l) n = l; if (pedePedaco("CARROS.DAT", mc[t].off + mc[t].pos, n, mc[t].b + mc[t].pos, &mc[t].pv)) mc[t].pos += n; }
}
int carroModeloEst(int t) { return pqNao * 1000000 + mc[t].tam / 1024 * 1000 + mc[t].est * 100 + residentes(); } /* bancada */
int carroAdianta(int t) { return carroPede(t); } /* pede o modelo sem esperar: 1 quando ja esta na memoria */
static int carroPedeJa(int t) { /* para quem precisa do modelo agora (carro emprestado, menu de teste): espera a leitura */
    u32 t0 = ciclos(); if (t < 0 || t >= nmal) return 0; if (mc[t].est == 2) return 1; extern int pressaIo; pressaIo = 1;
    while (lendoM >= 0 && lendoM != t && ciclos() - t0 < 294912000u * 3) { ioQuadro(); carroLeAnda(); }
    if (mc[t].est == 0) { float v_ = velFoco; velFoco = 0; carroPede(t); velFoco = v_; }
    while (mc[t].est == 1 && ciclos() - t0 < 294912000u * 6) { ioQuadro(); carroLeAnda(); }
    pressaIo = 0;
    return mc[t].est == 2;
}
static void rodizio(float dt) {
    static float t_; int t, i, m = -1; float mi = 8; for (t = 0; t < nmal; t++) if (mc[t].est == 2) mc[t].idade += dt;
    t_ += dt; if (carSai >= 0 && mc[carSai].est != 2) { carSai = -1; t_ = 0; } if (t_ < (carSai < 0 ? (velFoco > 5 ? 20 : 8) : 30) || residentes() < MAXRES) return; t_ = 0; if (carSai >= 0) mc[carSai].idade = 0;
    for (t = 0; t < nmal; t++) { if (mc[t].est != 2 || fixo(t) || mc[t].idade < mi) continue; for (i = 0; i < NC; i++) if (car[i].vivo && car[i].tipo == t && (i == dirigindo || car[i].vaga >= 40000)) break; if (i == NC) { mi = mc[t].idade; m = t; } } carSai = m;
}
static void carroTexAnda(float dt) { int t, j; rodizio(dt); carroLeAnda(); for (t = 0; t < nmal; t++) { if (mc[t].est != 2) continue; if (emUso(t)) { carroTexGarante(t); continue; } mc[t].uso += dt;
        if (mc[t].res && (mc[t].ocio += dt) > 5) { for (j = 0; j < mc[t].ntx; j++) texSolta(mc[t].tx[j]->id); mc[t].res = 0; } } }
void carrosInicia(void) {
    u8 *d = leTudo("CARROS.IDX"), *q; int i; u32 j; if (!d) return;
    { u8 *e = leTudo("CARTEX.DAT"), *r = e; for (i = 0; e && i < 8; i++) { TexD *x = (TexD *)r; texCom[i] = x->id = texNovo(); r += texPega(x); manda(); espera(); } free(e); }
    nmal = *(u32 *)d; if (nmal > NTIPO) nmal = NTIPO;
    for (i = 0, q = d + 16; i < nmal; i++, q += 96) { /* onde cada modelo esta no arquivo; os numeros de textura de cada um ficam reservados */
        u32 *h = (u32 *)(q + 80); memcpy(&tipos[i], q, 80); mc[i].off = h[0]; mc[i].tam = h[1]; lamaTipo[i] = h[3] & 1; mc[i].id0 = texNovo(); for (j = 1; j < h[2]; j++) texNovo();
        if (fixo(i) && (mc[i].b = memalign(64, mc[i].tam))) { u32 p_ = 0; while (p_ < mc[i].tam) { u32 n_ = mc[i].tam - p_, l_ = 49152 - (mc[i].off + p_) % 2048; if (n_ > l_) n_ = l_; if (!lePedaco("CARROS.DAT", mc[i].off + p_, n_, mc[i].b + p_)) break; p_ += n_; } if (p_ < mc[i].tam || !monta(i)) { free(mc[i].b); mc[i].b = 0; } } /* os que ficam sempre; os outros, do disco, quando o transito pedir */
    }
    free(d); espera(); { float *h = (float *)leTudo("HINGES.DAT"); if (h) { for (i = 0; i < nmal && i < (int)*(u32 *)h; i++) memcpy(tipos[i].hinge, h + 4 + i * 12, 48); free(h); } }
    fichasLe(); d = leTudo("RUAS.DAT");
    if (d) {
        u32 *h = (u32 *)d; nnos = h[0]; nvagas = h[2]; nsems = h[3] & 0x7fffffff;
        nos = (No *)(d + 16); lig = (u16 *)(nos + nnos); vagas = (Vaga *)(d + ((16 + nnos * 12 + h[1] * 2 + 3) & ~3)); sems = (Sem *)(vagas + nvagas); rodov = calloc(nnos / 8 + 1, 1); viela = calloc(nnos / 8 + 1, 1); if (h[3] >> 31) faixas = (u8 *)(sems + nsems); for (i = 0; i < nnos; i++) { if (nos[i].n & 0x8000) rodov[i >> 3] |= 1 << (i & 7); if (nos[i].n & 0x4000) viela[i >> 3] |= 1 << (i & 7); nos[i].n &= 0x3fff; }
    }
}
/* r87: sentido e faixas das ruas. k: a ligacao do no a; LARGF: largura de uma faixa, medida pelas vagas dos dois lados */
#define LARGF 4.5f
extern int regraRua; static int ehViela(int n) { return viela && regraRua && viela[n >> 3] >> (n & 7) & 1; }
int regraRua = 1; /* 0: como na r86, sem sentido nem viela (comparacao da bancada) */
static int podeIr(int a, int k) { return !faixas || !regraRua || ((faixas[nos[a].ini + k] & 7) && !(faixas[nos[a].ini + k] & 64)); }
static int ligacao(int a, int b) { int k; for (k = 0; k < nos[a].n; k++) if (lig[nos[a].ini + k] == b) return k; return -1; }
static float desvio(int a, int b, int i) { /* quanto a direita da linha da rua anda o carro i */
    int k = ligacao(a, b), f, v; if (k < 0 || !faixas) return 2.3f; f = faixas[nos[a].ini + k]; v = f >> 3 & 7; f &= 7; if (!f) return v < 2 ? 1.6f : (v - 1) * LARGF * .5f; /* na contramao (so quem atende a chamado): encostado a direita */
    if (v) return 2.3f + LARGF * (i % f); return ((i % f) - (f - 1) * .5f) * (f == 2 ? 3.8f : LARGF); }
/* nota para seguir do no a pela ligacao k: contramao e viela so quando nao ha outra saida */
static float notaRua(int a, int k) { return (podeIr(a, k) ? 0 : -50) - (ehViela(lig[nos[a].ini + k]) && !ehViela(a) ? 20 : 0); }
int transitoErrado(int *vielas) { int i, n = 0, g_ = regraRua; regraRua = 1; *vielas = 0; for (i = 0; i < NC; i++) if (car[i].vivo && car[i].trafego && i != dirigindo && !car[i].caca) { int k = ligacao(car[i].de, car[i].no); if (k >= 0 && !podeIr(car[i].de, k)) n++; if (ehViela(car[i].no)) (*vielas)++; } regraRua = g_; return n; } /* bancada */
/* ponto em rodovia ou viaduto: o no de rua mais perto, na mesma altura, e de via expressa */
int naRodovia(float x, float z, float y) {
    static s16 pe[160]; static int np_; static float ax = 1e9f, az; int i, m = -1; float md = 45 * 45; if (!rodov) return 0;
    if ((px - ax) * (px - ax) + (pz - az) * (pz - az) > 40 * 40) { ax = px; az = pz; np_ = 0; for (i = 0; i < nnos && np_ < 160; i++) { float a = nos[i].x * .25f - px, b = nos[i].z * .25f - pz; if (a * a + b * b < 125 * 125) pe[np_++] = i; } }
    for (i = 0; i < np_; i++) { const No *n = &nos[pe[i]]; float a = n->x * .25f - x, b = n->z * .25f - z, h = fabsf(n->y / 16.0f - y), d = a * a + b * b; if (h < 5 && d < md) { md = d; m = pe[i]; } } return m >= 0 && (rodov[m >> 3] >> (m & 7) & 1);
}
/* ruas do mapa de pausa: chama f para cada trecho dentro da janela (metros) */
void ruasMapa(float x0, float z0, float x1, float z1, void (*f)(float, float, float, float, int)) {
    int i, k, q = 0; for (i = 0; i < nnos && q < 1500; i++) { float x = nos[i].x * .25f, z = nos[i].z * .25f; if (x < x0 || x > x1 || z < z0 || z > z1) continue; for (k = 0; k < nos[i].n; k++) { int j = lig[nos[i].ini + k]; if (j < i && nos[j].x * .25f >= x0 && nos[j].x * .25f <= x1 && nos[j].z * .25f >= z0 && nos[j].z * .25f <= z1) continue; q++; f(x, z, nos[j].x * .25f, nos[j].z * .25f, rodov[i >> 3] >> (i & 7) & 1); } }
}
void carroAbre(int i, int aberta) { car[i].aberta = aberta; } static int rearSeat(int i) { const float *h = tipos[car[i].tipo].hinge; return car[i].tras && ((int)h[9] & 18) == 2 && h[11] != 0; } void carroTras(int i, int liga) { if (i >= 0 && i < NC) car[i].tras = liga; } void carroAbre2(int i, int aberta) { if (rearSeat(i)) car[i].aberta4 = aberta; else car[i].aberta2 = aberta; } float carroPorta2(int i) { return car[i].porta2; } int carroTemPorta2(int i) { Tipo *t = &tipos[car[i].tipo]; return mc[car[i].tipo].est == 2 && t->m[PORTA2].nl > 0; }
void carroBanco(int i, float *x, float *y, float *z) {
    Carro *c = &car[i]; Tipo *t = &tipos[c->tipo]; float s = sinf(c->rumo), co = cosf(c->rumo);
    *x = c->x - co * t->banco[0] + s * t->banco[1]; *z = c->z + s * t->banco[0] + co * t->banco[1]; *y = c->y + t->banco[2] - t->solo;
}
/* etapa B: cada regiao tem o seu grupo de carros (como os grupos de carro das zonas do GTA III); todos os 21 continuam no jogo */
static int regiaoC(float x, float z) { if (x > 900 && x < 1270 && z > 790 && z < 1230) return 2; if (x < -650) return 4; if (x < 560) return 0; if (z < -500) return 1; if (z > 300) return 2; return 3; }
static const s8 GRUPOC[5][40] = {{T_ORACLE, T_MERIT, T_BANSHEE, T_PMP600, T_SENTINEL, T_CAVALCADE, T_WASHINGTON, T_STRATUM, T_INFERNUS, T_COMET, T_SCHAFTER, T_CABBY, T_FEROCI, T_LANDSTALKER, T_MULE, T_TURISMO, T_SUPERGT, T_COQUETTE, T_FELTZER, T_COGNOSCENTI, T_STRETCH, T_HUNTLEY, T_REBLA, T_PREMIER, T_LOKUS, T_INTRUDER, T_DF8, T_BUS, T_BOXVILLE, T_STEED, T_TRASH, T_MRTASTY, -1}, {T_SABRE, T_DUKES, T_EMPEROR, T_ESPERANTO, T_MERIT, T_PONY, T_INGOT, T_VIGERO, T_PRIMO, T_BURRITO, T_PATRIOT, T_MULE, T_MANANA, T_WILLARD, T_BUCCANEER, T_FACTION, T_VOODOO, T_VIRGO, T_RUINER, T_SPEEDO, T_YANKEE, T_BUS, T_TRASH, T_BIFF, T_MARBELLA, T_PERENNIAL, T_STALION, T_STEED, -1}, {T_ESPERANTO, T_INGOT, T_EMPEROR, T_BOBCAT, T_STRATUM, T_PONY, T_SABRE, T_MINIVAN, T_PRIMO, T_VIGERO, T_BURRITO, T_FEROCI, T_CABBY, T_WILLARD, T_PREMIER, T_PERENNIAL, T_MARBELLA, T_SOLAIR, T_VINCENT, T_HAKUMAI, T_BUS, T_MOONBEAM, T_TRASH, T_ROMERO, T_BLISTA, T_URANUS, T_PEYOTE, T_CHAVOS, T_SPEEDO, T_MRTASTY, -1}, {T_BOBCAT, T_SULTAN, T_FUTO, T_STRATUM, T_SABRE, T_DUKES, T_MERIT, T_MINIVAN, T_FEROCI, T_LANDSTALKER, T_MULE, T_CABBY, T_PRIMO, T_CHAVOS, T_PINNACLE, T_INTRUDER, T_DILETTANTE, T_SOLAIR, T_VINCENT, T_HABANERO, T_BUS, T_BENSON, T_BIFF, T_FLATBED, T_PHANTOM, T_BOXVILLE, T_HAKUMAI, T_FORTUNE, T_SULTANRS, -1}, {T_WASHINGTON, T_SENTINEL, T_ORACLE, T_FUTO, T_PMP600, T_INGOT, T_PATRIOT, T_COMET, T_MINIVAN, T_SCHAFTER, T_BURRITO, T_LANDSTALKER, T_PRES, T_REBLA, T_HUNTLEY, T_PACKER, T_PHANTOM, T_FLATBED, T_BENSON, T_YANKEE, T_BUS, T_FORTUNE, T_LOKUS, T_DF8, T_RANCHER, T_PINNACLE, T_STOCKADE, T_COQUETTE, T_MOONBEAM, -1}};
/* compridos: nao cabem nas vagas de estacionamento; servico: nunca escolhidos ao acaso; pintados: a cor do jogo, sem tinta por cima */
static int comprido(int t) { return t == T_BUS || t == T_BENSON || t == T_YANKEE || t == T_BIFF || t == T_PACKER || t == T_PHANTOM || t == T_FLATBED || t == T_TRASH || t == T_STOCKADE || t == T_STRETCH || t == T_BOXVILLE || t == T_BOMBEIRO || t == T_SUBWAY; }
int carroFib(int i) { return i >= 0 && i < NC && car[i].vivo && car[i].tipo == T_FIB; } int carroPolicia(int i) { return i >= 0 && i < NC && car[i].vivo && FORCA(car[i].tipo); }
int carroNoose(int i) { return i >= 0 && i < NC && car[i].vivo && (car[i].tipo == T_NOOSE || car[i].tipo == T_BLINDADO || car[i].tipo == T_POLPATRIOT); }
static int servico(int t) { return t == T_POLICIA || t == T_AMBUL || t == T_BOMBEIRO || FORCA(t); }
static int pintado(int t) { return t == T_TAXI || t == T_CABBY || servico(t) || t == T_BUS || t == T_MRTASTY || t == T_STOCKADE || t == T_ROMERO || t == T_TRASH; }
/* vitrine da loja de luxo (Middle Park): 4 carros parados no salao, que o jogador leva embora; voltam quando ele se afasta e retorna */
#define NVIT 4
#define VAGAVIT 40000
static const struct { s16 t, cor; float x, z, r; } VIT_[NVIT] = {{T_TURISMO, 2, 210.5f, -224.6f, -2.36f}, {T_INFERNUS, 5, 221.5f, -224.8f, -2.15f}, {T_SUPERGT, 0, 227.5f, -231.6f, -PI / 2}, {T_INFERNUS, 9, 220, -232.4f, -PI / 2}}; static int vitFalta;
static void novoCarro(Carro *c, int tipo, float x, float z, float y, float r, int trafego); 
static void vitrine(void) {
    float dx = px - 217, dz = pz + 228, d2 = dx * dx + dz * dz; int k, i, u; vitFalta = vitPressa = 0; if (d2 > 100 * 100 || T_SUPERGT >= nmal) return;
    for (k = 0; k < NVIT; k++) { Carro *c = &car[NT + 8 + k]; int t = VIT_[k].t; for (i = 0; i < NC && !(car[i].vivo && car[i].vaga == VAGAVIT + k); i++); if (i < NC || c->vivo) continue; vitFalta = 1; { float g = chao(VIT_[k].x, VIT_[k].z, 15.4f); if (g < 14 || g > 14.6f) continue; } /* o piso do salao ja chegou */
        vitPressa = d2 < 60 * 60;
        vitMais = 2; i = carroPede(t); vitMais = 0; if (!i) { if (mc[t].est == 1 || lendoM >= 0 || residentes() < MAXRES + 2) return; /* sem lugar na memoria: sai um modelo que so carros longe do jogador usam */
            for (u = 0; u < nmal; u++) { if (mc[u].est != 2 || fixo(u)) continue; for (i = 0; i < NVIT && VIT_[i].t != u; i++); if (i < NVIT) continue; for (i = 0; i < NC; i++) { float a = car[i].x - px, b = car[i].z - pz; if (car[i].vivo && car[i].tipo == u && (i == dirigindo || car[i].caca || a * a + b * b < 45 * 45)) break; } if (i < NC) continue;
                for (i = 0; i < NC; i++) if (car[i].vivo && car[i].tipo == u) car[i].vivo = 0; soltaModelo(u); break; } return; }
        novoCarro(c, t, VIT_[k].x, VIT_[k].z, 14.2f, VIT_[k].r, 0); c->vaga = VAGAVIT + k; c->cor = VIT_[k].cor; }
}
int vitLe(int *l) { l[0] = lendoM; l[1] = lendoM >= 0 ? (int)mc[lendoM].pos >> 10 : 0; l[2] = vitFalta + 2 * vitPressa; return 0; }
int carroNaVaga(int k) { int i; for (i = 0; i < NC; i++) if (car[i].vivo && car[i].vaga == VAGAVIT + k) return i; return -1; }
int areaClosed(int kind, float x, float y, float z); extern int copsRoam;
static int tipoRua(void) {
    int r = regiaoC(px, pz), ng = 0, k, n; while (GRUPOC[r][ng] >= 0) ng++;
    if (acaso() % 4 == 0) { static const u8 F_[8] = {T_TAXI, T_TAXI, T_TAXI, T_ADMIRAL, T_ADMIRAL, T_POLICIA, T_ROMAN, T_TAXI}; k = F_[acaso() % 8]; if (k == T_POLICIA && !copsRoam) k = T_TAXI; return k < nmal ? k : 0; } /* taxi, Admiral, viatura e o carro do Roman em toda parte, como antes (os quatro ficam sempre na RAM) */
    k = GRUPOC[r][acaso() % ng]; if (k < nmal && k != carSai && (vitFalta ? mc[k].est == 2 : carroPede(k))) return k; /* ainda nao esta na RAM: pedido feito; por agora, um do grupo que ja esta */
    for (n = 0; n < ng; n++) { k = GRUPOC[r][(n + acaso()) % ng]; if (k < nmal && k != carSai && mc[k].est == 2) return k; }
    for (n = 0; n < 12; n++) { k = acaso() % nmal; if (mc[k].est == 2 && k != carSai && !servico(k)) return k; } return T_ADMIRAL;
}
/* cor pelo modelo: na rua quase tudo e preto, prata, cinza, branco e azul-marinho; vermelho e laranja ficam para os esportivos, os tons de terra para os antigos. O carro do Roman e sempre preto */
static int corDe(int t) {
    static const u8 COMUM[16] = {4, 4, 4, 3, 3, 3, 10, 10, 10, 5, 5, 13, 13, 1, 0, 2}, LUXO[16] = {4, 4, 4, 4, 4, 13, 13, 3, 3, 3, 10, 10, 5, 5, 0, 1}, ESPORTE[16] = {0, 0, 0, 4, 4, 4, 3, 3, 3, 5, 5, 1, 13, 10, 9, 12}, ANTIGO[16] = {4, 4, 3, 10, 10, 5, 13, 1, 2, 7, 7, 6, 12, 8, 0, 0}, CARGA[16] = {5, 5, 5, 5, 5, 5, 3, 3, 3, 10, 10, 4, 1, 13, 2, 0};
    const u8 *q = COMUM;
    if (t == T_ROMAN) return 4;
    switch (t) {
        case T_ORACLE: case T_SCHAFTER: case T_CAVALCADE: case T_COGNOSCENTI: case T_STRETCH: case T_WASHINGTON: case T_PMP600: case T_PATRIOT: case T_LANDSTALKER: case T_HUNTLEY: case T_REBLA: case T_ROMERO: q = LUXO; break;
        case T_BANSHEE: case T_INFERNUS: case T_COMET: case T_TURISMO: case T_SUPERGT: case T_COQUETTE: case T_SULTAN: case T_SULTANRS: case T_FUTO: case T_BLISTA: case T_DF8: q = ESPORTE; break;
        case T_SABRE: case T_DUKES: case T_VIGERO: case T_EMPEROR: case T_ESPERANTO: case T_MANANA: case T_PEYOTE: case T_VOODOO: case T_VIRGO: case T_BUCCANEER: case T_FACTION: case T_STALION: case T_RUINER: case T_BOBCAT: case T_RANCHER: q = ANTIGO; break;
        case T_PONY: case T_BURRITO: case T_SPEEDO: case T_MULE: case T_STEED: case T_BOXVILLE: case T_BENSON: case T_YANKEE: case T_BIFF: case T_PACKER: case T_PHANTOM: case T_FLATBED: q = CARGA; break;
    }
    return q[acaso() & 15];
}
static void novoCarro(Carro *c, int tipo, float x, float z, float y, float r, int trafego) {
    carGen_[c - car]++; mCar[c - car] = frozen_[c - car] = proof_[c - car] = siren_[c - car] = 0; carroTexGarante(tipo); memset(c, 0, sizeof *c); fogoCarroNovo(c - car); c->vivo = 1; c->tipo = tipo; c->cor = corDe(tipo); c->x = x; c->z = z; c->rumo = r; c->trafego = trafego; c->vaga = -1; { u32 h_ = (u32)(ciclos() >> 7) * 2654435761u; c->lama = (h_ >> 24) / 255.0f; c->lama *= c->lama * .8f; } /* r87: cada carro da rua tem a sua sujeira, a maioria pouca */
    float rua = alturaRua(x, z, y); if (rua > -1e8 && fabsf(rua - y) < 5) y = rua; /* longe, sem o mapa detalhado, vale a altura da rua */
    c->y = chao(x, z, y + 1.2f); if (c->y < -1e8) c->y = y;
}
void carroTeste(int i, int tipo, float x, float z, float r) {
    int k; if (!teste_) { for (k = 0; k < NC; k++) car[k].vivo = 0; teste_ = 1; }
    posto = 1; if (!carroPedeJa(tipo)) tipo = T_ADMIRAL; novoCarro(&car[i], tipo, x, z, py, r, 0);
}
static int livre(float x, float z) {
    int i; for (i = 0; i < NC; i++) if (car[i].vivo && (car[i].x - x) * (car[i].x - x) + (car[i].z - z) * (car[i].z - z) < 36) return 0;
    return 1;
}
int heliponto(float x, float z);
/* nos de rua a menos de 125 m: a lista e refeita aos poucos, quando o jogador anda */
static u16 nosPerto[400]; static int nPerto;
static void nosVizinhos(void) { static u16 nova[400]; static int em = -1, m; static float ax = 1e9f, az; int k; if (em < 0) { if ((ax - px) * (ax - px) + (az - pz) * (az - pz) < 18 * 18) return; if (fabsf(ax - px) + fabsf(az - pz) > 150) nPerto = 0; ax = px; az = pz; em = m = 0; }
    for (k = 0; k < (nPerto ? 1200 : 6000) && em < nnos; k++, em++) { float a = nos[em].x * .25f - ax, b = nos[em].z * .25f - az; if (nos[em].n && a * a + b * b < 125 * 125 && m < 400) nova[m++] = em; }
    if (em >= nnos) { memcpy(nosPerto, nova, sizeof nova); nPerto = m; em = -1; } }
int carrosTransito(void) { int i, n = 0; for (i = 0; i < NT; i++) if (car[i].vivo && car[i].trafego && (car[i].x - px) * (car[i].x - px) + (car[i].z - pz) * (car[i].z - pz) < 90 * 90) n++; return n; }
int nosVizinhosN(void) { return nPerto; } /* teste */
static void popula(int vez) {
    int i, k;
    if (teste_ || !nnos) return; vitrine(); nosVizinhos();
    for (i = 0; i < NC; i++) {
        Carro *c = &car[i]; if (i == dirigindo) { c->usado = 1; continue; }
        float dx = c->x - px, dz = c->z - pz;
        if (c->vivo && !mCar[i] && (dx * dx + dz * dz > (velFoco > 12 ? 150 * 150 : 125 * 125) || (c->tipo == carSai && !c->usado && dx * dx + dz * dz > 35 * 35 && !c->caca && c->funda == 0 && (c->trafego || (c->vaga >= 0 && c->vaga < VAGAVIT)) && M[2][0] * c->x + M[2][1] * c->y + M[2][2] * c->z + M[2][3] < -4))) c->vivo = 0;
        if (c->vivo || (vez + i) % 5) continue;
        if ((i >= NT - 2 && i < NT) || i >= NT + 8) continue; /* 8 no transito, 8 estacionados; quem cede e o pedestre (carrosTransito): sobra quadro para o modelo completo de perto e disco para o mapa */
        { extern float carDensity, parkedDensity; if (i < NT ? i >= (int)((NT - 2) * carDensity + .5f) : i - NT >= (int)(8 * parkedDensity + .5f)) continue; } /* r88: a mission asks for emptier streets */
        if (i < NT && velFoco > 18) { int k2, nt_ = 0; for (k2 = 0; k2 < NT; k2++) nt_ += car[k2].vivo; if (nt_ >= NT - 3) continue; } /* etapa E: em alta velocidade, menos transito novo (o disco fica para o mapa) */
        if (i < NT) {
            for (k = 0; k < 24 && nPerto; k++) {
                int n = nosPerto[acaso() % nPerto]; No *a = &nos[n]; float x = a->x * .25f, z = a->z * .25f, d2 = (x - px) * (x - px) + (z - pz) * (z - pz);
                if (!a->n || ehViela(n) || d2 > 120 * 120 || d2 < (vez < 120 ? 12 * 12 : 55 * 55) || areaClosed(1, x, a->y / 16.0f, z)) continue; { float f_ = M[2][0] * x + M[2][1] * cy + M[2][2] * z + M[2][3]; if (k < 16 && f_ < (velFoco > 8 ? 30 : -20)) continue; if (k < 10 && d2 > 95 * 95) continue; } /* antes sorteava entre os nos da cidade inteira e quase nunca achava um perto; agora so os da vizinhanca, de preferencia a frente */
                int k3 = acaso() % a->n, m = lig[a->ini + k3]; if (!podeIr(n, k3) || ehViela(m)) continue; float bx = nos[m].x * .25f - x, bz = nos[m].z * .25f - z, l = sqrtf(bx * bx + bz * bz); if (l < .5f) continue;
                float ds_ = desvio(n, m, i), ox = x - bz / l * ds_, oz = z + bx / l * ds_; if (!livre(ox, oz)) continue;
                novoCarro(c, tipoRua(), ox, oz, a->y / 16.0f, atan2f(bx, bz), 1); c->de = n; c->no = m; break;
            }
        } else {
            for (k = 0; k < nvagas; k++) {
                int v = (k + i * 7) % nvagas, j; Vaga *g = &vagas[v]; float x = g->x * .25f, z = g->z * .25f, d2 = (x - px) * (x - px) + (z - pz) * (z - pz);
                if (d2 > 95 * 95 || d2 < 6 * 6 || !livre(x, z) || heliponto(x, z) || areaClosed(4, x, g->y / 16.0f, z)) continue;
                for (j = NT; j < NC; j++) if (car[j].vivo && car[j].vaga == v) break;
                if (j < NC) continue;
                int t = (v * 11) % NTIPO; if (t >= nmal || servico(t) || comprido(t)) t = T_ADMIRAL; if (t == carSai || (vitFalta ? mc[t].est != 2 : !carroPede(t))) t = tipoRua(); if (t == T_POLICIA || comprido(t)) t = T_ADMIRAL;
                novoCarro(c, t, x, z, g->y / 16.0f, g->r * .001f, 0); c->vaga = v; break;
            }
        }
    }
}
/* mesma conta do desenho das lentes: 0 vermelho, 1 amarelo, 2 verde */
extern float buscaX, buscaZ; extern int buscaVisto;
static int semaforo(int eixo) { int s = (segundos + (eixo ? 10 : 0)) % 20; return s < 8 ? 2 : s < 10 ? 1 : 0; }
static int sinalFechado(const Carro *c, float s, float co) {
    int k, eixo = fabsf(s) > fabsf(co);
    for (k = 0; k < nsems; k++) {
        Sem *g = &sems[k]; if (g->eixo != eixo) continue;
        float dx = g->x * .25f - c->x; if (dx > 34 || dx < -34) continue;
        float dz = g->z * .25f - c->z; if (dz > 34 || dz < -34) continue;
        float f = dx * s + dz * co, l = dx * co - dz * s;
        if (f > 9 && f < 27 && fabsf(l) < 13 && fabsf(g->y / 16.0f - c->y) < 20) { diagPerto++; if (semaforo(eixo) != 2) return 1; }
    }
    return 0;
}
int viaturasMarca(Marca *m, int max) { int i, n = 0; for (i = 0; i < NC && n < max; i++) if (car[i].vivo && car[i].caca) { int v = (segundos + i) & 1; m[n++] = (Marca){car[i].x, car[i].z, "", v ? 230 : 50, 60, v ? 50 : 240}; } return n; }
void carrosPersegue(int n) {
    int i, tem = 0, esp = 0;
    for (i = 0; i < NT; i++) if (car[i].vivo && car[i].caca) { if (car[i].bloq > 0) continue; /* o bloqueio nao conta entre as que perseguem */ if (tem >= n || !car[i].trafego) car[i].caca = 0; else tem++; }
    /* which special unit comes now: with 4 stars the armoured truck, the cruiser and the Patriot of NOOSE; with 5 the FIB too. One model is asked at a time, and the truck has a place of its own: before, the cruisers took all the places while it was still being read, and it almost never came */
    if (n && estrelas >= 4) { extern int fibTem(void); static const s16 Q_[4] = {T_BLINDADO, T_NOOSE, T_POLPATRIOT, T_FIB}; int tem_[4] = {0}, k = 0, q, max = estrelas > 4 ? 3 : 2;
        for (i = 0; i < NT; i++) for (q = 0; q < 4; q++) if (car[i].vivo && car[i].tipo == Q_[q] && car[i].caca) { tem_[q]++; k++; }
        for (i = 0; i < NT && k < max; i++) if (car[i].vivo && car[i].caca && car[i].tipo == T_POLICIA && !car[i].fora && i != dirigindo) { float a = car[i].x - px, b = car[i].z - pz; int m = -1; if (a * a + b * b < 70 * 70 && M[2][0] * car[i].x + M[2][1] * car[i].y + M[2][2] * car[i].z + M[2][3] > -3) continue;
            if (!tem_[0]) { if (carroPede(T_BLINDADO)) m = 0; else if (k >= max - 1) break; } /* waits for the truck in the last place */
            if (m < 0 && estrelas >= 5 && !tem_[3] && fibTem() && carroPede(T_FIB)) m = 3; if (m < 0 && !tem_[2] && tem_[1] && carroPede(T_POLPATRIOT)) m = 2; if (m < 0 && carroPede(T_NOOSE)) m = 1; if (m < 0) break; car[i].tipo = Q_[m]; tem_[m]++; k++; } esp = k + (tem_[0] ? 0 : 1); if (esp >= max) esp = 9; }
    if (n > 1 && estrelas < 4) { int k = 0; for (i = 0; i < NT; i++) k += car[i].vivo && car[i].caca && car[i].tipo == T_POLICIA2; for (i = 0; i < NT && !k; i++) if (car[i].vivo && car[i].caca && car[i].tipo == T_POLICIA && !car[i].fora && i != dirigindo) { float a = car[i].x - px, b = car[i].z - pz; if (a * a + b * b < 70 * 70 && M[2][0] * car[i].x + M[2][1] * car[i].y + M[2][2] * car[i].z + M[2][3] > -3) continue; if (carroPede(T_POLICIA2)) { car[i].tipo = T_POLICIA2; k = 1; } break; } } /* the other patrol car */
    for (i = 0; i < NT && tem < n && T_POLICIA < nmal; i++) if (car[i].vivo && car[i].trafego && !car[i].caca && i != dirigindo) { float a = car[i].x - px, b = car[i].z - pz; if (a * a + b * b < 60 * 60 || (a * a + b * b < 100 * 100 && M[2][0] * car[i].x + M[2][1] * car[i].y + M[2][2] * car[i].z + M[2][3] > 0)) continue; /* a viatura vem de longe: nenhum carro vira policia na frente do jogador */ int noose_ = estrelas >= 4 && T_NOOSE < nmal && carroPede(T_NOOSE) && (tem & 1 || estrelas >= 5) && esp < 9; esp = noose_ ? 9 : esp; car[i].caca = 1; car[i].tipo = noose_ ? T_NOOSE : (tem & 1) && estrelas >= 2 && carroPede(T_POLICIA2) ? T_POLICIA2 : T_POLICIA; tem++; }
}
/* bloqueio (r74): com 3 estrelas ou mais e o jogador correndo, duas viaturas aparecem atravessadas na rua, 85 a 130 m a frente. Ficam ali por 25 s; os policiais descem quando ele chega perto */
static int livre(float x, float z); static int rotaDe(int i); int bloqueios; float bloqEspera = 6, bloqX, bloqZ;
void bloqueioAnda(float dt) {
    int i, k, j, m = -1, w = -1, v[2], n = 0; float s, co, md = 1e18f, vx, vz, vv;
    for (i = 0; i < NT; i++) if (car[i].bloq > 0) { car[i].bloq -= dt; if (!car[i].vivo || i == dirigindo || !estrelas) car[i].bloq = 0; else { car[i].vx = car[i].vz = 0; car[i].preso = 0; } }
    if (estrelas < 3 || dirigindo < 0 || T_POLICIA >= nmal) { if (bloqEspera < 6) bloqEspera = 6; return; }
    if ((bloqEspera -= dt) < 8 && !(quadroN & 31)) carroPede(T_BLINDPOL); /* the armoured truck of the police closes the road beside a cruiser */ if (bloqEspera > 0) return; bloqEspera = 1; vx = car[dirigindo].vx; vz = car[dirigindo].vz; vv = sqrtf(vx * vx + vz * vz); if (vv < 9 || !carroPede(T_POLICIA)) return; s = vx / vv; co = vz / vv;
    for (k = 0; k < nPerto; k++) { No *a = &nos[nosPerto[k]]; float ax = a->x * .25f, az = a->z * .25f, dx = ax - px, dz = az - pz, f = dx * s + dz * co, l = fabsf(dx * co - dz * s), q; if (f < 85 || f > 130 || l > f * .25f || fabsf(a->y / 16.0f - py) > 7 || !livre(ax, az)) continue;
        for (j = 0; j < a->n; j++) { No *b = &nos[lig[a->ini + j]]; float ex = (b->x - a->x) * .25f, ez = (b->z - a->z) * .25f, el = sqrtf(ex * ex + ez * ez) + .01f; q = l + 30 * (1 - fabsf(ex * s + ez * co) / el); if (q < md && fabsf(ex * s + ez * co) / el > .85f) { md = q; m = nosPerto[k]; w = lig[a->ini + j]; } } }
    if (m < 0) return;
    for (i = 0; i < NT && n < 2; i++) { float a = car[i].x - px, b = car[i].z - pz; if (i == dirigindo || rotaDe(i) >= 0 || (car[i].vivo && (!car[i].trafego || car[i].fora || (a * a + b * b < 90 * 90 && M[2][0] * car[i].x + M[2][1] * car[i].y + M[2][2] * car[i].z + M[2][3] > -3)))) continue; v[n++] = i; }
    if (n < 2) return;
    { No *a = &nos[m], *b = &nos[w]; float ax = a->x * .25f, az = a->z * .25f, ex = b->x * .25f - ax, ez = b->z * .25f - az, el = sqrtf(ex * ex + ez * ez) + .01f; ex /= el; ez /= el;
      for (k = 0; k < 2; k++) { float l = k ? 2.6f : -2.6f, r = atan2f(ez, -ex) + (k ? .28f : PI - .28f); Carro *c = &car[v[k]]; novoCarro(c, k && estrelas >= 3 && mc[T_BLINDPOL].est == 2 ? T_BLINDPOL : T_POLICIA, ax - ez * l, az + ex * l, a->y / 16.0f, r, 1); c->no = w; c->de = m; c->caca = 1; c->bloq = 25; }
      bloqueios++; bloqEspera = 32; bloqX = ax; bloqZ = az; }
}
/* anda (Niko ou o amigo) ate o ponto da porta contornando a lataria; lado: 1 motorista, -1 carona. Devolve 1 quando chega */
int carroSegura = -1; /* o carro que o Niko vai pegar espera por ele */
void carroEntrada(int i, float *x, float *z, float *y, float *r, float *alto), carroEntrada2(int i, float *x, float *z, float *y, float *r, float *alto);
int carroContorna(int i, int lado, float *x, float *y, float *z, float *r, float v, float dt, int *parado) {
    Carro *c = &car[i]; Tipo *t = &tipos[c->tipo]; float ex, ez, ey, er, al, s = sinf(c->rumo), co = cosf(c->rumo); if (lado > 0) carroEntrada(i, &ex, &ez, &ey, &er, &al); else carroEntrada2(i, &ex, &ez, &ey, &er, &al); *parado = 0;
    float dx = ex - *x, dz = ez - *z, d = sqrtf(dx * dx + dz * dz); if (d < .22f) return 1;
    float gx = *x - c->x, gz = *z - c->z, l = gx * co - gz * s, f = gx * s + gz * co, L = t->hl + .5f, a1 = t->meio + t->hc + .65f, a0 = t->meio - t->hc - .65f, ef = (ex - c->x) * s + (ez - c->z) * co, tl, tf; /* l: para a esquerda do carro */
    if (l * lado < L - .15f) { if (f < a1 - .2f && f > a0 + .2f) { float frente = fabsf(a1 - f) + fabsf(a1 - ef), tras_ = fabsf(f - a0) + fabsf(ef - a0); tl = l * lado < -L ? l : l * lado > 0 && fabsf(l) > t->hl ? lado * (L + .2f) : -lado * (L + .1f); tf = l * lado > 0 && fabsf(l) > t->hl ? f : frente < tras_ ? a1 + .1f : a0 - .1f; } else { tl = lado * (L + .2f); tf = f > t->meio ? (f > a1 ? f : a1 + .1f) : f < a0 ? f : a0 - .1f; if (fabsf(l) > L + 2) { tf = f > t->meio ? a1 + .1f : a0 - .1f; } }
        dx = c->x + co * tl + s * tf - *x; dz = c->z - s * tl + co * tf - *z; d = sqrtf(dx * dx + dz * dz) + .01f; }
    float p = v * dt, q = atan2f(dx, dz) - *r, nx, nz, g; if (p > d) p = d; q = atan2f(sinf(q), cosf(q)); *r += q * (1 - expf(-12 * dt)); nx = *x + dx / d * p; nz = *z + dz / d * p; paredes(&nx, *y, &nz); g = chao(nx, nz, *y + .9f);
    if ((nx - *x) * (nx - *x) + (nz - *z) * (nz - *z) < p * p * .04f) *parado = 1; if (g > -1e8f && fabsf(g - *y) < 1) { *x = nx; *z = nz; *y += (g - *y) * .5f; } else *parado = 1; return 0;
}
int carroInteiro(int i) { return i >= 0 && i < NC && car[i].vivo && (BIKE(i) || mc[car[i].tipo].est == 2); }
void carroBanco2(int i, float *x, float *y, float *z) { Carro *c = &car[i]; Tipo *t = &tipos[c->tipo]; float s = sinf(c->rumo), co = cosf(c->rumo), a = -t->banco[0], b = (rearSeat(i) ? t->hinge[10] : t->banco[1]) - .18f; *x = c->x - co * a + s * b; *z = c->z + s * a + co * b; *y = c->y + (rearSeat(i) ? t->hinge[11] : t->banco[2]) - t->solo - 1.08f; }
/* o ponto da rua do lado do carona e o banco dele */
void carroEntrada2(int i, float *x, float *z, float *y, float *r, float *alto) { Carro *c = &car[i]; Tipo *t = &tipos[c->tipo]; float s = sinf(c->rumo), co = cosf(c->rumo), a = -t->banco[0] + .80f, b = (rearSeat(i) ? t->hinge[10] : t->banco[1]) - .73f; *x = c->x - co * a + s * b; *z = c->z + s * a + co * b; *y = c->y; *r = c->rumo; *alto = t->banco[2] - t->solo - .61f; }
/* viatura parada perto do jogador: abre a porta e devolve onde o policial desce (k par: motorista; impar: carona) */
int viaturaDesce(int *lugar) { /* devolve o carro; lugar: 1 volante, 2 carona */
    int i; for (i = 0; i < NT; i++) { Carro *c = &car[i]; if (!c->vivo || !c->caca || i == dirigindo || c->funda != 0 || (c->fora & 3) == 3 || (c->x - px) * (c->x - px) + (c->z - pz) * (c->z - pz) > 34 * 34 || c->vx * c->vx + c->vz * c->vz > 1.2f) continue;
        *lugar = c->fora & 1 ? 2 : 1; c->fora |= *lugar; if (*lugar == 1) c->aberta = 1; return i; }
    return -1;
}
/* o policial morreu ou voltou: 1 ainda e a viatura dele. volta: senta de novo; morto ao volante: o carro fica parado na rua, sem ninguem dentro */
int viaturaDele(int i, int lugar) { return i >= 0 && i < NC && car[i].vivo && FORCA(car[i].tipo) && (car[i].fora & lugar) && i != dirigindo; }
void viaturaVolta(int i, int lugar) { if (viaturaDele(i, lugar)) { car[i].fora &= ~lugar; if (lugar == 1) car[i].aberta = 0; } }
void viaturaSemDono(int i, int lugar) { if (viaturaDele(i, lugar) && lugar == 1) { car[i].trafego = 0; car[i].caca = 0; car[i].vx = car[i].vz = 0; } }
int viaturaPerto(float *x, float *z) {
    int i;
    for (i = 0; i < NT; i++) if (car[i].vivo && car[i].caca && (car[i].x - px) * (car[i].x - px) + (car[i].z - pz) * (car[i].z - pz) < 32 * 32) { if (x) { *x = car[i].x; *z = car[i].z; } return 1; }
    return 0;
}
/* viatura (parada, no transito ou cacando) que ve o jogador */
int carroPolicial(float raio) { int i, visao(float, float, float); for (i = 0; i < NC; i++) if (car[i].vivo && FORCA(car[i].tipo) && i != dirigindo && (car[i].x - px) * (car[i].x - px) + (car[i].z - pz) * (car[i].z - pz) < raio * raio && visao(car[i].x, py, car[i].z)) return 1; return 0; }
int sireneMinha; /* L3 duas vezes na viatura: sirene e luzes do carro do jogador */
/* sirene da viatura mais perto em perseguicao: 0 a 1 pela distancia, pan pelo lado da camera */
float sireneForca(float *pan) {
    int i, m = -1; float md = 110 * 110;
    for (i = 0; i < NC; i++) { if (!car[i].vivo || !(car[i].caca || siren_[i])) continue; float dx = car[i].x - cx, dz = car[i].z - cz, d = dx * dx + dz * dz; if (d < md) { md = d; m = i; } }
    if (sireneMinha && dirigindo >= 0) { *pan = 0; return 1; }
    { int socorroSirene(float *, float *); float sx_, sz_; if (socorroSirene(&sx_, &sz_)) { float d_ = sqrtf((sx_ - cx) * (sx_ - cx) + (sz_ - cz) * (sz_ - cz)); if (d_ < 110) { *pan = d_ < 3 ? 0 : -((sx_ - cx) * cosf(yaw) - (sz_ - cz) * sinf(yaw)) / d_; d_ = 1 - d_ / 110; return d_ * d_; } } }
    if (m < 0) return 0;
    float d = sqrtf(md); *pan = d < 3 ? 0 : -((car[m].x - cx) * cosf(yaw) - (car[m].z - cz) * sinf(yaw)) / d; d = 1 - d / 110; return d * d;
}
/* altura da rua mais perto (os nos guardam a altura): separa a calcada de verdade de telhados e marquises */
static float ultimoRuaD2 = 1e9f;
static s32 ruaPerto[512]; static int ruaNp;
#ifdef PROVA
int provaR, provaRErro; static float alturaRuaN(float, float, float); static float alturaRuaV(float x, float z, float y, float *d2) { int i, m = -1; float md = 60 * 60; if (!nnos) return -1e9; for (i = 0; i < nnos; i++) { No *n = &nos[i]; if (!n->n) continue; float dx = n->x * .25f - x, dz = n->z * .25f - z, dy = (n->y / 16.0f - y) * .5f, d = dx * dx + dz * dz + dy * dy; if (d < md) { md = d; m = i; } } if (m >= 0) { float dx = nos[m].x * .25f - x, dz = nos[m].z * .25f - z; *d2 = dx * dx + dz * dz; } return m < 0 ? -1e9 : nos[m].y / 16.0f; }
float alturaRua(float x, float z, float y) { static int q_; float a, b = alturaRuaN(x, z, y), d = ultimoRuaD2; if (++q_ % 16) return b; a = alturaRuaV(x, z, y, &d); provaR++; if (memcmp(&a, &b, 4) || d != ultimoRuaD2) provaRErro++; return b; }
#define alturaRua alturaRuaN
#endif
float alturaRua(float x, float z, float y) {
    static float rx = 1e9, rz; int i, m = -1; float md = 60 * 60;
    if (!nnos) return -1e9;
    if ((x - rx) * (x - rx) + (z - rz) * (z - rz) > 60 * 60) {
        int deJogador = (x - px) * (x - px) + (z - pz) * (z - pz) < 55 * 55;
        if (!deJogador) { /* r82: longe do jogador, listas a parte: antes o carro distante e o jogador disputavam a mesma, e cada troca varria todos os nos da cidade */
            static struct { float x, z; int n; u32 vez; s32 l[160]; } fr[4]; static u32 vez_; int k = -1, q; vez_++; for (q = 0; q < 4; q++) if (fr[q].vez && (x - fr[q].x) * (x - fr[q].x) + (z - fr[q].z) * (z - fr[q].z) <= 30 * 30) { k = q; break; }
            if (k < 0) { for (k = 0, q = 1; q < 4; q++) if (fr[q].vez < fr[k].vez) k = q; fr[k].x = x; fr[k].z = z; fr[k].n = 0; int X_ = (int)(x * 4), Z_ = (int)(z * 4); for (i = 0; i < nnos; i++) { int dx = nos[i].x - X_, dz = nos[i].z - Z_; if (dx > 366 || dx < -366 || dz > 366 || dz < -366 || !nos[i].n || dx * dx + dz * dz > 366 * 366) continue; if (fr[k].n >= 160) { fr[k].n = -1; break; } fr[k].l[fr[k].n++] = i; } } /* 91 m: 30 de folga + os 60 da busca */
            fr[k].vez = vez_; if (fr[k].n >= 0) { for (i = 0; i < fr[k].n; i++) { No *n = &nos[fr[k].l[i]]; float dx = n->x * .25f - x, dz = n->z * .25f - z, dy = (n->y / 16.0f - y) * .5f, d = dx * dx + dz * dz + dy * dy; if (d < md) { md = d; m = fr[k].l[i]; } }
                if (m >= 0) { float dx = nos[m].x * .25f - x, dz = nos[m].z * .25f - z; ultimoRuaD2 = dx * dx + dz * dz; } return m < 0 ? -1e9 : nos[m].y / 16.0f; } }
        rx = deJogador ? px : x; rz = deJogador ? pz : z; ruaNp = 0;
        for (i = 0; i < nnos && ruaNp < 512; i++) { float dx = nos[i].x * .25f - rx, dz = nos[i].z * .25f - rz; if (nos[i].n && dx * dx + dz * dz < 125 * 125) ruaPerto[ruaNp++] = i; }
    }
    for (i = 0; i < ruaNp; i++) { No *n = &nos[ruaPerto[i]]; float dx = n->x * .25f - x, dz = n->z * .25f - z, dy = (n->y / 16.0f - y) * .5f, d = dx * dx + dz * dz + dy * dy; if (d < md) { md = d; m = ruaPerto[i]; } }
    if (m >= 0) { float dx = nos[m].x * .25f - x, dz = nos[m].z * .25f - z; ultimoRuaD2 = dx * dx + dz * dz; }
    return m < 0 ? -1e9 : nos[m].y / 16.0f;
}
#undef alturaRua
/* altura da rua so se houver rua de verdade perto (no a menos de r metros na horizontal): fora da borda de uma ponte nao vale (o carro flutuava no ar) */
/* a pista do transito em volta do jogador, trecho a trecho: altura no meio do caminho entre dois nos (a do no mais perto dava degrau na ladeira), direcao e distancia ao eixo.
   E o chao provisorio do carro enquanto a colisao nao chega, e diz o que e falso: onde o transito passa nao existe parede atravessada */
static struct { float x, z, y, ux, uz, dy, l; } trecho[160]; static int ntrecho; static float trX = 1e9f, trZ;
static float pista(float x, float z, float y, float *lat, float *ux, float *uz) {
    int i, k, m = -1; float melhor = 1e9f, h = -1e9f; if (!nnos) return h;
    if ((px - trX) * (px - trX) + (pz - trZ) * (pz - trZ) > 12 * 12) { trX = px; trZ = pz; ntrecho = 0; alturaRua(px, pz, py);
        for (i = 0; i < ruaNp && ntrecho < 160; i++) { No *a = &nos[ruaPerto[i]]; for (k = 0; k < a->n && ntrecho < 160; k++) { int q = lig[a->ini + k], j; No *b = &nos[q]; float ax = a->x * .25f, az = a->z * .25f, ex = b->x * .25f - ax, ez = b->z * .25f - az, l = sqrtf(ex * ex + ez * ez), t, dx, dz;
            if (q < ruaPerto[i]) { for (j = 0; j < b->n && lig[b->ini + j] != ruaPerto[i]; j++); if (j < b->n) continue; } /* ida e volta contam uma vez */
            if (l < .5f) continue; ex /= l; ez /= l; t = (px - ax) * ex + (pz - az) * ez; t = t < 0 ? 0 : t > l ? l : t; dx = ax + ex * t - px; dz = az + ez * t - pz; if (dx * dx + dz * dz > 48 * 48) continue;
            trecho[ntrecho].x = ax; trecho[ntrecho].z = az; trecho[ntrecho].y = a->y / 16.0f; trecho[ntrecho].ux = ex; trecho[ntrecho].uz = ez; trecho[ntrecho].dy = (b->y - a->y) / 16.0f / l; trecho[ntrecho++].l = l; } } }
    for (i = 0; i < ntrecho; i++) { float ax = x - trecho[i].x, az = z - trecho[i].z, t = ax * trecho[i].ux + az * trecho[i].uz, w, d, g; t = t < 0 ? 0 : t > trecho[i].l ? trecho[i].l : t; ax -= trecho[i].ux * t; az -= trecho[i].uz * t; g = trecho[i].y + trecho[i].dy * t; d = ax * ax + az * az; w = d + (g - y) * (g - y) * 4; if (w < melhor) { melhor = w; m = i; h = g; *lat = d; } }
    if (m >= 0) { *lat = sqrtf(*lat); *ux = trecho[m].ux; *uz = trecho[m].uz; } return h; }
float alturaRuaPerto(float x, float z, float y, float r) { if ((x - px) * (x - px) + (z - pz) * (z - pz) < 32 * 32) { float l = 1e9f, a, b, g = pista(x, z, y, &l, &a, &b); return l < r ? g : -1e9f; } float h = alturaRua(x, z, y); return h > -1e8f && ultimoRuaD2 < r * r ? h : -1e9f; }
float tetoVel(void);
int semOrig; float semOrigD[4];
int paredeN; float paredeV, paredeX, paredeZ; int perdaN, perdaCausa; float perdaV0, perdaV1, perdaX, perdaZ, perdaTeto; /* registro: perda brusca de velocidade do jogador e a etapa que tirou */
static void perdaVe(Carro *c, float *va, int causa) { float v = sqrtf(c->vx * c->vx + c->vz * c->vz); if (*va > 6 && *va - v > 2.5f) { perdaN++; perdaCausa = causa; perdaV0 = *va; perdaV1 = v; perdaX = c->x; perdaZ = c->z; perdaTeto = tetoVel(); } *va = v; } /* registro: ultima batida do jogador numa parede */
static void assenta(Carro *c, float reserva); static int bateParede(Carro *c);
const char *carroPedeDiz(int t) { static char b[90]; sprintf(b, "tipo %d de %d: est %d tam %d KB, residentes %d de %d, lendo %d", t, nmal, mc[t].est, (int)(mc[t].tam >> 10), residentes(), MAXRES + vitMais, lendoM); return b; } /* teste */
int carroPedeForca(int t) { return carroPedeJa(t); }
static u8 guiado_[NC];
/* socorro: o carro nasce num no de rua distante, fora da vista, e segue o transito pela rota mais curta ate o chamado.
   A rota e a distancia de cada no vizinho ate o destino, calculada uma vez, quando o carro nasce */
static struct { int car, n, chegou; float x, z; u16 no[400], d[400]; } Rt[2] = {{-1}, {-1}};
static int rotaDe(int i) { return Rt[0].car == i ? 0 : Rt[1].car == i ? 1 : -1; }
static u16 rotaD(int q, int no) { int k; for (k = 0; k < Rt[q].n; k++) if (Rt[q].no[k] == no) return Rt[q].d[k]; return 65535; }
static int livre(float x, float z);
int longeN[8]; int carroVemDeLonge(int q, int tipo, float x, float z) { /* devolve o carro, ou -1 se ainda nao deu */
    static u8 feito[400]; int i, k, m = -1, a, alvo = -1; float md = 1e18f; if (tipo >= nmal || nPerto < 8 || !carroPede(tipo)) { longeN[tipo >= nmal ? 1 : nPerto < 8 ? 2 : 3]++; return -1; }
    Rt[q].car = -1; Rt[q].n = nPerto; Rt[q].x = x; Rt[q].z = z; Rt[q].chegou = 0; memcpy(Rt[q].no, nosPerto, nPerto * 2); memset(Rt[q].d, 255, sizeof Rt[q].d); memset(feito, 0, sizeof feito);
    for (k = 0; k < nPerto; k++) { float ax = nos[nosPerto[k]].x * .25f - x, az = nos[nosPerto[k]].z * .25f - z, ay = nos[nosPerto[k]].y / 16.0f - py, d = ax * ax + az * az + ay * ay * 9; if (d < md) { md = d; alvo = k; } }
    if (alvo < 0 || md > 60 * 60) { longeN[4]++; return -1; } Rt[q].d[alvo] = 0;
    for (;;) { u16 u = 65535; a = -1; for (k = 0; k < Rt[q].n; k++) if (!feito[k] && Rt[q].d[k] < u) { u = Rt[q].d[k]; a = k; } if (a < 0) break; feito[a] = 1; { No *b = &nos[Rt[q].no[a]]; for (i = 0; i < b->n; i++) { int w = lig[b->ini + i], j; float ex, ez; for (j = 0; j < Rt[q].n && Rt[q].no[j] != w; j++); if (j == Rt[q].n || feito[j]) continue; ex = (nos[w].x - b->x) * .25f; ez = (nos[w].z - b->z) * .25f; { int k4 = ligacao(w, Rt[q].no[a]), t = u + (int)(sqrtf(ex * ex + ez * ez) * (k4 >= 0 && !podeIr(w, k4) ? 14 : 4)) + 1; /* contramao so se a volta for bem maior */ if (t < Rt[q].d[j]) Rt[q].d[j] = t; } } } }
    md = 1e18f; for (k = 0; k < Rt[q].n; k++) { float ax = nos[Rt[q].no[k]].x * .25f, az = nos[Rt[q].no[k]].z * .25f, d2 = (ax - px) * (ax - px) + (az - pz) * (az - pz), f; if (Rt[q].d[k] == 65535 || d2 < 72 * 72 || d2 > 116 * 116 || !livre(ax, az)) continue; f = M[2][0] * ax + M[2][1] * cy + M[2][2] * az + M[2][3]; if (f > 0 && d2 < 100 * 100) continue; if (Rt[q].d[k] < md) { md = Rt[q].d[k]; m = k; } }
    if (m < 0) { longeN[5]++; return -1; } for (i = 0; i < NT; i++) if (!car[i].vivo) break; /* lugar livre no transito, ou o carro mais longe que ninguem ve */
    if (i == NT) { float mx = 40 * 40; int j; for (j = 0; j < NT; j++) { float ax = car[j].x - px, az = car[j].z - pz, d2 = ax * ax + az * az; if (j == dirigindo || !car[j].trafego || car[j].caca || rotaDe(j) >= 0 || (d2 < 90 * 90 && M[2][0] * car[j].x + M[2][1] * car[j].y + M[2][2] * car[j].z + M[2][3] > -3)) continue; if (d2 > mx) { mx = d2; i = j; } } if (i == NT) { longeN[6]++; return -1; } }
    { No *n0 = &nos[Rt[q].no[m]]; int j, w = -1; u16 u = 65535; float ax = n0->x * .25f, az = n0->z * .25f, bx, bz, l; for (j = 0; j < n0->n; j++) { u16 e = rotaD(q, lig[n0->ini + j]); if (e < u) { u = e; w = lig[n0->ini + j]; } } if (w < 0) { longeN[7]++; return -1; } bx = nos[w].x * .25f - ax; bz = nos[w].z * .25f - az; l = sqrtf(bx * bx + bz * bz) + .01f; { float ds_ = desvio(Rt[q].no[m], w, i); novoCarro(&car[i], tipo, ax - bz / l * ds_, az + bx / l * ds_, n0->y / 16.0f, atan2f(bx, bz), 1); } car[i].de = Rt[q].no[m]; car[i].no = w; Rt[q].car = i; posto = 1; return i; } }
int carroChegou(int q) { return Rt[q].chegou; }
void carroRotaFim(int q) { int i = Rt[q].car; if (i >= 0 && car[i].vivo && i != dirigindo) { car[i].trafego = 1; guiado_[i] = 0; car[i].preso = 0; } Rt[q].car = -1; } /* servico feito: vira transito comum e vai embora */
/* ---- r83: o jogador fechou a rua? So conta parado de verdade, fora de sinal vermelho e sem fila de outros carros na frente dele. Uma vez por quadro */
int motoMontada(void); int buzinaTotal, contornos; static int fechou; /* 0 nao; 1 de carro; 2 de moto; 3 a pe */
static void jogadorFecha(void) { int m = motoMontada(), q; float v, r, x = px, y = py, z = pz; static float ax, az, parado; v = fabsf(px - ax) + fabsf(pz - az); ax = px; az = pz; parado = v < .05f ? parado + 1 : 0; fechou = 0; if (interior || parado < 20) return;
    if (dirigindo >= 0) { r = car[dirigindo].rumo; x = car[dirigindo].x; y = car[dirigindo].y; z = car[dirigindo].z; q = 1; } else if (m >= 0) { r = rumo; q = 2; } else { fechou = 3; return; }
    { float s = sinf(r), co = cosf(r); int k, eixo = fabsf(s) > fabsf(co); for (k = 0; k < nsems; k++) { Sem *g = &sems[k]; float dx = g->x * .25f - x, dz = g->z * .25f - z, f = dx * s + dz * co; if (g->eixo == eixo && f > 2 && f < 34 && fabsf(dx * co - dz * s) < 13 && fabsf(g->y / 16.0f - y) < 20 && semaforo(eixo) != 2) return; }
      for (k = 0; k < NC; k++) { Carro *c = &car[k]; float a, b, f; if (k == dirigindo || !c->vivo || !c->trafego || fabsf(c->y - y) > 2) continue; a = c->x - x; b = c->z - z; f = a * s + b * co; if (f > 0 && f < 9 && fabsf(a * co - b * s) < 1.6f && sinf(c->rumo) * s + cosf(c->rumo) * co > .3f) return; } } /* ele tambem esta na fila */
    fechou = q; }
/* contramao livre para contornar: ninguem vindo nem parado ao lado nos proximos 26 m */
static int faixaLivre(int i, float s, float co) { int j; const Carro *c = &car[i]; for (j = 0; j < NC; j++) { float a, b, f, l; if (j == i || !car[j].vivo || j == dirigindo || fabsf(car[j].y - c->y) > 3) continue; a = car[j].x - c->x; b = car[j].z - c->z; f = a * s + b * co; l = -(a * co - b * s); /* esquerda positiva */ if (f > -7 && f < 26 && l > 1.2f && l < 6) return 0; } return 1; }
static void reclama(Carro *c, int i, float dt) {
    float d2 = (c->x - px) * (c->x - px) + (c->z - pz) * (c->z - pz);
    if (c->buz > 0) c->buz -= dt;
    if (!c->culpa || c->caca) { c->irrita = 0; c->toques = 0; c->tBuz = 0; return; }
    if (c->irrita == 0) c->tBuz = 2.2f + (acaso() & 255) / 255.0f * 2.6f + (c->culpa > 1 ? 1.5f + (acaso() & 255) / 128.0f : 0); /* cada motorista tem a sua paciencia; os de tras demoram mais */
    c->irrita += dt; c->tBuz -= dt; if (c->tBuz > 0 || d2 > 42 * 42) return;
    { int k, n = 0; for (k = 0; k < NC; k++) n += k != i && car[k].vivo && car[k].buz > 0; if (n) { c->tBuz = .5f + (acaso() & 255) / 255.0f * 1.2f; return; } } /* um de cada vez */
    c->toques++; buzinaTotal++; if (c->toques % 3 == 2) { c->buz = .22f; c->tBuz = .42f; } /* toque duplo */ else { c->buz = c->irrita > 9 && (acaso() & 1) ? 1.3f : .3f + (acaso() & 255) / 255.0f * .4f; c->tBuz = 2.4f + (acaso() & 255) / 255.0f * 3.6f; } }
float carroBuzina(int i, float *tom) { static const float K_[5] = {1, .92f, 1.08f, .86f, 1.15f}; if (!car[i].vivo || car[i].buz <= 0 || i == dirigindo) return 0; *tom = comprido(car[i].tipo) ? .68f : K_[(car[i].tipo * 7 + i) % 5]; return car[i].buz; }
int carroCulpa(int i, float *q) { q[0] = car[i].irrita; q[1] = car[i].buz; q[2] = car[i].contorna; q[3] = car[i].toques; return car[i].vivo && car[i].trafego ? car[i].culpa : -1; } /* bancada */
static void transita(Carro *c, int i, float dt, int vez) { int rt = rotaDe(i);
    No *b = &nos[c->no], *a = &nos[c->de];
    float ax = a->x * .25f, az = a->z * .25f, bx = b->x * .25f, bz = b->z * .25f, ex = bx - ax, ez = bz - az, l = sqrtf(ex * ex + ez * ez); if (l < .1f) l = .1f;
    float ds_ = desvio(c->de, c->no, i), tx = bx - ez / l * ds_, tz = bz + ex / l * ds_, dx = tx - c->x, dz = tz - c->z, d = sqrtf(dx * dx + dz * dz);
    if (d < 4) {
        int k, m = -1; float melhor = -1e9f; if (rt >= 0 && rotaD(rt, c->no) == 0) { Rt[rt].chegou = 1; c->vx *= .8f; c->vz *= .8f; return; }
        for (k = 0; k < b->n; k++) {
            int q = lig[b->ini + k]; if (q == c->de && b->n > 1 && (!faixas || c->caca || rt >= 0)) continue;
            float qx = nos[q].x * .25f - bx, qz = nos[q].z * .25f - bz, ql = sqrtf(qx * qx + qz * qz); if (ql < .1f) continue;
            float nota = rt >= 0 ? -(float)rotaD(rt, q) : c->caca ? (qx * (buscaX - bx) + qz * (buscaZ - bz)) / ql : (qx * ex + qz * ez) / (ql * l) + (acaso() & 255) / 200.0f;
            if (rt < 0) nota += c->caca ? (podeIr(c->no, k) ? 0 : -1.2f) : notaRua(c->no, k) - (q == c->de ? 10 : 0); /* o retorno so se nao houver outra saida */ if (nota > melhor) { melhor = nota; m = q; }
        }
        if (m < 0) { c->vivo = 0; return; }
        if (c->caca) melhor = 0;
        c->de = c->no; c->no = m; return;
    }
    float jx = px - c->x, jz = pz - c->z, jd = sqrtf(jx * jx + jz * jz);
    if (c->caca && buscaVisto && jd < 28) { dx = jx; dz = jz; }
    if (c->contorna > 0) { float u = ((c->x - ax) * ex + (c->z - az) * ez) / l + 6; if (u > l) u = l; c->contorna -= dt; dx = ax + ex / l * u - ez / l * (ds_ - 3.8f) - c->x; dz = az + ez / l * u + ex / l * (ds_ - 3.8f) - c->z; } /* mira 6 m a frente, na contramao, e depois volta para a mao dele */
    float alvo = atan2f(dx, dz), dif = atan2f(sinf(alvo - c->rumo), cosf(alvo - c->rumo)), teto = 1.9f * dt;
    float s = sinf(c->rumo), co = cosf(c->rumo), v = (c->contorna > 0 ? 4.5f : 8.5f) / (1 + fabsf(dif) * (c->contorna > 0 ? .8f : 1.6f)); int culpa = 0;
    float ox = px - c->x, oz = pz - c->z, af = ox * s + oz * co; int j;
    if (dirigindo < 0 && af > 0 && af < 8 && fabsf(ox * co - oz * s) < 1.8f && fabsf(c->y - py) < 3) { v = 0; culpa = fechou > 1; }
    if (c->contorna <= 0 && c->preso < 4 && motoNaFrente(c->x, c->y, c->z, s, co, 8)) v = 0; /* r76: nao passa por cima de moto */
    if (i == carroSegura || c->bloq > 0) v = 0; int sinal = !c->caca && rt < 0 && sinalFechado(c, s, co);
    if (c->caca) v = jd < 9 || (dirigindo < 0 && buscaVisto && jd < 21 && af > -4) ? 0 : v * 1.6f; /* jogador a pe: para a uns 20 m e os policiais descem */
    if (rt >= 0) { float ax_ = Rt[rt].x - c->x, az_ = Rt[rt].z - c->z, d_ = sqrtf(ax_ * ax_ + az_ * az_); v *= 1.6f; if (d_ < 26 && v > 7) v = 7; if (d_ < 11) { v = 0; Rt[rt].chegou = 1; } if (c->preso > 1.2f && c->preso < 4) c->preso = 4; /* sirene: passa pelos parados sem esperar muito */ }
    /* preso atras de outro carro por muito tempo (nó de cruzamento): passa devagar */
    if (c->preso < 4) {
        for (j = 0; j < NC && v > 0; j++) if (j != i && car[j].vivo && s * sinf(car[j].rumo) + co * cosf(car[j].rumo) > -.3f) { ox = car[j].x - c->x; oz = car[j].z - c->z; float f = ox * s + oz * co; if (f > 0 && f < 7.5f + (tipos[car[j].tipo].hc > 3 ? tipos[car[j].tipo].hc - 2.4f : 0) && fabsf(ox * co - oz * s) < (c->contorna > 0 ? 1.2f : 1.5f)) { v = 0; if (j == dirigindo ? fechou == 1 : 0) culpa = 1; else if (car[j].culpa) culpa = 2; } }
        if (dirigindo >= 0 && fechou == 1 && !culpa && c->contorna <= 0) { Carro *g = &car[dirigindo]; float s2 = sinf(g->rumo), c2 = cosf(g->rumo), hf = fabsf(s * s2 + co * c2) * tipos[g->tipo].hc + fabsf(s * c2 - co * s2) * tipos[g->tipo].hl, hl = fabsf(s * c2 - co * s2) * tipos[g->tipo].hc + fabsf(s * s2 + co * c2) * tipos[g->tipo].hl; ox = g->x - c->x; oz = g->z - c->z; { float f = ox * s + oz * co; if (f > 0 && f < tipos[c->tipo].hc + hf + 2.6f && fabsf(ox * co - oz * s) < hl + tipos[c->tipo].hl * .8f && fabsf(g->y - c->y) < 2) { v = 0; culpa = 1; } } } /* atravessado ou de frente */
    } else v *= .5f;
    if (sinal || !fechou) culpa = 0; /* !fechou: num cruzamento dois carros passavam a culpa um ao outro para sempre, e a fila nunca mais andava */ c->culpa = c->contorna > 0 ? 0 : culpa; reclama(c, i, dt);
    if (culpa && c->esperou < 30) { c->esperou += dt; c->preso = 0; /* nao atravessa o jogador: espera, reclama e depois contorna */ if (c->irrita > 8 + i % 5 && culpa == 1 && rt < 0 && ((vez + i) & 15) == 0 && faixaLivre(i, s, co)) { c->contorna = 5; c->irrita = 0; contornos++; } }
    if (sinal) { v = 0; carrosParados++; c->preso = 0; }
    else if (v == 0 || c->preso >= 4) { /* meio minuto preso: sai devagar, como na r82 */ c->preso += dt; if (c->preso > 7) c->preso = 0; }
    else c->preso = 0;
    if (!culpa && v > 0 && c->preso < 4) c->esperou = 0;
    if (c->flat && v > 4.5f) v = 4.5f; if (c->dano > .7f) v *= c->dano > .97f ? 0 : 1 - (c->dano - .7f) * 1.6f; /* r88: a burst tyre or a hurt engine slows the traffic too */
    float atual = c->vx * s + c->vz * co; v = atual + (v - atual) * (1 - expf(-(v < atual ? 6 : 2) * dt));
    if (v > (c->contorna > 0 ? .05f : .3f)) c->rumo += dif > teto ? teto : dif < -teto ? -teto : dif;
    c->ester = dif * .6f; if (c->ester > .5f) c->ester = .5f; if (c->ester < -.5f) c->ester = -.5f;
    c->vx = sinf(c->rumo) * v; c->vz = cosf(c->rumo) * v; c->x += c->vx * dt; c->z += c->vz * dt;
    /* perto do jogador o transito tambem respeita poste, muro e guia; quem ficar entalado passa, ou some se ninguem ve */
    if (c->tranca < 0) c->tranca += dt;
    else if (jd < 45 && ((vez + i) & 1)) {
        float dano_ = c->dano, gx = c->giro; int na_ = c->namassa; if (bateParede(c)) { c->tranca += dt * 2; c->giro = gx; c->dano = dano_; c->namassa = na_; } else if (c->tranca > 0) c->tranca -= dt;
        if (c->tranca > 2.5f) { c->tranca = -2; if (jd > 25 && !mCar[i] && M[2][0] * c->x + M[2][1] * c->y + M[2][2] * c->z + M[2][3] < 0) c->vivo = 0; }
    }
    if ((vez + i) % 2 == 0) assenta(c, a->y / 16.0f + (b->y - a->y) / 16.0f * (1 - (d / l > 1 ? 1 : d / l)));
}
/* som com distancia: o que acontece longe nao toca como se fosse ao lado */
void somEm(const char *n, int vol, float x, float z) { float a = x - px, b = z - pz, d = sqrtf(a * a + b * b); if (d < 42 && !interior) som(n, (int)(vol * (1 - d / 42) * (1 - d / 42))); }
/* r84: a ficha de cada carro (handling.dat da copia do jogador, tools/vehicle_specs.py). Sem o arquivo valem as estimativas da r83 */
static float *fichas_; static int fichaN[3];
const float *ficha(int t) { return fichas_ && t >= 0 && t < fichaN[0] ? fichas_ + t * fichaN[2] : 0; } const float *fichaVeic(int i) { return fichas_ && i >= 0 && i < fichaN[1] ? fichas_ + (fichaN[0] + i) * fichaN[2] : 0; }
static void fichasLe(void) { u32 *d = leTudo("FICHAS.DAT"); if (!d || memcmp(d, "FICH", 4) || d[3] < 28) { if (d) free(d); return; } fichaN[0] = d[1]; fichaN[1] = d[2]; fichaN[2] = d[3]; fichas_ = (float *)(d + 4); }
static void medidasCarro(int t, float ad, CarroFis *f, float *massa); static void desempenho(int t, float *vm, float *ac, float *ad);
float carroMassa(int t) { const float *f = ficha(t); float m; if (f) return f[0] * .001f; medidasCarro(t, 1, 0, &m); return m; } /* toneladas */
/* r85: volante mais leve. O analogico responde mais no comeco do curso e as rodas chegam mais depressa ao angulo pedido; peso, pneus e angulo maximo continuam os do carro */
static inline float volanteCurva(float lx) { return lx * (.74f + .26f * fabsf(lx)); }
static inline float volanteRapido(float lx, float contra, float v) { return fabsf(lx) < .1f ? 11.5f : contra < 0 ? 15 : 13.5f / (1 + v * .018f); }
static Chassi CHA[NTIPO + NBK]; static int NRIG_ = 3; /* corpos rigidos alem do carro do jogador */
static void altos(int t, float *hC, float *hT) { *hC = .92f; *hT = 1.38f; switch (t) { case T_INFERNUS: case T_TURISMO: case T_SUPERGT: case T_COMET: case T_BANSHEE: case T_COQUETTE: case T_FELTZER: *hC = .80f; *hT = 1.18f; break; case T_CAVALCADE: case T_PATRIOT: case T_LANDSTALKER: case T_HUNTLEY: case T_REBLA: case T_RANCHER: case T_BOBCAT: case T_HABANERO: *hC = 1.12f; *hT = 1.78f; break;
        case T_PONY: case T_BURRITO: case T_SPEEDO: case T_AMBUL: case T_NOOSE: case T_POLPATRIOT: case T_MOONBEAM: case T_MINIVAN: case T_ROMERO: *hC = 1.15f; *hT = 1.95f; break; case T_MULE: case T_STEED: case T_BOXVILLE: case T_BENSON: case T_YANKEE: case T_STOCKADE: case T_MRTASTY: case T_BLINDADO: case T_BLINDPOL: *hC = 1.5f; *hT = 2.7f; break; case T_BOMBEIRO: case T_BIFF: case T_PACKER: case T_PHANTOM: case T_FLATBED: case T_TRASH: case T_BUS: *hC = 2.6f; *hT = 2.9f; break; } }
static Chassi *chassi(int t) {
    Chassi *q = &CHA[t]; const Tipo *k = &tipos[t]; const float *f = ficha(t); CarroFis g; float m, vm, ac, ad, bf = 0, br = 0, tw = 0, s0; int r; desempenho(t, &vm, &ac, &ad); medidasCarro(t, ad, &g, &m); memset(q, 0, sizeof *q);
    for (r = 0; r < 4; r++) { q->ra[r] = k->roda[r][0]; q->rb[r] = k->roda[r][1]; tw += fabsf(q->ra[r]) * .25f; if (r & 1) br += q->rb[r] * .5f; else bf += q->rb[r] * .5f; } if (bf - br < 1.6f || bf - br > 9 || tw < .4f) { for (r = 0; r < 4; r++) { q->ra[r] = r < 2 ? -.75f : .75f; q->rb[r] = r & 1 ? -1.35f : 1.35f; } bf = 1.35f; br = -1.35f; tw = .75f; }
    q->L = bf - br; q->cb = (bf + br) * .5f; q->h = g.h; q->a0 = k->meio - k->hc; q->a1 = k->meio + k->hc; q->l = k->hl; altos(t, &q->hC, &q->hT);
    if (f) { float mu = f[15] * .92f, c = f[4]; q->mu = mu; q->cai = f[16] / f[15]; q->Bf = q->Br = 1.654f / (f[17] * PI / 180 * .62f); q->gf = 2 * f[19]; q->gr = 2 * (1 - f[19]) * 1.07f; q->trac = f[6]; q->freioF = f[12]; q->ester = f[14] * PI / 180; q->h = -k->solo + f[5]; if (c > .12f * q->L) c = .12f * q->L; if (c < -.12f * q->L) c = -.12f * q->L; q->cb += c; s0 = .15f / f[20]; q->sobe = f[23]; q->desce = -f[24]; q->cC = .22f + .16f * f[21]; q->cV = .30f + .20f * f[22]; q->arr = f[1] * .0001f; }
    else { q->mu = 1.10f * ad; q->cai = .8f; q->Bf = 10.5f; q->Br = 11; q->gf = 1; q->gr = 1.1f; q->trac = g.trac; q->freioF = .65f; q->ester = .62f; s0 = .1f; q->sobe = .13f; q->desce = .16f; q->cC = .36f; q->cV = .48f; q->arr = .0006f; }
    if (q->ester > .66f) q->ester = .66f; if (s0 < .055f) s0 = .055f; if (s0 > .13f) s0 = .13f; if (q->sobe < .08f) q->sobe = .08f; if (q->sobe > .17f) q->sobe = .17f; if (q->desce < .08f) q->desce = .08f; if (q->desce > .22f) q->desce = .22f; q->k = 9.81f / s0; { float w = 2 * sqrtf(q->k); q->cC *= w; q->cV *= w; }
    if (q->h < .34f) q->h = .34f; if (q->h > 1.35f) q->h = 1.35f; if (q->h > .80f * tw / q->mu) q->h = .80f * tw / q->mu; /* so no plano ninguem capota na curva: precisa de guia, rampa, barranco ou batida */
    q->ig = .27f * q->L * q->L; q->ip = .25f * q->L * q->L + .1f; q->ir = .40f * (q->l * q->l + .30f + q->h * q->h * .3f); q->rola = .012f; return q; }
static void corpoSai(Carro *c) { Chassi *q = &CHA[c->tipo]; const float *R = c->cp.R; float s, co, sa = R[4], d; if (R[1] * R[1] + R[7] * R[7] > .03f) { d = atan2f(R[1], R[7]) - c->rumo; c->rumo += atan2f(sinf(d), cosf(d)); } if (sa > 1) sa = 1; if (sa < -1) sa = -1; c->arfa = asinf(sa); s = sinf(c->rumo); co = cosf(c->rumo);
    c->x = c->cp.p[0] - s * q->cb; c->z = c->cp.p[2] - co * q->cb; c->y = c->cp.p[1] - q->h - sa * q->cb; c->vx = c->cp.v[0]; c->vz = c->cp.v[2]; c->giro = c->cp.w[1]; c->vy = c->cp.v[1]; c->ox = c->x; c->oy = c->y; c->oz = c->z; c->orumo = c->rumo; }
static void corpoEntra(Carro *c) { Chassi *q = &CHA[c->tipo]; float s, co, d = c->rumo - c->orumo; if (d != 0) corpoGira(&c->cp, d); s = sinf(c->rumo); co = cosf(c->rumo); c->cp.p[0] = c->x + s * q->cb; c->cp.p[2] = c->z + co * q->cb; c->cp.p[1] += c->y - c->oy; c->cp.v[0] = c->vx; c->cp.v[2] = c->vz; c->cp.w[1] = c->giro; }
static void corpoComeca(Carro *c) { Chassi *q = chassi(c->tipo); corpoPoe(&c->cp, q, c->x, c->y, c->z, c->rumo, c->arfa); c->cp.v[1] = c->noAr ? c->vy : 0; c->rig = 1; c->balR = c->balP = c->balRv = c->balPv = c->susp = c->suspV = 0; c->ox = c->x; c->oy = c->y; c->oz = c->z; c->orumo = c->rumo; }
static int corposSoltos(void) { int i, n = 0; for (i = 0; i < NC; i++) n += car[i].vivo && car[i].rig == 1 && i != dirigindo; return n; } int carrosRigidos(void) { return corposSoltos(); }
static int semCorpo; /* bancada: 1 = so o carro do jogador */
static int corpoTenta(Carro *c) { float a = c->x - px, b = c->z - pz; if (c->rig == 1) return 1; if (c->rig == 2) { c->rig = 1; c->cp.parado = 0; return 1; } if (semCorpo || interior || guiado_[c - car] || c->funda != 0 || a * a + b * b > 70 * 70 || corposSoltos() >= NRIG_) return 0; corpoComeca(c); return 1; }
static int provis; /* o carro do jogador anda na altura provisoria da rua */ static int planoLiso; /* bancada: chao sem fim na altura 0 */
/* o chao de cada roda: uma leitura por roda e por quadro, com a inclinacao do conjunto para o que anda dentro do quadro. O mapa convertido tem furos e degraus falsos: roda sem chao usa o plano das outras */
static void corpoChao(Carro *c, float dt) {
    Chassi *q = &CHA[c->tipo]; Corpo *p = &c->cp; const float *R = p->R; int r, n = 0, ok[4]; float y[4], g[4], X[4], Z[4], s = 0, k = 1 - expf(-38 * dt), dx = p->v[0] * dt, dz = p->v[2] * dt, sobe_ = (p->gs[0] * dx + p->gs[1] * dz); const int solto = p->ar > .05f || p->parado < 0;
    if (planoLiso) { for (r = 0; r < 4; r++) p->g[r] = 0; p->gs[0] = p->gs[1] = 0; p->medido = R[5] < .93f || p->ar > .05f; for (r = 0; r < 8; r++) p->gc[r] = 0; return; }
    for (r = 0; r < 4; r++) { float a = q->ra[r], b = q->rb[r] - q->cb; X[r] = p->p[0] + R[0] * a + R[1] * b - R[2] * q->h; y[r] = p->p[1] + R[3] * a + R[4] * b - R[5] * q->h; Z[r] = p->p[2] + R[6] * a + R[7] * b - R[8] * q->h; g[r] = chaoPasso(X[r], Z[r], y[r] + (R[5] < .3f ? 1.6f : .6f)); ok[r] = g[r] > -1e8f && (g[r] - y[r] < .44f || R[5] < .3f); if (ok[r]) { n++; s += g[r] - (p->g[r] + sobe_); } }
    if (!n) { int k_ = chunkEm((int)floorf(c->x / T), (int)floorf(-c->z / T)); float h = -1e9f; int aguaPiso(float, float, float); const int agua_ = aguaPiso(c->x, c->z, c->y); if (k_ >= 0 && colEst[k_] != 2) { h = alturaRuaPerto(c->x, c->z, c->y + 1, 10); provis = c == &car[dirigindo < 0 ? 0 : dirigindo]; } else if (provis && !solto) { /* o chao de verdade chegou mais alto que o provisorio: sobe para ele em vez de seguir por baixo */ float a_ = chaoPasso(c->x, c->z, c->y + 2.6f); provis = 0; if (a_ > c->y) { p->p[1] += a_ - c->y; for (r = 0; r < 4; r++) p->g[r] = a_; return; } } for (r = 0; r < 4; r++) { if (h > -1e8f && fabsf(h - c->y) < 3) p->g[r] += (h - p->g[r]) * .15f; else if (solto || agua_) p->g[r] = -1e9f; } /* chao que ainda vem do disco: segue a rua; furo: segura a altura que tinha */ }
    else { s /= n; for (r = 0; r < 4; r++) { float a = p->g[r] < -1e8f ? (ok[r] ? g[r] : y[r]) : p->g[r] + sobe_, b = ok[r] ? g[r] : a + s, d = b - a; if (d > .06f && !solto) { const float S_[3] = {-R[0], -R[3], -R[6]}; if (fabsf(p->v[0] * S_[0] + p->v[2] * S_[2]) > 3.5f) p->trava = .10f; } p->g[r] = solto || d < -.16f ? b : a + d * k; } }
    if (p->g[0] > -1e8f && p->g[1] > -1e8f && p->g[2] > -1e8f && p->g[3] > -1e8f) { float sf = ((p->g[0] + p->g[2]) - (p->g[1] + p->g[3])) * .5f / q->L, ss = 0, sh = sinf(c->rumo), co = cosf(c->rumo), tw = 0; for (r = 0; r < 4; r++) { ss += q->ra[r] > 0 ? p->g[r] : -p->g[r]; tw += fabsf(q->ra[r]); } ss /= tw; if (sf > .7f) sf = .7f; if (sf < -.7f) sf = -.7f; if (ss > .6f) ss = .6f; if (ss < -.6f) ss = -.6f; if (fabsf(R[5]) < .3f) sf = ss = 0; p->gs[0] = sh * sf - co * ss; p->gs[1] = co * sf + sh * ss; }
    p->medido = R[5] < .93f || p->ar > .05f || p->bate; if (p->medido) for (r = 0; r < 8; r++) { const float a = (r & 1 ? 1 : -1) * (r < 4 ? q->l : q->l * .78f), b = (r < 4 ? (r & 2 ? q->a1 - .1f : q->a0 + .1f) : (r & 2 ? q->a0 + (q->a1 - q->a0) * .60f : q->a0 + (q->a1 - q->a0) * .22f)) - q->cb, e = (r < 4 ? .24f : q->hT) - q->h; float yy = p->p[1] + R[3] * a + R[4] * b + R[5] * e, h; h = chaoPasso(p->p[0] + R[0] * a + R[1] * b + R[2] * e + dx, p->p[2] + R[6] * a + R[7] * b + R[8] * e + dz, yy + .55f); if (h < -1e8f && n) h = p->g[r & 3] > -1e8f && p->ar < .3f ? p->g[r & 3] : -1e9f; p->gc[r] = h; }
}
static float batidaForte; /* bancada */ static void amassa(Carro *c, float forca, float wx, float wz); static int bateParede(Carro *c); static inline float pt3(const float *a) { return a[0] * a[0] + a[1] * a[1] + a[2] * a[2]; }
static float corta_(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
u32 corpoCusto; static void corpoAnda_(Carro *, const Pedais *, float); static void bodyMark(Carro *c, float vn, float vt, float a, float b, int carro), partsStep(Carro *c, float dt), partsCrash(Carro *c, float force, float a, float b), windowBreak(Carro *c, int w), partsDraw(void), bodyDraw(Carro *c), glassDraw(Carro *c); void partsDebrisStep(float dt), partsBlast(int i); static void corpoAnda(Carro *c, const Pedais *d, float dt) { u32 a = ciclos(); { extern float corpoPassoMax; static int q_ = -1; static u32 base; if (q_ != quadroN) { q_ = quadroN; base = corpoCusto; } corpoPassoMax = corpoCusto - base > 200000 && c != &car[dirigindo >= 0 ? dirigindo : 0] ? .0112f : .0072f; } c->cp.flat = c->flat; corpoAnda_(c, d, dt); corpoCusto += ciclos() - a; }
static void corpoAnda_(Carro *c, const Pedais *d, float dt) { /* um quadro do corpo, com pouso e lataria no chao */
    Corpo *p = &c->cp; Chassi *q = &CHA[c->tipo]; int r; float ar0 = p->ar, meu = dirigindo >= 0 && c == &car[dirigindo]; if (dt <= 0) return; corpoEntra(c); corpoChao(c, dt); { float vy0 = p->v[1]; corpoPasso(q, p, d, dt); corpoSai(c); for (r = 0; r < 4; r++) c->roA[r] = p->comp[r]; c->noAr = p->ar > .06f; if (c->noAr) c->vyA = p->v[1]; if (c->pouso > 0) c->pouso -= dt;
        if (!c->noAr && ar0 > .10f) { float v_ = -(vy0 < c->vyA ? vy0 : c->vyA), lim_ = p->R[5] < .85f ? 7 : 12; c->pouso = .6f; if (v_ > 3) somEm("batida", v_ > 12 ? 80 : (int)(v_ * 5), c->x, c->z); if (meu && v_ > 7) tremor = .05f; if (v_ > lim_) { c->dano += (v_ - lim_) * .03f; if (c->dano > 1) c->dano = 1; } if (meu && v_ > 15) { vida -= (int)((v_ - 15) * 5); if (vida < 1) vida = 1; } } }
    if (p->forte > 2.2f) { static u32 ult_; if (p->forte > batidaForte) batidaForte = p->forte; if (quadroN - ult_ > 8) { amassa(c, p->forte > 9 ? 9 : p->forte + 1.5f, p->fx, p->fz); ult_ = quadroN; } }
    if (p->bate && c->vx * c->vx + c->vz * c->vz > 9) { static u32 qf; if (quadroN - qf > 6) { qf = quadroN; { void fumacaPoe(float, float, float); fumacaPoe(p->fx != 0 ? p->fx : c->x, c->y + .1f, p->fz != 0 ? p->fz : c->z); } } } /* raspando no asfalto */
    { float e = c->vx * c->vx + c->vz * c->vz + p->v[1] * p->v[1] + .5f * pt3(p->w); if (e < .05f && !c->noAr) p->parado += dt; else p->parado = 0; } }
static void corpoSolto(Carro *c, float dt) { /* carro sem motorista: roda travada pela metade, ate parar. De pe, volta a ser um carro parado comum; tombado, fica onde e como parou */
    Pedais d = {c->ester, 0, 4.5f, 9, 0, 0}; if (c->rig == 2) { if (c->vx * c->vx + c->vz * c->vz < .3f && fabsf(c->giro) < .2f && c->x == c->ox && c->z == c->oz) { c->vx = c->vz = c->giro = 0; return; } c->rig = 1; c->cp.parado = 0; } corpoAnda(c, &d, dt); bateParede(c); if (c->y < -60) { c->vivo = 0; return; }
    if (c->cp.parado > .8f) { c->vx = c->vz = c->giro = 0; c->noAr = 0; c->vy = 0; if (c->cp.R[5] > .93f) c->rig = 0; else c->rig = 2; c->ox = c->x; c->oz = c->z; c->oy = c->y; c->orumo = c->rumo; } }
static int peMatriz(const Carro *c, float *L) { /* carroceria de quem tem corpo: a matriz inteira, malha -> mundo */ const Chassi *q = &CHA[c->tipo]; const float *R = c->cp.R; int k; float e = tipos[c->tipo].solo + q->h; if (!c->rig) return 0; for (k = 0; k < 3; k++) { L[k * 4] = R[k * 3]; L[k * 4 + 1] = R[k * 3 + 1]; L[k * 4 + 2] = R[k * 3 + 2]; L[k * 4 + 3] = c->cp.p[k] - R[k * 3 + 1] * q->cb - R[k * 3 + 2] * e; } L[3] += c->x - c->ox; L[7] += c->y - c->oy; L[11] += c->z - c->oz; return 1; }
int carroTombado(int i) { return i >= 0 && i < NC && car[i].vivo && car[i].rig && car[i].cp.R[5] < .45f; }
/* para ragdoll.c: posicao no chao, velocidade, giro, eixos (linhas do mundo), tras e frente, meia largura, alturas do capo, teto e porta-malas */
int carroCorpo(int i, float *o) { const Carro *c = &car[i]; const Tipo *t; float hC, hT; int k; if (i < 0 || i >= NC || !c->vivo || !nmal || !posto) return 0; t = &tipos[c->tipo]; o[0] = c->x; o[1] = c->y; o[2] = c->z; o[3] = c->vx; o[4] = c->noAr ? c->vy : 0; o[5] = c->vz; o[6] = c->giro;
    if (c->rig) { const Chassi *q = &CHA[c->tipo]; memcpy(o + 7, c->cp.R, 36); for (k = 0; k < 3; k++) o[k] = c->cp.p[k] - c->cp.R[k * 3 + 1] * q->cb - c->cp.R[k * 3 + 2] * q->h; } else { float s = sinf(c->rumo), co = cosf(c->rumo), sa = sinf(c->arfa), ca = cosf(c->arfa), R[9] = {-co, s * ca, -s * sa, 0, sa, ca, s, co * ca, -co * sa}; memcpy(o + 7, R, 36); }
    altos(c->tipo, &hC, &hT); o[16] = t->meio - t->hc; o[17] = t->meio + t->hc; o[18] = t->hl; o[19] = hC; o[20] = hT; o[21] = hT > 1.5f ? hT : hC + .04f; return 1; }
static void amassa(Carro *c, float forca, float wx, float wz) {
    if (forca < 3.5f) return;
    { int meu_ = dirigindo >= 0 && c == &car[dirigindo]; float dx_ = c->x - px, dz_ = c->z - pz; if (forca > 6 && (meu_ || dx_ * dx_ + dz_ * dz_ < 25 * 25)) somEm("batida", (int)(20 + forca * 2.5f > 70 ? 70 : 20 + forca * 2.5f), c->x, c->z); } /* so batida de verdade, mais baixa; a dos outros carros so de perto */
    if (forca > 5 && !(proof_[c - car] & 8)) { const float *f_ = ficha(c->tipo); c->dano += (forca - 5) * .018f * (f_ ? f_[27] : 1); } if (c->dano > 1) c->dano = 1; /* umas 4 batidas fortes ate pegar fogo (antes 2) */
    {   float s = sinf(c->rumo), co = cosf(c->rumo), dx = wx - c->x, dz = wz - c->z, a = -dx * co + dz * s, b = dx * s + dz * co, f = (forca - 2.5f) * .045f * (fichaN[2] >= 56 && ficha(c->tipo) ? ficha(c->tipo)[54] / .75f : 1); partsCrash(c, forca, a, b);
        if (forca > 4.5f) { const Tipo *t_ = &tipos[c->tipo]; int l_ = fabsf(a) < .5f ? 3 : a < 0 ? 1 : 2; l_ = b > t_->hc + t_->meio - .75f ? l_ : b < t_->meio - t_->hc + .75f ? l_ << 2 : 0; if (l_ & ~c->luz) { c->luz |= l_; c->falha = 1.3f; } } /* r77: bateu em cima do farol ou da lanterna: falha e apaga */
        { const Tipo *t_ = &tipos[c->tipo]; float A_ = t_->hl > .95f ? t_->hl : .95f, B0 = t_->meio - t_->hc, B1 = t_->meio + t_->hc; if (a > A_) a = A_; if (a < -A_) a = -A_; if (b > B1) b = B1; if (b < B0) b = B0; } /* r87: onibus e caminhao amassam na lata deles, nao na medida de um sedan */
        int k, m = -1;
        for (k = 0; k < c->namassa; k++) if ((c->am[k][0] - a) * (c->am[k][0] - a) + (c->am[k][1] - b) * (c->am[k][1] - b) < .5f) { m = k; break; }
        if (m < 0 && c->namassa < 5) { m = c->namassa++; c->am[m][0] = a; c->am[m][1] = b; c->am[m][2] = 0; }
        if (m < 0) { float d_ = 1e9f, e_; for (k = 0; k < c->namassa; k++) if ((e_ = (c->am[k][0] - a) * (c->am[k][0] - a) + (c->am[k][1] - b) * (c->am[k][1] - b)) < d_) { d_ = e_; m = k; } if (m >= 0) { c->am[m][0] += (a - c->am[m][0]) * .35f; c->am[m][1] += (b - c->am[m][1]) * .35f; } } /* r87: com os 5 amassados usados a batida nova era ignorada; agora aprofunda o mais perto */
        if (m >= 0) { c->am[m][2] += f; if (c->am[m][2] > .55f) c->am[m][2] = .55f; }
    }
    if (dirigindo >= 0 && c == &car[dirigindo]) {
        if (forca * .012f > tremor) tremor = forca * .012f;
        if (forca > 9) { vida -= (int)((forca - 9) * 1.6f); if (vida < 1) vida = 1; }
    }
}
/* r87: sai pelo para-brisa so quem perde de uma vez a velocidade de uma batida de frente muito forte. Conta o que o carro perdeu PARA A FRENTE (o giro do carro
   entrava na conta: encostar de lado rodando valia como muro a 60 km/h). Abaixo disso o motorista se machuca e fica no banco. dvx, dvz: o que a batida tirou da velocidade */
static int ejeta_; static float ejV[3]; static void talvezEjeta(const Carro *c, float dvx, float dvz) { float s = sinf(c->rumo), co = cosf(c->rumo), f = -(dvx * s + dvz * co), l = fabsf(dvx * co - dvz * s), v0 = c->vx * s + c->vz * co; if (f > 18.5f && v0 > 17 && l < f * .75f) { ejeta_ = 1; ejV[0] = c->vx; ejV[1] = f; ejV[2] = c->vz; } } /* chamar antes de tirar a velocidade */
 int carroEjeta(float *v) { int e = ejeta_; ejeta_ = 0; if (e) memcpy(v, ejV, 12); return e; } /* batida de frente forte o bastante para jogar o motorista pelo para-brisa */
static int bateParede_(Carro *c); static void corpoTomba(Carro *c, float jx, float jz, float alt) { const Chassi *q = &CHA[c->tipo]; const float *R = c->cp.R; float M[3] = {alt * jz, 0, -alt * jx}, a = (R[0] * M[0] + R[6] * M[2]) / q->ip, b = (R[1] * M[0] + R[7] * M[2]) / q->ir; int k; if (a > 2.2f) a = 2.2f; if (a < -2.2f) a = -2.2f; if (b > 4) b = 4; if (b < -4) b = -4; for (k = 0; k < 3; k += 2) c->cp.w[k] += R[k * 3] * a + R[k * 3 + 1] * b; c->cp.parado = 0; } /* pancada fora da altura do centro de massa: arfa e rola */
/* "sem chao" logo a frente quase nunca e beirada de verdade: e buraco na colisao convertida (entre os nos das ruas, onde a altura da rua nao alcanca)
   ou o carro ficou abaixo do chao que chegou atrasado do disco. Nesses casos o carro passa (e sobe para o chao); so segura onde nao ha chao nenhum
   na altura do carro nos proximos 6 m (cais, beira de viaduto) */
static int soBuraco(Carro *c) {
    float a = chao(c->x, c->z, c->y + 2.5f), v = sqrtf(c->vx * c->vx + c->vz * c->vz), ux, uz; int k;
    if (a > -1e8f && a > c->y - 1) { c->y = a; return 1; }
    if (v > .3f) { ux = c->vx / v; uz = c->vz / v; } else { ux = sinf(c->rumo); uz = cosf(c->rumo); }
    for (k = 1; k <= 12; k++) { float d = k < 5 ? k * 1.5f : 6 + (k - 4) * 2.5f, g = chaoPasso(c->x + ux * d, c->z + uz * d, c->y + 1.2f); if (g > c->y - 1.5f) return 1; } /* r86: 26 m (eram 6): furo largo da colisao no meio da rua segurava o carro como parede */
    return 0;
}
/* cada roda procura o proprio chao: guia, buraco e lombada aparecem numa roda de cada vez */
void crimeBatida(void);
static u8 toqueRoda[2]; static void rodasNoChao(Carro *c, float dt) { int nf = 0, nt = 0;
    const Tipo *t = &tipos[c->tipo]; float sh = sinf(c->rumo), co = cosf(c->rumo), sa = sinf(c->arfa), ca = cosf(c->arfa), k = 1 - expf(-22 * dt); int r;
    for (r = 0; r < 4; r++) { float a = t->roda[r][0], b = t->roda[r][1], y = c->y + sa * b, h = c->noAr ? -1e9f : chaoPasso(c->x - co * a + sh * ca * b, c->z + sh * a + co * ca * b, y + .6f), d = h - y;
        if (h > -1e8f && d < -.24f && d > -1.5f) { if (b > 0) nf++; else nt++; } /* essa roda ficou no ar */ if (h < -1e8f || fabsf(d) > .4f) d = 0; if (d > .12f) d = .12f; if (d < -.10f) d = -.10f; c->roA[r] += (d - c->roA[r]) * k; } if (dirigindo >= 0 && c == &car[dirigindo]) { toqueRoda[0] = 2 - (nf > 1 ? 1 : nf); toqueRoda[1] = 2 - (nt > 1 ? 1 : nt); } }
static float inclinaRoda(const Carro *c) { const Tipo *t = &tipos[c->tipo]; int r; float s = 0; for (r = 0; r < 4; r++) s += t->roda[r][0] > 0 ? c->roA[r] : -c->roA[r]; return s * .25f; }
static int bateParede(Carro *c) { /* poste, lixeira e caixa de correio caem; devagar, seguram como parede */
    const Tipo *t = &tipos[c->tipo]; float v = sqrtf(c->vx * c->vx + c->vz * c->vz), k = c->trafego ? 1 : objetosBate(c->x + sinf(c->rumo) * t->meio, c->y, c->z + cosf(c->rumo) * t->meio, c->rumo, t->hc + v * .04f, t->hl + .05f, c->vx, c->vz); int r;
    { float cercaRompe(float, float, float, float, float, float, float, float); if (!c->trafego) k *= cercaRompe(c->x + sinf(c->rumo) * t->meio, c->y, c->z + cosf(c->rumo) * t->meio, c->rumo, t->hc + v * .04f, t->hl, c->vx, c->vz); } /* alambrado de quadra: so carro derruba */
    if (k < 1) { c->vx *= k; c->vz *= k; if (c == &car[dirigindo < 0 ? 0 : dirigindo] && dirigindo >= 0) tremor = .1f; }
    extern float paredeAltMin; semObjetos = v > 2 || c->trafego; extern int gradeCarro; extern float gradeCx, gradeCz; gradeCarro = !c->trafego; gradeCx = c->x; gradeCz = c->z; paredeAltMin = 3.5f; r = bateParede_(c); paredeAltMin = 2; gradeCarro = 0; semObjetos = 0; return r;
}
static float areaTri(const float *t) { float a = t[3] - t[0], b = t[4] - t[1], c = t[5] - t[2], d = t[6] - t[0], e = t[7] - t[1], f = t[8] - t[2], x = b * f - c * e, y = c * d - a * f, z = a * e - b * d; return .5f * sqrtf(x * x + y * y + z * z); }
int paredeTiras = 1; /* 0: regra antiga (bancada) */
/* triangulo pequeno solto na faixa: sobra da conversao. Uma tira comprida ao longo da rua, porem, e guarda-corpo (r79: na rampa de Broker o carro o atravessava e ia parar no telhado) */
static int farelo(const float *t, float ux, float uz) { int k; if (areaTri(t) >= .5f) return 0; if (!paredeTiras) return 1; for (k = 0; k < 3; k++) { const float *a = t + k * 3, *b = t + (k + 1) % 3 * 3; float x = b[0] - a[0], z = b[2] - a[2], l = sqrtf(x * x + z * z); if (l > 1.2f && fabsf(x * ux + z * uz) > .8f * l) return 0; } return 1; }
int paredeFalsa; /* medidor */
/* a mesma regra para as motos: 1 se a parede que empurrou (dx, dz) e sobra da conversao atravessada na faixa */
int paredeDeFaixa(float x, float y, float z, float dx, float dz) { extern int ultC, ultB; extern float ultT[9]; float la_ = 1e9f, u1_ = 0, u2_ = 0, h_, d_ = sqrtf(dx * dx + dz * dz) + 1e-6f; if (ultC < 0 || ultB >= 10000) return 0; h_ = pista(x, z, y, &la_, &u1_, &u2_); return la_ < 3.4f && fabsf(h_ - y) < 2.2f && (fabsf(dx * u1_ + dz * u2_) > .8f * d_ || farelo(ultT, u1_, u2_)); }
static int bateParede_(Carro *c) {
    /* pontos a cada meio metro no para-choque que vai na frente: poste, lixeira e banco nao passam entre eles */
    float s = sinf(c->rumo), co = cosf(c->rumo), mx = 0, mz = 0, braco = 0, qx = 0, qz = 0; int k;
    float fr = c->vx * s + c->vz * co < 0 ? -1 : 1;
    static const float P_[][2] = {{2.05f, -.75f}, {2.05f, -.25f}, {2.05f, .25f}, {2.05f, .75f}, {1.2f, -.78f}, {1.2f, .78f}, {0, -.78f}, {0, .78f}, {-1.9f, -.6f}, {-1.9f, .6f}};
    const Tipo *tp_ = &tipos[c->tipo]; float ec = (tp_->hc - .2f) / 2.05f, el = (tp_->hl - .16f) / .75f, limpo = 0; /* os pontos tem raio de 28 cm */
    for (k = 0; k < 10; k++) {
        float a = P_[k][0] * fr * ec + tp_->meio, l = P_[k][1] * el, sobe_ = a * sinf(c->arfa); if (sobe_ < 0 && (c->noAr || c->pouso > 0)) sobe_ = 0; /* r78: no ar e ao pousar, o nariz baixo entrava no asfalto e a guia virava "parede": batida forte e fumaca numa queda boba */
        float x = c->x + s * a + co * l, z = c->z + co * a - s * l, ax = x, az = z; { extern int paredeAnota, ultC; paredeAnota = dirigindo >= 0 && c == &car[dirigindo]; ultC = -9; paredes(&ax, c->y + sobe_ + .08f, &az); /* sobe em degrau de ate 54 cm (guia, base, remendo do asfalto); com -.15 qualquer coisa de 31 cm era parede */ paredeAnota = 0; if (dirigindo >= 0 && c == &car[dirigindo] && ultC == -9 && (ax != x || az != z)) { extern int semOrig; extern float semOrigD[4]; extern int interior; semOrig++; semOrigD[0] = ax - x; semOrigD[1] = az - z; semOrigD[2] = interior; semOrigD[3] = c->y + sobe_ - .15f; } }
        if (fabsf(ax - x) + fabsf(az - z) < .004f) continue; /* arredondamento, nao parede: alem de 1024 m do centro do mapa o menor passo do float e 0,12 mm, passava do limite de 0,1 mm la embaixo e o carro parava em seco no meio da rua (Hove Beach, Schottler, Alderney) */
        if ((ax != x || az != z) && !c->trafego) { extern int ultC, ultB; extern float ultT[9]; float la_ = 1e9f, u1_ = 0, u2_ = 0, h_, dx_ = ax - x, dz_ = az - z, d_ = sqrtf(dx_ * dx_ + dz_ * dz_) + 1e-6f; if (ultC >= 0 && ultB < 10000 && (x - px) * (x - px) + (z - pz) * (z - pz) < 32 * 32) { h_ = pista(x, z, c->y, &la_, &u1_, &u2_); if (la_ < 3.4f && fabsf(h_ - c->y) < 2.2f && (fabsf(dx_ * u1_ + dz_ * u2_) > .8f * d_ || farelo(ultT, u1_, u2_))) { paredeFalsa++; continue; } } } /* parede atravessada na faixa por onde o transito passa: sobra da conversao do mapa, nao existe no jogo */
        if (fabsf(ax - x) + fabsf(az - z) > fabsf(mx) + fabsf(mz)) { mx = ax - x; mz = az - z; braco = a; qx = x; qz = z; if (dirigindo >= 0 && c == &car[dirigindo]) { extern int ultC, ultB, paredeFonteC, paredeFonteB; extern float ultT[9], paredeT[9]; int q_; paredeFonteC = ultC; paredeFonteB = ultB; for (q_ = 0; q_ < 9; q_++) paredeT[q_] = ultT[q_]; } }
    }
    float m = sqrtf(mx * mx + mz * mz); (void)limpo; if (m < .003f) return 0;
    if (dirigindo >= 0 && c == &car[dirigindo] && c->vx * mx + c->vz * mz < 0) { float v_ = sqrtf(c->vx * c->vx + c->vz * c->vz); if (v_ > 4) { paredeN++; paredeV = v_; paredeX = qx; paredeZ = qz; } } /* registro: batida do jogador numa parede */
    float nx = mx / m, nz = mz / m, vn = c->vx * nx + c->vz * nz;
    c->x += mx; c->z += mz;
    if (c->rig) { /* r84: a parede empurra o ponto que encostou; o que sobra vira giro, e forte o bastante o carro levanta a traseira */
        float rx = qx - c->x, rz = qz - c->z, kn = rz * nx - rx * nz, vc = vn + c->giro * kn, iz = CHA[c->tipo].ig, J, jt, tx = -nz, tz = nx, vt; if (vc >= 0) return 1; J = -(vc < -3 ? 1.12f : 1) * vc / (1 + kn * kn / iz); if (dirigindo >= 0 && c == &car[dirigindo]) talvezEjeta(c, J * nx, J * nz); c->vx += J * nx; c->vz += J * nz; c->giro += J * kn / iz; vt = c->vx * tx + c->vz * tz; jt = .30f * J; if (jt > fabsf(vt) * .5f) jt = fabsf(vt) * .5f; if (vt > 0) jt = -jt; c->vx += tx * jt; c->vz += tz * jt; if (c->giro > 5) c->giro = 5; if (c->giro < -5) c->giro = -5;
        { float dx_ = qx - c->x, dz_ = qz - c->z, s_ = sinf(c->rumo), c_ = cosf(c->rumo); bodyMark(c, -vc, vt, -dx_ * c_ + dz_ * s_, dx_ * s_ + dz_ * c_, 0); }
        if (J > 3) corpoTomba(c, J * nx, J * nz, -.55f * CHA[c->tipo].h); amassa(c, -vc, qx, qz); return 1; }
    if (vn >= 0) return 1;
    float tx = -nz, tz = nx, vt = c->vx * tx + c->vz * tz;
    float at_ = 1 + vn * .35f / (fabsf(vt) + 1); if (at_ < .75f) at_ = .75f; /* raspar tira velocidade conforme a forca contra a parede: antes eram 8% por quadro, e encostar de leve parava o carro */
    c->vx = tx * vt * at_ - nx * vn * .2f; c->vz = tz * vt * at_ - nz * vn * .2f;
    c->giro += (co * braco * nx - s * braco * nz) * -vn * .035f;
    amassa(c, -vn, qx, qz); return 1;
}
static void medidasCarro(int t, float ad, CarroFis *f, float *massa);
/* batida entre carros: caixas orientadas, separa pelo eixo de menor sobreposicao */
static void bateCarros(void) {
    int i, j, k;
    for (i = 0; i < NC; i++) for (j = i + 1; j < NC; j++) {
        Carro *p = &car[i], *q = &car[j]; if (!p->vivo || !q->vivo || fabsf(p->y - q->y) > 1.8f) continue;
        float dx = q->x - p->x, dz = q->z - p->z; if (dx * dx + dz * dz > 40) continue;
        float ps = sinf(p->rumo), pc_ = cosf(p->rumo), qs = sinf(q->rumo), qc = cosf(q->rumo);
        float ex[4] = {ps, pc_, qs, qc}, ez[4] = {pc_, -ps, qc, -qs}, HCp = tipos[p->tipo].hc + .04f, HLp = tipos[p->tipo].hl + .03f, HCq = tipos[q->tipo].hc + .04f, HLq = tipos[q->tipo].hl + .03f, menor = 1e9, nx = 0, nz = 0;
        for (k = 0; k < 4; k++) {
            float rp = HCp * fabsf(ps * ex[k] + pc_ * ez[k]) + HLp * fabsf(pc_ * ex[k] - ps * ez[k]);
            float rq = HCq * fabsf(qs * ex[k] + qc * ez[k]) + HLq * fabsf(qc * ex[k] - qs * ez[k]);
            float d = dx * ex[k] + dz * ez[k], o = rp + rq - fabsf(d);
            if (o < menor) { menor = o; nx = d < 0 ? -ex[k] : ex[k]; nz = d < 0 ? -ez[k] : ez[k]; }
            if (o <= 0) break;
        }
        if (menor <= 0) continue;
        float mp_ = carroMassa(p->tipo), mq_ = carroMassa(q->tipo), fp, fq; if (i == dirigindo) mp_ *= 1.2f; if (j == dirigindo) mq_ *= 1.2f; fp = mq_ / (mp_ + mq_); if (fp < .06f) fp = .06f; if (fp > .94f) fp = .94f; fq = 1 - fp; /* r83: cada um recebe a batida conforme o peso: caminhao quase nao se mexe, carro pequeno e jogado */
        p->x -= nx * menor * fp; p->z -= nz * menor * fp; q->x += nx * menor * fq; q->z += nz * menor * fq;
        float vn, kx = (p->x + q->x) * .5f, kz = (p->z + q->z) * .5f;
        {   /* ponto de contato: o canto de q mais fundo em p */
            int a_, b_; float fundo = 1e9;
            for (a_ = -1; a_ <= 1; a_ += 2) for (b_ = -1; b_ <= 1; b_ += 2) {
                float x = q->x + qs * a_ * HCq + qc * b_ * HLq, z = q->z + qc * a_ * HCq - qs * b_ * HLq, d = (x - p->x) * nx + (z - p->z) * nz;
                if (d < fundo) { fundo = d; kx = x; kz = z; }
            }
        }
        { /* r84: impulso no ponto de contato, com o braco e a inercia de cada um, mais o atrito da lataria: batida de quina gira, de lado empurra e tomba */
            float ax = kx - p->x, az = kz - p->z, bx = kx - q->x, bz = kz - q->z, kp = az * nx - ax * nz, kq = bz * nx - bx * nz, ip = (HCp * HCp + HLp * HLp) * .33f, iq = (HCq * HCq + HLq * HLq) * .33f, tx = -nz, tz = nx, hp = az * tx - ax * tz, hq = bz * tx - bx * tz, vt, Jt, Kt, J;
            vn = (q->vx - p->vx) * nx + (q->vz - p->vz) * nz + q->giro * kq - p->giro * kp; if (vn >= 0) continue; J = -(vn < -3 ? 1.15f : 1) * vn / (1 / mp_ * (1 + kp * kp / ip) + 1 / mq_ * (1 + kq * kq / iq));
            vt = (q->vx - p->vx) * tx + (q->vz - p->vz) * tz + q->giro * hq - p->giro * hp; Kt = 1 / mp_ * (1 + hp * hp / ip) + 1 / mq_ * (1 + hq * hq / iq); Jt = -vt / Kt; if (Jt > .35f * J) Jt = .35f * J; if (Jt < -.35f * J) Jt = -.35f * J; if ((i == dirigindo || j == dirigindo || vn < -3) && vn < -2) { if (i != dirigindo && !(p->trafego && vn > -4)) corpoTenta(p); if (j != dirigindo && !(q->trafego && vn > -4)) corpoTenta(q); }
            { float X = J * nx + Jt * tx, Z = J * nz + Jt * tz; if (i == dirigindo) talvezEjeta(p, -X / mp_, -Z / mp_); else if (j == dirigindo) talvezEjeta(q, X / mq_, Z / mq_); { int e_; for (e_ = 0; e_ < 2; e_++) { Carro *m_ = e_ ? q : p; float dx_ = kx - m_->x, dz_ = kz - m_->z, s_ = sinf(m_->rumo), c_ = cosf(m_->rumo); bodyMark(m_, -vn, vt, -dx_ * c_ + dz_ * s_, dx_ * s_ + dz_ * c_, 1); } } p->vx -= X / mp_; p->vz -= Z / mp_; q->vx += X / mq_; q->vz += Z / mq_; p->giro -= (J * kp + Jt * hp) / (ip * mp_); q->giro += (J * kq + Jt * hq) / (iq * mq_);
              if (vn < -4) { if (p->rig == 1) { corpoTomba(p, -X / mp_, -Z / mp_, -.5f * CHA[p->tipo].h); p->cp.v[1] += J / mp_ * .07f; } if (q->rig == 1) { corpoTomba(q, X / mq_, Z / mq_, -.5f * CHA[q->tipo].h); q->cp.v[1] += J / mq_ * .07f; } } } }
        if (p->giro > 5) p->giro = 5; if (p->giro < -5) p->giro = -5; if (q->giro > 5) q->giro = 5; if (q->giro < -5) q->giro = -5;
        if (vn < -1.6f && (i == dirigindo || j == dirigindo) && FORCA((i == dirigindo ? q : p)->tipo) && ((i == dirigindo ? q : p)->trafego || (i == dirigindo ? q : p)->caca)) crimeBatida(); /* r85: bater em viatura chama a policia */ amassa(p, -vn, kx, kz); amassa(q, -vn, kx, kz);
        if (-vn > (i == dirigindo || j == dirigindo ? 2.5f : 7)) p->trafego = q->trafego = 0; /* encostada leve nao: o motorista largava o carro na rua e a fila atras travava para sempre */
    }
}

/* r85: carro contra helicoptero e moto parada: circulo contra a caixa do carro, com impulso no ponto */
static void bateSolidos(void) { int solidoN(void), solidoDado(int, float, float, float (*)[5]); void solidoBate(int, float, float, float, int); int i, j, k, n; float o[5][5];
    for (i = 0; i < NC; i++) { Carro *c = &car[i]; float ax = c->x - px, az = c->z - pz; if (!c->vivo || ax * ax + az * az > 90 * 90) continue; for (j = solidoN() - 1; j >= 0; j--) { if (!(n = solidoDado(j, c->x, c->z, o))) continue; for (k = 0; k < n; k++) { const Tipo *t = &tipos[c->tipo]; float s = sinf(c->rumo), co = cosf(c->rumo), dx = o[k][0] - c->x, dz = o[k][1] - c->z, f = dx * s + dz * co, l = dx * co - dz * s, qf, ql, ef, el, d, nf, nl, nx, nz, p, vn, hC, hT; altos(c->tipo, &hC, &hT); if (o[k][3] > c->y + hT || o[k][4] < c->y + .2f) continue;
            qf = f > t->hc ? t->hc : f < -t->hc ? -t->hc : f; ql = l > t->hl ? t->hl : l < -t->hl ? -t->hl : l; ef = f - qf; el = l - ql; d = ef * ef + el * el; if (d >= o[k][2] * o[k][2]) continue;
            if (d > 1e-5f) { d = sqrtf(d); nf = ef / d; nl = el / d; p = o[k][2] - d; } else if (t->hc - fabsf(f) < t->hl - fabsf(l)) { nf = f < 0 ? -1 : 1; nl = 0; p = t->hc - fabsf(f) + o[k][2]; } else { nf = 0; nl = l < 0 ? -1 : 1; p = t->hl - fabsf(l) + o[k][2]; }
            nx = s * nf + co * nl; nz = co * nf - s * nl; c->x -= nx * p; c->z -= nz * p; { float rx = s * qf + co * ql, rz = co * qf - s * ql, kp = rz * nx - rx * nz, ip = (t->hc * t->hc + t->hl * t->hl) * .33f, J; vn = c->vx * nx + c->vz * nz + c->giro * kp; if (vn <= 0) continue; J = 1.12f * vn / (1 + kp * kp / ip); c->vx -= J * nx; c->vz -= J * nz; c->giro -= J * kp / ip; amassa(c, vn, c->x + rx, c->z + rz); solidoBate(j, nx, nz, vn, i == dirigindo); if (vn > 7) c->trafego = 0; } } } } }
/* r85: altura da lataria (capo, teto, porta-malas) em (x, z), abaixo de teto; -1e9 fora de qualquer carro. qual: o carro */
float carroPiso(float x, float z, float teto, int *qual) { int i; float m = -1e9f; if (interior || !nmal || !posto) return m; for (i = 0; i < NC; i++) { const Carro *c = &car[i]; const Tipo *t; float dx = x - c->x, dz = z - c->z, s, co, f, l, hC, hT, u, y; if (!c->vivo || c->funda != 0 || dx * dx + dz * dz > 36 || (c->rig && c->cp.R[5] < .88f)) continue; t = &tipos[c->tipo]; s = sinf(c->rumo); co = cosf(c->rumo); f = dx * s + dz * co; l = dx * co - dz * s; u = (f - t->meio + t->hc) / (2 * t->hc); if (u < 0 || u > 1 || fabsf(l) > t->hl) continue; altos(c->tipo, &hC, &hT);
        if (hT > 1.5f) y = u < .70f ? hT : u < .80f ? hT + (hC - hT) * (u - .70f) * 10 : hC; else y = u < .10f ? hC + .04f : u < .24f ? hC + .04f + (hT - hC - .04f) * (u - .10f) / .14f : u < .60f ? hT : u < .76f ? hT + (hC - hT) * (u - .60f) / .16f : hC;
        y += c->y + tanf(c->arfa) * f; if (y < teto && y > m) { m = y; if (qual) *qual = i; } } return m; }
/* leva junto quem esta em cima do carro i: guarda onde ele estava e devolve quanto andou */
void carroLeva(int i, float *x, float *z, float *r) { static int de = -1; static float ox, oz, or_; static u32 q; const Carro *c; if (i < 0 || i >= NC || !car[i].vivo) { de = -1; return; } c = &car[i]; if (de == i && quadroN - q <= 2) { float g = atan2f(sinf(c->rumo - or_), cosf(c->rumo - or_)), a = *x - ox, b = *z - oz, sg = sinf(g), cg = cosf(g); if ((c->x - ox) * (c->x - ox) + (c->z - oz) * (c->z - oz) < 9) { *x = c->x + a * cg + b * sg; *z = c->z + b * cg - a * sg; *r += g; } } de = i; ox = c->x; oz = c->z; or_ = c->rumo; q = quadroN; }
/* c: o que carroAtinge devolveu. Foi o jogador? (de carro ou de moto) */
int atropeloMeu(int c) { void motoSentiu(void); if (c == 500) { motoSentiu(); return 1; } return c > 0 && c < 500 && c - 1 == dirigindo; }
void carrosEmpurra(float *x, float y, float *z) {
    int i; void solidosEmpurra(float *, float, float *); if (interior) return; solidosEmpurra(x, y, z);
    for (i = 0; i < NC && nmal && posto; i++) {
        Carro *c = &car[i]; if (!c->vivo || fabsf(c->y - y) > 1.3f) continue;
        float dx = *x - c->x, dz = *z - c->z; if (dx * dx + dz * dz > 9) continue;
        float s = sinf(c->rumo), co = cosf(c->rumo), f = dx * s + dz * co, l = dx * co - dz * s, hf = tipos[c->tipo].hc + .24f, hl = tipos[c->tipo].hl + .24f;
        if (fabsf(f) >= hf || fabsf(l) >= hl) continue;
        if (y > c->y + .5f) { float h_ = carroPiso(*x, *z, c->y + 4, 0); if (h_ > -1e8f ? y > h_ - .6f : y > c->y + .7f && fabsf(f) < hf && fabsf(l) < hl) continue; } /* r85: ja esta em cima dele */
        if (hf - fabsf(f) < hl - fabsf(l)) f = f < 0 ? -hf : hf; else l = l < 0 ? -hl : hl;
        *x = c->x + s * f + co * l; *z = c->z + co * f - s * l;
    }
}
/* r83: o primeiro carro no caminho de quem anda a pe: do ponto (x, z), na direcao (s, co), a que distancia o corpo encosta na lataria (999: nada). folga: meia largura do pedestre */
float carroNoCaminho(float x, float z, float y, float s, float co, float alcance, float folga, int *qual) {
    int i; float m = 999; if (interior || !nmal || !posto) return m;
    for (i = 0; i < NC; i++) { Carro *c = &car[i]; float dx, dz, cs, cc, a, l, da, dl, t0 = 0, t1 = alcance, hf, hl, t, u; if (!c->vivo || fabsf(c->y - y) > 1.6f) continue; dx = x - c->x; dz = z - c->z; if (dx * dx + dz * dz > (alcance + 6) * (alcance + 6)) continue;
        cs = sinf(c->rumo); cc = cosf(c->rumo); a = dx * cs + dz * cc; l = dx * cc - dz * cs; da = s * cs + co * cc; dl = s * cc - co * cs; hf = tipos[c->tipo].hc + folga; hl = tipos[c->tipo].hl + folga;
        if (fabsf(a) < hf && fabsf(l) < hl) { float n = hf - fabsf(a) < hl - fabsf(l) ? (a < 0 ? -da : da) : l < 0 ? -dl : dl; if (n < -.08f) { m = 0; if (qual) *qual = i; } continue; } /* ja encostado: so atrapalha quem quer ir para dentro */
        if (fabsf(da) < 1e-4f) { if (fabsf(a) > hf) continue; } else { t = (-hf - a) / da; u = (hf - a) / da; if (t > u) { float w = t; t = u; u = w; } if (t > t0) t0 = t; if (u < t1) t1 = u; }
        if (fabsf(dl) < 1e-4f) { if (fabsf(l) > hl) continue; } else { t = (-hl - l) / dl; u = (hl - l) / dl; if (t > u) { float w = t; t = u; u = w; } if (t > t0) t0 = t; if (u < t1) t1 = u; }
        if (t0 <= t1 && t0 < m) { m = t0; if (qual) *qual = i; } }
    return m; }
/* bancada: escolhe um trecho reto de rua perto do ponto (com = 1: com semaforo 18 m a frente do meio; 0: longe de qualquer um) e poe n carros do transito em fila, parando no meio. Devolve o meio da faixa e o rumo */
int buzinaCena(int com, int n, float x, float z, float *o) { int a, k, q, m = 0; float melhor = 0; for (a = 0; a < nnos; a++) for (k = 0; k < nos[a].n; k++) { int b = lig[nos[a].ini + k]; float ax = nos[a].x * .25f, az = nos[a].z * .25f, ex = nos[b].x * .25f - ax, ez = nos[b].z * .25f - az, l = sqrtf(ex * ex + ez * ez), s, co, mx, mz; int sem = 0; if (l < 8 || (ax - x) * (ax - x) + (az - z) * (az - z) > 260 * 260 || abs(nos[a].y - nos[b].y) > 24) continue; s = ex / l; co = ez / l; mx = ax + s * l * .7f - co * 2.3f; mz = az + co * l * .7f + s * 2.3f; { int at = a, w, z_; float reto = 0; for (w = 0; w < 14; w++) { int mel = -1; for (z_ = 0; z_ < nos[at].n; z_++) { int u = lig[nos[at].ini + z_]; float vx = nos[at].x * .25f - nos[u].x * .25f, vz = nos[at].z * .25f - nos[u].z * .25f, vl = sqrtf(vx * vx + vz * vz) + .01f; if ((vx * s + vz * co) / vl > .995f) { mel = u; reto += vl; break; } } if (mel < 0) break; at = mel; } if (reto < 34) continue; l = reto > 60 ? 60 : reto; } for (q = 0; q < nsems; q++) { float dx = sems[q].x * .25f - mx, dz = sems[q].z * .25f - mz, f = dx * s + dz * co; if (sems[q].eixo == (fabsf(s) > fabsf(co)) && f > 10 && f < 24 && fabsf(dx * co - dz * s) < 13) sem |= 1; if (dx * dx + dz * dz < 45 * 45) sem |= 2; } if (com ? !(sem & 1) : sem) continue; if (l > melhor) { melhor = l; m = 1; o[0] = mx; o[1] = nos[a].y / 16.0f; o[2] = mz; o[3] = atan2f(ex, ez); o[4] = a; o[5] = b; } } (void)n; return m; }
void buzinaFila(int n, const float *o) { int i; float s = sinf(o[3]), co = cosf(o[3]); teste_ = 1; for (i = 0; i < NC; i++) if (i != dirigindo) car[i].vivo = 0; for (i = 0; i < n; i++) { static const int T_[4] = {5, 0, 62, 14}; int j = i + 1, t = T_[i & 3]; float d = 13 + i * 8.5f; if (!carroPedeJa(t)) t = T_ADMIRAL; novoCarro(&car[j], t, o[0] - s * d, o[2] - co * d, o[1], o[3], 1); car[j].de = (int)o[4]; car[j].no = (int)o[5]; } }
void buzinaTrava(int i, int liga) { car[i].bloq = liga ? 999 : 0; }
/* quanto o carro i ocupa para os lados de quem vai na direcao (s, co): direita negativa/esquerda positiva na conta dx*co - dz*s; f: distancia ate o meio dele */
void carroLados(int i, float x, float z, float s, float co, float *f, float *l0, float *l1) { const Carro *c = &car[i]; float dx = c->x - x, dz = c->z - z, cs = sinf(c->rumo), cc = cosf(c->rumo), l = dx * co - dz * s, h = fabsf(cs * co - cc * s) * tipos[c->tipo].hc + fabsf(cc * co + cs * s) * tipos[c->tipo].hl; *f = dx * s + dz * co; *l0 = l - h; *l1 = l + h; }
/* teste: percorre a malha de ruas sempre em frente; zera com r nulo */
int rotaCurvas;
/* r86: por onde quem dirige deve passar, pela malha de ruas. P: pontos nas distancias D; R: outras saidas dos cruzamentos do caminho (x, z, quanto e provavel de 0 a 1).
   w: velocidade de giro agora; no primeiro cruzamento perto vale a saida para onde o carro ja esta virando. Devolve 0 longe de rua (vale a previsao pelo movimento) */
int ruaPreve(float x, float z, float y, float dx, float dz, float v, float w, const float *D, int n, float (*P)[2], float (*R)[3], int *nr) {
    int k, j, a = -1, b = -1, i = 0, voltas; float md = 11, ta = 0, ox, oz, s = 0, ux, uz, l, gx, gz; *nr = 0;
    for (k = 0; k < nPerto; k++) { No *q = &nos[nosPerto[k]]; float ax = q->x * .25f, az = q->z * .25f; if (fabsf(q->y / 16.0f - y) > 8 || fabsf(ax - x) > 90 || fabsf(az - z) > 90) continue;
        for (j = 0; j < q->n; j++) { No *r = &nos[lig[q->ini + j]]; float ex = r->x * .25f - ax, ez = r->z * .25f - az, t, c, d; l = sqrtf(ex * ex + ez * ez); if (l < .5f) continue; ex /= l; ez /= l; c = ex * dx + ez * dz; if (c < .6f) continue; t = (x - ax) * ex + (z - az) * ez; if (t < -2 || t > l) continue; d = fabsf((x - ax) * ez - (z - az) * ex) + 10 * (1 - c); if (d < md) { md = d; a = nosPerto[k]; b = lig[q->ini + j]; ta = t < 0 ? 0 : t; } } }
    if (a < 0) return 0;
    { float ax = nos[a].x * .25f, az = nos[a].z * .25f; ux = nos[b].x * .25f - ax; uz = nos[b].z * .25f - az; l = sqrtf(ux * ux + uz * uz); ux /= l; uz /= l; ox = x - (ax + ux * ta); oz = z - (az + uz * ta); s = -ta; } /* o carro anda ao lado da linha da rua: guarda o afastamento */
    { float g = w * 1.2f; if (g > 1.4f) g = 1.4f; if (g < -1.4f) g = -1.4f; gx = ux * cosf(g) + uz * sinf(g); gz = uz * cosf(g) - ux * sinf(g); }
    for (voltas = 0; voltas < 24 && i < n; voltas++) { float ax = nos[a].x * .25f, az = nos[a].z * .25f, bx, bz, melhor = -9, tx = ux, tz = uz; int m = -1; No *q = &nos[b];
        while (i < n && D[i] <= s + l) { P[i][0] = ax + ux * (D[i] - s) + ox; P[i][1] = az + uz * (D[i] - s) + oz; i++; } if (i >= n) break; s += l; bx = q->x * .25f; bz = q->z * .25f;
        if (s < v * 1.6f + 8 && fabsf(w) > .12f) { tx = gx; tz = gz; }
        for (j = 0; j < q->n; j++) { int e = lig[q->ini + j]; float ex = nos[e].x * .25f - bx, ez = nos[e].z * .25f - bz, el = sqrtf(ex * ex + ez * ez) + .01f, c; if (e == a) continue; c = (ex * tx + ez * tz) / el; if (c > melhor) { melhor = c; m = e; } }
        if (m < 0) break;
        if (q->n > 2) for (j = 0; j < q->n && *nr < 4; j++) { int e = lig[q->ini + j]; float ex = nos[e].x * .25f - bx, ez = nos[e].z * .25f - bz, el = sqrtf(ex * ex + ez * ez) + .01f, c; if (e == a || e == m) continue; c = (ex * tx + ez * tz) / el; if (c < -.4f) continue; R[*nr][0] = bx + ex / el * 40; R[*nr][1] = bz + ez / el * 40; R[(*nr)++][2] = (c + .4f) / 1.4f * (v < 14 ? 1 : 14 / v); } /* quem vem rapido quase nunca vira */
        a = b; b = m; ux = nos[b].x * .25f - bx; uz = nos[b].z * .25f - bz; l = sqrtf(ux * ux + uz * uz) + .01f; ux /= l; uz /= l; }
    for (; i < n; i++) { P[i][0] = x + dx * D[i]; P[i][1] = z + dz * D[i]; if (i) { P[i][0] = P[i - 1][0] + ux * (D[i] - D[i - 1]); P[i][1] = P[i - 1][1] + uz * (D[i] - D[i - 1]); } }
    return 1;
}
int rotaPasso(float anda, float *x, float *y, float *z, float *r) {
    static int de, no; static float u; int k, m; if (!r) { float md = 1e18f; m = 0; for (k = 0; k < nnos; k++) { if (nos[k].n < 2) continue; float dx = nos[k].x * .25f - *x, dz = nos[k].z * .25f - *z, d = dx * dx + dz * dz; if (d < md) { md = d; m = k; } } de = m; no = lig[nos[m].ini]; u = 0; return 1; }
    for (;;) {
        No *a = &nos[de], *b = &nos[no]; float ax = a->x * .25f, az = a->z * .25f, bx = b->x * .25f, bz = b->z * .25f, ex = bx - ax, ez = bz - az, l = sqrtf(ex * ex + ez * ez) + .01f; u += anda; anda = 0;
        if (u < l) { float q = u / l, al = atan2f(ex, ez); *x = ax + ex * q - ez / l * 2.3f; *z = az + ez * q + ex / l * 2.3f; *y = (a->y + (b->y - a->y) * q) / 16.0f; *r += atan2f(sinf(al - *r), cosf(al - *r)) * .12f; return 1; }
        u -= l; float melhor = -9; m = -1; for (k = 0; k < b->n; k++) { int q = lig[b->ini + k]; if (q == de && b->n > 1) continue; float qx = nos[q].x * .25f - bx, qz = nos[q].z * .25f - bz, ql = sqrtf(qx * qx + qz * qz) + .01f, n = (qx * ex + qz * ez) / (ql * l) * (rotaCurvas ? -1 : 1) + (nos[q].n > 1 ? .3f : 0) + (acaso() & 127) / 500.0f; /* rotaCurvas: teste de curvas fechadas, prefere virar */ if (n > melhor) { melhor = n; m = q; } } if (m < 0) m = de; de = no; no = m;
    }
}
void ruaPertoDe(float *x, float *y, float *z) { int k, m = -1; float md = 1e18f; for (k = 0; k < nnos; k++) { float a = nos[k].x * .25f - *x, b = nos[k].z * .25f - *z, d = a * a + b * b; if (nos[k].n && !ehViela(k) && d < md) { md = d; m = k; } } if (m >= 0) { *x = nos[m].x * .25f; *y = nos[m].y / 16.0f; *z = nos[m].z * .25f; } } /* bancada */
/* rota pela malha de ruas para quem anda sozinho (motoqueiros): estado proprio, curvas ao acaso; lado: afastamento para a direita da faixa */
typedef struct { int de, no; float u; } RuaEst;
int ruaComeca(void *e_, float x, float z, float dmin, float dmax) { RuaEst *e = e_; int k, t; if (nnos < 2) return 0;
    for (t = 0; t < 60; t++) { k = acaso() % nnos; if (nos[k].n < 2) continue; float dx = nos[k].x * .25f - x, dz = nos[k].z * .25f - z, d = dx * dx + dz * dz; if (d < dmin * dmin || d > dmax * dmax) continue; { int l_ = acaso() % nos[k].n; if (ehViela(k) || !podeIr(k, l_) || ehViela(lig[nos[k].ini + l_])) continue; e->de = k; e->no = lig[nos[k].ini + l_]; } e->u = 0; return 1; }
    return 0; }
int ruaAnda(void *e_, float anda, float lado, float *x, float *y, float *z, float *r) { RuaEst *e = e_; int k, m, volta = 0;
    for (;;) {
        No *a = &nos[e->de], *b = &nos[e->no]; float ax = a->x * .25f, az = a->z * .25f, bx = b->x * .25f, bz = b->z * .25f, ex = bx - ax, ez = bz - az, l = sqrtf(ex * ex + ez * ez) + .01f; e->u += anda; anda = 0;
        if (e->u < l) { float q = e->u / l, al = atan2f(ex, ez); *x = ax + ex * q - ez / l * lado; *z = az + ez * q + ex / l * lado; *y = (a->y + (b->y - a->y) * q) / 16.0f; *r += atan2f(sinf(al - *r), cosf(al - *r)) * .15f; return 1; }
        if (++volta > 8) return 0; e->u -= l; float melhor = -9; m = -1;
        for (k = 0; k < b->n; k++) { int q = lig[b->ini + k]; if (q == e->de && b->n > 1) continue; float qx = nos[q].x * .25f - bx, qz = nos[q].z * .25f - bz, ql = sqrtf(qx * qx + qz * qz) + .01f, n_ = (qx * ex + qz * ez) / (ql * l) + (acaso() & 255) / 200.0f + notaRua(e->no, k); if (n_ > melhor) { melhor = n_; m = q; } }
        if (m < 0) return 0; e->de = e->no; e->no = m;
    }
}
/* assenta o carro pelas duas pontas: altura e inclinacao acompanham a ladeira */
static void assenta(Carro *c, float reserva) {
    float s = sinf(c->rumo), co = cosf(c->rumo), t_ = c->y + .95f;
    float f = chao(c->x + s * 1.45f, c->z + co * 1.45f, t_), a = chao(c->x - s * 1.45f, c->z - co * 1.45f, t_);
    if ((c->x - px) * (c->x - px) + (c->z - pz) * (c->z - pz) < 28 * 28) { float w; int e; for (e = -1; e <= 1; e += 2) { w = chao(c->x + s * 1.45f + co * .72f * e, c->z + co * 1.45f - s * .72f * e, t_); if (w > f && w - f < .4f) f = w; w = chao(c->x - s * 1.45f + co * .72f * e, c->z - co * 1.45f - s * .72f * e, t_); if (w > a && w - a < .4f) a = w; } } /* roda em cima da guia: o eixo sobe, nao afunda */
    if (f > -1e8 && a > -1e8 && fabsf(f - a) < 2.4f) {
        float y = (f + a) * .5f, m = chao(c->x, c->z, t_); if (m > y && m - y < .6f) y = m;
        c->y += (y - c->y) * .6f; c->arfa += (atan2f(f - a, 2.9f) - c->arfa) * .5f;
    } else if (reserva > -1e8) c->y += (reserva - c->y) * .3f;
}
/* fisica vinda de engine-mecanicas/src/gameplay/jogo.c */
/* velocidade maxima: 22 m/s (79 km/h) foi o que passou em todas as rotas com leitura de 1 MB/s, com 72 m de chao prontos a frente. Cai antes disso se o chao ou a vista atrasarem, para ninguem correr mais que o mapa */
#define VMAX 36.0f /* 130 km/h; o teto continua caindo sozinho se o chao ou a vista atrasarem */
/* teto pelo chao/colisao a frente, nunca pela vista ou pelo detalhe: e a velocidade da qual ainda se para com 6,5 m/s2 antes do chao que falta (14 m de folga).
   O teto desce no maximo 9 m/s2 e sobe 3 m/s2: sem tranco. Medidor: tetoEv (vezes que o teto ficou abaixo de quem corria), tetoMin, tetoChao (onde faltava) */
#define AFREIO 6.5f
int tetoEv; float tetoMin = 99, tetoChao;
float tetoVel(void) { extern float velFoco; static float v = VMAX; static int q, baixo; if (quadroN != q) { q = quadroN; float la_ = 1e9f, u1_, u2_, h_ = pista(px, pz, py, &la_, &u1_, &u2_), f = la_ < 14 && fabsf(h_ - py) < 4 ? 199 : chaoFrente() /* na rua o carro nunca freia sozinho: a altura da pista serve de chao ate a colisao chegar. Frear aqui era a "parede" entre os pedacos do mapa */, livre = f - 14, alvo = f >= 190 ? VMAX : livre > 0 ? sqrtf(2 * AFREIO * livre) : 0, dt = dtQuadro > .1f ? .1f : dtQuadro;
        if (alvo < 14) alvo = 14; /* com o chao provisorio (altura da rua) e a cidade simples, o carro segue devagar em vez de travar como numa parede */
        /* r86: o teto nunca tira velocidade. Antes, longe do meio da faixa (avenida larga, praca, patio) e com a colisao adiante ainda no disco, ele descia ate 14 m/s freando a 9 m/s2 com o acelerador no fundo: era o carro que "parava do nada".
           Agora so deixa de acelerar alem do que ja anda; o chao que falta usa a altura provisoria (corpoChao) e a leitura dele passa na frente */
        { const float anda = velFoco + 1.5f; if (alvo < 24) alvo = 24; if (alvo < anda) alvo = anda; }
        if (alvo > VMAX) alvo = VMAX; if (alvo < v) { float m = 9 * dt; v -= v - alvo < m ? v - alvo : m; } else { float m = 14 * dt; v += alvo - v < m ? alvo - v : m; }
        if (v < VMAX - .5f) { if (!baixo) { baixo = 1; tetoEv++; tetoChao = f; } if (v < tetoMin) tetoMin = v; } else baixo = 0; } return v; }
/* final, arrancada e aderencia de cada tipo de carro (1 = sedan medio) */
static void desempenho(int t, float *vm, float *ac, float *ad) {
    *vm = .88f; *ac = 1; *ad = 1;
    switch (t) {
        case T_INFERNUS: case T_TURISMO: case T_SUPERGT: case T_COMET: *vm = 1; *ac = 1.42f; *ad = 1.12f; break;
        case T_BANSHEE: case T_COQUETTE: case T_FELTZER: case T_SULTANRS: case T_NOOSE: *vm = 1; *ac = 1.30f; *ad = 1.06f; break;
        case T_SULTAN: case T_SENTINEL: case T_SCHAFTER: case T_ORACLE: case T_DF8: case T_PMP600: case T_POLICIA: case T_POLICIA2: case T_FIB: case T_FUTO: *vm = .95f; *ac = 1.14f; *ad = 1.02f; break;
        case T_SABRE: case T_DUKES: case T_VIGERO: case T_STALION: case T_BUCCANEER: case T_RUINER: case T_FACTION: *vm = .93f; *ac = 1.16f; *ad = .86f; break;
        case T_CAVALCADE: case T_PATRIOT: case T_LANDSTALKER: case T_HUNTLEY: case T_REBLA: case T_RANCHER: case T_BOBCAT: case T_MINIVAN: case T_MOONBEAM: case T_STRETCH: case T_ROMERO: *vm = .80f; *ac = .86f; *ad = .92f; break;
        case T_PONY: case T_BURRITO: case T_SPEEDO: case T_AMBUL: *vm = .74f; *ac = .76f; *ad = .86f; break;
        case T_MULE: case T_STEED: case T_BOXVILLE: case T_BENSON: case T_YANKEE: case T_STOCKADE: case T_MRTASTY: case T_BOMBEIRO: *vm = .64f; *ac = .58f; *ad = .80f; break;
        case T_BIFF: case T_PACKER: case T_PHANTOM: case T_FLATBED: case T_TRASH: case T_BUS: *vm = .56f; *ac = .48f; *ad = .76f; break;
        case T_WILLARD: case T_MANANA: case T_ESPERANTO: case T_EMPEROR: case T_MARBELLA: case T_PERENNIAL: case T_INGOT: case T_DILETTANTE: case T_VOODOO: case T_VIRGO: *vm = .80f; *ac = .84f; *ad = .90f; break;
    }
}
/* r84: o jogador (ou a bancada) dirigindo o corpo rigido. Os comandos sao os da r83; motor, freio, aderencia, mola e peso vem da ficha do carro */
static void dirigeCorpo(Carro *c, float lx, u16 t, float dt) {
    Chassi *q = &CHA[c->tipo]; const float *f_ = ficha(c->tipo); float vm_, ac_, ad_, s, co, frente, lado, motor = 0, freio = 0, vmax, u, torque, forca_, acelMax, freioMax; int marcha, nm_ = 5, mao = (t & PAD_R1) != 0; Pedais d; desempenho(c->tipo, &vm_, &ac_, &ad_); if (f_) { /* r85: final e marchas da ficha */ vm_ = f_[10] / 160; if (vm_ > 1) vm_ = 1; if (vm_ < .5f) vm_ = .5f; nm_ = (int)(f_[7] + .5f); if (nm_ < 1) nm_ = 1; } if (c->molhou) t &= ~(PAD_CROSS | PAD_SQUARE);
    acelMax = f_ ? f_[8] * 44 : 6.4f * ac_; freioMax = f_ ? 8 + 18 * f_[11] : 11.5f; s = sinf(c->rumo); co = cosf(c->rumo); frente = c->vx * s + c->vz * co; lado = c->vx * co - c->vz * s; vmax = VMAX * vm_; /* r87: a final e do carro, nunca do mapa. Aqui entrava tetoVel(): com um setor atrasado o teto encostava na velocidade de agora, o motor (1 - u3) caia para uns 14% e o carro ia parando com o acelerador no fundo. O chao que falta usa a altura provisoria (corpoChao) */
    if (dirigindo >= 0 && c == &car[dirigindo]) tetoVel(); /* so o medidor */ u = fabsf(frente) / vmax; if (u > 1) u = 1;
    if (fabsf(frente) > vmax && !c->noAr) { float ex = fabsf(frente) - vmax, m = 3 * dt; /* so ladeira ou empurrao passa da final: freio motor */ if (ex > m) ex = m; if (frente < 0) ex = -ex; c->vx -= s * ex; c->vz -= co * ex; frente -= ex; }
    marcha = (int)(u * nm_); if (marcha >= nm_) marcha = nm_ - 1; forca_ = c->dano > .97f ? 0 : c->dano > .7f ? 1 - (c->dano - .7f) * 1.6f : 1; if (c->dano > .85f && (quadroN % 47 < 7 || quadroN % 71 < 4)) forca_ = 0; /* r88: the engine misses before it dies */
    /* r87: motor e cambio pela ficha. A forca da ultima marcha e DriveForce em g (com folga de 35% para vencer o ar e o rolamento ate a final) e cada marcha multiplica pela relacao dela; cada marcha acaba na sua parte da final.
       Antes a forca caia com o cubo da velocidade e empatava com o ar em 97 km/h num sedan de 140: o carro nunca chegava na final e murchava em qualquer curva ou ladeira */
    if (f_) { float rel = powf((float)nm_ / (marcha + 1), .8f), lim = (1 - u) * 22; torque = f_[8] * 9.81f * 1.35f * rel / acelMax; if (lim < 1) torque *= lim < 0 ? 0 : lim; } else torque = (1.30f - (nm_ > 1 ? .52f * marcha / (nm_ - 1) : .2f)) * (1 - u * u * u);
    if (t & PAD_CROSS) motor = acelMax * torque * forca_;
    if (t & PAD_SQUARE) { if (frente > .5f || mao) freio = freioMax; else motor = -acelMax * .7f * (1 + frente / 10) * forca_; } else if (t & PAD_CIRCLE) freio = freioMax * 1.25f; else if (!(t & PAD_CROSS)) freio = mao ? 4 : .55f; /* r87: soltar o acelerador e freio motor (0,55 m/s2), nao pe no freio (era 1,8) */
    lx = volanteCurva(lx);
    { float au = fabsf(frente), b = au > 5 && frente > 0 ? atan2f(lado, au) : 0, alvo = -lx * corpoEstercoMax(q, frente), z = fabsf(b) - .05f, k = volanteRapido(lx, alvo * c->ester, au); if (z < 0) z = 0; if (z > .45f) z = .45f; if (frente > 5) { /* r85: a roda para no angulo em que o pneu mais agarra; passar dele so arrastava a frente no comeco da curva */ float ag = 1.9f / q->Bf + .05f, bf = atan2f(lado + c->giro * q->L * .5f, au), m_ = (frente - 5) * .25f; if (m_ > 1) m_ = 1; if (alvo > 0 && alvo > bf + ag) alvo -= (alvo - (bf + ag > 0 ? bf + ag : 0)) * m_; else if (alvo < 0 && alvo < bf - ag) alvo -= (alvo - (bf - ag < 0 ? bf - ag : 0)) * m_; } alvo += (b < 0 ? -z : z) * .75f; if (alvo > q->ester) alvo = q->ester; if (alvo < -q->ester) alvo = -q->ester; c->ester += (alvo - c->ester) * (1 - expf(-k * dt)); }
    if (mao && fabsf(frente) > 6) c->drif += dt * 5; else c->drif -= dt * (!(t & PAD_CROSS) ? 1.6f : fabsf(lado) > 1.5f ? .35f : 2.5f); if (c->drif < 0) c->drif = 0; if (c->drif > 1) c->drif = 1;
    d.ester = c->ester; d.motor = motor; d.freio = freio; d.mao = mao; d.livre = .09f + .62f * c->drif; if (freio <= 2.5f && q->trac < .1f && q->mu * q->gr < 1.02f && (t & PAD_CROSS)) d.livre += .14f; d.rola = c->cp.R[5] < .55f && (c->cp.bate || c->cp.ar > .05f) ? lx * 26 * (1 - corta_(lx * (c->cp.w[0] * c->cp.R[1] + c->cp.w[1] * c->cp.R[4] + c->cp.w[2] * c->cp.R[7]) / 2.4f)) : c->noAr ? lx * .8f : 0; /* de lado ou de rodas para o ar, balancar com o direcional desvira, como no GTA IV */
    corpoAnda(c, &d, dt); s = sinf(c->rumo); co = cosf(c->rumo); frente = c->vx * s + c->vz * co; lado = c->vx * co - c->vz * s; c->fax = c->cp.ax; c->fay = c->cp.ay;
    { float al = fabsf(frente) > 5 ? c->cp.solta * .8f : 0; if (mao && fabsf(frente) > 6) al += .6f; if (al < 0) al = 0; if (al > 1) al = 1; c->desl += (al - c->desl) * (1 - expf(-(al > c->desl ? 9 : 3) * dt)); }
    { float e_ = (fabsf(lado) - 1.8f) / 3, g_ = fabsf(frente) > 8 ? c->cp.frente * .22f : 0; if (mao && fabsf(frente) > 4) e_ += .8f; e_ += c->desl * .5f; if (g_ > .4f) g_ = .4f; if (g_ > e_) e_ = g_; if (freio > freioMax && fabsf(frente) > 9) e_ += .55f; if (c->noAr || c->cp.R[5] < .5f) e_ = 0; derrapa = e_ < 0 ? 0 : e_ > 1 ? 1 : e_; } }
#ifndef FIS82
/* r83: medidas de cada tipo para physics.c. Massa em toneladas (so conta nas batidas), peso na frente, altura do centro de massa, tracao na frente */
static void medidasCarro(int t, float ad, CarroFis *f, float *massa) {
    float pf = .53f, h = .50f, m = 1.55f, tr = 0, tras = 1.16f; const Tipo *k = &tipos[t]; float L = k->roda[0][1] - k->roda[2][1]; int q; for (q = 0; q < 4; q++) if (fabsf(k->roda[q][1] - k->roda[0][1]) > .5f) L = fabsf(k->roda[q][1] - k->roda[0][1]); if (L < 1.8f || L > 9) L = 2.7f;
    switch (t) {
        case T_INFERNUS: case T_TURISMO: case T_SUPERGT: pf = .43f; h = .40f; m = 1.4f; tras = 1.22f; break; /* motor no meio */
        case T_COMET: pf = .40f; h = .44f; m = 1.4f; tras = 1.24f; break; case T_SULTAN: case T_SULTANRS: tr = .45f; h = .46f; m = 1.45f; break; /* quatro rodas */
        case T_BANSHEE: case T_COQUETTE: case T_FELTZER: pf = .50f; h = .43f; m = 1.5f; break; case T_FUTO: pf = .52f; h = .46f; m = 1.0f; tras = 1.05f; break; /* leve e solto de traseira */
        case T_SABRE: case T_DUKES: case T_VIGERO: case T_STALION: case T_BUCCANEER: case T_RUINER: case T_FACTION: pf = .56f; h = .53f; m = 1.75f; tras = 1.05f; break;
        case T_CAVALCADE: case T_PATRIOT: case T_LANDSTALKER: case T_HUNTLEY: case T_REBLA: case T_RANCHER: case T_BOBCAT: pf = .53f; h = .78f; m = 2.4f; tr = .4f; break;
        case T_PONY: case T_BURRITO: case T_SPEEDO: case T_AMBUL: case T_NOOSE: case T_POLPATRIOT: case T_MOONBEAM: case T_MINIVAN: pf = .55f; h = .80f; m = 2.5f; break;
        case T_MULE: case T_STEED: case T_BOXVILLE: case T_BENSON: case T_YANKEE: case T_STOCKADE: case T_MRTASTY: case T_BLINDADO: case T_BLINDPOL: pf = .48f; h = 1.05f; m = 6; break;
        case T_BOMBEIRO: case T_BIFF: case T_PACKER: case T_PHANTOM: case T_FLATBED: case T_TRASH: case T_BUS: pf = .45f; h = 1.15f; m = 11; break;
        case T_BLISTA: case T_DILETTANTE: case T_INGOT: case T_HAKUMAI: case T_PRIMO: case T_PREMIER: case T_PERENNIAL: case T_HABANERO: case T_SOLAIR: case T_FEROCI: case T_VINCENT: pf = .60f; h = .52f; m = 1.3f; tr = 1; tras = 1.14f; break; /* tracao na frente: abre a curva com gas */
    }
    *massa = m; if (f) *f = (CarroFis){L, L * (1 - pf), L * pf, h, 15.0f * ad, L * L * .27f, 10.5f, 13.5f, tras, tr, .62f, 2.1f * .0006f, .08f}; }
static u8 toqueRoda[2] = {2, 2}; /* rodas do jogador no chao, frente e tras (nunca menos de uma: o chao convertido tem furos) */
static void dirige(Carro *c, float lx, u16 t, float dt) {
    float vm_, ac_, ad_, massa_; CarroFis fis; CarroEst e; int meu = dirigindo >= 0 && c == &car[dirigindo]; desempenho(c->tipo, &vm_, &ac_, &ad_); medidasCarro(c->tipo, ad_, &fis, &massa_); if (c->molhou) t &= ~(PAD_CROSS | PAD_SQUARE); /* motor afogado: so rola */
    const float marchas = 5, acelMax = 9 * ac_, freioMax = 11.5f;
    float s = sinf(c->rumo), co = cosf(c->rumo);
    float frente = c->vx * s + c->vz * co, lado = c->vx * co - c->vz * s, motor = 0, freio = 0;
    float vmax = tetoVel(), u; if (vmax > VMAX * vm_) vmax = VMAX * vm_; u = fabsf(frente) / vmax; if (u > 1) u = 1; if (fabsf(frente) > vmax) { float ex = fabsf(frente) - vmax, m = 9 * dt; if (ex > m) ex = m; frente -= frente > 0 ? ex : -ex; } /* acima do teto: freia no maximo 9 m/s2, sem tranco */
    int marcha = (int)(u * marchas); if (marcha >= (int)marchas) marcha = (int)marchas - 1;
    float torque = 1.25f - .55f * marcha / marchas;
    float forca_ = c->dano > .97f ? 0 : c->dano > .45f ? 1 - (c->dano - .45f) * 1.1f : 1;
    if (t & PAD_CROSS) motor = acelMax * torque * (1 - u * u) * forca_;
    int mao = (t & PAD_R1) != 0;
    if (t & PAD_SQUARE) { if (frente > .5f || mao) freio = freioMax; else motor = -acelMax * .6f * (1 + frente / 10) * forca_; }
    else if (t & PAD_CIRCLE) freio = freioMax * 1.25f;
    else if (!(t & PAD_CROSS)) freio = mao ? freioMax * .6f : 2.5f;
    /* direcao: o volante anda com velocidade propria, mais calmo quanto mais rapido o carro; solto, volta ao centro. De lado, as rodas da frente seguem sozinhas parte do caminho do carro, como num carro de verdade */
    lx *= .55f + .45f * fabsf(lx); /* toque leve no analogico: correcao fina */
    { float au = fabsf(frente), b = au > 5 && frente > 0 ? atan2f(lado, au) : 0, alvo = -lx * fisicaEstercoMax(&fis, frente), q = fabsf(b) - .05f, k = fabsf(lx) < .1f ? 9 : alvo * c->ester < 0 ? 10 : 8.5f / (1 + au * .025f); if (q < 0) q = 0; if (q > .45f) q = .45f; alvo += (b < 0 ? -q : q) * .75f; if (alvo > fis.ester) alvo = fis.ester; if (alvo < -fis.ester) alvo = -fis.ester; c->ester += (alvo - c->ester) * (1 - expf(-k * dt)); }
    e.u = frente; e.v = lado; e.r = c->giro; e.rumo = 0; e.ax = c->fax; e.ay = c->fay; e.toqueF = meu ? toqueRoda[0] * .5f : 1; e.toqueR = meu ? toqueRoda[1] * .5f : 1; e.solta = e.frente = -1; if (mao && fabsf(frente) > 6) c->drif += dt * 5; else c->drif -= dt * (!(t & PAD_CROSS) ? 1.6f : fabsf(lado) > 1.5f ? .35f : 2.5f); if (c->drif < 0) c->drif = 0; if (c->drif > 1) c->drif = 1; /* o freio de mao abre a derrapagem; com gas ela continua, sem gas o pneu volta a pegar */
    e.livre = .09f + .62f * c->drif; if (freio <= 2.5f && fis.tras < 1.1f && fis.trac < .1f && (t & PAD_CROSS)) e.livre += .16f; /* muscle: o gas tambem solta a traseira */
    if (dt > 0) fisicaPasso(&fis, &e, c->ester, motor, freio, mao, dt);
    if (e.r > 3.2f) e.r = 3.2f; if (e.r < -3.2f) e.r = -3.2f; frente = e.u; lado = e.v; c->giro = e.r; c->fax = e.ax; c->fay = e.ay; c->rumo += e.rumo;
    { float al = fabsf(frente) > 5 ? e.solta * .8f : 0; if (mao && fabsf(frente) > 6) al += .6f; if (al < 0) al = 0; if (al > 1) al = 1; c->desl += (al - c->desl) * (1 - expf(-(al > c->desl ? 9 : 3) * dt)); }
    if (dt > 0) { /* carroceria na mola: a forca de verdade dos pneus inclina na curva, mergulha na freada e empina na arrancada; carro alto e macio inclina mais que esportivo */
        float mole = fis.h / .5f, ar = -e.ay * .0088f * mole + inclinaRoda(c), ap = -e.ax * .0072f * mole; c->vAnt = frente; /* roA: uma roda na guia inclina a carroceria */
        if (ar > .15f) ar = .15f; if (ar < -.15f) ar = -.15f; if (ap > .09f) ap = .09f; if (ap < -.09f) ap = -.09f;
        c->balRv += ((ar - c->balR) * 70 / mole - c->balRv * 6.5f) * dt; c->balR += c->balRv * dt; c->balPv += ((ap - c->balP) * 80 / mole - c->balPv * 7) * dt; c->balP += c->balPv * dt; }
    { float e_ = (fabsf(lado) - 1.8f) / 3, f_ = fabsf(frente) > 8 ? e.frente * .22f : 0; if (mao && fabsf(frente) > 4) e_ += .8f; e_ += c->desl * .5f; if (f_ > .4f) f_ = .4f; if (f_ > e_) e_ = f_; /* a frente escapando tambem canta */ if (freio > freioMax && fabsf(frente) > 9) e_ += .55f; derrapa = e_ < 0 ? 0 : e_ > 1 ? 1 : e_; }
    s = sinf(c->rumo); co = cosf(c->rumo);
    c->vx = frente * s + lado * co; c->vz = frente * co - lado * s;
    c->x += c->vx * dt; c->z += c->vz * dt;
}
#else /* bancada: a conta da r82, para comparar */
static void medidasCarro(int t, float ad, CarroFis *f, float *massa) { (void)t; (void)ad; (void)f; *massa = 1; }
static void dirige(Carro *c, float lx, u16 t, float dt) {
    float vm_, ac_, ad_; desempenho(c->tipo, &vm_, &ac_, &ad_); if (c->molhou) t &= ~(PAD_CROSS | PAD_SQUARE); /* motor afogado: so rola */
    const float arrasto = 2.1f /* etapa E: ~5% mais resistencia do ar, como fez o GTA III para o mapa acompanhar */, aderencia = .92f * ad_, perda = .88f, marchas = 5, acelMax = 9 * ac_, freioMax = 11.5f, estercio = .64f;
    float s = sinf(c->rumo), co = cosf(c->rumo);
    float frente = c->vx * s + c->vz * co, lado = c->vx * co - c->vz * s, motor = 0, freio = 0;
    float vmax = tetoVel(), u; if (vmax > VMAX * vm_) vmax = VMAX * vm_; u = fabsf(frente) / vmax; if (u > 1) u = 1; if (fabsf(frente) > vmax) { float ex = fabsf(frente) - vmax, m = 9 * dt; if (ex > m) ex = m; frente -= frente > 0 ? ex : -ex; } /* acima do teto: freia no maximo 9 m/s2, sem tranco */
    int marcha = (int)(u * marchas); if (marcha >= (int)marchas) marcha = (int)marchas - 1;
    float torque = 1.25f - .55f * marcha / marchas;
    float forca_ = c->dano > .97f ? 0 : c->dano > .45f ? 1 - (c->dano - .45f) * 1.1f : 1;
    if (t & PAD_CROSS) motor = acelMax * torque * (1 - u * u) * forca_;
    int mao = t & PAD_R1;
    if (t & PAD_SQUARE) { if (frente > .5f || mao) freio = freioMax; else motor = -acelMax * .6f * (1 + frente / 10) * forca_; }
    else if (t & PAD_CIRCLE) freio = freioMax * 1.25f;
    else if (!(t & PAD_CROSS)) freio = mao ? freioMax * .6f : 2.5f;
    lx *= .55f + .45f * fabsf(lx); /* toque leve no analogico: correcao fina */
    c->ester += (-lx * estercio / (1 + fabsf(frente) * .05f) - c->ester) * (1 - expf(-(fabsf(lx) < .1f ? 10 : 7.5f) * dt));
    frente += (motor - frente * fabsf(frente) * arrasto * .0006f - frente * .08f) * dt;
    if (freio > 0) { float f = (freio + (mao ? 3 : 0)) * dt; frente = fabsf(frente) <= f ? 0 : frente - (frente > 0 ? f : -f); }
    float limite = aderencia * 16;
    if (fabsf(lado) > 3.5f) limite *= perda;
    /* derrapagem: o freio de mao solta a traseira; com gas e volante ela continua solta por um instante depois de largar o botao, e dai o pneu volta a pegar aos poucos */
    { float a_ = fabsf(frente), l_ = fabsf(lado); if (mao && a_ > 6) c->desl += dt * 4.5f; else if (l_ > 1.6f && a_ > 5) c->desl -= dt * ((t & PAD_CROSS) ? .55f : 1.3f); else c->desl -= dt * 3; if (c->desl < 0) c->desl = 0; if (c->desl > 1) c->desl = 1; limite *= 1 - .70f * c->desl; if (c->desl > .1f && (t & PAD_CROSS)) motor += l_ * .55f * c->desl; /* o que a lateral rouba, o motor devolve: o carro nao morre no meio da curva */ }
    float puxa = lado * 9 * dt, maximo = limite * dt;
    if (puxa > maximo) puxa = maximo;
    if (puxa < -maximo) puxa = -maximo;
    lado -= puxa;
    c->rumo += c->giro * dt; c->giro *= 1 - 2.2f * dt;
    float giro = frente / 2.7f * tanf(c->ester) * (1 + .55f * c->desl), teto = limite / (fabsf(frente) + 1) * (1.3f + 5.2f * c->desl); { float b_ = atan2f(lado, fabsf(frente) + .5f), f_ = 1 - (fabsf(b_) - .62f) * 2.6f; if (giro * lado * frente < 0 && f_ < 1) giro *= f_ < 0 ? 0 : f_; /* angulo grande demais: nao deixa rodar */ if (giro * lado * frente > 0) teto *= 1.5f; /* contraesterco responde na hora */ }
    if (giro > teto) giro = teto;
    if (giro < -teto) giro = -teto;
    c->rumo += giro * dt;
    if (c->desl > 0) { float g_ = giro * dt * c->desl * .9f, f0 = frente; frente = f0 * cosf(g_) + lado * sinf(g_); lado = lado * cosf(g_) - f0 * sinf(g_); } /* pneu solto: a carroceria gira e a velocidade continua na direcao em que ia (sem derrapar, as duas giram juntas, como antes) */
    if (dt > 0) { /* suspensao com mola (como no San Andreas): inclina na curva, mergulha na freada, empina na arrancada e balanca de volta */
        float ar = giro * frente * -.014f + inclinaRoda(c), ap = (frente - c->vAnt) / dt * -.0095f; c->vAnt = frente; /* roA: uma roda na guia inclina a carroceria */
        if (ar > .13f) ar = .13f; if (ar < -.13f) ar = -.13f; if (ap > .085f) ap = .085f; if (ap < -.085f) ap = -.085f;
        c->balRv += ((ar - c->balR) * 70 - c->balRv * 6.5f) * dt; c->balR += c->balRv * dt; c->balPv += ((ap - c->balP) * 80 - c->balPv * 7) * dt; c->balP += c->balPv * dt; } { float e_ = (fabsf(lado) - 1.8f) / 3; if (mao && fabsf(frente) > 4) e_ += .8f; e_ += c->desl * .5f; if (freio > freioMax && fabsf(frente) > 9) e_ += .55f; derrapa = e_ < 0 ? 0 : e_ > 1 ? 1 : e_; }
    s = sinf(c->rumo); co = cosf(c->rumo);
    c->vx = frente * s + lado * co; c->vz = frente * co - lado * s;
    c->x += c->vx * dt; c->z += c->vz * dt;
}
#endif
/* bancada: o carro sozinho num plano sem fim, sem mapa nem parede */
void carroPlano(int tipo, float v) { Carro *c = &car[0]; memset(c, 0, sizeof *c); c->tipo = tipo; c->vz = v; c->vivo = 1; } void carroPlanoAnda(float lx, u16 t, float dt, float *o) { Carro *c = &car[0];
#ifdef FIS83
    dirige(c, lx, t, dt);
#else
    planoLiso = 1; if (!c->rig) { c->y = 0; corpoComeca(c); } dirigeCorpo(c, lx, t, dt); planoLiso = 0; c->balR = -asinf(c->cp.R[3]); c->balP = c->arfa;
#endif
 o[0] = c->x; o[1] = c->z; o[2] = c->rumo; o[3] = sqrtf(c->vx * c->vx + c->vz * c->vz); o[4] = atan2f(c->vx * cosf(c->rumo) - c->vz * sinf(c->rumo), fabsf(c->vx * sinf(c->rumo) + c->vz * cosf(c->rumo)) + .01f); o[5] = c->ester; o[6] = c->balR; o[7] = c->balP; }
u16 pedais(u16 t);
/* emergency.c: dirige um carro como o jogador (direcao e pedais), com parede e chao */
void carroGuia(int i, float lx, u16 t, float dt) { Carro *c = &car[i]; if (!c->vivo) { guiado_[i] = 0; return; } if (BIKE(i)) { bikeDrive(i, lx, t, dt); return; } guiado_[i] = 1; c->trafego = 0; dirige(c, lx, t, dt); bateParede(c); assenta(c, -1e9); }
void carroLarga(int i) { guiado_[i] = 0; }
static int afunda(Carro *c, float dt);
/* r87: freio do transito (para a luz) e sujeira: junta com a distancia rodada, quatro vezes mais depressa fora das ruas (terra, grama, areia), e so sai na lavagem ou na oficina */
static void carrosUso(float dt) { int i; for (i = 0; i < NC; i++) { Carro *c = &car[i]; float v; if (!c->vivo) continue; v = sqrtf(c->vx * c->vx + c->vz * c->vz); if (dt > 0) { if ((v - c->vF) / dt < -1.5f) c->brk = .3f; else if (c->brk > 0) c->brk -= dt; } c->vF = v; if (i == dirigindo && c->rig < 2 && v > 1 && !c->noAr && c->lama < 1) { static float k_ = 1, t_; if ((t_ -= dt) < 0) { t_ = .5f; k_ = alturaRua(c->x, c->z, c->y + 1) > -1e8f && ultimoRuaD2 < 15 * 15 ? 1 : 4; } c->lama += v * dt * k_ / 7000; if (c->lama > 1) c->lama = 1; } } }
void carrosAnda(float dt) {
    carrosUso(dt);
    carroTexAnda(dt);
    static int vez; int i;
    if (!nmal || interior) return;
    posto = 1; vez++; carrosParados = 0; jogadorFecha(); partsDebrisStep(dt);
    popula(vez);
    for (i = 0; i < NC; i++) {
        Carro *c = &car[i]; if (!c->vivo) continue;
        if (i != dirigindo && !BIKE(i) && !c->caca && c->funda == 0 && c->vx * c->vx + c->vz * c->vz < .3f && ((vez + i) & 15) == 0 && c->y < .6f) { int k_ = chunkEm((int)floorf(c->x / T), (int)floorf(-c->z / T)); float t_ = chao(c->x, c->z, 50); if ((k_ < 0 || colEst[k_] == 2) && t_ < -1.15f) { c->vivo = 0; continue; } } /* carro parado que nasceu na agua: sai */
        if (i != dirigindo && (invalido(c->x) || invalido(c->z) || invalido(c->y) || c->y < -70)) { c->vivo = 0; continue; }
        partsStep(c, dt);
        { float p_ = (c->vx * sinf(c->rumo) + c->vz * cosf(c->rumo)) / tipos[c->tipo].raio * dt, q_; if (p_ > .52f) p_ = .52f; if (p_ < -.52f) p_ = -.52f; /* aro de cinco raios: girando mais que isso por quadro ele parece andar para tras */ q_ = p_; if (i == dirigindo) { extern u16 botoesG; u16 b_ = pedais(botoesG); if (b_ & PAD_R1) q_ = 0; /* freio de mao trava as de tras */ else if ((botoesG & PAD_R2) && (botoesG & PAD_L2)) q_ = .5f; /* queimando pneu */ else if (c->noAr && (b_ & PAD_CROSS)) p_ = q_ = .5f; }
          c->rola = fmodf(c->rola + p_, 2 * PI); c->rolaT = fmodf(c->rolaT + q_, 2 * PI); }
        if (i == dirigindo) continue; if (frozen_[i]) { c->vx = c->vz = c->giro = 0; continue; }
        if (c->rig) { if (guiado_[i] || c->trafego) c->rig = 0; else { if (c->funda != 0 || (c->rig == 1 && c->vx * c->vx + c->vz * c->vz > .3f && afunda(c, dt))) { c->rig = 0; c->trafego = 0; if (c->y < -9) c->vivo = 0; continue; } corpoSolto(c, dt); continue; } }
        if (c->noAr) { float g_ = chao(c->x, c->z, c->y + .9f); c->vy -= 12 * dt; c->x += c->vx * dt; c->z += c->vz * dt; c->y += c->vy * dt; c->rumo += c->giro * dt; c->arfa += c->tomba * dt; if (c->arfa > .8f) c->arfa = .8f; if (c->arfa < -.8f) c->arfa = -.8f; c->balR += c->balRv * dt; if (c->balR > .5f) c->balR = .5f; if (c->balR < -.5f) c->balR = -.5f; bateParede(c); if (g_ < -1e8f) g_ = c->y < -6 ? 1e9f : -1e9f; /* r76: jogado para cima por uma explosao */
            if (c->y <= g_) { float v_ = -c->vy; if (g_ > 1e8f) { c->vivo = 0; continue; } c->y = g_; c->giro *= .5f; if (v_ > 3) somEm("batida", v_ > 8 ? 90 : 50, c->x, c->z); if (v_ > 4.5f) { c->vy = v_ * .24f; c->tomba *= -.4f; c->arfa *= .4f; c->balRv *= -.4f; c->vx *= .7f; c->vz *= .7f; } else { c->noAr = 0; c->vy = 0; c->tomba = 0; } } continue; }
        if (c->balR != 0) { c->balRv += (-c->balR * 70 - c->balRv * 8) * dt; c->balR += c->balRv * dt; if (fabsf(c->balR) < .002f && fabsf(c->balRv) < .02f) c->balR = c->balRv = 0; } /* a lataria volta ao lugar balancando */
        if (c->funda != 0 || (c->vx * c->vx + c->vz * c->vz > .3f && !c->trafego)) { if (afunda(c, dt)) { c->trafego = 0; if (c->y < -9) c->vivo = 0; continue; } }
        if (c->trafego && (c->fora & 1)) { float k_ = expf(-6 * dt); c->vx *= k_; c->vz *= k_; c->x += c->vx * dt; c->z += c->vz * dt; c->giro = 0; if ((vez + i) % 30 == 0) assenta(c, -1e9f); continue; } /* o motorista desceu: a viatura espera parada */
        if (c->trafego) { diagQuadros++; transita(c, i, dt, vez); continue; }
        if (guiado_[i]) continue; /* ambulancia ou bombeiros: dirigidos por emergency.c */
        float v2 = c->vx * c->vx + c->vz * c->vz;
        if (v2 < .01f && fabsf(c->giro) < .02f) { c->vx = c->vz = c->giro = 0; if ((vez + i) % 40 == 0) { float rua = alturaRua(c->x, c->z, c->y); assenta(c, rua > -1e8 && c->y > rua + 1 && c->y < rua + 5 ? rua : -1e9); } continue; }
        float vel = sqrtf(v2), nova = vel - 7 * dt; if (nova < 0) nova = 0;
        if (vel > 0) { c->vx *= nova / vel; c->vz *= nova / vel; }
        c->x += c->vx * dt; c->z += c->vz * dt; c->rumo += c->giro * dt; c->giro *= 1 - 2.2f * dt;
        bateParede(c);
        assenta(c, -1e9);
    }
    bateCarros(); bateCarros(); /* duas passadas: fila de carros nao sobra encavalada */ bateSolidos();
}
/* carro na agua: cai da beira, boia um instante de nariz para baixo e vai para o fundo; ai some. 1 = quem manda no carro e a agua */
int aguaEm(float x, float z), aguaPiso(float x, float z, float y); void ondas(float x, float z, int forte);
static int marEm(const Carro *c) { float v = sqrtf(c->vx * c->vx + c->vz * c->vz), ux = sinf(c->rumo), uz = cosf(c->rumo); int k; if (v > 1) { ux = c->vx / v; uz = c->vz / v; } /* mar de verdade, nao buraco do mapa: agua tambem adiante */
    if (!aguaEm(c->x, c->z)) return 0; for (k = 1; k <= 3; k++) if (!aguaEm(c->x + ux * k * 4, c->z + uz * k * 4)) return 0; return 1; }
/* r85: lago, chafariz: o fundo e chao de verdade. A agua segura o carro, mata o motor acima do para-choque e, funda, tira o motorista */
static float submT; static int submI = -1; float carroSubmerso(int i) { return i >= 0 && i == submI ? submT : 0; }
static void noLago(Carro *c, float dt) { float lakeLevel(float, float, float), l = lakeLevel(c->x, c->z, c->y), h = l - c->y, v, k; int i = c - car, meu = i == dirigindo; if (meu && submI != i) { submI = i; submT = 0; }
    if (l < -1e8f || h < .12f || chao(c->x, c->z, l + .35f) > l - .04f) { if (meu) submT = 0; return; } v = sqrtf(c->vx * c->vx + c->vz * c->vz); k = h > 1.2f ? 1.2f : h; k = expf(-(k * 1.1f + k * v * .07f) * dt); c->vx *= k; c->vz *= k; c->giro *= k;
    if (h > .72f && !c->molhou) { c->molhou = 1; if ((c->x - px) * (c->x - px) + (c->z - pz) * (c->z - pz) < 45 * 45) som("agua", 110); }
    if (meu) submT = h > 1.45f ? submT + dt : 0;
    if (v > 1.2f && ((quadroN + i * 5) & 7) == 0 && (c->x - px) * (c->x - px) + (c->z - pz) * (c->z - pz) < 45 * 45) { ondas(c->x + sinf(c->rumo) * 1.7f, c->z + cosf(c->rumo) * 1.7f, v > 5); if (meu && v > 4) som("agua", 30); } }
static int afunda(Carro *c, float dt) {
    if (c->y > 1.2f && c->funda == 0) noLago(c, dt);
    float dx = c->x - px, dz = c->z - pz, d = sqrtf(dx * dx + dz * dz); int perto = d < 45;
    if (c->funda == 0) {
        float h; if (c->y < -1.5f || c->y > 60) return 0; if (c->y < .9f ? !aguaPiso(c->x, c->z, c->y) : chao(c->x, c->z, c->y + 1.2f) > c->y - 1.5f || !marEm(c)) return 0;
        h = chao(c->x, c->z, c->y + 1.2f); if (h > c->y - 1.2f && h > .06f) return 0; { float l_, a_, b_; if (c->y < -.3f && pista(c->x, c->z, c->y, &l_, &a_, &b_) > -3 && l_ < 7) return 0; } /* rampa de tunel */
        c->funda = -1; c->vy = 0; c->molhou = 1; }
    c->giro *= 1 - 1.5f * dt; c->rumo += c->giro * dt;
    if (c->funda < 0) { c->vy -= 14 * dt; c->x += c->vx * dt; c->z += c->vz * dt; c->y += c->vy * dt; c->arfa += (-.45f - c->arfa) * (1 - expf(-1.2f * dt)); if (c->y > -.2f) return 1; if (!aguaEm(c->x, c->z)) { c->funda = 0; return 0; }
        c->funda = .01f; if (perto) { som("agua", 110); ondas(c->x, c->z, 1); ondas(c->x + sinf(c->rumo) * 1.6f, c->z + cosf(c->rumo) * 1.6f, 1); } if (c->vy < -7) c->vy = -7; }
    c->funda += dt; { float k = 1 - expf(-1.6f * dt), alvo = c->funda < 1.6f ? -.35f : -.35f - (c->funda - 1.6f) * (.28f + .10f * (c->funda - 1.6f)); static float onda; /* boia, enche de agua e desce cada vez mais depressa */
        c->vx -= c->vx * k; c->vz -= c->vz * k; c->x += c->vx * dt; c->z += c->vz * dt; bateParede(c); c->vy += ((alvo - c->y) * 7 - c->vy * 3) * dt; c->y += c->vy * dt;
        c->arfa += ((c->funda < 1.6f ? -.12f : -.42f) + sinf(c->funda * 2.1f) * .03f - c->arfa) * (1 - expf(-.9f * dt)); c->balR = sinf(c->funda * 1.7f) * .05f;
        if (perto && c->y > -2.6f && (onda -= dt) < 0) { onda = .45f; ondas(c->x + sinf(quadroN * .7f) * 1.2f, c->z + cosf(quadroN * .9f) * 1.4f, c->funda < 3); if (c->funda > 1.6f) som("agua", 25); } }
    return 1;
}
void carroRodaGira(int i, float d) { if (i >= 0 && i < NC) { car[i].rolaT += d; car[i].rola += d; } } /* cenas: roda girando sem a fisica */ int carroNoAr(int i) { return car[i].noAr; } /* teste */ int corTeste(int t) { return corDe(t); } int romanTeste(void) { return T_ROMAN; } int carroMolhado(int i) { return car[i].molhou; } float carroRoda(int i) { return car[i].rolaT; }
void carroPintaServico(int i, int cor) { if (i >= 0 && i < NC && car[i].vivo) car[i].cor = cor % 14; } int carroCorServico(int i) { return i >= 0 && i < NC ? car[i].cor : 0; } /* oficina de pintura (car_wash.c) */
void carroLava(int i, float q) { if (i >= 0 && i < NC && car[i].vivo && car[i].lama > q) car[i].lama = q; } float carroLama(int i, float q) { if (q >= 0) car[i].lama = q; return car[i].lama; }
void carroConserta(int i) { if (i < 0 || i >= NC || !car[i].vivo) return; car[i].dano = 0; car[i].lama = 0; car[i].namassa = 0; car[i].molhou = 0; car[i].luz = 0; car[i].falha = 0; car[i].tank = 0; car[i].flat = car[i].noBurst = 0; car[i].vid = car[i].solta = car[i].sem = car[i].marcas = 0; memset(car[i].vh, 0, sizeof car[i].vh); car[i].mala = car[i].porta3 = car[i].porta4 = 0; fogoCarroNovo(i); }
int carroAfundando(int i) { return i >= 0 && i < NC && car[i].vivo && car[i].funda != 0; } float carroFunda(int i) { return i >= 0 && i < NC ? car[i].funda : 0; }
int carrosDiag(char *s) {
    int i, o = sprintf(s, "semaforos %d, passagens por semaforo %d em %d quadros-carro\n", nsems, diagPerto, diagQuadros);
    for (i = 0; i < NT; i++) { Carro *c = &car[i]; o += sprintf(s + o, "  %d vivo %d trafego %d  %.0f %.0f %.1f  v %.1f\n", i, c->vivo, c->trafego, c->x, c->z, c->y, sqrtf(c->vx * c->vx + c->vz * c->vz)); }
    return o;
}
void carroSolta(int i) {
    Carro *c = &car[i]; int n, m = -1; float md = 1e18f;
    for (n = 0; n < nnos; n++) { if (!nos[n].n) continue; float dx = nos[n].x * .25f - c->x, dz = nos[n].z * .25f - c->z, d = dx * dx + dz * dz; if (d < md) { md = d; m = n; } }
    if (m < 0) return;
    c->de = m; { int k5, w5 = 0; float t5 = -1e9f; for (k5 = 0; k5 < nos[m].n; k5++) { int q5 = lig[nos[m].ini + k5]; float a5 = (nos[q5].x - nos[m].x) * .25f, b5 = (nos[q5].z - nos[m].z) * .25f, n5 = notaRua(m, k5) + (a5 * sinf(c->rumo) + b5 * cosf(c->rumo)) / (sqrtf(a5 * a5 + b5 * b5) + .1f); if (n5 > t5) { t5 = n5; w5 = k5; } } c->no = lig[nos[m].ini + w5]; } c->trafego = 1; c->aberta = 0;
}
void carroChama(void) {
    int i, n, m = -1; float md = 1e18f;
    for (n = 0; n < nnos; n++) { if (!nos[n].n) continue; float dx = nos[n].x * .25f - px, dz = nos[n].z * .25f - pz, d = dx * dx + dz * dz; if (d > 64 && d < md) { md = d; m = n; } }
    if (m < 0) return;
    for (i = 0; i < NT; i++) if (i != dirigindo && !car[i].caca) break;
    if (i == NT) return;
    novoCarro(&car[i], T_TAXI, nos[m].x * .25f, nos[m].z * .25f, nos[m].y / 16.0f, atan2f(px - nos[m].x * .25f, pz - nos[m].z * .25f), 0);
}
/* menu de teste: poe um carro de verdade num lugar livre perto do jogador, com a roda na rua e sem tocar em parede, carro ou gente */
static int carroUlt_ = -1; int carroUltimo(void) { return carroUlt_; } /* teste: o carro criado por ultimo */
int carroCria(int tipo) {
    float d, y; int k, i, m = -1; float md = -1; if (tipo >= nmal || !carroPedeJa(tipo)) return 0;
    for (i = 0; i < NC; i++) { if (i == dirigindo || car[i].caca || mCar[i]) continue; float dx = car[i].x - px, dz = car[i].z - pz, q = car[i].vivo ? dx * dx + dz * dz : 1e12f; if (q > md) { md = q; m = i; } }
    if (m < 0) return 0;
    for (d = 5.5f; d < 32; d += 1.5f) for (k = 0; k < 16; k++) {
        float g = yaw + ((k & 1) ? 1 : -1) * ((k + 1) >> 1) * PI / 8, x = px + sinf(g) * d, z = pz + cosf(g) * d; if (solo(x, z) != 3 || !livre(x, z)) continue;
        y = chao(x, z, py + 1.5f); if (y < -1e8 || fabsf(y - py) > 1.5f) continue;
        Carro velho = car[m]; int r;
        for (r = 0; r < 4; r++) {
            float ax, az; Carro *c = &car[m]; carroUlt_ = m; novoCarro(c, tipo, x, z, y, yaw + r * PI / 4, 0); c->y = y; ax = c->x; az = c->z; c->vx = sinf(c->rumo) * .01f; c->vz = cosf(c->rumo) * .01f; bateParede(c);
            if (fabsf(c->x - ax) + fabsf(c->z - az) < .01f) { c->vx = -c->vx; c->vz = -c->vz; bateParede(c); if (fabsf(c->x - ax) + fabsf(c->z - az) < .01f) { c->vx = c->vz = 0; posto = 1; return 1; } }
        }
        car[m] = velho;
    }
    return 0;
}
/* a car at an exact place, for a mission: the farthest free one gives way and whoever stands there leaves */
int carroNoLugar(int tipo, float x, float y, float z, float r) {
    int i, m = -1; float md = -1; if (tipo >= nmal || !carroPedeJa(tipo)) return -1; for (i = 0; i < NC; i++) { float dx = car[i].x - x, dz = car[i].z - z, q = car[i].vivo ? dx * dx + dz * dz : 1e12f; if (i == dirigindo || car[i].caca || mCar[i]) continue; if (car[i].vivo && q < 49) { car[i].vivo = 0; q = 1e12f; } if (q > md) { md = q; m = i; } }
    if (m < 0) return -1; carroUlt_ = m; novoCarro(&car[m], tipo, x, z, y, r, 0); car[m].usado = 1; car[m].lama = 0; posto = 1; return m;
}
float carroPe(int i) { return i >= 0 && i < NC && car[i].vivo && car[i].rig ? car[i].cp.R[5] : 1; } /* 1 on its wheels, 0 on its side, -1 on the roof */
#ifndef LEVE
/* bench only: the way along the streets between two places */
int roadPath(float x0, float z0, float x1, float z1, float (*o)[2], int max) {
    int i, a = -1, b = -1, h = 0, t = 0, n = 0; float da = 1e18f, db = 1e18f; s16 *prev; u16 *q; for (i = 0; i < nnos; i++) if (nos[i].n) { float x = nos[i].x * .25f, z = nos[i].z * .25f, u = (x - x0) * (x - x0) + (z - z0) * (z - z0), v = (x - x1) * (x - x1) + (z - z1) * (z - z1); if (u < da) { da = u; a = i; } if (v < db) { db = v; b = i; } }
    if (a < 0 || !(prev = malloc(nnos * 4))) return 0; q = (u16 *)prev + nnos; memset(prev, 255, nnos * 2); prev[b] = b; q[t++] = b; while (h < t && prev[a] < 0) { int u = q[h++]; for (i = 0; i < nos[u].n; i++) { int w = lig[nos[u].ini + i]; if (prev[w] < 0) { prev[w] = u; q[t++] = w; } } }
    if (prev[a] >= 0) for (i = a; n < max; i = prev[i]) { o[n][0] = nos[i].x * .25f; o[n++][1] = nos[i].z * .25f; if (i == b) break; } free(prev); return n;
}
#endif
int carrosPortas(void) { int i, n = 0; for (i = 0; i < NC; i++) if ((car[i].x - px) * (car[i].x - px) + (car[i].z - pz) * (car[i].z - pz) < 100) n += car[i].aberta + car[i].aberta2; return n; }
void carroArfa(int i, float a) { car[i].arfa = a; } void carroYPoe(int i, float y) { car[i].y = y; car[i].vy = 0; } void carroVelTeste(int i, float vx, float vz) { car[i].vx = vx; car[i].vz = vz; } /* bancada */
int carrosN(void) { return posto ? NC : 0; }
int carroOcupado(int i) { return car[i].vivo && car[i].trafego && !(car[i].fora & 1); }
void carroMorre(int i) { if (BIKE(i)) { bikeKill(i); return; } statAdd(ST_WRECKED, 1); car[i].trafego = car[i].caca = 0; car[i].dano = 1; partsBlast(i); } float carroDanoDe(int i) { return car[i].dano; } float carroRumoDe(int i) { return BIKE(i) ? bk[i].r : car[i].rumo; }
/* ponto da rua onde os clipes de entrar e sair do jogo comecam e terminam: 80 cm para fora do banco e 55 para tras */
void carroEntrada(int i, float *x, float *z, float *y, float *r, float *alto) { Carro *c = &car[i]; Tipo *t = &tipos[c->tipo]; float s = sinf(c->rumo), co = cosf(c->rumo), a = t->banco[0] - .80f, b = t->banco[1] - .73f; *x = c->x - co * a + s * b; *z = c->z + s * a + co * b; *y = c->y; *r = c->rumo; *alto = t->banco[2] - t->solo - .61f; }
 float carroEster(int i) { return car[i].ester; } void motorista(int i, float x, float y, float z, float r);
/* cenas do menu de debug: a rua fica vazia e os carros da cena seguem a animacao */
void carrosCena(int liga) { int k; for (k = 0; k < NC; k++) car[k].vivo = 0; teste_ = liga; posto = 1; }
void carrosCenaAnda(float dt) { carroTexAnda(dt); }
void carroCenaPede(int tipo) { carroPedeJa(tipo); }
void carroCena(int k, int tipo, float x, float y, float z, float r) {
    Carro *c = &car[k]; float g, dx, dz; if (k >= NC || tipo >= nmal || mc[tipo].est != 2) return; if (!c->vivo || c->tipo != tipo) { novoCarro(c, tipo, x, z, y, r, 0); c->cor = tipo == T_ROMAN ? 4 : 1; }
    dx = x - c->x; dz = z - c->z; if (dx * dx + dz * dz < 9) c->rola += (dx * sinf(r) + dz * cosf(r)) / tipos[tipo].raio; (void)g; c->x = x; c->z = z; c->y = y + tipos[tipo].solo; c->rumo = r; c->vx = c->vz = 0; /* r77: a cena da a altura do meio do carro; colado no chao da rua ele ficava mais baixo que as pessoas e as cabecas furavam o teto */
}
void carroCenaAbre(int k, float esq, float dir, float mala) { if (k >= NC || !car[k].vivo) return; car[k].porta = esq; car[k].porta2 = dir; car[k].mala = mala; }
void carrosLimpa(void) { int k; for (k = 0; k < NC; k++) car[k].vivo = 0; teste_ = 0; } /* teste: volta ao transito normal */
int carrosNaRam(char *s) { int t, n = 0, o = 0; for (t = 0; t < nmal; t++) if (mc[t].est == 2) { n++; o += sprintf(s + o, " %d", t); } return n; }
int carroTipo(int i) { return car[i].tipo; }
/* tom do motor: esportivos mais agudos; furgoes, jipes e caminhoes mais graves */
float carroTom(int i) { static const float T_[NTIPO] = {[T_BANSHEE] = 1.22f, [T_SULTAN] = 1.14f, [T_FUTO] = 1.15f, [T_INFERNUS] = 1.34f, [T_COMET] = 1.26f, [T_SCHAFTER] = 1.06f, [T_SABRE] = .90f, [T_DUKES] = .88f, [T_VIGERO] = .86f, [T_BOBCAT] = .86f, [T_PONY] = .80f, [T_CAVALCADE] = .84f, [T_PATRIOT] = .76f, [T_LANDSTALKER] = .84f, [T_BURRITO] = .80f, [T_MINIVAN] = .92f, [T_MULE] = .64f, [T_AMBUL] = .74f, [T_BOMBEIRO] = .58f,
    [T_TURISMO] = 1.36f, [T_SUPERGT] = 1.28f, [T_COQUETTE] = 1.20f, [T_SULTANRS] = 1.20f, [T_FELTZER] = 1.14f, [T_DF8] = 1.10f, [T_BLISTA] = 1.10f, [T_RUINER] = .92f, [T_BUCCANEER] = .86f, [T_FACTION] = .86f, [T_VOODOO] = .84f, [T_STALION] = .86f, [T_PEYOTE] = .84f, [T_HUNTLEY] = .84f, [T_REBLA] = .90f, [T_RANCHER] = .82f, [T_HABANERO] = .92f, [T_STRETCH] = .84f, [T_SPEEDO] = .80f, [T_MOONBEAM] = .82f, [T_STEED] = .70f, [T_BOXVILLE] = .68f, [T_MRTASTY] = .72f, [T_BENSON] = .62f, [T_YANKEE] = .62f, [T_BIFF] = .56f, [T_PACKER] = .54f, [T_PHANTOM] = .52f, [T_FLATBED] = .56f, [T_TRASH] = .56f, [T_STOCKADE] = .62f, [T_NOOSE] = .90f, [T_BUS] = .54f}; float t = i >= 0 && i < NC ? T_[car[i].tipo] : 0; return t > 0 ? t : 1; }
void carroEstado(int i, float *x, float *z, float *vx, float *vz) { Carro *c = &car[i]; if (!c->vivo) { *x = *z = 1e6f; *vx = *vz = 0; return; } *x = c->x; *z = c->z; *vx = c->vx; *vz = c->vz; }
float carroDano(void) { int i; float m = 0; for (i = 0; i < NC; i++) if (car[i].dano > m) m = car[i].dano; return m; }
int carrosPerto(float x, float z) {
    int i, achou = -1; float melhor = 42; /* 6,5 m: o Niko anda ate o carro */
    for (i = 0; i < NC && nmal; i++) { if (!car[i].vivo || car[i].tipo == T_SUBWAY || carroQueima(i) || carroTombado(i)) continue; float dx = car[i].x - x, dz = car[i].z - z, d = dx * dx + dz * dz; if (d < melhor) { melhor = d; achou = i; } }
    return achou;
}
void carroPorta(int i, float *x, float *z, float *y, float *r) {
    Carro *c = &car[i]; float s = sinf(c->rumo), co = cosf(c->rumo);
    *x = c->x + co * 1.45f + s * .35f; *z = c->z - s * 1.45f + co * .35f; *y = c->y; *r = c->rumo;
    c->trafego = 0;
}
float carroVel(int i) { if (BIKE(i)) return sqrtf(bk[i].vx * bk[i].vx + bk[i].vz * bk[i].vz); return sqrtf(car[i].vx * car[i].vx + car[i].vz * car[i].vz); }
/* R2 acelera, L2 da re, L1 freio de mao, X freia: traduz para os comandos internos do carro e da moto */
u16 pedais(u16 t) { if ((t & PAD_L2) && (t & PAD_R2)) return PAD_SQUARE; /* queimando pneu: o carro fica parado */ return (t & PAD_R2 ? PAD_CROSS : 0) | (t & PAD_L2 ? PAD_SQUARE : 0) | (t & PAD_R1 ? PAD_R1 : 0) | (t & PAD_CROSS ? PAD_CIRCLE : 0); } /* R1: freio de mao (drift); L1 atira */
extern float tCam; /* segundos desde que o direcional da camera foi solto */
/* r79: a 80 km/h o carro anda ~75 cm por quadro e o alcance da colisao e de 28 cm: pulava parede fina e guarda-corpo. O para-choque confere tambem o meio do caminho; batendo de frente, o quadro acaba ali */
static void varreFrente(Carro *c, float x0, float z0) {
    float dx = c->x - x0, dz = c->z - z0, L = sqrtf(dx * dx + dz * dz), s = sinf(c->rumo), co = cosf(c->rumo), a, sobe; int n, q, k; const Tipo *tp = &tipos[c->tipo]; extern int ultC; if (L < .27f || L > 3 || !paredeTiras) return; dx /= L; dz /= L; n = (int)(L / .25f) + 1;
    a = (dx * s + dz * co < 0 ? -1 : 1) * (tp->hc - .2f) + tp->meio; sobe = a * sinf(c->arfa); if (sobe < 0 && (c->noAr || c->pouso > 0)) sobe = 0;
    for (q = 1; q < n; q++) { float x = x0 + dx * L * q / n, z = z0 + dz * L * q / n; for (k = -1; k <= 1; k++) { float l = k * (tp->hl - .16f), ax = x + s * a + co * l, az = z + co * a - s * l, bx = ax, bz = az, ex, ez, m; ultC = -9; paredes(&bx, c->y + sobe + .08f, &bz); ex = bx - ax; ez = bz - az; m = sqrtf(ex * ex + ez * ez); if (m < .004f || ex * dx + ez * dz > -.35f * m || paredeDeFaixa(ax, c->y, az, ex, ez)) continue; c->x = x; c->z = z; return; } } }
void carroDirige(int i, float lx, float rx, u16 t, float dt) {
    Carro *c = &car[i];
    void somVeiculo(int, float, float, float, int); if (afunda(c, dt)) { static float cyA; float cp = cosf(pit), y_; c->rig = 0; if (c->funda < .1f) cyA = c->y; cyA += (c->y - cyA) * (1 - expf(-4 * dt)); freando = 0; derrapa = 0; somVeiculo(0, 0, 0, 0, 0); /* agua no motor: apaga na hora */ yaw -= rx * 2.6f * sens * dt; px = c->x; py = c->y; pz = c->z; rumo = c->rumo; cx = c->x - sinf(yaw) * cp * 7.5f; cz = c->z - cosf(yaw) * cp * 7.5f; y_ = cyA + 2.2f - sinf(pit) * 7.5f; cy = y_ < 1.3f ? 1.3f : y_; return; }
    float x0_ = c->x, z0_ = c->z, va_ = sqrtf(c->vx * c->vx + c->vz * c->vz); if (c->rig != 1) { if (c->rig == 2) { c->rig = 1; c->cp.parado = 0; } else corpoComeca(c); } dirigeCorpo(c, lx, pedais(t), dt); if (!(t & (PAD_CROSS | PAD_L1 | PAD_L2))) perdaVe(c, &va_, 0); else va_ = sqrtf(c->vx * c->vx + c->vz * c->vz); varreFrente(c, x0_, z0_); bateParede(c); perdaVe(c, &va_, 1); { int k_ = chunkEm((int)floorf(c->x / T), (int)floorf(-c->z / T)); if (!c->noAr && chaoPasso(c->x, c->z, c->y + 1.2f) < -1e8f && (k_ < 0 || colEst[k_] == 2) && chaoTodoPronto(c->x, c->z) && chao(x0_, z0_, c->y + 1.2f) > -1e8f && !marEm(c) && !soBuraco(c)) { if (chaoPasso(c->x, z0_, c->y + 1.2f) > -1e8f) { c->z = z0_; c->vz = 0; } else if (chaoPasso(x0_, c->z, c->y + 1.2f) > -1e8f) { c->x = x0_; c->vx = 0; } else { c->x = x0_; c->z = z0_; c->vx = c->vz = 0; } } /* desliza pela beirada, sem quicar */ perdaVe(c, &va_, 2); } /* beirada sem chao nenhum embaixo: segura como parede */ freando = (t & (PAD_CROSS | PAD_L2)) != 0;
    { int queima_ = (t & PAD_L2) && (t & PAD_R2); static u16 ant_; static u32 tL3_; if ((t & PAD_L3) && !(ant_ & PAD_L3)) { if (FORCA(c->tipo) && ciclos() - tL3_ < 294912000u / 3) { sireneMinha ^= 1; tL3_ = 0; } else tL3_ = ciclos(); } ant_ = t; if (!FORCA(c->tipo)) sireneMinha = 0; /* L3: buzina; duas vezes rapido na viatura: sirene */
      if (queima_) { derrapa = 1; c->rumo += sinf(quadroN * .9f) * .004f; }
      if (derrapa > .45f || queima_) { void marcaPneu(float, float, float, float, float); static float ax_[2], az_[2]; static int ok_; float s_ = sinf(c->rumo), c_ = cosf(c->rumo); int w_;
          for (w_ = 0; w_ < 2; w_++) { float lx_ = (w_ ? .78f : -.78f), wx_ = c->x - s_ * 1.35f + c_ * lx_, wz_ = c->z - c_ * 1.35f - s_ * lx_; if (ok_ && ((wx_ - ax_[w_]) * (wx_ - ax_[w_]) + (wz_ - az_[w_]) * (wz_ - az_[w_]) > .09f || queima_)) marcaPneu(ax_[w_], az_[w_], wx_, wz_, c->y); if (!ok_ || (wx_ - ax_[w_]) * (wx_ - ax_[w_]) + (wz_ - az_[w_]) * (wz_ - az_[w_]) > .09f) { ax_[w_] = wx_; az_[w_] = wz_; } } ok_ = 1; } }
    if (!c->molhou && c->y < -.35f && aguaPiso(c->x, c->z, c->y)) { /* r86: com a altura: em tunel sob o rio o motor morria */ c->molhou = 1; som("agua", 90); } /* raso: entrou na agua, o motor morre */ somVeiculo(c->dano > .97f || c->molhou ? 0 : 1, carroVel(i), t & PAD_R2 ? 1 : 0, derrapa, (t & PAD_L3) != 0); if (c->dano > .97f) { static float tq_; static int qual_ = -1; if (qual_ != i) { qual_ = i; tq_ = 0; } if ((tq_ += dt) > 3.5f) { fogoCarro(i); qual_ = -1; } }
    if (derrapa > .5f && carroVel(i) > 3) { void fumacaPoe(float, float, float); static float tf_; static int w_; if ((tf_ += dt) > .09f) { float s_ = sinf(c->rumo), c_ = cosf(c->rumo), l_ = (w_ ^= 1) ? .75f : -.75f; tf_ = 0; fumacaPoe(c->x - s_ * 1.5f + c_ * l_, c->y + .12f, c->z - c_ * 1.5f - s_ * l_); } } /* fumaca dos pneus de tras */
    c->sobe = c->vy;
    yaw -= rx * 2.6f * sens * dt;
    float vc_ = sqrtf(c->vx * c->vx + c->vz * c->vz), fr_ = c->vx * sinf(c->rumo) + c->vz * cosf(c->rumo); static float cyS, dS = 6.4f, rS;
    { float alvo_ = 6.3f + vc_ * .04f, desl = fr_ > 6 ? atan2f(c->vx, c->vz) - c->rumo : 0; desl = atan2f(sinf(desl), cosf(desl)) * .4f; if (desl > .3f) desl = .3f; if (desl < -.3f) desl = -.3f; dS += (alvo_ - dS) * (1 - expf(-2.5f * dt)); rS += (desl - rS) * (1 - expf(-5 * dt)); /* afasta um pouco com a velocidade; olha para onde o carro vai na derrapada */
      if (fabsf(cyS - c->y) > 1.5f) cyS = c->y; else cyS += (c->y - cyS) * (1 - expf(-9 * dt)); } /* os buraquinhos ficam no carro, nao na camera */
    if (tCam > .55f) { float d = c->rumo + rS - yaw, k_ = tCam - .55f > 1 ? 1 : tCam - .55f; yaw += atan2f(sinf(d), cosf(d)) * (1 - expf(-(2.6f + vc_ * .05f) * k_ * dt)); pit += (-.12f - pit) * (1 - expf(-1.6f * k_ * dt)); }
    float cp = cosf(pit), d = dS;
    px = c->x; py = c->y; pz = c->z; rumo = c->rumo;
    float fogoTreme(void), tr = (tremor + fogoTreme()) * sinf(quadroN * 2.3f); tremor *= 1 - 7 * dt;
    cx = c->x - sinf(yaw) * cp * d + tr; cy = cyS + 1.6f - sinf(pit) * d + tr; cz = c->z - cosf(yaw) * cp * d;
}
int cercaCam; static int queimado_;
static float amC[6][4]; static int temAm; /* amassados do carro em desenho, na escala dos lotes */
static void amassados(const Carro *c) { int i; temAm = c->namassa > 0; if (!temAm) return; for (i = 0; i < 5; i++) { float *a = amC[i], l; if (i >= c->namassa) { a[0] = a[1] = 1e6f; a[2] = a[3] = 0; continue; } l = sqrtf(c->am[i][0] * c->am[i][0] + c->am[i][1] * c->am[i][1]) + .01f; a[0] = c->am[i][0] * 4096; a[1] = c->am[i][1] * 4096; a[3] = c->am[i][2] / l; a[2] = .22f * l * 4096; }
    amC[5][0] = 1 / (1.44f * 4096 * 4096); amC[5][1] = (tipos[c->tipo].solo + .6f) * 4096; amC[5][2] = 1 / (.2f * 4096); amC[5][3] = 1; }
static int lotA, lotB; static const float *fixedL; /* r86: so um trecho dos lotes; matriz propria (peca caida) */
extern int passeCarro, texLama; extern float alfaLama;
static int lamaPerto; static void peca(Carro *c, int k, int verso, const float *R, const float *T) {
    Tipo *tp = &tipos[c->tipo]; Malha *m = &tp->m[k]; int nl_ = m->nl; LoteC *l_ = m->l; if (lotB) { l_ = m->l + lotA; nl_ = lotB - lotA; } if (!nl_) return; int i, q, comAm = temAm && k != RODA && k != DENTRO; float am2[6][4];
    float sh = sinf(c->rumo), co = cosf(c->rumo), sa = sinf(c->arfa), ca = cosf(c->arfa), luz = (noite ? 0x38 : 0x78) / 128.0f * luzFator, cor[3] = {luz, luz, luz}, cor0[3] = {luz, luz, luz};
    /* local (a lado, b frente, e cima) -> mundo */
    float L[12] = {-co, sh * ca, -sh * sa, c->x + sh * sa * tp->solo, 0, sa, ca, c->y - ca * tp->solo, sh, co * ca, -co * sa, c->z + co * sa * tp->solo};
    if (fixedL) memcpy(L, fixedL, sizeof L); else if (c->rig) peMatriz(c, L); else if (k != RODA) L[7] += c->susp; if (!fixedL && k != RODA && (c->balR != 0 || c->balP != 0)) { int r_; float cr = cosf(c->balR), sr = sinf(c->balR), cp = cosf(c->balP), sp = sinf(c->balP); /* balanco so na carroceria, rodas no lugar */
        for (r_ = 0; r_ < 3; r_++) { float a_ = L[r_ * 4], b_ = L[r_ * 4 + 1], e_ = L[r_ * 4 + 2], e2; L[r_ * 4] = a_ * cr + e_ * sr; e2 = -a_ * sr + e_ * cr; L[r_ * 4 + 1] = b_ * cp + e2 * sp; L[r_ * 4 + 2] = -b_ * sp + e2 * cp; } }
    if (R) { float N[12];
        for (i = 0; i < 3; i++) { for (q = 0; q < 3; q++) N[i * 4 + q] = L[i * 4] * R[q] + L[i * 4 + 1] * R[3 + q] + L[i * 4 + 2] * R[6 + q]; N[i * 4 + 3] = L[i * 4] * T[0] + L[i * 4 + 1] * T[1] + L[i * 4 + 2] * T[2] + L[i * 4 + 3]; }
        memcpy(L, N, sizeof L); if (comAm && (k == CORPO || k == VIDRO ? 0 : k == PORTA2 || k == VIDROPORTA2 ? c->porta2 : c->porta) > .05f) comAm = 0; } /* porta aberta: sem amassado, que esta no lugar da porta fechada */
    if (comAm) memcpy(am2, amC, sizeof am2);
    static const u8 CORES[14][3] = {{110, 30, 28}, {40, 70, 130}, {60, 90, 62}, {170, 174, 180}, {44, 44, 48}, {222, 222, 216}, {150, 120, 70}, {90, 58, 40}, {30, 90, 96}, {180, 60, 30}, {112, 116, 122}, {88, 40, 100}, {196, 172, 110}, {24, 34, 70}};
    if ((k == CORPO || k == PORTA || k == PORTA2 || k == LONGE) && !pintado(c->tipo) && !queimado_) { int j_; float t_[3]; extern int cinza; for (j_ = 0; j_ < 3; j_++) t_[j_] = CORES[c->cor][j_] / 180.0f; if (cinza) t_[0] = t_[1] = t_[2] = t_[0] * .3f + t_[1] * .59f + t_[2] * .11f; for (j_ = 0; j_ < 3; j_++) cor0[j_] = luz * t_[j_]; }
    { static const float LAMA_[3] = {.40f, .34f, .26f}; int j_; if (passeCarro == 1) for (j_ = 0; j_ < 3; j_++) cor0[j_] = luz * LAMA_[j_]; else if (k == LONGE && c->lama > .05f) for (j_ = 0; j_ < 3; j_++) cor0[j_] += (luz * LAMA_[j_] - cor0[j_]) * c->lama * .22f; } /* de longe a sujeira so puxa a cor para o barro */
    carroPeca(l_, nl_, m->base, L, cor, cor0, vidro, comAm ? am2 : 0, cercaCam, verso != -3);
    if (!passeCarro && lamaPerto && c->lama > .05f && !queimado_ && (k == CORPO || k == PORTA || k == PORTA2) && texCom[2] >= 0) { passeCarro = 1; texLama = texCom[2 + lamaTipo[c->tipo]]; alfaLama = c->lama; { static const float LAMA_[3] = {.40f, .34f, .26f}; int j_; for (j_ = 0; j_ < 3; j_++) cor0[j_] = luz * LAMA_[j_]; } carroPeca(l_, nl_, m->base, L, cor, cor0, 0, comAm ? am2 : 0, cercaCam, verso != -3); passeCarro = 0; }
}
/* farol e lanterna acendem na propria peca do carro: a textura do vidro do farol clareia, sem bola de luz por cima */
int luzFalha(int luz, float falha) { return falha <= 0 ? luz : ((quadroN * 7) ^ (quadroN >> 2)) & 2 ? 0 : luz; } /* r77: logo depois da batida a lampada pisca, e ai apaga de vez */
static int luzQuebrada(const Carro *c) { return luzFalha(c->luz, c->falha); } int carroLuz(int i) { return car[i].luz; } /* teste */
static void groupDraw(Carro *c, int k, int a, int b, int verso, const float *R, const float *T);
/* r87: cada lampada acende sozinha, como no jogo (visualSettings.dat: acesa 9 a 12 vezes a textura, apagada 0,05). v: forca de cada lampada (0 = apagada); as vizinhas iguais saem juntas */
static void lampadas(Carro *c, int k, const float *v, int n, float base) {
    const Malha *m = &tipos[c->tipo].m[k]; int a, b, q; if (!m->nl) return;
    for (a = 0; a < n; a = b) { for (b = a + 1; b < n && v[b] == v[a]; b++); luzFator = v[a] > 0 ? v[a] : base * (v[a] < 0 ? .3f : 1); if (m->g[b] <= m->g[a]) continue; groupDraw(c, k, m->g[a], m->g[b], -2, 0, 0);
        if (v[a] > 0) { q = passeCarro; passeCarro = 2; groupDraw(c, k, m->g[a], m->g[b], -2, 0, 0); passeCarro = q; } } }
static int aceso(const Carro *c, int i) { return !c->molhou && !(c->fora & 1) && ((noite && !luzDia) || chuva > .5f) && (c->trafego || i == dirigindo); }
static int freiando(const Carro *c, int i) { return i == dirigindo ? freando : c->trafego && (c->brk > 0 || c->vx * c->vx + c->vz * c->vz < 1); }
static int dandoRe(const Carro *c, int i) { return (i == dirigindo || c->trafego) && c->vx * sinf(c->rumo) + c->vz * cosf(c->rumo) < -.3f && !(i == dirigindo && freando); }
static void luzesCarro(Carro *c, int i, float longe) {
    float antes = luzFator, F_[5], L_[10], pos, fre; int q, m = luzQuebrada(c), liga = aceso(c, i), freia = freiando(c, i), re = dandoRe(c, i), pisca = 0; const Malha *t = &tipos[c->tipo].m[LANTERNA]; if (longe > 70) return;
    if (c->trafego && fabsf(c->ester) > .16f && c->vx * c->vx + c->vz * c->vz < 100 && !c->caca) pisca = c->ester > 0 ? 1 : 2; if (pisca && (quadroN / 11) & 1) pisca = 0; /* pisca de quem vira no cruzamento */
    pos = liga ? 6 : 0; fre = freia ? 12 : 0; if (freia && t->g[4] <= t->g[2] && t->g[9] <= t->g[8]) pos = 11; /* modelo sem lampada de freio propria: a lanterna fica mais forte */
    F_[0] = F_[1] = liga ? 10 : 0; F_[2] = pisca == 2 ? 9 : 0; F_[3] = pisca == 1 ? 9 : 0; F_[4] = liga ? 5 : 0; L_[0] = L_[1] = pos; L_[2] = L_[3] = L_[8] = fre; L_[4] = L_[5] = re ? 10 : 0; L_[6] = F_[2]; L_[7] = F_[3]; L_[9] = liga ? 5 : 0; /* 4 e 9: luzes de gabarito e letreiro */
    for (q = 0; q < 4; q++) { if (m >> (q & 1) & 1) if (q < 4) F_[q] = -1; } for (q = 0; q < 8; q++) if (m >> (2 + (q & 1)) & 1) L_[q] = -1; /* quebrada: escura, so a do lado que bateu */
    lampadas(c, FAROL, F_, 5, antes * 1.5f); lampadas(c, LANTERNA, L_, 10, antes * 1.9f); /* apagadas: o vidro ainda devolve a luz do dia */ luzFator = antes;
}
/* o que a luz faz na rua: o facho dos dois farois, o vermelho de tras (alcance de 4 m) e o claro da re */
static void luzesRua(Carro *c, int i, float longe) {
    float sh = sinf(c->rumo), co = cosf(c->rumo), sa = sinf(c->arfa), ca = cosf(c->arfa), L[12] = {-co, sh * ca, -sh * sa, c->x, 0, sa, ca, c->y, sh, co * ca, -co * sa, c->z}, T_[12]; const Tipo *tp = &tipos[c->tipo]; int m = luzQuebrada(c), k, eu = i == dirigindo, freia; if (!noite || luzDia || c->molhou || c->funda != 0 || c->noAr || (c->fora & 1) || !(c->trafego || eu)) return;
    if (longe < (eu ? 60 : 40) && (m & 3) != 3) { float d_ = (m & 3) == 1 ? .5f : (m & 3) == 2 ? -.5f : 0; memcpy(T_, L, sizeof T_); T_[3] += T_[0] * d_; T_[11] += T_[8] * d_; farolChao(T_, d_ != 0 ? .45f : 1.0f, tp->hc + tp->meio + .15f, eu ? 20 : 13, (eu ? 1 : .8f) * (d_ != 0 ? .7f : 1));
        if (eu) farolParede(T_, tp->hc + tp->meio, c->y + .7f, d_ != 0 ? .6f : 1); }
    if (longe > (eu ? 30 : 20) || (m & 12) == 12) return; for (k = 0; k < 3; k++) { T_[k * 4] = -L[k * 4]; T_[k * 4 + 1] = -L[k * 4 + 1]; T_[k * 4 + 2] = L[k * 4 + 2]; T_[k * 4 + 3] = L[k * 4 + 3]; } freia = freiando(c, i);
    lanternaChao(T_, tp->hl * .8f, tp->hc - tp->meio + .05f, freia ? 4.2f : 3.2f, freia ? .24f : .10f, 0x1828e0); if (dandoRe(c, i)) lanternaChao(T_, tp->hl * .5f, tp->hc - tp->meio + .05f, 4.5f, .16f, 0xb0d0e0);
}
#include "car_parts.h"
static int debrisUses(int t) { int i; for (i = 0; i < NDEBRIS; i++) if (debris_[i].t > 0 && debris_[i].c.tipo == t) return 1; return 0; }
static void bancoMatriz(float *L, float a, float b, float e) { int k; for (k = 0; k < 3; k++) L[k * 4 + 3] += L[k * 4] * a + L[k * 4 + 1] * b + L[k * 4 + 2] * e; } /* quem esta sentado acompanha o carro inteiro: inclinado, tombado, de rodas para o ar */
void carrosDesenha(void) {
    int i, k, n = 0, ord[NC]; float w[NC];
    for (i = 0; i < NC && nmal && posto; i++) {
        Carro *c = &car[i]; if (!c->vivo) continue;
        float W0 = M[2][0] * c->x + M[2][1] * c->y + M[2][2] * c->z + M[2][3], X0 = M[0][0] * c->x + M[0][1] * c->y + M[0][2] * c->z + M[0][3];
        if (W0 < -2 || W0 > 85 || (W0 > 4 && fabsf(X0) > (LARG / 2) * W0 + 900)) continue;
        int j = n++; while (j && w[j - 1] < W0) { w[j] = w[j - 1]; ord[j] = ord[j - 1]; j--; }
        w[j] = W0; ord[j] = i;
    }
    /* modelo completo: os mais perto na tela, ate 20-44 m conforme a folga do quadro; quem vem na direcao da camera ganha antes,
       e quem ja esta completo so volta ao simples 6 m depois (sem piscar). O modelo completo ja esta na memoria: a troca e imediata */
    u8 cheio[NC]; { static u8 ch_[NC]; int usados = 0; for (i = 0; i < NC; i++) { int a_ = 0; for (k = 0; k < n; k++) if (ord[k] == i) a_ = 1; if (!a_) ch_[i] = 0; }
        for (k = n - 1; k >= 0; k--) { Carro *c = &car[ord[k]]; float ex = c->x - cx, ez = c->z - cz, d = sqrtf(ex * ex + ez * ez) + .01f, apr = -(c->vx * ex + c->vz * ez) / d, wq = w[k] - (apr > 0 ? apr * .6f : 0), lim = 14 + 4 * folga + (ch_[ord[k]] ? 5 : 0); ch_[ord[k]] = w[k] < (ch_[ord[k]] ? 34 : 30) || (wq < lim && usados < 2 + folga / 2); /* modelo completo em todo carro a menos de 30 m (o simples e so para longe); alem disso, os 2 a 4 mais perto */ usados += ch_[ord[k]]; cheio[k] = ch_[ord[k]]; } }
    for (k = 0; k < n; k++) {
        Carro *c = &car[ord[k]]; Tipo *tp = &tipos[c->tipo]; int torrado = carroQueima(ord[k]); luzFator = torrado ? .13f : 1 - c->dano * .45f; { float ex = cx - c->x, ez = cz - c->z; float rr_ = tp->hc + fabsf(tp->meio) + .7f, wm_ = w[k] - rr_, X_ = M[0][0] * c->x + M[0][1] * c->y + M[0][2] * c->z + M[0][3], Y_ = M[1][0] * c->x + M[1][1] * c->y + M[1][2] * c->z + M[1][3]; (void)ex; (void)ez; cercaCam = wm_ < PERTO + .2f || fabsf(X_) + 340 * rr_ > GUARDA * wm_ || fabsf(Y_) + 390 * rr_ > GUARDA * wm_; } amassados(c);
        if (w[k] < 24 + folga * 9) { static const float CX[2][5] = {{.88f, -2.25f, 2.25f, .05f, .80f}, {.66f, -1.45f, .75f, .8f, 1.38f}}; float sh = sinf(c->rumo), co = cosf(c->rumo), sa = sinf(c->arfa), ca = cosf(c->arfa), L[12] = {-co, sh * ca, -sh * sa, c->x, 0, sa, ca, c->y, sh, co * ca, -co * sa, c->z}; if (sombraRedonda) { float alt_ = c->noAr || (c->rig && c->cp.R[5] < .9f) ? c->y - chao(c->x, c->z, c->y + .6f) : 0; if (alt_ < 0 || alt_ > 60) alt_ = 0; L[7] -= alt_; MEDE(15, sombraMancha(L, tp->hl + .04f, tp->hc - tp->meio + .02f, tp->hc + tp->meio + .02f, alt_ < 4 ? 1 - alt_ * .22f : .12f)); } else MEDE(15, sombraCaixas(L, CX, 2)); }
        if (!torrado) luzesRua(c, ord[k], w[k]); lamaPerto = w[k] < 26;
        if (c->falha > 0) c->falha -= dtQuadro; if (!cheio[k] && ((c->porta < .02f && c->porta2 < .02f && c->porta3 < .02f && c->porta4 < .02f && c->mala < .02f) || torrado) && !(c->namassa && w[k] < 30)) { queimado_ = torrado; peca(c, LONGE, -2, 0, 0); if (!torrado) luzesCarro(c, ord[k], w[k]); queimado_ = 0; continue; } queimado_ = torrado;
        float an = -1.15f * c->porta, cs = cosf(an), sn = sinf(an), hx = tp->dobra[0], hy = tp->dobra[1];
        float RP[9] = {cs, -sn, 0, sn, cs, 0, 0, 0, 1}, TP[3] = {hx - cs * hx + sn * hy, hy - sn * hx - cs * hy, 0};
        float a2_ = 1.15f * c->porta2, c2_ = cosf(a2_), s2_ = sinf(a2_), RQ[9] = {c2_, -s2_, 0, s2_, c2_, 0, 0, 0, 1}, TQ[3] = {-hx + c2_ * hx + s2_ * hy, hy + s2_ * hx - c2_ * hy, 0}; /* porta do carona: a dobradica espelhada */
        int r;
        for (r = 0; r < 4; r++) {
            float gr_ = r & 1 ? c->rolaT : c->rola, e = r & 1 ? 0 : c->ester, ce = cosf(e), se = sinf(e), cr = cosf(-gr_), sr = sinf(-gr_), lado = tp->roda[r][0] > 0 ? -1 : 1;
            float RR[9] = {ce * lado, -se * cr, se * sr, se * lado, ce * cr, -ce * sr, 0, sr, cr};
            float rp_[3] = {tp->roda[r][0], tp->roda[r][1], tp->roda[r][2] + (c->noAr && !c->rig ? -.09f : c->roA[r]) - (c->flat >> r & 1 && !c->rig ? .05f : 0)}; /* no ar as rodas pendem; no chao cada uma sobe e desce sozinha */ peca(c, RODA, -3, RR, rp_);
        }
        peca(c, DENTRO, -3, 0, 0); if (!torrado && mCar[ord[k]]) { void scriptRiders(int, float); scriptRiders(ord[k], w[k]); } if (!torrado && ((c->trafego && !mCar[ord[k]] && !(c->fora & 1) && cheio[k] && w[k] < 18) || ord[k] == dirigindo)) { float bx_, by_, bz_, lf_ = luzFator; carroBanco(ord[k], &bx_, &by_, &bz_); float mb_[12]; if (peMatriz(c, mb_)) { bancoMatriz(mb_, tp->banco[0], tp->banco[1] - .18f, tp->banco[2] - .08f); modeloBase = mb_; } MEDE(5, motorista(ord[k], bx_ - sinf(c->rumo) * .18f, by_ - 1.08f, bz_ - cosf(c->rumo) * .18f, c->rumo)); modeloBase = 0; luzFator = lf_; } if (!torrado) { void caronaDesenha(int); float mb_[12]; if (peMatriz(c, mb_)) { bancoMatriz(mb_, -tp->banco[0], tp->banco[1] - .18f, tp->banco[2] - .08f); modeloBase = mb_; } caronaDesenha(ord[k]); modeloBase = 0; }
        bodyDraw(c); if (!torrado) luzesCarro(c, ord[k], w[k]);
        if (!(c->sem & 1)) peca(c, PORTA, c->porta > .05f ? -3 : -2, RP, TP); if (!(c->sem & 2)) peca(c, PORTA2, c->porta2 > .05f ? -3 : -2, RQ, TQ);
        cabe(3); ad(1); REG(0x42, 0x64 | (0x1Cull << 32)); /* vidro: transparencia fixa (~22%), da para ver quem esta dentro */
        queimado_ = 0; if (!torrado) { vidro = 1; glassDraw(c); if (!(c->vid >> 4 & 1)) peca(c, VIDROPORTA, -3, RP, TP); if (!(c->vid >> 5 & 1)) peca(c, VIDROPORTA2, -3, RQ, TQ); vidro = 0; } /* queimado perde os vidros */
        cabe(3); ad(1); REG(0x42, 0x48);
    }
    partsDraw(); luzFator = 1;
    for (k = 0; k < n; k++) { /* luzes da viatura em perseguicao, alternando 3 vezes por segundo */
        static float pisca; Carro *c = &car[ord[k]]; if (!k) { pisca += dtQuadro * 6; if (pisca > 2) pisca -= 2; }
        { int socorroCarro(int); if (!c->caca && !siren_[ord[k]] && !(sireneMinha && ord[k] == dirigindo) && !socorroCarro(ord[k])) continue; }
        /* r87: where the lamps of each one are in the game (bones siren1 to siren7): half width, front, height over the axles' reference. Before, every one had them on the roof of a sedan, inside the body of the trucks */
        static const struct { u8 t; float l, f, z; } S_[] = {{T_POLICIA2, .44f, -.16f, .91f}, {T_NOOSE, .40f, -.39f, .86f}, {T_POLPATRIOT, .53f, .85f, 1.34f}, {T_FIB, .54f, -1.61f, .46f}, {T_BLINDADO, .86f, 1.67f, 2.21f}, {T_BLINDPOL, .86f, 1.67f, 2.21f}, {T_AMBUL, .51f, .64f, 1.46f}, {T_BOMBEIRO, .75f, 1.34f, 1.47f}};
        float s = sinf(c->rumo), co = cosf(c->rumo), l = .44f, f = -.32f, z = .93f, x_, z_, y; int v = pisca < 1, j; for (j = 0; j < (int)(sizeof S_ / sizeof *S_); j++) if (S_[j].t == c->tipo) { l = S_[j].l; f = S_[j].f; z = S_[j].z; } y = c->y + z - tipos[c->tipo].solo + .08f; x_ = c->x + s * f; z_ = c->z + co * f;
        brilho(x_ - co * l, y, z_ + s * l, v ? .95f : .35f, 255, 30, 24, v ? 120 : 40); brilho(x_ + co * l, y, z_ - s * l, v ? .35f : .95f, 40, 80, 255, v ? 40 : 120);
    }
    cabe(4); ad(1); REG(0x08, 0);
}
void carroLanca(int i, float vx, float vz) { car[i].vx = vx; car[i].vz = vz; }
/* r76: a explosao joga o carro para longe e para cima, rodando; caminhao e onibus sobem menos */
void carroVoa(int i, float dx, float dz, float f) { Carro *c = &car[i]; float k = 2.35f / tipos[c->tipo].hc, s = sinf(c->rumo), co = cosf(c->rumo); if (!c->vivo || f < .05f) return; if (k > 1.15f) k = 1.15f; if (k < .3f) k = .3f; f *= k;
    c->vx += dx * 9 * f; c->vz += dz * 9 * f; c->trafego = 0; if (f < .3f || c->funda != 0) return; if (i == dirigindo ? c->rig == 1 : corpoTenta(c)) { const float *R = c->cp.R; float a = -(dx * s + dz * co) * 2.4f * f, b = -(dx * co - dz * s) * 4.2f * f; int q_; c->cp.v[1] += 1.5f + 6.5f * f; c->giro += (dx * co - dz * s) * 1.6f * f; for (q_ = 0; q_ < 3; q_ += 2) c->cp.w[q_] += R[q_ * 3] * a + R[q_ * 3 + 1] * b; c->cp.parado = 0; return; } if (c->vy < 0 || !c->noAr) c->vy = 0; c->vy += 1.5f + 6.5f * f; c->noAr = 1; c->y += .1f; c->giro += (dx * co - dz * s) * 2.2f * f; c->tomba = -(dx * s + dz * co) * 1.5f * f; c->balRv += (dx * co - dz * s) * 2.5f * f; }
float carroVy(int i) { return car[i].noAr ? car[i].vy : 0; } /* teste */
/* r76: moto contra a lataria. Tres rodas de contato (frente, meio, traseira) contra a caixa de cada carro: tira a moto de dentro, troca o impulso (a moto pesa um sexto) e diz a forca da pancada.
   x, z e v entram e saem mudados; n: para onde a moto foi empurrada. Devolve o carro + 1, ou 0 */
int carroNaMoto(float *x, float y, float *z, float r, float *v, float *n, float *forca) {
    int i, k, m = 0; float s = sinf(r), co = cosf(r); *forca = 0; if (interior || !nmal || !posto) return 0;
    for (i = 0; i < NC; i++) {
        Carro *c = &car[i]; float cs, cc, hf, hl, melhor = 0, bf = 0, bl = 0, wx, wz, vn, px_, pz_; if (!c->vivo || fabsf(c->y - y) > 1.4f) continue; px_ = *x - c->x; pz_ = *z - c->z; hf = tipos[c->tipo].hc + .26f; hl = tipos[c->tipo].hl + .26f; if (px_ * px_ + pz_ * pz_ > (hf + 1.4f) * (hf + 1.4f)) continue;
        cs = sinf(c->rumo); cc = cosf(c->rumo);
        for (k = -1; k <= 1; k++) { float a = px_ + s * .78f * k, b = pz_ + co * .78f * k, f = a * cs + b * cc, l = a * cc - b * cs, pf = hf - fabsf(f), pl = hl - fabsf(l), p; if (pf <= 0 || pl <= 0) continue; p = pf < pl ? pf : pl; if (p > melhor) { melhor = p; bf = pf < pl ? (f < 0 ? -1 : 1) : 0; bl = pf < pl ? 0 : l < 0 ? -1 : 1; } }
        if (melhor <= 0) continue; wx = cs * bf + cc * bl; wz = cc * bf - cs * bl; *x += wx * melhor; *z += wz * melhor; vn = (v[0] - c->vx) * wx + (v[2] - c->vz) * wz; if (!m) { n[0] = wx; n[1] = wz; m = i + 1; }
        if (vn >= 0) continue; if (-vn > *forca) { *forca = -vn; n[0] = wx; n[1] = wz; m = i + 1; }
        { float J = -1.2f * vn; v[0] += J * .86f * wx; v[2] += J * .86f * wz; c->vx -= J * .14f * wx; c->vz -= J * .14f * wz; if (-vn > 3.5f) { amassa(c, -vn * .7f, *x - wx * .3f, *z - wz * .3f); if (-vn > 9 || i == dirigindo) c->trafego = 0; } }
    }
    return m;
}
/* velocidade do carro mais perto na frente de quem anda na rua (999: caminho livre) */
float carroNaFrente(float x, float y, float z, float r, float alcance) { int i; float s = sinf(r), co = cosf(r), v = 999; for (i = 0; i < NC; i++) { Carro *c = &car[i]; float a, b, f; if (!c->vivo || fabsf(c->y - y) > 2) continue; a = c->x - x; b = c->z - z; f = a * s + b * co; if (f > 0 && f < alcance + tipos[c->tipo].hc && fabsf(a * co - b * s) < tipos[c->tipo].hl + .5f) { float w = c->vx * s + c->vz * co; if (w < 0) w = 0; if (w < v) v = w; } } return v; }
void carroOcupa(int i) { car[i].trafego = 1; } /* teste */
int carroAmassados(int i) { return car[i].namassa; }
int carroOnde(int i, char *s) { Carro *c = &car[i]; return sprintf(s, "carro %d vivo %d em %.1f %.1f %.1f rumo %.2f arfa %.2f v %.1f %.1f giro %.2f\n", i, c->vivo, c->x, c->y, c->z, c->rumo, c->arfa, c->vx, c->vz, c->giro); }
void carroBate(int i, float forca, float wx, float wz) { amassa(&car[i], forca, wx, wz); }
static int pilotoZera; /* carro posto noutro lugar: o piloto procura a rua de novo */
int *carroEstacao(int i) { return i >= 0 && i < NC && car[i].vivo ? &car[i].estacao : 0; } int carroToca(int i, float *x, float *z) { if (i < 0 || i >= NC || !car[i].vivo || car[i].dano >= 1) return 0; *x = car[i].x; *z = car[i].z; return 1; } /* o motor fica ligado quando o Niko desce: o radio segue tocando */
void carroPoe(int i, float x, float y, float z) { Carro *c = &car[i]; if (FLIES(i)) { bikePut(i, x, y, z); return; } if (BIKE(i)) { float g = chao(x, z, y + .6f); bikePut(i, x, g > -1e8f && g > y - 1.2f ? g : y, z); return; } pilotoZera = 1; c->rig = 0; c->noAr = 0; c->x = x; c->y = y; c->z = z; c->vx = c->vz = c->giro = c->arfa = 0; }
void carroRumo(int i, float r) { car[i].rumo = r; }
void carroSome(int i) { if (BIKE(i)) { bikeBind(bk[i].v, 0); bikeHide(bk[i].v); } car[i].vivo = 0; }
float carroAltura(int i) { return car[i].y; }
/* piloto de teste (so na versao AUTO): leva o carro do jogador pela rede de ruas do transito, quase sempre reto, as vezes virando; acelera ate ~95 km/h */
int pilotoParado; float pilotoVel, pilotoFora;
float pilotoAlvo; int pilotoFila; /* bancada: a velocidade que o piloto queria e o carro que o segurava (-1 ninguem) */
void carroPiloto(float *lx, u16 *t) {
    static int de = -1, no = -1, ultimo = -1; static float parado, re, vira; Carro *c; if (pilotoZera) { pilotoZera = 0; no = -1; re = parado = 0; } float s, co, v, ax, az, bx, bz, ex, ez, l, tx, tz, dx, dz, d, er, alvo; int k;
    *lx = 0; *t = 0; if (dirigindo < 0 || !nnos) return; c = &car[dirigindo];
    s = sinf(c->rumo); co = cosf(c->rumo); v = c->vx * s + c->vz * co; pilotoVel = v;
    if (dirigindo != ultimo || no < 0) { float md = 1e18f; ultimo = dirigindo; no = -1; for (k = 0; k < nnos; k++) { float qx = nos[k].x * .25f - c->x, qz = nos[k].z * .25f - c->z, q = qx * qx + qz * qz; if (nos[k].n && q < md && qx * s + qz * co > 0) { md = q; no = k; } } de = no; if (no < 0) return; }
    if (re > 0) { re -= dtQuadro; *t = PAD_L2; *lx = vira; return; }
    if (fabsf(v) < 1) { if ((parado += dtQuadro) > 2.5f) { static float ux_ = 1e9f, uz_; parado = 0; re = 1.6f; vira = (acaso() & 1) ? 1 : -1; pilotoParado++; if ((c->x - ux_) * (c->x - ux_) + (c->z - uz_) * (c->z - uz_) < 30 * 30 && no >= 0) { /* empacou de novo no mesmo lugar: o teste pula para o proximo no da rua */ c->x = nos[no].x * .25f; c->z = nos[no].z * .25f; c->y = nos[no].y / 16.0f + .3f; c->vx = c->vz = c->giro = 0; re = 0; ux_ = 1e9f; } else { ux_ = c->x; uz_ = c->z; } no = -1; } } else parado = 0;
    bx = nos[no].x * .25f; bz = nos[no].z * .25f; ax = nos[de].x * .25f; az = nos[de].z * .25f; ex = bx - ax; ez = bz - az; l = sqrtf(ex * ex + ez * ez); if (l < .1f) { ex = s; ez = co; l = 1; }
    { static float tp_; tp_ += dtQuadro; float lado_ = 2.3f;
#ifdef LENTO
        lado_ += 4.2f * sinf(tp_ * .31f) * sinf(tp_ * .07f + 1);
#endif
 tx = bx - ez / l * lado_; tz = bz + ex / l * lado_; } /* anda tambem pelas beiradas da rua, como gente dirige */ dx = tx - c->x; dz = tz - c->z; d = sqrtf(dx * dx + dz * dz);
    { No *b = &nos[no]; static int prox = -1, dn_ = -1; float vc = 26, falta, fx, fz, u, ux = ex / l, uz = ez / l, olha = 5 + v * .45f, solto = de == no;
        if (dn_ != no) { float melhor = -9; dn_ = no; prox = -1; for (k = 0; k < b->n; k++) { int q = lig[b->ini + k]; float qx, qz, ql, nota; if (q == de && b->n > 1) continue; qx = nos[q].x * .25f - bx; qz = nos[q].z * .25f - bz; ql = sqrtf(qx * qx + qz * qz); if (ql < .1f) continue; nota = (qx * ex + qz * ez) / (ql * l) + (acaso() % 100) / 160.0f; if (nota > melhor) { melhor = nota; prox = q; } } }
        if (prox < 0) { no = -1; dn_ = -1; *t = v < 8 ? PAD_R2 : 0; return; }
        fx = nos[prox].x * .25f - bx; fz = nos[prox].z * .25f - bz; { float q = sqrtf(fx * fx + fz * fz) + .01f, a; fx /= q; fz /= q; a = acosf(fx * ux + fz * uz > .999f ? .999f : fx * ux + fz * uz < -.999f ? -.999f : fx * ux + fz * uz); vc = a < .2f ? 26 : a < .5f ? 14 : a < 1 ? 9 : 6.5f; }
        u = (c->x - ax) * ux + (c->z - az) * uz; falta = solto ? d : l - u; pilotoFora = solto ? 0 : (c->x - ax) * -uz + (c->z - az) * ux - 2.3f;
        if (falta < (vc < 10 ? 3.5f : 6)) { de = no; no = prox; *t = v < 8 ? PAD_R2 : 0; return; }
        if (!solto) { /* mira um ponto da propria faixa; perto da esquina, ja na faixa da rua seguinte */ float lat = rodov && (rodov[de >> 3] >> (de & 7) & 1) ? 1.4f : 2.3f; /* rampa estreita: longe do guarda-corpo */ if (falta > olha) { tx = ax + ux * (u + olha) - uz * lat; tz = az + uz * (u + olha) + ux * lat; } else { float r_ = olha - falta; tx = bx + fx * r_ - fz * lat; tz = bz + fz * r_ + fx * lat; } dx = tx - c->x; dz = tz - c->z; }
        er = atan2f(dx, dz) - c->rumo; while (er > PI) er -= 2 * PI; while (er < -PI) er += 2 * PI;
        *lx = -er * 2.5f; if (*lx > 1) *lx = 1; if (*lx < -1) *lx = -1;
        alvo = fabsf(er) < .12f ? 26 : fabsf(er) < .35f ? 15 : 8; { float f_ = sqrtf(vc * vc + 2 * 4.5f * (falta > 5 ? falta - 5 : 0)); if (alvo > f_) alvo = f_; } pilotoFila = -1;
        for (k = 0; k < NC; k++) { const Carro *g = &car[k]; float gx, gz, gf, gl, gv; if (k == dirigindo || !g->vivo || fabsf(g->y - c->y) > 2.5f) continue; gx = g->x - c->x; gz = g->z - c->z; gf = gx * s + gz * co; gl = gx * co - gz * s; if (gf < 0 || gf > 70 || fabsf(gl) > 1.9f) continue; gv = g->vx * s + g->vz * co; if (gv < 0) gv = 0; gf -= tipos[c->tipo].hc + tipos[g->tipo].hc + 2.5f; if (gf < 0) gf = 0; gv = sqrtf(gv * gv + 2 * 4.5f * gf); if (alvo > gv) { alvo = gv; pilotoFila = k; } } pilotoAlvo = alvo; /* r83: freia para o carro da frente; antes batia em quem esperava o sinal, e a comparacao entre versoes media sorte */
        *t = v < alvo ? PAD_R2 : v > alvo + 1.5f ? PAD_L2 : 0; } /* freia antes da curva: antes ele so virava em cima da esquina, subia a calcada e batia nos muros */
}
int carrosModelos(void) { return residentes(); }

/* entrar numa sala: os modelos de carro que ninguem usa saem (abre espaco continuo para a sala; voltam sozinhos na rua) */
void carrosModelosLivres(void) { int t; if (lendoM >= 0 && mc[lendoM].pv != 1) { espera(); free(mc[lendoM].b); mc[lendoM].b = 0; mc[lendoM].est = 0; lendoM = -1; } for (t = 0; t < nmal; t++) if (mc[t].est == 2 && !fixo(t) && !emUso(t)) soltaModelo(t); }
int carroVivo(int i) { return car[i].vivo; } /* teste */
/* teste (cena varre): leva um carro por todas as faixas de todas as ruas, com o detalhe dado como pronto, e anota tudo que o seguraria:
   P parede (pedaco e bloco da colisao), B beirada sem chao, D degrau de mais de 45 cm. Uma linha por pedaco e bloco, com a primeira posicao */
int colJa(int c);
int carrosVarre(char *r, int max, int n0, int n1, float *km) {
    static struct { int c, b, n; float x, y, z, l, t[9]; } A[1200]; static int nA; extern int paredeAnota, ultC, ultB; extern float ultT[9], paredeAltMin; int i, k, q, o = 0; static const float L_[] = {0, 2.3f, 4.6f}; Carro *c = &car[0]; nA = 0; dirigindo = 0;
    for (i = n0; i < n1 && i < nnos; i++) for (k = 0; k < nos[i].n; k++) {
        No *a = &nos[i], *b = &nos[lig[nos[i].ini + k]]; float ax = a->x * .25f, az = a->z * .25f, ex = b->x * .25f - ax, ez = b->z * .25f - az, l = sqrtf(ex * ex + ez * ez), t, ux, uz; if (l < 1 || l > 200) continue; ux = ex / l; uz = ez / l; *km += l * .001f;
        for (q = 0; q < 3; q++) { float y = a->y / 16.0f, yr; int dentro = 0; memset(c, 0, sizeof *c); c->vivo = 1; c->tipo = 0; c->rumo = atan2f(ux, uz);
            for (t = 0; t < l; t += .5f) { float x = ax + ux * t - uz * L_[q], z = az + uz * t + ux * L_[q], g; int u, w, tipo = 0, cc = -1, bb = -1; pulso++;
                for (u = -1; u <= 1; u += 2) for (w = -1; w <= 1; w += 2) colJa(chunkEm((int)floorf((x + u * 4) / T), (int)floorf(-(z + w * 4) / T)));
                px = x; pz = z; yr = (a->y + (b->y - a->y) * t / l) / 16.0f; py = y; g = chaoPasso(x, z, y + 1.2f);
                if (g < -1e8f) { c->x = x; c->z = z; c->y = y; c->vx = ux * 20; c->vz = uz * 20; if (!soBuraco(c)) { tipo = 2; } y = yr; } else { if (g > y + .45f || g < y - .9f) tipo = 3; y = g; }
                if (fabsf(y - yr) > 4) { g = chao(x, z, yr + 1.5f); y = g > -1e8f ? g : yr; }
                { int e; for (e = -1; e <= 1; e++) { cc = chunkEm((int)floorf((x + e * 3) / T), (int)floorf(-z / T)); if (cc >= 0) ch[cc].ok[0] = 1; cc = chunkEm((int)floorf(x / T), (int)floorf(-(z + e * 3) / T)); if (cc >= 0) ch[cc].ok[0] = 1; } cc = -1; }
                if (!tipo) { float f = chaoPasso(x + ux * 1.5f, z + uz * 1.5f, y + 1.2f), h = chaoPasso(x - ux * 1.5f, z - uz * 1.5f, y + 1.2f); c->x = x; c->z = z; c->y = y; c->vx = ux * 20; c->vz = uz * 20; c->arfa = f > -1e8f && h > -1e8f ? atan2f(f - h, 3) : 0; c->giro = c->dano = 0; c->namassa = 0; ultC = -9; semObjetos = 1; paredeAltMin = 3.5f; if (bateParede_(c) && ultC >= 0) { float dx = c->x - x, dz = c->z - z; if (dx * ux + dz * uz < -.03f || dx * dx + dz * dz > .01f) { extern int paredeFonteC, paredeFonteB; tipo = 1; cc = paredeFonteC; bb = paredeFonteB; } } semObjetos = 0; paredeAltMin = 2; vida = 100; tremor = 0; }
                if (tipo && !(dentro == tipo && tipo != 1)) { int m; if (tipo != 1) { cc = chunkEm((int)floorf(x / T), (int)floorf(-z / T)); bb = -tipo; } for (m = 0; m < nA && (A[m].c != cc || A[m].b != bb); m++); if (m == nA && nA < 1200) { extern float paredeT[9]; nA++; A[m].c = cc; A[m].b = bb; A[m].n = 0; A[m].x = x; A[m].y = y; A[m].z = z; A[m].l = L_[q]; memcpy(A[m].t, paredeT, 36); } if (m < nA) { A[m].n++; if (L_[q] < A[m].l) { A[m].l = L_[q]; A[m].x = x; A[m].y = y; A[m].z = z; } } }
                dentro = tipo; } } }
    for (i = 0; i < nA && o < max - 200; i++) { o += sprintf(r + o, "%c %d %d n%d faixa %.1f em %.1f %.1f %.1f", A[i].b < 0 ? " ?BD"[-A[i].b] : 'P', A[i].c, A[i].b, A[i].n, A[i].l, A[i].x, A[i].y, A[i].z); if (A[i].b >= 0) for (k = 0; k < 9; k++) o += sprintf(r + o, " %.2f", A[i].t[k]); r[o++] = '\n'; r[o] = 0; }
    dirigindo = -1; c->vivo = 0; return o;
}
int ruasNos(void) { return nnos; }
/* teste (cena capota): solta um carro com a velocidade e o giro dados; le de pe (1) a de rodas para o ar (-1), altura do canto mais baixo sobre o chao, velocidade, estado */
void carroJoga(int i, float vx, float vy, float vz, float wx, float wy, float wz) { Carro *c = &car[i]; if (c->rig != 1) corpoComeca(c); c->trafego = 0; c->vx = vx; c->vz = vz; c->giro = wy; c->cp.v[1] = vy; c->cp.w[0] = wx; c->cp.w[2] = wz; c->cp.parado = 0; }
void carroDe(int i, float *o) { Carro *c = &car[i]; const Chassi *q = &CHA[c->tipo]; const float *R = c->cp.R; int r; o[0] = c->rig ? R[5] : 1; o[1] = 9; o[2] = sqrtf(c->vx * c->vx + c->vz * c->vz + (c->rig ? c->cp.v[1] * c->cp.v[1] : 0)); o[3] = c->rig; o[4] = c->x; o[5] = c->y; o[6] = c->z; o[7] = c->rumo; o[8] = c->dano; o[9] = c->arfa; o[10] = c->rig ? sqrtf(pt3(c->cp.w)) : 0; o[11] = c->namassa; if (!c->rig) { o[1] = 0; return; }
    for (r = 0; r < 8; r++) { const float a = (r & 1 ? 1 : -1) * (r < 4 ? q->l : q->l * .78f), b = (r < 4 ? (r & 2 ? q->a1 - .1f : q->a0 + .1f) : (r & 2 ? q->a0 + (q->a1 - q->a0) * .60f : q->a0 + (q->a1 - q->a0) * .22f)) - q->cb, e = (r < 4 ? .24f : q->hT) - q->h; float y = c->cp.p[1] + R[3] * a + R[4] * b + R[5] * e, h = chaoPasso(c->cp.p[0] + R[0] * a + R[1] * b + R[2] * e, c->cp.p[2] + R[6] * a + R[7] * b + R[8] * e, y + 1); if (h > -1e8f && y - h < o[1]) o[1] = y - h; } }
int carroAtinge(float x, float y, float z, float *vx, float *vz) { int i; if (interior) return 0; for (i = 0; i < NC; i++) { const Carro *c = &car[i]; const Tipo *t; float s, co, a, b, dx, dz, v2 = c->vx * c->vx + c->vz * c->vz; if (!c->vivo || v2 < 9) continue; dx = x - c->x; dz = z - c->z; if (dx * dx + dz * dz > 64 || fabsf(y - c->y) > 1.6f) continue;
        t = &tipos[c->tipo]; s = sinf(c->rumo); co = cosf(c->rumo); b = dx * s + dz * co - t->meio; a = dx * co - dz * s; if (fabsf(b) < t->hc + .15f + sqrtf(v2) * .035f && fabsf(a) < t->hl + .22f && dx * c->vx + dz * c->vz > -t->hl * 3) { *vx = c->vx; *vz = c->vz; return i + 1; } } { int motosAtinge(float, float, float, float *, float *); return motosAtinge(x, y, z, vx, vz); } }
void carroVidro(int i) { Carro *c = &car[i]; windowBreak(c, 0); float s = sinf(c->rumo), co = cosf(c->rumo); void fumacaPoe(float, float, float); fumacaPoe(c->x + s * .8f, c->y + 1.1f, c->z + co * .8f); if (c->dano < .5f) c->dano = .5f; } /* o motorista saiu pelo para-brisa */
void carroCacaTeste(int i, int v) { car[i].caca = v; } /* bench */
#include "mission_cars.h"
#include "mission_trains.h"
#include "mission_bikes.h"
int carsWhy(char *o) { int t, n = sprintf(o, "\nCARS why %d reading %d:", pqNao, lendoM); for (t = 0; t < nmal; t++) if (mc[t].est) n += sprintf(o + n, " %d(%d%s%s)", t, mc[t].est, heldM[t] ? " held" : "", emUso(t) ? " used" : ""); return n; } /* bench */
int carWrecked(int i) { if (i < 0 || i >= NC || !car[i].vivo) return 1; return BIKE(i) ? car[i].dano >= 1 : carroQueima(i); } /* burned out; a dead engine alone is not a wreck */

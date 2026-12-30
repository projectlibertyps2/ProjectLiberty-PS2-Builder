#include "model.h"
#include "../gameplay/stats.h"
#include "ragdoll.h"
Modelo niko; Pose eu;
int terceira = 0, visor = 0, semColisao = 0;
float px, py, pz, rumo;
int dbgChega, dbgAnda; float dbgVel; static int posto; /* o jogador ja foi posto no mapa (inicio do jogo, teleporte ou cena de teste) */
static float vy, t0estado; int estado;
enum { CHAO, DECOLA, NOAR, POUSA, PULO_PARADO, ESCALA, NADA };
/* agua: a lamina do mapa fica em y = 0, com fundo bem abaixo (ou nenhum) */
int chaoTodoPronto(float x, float z);
static int naAgua(float x, float z) { float c = chao(x, z, .6f), b; if (c > -1e8 && fabsf(c) <= .06f) { b = chao(x, z, -.12f); return b < -1.15f; } /* superficie de agua com colisao */
    { int a_, b_; for (b_ = -1; b_ <= 1; b_++) for (a_ = -1; a_ <= 1; a_++) { int c_ = chunkEm((int)floorf((x + a_ * 8) / T), (int)floorf(-(z + b_ * 8) / T)); if (c_ >= 0 && colEst[c_] != 2) return 0; } } /* pedaco que existe precisa estar carregado; sem pedaco e mar */
    b = chao(x, z, 50); return b < -1.15f; } /* sem colisao de agua: nada solido acima de -1,15 m ate 50 m de altura (tunel tem a rua por cima) */
/* o mesmo, para quem esta na altura y: com piso firme logo embaixo dos pes, bem abaixo do nivel do mar, e tunel sob o rio (a agua esta acima do teto), nao agua */
int aguaPiso(float x, float z, float y) { extern float alturaRuaPerto(float, float, float, float); if (y >= -.25f && y < .5f) { float c = chao(x, z, y + .7f), r; if (fabsf(c - y) < .4f && fabsf(c) < .1f && (r = alturaRuaPerto(x, z, y, 9)) > y - .6f && r < y + .6f) { int k; for (k = 0; k < 2; k++) { float a = chao(x + (k ? 0 : 1.2f), z + (k ? 1.2f : 0), y + .7f) - c, b = c - chao(x - (k ? 0 : 1.2f), z - (k ? 1.2f : 0), y + .7f); if (a * b > 0 && fabsf(a) > .01f && fabsf(b) > .01f && fabsf(a) < .6f && fabsf(b) < .6f) return 0; } } } /* a rampa cruza a altura do mar: asfalto inclinado, nao a superficie (plana) */
    if (y < -.25f) { float c = chao(x, z, y + .7f), r; if (c > y - (y < -3 ? 3 : 1.4f)) { r = alturaRuaPerto(x, z, y, 16); if (r < -.3f && r > y - 2.5f && r < y + 2.5f) return 0; } } return naAgua(x, z); } /* so com pista abaixo do nivel do mar por perto: o fundo de uma praia continua sendo mar */
int aguaEm(float x, float z) { return naAgua(x, z); } int carroAfundando(int i); float carroFunda(int i);
int nadando; static float tNado, vNado; float lakeLevel(float, float, float), lakeDepth(float, float, float); static float nvA; /* r85: altura da agua em que ele nada (0 = mar) */
static int naguaN(float x, float z) { return nvA != 0 ? lakeDepth(x, z, nvA) > 1.12f : naAgua(x, z); }
int agachado, coberto;
static int C_AG[3], C_SOBE, C_CERCA, C_CERCA2, C_COB[2][2][2], ladoCob = 1; int cerca, baixa;
float nX, nZ, eA[3], eB[3], eTopo, salto; static float eDur;
/* ha parede a altura h (metros acima do pe)? devolve a normal */
int bate(float x, float z, float h, float *nx, float *nz) {
    float bx = x, bz = z; paredes(&bx, py + h - .75f, &bz);
    float dx = bx - x, dz = bz - z, d = sqrtf(dx * dx + dz * dz); if (d < .004f) return 0;
    if (nx) { *nx = dx / d; *nz = dz / d; } return 1;
}
int escalaTenta(void) {
    float fx = sinf(rumo), fz = cosf(rumo), d, h; { int q_ = -1; float vx_, vz_, x_, z_; for (d = .3f; d < 1.3f; d += .1f) { h = carroPiso(px + fx * d, pz + fz * d, py + 2.35f, &q_); if (h < py + .55f) continue; carroEstado(q_, &x_, &z_, &vx_, &vz_); if (vx_ * vx_ + vz_ * vz_ > 2) break; { float a = d + .4f, h2 = carroPiso(px + fx * a, pz + fz * a, py + 2.6f, 0); if (h2 < py + .55f) { a = d + .15f; h2 = h; } eA[0] = px; eA[1] = py; eA[2] = pz; eTopo = h2; eB[0] = px + fx * a; eB[1] = h2; eB[2] = pz + fz * a; cerca = 0; eDur = .95f + (h2 - py) * .2f; return 1; } } } /* r85: sobe no capo e no teto do carro */
    for (d = .3f; d < 1.25f; d += .15f) {
        float x = px + fx * d, z = pz + fz * d, b0x = x, b0z = z; paredes(&b0x, py - .2f, &b0z);
        if (fabsf(b0x - x) + fabsf(b0z - z) < .01f) continue;
        for (h = .9f; h < 5.2f; h += .15f) if (!bate(x, z, h + .28f, 0, 0)) break;
        if (h >= 5.2f) return 0; const int alta = h >= 2.7f; /* alambrado de quadra: so passa por cima, se houver chao logo do outro lado */
        eA[0] = px; eA[1] = py; eA[2] = pz; eTopo = py + h - .1f;
        float cimaX = px + fx * (d + .75f), cimaZ = pz + fz * (d + .75f), s = chao(cimaX, cimaZ, py + h + .5f);
        if (!alta && s > py + .45f) { cerca = 0; eB[0] = cimaX; eB[1] = s; eB[2] = cimaZ; eDur = 1.35f; return 1; }
        float k;
        for (k = .9f; k < 2.0f; k += .25f) {
            float qx = px + fx * (d + k), qz = pz + fz * (d + k); s = chao(qx, qz, py + .8f);
            if (s > py - 2.5f && !bate(qx, qz, 1.1f, 0, 0)) { cerca = 1; eB[0] = qx; eB[1] = s; eB[2] = qz; eDur = alta ? 1.05f + (h - 2) * .55f : 1.05f; return 1; }
        }
        return 0;
    }
    return 0;
}
/* rolamento mirando (Quadrado): os quatro clipes do jogo (move_crouch_rifle: crouch_roll_fwd, bwd, l, r), com o deslocamento medido neles; a arma vai na mao */
static float tRolar, rDx, rDz, rLado; float rolaAng, rolaMax; static int C_ROLAR[4] = {-1, -1, -1, -1}, rolaQual;
#define ROLA_V 1.3f /* os clipes tocam a 1,3x */
static float rolaCaminho(int q, float u) { /* metros andados ate a fracao u do clipe */
    static const float D_[4][5] = {{0, .43f, 1.69f, 2.29f, 2.49f}, {0, .92f, 1.83f, 2.70f, 2.91f}, {0, 1.06f, 1.46f, 1.99f, 2.29f}, {0, .47f, 1.70f, 2.16f, 2.29f}};
    int i; if (u <= 0) return 0; if (u >= 1) return D_[q][4]; u *= 4; i = (int)u; return D_[q][i] + (D_[q][i + 1] - D_[q][i]) * (u - i); }
int rolando(void) { return tRolar > 0; }
/* r88: cover. The body stands at a set distance of the surface, turned along it as in the game (cover_moves.h), and the surface of a car is its own body: side or end, whichever is nearer */
#define COVER_HIGH .27f
#define COVER_LOW .32f
#define COVER_WALK .34f
static int coverCar = -1; static float coverF, coverL, coverOff; static int coverFace; /* coverFace: 0 right side, 1 left side, 2 front, 3 back */
static int coverCarPlace(void) { /* puts Niko on the surface of the car, wherever the car is now; 0: no longer possible */
    int carAlive(int); void carPlace(int, float *); float q[10], s, c, f, l, x, z, a, b, top, g; int qual = -1; if (!carAlive(coverCar)) return 0; carPlace(coverCar, q); if (q[4] * q[4] + q[5] * q[5] > 2.2f || fabsf(q[1] - py) > 1.4f) return 0;
    s = sinf(q[3]); c = cosf(q[3]); { float mf = q[7 + 1] - .28f, ml = q[7] - .22f; if (coverF > mf) coverF = mf; if (coverF < -mf) coverF = -mf; if (coverL > ml) coverL = ml; if (coverL < -ml) coverL = -ml; }
    f = coverFace == 2 ? q[8] + coverOff : coverFace == 3 ? -q[8] - coverOff : coverF; l = coverFace == 0 ? q[7] + coverOff : coverFace == 1 ? -q[7] - coverOff : coverL; f += q[9];
    nX = coverFace == 0 ? c : coverFace == 1 ? -c : coverFace == 2 ? s : -s; nZ = coverFace == 0 ? -s : coverFace == 1 ? s : coverFace == 2 ? c : -c;
    x = q[0] + s * f + c * l; z = q[2] + c * f - s * l; a = x; b = z; paredes(&a, py, &b); if (fabsf(a - x) + fabsf(b - z) > .12f) return -1; g = chao(x, z, py + .6f); if (g < -1e8f || fabsf(g - py) > .7f) return -1;
    px = x; pz = z; top = carroPiso(x - nX * (coverOff + .45f), z - nZ * (coverOff + .45f), py + 3, &qual); baixa = !(top > py + 1.62f); return 1; }
static int coverCarNear(float reach, int facing) { /* the nearest car body within reach: 1 if Niko is now against it */
    int carrosN(void), carAlive(int), i, best = -1, face = 0; void carPlace(int, float *); float q[10], md = reach, bf = 0, bl = 0; if (interior) return 0;
    for (i = 0; i < carrosN(); i++) { float s, c, dx, dz, f, l, af, al, d, nx, nz; int w; if (i == dirigindo || !carAlive(i)) continue; carPlace(i, q); if (q[4] * q[4] + q[5] * q[5] > 1 || fabsf(q[1] - py) > 1.4f) continue; dx = px - q[0]; dz = pz - q[2]; if (dx * dx + dz * dz > 49) continue;
        s = sinf(q[3]); c = cosf(q[3]); f = dx * s + dz * c - q[9]; l = dx * c - dz * s; af = fabsf(f) - q[8]; al = fabsf(l) - q[7]; w = al >= af ? (l > 0 ? 0 : 1) : (f > 0 ? 2 : 3); d = sqrtf((af > 0 ? af * af : 0) + (al > 0 ? al * al : 0)); if (d >= md) continue;
        nx = w == 0 ? c : w == 1 ? -c : w == 2 ? s : -s; nz = w == 0 ? -s : w == 1 ? s : w == 2 ? c : -c; if (facing && d > .55f && sinf(rumo) * nx + cosf(rumo) * nz > .35f) continue; md = d; best = i; face = w; bf = f; bl = l; }
    if (best < 0) return 0; coverCar = best; coverFace = face; coverF = bf; coverL = bl; coverOff = COVER_LOW; { float x = px, z = pz; if (coverCarPlace() <= 0) { px = x; pz = z; coverCar = -1; return 0; } } if (!baixa) { coverOff = COVER_HIGH; coverCarPlace(); }
    coberto = 1; agachado = 0; return 1; }
int coverSay(float *q) { q[0] = coverFace; q[1] = coverOff; q[2] = nX; q[3] = nZ; q[4] = baixa; q[5] = coverF; q[6] = coverL; return coberto ? coverCar : -2; } /* bench */
int cobreTenta(void) {
    int k; float d; coverCar = -1; { float wd = 1.4f, x, z, a, b; for (d = .1f; d < 1.4f; d += .12f) { x = a = px + sinf(rumo) * d; z = b = pz + cosf(rumo) * d; paredes(&a, py + .25f, &b); if (fabsf(a - x) + fabsf(b - z) > .01f) { wd = d + .2f; break; } } if (coverCarNear(wd, 1)) return 1; }
    for (k = 0; k < 7; k++) {
        static const float desvio[] = {0, -.5f, .5f, -1, 1, -1.6f, 1.6f};
        float a = (k < 3 ? rumo : yaw) + desvio[k];
        for (d = .1f; d < 1.7f; d += .12f) {
            float x = px + sinf(a) * d, z = pz + cosf(a) * d;
            if (!bate(x, z, 1.0f, &nX, &nZ)) continue;
            paredes(&x, py, &z); px = x + nX * .04f; pz = z + nZ * .04f;
            baixa = !bate(px - nX * .12f, pz - nZ * .12f, 1.95f, 0, 0); coverOff = 0;
            coberto = 1; agachado = 0; return 1;
        }
    }
    return 0;
}
enum { X_LONGA, X_LUTA = 7, X_GOLPE = 9, X_APANHA = 13, X_EMPURRA = 15, X_NADO, X_COME = 19, X_JOGA, X_ESPERA }; static int C_X[25]; extern int armaLonga, novoGolpe;
float tetoSala(float x, float z, float y);
#define JATO_F 1.2f /* bocal do caminhao de bombeiros: frente e altura */
#define JATO_A 3.0f
static int jato_; float carroAltura(int i); void jatoAnda(float x, float y, float z, float vx, float vz, float yaw_, float pit_, int liga, float dt);
int carroOcupado(int i); void pedExpulsa(int carro); void fogoAnda(float dt); void fogoDesenha(void); float carroEster(int i); static int C_PULA, C_DIR[3]; static float vPx, vPz; /* velocidade de quem pulou do carro */
void carroEntrada(int i, float *x, float *z, float *y, float *r, float *alto); void somVeiculo(int tipo, float v, float acel, float pneu, int buzina); void soltosEmpurra(float x, float y, float z, float vx, float vz); extern int soLeves; float tCam, lyG; static float tClarCarro;
void tiroDoCarro(void); static int tiroCarro(float dt, int aperta) { static float esp; if (esp > 0) esp -= dt; if (!aperta || esp > 0) return 0; esp = .11f; tClarCarro = .05f; { void carWindowOut(int, int); carWindowOut(dirigindo, 4); } /* como no jogo: o vidro do motorista sai antes do primeiro tiro */ som("uzi", 85); tiros++; tiroDoCarro(); return 1; }
/* mounting.c: subir e descer da moto, capacete e garupa */
int montariaAtiva(void), montariaAto(void), montariaClipe(int); void montariaCancela(void), montariaLimpa(void), montariaAnda(float, Pose *, int, int), montariaSegura(float, u16 *, u16 *, float *), montariaPose(Pose *), montariaSolo(float, int), montariaPoseSolo(Pose *), montariaDesenha(const Pose *, const float *), montariaChaoDesenha(float); float montariaFoco(float *, float *, float *);
static int soltou; static void carroSegura_(int i) { extern int carroSegura; carroSegura = i; } static int nikoDentro, C_ENTRA, C_SAI, noCarro, carroAlvo, C_ROUBO = -1, C_ROUBO_ARMA = -1, roubaC = -1; static float roubaT; /* roubo de carro: o Niko tira o motorista (desarmado ou armado) antes de entrar */ static float tCarro, pX, pY, pZ, pR;
int persNoCarro(int *c) { *c = noCarro == 2 ? dirigindo : carroAlvo; return noCarro; }
void persPoeNoCarro(int c) { noCarro = 2; dirigindo = carroAlvo = c; nikoDentro = 1; } /* teste */ void persForaDoCarro(void) { noCarro = 0; dirigindo = -1; nikoDentro = 0; }
static int C_ESOBE = -1, C_EDESCE = -1, C_EPARADO = -1; static float *esc_; static int nesc_ = -1, naEsc = -1; static float tEsc; /* escadas de mao (ESCADAS.DAT, tools/ladders.py) */
/* quedas: 1 tropeca (queda baixa), 2 rola (queda alta), 3 arremessado: tomba no ar, fica no chao e levanta */
void avisoTela(const char *s, float t); int ejetados; int carroTombado(int i); void carroVidro(int i); int golpeando(void); int jogadorCorpo(float vx, float vy, float vz, float giro, int modo); int jogTirosCai; static int queda, C_TROP = -1, C_ROLA = -1, C_TOMBA = -1, C_ERGUE = -1, C_LIVRE = -1, C_NADA3 = -1, C_BEB[4] = {-1, -1, -1, -1}; static float tQueda, velNaq; static float bonVy, bonDeita, tVoa; /* r84: queda 5: o corpo do Niko e da fisica (ragdoll.c); 6: levantando */
#ifndef LEVE
void celularFeet(float *f) { int i, n = 0; for (i = 0; i < (int)niko.nb && n < 6; i++) if (!strcmp(niko.os[i].nome, "Char_L_Foot") || !strcmp(niko.os[i].nome, "Char_R_Foot")) { f[n++] = eu.G[i][3]; f[n++] = eu.G[i][7]; f[n++] = eu.G[i][11]; } }
#endif
static void foneTroca(int c) { static int last = -1; static u32 when; int fresh = c != last || quadroN - when > 1; last = c; when = quadroN; /* the weapons clear eu.sobre every frame: the blend starts only when the gesture really changes, or the legs would never follow the walk */ if (fresh && eu.temPose) { memcpy(eu.deQ, eu.atQ, sizeof eu.deQ); if (eu.mistura >= 1) memset(eu.ajuste, 0, sizeof eu.ajuste); eu.mistura = 0; eu.tMist = .22f; } eu.sobre = c; } /* celular: passa de um gesto ao outro sem salto */
static int C_CAI, C_FONE[5], C_MOTO, C_RENDE = -1, C_RENDE_FICA = -1, C_ALGEMADO = -1; int policiaPrende(float *t); int policiaMorto(void); extern int vida;
float olhoCab[3]; static int C_REA[3], C_PARADO, C_ANDA, C_CORRE, C_SPRINT, C_DECOLA, C_AR, C_POUSA, C_PULO, C_SIN[4] = {-1, -1, -1, -1}, C_BOL = -1, C_SENTA = -1, C_CAMA[3] = {-1, -1, -1}, C_BANCA = -1, C_DIGITA = -1;
/* r88: a movement of a mission (script_scene.c) on Niko, with a pose of its own, without touching his movements */
int storyNiko(void); const Modelo *nikoUpper(Pose *); int nikoMove(Modelo *mov, Pose *s, float t, int loop) { static Modelo keep; float dt = t - s->tempo; keep = niko; modeloAnimDe(&niko, mov); if (dt < 0 || dt > .2f) dt = dtQuadro; poseToca(s, 0, 0, loop, &niko); s->clipe = 0; s->tempo = t; if (loop) s->tempo = fmodf(t, niko.cl[0].dur); modeloPose(&niko, s); modeloDesenha(&niko, s, px, py, pz, rumo); niko = keep; return 1; }
static void toca(int c, float dt, int repete) { poseToca(&eu, c, dt, repete, &niko); }
/* quem move o Niko e outro modulo (taxi, amigos): 0 parado, 1 andando, 2 sentando no banco do carona */
static int nikoMovido; float nikoCaronaDur(void) { int c = modeloClipe(&niko, "carona_entra"); return c < 0 ? 1.2f : niko.cl[c].dur; }
void nikoCaminha(int modo, float dt) { int c = modo == 2 ? modeloClipe(&niko, "carona_entra") : -1; nikoMovido = 1; eu.sobre = -1; if (modo == 2 && c >= 0) { if (eu.clipe != c) eu.tMist = .15f; toca(c, dt, 0); } else toca(modo == 1 ? C_ANDA : C_PARADO, modo == 1 ? dt * 1.2f : dt, 1); }
/* lojas de roupa: troca o corpo do Niko por ROUPAnn.DAT (mesmo esqueleto e animacoes, texturas nos mesmos numeros); n < 0: a roupa original */
int roupaAtual = -1;
int persCorpo(u8 *d) { /* troca o corpo pelo bloco d (formato do PERS.DAT), que passa a ser dele */
    Modelo t; int fx = modeloIdFixo, r; u32 i; if (!d) return 0; if (((u32 *)d)[0] != niko.nb || ((u32 *)d)[3] > 8) { free(d); return 0; }
    espera(); for (i = 0; i < niko.ntx; i++) texSolta(niko.tex0 + i); /* as cores antigas saem da VRAM: antes cada troca deixava as velhas la */
    modeloIdFixo = niko.tex0; ossosTodos = 1; r = modeloLeMem(&t, d, "ANIM.DAT"); ossosTodos = 0; modeloIdFixo = fx; if (!r) return 0;
    t.semVerso = 1; modeloSolta(&niko); niko = t; return 1;
}
int persRoupa(int n) { char a[16]; if (n >= 0) sprintf(a, "ROUPA%02d.DAT", n); else strcpy(a, "PERS.DAT"); if (!persCorpo(leTudo(a))) return 0; roupaAtual = n; return 1; }
int persInicia(void) {
    MEMO("pre niko"); ossosTodos = 1; int leu = modeloLe(&niko, "PERS.DAT", "ANIM.DAT"); MEMO("niko"); ossosTodos = 0; if (!leu) return 0; { u32 i_; for (i_ = niko.ntx; i_ < 8; i_++) texNovo(); } /* chapeu e oculos: numeros reservados */
    niko.semVerso = 1; eu.sobre = -1; eu.mistura = 1;
    C_PARADO = modeloClipe(&niko, "idle"); C_ANDA = modeloClipe(&niko, "walk"); C_CORRE = modeloClipe(&niko, "run"); C_SPRINT = modeloClipe(&niko, "sprint");
    C_DECOLA = modeloClipe(&niko, "jump_takeoff_l"); C_AR = modeloClipe(&niko, "jump_inair_l"); C_POUSA = modeloClipe(&niko, "jump_land_l"); C_PULO = modeloClipe(&niko, "jump_on_spot");
    armasInicia(&niko); MEMO("armas"); pedsInicia(); MEMO("peds"); carrosInicia(); MEMO("carros"); policiaInicia(); MEMO("policia");
    C_TROP = modeloClipe(&niko, "tropeca"); C_ROLA = modeloClipe(&niko, "queda_rola"); C_TOMBA = modeloClipe(&niko, "tomba"); C_ERGUE = modeloClipe(&niko, "ergue"); C_LIVRE = modeloClipe(&niko, "queda_livre"); C_NADA3 = modeloClipe(&niko, "nado_dispara"); C_BEB[0] = modeloClipe(&niko, "bebado_fica"); C_BEB[1] = modeloClipe(&niko, "bebado_anda"); C_BEB[2] = modeloClipe(&niko, "bebado_cai"); C_BEB[3] = modeloClipe(&niko, "bebado_ergue"); /* 0 (parado) se faltar no ANIM.DAT */
    C_ROLAR[0] = modeloClipe(&niko, "rola_f"); C_ROLAR[1] = modeloClipe(&niko, "rola_t"); C_ROLAR[2] = modeloClipe(&niko, "rola_e"); C_ROLAR[3] = modeloClipe(&niko, "rola_d");
    C_CAI = modeloClipe(&niko, "cai"); C_ESOBE = modeloClipe(&niko, "escada_sobe"); C_EDESCE = modeloClipe(&niko, "escada_desce"); C_EPARADO = modeloClipe(&niko, "escada_parado"); C_RENDE = modeloClipe(&niko, "rende"); C_RENDE_FICA = modeloClipe(&niko, "rende_fica"); C_ALGEMADO = modeloClipe(&niko, "algemado"); { static const char *f_[] = {"cel_tira", "cel_olha", "cel_ouvido", "cel_fala", "cel_guarda"}; int i_; for (i_ = 0; i_ < 5; i_++) C_FONE[i_] = modeloClipe(&niko, f_[i_]); }
    { void nuvemInicia(void); nuvemInicia(); } vidaInicia(); flinchInicia(); bandidosInicia(); MEMO("bandidos"); veiculosInicia(); { void motoqueirosInicia(void); motoqueirosInicia(); } MEMO("veiculos"); { void formasInicia(void); formasInicia(); } interioresInicia(); MEMO("interiores"); menuInicia(); MEMO("menu"); C_MOTO = modeloClipe(&niko, "moto");
    C_SIN[0] = modeloClipe(&niko, "sinuca_in"); C_SIN[1] = modeloClipe(&niko, "sinuca_mira"); C_SIN[2] = modeloClipe(&niko, "sinuca_tacada"); C_SIN[3] = modeloClipe(&niko, "sinuca_fim"); C_BOL = modeloClipe(&niko, "boliche_joga"); C_REA[0] = modeloClipe(&niko, "boliche_vibra"); C_REA[1] = modeloClipe(&niko, "boliche_xinga"); C_REA[2] = modeloClipe(&niko, "sinuca_giz"); C_SENTA = modeloClipe(&niko, "senta_fica"); C_DIGITA = modeloClipe(&niko, "digita"); if (!C_DIGITA) C_DIGITA = -1; if (!C_SENTA) C_SENTA = -1; C_CAMA[0] = modeloClipe(&niko, "deita"); C_BANCA = modeloClipe(&niko, "banca_pega"); if (!C_BANCA) C_BANCA = -1; C_CAMA[1] = modeloClipe(&niko, "dormindo"); C_CAMA[2] = modeloClipe(&niko, "levanta_cama");
    C_AG[0] = modeloClipe(&niko, "ag_parado"); C_AG[1] = modeloClipe(&niko, "ag_anda"); C_AG[2] = modeloClipe(&niko, "ag_corre");
    C_SOBE = modeloClipe(&niko, "sobe"); C_CERCA = modeloClipe(&niko, "cerca"); C_CERCA2 = modeloClipe(&niko, "cerca_fim");
    {   static const char *nc[2][2][2] = {{{"cob_alta_e", "cob_alta_ea"}, {"cob_alta_d", "cob_alta_da"}}, {{"cob_baixa_e", "cob_baixa_ea"}, {"cob_baixa_d", "cob_baixa_da"}}};
        int i; for (i = 0; i < 8; i++) C_COB[i >> 2][i >> 1 & 1][i & 1] = modeloClipe(&niko, nc[i >> 2][i >> 1 & 1][i & 1]);
    }
    {   static const char *l_[] = {"longa_parado", "longa_anda", "longa_corre", "longa_dispara", "longa_ag", "longa_ag_anda", "longa_ag_corre", "luta", "luta_anda", "golpe0", "golpe1", "golpe2", "golpe3", "apanha0", "apanha1", "empurra", "nado_parado", "nado_anda", "nado_corre", "come", "joga_fora", "espera0", "espera1", "espera2", "espera3"}; int i; for (i = 0; i < 25; i++) C_X[i] = modeloClipe(&niko, l_[i]); }
    C_ROUBO = modeloClipe(&niko, "roubo"); C_ROUBO_ARMA = modeloClipe(&niko, "roubo_arma"); C_ENTRA = modeloClipe(&niko, "get_in_ds"); C_SAI = modeloClipe(&niko, "get_out_ds"); C_PULA = modeloClipe(&niko, "pula_carro"); C_DIR[0] = modeloClipe(&niko, "dirige"); C_DIR[1] = modeloClipe(&niko, "dirige_e"); C_DIR[2] = modeloClipe(&niko, "dirige_d");
    terceira = 1; return 1;
}
void cameraFixa(float x, float y, float z, float yaw_, float pit_) { cx = x; cy = y; cz = z; yaw = yaw_; pit = pit_; }
void persPoe(float x, float z, float r) { if (eu.boneco) { bonecoLarga(&eu); if (queda >= 5) queda = 0; eu.clipe = -1; }
    float y = chao(x, z, 23); if (y < -1e8) return;
    px = x; py = y; pz = z; rumo = yaw = r; pit = -.18f; vy = 0; estado = CHAO;
}
void persPoeY(float x, float y, float z, float r) { if (eu.boneco) { bonecoLarga(&eu); if (queda >= 5) queda = 0; eu.clipe = -1; }
    posto = 1; px = x; py = y; pz = z; rumo = yaw = r; pit = -.18f; vy = 0; estado = CHAO; eu.clipe = -1;
}
/* cabeca acompanha a camera ate onde o pescoco vai; balanco de quem leva golpe */
static float tApanha, tAg; static float tiroX, tiroZ, tiroHa; void jogadorTiro(float x, float z) { void carShotFrom(float, float); tiroX = x; tiroZ = z; tiroHa = .2f; carShotFrom(x, z); } /* de onde veio o tiro que acertou */
#include "cover_moves.h"
static float tSoco; static int qualSoco;
void jogadorApanha(int dano) { void batHurt(void); vida -= dano; batHurt(); tSoco = .75f; qualSoco ^= 1; eu.clipe = golpeando() ? eu.clipe : -1; som("soco", 100); }
static void apanhou(void) { if (tApanha > 0) { float e = sinf(PI * (1 - tApanha / .35f)); tApanha -= dtQuadro; if (tSoco <= 0 && !flinchTem()) { eu.inclina -= .38f * e; eu.torce += .25f * e; } } }
/* mirando, as pernas seguem o passo e o tronco vira e inclina para onde a mira aponta */
static float corpoT, corpoP;
static void miraCorpo(float dt, int liga, int andando, float dir) {
    extern float miraYaw, miraPit; float yaw_ = yaw + (liga ? miraYaw : 0), k = 1 - expf(-11 * dt), a = 0, p_ = 0;
    if (liga) {
        float q = yaw_ - rumo; q = atan2f(sinf(q), cosf(q));
        if (andando) { float d = atan2f(sinf(dir - yaw), cosf(dir - yaw)), e; if (d > PI / 2) d -= PI; if (d < -PI / 2) d += PI; if (d > .95f) d = .95f; if (d < -.95f) d = -.95f; e = yaw + d - rumo; rumo += atan2f(sinf(e), cosf(e)) * k; }
        else if (fabsf(q) > .75f) rumo += (q > 0 ? q - .75f : q + .75f); /* parado, os pes so se mexem quando a cintura nao alcanca */
        a = yaw_ - rumo; a = atan2f(sinf(a), cosf(a)); p_ = (pit + miraPit) * .95f + .06f; if (p_ > .7f) p_ = .7f; if (p_ < -.7f) p_ = -.7f;
        corpoT = a; if (corpoT > 1.2f) corpoT = 1.2f; if (corpoT < -1.2f) corpoT = -1.2f;
    } else corpoT -= corpoT * k;
    corpoP += (p_ - corpoP) * k;
}
const float *nikoHand(void) { return eu.G[71]; } /* bench */
static void corpoMira(void) { if (estado != CHAO || tRolar > 0) corpoT = corpoP = 0; eu.torce += corpoT; eu.inclina -= corpoP; }
static void cabeca(float dt, int solta_) {
    float a = yaw - rumo, p_ = pit, k = 1 - expf(-7 * dt); a = atan2f(sinf(a), cosf(a));
    if (!solta_ || fabsf(a) > 2.1f) a = p_ = 0; else p_ = p_ * 1.1f + .16f;
    if (a > 1.15f) a = 1.15f;
    if (a < -1.15f) a = -1.15f;
    if (p_ > .5f) p_ = .5f;
    if (p_ < -.6f) p_ = -.6f;
    eu.olha += (a - eu.olha) * k; eu.olhaP += (p_ - eu.olhaP) * k;
}
/* bracadas de crawl e batida de pernas; parado, mantem a cabeca fora da agua mexendo bracos e pernas */
static void nadoPose(Pose *s) { poseLimpa(s); /* o corpo vem dos clipes de nado do jogo */
}
/* dentro de sala a camera nao passa do teto nem do piso */
static void camTeto(void) { if (!interior) return; float t_ = 1e9f; int e; for (e = 1; e <= 3; e++) { float u = e / 3.0f, x = px + (cx - px) * u, z = pz + (cz - pz) * u, c_ = chao(x, z, py + .35f), h_; h_ = tetoSala(x, z, c_ > py - 4 && c_ < py - .25f ? c_ + 1.2f : py + 1.2f); if (h_ < t_) t_ = h_; } /* na escada o teto de tras e mais baixo que a cabeca */
    if (cy > t_ - .18f) cy = t_ - .18f; { float c_ = chao(cx, cz, py + .35f), m_ = c_ > py - 4 && c_ < py - .25f ? c_ + .5f : py + .35f; if (cy < m_) cy = m_; } }
/* recua a camera ate a parede mais perto */
static void camAtras(float alto_, float d_) {
    float c_ = cosf(pit), ox = -sinf(yaw) * c_ * d_, oz = -cosf(yaw) * c_ * d_, ate_ = 1; int e; for (e = 1; e <= 5; e++) { float u = e / 5.0f, qx = px + ox * u, qz = pz + oz * u, bx = qx, bz = qz; paredes(&bx, py + alto_ - 1.15f, &bz); if (fabsf(bx - qx) + fabsf(bz - qz) > .03f) { ate_ = (e - 1) / 5.0f; if (ate_ < .25f) ate_ = .25f; break; } }
    cx = px + ox * ate_; cz = pz + oz * ate_; cy = py + alto_ - sinf(pit) * d_ * ate_; camTeto();
}
int interiorOcupado(void), armariaAberta(void); /* menu de loja, minijogo, cama ou trem: o controle e deles */
static void vira(float alvo, float dt) { float d = alvo - rumo, k = 1 - expf(-(agachado ? 9 : 13) * dt); rumo += atan2f(sinf(d), cosf(d)) * k; }
/* r84: entrega o corpo do Niko a fisica. 0: nao da agora (sala, agua, no carro, sem vaga) e quem chamou usa a animacao */
int jogadorCorpo(float vx, float vy, float vz, float giro, int modo) { float v[3] = {vx, vy, vz}; if (interior || nadando || dirigindo >= 0 || noCarro || !niko.ncl || C_ERGUE < 0 || naEsc >= 0 || estado == ESCALA || veiculoMontado() >= 0) return 0;
    if (!bonecoNasce(&niko, &eu, px, py + salto, pz, &rumo, v, modo, vida > 0)) return 0; if (modo == B_QUEDA) bonecoLanca(&eu, vx, vy, vz, giro); queda = 5; tQueda = 0; bonVy = vy; bonDeita = 0; if (estado != CHAO) estado = CHAO; salto = 0; agachado = coberto = 0; tRolar = 0; tVoa = 0; eu.sobre = -1; return 1; }
int jogadorNoCorpo(void) { return eu.boneco; } const Pose *jogadorPose(void) { return &eu; }
static void camCorpo(float dt, float dist) { static float d = 3; float cp = cosf(pit), ate = 1; int e; d += (dist - d) * (1 - expf(-4 * dt)); float ox = -sinf(yaw) * cp * d, oz = -cosf(yaw) * cp * d; for (e = 1; e <= 5; e++) { float u = e / 5.0f, qx = px + ox * u, qz = pz + oz * u, bx = qx, bz = qz; paredes(&bx, py - sinf(pit) * d * u, &bz); if (fabsf(bx - qx) + fabsf(bz - qz) > .03f) { ate = (e - 1) / 5.0f; if (ate < .25f) ate = .25f; break; } }
    cx = px + ox * ate; cz = pz + oz * ate; cy = py + .95f - sinf(pit) * d * ate; camTeto(); }
/* r85: dano de queda so de alto (6 m para cima; uns 24 m matam) e o grito do jogo enquanto cai */
#define DANO_V 12.0f
/* r86: pouso. O que o corpo sente e a velocidade contra o chao de verdade: descendo uma rampa no sentido dela o tranco e menor, contra a rampa e maior */
static float impactoPouso(float v, float solo_, float vh) { float s = sinf(rumo), c = cosf(rumo), a = chaoPasso(px + s * .5f, pz + c * .5f, solo_ + .7f), b = chaoPasso(px - s * .5f, pz - c * .5f, solo_ + .7f), l = chaoPasso(px + c * .5f, pz - s * .5f, solo_ + .7f), r = chaoPasso(px - c * .5f, pz + s * .5f, solo_ + .7f), f, t, n;
    if (a < -1e8f || b < -1e8f || fabsf(a - b) > 1.4f) a = b = solo_; if (l < -1e8f || r < -1e8f || fabsf(l - r) > 1.4f) l = r = solo_; f = a - b; t = l - r; n = 1 / sqrtf(1 + f * f + t * t); return (v + vh * f) * n; }
/* cabe um rolamento a frente? parede, degrau alto ou beirada: nao */
static int cabeRolar(float solo_) { int k; float s = sinf(rumo), c = cosf(rumo), y = solo_; for (k = 1; k <= 4; k++) { float x = px + s * k * .75f, z = pz + c * k * .75f, x0 = x, z0 = z, g; paredes(&x, y, &z); if (fabsf(x - x0) + fabsf(z - z0) > .12f) return 0; g = chaoPasso(x0, z0, y + .7f); if (g < -1e8f || fabsf(g - y) > .6f) return 0; y = g; } return 1; }
static float rolaVel = 1.15f, rolaSobra; int pousoTipo; float pousoForca; /* bancada: 1 rolou, 2 tropecou, 3 desabou */
#define ROLA_MPS 1.79f /* jump_land_roll: 3,47 m em 1,94 s, medido no clipe */
static int danoQueda(float v) { int d = (int)((v - DANO_V) * 8); return d < 0 ? 0 : d > 200 ? 200 : v > 24 ? 200 : d; }
static int gritou; int gritosQueda; static void gritaQueda(float vy_, float solo) { void falaCorta(void); if (gritou || interior || vy_ > -8.5f || (solo > -1e8f && py - solo < 5)) return; falaCorta(); gritou = 1; if (fala(15, 15, 0, 3)) gritosQueda++; }
static void calaQueda(void) { void falaCorta(void); if (gritou) falaCorta(); gritou = 0; }
/* um quadro com o corpo solto. 1: ainda sem comando */
static int corpoAnda84(float dt, float lx, float ly) {
    float y0 = py, vy_; int st; if (!eu.boneco) return 0; tQueda += dt; eu.sobre = -1; if (bonecoModo(&eu) != B_EQUIL) arma = 0; st = bonecoSegue(&eu, &px, &py, &pz, &rumo, dt); vy_ = dt > 0 ? (py - y0) / dt : 0;
    if (vy_ < -8.5f) gritaQueda(vy_, chao(px, pz, py + 1)); if (bonVy < -7 && vy_ > bonVy * .40f) { int d_ = danoQueda(-bonVy); calaQueda(); bonVy = 0; som("soco", 100); if (vida > 0 && d_ > 0) jogadorApanha(d_); } else if (vy_ < bonVy || bonVy > -7) bonVy = vy_; /* guarda a maior velocidade: o corpo freia em varios quadros */
    if ((py < .1f && aguaPiso(px, pz, py)) || lakeDepth(px, pz, py) > 1.25f) { bonecoLarga(&eu); queda = 0; eu.clipe = -1; rumo = yaw; return 0; } /* caiu na agua: nada */
    if (bonecoModo(&eu) == B_EQUIL && fabsf(lx) + fabsf(ly) > .3f) { float a = -ly, b = lx; bonecoVira(&eu, (sinf(yaw) * a - cosf(yaw) * b) * .9f * dt, (cosf(yaw) * a + sinf(yaw) * b) * .9f * dt); } /* o direcional ajuda a se equilibrar */
    if (st == 3) { bonecoErgue(&eu, &niko, C_PARADO, .3f, &px, &py, &pz, &rumo); queda = 0; tAg = .3f; }
    else if (st != 1) { bonDeita += dt; if (st == 0) { queda = 0; eu.clipe = -1; rumo = yaw; } else if (bonDeita > .25f && vida > 0) { bonecoErgue(&eu, &niko, C_ERGUE, .5f, &px, &py, &pz, &rumo); queda = 6; tQueda = 0; } }
    if (tQueda > 14 && eu.boneco > 0) { bonecoErgue(&eu, &niko, C_ERGUE, .5f, &px, &py, &pz, &rumo); queda = 6; tQueda = 0; } /* o comando sempre volta */
    return 1; }
static void persAnda_(float lx, float ly, float rx, float ry, u16 t) {
    { extern float webRy; webRy = ry; }
    static u16 ant; static u32 antes;
    u32 agora = ciclos(); float dt = antes ? (agora - antes) / 294912000.0f : 0; antes = agora; if (dt > .05f) dt = .05f;
    u16 novo = t & ~ant; ant = t;
    if (!posto && interior) posto = 1;
    if (!posto) { if (chao(-48, 112, 23) < -1e8) return; persPoe(-48, 112, PI); posto = 1; }
    { extern int cenaMundo; int showParte(void), showAndaSala(float, u16, int); void carrosCenaAnda(float); perto3d = showParte() >= 0 ? .1f : .4f; if (cenaMundo) { carrosCenaAnda(dt); showAndaSala(dt, novo, 0); return; } } /* cena na cidade: so ela anda */
    if (menuAnda(novo)) return;
    { extern float zonaMostra; if ((novo & PAD_DOWN) && !interior) zonaMostra = 4; } /* D-pad para baixo: bairro e carro no canto direito */
    if (scoped) { scopeZoom(ly, dt); lx = ly = 0; rx *= 2.2f / scopeNow(); ry *= 2.2f / scopeNow(); } /* the scope: slower the closer it looks, and Niko stands still */
    if (!miraPresa()) pit -= ry * 1.7f * sens * dt; { float t_ = nadando ? .12f : .6f; if (pit > t_) pit = t_; } /* nadando, olhar mais para cima tirava o Niko da tela */ if (pit < -.9f) pit = -.9f;
    MEDE(8, carrosAnda(dt)); SUSP(0, somAnda(dt, novo)); SUSP(1, bandidosAnda(dt));
    int morto_; { void notasAnda(float); notasAnda(dt); } SUSP(2, morto_ = policiaAnda(dt)); if (morto_) {
        noCarro = 0; arma = 0;
        if (policiaMorto()) { static u32 q84_; if (!eu.boneco && quadroN - q84_ > 2 && eu.clipe != C_CAI) jogadorCorpo(sinf(rumo) * .3f, 0, cosf(rumo) * .3f, .5f, B_QUEDA); q84_ = quadroN; if (eu.boneco) { bonecoTonus(&eu, 0); corpoAnda84(dt, 0, 0); } else { if (eu.clipe != C_CAI) eu.clipe = -1; eu.sobre = -1; toca(C_CAI, dt, 0); } }
        else { float tp_; if (policiaPrende(&tp_) == 2) { eu.sobre = -1; toca(C_ALGEMADO >= 0 ? C_ALGEMADO : C_RENDE_FICA >= 0 ? C_RENDE_FICA : C_PARADO, dt, 1); } } /* preso: maos para tras, algemado */
        /* a camera sobe e mostra o corpo inteiro no chao */
        static float longe_ = 3.6f; float k_ = 1 - expf(-2.2f * dt), bx, by; if (!policiaMorto()) longe_ = 3.6f;
        pit += (-.72f - pit) * k_; longe_ += (5.2f - longe_) * k_; modeloRaiz(&niko, C_CAI, &bx, &by); if (!policiaMorto() || eu.boneco) by = 0;
        float cp_ = cosf(pit), ax = px + sinf(rumo) * by * .7f, az = pz + cosf(rumo) * by * .7f; cx = ax - sinf(yaw) * cp_ * longe_; cy = py + .5f - sinf(pit) * longe_; cz = az - cosf(yaw) * cp_ * longe_;
        return;
    }
    { float tp_; if (dirigindo < 0 && !interior && C_RENDE >= 0 && policiaPrende(&tp_) == 1 && !({ static float f_; void policiaFoge(void); f_ = fabsf(lx) + fabsf(ly) > .5f ? f_ + dt : 0; if (f_ > .2f) policiaFoge(); f_ > .2f; })) { /* o guarda chegou: maos ao alto, parado, ate algemar */
        eu.sobre = -1; arma = 0; if (tp_ < niko.cl[C_RENDE].dur) { if (eu.clipe != C_RENDE) eu.clipe = -1; toca(C_RENDE, dt, 0); } else toca(C_RENDE_FICA >= 0 ? C_RENDE_FICA : C_RENDE, dt, 1);
        MEDE(9, pedsAnda(dt)); camAtras(1.6f, 3.2f); return; } }
    if (nesc_ < 0) { u32 *d_ = leTudo("ESCADAS.DAT"); nesc_ = d_ ? (int)d_[0] : 0; esc_ = d_ ? (float *)(d_ + 1) : 0; }
    if (eu.boneco) { MEDE(9, pedsAnda(dt)); if (corpoAnda84(dt, lx, ly)) { camCorpo(dt, bonecoModo(&eu) == B_EQUIL ? 3.1f : 4.2f); return; } }
    if (naEsc < 0 && nesc_ > 0 && C_ESOBE >= 0 && !interior && dirigindo < 0 && estado == CHAO && (novo & PAD_TRIANGLE)) { int k_; /* Triangulo perto da base sobe; perto do topo, desce */
        for (k_ = 0; k_ < nesc_; k_++) { float *b = esc_ + 8 * k_, fx_ = b[0] + b[6] * .45f - px, fz_ = b[2] + b[7] * .45f - pz, gx_ = b[3] - b[6] * .7f - px, gz_ = b[5] - b[7] * .7f - pz;
            if (fx_ * fx_ + fz_ * fz_ < 1.3f * 1.3f && fabsf(py - b[1]) < 1.2f) { naEsc = k_; tEsc = 0; break; }
            if (gx_ * gx_ + gz_ * gz_ < 1.5f * 1.5f && fabsf(py - b[4]) < 1.3f) { naEsc = k_; tEsc = b[4] - b[1] - .25f; break; } }
        if (naEsc >= 0) { eu.clipe = -1; eu.sobre = -1; arma = 0; novo &= ~PAD_TRIANGLE; } }
    if (naEsc >= 0) { float *b = esc_ + 8 * naEsc, L_ = b[4] - b[1], sobe_ = -ly; int c_;
        if (sobe_ > .3f) tEsc += .81f * dt; else if (sobe_ < -.3f) tEsc -= .81f * dt;
        if (novo & PAD_CROSS) { naEsc = -1; px = b[0] + b[6] * .7f; pz = b[2] + b[7] * .7f; py = b[1] + (tEsc > 0 ? tEsc : 0); estado = CHAO; vy = 0; } /* X solta da escada */
        else if (tEsc >= L_ - .2f) { float y_; naEsc = -1; px = b[3] - b[6] * .8f; pz = b[5] - b[7] * .8f; y_ = chao(px, pz, b[4] + 1.5f); py = y_ > -1e8f ? y_ : b[4]; estado = CHAO; vy = 0; eu.clipe = -1; } /* chegou ao topo: passa para o telhado */
        else if (tEsc <= 0 && sobe_ < -.3f) { naEsc = -1; px = b[0] + b[6] * .6f; pz = b[2] + b[7] * .6f; py = b[1]; estado = CHAO; vy = 0; eu.clipe = -1; } /* chegou embaixo */
        else { if (tEsc < 0) tEsc = 0; px = b[0] + b[6] * .38f; pz = b[2] + b[7] * .38f; py = b[1] + tEsc; rumo = atan2f(-b[6], -b[7]); c_ = sobe_ > .3f ? C_ESOBE : sobe_ < -.3f ? C_EDESCE : C_EPARADO; toca(c_ >= 0 ? c_ : C_PARADO, dt, 1); MEDE(9, pedsAnda(dt)); { float g_ = rumo - yaw; yaw += atan2f(sinf(g_), cosf(g_)) * (1 - expf(-6 * dt)); pit += (.18f - pit) * (1 - expf(-4 * dt)); } camAtras(1.3f, 3.6f); return; } } /* camera atras do Niko, olhando a escada um pouco para cima */
    { int lavagemAnda(float, u16); void lavagemCamera(void); if (noCarro == 2 && lavagemAnda(dt, novo)) { MEDE(9, pedsAnda(dt)); lavagemCamera(); return; } } /* lava-rapido e pintura */
    { int bancaAnda(float, u16, int, float), bancaNiko(float *, float *); void bancaCamera(void); float br_, bt_; if (C_BANCA >= 0 && bancaAnda(dt, novo, !interior && noCarro == 0 && estado == CHAO && !queda && veiculoMontado() < 0 && !celularAberto(), niko.cl[C_BANCA].dur)) { MEDE(9, pedsAnda(dt)); if (bancaNiko(&br_, &bt_)) { float d_ = br_ - rumo; rumo += atan2f(sinf(d_), cosf(d_)) * (1 - expf(-10 * dt)); eu.sobre = -1; if (eu.clipe != C_BANCA) eu.tMist = .2f; eu.clipe = C_BANCA; eu.mistura = 1; eu.tempo = bt_ < niko.cl[C_BANCA].dur ? bt_ : niko.cl[C_BANCA].dur - .01f; bancaCamera(); return; } } } /* banca de jornal */
    int fone_ = 0; { int va_, phoneState(void); SUSP(3, va_ = vidaAnda(dt, t, (interiorOcupado() || armariaAberta() || tRolar > 0) && phoneState() != 1 ? novo & ~PAD_UP : novo)); if (va_ == 2) { fone_ = 1; t = 0; novo = 0; } else if (va_) fone_ = 2; else { int phoneInHand(void); if (phoneInHand()) { fone_ = 1; t &= ~(PAD_CROSS | PAD_SQUARE); novo &= ~(PAD_SQUARE | PAD_CIRCLE); } } } /* com o celular na mao o Niko anda (o direcional e os botoes ficam com o celular) */
    if (fone_ == 2) {
        MEDE(9, pedsAnda(dt)); if (nikoMovido) { nikoMovido = 0; camAtras(1.7f, 4.2f); return; } eu.sobre = -1;
        {   float tf_; int fase_ = celularFase(&tf_);
            if (fase_) { int c_ = C_FONE[fase_ - 1]; float d_ = niko.cl[c_].dur; foneTroca(c_); eu.tSobre = fase_ == 2 ? (tf_ < d_ * .45f ? tf_ : d_ * (.45f + .05f * sinf((tf_ - d_ * .45f) * 1.6f))) : fase_ == 4 ? fmodf(tf_, d_) : tf_ < d_ ? tf_ : d_ - .01f; }
        }
        toca(C_PARADO, dt, 1); if (celularAberto()) cabeca(dt, 0);
        if (celularAberto()) camAtras(1.6f, 2.4f);
        return;
    }
    float carroSubmerso(int); if (noCarro == 2 && ((carroAfundando(dirigindo) && carroFunda(dirigindo) > 0 && ((novo & PAD_TRIANGLE) || carroFunda(dirigindo) > 3.2f)) || (carroSubmerso(dirigindo) > .4f && ((novo & PAD_TRIANGLE) || carroSubmerso(dirigindo) > 3)))) { /* o carro afunda: sai nadando pela porta, o carro continua descendo */
        float a_, x_, z_; int k_; carroAlvo = dirigindo; carroPorta(carroAlvo, &pX, &pZ, &pY, &pR); carroEntrada(carroAlvo, &pX, &pZ, &pY, &pR, &a_); carroAbre(carroAlvo, 1); dirigindo = -1; noCarro = 0; somVeiculo(0, 0, 0, 0, 0); x_ = px; z_ = pz;
        for (k_ = 0; k_ < 8; k_++) { float g_ = pR + k_ * PI / 4, r_ = k_ ? 2.2f : 0; if (lakeDepth(pX + sinf(g_) * r_, pZ + cosf(g_) * r_, pY) > 1 || naAgua(pX + sinf(g_) * r_, pZ + cosf(g_) * r_)) { x_ = pX + sinf(g_) * r_; z_ = pZ + cosf(g_) * r_; break; } }
        px = x_; pz = z_; py = -.6f; rumo = pR; estado = CHAO; queda = 0; eu.clipe = -1; eu.sobre = -1; velNaq = -1.5f; som("agua", 80); return; }
    if (noCarro == 2) {
        if ((novo & PAD_TRIANGLE) && carroVel(dirigindo) >= 2.5f && C_PULA >= 0) { /* pula com o carro andando: ele segue sozinho */
            float x_, z_; carroEstado(dirigindo, &x_, &z_, &vPx, &vPz); carroAlvo = dirigindo; carroPorta(carroAlvo, &pX, &pZ, &pY, &pR); carroAbre(carroAlvo, 1); dirigindo = -1; noCarro = 4; tCarro = 0; somVeiculo(0, 0, 0, 0, 0); { float al_; carroEntrada(carroAlvo, &pX, &pZ, &pY, &pR, &al_); } px = pX; pz = pZ; py = pY; rumo = pR; vPx = vPx * .85f + cosf(pR) * 1.8f; vPz = vPz * .85f - sinf(pR) * 1.8f; eu.clipe = -1; eu.sobre = -1; som("porta", 80); toca(C_PULA, 0, 0); return;
        }
        if ((novo & PAD_TRIANGLE) && carroVel(dirigindo) < 2.5f && carroTombado(dirigindo)) { /* r84: carro de lado ou de cabeca para baixo: sai rastejando para o lado livre */
            float x_, z_, a_, b_, y_ = carroAltura(dirigindo); int k_; carroEstado(dirigindo, &x_, &z_, &a_, &b_); for (k_ = 0; k_ < 8; k_++) { static const float A_[] = {PI / 2, -PI / 2, PI, 0, PI * .75f, -PI * .75f, PI / 4, -PI / 4}; float g_ = rumo + A_[k_], d_ = k_ == 2 || k_ == 3 ? 3.4f : 2.3f, qx = x_ + sinf(g_) * d_, qz = z_ + cosf(g_) * d_, bx = qx, bz = qz, h_ = chao(qx, qz, y_ + .9f); if (h_ < y_ - 1.8f || h_ > y_ + .8f) continue; paredes(&bx, h_, &bz); if (fabsf(bx - qx) + fabsf(bz - qz) > .05f) continue;
                px = qx; pz = qz; py = h_; rumo = g_; dirigindo = -1; noCarro = 0; nikoDentro = 0; estado = CHAO; somVeiculo(0, 0, 0, 0, 0); som("porta", 80); eu.sobre = -1; eu.clipe = -1; if (C_ERGUE >= 0) { queda = 6; tQueda = 0; toca(C_ERGUE, 0, 0); } return; }
            avisoTela("The doors are blocked. Rock the car with the left stick.", 3); }
        else if ((novo & PAD_TRIANGLE) && carroVel(dirigindo) < 2.5f) {
            carroAlvo = dirigindo; carroPorta(carroAlvo, &pX, &pZ, &pY, &pR); dirigindo = -1; noCarro = 3; tCarro = 0; eu.clipe = -1; carroAbre(carroAlvo, 1); somVeiculo(0, 0, 0, 0, 0);
        } else { SUSP(4, carroDirige(dirigindo, lx, rx, t, dt)); { int carroEjeta(float *); float ev_[3]; if (carroEjeta(ev_) && dirigindo >= 0 && vida > 0) { /* r84: pelo para-brisa */ float al_, s0_ = sinf(rumo), c0_ = cosf(rumo), v_ = sqrtf(ev_[0] * ev_[0] + ev_[2] * ev_[2]); int c_ = dirigindo; carroEntrada(c_, &pX, &pZ, &pY, &pR, &al_); if (!carroTombado(c_)) { float gx_ = pX + s0_ * .9f, gz_ = pZ + c0_ * .9f, k_ = v_ > 1 ? (v_ > 15 ? 15 : v_) * .62f / v_ : 0; dirigindo = -1; noCarro = 0; nikoDentro = 0; px = gx_; pz = gz_; py = pY + .35f; rumo = pR; somVeiculo(0, 0, 0, 0, 0); eu.sobre = -1; { eu.clipe = -1; toca(C_DIR[0] >= 0 ? C_DIR[0] : C_PARADO, .01f, 1); eu.mistura = 1; eu.temPose = 0; }
                if (jogadorCorpo(ev_[0] * k_, 3.0f, ev_[2] * k_, 3.2f, B_QUEDA)) { som("batida", 110); carroVidro(c_); jogadorApanha((int)((ev_[1] - 12) * 3.5f)); ejetados++; } else { dirigindo = c_; noCarro = 2; nikoDentro = 1; } return; } } } if (dirigindo >= 0 && carroTipo(dirigindo) == 22) { float jx_, jz_, jv_, jw_, s_ = sinf(rumo), c_ = cosf(rumo); carroEstado(dirigindo, &jx_, &jz_, &jv_, &jw_); jatoAnda(jx_ + s_ * JATO_F, carroAltura(dirigindo) + JATO_A, jz_ + c_ * JATO_F, jv_, jw_, yaw, pit, (t & PAD_L1) != 0, dt); jato_ = 1; } else tiroCarro(dt, (t & PAD_L1) != 0); MEDE(9, pedsAnda(dt)); return; }
    }
    if (!miraPresa()) yaw -= rx * 2.6f * sens * dt;
    if (noCarro == 5) { /* indo ate a porta do carro, contornando a lataria; empurrar o direcional de novo desiste */
        int carroContorna(int, int, float *, float *, float *, float *, float, float, int *), carroInteiro(int), par_ = 0, ch_ = 0; float f_ = sqrtf(lx * lx + ly * ly), qx_, qz_, a_, b_, d_ = 9; tCarro += dt; if (f_ < .3f) soltou = 1;
        if (carroInteiro(carroAlvo)) { carroEstado(carroAlvo, &qx_, &qz_, &a_, &b_); d_ = sqrtf((qx_ - px) * (qx_ - px) + (qz_ - pz) * (qz_ - pz)); }
        if (d_ > 12 || tCarro > 8 || (soltou && f_ > .6f) || (novo & (PAD_CIRCLE | PAD_CROSS)) || !carroInteiro(carroAlvo) || vida <= 0) { carroSegura_(-1); noCarro = 0; eu.clipe = -1; eu.tMist = .2f; return; }
        { int corre_ = d_ > 3.4f; static float vA_; float alvo_ = corre_ ? 4.4f : 2.2f; if (tCarro <= dt * 1.5f) vA_ = 1.5f; vA_ += (alvo_ - vA_) * (1 - expf(-8 * dt)); ch_ = carroContorna(carroAlvo, 1, &px, &py, &pz, &rumo, vA_, dt, &par_); eu.sobre = -1; toca(par_ ? C_PARADO : vA_ > 3 ? C_CORRE : C_ANDA, vA_ > 3 || par_ ? dt : dt * 1.35f, 1); }
        MEDE(9, pedsAnda(dt)); nikoDentro = 0; camAtras(1.6f, 3.4f); if (ch_) goto chega_; return;
    }
    if (noCarro == 4) { /* rolando no asfalto: perde velocidade e se machuca conforme a pancada */
        float d_ = niko.cl[C_PULA].dur, v_ = sqrtf(vPx * vPx + vPz * vPz), nx_, nz_, g_; if (tCarro == 0 && v_ > 8) jogadorApanha((int)((v_ - 8) * 2.2f)); tCarro += dt;
        nx_ = px + vPx * dt; nz_ = pz + vPz * dt; paredes(&nx_, py, &nz_); if ((g_ = chaoPasso(nx_, nz_, py + 1)) > py - 1.5f) { px = nx_; pz = nz_; py = g_; } vPx *= 1 - 1.9f * dt; vPz *= 1 - 1.9f * dt;
        toca(C_PULA, dt, 0); MEDE(9, pedsAnda(dt)); if (tCarro > .6f) carroAbre(carroAlvo, 0); if (tCarro >= d_) { float rx_, ry_, s_ = sinf(rumo), c_ = cosf(rumo), ax_, az_, g2; modeloRaiz(&niko, C_PULA, &rx_, &ry_); ax_ = px + s_ * ry_ - c_ * rx_; az_ = pz + c_ * ry_ + s_ * rx_; paredes(&ax_, py, &az_); g2 = chao(ax_, az_, py + 1.2f); if (g2 > py - 2) { px = ax_; pz = az_; py = g2; } noCarro = 0; eu.clipe = -1; eu.tMist = .25f; tAg = 0; }
        { float cp_ = cosf(pit); cx = px - sinf(yaw) * cp_ * 4; cy = py + 1.5f - sinf(pit) * 4; cz = pz - cosf(yaw) * cp_ * 4; } return;
    }
    if (noCarro == 1 || noCarro == 3) {
        /* os clipes do jogo levam o corpo da rua ao banco (e de volta): o ponto da rua fica parado e so a altura do banco de cada carro e acertada */
        const int entra = noCarro == 1; const float antes = entra ? .42f : .22f, dur = niko.cl[entra ? C_ENTRA : C_SAI].dur; float alto, t_, u; tCarro += dt; carroEntrada(carroAlvo, &pX, &pZ, &pY, &pR, &alto); t_ = tCarro - antes; u = t_ / dur; if (u < 0) u = 0; if (u > 1) u = 1;
        if (entra && t_ >= 0 && roubaT > 0) { tCarro -= dt; roubaT -= dt; px = pX; pz = pZ; rumo = pR; eu.sobre = -1; if (eu.clipe != roubaC) eu.tMist = .12f; toca(roubaC, dt, 0); carroAbre(carroAlvo, 1); MEDE(9, pedsAnda(dt)); nikoDentro = 0; camAtras(1.6f, 3.4f); return; } /* tirando o motorista */
        if (entra && t_ < 0) { float k = 1 - expf(-11 * dt), dx = pX - px, dz = pZ - pz, d = sqrtf(dx * dx + dz * dz), q = pR - rumo; px += dx * k; pz += dz * k; rumo += atan2f(sinf(q), cosf(q)) * k; eu.sobre = -1; toca(d > .12f ? C_ANDA : C_PARADO, dt, 1); }
        else { float s_ = entra ? u : 1 - u; s_ = s_ * s_ * (3 - 2 * s_); px = pX; pz = pZ; rumo = pR; { float c = chao(pX, pZ, pY + 1); py = c > -1e8f && fabsf(c - pY) < .6f ? c : pY; } py += (pY + alto - py) * s_; eu.sobre = -1; if (eu.clipe != (entra ? C_ENTRA : C_SAI)) eu.tMist = .12f; toca(entra ? C_ENTRA : C_SAI, t_ < 0 ? 0 : dt, 0); }
        MEDE(9, pedsAnda(dt)); nikoDentro = 0;
        carroAbre(carroAlvo, entra ? tCarro < antes + dur * .72f : tCarro < antes + dur * .8f);
        if (t_ >= dur) {
            if (entra) { noCarro = 2; dirigindo = carroAlvo; som("partida", 80); }
            else { float s_ = sinf(pR), c_ = cosf(pR), rx_, ry_, nx_, nz_, g; modeloRaiz(&niko, C_SAI, &rx_, &ry_); nx_ = pX + s_ * ry_ - c_ * rx_; nz_ = pZ + c_ * ry_ + s_ * rx_; paredes(&nx_, pY, &nz_); g = chao(nx_, nz_, pY + 1); noCarro = 0; px = nx_; pz = nz_; py = g > -1e8f ? g : pY; eu.clipe = -1; eu.tMist = .25f; somVeiculo(0, 0, 0, 0, 0); }
        }
        { float cp_ = cosf(pit), u2 = entra ? u : 1 - u, mx = px - cosf(pR) * -.8f * 0 + (sinf(pR) * .55f - cosf(pR) * .8f) * u2 * (t_ >= 0), mz = pz + (cosf(pR) * .55f + sinf(pR) * .8f) * u2 * (t_ >= 0); cx = mx - sinf(yaw) * cp_ * 3.8f; cy = pY + 1.5f - sinf(pit) * 3.8f; cz = mz - cosf(yaw) * cp_ * 3.8f; }
        return;
    }
    { int armariaAnda(u16, int); if (armariaAnda(novo, noCarro == 0 && estado == CHAO && dirigindo < 0)) { eu.sobre = -1; toca(C_PARADO, dt, 1); return; } } /* loja de armas escondida */
    if (interiorAnda(dt, lx, ly, rx, t, novo, noCarro == 0 && estado == CHAO && veiculoMontado() < 0)) { eu.sobre = -1; toca(C_PARADO, dt, 1); cabeca(dt * 2, 0); corpoT = corpoP = 0; /* r79: o giro da cabeca (ela acompanha a camera) ficava congelado ao deitar na cama e torcia o pescoco */
        { int bilharNiko(float *, float *, float *, int *, float *), bolicheNiko(float *); extern int tacoLiga; int showNiko(float *, float *, float *, float *, float *); static float tSin, tSenta; int webNiko(float *, float *, float *, float *, float *), noPc = 0; float sPiso, sAss, bx_, bz_, br_, bt_; int f_; tacoLiga = 0; /* minijogos: sinuca (taco) e boliche */
          if (C_SIN[1] >= 0 && bilharNiko(&bx_, &bz_, &br_, &f_, &bt_)) { px = bx_; pz = bz_; rumo = br_; py = -4.11662f; if (f_ == 4) toca(C_ANDA, dt * .9f, 1); else if (f_ == 1) { tSin += dt; eu.sobre = C_SIN[1]; eu.tSobre = fmodf(tSin, niko.cl[C_SIN[1]].dur); } else if (f_ == 2) { eu.sobre = C_SIN[2]; eu.tSobre = bt_; } else if (f_ == 5 && C_REA[2] > 0) { eu.sobre = C_REA[2]; eu.tSobre = bt_ < niko.cl[C_REA[2]].dur ? bt_ : niko.cl[C_REA[2]].dur; } else if (f_ == 3) { eu.sobre = C_SIN[3]; eu.tSobre = bt_ < niko.cl[C_SIN[3]].dur ? bt_ : niko.cl[C_SIN[3]].dur; } tacoLiga = 1; }
          else if (C_BOL >= 0 && (f_ = bolicheNiko(&bt_)) != 0) { int c_ = f_ == 2 && C_REA[0] > 0 ? C_REA[0] : f_ == 3 && C_REA[1] > 0 ? C_REA[1] : C_BOL; eu.sobre = -1; eu.clipe = c_; eu.mistura = 1; eu.tempo = bt_ < niko.cl[c_].dur ? bt_ : niko.cl[c_].dur - .01f; py = chao(px, pz, py + 1); }
          else if (C_SENTA >= 0 && (showNiko(&bx_, &sPiso, &bz_, &sAss, &br_) || (noPc = webNiko(&bx_, &sPiso, &bz_, &sAss, &br_)))) { /* sentado no Perestroika: quadril no assento, pes no chao */
              const float *g_; float d_; rumo = br_; int cs_ = noPc && C_DIGITA >= 0 ? C_DIGITA : C_SENTA; eu.sobre = -1; eu.clipe = cs_; eu.mistura = 1; tSenta = fmodf(tSenta + dt, niko.cl[cs_].dur); eu.tempo = tSenta; modeloPose(&niko, &eu); g_ = eu.G[1]; d_ = sAss + .13f - (sPiso + 1 + g_[11]); if (d_ > .35f) d_ = .35f; if (d_ < -.35f) d_ = -.35f; py = sPiso + d_; px = bx_ + cosf(br_) * g_[3] - sinf(br_) * g_[7]; pz = bz_ - sinf(br_) * g_[3] - cosf(br_) * g_[7]; }
          else { int camaNiko(float *, int *, float *); if (C_CAMA[2] >= 0 && camaNiko(&br_, &f_, &bt_)) { int c_ = C_CAMA[f_ - 1]; rumo = br_; eu.sobre = -1; eu.clipe = c_; eu.mistura = 1; eu.tempo = f_ == 2 ? fmodf(bt_, niko.cl[c_].dur) : bt_ < niko.cl[c_].dur ? bt_ : niko.cl[c_].dur - .01f; } { extern int camaAlto; if (camaAlto > 1) { const float *g_ = eu.G[niko.cab]; olhoCab[0] = px + cosf(rumo) * g_[3] * -1; olhoCab[1] = py + 1 + g_[11]; olhoCab[2] = pz + sinf(rumo) * g_[3]; olhoCab[0] += sinf(rumo) * g_[7]; olhoCab[2] += cosf(rumo) * g_[7]; } } /* o corpo todo: clipe principal (o de cima so mexe tronco e bracos) */ } } /* cama: deita, dorme e levanta */
        return; }
    if (!interior && montariaAtiva() && (queda || nadando || estado != CHAO || vida <= 0)) montariaCancela();
    if (!interior && montariaAtiva()) { moto_: { float fx_, fy_, fz_, f_, cp_, d_; if (dt > 0) montariaAnda(dt, &eu, C_ANDA, C_PARADO); f_ = montariaFoco(&fx_, &fy_, &fz_); if (montariaAto() == 1 || montariaAto() == 5) camAtras(1.6f, 3.4f); else { cp_ = cosf(pit); d_ = 3.4f + 1.2f * f_; cx = fx_ - sinf(yaw) * cp_ * d_; cy = fy_ + 1.5f - sinf(pit) * d_; cz = fz_ - cosf(yaw) * cp_ * d_; } MEDE(9, pedsAnda(dt)); return; } }
    if (!interior) montariaSegura(dt, &t, &novo, &lx);
    if (!interior && veiculosAnda(dt, lx, rx, t, novo, noCarro == 0 && estado == CHAO)) { if (montariaAtiva()) goto moto_; if (veiculoMontado() >= 0 && veiculoMontado() < 10) tiroCarro(dt, (t & PAD_L1) != 0); eu.sobre = -1; toca(montariaClipe(C_MOTO), dt, 1); MEDE(9, pedsAnda(dt)); return; }
    montariaSolo(dt, !interior && estado == CHAO && !queda && !nadando && noCarro == 0 && !fone_);
    float nvL_ = !interior && estado != NADA && estado != ESCALA && lakeDepth(px, pz, py) > 1.25f ? lakeLevel(px, pz, py) : -1e9f; if (py > nvL_ - .35f) nvL_ = -1e9f; /* lago fundo */
    if (!interior && estado != NADA && estado != ESCALA && (nvL_ > -1e8f || (py < .5f && aguaPiso(px, pz, py)))) { queda = 0; nvA = nvL_ > -1e8f ? nvL_ : 0; if (estado == NOAR) { som("agua", 80); ondas(px, pz, 1); velNaq = vy * .55f < -7 ? -7 : vy * .55f; } estado = NADA; vy = 0; arma = 0; agachado = coberto = 0; tNado = vNado = 0; eu.clipe = -1; nadando = 1; eu.baixa = eu.coice = 0; ondas(px, pz, 1); }
    if (estado == NADA) { /* parado boia; direcional nada; X nada mais rapido e X repetido dispara */
        static float tX = 9, yV; static int nX_; float a = -ly, b = lx, f = sqrtf(a * a + b * b), dx = sinf(yaw) * a - cosf(yaw) * b, dz = cosf(yaw) * a + sinf(yaw) * b, alvo, quer; int c_; if (f > 1) f = 1;
        if (novo & PAD_CROSS) { nX_ = tX < .5f ? nX_ + 1 : 1; tX = 0; } tX += dt; int ritmo = nX_ >= 3 && tX < .5f ? 3 : (t & PAD_CROSS) || (nX_ >= 2 && tX < .5f) ? 2 : 1;
        quer = f > .15f ? (ritmo == 3 ? 3.3f : ritmo == 2 ? 2.2f : 1.25f) * f : 0; vNado += (quer - vNado) * (1 - expf(-(quer > vNado ? 2.2f : 1.3f) * dt)); if (vNado < .03f) vNado = 0; tNado += dt; /* a agua segura: demora a pegar velocidade e desliza ao parar */
        eu.sobre = -1; eu.tMist = .32f; c_ = vNado < .45f ? C_X[16] : vNado < 1.65f ? C_X[17] : vNado < 2.75f || C_NADA3 < 1 ? C_X[18] : C_NADA3;
        toca(c_, dt * (c_ == C_X[16] ? 1 : c_ == C_X[17] ? .55f + vNado * .4f : c_ == C_X[18] ? .5f + vNado * .24f : 1.05f), 1);
        if (f > .15f) { float d = atan2f(dx, dz) - rumo, g_; d = atan2f(sinf(d), cosf(d)); g_ = d * 2.6f; if (g_ > 2.4f) g_ = 2.4f; if (g_ < -2.4f) g_ = -2.4f; rumo += g_ * dt; }
        float nx = px + sinf(rumo) * vNado * dt, nz = pz + cosf(rumo) * vNado * dt, g; paredes(&nx, nvA - .7f, &nz); g = chao(nx, nz, nvA + 1.1f) - nvA;
        static float tEnc; tEnc = f > .5f && !naguaN(nx + sinf(rumo) * .3f, nz + cosf(rumo) * .3f) ? tEnc + dt : 0; if (tEnc > .35f) { float h_ = chao(px + sinf(rumo) * 1.1f, pz + cosf(rumo) * 1.1f, nvA + 2.4f) - nvA; if (h_ > .9f && h_ < 2.3f) novo |= PAD_SQUARE; } /* nadou contra um cais baixo: sobe sozinho */
        if (naguaN(nx, nz)) { px = nx; pz = nz; } else if (g > (nvA != 0 ? -1.2f : -.4f) && g < .95f) { px = nx; pz = nz; py = nvA + g; estado = CHAO; nadando = 0; eu.clipe = -1; eu.tMist = .3f; tAg = .5f; } /* praia ou degrau baixo: sai andando */
        else if (novo & PAD_SQUARE) { /* cais: agarra a borda ate 6,5 m */
            float d, h; for (d = .5f; d < 2.2f; d += .2f) { h = chao(px + sinf(rumo) * d, pz + cosf(rumo) * d, nvA + 6.5f) - nvA; if (h > .9f) { eA[0] = px; eA[1] = nvA - 1.0f; eA[2] = pz; eB[0] = px + sinf(rumo) * (d + .35f); eB[2] = pz + cosf(rumo) * (d + .35f); eB[1] = nvA + h; eTopo = nvA + h; eDur = 1.3f + h * .35f; cerca = 0; estado = ESCALA; t0estado = 0; nadando = 0; eu.clipe = -1; break; } }
        }
        {   /* so paredao em volta: segurar quadrado leva a calcada mais perto */
            static float seg; seg = estado == NADA && (t & PAD_SQUARE) ? seg + dt : 0;
            if (seg > 1) { float d, y; int k, foi = 0; seg = 0; for (d = 3; d < 150 && !foi; d += 3) for (k = 0; k < 16 && !foi; k++) { float x = px + sinf(k * PI / 8) * d, z = pz + cosf(k * PI / 8) * d; if (naCalcada(x, z, 5, &y)) { persPoeY(x, y, z, k * PI / 8); nadando = 0; telaPisca(); foi = 1; } } }
        }
        if (estado == NADA) { alvo = nvA + (vNado < .45f ? -1.20f : -1.33f) + sinf(tNado * 1.9f) * .05f + sinf(tNado * 1.13f + 1) * .03f; if (velNaq != 0) { yV = velNaq; velNaq = 0; } yV += ((alvo - py) * 9 - yV * 3.2f) * dt; py += yV * dt; { float f_ = nvA - 3.2f, d_; if (nvA != 0 && (d_ = chao(px, pz, nvA + .3f)) > f_) f_ = d_; if (py < f_) { py = f_; if (yV < 0) yV = 0; } } /* boia de verdade: quem cai de alto afunda e volta */
            static float tOnda; if ((tOnda -= dt) < 0) { tOnda = vNado > 1.6f ? .36f : vNado > .4f ? .6f : 1.3f; if (py > nvA - 1.9f) { ondas(px, pz, vNado > 1.6f); if (vNado > 1.6f) som("agua", 22); } } }
        pedsAnda(dt); cabeca(dt, 0);
        float cp_ = cosf(pit), quer_ = 5.6f + vNado * .55f, y_; static float dN = 5.6f; dN += (quer_ - dN) * (1 - expf(-2 * dt)); if (tNado < .1f) dN = 4.4f; /* mais longe e mais alta: perto, a agua cobria o corpo e o Niko sumia da tela */
        y_ = nvA + 1.25f - sinf(pit) * dN; if (y_ < nvA + 1.15f) y_ = nvA + 1.15f; cx = px - sinf(yaw) * cp_ * dN; cz = pz - cosf(yaw) * cp_ * dN; cy = y_;
        return;
    }
    nadando = 0;
    if (queda) { /* sem comando enquanto o corpo se recupera; o embalo leva para a frente */
        lx = ly = 0; t = 0; novo = 0; if (estado != NOAR) tQueda += dt;
        float v_ = queda == 1 ? 1.5f * 1.35f * (tQueda < 1.7f ? 1 : .4f) : queda == 2 ? (tQueda * rolaVel < 1.94f ? ROLA_MPS * rolaVel + rolaSobra * expf(-4 * tQueda) : 0) : 0; if (v_ < 0) v_ = 0;
        if (v_ > 0 && estado != NOAR) { float nx = px + sinf(rumo) * v_ * dt, nz = pz + cosf(rumo) * v_ * dt; paredes(&nx, py, &nz); if (chaoPasso(nx, nz, py + .6f) > -1e8f) { px = nx; pz = nz; } }
        if ((queda == 1 && tQueda * 1.35f >= niko.cl[C_TROP].dur * .92f) || (queda == 2 && tQueda * rolaVel >= niko.cl[C_ROLA].dur * .93f) || (queda == 3 && tQueda > .75f + niko.cl[C_ERGUE].dur) || (queda == 6 && tQueda > niko.cl[C_ERGUE].dur) || (queda == 4 && tQueda * 1.5f >= niko.cl[C_BEB[2]].dur + niko.cl[C_BEB[3]].dur) || policiaMorto()) { queda = 0; eu.tMist = .25f; tAg = .3f; }
    }
    int tb = !interior && estado == CHAO && niko.ncl ? taxiBotao(dt, t) : 0;
    if (tb == 1) { toca(C_PARADO, dt, 1); return; }
    if (!interior && ((novo & PAD_TRIANGLE) || tb == 2) && estado == CHAO && niko.ncl && (carroAlvo = carrosPerto(px, pz)) >= 0) {
        extern int carroSegura; carroSegura = carroAlvo; noCarro = 5; tCarro = 0; soltou = 0; eu.sobre = -1; return; /* anda ou corre ate a porta */
    }
    if (0) { chega_: carroSegura_(-1);
        int ocup_ = carroOcupado(carroAlvo), armado_ = arma != 0; if (ocup_) { int policiaExpulsa(int), carroPolicia(int); if (!carroPolicia(carroAlvo) || !policiaExpulsa(carroAlvo)) pedExpulsa(carroAlvo); } roubaT = 0; roubaC = -1; statAdd(ST_STOLEN, 1); if (ocup_) { roubaC = armado_ && C_ROUBO_ARMA >= 0 ? C_ROUBO_ARMA : C_ROUBO; if (roubaC >= 0) roubaT = niko.cl[roubaC].dur; }
        carroPorta(carroAlvo, &pX, &pZ, &pY, &pR); noCarro = 1; tCarro = 0; arma = 0; eu.clipe = -1; carroAbre(carroAlvo, 1); if (ocup_) fala_(4); /* xinga so quem esta no volante: carro vazio, sem fala */ return;
    }
    if (tRolar > 0) { lx = ly = 0; novo = 0; t &= PAD_L2; } /* rolando: sem passo, tiro ou pulo ate acabar */
    float a = -ly, b = lx, f = sqrtf(a * a + b * b); if (f > 1) f = 1; dbgChega++;
    if ((estado == POUSA && f > .1f) || (estado == PULO_PARADO && t0estado > .98f && f > .1f)) { estado = CHAO; eu.clipe = -1; eu.tMist = .12f; t0estado = 0; salto = 0; } /* com direcao, tocou o chao e ja corre */
    static float vAr; int quer = C_PARADO, preso = estado == POUSA || estado == PULO_PARADO || estado == ESCALA; if (estado == CHAO && f <= .1f) vAr = 0;
    /* X segurado corre; X apertado varias vezes dispara, como no GTA IV */
    static float tapT = 9; static int taps;
    if (novo & PAD_CROSS) { taps = tapT < .5f ? taps + 1 : 1; tapT = 0; }
    tapT += dt;
    int correndo = (t & PAD_CROSS) || (taps >= 2 && tapT < .5f), dispara = taps >= 3 && tapT < .5f;
    if ((novo & PAD_L3) && estado == CHAO) { agachado ^= 1; coberto = 0; eu.tMist = .34f; tAg = .5f; }
    if (tAg > 0 && (tAg -= dt) <= 0) eu.tMist = 0;
    float passo = 1;
    if ((novo & PAD_R1) && estado == CHAO) { if (coberto) coberto = 0; else cobreTenta(); }
    if ((novo & PAD_R2) && !(t & PAD_L2) && estado == CHAO && !coberto && !arma) { /* R2 perto de um carro: agacha atras dele */
        int carrosN(void); void carroEstado(int, float *, float *, float *, float *); int i_, m_ = -1; float md_ = 3.2f * 3.2f, cx_, cz_, a_, b_;
        for (i_ = 0; i_ < carrosN(); i_++) { carroEstado(i_, &cx_, &cz_, &a_, &b_); if (a_ * a_ + b_ * b_ > 1) continue; { float d_ = (cx_ - px) * (cx_ - px) + (cz_ - pz) * (cz_ - pz); if (d_ < md_) { md_ = d_; m_ = i_; } } }
        if (m_ >= 0) coverCarNear(1.6f, 0);
    }
    float dx = sinf(yaw) * a - cosf(yaw) * b, dz = cosf(yaw) * a + sinf(yaw) * b, n = sqrtf(dx * dx + dz * dz);
    int andandoCob = 0; movesStep(dt); if (!coberto && coverMove) coverMovesEnd();
    if (coberto) {
        static float solta; float fora = n > .01f ? (dx * nX + dz * nZ) / n : 0;
        solta = f > .6f && fora > .8f && !mirando && coverMove != CM_AIM ? solta + dt : 0; int busy = coverMove && coverMove != CM_HOLD;
        if (solta > .3f || estado != CHAO) coberto = 0;
        float tx = -nZ, tz = nX, lat = n > .01f ? (dx * tx + dz * tz) / n * f : 0;
        if (!busy && fabsf(lat) > .3f && !mirando && !atirando && (lat < 0) != ladoCob) { char b_[28]; if (cmStart(CM_FLIP, CMNAME(b_, "flip_180"), 0)) busy = 1; } /* turns to the other side before walking */
        if (coverMove == CM_OUT || coverMove == CM_AIM || coverMove == CM_IN) ; else if (coverCar >= 0) { /* along the body of the car, which may still be rolling */
            float to; int r_; if (!busy && fabsf(lat) > .3f && !mirando && !atirando) { float s_ = lat * 1.5f * dt, f_ = coverF, l_ = coverL; ladoCob = lat < 0; /* tangent (-nZ, nX) in the frame of the car */ if (coverFace == 0) coverF += s_; else if (coverFace == 1) coverF -= s_; else if (coverFace == 2) coverL -= s_; else coverL += s_; andandoCob = 1; r_ = coverCarPlace(); if (r_ < 0) { coverF = f_; coverL = l_; r_ = coverCarPlace(); andandoCob = 0; } else if (fabsf(coverF - f_) + fabsf(coverL - l_) < .2f * fabsf(s_)) andandoCob = 0; } else r_ = coverCarPlace();
            to = !baixa ? COVER_HIGH : andandoCob ? COVER_WALK : COVER_LOW; coverOff += (to - coverOff) * (dt * 9 > 1 ? 1 : dt * 9); if (!r_) coberto = 0;
        } else if (!busy && fabsf(lat) > .3f && !mirando && !atirando) {
            float qx = px + tx * lat * 1.5f * dt, qz = pz + tz * lat * 1.5f * dt, ex = qx + tx * (lat > 0 ? .3f : -.3f), ez = qz + tz * (lat > 0 ? .3f : -.3f);
            ladoCob = lat < 0;
            if (bate(ex - nX * (.15f + coverOff), ez - nZ * (.15f + coverOff), 1.0f, 0, 0) && chao(qx, qz, py + .6f) > -1e8) { px = qx; pz = qz; andandoCob = 1; paredes(&px, py, &pz); }
        }
        if (coverCar < 0 && !busy) { float to = 0, d_ = (to - coverOff) * (dt * 9 > 1 ? 1 : dt * 9), x_ = px + nX * d_, z_ = pz + nZ * d_, a = x_, b = z_; if (d_ > 0) paredes(&a, py, &b); if (fabsf(a - x_) + fabsf(b - z_) < .02f) { px = x_; pz = z_; coverOff += d_; } }
        if (!busy) { float to = coverHead(), g = atan2f(sinf(to - rumo), cosf(to - rumo)), m_ = 9 * dt; rumo += g > m_ ? m_ : g < -m_ ? -m_ : g; } /* still or walking, he is turned along the surface */
        if (coberto) coverMoves(dt, &t, &novo, lat, !andandoCob);
    } else if (f > .1f && !preso && estado != NOAR) {
        float vel;
        /* velocidades dos proprios passos: o pe nao patina */
        if (agachado) { if (correndo && !mirando) { quer = C_AG[2]; vel = 3.27f; } else { quer = C_AG[1]; vel = 1.5f; } }
        else if (correndo) { if (dispara && !atirando) { quer = C_SPRINT; vel = 6.8f; } else { quer = C_CORRE; vel = 4.6f; passo = .9f; } }
        else { quer = C_ANDA; vel = 1.74f; }
        if (mirando) { vel = agachado ? 1.5f : correndo ? 3.4f : 1.74f; if (!agachado) { quer = correndo ? C_CORRE : C_ANDA; if (correndo) passo = .66f; } }
        else vira(atan2f(dx, dz), dt);
        passo *= f > .35f ? f : .35f;
        if (golpeando() || tSoco > 0) vel = 0; if (corpoAltura() > .05f) vel *= .62f; if (estado == CHAO || estado == DECOLA) vAr = vel * f;
        float nx = px + dx / n * vel * f * dt, nz = pz + dz / n * vel * f * dt; dbgAnda++; dbgVel = vel * f * dt;
        if (!interior && vel > 1) { float vx_ = dx / n * vel * f, vz_ = dz / n * vel * f; soLeves = 1; objetosBate(px + dx / n * .35f, py, pz + dz / n * .35f, atan2f(dx, dz), .25f, .25f, vx_, vz_); soLeves = 0; soltosEmpurra(px, py, pz, vx_, vz_); }
        paredes(&nx, py, &nz); carrosEmpurra(&nx, py, &nz);
        if (chaoPasso(nx, nz, py + .6f) > -1e8) { px = nx; pz = nz; }
    } else if (estado == CHAO) carrosEmpurra(&px, py, &pz);
    if (agachado && quer == C_PARADO) quer = C_AG[0];
    armasAnda(&niko, &eu, dt, t, novo, estado == CHAO);
    if (coberto) {
        if (coverMove && coverMove != CM_AIM) { atirando = 0; quer = C_COB[baixa][ladoCob][arma != 0]; } else if (mirando || atirando) rumo = yaw; else if (coverMove != CM_AIM) quer = C_COB[baixa][ladoCob][arma != 0];
    }
    MEDE(9, pedsAnda(dt));
    { int policiaRendido(void); static float tr_; if (!fone_ && C_RENDE_FICA >= 0 && policiaRendido()) { tr_ += dt; eu.sobre = tr_ < niko.cl[C_RENDE].dur && C_RENDE >= 0 ? C_RENDE : C_RENDE_FICA; eu.tSobre = eu.sobre == C_RENDE ? tr_ : fmodf(tr_, niko.cl[C_RENDE_FICA].dur); arma = 0; } else tr_ = 0; } /* parado com a policia apontando: maos ao alto */
    if (fone_) { float tf_; int fase_ = celularFase(&tf_); if (fase_) { int c_ = C_FONE[fase_ - 1]; float d_ = niko.cl[c_].dur; foneTroca(c_); eu.tSobre = fase_ == 2 ? (tf_ < d_ * .45f ? tf_ : d_ * (.45f + .05f * sinf((tf_ - d_ * .45f) * 1.6f))) : fase_ == 4 ? fmodf(tf_, d_) : tf_ < d_ ? tf_ : d_ - .01f; } }
    {   static int vAnt = 100; static float dor;
        if (vida < vAnt && vida > 0 && tApanha <= 0) { tApanha = .3f; if (vAnt - vida >= 4 && !flinchTem()) dor = .5f; } /* levou tiro ou pancada: o corpo encolhe (clipe de queda, so o comeco) */
        vAnt = vida;
        {   /* r86: tiro e reacao aditiva do lado atingido (clipes dam_ad do jogo): o Niko continua andando, mirando e atirando. Antes dois tiros de policial ja entregavam o corpo inteiro a fisica.
               O corpo so vai para a fisica quando um golpe so tira muito (escopeta de perto, estilhaco): cambaleia e segue de pe */
            static int va_ = 100; static float firme; int perdeu = va_ - vida; va_ = vida; if (firme > 0) firme -= dt;
            if (perdeu > 0 && vida > 0 && tSoco <= 0) { float ax_ = -sinf(rumo), az_ = -cosf(rumo); if (tiroHa > 0) { ax_ = px - tiroX; az_ = pz - tiroZ; } flinchPoe(&eu, rumo, ax_, az_, mirando || atirando ? .6f : .7f + perdeu * .04f);
                if (perdeu >= 28 && firme <= 0 && estado == CHAO && !queda && !coberto) { float l_ = sqrtf(ax_ * ax_ + az_ * az_) + .01f; int arma_ = arma; ax_ /= l_; az_ /= l_; firme = 4; if (jogadorCorpo(ax_ * 1.8f, 0, az_ * 1.8f, 0, B_EQUIL)) { bonecoGolpe(&eu, 1, ax_ * 45, 4, az_ * 45); bonecoFerida(&eu, vida & 1, .95f); jogTirosCai++; arma = arma_; return; } } }
            if (tiroHa > 0) tiroHa -= dt;
        }
        if (dor > 0) { dor -= dt; if (!mirando && eu.sobre < 0 && dor > 0) { eu.sobre = C_CAI; eu.tSobre = (.25f - fabsf(dor - .25f)) * .35f; } }
    }
    batStep(&niko, dt, t, novo, estado == CHAO && !agachado && !coberto && tRolar <= 0 && armaPronta(), quer == C_CORRE || quer == C_SPRINT); miraAnda(dt, rx, novo, estado == CHAO);
    if (coberto && (mirando || atirando) && (!coverMove || coverMove == CM_AIM)) rumo = yaw;
    miraCorpo(dt, (mirando || atirando) && !coberto, f > .1f && !preso, atan2f(dx, dz));
    cabeca(dt, !mirando && !coberto && estado == CHAO && !golpeando());
    float solo = chaoPasso(px, pz, py + .6f + (estado == NOAR && vy < -10 ? -vy * dt * 1.5f : 0)); /* queda rapida: o passo de um quadro passa de 60 cm */
    { static int sobre = -1; int q_ = -1; float h_ = interior ? -1e9f : carroPiso(px, pz, py + .6f + (estado == NOAR && vy < -10 ? -vy * dt * 1.5f : 0), &q_); if (h_ > solo) { solo = h_; if (estado != NOAR) { float x_, z_, vx_, vz_; carroEstado(q_, &x_, &z_, &vx_, &vz_); carroLeva(q_, &px, &pz, &rumo); if (estado == CHAO && vx_ * vx_ + vz_ * vz_ > 7.5f * 7.5f && jogadorCorpo(vx_, 1.2f, vz_, 1, B_QUEDA)) { arma = 0; carroLeva(-1, 0, 0, 0); return; } /* carro rapido demais: perde o pe */ } else q_ = -1; } else q_ = -1; if (q_ < 0 && sobre >= 0) carroLeva(-1, 0, 0, 0); sobre = q_; } /* r85: a lataria e chao; o carro que anda leva quem esta em cima */
    if (estado == CHAO && solo > -1e8f && fabsf(solo - py) < .7f) solo += corpoAltura(); /* r85: pisa em cima de quem esta no chao */
    if (!interior && solo > -1e8f && fabsf(solo) <= .06f) { float b_ = chao(px, pz, -.12f); if (b_ > -1e8f && b_ > -1.15f) solo = b_; } /* agua rasa: a lamina (y = 0) nao segura; anda no fundo, com agua pela cintura (mais fundo, nada) */
    if (tRolar > 0) { /* rolamento de combate: o corpo gira de lado e anda para onde o analogico aponta */
        float dur_ = niko.cl[C_ROLAR[rolaQual]].dur / ROLA_V, u0 = 1 - tRolar / dur_, u1, d_, nx_, nz_; tRolar -= dt; u1 = 1 - tRolar / dur_; d_ = rolaCaminho(rolaQual, u1) - rolaCaminho(rolaQual, u0);
        nx_ = px + rDx * d_; nz_ = pz + rDz * d_; paredes(&nx_, py, &nz_); carrosEmpurra(&nx_, py, &nz_); if (chaoPasso(nx_, nz_, py + .6f) > -1e8f) { px = nx_; pz = nz_; }
        rolaMax = u1 > 1 ? 1 : u1; rumo = rLado; if (u0 < .3f && u1 >= .3f) som("passo", 70); if (tRolar <= 0 || estado != CHAO) { tRolar = 0; eu.tMist = .2f; tAg = .3f; }
    }
    if (niko.ncl && (novo & PAD_SQUARE) && estado == CHAO && mirando && f > .1f && tRolar <= 0 && C_ROLAR[3] > 0) { /* mirando e andando: rola, nao pula */
        float n_ = sqrtf(dx * dx + dz * dz) + 1e-6f, lado_ = atan2f(dx, dz) - yaw; rDx = dx / n_; rDz = dz / n_; lado_ = atan2f(sinf(lado_), cosf(lado_)); /* frente, tras, esquerda ou direita de quem mira; o corpo acerta o rumo para o clipe andar na direcao pedida */
        rolaQual = fabsf(lado_) < PI / 4 ? 0 : fabsf(lado_) > 3 * PI / 4 ? 1 : lado_ > 0 ? 2 : 3; rLado = atan2f(dx, dz) + (rolaQual == 1 ? PI : rolaQual == 2 ? -PI / 2 : rolaQual == 3 ? PI / 2 : 0); rumo = rLado;
        tRolar = niko.cl[C_ROLAR[rolaQual]].dur / ROLA_V; coberto = 0; eu.clipe = -1; eu.tMist = .12f; som("passo", 60); novo &= ~PAD_SQUARE;
    }
    if (niko.ncl && (novo & PAD_SQUARE) && estado == CHAO) {
        agachado = coberto = 0;
        if (escalaTenta()) estado = ESCALA; else estado = f > .1f ? DECOLA : PULO_PARADO;
        t0estado = 0; eu.clipe = -1;
    }
    t0estado += dt; salto = 0;
    if (estado == DECOLA && t0estado > .12f) { estado = NOAR; vy = 4.6f; t0estado = 0; }
    if (estado == CHAO && solo > -1e8 && py - solo > .7f) { estado = NOAR; vy = 0; t0estado = 0; }
    if (estado == ESCALA) {
        float u = t0estado / eDur; if (u > 1) u = 1;
        if (cerca) {
            float s_ = u * u * (3 - 2 * u), arco = sinf(PI * u);
            px = eA[0] + (eB[0] - eA[0]) * s_; pz = eA[2] + (eB[2] - eA[2]) * s_;
            py = eA[1] + (eB[1] - eA[1]) * s_ + (eTopo - eA[1] - .45f) * arco;
        } else {
            float sobe_ = u / .55f > 1 ? 1 : u / .55f, vai = u < .45f ? 0 : (u - .45f) / .55f;
            sobe_ = sobe_ * sobe_ * (3 - 2 * sobe_); vai = vai * vai * (3 - 2 * vai);
            px = eA[0] + (eB[0] - eA[0]) * vai; pz = eA[2] + (eB[2] - eA[2]) * vai; py = eA[1] + (eB[1] - eA[1]) * sobe_;
        }
        if (u >= 1) { estado = CHAO; eu.clipe = -1; }
    } else if (estado == NOAR) {
        gritaQueda(vy, solo); if (vy < -14 && queda != 5 && !interior && !aguaPiso(px, pz, py) && !naAgua(px, pz) && lakeDepth(px, pz, solo) < 1.25f && (solo < -1e8f || py - solo > .8f) && jogadorCorpo(sinf(rumo) * (vAr > 1 ? vAr : 1), vy, cosf(rumo) * (vAr > 1 ? vAr : 1), .8f, B_QUEDA)) { camAtras(1.2f, 4.2f); return; } /* caindo de alto: perde o controle do corpo */
        vy -= 12 * dt; if (vy > 0 && interior && tetoSala(px, pz, py + 1) < py + 2.05f) vy = 0; py += vy * dt;
        float va_ = vAr > 2.6f * f ? vAr : 2.6f * f, nx = px + sinf(rumo) * va_ * dt, nz = pz + cosf(rumo) * va_ * dt; /* leva o embalo da corrida */
        paredes(&nx, py, &nz); if (chaoPasso(nx, nz, py + .6f) > -1e8) { px = nx; pz = nz; }
        if (solo > -1e8 && vy <= 0 && py <= solo && lakeDepth(px, pz, solo) > 1.25f) py = solo; else if (solo > -1e8 && vy <= 0 && py <= solo) { float v_ = -vy; py = solo; vy = 0; estado = POUSA; t0estado = 0; if (queda == 3) { estado = CHAO; tQueda = 0; som("soco", 90); } else if (v_ > 7.6f && v_ <= 24) { float vh_ = vAr > 2.6f * f ? vAr : 2.6f * f, i_ = impactoPouso(v_, solo, vh_), k_ = vh_ > 1.6f ? vh_ : 1.6f; int cabe_ = C_ROLA > 0 && cabeRolar(solo); calaQueda(); pousoForca = i_;
                /* r86: de 2,4 a uns 6 m ele rola no sentido da queda e o rolamento absorve o tranco (sem dano); sem espaco para rolar aguenta menos, tropeca ou desaba; acima disso o corpo desaba e o dano cresce com o impacto */
                if (i_ > 7.6f && i_ <= 12.6f && cabe_) { queda = 2; tQueda = 0; estado = CHAO; agachado = coberto = 0; rolaVel = 1.12f + (vh_ > 6 ? 6 : vh_) * .05f; rolaSobra = vh_ - ROLA_MPS * rolaVel; if (rolaSobra < 0) rolaSobra = 0; pousoTipo = 1; som("soco", (int)(30 + i_ * 3)); v_ = 0; }
                else if (i_ > (cabe_ ? 12.6f : 10.6f) && !interior && jogadorCorpo(sinf(rumo) * k_, -1.5f, cosf(rumo) * k_, 1.2f, B_QUEDA)) { arma = 0; som("soco", 90); pousoTipo = 3; v_ = cabe_ ? i_ : i_ * 1.12f; }
                else if (i_ > 7.6f && C_TROP > 0) { queda = 1; tQueda = 0; estado = CHAO; agachado = coberto = 0; pousoTipo = 2; v_ = i_ * 1.12f; som("soco", 60); } } calaQueda(); if (v_ > DANO_V && !nadando) { jogadorApanha(danoQueda(v_)); } if (queda == 5) { camAtras(1.2f, 4.2f); return; } } 
    } else if (solo > -1e8) py += (solo - py) * .35f;
    if (niko.ncl) {
        if (estado == POUSA && t0estado > (niko.cl[C_POUSA].dur < .45f ? niko.cl[C_POUSA].dur : .45f)) estado = CHAO;
        if (estado == PULO_PARADO) {
            float u = (t0estado - .3f) / .7f; if (u > 0 && u < 1) salto = 2.6f * u * (1 - u);
            if (t0estado > 1.35f) estado = CHAO;
        }
        if (queda && (estado == CHAO || estado == NOAR)) { eu.sobre = -1; eu.tMist = .15f; tSoco = 0;
            if (queda == 6) toca(C_ERGUE, dt, 0); else if (queda == 1) toca(C_TROP, dt * 1.35f, 0); else if (queda == 2) { int k_; eu.baixa = eu.coice = 0; for (k_ = 0; k_ < 3; k_++) eu.apoio[k_] = 0; toca(C_ROLA, dt * rolaVel, 0); } else if (queda == 4 && estado != NOAR) { if (tQueda * 1.5f >= niko.cl[C_BEB[2]].dur) eu.tMist = .3f; toca(C_BEB[tQueda * 1.5f < niko.cl[C_BEB[2]].dur ? 2 : 3], dt * 1.5f, 0); } /* bebado: desaba e levanta devagar */ else if (estado == NOAR || tQueda < .75f) toca(C_TOMBA, dt, 0); else { eu.tMist = .3f; toca(C_ERGUE, dt, 0); }
        } else if (tRolar > 0) { eu.sobre = -1; eu.baixa = eu.coice = 0; for (int k_ = 0; k_ < 3; k_++) eu.apoio[k_] = 0; toca(C_ROLAR[rolaQual], dt * ROLA_V, 0);
        } else switch (estado) {
            case DECOLA: toca(C_DECOLA, dt, 0); break;
            case NOAR: if (vy < -4.5f && C_LIVRE > 0) { eu.tMist = .3f; toca(C_LIVRE, dt, 1); } else toca(C_AR, dt, 1); break;
            case POUSA: toca(C_POUSA, dt, 0); break;
            case PULO_PARADO: toca(C_PULO, dt, 0); break;
            case ESCALA: eu.sobre = -1; toca(cerca ? (t0estado < eDur * .4f ? C_CERCA : C_CERCA2) : C_SOBE, dt, 0); break;
            default:
                if (tSoco > 0) tSoco -= dt;
                if (novoGolpe) { novoGolpe = 0; eu.clipe = -1; }
                if ((arma == 9 || arma == 14 || arma == 16) && !coberto && batPose(&eu, &niko, quer == C_PARADO ? 0 : quer == C_ANDA ? 1 : quer == C_CORRE ? 2 : -1, dt, passo)) break;
                if (!coberto && golpeando() && golpeando() < 5) { eu.tMist = .08f; toca(C_X[X_GOLPE + golpeando() - 1], dt * 1.25f, 0); break; }
                if (!coberto && !arma && tSoco > 0) { toca(C_X[X_APANHA + qualSoco], dt * 1.2f, 0); break; }
                if (tAg <= 0) eu.tMist = 0;
                if (!coberto && brigando && !agachado) quer = quer == C_PARADO ? C_X[X_LUTA] : quer == C_ANDA ? C_X[X_LUTA + 1] : quer;
                if (!coberto && armaLonga) { int q_ = quer == C_PARADO ? 0 : quer == C_ANDA ? 1 : quer == C_CORRE ? 2 : quer == C_SPRINT ? 3 : quer == C_AG[0] ? 4 : quer == C_AG[1] ? 5 : quer == C_AG[2] ? 6 : -1; if (q_ >= 0) quer = C_X[q_]; }
                if (tEmpurra > 0 && eu.sobre < 0 && !arma) { eu.sobre = C_X[X_EMPURRA]; eu.tSobre = .35f + (.4f - tEmpurra) * 1.6f; }
                { float bebadoNivel(void); float b_ = bebadoNivel(); static float tCai;  if (b_ > .2f && !coberto && !agachado && !arma && !brigando) { /* bebado: parado balanca, andando arrasta os pes e, correndo, uma hora cai */
                    if (quer == C_PARADO && C_BEB[0] > 0) { eu.tMist = .3f; quer = C_BEB[0]; } else if (quer == C_ANDA && C_BEB[1] > 0) { eu.tMist = .25f; quer = C_BEB[1]; }
                    if (quer == C_CORRE || quer == C_SPRINT) { tCai += dt * b_ * (quer == C_SPRINT ? 1.6f : 1); if (tCai > 2.4f && b_ > .3f && C_BEB[2] > 0 && C_BEB[3] > 0) { tCai = -(float)(quadroN % 5) * .5f; { float q_ = quer == C_SPRINT ? 4.4f : 2.9f; if (!jogadorCorpo(sinf(rumo + .3f) * q_, 0, cosf(rumo + .3f) * q_, 0, B_EQUIL)) { queda = 4; tQueda = 0; som("soco", 70); } else { bonecoGolpe(&eu, 1, sinf(rumo) * 40, 0, cosf(rumo) * 40); return; } } } }
                    { static float tB_; if (quer == C_BEB[1]) tB_ += dt * b_; if (tB_ > 3.2f) { float a_ = rumo + ((quadroN & 1) ? 1.2f : -1.2f); tB_ = -(float)(quadroN % 7) * .3f; if (jogadorCorpo(sinf(rumo) * 1.1f + sinf(a_) * 1.3f * b_, 0, cosf(rumo) * 1.1f + cosf(a_) * 1.3f * b_, 0, B_EQUIL)) return; } } /* bebado andando: de vez em quando o corpo vai para um lado e os pes correm atras */ } }
                toca(coberto && andandoCob ? (armaLonga ? C_X[baixa ? X_LONGA + 5 : X_LONGA + 1] : baixa ? C_AG[1] : C_ANDA) : quer, dt * passo, 1);
        }
    }
    /* camera do GTA IV: por cima do ombro direito, volta para tras de quem corre e encurta nas paredes */
    static float d = 2.9f, lado = .38f, alto = 1.55f, livre = 1; float k = 1 - expf(-10 * dt); static int zoomMira; if (!mirando) zoomMira = 0; else if (novo & PAD_R3) zoomMira ^= 1; /* mirando, R3 aproxima a camera (e volta) */
    d += ((mirando ? (zoomMira ? .62f : 1.35f) : quer == C_SPRINT ? 3.5f : 2.9f) - d) * k; lado += ((mirando ? .78f : .38f) - lado) * k; alto += ((agachado || (coberto && baixa && !mirando) ? 1.2f : mirando ? 1.66f : 1.55f) - alto) * k;
    if (!mirando && !atirando && !coberto && !brigando && !celularAberto() && tCam > .9f && f > .3f) { /* parado, a camera fica onde o jogador deixou; so volta para tras do Niko depois que ele comeca a andar */ float g = rumo - yaw, k_ = tCam - .9f > 1 ? 1 : tCam - .9f; yaw += atan2f(sinf(g), cosf(g)) * 1.6f * k_ * dt; pit += (-.14f - pit) * 1.6f * k_ * dt; }
    else if (!mirando && !atirando && !coberto && f > .3f && fabsf(rx) < .1f) { float g = rumo - yaw; g = atan2f(sinf(g), cosf(g)); if (fabsf(g) < 2.3f) yaw += g * 1.3f * dt; }
    if (scoped) { livre = 1; cx = px + sinf(yaw) * .12f; cy = py + (agachado || (coberto && baixa) ? 1.05f : 1.62f); cz = pz + cosf(yaw) * .12f; return; } /* r88: through the scope, from the eyes */
    float cp = cosf(pit);
    float ox = -sinf(yaw) * cp * d - cosf(yaw) * lado, oz = -cosf(yaw) * cp * d + sinf(yaw) * lado, ate = 1; int e;
    for (e = 1; e <= 5; e++) {
        float u = e / 5.0f, qx = px + ox * u, qz = pz + oz * u, bx = qx, bz = qz; paredes(&bx, py + alto - 1.15f - sinf(pit) * d * u, &bz);
        if (fabsf(bx - qx) + fabsf(bz - qz) > .03f) { ate = (e - 1) / 5.0f; if (ate < .25f) ate = .25f; break; }
    }
    livre += (ate - livre) * (ate < livre ? .5f : .08f);
    cx = px + ox * livre; cy = py + alto - sinf(pit) * d * livre; cz = pz + oz * livre; camTeto();
}
void persVisor(void) {
    static u16 ant; static float giro = 0, alto = 0, dist = 3, vel = 1; static int atual = 0, pausa = 0;
    static char linha[96]; static const char *txt[4];
    struct padButtonStatus b; u16 t = 0, novo; float rx = 0, ry = 0;
    int e = padGetState(0, 0);
    if ((e == PAD_STATE_STABLE || e == PAD_STATE_FINDCTP1) && padRead(0, 0, &b)) {
        t = 0xFFFF ^ b.btns;
        if (b.rjoy_h > 170 || b.rjoy_h < 86) rx = (b.rjoy_h - 128) / 128.0f;
        if (b.rjoy_v > 170 || b.rjoy_v < 86) ry = (b.rjoy_v - 128) / 128.0f;
    }
    novo = t & ~ant; ant = t;
    if (niko.ncl) {
        if (novo & (PAD_R1 | PAD_RIGHT)) atual = (atual + 1) % niko.ncl;
        if (novo & (PAD_L1 | PAD_LEFT)) atual = (atual + niko.ncl - 1) % niko.ncl;
        if (novo & PAD_CROSS) pausa ^= 1;
        toca(atual, pausa ? 0 : vel / 60, 1);
    }
    giro += rx * .05f; alto += ry * .03f;
    if (t & PAD_UP) dist *= .985f;
    if (t & PAD_DOWN) dist *= 1.015f;
    px = py = pz = 0; rumo = 0; yaw = PI + giro; pit = -alto;
    float cp = cosf(pit);
    cx = -sinf(yaw) * cp * dist; cy = 1 - sinf(pit) * dist; cz = -cosf(yaw) * cp * dist;
    sprintf(linha, "%d/%d  %s  %.2f s%s", atual + 1, (int)niko.ncl, niko.ncl ? niko.cl[atual].nome : "pose do arquivo", niko.ncl ? niko.cl[atual].dur : 0, pausa ? "  (pausado)" : "");
    txt[0] = linha; txt[1] = 0; aviso = txt;
    quadro(0);
}
static int camNaCabeca(void) { float a = cx - px, b = cy - py - 1.5f, c = cz - pz; return a * a + b * b * .6f + c * c < .82f * .82f; } /* encostado na parede a camera entra na cabeca: ele some por um instante */
/* quem esta ao volante: Niko, ou um morador no carro do transito. Chamado no meio do desenho do carro, antes dos vidros */
static Assado assaEu; /* o jogador ao volante */
void motorista(int i, float x, float y, float z, float r) {
    void motoristaPed(int, float, float, float, float); int policiaMotorista(float, float, float, float); if (i != dirigindo) { int carroNoose(int), carroFib(int), carroPolicia(int), nooseMotorista(int, float, float, float, float); if ((carroNoose(i) || carroFib(i)) && nooseMotorista(carroFib(i), x, y, z, r)) return; if (carroPolicia(i) && policiaMotorista(x, y, z, r)) return; motoristaPed(i, x, y, z, r); return; } /* na viatura quem dirige e o policial */
    if (C_DIR[0] < 0 || camNaCabeca()) return; float e = carroEster(i); extern int cercaCam; int q = (int)(e * 8 + (e < 0 ? -.5f : .5f)), c; if (q > 4) q = 4; if (q < -4) q = -4; e = q * .1f; c = q > 0 ? C_DIR[1] : q < 0 ? C_DIR[2] : C_DIR[0]; /* 9 posicoes do volante */
    if (assaComeca(&niko, &assaEu, q)) { eu.sobre = -1; toca(c, 0, 1); eu.mistura = 1; if (c != C_DIR[0]) eu.tempo = niko.cl[c].dur * .5f * (fabsf(e) >= .4f ? 1 : fabsf(e) / .4f); poseLimpa(&eu); modeloPose(&niko, &eu); }
    if (assaEu.base) { assaAnda(&niko, &eu, &assaEu, assaEu.feito < assaEu.nl ? 99999 : 700); assaDesenha(&assaEu, x, y, z, r, cercaCam); }
    else { eu.sobre = -1; toca(c, dtQuadro, 1); poseLimpa(&eu); modeloPose(&niko, &eu); modeloDesenha(&niko, &eu, x, y, z, r); } /* sem memoria: como antes */
}
void persDesenha(void) {
    if (dirigindo < 0 && assaEu.base) assaSolta(&assaEu); /* fora do carro a memoria volta */
    if (!terceira || !niko.nb) return;
    { extern int cenaMundo; if (cenaMundo) { void showDesenha(void); showDesenha(); carrosDesenha(); cabe(4); ad(1); REG(0x08, 0); return; } }
    if (interior) { interiorDesenha(); if (!interiorEsconde()) { poseLimpa(&eu); if (!policiaMorto()) { corpoMira(); apanhou(); { int camaNiko(float *, int *, float *), f_; float a_, b_; if (!camaNiko(&a_, &f_, &b_)) gestosPose(&eu, eu.clipe == C_PARADO && eu.sobre < 0 && !arma && !brigando && !celularAberto()); } } modeloPose(&niko, &eu); { void bolicheMao(const float *); bolicheMao(eu.G[71]); } if (!camNaCabeca()) modeloDesenha(&niko, &eu, px, py + salto, pz, rumo); armasDesenha(&eu, px, py + salto, pz, rumo); gestosDesenha(&eu, &niko, px, py + salto, pz, rumo); } cabe(4); ad(1); REG(0x08, 0); return; }
    {   float bx, by, bz, br;
        const float *veiculoMatriz(void); if (veiculoBanco(&bx, &by, &bz, &br)) { const float *mb_; veiculoMaos(&eu, &modeloRola, &modeloEixo); montariaPose(&eu); modeloPose(&niko, &eu); mb_ = modeloBase = veiculoMatriz(); modeloDesenha(&niko, &eu, bx, by, bz, br); modeloBase = 0; montariaDesenha(&eu, mb_); modeloRola = modeloEixo = 0; }
    }
    ondasDesenha(); { void marcasDesenha(void), furosDesenha(void); void lavagemDesenha(void), missionDraw(void); marcasDesenha(); furosDesenha(); lavagemDesenha(); missionDraw(); { void paineisDesenha(void); paineisDesenha(); } }
    if (veiculoMontado() < 0 && noCarro != 2 && !vidaEscondido() && !(noCarro == 1 && tCarro > .45f + niko.cl[C_ENTRA].dur)) {
        if (eu.boneco) ; else montariaPoseSolo(&eu); if (eu.boneco) ; else if (nadando && !policiaMorto()) nadoPose(&eu); else if (!policiaMorto()) { poseLimpa(&eu); corpoMira(); apanhou(); gestosPose(&eu, eu.clipe == C_PARADO && eu.sobre < 0 && !arma && !brigando && !celularAberto() && noCarro == 0); } else poseLimpa(&eu);
        modeloPose(&niko, &eu);
        if (!nikoDentro && !nadando && noCarro == 0) { float g_ = chao(px, pz, py + .6f); if (g_ > -1e8f) sombraPessoa(px, g_, pz, py + salto - g_); }
        if (!nikoDentro && storyNiko()) ; else if (!nikoDentro && !eu.boneco && coverMovesDraw()) ; else if (!nikoDentro) { eu.alto = eu.sobre < 0 && !eu.boneco ? nikoUpper(&eu) : 0; if (!camNaCabeca()) modeloDesenha(&niko, &eu, px, py + salto, pz, rumo); if (!camNaCabeca()) montariaDesenha(&eu, 0); armasDesenha(&eu, px, py + salto, pz, rumo); gestosDesenha(&eu, &niko, px, py + salto, pz, rumo); }
    }
    montariaChaoDesenha(dtQuadro);
    MEDE(11, carrosDesenha());
    pedsDesenha(); { void socorroDesenha(void); socorroDesenha(); }
    policiaDesenha(); fogoDesenha(); { void jatoDesenha(void); jatoDesenha(); } if (tClarCarro > 0) { float s = sinf(rumo), c = cosf(rumo); brilho(px - c * -1.0f * 0 + c * .95f + sinf(yaw) * .5f, py + 1.05f, pz - s * .95f + cosf(yaw) * .5f, .35f, 255, 226, 160, 120); }
    vidaDesenha(); vendedoresDesenha(); { void bancaDesenha(const Pose *, const Modelo *, float, float, float, float, float); bancaDesenha(&eu, &niko, px, py, pz, rumo, dtQuadro); }
    bandidosDesenha(); { void actorsDraw(void); actorsDraw(); } { void notasDesenha(void); notasDesenha(); }
    veiculosDesenha();
    cabe(4); ad(1); REG(0x08, 0);
}
#ifndef SEM_TESTE
int acoesTopo(void) { return estado; }
#endif

/* rede de seguranca: quem cai no vazio, fica preso ou ganha uma posicao impossivel volta ao ultimo lugar firme, com a tela escurecendo */
int invalido(float v) { u32 u; memcpy(&u, &v, 4); return (u & 0x7FFFFFFF) > 0x47C35000u; } /* NaN, infinito ou alem de 100 km; -ffast-math nao deixa comparar */
int resgates; static float seguro[8][3], tSeg, tVazio, tPreso, presoX, presoZ; static int nSeg;
static int chaoPronto(float x, float z) { int c = chunkEm((int)floorf(x / T), (int)floorf(-z / T)); return c < 0 || colEst[c] == 2; }
static void resgata(void) {
    extern void carroPoe(int, float, float, float); int k, foi = 0; float ax = px, az = pz; resgates++;

    if (dirigindo >= 0 && nSeg && tPreso <= 3) { /* de carro: volta para a faixa de rua mais perto de onde ainda estava firme, no sentido da via */
        int rotaPasso(float, float *, float *, float *, float *); void carroRumo(int, float); float *s = seguro[(nSeg - 1) & 7], x = s[0], y = s[1], z = s[2], r = 0, c;
        rotaPasso(0, &x, &y, &z, 0); for (k = 0; k < 40; k++) rotaPasso(k ? .05f : 1, &x, &y, &z, &r);
        if ((x - s[0]) * (x - s[0]) + (z - s[2]) * (z - s[2]) < 70 * 70) { px = x; pz = z; cx = x; cz = z; cy = y + 3; if (!chaoPronto(x, z)) { atualiza(); enche(); } c = chao(x, z, y + 2); if (c > -1e8f) { persPoeY(x, c, z, r); yaw = rumo = r; carroPoe(dirigindo, x, c, z); carroRumo(dirigindo, r); telaPisca(); tVazio = tPreso = 0; nSeg = 0; return; } px = ax; pz = az; }
    }
    for (k = 1; k <= 8 && k <= nSeg && !foi; k++) {
        float *s = seguro[(nSeg - k) & 7], y = chao(s[0], s[2], s[1] + 1); if (y < -1e8 || fabsf(y - s[1]) > 1) continue;
        if (tPreso > 3 && (s[0] - px) * (s[0] - px) + (s[2] - pz) * (s[2] - pz) < 1) continue;
        ax = s[0]; az = s[2]; persPoeY(s[0], y, s[2], rumo); foi = 1;
    }
    if (!foi) { if (nSeg && tPreso <= 3) { ax = seguro[(nSeg - 1) & 7][0]; az = seguro[(nSeg - 1) & 7][2]; } if (invalido(ax) || invalido(az)) ax = -48, az = 112; levaPara(ax, az); }
    if (invalido(yaw)) yaw = 0;
    if (invalido(rumo)) rumo = 0;
    if (invalido(pit)) pit = 0;
    if (dirigindo >= 0) carroPoe(dirigindo, px, py, pz);
    veiculoPoe(px, py, pz); agachado = coberto = 0; nadando = 0; cx = px; cy = py + 2; cz = pz; telaPisca(); tVazio = tPreso = 0; nSeg = 0;
}
/* bancada: por onde anda a mao do celular em cada clipe: altura e distancia ate a cabeca */
int foneMede(char *r) { static Pose t_; int c, k, j, o = 0, h = -1; for (k = 0; k < (int)niko.nb; k++) if (strstr(niko.os[k].nome, "Head")) { h = k; break; } o += sprintf(r, "osso %d\n", h); if (h < 0) return o;
    for (c = 0; c < 5; c++) { o += sprintf(r + o, "clipe %d dur %.2f:", c, niko.cl[C_FONE[c]].dur); for (k = 0; k <= 16; k++) { float d = 0; memset(&t_, 0, sizeof t_); t_.clipe = C_PARADO; t_.sobre = C_FONE[c]; t_.mistura = 1; t_.tSobre = niko.cl[C_FONE[c]].dur * k / 16 * .999f; modeloPose(&niko, &t_); for (j = 0; j < 3; j++) { float e = t_.G[71][j * 4 + 3] - t_.G[h][j * 4 + 3]; d += e * e; } o += sprintf(r + o, " %.2f/%.2f/%.2f", t_.tSobre, sqrtf(d), t_.G[71][11] - t_.G[h][11]); } o += sprintf(r + o, "\n"); } return o; }
static void seguranca(float lx, float ly) {
    static u32 ant; u32 ag = ciclos(); float dt = (ag - ant) / 294912000.0f; ant = ag; if (dt > .1f) dt = .1f;
    { int showAtivo(void); if (showAtivo()) { tVazio = tPreso = 0; return; } } /* cena: o Niko fica parado fora do piso da sala; o resgate virava a camera por um quadro a cada 0,8 s */
    if (interior && !pausado) { /* na sala: quem perde o chao volta para o ultimo ponto firme, ou para a porta */
        static float bom[3], tb; static int sala = -1; int salaAtual(void); void interiorPortaDentro(float *, float *); float g_; if (sala != salaAtual()) { sala = salaAtual(); interiorPortaDentro(&bom[0], &bom[2]); bom[1] = py; tVazio = 0; }
        if (invalido(px) || invalido(py) || invalido(pz) || py < -70) tVazio = 9; g_ = tVazio > 8 ? -1e9f : chao(px, pz, py + 1);
        if (g_ > -1e8f) { tVazio = 0; if ((tb += dt) > .5f && estado == CHAO && fabsf(py - g_) < .2f) { bom[0] = px; bom[1] = py; bom[2] = pz; tb = 0; } } else if ((tVazio += dt) > .8f) { resgates++; persPoeY(bom[0], bom[1] + .05f, bom[2], invalido(rumo) ? 0 : rumo); tVazio = 0; telaPisca(); }
        return;
    }
    if (interior || pausado || policiaMorto() || semColisao) { tVazio = tPreso = 0; return; }
    if (invalido(px) || invalido(py) || invalido(pz) || invalido(yaw) || invalido(rumo) || py < -70) { resgata(); return; }
    int montado = veiculoMontado(); if (dirigindo >= 0 && carroAfundando(dirigindo)) { tVazio = tPreso = 0; return; } if (montado >= 2 || estado == NADA || estado == ESCALA || noCarro == 1 || noCarro == 3) { tVazio = 0; return; } /* barco e helicoptero cuidam de si */
    float g = chaoPasso(px, pz, py + 1); /* com a altura da rua onde a colisao tem buraco: sem "resgate" no meio da rua */
    if (g < -1e8) {
        if (!chaoPronto(px, pz)) { vy = 0; tVazio += dt * .12f; } else tVazio += dt; /* chao ainda vindo do disco: espera parado */
        if (tVazio > 1.2f) resgata();
        return;
    }
    tVazio = 0;
    if ((tSeg += dt) > .5f && fabsf(py - g) < .4f && (estado == CHAO || dirigindo >= 0 || montado >= 0) && g > .3f) { float *s = seguro[nSeg & 7], *u = seguro[(nSeg - 1) & 7]; if (!nSeg || (u[0] - px) * (u[0] - px) + (u[2] - pz) * (u[2] - pz) > 4) { s[0] = px; s[1] = g; s[2] = pz; nSeg++; } tSeg = 0; }
    /* empurrando o direcional ha 4 s sem sair do lugar e sem saida em nenhuma direcao */
    if (estado == CHAO && dirigindo < 0 && montado < 0 && !coberto && lx * lx + ly * ly > .3f && (px - presoX) * (px - presoX) + (pz - presoZ) * (pz - presoZ) < .04f) tPreso += dt; else { tPreso = 0; presoX = px; presoZ = pz; }
    if (tPreso > 4) {
        int k, livres = 0; for (k = 0; k < 8; k++) { float x = px + sinf(k * PI / 4) * .35f, z = pz + cosf(k * PI / 4) * .35f, x0 = x, z0 = z; paredes(&x, py, &z); if (fabsf(x - x0) + fabsf(z - z0) < .15f && chao(x, z, py + .6f) > -1e8) livres++; }
        if (!livres) resgata(); else tPreso = 0;
    }
}
/* um passo a cada meia volta do clipe de andar ou correr; piso de sala soa a madeira */
static void passos(void) { static int ant_; int c = eu.clipe, anda_; float d; if (estado != CHAO || noCarro || veiculoMontado() >= 0 || c < 0 || c >= (int)niko.ncl) return; anda_ = c == C_ANDA || batSteps(c) == 1 || c == C_AG[1] || c == C_X[1] || c == C_X[5]; if (!anda_ && c != C_CORRE && batSteps(c) != 2 && c != C_SPRINT && c != C_AG[2] && c != C_X[2] && c != C_X[3] && c != C_X[6]) return; d = niko.cl[c].dur; int f = (int)(eu.tempo / d * 2 + .5f); if (f != ant_) { ant_ = f; som(interior ? "passom" : "passo", agachado ? 16 : anda_ ? 38 : 66); } }
/* explosao perto: o corpo e jogado para longe; o chao e as paredes seguram */
static float tVoa, jogX, jogZ, jogY;
/* pedestre devolveu o empurrao: um passo para tras, sem dano */
void jogadorEmpurrado(float dx, float dz) { if (dirigindo >= 0 || noCarro || queda || nadando) return; if (!golpeando() && jogadorCorpo(dx * 1.9f, 0, dz * 1.9f, 0, B_EQUIL)) return; tVoa = .45f; jogX = dx * 4.2f; jogZ = dz * 4.2f; tSoco = .55f; qualSoco ^= 1; if (!golpeando()) eu.clipe = -1; }
void jogadorArremessa(float dx, float dz, float f, int dano) { float d = sqrtf(dx * dx + dz * dz) + .01f; if (dirigindo >= 0 || noCarro) { jogadorApanha(dano / 2); return; } if (jogadorCorpo(dx / d * (3 + 10 * f), 2.5f + 4.0f * f, dz / d * (3 + 10 * f), 1 + 4 * f, B_QUEDA)) { jogadorApanha(dano); return; } tVoa = 1.6f; jogX = dx / d * (3 + 10 * f); jogZ = dz / d * (3 + 10 * f); jogY = 2.5f + 4.5f * f; rumo = atan2f(dx, dz); if (C_TOMBA > 0 && C_ERGUE > 0 && !nadando) { queda = 3; tQueda = 0; eu.clipe = -1; } if (estado == CHAO || estado == DECOLA || estado == POUSA) { estado = NOAR; vy = jogY; t0estado = 0; } agachado = coberto = 0; jogadorApanha(dano); }
static void voa(float dt) {
    if (tVoa <= 0) return; tVoa -= dt; float nx = px + jogX * dt, nz = pz + jogZ * dt, g; paredes(&nx, py, &nz); if (chaoPasso(nx, nz, py + 1) > -1e8f) { px = nx; pz = nz; } g = chao(px, pz, py + 1);
    if (policiaMorto()) { jogY -= 12 * dt; py += jogY * dt; if (g > -1e8f && py <= g) { py = g; if (jogY < 0) jogY = 0; jogX *= 1 - 5 * dt; jogZ *= 1 - 5 * dt; } } else if (estado != NOAR) { jogX *= 1 - 8 * dt; jogZ *= 1 - 8 * dt; }
}
/* explodiu com Niko dentro */
void jogadorCarroExplode(void) { float a; if (dirigindo < 0) return; carroAlvo = dirigindo; carroEntrada(carroAlvo, &pX, &pZ, &pY, &pR, &a); px = pX; pz = pZ; py = pY; dirigindo = -1; noCarro = 0; eu.clipe = -1; somVeiculo(0, 0, 0, 0, 0); jogadorApanha(90); }
static void persAnda1(float lx, float ly, float rx, float ry, u16 t);
/* camera livre: da cabeca ate a camera, para antes de parede ou chao (como a camera do San Andreas, que recua pelo que bate na linha de visao) */
static void camLivre(void) { int lavagemAtiva(void), bancaAtiva(void); int showAtivo(void); if (interior || semColisao || showAtivo() || lavagemAtiva() || bancaAtiva()) return;
    float ax = px, ay = nadando ? nvA + .8f : py + 1.5f, az = pz, dx = cx - ax, dy = cy - ay, dz = cz - az, ate = 1, f; int e; if (dirigindo >= 0 && noCarro == 2 && carroTipo(dirigindo) == 22) { ay += 1.2f; dy += 1.5f; dx *= 1.25f; dz *= 1.25f; } /* r77: por cima do caminhao, para ver onde a agua cai */
    for (e = 1; e <= 20; e++) { float u = e / 20.0f, qx = ax + dx * u, qy = ay + dy * u, qz = az + dz * u, bx = qx, bz = qz; paredes(&bx, nadando ? nvA + .1f : qy - 1.15f, &bz); f = chao(qx, qz, qy + .5f);
        if (fabsf(bx - qx) + fabsf(bz - qz) > .02f || (f > (nadando ? nvA + .1f : -1e8f) && f > qy - .3f)) { ate = (e - 1) / 20.0f; if (ate < .12f) ate = .12f; break; } }
    cx = ax + dx * ate; cy = ay + dy * ate; cz = az + dz * ate; f = chao(cx, cz, cy + 1); if (f > -1e8f && cy < f + .35f) cy = f + .35f; f = lakeLevel(cx, cz, cy); if (f > -1e8f && cy < f + .45f && lakeDepth(cx, cz, cy) > 0) cy = f + .45f; }
void persAnda(float lx, float ly, float rx, float ry, u16 t) {
    { extern void avioesAnda(float); avioesAnda(dtQuadro); } /* avioes do aeroporto: carrega e solta conforme a distancia */
    { void acaoDesfaz(void); acaoDesfaz(); } /* camera de acao: devolve o yaw e o pit de verdade antes de o jogo andar */
    /* R3 segurado olha para tras: vira so a camera do quadro, o resto do jogo continua com o rumo normal */
    static int tras; if (tras) { yaw -= PI; tras = 0; } if (fabsf(rx) > .12f || fabsf(ry) > .12f || mirando) tCam = 0; else tCam += dtQuadro; lyG = ly; if (tClarCarro > 0) tClarCarro -= dtQuadro;
    { void missionHold(float *, float *, u16 *); missionHold(&lx, &ly, &t); }
    { void bebadoAnda(float, float *, float *); bebadoAnda(dtQuadro, &lx, &ly); } extern float lxG; extern u16 botoesG; lxG = lx; botoesG = t; persAnda1(lx, ly, rx, ry, t); voa(dtQuadro); passos(); if (dirigindo < 0 && veiculoMontado() < 0) somVeiculo(0, 0, 0, 0, 0);
    if ((t & PAD_R3) && !mirando && !pausado && !celularAberto() && interior != 2) { float ex = px - cx, ez = pz - cz, k; int i; for (i = 1; i <= 5; i++) { k = i / 5.0f; float qx = px + ex * k, qz = pz + ez * k, bx = qx, bz = qz; paredes(&bx, cy - 1.1f, &bz); if (fabsf(bx - qx) + fabsf(bz - qz) > .03f) break; } k = i > 5 ? 1 : i <= 1 ? .2f : (i - 1) / 5.0f; cx = px + ex * k; cz = pz + ez * k; yaw += PI; tras = 1; }
    camLivre();
    { void acaoAnda(float, u16, int); static u16 ant_; int m_ = veiculoMontado(), v_ = pausado || interior || celularAberto() || policiaMorto() || mirando || nadando || tras || carroAfundando(dirigindo) ? 0 : m_ >= 11 ? 2 : m_ >= 0 || (dirigindo >= 0 && noCarro == 2) ? 1 : 0;
      if (v_ || !(tras || pausado)) acaoAnda(dtQuadro, t & ~ant_, v_); ant_ = t; }
    { void missionCamera(void); missionCamera(); }
}
static void persAnda1(float lx, float ly, float rx, float ry, u16 t) { if (!jato_) jatoAnda(0, 0, 0, 0, 0, 0, 0, 0, dtQuadro); jato_ = 0; SUSP(5, fogoAnda(dtQuadro)); { void socorroAnda(float); SUSP(6, socorroAnda(dtQuadro)); } if (invalido(px) || invalido(py) || invalido(pz) || invalido(yaw) || invalido(rumo)) { resgata(); return; } MEDE(10, persAnda_(lx, ly, rx, ry, t)); seguranca(lx, ly); }
int estadoJog(void) { return estado; } int jogQueda(void) { return queda; } /* teste */
/* jogo carregado pelo menu: larga carro, moto, nado, arma e queda antes de aparecer na sala */
void jogadorSolta(void) { montariaLimpa(); void veiculoLarga(void), acaoLiga(int); veiculoLarga(); acaoLiga(0); persForaDoCarro(); somVeiculo(0, 0, 0, 0, 0); agachado = coberto = 0; nadando = 0; estado = CHAO; vy = 0; queda = 0; tQueda = 0; tVoa = 0; arma = 0; bonecoLarga(&eu); eu.clipe = -1; eu.sobre = -1; nSeg = 0; tVazio = tPreso = 0; }
/* pose parada: cada osso em relacao ao pai (as cenas nao gravam os dedos) */
void jogadorPosePadrao(float (*L)[12]) {
    static Pose s; int i, j, k; u32 b; s.clipe = C_PARADO; s.sobre = -1; s.tempo = 0; s.temPose = 0; poseLimpa(&s); s.sobre = -1; modeloPose(&niko, &s);
    for (b = 0; b < niko.nb && b < 96; b++) { const float *g = s.G[b], *p_ = niko.os[b].pai >= 0 ? s.G[niko.os[b].pai] : 0; float d[3]; if (!p_) { memcpy(L[b], g, 48); continue; }
        for (i = 0; i < 3; i++) d[i] = g[i * 4 + 3] - p_[i * 4 + 3];
        for (i = 0; i < 3; i++) { for (j = 0; j < 3; j++) { float v = 0; for (k = 0; k < 3; k++) v += p_[k * 4 + i] * g[k * 4 + j]; L[b][i * 4 + j] = v; } L[b][i * 4 + 3] = p_[i] * d[0] + p_[4 + i] * d[1] + p_[8 + i] * d[2]; } }
}

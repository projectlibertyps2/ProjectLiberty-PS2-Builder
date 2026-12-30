#include "../character/model.h"
#include "stats.h"
#include "../character/ragdoll.h"
extern int vida, minutos, atropelos, baleados; extern float M[3][4];
int quedaDe(float r, float dx, float dz);
void persPoeY(float x, float y, float z, float r);
#define NCOP 3
enum { CORRE, MIRA, CAIDO, DESCE, VOLTA, ENTRA }; /* desce da viatura, luta, volta correndo e senta de novo */
int viaturaDesce(int *lugar), viaturaDele(int i, int lugar); void viaturaVolta(int i, int lugar), viaturaSemDono(int i, int lugar), carroEntrada(int i, float *x, float *z, float *y, float *r, float *alto);
typedef struct { int vivo, estado, queda, saude; float x, y, z, r, t, cad, clarao; Pose pose; int carro, lugar; float preso; int noose, raj; /* noose: 1 = NOOSE, 2 = FIB agent */ int acao, pente, sacou, viaAntes; float tAcao, tLado, lado, vL; /* r87: what the arms do (clip and time), shots since the last reload, gun already in the hand, step to the side while aiming */ float voo[3]; float bx, bz, bt; } Oficial; /* bx, bz: canto que ele vai olhar na busca; bt: quanto falta para trocar de canto */ int voa(float *x, float *y, float *z, float *v, float dt); int visao(float x, float y, float z);
static Oficial O[NCOP]; static Modelo cops[5]; static int ncop; /* farda azul, de transito e o gordo: uma por vaga */
#define COP(o) ((o)->noose && cops[2 + (o)->noose].nb ? &cops[2 + (o)->noose] : &cops[((o) - O) % ncop])
#define MIRAC(o) ((o)->noose == 1 && cMira2 >= 0 ? cMira2 : cMira)
/* NOOSE (4 estrelas ou mais): o corpo so fica na memoria enquanto a busca dura */
/* r87: two special units, each with its own body: 0 NOOSE (4 stars), 1 FIB (5 stars) */
static struct { int est, ids; u8 *b; u32 pos, tam; volatile int pv; float ocio; Assado assa; } E_[2] = {{0, -1}, {0, -1}}; static int cMira2 = -1; int carroNoose(int i), carroFib(int i); u32 arqTamanho(const char *); extern int modeloIdFixo;
static void especialAnda(int q, float dt) {
    static const char *N_[2] = {"COP3.DAT", "COP4.DAT"}; Modelo *m = &cops[3 + q]; int i, usa = 0, min = 4 + q; for (i = 0; i < NCOP; i++) usa |= O[i].vivo && O[i].noose == q + 1; for (i = 0; i < carrosN() && !usa; i++) usa = (q ? carroFib(i) : carroNoose(i)) && i != dirigindo;
    if (E_[q].est == 2) { if (estrelas >= min || usa) E_[q].ocio = 0; else if ((E_[q].ocio += dt) > 8) { espera(); assaSolta(&E_[q].assa); for (i = 0; i < (int)m->ntx; i++) texSolta(E_[q].ids + i); modeloSolta(m); E_[q].est = 0; } return; }
    if (!E_[q].est) { if (estrelas < min || interior || E_[q].ids < 0) return; E_[q].tam = arqTamanho(N_[q]); if (!E_[q].tam || !(E_[q].b = memalign(64, (E_[q].tam + 2111) & ~63))) return; E_[q].est = 1; E_[q].pos = 0; E_[q].pv = 0; }
    if (E_[q].est == 3 || E_[q].pv == 1) return; if (E_[q].pos && E_[q].pv != 2) { free(E_[q].b); E_[q].b = 0; E_[q].est = 0; return; }
    if (E_[q].pos < E_[q].tam) { u32 n = E_[q].tam - E_[q].pos; if (n > 32768) n = 32768; if (pedePedaco(N_[q], E_[q].pos, n, E_[q].b + E_[q].pos, &E_[q].pv)) E_[q].pos += n; return; }
    { int era = modeloIdFixo, r; modeloIdFixo = E_[q].ids; r = modeloLeMem(m, E_[q].b, "COPA.DAT"); modeloIdFixo = era; E_[q].b = 0; E_[q].est = r && m->ncl ? 2 : 3; if (E_[q].est == 2) m->semVerso = 1; }
}
static void nooseAnda(float dt) { especialAnda(0, dt); if (E_[0].est != 1) especialAnda(1, dt); }
int nooseTem(void) { return E_[0].est == 2; } int fibTem(void) { return E_[1].est == 2; }
static const s8 VOZCOP[3] = {14, 28, 27}; static int ok, cParado, cCorre, cCai[4], cMira, mao;
static int cDirige = -1, cDesce = -1; static Assado assaCop; static int cPrende = -1, cAlgema = -1;
void somEm(const char *n, int v, float x, float z);
enum { A_NADA, A_SACA, A_REC, A_REC2, A_AVANCA, A_FRENTE, A_RADIO, A_PROCURA, A_APONTA, NACAO }; static int cAcao[NACAO], cLado[2] = {-1, -1}, cAndaArma = -1; /* r87: the other movements of the police in the game */
static void acao(Oficial *o, int a) { if (cAcao[a] < 0 || o->acao == a) return; o->acao = a; o->tAcao = 0; }
int estrelas; static float calma, prende, fim; extern float buscaX, buscaZ; static int motivo, disparos;
void policiaInicia(void) {
    int i;
    static const char *N_[3][2] = {{"COP.DAT", "COPA.DAT"}, {"COP1.DAT", "COP1A.DAT"}, {"COP2.DAT", "COP2A.DAT"}};
    for (i = 0; i < 3; i++) if (modeloLe(&cops[ncop], N_[i][0], N_[i][1]) && cops[ncop].ncl) cops[ncop++].semVerso = 1;
    if (!ncop) return;
    const Modelo *c = &cops[0]; ok = 1; { int q; for (q = 0; q < 2; q++) { E_[q].ids = texNovo(); for (i = 1; i < 6; i++) texNovo(); } } cMira2 = modeloClipe(c, "mira2");
    cParado = modeloClipe(c, "idle"); cCorre = modeloClipe(c, "run"); cCai[0] = modeloClipe(c, "cai"); cCai[1] = modeloClipe(c, "cai_t"); cCai[2] = modeloClipe(c, "cai_e"); cCai[3] = modeloClipe(c, "cai_d"); cMira = modeloClipe(c, "mira"); cPrende = modeloClipe(c, "prende"); cAlgema = modeloClipe(c, "algema"); { static const char *N[NACAO] = {"", "saca", "recarrega", "recarrega2", "sinal_avanca", "sinal_frente", "radio", "procura", "aponta"}; for (i = 1; i < NACAO; i++) cAcao[i] = modeloClipe(c, N[i]); cAcao[0] = -1; cLado[0] = modeloClipe(c, "lado_e"); cLado[1] = modeloClipe(c, "lado_d"); cAndaArma = modeloClipe(c, "anda_arma"); } cDirige = modeloClipe(c, "dirige"); cDesce = modeloClipe(c, "get_out_ds");
    for (i = 0; i < (int)c->nb; i++) if (!strcmp(c->os[i].nome, "Char_R_Hand")) mao = i;
}
/* o policial ao volante da viatura (o morador sorteado nao dirige mais carro de policia) */
int nooseMotorista(int q, float x, float y, float z, float r) { static Pose s; extern int cercaCam; Assado *A = &E_[q].assa; Modelo *m = &cops[3 + q]; if (E_[q].est != 2 || cDirige < 0) return 0;
    if (assaComeca(m, A, 1) || (A->base && A->prox < A->nl)) { s.sobre = -1; s.mistura = 1; s.clipe = cDirige; s.tempo = 0; poseLimpa(&s); modeloPose(m, &s); assaAnda(m, &s, A, 99999); }
    if (!A->base) return 0; assaDesenha(A, x, y, z, r, cercaCam); return 1; }
int policiaMotorista(float x, float y, float z, float r) { static Pose s; extern int cercaCam; if (!ok || cDirige < 0) return 0;
    if (assaComeca(&cops[0], &assaCop, 0) || (assaCop.base && assaCop.prox < assaCop.nl)) { s.sobre = -1; s.mistura = 1; s.clipe = cDirige; s.tempo = 0; poseLimpa(&s); modeloPose(&cops[0], &s); assaAnda(&cops[0], &s, &assaCop, 99999); }
    if (!assaCop.base) return 0; assaDesenha(&assaCop, x, y, z, r, cercaCam); return 1; }
static void nasce(Oficial *o, int carro, int lugar) { memset(o, 0, sizeof *o); o->vivo = 1; o->carro = carro; o->lugar = lugar; o->pose.sobre = -1; o->pose.mistura = 1; o->pose.clipe = -1; o->cad = 1.5f; o->saude = 100; if (E_[1].est == 2 && carroFib(carro)) { o->noose = 2; o->saude = 130; } else if (E_[0].est == 2 && (carroNoose(carro) || estrelas >= 5)) { o->noose = 1; o->saude = 180; } }
/* policial arrancado do volante: cai em pe ao lado e parte para cima */
int policiaExpulsa(int carro) { int i, k = -1; float x, z, y, r, a; for (i = 0; i < NCOP; i++) if (!O[i].vivo) k = i; if (!ok || k < 0) return 0;
    carroEntrada(carro, &x, &z, &y, &r, &a); nasce(&O[k], -1, 0); O[k].x = x + cosf(r) * .9f; O[k].z = z - sinf(r) * .9f; O[k].y = y; O[k].r = r - PI / 2; O[k].estado = CAIDO; O[k].t = -2.2f; O[k].queda = 1; if (estrelas < 2) estrelas = 2; buscaX = px; buscaZ = pz; calma = 0; fala(VOZCOP[k % ncop], 10, 2, 3); return 1; }
int policiais(void) { int i, n = 0; for (i = 0; i < NCOP; i++) n += O[i].vivo && O[i].estado != CAIDO; return n; }
/* area de busca: a policia so sabe onde viu o jogador pela ultima vez; fora do circulo e sem ser visto, as estrelas somem */
float buscaX, buscaZ; int buscaVisto = 1; float buscaRaio(void) { return estrelas ? 22.0f + 38 * estrelas : 0; }
static void crime(int minimo) { if (estrelas < minimo) estrelas = minimo; calma = 0; buscaX = px; buscaZ = pz; buscaVisto = 1; }
int batidasViatura; void crimeBatida(void) { static u32 q; int carroPolicia(int); if (carroPolicia(dirigindo)) { if (quadroN - q < 60) return; } if (quadroN - q > 30) batidasViatura++; q = quadroN; crime(1); }
static void acaba(int m) { statAdd(m == 2 ? ST_DEATHS : ST_BUSTED, 1); motivo = m; fim = m == 2 ? 6.2f : 3.4f; }
/* 0 enquanto o corpo cai; depois, quanto da cena preta e branca ja passou */
float morteCinza(void) { return fim > 0 && motivo == 2 && fim < 4.9f ? 4.9f - fim : 0; }
static float clareia; /* a tela escurece no fim e volta aos poucos */
float telaEscura(void) { float a = fim > 0 ? (motivo == 2 ? (3.6f - fim) / 3.3f : (1.7f - fim) / 1.4f) : clareia / 1.3f; a = a < 0 ? 0 : a > 1 ? 1 : a; return a * a * (3 - 2 * a); }
void telaPisca(void) { clareia = 1.3f; }
int copPreso(int i, float *x, float *y, float *z) { Oficial *o = &O[i]; if (interior || i >= NCOP || !o->vivo || o->saude <= 0) return 0; *x = o->x; *y = o->y; *z = o->z; return o->saude; } int copNoChao(int i) { return O[i].estado == CAIDO && bonecoModo(&O[i].pose) != B_EQUIL; }
int copAlvo(int i, float *x, float *y, float *z) { Oficial *o = &O[i]; if (interior || i >= NCOP || !o->vivo || o->estado == CAIDO) return 0; *x = o->x; *y = o->y; *z = o->z; return o->saude; }
void copArremessa(int i, float dx, float dz, float f) { Oficial *o = &O[i]; float d = sqrtf(dx * dx + dz * dz) + .01f; if (i >= NCOP || !o->vivo) return; /* r76 */
    if (bonecoJoga(COP(o), &o->pose, o->x, o->y, o->z, &o->r, dx / d * (2.5f + 9 * f), 2.4f + 5.5f * f, dz / d * (2.5f + 9 * f), 4 * f, o->saude > 0)) { o->voo[0] = o->voo[1] = o->voo[2] = 0; if (o->estado != CAIDO) { o->estado = CAIDO; o->t = -2.0f; } return; }
    o->voo[0] = dx / d * (2.5f + 9 * f); o->voo[2] = dz / d * (2.5f + 9 * f); o->voo[1] = 2.2f + 5.5f * f; o->queda = quedaDe(o->r, -dx, -dz); o->pose.clipe = -1; if (o->estado != CAIDO) { o->estado = CAIDO; o->t = -3.2f; } }
extern int golpeForte; void copFere(int i, int dano) {
    Oficial *o = &O[i]; float dx_ = o->x - px, dz_ = o->z - pz, d_ = sqrtf(dx_ * dx_ + dz_ * dz_) + .01f; o->saude -= dano; crime(dano > 30 ? 3 : 2); if (o->saude > 0) { flinchPoe(&o->pose, o->r, dx_, dz_, .8f + dano * .006f); if ((golpeForte || dano >= 60 || o->saude < 35) && o->estado != CAIDO && o->estado != DESCE && o->estado != ENTRA && d_ < 45 && (golpeForte || (o->saude / 7 & 1)) && bonecoTiro(COP(o), &o->pose, o->x, o->y, o->z, &o->r, dx_ / d_, dz_ / d_, 0, -1)) { o->estado = CAIDO; o->t = -1.2f; } return; }
    statAdd(ST_COPS, 1); viaturaSemDono(o->carro, o->lugar); o->carro = -1; o->estado = CAIDO; o->t = 12; o->queda = quedaDe(o->r, px - o->x, pz - o->z); o->pose.clipe = -1; if (d_ < 48) bonecoTiro(COP(o), &o->pose, o->x, o->y, o->z, &o->r, dx_ / d_, dz_ / d_, 1, dano >= 100 ? 2 : -1);
}
int policiaMorto(void) { return fim > 0 && motivo == 2; }
static int rendidoAgora; int tirosCop; /* teste: tiros dados pela policia */
static int fugiu_; void policiaFoge(void) { fugiu_ = 1; } /* r78: de maos para cima com o guarda ao lado, empurrou o direcional: foge */
int policiaRendido(void) { int i; if (!rendidoAgora || !estrelas) return 0; for (i = 0; i < NCOP; i++) if (O[i].vivo && O[i].estado == MIRA && (O[i].x - px) * (O[i].x - px) + (O[i].z - pz) * (O[i].z - pz) < 14 * 14) return 1; return 0; } /* policial apontando perto de quem se rendeu: maos ao alto */
/* prisao: 1 levantando as maos, 2 algemado (tela escurecendo); t = segundos na fase */
int policiaPrende(float *t) { if (fim > 0 && motivo == 1) { *t = 3.4f - fim; return 2; } if (prende > 0) { *t = prende; return 1; } return 0; }
/* leva o jogador para a calcada mais perto de um ponto */
static int levaPara_(float ax, float az) {
    int k; float d;
    cx = ax; cz = az; cy = 40; atualiza(); enche();
    for (d = 0; d < 160; d += 3) for (k = 0; k < 16; k++) {
        float x = ax + sinf(k * PI / 8) * d, z = az + cosf(k * PI / 8) * d, y;
        if (!naCalcada(x, z, 12, &y)) continue;
        cx = x; cz = z; cy = y + 2; atualiza(); enche(); persPoeY(x, y, z, k * PI / 8 + PI); return 1;
    }
    cx = -48; cy = 22; cz = 112; atualiza(); enche(); persPoe(-48, 112, PI); return 0;
}
int levaPara(float ax, float az) { int abriu = !cargaAtiva(), r; if (abriu) { extern const char *cargaLugar; const char *zonaNome(float, float); cargaLugar = zonaNome(ax, az); cargaInicia(0); } soloEspera = 1; r = levaPara_(ax, az); soloEspera = 0; if (abriu) cargaFim(); return r; }
static void solta(void) {
    extern void interiorFecha(void); interiorFecha();
    static const float H[][2] = {{1375, 370}, {-1169, -663}, {-265, -727}, {140, -551}}, D[][2] = {{2318, 124}, {-790, -724}, {749, -989}, {1147, -1275}}; /* Alderney: na calcada em frente; em (-755, -719) ele nascia por dentro da parede da delegacia e via o ceu no lugar da rua */
    if (motivo == 2) { /* volta pela porta de um hospital de verdade: na calcada, de costas para a entrada */
        int portaN(void), portaSala(int, float *, float *); void portaVai(int); int k, q = -1; float x, z, m2 = 1e18f; for (k = 0; k < portaN(); k++) if (portaSala(k, &x, &z) == 6) { float d = (x - px) * (x - px) + (z - pz) * (z - pz); if (d < m2) { m2 = d; q = k; } } if (q >= 0) { portaVai(q); return; }
    }
    const float (*L)[2] = motivo == 1 ? D : H; int i, m = 0; float md = 1e18f;
    for (i = 0; i < 4; i++) { float dx = L[i][0] - px, dz = L[i][1] - pz; if (dx * dx + dz * dz < md) { md = dx * dx + dz * dz; m = i; } }
    levaPara(L[m][0], L[m][1]);
}
int policiaAnda(float dt) {
    static int tv, av, bv, vez; int i;
    if (clareia > 0 && fim <= 0) clareia -= dt;
    { void anniAnda(float); anniAnda(dt); } if (!ok) return 0; nooseAnda(dt);
    if (fim > 0) {
        if (motivo == 1 && cAlgema >= 0) for (i = 0; i < NCOP; i++) { Oficial *o = &O[i]; float dx = px - o->x, dz = pz - o->z; if (!o->vivo || o->estado != MIRA) continue; if (dx * dx + dz * dz < 1.8f * 1.8f) { o->pose.sobre = cAlgema; o->pose.tSobre += dt; if (o->pose.clipe != cParado || o->acao != -1) { o->acao = -1; o->pose.tSobre = 0; } if (o->pose.tSobre > cops[0].cl[cAlgema].dur) o->pose.tSobre = cops[0].cl[cAlgema].dur; } poseToca(&o->pose, cParado, dt, 1, COP(o)); } /* r87: handcuffs him */
        fim -= dt;
        if (fim <= 0) {
            { void bebadoCura(void); bebadoCura(); } estrelas = 0; vida = 100; dinheiro = dinheiro > 500 ? dinheiro - 500 : 0; disparos = 0; prende = 0; dirigindo = -1;
            for (i = 0; i < NCOP; i++) O[i].vivo = 0;
            carrosPersegue(0);
            if (motivo == 1) minutos = 8 * 60;
            solta(); clareia = 1.3f;
        }
        return 1;
    }
    static float semTiro, paradoT, ax_, az_, vJog_; static int hostil, avisou; static float tCorre_; semTiro += dt; { float vx_ = px - ax_, vz_ = pz - az_; ax_ = px; az_ = pz; paradoT = vx_ * vx_ + vz_ * vz_ < .0009f ? paradoT + dt : 0; vJog_ = dt > 0 ? sqrtf(vx_ * vx_ + vz_ * vz_) / dt : 0; tCorre_ = vJog_ > 2.6f && vJog_ < 15 ? tCorre_ + dt : 0; } /* correndo de verdade (nao um empurrao de um quadro) */
    { int j_, mira_ = 0; for (j_ = 0; j_ < NCOP; j_++) if (O[j_].vivo && O[j_].estado == MIRA && (O[j_].x - px) * (O[j_].x - px) + (O[j_].z - pz) * (O[j_].z - pz) < 14 * 14) mira_ = 1;
      if (!estrelas) hostil = avisou = 0;
      else if (mira_) { if (!avisou) { avisou = 1; fala(VOZCOP[0], 10, 4, 3); } /* "mao na cabeca!" */
          if (semTiro < .4f || mirando || dirigindo >= 0 || tCorre_ > .3f) hostil = 1; } } /* avisado: correr, atirar, mirar ou entrar no carro = a policia atira */
    { /* r78: de maos para cima com um guarda apontando: se sair andando ou correr, eles atiram (mesmo com 1 estrela) */ static float rx_, rz_; static int maos_; int alto_ = policiaRendido();
      if (!estrelas || interior) maos_ = fugiu_ = 0; else if (alto_ && !maos_) { maos_ = 1; rx_ = px; rz_ = pz; }
      if (fugiu_ || maos_ && ((px - rx_) * (px - rx_) + (pz - rz_) * (pz - rz_) > .8f * .8f || dirigindo >= 0 || mirando)) { maos_ = fugiu_ = 0; hostil = 1; prende = 0; crime(2); fala(VOZCOP[0], 10, 4, 3); for (i = 0; i < NCOP; i++) if (O[i].vivo && O[i].cad > .35f) O[i].cad = .35f; } }
    int rendido = !hostil && paradoT > 4 && !mirando && dirigindo < 0; rendidoAgora = rendido; /* ficou 4 s parado depois do aviso: se rende (maos ao alto) e e preso */ /* rendido: a pe, parado, sem mirar e sem atirar ha 6 s: a policia prende, nao atira. Fugindo com 2 estrelas ou mais, ela atira */
    if (tiros != tv) {
        semTiro = 0; disparos += tiros - tv; tv = tiros;
        crime(1 + (disparos > 12) + (disparos > 35) + (disparos > 70));
    }
    if (atropelos != av) { av = atropelos; crime(2); }
    if (baleados != bv) { bv = baleados; crime(2); }
    { int bebadoPolicia(float, int); if (!interior && fim <= 0 && bebadoPolicia(dt, estrelas)) { crime(1); fala(VOZCOP[0], 10, 4, 3); } }
    { void bloqueioAnda(float); bloqueioAnda(dt); } carrosPersegue(estrelas > 3 ? 3 : estrelas);
    if (vida <= 1) { vida = 0; acaba(2); return 0; }
    if (interior) return 0;
    if (!estrelas) { disparos = 0; for (i = 0; i < NCOP && !O[i].vivo; i++); if (i >= NCOP) return 0; } /* sem busca, quem desceu volta para a viatura */
    float perto_ = 1e9; vez++; float vCar_ = dirigindo >= 0 ? carroVel(dirigindo) : 0;
    for (i = 0; i < NCOP; i++) {
        Oficial *o = &O[i];
        if (!o->vivo) {
            int c_, l_; /* desce pela porta da viatura parada: primeiro o motorista, depois o carona */
            if (dirigindo < 0 && i < (estrelas > 2 ? 3 : estrelas > 1 ? 2 : estrelas) && (vez + i * 20) % 40 == 0 && (c_ = viaturaDesce(&l_)) >= 0) {
                float x, z, y, r, a; carroEntrada(c_, &x, &z, &y, &r, &a); nasce(o, c_, l_); o->x = x; o->z = z; o->y = y; o->r = r; o->estado = DESCE; o->t = 0; som("porta", 50);
                if (l_ == 2 || cDesce < 0) { float vx_, vz_, cx_, cz_; carroEstado(c_, &cx_, &cz_, &vx_, &vz_); float s_ = sinf(r), k_ = cosf(r), l = l_ == 2 ? -1.45f : 1.45f; o->x = cx_ + k_ * l + s_ * .35f; o->z = cz_ - s_ * l + k_ * .35f; a = chao(o->x, o->z, y + 1.2f); if (a > -1e8f) o->y = a; o->estado = CORRE; }
            }
            continue;
        }
        float dx = px - o->x, dz = pz - o->z, d = sqrtf(dx * dx + dz * dz);
        if (o->estado != CAIDO && o->estado != DESCE && o->estado != ENTRA) { float vx_, vz_; int c_ = carroAtinge(o->x, o->y, o->z, &vx_, &vz_); if (c_ && c_ - 1 != o->carro) { float v_ = sqrtf(vx_ * vx_ + vz_ * vz_); if (v_ > 4 && bonecoAtropela(COP(o), &o->pose, o->x, o->y, o->z, &o->r, vx_, vz_, v_ < 14)) { som("batida", 60); if (atropeloMeu(c_)) crime(2); o->saude -= (int)(v_ * 5); o->estado = CAIDO; o->t = o->saude > 0 ? -2.2f : 12; if (o->saude <= 0) { viaturaSemDono(o->carro, o->lugar); o->carro = -1; } } } }
        if (o->estado == CAIDO && o->pose.boneco) { /* r84 */ if (o->pose.boneco < 0) bonecoCorpo(COP(o), &o->pose, o->x, o->y, o->z, &o->r, o->saude > 0); int st_ = bonecoSegue(&o->pose, &o->x, &o->y, &o->z, &o->r, dt); if (o->t < 0) { o->t += dt; if (st_ == 1 && o->t > -.4f) o->t = -.4f; if (st_ == 3 || o->t >= 0) { bonecoErgue(&o->pose, COP(o), cParado, st_ == 3 ? .35f : .75f, &o->x, &o->y, &o->z, &o->r); o->estado = CORRE; o->t = 0; o->pose.tMist = .5f; } } else { o->t -= dt; if (o->t <= 0) { bonecoLarga(&o->pose); o->vivo = 0; } } if (st_ == 0 && o->pose.boneco == 0) o->pose.clipe = -1; continue; }
        if (o->estado == CAIDO && (o->voo[0] != 0 || o->voo[1] != 0 || o->voo[2] != 0)) voa(&o->x, &o->y, &o->z, o->voo, dt);
        if (o->estado == CAIDO && o->t < 0) { o->t += dt; if (o->t >= 0) { o->estado = CORRE; o->pose.tMist = .3f; } o->pose.sobre = -1; poseToca(&o->pose, cCai[o->queda], dt, 0, COP(o)); continue; } /* derrubado do volante: levanta */
        if (o->estado == CAIDO) { o->t -= dt; if (o->t <= 0) o->vivo = 0; o->pose.sobre = -1; poseToca(&o->pose, cCai[o->queda], dt, 0, COP(o)); continue; }
        if (o->estado == DESCE || o->estado == ENTRA) { /* o clipe leva o corpo do banco a rua (ao contrario para entrar), como o do Niko */
            float x, z, y, r, a, dur = COP(o)->cl[cDesce].dur / 1.25f, u, s_, g; int sai = o->estado == DESCE; if (!viaturaDele(o->carro, 1)) { o->estado = CORRE; o->carro = -1; continue; }
            carroEntrada(o->carro, &x, &z, &y, &r, &a); o->t += dt; u = o->t / dur; if (u > 1) u = 1; s_ = sai ? 1 - u : u; s_ = s_ * s_ * (3 - 2 * s_); g = chao(x, z, y + 1); if (g < -1e8f || fabsf(g - y) > .6f) g = y; o->x = x; o->z = z; o->r = r; o->y = g + (y + a - g) * s_;
            o->pose.sobre = -1; poseToca(&o->pose, cDesce, 0, 0, COP(o)); o->pose.tempo = COP(o)->cl[cDesce].dur * (sai ? u : 1 - u) * .999f; carroAbre(o->carro, u < .85f);
            if (u >= 1) { if (sai) { float rx, ry, s = sinf(r), c = cosf(r); modeloRaiz(COP(o), cDesce, &rx, &ry); o->x = x + s * ry - c * rx; o->z = z + c * ry + s * rx; o->y = g; o->estado = CORRE; o->pose.clipe = -1; o->pose.tMist = .2f; } else { viaturaVolta(o->carro, 1); som("porta", 45); o->vivo = 0; } }
            continue; }
        if (d > 90) { viaturaVolta(o->carro, o->lugar); o->vivo = 0; continue; }
        {   int foge = !estrelas || (dirigindo >= 0 && (vCar_ > 5 || d > 26)) || (dirigindo < 0 && d > 48); /* acabou a busca ou o jogador saiu de carro: volta para a viatura e a perseguicao segue */
            if (foge && viaturaDele(o->carro, o->lugar)) { if (o->estado != VOLTA) { o->estado = VOLTA; o->preso = 0; } } else if (foge && (!estrelas || dirigindo >= 0)) { o->t += dt; if (o->t > 6 && (d > 30 || M[2][0] * o->x + M[2][1] * o->y + M[2][2] * o->z + M[2][3] < 0)) { o->vivo = 0; continue; } o->pose.sobre = -1; poseToca(&o->pose, cParado, dt, 1, COP(o)); continue; }
            else if (o->estado == VOLTA) { o->estado = CORRE; o->t = 0; } }
        if (o->estado == VOLTA) { float x, z, y, r, a, cx_, cz_, vx_, vz_, ex, ez, e; carroEntrada(o->carro, &x, &z, &y, &r, &a); carroEstado(o->carro, &cx_, &cz_, &vx_, &vz_); if (o->lugar == 2) { x = cx_ - cosf(r) * 1.45f; z = cz_ + sinf(r) * 1.45f; }
            ex = x - o->x; ez = z - o->z; e = sqrtf(ex * ex + ez * ez); o->preso += dt; o->pose.sobre = -1;
            if (e < .45f || o->preso > 14) { if (o->lugar == 1 && cDesce >= 0 && e < 1) { o->estado = ENTRA; o->t = 0; o->pose.tMist = .2f; } else { viaturaVolta(o->carro, o->lugar); o->vivo = 0; } continue; }
            {   /* contorna a propria viatura: do outro lado, mira primeiro a ponta do carro */ float s = sinf(r), c = cosf(r), l = (o->x - cx_) * c - (o->z - cz_) * s, f = (o->x - cx_) * s + (o->z - cz_) * c, quer = o->lugar == 1 ? 1 : -1; if (l * quer < .9f && fabsf(f) < 3.6f) { float pf = f > 0 ? 3.9f : -3.9f, pl = l * quer < -1.2f && fabsf(f) < 3.2f ? l : quer * 1.4f; ex = cx_ + s * pf + c * pl - o->x; ez = cz_ + c * pf - s * pl - o->z; e = sqrtf(ex * ex + ez * ez) + .01f; }
                float nx = o->x + ex / e * 4.3f * dt, nz = o->z + ez / e * 4.3f * dt; paredes(&nx, o->y, &nz); a = chao(nx, nz, o->y + .7f); if (a > -1e8f && fabsf(a - o->y) < .7f) { o->x = nx; o->z = nz; o->y = a; } o->r = atan2f(ex, ez); poseToca(&o->pose, cCorre, dt, 1, COP(o)); }
            continue; }
        if (d < perto_) perto_ = d;
        if (!buscaVisto) { /* r78: perdeu de vista: cada um vai a um canto diferente em volta do ultimo lugar visto e troca de canto, em vez de todos pararem no mesmo ponto */
            o->bt -= dt; if (o->bt <= 0 || fabsf(o->bx - buscaX) + fabsf(o->bz - buscaZ) > 60) { static u32 sorte = 7; sorte = sorte * 1103515245u + 12345u; float a_ = i * 2.1f + (sorte >> 16 & 255) / 255.0f * 1.8f, r_ = 3 + calma * 2 + (sorte >> 24 & 7); if (r_ > 20) r_ = 20; o->bx = buscaX + sinf(a_) * r_; o->bz = buscaZ + cosf(a_) * r_; o->bt = 6; }
            dx = o->bx - o->x; dz = o->bz - o->z; d = sqrtf(dx * dx + dz * dz) + .01f; if (d < 2.2f && o->bt > 2) o->bt = 2; }
        else { o->bt = 0; if (estrelas > 1 && !rendido && dirigindo < 0 && d > 9.5f && d < 40) { /* cercam: cada guarda chega por um lado */ float a_ = atan2f(o->x - px, o->z - pz) + (i == 0 ? 0 : i == 1 ? .9f : -.9f), ex = px + sinf(a_) * 7 - o->x, ez = pz + cosf(a_) * 7 - o->z; dx = ex; dz = ez; d = sqrtf(dx * dx + dz * dz) + 9.2f; float l_ = d / (d - 9.2f + .01f); dx *= l_; dz *= l_; } }
        o->r = buscaVisto || d > 2 ? atan2f(dx, dz) : o->r + .8f * dt; if (buscaVisto && (vez + i * 37) % 160 == 0) fala(VOZCOP[i % ncop], 10, d, 2);
        float alcance = !buscaVisto ? 2 : estrelas > 1 && !rendido ? (o->noose || (hostil && vJog_ > 2.5f) ? 15 : 9) /* fugindo a pe: o guarda para e atira de mais longe, em vez de so correr atras */ : 1.3f;
        if (o->estado == MIRA) alcance += buscaVisto && estrelas > 1 && !rendido ? 2.5f : .3f; /* r87: who is already aiming only runs again when Niko is really farther; at the limit he changed every frame */
        if (d > alcance) {
            int anda = !buscaVisto && d < 9 && cAndaArma >= 0; float vv = anda ? 1.7f : 4.3f, nx = o->x + dx / d * vv * dt, nz = o->z + dz / d * vv * dt; paredes(&nx, o->y, &nz); /* close to the corner he is going to look at: walks with the gun up */
            float y = chao(nx, nz, o->y + .7f); if (y > -1e8 && fabsf(y - o->y) < .7f) { o->x = nx; o->z = nz; o->y = y; }
            o->estado = CORRE; o->pose.sobre = -1; poseToca(&o->pose, anda ? cAndaArma : cCorre, dt, 1, COP(o)); if (anda) o->sacou = 1; o->tLado = 0;
        } else {
            int lado_ = 0; o->clarao -= dt; o->estado = MIRA;
            if (!o->sacou && estrelas > 1) { o->sacou = 1; acao(o, A_SACA); }
            if (buscaVisto && hostil && !rendido && estrelas > 1 && dirigindo < 0 && cLado[0] >= 0) { /* steps to one side and the other while he shoots, looking at Niko */
                static u32 sorte = 91; if ((o->tLado -= dt) <= 0) { sorte = sorte * 1103515245u + 12345u; if (o->lado != 0) { o->lado = 0; o->tLado = (o->noose ? .7f : 1.3f) + (sorte >> 24) / 255.0f * 1.6f; } else { o->lado = sorte >> 20 & 1 ? 1 : -1; o->tLado = .6f + (sorte >> 24) / 255.0f * .9f; } }
                if (o->lado != 0 && o->acao != A_REC && o->acao != A_REC2) { float cx_ = cosf(o->r) * o->lado, sz_ = -sinf(o->r) * o->lado, nx = o->x + cx_ * 2.6f * dt, nz = o->z + sz_ * 2.6f * dt, ax = nx, az = nz, y; paredes(&nx, o->y, &nz); y = chao(nx, nz, o->y + .7f); if (fabsf(nx - ax) + fabsf(nz - az) > .01f || y < -1e8f || fabsf(y - o->y) > .3f || carroAtinge(nx + cx_ * .5f, o->y, nz + sz_ * .5f, &ax, &az)) o->lado = -o->lado * .999f; else { o->x = nx; o->z = nz; o->y = y; lado_ = o->lado > 0 ? 1 : 2; } } }
            poseToca(&o->pose, lado_ ? cLado[lado_ - 1] : cParado, dt, 1, COP(o));
            if (!buscaVisto) o->pose.sobre = -1; else if (rendido || !hostil) { o->pose.sobre = MIRAC(o); o->pose.tSobre = cops[0].cl[MIRAC(o)].dur * .5f; } /* mira sem atirar */ else if (estrelas > 1) {
                o->pose.sobre = MIRAC(o); o->pose.tSobre = cops[0].cl[MIRAC(o)].dur * .5f; o->cad -= dt;
                if (o->acao == A_REC || o->acao == A_REC2 || o->acao == A_SACA || o->acao == A_AVANCA || o->acao == A_FRENTE) { if (o->cad < .25f) o->cad = .25f; } else if (o->cad <= 0 && o->noose == 1) { o->pente++; o->cad = ++o->raj % 5 ? .1f : 1.15f; o->clarao = .05f; som("mp5", (int)(95 - d * 2)); tirosCop++; jogadorTiro(o->x, o->z); if (o->raj & 1) vida -= coberto && !mirando ? 0 : dirigindo < 0 ? 5 : 2; } /* rajadas de cinco com a MP5 */
                else if (o->cad <= 0) { o->pente++; o->cad = 1.3f - estrelas * .15f; o->clarao = .07f; som("pistola", (int)(95 - d * 2)); tirosCop++; jogadorTiro(o->x, o->z); vida -= coberto && !mirando ? 0 : dirigindo < 0 ? 7 : 3; }
            }
        }
        /* r87: reloads when the magazine is over; the NOOSE signals the others when it arrives or sees Niko again; who sees him again points; who lost him calls on the radio and looks around */
        if (o->estado == MIRA && buscaVisto && o->pente >= (o->noose == 1 ? 30 : 12) && o->acao != A_REC && o->acao != A_REC2) { o->pente = 0; acao(o, o->noose == 1 ? A_REC2 : A_REC); somEm(o->noose == 1 ? "rec2" : "rec1", 45, o->x, o->z); }
        if (buscaVisto && !o->viaAntes && !rendido) { if (o->noose == 1) acao(o, i & 1 ? A_FRENTE : A_AVANCA); else if (d > 6) acao(o, A_APONTA); }
        if (!buscaVisto && o->estado == MIRA && !o->acao) acao(o, (i + vez / 200) % 3 ? A_PROCURA : A_RADIO); o->viaAntes = buscaVisto;
        if (o->acao > 0) { o->tAcao += dt; if (o->tAcao >= cops[0].cl[cAcao[o->acao]].dur || (buscaVisto && (o->acao == A_PROCURA || o->acao == A_RADIO)) || rendido) o->acao = 0; else { o->pose.sobre = cAcao[o->acao]; o->pose.tSobre = o->tAcao; } }
        if ((estrelas == 1 || rendido) && d < 1.6f) { prende += dt; if (prende > 2.5f) acaba(1); o->r = atan2f(dx, dz); if (cPrende >= 0 && prende > .6f) { o->pose.sobre = cPrende; o->pose.tSobre = fmodf(prende - .6f, cops[0].cl[cPrende].dur); } } /* algemado: o guarda vira para o Niko e algema */
    }
    if (perto_ > 1.6f) prende = 0; if (!estrelas) return 0;
    {   /* quem ve: um guarda (ou a viatura) por vez, com a linha de visao livre */
        static float semVer; float vx, vz; int k = vez % 24; if (k < NCOP * 4 && k % 4 == 0) { Oficial *o = &O[k / 4]; if (o->vivo && o->estado != CAIDO) { float a = o->x - px, b = o->z - pz; if (a * a + b * b < 42 * 42 && visao(o->x, o->y, o->z)) semVer = 0; } } else if (k == 20 && viaturaPerto(&vx, &vz) && visao(vx, py, vz)) semVer = 0;
        semVer += dt; buscaVisto = semVer < 1.6f; if (calma == 0 && buscaVisto) { buscaX = px; buscaZ = pz; }
        float a = px - buscaX, b = pz - buscaZ, R = buscaRaio(); if (buscaVisto) calma = 0; else if (a * a + b * b > R * R) { calma += dt; if (calma > 4) { statAdd(ST_ESCAPED, 1); estrelas = 0; calma = 0; } } else calma = 0;
    }
    if (vida <= 1) { vida = 0; acaba(2); }
    return 0;
}
void policiaDesenha(void) {
    int i;
    if (!ok) return;
    for (i = 0; i < NCOP; i++) {
        Oficial *o = &O[i]; if (!o->vivo) continue;
        modeloPose(COP(o), &o->pose); sombraPessoa(o->x, o->y, o->z, 0); modeloDesenha(COP(o), &o->pose, o->x, o->y, o->z, o->r);
        if ((o->estado == MIRA || o->estado == CORRE) && o->sacou && (estrelas > 1 || !buscaVisto) && estrelas && o->acao != A_RADIO && !(o->acao == A_SACA && o->tAcao < .45f)) { armaDesenha(o->noose == 1 ? 6 : 0, o->pose.G[mao], o->x, o->y, o->z, o->r); if (o->clarao > 0) { const float *G = o->pose.G[mao]; float s = sinf(o->r), c = cosf(o->r), b_ = o->noose == 1 ? .42f : .24f, p0 = G[0] * b_ + G[3], p1 = G[4] * b_ + G[7], p2 = G[8] * b_ + G[11]; brilho(o->x - c * p0 + s * p1, o->y + 1 + p2, o->z + s * p0 + c * p1, .3f, 255, 225, 160, 120); } }
    }
}
int copEstado(int i, float *x, float *y, float *z) { *x = O[i].x; *y = O[i].y; *z = O[i].z; return O[i].vivo ? O[i].estado : -1; } int copCarro(int i) { return O[i].carro; } /* teste */
void copsFila(void) { int i; for (i = 0; i < NCOP; i++) { Oficial *o = &O[i]; memset(o, 0, sizeof *o); o->vivo = 1; o->carro = -1; o->saude = 100; o->x = px - 1.2f + i * 1.2f; o->z = pz - 2.6f; o->y = py; o->pose.sobre = -1; o->pose.mistura = 1; o->pose.clipe = cParado; } }
void policiaHud(void) {
    int i;
    extern float hudY; float hudDir(void), e = LARG / 512.0f; int estrelaArte(float, float, float, int, u32); static int ant; static float tN; if (estrelas > ant) tN = 1.2f; ant = estrelas; if (tN > 0) tN -= dtQuadro;
    if (estrelas) { for (i = 0; i < 6; i++) { int on = i < estrelas && (calma <= 0 || (quadroN >> 3 & 1)) && !(tN > 0 && i == estrelas - 1 && (quadroN >> 2 & 1)); float x = hudDir() - (i + 1) * 19 * telaX * e; /* piscam quando esta escapando; a que acabou de chegar pisca tambem */
        if (!estrelaArte(x, hudY, 18, 1, on ? 0x80707070 : 0x50000000)) estrela(x + 9, hudY + 9, 9, on); } hudY += 22; }
    /* preso: sem mensagem na tela (a cena fala por si) */
}
void copTeste(int i, float x, float y, float z, float r) { nasce(&O[i], -1, 0); O[i].x = x; O[i].y = y; O[i].z = z; O[i].r = r; } int copDado(int i, float *q) { q[0] = O[i].x; q[1] = O[i].y; q[2] = O[i].z; q[3] = O[i].saude; return O[i].vivo ? O[i].estado : -1; } const Pose *copPose(int i) { return &O[i].pose; } /* bancada */
void copAcaoTeste(int i, int noose, int a, float t) { Oficial *o = &O[i]; o->noose = noose; o->estado = MIRA; o->sacou = 1; o->acao = a > 0 && a < NACAO ? a : 0; o->tAcao = t; o->pose.sobre = -1; poseToca(&o->pose, a == 20 ? cLado[0] : a == 21 ? cLado[1] : a == 22 ? cAndaArma : cParado, 1 / 30.0f, 1, COP(o)); if (o->acao) { o->pose.sobre = cAcao[a]; o->pose.tSobre = t * cops[0].cl[cAcao[a]].dur; } else if (a == 23) { o->pose.sobre = cAlgema; o->pose.tSobre = t * cops[0].cl[cAlgema].dur; } else { o->pose.sobre = MIRAC(o); } } int especialEst(int q) { return E_[q].est; } /* bench */

#include "../character/model.h"
#include <audsrv.h>
#define NSOM 128
/* a biblioteca manda o som ao IOP por DMA sem gravar o cache na memoria: som pequeno (os passos, 1 a 2 KB) ficava preso no cache e no PS2 tocava lixo.
   O emulador nao imita o cache, por isso la sempre esteve certo */
static int somCarrega(audsrv_adpcm_t *a, void *b, int n) { SyncDCache(b, (u8 *)b + n); return audsrv_load_adpcm(a, b, n); }
static audsrv_adpcm_t am[NSOM]; static char nomes[NSOM][16]; static int n, ligado, canalChuva = -1, canalCidade = -1;
static int saidaHz = 44100, querHz = 44100; /* Liberty Rock e gravada a 44,1 kHz; Jazz Nation, Vladivostok e The Vibe a 32 kHz: a saida segue a estacao */
static struct { char nome[24]; u32 ini, n; } radios[32]; /* 6 = musica do menu de pausa (PAUSA.DAT, ~9 min); 7 = Massive B no fundo do bar jamaicano (MASSIVEB.DAT, ~24 min); lidas do disco como as radios */
#define NRADIO 24
#define PAUSA_R 28
#define BAR_R 29
#define SHOW_R 30 /* musicas dos shows do Perestroika (SHOW.DAT): a faixa vem do shows.c */
int showFaixa(void); static u32 showBase; static u32 showCabs[4][128] __attribute__((aligned(64))), showPed; static int showC; /* 0 Perestroika (SHOW.DAT), 1 clube de comedia (STANDUP.DAT) */
#define showCab showCabs[showC]
static int showF = -1;
static u32 pausaCab[16] __attribute__((aligned(64))), pausaPed, barCab[16] __attribute__((aligned(64))), barPed; static int nradio, radio = 1, tocando = -1;
extern int vida; int sonsDados; int radioBytes, radioMede, radioAmostras; float radioSoma; int motoMontada(void); /* bancada */ float volMusica = .8f, volEfeitos = 1; int pausado;
static u32 pedaco, sintonia; static float aviso_;
/* A radio toca numa thread acordada pelo vblank; o quadro so mantem o anel cheio (8 s), entao FPS baixo nao corta o som.
   trava: o audsrv e chamado pelas duas threads. */
#define NANEL 48
static u8 anel[NANEL][4096] __attribute__((aligned(64))); static volatile u32 posto_, gasto; static int pos, trava, sinal, canalPausa = -1, canalSirene = -1, qualSirene; static volatile int toca_;
static u8 pilhaSom[16384] __attribute__((aligned(16))); extern void *_gp;
volatile int marcaEE, marcaSom; /* ultimo ponto de espera, para a tela de diagnostico */
#define COM_TRAVA(x) do { marcaEE = __LINE__; WaitSema(trava); marcaEE = 10000 + __LINE__; x; SignalSema(trava); marcaEE = 0; } while (0)
static int pred[2], passo[2];
/* pedidos do jogo ao chip de som, feitos pela thread do som: cada chamada ao audsrv espera a resposta do IOP e, com o disco lendo, uma fala segurava o quadro ~90 ms.
   op 0: volume do canal; 1: toca o som i (canal -1: qualquer um livre); 2: a fala que chegou do disco */
static struct { s8 op, canal, pan; s16 vol, i; } cq[64]; static volatile int cq0, cq1; static void falaEnvia(int vol);
static int pede_(int op, int canal, int i, int vol, int pan) { int p = (cq1 + 1) & 63; if (p == cq0) return 0; cq[cq1].op = op; cq[cq1].canal = canal; cq[cq1].i = i; cq[cq1].vol = vol; cq[cq1].pan = pan; __asm__ volatile("" ::: "memory"); cq1 = p; if (op) SignalSema(sinal); return 1; }
static int acha(const char *s) { int i; for (i = 0; i < n; i++) if (!strcmp(nomes[i], s)) return i; return -1; }
int somDeOutro; /* passo de pedestre: o limite de repeticao dele e separado do limite do Niko */
void som(const char *nome, int vol) {
    int i; if (!ligado || vol <= 0) return;
    { /* uma acao, um som: o estrago de uma batida cresce por varios quadros e disparava tres batidas diferentes */
        static struct { char n[10]; u32 t; } U[8]; static int prox; int k, tiro = !strcmp(nome, "pistola") || !strcmp(nome, "uzi") || !strcmp(nome, "ak47") || !strcmp(nome, "escopeta"); u32 a = ciclos();
        for (k = 0; k < 8; k++) if (U[k].n[9] == somDeOutro && !strncmp(U[k].n, nome, 9)) break;
        if (k < 8) { if (a - U[k].t < (tiro ? 294912000u / 14 : !strncmp(nome, "passo", 5) ? 294912000u / 9 : !strcmp(nome, "batida") ? 294912000u * 3 / 5 : 294912000u / 5)) return; } else { k = prox++ & 7; strncpy(U[k].n, nome, 9); U[k].n[9] = somDeOutro; }
        U[k].t = a; sonsDados++;
    }
    if ((i = acha(nome)) < 0) { /* com variacoes (batida0, batida1...): sorteia, sem repetir a ultima */
        static int ultima; char v[20]; int q = 0, k; while (q < 6 && (sprintf(v, "%.14s%d", nome, q), acha(v) >= 0)) q++; if (!q) return;
        k = (ciclos() >> 7) % q; sprintf(v, "%.14s%d", nome, k); i = acha(v); if (i == ultima && q > 1) { sprintf(v, "%.14s%d", nome, (k + 1) % q); i = acha(v); } ultima = i;
    }
    pede_(1, -1, i, (int)(vol * volEfeitos), 0);
}
int somTem(void) { return ligado ? n : 0; }
static int modulo, canalLoading = -1; int musicaEstado; static audsrv_adpcm_t mus; static float durMus, tMus;
/* carregamento mais longo que a musica: ela recomeca */
void somLoadingAnda(void) { static u32 antes; u32 a = ciclos(); float d = (a - antes) / 294912000.0f; antes = a; if (ligado || musicaEstado != 1) return; tMus += d < 1 ? d : 0; if (durMus > 1 && tMus > durMus) { tMus = 0; audsrv_ch_play_adpcm(21, &mus); audsrv_adpcm_set_volume_and_pan(21, 85, 0); } }
/* nas cargas do meio do jogo toca a musica do menu, para o silencio nao parecer travamento */
void somCarga(int liga) { if (!ligado || canalPausa < 0) return; COM_TRAVA(audsrv_adpcm_set_volume_and_pan(canalPausa, liga ? (int)(60 * volMusica) : 0, 0); if (liga) { if (canalCidade >= 0) audsrv_adpcm_set_volume_and_pan(canalCidade, 0, 0); if (canalChuva >= 0) audsrv_adpcm_set_volume_and_pan(canalChuva, 0, 0); if (canalSirene >= 0) audsrv_adpcm_set_volume_and_pan(canalSirene, 0, 0); }); }
void somLoading(void) {
    if (SifLoadModule("rom0:LIBSD", 0, 0) < 0) return;
    if (SifLoadModule(doDisco ? "cdrom0:\\AUDSRV.IRX;1" : "host:AUDSRV.IRX", 0, 0) < 0) return;
    if (audsrv_init()) return;
    modulo = 1; audsrv_adpcm_init(); audsrv_set_volume(MAX_VOLUME);
    u8 *d = leTudo("MUSICA.DAT"); if (!d) { musicaEstado = -1; return; }
    { u32 ton = ((u32 *)d)[2] & 0xFFFF, am_ = ((u32 *)d)[3]; durMus = ton ? am_ * 4096.0f / (48000.0f * ton) : 0; tMus = 0; }
    if (somCarrega(&mus, d, 16 + (((int *)d)[3] / 28) * 16)) musicaEstado = -2;
    else if ((canalLoading = audsrv_ch_play_adpcm(21, &mus)) < 0) musicaEstado = -3;
    else { audsrv_adpcm_set_volume_and_pan(21, 85, 0); musicaEstado = 1; }
    free(d);
}
static void musica(void);
/* motor, pneu e buzina (MOTOR.DAT, PCM de 16 kHz da copia do jogador): somados ao PCM da radio, porque o tom muda com a rotacao */
static struct { const s16 *d; int n; } lac[6]; static struct { int l; volatile float alvo, tom; float vol; u32 pos; } vz[9] = {{0}, {1}, {2}, {3}, {0}, {1}, {4}, {5}, {3}}; /* 8: buzina do transito (r83) */ /* 0-3 o veiculo do Niko, 4-5 o carro mais perto, 6-7 o motoqueiro mais perto ou o helicoptero desligando */
static void motorInicia(void) { u32 *d = leTudo("MOTOR.DAT"); int i; if (!d) return; for (i = 0; i < 4 && i < (int)d[0]; i++) { lac[i].d = (const s16 *)((u8 *)d + d[1 + i * 2]); lac[i].n = d[2 + i * 2]; } }
/* motores de moto, lambreta, barco e helicoptero (MOTOV.DAT, tools/engines.py): um por vez na memoria, lido em pedacos sem parar o jogo */
#define MOTOVB 90112
static u8 *mvb; static u32 mvc[24] __attribute__((aligned(64))); static int mvAtual = -1, mvQuer = -1, mvPos; static volatile int mvE;
static void motorVeic(int j) { /* pede o jogo j; os lacos 4 e 5 so voltam a tocar quando o novo chegar inteiro */
    if (!mvb) { static int tentou; if (tentou) return; tentou = 1; if (!lePedaco("MOTOV.DAT", 0, 88, mvc) || !(mvb = memalign(64, MOTOVB))) return; }
    u32 *h = mvc + 1 + j * 3, tam = (h[1] + h[2]) * 2; if (tam > MOTOVB) return;
    if (mvQuer != j) { if (mvE == 1) return; mvQuer = j; mvPos = 0; mvE = 0; mvAtual = -1; lac[4].n = lac[5].n = 0; }
    if (mvAtual == j || mvE == 1) return;
    if (mvE == 2) { mvE = 0; mvPos += 32768; if (mvPos >= (int)tam) { lac[4].d = (const s16 *)mvb; lac[5].d = lac[4].d + h[1]; lac[4].n = h[1]; lac[5].n = h[2]; mvAtual = j; return; } }
    { int n_ = tam - mvPos; pedePedaco("MOTOV.DAT", h[0] + mvPos, n_ > 32768 ? 32768 : (n_ + 63) & ~63, mvb + mvPos, &mvE); }
}
static int mistura(s16 *b, int n) {
    int k, i, teve = 0; for (k = 0; k < 9; k++) {
        float v0 = vz[k].vol, al = pausado ? 0 : vz[k].alvo * volEfeitos, v1 = v0 + (al - v0) * .35f; vz[k].vol = v1 < .002f ? 0 : v1; const s16 *d = lac[vz[k].l].d; int N = lac[vz[k].l].n; if (!d || N < 64 || (v0 <= 0 && v1 < .002f)) continue; teve = 1;
        u32 pos = vz[k].pos, fim = (u32)N << 12, passo_ = (u32)(vz[k].tom * (16000.0f * 4096 / saidaHz)); /* 16 kHz do motor na taxa de saida da hora */ int g = (int)(v0 * 4096), dg = (int)((v1 - v0) * 4096 * 64 / n); if (passo_ < 64) passo_ = 64; if (passo_ > 16384) passo_ = 16384; if (pos >= fim) pos = 0;
        for (i = 0; i < n; i++) { int p_ = pos >> 12, f = pos & 4095, q = p_ + 1 < N ? p_ + 1 : 0, s = ((d[p_] * (4096 - f) + d[q] * f) >> 12) * (g + ((dg * i) >> 6)) >> 12, a = b[i * 2] + s, c = b[i * 2 + 1] + s; b[i * 2] = a > 32767 ? 32767 : a < -32768 ? -32768 : a; b[i * 2 + 1] = c > 32767 ? 32767 : c < -32768 ? -32768 : c; pos += passo_; while (pos >= fim) pos -= fim; }
        vz[k].pos = pos;
    }
    return teve;
}
static void motorVoz(int k, float rpm, float acel, float vol, float moto) { vz[k].tom = (.62f + rpm * 1.05f) * moto; vz[k].alvo = vol * (1 - rpm * .75f) * (.45f + .3f * acel); vz[k + 1].tom = (.50f + rpm * .85f) * moto; vz[k + 1].alvo = vol * rpm * (.3f + .5f * acel); }
/* rotacao de 0 a 1 pela velocidade, com cinco marchas */
static float rotacao(float v) { float u = fabsf(v) / 26 * 5; int g; if (u > 4.99f) u = 4.99f; g = (int)u; return g ? .42f + .58f * (u - g) : .16f + .84f * u; }
float carroTom(int i);
/* tipo 0 a pe, 1 carro, 2 + tipo do VEIC.DAT = moto ou barco */
static const s8 MOTORDE[8] = {1, 2, 0, 1, 3, 4, 5, 6}; /* tipo do VEIC.DAT -> jogo do MOTOV.DAT */
void somVeiculo(int tipo, float v, float acel, float pneu, int buzina) {
    static float rs; float q; if (!tipo) { vz[0].alvo = vz[1].alvo = vz[2].alvo = vz[3].alvo = 0; return; }
    q = rotacao(v); if (tipo > 1) { motorVeic(MOTORDE[tipo - 2]); q = q * .8f + acel * .2f; if (tipo - 2 == 6) q = .1f + fabsf(v) / 20 * .7f + acel * .2f; } rs += (q - rs) * .22f; if (rs > 1) rs = 1; /* a rotacao sobe e desce, sem pular na troca de marcha */
    if (tipo > 1 && mvAtual == MOTORDE[tipo - 2]) { vz[0].l = 4; vz[1].l = 5; motorVoz(0, rs, acel, .8f, 1); } else { vz[0].l = 0; vz[1].l = 1; motorVoz(0, tipo > 1 ? rs : rotacao(v), acel, .55f, tipo > 1 ? 1.55f : carroTom(dirigindo)); }
    vz[2].tom = 1; vz[2].alvo = pneu > 1 ? .5f : pneu * .5f; vz[3].tom = tipo > 1 ? 1.2f : 1; vz[3].alvo = buzina ? .55f : 0; }
/* motoqueiro do transito (tipo do VEIC.DAT, distancia, velocidade) ou helicoptero: giro do rotor 0 a 1 e forca do motor 0 a 1 */
void somMoto(int tipo, float d, float v, int nossa) { float f = 1 - d / 38; if (tipo < 0 || f <= 0 || pausado) { vz[6].alvo = vz[7].alvo = 0; return; } if (!nossa) motorVeic(MOTORDE[tipo]); if (mvAtual < 0 || mvAtual > 4) { vz[6].alvo = vz[7].alvo = 0; return; } motorVoz(6, rotacao(v) * .8f, .5f, .6f * f * f, 1); }
void somHeli(float giro, float forca, float d) { float f = 1 - d / 60; if (giro <= .01f || f <= 0) { vz[6].alvo = vz[7].alvo = 0; return; } motorVeic(6); if (mvAtual != 6) { vz[6].alvo = vz[7].alvo = 0; return; } f *= f; vz[6].tom = .35f + .65f * giro + .12f * forca; vz[6].alvo = giro * (.5f + .25f * forca) * f; vz[7].tom = .5f + .5f * giro + .25f * forca; vz[7].alvo = giro * (.3f + .2f * forca) * f; }
int somTesteVoz(int k, float *vol, float *tom) { *vol = vz[k].vol; *tom = vz[k].tom; return mvAtual; } /* teste */
/* r83: a buzina de quem o jogador esta prendendo, com a distancia e o tom do carro; soa uma por vez, os carros revezam */
static void somBuzina(void) { float carroBuzina(int, float *), t = 1, x, z, a, b, d, f; int carrosN(void), i; void carroEstado(int, float *, float *, float *, float *); vz[8].alvo = 0; if (interior) return; for (i = 0; i < carrosN(); i++) if (carroBuzina(i, &t) > 0) { carroEstado(i, &x, &z, &a, &b); d = sqrtf((x - px) * (x - px) + (z - pz) * (z - pz)); f = 1 - d / 45; if (f <= 0) continue; vz[8].tom = t; vz[8].alvo = .42f * f * sqrtf(f); return; } }
static void somTransito(void) { int carrosN(void), carroOcupado(int), i, m = -1; void carroEstado(int, float *, float *, float *, float *); float md = 30 * 30, x, z, a, b, v = 0; for (i = 0; i < carrosN(); i++) { if (i == dirigindo || !carroOcupado(i)) continue; carroEstado(i, &x, &z, &a, &b); float d = (x - px) * (x - px) + (z - pz) * (z - pz); if (d < md) { md = d; m = i; v = sqrtf(a * a + b * b); } } if (m < 0 || interior) { vz[4].alvo = vz[5].alvo = 0; return; } float f = 1 - sqrtf(md) / 30; motorVoz(4, rotacao(v), .4f, .32f * f * f, .94f * carroTom(m)); }
/* ---- falas da copia do jogador (FALAS.DAT): 19 vozes x 12 situacoes, lidas do disco na hora, uma por vez */
static struct { u32 np, ns, nc; u16 (*g)[2]; u32 (*c)[2]; u8 *usada; } F_; static u8 fbuf[36864] __attribute__((aligned(64))); static u32 fTam; static float abafa = 1; int trajetoAtivo(void); /* abafa: o radio sob a conversa do carro */
static volatile int fv[2]; static int fEst, fPrio, fVol, fClipe; static audsrv_adpcm_t fAm; static float fResta; int falasDadas;
static void falasInicia(void) { static u8 *d; u32 cab[2] __attribute__((aligned(16))), n; if (!lePedaco("FALAS.DAT", 0, 8, cab)) return; n = 8 + cab[0] * cab[1] * 4 + 4; { int leParte(const char *, u32, u32, u8 *); d = memalign(64, 40960); if (!d || !leParte("FALAS.DAT", 0, 40960, d)) return; } /* indice de ate 40 KB (com as vozes russas passou de 16 KB) */ F_.np = cab[0]; F_.ns = cab[1]; F_.g = (void *)(d + 8); F_.nc = *(u32 *)(d + n - 4); F_.c = (void *)(d + n); F_.usada = calloc(F_.nc + 1, 1); }
/* quem: 0-7 pedestres, 8 burger, 9 cluckin, 10 vendedor, 11 enfermeira, 12 medico, 13 garconete, 14 policial, 15 Niko, 16 taxista, 17 Roman, 18 Jacob.
   sit: 0 oi, 1 tchau, 2 servico, 3 esbarrao, 4 briga, 5 medo, 6 susto, 7 conversa, 8 carro, 9 dor, 10 policia, 11 roubo. Devolve 1 se vai falar */
int falasQuem[80]; /* teste: falas por voz */
int fala(int quem, int sit, float dist, int prio) {
    if (!ligado || !F_.np || sit >= (int)F_.ns || quem < 0 || quem >= (int)F_.np || dist > 32 || pausado) return 0;
    if (trajetoAtivo() && prio < 3) return 0; /* a conversa do carro nao e cortada por conversa de rua */
    if (fEst || (fResta > 0 && prio <= fPrio)) return 0;
    const u16 *g = F_.g[quem * F_.ns + sit]; int n = g[1], k, i, livres = 0; if (!n) return 0;
    for (i = 0; i < n; i++) livres += !F_.usada[g[0] + i]; /* so repete depois de gastar todas */
    if (!livres) { for (i = 0; i < n; i++) F_.usada[g[0] + i] = n > 1 && g[0] + i == fClipe; livres = n > 1 ? n - 1 : 1; if (n == 1) F_.usada[g[0]] = 0; }
    k = (ciclos() >> 6) % livres; for (i = 0; i < n; i++) if (!F_.usada[g[0] + i] && k-- == 0) break; if (i >= n) return 0;
    fClipe = g[0] + i; F_.usada[fClipe] = 1; u32 off = F_.c[fClipe][0], tam = F_.c[fClipe][1]; if (tam > sizeof fbuf) tam = sizeof fbuf; u32 a = tam > 16384 ? 16384 : tam;
    fv[0] = fv[1] = 0; if (!pedePedaco("FALAS.DAT", off, a, fbuf, &fv[0])) return 0; if (tam > a) { if (!pedePedaco("FALAS.DAT", off + a, tam - a, fbuf + a, &fv[1])) fv[1] = 2; } else fv[1] = 2;
    fTam = tam; fEst = 1; fPrio = prio; dist = 1 - dist / 34; fVol = (int)(20 + 108 * dist * dist); falasDadas++; if (quem < 80) falasQuem[quem]++; return 1;
}
/* uma frase das conversas do carro (car_talk.c): vem do CONVERSA.DAT pelo mesmo caminho */
const char *falaArq = "CONVERSA.DAT"; /* a mission has its own recordings */
int falaConversa(u32 off, u32 tam) {
    if (!ligado || fEst || fResta > 0 || pausado) return 0; if (tam > sizeof fbuf) tam = sizeof fbuf; u32 a = tam > 16384 ? 16384 : tam; fv[0] = fv[1] = 0;
    if (!pedePedaco(falaArq, off, a, fbuf, &fv[0])) return 0; if (tam > a) { if (!pedePedaco(falaArq, off + a, tam - a, fbuf + a, &fv[1])) fv[1] = 2; } else fv[1] = 2;
    fTam = tam; fEst = 1; fPrio = 2; fVol = 127; falasDadas++; return 1;
}
void falaCorta(void) { if (fEst || fResta > 0) { pede_(0, 18, 0, 0, 0); if (fEst == 1) fEst = 0; fResta = 0; } } /* corta a fala no meio (o grito acaba quando o corpo bate) */
int falando(void) { return fEst || fResta > 0; }
static volatile int fFoi; /* a thread terminou de enviar a fala: 1 tocando, -1 nao deu */
static void falasAnda(float dt) {
    if (fEst == 3 && fFoi) { fResta = fFoi > 0 ? ((u32 *)fbuf)[3] / (((u32 *)fbuf)[2] * 48000.0f / 4096 + 1) + .25f : 0; fFoi = 0; fEst = 0; }
    if (fResta > 0) fResta -= dt;
    { float q_ = trajetoAtivo() ? .3f : 1; abafa += (q_ - abafa) * (1 - expf(-(q_ < abafa ? 5 : 1.5f) * dt)); }
    if (fEst == 1 && (!fv[0] || !fv[1])) fEst = 0; /* a leitura falhou: esta fala nao sai */
    if (fEst != 1 || fv[0] != 2 || fv[1] != 2) return;
    if (pede_(2, 0, 0, (int)(fVol * volEfeitos > 127 ? 127 : fVol * volEfeitos), 0)) { fEst = 3; }
}
static void falaEnvia(int vol) { /* na thread do som */
    static int tem; u32 tam = fTam;
    if (tem) audsrv_free_adpcm(&fAm); tem = somCarrega(&fAm, fbuf, tam) == 0; if (tem) { audsrv_ch_play_adpcm(18, &fAm); audsrv_adpcm_set_volume_and_pan(18, vol, 0); }
    fFoi = tem ? 1 : -1;
}
/* parar o audsrv deixava a fila cheia e a radio nao voltava: agora a sobra da fila recebe silencio */
static void silencio(void) { static s16 z[1024] __attribute__((aligned(64))); static int sujo; int v = 0; if (toca_ && !pausado && gasto != posto_) return; 
    { static int fila, igual; int f = audsrv_queued(); igual = f == fila ? igual + 1 : 0; fila = f; if (igual > 4) igual = 5; /* o audsrv so comeca a tocar no primeiro envio, e parado ja diz ter 9400 bytes na fila: sem este empurrao, motor de moto e de carro sem radio nunca soava */
      if (igual == 5 && audsrv_available() >= (int)sizeof z) { memset(z, 0, sizeof z); sujo = mistura(z, 512); audsrv_play_audio((const char *)z, sizeof z); igual = 0; } }
    while (audsrv_available() >= (int)sizeof z && audsrv_queued() < 8192 && v++ < 4) { if (sujo) memset(z, 0, sizeof z); sujo = mistura(z, 512); audsrv_play_audio((const char *)z, sizeof z); } }
static volatile int canalTrov = -1; /* canal do ultimo trovao, enquanto ninguem mais usou */
static void threadSom(void *a) { (void)a; for (;;) { WaitSema(sinal); while (PollSema(sinal) >= 0); marcaSom = 1; WaitSema(trava); marcaSom = 2; if (toca_ && (!pausado || tocando == PAUSA_R)) musica(); marcaSom = 3; silencio(); marcaSom = 4; while (cq0 != cq1) { int q = cq0, c = cq[q].canal, v = cq[q].vol; if (cq[q].op == 2) falaEnvia(v); else { if (cq[q].op) { int h = audsrv_ch_play_adpcm(c, &am[cq[q].i]); if (c < 0) c = h; if (!strncmp(nomes[cq[q].i], "trovao", 6)) canalTrov = h; else if (h == canalTrov) canalTrov = -1; } if (c >= 0 && v >= 0) audsrv_adpcm_set_volume_and_pan(c, v, cq[q].pan); } cq0 = (q + 1) & 63; } SignalSema(trava); marcaSom = 0; } }
static int noVblank(int c) { (void)c; iSignalSema(sinal); ExitHandler(); return 0; }
static void threadInicia(void) {
    ee_sema_t s = {0}; ee_thread_t t = {0}; s.max_count = 1; s.init_count = 1; trava = CreateSema(&s); s.max_count = 4; s.init_count = 0; sinal = CreateSema(&s);
    ChangeThreadPriority(GetThreadId(), 64);
    t.func = (void *)threadSom; t.stack = pilhaSom; t.stack_size = sizeof pilhaSom; t.gp_reg = &_gp; t.initial_priority = 32; StartThread(CreateThread(&t), 0);
    AddIntcHandler(INTC_VBLANK_S, noVblank, 0); EnableIntc(INTC_VBLANK_S);
}
static void banco(u8 *d) {
    u32 i, q; if (!d) return;
    q = *(u32 *)d;
    for (i = 0; i < q && n < NSOM; i++) {
        u8 *e = d + 4 + 24 * i; u32 off, tam; memcpy(nomes[n], e, 16); memcpy(&off, e + 16, 4); memcpy(&tam, e + 20, 4);
        void *b = memalign(64, tam); memcpy(b, d + off, tam); if (somCarrega(&am[n], b, tam) && musicaEstado > 0) musicaEstado = 2; 
        free(b); n++;
    }
    free(d);
}
static u8 *bancos_[2], cabRadio[1024] __attribute__((aligned(16)));
void somPrepara(void) { if (!modulo) return; bancos_[0] = leTudo("SOM.DAT"); bancos_[1] = leTudo("SOM2.DAT"); if (!lePedaco("RADIO.DAT", 0, sizeof cabRadio, cabRadio)) *(u32 *)cabRadio = 0; if (!lePedaco("PAUSA.DAT", 0, 8, pausaCab)) pausaCab[0] = 0; if (!lePedaco("MASSIVEB.DAT", 0, 8, barCab)) barCab[0] = 0; if (!lePedaco("SHOW.DAT", 0, 76, showCabs[0])) showCabs[0][0] = 0; if (!lePedaco("STANDUP.DAT", 0, 60, showCabs[1])) showCabs[1][0] = 0; if (!lePedaco("MANSAOS.DAT", 0, 60, showCabs[2])) showCabs[2][0] = 0; if (!lePedaco("CENASS.DAT", 0, 512, showCabs[3])) showCabs[3][0] = 0; }
void somInicia(void) {
    int i;
    if (!modulo) return;
    if (musicaEstado == 1) {
        for (i = 85; i >= 0; i -= 5) { u32 t0 = ciclos(); audsrv_adpcm_set_volume_and_pan(21, i, 0); while (ciclos() - t0 < 294912000u / 16); }
    }
    audsrv_adpcm_init();
    etapa("sound banks"); banco(bancos_[0]); banco(bancos_[1]); if (!n) return;
    if (canalLoading >= 0 && (i = acha("menu_mexe")) >= 0) { audsrv_ch_play_adpcm(21, &am[i]); audsrv_adpcm_set_volume_and_pan(21, 0, 0); }
    { const u8 *cab = cabRadio; nradio = *(u32 *)cab; if (nradio > NRADIO) nradio = NRADIO; memcpy(radios, cab + 4, nradio * 32); } strcpy(radios[PAUSA_R].nome, "PAUSA"); radios[PAUSA_R].ini = 0; radios[PAUSA_R].n = pausaCab[0]; strcpy(radios[BAR_R].nome, "MASSIVE B"); radios[BAR_R].ini = 0; radios[BAR_R].n = barCab[0];
    audsrv_fmt_t f; f.freq = 44100; /* as faixas de radio do jogo sao 44,1 kHz (cabecalho do stream): a 32 kHz tocavam em camera lenta */ f.bits = 16; f.channels = 2; audsrv_set_format(&f); audsrv_set_volume(MAX_VOLUME);
    if ((i = acha("pausa")) >= 0) { canalPausa = audsrv_ch_play_adpcm(19, &am[i]) >= 0 ? 19 : -1; if (canalPausa >= 0) audsrv_adpcm_set_volume_and_pan(19, 0, 0); }
    if ((i = acha("sirene")) >= 0) { canalSirene = audsrv_ch_play_adpcm(20, &am[i]) >= 0 ? 20 : -1; if (canalSirene >= 0) audsrv_adpcm_set_volume_and_pan(20, 0, 0); }
    falasInicia(); motorInicia(); threadInicia(); ligado = 1;
    i = acha("cidade"); if (i >= 0) canalCidade = audsrv_ch_play_adpcm(22, &am[i]) >= 0 ? 22 : -1;
    i = acha("chuva"); if (i >= 0) canalChuva = audsrv_ch_play_adpcm(23, &am[i]) >= 0 ? 23 : -1;
}
/* r87: as estacoes estao no ar o tempo todo, como no jogo: cada uma segue a programacao enquanto o Niko esta fora do carro ou ouvindo outra. noAr_ conta os segundos de jogo (a pausa para tudo);
   radioAr[r] e a hora em que a estacao r foi ouvida pela ultima vez. ganhoR e o volume de agora, sempre em rampa: entrar, sair, trocar e morrer nao cortam o som em seco */
static float noAr_, radioAr[NRADIO], ganhoR = 0, alvoR = 1; static int foraCar = -1, carroDoRadio = -1; static float foraT; static volatile int abafado; extern int vida; int *carroEstacao(int i), carroToca(int i, float *x, float *z);
static int radioPos[NRADIO], radioBase; /* onde cada estacao parou (pedaco + 1; 0 = nunca tocou): pausar, trocar de estacao ou sair do carro e voltar continua na mesma musica */
static int tocandoEm(void) { return radios[tocando].n ? (radioBase + (int)gasto) % radios[tocando].n : 0; } /* o pedaco que se ouve agora; 'pedaco' e o que vem do disco, segundos a frente */
/* radio de fundo das salas: L.C. Hardcore na sede dos Lost, Vladivostok FM no Perestroika (a apresentacao tem a musica dela) */
int salaMuda; /* bancada */
static int salaRadio(void) { if (salaMuda) return -1; int salaDentro(void); extern int interior; int s = interior ? salaDentro() : -1, r = s == 28 ? 10 : s == 9 ? 2 : s == 30 ? 18 : s == 31 ? 7 : -1; return r >= 0 && r < nradio && radios[r].n ? r : -1; }
static void sintoniza(int r) {
    tocando = r; if (r >= 0) querHz = r == PAUSA_R ? (int)pausaCab[1] : r == BAR_R ? (int)barCab[1] : r == SHOW_R ? (int)showCab[1] : *(u16 *)(radios[r].nome + 22) ? *(u16 *)(radios[r].nome + 22) * 10 : strncmp(radios[r].nome, "LIBERTY ROCK", 12) ? 32000 : 44100; sintonia++; pos = 0; posto_ = gasto = 0; pred[0] = pred[1] = passo[0] = passo[1] = 0;
    if (r == SHOW_R) { radios[r].ini = showCab[3 + showF * 2]; radios[r].n = showCab[4 + showF * 2]; pedaco = showBase = showPed % (radios[r].n ? radios[r].n : 1); }
    else if (r == PAUSA_R) pedaco = pausaPed % (radios[r].n ? radios[r].n : 1);
    else if (r == BAR_R) pedaco = barPed % (radios[r].n ? radios[r].n : 1); /* a musica da pausa continua de onde parou */
    else if (r >= 0 && radios[r].n) pedaco = radioPos[r] ? (radioPos[r] - 1 + (r < NRADIO ? (int)((noAr_ - radioAr[r]) * querHz / 4096) : 0)) % radios[r].n : ((ciclos() >> 8) + quadroN * 7) % radios[r].n;
    radioBase = pedaco;
}
float showSomTempo(void) { if (tocando != SHOW_R || !gasto) return -1; return (showBase + gasto + pos / 2048.0f) * 4096 / (showCab[1] ? showCab[1] : 22050) - .09f; } /* onde a musica do show esta, para a cena acompanhar */
/* no quadro: uma leitura de 16 ou 48 KB por vez enquanto couber no anel */
static void abastece(void) {
    static volatile int vem; static int q_; static u32 dono; /* o pedido anda sozinho: quando chega, entra no anel se a estacao ainda for a mesma */
    if (vem == 1) return;
    if (vem == 2) { vem = 0; if (dono == sintonia) { pedaco = (pedaco + q_) % radios[tocando].n; posto_ += q_; } return; }
    int lote = posto_ - gasto < 8 ? 4 : 24; /* 16 KB para comecar logo; depois 96 KB por vez (era 48): cada ida e volta da radio tira ~0,2 s do disco, que e o que falta para o mapa */ if (NANEL - (int)(posto_ - gasto) < lote) return;
    u32 falta = radios[tocando].n - pedaco; int q = (int)falta < lote ? (int)falta : lote, ate = NANEL - posto_ % NANEL; if (q > ate) q = ate;
    q_ = q; dono = sintonia; pedePedaco(tocando == PAUSA_R ? "PAUSA.DAT" : tocando == BAR_R ? "MASSIVEB.DAT" : tocando == SHOW_R ? (showC == 3 ? "CENASS.DAT" : showC == 2 ? "MANSAOS.DAT" : showC ? "STANDUP.DAT" : "SHOW.DAT") : "RADIO.DAT", 2048 + (radios[tocando].ini + pedaco) * 4096, q * 4096, anel[posto_ % NANEL], &vem);
}
static void musica(void) {
    static const s16 T[89] = {7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767};
    static const s8 A[8] = {-1, -1, -1, -1, 2, 4, 6, 8}; static s16 pcm[1024]; int voltas = 0; static const float GANHO[4] = {.80f, .92f, .62f, .82f}; float volMusica_ = volMusica * (tocando < 0 ? .8f : tocando < 4 ? GANHO[tocando] : tocando == PAUSA_R ? .85f : tocando == BAR_R ? .55f : tocando == SHOW_R ? .9f : .8f); if (tocando >= 0 && tocando < nradio && dirigindo < 0 && motoMontada() < 0) volMusica_ *= interior ? .55f : 1; /* fundo da sala */ volMusica_ *= abafa; if (tocando >= 0 && tocando < nradio) volMusica_ *= ganhoR; { extern float cenaEscuro; if (tocando == SHOW_R && cenaEscuro > 0) volMusica_ *= 1 - cenaEscuro; } /* a cena some e volta com o som junto */ /* estacoes gravadas no talo: sobra folga para motor e efeitos, sem estourar */
    while (audsrv_available() >= (int)sizeof pcm && voltas++ < 12) {
        if (gasto == posto_) return;
        const u8 *lido = anel[gasto % NANEL]; int i, c, j, ini = pos;
        for (c = 0; c < 2; c++) {
            int p_ = pred[c], k_ = passo[c];
            for (i = 0; i < 256; i++) {
                int q_ = ini + i; const u8 *s_ = lido + c * 2048;
                if (q_ < 4) {
                    if (!q_) { p_ = (s16)(s_[0] | s_[1] << 8); k_ = s_[2]; if (k_ > 88) k_ = 88; }
                    pcm[i * 4 + c] = pcm[i * 4 + 2 + c] = (s16)(p_ * volMusica_); continue;
                }
                int b_ = s_[q_];
                for (j = 0; j < 2; j++, b_ >>= 4) {
                    int n_ = b_ & 15, st = T[k_], dlt = st >> 3;
                    if (n_ & 1) dlt += st >> 2;
                    if (n_ & 2) dlt += st >> 1;
                    if (n_ & 4) dlt += st;
                    p_ += n_ & 8 ? -dlt : dlt; if (p_ > 32767) p_ = 32767; if (p_ < -32768) p_ = -32768;
                    k_ += A[n_ & 7]; if (k_ < 0) k_ = 0; if (k_ > 88) k_ = 88;
                    pcm[i * 4 + j * 2 + c] = (s16)(p_ * volMusica_);
                }
            }
            pred[c] = p_; passo[c] = k_;
        }
        pos += 256; if (pos == 2048) { pos = 0; gasto++; if (tocando >= 0 && tocando < nradio) { radioPos[tocando] = tocandoEm() + 1; radioAr[tocando] = noAr_; } }
        if (querHz != saidaHz) { audsrv_fmt_t f_; f_.freq = querHz; f_.bits = 16; f_.channels = 2; audsrv_set_format(&f_); saidaHz = querHz; }
        if (radioMede) { int i_; for (i_ = 0; i_ < 1024; i_ += 3) { radioSoma += pcm[i_] * (float)pcm[i_]; radioAmostras++; } }
        if (abafado) { static int g0, g1; int i_; for (i_ = 0; i_ < 1024; i_ += 2) { g0 += (pcm[i_] - g0) * 3 >> 4; g1 += (pcm[i_ + 1] - g1) * 3 >> 4; pcm[i_] = g0; pcm[i_ + 1] = g1; } } /* de fora do carro: so o grave passa pela lataria */
        mistura(pcm, 512); audsrv_play_audio((const char *)pcm, sizeof pcm); radioBytes += sizeof pcm;
    }
}
int carroTipo(int i); static int noVeiculo(void) { return dirigindo >= 0 || motoMontada() >= 0; } /* carro ou moto: os dois tem radio */
static int viatura(void) { int carroPolicia(int); return dirigindo >= 0 && carroPolicia(dirigindo); } /* viatura nao tem radio de musica */
void somAnda(float dt, u16 novo) {
    static int q, dano_, portas; static float tAmb; int i;
    if (!ligado) return;
    q++; falasAnda(dt);
    { /* Niko reclama quando perde vida, seja qual for a causa */ static int vAnt = 100; static float t_; if (t_ > 0) t_ -= dt; if (vida < vAnt - 1 && vida > 0 && t_ <= 0 && fala(15, 9, 0, 3)) t_ = 1.3f; vAnt = vida; }
    somTransito(); somBuzina();
    if ((tAmb += dt) > .1f) {
        tAmb = 0; 
        if (canalSirene >= 0) { /* perto alterna rapido, longe sobe e desce */
            float pan = 0, v = pausado ? 0 : sireneForca(&pan); int s = v > .72f;
            if (v > 0 && s != qualSirene && acha("sirene2") >= 0) { qualSirene = s; pede_(1, 20, acha(s ? "sirene2" : "sirene"), -1, 0); }
            { static int va, pa; int v_ = (int)(v * 62 * volEfeitos), p_ = (int)(pan * 70); if (v_ != va || p_ != pa) { va = v_; pa = p_; pede_(0, 20, 0, v_, p_); } }
        }
        if (canalCidade >= 0) pede_(0, canalCidade, 0, 0, 0); /* o "ambiente da cidade" era um trecho do maior stream de ambient_streams.rpf: uma melodia em laco que tocava ate dentro do apartamento. Fica mudo */
        { static float tTrov = 25; if (chuva > .6f && !pausado && !interior && (tTrov -= .1f) < 0) { static u32 s_ = 99; s_ = s_ * 1103515245u + 12345u; tTrov = 70 + (s_ >> 16 & 127); som("trovao", 38 + (s_ >> 8 & 31)); } } /* um trovao a cada 1 a 3 minutos de chuva */
        if (canalChuva >= 0) pede_(0, canalChuva, 0, pausado || interior ? 0 : (int)(chuva * 70 * volEfeitos), 0); /* r81: dentro de qualquer interior nao se ouve a chuva nem o trovao */ if (interior && canalTrov >= 0) { pede_(0, canalTrov, 0, 0, 0); canalTrov = -1; }
    }
    { float carroDanoDe(int i); i = dirigindo >= 0 ? (int)(carroDanoDe(dirigindo) * 40) : 0; } if (i > dano_ + 1 && dirigindo >= 0) fala_(6); /* o som da batida sai de onde ela foi */
    dano_ = i;
    i = carrosPortas(); if (i != portas) som("porta", 80);
    portas = i;
    if (aviso_ > 0) aviso_ -= dt;
    if (!pausado) noAr_ += dt;
    if (noVeiculo() && nradio && !pausado && !viatura() && vida > 0) {
        int d = novo & PAD_RIGHT ? 1 : novo & PAD_LEFT ? nradio : 0, c_ = dirigindo >= 0 ? dirigindo : 1000; int *e_ = carroEstacao(dirigindo);
        if (c_ != carroDoRadio) { /* entrou: cada carro esta na estacao em que foi deixado; carro que o Niko nunca ouviu tem a do dono, e quem desligou o radio continua sem ele */
            if (e_ && *e_) radio = *e_ - 1; else if (e_ && radio) { static u32 s_ = 77; s_ = s_ * 1103515245u + 12345u + ciclos(); if (c_ != foraCar) radio = 1 + (s_ >> 16) % nradio; }
            carroDoRadio = c_; if (tocando != radio - 1) ganhoR = 0; }
        if (d) { radio = (radio + d) % (nradio + 1); aviso_ = 3; COM_TRAVA(toca_ = 0); tocando = -1; ganhoR = 0; som("sintonia", 70); }
        if (e_) *e_ = radio + 1;
        if (radio && tocando != radio - 1) { COM_TRAVA(sintoniza(radio - 1); toca_ = radios[radio - 1].n > 0); aviso_ = 3; }
        foraCar = dirigindo; foraT = 0; abafado = 0; alvoR = 1; if (radio && toca_) abastece();
    } else if (tocando >= 0 && tocando < nradio && tocando != salaRadio()) { /* desceu, morreu ou foi preso */
        float x_, z_, l_; alvoR = 0; if (!pausado) foraT += dt;
        if (vida > 0 && !noVeiculo() && !interior && foraT < 40 && foraCar >= 0 && carroToca(foraCar, &x_, &z_)) { l_ = sqrtf((x_ - px) * (x_ - px) + (z_ - pz) * (z_ - pz)); alvoR = l_ < 3 ? .55f : l_ < 26 ? .55f * (26 - l_) / 23 * 3 / l_ + .06f * (26 - l_) / 23 : 0; abafado = 1; }
        if (alvoR > 0) abastece(); if (alvoR <= 0 && ganhoR < .02f) { tocando = -1; COM_TRAVA(toca_ = 0); foraCar = -1; abafado = 0; }
    } else if (tocando < 0 || tocando >= nradio || tocando == salaRadio()) { abafado = 0; alvoR = 1; if (tocando >= 0) ganhoR = 1; }
    if (!noVeiculo()) carroDoRadio = -1;
    { float v_ = (vida <= 0 ? .7f : alvoR > ganhoR ? 2.2f : 1.6f) * dt; ganhoR += alvoR > ganhoR + v_ ? v_ : alvoR < ganhoR - v_ ? -v_ : alvoR - ganhoR; }
}
/* chamada em todo quadro, tambem com o jogo pausado: musica propria do menu entra e sai aos poucos */
void somPausa(float dt) {
    static float v; static int posto; float alvo = pausado ? 1 : 0;
    if (ligado && pausaCab[0]) { /* pausa: a faixa inteira do menu vem do disco pelo caminho das radios; ao voltar, o radio do carro se ressintoniza sozinho */
        int salaDentro(void); extern int interior; extern int cenaN; if ((interior || cenaN) && tocando != SHOW_R) showC = cenaN ? 3 : salaDentro() == 23 ? 1 : salaDentro() == 3 ? 2 : 0; int quer_ = pausado ? PAUSA_R : barCab[0] && interior && salaDentro() == 20 ? BAR_R : showCab[0] && (cenaN || (interior && (salaDentro() == 9 || salaDentro() == 23 || salaDentro() == 3))) && showFaixa() >= 0 ? SHOW_R : salaRadio(); /* na pausa, a musica do menu; no bar jamaicano, a Massive B */
        if (quer_ == SHOW_R && showF != showFaixa()) { showF = showFaixa(); showPed = 0; if (tocando == SHOW_R) tocando = -1; } else if (!pausado && showFaixa() < 0) showF = -1;
        if (tocando == SHOW_R && quer_ != SHOW_R) showPed = showBase + gasto;
        if (quer_ >= 0 && tocando != quer_) { if (tocando == PAUSA_R) pausaPed = tocandoEm(); else if (tocando == BAR_R) barPed = tocandoEm(); if (quer_ == PAUSA_R) pausaPed = 0; /* cada Start recomeca a musica da pausa */ COM_TRAVA(sintoniza(quer_); toca_ = 1); }
        else if (quer_ < 0 && (tocando == PAUSA_R || tocando == BAR_R || tocando == SHOW_R)) { if (tocando == PAUSA_R) pausaPed = tocandoEm(); else if (tocando == BAR_R) barPed = tocandoEm(); COM_TRAVA(toca_ = 0); tocando = -1; }
        if (quer_ >= 0 && toca_ && tocando == quer_) abastece();
        if (canalPausa >= 0 && v > 0) { v = 0; pede_(0, canalPausa, 0, 0, 0); }
        return; }
    if (!ligado || canalPausa < 0 || (v == alvo && posto == (int)(volMusica * 100))) return;
    v += alvo > v ? dt * 1.5f : -dt * 4; if (v > 1) v = 1; if (v < 0) v = 0;
    posto = (int)(volMusica * 100);
    pede_(0, canalPausa, 0, (int)(v * 70 * volMusica), 0);
    if (pausado) { if (canalCidade >= 0) pede_(0, canalCidade, 0, 0, 0); if (canalChuva >= 0) pede_(0, canalChuva, 0, 0, 0); if (canalSirene >= 0) pede_(0, canalSirene, 0, 0, 0); }
}
void somHud(void) {
    if (!noVeiculo() || aviso_ <= 0 || !nradio || viatura()) return;
    const char *s = radio ? radios[radio - 1].nome : "RADIO OFF";
    int hudLogo(int); if (radio && fonteOk && hudLogo(radio - 1)) { sprite(4, LARG / 2 - 75 * telaX * LARG / 512, 16, 150 * telaX * LARG / 512, 75, 0, 0, 128, 64, 0x80808080); return; }
    if (radio && aviso_ > 2.3f) return; /* o logo esta chegando do disco */
    texto(LARG / 2 - larguraTexto(s) / 2, 56, s);
}
void radioPoe(int r) { radio = r; aviso_ = 3; } /* bancada */
const char *somEstacao(int *hz) { *hz = saidaHz; return tocando < 0 ? "-" : tocando == SHOW_R ? "SHOW" : radios[tocando].nome; } /* bancada */
int radioMuda(void) { return radio == 0; }
void radioDado(float *o) { o[0] = tocando; o[1] = ganhoR; o[2] = tocando >= 0 && tocando < nradio ? radioPos[tocando] : -1; o[3] = noAr_; o[4] = abafado; o[5] = radio; } /* bancada */
float radioAbafa(void) { return abafa; }
unsigned radioFila(void) { return posto_ - gasto; }

/* teste: zera um canal de som (19 pausa, 21 loading, 22 cidade, 23 chuva, 20 sirene) */
void somCanalZera(int c) { if (ligado) pede_(0, c, 0, 0, 0); }
int somChuvaVol(int *trov) { *trov = canalTrov; return pausado || interior ? 0 : (int)(chuva * 70 * volEfeitos); } /* teste */
int radioOnde(int *est) { *est = tocando; return tocando >= 0 ? tocandoEm() : -1; } /* teste: pedaco que se ouve agora (4096 bytes) */

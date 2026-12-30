#include "engine.h"
/* Leitura da pasta (host:) ou do disco. Regras: nenhuma espera sem limite, e durante o jogo nada bloqueia o quadro.
   Ha um leitor so: um pedido grande (mapa, por partes) e uma fila de pedidos pequenos (calcada, radio), que passam na frente. */
#define SETP 976000
#define SEG 294912000u
int discoTeste; /* bancada: ELF da pasta com os dados da ISO montada */
int doDisco = 0, fdm[4] = {-1, -1, -1, -1}; u32 lsnM; static u32 lsnC[2]; static int fdc[2] = {-1, -1}; /* COLIS.DAT e EXTRA.DAT */ static sceCdRMode modoCd = {0, SCECdSpinNom, SCECdSecS2048, 0};
u32 bytesLidos; int errosDisco; const char *lendoNome = "";
static struct { u8 *p; u32 setor, falta; int col, prim, seguro; } io; /* prim: a proxima fatia e a primeira do pedido (a que paga a busca) */
typedef struct { u32 setor; int ns, off, n; u8 *dest; volatile int *estado; u32 t; int feito, tent, som; } Pequeno;
/* falhas de leitura (pendrive, HD ou lente ruim). O CDVDMAN do OPL le de 8 em 8 setores e so avisa do erro do ULTIMO pedaco: numa leitura
   maior, uma falha no meio volta como "certo", com dados velhos. Por isso: leituras pequenas vao em fatias de ate 8 setores (o erro sempre
   aparece), as grandes sao conferidas por soma (SOMA.DAT, indice do DADOS.PAK) e, depois de uma falha, tudo passa a 8 setores por um tempo.
   Um trecho que nao le nunca prende a fila: espera um pouco, tenta algumas vezes e segue. */
#define SEGURO 8
int vitPressa; /* a vitrine da loja de luxo esta incompleta e o jogador esta na porta */ int cuidado, discoErro, pressaIo; /* pressaIo: alguem espera um modelo agora */ u32 discoSetor; static int ioTent; static u32 ioEspT, ioEsp, filaEspT[2], filaEsp[2];
void ioCuidado(void) { cuidado = 400; } /* leituras certas ate voltar as fatias grandes */
static u32 lsnEm(void) { return (io.col ? lsnC[io.col - 1] : lsnM) + io.setor; }
u32 somaDe(const u8 *p, u32 n) { u32 a = 0x9E3779B9, b = 0, i, m = n >> 2; const u32 *q = (const u32 *)p; for (i = 0; i < m; i++) { a += q[i]; b += a; } for (i = m * 4; i < n; i++) { a += p[i]; b += a; } return a ^ (b << 7 | b >> 25); } /* p alinhado a 4 */
#ifdef FALHA /* teste: imita o OPL num pendrive ruim: 1 MB/s, erros avisados, erros escondidos no meio da leitura e um trecho que nunca le */
static u32 falhaS = 12345; int falhasEsc, falhasAv; static int falhaAv(u32 lsn, int n, u8 *d) { int k, e = 0; for (k = 0; k < n; k += 8) { int m = n - k < 8 ? n - k : 8; falhaS = falhaS * 1103515245 + 12345; e = (falhaS >> 16) % 1000 < 15 || (lsn + k < FALHA + 64 && lsn + k + m > FALHA); /* 1,5% dos pedacos de 16 KB falham; so o ultimo da leitura e avisado */ if (e) { if (k) memcpy(d + k * 2048, d + (k - 8) * 2048, m * 2048); else memset(d, 0x55, m * 2048); if (k + 8 < n) falhasEsc++; } } falhasAv += e; return e; }
#define FALHA_LENTO(dt, n) if ((dt) < (u32)(n) * 590000u + 1000000u) return 0;
#else
#ifdef PARTIDA
static int falhaAv(u32 lsn, int n, u8 *d) { int k; for (k = 0; k < n; k++) if (lsn + k >= PARTIDA) memset(d + k * 2048, (lsn + k) * 37 | 1, 2048); return 0; }
#else
#define falhaAv(l, n, d) 0
#endif
int falhasEsc, falhasAv; /* so contam no teste */
#define FALHA_LENTO(dt, n)
#endif
#define NFILA 16
static Pequeno fila[2][NFILA]; static int f0[2], f1[2]; /* 0: audio e falas, na frente; 1: calcada, atras do mapa */
static volatile int pausaIo; static int travaIo = -1, sinalIo = -1; /* leitor proprio: acorda no fim de cada leitura (callback do CDVD) e a cada vblank */ static u8 bounce[50 * 2048] __attribute__((aligned(64)));
static volatile int curso; static int cursoN; static u32 cursoT; /* 0 livre, 1 mapa, 2 pequeno, 3 calcada */
float ioMsKB, ioBusca = 100; /* r86: o aparelho medido durante o jogo (ms por KB seguido e ms por busca): DVD, pendrive no OPL, rede ou HD. O mapa ajusta os pedidos por eles */
static void mede(float ms, int ns, int prim) { float k = ms / (ns * 2); if (!prim) { if (ns >= 32) ioMsKB = ioMsKB > 0 ? ioMsKB + (k - ioMsKB) * (k < ioMsKB ? .2f : .05f) : k; } else if (ioMsKB > 0) { float b = ms - ioMsKB * ns * 2; if (b < 0) b = 0; if (b > 400) b = 400; ioBusca += (b - ioBusca) * .08f; } } /* a demora de quem so foi olhar tarde entra na conta: por isso o valor baixo pesa mais */
static int fatia = 64; int carregaRapido; /* setores por pedido: adapta ao aparelho para cada um durar uns 40 ms */
/* calcada (minimapa, pedestres): rapido, espera ate 3 s atras do mapa; quando sai uma, saem todas juntas (uma ida e volta do disco so) */ static int drena; extern float velFoco;
static int servico(void); static u8 pilhaCb[4096] __attribute__((aligned(16))); static void ioAcordaJa(void); static int leSetores_(u32 lsn, int ns, u8 *d);
static u32 cursoS; static u8 *cursoD;
static int lancou(int ok, int tipo, int n, u32 lsn_, u8 *d_) { if (!ok) return 0; cursoS = lsn_; cursoD = d_; curso = tipo; cursoN = n; cursoT = ciclos(); PF(pf.seqL = pf.fimSeq); return 1; }
/* um passo do leitor; devolve 1 se algo terminou */
static int ioServico(void) {
    if (!doDisco) return 0;
    if (curso) {
        u32 dt = ciclos() - cursoT;
        PF(if (pf.lento && dt < cursoN * 590000u + 3540000u) return 0); /* imita 1 MB/s e 12 ms por pedido, pelo mesmo caminho do console */
        FALHA_LENTO(dt, cursoN)
        if (sceCdSync(1)) { if (dt > SEG * 12u) { etapa("disk read timeout, retrying"); sceCdBreak(); errosDisco++; ioCuidado(); curso = 0; } return 0; }
        int ge_ = sceCdGetError(), erro = ge_ != SCECdErNO || falhaAv(cursoS, cursoN, (u8 *)((u32)cursoD | 0x20000000)), t = curso; curso = 0;
        if (erro) { /* espera um pouco (cada vez mais) e repete em fatias pequenas; depois de 8 vezes larga so este pedido */
            errosDisco++; pulso++; discoErro = ge_; discoSetor = cursoS; ioCuidado();
            if (t == 1) { ioEspT = ciclos(); ioEsp = SEG / 100 * ++ioTent; if (ioTent > (io.seguro ? 4 : 6)) { ioTent = 0; ioEsp = 0; io.falta = 0; return 1; } /* incompleto: a soma acusa em quem pediu */ }
            else { int q_ = t == 3; Pequeno *r = &fila[q_][f0[q_]]; filaEspT[q_] = ciclos(); filaEsp[q_] = SEG / 100 * ++r->tent; if (r->tent > 8) { r->feito = 0; *r->estado = 0; f0[q_] = (f0[q_] + 1) % NFILA; filaEsp[q_] = 0; return 1; } }
            return 0;
        }
        pulso++; bytesLidos += cursoN * 2048; PF(u32 re_ = pf.fimSeq != pf.seqL ? pf.fimReal - cursoT : dt; if (pf.lento && re_ < cursoN * 590000u + 3540000u) re_ = cursoN * 590000u + 3540000u; if (re_ > dt) re_ = dt; pf.voo += dt; pf.real += re_; pf.nl++; pf.bl += cursoN * 2048);
        if (t == 1) { ioTent = 0;
            PF(if (io.prim) { pf.tPrim += dt; pf.nsPrim += cursoN; pf.nPrim++; } else { pf.tCont += dt; pf.nsCont += cursoN; }); mede(dt / 294912.0f, cursoN, io.prim); io.prim = 0;
            io.p += cursoN * 2048; io.setor += cursoN; io.falta -= cursoN;
            float ms = dt / 294912.0f / cursoN; int q = ms > .01f ? (int)(40 / ms) : 64; if (q < 64) q = 64; if (q > 128) q = 128; if (!io.seguro) fatia += (q - fatia) / 4; /* nunca menos de 128 KB: a demora da busca entrava na conta, a fatia encolhia ate 16 KB e cada uma pagava outra busca (caia a 0,2 MB/s) */
        } else { int q_ = t == 3; Pequeno *r = &fila[q_][f0[q_]]; r->tent = 0; if ((r->feito += cursoN) < r->ns) return 1; memcpy(r->dest, bounce + r->off, r->n); r->feito = 0; *r->estado = 2; f0[q_] = (f0[q_] + 1) % NFILA; }
        return 1;
    }
    if (pausaIo) return 0;
    if (f0[1] == f1[1]) drena = 0;
    { int q; for (q = 0; q < 2; q++) if (filaEsp[q] && ciclos() - filaEspT[q] > filaEsp[q]) filaEsp[q] = 0; if (ioEsp && ciclos() - ioEspT > ioEsp) ioEsp = 0; } /* quem falhou espera; os outros passam */
#define LE_PEQ(q, tipo) do { Pequeno *r = &fila[q][f0[q]]; int m_ = r->ns - r->feito; if (m_ > SEGURO && !r->som) m_ = SEGURO; /* musica vai inteira: um erro escondido e so um estalo */ lancou(sceCdRead(r->setor + r->feito, m_, bounce + r->feito * 2048, &modoCd), tipo, m_, r->setor + r->feito, bounce + r->feito * 2048); } while (0)
    if (f0[0] != f1[0] && !filaEsp[0] && !fila[1][f0[1]].feito && (!fila[0][f0[0]].som || !io.falta || io.prim || ioEsp || ciclos() - fila[0][f0[0]].t > SEG)) LE_PEQ(0, 2); /* a musica (2 s ou mais guardados) espera o pedido do mapa terminar, em vez de cortar no meio e pagar duas buscas */
    else if (f0[1] != f1[1] && !filaEsp[1] && !fila[0][f0[0]].feito && (!io.falta || ioEsp || pressaIo || vitPressa || (drena && !io.falta) || fila[1][f0[1]].feito || ciclos() - fila[1][f0[1]].t > (velFoco > 12 ? SEG * 3 : SEG / 5 * 2))) { drena = 1; LE_PEQ(1, 3); }
    else if (io.falta && !ioEsp) { int m = io.seguro ? SEGURO : carregaRapido ? 64 : fatia; m = io.falta > (u32)m ? m : (int)io.falta; lancou(sceCdRead(lsnEm(), m, io.p, &modoCd), 1, m, lsnEm(), io.p); }
    return 0;
}
/* so nos testes pela pasta: host:lento.txt limita a leitura a 1 MB/s, mais 12 ms por pedido, como um pendrive em USB 1.1 */
static int lento; static float cota;
static int temCota(int n) { static u32 ant; u32 a = ciclos(); float d = (a - ant) / 294912000.0f; ant = a; if (!lento) return 1; if (d > 1) d = 1; cota += d * 1000 * 1024; if (cota > 400000) cota = 400000; if (cota < n) return 0; cota -= n + 12000; return 1; }
void ioPedeCol(int arq, u32 setor, u32 tam, u8 *p) { PF(pf.tPede = ciclos()); if (travaIo >= 0) WaitSema(travaIo); io.col = 1 + arq; io.p = p; io.setor = setor; io.falta = (tam + 2047) / 2048; io.prim = 1; io.seguro = 0; ioTent = 0; ioEsp = 0; PF(pf.nPed++; pf.bPed += io.falta * 2); if (travaIo >= 0) SignalSema(travaIo); ioAcordaJa(); }
void ioPede(u32 setor, u32 tam, u8 *p) { PF(pf.tPede = ciclos()); if (travaIo >= 0) WaitSema(travaIo); io.col = 0; io.p = p; io.setor = setor; io.falta = (tam + 2047) / 2048; io.prim = 1; io.seguro = 0; ioTent = 0; ioEsp = 0; PF(pf.nPed++; pf.bPed += io.falta * 2); if (travaIo >= 0) SignalSema(travaIo); ioAcordaJa(); }
void ioPedeSeguro(int extra, u32 setor, u32 tam, u8 *p) { if (extra) ioPedeCol(1, setor, tam, p); else ioPede(setor, tam, p); io.seguro = 1; } /* releitura do que veio errado: fatias de 8 setores */
int ioAnda(void) { /* 1 = o pedido do mapa terminou */
    if (!doDisco) { u32 n = io.falta > 48 ? 48 : io.falta, r = SETP - io.setor % SETP; if (!io.col && n > r) n = r; if (n && !temCota(n * 2048)) return 0; if (n) { int f = io.col ? fdc[io.col - 1] : fdm[io.setor / SETP & 3]; extern volatile int marcaEE; marcaEE = 30001; lseek(f, (io.col ? io.setor : io.setor % SETP) * 2048, SEEK_SET); read(f, io.p, n * 2048); marcaEE = 0; io.p += n * 2048; io.setor += n; io.falta -= n; bytesLidos += n * 2048; pulso++; } return !io.falta; }
    servico(); return !io.falta && curso != 1;
}
#ifdef AUTO
/* teste: quanto do tempo o leitor passou parado, no mapa e nos pequenos, e o que ha para ler */
static u32 usoT[4], usoA; void ioUso(void) { u32 a = ciclos(); usoT[curso & 3] += (a - usoA) >> 10; usoA = a; }
int ioTexto(char *s) { u32 t = usoT[0] + usoT[1] + usoT[2] + usoT[3] + 1; int n = sprintf(s, "livre%u mapa%u peq%u calc%u%% falta%u f%d,%d fatia%d esp%d", (unsigned)(usoT[0] * 100 / t), (unsigned)(usoT[1] * 100 / t), (unsigned)(usoT[2] * 100 / t), (unsigned)(usoT[3] * 100 / t), (unsigned)io.falta, (f1[0] - f0[0]) & 15, (f1[1] - f0[1]) & 15, fatia, ioEsp != 0); return n; }
void ioTextoZera(void) { usoT[0] = usoT[1] = usoT[2] = usoT[3] = 0; }
#else
#define ioUso()
#endif
int ioOcupado(void) { return curso || io.falta || f0[0] != f1[0] || f0[1] != f1[1]; }
/* todo acesso ao leitor passa pela trava: o leitor proprio e o laco do jogo chamam o mesmo servico */
u32 servT, servM; static int servico(void) { int r; u32 s_ = ciclos(); ioUso(); if (travaIo >= 0) WaitSema(travaIo); r = ioServico(); s_ = ciclos() - s_; servT += s_; if (s_ > servM) servM = s_; if (travaIo >= 0) SignalSema(travaIo); return r; }
void ioQuadro(void) { if (doDisco && ioOcupado()) servico(); }
static u8 pilhaIo[4096] __attribute__((aligned(16))); extern void *_gp;
static void leitor(void *a) { (void)a; for (;;) { WaitSema(sinalIo); servico(); } }
static void fimCd(int r) { (void)r; PF(pf.fimReal = ciclos(); pf.fimSeq++); if (sinalIo >= 0) SignalSema(sinalIo); }
static void ioAcordaJa(void) { if (sinalIo >= 0) SignalSema(sinalIo); }
void ioAcorda(void) { if (sinalIo >= 0) iSignalSema(sinalIo); } /* do vblank */
void leitorInicia(void) { if (!doDisco) return; return; /* desligado: duas threads no CDVD apagaram o boot; o disco e conferido nas esperas do quadro */
    ee_sema_t s = {0}; ee_thread_t t = {0}; ee_thread_status_t st; int eu = GetThreadId(); s.max_count = 1; s.init_count = 1; travaIo = CreateSema(&s); s.init_count = 0; sinalIo = CreateSema(&s);
    if (ReferThreadStatus(eu, &st) >= 0 && st.current_priority < 12) { etapa("io: prioridade"); ChangeThreadPriority(eu, 64); } /* o laco do jogo fica abaixo do leitor e do som */ etapa("io: thread");
    t.func = (void *)leitor; t.stack = pilhaIo; t.stack_size = sizeof pilhaIo; t.gp_reg = &_gp; t.initial_priority = 10; StartThread(CreateThread(&t), 0);
    (void)pilhaCb; (void)fimCd; etapa("boot"); /* o callback do CDVD travou o boot: o vblank acorda o leitor 60 vezes por segundo */
}
/* no disco, tudo menos o mapa fica dentro do DADOS.PAK */
static void esperaLivre(void) { while (curso) { servico(); carregando(); } }
u32 bloqT; const char *bloqN = ""; /* medidor: quanto o quadro ficou parado em leitura sem fila, e em que arquivo */
static int leSetores(u32 lsn, int ns, u8 *d) { /* com a tela de loading viva; tenta de novo, mas nao para sempre */
    int r_; u32 b_ = ciclos(); pausaIo++; esperaLivre(); r_ = leSetores_(lsn, ns, d); pausaIo--; bloqT += ciclos() - b_; bloqN = lendoNome; return r_;
}
static void pausa(u32 c) { u32 t = ciclos(); while (ciclos() - t < c) { carregando(); pulso++; } }
static int leSetores_(u32 lsn, int ns, u8 *d) {
    int feito = 0, falhas = 0;
    while (feito < ns) {
        int m = cuidado ? SEGURO : 64, n = ns - feito > m ? m : ns - feito, e; u32 t0 = ciclos(), limite = 0;
        while (!sceCdRead(lsn + feito, n, d + feito * 2048, &modoCd)) { carregando(); if (ciclos() - t0 > SEG) { t0 = ciclos(); if (++limite > 12) return 0; } }
        t0 = ciclos(); limite = 0;
        while (sceCdSync(1)) { carregando(); if (ciclos() - t0 > SEG) { t0 = ciclos(); if (++limite > 12) { etapa("disk read timeout, retrying"); sceCdBreak(); break; } } }
        if ((e = sceCdGetError()) != SCECdErNO || limite > 12 || falhaAv(lsn + feito, n, (u8 *)((u32)(d + feito * 2048) | 0x20000000))) { errosDisco++; discoErro = e; discoSetor = lsn + feito; ioCuidado(); if (++falhas > 20) return 0; pausa(SEG / 25 * (falhas > 10 ? 10 : falhas)); continue; }
        falhas = 0; if (cuidado) cuidado--; feito += n; bytesLidos += n * 2048; pulso++; carregando();
    }
    return 1;
}
/* um pedaco do mapa, em carregamento (conferencia da abertura) */
int leMapa(u32 setor, int ns, u8 *d) { if (!doDisco) { while (ns > 0) { int n = SETP - setor % SETP, f = fdm[setor / SETP & 3]; if (n > ns) n = ns; lseek(f, setor % SETP * 2048, SEEK_SET); if (read(f, d, n * 2048) <= 0) return 0; d += n * 2048; setor += n; ns -= n; } return 1; } return leSetores(lsnM + setor, ns, d); }
/* le e confere: na soma errada, le de novo em fatias de 8 setores (nelas o OPL avisa o erro) */
static int leConfere(u32 lsn, u32 tam, u8 *d, u32 soma) {
    int t; for (t = 0; t < 4; t++) { if (!leSetores(lsn, (tam + 2047) / 2048, d)) return 0; if (!soma || somaDe(d, tam) == soma) return 1; errosDisco++; discoErro = -1; discoSetor = lsn; ioCuidado(); }
    return 0;
}
static int procura(sceCdlFILE *f, const char *nome) { int t, r_ = 0; pausaIo++; esperaLivre(); for (t = 0; t < 8; t++) { if ((r_ = sceCdSearchFile(f, nome))) break; if (sceCdGetError() == SCECdErNO && t > 1) break; pausa(SEG / 10); } pausaIo--; return r_; } /* a busca le a pasta do disco: tambem pode falhar uma vez */
static u32 somaPak, somaIdx; /* soma do ultimo arquivo achado no indice; soma do MZ.IDX */
static int noPak(const char *nome, u32 *lsn, u32 *tam) {
    static u8 cab[14336] __attribute__((aligned(64))); static u32 base; /* indice de 7 setores: ate 511 arquivos */
    if (!base) { sceCdlFILE f; int t_; if (!procura(&f, "\\DADOS.PAK;1")) return 0; for (t_ = 0; ; t_++) { u32 *c_ = (u32 *)cab; if (!leSetores(f.lsn, 7, cab)) return 0; if (c_[1] != 0x414D4F53 || c_[0] > 511 || somaDe(cab + 16, c_[0] * 28) == c_[2]) break; if (t_ > 3) return 0; ioCuidado(); errosDisco++; } base = f.lsn; if (((u32 *)cab)[1] == 0x414D4F53) somaIdx = ((u32 *)cab)[3]; }
    int i, n = *(int *)cab;
    for (i = 0; i < n && i < 511; i++) {
        u8 *e = cab + 16 + 24 * i;
        if (!strncmp((char *)e, nome, 16)) { *lsn = base + *(u32 *)(e + 16); *tam = *(u32 *)(e + 20); somaPak = ((u32 *)cab)[1] == 0x414D4F53 ? *(u32 *)(cab + 16 + 24 * n + 4 * i) : 0; return 1; }
    }
    return 0;
}
/* tamanho de um arquivo sem ler (0 se nao existe): para ler em pedacos depois */
u32 arqTamanho(const char *nome) { if (doDisco) { u32 l_, t_; return noPak(nome, &l_, &t_) ? t_ : 0; } { char s[64]; int f, n; sprintf(s, "host:%s", nome); if ((f = open(s, O_RDONLY)) < 0) return 0; n = lseek(f, 0, SEEK_END); close(f); return n > 0 ? n : 0; } }
#ifdef MEMWHO
#include <malloc.h>
static struct { char n[16]; void *p; } who_[96]; static int nwho; void *leTudo_(const char *); int memoryLive(void *); void *leTudo(const char *n) { void *p = leTudo_(n); if (p) { strncpy(who_[nwho % 96].n, n, 15); who_[nwho++ % 96].p = p; } return p; }
int filesWho(char *o) { int i, w = sprintf(o, "FILES"); for (i = 0; i < 96; i++) if (who_[i].p && memoryLive(who_[i].p)) w += sprintf(o + w, " %s=%u", who_[i].n, (unsigned)malloc_usable_size(who_[i].p) >> 10); return w + sprintf(o + w, "\n"); }
#define leTudo leTudo_
#endif
void *leTudo(const char *nome) {
    char s[64]; u8 *d; int n; lendoNome = nome;
    if (!doDisco) {
        sprintf(s, "host:%s", nome); int f = open(s, O_RDONLY), q; if (f < 0) return 0;
        n = lseek(f, 0, SEEK_END); lseek(f, 0, SEEK_SET); d = memalign(64, n + 2048); if (!d) { close(f); return 0; }
        for (q = 0; q < n; q += 262144) { while (!temCota(n - q > 262144 ? 262144 : n - q)) carregando(); read(f, d + q, n - q > 262144 ? 262144 : n - q); bytesLidos += n - q > 262144 ? 262144 : n - q; pulso++; carregando(); }
        close(f); return d;
    }
    u32 lsn_, tam_, soma_;
    if (!noPak(nome, &lsn_, &tam_)) { sceCdlFILE f; sprintf(s, "\\%s;1", nome); if (!procura(&f, s)) return 0; lsn_ = f.lsn; tam_ = f.size; soma_ = !strcmp(nome, "MZ.IDX") ? somaIdx : 0; } else soma_ = somaPak;
    n = (tam_ + 2047) / 2048; d = memalign(64, n * 2048); if (!d) return 0;
    if (!leConfere(lsn_, tam_, d, soma_)) { free(d); return 0; }
    return d;
}
void fsInicia(int argc, char **argv) { SifInitRpc(0); doDisco = argc > 0 && argv[0] && !strncmp(argv[0], "cdrom", 5); if (!doDisco) { int f = open("host:disco.txt", O_RDONLY); if (f >= 0) { close(f); doDisco = discoTeste = 1; } } if (!doDisco) { int f = open("host:MZ.IDX", O_RDONLY); if (f >= 0) close(f); else { sceCdlFILE d_; u32 t0 = ciclos(); int s_ = 0; sceCdInit(SCECdINIT); sceCdMmode(SCECdMmodeDvd); while (sceCdDiskReady(1) == SCECdNotReady && s_ < 10) if (ciclos() - t0 > SEG) { t0 = ciclos(); s_++; } if (sceCdSearchFile(&d_, "\\MZ.IDX;1")) doDisco = 1; } } /* aberto por um carregador que nao diz "cdrom" (OPL, uLaunchELF): sem os dados no PC, procura no disco */ /* teste: ELF de fora, dados lidos do DVD montado, como no console */ if (doDisco) { u32 t0 = ciclos(); int s = 0; sceCdInit(SCECdINIT); sceCdMmode(SCECdMmodeDvd); while (sceCdDiskReady(1) == SCECdNotReady && s < 10) if (ciclos() - t0 > SEG) { t0 = ciclos(); s++; } } }
int fsAbreMundo(void) { int i; if (!doDisco) { int f = open("host:lento.txt", O_RDONLY); if (f >= 0) { close(f); lento = 1; ioMsKB = 1.12f; ioBusca = 12; } } if (doDisco) { sceCdlFILE d; if (!procura(&d, "\\MZ0.DAT;1")) return 0; lsnM = d.lsn; if (!procura(&d, "\\EXTRA.DAT;1")) return 0; lsnC[1] = d.lsn; return 1; } fdc[1] = open("host:EXTRA.DAT", O_RDONLY); for (i = 0; i < 4; i++) { char s[32]; sprintf(s, "host:MZ%d.DAT", i); fdm[i] = open(s, O_RDONLY); } return fdm[0] >= 0; }
/* pedaco sem esperar: estado vira 1 (pedido) e depois 2 (pronto); devolve 0 se a fila encheu */
/* faixa grande de um arquivo, so em carregamento: off multiplo de 2048, dest alinhado a 64, n arredondado para cima a 2048 (pode ler alem do fim) */
int leParte(const char *nome, u32 off, u32 n, u8 *dest) {
    char s[64]; if (!doDisco) { int f, r; sprintf(s, "host:%s", nome); if ((f = open(s, O_RDONLY)) < 0) return 0; lseek(f, off, SEEK_SET); r = read(f, dest, n); close(f); return r > 0; }
    u32 lsn_, tam_; if (!noPak(nome, &lsn_, &tam_)) { sceCdlFILE f; sprintf(s, "\\%s;1", nome); if (!procura(&f, s)) return 0; lsn_ = f.lsn; tam_ = f.size; }
    if (off >= tam_) return 0; if (off + n > tam_) n = tam_ - off; if (cuidado < (int)(n / 16384) + 2) cuidado = n / 16384 + 2; /* sem soma para um pedaco: em fatias de 8 setores o erro sempre aparece */ { static u8 fim_[2048] __attribute__((aligned(64))); u32 q_ = off % 2048, s_; if (q_) { u32 k_ = 2048 - q_; if (k_ > n) k_ = n; if (!leSetores(lsn_ + off / 2048, 1, fim_)) return 0; memcpy(dest, fim_ + q_, k_); if (!(n -= k_)) return 1; off += k_; dest += k_; if ((u32)dest & 63) { while (n) { k_ = n > 2048 ? 2048 : n; if (!leSetores(lsn_ + off / 2048, 1, fim_)) return 0; memcpy(dest, fim_, k_); n -= k_; off += k_; dest += k_; } return 1; } } /* r87: a piece that starts in the middle of a sector (the title art) came shifted from the disc */ s_ = n / 2048; if (s_ && !leSetores(lsn_ + off / 2048, s_, dest)) return 0; if (n % 2048) { if (!leSetores(lsn_ + off / 2048 + s_, 1, fim_)) return 0; memcpy(dest + s_ * 2048, fim_, n % 2048); } return 1; } /* r85: o disco so le setor inteiro; o ultimo passa por fora para nunca escrever alem do que foi pedido (o cabecalho do lava-rapido apagava a posicao do carro, so na ISO) */
}
int pedePedaco(const char *nome, u32 off, int n, void *dest, volatile int *estado) {
    u32 lsn_, tam_; int ns = (off % 2048 + n + 2047) / 2048;
    if (!doDisco) { *estado = lePedaco(nome, off, n, dest) ? 2 : 0; return 1; }
    int q_ = !strncmp(nome, "CALCADA", 7) || !strncmp(nome, "CARROS", 6) || !strncmp(nome, "PED", 3); /* modelos do transito e pedestres esperam o mapa: rua vazia de carros por um instante e melhor que rua sem chao */
    if ((f1[q_] + 1) % NFILA == f0[q_] || ns > 50 || !noPak(nome, &lsn_, &tam_)) return 0;
    PF(int i_; for (i_ = 0; i_ < 8 && pf.pqN[i_] && strncmp(pf.pq[i_], nome, 11); i_++); if (i_ < 8) { strncpy(pf.pq[i_], nome, 11); pf.pqN[i_]++; pf.pqB[i_] += ns * 2; });
    Pequeno *r = &fila[q_][f1[q_]]; r->t = ciclos(); r->setor = lsn_ + off / 2048; r->ns = ns; r->off = off % 2048; r->n = n; r->dest = dest; r->estado = estado; r->feito = r->tent = 0; r->som = !strncmp(nome, "RADIO", 5) || !strncmp(nome, "SHOW", 4) || !strncmp(nome, "STANDUP", 7) || !strncmp(nome, "PAUSA", 5) || !strncmp(nome, "MASSIVEB", 8); *estado = 1; f1[q_] = (f1[q_] + 1) % NFILA; ioAcordaJa(); return 1;
}
int lePedaco(const char *nome, u32 off, int n, void *dest) { /* so em carregamento */
    char s[64]; u32 t0 = ciclos(); int seg = 0; static volatile int pronto;
    if (!doDisco) { sprintf(s, "host:%s", nome); int f = open(s, O_RDONLY), r; if (f < 0) return 0; extern volatile int marcaEE; marcaEE = 30002; lseek(f, off, SEEK_SET); r = read(f, dest, n); marcaEE = 30003; close(f); marcaEE = 0; return r == n; }
    while (!pedePedaco(nome, off, n, dest, &pronto)) { u32 a, b; if (!noPak(nome, &a, &b) || (off % 2048 + n + 2047) / 2048 > 26) return 0; servico(); carregando(); }
    bloqN = nome; { u32 b_ = ciclos(); while (pronto == 1) { servico(); carregando(); if (ciclos() - b_ > SEG / 4) break; } bloqT += ciclos() - b_; }
    while (pronto != 2) { if (!pronto) return 0; /* o leitor desistiu */ servico(); carregando(); if (ciclos() - t0 > SEG) { t0 = ciclos(); if (++seg > 40) return 0; } }
    return 1;
}

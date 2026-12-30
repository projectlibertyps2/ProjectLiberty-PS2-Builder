/* medidor do streaming. So existe na versao de teste (build.ps1 -Def MEDIDOR): no jogo normal nada disto e compilado.
   Roda a partir do ISO, pelo mesmo caminho de leitura do console, e mostra os numeros na tela. */
#include "engine.h"
#ifdef MEDIDOR
Perfil pf; void carroTeste(int, int, float, float, float); void grava(const char *nome, const char *t); int rotaPasso(float, float *, float *, float *, float *); void carrosAnda(float); float chaoFrente(void), vistaFrente(void); extern int mostraFps; extern float chao(float, float, float);
static u8 pilhaCd[4096] __attribute__((aligned(16)));
static void fimCd(int r) { (void)r; pf.fimReal = ciclos(); pf.fimSeq++; }
static char memN[32][12]; static u32 memV[32]; static int memK; void memo(const char *n) { struct mallinfo mi = mallinfo(); if (memK < 32) { strncpy(memN[memK], n, 11); memV[memK++] = mi.uordblks; } }
void perfilInicia(void) { static int f; if (f || !doDisco) return; f = 1; (void)pilhaCd; (void)fimCd; }
#define MS(c) ((c) / 294912.0f)
static char L_[32][150]; static const char *T_[33]; static int nl_; static char tudo[40000]; static int ot;
#define LIN(...) do { if (nl_ < 32) { snprintf(L_[nl_], 150, __VA_ARGS__); T_[nl_] = L_[nl_]; T_[nl_ + 1] = 0; nl_++; } } while (0)
/* quanto do que deveria estar carregado ja esta: chao a 62 m, vista a 150 m (so o cone a frente), detalhe a 50 m */
static void falta_(int *c0, int *v0, int *v1, int *d0, int *d1) {
    int x, y, r = 150 / T + 1, X = (int)floorf(px / T), Y = (int)floorf(-pz / T); float s = sinf(yaw), k = cosf(yaw); *c0 = *v0 = *v1 = *d0 = *d1 = 0;
    for (y = Y - r; y <= Y + r; y++) for (x = X - r; x <= X + r; x++) { int c = chunkEm(x, y); if (c < 0) continue; float dx = (x + .5f) * T - px, dz = -(y + .5f) * T - pz, d = sqrtf(dx * dx + dz * dz); if (d < 62 && colEst[c] != 2) (*c0)++;
        if (d < 150 && (dx * s + dz * k > d * .55f || d < 40) && ci[c].m[1].nl) { (*v1)++; if (!ch[c].ok[1] && !ch[c].ok[0]) (*v0)++; } if (d < 50 && ci[c].m[0].nl) { (*d1)++; if (!ch[c].ok[0]) (*d0)++; } }
}
/* quanto do detalhe ja esta onde ele deveria aparecer, buracos na tela e quanto tempo um setor espera o detalhe */
extern float trocaAgora; float fogVista(void); extern int nch; static u32 perdQ; static float *ent_; static u8 *naTela_; static u32 dTem, dTot, bur, vis_, nEsp, atrV, atrD, entD; static float esp, espM; extern u8 *jaVeio;
float caminhoDe(int c), distQuadrado(int c); int naTelaDe(int c), porqueSemDet(int c), discoEmRuas(void); extern int chaoFaltaC; float tetoVel(void);
static u32 hz[8]; int porqueBuraco(int c); static u32 zP, zPd, zPv, zT, zTd, zC, zCd, zL, zLb, rz[8], rzCx; /* zonas: perto <50 m, na tela <80 m, trajetoria a frente <120 m; longe = 50 m ate a nevoa, na tela */
static void detalhe_(float t) {
    int x, y, r = 100 / T + 1, X = (int)floorf(cx / T), Y = (int)floorf(-cz / T); float s = sinf(yaw), k = cosf(yaw), f = fogVista(); if (!ent_) { ent_ = calloc(nch, 4); naTela_ = calloc(nch, 1); }
    for (y = Y - r; y <= Y + r; y++) for (x = X - r; x <= X + r; x++) { int c = chunkEm(x, y); if (c < 0) continue; float dz_ = ch[c].dist, d = distQuadrado(c), dx = (x + .5f) * T - cx, dz = -(y + .5f) * T - cz;
        if (ci[c].m[0].nl) { float d = dz_; int tl_ = naTelaDe(c); float w_ = caminhoDe(c), al_ = dx * s + dz * k; if (d < 50) { zP++; if (ch[c].ok[0]) zPd++; else if (ch[c].ok[1]) zPv++; } if (tl_ && d < 80) { zT++; if (ch[c].ok[0]) zTd++; } if (w_ < 20 && al_ > 0 && d < 120) { zC++; if (ch[c].ok[0]) zCd++; }
            if (d < 40 && !ch[c].ok[0]) { rz[porqueSemDet(c) & 7]++; if (distQuadrado(c) > d + 8) rzCx++; } }
        if (d < f - 10 && (dx * s + dz * k > sqrtf(dx * dx + dz * dz) * .5f || d < 30) && !ch[c].ok[0] && !ch[c].ok[1]) hz[porqueBuraco(c) & 7]++;
        if (d >= 50 && d < f - 10 && dx * s + dz * k > sqrtf(dx * dx + dz * dz) * .5f) { zL++; if (!ch[c].ok[0] && !ch[c].ok[1]) zLb++; }
        if (ci[c].m[0].nl && d < trocaAgora) { dTot++; if (ch[c].ok[0]) dTem++; if (!ent_[c]) { entD++; if (ch[c].ok[0]) ent_[c] = -1; else { ent_[c] = t; atrD++; } } }
        if (ch[c].ok[0] && ent_[c] > 0) { float e = t - ent_[c]; esp += e; if (e > espM) espM = e; nEsp++; ent_[c] = -1; } if (d > trocaAgora + 20 && ent_[c] < 0) ent_[c] = 0;
        if (d < f - 10 && (dx * s + dz * k > sqrtf(dx * dx + dz * dz) * .5f || d < 30)) { vis_++; if (!ch[c].ok[0] && !ch[c].ok[1]) bur++; if (!naTela_[c]) { naTela_[c] = 1; if (!ch[c].ok[0] && !ch[c].ok[1]) atrV++; } } else if (d > f + 10) naTela_[c] = 0; }
}
void perfilRoda(void) {
    static const struct { const char *n; float x, z, v; int lento; float dur; int carro, volta; } C_[] = {
#ifdef SO_UMA
        {"DVD 100", -48, 700, 27.8f, 0, 40, 0, 0},
#endif
        {"caminhada residencial", 1085, 1010, 1.4f, 0, 40, 0, 0}, {"30 km/h", -48, 700, 8.3f, 0, 40, 1, 0}, {"60 km/h", -48, 700, 16.7f, 0, 40, 1, 0}, {"90 km/h", -48, 700, 25, 0, 40, 1, 0}, {"110 km/h", -48, 700, 30.6f, 0, 40, 1, 0}, {"130 km/h", -48, 700, 36, 0, 40, 1, 0}, {"curvas fechadas 60", -48, 400, 16.7f, 0, 40, 1, 2}, {"volta brusca 90", 600, -900, 25, 0, 50, 1, 1}, {"Star Junction 90/130", -48, 330, -1, 0, 50, 1, 0}, {"Hove Beach 90/130", 1047, 1092, -1, 0, 50, 1, 0}, {"Algonquin denso 60", -48, 112, 16.7f, 0, 40, 1, 0}, {"saida do apartamento", 747, -833, 1.4f, 0, 30, 0, 0}};
    int p_, k; float dtA = 0; perfilInicia(); { char s_[2000]; int o_ = 0, i_; MEMO("perfil"); for (i_ = 0; i_ < memK; i_++) o_ += sprintf(s_ + o_, "%s %u KB (+%d)\n", memN[i_], memV[i_] >> 10, (int)(memV[i_] - (i_ ? memV[i_ - 1] : 0)) >> 10); ot += snprintf(tudo + ot, sizeof tudo - ot, "%s", s_); grava("host:resultado.txt", tudo); }
    static char sel_[40]; { int f_ = open("host:cenas.txt", O_RDONLY); if (f_ >= 0) { int n_ = read(f_, sel_ + 1, 37); close(f_); if (n_ > 0) { int i_; sel_[0] = ','; sel_[n_ + 1] = ','; for (i_ = 1; i_ <= n_; i_++) if (sel_[i_] < '0' || sel_[i_] > '9') sel_[i_] = ','; } } }
    for (p_ = 0; p_ < (int)(sizeof C_ / sizeof *C_); p_++) {
        if (sel_[0]) { char k_[8]; sprintf(k_, ",%d,", p_); if (!strstr(sel_, k_)) continue; }
        float x = C_[p_].x, z = C_[p_].z, y = 10, g = 0, t = 0, anda = 0, cf = 99, scf = 0, svf = 0; pf.lento = 0; aviso = 0; persPoeY(x, 10, z, 0); cx = x; cz = z; cy = 20; cargaInicia(0); atualiza(); enche(); cargaFim(); rotaPasso(0, &x, &y, &z, 0); x = C_[p_].x; z = C_[p_].z;
        { extern u32 *eleg_; if (!eleg_) eleg_ = calloc(nch, 4); else memset(eleg_, 0, nch * 4); } perdQ = 0; zP = zPd = zPv = zT = zTd = zC = zCd = zL = zLb = rzCx = 0; memset(rz, 0, sizeof rz); memset(hz, 0, sizeof hz); float tLim = 0, capMin = 99, capA = -1; int nRed = 0, nBru = 0, nPar = 0, lim = 0, par = 0, chN = 0, chOk = 0, nLog = 0; static char lg_[3][100]; dTem = dTot = bur = vis_ = nEsp = atrV = atrD = entD = 0; esp = espM = 0; if (ent_) { memset(ent_, 0, nch * 4); memset(naTela_, 0, nch); } if (jaVeio) memset(jaVeio, 0, nch); int seq = pf.fimSeq; memset(&pf, 0, sizeof pf); pf.fimSeq = seq; pf.lento = C_[p_].lento; u32 b0 = bytesLidos, ant = ciclos(), pior = 0; int q = 0, l40 = 0, l20 = 0; u32 am = 0, c0s = 0, v0s = 0, v1s = 0, d0s = 0, d1s = 0, picoRam = 0; u64 esp0 = perf[14]; int ruimV = 0, ruimC = 0, er = errosDisco; mostraFps = 0;
        int foto_ = 0; if (C_[p_].carro) carroTeste(0, 1, x, z, 0); while (t < C_[p_].dur) {
            u32 a = ciclos(), d = a - ant; float dt = d / 294912000.0f; ant = a; if (q && d > pior) pior = d; if (d > 294912u * 37) l40++; if (d > 294912u * 20) l20++; if (dt > .1f) dt = .1f; t += dt; q++; dtA = (C_[p_].v < 0 ? ((int)(t / 10) & 1 ? 36 : 25) : C_[p_].v) * dt; /* 90 e 130 km/h, como se joga */ anda += dtA; { static float hx_[9000], hz_[9000], hg_[9000]; static int nh_; if (q <= 1) nh_ = 0; { extern int rotaCurvas; rotaCurvas = C_[p_].volta == 2; } if (C_[p_].volta == 1 && t > C_[p_].dur / 2 && nh_ > 0) { x = hx_[--nh_]; z = hz_[nh_]; g = hg_[nh_] + PI; } else { rotaPasso(dtA, &x, &y, &z, &g); if (nh_ < 9000) { hx_[nh_] = x; hz_[nh_] = z; hg_[nh_] = g; nh_++; } } } px = x; pz = z; { float c = chao(x, z, y + 2); if (c > -1e8) y = c; } py = y; rumo = yaw = g; pit = -.12f; cx = x - sinf(g) * 6; cz = z - cosf(g) * 6; cy = y + 2.6f; if (C_[p_].carro) { extern void carroPoe(int, float, float, float), carroRumo(int, float); carroPoe(0, x, y, z); carroRumo(0, g); cx = x - sinf(g) * 6.5f; cz = z - cosf(g) * 6.5f; cy = y + 2.4f; }
            if (C_[p_].carro && dt > 0) { float vS = dtA / dt, cap = tetoVel(), f2 = chaoFrente(); chN++; if (f2 >= vS * vS / (2 * 6.5f) + 14) chOk++;
                if (cap < vS - .5f) { tLim += dt; if (!lim) { lim = 1; nRed++; if (nLog < 3) { int c_ = chaoFaltaC; snprintf(lg_[nLog++], 100, "  reducao t=%.1fs %.0f->%.0f m/s; chao falta a %.0f m (estado %d); vista a frente %.0f m", t, vS, cap, f2, c_ >= 0 ? colEst[c_] : -1, vistaFrente()); } } } else lim = 0;
                if (cap < capMin) capMin = cap; if (capA >= 0 && cap < vS + 2 && (capA - cap) / dt > 7) nBru++; capA = cap; if (cap < 5 && vS > 10) { if (!par) { par = 1; nPar++; } } else par = 0; }
            { float f = chaoFrente(), w = vistaFrente(); if (f < cf) cf = f; scf += f * dt; svf += w * dt; if (f < 1) ruimC++; if (w < 60) ruimV++; }
            if (q % 10 == 0) detalhe_(t); if (((C_[p_].carro && (p_ == 5 || p_ == 8 || p_ == 9)) || p_ == 11) && foto_ < 3 && t > (p_ == 11 ? 3 + foto_ * 9 : 8 + foto_ * 15)) { char n_[24]; sprintf(n_, "%s-%d", p_ == 8 ? "star" : p_ == 9 ? "hove" : p_ == 11 ? "apto" : "130", foto_++); carrega(); quadro(0); grava("host:foto.txt", n_); u32 w_ = ciclos(); while (ciclos() - w_ < 294912000u * 3 / 2) { dtQuadro = 0; quadro(0); } ant = ciclos(); } if (q % 10 == 0) { int c0, v0, v1, d0, d1; falta_(&c0, &v0, &v1, &d0, &d1); c0s += c0; v0s += v0; v1s += v1; d0s += d0; d1s += d1; am++; struct mallinfo mi = mallinfo(); if ((u32)mi.uordblks > picoRam) picoRam = mi.uordblks; }
            carrosAnda(dt); { u32 s0 = ciclos(), s1; atualiza(); carrega(); s1 = ciclos() - s0; pf.strSoma += s1; if (s1 > pf.strMax) pf.strMax = s1; if (s1 > 294912u * 8) perdQ++; } quadro(0);
        }
        pf.lento = 0; int oi = ot; nl_ = 0; float tot = MS(pf.voo) / 1000; LIN("== %s km/h: %.0f m, %.1f fps, pior %.0f ms, >20ms %d, >37ms %d", C_[p_].n, anda, q / t, MS(pior), l20, l40);
        LIN("lido %.0f KB/s; disco lendo %.0f%%, pronto sem ver %.0f%%, sem pedido %.0f%%, err %d", (bytesLidos - b0) / 1024.0f / t, MS(pf.real) / 10 / t, (MS(pf.voo) - MS(pf.real)) / 10 / t, 100 - tot / t * 100, errosDisco - er);
        static const char *N_[] = {"vista", "detalhe", "chao", "extra"}; for (k = 0; k < 4; k++) if (pf.n[k]) LIN("%s: %d ped, %.0f KB, espera %.0f max %.0f ms, processa %.1f max %.1f", N_[k], pf.n[k], pf.by[k] / 1024.0f / pf.n[k], MS(pf.lat[k]) / pf.n[k], MS(pf.latM[k]), MS(pf.pr[k]) / pf.n[k], MS(pf.prM[k]));
        LIN("leituras %d, media %.0f KB e %.0f ms; streaming no quadro %.2f max %.1f ms; espera GS %.2f ms", pf.nl, pf.nl ? pf.bl / 1024.0f / pf.nl : 0, pf.nl ? MS(pf.real) / pf.nl : 0, MS(pf.strSoma) / q, MS(pf.strMax), MS(perf[14] - esp0) / q);
        for (k = 0; k < 8 && pf.pqN[k]; k++) LIN("pequenas %s: %d, %d KB", pf.pq[k], pf.pqN[k], pf.pqB[k]);
        LIN("textura: %d novas %.0f KB, %d repetidas %.0f KB; sem VRAM %d; VRAM %d%%", pf.txN, pf.txNB / 1024.0f, pf.txR, pf.txRB / 1024.0f, semVram, blocosUsados * 100 / NBLOCOS);
{ ee_thread_status_t st_; ReferThreadStatus(GetThreadId(), &st_); LIN("prioridade do laco %d", (int)st_.current_priority); }
        LIN("detalhe ate %.0f m: %.0f%% presente; buracos na tela %.1f%%", trocaAgora, 100.0f * dTem / (dTot + 1), 100.0f * bur / (vis_ + 1)); LIN("espera ate o detalhe: media %.2f s, max %.1f s (%u setores)", nEsp ? esp / nEsp : 0, espM, nEsp);
        { u32 rec = 0; int i_; for (i_ = 0; i_ < nch; i_++) if (jaVeio[i_] > 1) rec += jaVeio[i_] - 1; LIN("atrasados: vista %u setores vazios na tela; detalhe %u de %u; recargas %u", atrV, atrD, entD, rec); }
        { float msKB = pf.nsCont ? MS(pf.tCont) / (pf.nsCont * 2.0f) : 0, prim = pf.nPrim ? MS(pf.tPrim) / pf.nPrim : 0, busca = pf.nPrim ? prim - msKB * pf.nsPrim * 2.0f / pf.nPrim : 0;
          LIN("leitura: %u pedidos de %.0f KB; busca ~%.0f ms; lendo %.2f ms/KB", pf.nPed, pf.nPed ? (float)pf.bPed / pf.nPed : 0, busca, msKB); }
        { int u_, c_, e_; texEstat(&u_, &c_, &e_); LIN("texturas na VRAM: %d unicas, %d compartilhadas, economia %d KB; trocas de nivel %u", u_, c_, e_, pf.trocas); LIN("lidos %u KB, usados %u KB (%.0f%%)", pf.bPed, pf.utilKB, pf.bPed ? 100.0f * pf.utilKB / pf.bPed : 0); }
        { extern s16 vivos[]; extern int nviv; u32 uv_ = 0, ud_ = 0; int i_; for (i_ = 0; i_ < nviv; i_++) { int c_ = vivos[i_]; if (ch[c_].d[0]) ud_ += ci[c_].m[0].geo; if (ch[c_].d[1]) uv_ += ci[c_].m[1].geo; } LIN("RAM do mapa: detalhe %u KB, vista %u KB, total %u de %u KB; falhas de memoria %u", ud_ >> 10, uv_ >> 10, usado >> 10, orc >> 10, pf.falhaMem); }
        { void memMapa(u32 *, u32 *, int *, int *); u32 e_, c_; int ne_, nc_; struct mallinfo mi_ = mallinfo(); memMapa(&e_, &c_, &ne_, &nc_); extern int smSaldo; LIN("alocado %u KB: mapa %u, extra %u (%d), chao %u (%d), resto %u; saldo do streaming %d KB", mi_.uordblks >> 10, usado >> 10, e_ >> 10, ne_, c_ >> 10, nc_, (mi_.uordblks - usado - e_ - c_) >> 10, smSaldo >> 10); }
        LIN("LOD1: pedido a %.0f m, pronto a %.0f m (%u); fila %.0f ms; soltos %u", pf.nPedeD ? pf.dPede / pf.nPedeD : 0, pf.nFimD ? pf.dFim / pf.nFimD : 0, pf.nFimD, pf.nFila ? MS(pf.tFila) / pf.nFila : 0, pf.soltas);
        { u64 pr_ = pf.pr[0] + pf.pr[1] + pf.pr[2]; extern u32 ramLivre(void); LIN("descompacta: laco %.1f ms/s, ocioso %.1f ms/s; quadros >8ms de streaming %u; RAM livre %u KB", MS(pr_) / t, MS(pf.ocioso) / t, perdQ, ramLivre() >> 10); }
        LIN("LOD detalhada: perto(<50m) %.0f%% [vista no lugar %.0f%%, nada %.0f%%]; na tela(<80m) %.0f%%; trajetoria(<120m) %.0f%%", 100.0f * zPd / (zP + 1), 100.0f * zPv / (zP + 1), 100.0f * (zP - zPd - zPv) / (zP + 1), 100.0f * zTd / (zT + 1), 100.0f * zCd / (zC + 1));
        LIN("continuidade longe (50m ate a nevoa, na tela): buracos %.1f%%", 100.0f * zLb / (zL + 1));
        LIN("sem detalhe a <40m: lendo %u, castigo %u, sem texturas %u, sem memoria %u, nao pedido %u, na fila %u; caixa mais perto %u", rz[1], rz[2], rz[3], rz[4], rz[5], rz[6], rzCx);
        if (C_[p_].carro) { int i_; LIN("chao/colisao pronto ate a frenagem %.0f%%; teto abaixo %.1f s em %d vezes, menor %.0f m/s, quedas >7 m/s2 %d, paradas %d", 100.0f * chOk / (chN + 1), tLim, nRed, capMin, nBru, nPar); for (i_ = 0; i_ < nLog; i_++) LIN("%s", lg_[i_]); }
        LIN("buracos na tela por motivo: vista lendo %u, castigo %u, teto da vista %u, nao pedido %u, na fila %u, so detalhe %u (lendo %u)", hz[1], hz[2], hz[3], hz[4], hz[5], hz[6], hz[7]);
        LIN("castigo: nao coube %u, leitura recusada %u, sem memoria ao abrir %u, solto para outro %u; espera curta do detalhe %u", pf.cast[0], pf.cast[1], pf.cast[2], pf.cast[3], pf.cast[4]);
        LIN("descompressao 6 ms: %u chamadas; disco em ruas %d", pf.qUrg, discoEmRuas() != 0);
        LIN("falta: chao %.1f setores; vista %.0f%%; detalhe %.0f%%", (float)c0s / am, 100.0f * v0s / (v1s + 1), 100.0f * d0s / (d1s + 1));
        LIN("chao a frente media %.0f min %.0f m; vista media %.0f m; quadros sem chao %d, vista<60m %d de %d", scf / t, cf, svf / t, ruimC, ruimV, q); LIN("RAM pico %.1f MB, malhas %.1f de %.1f MB, pedidos barrados %d", picoRam / 1048576.0f, usado / 1048576.0f, orc / 1048576.0f, pf.barra);
        for (k = 0; k < nl_; k++) ot += snprintf(tudo + ot, sizeof tudo - ot, "%s\n", L_[k]); (void)oi; grava("host:resultado.txt", tudo); aviso = T_; { u32 a = ciclos(); while (ciclos() - a < 294912000u * 7u) { pulso++; quadro(0); } }
    }
    nl_ = 0; LIN("FIM"); aviso = T_; for (;;) quadro(0);
}
#endif

#include "engine.h"
#define SALA_INICIAL 3 /* 3 = apartamento do Roman, em Broker; 4 = apartamento de Bohan */
static const char *discoRuim[] = {
    "The disc or USB drive failed to read.",
    "",
    "Restart and try again. If it happens",
    "again, copy the ISO to the drive once",
    "more (or try another USB drive).",
    0
};
static const char *discoPartido[] = {
    "The game file is split into pieces on the",
    "USB drive (fragmented), or badly copied.",
    "",
    "OPL cannot read it like this. Free some",
    "space, delete the ISO from the drive and",
    "copy it again so it stays in one piece.",
    0
};
static const char *semDados[] = {
    "Game data not found.",
    "",
    "This engine needs YOUR copy of",
    "GTA IV for PC. On the computer, run:",
    "",
    "  engine\\setup.ps1 -Jogo <GTA IV folder>",
    "",
    "Then open LIBERTY.ELF again.",
    0
};
#ifdef AUTO /* so para testar o ISO: sai do apartamento, corre, pega um taxi e dirige com o radio ligado */
void interiorPortaDentro(float *, float *); int carroCria(int); int carrosPerto(float, float); extern int dirigindo; unsigned radioFila(void); extern int resgates;
float distQuadrado(int);
static void piloto(void) {
    static int q; static float t0; static u32 ant; u32 a = ciclos(); static char s[260]; static float x, z; t0 += (a - ant) / 294912000.0f < 1 ? (a - ant) / 294912000.0f : 0; ant = a; q++; mostraFps = 1; u16 b = 0; float ly = 0, lx = 0;
    if (q == 150) { interiorPortaDentro(&px, &pz); t0 = 0; } if (q == 152) b = PAD_TRIANGLE;
    if (!interior && q < 100000) { q = 100000; t0 = 0; }
    if (q > 100030 && t0 < 12) { ly = -1; b = PAD_CROSS; if (q % 90 == 0) yaw += .8f; }
    if (t0 >= 12 && t0 < 900 && dirigindo < 0 && q % 40 == 0) { if (carrosPerto(px, pz) < 0) carroCria(1); { int carrosN(void); void carroEstado(int, float *, float *, float *, float *); float v, w, md = 1e9f; int i; for (i = 0; i < carrosN(); i++) { float ex, ez; carroEstado(i, &ex, &ez, &v, &w); float d = (ex - px) * (ex - px) + (ez - pz) * (ez - pz); if (d < md) { md = d; x = ex; z = ez; } } if (md < 900 && carrosPerto(px, pz) < 0) { px = x + 2; pz = z; } else b = PAD_TRIANGLE; } }
    if (dirigindo >= 0) { void carroPiloto(float *, u16 *); carroPiloto(&lx, &b); } /* pela rede de ruas, como o transito */
    persAnda(lx, ly, 0, 0, b); { extern int paredeN, tetoEv; extern float paredeV, paredeX, paredeZ, tetoMin, tetoChao; void estadoEm(float, float, int *, int *, int *, int *, int *); int c_, co_, de_, vi_, ex_; estadoEm(paredeX, paredeZ, &c_, &co_, &de_, &vi_, &ex_);
      extern u32 mapaRuim, mapaRelido; int d_ = 0, v_ = 0, n_ = 0, k_; for (k_ = 0; k_ < nch; k_++) if (distQuadrado(k_) < 34 && ci[k_].m[0].nl) { n_++; d_ += ch[k_].ok[0]; v_ += ch[k_].ok[0] || ch[k_].ok[1]; } extern int falhasEsc, falhasAv; int temSomas(void); sprintf(s, "S%d F%d+%d t%.0f E%d R%d/%d %uM %d+%d/%d", temSomas(), falhasEsc, falhasAv, t0, errosDisco, (int)mapaRuim, (int)mapaRelido, (unsigned)(bytesLidos >> 20), d_, v_, n_); (void)c_; (void)resgates; } { static char s2[170]; static u32 tt_, mm_; static float ac_; int ioTexto(char *), estadoStream(char *); void ioTextoZera(void); ac_ += dtQuadro; if (ac_ > 4) { int n_2 = ioTexto(s2); n_2 += sprintf(s2 + n_2, " %uK/s ", (unsigned)((bytesLidos - mm_) / 4096)); estadoStream(s2 + n_2); mm_ = bytesLidos; ac_ = 0; ioTextoZera(); } (void)tt_; extern const char *autoTexto2; autoTexto2 = s2; } extern const char *autoTexto; autoTexto = s;
}
#endif
int main(int argc, char **argv) {
    int f;
    fsInicia(argc, argv); gsInicia(); vigiaInicia();
    { extern int doDisco, fogModo; if (doDisco) fogModo = 1; } /* no console (disco ou USB, ~1 MB/s): nevoa mais perto, detalhe ate 34 m e LOD ate 106 m: metade da leitura; o menu ainda troca */
    f = doDisco ? -1 : open("host:visor.txt", O_RDONLY);
    if (f >= 0) {
        int n = 0; close(f); visor = 1; ntex = 0; texInicia(0); persInicia(); abrePad();
        f = open("host:visor-teste.txt", O_RDONLY);
        for (;;) { persVisor(); if (f >= 0 && ++n == 150) { int d = open("host:foto.txt", O_WRONLY | O_CREAT | O_TRUNC, 0666); write(d, "visor", 5); close(d); } if (f >= 0 && n == 330) { int d = open("host:resultado.txt", O_WRONLY | O_CREAT | O_TRUNC, 0666); write(d, "visor ok\n", 9); close(d); } }
    }
    MEMO("inicio"); if (!mundoAbre()) { extern int isoPartida; aviso = isoPartida ? discoPartido : doDisco ? discoRuim : semDados; for (;;) quadro(0); }
    MEMO("mapa idx"); hudInicia(); MEMO("hud"); { void arvoresInicia(void); arvoresInicia(); MEMO("arvores"); } { void luzDiaInicia(void); luzDiaInicia(); } { void cidadeSimplesInicia(void); cidadeSimplesInicia(); MEMO("cidade simples"); } somLoading(); MEMO("som load"); cargaInicia(1); MEMO("loading"); /* a partir daqui a tela de loading anda sozinha dentro das leituras */
    persInicia(); MEMO("pers fim"); somPrepara(); MEMO("som");
#ifdef MEDIDOR
    cargaFim(); somInicia(); perfilRoda();
#endif
    int cidade = 0, novo_ = 0; extern int discoTeste; if (!doDisco || discoTeste) { static const char *T_[] = {"host:demo.txt", "host:teste.txt"}; for (f = 0; f < 2; f++) { int d = open(T_[f], O_RDONLY); if (d >= 0) { close(d); cidade = 1; } } }
    if (cidade) { cx = -48; cy = 22; cz = 112; yaw = PI; atualiza(); enche(); } else { int carregaJogo(void), s_ = carregaJogo(); novo_ = s_ < 0; interiorComeca((s_ >= 3 && s_ <= 16) || s_ == 24 ? s_ : SALA_INICIAL); } /* o jogo comeca no apartamento (ou onde dormiu, se ha jogo salvo no cartao): a cidade so carrega na saida */
    cargaFim(); somInicia(); if (novo_) { void cenaPrimeira(void); int storyFirst(void); if (!storyFirst()) cenaPrimeira(); } /* sem jogo salvo: as cenas de abertura; dali o jogo segue no apartamento */
    f = doDisco && !discoTeste ? -1 : open("host:demo.txt", O_RDONLY);
    if (f >= 0) { close(f); demo(); }
    f = doDisco && !discoTeste ? -1 : open("host:teste.txt", O_RDONLY);
    if (f >= 0) { close(f); teste(); }
    abrePad(); if (cidade) { cx = -48; cy = 22; cz = 130; yaw = PI; pit = 0; enche(); }
    for (;;) { etapa("game logic");
#ifdef AUTO
        piloto();
#else
        anda();
#endif
        { extern int ps2Pede; void ps2Roda(void); if (ps2Pede) ps2Roda(); }
        etapa("map streaming"); if (!interior) { atualiza(); carrega(); } quadro(0); { void registroAnda(void); registroAnda(); } }
    return 0;
}

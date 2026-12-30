/* jogo salvo no cartao de memoria (porta 1): grava quando o Niko dorme na cama de um apartamento e carrega ao ligar.
   Pasta BASLUS-LCPS2 com icon.sys (ICONSYS.DAT), o icone 3D do jogo (ICONE.DAT, feito por tools/save_icon.py) e JOGO.DAT.
   Os modulos MCMAN e MCSERV sao os da BIOS (rom0), como o SIO2MAN e o PADMAN do controle. */
#include "engine.h"
#include <libmc.h>
extern int vibraLiga, minutos, dinheiro, vida, colete, armasTem, roupaAtual, diaSemana; int sio2Carrega(void); int persRoupa(int n); void armasEnche(int a);
#define PASTA "/BASLUS-LCPS2"
/* versao: byte 0 = 1, os outros tres = soma dos dados (0 nos jogos salvos ate a r59, que nao tinham soma) */
typedef struct { char marca[4]; int versao, minutos, dia, dinheiro, vida, colete, armas, roupa, sala, res[6]; } Jogo; /* 64 bytes */
static Jogo J __attribute__((aligned(64))), J2 __attribute__((aligned(64)));
static int pronto = -1; int salvaPasso, salvaErro; /* em que passo parou e o codigo do cartao, para a mensagem na tela */
static int inicia(void) {
    if (pronto >= 0) return pronto; pronto = 0;
    if (!sio2Carrega() || SifLoadModule("rom0:MCMAN", 0, 0) < 0 || SifLoadModule("rom0:MCSERV", 0, 0) < 0 || mcInit(MC_TYPE_MC) < 0) return 0;
    return pronto = 1;
}
static int sync_(void) { int r = -1; mcSync(0, NULL, &r); return salvaErro = r; }
int cartao_[4]; static int temCartao(void) { int t = 0, l = 0, f = 0, r; salvaPasso = 1; if (!inicia()) return 0; salvaPasso = 2; mcGetInfo(0, 0, &t, &l, &f); r = sync_(); cartao_[0] = t; cartao_[1] = l; cartao_[2] = f; cartao_[3] = r; return t == MC_TYPE_PS2 && f && r >= -1; } /* -1: cartao trocado, vale */
static int grava_(const char *nome, const void *d, int n) {
    char c[64]; int fd, r; sprintf(c, PASTA "/%s", nome); mcOpen(0, 0, c, sceMcFileAttrWriteable | sceMcFileCreateFile); fd = sync_(); if (fd < 0) return 0;
    mcWrite(fd, d, n); r = sync_(); mcClose(fd); { int e = sync_(); if (r == n && e < 0) r = e; } if (r != n) salvaErro = r; return r == n;
}
/* ---- tela "salvando": o cartao trava a EE por alguns segundos e sem aviso o jogador desligava no meio (pasta incompleta = "dados corrompidos" no navegador do PS2) */
int salvando; static float salvaF; static u32 salvaT0; void retangulo(float x, float y, float w, float h, int r_, int g_, int b_, int a_); void escreve(float x, float y, float e, u32 cor, const char *t); int larguraTexto(const char *t);
void salvaHud(void) { /* por cima de tudo, ate da tela preta da cama */
    float e = LARG / 512.0f, w = 380 * e, x = LARG / 2 - w / 2, y = ALT / 2 - 52; static const char *A_ = "Saving game...", *B_ = "Do not turn off the PlayStation 2", *C_ = "or remove the memory card (slot 1)."; if (!salvando) return;
    retangulo(x - 3 * e, y - 3, w + 6 * e, 110, 188, 130, 74, 0x80); retangulo(x, y, w, 104, 10, 14, 20, 0x80);
    escreve(LARG / 2 - larguraTexto(A_) * 1.2f * e / 2, y + 10, 1.2f * e, 0x807db8ea, A_); escreve(LARG / 2 - larguraTexto(B_) * e / 2, y + 38, e, 0x80ffffff, B_); escreve(LARG / 2 - larguraTexto(C_) * e / 2, y + 58, e, 0x80ffffff, C_);
    retangulo(x + 20 * e, y + 84, w - 40 * e, 8, 40, 48, 60, 0x80); retangulo(x + 20 * e, y + 84, (w - 40 * e) * salvaF, 8, 188, 130, 74, 0x80);
}
static void passo_(float f) { salvaF = f; if (salvando) quadro(0); }
#define PED 2048
static u8 ped_[PED] __attribute__((aligned(64))), ped2_[PED] __attribute__((aligned(64)));
/* o arquivo do cartao e igual a este? */
static int igual_(const char *nome, const void *d, int n) {
    char c[64]; int fd, r, i, ok = 1; sprintf(c, PASTA "/%s", nome); mcOpen(0, 0, c, sceMcFileAttrReadable); fd = sync_(); if (fd < 0) return 0;
    for (i = 0; ok && i < n; i += PED) { int m = n - i < PED ? n - i : PED; memset(ped2_, 0, PED); mcRead(fd, ped2_, m); r = sync_(); if (r != m || memcmp(ped2_, (const u8 *)d + i, m)) ok = 0; }
    if (ok) { mcRead(fd, ped2_, 16); if (sync_() > 0) ok = 0; } /* sobra de um arquivo antigo maior */
    mcClose(fd); sync_(); return ok;
}
/* a marca "fechado direito" (0x80) da ficha do arquivo: os jogos de loja gravam 0x8497; o driver da BIOS (rom0:MCMAN) deixa 0x8417 e o navegador do PS2 mostra "dados corrompidos" */
static sceMcTblGetDir ficha_[2] __attribute__((aligned(64)));
static int modo_(const char *nome) { char c[64]; int r; sprintf(c, PASTA "/%s", nome); memset(ficha_, 0, sizeof ficha_); mcGetDir(0, 0, c, 0, 1, ficha_); r = sync_(); return r == 1 ? ficha_[0].AttrFile : -1; }
static int fecha_(const char *nome) { char c[64]; int m = modo_(nome); if (m < 0) return 0; if (m & sceMcFileAttrClosed) return 1; sprintf(c, PASTA "/%s", nome); ficha_[0].AttrFile = m | sceMcFileAttrClosed; mcSetFileInfo(0, 0, c, ficha_, sceMcFileInfoAttr); sync_(); m = modo_(nome); return m >= 0 && (m & sceMcFileAttrClosed); }
/* grava aos pedacos (a barra anda), fecha, le de volta e compara; se nao bater, apaga e tenta de novo */
static int certo_(const char *nome, const void *d, int n, float f0, float f1) {
    char c[64]; int t, fd, r, i; sprintf(c, PASTA "/%s", nome); if (igual_(nome, d, n) && fecha_(nome)) { passo_(f1); return 1; }
    for (t = 0; t < 3; t++) { int ok = 1; mcDelete(0, 0, c); sync_(); mcOpen(0, 0, c, sceMcFileAttrWriteable | sceMcFileCreateFile); fd = sync_(); if (fd < 0) continue;
        for (i = 0; ok && i < n; i += PED) { int m = n - i < PED ? n - i : PED; memcpy(ped_, (const u8 *)d + i, m); mcWrite(fd, ped_, m); r = sync_(); if (r != m) ok = 0; if (!(i / PED & 3)) passo_(f0 + (f1 - f0) * i / n); }
        mcClose(fd); r = sync_(); if (ok && r >= 0 && igual_(nome, d, n) && fecha_(nome)) { passo_(f1); return 1; } }
    return 0;
}
static u32 soma_(const Jogo *j) { const u8 *p_ = (const u8 *)&j->minutos; u32 h = 2166136261u; int i; for (i = 0; i < (int)sizeof *j - 8; i++) h = (h ^ p_[i]) * 16777619u; h &= 0xffffff; return h ? h : 1; }
static int bom_(const Jogo *j) { u32 v = j->versao; return !memcmp(j->marca, "LCS1", 4) && (v & 255) == 1 && (v >> 8 == 0 || v >> 8 == soma_(j)) && j->minutos >= 0 && j->dia >= 0 && j->sala >= 0 && j->sala < 64; }
static int le_(const char *nome, Jogo *j) { char c[64]; int fd, r; memset(j, 0, sizeof *j); sprintf(c, PASTA "/%s", nome); mcOpen(0, 0, c, sceMcFileAttrReadable); fd = sync_(); if (fd < 0) return 0; mcRead(fd, j, sizeof *j); r = sync_(); mcClose(fd); sync_(); salvaPasso = 100 + r; return r == sizeof *j && bom_(j); }
const char *salvaTexto(void) { /* o que aconteceu no ultimo salvamento, para mostrar na tela */
    static char s[64]; if (!salvaPasso) return "Game saved";
    if (salvaPasso == 1) return "Memory card driver failed: not saved";
    if (salvaPasso == 2) return cartao_[0] != MC_TYPE_PS2 ? "No PS2 memory card in slot 1: not saved" : !cartao_[2] || cartao_[3] == -2 ? "Memory card in slot 1 is not formatted: not saved" : "Memory card in slot 1 did not answer: not saved";
    if (cartao_[1] < 100 && salvaPasso > 2) return "Memory card in slot 1 is full: not saved"; sprintf(s, "Memory card error %d: not saved", salvaErro); return s;
}
void *storySaveData(int *n); void storyLoaded(void); int salvaCartao(void) { return temCartao(); } /* r88: the story goes in a file of its own */
static int salvaJogo_(int sala) {
    if (!temCartao()) return 0;
    salvaPasso = 3; mcMkDir(0, 0, PASTA); sync_(); /* ja existe: tudo bem */
    memset(&J, 0, sizeof J); memcpy(J.marca, "LCS1", 4); J.minutos = minutos; J.dia = diaSemana | tela169 << 8 | 1 << 9 | aaModo << 10 | !efeitoBloom << 12 | !vibraLiga << 13; /* invertidos: jogo salvo antes da r78 volta com os dois ligados */ J.dinheiro = dinheiro; J.vida = vida; J.colete = colete; J.armas = armasTem; J.roupa = roupaAtual; J.sala = sala; { void roupaGuarda(u8 *r); roupaGuarda((u8 *)J.res); }
    J.versao = 1 | soma_(&J) << 8;
    /* primeiro a pasta completa (icone e icon.sys, so se faltarem ou estiverem diferentes), depois o jogo: em nenhum momento o navegador ve uma pasta sem icon.sys com jogo dentro */
    salvaPasso = 6; { int bom = 0; u8 *ico = leTudo("ICONE.DAT"), *sys_ = leTudo("ICONSYS.DAT"); /* o icone so entra na memoria na hora de gravar */
      if (ico && sys_) bom = certo_("ICONE.ICO", ico + 16, *(int *)ico, .05f, .75f) && certo_("icon.sys", sys_, 964, .75f, .8f); if (ico) free(ico); if (sys_) free(sys_); if (!bom) return 0; }
    /* duas copias, lidas de volta: se a energia cair ou o cartao sair no meio de uma, a outra continua boa */
    if (!certo_("JOGO.DAT", &J, sizeof J, .8f, .9f) || !le_("JOGO.DAT", &J2) || memcmp(&J, &J2, sizeof J)) { salvaPasso = 4; return 0; }
    salvaPasso = 5; if (!certo_("JOGO2.DAT", &J, sizeof J, .9f, 1) || !le_("JOGO2.DAT", &J2) || memcmp(&J, &J2, sizeof J)) { salvaPasso = 5; return 0; }
    { void *statsPack(int *); int n; void *d = statsPack(&n); certo_("STATS.DAT", d, n, 1, 1); d = storySaveData(&n); certo_("STORY.DAT", d, n, 1, 1); } /* the game itself is already safe */
    salvaPasso = 0; return 1;
}
int salvaJogo(int sala) { /* 1 = salvo; 0 = sem cartao ou falhou. O aviso aparece antes da primeira gravacao e fica pelo menos 2 s */
    int r; salvando = 1; salvaT0 = ciclos(); passo_(0); passo_(0); r = salvaJogo_(sala); while ((ciclos() - salvaT0) / 294912000.0f < 2) passo_(salvaF); salvando = 0; return r;
}
/* o que ha no cartao, para o menu de pausa: 1 = da para carregar (s descreve), 0 = nao ha (s diz por que) */
int salvaEspia(char *s) {
    extern const char *DIAS[7];
    if (!temCartao()) { strcpy(s, cartao_[0] != MC_TYPE_PS2 ? "No memory card" : "Card not ready"); return 0; }
    if (!le_("JOGO.DAT", &J2) && !le_("JOGO2.DAT", &J2)) { strcpy(s, "No saved game"); return 0; }
    sprintf(s, "%s %02d:%02d  $%d", DIAS[(J2.dia & 255) % 7], J2.minutos / 60 % 24, J2.minutos % 60, J2.dinheiro); return 1;
}
int carregaJogo(void) { /* sala onde dormiu (o jogo comeca nela) ou -1 */
    if (!temCartao()) return -1;
    if (!le_("JOGO.DAT", &J) && !le_("JOGO2.DAT", &J)) return -1;
    minutos = J.minutos % 1440; diaSemana = (J.dia & 255) % 7; if (J.dia >> 9 & 1) { telaFormato(J.dia >> 8 & 1); aaModo = (J.dia >> 10 & 3) % 3; efeitoBloom = !(J.dia >> 12 & 1); vibraLiga = !(J.dia >> 13 & 1); } dinheiro = J.dinheiro; vida = J.vida > 0 ? J.vida : 100; colete = J.colete; armasTem = J.armas | 2;
    { int a; for (a = 1; a < 17; a++) if (armasTem >> a & 1) armasEnche(a); }
    { void roupaVolta(const u8 *r); if (J.roupa == 1 || (J.roupa >= 0 && *(u8 *)J.res != 0xA5)) persRoupa(J.roupa); roupaVolta((u8 *)J.res); }
    { void *statsPack(int *); void statsUnpack(int); int n, fd, r; void *d = statsPack(&n); memset(d, 0, n); mcOpen(0, 0, PASTA "/STATS.DAT", sceMcFileAttrReadable); fd = sync_(); r = 0; if (fd >= 0) { mcRead(fd, d, n); r = sync_(); mcClose(fd); sync_(); } statsUnpack(r); d = storySaveData(&n); memset(d, 0, n); mcOpen(0, 0, PASTA "/STORY.DAT", sceMcFileAttrReadable); fd = sync_(); r = 0; if (fd >= 0) { mcRead(fd, d, n); r = sync_(); mcClose(fd); sync_(); } if (r != n) memset(d, 0, n); storyLoaded(); }
    return J.sala;
}

/* teste (cartao do emulador de teste, sem formato): formata, salva, muda tudo e carrega de volta */
int salvaTeste(char *s) { extern int stat_[]; int st_ = stat_[1]; int o, r, a, b, c_, d; temCartao(); r = cartao_[3]; if (r == -2) { mcFormat(0, 0); o = sprintf(s, "formatou %d; ", sync_()); temCartao(); } else o = 0;
    o += sprintf(s + o, "tipo %d livre %d formato %d r %d; ", cartao_[0], cartao_[1], cartao_[2], cartao_[3]); minutos = 777; dinheiro = 4321; extern int veste[5]; int roupaCasa(void), v0, v1, v2; roupaCasa(); st_ += 1234; stat_[1] = st_; v0 = veste[0]; veste[0] = 2; int aa_ = aaModo, aaV; aaModo = 2; a = salvaJogo(15); aaModo = 0; veste[0] = v0; o += sprintf(s + o, "salva %d (passo %d erro %d); ", a, salvaPasso, salvaErro); minutos = 1; dinheiro = 2; stat_[1] = 0; b = carregaJogo(); o += sprintf(s + o, "estatistica %d voltou %d; ", st_, stat_[1]); stat_[1] = st_; aaV = aaModo; aaModo = aa_; c_ = minutos; d = dinheiro; v1 = veste[0]; v2 = roupaCasa(); o += sprintf(s + o, "jaqueta %d, salva 2, voltou %d, vestiu %d; anti-aliasing 2, voltou %d; ", v0, v1, v2, aaV);
    o += sprintf(s + o, "carrega sala %d minutos %d dinheiro %d (erro %d passo %d) bytes %08x %d %d %d sala %d\n", b, c_, d, salvaErro, salvaPasso, *(unsigned *)J.marca, J.versao & 255, J.minutos, J.dinheiro, J.sala);
    { static Jogo L __attribute__((aligned(64))); char t_[48]; memset(&L, 0x5A, sizeof L); a = grava_("JOGO.DAT", &L, sizeof L); minutos = 5; b = carregaJogo(); o += sprintf(s + o, "principal estragado %d: carregou da copia sala %d minutos %d; ", a, b, minutos); c_ = salvaEspia(t_); o += sprintf(s + o, "menu %d \"%s\"\n", c_, t_); salvaJogo(15); } { static const char *A_[] = {"JOGO.DAT", "JOGO2.DAT", "ICONE.ICO", "icon.sys"}; for (r = 0; r < 4; r++) o += sprintf(s + o, "%s modo %x; ", A_[r], modo_(A_[r])); o += sprintf(s + o, "\n"); } return o; }

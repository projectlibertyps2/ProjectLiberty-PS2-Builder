#include "engine.h"
float sens = 1.4f;
static char padb[256] __attribute__((aligned(64)));
int sio2Carrega(void) { static int ok = -1; if (ok < 0) ok = SifLoadModule("rom0:SIO2MAN", 0, 0) >= 0; return ok; } /* o controle e o cartao de memoria usam o mesmo SIO2MAN: carrega uma vez so */
/* vibracao (menu Game: On / Off). Quem bate, atira, cai ou explode chama vibra(forca 0 a 1, segundos); aqui fica so o motor */
int vibraLiga = 1; static float vibF, vibT; static int vibTem; static char vibAntes[6];
void vibra(float f, float s) { if (f > vibF || vibT <= 0) vibF = f; if (s > vibT) vibT = s; }
static void motor(int peq, int gra) { char b[6] = {peq, gra, 0, 0, 0, 0}; if (!vibTem || !memcmp(b, vibAntes, 6)) return; if (padSetActDirect(0, 0, b)) memcpy(vibAntes, b, 6); }
void vibraPara(void) { vibT = vibF = 0; motor(0, 0); } /* tela de carregamento e pausa: nunca deixa o motor ligado */
int vibraTeste(void) { return vibTem << 16 | (u8)vibAntes[1] << 8 | (u8)vibAntes[0]; }
static void vibraAnda(void) {
    extern int tiros, arma, pausado, vida, dirigindo; float carroTreme(void), fogoTreme(void); static int tv, vv; static float ct; float dt = dtQuadro, c = carroTreme(), f = fogoTreme();
    if (tiros != tv) { if (tiros > tv && arma) vibra(arma == 6 ? 1 : .45f, .1f); tv = tiros; }
    if (vida < vv) vibra(.4f + (vv - vida) * .03f, .18f); vv = vida;
    if (c > ct + .01f) vibra(.35f + c * 3, .15f + c * 1.2f); ct = c; if (f > .02f) vibra(.4f + f * 3, .1f);
    if (vibT > 0) vibT -= dt; if (!vibraLiga || pausado || vibT <= 0) { vibF = 0; motor(0, 0); return; }
    { int g = vibF > 1 ? 255 : (int)(vibF * 255); motor(vibF > .4f, vibF < .3f ? 0 : g < 90 ? 90 : g); }
}
int abrePad(void) { if (!sio2Carrega() || SifLoadModule("rom0:PADMAN", 0, 0) < 0) return 0; padInit(0); return padPortOpen(0, 0, padb); }
int padLe(u16 *t) { struct padButtonStatus b; int e = padGetState(0, 0); if ((e != PAD_STATE_STABLE && e != PAD_STATE_FINDCTP1) || !padRead(0, 0, &b)) return 0; *t = 0xFFFF ^ b.btns; return 1; } /* so os botoes, para o PS2 Test */
void anda(void) { static u16 ant = 0; static int modo = 0, calmo = 0; struct padButtonStatus b; int e = padGetState(0, 0); if (e != PAD_STATE_STABLE && e != PAD_STATE_FINDCTP1) return; if (!modo) { padSetMainMode(0, 0, PAD_MMODE_DUALSHOCK, PAD_MMODE_LOCK); modo = 1; return; } if (modo == 1) { modo = 2; if (padInfoAct(0, 0, -1, 0) > 0) { static const char A_[6] = {0, 1, (char)255, (char)255, (char)255, (char)255}; vibTem = padSetActAlign(0, 0, A_) != 0; return; } } vibraAnda(); if (!padRead(0, 0, &b)) return; u16 t = 0xFFFF ^ b.btns, n = t & ~ant; ant = t;
#define EX(v) ((v) > 150 || (v) < 106 ? ((v) - 128) / 128.0f : 0)
    float lx = EX(b.ljoy_h), ly = EX(b.ljoy_v), rx = EX(b.rjoy_h), ry = EX(b.rjoy_v); if (!calmo) { calmo = !lx && !ly && !rx && !ry; return; } if (n & PAD_SELECT) terceira ^= 1; if (terceira) persAnda(lx, ly, rx, ry, t); else cameraMove(lx, ly, rx, ry, t); if (!terceira && (n & PAD_TRIANGLE)) { extern int minutos; noite ^= 1; minutos = noite ? 23 * 60 : 12 * 60; } if ((n & PAD_SQUARE) && !terceira) usaFog ^= 1; }

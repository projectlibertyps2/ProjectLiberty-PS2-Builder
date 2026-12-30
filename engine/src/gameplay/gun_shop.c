/* lojas de armas: as salas de verdade do jogo (gunchinatown e gunshop, salas 21 e 22 em interiors.c), nas tres portas do mapa (Chinatown, Broker, Alderney).
   Dentro, no balcao, Triangulo abre a lista: comprar a arma (passa a aparecer na troca de armas) ou encher o pente. */
#include "../character/model.h"
#include "weapon_info.h"
extern int dinheiro, armasTem, arma; void armasEnche(int a); int naCalcada(float x, float z, float ref, float *y); void brilho(float x, float y, float z, float r, int R, int G, int B, int a);
static const struct { const char *nome; } L[] = {{"Chinatown gun shop"}, {"Gun shop"}};
static const u8 STOCK[] = {W_PISTOL, W_DEAGLE, W_UZI, W_MP5, W_SHOTGUN, W_BARETTA, W_AK47, W_M4, W_PSG1, W_M40, W_ROCKET, W_GRENADE, W_MOLOTOV, W_BAT}; /* what gunlockup.sco sells, at its prices; the last line refills the weapon in the hand */
#define NI ((int)sizeof STOCK + 1)
static const char *itemName(int i) { return i < NI - 1 ? WEAPON(STOCK[i])->name : "Ammo for this weapon"; } static int itemPrice(int i) { return i < NI - 1 ? WEAPON(STOCK[i])->price : WEAPON(arma)->ammo; }
static int aberto = -1, sel; static const char *avisoA; static float tAviso;
static int perto(void) { int salaDentro(void); void salaBalcao(float *, float *); float bx, bz; int d = salaDentro(); if (!interior || (d != 21 && d != 22)) return -1; salaBalcao(&bx, &bz); static const float V[2][2] = {{2.4f, -3.5f}, {2.4f, 2.9f}}; float vx = V[d - 21][0], vz = -V[d - 21][1]; /* o vendedor, no canto da TV */
    return (px - bx) * (px - bx) + (pz - bz) * (pz - bz) < 2.6f * 2.6f || (px - vx) * (px - vx) + (pz - vz) * (pz - vz) < 2.2f * 2.2f ? d - 21 : -1; } /* nas mesas ou perto do vendedor */
int armariaAberta(void) { return aberto >= 0; }
int armariaAnda(u16 novo, int aPe) {
    if (tAviso > 0) tAviso -= dtQuadro;
    if (aberto >= 0) {
        if (novo & PAD_DOWN) { sel = (sel + 1) % NI; som("menu_mexe", 70); } if (novo & PAD_UP) { sel = (sel + NI - 1) % NI; som("menu_mexe", 70); }
        if (novo & PAD_CIRCLE) aberto = -1;
        else if (novo & PAD_CROSS) { int a = sel < NI - 1 ? STOCK[sel] : 0, pr = itemPrice(sel); tAviso = 2.5f;
            if (!a && !WEAPON(arma)->ammo) avisoA = "Pick a weapon first";
            else if (a && (armasTem >> a & 1)) avisoA = "You already have it";
            else if (dinheiro < pr) avisoA = "Not enough money";
            else { dinheiro -= pr; som("dinheiro", 80); if (a) { armasTem |= 1 << a; armasEnche(a); avisoA = "Bought. Switch weapons with left/right"; } else { armasEnche(arma); avisoA = "Weapon reloaded"; } } }
        return 1;
    }
    if (aPe && (novo & PAD_TRIANGLE) && perto() >= 0) { aberto = perto(); sel = 0; som("menu_ok", 70); return 1; }
    return 0;
}
void armariaDesenha(void) {
    int i; float e = LARG / 512.0f; char s[48];
    if (!interior) return;
    if (aberto >= 0) {
        caixa(LARG - 290 * e, 100, 268 * e, 40 + NI * 20, 0x68); escreve(LARG - 274 * e, 110, 1.0f * e, 0x8040c8ff, L[aberto].nome);
        for (i = 0; i < NI; i++) { if (i == sel) retangulo(LARG - 282 * e, 136 + i * 20, 252 * e, 19, 210, 130, 30, 0x60); escreve(LARG - 272 * e, 139 + i * 20, .8f * e, (i < NI - 1 && (armasTem >> STOCK[i] & 1)) ? 0x80505050 : 0x80808080, itemName(i)); sprintf(s, "$%d", itemPrice(i)); escreve(LARG - (40 + larguraTexto(s) * .8f) * e, 139 + i * 20, .8f * e, 0x80609860, s); }
        escreve(LARG - 274 * e, 142 + NI * 20, .8f * e, 0x80606060, "X: buy     O: leave");
    } else if (perto() >= 0) { const char *q = "Triangle: buy weapons"; texto(LARG / 2 - larguraTexto(q) / 2, ALT - 122, q); }
    if (tAviso > 0 && avisoA) texto(LARG / 2 - larguraTexto(avisoA) / 2, ALT - 150, avisoA);
}

#include "engine.h"
/* avioes do aeroporto Francis: jatos do GTA IV (ec_jet, minigame.ide) dando voltas no ceu; os parados ja vem no mapa.
   A malha (INT13.DAT, formato das salas) so e lida, e as texturas so sobem para a VRAM, quando o jogador chega perto do aeroporto. */
void malhaObjeto(u8 *base, int np, float y0, const float *W); int texNovo(void);
static const float AV[][4] = { /* x, altura, z, rumo */
    {2549.5f, 5.00f, -25.3f, -0.865f}, {2467.6f, 5.00f, -102.7f, -0.500f}, {2443.7f, 5.00f, -117.7f, -0.637f}, {2423.0f, 5.01f, -141.8f, -0.463f},
    {2530.5f, 5.00f, -40.9f, -0.893f}, {2518.1f, 5.00f, -63.8f, -0.884f}, {2538.4f, 5.00f, 426.6f, -1.970f}};
#define NAV_ (int)(sizeof AV / sizeof AV[0])
#define CX 2490.0f
#define CZ 150.0f
static u8 *dados, *malhaA; static int npA, texN, tex0 = -1; static float y0A, tVoo;
static void abre(void) {
    u32 *cab, j; u8 *p; if (dados || !(dados = leTudo("INT13.DAT"))) return; cab = (u32 *)dados; p = dados + 32; texN = cab[7];
    if (tex0 < 0) { tex0 = texNovo(); for (j = 1; j < (u32)texN; j++) texNovo(); }
    for (j = 0; j < (u32)texN; j++) { TexD *x = (TexD *)p; x->id = tex0 + j; p += texPega(x); manda(); }
    { u32 *c_ = (u32 *)p; Parte *q; npA = c_[1]; y0A = ((float *)c_)[3]; malhaA = p + 32; q = (Parte *)malhaA; for (j = 0; j < (u32)npA; j++) q[j].tex += tex0; }
}
static void fecha(void) {
    u8 *p; int j; if (!dados) return; espera(); p = dados + 32;
    for (j = 0; j < texN; j++) { TexD *x = (TexD *)p; texSolta(x->id); p += (sizeof(TexD) + x->w * x->h / 2 + 15) & ~15; }
    free(dados); dados = malhaA = 0;
}
void avioesAnda(float dt) { float dx = px - CX, dz = pz - CZ, d2 = dx * dx + dz * dz; tVoo += dt; if (!interior && d2 < 1300 * 1300) abre(); else if (interior || d2 > 1400 * 1400) fecha(); }
static void poe(float x, float y, float z, float r) { float c = cosf(r), s = -sinf(r), W[12] = {c, 0, s, x, 0, 1, 0, y, -s, 0, c, z}, a = x - cx, b = z - cz; if (a * a + b * b > 1300 * 1300) return; malhaObjeto(malhaA, npA, y0A, W); }
void avioesDesenha(void) {
    int k; float a; if (!malhaA || interior) return;
    (void)k; /* os jatos parados (AV) ja vem no mapa convertido: aqui so os que voam */
    a = tVoo * 2 * PI / 75; /* um jato contornando o aeroporto: 75 s por volta, a 700 m do centro e 230 m de altura; o nariz segue a curva */
    poe(CX + 700 * sinf(a), 230, CZ + 700 * cosf(a), atan2f(cosf(a), sinf(a))); /* poe() gira ao contrario (giro do GTA) */
    a = -tVoo * 2 * PI / 110 + 2.2f; /* outro, mais alto e mais longe, no sentido contrario */
    poe(CX + 900 * sinf(a), 380, CZ + 900 * cosf(a), atan2f(-cosf(a), -sinf(a)));
}
int avioesEstado(char *s) { return sprintf(s, "avioes: dados %d malha %d partes %d tex %d texbase %d\n", dados != 0, malhaA != 0, npA, texN, tex0); }
void avioesOnde(float *x, float *y, float *z) { float a = tVoo * 2 * PI / 75; *x = CX + 700 * sinf(a); *y = 230; *z = CZ + 700 * cosf(a); }

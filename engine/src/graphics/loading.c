/* live loading screens: carregando() is called from inside the reads and moves the picture while the game loads.
   r87: opening = the original screens in their two layers (city behind, character in front) with the original movement; going in and out of places = the picture on
   the screen fades while the reading has already begun, then the name of the place. Nothing here waits for an animation */
#include "engine.h"
#define BLOCO_LOAD 15296 // end of the video memory: city 512 blocks, character 512, palettes 4 + 4; textures already loaded are not touched
#define DURA 8.0f
#define TELA 264320 /* bytes of a screen in LOAD.DAT */
static u8 *dados; static int n, atual, ativo, fb, sumindo, temTitulo; static u32 desde, ultimo, mb0, comeco; const char *cargaLugar; /* name of the place being loaded */
void arteJa(int, int); void titulo(float, float, float, u32, const char *); float larguraTitulo(const char *);
#define XY(x, y) ((u64)(u32)((2048 - LARG / 2 + (x)) * 16) | (u64)(u32)((2048 - ALT / 2 + (y)) * 16) << 16)
static void alvo(int qual) {
    u64 xa = (2048 - LARG / 2) * 16, ya = (2048 - ALT / 2) * 16; cabe(12); ad(9);
    REG(0x4C, (u64)(qual ? 56 : 0) | (8ull << 16) | (0x0Aull << 24)); REG(0x4E, 112ull | (1ull << 24) | (1ull << 32)); REG(0x18, xa | (ya << 32)); REG(0x40, ((u64)(LARG - 1) << 16) | ((u64)(ALT - 1) << 48)); REG(0x1A, 1); REG(0x46, 1); REG(0x47, (1ull << 16) | (1ull << 17)); REG(0x3F, 0); REG(0x42, 0x44);
}
static void preto(int alfa) { cabe(8); ad(4); REG(0x00, 6 | (alfa < 128 ? 1 << 6 : 0)); REG(0x01, (u64)alfa << 24 | 0x3f80000000000000ull); REG(0x05, XY(0, 0)); REG(0x05, XY(LARG, ALT)); }
/* one layer of the screen; v = 8 numbers of the original table: position of the middle, movement, size, growth (of the screen; per 20 ms) */
static void camada(int bl, int tbw, int tw, int th, int pal, const float *v, float t, int luz, int recorte) {
    float k = t / .02f, w = (v[4] + v[6] * k) * LARG, h = (v[5] + v[7] * k) * ALT, x = (v[0] + v[2] * k) * LARG - w / 2, y = (v[1] + v[3] * k) * ALT - h / 2; int U = (1 << tw) * 16, V = (1 << th) * 16;
    cabe(13); ad(10); REG(0x3F, 0); REG(0x06, (u64)bl | ((u64)tbw << 14) | (0x13ull << 20) | ((u64)tw << 26) | ((u64)th << 30) | (1ull << 34) | ((u64)pal << 37) | (1ull << 61)); REG(0x14, (1ull << 5) | (1ull << 6)); REG(0x08, 5);
    REG(0x00, 6 | (1 << 4) | (1 << 8) | (recorte << 6)); REG(0x01, (u64)luz | (u64)luz << 8 | (u64)luz << 16 | 0x3f80000080000000ull); REG(0x03, 8 | 8 << 16); REG(0x05, XY(x, y)); REG(0x03, (u64)(U - 8) | (u64)(V - 8) << 16); REG(0x05, XY(x + w, y + h));
}
static void mostra(void) { manda(); espera(); graph_wait_vsync(); graph_set_framebuffer_filtered(fb ? 56 * 2048 : 0, 512, 0x0A, 0, 0); fb ^= 1; }
static void envia(int i) {
    u8 *d = dados + 16 + i * TELA + 128; int y;
    for (y = 0; y < 256; y += 128) { sobe(BLOCO_LOAD + y / 64 * 128, 8, 0x13, 512, 128, d + 2048 + y * 512, 65536); manda(); espera(); }
    for (y = 0; y < 512; y += 128) { sobe(BLOCO_LOAD + 512 + y / 64 * 64, 4, 0x13, 256, 128, d + 2048 + 131072 + y * 256, 32768); manda(); espera(); }
    sobe(BLOCO_LOAD + 1024, 1, 0, 16, 16, d, 1024); sobe(BLOCO_LOAD + 1028, 1, 0, 16, 16, d + 1024, 1024); manda(); espera();
}
static float seg(void) { return (ciclos() - desde) / 294912000.0f; }
/* thin line at the place of the bar of the original (loading never knows how much is left: the light only runs) */
static void barra(int a) {
    float e = LARG / 512.0f, w = 74 * e, x = LARG * (tela169 ? .929f : .905f) - w, y = ALT * .935f, t = fmodf((ciclos() - comeco) / 294912000.0f, 1.5f) / 1.5f, m = w * .34f, p0 = (w + m) * t - m, p1 = p0 + m; if (p0 < 0) p0 = 0; if (p1 > w) p1 = w;
    retangulo(x, y, w, 3, 70, 74, 80, a / 2); if (p1 > p0) retangulo(x + p0, y, p1 - p0, 3, 188, 130, 74, a);
}
static void quadroCarga(float saida) {
    char s[64]; float u = seg(), e = LARG / 512.0f; int img = dados && n, a = (int)(128 * saida);
    if (sumindo > 0) { /* the last picture of the game darkens in place; both pages, whichever is on the screen */
        int k; for (k = 0; k < 2; k++) { alvo(k); preto(48); } manda(); espera(); sumindo--; desde = ultimo = ciclos(); pulso++; somLoadingAnda(); return; }
    if (img && u > DURA) { atual = (atual + 1) % n; envia(atual); desde = ciclos(); u = 0; }
    alvo(fb); preto(128);
    if (img) { const float *v = (float *)(dados + 16 + atual * TELA) + (tela169 ? 16 : 0); float b = u < .6f ? u / .6f : u > DURA - .5f ? (DURA - u) / .5f : 1; if (b < 0) b = 0; b *= saida;
        camada(BLOCO_LOAD, 8, 9, 8, BLOCO_LOAD + 1024, v, u, (int)(128 * b), 0); camada(BLOCO_LOAD + 512, 4, 8, 9, BLOCO_LOAD + 1028, v + 8, u, (int)(128 * b), 1); }
    else if (cargaLugar && *cargaLugar && temTitulo) { float b = u < .25f ? u / .25f : 1, X = LARG * (tela169 ? .929f : .905f); int c = (int)(150 * b * saida); titulo(X - larguraTitulo(cargaLugar) * 1.05f * e, ALT * .935f - 42, 1.05f * e, (u32)c | (u32)c << 8 | (u32)c << 16 | 0x80000000u, cargaLugar); }
    if (fonteOk || img) barra(a);
    if (saida > .6f && fonteOk && (mostraFps || errosDisco)) { sprintf(s, "%.1f MB", (bytesLidos - mb0) / 1048576.0f); escreve(24 * e, ALT - 52, .7f * e, 0x80505050, s); if (errosDisco) { extern int discoErro; extern u32 discoSetor; sprintf(s, "Disk: %d retries (%d @ %u)", errosDisco, discoErro, (unsigned)discoSetor); escreve(24 * e, ALT - 34, .7f * e, 0x804060a0, s); } }
    mostra(); ultimo = ciclos(); pulso++; somLoadingAnda();
}
void carregando(void) { static int dentro; if (!ativo || dentro || ciclos() - ultimo < 294912000u / 20) return; dentro = 1; quadroCarga(1); dentro = 0; }
/* imagens = 1 only when the game opens; the other loads show the name of the place */
void cargaInicia(int imagens) {
    { void vibraPara(void); vibraPara(); }
    if (ativo) return;
    etapa("loading"); mb0 = bytesLidos; n = 0; temTitulo = 0; if (!imagens && cargaLugar) { arteJa(0, 0); temTitulo = 1; } manda(); espera(); desde = comeco = ciclos(); ativo = 1; carregaRapido = 1; sumindo = !imagens && resModo == 0 && quadroN > 2 ? 7 : 0; quadroCarga(1); if (!sumindo) quadroCarga(1); somCarga(1);
    if (imagens && texReserva(1)) { dados = leTudo("LOAD.DAT"); if (dados && ((u32 *)dados)[1] == 2) { atual = ciclos() % *(u32 *)dados; envia(atual); n = *(u32 *)dados; desde = ciclos(); } else { free(dados); dados = 0; } }
}
void cargaFim(void) {
    int k; if (!ativo) return;
    if (dados) while (seg() < 2.2f && ciclos() - comeco < 294912000u * 5) quadroCarga(1);
    sumindo = 0; for (k = 8; k >= 0; k--) quadroCarga(k / 9.0f);
    ativo = 0; carregaRapido = 0; free(dados); dados = 0; n = 0; cargaLugar = 0; texReserva(0); somCarga(0);
}
int cargaAtiva(void) { return ativo; }

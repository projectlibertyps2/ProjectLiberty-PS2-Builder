/* pecas simples feitas pelo motor (caixa, bola, cilindro, disco), pintadas por uma paleta de 16 cores: quiosque e heliponto do cais, palco e objetos dos shows.
   Espaco da peca: x direita, y frente, z cima; a matriz L leva ao mundo (3 linhas: x, y, z), como nos veiculos. */
#include "shapes.h"
#define FV 3000
#define FT 3200
static float v_[FV][6]; static u16 t_[FT][4]; static int nv_, nt_, tex_ = -1;
static u8 td_[16 + 64 + 128] __attribute__((aligned(64)));
/* 0 branco 1 preto 2 vermelho 3 vinho 4 dourado 5 laranja 6 amarelo 7 verde 8 azul 9 azul-escuro 10 roxo 11 madeira 12 madeira escura 13 cinza 14 cinza-claro 15 creme */
static const u8 COR[16][3] = {{238, 236, 228}, {20, 20, 24}, {196, 34, 34}, {92, 16, 30}, {214, 164, 58}, {226, 112, 32}, {236, 208, 62}, {48, 150, 76}, {44, 104, 200}, {22, 34, 78}, {120, 48, 150}, {140, 92, 52}, {78, 48, 28}, {96, 98, 104}, {168, 170, 176}, {224, 204, 164}};
void formasInicia(void) {
    TexD *d = (TexD *)td_; int i, x, y; memset(td_, 0, sizeof td_); d->id = tex_ = texNovo(); d->w = d->h = 16;
    for (i = 0; i < 16; i++) { d->pal[i * 4] = COR[i][0]; d->pal[i * 4 + 1] = COR[i][1]; d->pal[i * 4 + 2] = COR[i][2]; d->pal[i * 4 + 3] = 128; }
    for (y = 0; y < 16; y++) for (x = 0; x < 16; x += 2) { int c = (y >> 2) * 4 + (x >> 2); d->px[y * 8 + x / 2] = c | c << 4; }
    texPega(d); manda(); espera();
}
static int vert(float x, float y, float z, int c, float l) { float *q; if (nv_ >= FV) return FV - 1; q = v_[nv_]; q[0] = x; q[1] = y; q[2] = z; q[3] = ((c & 3) * 4 + 2) / 16.0f; q[4] = ((c >> 2) * 4 + 2) / 16.0f; q[5] = l; return nv_++; }
static void tri(int a, int b, int c) { u16 *q; if (nt_ >= FT) return; q = t_[nt_++]; q[0] = a; q[1] = b; q[2] = c; q[3] = 0; }
static void face(const float *a, const float *b, const float *c, const float *d, int cor, float l) { int i = vert(a[0], a[1], a[2], cor, l); vert(b[0], b[1], b[2], cor, l); vert(c[0], c[1], c[2], cor, l); vert(d[0], d[1], d[2], cor, l); tri(i, i + 1, i + 2); tri(i, i + 2, i + 3); }
void fComeca(void) { nv_ = nt_ = 0; }
void fCaixa(float x0, float y0, float z0, float x1, float y1, float z1, int c) {
    float p[8][3]; int i; for (i = 0; i < 8; i++) { p[i][0] = i & 1 ? x1 : x0; p[i][1] = i & 2 ? y1 : y0; p[i][2] = i & 4 ? z1 : z0; }
    face(p[4], p[5], p[7], p[6], c, 1.1f); face(p[0], p[1], p[3], p[2], c, .5f); face(p[0], p[1], p[5], p[4], c, .85f); face(p[2], p[3], p[7], p[6], c, .85f); face(p[0], p[2], p[6], p[4], c, .7f); face(p[1], p[3], p[7], p[5], c, .7f);
}
void fPlaca(const float *a, const float *b, const float *c, const float *d, int cor, float l) { face(a, b, c, d, cor, l); }
/* tronco de cone em pe; a tampa de cima entra se tampa != 0 */
void fCilindro(float x, float y, float z0, float z1, float r0, float r1, int n, int tampa, int c) {
    int i, b = nv_; for (i = 0; i < n; i++) { float a = i * 2 * PI / n, s = sinf(a), o = cosf(a), l = .82f + .2f * s; vert(x + s * r0, y + o * r0, z0, c, l); vert(x + s * r1, y + o * r1, z1, c, l); }
    for (i = 0; i < n; i++) { int j = (i + 1) % n; tri(b + i * 2, b + j * 2, b + i * 2 + 1); tri(b + j * 2, b + j * 2 + 1, b + i * 2 + 1); }
    if (tampa) fDisco(x, y, z1, 0, r1, n, c);
}
void fDisco(float x, float y, float z, float r0, float r1, int n, int c) {
    int i, b = nv_; for (i = 0; i < n; i++) { float a = i * 2 * PI / n, s = sinf(a), o = cosf(a); vert(x + s * r0, y + o * r0, z, c, 1.05f); vert(x + s * r1, y + o * r1, z, c, 1.05f); }
    for (i = 0; i < n; i++) { int j = (i + 1) % n; tri(b + i * 2, b + j * 2, b + i * 2 + 1); tri(b + j * 2, b + j * 2 + 1, b + i * 2 + 1); }
}
void fBola(float x, float y, float z, float r, int c) {
    int i, j, b = nv_; for (j = 0; j <= 4; j++) for (i = 0; i < 8; i++) { float a = i * PI / 4, e = j * PI / 4, s = sinf(e); vert(x + sinf(a) * s * r, y + cosf(a) * s * r, z + cosf(e) * r, c, .85f + .3f * cosf(e)); }
    for (j = 0; j < 4; j++) for (i = 0; i < 8; i++) { int k = (i + 1) & 7; tri(b + j * 8 + i, b + j * 8 + k, b + j * 8 + 8 + i); tri(b + j * 8 + k, b + j * 8 + 8 + k, b + j * 8 + 8 + i); }
}
/* vara entre dois pontos quaisquer */
void fVara(float ax, float ay, float az, float bx, float by, float bz, float r0, float r1, int n, int c) {
    float d[3] = {bx - ax, by - ay, bz - az}, u[3], w[3], l; int i, b = nv_; if (fabsf(d[2]) > .7f * sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2])) { u[0] = d[2]; u[1] = 0; u[2] = -d[0]; } else { u[0] = -d[1]; u[1] = d[0]; u[2] = 0; }
    l = 1 / (sqrtf(u[0] * u[0] + u[1] * u[1] + u[2] * u[2]) + 1e-6f); for (i = 0; i < 3; i++) u[i] *= l; w[0] = d[1] * u[2] - d[2] * u[1]; w[1] = d[2] * u[0] - d[0] * u[2]; w[2] = d[0] * u[1] - d[1] * u[0]; l = 1 / (sqrtf(w[0] * w[0] + w[1] * w[1] + w[2] * w[2]) + 1e-6f); for (i = 0; i < 3; i++) w[i] *= l;
    for (i = 0; i < n; i++) { float a = i * 2 * PI / n, s = sinf(a), o = cosf(a), x = u[0] * s + w[0] * o, y = u[1] * s + w[1] * o, z = u[2] * s + w[2] * o, q = .85f + .2f * z; vert(ax + x * r0, ay + y * r0, az + z * r0, c, q); vert(bx + x * r1, by + y * r1, bz + z * r1, c, q); }
    for (i = 0; i < n; i++) { int j = (i + 1) % n; tri(b + i * 2, b + j * 2, b + i * 2 + 1); tri(b + j * 2, b + j * 2 + 1, b + i * 2 + 1); }
}
void fMatriz(float *L, float x, float y, float z, float r) { float s = sinf(r), c = cosf(r); float R[12] = {-c, s, 0, x, 0, 0, 1, y, s, c, 0, z}; memcpy(L, R, sizeof R); }
void fMostra(const float *L) { if (tex_ < 0 || !nt_) return; cortaV = &v_[0][0]; projeta(L, &v_[0][0], 6, nv_, 1); triTela(tex_, nt_, &t_[0][0], -3); cortaV = 0; }

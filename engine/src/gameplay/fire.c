/* granada, foguete, explosao e fogo. Imagens e sons vem da copia do jogador (FOGO.DAT, SOM.DAT) */
#include "../character/model.h"
#include "stats.h"
extern int vida; int pedAlvo(int i, float *x, float *y, float *z); int copAlvo(int i, float *x, float *y, float *z); int bandidoAlvo(int i, float *x, float *y, float *z);
void pedFere(int i, int dano, int bala); void copFere(int i, int dano); void bandidoFere(int i, int dano); void jogadorApanha(int dano);
void carroBate(int i, float forca, float wx, float wz); void carroLanca(int i, float vx, float vz); int carrosN(void); void carroEstado(int i, float *x, float *z, float *vx, float *vz); float carroAltura(int i);
void quadroFogo(int tex, int q, float x, float y, float z, float raio, u32 rgba, int soma); void foguetePoe(float x, float y, float z, float r);
void carroMorre(int i); float carroDanoDe(int i); float carroRumoDe(int i); void jogadorCarroExplode(void);
typedef struct { int tipo; float x, y, z, vx, vy, vz, t, gira; } Bomba; typedef struct { float x, y, z, t, dur, tam; int carro; } Fogo; typedef struct { float x, y, z, t; } Estouro;
#define NB 4
#define NF 10
static Bomba B[NB]; static Fogo F[NF]; static Estouro E[4]; static int queima[32]; int explosoes; static float treme, tCadeia; static int cadeia; /* um carro pode acender outro, mas a fila para ai */
float fogoTreme(void) { return treme; } void fumacaPoe(float x, float y, float z);
void socorroChama(int q, float x, float z); void soltosEmpurra(float x, float y, float z, float vx, float vz); void pedArremessa(int i, float dx, float dz, float f);
static void fogoPoe(float x, float y, float z, float dur, float tam, int carro) { int i, m = 0; socorroChama(1, x, z); for (i = 0; i < NF; i++) if (F[i].dur - F[i].t < F[m].dur - F[m].t) m = i; F[m] = (Fogo){x, y, z, 0, dur, tam, carro}; }
void veiculosExplode(float x, float y, float z);
/* r76: corpo, moto ou o que for jogado longe: gravidade, parede e chao. v: velocidade. Devolve 1 enquanto esta no ar */
int voa(float *x, float *y, float *z, float *v, float dt) {
    float nx = *x + v[0] * dt, nz = *z + v[2] * dt, bx = nx, bz = nz, g; if (dt <= 0) return v[1] != 0;
    if (v[0] * v[0] + v[2] * v[2] > .0004f) { paredes(&bx, *y + .1f, &bz); if (fabsf(bx - nx) + fabsf(bz - nz) > .01f) { v[0] *= -.25f; v[2] *= -.25f; } *x = bx; *z = bz; }
    g = chao(*x, *z, *y + .7f); if (g < -1e8f) { if (v[1] == 0) { v[0] = v[2] = 0; return 0; } g = *y > 0 ? 0 : -3; }
    if (v[1] != 0 || *y - g > .35f) { v[1] -= 13 * dt; *y += v[1] * dt; if (*y > g) { if (v[1] == 0) v[1] = -.01f; return 1; } *y = g; v[1] = 0; v[0] *= .55f; v[2] *= .55f; return 0; }
    *y = g; { float k = expf(-3.5f * dt); v[0] *= k; v[2] *= k; if (v[0] * v[0] + v[2] * v[2] < .01f) v[0] = v[2] = 0; } return 0;
}
void pedArremessa(int i, float dx, float dz, float f), copArremessa(int i, float dx, float dz, float f), bandidoArremessa(int i, float dx, float dz, float f), objetosJoga(float x, float y, float z, float raio); void carroVoa(int i, float dx, float dz, float f); int motosPerto(float x, float y, float z, float r);
void objectsBlast(float x, float y, float z, float r); extern int hurtKind; static void blast(float x, float y, float z); void explode(float x, float y, float z) { int k = hurtKind; hurtKind = 2; blast(x, y, z); hurtKind = k; }
static void blast(float x, float y, float z) { objectsBlast(x, y, z, 7); statAdd(ST_EXPLOSIONS, 1);
    veiculosExplode(x, y, z); { int anniPerto(float, float, float, float); void anniFere(int); if (anniPerto(x, y, z, 6)) anniFere(700); }
    static const int Q_[3] = {18, 3, 24}; int t, i, m = 0; float a, b, c, d = sqrtf((x - px) * (x - px) + (y - py) * (y - py) + (z - pz) * (z - pz)); explosoes++;
    for (i = 1; i < 4; i++) if (E[i].t > E[m].t || E[i].t <= 0) m = i; E[m] = (Estouro){x, y + .9f, z, .001f}; som("explosao", (int)(120 * (d > 70 ? 0 : 1 - d / 75))); if (d < 40) treme = .5f * (1 - d / 40);
    for (i = 0; i < 3; i++) { float ang = i * 2.1f + x, g = chao(x + sinf(ang) * 1.3f, z + cosf(ang) * 1.3f, y + 1); if (g > -1e8f) fogoPoe(x + sinf(ang) * 1.3f, g, z + cosf(ang) * 1.3f, 5 + i * 1.5f, .8f, -1); }
    for (t = 0; t < 3; t++) for (i = 0; i < Q_[t]; i++) if (t == 0 ? pedAlvo(i, &a, &b, &c) : t == 1 ? copAlvo(i, &a, &b, &c) : bandidoAlvo(i, &a, &b, &c)) { float q = sqrtf((a - x) * (a - x) + (b - y) * (b - y) + (c - z) * (c - z)); int dano = q < 7 ? (int)(150 * (1 - q / 8)) : 0; if (!dano) continue; float f_ = 1 - q / 7.5f; if (t == 0) pedFere(i, dano, 1); else if (t == 1) copFere(i, dano); else bandidoFere(i, dano); if (t == 0) pedArremessa(i, a - x, c - z, f_); else if (t == 1) copArremessa(i, a - x, c - z, f_); else bandidoArremessa(i, a - x, c - z, f_); }
    { float g_ = chao(x, z, y + .8f); objetosJoga(x, g_ > -1e8f && y - g_ < 2.5f ? g_ : y, z, 6.5f); } /* lixeira, banco, poste, caixa */
    for (i = 0; i < carrosN() && i < 32; i++) { float vx, vz, q; carroEstado(i, &a, &c, &vx, &vz); if (a > 9e5f) continue; b = carroAltura(i); q = sqrtf((a - x) * (a - x) + (c - z) * (c - z)) + .1f; if (q > 8 || fabsf(b - y) > 4) continue; float f = 1 - q / 9; carroBate(i, 22 * f, x, z); carroVoa(i, (a - x) / q, (c - z) / q, f); int carProof(int i); if (q < 5.5f && !queima[i] && cadeia < 4 && !(carProof(i) & 6)) { cadeia++; /* explosao em cadeia: o carro perto pega fogo e explode depois, como no GTA */ queima[i] = 1; fogoPoe(a, b, c, 5.5f, 1.2f, i); } }
    if (d < 8 && !interior) { float f = 1 - d / 8; void jogadorArremessa(float, float, float, int); jogadorArremessa(px - x, pz - z, f, d < 3.6f ? 200 : (int)(130 * f)); }
}
/* r88: a molotov breaks on the first thing it touches: a pool of fire, no blast. Who stands in it burns (the damage of fogoAnda) and is hurt at once */
int molotovs; static void molotov(float x, float y, float z) {
    static const int Q_[3] = {18, 3, 24}; int t, i; float a, b, c, g = chao(x, z, y + .8f); molotovs++; if (g < -1e8f) g = y; { float d = sqrtf((x - px) * (x - px) + (z - pz) * (z - pz)); som("molotov", (int)(110 * (d > 70 ? 0 : 1 - d / 75))); }
    for (i = 0; i < 5; i++) { float r = i ? 1.15f : 0, an = i * PI / 2 + x, u = x + sinf(an) * r, w = z + cosf(an) * r, h = chao(u, w, g + 1); if (h > -1e8f && fabsf(h - g) < 1.2f) fogoPoe(u, h, w, 8 + i, i ? .8f : 1.1f, -1); }
    for (t = 0; t < 3; t++) for (i = 0; i < Q_[t]; i++) if (t == 0 ? pedAlvo(i, &a, &b, &c) : t == 1 ? copAlvo(i, &a, &b, &c) : bandidoAlvo(i, &a, &b, &c)) if ((a - x) * (a - x) + (c - z) * (c - z) < 2.2f * 2.2f && fabsf(b - g) < 1.6f) { if (t == 0) pedFere(i, 35, 1); else if (t == 1) copFere(i, 35); else { hurtKind = 1; bandidoFere(i, 35); hurtKind = 0; } }
    if ((px - x) * (px - x) + (pz - z) * (pz - z) < 2.2f * 2.2f && fabsf(py - g) < 1.6f && dirigindo < 0) jogadorApanha(20);
    for (i = 0; i < carrosN() && i < 32; i++) { float vx, vz; carroEstado(i, &a, &c, &vx, &vz); if (a < 9e5f && (a - x) * (a - x) + (c - z) * (c - z) < 1.9f * 1.9f && fabsf(carroAltura(i) - g) < 2) { void fogoCarro(int); fogoCarro(i); } } }
void bombaSai(int tipo, float x, float y, float z, float vx, float vy, float vz) { int i, m = 0; for (i = 0; i < NB; i++) { if (!B[i].tipo) { m = i; break; } if (B[i].t > B[m].t) m = i; } B[m] = (Bomba){tipo, x, y, z, vx, vy, vz, 0, 0}; }
static int acerta(float x, float y, float z, float r) { static const int Q_[3] = {18, 3, 24}; int t, i; float a, b, c, vx, vz; for (t = 0; t < 3; t++) for (i = 0; i < Q_[t]; i++) if ((t == 0 ? pedAlvo(i, &a, &b, &c) : t == 1 ? copAlvo(i, &a, &b, &c) : bandidoAlvo(i, &a, &b, &c)) && (a - x) * (a - x) + (c - z) * (c - z) < r * r && fabsf(b + .9f - y) < 1.2f) return 1; for (i = 0; i < carrosN(); i++) { carroEstado(i, &a, &c, &vx, &vz); if ((a - x) * (a - x) + (c - z) * (c - z) < 2.2f && fabsf(carroAltura(i) + .7f - y) < 1.1f) return 1; } { int anniPerto(float, float, float, float), heliPerto(float, float, float, float); if (anniPerto(x, y, z, 3.2f) || heliPerto(x, y, z, 2.6f) || motosPerto(x, y, z, 1.0f)) return 1; } return 0; }
void fogoAnda(float dt) {
    int i, k; if ((tCadeia += dt) > 25) { tCadeia = 0; cadeia = 0; } if (treme > 0) treme -= dt * .8f; if (treme < 0) treme = 0;
    for (i = 0; i < NB; i++) { Bomba *b = &B[i]; if (!b->tipo) continue; b->t += dt; b->gira += sqrtf(b->vx * b->vx + b->vz * b->vz) * 1.6f * dt; int n = b->tipo == 2 ? 4 : 2; float h; if (b->tipo == 2) { float v_ = sqrtf(b->vx * b->vx + b->vy * b->vy + b->vz * b->vz), q_ = v_ < 46 ? (v_ + 48 * dt) / v_ : 1; static float tr_; b->vx *= q_; b->vy *= q_; b->vz *= q_; if ((tr_ += dt) > .035f) { tr_ = 0; fumacaPoe(b->x - b->vx * .025f, b->y - b->vy * .025f, b->z - b->vz * .025f); } } h = dt / n;
        for (k = 0; k < n && b->tipo; k++) {
            if (b->tipo != 2) b->vy -= 9.8f * h; float nx = b->x + b->vx * h, ny = b->y + b->vy * h, nz = b->z + b->vz * h, ax = nx, az = nz, g; paredes(&ax, ny - .6f, &az); int parede = fabsf(ax - nx) + fabsf(az - nz) > .01f; g = chao(nx, nz, b->y + .5f);
            if (b->tipo == 2) { if (parede || ny < g + .05f || b->t > 4 || (b->t > .08f && acerta(nx, ny, nz, .5f))) { float x = b->x, y = b->y, z = b->z; b->tipo = 0; explode(x, y - .3f, z); break; } b->x = nx; b->y = ny; b->z = nz; }
            else if (b->tipo == 3) { if (parede || (g > -1e8f && ny < g + .08f) || ny < -8 || (b->t > .12f && acerta(nx, ny, nz, .45f))) { float x = b->x, y = b->y, z = b->z; b->tipo = 0; if (ny >= -8) molotov(x, y, z); break; } b->x = nx; b->y = ny; b->z = nz; }
            else { if (parede) { b->vx *= -.35f; b->vz *= -.35f; } else { b->x = nx; b->z = nz; } b->y = ny; if (g > -1e8f && b->y < g + .06f) { b->y = g + .06f; if (b->vy < -1.2f) som("quica", 60); b->vy *= -.32f; b->vx *= .6f; b->vz *= .6f; } if (b->y < -8) b->tipo = 0; }
        }
        if (b->tipo == 1 && b->t > 2.6f) { float x = b->x, y = b->y, z = b->z; b->tipo = 0; explode(x, y, z); }
    }
    for (i = 0; i < 4; i++) if (E[i].t > 0 && (E[i].t += dt) > 2.2f) E[i].t = 0;
    static float tb; int bite = 0; if ((tb -= dt) < 0) { tb = .5f; bite = 1; } /* who stands in the fire burns twice a second */
    for (i = 0; i < NF; i++) { Fogo *f = &F[i]; if (f->t >= f->dur) continue; f->t += dt;
        if (f->carro >= 0) { float vx, vz; carroEstado(f->carro, &f->x, &f->z, &vx, &vz); if (f->x > 9e5f) { f->t = f->dur; queima[f->carro] = 0; continue; } f->y = carroAltura(f->carro) + .5f; if (f->t >= f->dur) { int c = f->carro; f->carro = -1; queima[c] = 2; carroMorre(c); explode(f->x, f->y, f->z); fogoPoe(f->x, f->y, f->z, 14, 1.3f, -1); if (c == dirigindo) jogadorCarroExplode(); } }
        else { if (bite) { static const int Q_[3] = {18, 3, 24}; int t_, j; float a, b, c; for (t_ = 0; t_ < 3; t_++) for (j = 0; j < Q_[t_]; j++) if ((t_ == 0 ? pedAlvo(j, &a, &b, &c) : t_ == 1 ? copAlvo(j, &a, &b, &c) : bandidoAlvo(j, &a, &b, &c)) && (a - f->x) * (a - f->x) + (c - f->z) * (c - f->z) < .8f && fabsf(b - f->y) < 1) { if (t_ == 0) pedFere(j, 8, 0); else if (t_ == 1) copFere(j, 8); else { hurtKind = 1; bandidoFere(j, 8); hurtKind = 0; } } }
            static float tq; if ((px - f->x) * (px - f->x) + (pz - f->z) * (pz - f->z) < .9f && fabsf(py - f->y) < 1 && dirigindo < 0 && (tq -= dt) < 0) { tq = .5f; vida -= 5; } }
    }
    { static float tEsp; static int espalhou; int ativos = 0, k_ = -1; for (i = 0; i < NF; i++) if (F[i].t < F[i].dur) { ativos++; if (F[i].carro < 0 && F[i].t > 2) k_ = i; } if (!ativos) espalhou = 0;
      if (k_ >= 0 && ativos < 7 && espalhou < 10 && (tEsp += dt) > 2.5f) { float a_ = ciclos() * .001f, nx_ = F[k_].x + sinf(a_) * 2.4f, nz_ = F[k_].z + cosf(a_) * 2.4f, g_ = chao(nx_, nz_, F[k_].y + 1.5f); tEsp = 0; if (g_ > -1e8f && fabsf(g_ - F[k_].y) < 1.2f) { fogoPoe(nx_, g_, nz_, 9, .8f, -1); espalhou++; } } } /* o fogo no chao se espalha devagar (ate 10 chamas novas) */
    for (i = 0; i < 32; i++) if (queima[i] == 2) { float a, c, vx, vz; carroEstado(i, &a, &c, &vx, &vz); if (a > 9e5f) queima[i] = 0; }
}
void fogoCarroNovo(int i) { int k; if (i < 0 || i >= 32) return; queima[i] = 0; for (k = 0; k < NF; k++) if (F[k].carro == i) F[k].t = F[k].dur; }
void fogoCarro(int i) { float x, z, a, b; int carProof(int i); if (i < 0 || i >= 32 || queima[i] || carProof(i) & 2) return; carroEstado(i, &x, &z, &a, &b); queima[i] = 1; fogoPoe(x, carroAltura(i), z, 5.5f, 1.2f, i); }
void carBurned(int i) { if (i >= 0 && i < 32) { fogoCarroNovo(i); queima[i] = 2; } } /* blown up by a script: a wreck at once */
int carroQueima(int i) { return i >= 0 && i < 32 && queima[i] == 2; }
#define NFM 22
static struct { float x, y, z, t; } Fm[NFM]; void fumacaPoe(float x, float y, float z) { int i, m = 0; for (i = 0; i < NFM; i++) if (Fm[i].t <= 0 || Fm[i].t > Fm[m].t) m = i; Fm[m].x = x; Fm[m].y = y; Fm[m].z = z; Fm[m].t = .001f; }
void fogoDesenha(void) {
    { int j; for (j = 0; j < NFM; j++) if (Fm[j].t > 0) { float u = Fm[j].t / .9f; quadroFogo(3, j & 3, Fm[j].x, Fm[j].y + u * .9f, Fm[j].z, .35f + u * .9f, (u32)(100 * (1 - u)) << 24 | 0x707070u, 0); if ((Fm[j].t += dtQuadro) > .9f) Fm[j].t = 0; }
      for (j = 0; j < carrosN() && j < 32; j++) { float d = carroDanoDe(j), x, z, a, b; if (d < .6f || queima[j]) continue; carroEstado(j, &x, &z, &a, &b); if (x > 9e5f) continue; float r = carroRumoDe(j), u = (quadroN % 40) / 40.0f; int e; for (e = 0; e < 2; e++) { float w = u + e * .5f; if (w > 1) w -= 1; quadroFogo(3, (j + e) & 3, x + sinf(r) * 1.5f, carroAltura(j) + .9f + w * 1.5f, z + cosf(r) * 1.5f, .3f + w * .8f, (u32)((d > .85f ? 110 : 60) * (1 - w)) << 24 | (d > .85f ? 0x303030u : 0x909090u), 0); } } }
    int i, k; for (i = 0; i < NB; i++) if (B[i].tipo) { if (B[i].tipo == 2) { float v_ = sqrtf(B[i].vx * B[i].vx + B[i].vy * B[i].vy + B[i].vz * B[i].vz) + .01f, ux = B[i].vx / v_, uy = B[i].vy / v_, uz = B[i].vz / v_; void fogueteVoa(float, float, float, float, float); fogueteVoa(B[i].x, B[i].y, B[i].z, atan2f(ux, uz), asinf(uy)); /* a chama do motor atras do foguete e a luz que ele leva */ quadroFogo(2, quadroN >> 1 & 3, B[i].x - ux * .55f, B[i].y - uy * .55f, B[i].z - uz * .55f, .34f, 0x80808080u, 1); brilho(B[i].x - ux * .4f, B[i].y - uy * .4f, B[i].z - uz * .4f, .45f, 255, 200, 110, 128); brilho(B[i].x - ux * .5f, B[i].y - uy * .5f, B[i].z - uz * .5f, 2.4f, 255, 150, 60, 50); } else { void granadaPoe(float, float, float, float, float, int); granadaPoe(B[i].x, B[i].y, B[i].z, atan2f(B[i].vx, B[i].vz), B[i].gira, B[i].tipo == 3); if (B[i].tipo == 3) { quadroFogo(2, quadroN >> 1 & 3, B[i].x, B[i].y + .12f, B[i].z, .16f, 0x80808080u, 1); brilho(B[i].x, B[i].y, B[i].z, .8f, 255, 160, 70, 50); } } }
    for (i = 0; i < 4; i++) if (E[i].t > 0) { float t = E[i].t, s = t / .62f;
        if (t > .25f) { float u = (t - .25f) / 1.95f; for (k = 0; k < 2; k++) quadroFogo(3, k * 2 + (i & 1), E[i].x + (k ? .8f : -.7f) * (1 + u), E[i].y + u * 4.2f + k * .7f, E[i].z, 2.2f + 2.6f * u, (u32)(110 * (1 - u)) << 24 | 0x484848u, 0); }
        if (s < 1) { int q = (int)(s * 8); quadroFogo(q >> 2, q & 3, E[i].x, E[i].y + s, E[i].z, 2.0f + 2.4f * s, 0x80808080u, 1); if (t < .16f) brilho(E[i].x, E[i].y, E[i].z, 8, 255, 210, 140, 70); }
    }
    for (i = 0; i < NF; i++) { Fogo *f = &F[i]; if (f->t >= f->dur) continue; float v = f->dur - f->t, h = f->tam * (v < 1.5f ? v / 1.5f : f->t < .4f ? f->t / .4f : 1); int q = (int)(f->t * 11) + i;
        quadroFogo(3, i & 3, f->x, f->y + 2.2f * h + .5f, f->z, 1.1f * h, 0x30404040u, 0); quadroFogo(2, q & 3, f->x, f->y + .75f * h, f->z, h, 0x80808080u, 1); if (f->carro >= 0 || f->tam > 1) quadroFogo(2, (q + 2) & 3, f->x + .7f, f->y + .6f * h, f->z + .3f, h * .8f, 0x80808080u, 1); brilho(f->x, f->y + .5f, f->z, 1.7f * h, 255, 140, 50, 26 + (q * 7 & 15)); }
}

/* r77: canhao de agua do caminhao de bombeiros (L1 dirigindo). As gotas saem do teto para onde a camera olha, caem com a gravidade, apagam fogo aos poucos e derrubam quem estiver no caminho */
#define NGOTA 48
static struct { float x, y, z, vx, vy, vz, t, bate; } G[NGOTA]; static float jatoT, jatoSom, molhou[18]; static int gProx, jatoVivo; int jatoApagou, jatoPed; int jatoGotas(void) { return jatoVivo; } /* teste */
static void molha(float x, float y, float z, float dt) { int i; for (i = 0; i < NF; i++) { Fogo *f = &F[i]; float a = f->x - x, b = f->z - z; if (f->t >= f->dur || a * a + b * b > 2.8f * 2.8f || fabsf(f->y - y) > 3) continue; if (f->dur - f->t > 1.5f) f->t = f->dur - 1.5f; f->t += dt; if (f->t >= f->dur) { jatoApagou++; if (f->carro >= 0 && f->carro < 32 && queima[f->carro] == 1) queima[f->carro] = 0; } } }
void jatoAnda(float x, float y, float z, float vx, float vz, float yaw_, float pit_, int liga, float dt) {
    int i, k; float a, b, c; if (dt > .1f) dt = .1f; jatoVivo = 0; for (k = 0; k < 18; k++) if (molhou[k] > 0) molhou[k] -= dt;
    if (liga) { float e = pit_ + .30f, h; if (e < -.35f) e = -.35f; if (e > .8f) e = .8f; h = cosf(e); if ((jatoSom -= dt) <= 0) { som("agua", 60); jatoSom = .8f; }
        for (jatoT += dt; jatoT > .034f; jatoT -= .034f) { float r1 = (float)(ciclos() >> 5 & 255) / 255 - .5f, r2 = (float)(ciclos() >> 9 & 255) / 255 - .5f, v = 23 + r2 * 2, s = sinf(yaw_ + r1 * .035f) * h, o = cosf(yaw_ + r1 * .035f) * h; G[gProx].vx = s * v + vx; G[gProx].vz = o * v + vz; G[gProx].vy = sinf(e + r2 * .03f) * v; G[gProx].x = x + s * 1.2f + G[gProx].vx * jatoT; G[gProx].y = y + G[gProx].vy * jatoT; G[gProx].z = z + o * 1.2f + G[gProx].vz * jatoT; G[gProx].t = .001f; G[gProx].bate = 0; gProx = (gProx + 1) % NGOTA; } } else { jatoT = 0; jatoSom = 0; }
    for (i = 0; i < NGOTA; i++) { if (G[i].t <= 0) continue; jatoVivo++; G[i].t += dt; if (G[i].bate > 0) { G[i].bate += dt; if (G[i].bate > .32f) G[i].t = 0; continue; }
        float nx = G[i].x + G[i].vx * dt, nz = G[i].z + G[i].vz * dt, bx = nx, bz = nz, g; G[i].vy -= 9.8f * dt; G[i].y += G[i].vy * dt; if ((i + quadroN) % 5 == 0 && G[i].t > .3f) { paredes(&bx, G[i].y - .8f, &bz); if (fabsf(bx - nx) + fabsf(bz - nz) > .05f) G[i].bate = .001f; } G[i].x = nx; G[i].z = nz;
        if (G[i].vy < 0 && (i + quadroN) % 3 == 0) { g = chao(nx, nz, G[i].y + 1.5f); if (G[i].t > .1f && (G[i].y < g + .05f || G[i].y < -2)) { if (g > -1e8f) G[i].y = g + .05f; G[i].bate = .001f; } } if (G[i].t > 3.5f) G[i].t = 0;
        if (G[i].bate > 0 || G[i].y < y - 1) molha(G[i].x, G[i].y, G[i].z, .06f); if (G[i].bate > 0) soltosEmpurra(G[i].x, G[i].y, G[i].z, G[i].vx * .18f, G[i].vz * .18f);
        if (((i + quadroN) & 1) == 0) for (k = 0; k < 18; k++) if (molhou[k] <= 0 && pedAlvo(k, &a, &b, &c)) { float p = a - G[i].x, q = c - G[i].z; if (p * p + q * q < .8f * .8f && fabsf(b - G[i].y) < 1.3f) { pedArremessa(k, G[i].vx, G[i].vz, .12f); molhou[k] = 2.5f; jatoPed++; break; } } }
}
void jatoDesenha(void) { int i, j; if (!jatoVivo) return; for (i = 0; i < NGOTA; i++) { j = (i + 1) % NGOTA; if (G[i].t <= 0 || G[j].t <= 0 || G[i].bate > 0 || G[j].bate > 0 || G[i].t - G[j].t > .12f || G[i].t < G[j].t) continue; float u = G[i].t, r = .16f + u * .22f; int s, n = 3; if (r > .5f) r = .5f; for (s = 0; s < n; s++) { float w = (s + .5f) / n; quadroFogo(3, (i + s) & 3, G[i].x + (G[j].x - G[i].x) * w, G[i].y + (G[j].y - G[i].y) * w, G[i].z + (G[j].z - G[i].z) * w, r, (u32)(u < 1 ? 104 - 44 * u : 60) << 24 | 0xF0E4D8u, 0); } } /* o fio continuo entre uma gota e a outra */ for (i = 0; i < NGOTA; i++) if (G[i].t > 0) { float u = G[i].t; if (G[i].bate > 0) { float w = G[i].bate / .32f; quadroFogo(3, i & 3, G[i].x, G[i].y + .15f + w * .35f, G[i].z, .25f + w * .75f, (u32)(74 * (1 - w)) << 24 | 0xC8B8A8u, 0); continue; }
        float r = .10f + u * .13f; if (r > .34f) r = .34f; if (i & 1) brilho(G[i].x, G[i].y, G[i].z, r * .8f, 150, 190, 225, (int)(u < 1 ? 60 - 30 * u : 30)); } }
/* bombeiros: apagam as chamas perto (as de carro tambem) */
void fogosApaga(float x, float z, float r) { int i; for (i = 0; i < NF; i++) if (F[i].t < F[i].dur && (F[i].x - x) * (F[i].x - x) + (F[i].z - z) * (F[i].z - z) < r * r) { F[i].t = F[i].dur; if (F[i].carro >= 0 && F[i].carro < 32 && queima[F[i].carro] == 1) queima[F[i].carro] = 0; } }
int fogosAtivos(void) { int i, n = 0; for (i = 0; i < NF; i++) n += F[i].t < F[i].dur; return n; }

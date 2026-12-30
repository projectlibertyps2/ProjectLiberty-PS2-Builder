/* mira com trava no alvo, dano por arma, socos do jogador; o anel em volta do alvo mostra a vida dele */
#include "../character/model.h"
#include "stats.h"
#include "weapon_info.h"
#define NACTOR 32 /* script_people.c */
extern float M[3][4]; extern int vida;
typedef struct { int tipo, i; } Alvo; /* tipo 0 pedestre, 1 policial, 2 bandido, 3 gente dentro das salas */
int salaAlvo(int i, float *x, float *y, float *z), salaVisao(float x, float z); void salaFere(int i, int dano, int bala);
static Alvo preso = {-1, 0}; static float tSolta, tGolpe, tSeq, alcGolpe; static int golpe, seq, bateu, rxAntes; int brigando, novoGolpe; float tEmpurra;
static const float DUR[] = {.61f, .96f, .80f, .91f}; /* duracao dos clipes a 1,25x */ static const int QTD[5] = {18, 3, 4 + NACTOR, 16, 1}; int anniAlvo(int i, float *x, float *y, float *z); void anniFere(int dano); /* tipo 4: o helicoptero da NOOSE */
static int dados(Alvo a, float *x, float *y, float *z) { return a.tipo == 0 ? pedAlvo(a.i, x, y, z) : a.tipo == 1 ? copAlvo(a.i, x, y, z) : a.tipo == 2 ? bandidoAlvo(a.i, x, y, z) : a.tipo == 3 ? salaAlvo(a.i, x, y, z) : a.tipo == 4 ? anniAlvo(a.i, x, y, z) : 0; }
/* r85: o alvo ja preso nao se solta porque caiu ou cambaleou; a mira desce com o corpo */
int pedPreso(int, float *, float *, float *), pedNoChao(int), copPreso(int, float *, float *, float *), copNoChao(int);
int actorLocked(int i, float *x, float *y, float *z);
static int presoCaido(Alvo a) { return a.tipo == 0 ? pedNoChao(a.i) : a.tipo == 1 ? copNoChao(a.i) : 0; }
static int dadosPreso(Alvo a, float *x, float *y, float *z) { static float b; int v = a.tipo == 0 ? pedPreso(a.i, x, y, z) : a.tipo == 1 ? copPreso(a.i, x, y, z) : a.tipo == 2 && a.i >= 4 ? actorLocked(a.i - 4, x, y, z) : dados(a, x, y, z), c; if (!v) return 0; c = presoCaido(a); b += ((c ? .95f : 0) - b) * .12f; *y -= b; return v; }
static void fere(Alvo a, int dano, int bala) { { extern int tiros; static int ult = -1; if (bala && a.tipo >= 0 && a.tipo <= 4 && tiros != ult) { ult = tiros; statAdd(ST_HITS, 1); } } if (a.tipo == 0) pedFere(a.i, dano, bala); else if (a.tipo == 1) copFere(a.i, dano); else if (a.tipo == 2) bandidoFere(a.i, dano); else if (a.tipo == 3) salaFere(a.i, dano, bala); else if (a.tipo == 4 && bala) anniFere(dano); }
int visao(float x, float y, float z); static int livre(float x, float y, float z) { float raioMapa(const float *, const float *, float, float *); if (!interior) return visao(x, y, z); if (salaVisao(x, z)) return 1; { /* the map of the floor has holes under the furniture: a shelf or a counter does not hide who stands behind it */ float o[3] = {px, py + 1.5f, pz}, d[3] = {x - px, y - py, z - pz}, n[3], l = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]); int k; if (l < .5f) return 1; for (k = 0; k < 3; k++) d[k] /= l; return raioMapa(o, d, l, n) > l - .3f; } }
int visao(float x, float y, float z) { /* nada entre o peito dos dois */
    float dx = x - px, dz = z - pz, d = sqrtf(dx * dx + dz * dz); int k, n = (int)(d / .6f);
    for (k = 1; k < n; k++) { float s = k / (float)n, a = px + dx * s, b = pz + dz * s, a0 = a, b0 = b; paredes(&a, py + (y - py) * s, &b); if (fabsf(a - a0) + fabsf(b - b0) > .02f) return 0; }
    return 1;
}
/* o mais perto do centro da camera; lado != 0 procura o vizinho para aquele lado */
static Alvo procura(float alcance, float abertura, int lado, Alvo fora) {
    Alvo r = {-1, 0}; float melhor = 1e9, ref = 0, x, y, z; int t, i;
    if (lado && dadosPreso(fora, &x, &y, &z)) { ref = atan2f(x - px, z - pz) - yaw; ref = atan2f(sinf(ref), cosf(ref)); }
    for (t = 0; t < 5; t++) for (i = 0; i < QTD[t]; i++) {
        Alvo a = {t, i}; if ((t == fora.tipo && i == fora.i) || !dados(a, &x, &y, &z)) continue;
        float dx = x - px, dz = z - pz, d = sqrtf(dx * dx + dz * dz), g = atan2f(dx, dz) - yaw; g = atan2f(sinf(g), cosf(g));
        if (d > (t == 4 && alcance > 20 ? alcance + 22 : alcance) || fabsf(g) > abertura || fabsf(y - py) > (t == 4 ? 70 : 6)) continue;
        if (lado && (g - ref) * lado < .01f) continue;
        float nota = lado ? fabsf(g - ref) + d * .004f : fabsf(g) + d * .022f; if (t) nota -= .12f;
        if (nota < melhor && livre(x, y, z)) { melhor = nota; r = a; }
    }
    return r;
}
/* r86: alvos do taco (melee_bat.c): 0 pedestre, 1 policial, 2 bandido, 3 gente das salas. meleeAt: 0 nao ha, 1 em pe, 2 no chao */
int batCars(const float *p, float dx, float dz); int batWorld(const float *q, float dx, float dz) { int screenBat(const float *p, float dx, float dz); return interior ? screenBat(q, dx, dz) : batCars(q, dx, dz); } /* carros: 1 lataria, 2 vidro */
int golpeForte; void pedBat(int i, int dano, int forte, float dx, float dz);
int meleeCount(int t) { return QTD[t]; }
int meleeAt(int t, int i, float *x, float *y, float *z) { Alvo a = {t, i}; if (t < 2 && presoCaido(a) && (t ? copPreso(i, x, y, z) : pedPreso(i, x, y, z)) > 0) return 2; return dados(a, x, y, z) > 0; }
int meleeTarget(float range, float cone, float *x, float *y, float *z) { Alvo nada = {-1, 0}, a = procura(range, cone, 0, nada); return a.tipo >= 0 && dados(a, x, y, z) > 0; }
int meleeFallen(float range, float *x, float *y, float *z) { int t, i; float m = range * range, a, b, c, d; for (t = 0; t < 2; t++) for (i = 0; i < QTD[t]; i++) if (meleeAt(t, i, &a, &b, &c) == 2 && fabsf(b - py) < 1.2f && (d = (a - px) * (a - px) + (c - pz) * (c - pz)) < m) { m = d; *x = a; *y = b; *z = c; } return m < range * range; }
void meleeHurt(int t, int i, int dano, int forte, float dx, float dz) { Alvo a = {t, i}; golpeForte = forte; if (t == 0) pedBat(i, dano, forte, dx, dz); else fere(a, dano, 0); golpeForte = 0; }
int miraPresa(void) { return preso.tipo >= 0; } int bandidoPreso(void) { return preso.tipo == 2 ? preso.i : 0; } /* r88 */
int batBusy(void); int golpeando(void) { return tGolpe > 0 ? golpe + 1 : batBusy() ? 5 : 0; }
static int tv; /* tiros ja contados */
/* ---- r87: um raio so para a mira e para a bala. O raio sai da camera e passa pelo ponto do reticulo, do jeito que a tela mostrou;
   o que ele toca primeiro (parede, chao, carro, gente) e o alvo, e a bala sai do Niko para la. Antes a bala saia do peito em paralelo a camera,
   que fica 78 cm para o lado: acertava ao lado do ponto, mais quanto mais perto, e gente so se media na horizontal */
extern float retY;
#define RET_Y retY /* altura do reticulo na tela, a mesma de miraHud */
float raioMapa(const float *o, const float *d, float max, float *n), carsRay(const float *o, const float *d, float max, int skip), carsShot(const float *o, const float *d, float max, int skip, int heavy, int melee); void furoPoe(float, float, float, float, float, float); int screenShot(const float *o, const float *d, float max); extern int shotKind, bulletHit, shotPower;
float miraYaw, miraPit; static float ponto[3]; static int pontoGente; /* direcao do corpo ate o ponto da mira; o que esta debaixo dele */
/* gente: capsula do pe a cabeca (deitada, baixa e larga). q: ponto no meio do corpo na altura do raio */
static float gente(const float *o, const float *d, float max, Alvo *a, float *q) {
    int t, i; float x, y, z; a->tipo = -1;
    for (t = 0; t < 5; t++) for (i = 0; i < QTD[t]; i++) { Alvo b = {t, i}; int c = t < 2 && presoCaido(b); if (!(c ? t ? copPreso(i, &x, &y, &z) : pedPreso(i, &x, &y, &z) : dados(b, &x, &y, &z))) continue;
        float ax = x - o[0], az = z - o[2], h2 = d[0] * d[0] + d[2] * d[2], s, r = t == 4 ? 2.4f : c ? .65f : .30f, y0 = t == 4 ? y - 1.6f : y, y1 = t == 4 ? y + 2 : y + (c ? .55f : 1.82f), h, cx_, cz_; if (h2 < 1e-4f) continue;
        s = (ax * d[0] + az * d[2]) / h2; if (s < .1f || s > max + r) continue; r += s * .004f; cx_ = o[0] + d[0] * s - x; cz_ = o[2] + d[2] * s - z; if (cx_ * cx_ + cz_ * cz_ > r * r) continue; h = o[1] + d[1] * s; if (h < y0 - .05f || h > y1 + .05f) continue;
        s -= .6f * r; if (s < 0) s = 0; if (s < max) { max = s; *a = b; q[0] = x; q[1] = h < y0 + .1f ? y0 + .1f : h > y1 - .1f ? y1 - .1f : h; q[2] = z; } }
    return max;
}
void miraRaio(float *o, float *d) { /* pela matriz do ultimo quadro desenhado: e o que o jogador estava vendo */
    float m = M[1][0] * M[1][0] + M[1][1] * M[1][1] + M[1][2] * M[1][2], a = RET_Y / m, l; int k; for (k = 0; k < 3; k++) d[k] = M[2][k] + a * M[1][k]; l = 1 / sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]); for (k = 0; k < 3; k++) d[k] *= l;
    l = (px - cx) * d[0] + (py + 1.4f - cy) * d[1] + (pz - cz) * d[2] + .35f; if (l < 0) l = 0; o[0] = cx + d[0] * l; o[1] = cy + d[1] * l; o[2] = cz + d[2] * l; } /* comeca na altura do Niko: o que esta entre a camera e ele nao e alvo */
void miraPonto(float *P) {
    float o[3], d[3], n[3], q[3], x, y, z, t; Alvo a; int k; pontoGente = 0;
    if (preso.tipo >= 0 && dadosPreso(preso, &x, &y, &z) > 0) { P[0] = x; P[1] = y + 1.15f; P[2] = z; pontoGente = 1; return; }
    miraRaio(o, d); t = raioMapa(o, d, scoped ? 300 : 70, n); if (!interior) t = carsRay(o, d, t, dirigindo); { float g = gente(o, d, t, &a, q); if (a.tipo >= 0) { memcpy(P, q, 12); pontoGente = 1; return; } (void)g; } for (k = 0; k < 3; k++) P[k] = o[k] + d[k] * t;
}
static float baleia(const float *o, const float *d, int heavy, int marca, Alvo *a) { /* uma bala: o primeiro que ela toca. Devolve ate onde foi */
    float n[3], q[3], reach = dirigindo >= 0 ? 50 : WEAPON(arma)->reach, w = raioMapa(o, d, reach, n), g = gente(o, d, w, a, q), l = g; if (interior) { if (screenShot(o, d, g + .12f)) bulletHit = 3; return g; }
    shotPower = dirigindo >= 0 ? 20 : WEAPON(arma)->damage; l = carsShot(o, d, a->tipo >= 0 ? g : w + .02f, dirigindo, heavy, 0); shotPower = 25; if (shotKind) bulletHit = shotKind; if (l < g - .01f && shotKind != 2) { a->tipo = -1; return l; }
    if (a->tipo < 0) { int heliTiro(float, float, float, float, float, float, int); if (w > 12) heliTiro(o[0], o[1], o[2], d[0], d[1], d[2], dirigindo >= 0 ? 20 : WEAPON(arma)->damage); if (marca && w < reach - 1) furoPoe(o[0] + d[0] * w, o[1] + d[1] * w, o[2] + d[2] * w, n[0], n[1], n[2]); }
    return g;
}
/* um disparo (a escopeta sao 6 balins): soma o dano por pessoa e fere uma vez so */
float tiroFim[3], tiroAlvo[3]; int tiroGente = -1, tiroGenteI, headShots, actorArmour(int); /* bancada: quem o ultimo tiro acertou */
void miraTiro(float alto, int dano, int balins, int marca) {
    extern int coverBlind, coberto, baixa; extern float rumo; if (coverBlind) alto = 1.45f; float o[3] = {px + (coverBlind && !baixa ? sinf(rumo) * .45f : 0), py + alto, pz + (coverBlind && !baixa ? cosf(rumo) * .45f : 0)}, d[3], l; int k, j, nv = 0, dn[6]; Alvo v[6], a; miraPonto(ponto); tiroGente = -1; for (k = 0; k < 3; k++) d[k] = ponto[k] - o[k]; l = 1 / (sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]) + 1e-5f); for (k = 0; k < 3; k++) d[k] *= l; if (coverBlind) { static u32 q_ = 77; u32 r_; q_ = q_ * 1103515245 + 12345; r_ = q_ >> 12; d[0] += ((r_ & 63) - 31.5f) * .0022f; d[1] += ((r_ >> 6 & 63) - 31.5f) * .0014f; d[2] += ((r_ >> 12 & 63) - 31.5f) * .0022f; } /* fired without looking */
    for (j = 0; j < balins; j++) { float e[3] = {d[0], d[1], d[2]}; if (j) { float r_ = .034f, c = cosf(j * 1.257f) * r_, s = sinf(j * 1.257f) * r_, h = 1 / (sqrtf(d[0] * d[0] + d[2] * d[2]) + 1e-4f); e[0] += -d[2] * h * c; e[2] += d[0] * h * c; e[1] += s; h = 1 / sqrtf(e[0] * e[0] + e[1] * e[1] + e[2] * e[2]); for (k = 0; k < 3; k++) e[k] *= h; }
        l = baleia(o, e, balins > 1 && !j, marca, &a); { void objectsShot(const float *, const float *, float); objectsShot(o, e, l + .6f); } if (!j) for (k = 0; k < 3; k++) { tiroFim[k] = o[k] + e[k] * l; tiroAlvo[k] = ponto[k]; } if (a.tipo < 0) continue; if (balins > 1 && l > WEAPON(arma)->reach) continue; for (k = 0; k < nv && (v[k].tipo != a.tipo || v[k].i != a.i); k++); if (k == nv) { v[nv] = a; dn[nv++] = 0; } if (a.tipo == 2) { float bx, by_, bz; void actorBone(int, float); if (dados(a, &bx, &by_, &bz)) actorBone(a.i, o[1] + e[1] * l - by_); } { float hx, hy, hz; int head = balins == 1 && a.tipo < 3 && !(a.tipo < 2 && presoCaido(a)) && dados(a, &hx, &hy, &hz) > 0 && o[1] + e[1] * l > hy + 1.56f && !actorArmour(a.tipo == 2 ? a.i : -1); dn[k] += head ? 250 : dano; if (head) headShots++; } } /* r88: a bullet in the head kills, unless a mission forbids it (SET_CHAR_SUFFERS_CRITICAL_HITS) */
    for (k = 0; k < nv; k++) { tiroGente = v[k].tipo; tiroGenteI = v[k].i; fere(v[k], dn[k], 1); }
}
int miraLanca(const float *o, float v, float g, float *d) { /* arremesso: a velocidade que faz a granada cair no ponto da mira */
    float P[3], x, y, r, k; miraPonto(P); x = sqrtf((P[0] - o[0]) * (P[0] - o[0]) + (P[2] - o[2]) * (P[2] - o[2])) + .01f; y = P[1] - o[1]; r = v * v * v * v - g * (g * x * x + 2 * y * v * v); k = r > 0 ? (v * v - sqrtf(r)) / (g * x) : 1; r = 1 / sqrtf(1 + k * k); d[0] = (P[0] - o[0]) / x * r * v; d[1] = k * r * v; d[2] = (P[2] - o[2]) / x * r * v; return 1; }
/* de dentro do carro: rajada na direcao da camera */
static int aimRuns, aimPress, aimGot, aimLost[4]; int aimSay(char *o) { int i, n = sprintf(o, "\nAIM on %d held %d %d weapon %d yaw %.2f runs %d press %d got %d lost %d %d %d can %d:", mirando, preso.tipo, preso.i, arma, yaw, aimRuns, aimPress, aimGot, aimLost[0], aimLost[1], aimLost[2], aimLost[3]); float x, y, z; for (i = 4; i < 4 + NACTOR; i++) { Alvo a = {2, i}; if (!dados(a, &x, &y, &z)) continue; n += sprintf(o + n, " %d at %.1f %.1f %.1f angle %.2f clear %d;", i - 4, x, y, z, atan2f(x - px, z - pz), livre(x, y, z)); } return n; }
void tiroDoCarro(void) { miraTiro(1.1f, 20, 1, 1); tv = tiros; }
void miraAnda(float dt, float rx, u16 novo, int podeAgir) {
#ifndef LEVE
    extern float botRx, botRy, webRy; if (botRx) rx = botRx; if (botRy) webRy = botRy; botRy = 0;
#endif
    static int antes; float x, y, z; int mira_ = mirando && podeAgir; Alvo nada = {-1, 0};
    if (tEmpurra > 0) tEmpurra -= dt;
    aimRuns++; if (mira_ && !antes && !IS_SNIPER(arma)) { preso = procura(38, .62f, 0, nada); aimPress++; aimGot += preso.tipo >= 0; }
    antes = mira_;
    if (!mira_) { aimLost[0] += preso.tipo >= 0; preso.tipo = -1; } aimLost[3] = podeAgir;
    if (preso.tipo >= 0) {
        int l = rx > .75f ? -1 : rx < -.75f ? 1 : 0;
        if (l && !rxAntes) { Alvo n = procura(38, 1.5f, l, preso); if (n.tipo >= 0) preso = n; }
        rxAntes = l;
        if (!dadosPreso(preso, &x, &y, &z)) { aimLost[1]++; preso = procura(38, .8f, 0, nada); tSolta = 0; }
        else if (!livre(x, y + (presoCaido(preso) ? .9f : 0), z)) { if ((tSolta += dt) > 1) { aimLost[2]++; preso.tipo = -1; } } else tSolta = 0;
        if (preso.tipo >= 0 && dadosPreso(preso, &x, &y, &z)) {
            float g = atan2f(x - px, z - pz) - yaw, k = 1 - expf(-14 * dt), d = sqrtf((x - px) * (x - px) + (z - pz) * (z - pz)) + .1f;
            /* r87: leva o corpo do alvo para baixo do reticulo (a camera fica ao lado do Niko: pelo angulo do corpo o alvo parava uns 20 pontos ao lado) */
            extern float webRy; static float fine_; float want_ = fabsf(webRy) > .5f && fabsf(webRy) > fabsf(rx) ? webRy > 0 ? -.75f : .5f : 0; /* r88: with the target locked the right stick up or down takes the aim to the head or to the legs, as in the game */
            fine_ += (want_ - fine_) * (1 - expf(-9 * dt)); float ty = y + (presoCaido(preso) ? .35f : 1.15f + fine_), W = M[2][0] * x + M[2][1] * ty + M[2][2] * z + M[2][3], fx_ = sqrtf(M[0][0] * M[0][0] + M[0][1] * M[0][1] + M[0][2] * M[0][2]), fy_ = sqrtf(M[1][0] * M[1][0] + M[1][1] * M[1][1] + M[1][2] * M[1][2]);
            if (W > 1.2f && cosf(g) > .5f && fx_ > 1) { float X = (M[0][0] * x + M[0][1] * ty + M[0][2] * z + M[0][3]) / W, Y = (M[1][0] * x + M[1][1] * ty + M[1][2] * z + M[1][3]) / W; k *= .7f; yaw -= atanf(X / fx_) * k; pit -= atanf((Y - RET_Y) / fy_) * k; }
            else { yaw += atan2f(sinf(g), cosf(g)) * k; pit += (atan2f(y - py - .25f, d) - .06f - pit) * k; }
        }
    }
    if (tiros != tv) { tv = tiros; if (WEAPON(arma)->damage && tiros % 9 == 4) fala_(3); } /* r87: o dano saiu daqui: cada bala fere quem ela toca (miraTiro) */
    if (mirando || atirando) { static int q_; if (!(q_++ & 1)) miraPonto(ponto); /* o corpo e a arma apontam para o ponto, nao em paralelo a camera */
        float ax = ponto[0] - px, az = ponto[2] - pz, h = sqrtf(ax * ax + az * az), a = atan2f(ax, az) - yaw, b = atan2f(ponto[1] - py - 1.45f, h + .01f) - pit, k = 1 - expf(-18 * dt); a = atan2f(sinf(a), cosf(a)); if (h < .8f) a = b = 0; if (a > .5f) a = .5f; if (a < -.5f) a = -.5f; if (b > .4f) b = .4f; if (b < -.4f) b = -.4f; miraYaw += (a - miraYaw) * k; miraPit += (b - miraPit) * k; } else miraYaw = miraPit = 0;
    /* socos e chute: circulo ou R2 sem arma, em sequencia */
    if (tSeq > 0) tSeq -= dt;
    if (tGolpe > 0) {
        tGolpe -= dt; float u = 1 - tGolpe / DUR[golpe];
        if (u > .36f && !bateu) { static const int D_[] = {12, 16, 22, 28}; bateu = 1; Alvo a = procura(alcGolpe, 1, 0, nada); if (a.tipo >= 0) { fere(a, D_[golpe], 0); som("soco", 95); fala_(1); } }
        if (tGolpe <= 0) tSeq = 1.6f;
    } else if (podeAgir && !arma && (novo & (PAD_CIRCLE | PAD_R2)) && !agachado && !coberto) {
        Alvo a = procura(2.6f, 1.6f, 0, nada);
        seq = tSeq > 0 ? (seq + 1) % 4 : 0; 
        golpe = seq; tGolpe = DUR[golpe]; bateu = 0; alcGolpe = golpe == 3 ? 1.75f : 1.5f;
        novoGolpe = 1; rumo = a.tipo >= 0 && dados(a, &x, &y, &z) ? atan2f(x - px, z - pz) : yaw;
    }
    brigando = tGolpe > 0 || tSeq > 0 || batBusy();
}
void poseLimpa(Pose *s) { int i; for (i = 0; i < 4; i++) s->ik[i].peso = 0; s->torce = s->inclina = s->gOlha = s->gOlhaP = s->nada = 0; }
static void anel(float x, float y, float r0, float r1, float ini, float fim, int n, u32 cor) {
    int i; float k = LARG / 512.0f * telaX;
    cabe(n * 2 + 8); ad(3 + (n + 1) * 2); REG(0x42, 0x44); REG(0x00, 4 | (1 << 6)); REG(0x01, (u64)cor | 0x3f80000000000000ull);
    for (i = 0; i <= n; i++) {
        float t = ini + (fim - ini) * i / n, c = cosf(t), s = sinf(t);
        REG(0x05, (u64)(u16)((2048 + x + c * r0 * k) * 16) | (u64)(u16)((2048 + y + s * r0) * 16) << 16); REG(0x05, (u64)(u16)((2048 + x + c * r1 * k) * 16) | (u64)(u16)((2048 + y + s * r1) * 16) << 16);
    }
}
void miraHud(void) {
    float x, y, z; int i, v;
    if (!mirando) return; if (scoped) { int scopeArt(void); cabe(4); ad(1); REG(0x47, (1ull << 16) | (1ull << 17)); anel(0, 0, .451f * ALT, 700, 0, 2 * PI, 40, 0x80000000u); if (!scopeArt()) anel(0, 0, 0, 1.2f, 0, 2 * PI, 8, 0x80000000u); return; }
    cabe(4); ad(1); REG(0x47, (1ull << 16) | (1ull << 17));
    if (preso.tipo >= 0 && (v = dadosPreso(preso, &x, &y, &z)) > 0) {
        y += 1.15f; float W = M[2][0] * x + M[2][1] * y + M[2][2] * z + M[2][3]; if (W < .5f) return;
        float X = (M[0][0] * x + M[0][1] * y + M[0][2] * z + M[0][3]) / W, Y = (M[1][0] * x + M[1][1] * y + M[1][2] * z + M[1][3]) / W, r = 190 / W; if (r < 13) r = 13; if (r > 46) r = 46;
        for (i = 0; i < 10; i++) { /* dez gomos que se apagam com a vida do alvo */
            float a0 = -PI / 2 + i * PI / 5 + .07f, a1 = a0 + PI / 5 - .14f;
            anel(X, Y, r - 1.2f, r + 5.2f, a0 - .02f, a1 + .02f, 4, 0x50000000u);
            if (v > i * 10) anel(X, Y, r, r + 4, a0, a1, 4, 0x80000000u | 40 << 16 | (60 + v * 14 / 10) << 8 | 250);
        }
        anel(X, Y, 0, 2.2f, 0, 2 * PI, 10, 0x80ffffffu); return;
    }
    u32 cor_ = pontoGente ? 0x802828e6u : 0x80ffffffu; /* com gente debaixo do ponto, vermelho */ anel(0, -34, 0, 3, 0, 2 * PI, 10, 0x60000000u); anel(0, -34, 0, 1.8f, 0, 2 * PI, 10, cor_);
    for (i = 0; i < 4; i++) { float a = i * PI / 2 + PI / 4; anel(0, -34, 11, 14, a - .32f, a + .32f, 4, 0x60000000u); anel(0, -34, 11.6f, 13.2f, a - .28f, a + .28f, 4, 0x70ffffffu); }
}

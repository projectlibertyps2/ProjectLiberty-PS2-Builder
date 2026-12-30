/* moto: andar ate ela, subir, por o capacete, descer, tirar e jogar o capacete; e quem vai na garupa (r70). Os clipes sao os do jogo (veh@bike_*) */
#include "model.h"
extern int vida;
enum { SEMATO, VAI, SOBE, POE, DESCE, DERRUBA }; enum { SEM, POR, CABECA, TIRA, MAO };
#define T_PEGA .28f /* o capacete aparece nas maos */
#define T_VESTE 1.07f /* e chega a cabeca */
#define T_SEGURA .42f /* tirando: as maos ja seguram */
#define T_JOGA .70f
typedef struct { float x, y, z, r, bx, by, bz, gy, gz; int tipo; } MotoD; /* centro no chao, rumo, banco do piloto e da garupa (direita, frente, altura do chao) */
int motoDados(int i, MotoD *d), motoMontada(void); const char *motoClasse(int tipo); void motoMonta(int i), propDesenhaL(int k, const float *L); int amigoSeguindo(void);
static int ato, qual, clip, cap, clPoe = -1, clTira, temRel; static float tA, P[3], E[3], tPoe, tTira, tSolo, foco; static MotoD D;
static float rel[12];
static int vira90(const char *c) { return !(c[0] == 'f' || c[0] == 'c'); } /* esportiva, trilha e scooter comecam e terminam de frente para a moto; as outras duas, de lado */
static int acha_(const Modelo *m, const char *a, const char *b) { char n[24]; int c; sprintf(n, "%s%s", a, b); c = modeloClipe(m, n); return c > 0 ? c : -1; }
static void raiz(const Modelo *m, int c, int fim, float *o) { const Clipe *q = &m->cl[c]; const float *p = (const float *)(m->an + q->off + (fim ? q->quadros - 1 : 0) * (m->na * 8 + 24) + m->na * 8); o[0] = p[0]; o[1] = p[1]; o[2] = p[2]; }
/* ponto (direita, frente) da moto para o mundo */
static void noMundo(const MotoD *d, float a, float b, float *x, float *z) { float s = sinf(d->r), c = cosf(d->r); *x = d->x - c * a + s * b; *z = d->z + s * a + c * b; }
/* o rumo do corpo muda sem ele girar na tela: a pose guardada vira o contrario */
void poseVira(Pose *s, float a) { float c = cosf(a / 2), n = sinf(a / 2), *q = s->atQ[0], x = q[0], y = q[1], z = q[2], w = q[3]; q[0] = c * x - n * y; q[1] = c * y + n * x; q[2] = c * z + n * w; q[3] = c * w - n * z; }
static float ang(float a) { return atan2f(sinf(a), cosf(a)); }
/* anda ate o ponto a (direita, frente) da moto, dando a volta nela se estiver do outro lado; devolve 1 quando chega e esta virado para r1 */
static int passeia(const MotoD *d, float ax, float ay, float r1, float vel, float dt, float *x, float *y, float *z, float *r, int *parado) {
    float s = sinf(d->r), c = cosf(d->r), dx = *x - d->x, dz = *z - d->z, l = -c * dx + s * dz, f = s * dx + c * dz, ld = ax < 0 ? -1 : 1, tx, ty, e, g, k = 1 - expf(-10 * dt), nx, nz, v; int fim = 0; l *= ld;
    if (l < .5f && fabsf(f) < 1.3f) { tx = l < -.7f ? l : -.7f; ty = f > 0 ? 1.55f : -1.55f; if (fabsf(f) > 1.2f) tx = .9f; } else if (l < .5f) { tx = .95f; ty = f > 0 ? 1.45f : -1.45f; } else { tx = ax * ld; ty = ay; fim = 1; }
    tx -= l; ty -= f; e = sqrtf(tx * tx + ty * ty); v = fim && e * 7 < vel ? e * 7 : vel; if (e > 1e-3f) { tx *= v * dt / e; ty *= v * dt / e; } tx *= ld;
    nx = *x - c * tx + s * ty; nz = *z + s * tx + c * ty; { float a = nx, b = nz; paredes(&a, *y, &b); nx = a; nz = b; } dx = nx - *x; dz = nz - *z; *x = nx; *z = nz; g = chaoPasso(nx, nz, *y + 1); if (g > -1e8f) *y += (g - *y) * k;
    *r += ang((fim && e < .45f ? r1 : atan2f(dx, dz)) - *r) * k; *parado = fim && e < .12f; return fim && e < .06f && fabsf(ang(r1 - *r)) < .2f;
}
static int livre(const float *p) { float a = p[0], b = p[2], g; paredes(&a, p[1], &b); g = chao(p[0], p[2], p[1] + 1.2f); return fabsf(a - p[0]) + fabsf(b - p[2]) < .25f && g > -1e8f && fabsf(g - p[1]) < .45f; }
int montariaClipe(int padrao);
int montariaAtiva(void) { return ato == VAI || ato == SOBE || ato == DESCE || ato == DERRUBA; }
int montariaAto(void) { return ato; } int montariaCap(void) { return cap; } /* teste */
void montariaCancela(void) { ato = SEMATO; }
static float cx_, cy_, cz_, tC, vC[3], gC, RC[9]; static int noChao; static float cL[12]; /* o capacete jogado */
static int gE; void montariaLimpa(void) { ato = SEMATO; cap = SEM; noChao = 0; tTira = 0; gE = 0; }
static void comecaPoe(void) {
    static Pose t; ato = POE; tPoe = 0; tA = 0; clPoe = acha_(&niko, "capa_poe", ""); if (cap == CABECA || clPoe < 0) { if (clPoe < 0) cap = SEM; return; }
    cap = POR; memset(&t, 0, sizeof t); t.clipe = clPoe; t.sobre = -1; t.mistura = 1; t.tempo = T_VESTE; modeloPose(&niko, &t);
    { const float *h = t.G[71], *c = t.G[17]; int i, j; for (i = 0; i < 3; i++) for (j = 0; j < 4; j++) rel[i * 4 + j] = h[i] * (c[j] - (j == 3) * h[3]) + h[4 + i] * (c[4 + j] - (j == 3) * h[7]) + h[8 + i] * (c[8 + j] - (j == 3) * h[11]); }
}
/* Triangulo perto de uma moto parada. 0: nao deu (sem os clipes) */
int montariaSobe(int i) {
    float o[3]; const char *c; if (!motoDados(i, &D)) return 0; c = motoClasse(D.tipo); clip = acha_(&niko, "sobe_", c); if (clip < 0 || acha_(&niko, "desce_", c) < 0) return 0;
    qual = i; if (cap >= TIRA) { cap = SEM; tTira = 0; } raiz(&niko, clip, 1, o); E[0] = D.bx - o[0]; E[1] = D.by - o[1]; E[2] = D.bz - 1 - o[2]; noMundo(&D, E[0], E[1], &P[0], &P[2]); P[1] = D.y; { float g = chao(P[0], P[2], D.y + 1); if (g > -1e8f) P[1] = fabsf(g - D.y) < .45f ? g : D.y; }
    if (!livre(P)) { motoMonta(i); comecaPoe(); return 1; } /* encostada na parede do lado esquerdo: monta direto */
    ato = VAI; tA = 0; foco = 0; return 1;
}
/* r77: moto com motoqueiro: Niko chega ao lado, empurra-o com o clipe do jogo e so entao monta */
static float tEmp; static int emp_, novaM; int motoDerruba(int k); int motoSegura(int k, float *x, float *y, float *z, float *r); void motoLibera(void);
int montariaDerruba(int k) { D.tipo = motoSegura(k, &D.x, &D.y, &D.z, &D.r); if (D.tipo < 0 || acha_(&niko, "empurra", "") < 0) { motoLibera(); return 0; } qual = k; ato = DERRUBA; tA = 0; tEmp = -1; emp_ = 0; novaM = -1; foco = 0; return 1; }
static void derruba(float dt, Pose *s, int cAnda, int cParado) {
    int ce = acha_(&niko, "empurra", ""), par, ok; float lado = cosf(D.r) * (px - D.x) - sinf(D.r) * (pz - D.z) >= 0 ? -1 : 1, a = rumo;
    if (!emp_ && motoSegura(qual, &D.x, &D.y, &D.z, &D.r) < 0) { motoLibera(); ato = SEMATO; s->clipe = -1; return; } /* ele caiu ou sumiu antes */
    if (tEmp < 0) { ok = passeia(&D, .82f * lado, .05f, D.r + lado * PI / 2, 2.8f, dt, &px, &py, &pz, &a, &par); rumo = a; poseToca(s, par ? cParado : cAnda, dt * 1.6f, 1, &niko); if (ok || (tA > 1.6f && par)) { tEmp = 0; s->tMist = .1f; } else if (tA > 3.5f) { motoLibera(); ato = SEMATO; s->clipe = -1; } return; }
    poseToca(s, ce, tEmp > 0 ? dt : 0, 0, &niko); tEmp += dt; if (!emp_ && tEmp >= niko.cl[ce].dur * .32f) { emp_ = 1; novaM = motoDerruba(qual); motoLibera(); }
    if (tEmp < niko.cl[ce].dur * .85f) return; ato = SEMATO; s->clipe = -1; s->tMist = .18f; if (novaM >= 0 && !montariaSobe(novaM)) motoMonta(novaM);
}
int montariaDesce(int i) {
    float o[3]; const char *c; if (!motoDados(i, &D)) return 0; c = motoClasse(D.tipo); clip = acha_(&niko, "desce_", c); if (clip < 0) return 0;
    raiz(&niko, clip, 0, o); E[0] = D.bx - o[0]; E[1] = D.by - o[1]; E[2] = D.bz - 1 - o[2]; noMundo(&D, E[0], E[1], &P[0], &P[2]); P[1] = D.y; if (!livre(P)) return 0; { float g = chao(P[0], P[2], D.y + 1); if (g > -1e8f) P[1] = g; }
    qual = i; ato = DESCE; tA = 0; foco = 1; return 1;
}
/* chegando, subindo ou descendo: o corpo vem dos clipes e o ponto da rua fica parado (como nos carros) */
void montariaAnda(float dt, Pose *s, int cAnda, int cParado) {
    const char *c = motoClasse(D.tipo); s->sobre = -1; tA += dt; if (ato == DERRUBA) { derruba(dt, s, cAnda, cParado); return; }
    if (ato == VAI) { int par; float r1 = D.r - (vira90(c) ? PI / 2 : 0), a = rumo; int ok = passeia(&D, E[0], E[1], r1, 2.5f, dt, &px, &py, &pz, &a, &par); rumo = a; poseToca(s, par ? cParado : cAnda, dt * 1.45f, 1, &niko);
        if (ok || tA > 4) { poseVira(s, rumo - D.r); rumo = D.r; px = P[0]; pz = P[2]; ato = SOBE; tA = 0; s->tMist = .16f; poseToca(s, clip, 0, 0, &niko); } return; }
    { float u = tA / niko.cl[clip].dur, v; if (u > 1) u = 1; v = u * u * (3 - 2 * u); if (ato == DESCE) v = 1 - v; foco = v; px = P[0]; pz = P[2]; rumo = D.r; py = P[1] + (D.y + E[2] - P[1]) * v; s->tMist = .14f; poseToca(s, clip, dt, 0, &niko);
      if (u < 1) return; }
    if (ato == SOBE) { motoMonta(qual); comecaPoe(); poseToca(s, montariaClipe(modeloClipe(&niko, "moto")), 0, 1, &niko); return; } /* ja sentado neste quadro: o clipe de subir, desenhado no banco, apareceria fora da moto */
    { float o[3], x, z, g, r1 = D.r - (vira90(c) ? PI / 2 : 2.76f); raiz(&niko, clip, 1, o); noMundo(&D, E[0] + o[0], E[1] + o[1], &x, &z); paredes(&x, P[1], &z); g = chao(x, z, P[1] + 1); px = x; pz = z; py = g > -1e8f ? g : P[1]; poseVira(s, D.r - r1); rumo = r1; ato = SEMATO; s->clipe = -1; s->tMist = .22f; tSolo = 0; }
}
/* onde a camera olha: do lado da moto ate o banco */
float montariaFoco(float *x, float *y, float *z) { float a, b; if (ato == VAI || ato == DERRUBA) { *x = px; *y = py; *z = pz; return 0; } noMundo(&D, D.bx, D.by, &a, &b); *x = P[0] + (a - P[0]) * foco; *z = P[2] + (b - P[2]) * foco; *y = P[1]; return foco; }
/* sentado: a moto espera o capacete e a garupa. R2 apressa */
static int garupaPronta(float dt);
void montariaSegura(float dt, u16 *t, u16 *novo, float *lx) {
    if (ato != POE) return; if (motoMontada() < 0) { ato = SEMATO; return; }
    if (cap == POR) { tPoe += dt * (*t & PAD_R2 ? 1.8f : 1.12f); if (tPoe >= niko.cl[clPoe].dur) cap = CABECA; }
    *t &= PAD_L3; *novo = 0; *lx = 0; if (cap != POR && garupaPronta(dt)) ato = SEMATO;
}
int montariaClipe(int padrao) { int m = motoMontada(); static int de = -1, c; MotoD d; if (m < 0 || !motoDados(m, &d)) return padrao; if (d.tipo != de) { de = d.tipo; c = acha_(&niko, "moto_", motoClasse(de)); } return c > 0 ? c : padrao; }
void montariaPose(Pose *s) { /* pondo o capacete: pernas da moto, tronco e bracos do gesto; as maos voltam ao guidao no fim */
    int k; float w; if (ato != POE || cap != POR) return; s->sobre = clPoe; s->tSobre = tPoe; w = tPoe < .12f ? 1 - tPoe / .12f : tPoe > 2.12f ? (tPoe - 2.12f) / .2f : 0; if (w > 1) w = 1; for (k = 0; k < 2; k++) s->ik[k].peso *= w; }
/* a pe com o capacete: tira e joga, sem prender o jogador */
void montariaSolo(float dt, int podeTirar) {
    if (cap == CABECA) { tSolo = podeTirar ? tSolo + dt : 0; if (tSolo > .3f) { clTira = acha_(&niko, "capa_tira", ""); if (clTira < 0) { cap = SEM; return; } cap = TIRA; tTira = .001f; temRel = 0; } }
    else if (tTira > 0) { tTira += dt; if (cap == TIRA && tTira >= T_SEGURA) cap = MAO; if (tTira >= niko.cl[clTira].dur) tTira = 0; }
}
void montariaPoseSolo(Pose *s) { if (tTira > 0) { s->sobre = clTira; s->tSobre = tTira; } }
static void mulM(float *o, const float *a, const float *b) { int i, j; for (i = 0; i < 3; i++) for (j = 0; j < 4; j++) o[i * 4 + j] = a[i * 4] * b[j] + a[i * 4 + 1] * b[4 + j] + a[i * 4 + 2] * b[8 + j] + (j == 3 ? a[i * 4 + 3] : 0); }
float montariaMao[7]; /* teste: a mao direita e o alvo dela */
void montariaDesenha(const Pose *s, const float *base) { { int k; for (k = 0; k < 3; k++) { montariaMao[k] = s->G[71][k * 4 + 3]; montariaMao[3 + k] = s->ik[1].alvo[k]; } montariaMao[6] = s->ik[1].peso; } /* base: do corpo para o mundo (na moto) ou 0 (a pe) */
    float B[12], X[12], L[12]; const float *q = s->G[17]; if (cap == SEM || (cap == POR && tPoe < T_PEGA)) return;
    if (base) memcpy(B, base, sizeof B); else { extern float salto; float a = sinf(rumo), c = cosf(rumo); const float R[12] = {-c, a, 0, px, 0, 0, 1, py + salto + 1, a, c, 0, pz}; memcpy(B, R, sizeof B); }
    if (cap == MAO && !temRel) { const float *h = s->G[71], *c = q; int i, j; temRel = 1; for (i = 0; i < 3; i++) for (j = 0; j < 4; j++) rel[i * 4 + j] = h[i] * (c[j] - (j == 3) * h[3]) + h[4 + i] * (c[4 + j] - (j == 3) * h[7]) + h[8 + i] * (c[8 + j] - (j == 3) * h[11]); }
    if (cap == MAO || (cap == POR && tPoe < T_VESTE)) { mulM(X, s->G[71], rel); q = X; }
    mulM(L, B, q); if (cap == MAO && tTira >= T_JOGA) { /* solta: para a direita dele, ao lado da moto */
        int k; const float C_[3] = {.07f, .045f, 0}; float a = sinf(rumo), c = cosf(rumo); cap = SEM; noChao = 1; tC = 0; gC = 0; memcpy(cL, L, sizeof L); cx_ = L[0] * C_[0] + L[1] * C_[1] + L[3]; cy_ = L[4] * C_[0] + L[5] * C_[1] + L[7]; cz_ = L[8] * C_[0] + L[9] * C_[1] + L[11];
        for (k = 0; k < 3; k++) { RC[k * 3] = L[k * 4]; RC[k * 3 + 1] = L[k * 4 + 1]; RC[k * 3 + 2] = L[k * 4 + 2]; } vC[0] = -a * .25f - c * 1.8f; vC[1] = .8f; vC[2] = -c * .25f + a * 1.8f; return; }
    propDesenhaL(3, L);
}
int montariaChao(float *q) { q[0] = cx_; q[1] = cy_; q[2] = cz_; q[3] = vC[0] * vC[0] + vC[2] * vC[2]; return noChao; } /* teste */
void montariaChaoDesenha(float dt) { /* o capacete no chao: cai, quica, rola um pouco e fica */
    static int morto; if (vida <= 0) morto = 1; else if (morto) { morto = 0; montariaLimpa(); } if (!noChao) return; float g, h = .115f, v = sqrtf(vC[0] * vC[0] + vC[2] * vC[2]), dx = cx_ - px, dz = cz_ - pz; tC += dt; if (tC > 60 || dx * dx + dz * dz > 60 * 60) { noChao = 0; return; }
    if (v > .02f || vC[1] != 0) { float a = cx_ + vC[0] * dt, b = cz_ + vC[2] * dt, a0 = a, b0 = b; paredes(&a, cy_ - .9f, &b); if (fabsf(a - a0) + fabsf(b - b0) > .01f) { vC[0] *= -.3f; vC[2] *= -.3f; } cx_ = a; cz_ = b; vC[1] -= 9.8f * dt; cy_ += vC[1] * dt; g = chao(cx_, cz_, cy_ + .6f); if (g < -1e8f) g = py;
        if (cy_ < g + h) { cy_ = g + h; if (vC[1] < -.8f) { som("quica", vC[1] < -2.5f ? 60 : 30); vC[1] *= -.34f; vC[0] *= .72f; vC[2] *= .72f; } else { vC[1] = 0; float k = 1 - 2.6f * dt; vC[0] *= k; vC[2] *= k; if (v < .12f) vC[0] = vC[2] = 0; } }
        { float w = v / h * dt * .8f, s = sinf(w), c = cosf(w), ux = v > .01f ? vC[2] / v : 0, uz = v > .01f ? -vC[0] / v : 0; int j; /* rola em torno do eixo deitado, de lado para o movimento */
          for (j = 0; j < 3; j++) { float x = RC[j], y = RC[3 + j], z = RC[6 + j], d = (ux * x + uz * z) * (1 - c); if (v <= .01f) break; RC[j] = x * c + (-uz * y) * s + ux * d; RC[3 + j] = y * c + (uz * x - ux * z) * s; RC[6 + j] = z * c + (ux * y) * s + uz * d; } } }
    { int k; float L[12]; for (k = 0; k < 3; k++) { L[k * 4] = RC[k * 3]; L[k * 4 + 1] = RC[k * 3 + 1]; L[k * 4 + 2] = RC[k * 3 + 2]; L[k * 4 + 3] = (k == 0 ? cx_ : k == 1 ? cy_ : cz_) - RC[k * 3] * .07f - RC[k * 3 + 1] * .045f; } propDesenhaL(3, L); }
}
/* ---- garupa: Roman ou Little Jacob, quando estao com o Niko. 1 andando ate a moto, 2 subindo, 3 sentado, 4 descendo */
static float tG, tEsp, gP[3], gO[3]; static int gQ, gC_; static MotoD gD; static float GD[2];
static int gPonto(const Modelo *m, int c, int fim) { float o[3], g; raiz(m, c, fim, o); GD[0] = gD.bx - o[0]; GD[1] = gD.gy - o[1]; gO[2] = gD.gz - 1 - o[2]; noMundo(&gD, GD[0], GD[1], &gP[0], &gP[2]); gP[1] = gD.y; g = chao(gP[0], gP[2], gD.y + 1); if (g > -1e8f && fabsf(g - gD.y) < .45f) gP[1] = g; return livre(gP); }
int garupaEstado(void) { return gE; }
static int garupaPronta(float dt) { if (!amigoSeguindo()) { gE = 0; tEsp = 0; return 1; } tEsp += dt; if (gE == 3 || tEsp > 7) { tEsp = 0; return 1; } return 0; }
int garupaAnda(float dt, Modelo *m, Pose *p, float *x, float *y, float *z, float *r) { /* 1: cuidou do amigo neste quadro */
    int b = motoMontada(), c; if (b < 0 && gE < 3) { gE = 0; return 0; }
    if (b >= 0 && (gE == 0 || gE == 4)) { if (!motoDados(b, &gD)) return 0; gC_ = acha_(m, "garupa_sobe", ""); if (gC_ < 0) return 0; { float a = *x - px, d = *z - pz; gE = ato == POE && a * a + d * d < 16 * 16 && gPonto(m, gC_, 1) ? 1 : 3; } tG = 0; }
    p->sobre = -1;
    if (gE == 1) { int par; if (ato != POE) { gE = 3; } else { tG += dt; if (passeia(&gD, GD[0], GD[1], gD.r, 3.6f, dt, x, y, z, r, &par) || tG > 5.2f) { poseVira(p, *r - gD.r); *r = gD.r; gE = 2; tG = 0; } else { poseToca(p, par ? modeloClipe(m, "idle") : modeloClipe(m, "run"), dt * .95f, 1, m); return 1; } } }
    if (gE == 2 || gE == 4) { float u, v; c = gC_; tG += dt; u = tG / m->cl[c].dur; if (u > 1) u = 1; v = u * u * (3 - 2 * u); if (gE == 4) v = 1 - v; *x = gP[0]; *z = gP[2]; *r = gD.r; *y = gP[1] + (gD.y + gO[2] - gP[1]) * v; p->tMist = .14f; poseToca(p, c, dt, 0, m); if (u < 1) return 1;
        if (gE == 2) gE = 3; else { float o[3], a, d, g; raiz(m, c, 1, o); noMundo(&gD, GD[0] + o[0], GD[1] + o[1], &a, &d); paredes(&a, gP[1], &d); g = chao(a, d, gP[1] + 1); *x = a; *z = d; *y = g > -1e8f ? g : gP[1]; poseVira(p, -PI / 2); *r = gD.r + PI / 2; p->clipe = -1; gE = 0; return 0; } }
    if (gE == 3 && b >= 0) { motoDados(b, &gD); gQ = b; c = acha_(m, "garupa_", motoClasse(gD.tipo)); poseToca(p, c < 0 ? 0 : c, dt, 1, m); *x = px; *y = py; *z = pz; *r = rumo; return 1; }
    /* a moto ficou sem piloto: desce pela direita (ou aparece ao lado, se o Niko caiu) */
    motoDados(gQ, &gD); gC_ = acha_(m, "garupa_desce", ""); if (ato == DESCE && gC_ > 0 && gPonto(m, gC_, 0)) { gE = 4; tG = 0; poseToca(p, gC_, 0, 0, m); *x = gP[0]; *z = gP[2]; *r = gD.r; *y = gD.y + gO[2]; return 1; }
    { float g; noMundo(&gD, 1.1f, -.4f, x, z); g = chao(*x, *z, gD.y + 1.5f); *y = g > -1e8f ? g : gD.y; gE = 0; p->clipe = -1; } return 0;
}
/* r88: the people of the missions get on and off by the same rule as Niko. P: where the clip stands on the street and how much it goes up to the seat; off: where it ends and which way it looks */
const char *bikeStand(const Modelo *m, int v, int off, int behind, float *P, float *o) {
    MotoD d; float r[3], e[3]; const char *c; if (!motoDados(v, &d)) return 0; c = motoClasse(d.tipo); if (!m) return c; raiz(m, 0, !off, r); e[0] = (behind ? 0 : d.bx) - r[0]; e[1] = (behind ? d.gy : d.by) - r[1]; e[2] = (behind ? d.gz : d.bz) - 1 - r[2];
    noMundo(&d, e[0], e[1], &P[0], &P[2]); P[1] = d.y; P[3] = e[2]; P[4] = d.r; { float g = chao(P[0], P[2], d.y + 1); if (g > -1e8f && fabsf(g - d.y) < .6f) { P[3] += d.y - g; P[1] = g; } } if (o) { raiz(m, 0, 1, r); noMundo(&d, e[0] + r[0], e[1] + r[1], &o[0], &o[1]); o[2] = d.r - (vira90(c) ? PI / 2 : 2.76f); } return c; }

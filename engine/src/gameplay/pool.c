/* bilhar do bar jamaicano (sala 20): bolas 3D na mesa de verdade, camera por cima, contra o freguês do bar (IA).
   Analogico mira, X segurado escolhe a forca (solta e tacada), Bola sai. 7 bolas e a branca, 6 cacapas.
   Encaçapou, joga de novo; errou, passa a vez. Aposta de $20: quem fizer mais bolas leva $40. */
#include "../character/model.h"
#include "stats.h"
void retangulo(float x, float y, float w, float h, int r_, int g_, int b_, int a_); void disco_(float x, float y, float rx, float ry, int r, int g, int b); void titulo(float x, float y, float e, u32 rgba, const char *t); float larguraTitulo(const char *t);
void medidor(float x, float y, float w, float v, int n, int ruim), dicaMeio(float y, float s, const char *q); void caixa(int x, int y, int w, int h, int a);
#define NB 8
#define MESA_X 1.36f /* meio comprimento do pano (m), medido no modelo */
#define MESA_Z .77f
#define RB .028f
#define LADO .20f /* o corpo fica a esquerda do taco */
static struct { float x, z, vx, vz; int dentro; } B[NB];
static int ativo, vez, pontos[2], andando_, encacapou_, segura, fim_; static int quem_[NB], nquem, porCima, vezAntes = -1; static float tVez, tGiz = 9; /* who potted, in order; view from above; the card of whose turn it is; chalk on the cue */ static float mira, forca, tForca, tIA, alvoIA, forcaIA, tFim;
static const float CAC[6][2] = {{-MESA_X, -MESA_Z}, {0, -MESA_Z}, {MESA_X, -MESA_Z}, {-MESA_X, MESA_Z}, {0, MESA_Z}, {MESA_X, MESA_Z}};
/* a mesa na sala (SS_jampooltable): centro e giro */
static const float TX = 11.8552f, TY = -4.49755f, TA = .1155f;
static float topo = -3.3f;
int bilharAtivo(void) { return ativo; }
static void arruma(void) {
    int i, k = 1, f; B[0].x = -.68f; B[0].z = 0; B[0].vx = B[0].vz = 0; B[0].dentro = 0;
    for (f = 0; f < 3 && k < NB; f++) for (i = 0; i <= f && k < NB; i++, k++) { B[k].x = .62f + f * .05f; B[k].z = (i - f * .5f) * .058f; B[k].vx = B[k].vz = 0; B[k].dentro = 0; }
    for (; k < NB; k++) { B[k].x = .77f; B[k].z = (k - 6.5f) * .058f; B[k].vx = B[k].vz = 0; B[k].dentro = 0; }
}
/* mesa -> sala (x, y da sala) */
static void naSala(float bx, float bz, float *x, float *y) { float c = cosf(TA), s = sinf(TA); *x = TX + bz * c - bx * s; *y = TY + bz * s + bx * c; } /* o comprimento da mesa e o y do modelo */
static void iniciaJ(void); static int camOk;
/* angulo na mesa -> rumo no mundo */
static float rumoDe(float a) { float x0, y0, x1, y1; naSala(0, 0, &x0, &y0); naSala(cosf(a), sinf(a), &x1, &y1); return atan2f(x1 - x0, -(y1 - y0)); }
#define PISO -4.11662f
void bilharComeca(void) { float y; iniciaJ(); arruma(); ativo = 1; vez = 0; pontos[0] = pontos[1] = 0; mira = 0; forca = 0; segura = 0; andando_ = 0; fim_ = 0; tIA = 0; nquem = porCima = 0; vezAntes = -1; tGiz = 9; camOk = 0; som("s_poe", 70); (void)y; topo = -4.11662f + .872f; } /* o pano: 87 cm acima do pe da mesa (medido no modelo) */
/* a IA: para cada bola e cacapa, o ponto de contato (bola fantasma); fica com o corte mais reto, com um erro pequeno */
static void pensaIA(void) {
    int i, j; float melhor = -2; alvoIA = mira; forcaIA = .5f;
    for (i = 1; i < NB; i++) { if (B[i].dentro) continue;
        for (j = 0; j < 6; j++) { float px_ = CAC[j][0] - B[i].x, pz_ = CAC[j][1] - B[i].z, dp = sqrtf(px_ * px_ + pz_ * pz_) + 1e-4f, gx = B[i].x - px_ / dp * 2 * RB, gz = B[i].z - pz_ / dp * 2 * RB, cx_ = gx - B[0].x, cz_ = gz - B[0].z, dc = sqrtf(cx_ * cx_ + cz_ * cz_) + 1e-4f;
            float corte = (cx_ * px_ + cz_ * pz_) / (dc * dp) - dp * .08f - dc * .05f; if (corte > melhor) { melhor = corte; alvoIA = atan2f(cz_, cx_); forcaIA = .22f + (dc + dp) * .14f; } } }
    if (forcaIA > 1) forcaIA = 1; alvoIA += ((ciclos() >> 4 & 255) - 128) / 128.0f * .035f; /* mao humana */
}
/* devolve o premio ao terminar (-1 enquanto joga) */
#define BORDA .17f /* madeira em volta do pano */
/* os dois jogadores andam em volta da mesa: ang e a direcao vista do centro; quem vai jogar para atras da branca, na linha da mira, e o outro espera do outro lado com o taco em pe */
static struct { float x, z, ang, r; int fase, chegou; float t; } J[2]; /* fase: 0 espera, 1 mira, 2 tacada, 3 levanta, 4 anda */
static float recua, tDesde = 9; static int quemBateu; static float cai[NB]; /* recua: quanto o taco esta para tras */
static void volta_(float a, float *x, float *z) { float c = cosf(a), s = sinf(a), hx = MESA_X + BORDA + .42f, hz = MESA_Z + BORDA + .42f, k = fabsf(c) / hx > fabsf(s) / hz ? hx / fabsf(c) : hz / fabsf(s); *x = c * k; *z = s * k; }
static void iniciaJ(void) { int k; memset(J, 0, sizeof J); for (k = 0; k < NB; k++) cai[k] = 1; J[0].x = -MESA_X - BORDA - .4f; J[0].z = -.2f; J[1].x = 1.0f; J[1].z = MESA_Z + BORDA + .5f; J[1].r = -PI / 2; tDesde = 9; quemBateu = 0; recua = .05f; }
static float dir(float a) { return atan2f(sinf(a), cosf(a)); }
/* onde ficar para bater: a linha da mira para tras ate sair da mesa, mais o corpo; um pouco a esquerda, para o taco passar do lado direito */
static float posto(float *x, float *z) { float c = cosf(mira), s = sinf(mira), a = c > 1e-3f ? (B[0].x + MESA_X + BORDA) / c : c < -1e-3f ? (B[0].x - MESA_X - BORDA) / c : 99, b = s > 1e-3f ? (B[0].z + MESA_Z + BORDA) / s : s < -1e-3f ? (B[0].z - MESA_Z - BORDA) / s : 99, D = (a < b ? a : b) + .30f; if (D < 1.0f) D = 1.0f;
    *x = B[0].x - c * D + s * LADO; *z = B[0].z - s * D - c * LADO; return D; }
static void bate_(int quem, float f) { float v = .5f + f * 5.2f; B[0].vx = cosf(mira) * v; B[0].vz = sinf(mira) * v; som("s_taco", 50 + (int)(f * 50)); andando_ = 1; tDesde = 0; quemBateu = quem; forca = 0; }
static void jogadores(float dt) {
    int k; for (k = 0; k < 2; k++) { float x, z, alvo, d, dx, dz; int joga = !fim_ && (andando_ ? quemBateu == k : vez == k);
        if (andando_ && quemBateu == k) { J[k].fase = tDesde < .33f ? 2 : tDesde < 1.4f ? 3 : 0; J[k].t = tDesde; continue; } /* bateu: fica onde esta ate as bolas pararem */
        if (joga) posto(&x, &z); else { float ox = J[!k].x > 0 ? -1.0f : 1.0f; x = ox; z = MESA_Z + BORDA + .5f; }
        dx = x - J[k].x; dz = z - J[k].z; d = sqrtf(dx * dx + dz * dz); J[k].ang = atan2f(J[k].z / (MESA_Z + BORDA), J[k].x / (MESA_X + BORDA)); alvo = atan2f(z / (MESA_Z + BORDA), x / (MESA_X + BORDA));
        if (d < .75f) { float p = 2.2f * dt; J[k].chegou = d < .12f; if (d > p) { dx *= p / d; dz *= p / d; } J[k].x += dx; J[k].z += dz; J[k].fase = d > .12f && !joga ? 4 : joga; }
        else { float gx, gz, q = dir(alvo - J[k].ang), a = J[k].ang + (q > 0 ? .25f : -.25f) * (fabsf(q) < .25f ? fabsf(q) * 4 : 1); a = atan2f(sinf(a) * (MESA_Z + BORDA), cosf(a) * (MESA_X + BORDA)); volta_(a, &gx, &gz); dx = gx - J[k].x; dz = gz - J[k].z; if (fabsf(q) < .3f) { dx = x - J[k].x; dz = z - J[k].z; } d = sqrtf(dx * dx + dz * dz) + 1e-4f; J[k].x += dx / d * 2.0f * dt; J[k].z += dz / d * 2.0f * dt; J[k].fase = 4; J[k].chegou = 0; }
        J[k].t += dt; { float r = J[k].fase == 4 ? atan2f(dz, dx) : joga ? mira : atan2f(-J[k].z, -J[k].x); J[k].r += dir(r - J[k].r) * (1 - expf(-10 * dt)); } }
}
int bilharAnda(float dt, float lx, u16 t, u16 novo) {
    int i, j, s, ns = dt > .02f ? 10 : 6; if (!ativo) return -1; tDesde += dt; if (novo & PAD_TRIANGLE) porCima ^= 1; if (tGiz < 9) { static const float G_[3] = {.55f, 1.05f, 1.6f}; int k; for (k = 0; k < 3; k++) if (tGiz < G_[k] && tGiz + dt >= G_[k]) som("s_giz", 60); tGiz += dt; } if (vez != vezAntes && !andando_) { vezAntes = vez; tVez = 0; } tVez += dt; jogadores(dt); for (i = 0; i < NB; i++) if (B[i].dentro && cai[i] < 1) cai[i] += dt * 3;
    if (fim_) { if ((tFim += dt) > (tFim > .8f && (novo & PAD_CROSS) ? 0 : 6)) { ativo = 0; statAdd(ST_POOL, 1); statAdd(ST_POOLWON, pontos[0] > pontos[1]); return pontos[0] > pontos[1] ? 40 : pontos[0] == pontos[1] ? 20 : 0; } return -1; }
    if (novo & PAD_CIRCLE) { ativo = 0; return 0; } /* desistiu: perde a aposta */
    if (andando_ && tDesde > .5f) recua = .05f;
    for (s = 0; s < ns; s++) { float h = dt / ns; int mexe = 0;
        for (i = 0; i < NB; i++) { if (B[i].dentro) continue; float v = sqrtf(B[i].vx * B[i].vx + B[i].vz * B[i].vz); if (v > .008f) { float nv = v - (.30f + .10f * v) * h; if (nv < 0) nv = 0; B[i].vx *= nv / v; B[i].vz *= nv / v; mexe = 1; } else B[i].vx = B[i].vz = 0;
            B[i].x += B[i].vx * h; B[i].z += B[i].vz * h;
            for (j = 0; j < 6; j++) { float dx = B[i].x - CAC[j][0], dz = B[i].z - CAC[j][1], rc = j % 3 == 1 ? .066f : .085f; if (dx * dx + dz * dz < rc * rc) { B[i].dentro = 1; cai[i] = 0; B[i].x = CAC[j][0] * (j % 3 == 1 ? 1 : 1.015f); B[i].z = CAC[j][1] * 1.03f; B[i].vx = B[i].vz = 0; som("s_cacapa", 80); if (i) { if (nquem < NB) quem_[nquem++] = i | vez << 4; pontos[vez]++; encacapou_ = 1; if (!vez) statAdd(ST_POTTED, 1); } break; } }
            if (B[i].dentro) continue;
            { int bt = 0; if (B[i].x < -MESA_X + RB) { B[i].x = -MESA_X + RB; B[i].vx = -B[i].vx * .75f; bt = 1; } if (B[i].x > MESA_X - RB) { B[i].x = MESA_X - RB; B[i].vx = -B[i].vx * .75f; bt = 1; }
            if (B[i].z < -MESA_Z + RB) { B[i].z = -MESA_Z + RB; B[i].vz = -B[i].vz * .75f; bt = 1; } if (B[i].z > MESA_Z - RB) { B[i].z = MESA_Z - RB; B[i].vz = -B[i].vz * .75f; bt = 1; } if (bt && v > .6f) som("s_tabela", (int)(16 + v * 12)); } }
        for (i = 0; i < NB; i++) for (j = i + 1; j < NB; j++) { if (B[i].dentro || B[j].dentro) continue; float dx = B[j].x - B[i].x, dz = B[j].z - B[i].z, d2 = dx * dx + dz * dz; if (d2 >= 4 * RB * RB || d2 < 1e-8f) continue;
            float d = sqrtf(d2), nx = dx / d, nz = dz / d, p = ((B[i].vx - B[j].vx) * nx + (B[i].vz - B[j].vz) * nz) * .975f, o = (2 * RB - d) * .5f; B[i].x -= nx * o; B[i].z -= nz * o; B[j].x += nx * o; B[j].z += nz * o;
            if (p > 0) { B[i].vx -= p * nx; B[i].vz -= p * nz; B[j].vx += p * nx; B[j].vz += p * nz; if (p > .15f) som("s_bola", (int)(25 + p * 22 > 100 ? 100 : 25 + p * 22)); } }
        for (i = 0; i < NB; i++) { if (B[i].dentro) continue; if (B[i].x < -MESA_X + RB) B[i].x = -MESA_X + RB; if (B[i].x > MESA_X - RB) B[i].x = MESA_X - RB; if (B[i].z < -MESA_Z + RB) B[i].z = -MESA_Z + RB; if (B[i].z > MESA_Z - RB) B[i].z = MESA_Z - RB; } /* o empurrao do choque nao tira bola da mesa */
        if (s == ns - 1) { if (andando_ && !mexe && tDesde > 1.4f) { /* a mesa parou: decide de quem e a vez */
if (!vez && !encacapou_) tGiz = 0; /* missed: chalks the cue while the other one plays */
                if (B[0].dentro) { B[0].dentro = 0; B[0].x = -.68f; B[0].z = 0; B[0].vx = B[0].vz = 0; encacapou_ = 0; som("s_poe", 70); for (i = 1; i < NB; i++) if (!B[i].dentro && fabsf(B[i].x - B[0].x) < .07f && fabsf(B[i].z) < .07f) B[0].z = B[i].z > 0 ? -.12f : .12f; } /* branca na cacapa: volta e perde a vez */
                if (!encacapou_) vez ^= 1; encacapou_ = 0; tIA = 0; if (vez) pensaIA(); andando_ = 0; } } }
    if (andando_) return -1;
    if (pontos[0] + pontos[1] >= NB - 1) { fim_ = 1; tFim = 0; return -1; }
    recua = .05f + .28f * forca;
    if (vez) { /* a vez do adversario: vai ate o lugar, mira devagar, puxa o taco e bate */
        float d = dir(alvoIA - mira); mira += d * (1 - expf(-5 * dt)); if (J[1].chegou || tIA > 0) tIA += dt; else if ((tIA -= dt) < -6) tIA = .01f; forca = tIA > .9f ? (tIA - .9f) / .8f * forcaIA : 0; if (forca > forcaIA) forca = forcaIA;
        if (tIA > 1.9f) bate_(1, forcaIA);
        return -1; }
    mira = dir(mira - lx * fabsf(lx) * (t & PAD_SQUARE ? .35f : 1.6f) * dt); /* Quadrado: mira fina */
    if (!J[0].chegou && J[0].fase == 4) { segura = 0; tForca = 0; return -1; }
    if (t & PAD_CROSS) { segura = 1; tForca += dt; forca = .5f - .5f * cosf(tForca * 2.2f); }
    else if (segura) { segura = 0; tForca = 0; bate_(0, forca); }
    return -1;
}
/* camera: behind Niko, along the cue, while he aims; it goes up and shows the whole table while the balls run and when the other one plays, with no cut and without turning. Triangle: from above */
int salaParede(float x, float y);
void bilharCamera(void) {
    void cameraFixa(float, float, float, float, float); static float C[5], ang; float x, y, tx, ty, D, h, q[5], k, dt = dtQuadro < .1f ? dtQuadro : .1f; int i, alto = andando_ || vez || fim_; if (!ativo) return;
    if (porCima) { naSala(0, 0, &x, &y); q[0] = x - cosf(TA) * 1.75f; q[1] = topo + 2.15f; q[2] = -(y - sinf(TA) * 1.75f); q[3] = atan2f(cosf(TA), -sinf(TA)); q[4] = -.86f; }
    else {
        if (!alto) ang = mira; { float c = cosf(ang), s = sinf(ang), bx = alto ? 0 : B[0].x, bz = alto ? 0 : B[0].z, fr = alto ? 0 : .45f, l, w; int parou = 0; posto(&x, &y); D = alto ? 2.25f : sqrtf((x - B[0].x) * (x - B[0].x) + (y - B[0].z) * (y - B[0].z)) + .95f; h = alto ? 1.95f : 1.55f; w = alto ? 0 : -.50f;
            for (l = .6f; l < D && !parou; l += .1f) { naSala(bx - c * l + s * w, bz - s * l - c * w, &x, &y); if (salaParede(x, y) && l > 1.1f) parou = 1; } l -= .1f; if (parou) l -= .2f; /* the wall of the bar */
            naSala(bx - c * l + s * w, bz - s * l - c * w, &x, &y); naSala(bx + c * fr, bz + s * fr, &tx, &ty); if (l < D - .15f) h += (D - l) * .5f; if (h > 2.1f) h = 2.1f;
            q[0] = x; q[1] = topo + h; q[2] = -y; q[3] = atan2f(tx - x, -(ty - y)); q[4] = -atan2f(h, sqrtf((tx - x) * (tx - x) + (ty - y) * (ty - y))); } }
    k = camOk ? 1 - expf(-(alto || porCima ? 3.2f : 6) * dt) : 1; camOk = 1; for (i = 0; i < 5; i++) C[i] += (i == 3 ? dir(q[3] - C[3]) : q[i] - C[i]) * k; cameraFixa(C[0], C[1], C[2], C[3], C[4]);
}
/* linha da mira: ate a primeira bola (ou tabela), a bola fantasma no ponto do choque e para onde a outra vai */
static float choque(int *qual) { float c = cosf(mira), s = sinf(mira), m = 9; int i; *qual = -1; for (i = 1; i < NB; i++) { if (B[i].dentro) continue; float dx = B[i].x - B[0].x, dz = B[i].z - B[0].z, l = dx * c + dz * s, p = dx * s - dz * c, q = 4 * RB * RB - p * p; if (l > 0 && q > 0 && (l - sqrtf(q)) < m) { m = l - sqrtf(q); *qual = i; } }
    { float a = c > 1e-3f ? (MESA_X - RB - B[0].x) / c : c < -1e-3f ? (-MESA_X + RB - B[0].x) / c : 9, b = s > 1e-3f ? (MESA_Z - RB - B[0].z) / s : s < -1e-3f ? (-MESA_Z + RB - B[0].z) / s : 9; if (a < m) { m = a; *qual = -1; } if (b < m) { m = b; *qual = -1; } } return m; }
/* ---- taco: madeira clara, cabo escuro, ponteira branca com giz */
#define GT 6
static float tv[6 * (GT + 1)][6]; static u16 tt[5 * GT * 2][4]; static int ttex = -1;
static void tacoFaz(void) {
    static struct { TexD t; u8 px[16 * 8]; } b __attribute__((aligned(16))); static const u8 COR[4][3] = {{28, 20, 18}, {188, 138, 78}, {236, 232, 220}, {52, 92, 170}};
    static const float PERF[6][3] = {{0, .0155f, 0}, {.30f, .0145f, 0}, {.31f, .0145f, 1}, {.975f, .0072f, 1}, {.985f, .0072f, 2}, {1, .0068f, 3}}; int i, j, n = 0; memset(&b, 0, sizeof b); b.t.id = ttex = texNovo(); b.t.w = b.t.h = 16;
    for (i = 0; i < 4; i++) { memcpy(b.t.pal + i * 4, COR[i], 3); b.t.pal[i * 4 + 3] = 128; } for (i = 0; i < 16; i++) for (j = 0; j < 8; j++) b.px[i * 8 + j] = j * 0x11; texPega(&b.t); manda(); espera();
    for (i = 0; i < 6; i++) for (j = 0; j <= GT; j++) { float a = j * 2 * PI / GT, *v = tv[i * (GT + 1) + j]; v[0] = cosf(a) * PERF[i][1]; v[1] = sinf(a) * PERF[i][1]; v[2] = PERF[i][0]; v[3] = (PERF[i][2] * 2 + 1) / 16; v[4] = .5f; v[5] = .8f + .25f * sinf(a); }
    for (i = 0; i + 1 < 6; i++) for (j = 0; j < GT; j++) { u16 a = i * (GT + 1) + j, c = a + GT + 1; u16 x[2][4] = {{a, a + 1, c, 0}, {a + 1, c + 1, c, 0}}; memcpy(tt[n], x, sizeof x); n += 2; }
}
/* de a (cabo) ate b (ponta), no mundo */
static void taco(const float *a, const float *b) { float d[3], u[3], w[3], L[12], n, h; int i; if (ttex < 0) tacoFaz(); for (i = 0; i < 3; i++) d[i] = b[i] - a[i]; n = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]) + 1e-5f; h = sqrtf(d[0] * d[0] + d[2] * d[2]);
    if (h < .05f * n) { u[0] = 1; u[1] = u[2] = 0; } else { u[0] = d[2] / h; u[1] = 0; u[2] = -d[0] / h; } w[0] = (d[1] * u[2] - d[2] * u[1]) / n; w[1] = (d[2] * u[0] - d[0] * u[2]) / n; w[2] = (d[0] * u[1] - d[1] * u[0]) / n;
    for (i = 0; i < 3; i++) { L[i * 4] = u[i]; L[i * 4 + 1] = w[i]; L[i * 4 + 2] = d[i]; L[i * 4 + 3] = a[i]; } luzFator = 1; projeta(L, tv[0], 6, 6 * (GT + 1), 1); triTela(ttex, 5 * GT * 2, tt[0], -3); }
/* o taco e as maos de um jogador: na mira o taco vai da ponta (perto da branca) para tras, por cima da madeira; esperando, fica em pe ao lado do corpo */
static void linhaTaco(int k, float *a, float *b, float *m0, float *m1) {
    float x, z, c, s, D, L, p, sobe = .075f; static float bx0, bz0, mi; naSala(J[k].x, J[k].z, &x, &z);
    if (J[k].fase == 0 || J[k].fase == 4) { float r = J[k].r, fx = J[k].x + cosf(r) * .24f - sinf(r) * .30f, fz = J[k].z + sinf(r) * .24f + cosf(r) * .30f, wx, wy; naSala(fx, fz, &wx, &wy); if (J[k].fase == 4) {} a[0] = wx; a[1] = PISO + .02f; a[2] = -wy; b[0] = wx; b[1] = PISO + 1.47f; b[2] = -wy; m1[0] = wx; m1[1] = PISO + 1.06f; m1[2] = -wy; m0[1] = -99; return; }
    if (J[k].fase == 1) { bx0 = B[0].x; bz0 = B[0].z; mi = mira; } c = cosf(mi); s = sinf(mi); D = (bx0 - J[k].x) * c + (bz0 - J[k].z) * s; L = D + .25f > 1.47f ? D + .25f : 1.47f;
    p = J[k].fase == 1 ? recua + RB : J[k].fase == 2 ? (J[k].t < .09f ? .1f - J[k].t * 2.2f : -.10f) : -.05f;
    { float q[4][2]; int i; q[0][0] = p; q[1][0] = p + L; q[2][0] = D - .62f > p + .16f ? D - .62f : p + .16f; q[3][0] = D + .10f + p - RB; if (q[3][0] > p + L - .06f) q[3][0] = p + L - .06f; float *o[4] = {b, a, m0, m1};
      for (i = 0; i < 4; i++) { float wx, wy, l = q[i][0]; naSala(bx0 - c * l, bz0 - s * l, &wx, &wy); o[i][0] = wx; o[i][1] = topo + RB + .012f + l * sobe; o[i][2] = -wy; } }
}
/* mundo -> espaco do corpo (direita, frente, cima), para as maos agarrarem o taco */
static void maos(int k, Pose *s, float x, float y, float z, float r) {
    float a[3], b[3], m[2][3], sr = sinf(r), cr = cosf(r); int i; linhaTaco(k, a, b, m[0], m[1]);
    for (i = 0; i < 2; i++) { float dx = m[i][0] - x, dz = m[i][2] - z; if (m[i][1] < -50) continue; s->ik[i].alvo[0] = -cr * dx + sr * dz; s->ik[i].alvo[1] = sr * dx + cr * dz; s->ik[i].alvo[2] = m[i][1] - y - 1 + (i ? .03f : .035f); s->ik[i].peso = 1; }
}
static int gizando(void) { return tGiz < 2.2f && J[0].fase == 0; }
int bilharPose(Pose *s, float x, float y, float z, float r) { if (!ativo) return 0; if (gizando()) return 1; maos(0, s, x, y, z, r); if (J[0].fase == 1 || J[0].fase == 2) { s->gOlhaP = .25f; } return 1; } /* Niko */
/* o adversario: um fregues do bar */
static Pose pAdv; static int cAdv = -1;
int bilharAndando(void) { return J[1].fase == 4; }
void bilharAdversario(const Modelo *m, float dt) {
    float x, z, r; int f = J[1].fase, c; static float cur; if (!ativo || !m) return; naSala(J[1].x, J[1].z, &x, &z); z = -z; r = rumoDe(J[1].r);
    c = modeloClipe(m, f == 4 ? "walk" : "idle"); if (c < 0) c = modeloClipe(m, "idle"); if (c < 0) return; pAdv.sobre = -1; cAdv = c; poseToca(&pAdv, c, dt, 1, m); poseLimpa(&pAdv); cur += ((f == 1 || f == 2 ? .85f : 0) - cur) * (1 - expf(-7 * dt)); pAdv.inclina = cur; pAdv.gOlhaP = cur * .55f; maos(1, &pAdv, x, PISO, z, r); modeloPose(m, &pAdv); modeloDesenha(m, &pAdv, x, PISO, z, r);
}
/* as bolas e a mira, na mesa (chamado no desenho da sala) */
void bilharMesa(const void *pecas, int primeira) {
    void bolaDesenha(int peca, float x, float y, float z); int i, k; float x, y; if (!ativo || primeira < 0) return; (void)pecas;
    for (i = 0; i < NB; i++) if (!B[i].dentro || cai[i] < 1) { naSala(B[i].x, B[i].z, &x, &y); bolaDesenha(primeira + i, x, y, topo + RB - (B[i].dentro ? cai[i] * cai[i] * .11f : 0)); }
    if (!andando_ && !fim_ && !B[0].dentro) { float d, l = choque(&k), c = cosf(mira), s = sinf(mira); int a_ = vez ? 45 : 110;
        for (d = .06f; d < l; d += .06f) { naSala(B[0].x + c * d, B[0].z + s * d, &x, &y); brilho(x, topo + .012f, -y, .010f, 255, 255, 255, a_); }
        if (!vez) { float gx = B[0].x + c * l, gz = B[0].z + s * l; for (i = 0; i < 12; i++) { naSala(gx + cosf(i * PI / 6) * RB, gz + sinf(i * PI / 6) * RB, &x, &y); brilho(x, topo + .02f, -y, .007f, 255, 255, 255, 120); }
            if (k > 0) { float ux = (B[k].x - gx) / (2 * RB), uz = (B[k].z - gz) / (2 * RB); for (d = .05f; d < .42f; d += .05f) { naSala(B[k].x + ux * d, B[k].z + uz * d, &x, &y); brilho(x, topo + .012f, -y, .010f, 255, 205, 70, 120); } } } }
}
void bilharTacos(void) { int k; float a[3], b[3], m[2][3]; if (ativo) for (k = 0; k < 2; k++) { linhaTaco(k, a, b, m[0], m[1]); taco(a, b); } }
/* the screen: names, the balls each one has potted, whose turn it is, and the end */
static const u8 CORB[NB][3] = {{240, 236, 220}, {232, 184, 28}, {28, 60, 160}, {190, 30, 30}, {92, 40, 120}, {222, 104, 24}, {24, 110, 56}, {112, 28, 36}};
void bilharDesenha(void) {
    if (!ativo) return; float e = LARG / 512.0f, W = 158 * e, x0 = LARG / 2 - W - 3 * e, Y = 26; int k, i, n; char t_[64]; static const char *N[2] = {"NIKO", "OPPONENT"};
    for (k = 0; k < 2; k++) { float x = x0 + k * (W + 6 * e); int agora = vez == k && !fim_; caixa(x, Y, W, 48, 0x58); retangulo(x, Y, W, 2, agora ? 230 : 70, agora ? 160 : 66, agora ? 92 : 62, 0x80); escreve(x + 9 * e, Y + 7, .8f, agora ? 0x80808080 : 0x80505050, N[k]);
        for (n = 0, i = 0; i < nquem; i++) if (quem_[i] >> 4 == k) { const u8 *c = CORB[quem_[i] & 15]; disco_(x + (16 + n * 16) * e, Y + 35, 6 * e, 6, c[0], c[1], c[2]); n++; } for (; n < 4; n++) retangulo(x + (15 + n * 16) * e, Y + 34, 3 * e, 3, 110, 110, 110, 0x50);
        sprintf(t_, "%d", pontos[k]); titulo(x + W - 10 * e - larguraTitulo(t_), Y + 9, 1, agora ? 0x80426080 : 0x80505050, t_); }
    if (!fim_ && tVez < 1.7f) { const char *q = vez ? "Opponent's turn" : "Your turn"; float a = tVez < .2f ? tVez * 5 : tVez > 1.3f ? (1.7f - tVez) * 2.5f : 1, d = tVez < .2f ? (1 - tVez * 5) * 30 : 0; titulo(LARG / 2 - larguraTitulo(q) / 2 - d * e, 104, 1, (u32)(128 * a) << 24 | (vez ? 0x707070 : 0x426080), q); }
    if (fim_) { const char *q = pontos[0] > pontos[1] ? "You win" : pontos[0] == pontos[1] ? "Draw" : "You lose"; float a = tFim < .3f ? tFim / .3f : 1, x = LARG / 2 - 110 * e; u32 A = (u32)(128 * a) << 24; caixa(x, 150, 220 * e, 104, (int)(0x60 * a)); retangulo(x, 150, 220 * e, 2, 188, 130, 74, (int)(128 * a)); titulo(LARG / 2 - larguraTitulo(q) * .65f, 164, 1.3f, A | 0x426080, q);
        sprintf(t_, "%d  -  %d", pontos[0], pontos[1]); escreve(LARG / 2 - larguraTexto(t_) * .55f, 206, 1.1f, A | 0x808080, t_); sprintf(t_, pontos[0] < pontos[1] ? "-$20" : pontos[0] == pontos[1] ? "Bet returned" : "+$20"); escreve(LARG / 2 - larguraTexto(t_) * .475f, 230, .95f, A | (pontos[0] < pontos[1] ? 0x303080 : 0x408040), t_); if (tFim > .8f) dicaMeio(ALT - 40, .85f, "X: done"); return; }
    if (vez || andando_) { dicaMeio(ALT - 40, .8f, "Triangle: change view      O: give up"); return; }
    caixa(LARG / 2 - 102 * e, ALT - 76, 204 * e, 26, 0x48); retangulo(LARG / 2 - 102 * e, ALT - 76, 204 * e, 2, 188, 130, 74, 0x70); escreve(LARG / 2 - 90 * e, ALT - 69, .55f, 0x80606060, "POWER"); medidor(LARG / 2 - 48 * e, ALT - 67, 139 * e, forca, 24, 0);
    dicaMeio(ALT - 40, .8f, "Stick  aim     Square: fine aim     X: hold for power     Triangle: view     O: give up");
}
/* player.c: onde o Niko esta e o que faz: fase 0 parado, 1 mira, 2 tacada, 3 levanta, 4 anda */
int bilharNiko(float *x, float *z, float *r, int *fase, float *t) { float sx, sy; if (!ativo) return 0; naSala(J[0].x, J[0].z, &sx, &sy); *x = sx; *z = -sy; *r = rumoDe(J[0].r); *fase = J[0].fase; *t = J[0].fase == 3 ? J[0].t - .33f : J[0].t; if (gizando()) { *fase = 5; *t = tGiz; } return 1; }
int bilharVez(void) { return !ativo ? -1 : andando_ ? 2 : vez; } /* teste */
void bilharTeste(int q) { if (q == 0) { vez = 1; tGiz = 0; tIA = -5; } else { int i; pontos[0] = 5; pontos[1] = 2; for (i = 1; i < NB; i++) { B[i].dentro = 1; quem_[i - 1] = i | (i == 2 || i == 6) << 4; } nquem = 7; vez = 0; andando_ = 0; } } /* bench */

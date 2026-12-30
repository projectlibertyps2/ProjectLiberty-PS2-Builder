/* camera de acao (Circulo dentro de um veiculo): alterna planos de cinema enquanto o jogador continua dirigindo.
   Mexe so na camera do quadro: guarda yaw e pit e devolve no quadro seguinte, como o R3 (olhar para tras). */
#include "../character/model.h"
enum { BEIRA, RODA, ALTO, CAPO, LADO, FRENTE, NPLANO };
static const float DURA[NPLANO] = {7, 4.5f, 5, 4.5f, 5, 4.5f};
static int ligada, plano = -1, guardou, ult; static float tP, tTapa, tAviso, gY, gP, fX, fY, fZ, lado_ = 1, rS, vS, aX, aZ;
int acaoPos; /* debug: mostra a posicao na tela */
int acaoLigada(void) { return ligada; } int acaoPlano(void) { return ligada && guardou ? plano : -1; }
void acaoLiga(int l) { ligada = l; plano = -1; if (l) tAviso = 3; }
void acaoDesfaz(void) { if (guardou) { yaw = gY; pit = gP; guardou = 0; } }
static int livre(float ax, float ay, float az, float bx, float by, float bz) { /* nada entre o veiculo e a camera */
    float dx = bx - ax, dy = by - ay, dz = bz - az, d = sqrtf(dx * dx + dy * dy + dz * dz), f; int e, n = (int)(d / 1.2f) + 2; if (n > 22) n = 22;
    for (e = 1; e <= n; e++) { float u = e / (float)n, x = ax + dx * u, y = ay + dy * u, z = az + dz * u, qx = x, qz = z; paredes(&qx, y - 1.15f, &qz); if (fabsf(qx - x) + fabsf(qz - z) > .03f) return 0; f = chao(x, z, y + .4f); if (f > -1e8f && f > y - .18f) return 0; }
    return 1;
}
/* camera (c) e ponto olhado (o) do plano p; k: tamanho do veiculo (1 carro, 2,3 helicoptero) */
static void onde(int p, float k, float *c, float *o) {
    float s = sinf(rS), co = cosf(rS), base = k > 1.5f ? 1.6f : .75f, f = 0, r = 0, a = 0, of = 0, or_ = 0, oa = base; /* direita = (-co, s) */
    switch (p) {
        case BEIRA: c[0] = fX; c[1] = fY; c[2] = fZ; o[0] = px; o[1] = py + base; o[2] = pz; return;
        case RODA: f = -2.9f * k; r = 1.75f * k; a = .5f * k; of = 7 * k; or_ = .9f * k; oa = .75f * k; break;
        case ALTO: f = -8.5f * k; r = 2.5f * k; a = 8.5f * k; of = 3 * k; break;
        case CAPO: f = 4.0f * k; r = .5f; a = 1.55f * k; of = -1; oa = .95f * k; break;
        case LADO: f = 1.2f * k + sinf(tP * .5f) * 1.5f * k; r = 5.2f * k; a = 1.0f * k; break;
        default: f = 7.5f * k; r = -2.4f * k; a = .75f * k; break;
    }
    r *= lado_; or_ *= lado_; c[0] = px + s * f - co * r; c[1] = py + a; c[2] = pz + co * f + s * r; o[0] = px + s * of - co * or_; o[1] = py + oa; o[2] = pz + co * of + s * or_;
}
static int serve(int p, float k) { float c[3], o[3]; onde(p, k, c, o); return livre(px, py + (k > 1.5f ? 1.8f : 1.1f), pz, c[0], c[1], c[2]); }
static void escolhe(float k) {
    int i, p; tP = tTapa = 0;
    for (i = 1; i <= NPLANO; i++) { p = (ult + i) % NPLANO; lado_ = (quadroN >> 3) & 1 ? 1 : -1;
        if (p == BEIRA) { float d, h; int q; if (vS < 5) continue; d = 7 + vS * 1.5f; if (d > 45) d = 45; for (q = 0; q < 2; q++, lado_ = -lado_) { fX = px + sinf(rS) * d - cosf(rS) * lado_ * 4.6f * k; fZ = pz + cosf(rS) * d + sinf(rS) * lado_ * 4.6f * k; h = k > 1.5f ? py - 2 : chao(fX, fZ, py + 2.5f); if (h < -1e8f) continue; fY = h + 1.25f; if (serve(BEIRA, k)) { plano = ult = p; return; } } continue; }
        if (serve(p, k)) { plano = ult = p; return; } lado_ = -lado_; if (serve(p, k)) { plano = ult = p; return; } }
    plano = -1;
}
/* chamado depois de o jogo ter posto a camera normal. veic: 0 a pe, 1 carro ou moto, 2 helicoptero */
void acaoAnda(float dt, u16 novo, int veic) {
    float k = veic == 2 ? 2.3f : 1, c[3], o[3], d, vx, vz;
    if (tAviso > 0) tAviso -= dt;
    if (!veic) { ligada = 0; plano = -1; aX = px; aZ = pz; return; }
    if (novo & PAD_CIRCLE) { acaoLiga(!ligada); som("menu_mexe", 60); }
    if (!ligada || dt <= 0) { rS = rumo; aX = px; aZ = pz; return; }
    vx = (px - aX) / dt; vz = (pz - aZ) / dt; aX = px; aZ = pz; d = sqrtf(vx * vx + vz * vz); if (d < 90) vS += (d - vS) * (1 - expf(-3 * dt)); d = rumo - rS; rS += atan2f(sinf(d), cosf(d)) * (1 - expf(-7 * dt));
    tP += dt; if (plano >= 0) { d = (px - fX) * (px - fX) + (pz - fZ) * (pz - fZ); if (tP > DURA[plano] || (plano == BEIRA && (d > 55 * 55 || (tP > 2 && vS < 2)))) plano = -1; }
    if (plano < 0 && (tP > .5f || tP == dt)) escolhe(k); else if (plano >= 0 && (quadroN & 3) == 0) { tTapa = serve(plano, k) ? 0 : tTapa + dt * 4; if (tTapa > .3f) escolhe(k); }
    if (plano < 0) return; /* nenhum plano livre: fica a camera normal */
    onde(plano, k, c, o); gY = yaw; gP = pit; guardou = 1; cx = c[0]; cy = c[1]; cz = c[2]; vx = o[0] - cx; vz = o[2] - cz; yaw = atan2f(vx, vz); pit = atan2f(o[1] - cy, sqrtf(vx * vx + vz * vz)); if (pit > 1.2f) pit = 1.2f; if (pit < -1.3f) pit = -1.3f;
}
void acaoHud(void) { char s[64]; if (tAviso > 0 && ligada) { const char *q = "Action camera     O: normal camera"; texto(LARG / 2 - larguraTexto(q) / 2, ALT - 60, q); }
    if (acaoPos) { sprintf(s, "%.0f %.1f %.0f", px, py, pz); escreve(18, 58, .9f, 0x80D0D0D0, s); } }

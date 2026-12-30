/* socorro: ambulancia para pedestre caido e bombeiros para fogo. O carro aparece perto (carroCria), vai sozinho ate o local
   com sirene e luzes, fica um tempo (os bombeiros apagam o fogo) e vai embora. Modelos: ambulance e firetruk do GTA IV (tools/cars.py). */
#include "../character/model.h"
extern int dirigindo;
int carroCria(int tipo); int carroUltimo(void); void carroEstado(int i, float *x, float *z, float *vx, float *vz); float carroRumoDe(int i); void carroSolta(int i);
void carroGuia(int i, float lx, u16 t, float dt); void carroLarga(int i); void fogosApaga(float x, float z, float r); int fogosAtivos(void);
#define T_AMBUL 21
#define T_BOMBEIRO 22
int carroVemDeLonge(int q, int tipo, float x, float z), carroChegou(int q); void carroRotaFim(int q);
static struct { int car, fase; float x, z, t; } S[2];
/* a equipe: dois saem do carro, correm ate o local, trabalham e voltam. Paramedicos: um faz a massagem cardiaca (medic.wad do jogo), o outro acompanha */
Modelo *pedSocorro(int q); int pedVitima(float x, float z); int pedCorpo(int i, float *c, float *dir); void pedReanima(int i, int vive); void carroAbre(int i, int aberta); void carroBanco(int i, float *x, float *y, float *z);
enum { E_NADA, E_VAI, E_DESCE, E_FAZ, E_SOBE, E_VOLTA, E_FIM };
static struct { int est, clipe, cpr; float x, y, z, r, t, ax, az; Pose p; } E[2][2]; static int vitima[2] = {-1, -1}; static Modelo cprM; static int cprPronto;
static int equipeFora(int q) { return E[q][0].est || E[q][1].est; }
static void equipeZera(int q) { E[q][0].est = E[q][1].est = E_NADA; vitima[q] = -1; }
static void equipeSai(int q) { int k; float x, z, vx, vz, r = carroRumoDe(S[q].car); carroEstado(S[q].car, &x, &z, &vx, &vz); for (k = 0; k < 2; k++) { float l = k ? -1.7f : 1.7f; memset(&E[q][k], 0, sizeof E[q][k]); E[q][k].x = x + cosf(r) * l + sinf(r) * 1.2f; E[q][k].z = z - sinf(r) * l + cosf(r) * 1.2f; E[q][k].y = chao(E[q][k].x, E[q][k].z, py + 3); if (E[q][k].y < -1e8f) E[q][k].y = py; E[q][k].r = r; E[q][k].ax = E[q][k].x; E[q][k].az = E[q][k].z; E[q][k].est = E_VAI; E[q][k].p.sobre = -1; E[q][k].p.clipe = -1; E[q][k].p.mistura = 1; } carroAbre(S[q].car, 1); som("porta", 70); }
static int equipeCorre(int q, int k, float tx, float tz, float dist, float dt) { /* corre em linha reta, sem atravessar parede; 1 = chegou */
    float dx = tx - E[q][k].x, dz = tz - E[q][k].z, d = sqrtf(dx * dx + dz * dz), a, v = d > 2.5f ? 3.7f : 1.5f, y; if (d <= dist) return 1; a = atan2f(dx, dz) - E[q][k].r; a = atan2f(sinf(a), cosf(a)); E[q][k].r += a * (dt < .1f ? dt * 9 : .9f);
    E[q][k].x += dx / d * v * dt; E[q][k].z += dz / d * v * dt; paredes(&E[q][k].x, E[q][k].y, &E[q][k].z); y = chaoPasso(E[q][k].x, E[q][k].z, E[q][k].y + 1.1f); if (y > -1e8f) E[q][k].y += (y - E[q][k].y) * (dt < .08f ? dt * 12 : 1); E[q][k].clipe = d > 2.5f ? 2 : 1; return 0; }
static void equipeAnda(int q, float dt) {
    int k; float c[3] = {S[q].x, py, S[q].z}, dir = 0; int tem = !q && pedCorpo(vitima[q], c, &dir);
    for (k = 0; k < 2; k++) { float tx, tz, r_ = dir + (k ? -PI / 2 : PI / 2); if (!E[q][k].est || E[q][k].est == E_FIM) continue; E[q][k].t += dt; E[q][k].clipe = 0; E[q][k].cpr = 0;
        if (E[q][k].est == E_VAI) { tx = c[0]; tz = c[2]; if (tem) { tx -= sinf(r_) * (k ? 1.1f : .75f); tz -= cosf(r_) * (k ? 1.1f : .75f); } if (equipeCorre(q, k, tx, tz, tem ? .25f : q ? 3.2f + k * .8f : 1.2f, dt) || E[q][k].t > 15) { E[q][k].est = !q && !k && tem && E[q][k].t <= 15 ? E_DESCE : E_FAZ; E[q][k].t = 0; } }
        else if (E[q][k].est <= E_SOBE) { /* ajoelha ao lado do corpo, com as maos no peito; o outro fica de pe olhando */
            float a = (tem ? r_ : atan2f(c[0] - E[q][k].x, c[2] - E[q][k].z)) - E[q][k].r; a = atan2f(sinf(a), cosf(a)); E[q][k].r += a * (dt < .1f ? dt * 8 : .8f);
            if (!q && !k && cprPronto && (tem || E[q][k].est != E_FAZ)) { E[q][k].cpr = E[q][k].est - E_DESCE + 1; if (tem && E[q][k].p.temPose && E[q][k].est == E_FAZ && cprM.memb[1][2] >= 0) { const float *g = E[q][k].p.G[cprM.memb[1][2]]; float s_ = sinf(E[q][k].r), k_ = cosf(E[q][k].r), ex = c[0] - (E[q][k].x - k_ * g[3] + s_ * g[7]), ez = c[2] - (E[q][k].z + s_ * g[3] + k_ * g[7]), u = dt < .1f ? dt * 5 : .5f; E[q][k].x += ex * u; E[q][k].z += ez * u; } }
            if (E[q][k].est == E_DESCE && E[q][k].t > 2.4f) { E[q][k].est = E_FAZ; E[q][k].t = 0; }
            else if (E[q][k].est == E_FAZ && (q ? E[q][k].t > 5 && !fogosAtivos() : E[q][k].t > (k ? 14.5f : 12))) { if (!q && !k && E[q][k].cpr) { E[q][k].est = E_SOBE; } else E[q][k].est = E_VOLTA; E[q][k].t = 0; }
            else if (E[q][k].est == E_SOBE && E[q][k].t > 2.4f) { if (tem) pedReanima(vitima[q], vitima[q] % 3 != 0); E[q][k].est = E_VOLTA; E[q][k].t = 0; } }
        else if (equipeCorre(q, k, E[q][k].ax, E[q][k].az, .5f, dt) || E[q][k].t > 15) E[q][k].est = E_FIM;
    }
}
int socorroMedico(int q, int k, float *a) { a[0] = E[q][k].x; a[1] = E[q][k].y; a[2] = E[q][k].z; a[3] = E[q][k].r; return E[q][k].est; } /* teste */
void socorroDesenha(void) {
    static const char *N_[3] = {"idle", "walk", "run"}, *K_[3] = {"cpr_in", "cpr", "cpr_out"}; int q, k; if (interior) return;
    for (q = 0; q < 2; q++) { Modelo *m, *v; if (!equipeFora(q) || !(m = pedSocorro(q))) continue; if (!q) { cprM = *m; modeloAnim(&cprM, "PED50A.DAT"); cprPronto = cprM.ncl == 3; }
        for (k = 0; k < 2; k++) { Pose *p = &E[q][k].p; int c; static int era[2][2]; if (!E[q][k].est || E[q][k].est == E_FIM) continue; v = E[q][k].cpr && !q && cprPronto ? &cprM : m; if (era[q][k] != (v == &cprM)) { era[q][k] = v == &cprM; p->clipe = -1; p->tMist = .3f; }
            c = v == &cprM ? modeloClipe(v, K_[E[q][k].cpr - 1]) : modeloClipe(v, N_[E[q][k].clipe]); poseToca(p, c, dtQuadro, v != &cprM || E[q][k].cpr == 2, v); modeloPose(v, p); p->temPose = 1; modeloDesenha(v, p, E[q][k].x, E[q][k].y, E[q][k].z, E[q][k].r); } }
}
void socorroChama(int q, float x, float z) { if (S[q].fase || interior || (x - px) * (x - px) + (z - pz) * (z - pz) > 120 * 120) return; /* so o que acontece perto do jogador */ equipeZera(q); S[q].fase = 1; S[q].x = x; S[q].z = z; S[q].t = 0; S[q].car = -1; }
int socorroCarro(int i) { return i >= 0 && ((S[0].fase >= 2 && S[0].car == i) || (S[1].fase >= 2 && S[1].car == i)); }
int socorroSirene(float *x, float *z) { int q; for (q = 0; q < 2; q++) if (S[q].fase == 2 && S[q].car >= 0) { float vx, vz; carroEstado(S[q].car, x, z, &vx, &vz); return 1; } return 0; }
void socorroAnda(float dt) {
    int q;
    for (q = 0; q < 2; q++) {
        float x, z, vx, vz, dx, dz, d; if (!S[q].fase) { if (equipeFora(q)) equipeZera(q); continue; } S[q].t += dt;
        if (!q) { float c_[3], r_; if (vitima[q] < 0 && S[q].fase < 3) vitima[q] = pedVitima(S[q].x, S[q].z); if (S[q].fase < 4 && pedCorpo(vitima[q], c_, &r_)) { S[q].x = c_[0]; S[q].z = c_[2]; } } if (S[q].fase == 2) pedSocorro(q); /* o corpo da equipe vem do disco durante a viagem */
        if (S[q].fase == 1) { /* espera um pouco e aparece por perto */
            if ((S[q].x - px) * (S[q].x - px) + (S[q].z - pz) * (S[q].z - pz) > 150 * 150 || interior) { S[q].fase = 0; continue; } /* o jogador foi para longe */
            if (S[q].t > (q ? 5 : 8)) { static u32 quando; int c_ = -1, carroAdianta(int), carroPedeForca(int); carroAdianta(q ? T_BOMBEIRO : T_AMBUL); if (S[q].t > 25) carroPedeForca(q ? T_BOMBEIRO : T_AMBUL); if (quadroN - quando > 12) { quando = quadroN; c_ = carroVemDeLonge(q, q ? T_BOMBEIRO : T_AMBUL, S[q].x, S[q].z); } if (c_ >= 0) { S[q].car = c_; S[q].fase = 2; S[q].t = 0; } else if (S[q].t > 45) S[q].fase = 0; } /* nasce longe, fora da vista, e vem pelas ruas com a sirene */
            continue;
        }
        carroEstado(S[q].car, &x, &z, &vx, &vz); if (x > 9e5f || S[q].car == dirigindo) { if (S[q].car >= 0) carroLarga(S[q].car); carroRotaFim(q); S[q].fase = 0; continue; }
        dx = S[q].x - x; dz = S[q].z - z; d = sqrtf(dx * dx + dz * dz);
        if (S[q].fase == 2) { /* vai ate o local */
            if (carroChegou(q) || S[q].t > 60) { if (d > 45) { carroRotaFim(q); S[q].fase = 0; continue; } S[q].fase = 3; S[q].t = 0; equipeSai(q); }
        } else if (S[q].fase == 3) { /* no local */
            carroGuia(S[q].car, 0, PAD_R1, dt); equipeAnda(q, dt); if (q && S[q].t > 4) fogosApaga(S[q].x, S[q].z, 15);
            if ((E[q][0].est == E_FIM && E[q][1].est == E_FIM) || S[q].t > 50 || (!equipeFora(q) && S[q].t > (q ? 9 : 12) && (!q || !fogosAtivos()))) { equipeZera(q); carroAbre(S[q].car, 0); som("porta", 70); S[q].fase = 4; S[q].t = 0; }
        } else { /* vai embora e some */
            if (S[q].t > 1) { carroRotaFim(q); S[q].fase = 0; } /* segue viagem pelo transito e some longe */
        }
    }
}
int socorroPos(int q, float *a) { float vx, vz; a[0] = S[q].x; a[1] = S[q].z; a[2] = a[3] = 0; if (S[q].fase >= 2) carroEstado(S[q].car, &a[2], &a[3], &vx, &vz); return S[q].car; }
int socorroInfo(int q, float *d) { float x, z, vx, vz; *d = -1; if (S[q].fase >= 2) { carroEstado(S[q].car, &x, &z, &vx, &vz); *d = sqrtf((x - S[q].x) * (x - S[q].x) + (z - S[q].z) * (z - S[q].z)); } return S[q].fase; } /* teste */

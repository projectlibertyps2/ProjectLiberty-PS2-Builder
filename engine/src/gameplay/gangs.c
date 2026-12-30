/* gangues nos bairros do jogo original: paradas ate serem provocadas, depois atiram */
#include "../character/model.h"
#include "../character/ragdoll.h"
extern int vida;
int quedaDe(float r, float dx, float dz);
#define NG 4
#define NB 4
#define MB_(b) &mod_[areas[area].mod], &(b)->pose, (b)->x, (b)->y, (b)->z, &(b)->r
enum { PARADO, ATACA, MORTO };
typedef struct { int vivo, estado, queda, saude; float x, y, z, r, t, cad; Pose pose; float voo[3], tomba; } Bandido; int voa(float *x, float *y, float *z, float *v, float dt);
typedef struct { float x, z; int mod; } Area;
static const Area areas[] = {{1180, 1030, 0}, {1500, 475, 1}, {850, -1075, 2}, {-200, -825, 3}, {60, 450, 2}, {-950, -875, 3}};
static Modelo mod_[NG]; static Late late_[NG]; static int ok[NG], C[NG][7], mao[NG], area = -1; static Bandido B[NB]; static float raiva;
int bandidosN(int armados) { int i, n = 0; for (i = 0; i < NB; i++) n += B[i].vivo && (armados ? B[i].estado == ATACA : B[i].estado != MORTO); return n; }
int actorTarget(int i, float *x, float *y, float *z); void actorHurt(int i, int dano), actorThrow(int i, float dx, float dz, float f); /* r88: the people of the missions come after the four of the gang */
int bandidoAlvo(int i, float *x, float *y, float *z) { if (i >= NB) return actorTarget(i - NB, x, y, z); if (interior) return 0; Bandido *b = &B[i]; if (i >= NB || area < 0 || !b->vivo || b->estado == MORTO) return 0; *x = b->x; *y = b->y; *z = b->z; return b->saude; }
void bandidoArremessa(int i, float dx, float dz, float f) { Bandido *b = &B[i]; float d = sqrtf(dx * dx + dz * dz) + .01f; if (i >= NB) { actorThrow(i - NB, dx, dz, f); return; } if (!b->vivo) return; /* r76 */
    if (area >= 0 && bonecoJoga(MB_(b), dx / d * (2.5f + 9 * f), 2.4f + 5.5f * f, dz / d * (2.5f + 9 * f), 4 * f, b->estado != MORTO)) { b->voo[0] = b->voo[1] = b->voo[2] = 0; if (b->estado != MORTO) b->tomba = 2; return; }
    b->voo[0] = dx / d * (2.5f + 9 * f); b->voo[2] = dz / d * (2.5f + 9 * f); b->voo[1] = 2.2f + 5.5f * f; b->queda = quedaDe(b->r, -dx, -dz); b->pose.clipe = -1; b->pose.sobre = -1; if (b->estado != MORTO) b->tomba = 3; }
extern int golpeForte; void bandidoFere(int i, int dano) {
    if (i >= NB) { actorHurt(i - NB, dano); return; } Bandido *b = &B[i]; float dx_ = b->x - px, dz_ = b->z - pz, d_ = sqrtf(dx_ * dx_ + dz_ * dz_) + .01f; if (b->estado == MORTO) return; raiva = 20; b->saude -= dano; if (b->saude > 0) { flinchPoe(&b->pose, b->r, dx_, dz_, .8f + dano * .006f); if ((golpeForte || dano >= 60 || b->saude < 35) && area >= 0 && d_ < 45 && (golpeForte || (b->saude / 7 & 1)) && bonecoTiro(MB_(b), dx_ / d_, dz_ / d_, 0, -1)) b->tomba = 1; return; }
    { void notasPoe(float, float, float); notasPoe(b->x, b->y, b->z); } b->estado = MORTO; b->t = 18; b->queda = quedaDe(b->r, px - b->x, pz - b->z); b->pose.clipe = -1; b->pose.sobre = -1; if (area >= 0 && d_ < 48) bonecoTiro(MB_(b), dx_ / d_, dz_ / d_, 1, dano >= 100 ? 2 : -1);
}
void bandidosInicia(void) {
    static const char *cl[7] = {"idle", "run", "mira", "cai", "cai_t", "cai_e", "cai_d"}; int i, k; static char f_[NG][2][16]; static int began; u32 arqTamanho(const char *);
    if (!began) { began = 1; for (i = 0; i < NG; i++) { sprintf(f_[i][0], "GANG%d.DAT", i); sprintf(f_[i][1], "GANG%dA.DAT", i); late_[i].m = &mod_[i]; late_[i].file = f_[i][0]; late_[i].anim = f_[i][1]; ok[i] = arqTamanho(f_[i][0]) > 0; } return; }
    for (i = 0; i < NG; i++) { if (late_[i].est != 2) continue;
        for (k = 0; k < 7; k++) C[i][k] = modeloClipe(&mod_[i], cl[k]);
        for (k = 0; k < (int)mod_[i].nb; k++) if (!strcmp(mod_[i].os[k].nome, "Char_R_Hand")) mao[i] = k;
    }
}
void bandidosAnda(float dt) {
    if (interior) return;
    static int tv, vez; int i, tiro = tiros != tv; tv = tiros; vez++;
    if (vez % 30 == 0) {
        int a = -1; for (i = 0; i < 6; i++) { float dx = areas[i].x - px, dz = areas[i].z - pz; if (dx * dx + dz * dz < 190 * 190 && ok[areas[i].mod]) a = i; }
        if (a != area) { area = a; raiva = 0; for (i = 0; i < NB; i++) B[i].vivo = 0; }
    }
    for (i = 0; i < NG; i++) if (area >= 0 && areas[area].mod == i) { if (late_[i].est != 2) { if (lateStep(&late_[i])) bandidosInicia(); return; } } else if (late_[i].est) { lateDrop(&late_[i]); return; } /* r88: only the gang of this district stays in memory */
    if (area < 0) return;
    int m = areas[area].mod; float perto_ = 1e9;
    for (i = 0; i < NB; i++) {
        Bandido *b = &B[i];
        if (!b->vivo) {
            if ((vez + i * 11) % 45) continue;
            float ang = (vez % 628) * .01f + i * 1.6f, d = 12 + (vez % 23), x = px + sinf(ang) * d, z = pz + cosf(ang) * d, y;
            if (raiva > 0 || !naCalcada(x, z, py, &y)) continue;
            memset(b, 0, sizeof *b); b->vivo = 1; b->saude = 100; b->x = x; b->y = y; b->z = z; b->r = ang + PI; b->cad = 1.2f; b->pose.sobre = -1; b->pose.mistura = 1; b->pose.clipe = -1;
            continue;
        }
        float dx = px - b->x, dz = pz - b->z, d = sqrtf(dx * dx + dz * dz);
        if (d > 90) { b->vivo = 0; continue; }
        if (b->estado != MORTO && !b->pose.boneco) { float vx_, vz_, v_; if (carroAtinge(b->x, b->y, b->z, &vx_, &vz_) && (v_ = sqrtf(vx_ * vx_ + vz_ * vz_)) > 4 && bonecoAtropela(MB_(b), vx_, vz_, v_ < 14)) { som("batida", 60); raiva = 20; b->saude -= (int)(v_ * 5); if (b->saude <= 0) { b->estado = MORTO; b->t = 18; } else b->tomba = 2; } }
        if (b->pose.boneco) { /* r84 */ if (b->pose.boneco < 0) bonecoCorpo(MB_(b), b->estado != MORTO); int st_ = bonecoSegue(&b->pose, &b->x, &b->y, &b->z, &b->r, dt); if (b->estado == MORTO) { b->t -= dt; if (b->t <= 0) { bonecoLarga(&b->pose); b->vivo = 0; } } else { b->tomba -= dt; if (st_ == 1 && b->tomba < .3f) b->tomba = .3f; if (st_ == 3 || (st_ != 1 && b->tomba <= 0)) { bonecoErgue(&b->pose, &mod_[m], C[m][0], st_ == 3 ? .35f : .75f, &b->x, &b->y, &b->z, &b->r); b->tomba = 0; } } if (st_ == 0 && !b->pose.boneco) b->pose.clipe = -1; continue; }
        if (b->voo[0] != 0 || b->voo[1] != 0 || b->voo[2] != 0) voa(&b->x, &b->y, &b->z, b->voo, dt);
        if (b->estado != MORTO && b->tomba > 0) { b->tomba -= dt; poseToca(&b->pose, C[m][3 + b->queda], dt, 0, &mod_[m]); continue; } /* derrubado pela explosao: levanta depois */
        if (b->estado == MORTO) { b->t -= dt; if (b->t <= 0) b->vivo = 0; poseToca(&b->pose, C[m][3 + b->queda], dt, 0, &mod_[m]); continue; }
        if (d < perto_) perto_ = d;
        float a = atan2f(-dx, -dz) - yaw, erro = fabsf(atan2f(sinf(a), cosf(a)));
        if (mirando && d < 14 && erro < .25f) raiva = 20;
        if (tiro && d < 30) raiva = 20;
        b->pose.sobre = -1;
        if (raiva <= 0) { b->estado = PARADO; poseToca(&b->pose, C[m][0], dt, 1, &mod_[m]); continue; }
        b->estado = ATACA; b->r = atan2f(dx, dz);
        if (d > 11) {
            float nx = b->x + dx / d * 3.9f * dt, nz = b->z + dz / d * 3.9f * dt; paredes(&nx, b->y, &nz);
            float y = chao(nx, nz, b->y + .7f); if (y > -1e8 && fabsf(y - b->y) < .7f) { b->x = nx; b->z = nz; b->y = y; }
            poseToca(&b->pose, C[m][1], dt, 1, &mod_[m]);
        } else {
            poseToca(&b->pose, C[m][0], dt, 1, &mod_[m]);
            b->pose.sobre = C[m][2]; b->pose.tSobre = mod_[m].cl[C[m][2]].dur * .5f;
        }
        b->cad -= dt;
        if (b->cad <= 0 && d < 24 && vida > 0) { b->cad = 1.4f + i * .25f; jogadorTiro(b->x, b->z); vida -= coberto && !mirando ? 0 : dirigindo < 0 ? 6 : 2; som("pistola", 60); }
    }
    if (raiva > 0) { raiva -= dt * (perto_ > 45 ? 4 : .3f); if (vida <= 1) raiva = 0; }
}
void bandidosDesenha(void) {
    int i;
    if (area < 0) return;
    int m = areas[area].mod;
    for (i = 0; i < NB; i++) {
        Bandido *b = &B[i]; if (!b->vivo) continue;
        modeloPose(&mod_[m], &b->pose); sombraPessoa(b->x, b->y, b->z, 0); modeloDesenha(&mod_[m], &b->pose, b->x, b->y, b->z, b->r);
        if (b->estado == ATACA) armaDesenha(0, b->pose.G[mao[m]], b->x, b->y, b->z, b->r);
    }
}
int bandidoDado(int i, float *q) { q[0] = B[i].x; q[1] = B[i].y; q[2] = B[i].z; q[3] = B[i].saude; return B[i].vivo ? B[i].estado : -1; } const Pose *bandidoPose(int i) { return &B[i].pose; } /* bancada */

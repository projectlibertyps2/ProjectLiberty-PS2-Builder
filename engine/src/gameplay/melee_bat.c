/* r86: taco de beisebol. Modelo, textura e movimentos do proprio jogo (w_bat; melee_baseball_core/extra, move_melee_baseball, melee_holsters, playidles_bat).
   Dano e ordem dos golpes: action_table.csv do jogo (gancho 30, cruzado de baixo 40, no chao 30, correndo 17; gancho direito -> de baixo esquerdo -> gancho esquerdo -> de baixo direito).
   O acerto nao e um raio: a madeira varre o espaco entre dois quadros e so vale enquanto a ponta esta rapida. Uma parede no caminho faz o taco ricochetear (clipe _recoil). */
#include "../character/model.h"
#include "weapon_info.h"
enum { HOOK_R, UPPER_L, HOOK_L, UPPER_R, RUN_SWING, GROUND, NSWING };
enum { FREE, SWING, RECOIL, BLOCK, HURT, PLAY };
static const struct { const char *clip; int damage, heavy; float step, from, to; } SWS[2][NSWING] = { /* step: metros que o clipe anda; from/to: parte do clipe em que o taco vem */
    {{"bat_hook_r", 30, 0, .75f, .10f, .72f}, {"bat_upper_l", 40, 1, .42f, .10f, .72f}, {"bat_hook_l", 30, 0, .55f, .08f, .62f}, {"bat_upper_r", 40, 1, .60f, .10f, .72f}, {"bat_run_swing", 17, 0, 0, .10f, .80f}, {"bat_ground", 30, 0, .30f, .10f, .75f}},
    /* r88: the knife (melee_knife_core and extra): start, link and finish of the short slashes and the medium one; 22 a cut, 11 running (action_table.csv, Blade_*_Res) */
    {{"knife_start", 22, 0, .45f, .10f, .75f}, {"knife_link", 22, 0, .40f, .10f, .75f}, {"knife_finish", 22, 0, .45f, .10f, .75f}, {"knife_med", 22, 0, .60f, .10f, .75f}, {"knife_run_swing", 11, 0, 0, .10f, .80f}, {"knife_ground", 22, 0, .20f, .10f, .75f}}};
#define SET (arma == W_KNIFE)
#define SW SWS[SET]
#define SPEED 1.15f
int meleeTarget(float range, float cone, float *x, float *y, float *z), meleeFallen(float range, float *x, float *y, float *z), meleeAt(int type, int i, float *x, float *y, float *z), meleeCount(int type); void meleeHurt(int type, int i, int damage, int heavy, float dx, float dz);
void vibra(float, float);
static struct { int swing[NSWING], idle, walk, run, recR, recL, block, hurt, play; } C_[2];
#define cSwing C_[SET].swing
#define cIdle C_[SET].idle
#define cWalk C_[SET].walk
#define cRun C_[SET].run
#define cRecR C_[SET].recR
#define cRecL C_[SET].recL
#define cBlock C_[SET].block
#define cHurt C_[SET].hurt
#define cPlay C_[SET].play
static int st, cur, queued, seq_, walled; static float t_, tSeq_, adv, advFor, tIdle, guard; /* r87: guard: segundos que ainda fica em guarda depois de lutar. O bat_idle (move_melee_baseball) e a guarda, de onde saem e onde acabam os golpes; sacar, guardar e o gesto de espera do jogo partem do repouso comum */ static u32 hits[4];
static float seg[2][2][3]; static int segFrame = -9, segN; int batHits, batSwings; /* bancada */
void batInit(const Modelo *m) { int i, k; static const char *N_[8] = {"idle", "walk", "run", "recoil_r", "recoil_l", "block", "hit", "play"}; for (k = 0; k < 2; k++) { int *o = &C_[k].idle; char n[20]; for (i = 0; i < NSWING; i++) C_[k].swing[i] = modeloClipe(m, SWS[k][i].clip);
        for (i = 0; i < 8; i++) { sprintf(n, "%s_%s", k ? "knife" : "bat", N_[i]); o[i] = modeloClipe(m, n); } if (o[0] <= 0) o[0] = -1; if (o[4] <= 0) o[4] = o[3]; if (o[7] <= 0) o[7] = o[0]; } }
int batHas(void) { return cIdle >= 0; }
int batBusy(void) { return IS_MELEE(arma) && ((st == SWING && cur != RUN_SWING) || st == RECOIL || st == HURT || st == BLOCK); }
int batSteps(int c) { return cIdle < 0 ? 0 : c == cWalk ? 1 : c == cRun ? 2 : 0; }
int batBlocks(void) { return IS_MELEE(arma) && st == BLOCK && t_ > .15f; }
void batHurt(void) { if (IS_MELEE(arma) && st != BLOCK && cIdle >= 0) { st = HURT; t_ = 0; queued = 0; } }
/* punho e ponta da madeira no mundo; quem desenha a arma avisa a cada quadro */
void batWhere(const float *G, float x, float y, float z, float r) { float s = sinf(r), c = cosf(r); int e, k; memcpy(seg[0], seg[1], sizeof seg[0]); segN = segFrame == quadroN - 1 ? segN + 1 : 0; segFrame = quadroN;
    for (e = 0; e < 2; e++) { float v[3] = {.083f, .002f, SET ? e ? .30f : -.02f : e ? .70f : .16f}, p[3]; for (k = 0; k < 3; k++) p[k] = G[k * 4] * v[0] + G[k * 4 + 1] * v[1] + G[k * 4 + 2] * v[2] + G[k * 4 + 3]; seg[1][e][0] = x - c * p[0] + s * p[1]; seg[1][e][1] = y + 1 + p[2]; seg[1][e][2] = z + s * p[0] + c * p[1]; } }
static void sweep(float dt, int fallen) {
    float vx = seg[1][1][0] - seg[0][1][0], vy = seg[1][1][1] - seg[0][1][1], vz = seg[1][1][2] - seg[0][1][2], v = sqrtf(vx * vx + vy * vy + vz * vz) / (dt > .004f ? dt : .004f), h = sqrtf(vx * vx + vz * vz) + 1e-4f; int s, e, ty, i;
    if (segN < 1 || v < 4.5f) return;
    for (s = 1; s <= 4; s++) for (e = 0; e < 5; e++) { float a = s * .25f, b = e * .25f, q[3]; int k; for (k = 0; k < 3; k++) { float p0 = seg[0][0][k] + (seg[0][1][k] - seg[0][0][k]) * b, p1 = seg[1][0][k] + (seg[1][1][k] - seg[1][0][k]) * b; q[k] = p0 + (p1 - p0) * a; }
        for (ty = 0; ty < 4; ty++) for (i = 0; i < meleeCount(ty); i++) { float x, y, z, d; int down; if (hits[ty] >> i & 1) continue; if (!(down = meleeAt(ty, i, &x, &y, &z))) continue; down = down == 2; if (down && !fallen) continue;
            d = (q[0] - x) * (q[0] - x) + (q[2] - z) * (q[2] - z); if (d > (down ? .75f * .75f : .40f * .40f) || q[1] < y - .25f || q[1] > y + (down ? .8f : 1.95f)) continue;
            hits[ty] |= 1u << i; batHits++; meleeHurt(ty, i, SW[cur].damage, SW[cur].heavy, vx / h, vz / h); som(SET ? "faca" : "taco", 120); vibra(SW[cur].heavy ? .7f : .5f, .14f); fala_(1); }
        if (e == 4 && !walled && !hits[0] && !hits[1] && !hits[2] && !hits[3]) { float x = q[0], z = q[2]; paredes(&x, q[1] - 1, &z);
            { int batWorld(const float *q, float dx, float dz); int w = batWorld(q, vx / h, vz / h); if (w || fabsf(x - q[0]) + fabsf(z - q[2]) > .10f) { walled = 1; som("batida", 55); vibra(.4f, .1f); if (cur < RUN_SWING && w != 2) { st = RECOIL; t_ = 0; cur = cur == HOOK_R || cur == UPPER_R ? HOOK_R : HOOK_L; } return; } } } }
}
static void begin(int s) { float x, y, z, d; cur = s; st = SWING; t_ = 0; queued = 0; walled = 0; memset(hits, 0, sizeof hits); batSwings++; adv = SW[s].step; advFor = .5f; som("vento", 70);
    if (s == RUN_SWING) return;
    if (s == GROUND ? meleeFallen(1.9f, &x, &y, &z) : meleeTarget(2.7f, 1.5f, &x, &y, &z)) { rumo = atan2f(x - px, z - pz); d = sqrtf((x - px) * (x - px) + (z - pz) * (z - pz)); adv = d - (s == GROUND ? .75f : SET ? .72f : .95f); if (adv > SW[s].step + .55f) adv = SW[s].step + .55f; if (adv < 0) adv = 0; } /* aproxima o que falta: a ponta alcanca 1,4 m */
    else rumo = yaw; }
void batStep(const Modelo *m, float dt, u16 t, u16 fresh, int can, int running) {
    float x, y, z, len; if (tSeq_ > 0) tSeq_ -= dt; if (!IS_MELEE(arma) || cIdle < 0) { st = FREE; guard = 0; return; } if (st != FREE && st != PLAY) guard = 3.5f; else if (guard > 0) guard -= dt;
    if (!can && st != HURT) { if (st != FREE && !(st == SWING && cur == RUN_SWING && !agachado && !coberto)) st = FREE; if (st == FREE) return; }
    if (st == FREE || st == PLAY || st == BLOCK) {
        if (fresh & (PAD_CIRCLE | PAD_R2)) { begin(running ? RUN_SWING : meleeFallen(1.9f, &x, &y, &z) && !meleeTarget(2.0f, 1.0f, &x, &y, &z) ? GROUND : (seq_ = tSeq_ > 0 ? (seq_ + 1) & 3 : 0)); }
        else if ((t & PAD_L2) && !running) { if (st != BLOCK) { st = BLOCK; t_ = 0; } else { t_ += dt; if (t_ > .60f) t_ = .60f; } }
        else if (st == BLOCK) { if (t_ < .891f) t_ = .891f; t_ += dt; if (t_ > m->cl[cBlock].dur) st = FREE; }
        else if (st == PLAY && (t_ += dt) > m->cl[cPlay].dur) st = FREE;
        return;
    }
    if (st == HURT) { t_ += dt * 1.2f; if (t_ > .6f * m->cl[cHurt].dur) st = FREE; return; }
    if (st == RECOIL) { t_ += dt * SPEED; len = m->cl[cur == HOOK_R ? cRecR : cRecL].dur; if (t_ > len * .85f) { st = FREE; tSeq_ = 0; } return; }
    len = m->cl[cSwing[cur]].dur; t_ += dt * SPEED; { float u = t_ / len; if (u > .30f && (fresh & (PAD_CIRCLE | PAD_R2))) queued = 1;
        if (u < advFor && adv > 0 && cur != RUN_SWING) { float d = adv * dt * SPEED / (len * advFor), nx = px + sinf(rumo) * d, nz = pz + cosf(rumo) * d; paredes(&nx, py, &nz); if (chaoPasso(nx, nz, py + .6f) > -1e8f) { px = nx; pz = nz; } }
        if (u > SW[cur].from && u < SW[cur].to) { sweep(dt, cur == GROUND); if (st != SWING) return; }
        if (queued && u > .74f && cur != RUN_SWING) { tSeq_ = 1; begin(cur == GROUND && meleeFallen(1.9f, &x, &y, &z) ? GROUND : (seq_ = (seq_ + 1) & 3)); return; }
        if (u >= 1) { st = FREE; tSeq_ = 1.2f; } }
}
/* corpo: gait 0 parado, 1 andando, 2 correndo, -1 outro. 1 = ja tocou o clipe */
int batPose(Pose *s, const Modelo *m, int gait, float dt, float step) {
    int c; if (!IS_MELEE(arma) || cIdle < 0) return 0; if (gait != 0 || st == SWING) tIdle = 0;
    if (st == SWING && cur == RUN_SWING) { c = cSwing[RUN_SWING]; s->sobre = c; s->tSobre = t_ < m->cl[c].dur ? t_ : m->cl[c].dur; }
    else if (st == SWING || st == RECOIL || st == BLOCK || st == HURT) { c = st == SWING ? cSwing[cur] : st == RECOIL ? (cur == HOOK_R ? cRecR : cRecL) : st == BLOCK ? cBlock : cHurt; s->tMist = st == SWING ? .09f : .12f;
        if (st == BLOCK && gait > 0) { s->sobre = c; s->tSobre = t_; } else { s->sobre = -1; if (t_ <= 0) s->clipe = -1; poseToca(s, c, dt, 0, m); s->tempo = t_ < m->cl[c].dur ? t_ : m->cl[c].dur; return 1; } }
    if (gait < 0) return 0;
    if (guard <= 0 && gait > 0) { if (st == PLAY) st = FREE; if (s->clipe == cIdle || s->clipe == cWalk || s->clipe == cRun) s->tMist = .35f; return 0; }
    if (guard <= 0 && gait == 0 && st != PLAY && !(s->sobre < 0 && (tIdle += dt) > 14)) { if (s->clipe == cIdle || s->clipe == cWalk || s->clipe == cRun || s->clipe == cPlay) s->tMist = .45f; return 0; } /* repouso e caminhada comuns, com o taco na mao */
    if (gait == 0) { if (guard <= 0 && st == FREE) { tIdle = -10; st = PLAY; t_ = 0; } if (0 && s->sobre < 0 && (tIdle += dt) > 14) { tIdle = -10; st = PLAY; t_ = 0; } c = st == PLAY ? cPlay : cIdle; } else { if (st == PLAY) st = FREE; c = gait == 1 ? cWalk : cRun; }
    s->tMist = .22f; poseToca(s, c, dt * (gait ? step : 1), c != cPlay, m); return 1;
}

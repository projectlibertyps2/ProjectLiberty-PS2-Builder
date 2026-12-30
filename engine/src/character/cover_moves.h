/* r88: what Niko does behind cover with the movements of the game (cover_*.wad, read from MPEDS.DAT when he takes cover): turn to the other side, look out, step out to aim and back, fire without looking.
   In those movements he stands along the surface, not with his back to the street: "r" goes to the right of who looks at the surface and has it on his left hand, "l" the other way */
#include "../gameplay/weapon_info.h"
enum { CM_NONE, CM_FLIP, CM_OUT, CM_AIM, CM_IN, CM_BLIND, CM_PEEK, CM_HOLD };
extern int arma, mirando, atirando; Modelo *moveFor(int player, const char *group, const char *clip); int moveKnown(int player, const char *group, const char *clip), armaPronta(void), balasAgora(void); void movesStep(float dt);
int coverMove, coverBlind; static int cmCorner; static float cmT, cmX, cmZ, cmDX, cmDZ, cmSX, cmSZ, cmPush; static char cmG[28], cmC[28]; static Pose *cmP;
static float coverHead(void) { return ladoCob ? atan2f(nZ, -nX) : atan2f(-nZ, nX); }
static float coverEdge(void) { /* metres to the end of the surface, the way he looks */
    float h = coverHead(), fx = sinf(h), fz = cosf(h), d; int k;
    if (coverCar >= 0) { void carPlace(int, float *); float q[10], s, c; carPlace(coverCar, q); s = sinf(q[3]); c = cosf(q[3]); return coverFace < 2 ? q[8] - (fx * s + fz * c > 0 ? coverF : -coverF) : q[7] - (fx * c - fz * s > 0 ? coverL : -coverL); }
    for (k = 1; k < 9; k++) { d = k * .1f; if (!bate(px + fx * d - nX * (.18f + coverOff), pz + fz * d - nZ * (.18f + coverOff), 1.0f, 0, 0)) return d; } return 9;
}
static Modelo *cmGet(const char *what, int corner) { char g[28]; snprintf(g, 28, "cover_%c_%s_%s", ladoCob ? 'r' : 'l', baixa ? "low" : "high", corner ? "corner" : "centre"); if (!moveKnown(1, g, what)) return 0; return moveFor(1, g, what); }
static Modelo *cmStart(int kind, const char *what, int corner) { Modelo *m = cmGet(what, corner); if (!m) return 0; snprintf(cmG, 28, "cover_%c_%s_%s", ladoCob ? 'r' : 'l', baixa ? "low" : "high", corner ? "corner" : "centre"); strcpy(cmC, what); coverMove = kind; cmT = 0; cmCorner = corner; if (cmP) cmP->clipe = -1; return m; }
static const char *cmBlind(void) { switch (arma) { case W_PISTOL: case W_DEAGLE: return "pistol_blindfire"; case W_UZI: case W_MP5: return "uzi_blindfire"; case W_AK47: case W_M4: return "ak47_blindfire"; case W_SHOTGUN: case W_BARETTA: return "shotgun_blindfire"; case W_PSG1: case W_M40: return "rifle_blindfire"; case W_ROCKET: return "rocket_blindfire"; } return 0; }
#define CMNAME(b, what) (snprintf(b, 28, "%s_%s", !arma || IS_MELEE(arma) || IS_THROWN(arma) ? "unarmed" : WEAPON(arma)->two ? "rifle" : "pistol", what), b)
int coverWhy; static void coverMovesEnd_(void) { if (coverMove) { coverMove = 0; agachado = 0; eu.clipe = -1; eu.tMist = .16f; tAg = .3f; } coverBlind = 0; cmPush = 0; }
#define coverMovesEnd() (coverWhy = coverMove ? __LINE__ : coverWhy, coverMovesEnd_())
/* once a frame while he is in cover, before the weapons: may take the triggers away until the movement allows them */
static void coverMoves(float dt, u16 *t, u16 *novo, float lat, int stuck) {
    char b[28]; Modelo *m = 0; float aim, edge = coverEdge(); int corner = edge < .55f, gun = arma && !IS_MELEE(arma) && !IS_THROWN(arma), into, k; static int turn;
    aim = yaw - atan2f(-nX, -nZ); into = cosf(aim) > .2f; coverBlind = 0;
    if (coverMove == CM_NONE || coverMove == CM_HOLD) { /* ask for what may be needed next, one at a time */
        const char *w = cmBlind(); turn = (turn + 1) % 40; if (turn == 0) cmGet(CMNAME(b, "flip_180"), 0); if (gun && (baixa || corner)) { if (turn == 10) cmGet(CMNAME(b, "normal_fire_intro"), corner); if (turn == 20) cmGet(CMNAME(b, "normal_fire_outro"), corner); if (turn == 30 && w) cmGet(w, corner); } if (corner && turn == 35) cmGet(CMNAME(b, "peek"), 1);
        cmPush = stuck && corner && fabsf(lat) > .3f && (lat < 0) == ladoCob ? cmPush + dt : 0;
        if (gun && armaPronta() && into && (*t & PAD_L2) && (baixa || corner)) { if (cmStart(CM_OUT, CMNAME(b, "normal_fire_intro"), corner)) { cmX = px; cmZ = pz; cmDX = cmDZ = 0; if (corner) { float h = coverHead(), e = edge - .12f; if (e < 0) e = 0; cmDX = sinf(h) * e; cmDZ = cosf(h) * e; } } }
        else if (gun && armaPronta() && into && (*t & PAD_R2) && !(*t & PAD_L2) && w && (baixa || corner)) cmStart(CM_BLIND, w, corner);
        else if (cmPush > .35f && !(*t & (PAD_L2 | PAD_R2))) cmStart(CM_PEEK, CMNAME(b, "peek"), 1);
        else if (gun && WEAPON(arma)->two && fabsf(lat) <= .3f && !(*t & (PAD_L2 | PAD_R2)) && armaPronta()) { if (coverMove != CM_HOLD) cmStart(CM_HOLD, "rifle_idle", 0); } else if (coverMove == CM_HOLD) { coverMove = 0; eu.clipe = -1; }
    }
    if (!coverMove) return;
    if (coverMove != CM_AIM) { m = moveFor(1, cmG, cmC); if (!m) { if (coverMove == CM_IN) { px = cmX; pz = cmZ; } coverMovesEnd(); return; } cmT += dt * (coverMove == CM_FLIP ? 1.25f : 1); }
    switch (coverMove) {
    case CM_HOLD: cmT = fmodf(cmT, m->cl[0].dur); rumo = coverHead(); break;
    case CM_FLIP: *t &= ~(PAD_L2 | PAD_R2); if (cmT >= m->cl[0].dur) { ladoCob ^= 1; rumo = coverHead(); coverMovesEnd(); eu.tMist = 0; } break;
    case CM_PEEK: if (*t & (PAD_L2 | PAD_R2)) coverMovesEnd(); else if (cmT >= m->cl[0].dur) { if (cmPush > 0 || (fabsf(lat) > .3f && (lat < 0) == ladoCob)) cmT = 0; else coverMovesEnd(); } break;
    case CM_OUT: { float d = m->cl[0].dur, u = cmT / d; *t &= ~(PAD_L2 | PAD_R2); if (u > 1) u = 1; rumo = coverHead(); px = cmX + cmDX * u; pz = cmZ + cmDZ * u;
        if (u >= 1) { float rx, ry, x, z, a, c; modeloRaiz(m, 0, &rx, &ry); x = px + sinf(rumo) * ry - cosf(rumo) * rx; z = pz + cosf(rumo) * ry + sinf(rumo) * rx; a = x; c = z; paredes(&a, py, &c); if (chao(a, c, py + .6f) > -1e8f) { px = a; pz = c; } rumo = yaw; coverMove = CM_AIM; agachado = baixa && cmCorner; eu.clipe = -1; eu.tMist = .12f; tAg = .3f; } } break;
    case CM_AIM: if (++turn % 20 == 1) cmGet(CMNAME(b, "normal_fire_outro"), cmCorner); if (!(*t & PAD_L2) && armaPronta()) { float rx, ry, h = atan2f(-nX, -nZ); agachado = 0; m = cmStart(CM_IN, CMNAME(b, "normal_fire_outro"), cmCorner); if (!m) { px = cmX; pz = cmZ; coverMovesEnd(); return; } modeloRaiz(m, 0, &rx, &ry); cmSX = px; cmSZ = pz; cmDX = cmX - (sinf(h) * ry - cosf(h) * rx); cmDZ = cmZ - (cosf(h) * ry + sinf(h) * rx); *t &= ~(PAD_L2 | PAD_R2); } break;
    case CM_IN: { float u = cmT / m->cl[0].dur, g; if (u > 1) u = 1; *t &= ~(PAD_L2 | PAD_R2); g = atan2f(-nX, -nZ) - rumo; g = atan2f(sinf(g), cosf(g)); k = g > 0 ? 1 : -1; if (fabsf(g) > 14 * dt) g = k * 14 * dt; rumo += g; px = cmSX + (cmDX - cmSX) * u; pz = cmSZ + (cmDZ - cmSZ) * u; if (u >= 1) { px = cmX; pz = cmZ; rumo = coverHead(); coverMovesEnd(); eu.tMist = 0; } } break;
    case CM_BLIND: { float d = m->cl[0].dur; rumo = coverHead(); if ((*t & PAD_L2) || !into || balasAgora() <= 0) *t &= ~PAD_R2; if (cmT < d * .28f) *t &= ~PAD_R2; else if (cmT < d * .7f) { if (!(*t & PAD_R2)) cmT = d * .7f; else coverBlind = 1; } else if ((*t & PAD_R2) && cmT < d * .74f) { cmT = d * .28f; coverBlind = 1; } else { *t &= ~PAD_R2; if (cmT >= d) coverMovesEnd(); } } break;
    }
    if (coverMove != CM_AIM) *novo &= ~(PAD_CIRCLE | PAD_LEFT | PAD_RIGHT);
}
static int coverMovesDraw(void) { /* 1: he was drawn in one of these movements */
    Modelo *m; if (!coberto || !coverMove || coverMove == CM_AIM) return 0; m = moveFor(1, cmG, cmC); if (!m) return 0;
    if (!cmP) { cmP = memalign(16, sizeof(Pose)); if (!cmP) return 0; memset(cmP, 0, sizeof(Pose)); cmP->clipe = cmP->sobre = -1; cmP->mistura = 1; }
    nikoMove(m, cmP, cmT < m->cl[0].dur ? cmT : m->cl[0].dur - .01f, 0); armasDesenha(cmP, px, py + salto, pz, rumo); return 1;
}

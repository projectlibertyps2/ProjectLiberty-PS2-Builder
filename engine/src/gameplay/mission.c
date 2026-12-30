/* Plays a mission compiled by tools/mission_adapter/compile.py (MISSION1.DAT): a small table of rules "when these conditions, do these commands", with counters and timers.
   Everything the mission says and does comes from that file; here are only the conditions and commands. Nothing is in memory while no mission runs. */
#include "../character/model.h"
#include "stats.h"
/* r88: the original scripts run in script_scene.c; this file keeps the version by rules of the first mission */
int storyOn(void), storyTalking(void), storyMarks(Marca *, int); float storyFade(void); void storyStep(float), storyHold(float *, float *, u16 *), storyCamera(void), storyDraw(void), storyHud(void), markerRing(float, float, float, float);
typedef struct { u8 state, nc, na, pad; u32 first; } Rule; typedef struct { u8 code, neg; s16 a; s32 b; } Op; typedef struct { u16 first, n, random, pad; } Talk; typedef struct { u32 pos, bytes; float dur; u32 txt; } Line;
enum { IN_CAR, FRIEND_DEAD, CAR_WRECKED, STUCK, FAR, AWAY, VAR, TA, TB, TALKING, SAYING, INSIDE, BUTTON, FADED };
enum { SET, SETA, SETB, BLIP, MARKER, SAY, STOP, PAUSE, RESUME, SHOW, HELP, GO, FAIL, PASS, CONTROL, CAMERA, FADE };
extern float M[3][4]; void persPoeY(float, float, float, float); float chao(float, float, float); void som(const char *, int);
#define NTALK 24
extern int minutos, dirigindo, estrelas, cenaN, vida; extern float dtQuadro, camZoom; extern u16 botoesG; extern const char *falaArq;
int levaPara(float, float), carroNoLugar(int, float, float, float, float), falaConversa(u32, u32), falando(void), carroInteiro(int), carroQueima(int), policiaMorto(void), larguraTexto(const char *), persNoCarro(int *);
void falaCorta(void), friendSeat(int, int), friendLeave(int), persPoeNoCarro(int), carroSome(int), carroEstado(int, float *, float *, float *, float *), interiorFecha(void), cenaComeca(void), telaPisca(void), ajuda(const char *), legenda(const char *), cameraFixa(float, float, float, float, float), escreve(float, float, float, u32, const char *), persForaDoCarro(void);
float carroFunda(int), carroPe(int), carroVel(int), carroAltura(int);
static u32 *H; static Rule *rules; static Op *ops; static float *spots, *places, *cams; static u32 *texts; static Talk *talks; static Line *lines; /* the file */
static int on, state, car, blip, marker, cur, next, li, hold, camA, camB, ending, var[16]; static float ta, tb, away, tRoof, tSide, tStill, tShow, tHelp, tCam, durCam, fade, vFade, gap, tEnd; static const char *show, *help, *sub; static u8 st[NTALK], at[NTALK]; /* st: 0 not started, 1 going, 2 to pause at the end of the line, 3 paused, 4 over */
static u16 pressed; char missionFile[16] = "MISSION1.DAT";
int missionActive(void) { return on || storyOn(); } int missionTalking(void) { return (on && cur >= 0) || storyTalking(); } float missionFade(void) { return on ? fade : storyFade(); }
int missionInfo(int *v) { if (v) { v[0] = var[0]; v[1] = cur; v[2] = li; v[3] = blip; v[4] = car; v[5] = ending; } return on ? state : -1; } /* bench */
static void hush(void) { if (cur >= 0) { falaCorta(); st[cur] = 4; } cur = next = -1; sub = 0; }
void missionStop(void) { if (!on) return; hush(); friendLeave((int)H[10]); camZoom = 1; on = 0; free(H); H = 0; falaArq = "CONVERSA.DAT"; }
static void say(int c) { if (c < 0 || c >= NTALK) return; if (cur >= 0 && st[cur] == 2) { next = c; return; } if (cur >= 0) { falaCorta(); st[cur] = 4; } cur = c; st[c] = 1; li = at[c]; if (talks[c].random) li = (ciclos() >> 9) % talks[c].n; gap = 0; sub = 0; }
static void talkStep(float dt) {
    if (cur < 0 || pausado) return; if (falando()) { gap = .18f; return; } if ((gap -= dt) > 0) return; sub = 0;
    if (st[cur] == 2 || li >= talks[cur].n || li < 0) { int c = cur; if (st[c] == 2 && li < talks[c].n && !talks[c].random) { st[c] = 3; at[c] = li; } else st[c] = 4; cur = -1; if (next >= 0) { c = next; next = -1; say(c); } return; }
    { Line *l = &lines[talks[cur].first + li]; if (falaConversa(l->pos, l->bytes)) { sub = (char *)H + l->txt; li = talks[cur].random ? 9999 : li + 1; gap = .18f; } }
}
int missionStart(void) {
    static u32 head[512] __attribute__((aligned(64))); u32 size; u8 *q; int i; if (on) missionStop();
    if (!lePedaco(missionFile, 0, 2048, head) || head[0] != 0x3153494D) return 0; size = (head[1] + 2047) & ~2047; if (!(H = memalign(64, size))) return 0; if (!lePedaco(missionFile, 0, size, H)) { free(H); H = 0; return 0; }
    q = (u8 *)(H + 16); spots = (float *)q; q += 32; places = (float *)q; q += 24 * H[4]; cams = (float *)q; q += 24 * H[5]; rules = (Rule *)q; q += 8 * H[2]; ops = (Op *)q; q += 8 * H[3]; texts = (u32 *)q; q += 4 * H[6]; talks = (Talk *)q; q += 8 * H[7]; lines = (Line *)q;
    if (H[7] > NTALK || H[4] > 32) { free(H); H = 0; return 0; }
    if (interior) interiorFecha(); if (dirigindo >= 0) persForaDoCarro(); estrelas = 0; levaPara(spots[0], spots[2]);
    car = carroNoLugar((int)H[9], spots[0], spots[1], spots[2], spots[3]); if (car < 0) { free(H); H = 0; return 0; }
    persPoeNoCarro(car); friendSeat((int)H[10], car); minutos = (int)H[11]; yaw = spots[3]; pit = -.1f; memset(var, 0, sizeof var); memset(st, 0, sizeof st); memset(at, 0, sizeof at); for (i = 0; i < 1; i++) state = (int)H[12];
    blip = marker = cur = next = camA = -1; li = hold = ending = 0; ta = tb = away = tRoof = tSide = tStill = tShow = tHelp = fade = vFade = tEnd = 0; show = help = sub = 0; falaArq = missionFile; on = 1; return 1;
}
static float distCar(void) { float x, z, a, b; carroEstado(car, &x, &z, &a, &b); return sqrtf((x - px) * (x - px) + (z - pz) * (z - pz)); }
static int cond(const Op *o) {
    float v;
    switch (o->code) {
    case IN_CAR: return dirigindo == car; case FRIEND_DEAD: return carroQueima(car); case CAR_WRECKED: return !carroInteiro(car) || carroFunda(car) != 0; case STUCK: return tRoof > 5 || tSide > 40 || tStill > 60;
    case FAR: return distCar() > o->b; case TALKING: return cur >= 0 || next >= 0 || falando(); case SAYING: return cur == o->a || next == o->a; case BUTTON: return pressed != 0; case FADED: return fade >= 1;
    case INSIDE: { const float *p_ = places + 6 * o->a; float x = px, y = py, z = pz, a, b; if (dirigindo >= 0) { carroEstado(dirigindo, &x, &z, &a, &b); y = carroAltura(dirigindo); } return fabsf(x - p_[0]) < p_[3] && fabsf(y - p_[1]) < p_[4] && fabsf(z - p_[2]) < p_[5]; }
    case VAR: v = var[o->a >> 2 & 15]; break; case TA: v = ta; break; case TB: v = tb; break; case AWAY: v = away; break; default: return 0;
    }
    return (o->a & 3) == 0 ? v == o->b : (o->a & 3) == 1 ? v < o->b : v > o->b;
}
static const char *textOf(int k) { return k < 0 ? 0 : (char *)H + texts[k]; }
static void act(const Op *o) {
    int c = o->a;
    switch (o->code) {
    case SET: var[c & 15] = o->b; break; case SETA: ta = o->b; break; case SETB: tb = o->b; break; case BLIP: blip = c; break; case MARKER: marker = c; break; case GO: state = c; break;
    case SAY: say(c); break; case STOP: if (next == c) next = -1; if (cur == c) { falaCorta(); st[c] = 4; cur = -1; sub = 0; } break;
    case PAUSE: if (cur == c && st[c] == 1) st[c] = 2; break; case RESUME: if (st[c] == 3) say(c); else if (st[c] == 2) st[c] = 1; break;
    case SHOW: show = textOf(c); tShow = o->b * .001f; break; case HELP: help = textOf(c); tHelp = o->b * .001f; som("fone_ok", 60); break;
    case CONTROL: hold = !c; break; case CAMERA: camA = c & 255; camB = c >> 8; tCam = 0; durCam = o->b * .001f; break; case FADE: vFade = (c ? 1 : -1) / (o->b * .001f); break;
    case FAIL: hush(); show = textOf(c); tShow = o->b * .001f; ending = 1; tEnd = 0; blip = marker = -1; break;
    case PASS: ending = 2; break;
    }
}
void missionStep(float dt) {
    int i, k; storyStep(dt); if (!on) return; if (pausado || interior) return;
    if (cenaN || policiaMorto() || vida <= 0) { missionStop(); return; } /* another scene, or Niko died: the mission is over */
    talkStep(dt); if (tShow > 0) tShow -= dt; if (tHelp > 0) tHelp -= dt; ta += dt * 1000; tb += dt * 1000; fade += vFade * dt; if (fade < 0) fade = vFade = 0; if (fade > 1) { fade = 1; vFade = 0; }
    if (ending == 1) { tEnd += dt; if (tEnd > 2 && vFade == 0 && fade < 1) vFade = 1; if (fade >= 1) { int c = car; float x = spots[4], y = spots[5], z = spots[6]; if (dirigindo >= 0) persForaDoCarro(); missionStop(); carroSome(c); levaPara(x, z); persPoeY(x, y, z, rumo); telaPisca(); } return; } /* the original also waits two seconds, fades and puts Niko back at the start */
    if (ending == 2) { int c = car; missionStop(); persForaDoCarro(); carroSome(c); if (minutos < 360) minutos = 360; cenaComeca(); telaPisca(); return; } /* arrived: the cutscene in the apartment, then the game goes on there; the original sets six o'clock if it is still earlier */
    if (dirigindo == car || distCar() < 50) away = 0; else away += dt * 1000;
    { float u = carroPe(car); int c_ = -1, in = persNoCarro(&c_) == 2 && c_ == car; tRoof = u < -.5f ? tRoof + dt : 0; tSide = u < .45f ? tSide + dt : 0; tStill = in && !hold && (botoesG & (PAD_R2 | PAD_L2)) && carroVel(car) < .4f ? tStill + dt : 0; }
    for (i = 0; i < (int)H[2] && !ending; i++) { const Rule *r = &rules[i]; const Op *o = ops + r->first; if (r->state && r->state != state) continue; for (k = 0; k < r->nc && cond(&o[k]) != o[k].neg; k++); if (k < r->nc) continue; for (k = 0; k < r->na; k++) act(&o[r->nc + k]); }
}
/* while the scene holds the controls the car brakes by itself */
void missionHold(float *lx, float *ly, u16 *t) { static u16 before; storyHold(lx, ly, t); if (!on) return; pressed = *t & ~before & PAD_CROSS; before = *t; if (!hold) return; *lx = 0; *t = dirigindo >= 0 && carroVel(dirigindo) > .5f ? PAD_CROSS : 0; }
void missionCamera(void) { float u, c[6], g; int i; storyCamera(); if (!on || camA < 0) return; tCam += dtQuadro; u = tCam / durCam; if (u > 1) u = 1; for (i = 0; i < 6; i++) c[i] = cams[6 * camA + i] + (cams[6 * camB + i] - cams[6 * camA + i]) * u; g = cams[6 * camB + 3] - cams[6 * camA + 3]; c[3] = cams[6 * camA + 3] + atan2f(sinf(g), cosf(g)) * u; cameraFixa(c[0], c[1], c[2], c[3], c[4]); camZoom = c[5]; }
int missionMarks(Marca *m, int max) { float x, z, a, b; if (storyOn()) return storyMarks(m, max); if (!on || blip == -1) return 0; if (blip == -2) { carroEstado(car, &x, &z, &a, &b); *m = (Marca){x, z, " ", 80, 140, 220}; } else *m = (Marca){places[6 * blip], places[6 * blip + 2], " ", 235, 195, 40}; return 1; }
/* the yellow cylinder on the ground at the place to stop */
void missionDraw(void) { void storyPlaces(void); storyDraw(); storyPlaces(); if (on && marker >= 0) { const float *q = places + 6 * marker; markerRing(q[0], q[1], q[2], q[3]); } }
void markerRing(float x_, float y_, float z_, float r) {
    float q[3] = {x_, y_, z_}, y; int i, n = 24, have = 0; static u64 v[25][2]; static u8 ok[25]; y = chao(q[0], q[2], q[1] + 1.5f); if (y < -1e8f) y = q[1] - .6f; if ((q[0] - cx) * (q[0] - cx) + (q[2] - cz) * (q[2] - cz) > 130 * 130) return;
    for (i = 0; i <= n; i++) { int k; ok[i] = 1; for (k = 0; k < 2; k++) { float x = q[0] + sinf(i * 2 * PI / n) * r, z = q[2] + cosf(i * 2 * PI / n) * r, h = y + .04f + k * 1.1f, W = M[2][0] * x + M[2][1] * h + M[2][2] * z + M[2][3], w, X, Y; if (W < PERTO + .05f) { ok[i] = 0; break; }
        w = 1 / W; X = (M[0][0] * x + M[0][1] * h + M[0][2] * z + M[0][3]) * w; Y = (M[1][0] * x + M[1][1] * h + M[1][2] * z + M[1][3]) * w; if (fabsf(X) > 1900 || fabsf(Y) > 1900) { ok[i] = 0; break; }
        v[i][k] = (u64)(u16)(int)((2048 + X) * 16) | (u64)(u16)(int)((2048 + Y) * 16) << 16 | (u64)(u32)(16000000.0f * PERTO * w) << 32; } have += ok[i]; }
    if (have < 2) return; cabe(n * 9 + 12); ad(4); REG(0x3F, 0); REG(0x42, 0x44); REG(0x47, (1ull << 16) | (2ull << 17)); REG(0x4E, 112ull | (1ull << 24) | (1ull << 32));
    for (i = 0; i < n; i++) if (ok[i] && ok[i + 1]) { ad(9); REG(0x00, 4 | (1 << 3) | (1 << 6)); for (int k = 0; k < 4; k++) { REG(0x01, (k & 1 ? 0x06ull : 0x58ull) << 24 | 0x28C8F0ull | 0x3f80000000000000ull); REG(0x05, v[i + (k >> 1)][k & 1]); } }
    ad(1); REG(0x4E, 112ull | (1ull << 24));
}
void coloured(float y, const char *t) { /* ~y~ ~b~ ~r~ ~g~ ~s~ change the colour, as in the texts of the game */
    char b[96]; float x, w = 0, e = LARG / 512.0f; const char *q; u32 c; int n = 0, pass; for (pass = 0; pass < 2; pass++) { c = 0x80e0e0e0; x = LARG / 2 - w * e / 2; for (q = t, n = 0;; q++) if (!*q || (*q == '~' && q[1] && q[2] == '~')) { b[n] = 0; if (n) { if (pass) { escreve(x, y, e, c, b); x += larguraTexto(b) * e; } else w += larguraTexto(b); } n = 0; if (!*q) break; c = q[1] == 'y' ? 0x8028c8f0 : q[1] == 'b' ? 0x80e0a060 : q[1] == 'r' ? 0x803030d0 : q[1] == 'g' ? 0x8050c070 : 0x80e0e0e0; q += 2; } else if (n < 95) b[n++] = *q; }
}
void missionHud(void) {
    storyHud(); { void policeComputerDraw(void); policeComputerDraw(); } { const char *storyCallLine(void), *t = storyCallLine(); void callHud(const char *); if (t && !pausado) callHud(t); }
    if (!on || pausado) return; if (sub) legenda(sub); else if (tShow > 0 && show) { void briefAdd(int, const char *); briefAdd(1, show); coloured(ALT - 58, show); }
    if (tHelp > 0 && help && !hold) { char l[72]; int n = 0; const char *q = help; while (*q) { int w = 0; while (q[w] && q[w] != ' ') w++; if (n + w > 44 && n) { l[n] = 0; ajuda(l); n = 0; } if (n) l[n++] = ' '; if (w > 60) w = 60; memcpy(l + n, q, w); n += w; q += w; while (*q == ' ') q++; } l[n] = 0; ajuda(l); }
}

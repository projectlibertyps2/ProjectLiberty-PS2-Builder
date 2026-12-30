/* r87: statistics fed by what really happens in the game; most of them are watched from here once per frame (money, distance, speed, stars), the others are counted where they happen.
   The names are the ones of the statistics screen of the original (american.gxt) when it has them. Saved in STATS.DAT, next to the game on the memory card (save.c) */
#include "../character/model.h"
#include "stats.h"
extern int minutos, dinheiro, estrelas, tiros, baleados, atropelos, ejetados, nadando, webPages, dirigindo; extern float dtQuadro; extern int cenaN; int salaDentro(void), veiculoMontado(void), veiculoTipoDe(int), cargaAtiva(void), zonaQual(float, float); float bebadoNivel(void);
int stat_[ST_MAX]; static float fr[ST_MAX]; static int first = 1;
void statAdd(int k, int n) { stat_[k] += n; } void statTop(int k, int v) { if (v > stat_[k]) stat_[k] = v; }
static void part(int k, float v) { fr[k] += v; if (fr[k] >= 1) { int n = (int)fr[k]; stat_[k] += n; fr[k] -= n; } }
void statsBase(void) { first = 1; } /* after loading a game: what changed now was not the player */
void statsAnda(void) {
    static int m0, d0, e0, t0, b0, a0, j0, w0, in0, dr0, bb0; static float x0, y0, z0, v_, alt, chase; float dt = dtQuadro, dx, dz, d; int mt = veiculoMontado(), in = interior ? salaDentro() : -1, car = dirigindo;
    if (cargaAtiva()) { first = 1; return; } if (cenaN) { first = 1; return; }
    if (!first) {
        part(ST_TIME, dt); if (minutos < m0 - 600) stat_[ST_DAYS]++;
        if (dinheiro > d0) stat_[ST_EARNED] += dinheiro - d0; else stat_[ST_SPENT] += d0 - dinheiro;
        if (tiros > t0) stat_[ST_SHOTS] += tiros - t0; if (baleados > b0) stat_[ST_KILLS] += baleados - b0; if (atropelos > a0) stat_[ST_RUNOVER] += atropelos - a0; if (ejetados > j0) stat_[ST_THROWN] += ejetados - j0; if (webPages > w0) stat_[ST_PAGES] += webPages - w0;
        dx = px - x0; dz = pz - z0; d = sqrtf(dx * dx + dz * dz);
        if (in == in0 && d < 95 * dt + .3f && dt > 0) { int k = car >= 0 ? ST_CAR : ST_FOOT, tp; if (mt >= 0) { tp = veiculoTipoDe(mt); k = tp < 10 ? ST_BIKE : tp == 10 ? ST_BOAT : ST_HELI; } else if (nadando) k = ST_SWIM; part(k, d); v_ += (d / dt * 3.6f - v_) * .12f; if (car >= 0 && dr0 == car) statTop(ST_TOPCAR, (int)v_); else if (k == ST_BIKE) statTop(ST_TOPBIKE, (int)v_); else if (mt < 0) v_ = 0; } else v_ = 0;
        if (car < 0 && mt < 0 && !nadando && in < 0 && py < y0 - 6 * dt) alt += y0 - py; else { if (alt > 3) statTop(ST_FALL, (int)alt); alt = 0; }
        if (estrelas > e0) statTop(ST_STARS, estrelas); if (estrelas) { part(ST_CHASE, dt); chase += dt; statTop(ST_LONGCHASE, (int)chase); } else chase = 0;
        { int b = bebadoNivel() > .35f; if (b && !bb0) stat_[ST_DRUNK]++; bb0 = b; }
    }
    statTop(ST_MOSTCASH, dinheiro); if (in >= 0 && in < 32) stat_[ST_ROOMS] |= 1 << in; if (in < 0 && quadroN % 30 == 0) { int z = zonaQual(px, pz); if (z >= 0 && z < 96) stat_[ST_ZONES0 + z / 32] |= 1 << (z & 31); }
    first = 0; m0 = minutos; d0 = dinheiro; e0 = estrelas; t0 = tiros; b0 = baleados; a0 = atropelos; j0 = ejetados; w0 = webPages; in0 = in; dr0 = car; x0 = px; y0 = py; z0 = pz;
}
static int bits(u32 v) { int n = 0; for (; v; v &= v - 1) n++; return n; }
enum { NUM, MILES, CLOCK, CASH, MPH, METRES, PCT, OF100, SCREENS, ZONES, STARS_ };
static const struct { u8 cat, k, f; const char *t; } ROW[] = {
    {0, ST_LAST, CASH, "Current money"}, {0, ST_TIME, CLOCK, "Playing time"}, {0, ST_BUSTED, NUM, "Times busted"}, {0, ST_DEATHS, NUM, "Times died"}, {0, ST_KILLS, NUM, "People killed"}, {0, ST_DAYS, NUM, "Days passed"}, {0, ST_SLEEPS, NUM, "Times slept"}, {0, ST_ROOMS, SCREENS, "Interiors visited"}, {0, ST_ZONES0, ZONES, "Neighborhoods visited"},
    {1, ST_STOLEN, NUM, "Cars stolen"}, {1, ST_STARS, STARS_, "Highest wanted level"}, {1, ST_ESCAPED, NUM, "Police escaped"}, {1, ST_CHASE, CLOCK, "Time wanted"}, {1, ST_LONGCHASE, CLOCK, "Longest cop chase time"}, {1, ST_RUNOVER, NUM, "People run down"}, {1, ST_COPS, NUM, "Cops killed"},
    {2, ST_FOOT, MILES, "Miles on foot"}, {2, ST_CAR, MILES, "Miles by car"}, {2, ST_BIKE, MILES, "Miles by bike"}, {2, ST_HELI, MILES, "Miles by helicopter"}, {2, ST_BOAT, MILES, "Miles by boat"}, {2, ST_SWIM, MILES, "Miles swam"}, {2, ST_TOPCAR, MPH, "Top Car Speed"}, {2, ST_TOPBIKE, MPH, "Top Bike Speed"}, {2, ST_TAXIS, NUM, "Taxi rides"}, {2, ST_TRAINS, NUM, "Subway rides"}, {2, ST_SPRAY, NUM, "Pay 'n' Spray visits"}, {2, ST_WASH, NUM, "Car washes"}, {2, ST_THROWN, NUM, "Through the windshield"},
    {3, ST_EARNED, CASH, "Total earned"}, {3, ST_SPENT, CASH, "Total spent"}, {3, ST_MOSTCASH, CASH, "Most money held"},
    {4, ST_DRUNK, NUM, "Times got drunk"}, {4, ST_FALL, METRES, "Longest free fall"},
    {5, ST_SHOTS, NUM, "Bullets fired"}, {5, ST_HITS, NUM, "Bullets hit"}, {5, ST_HITS, PCT, "Shooting accuracy"}, {5, ST_WRECKED, NUM, "Cars exploded"}, {5, ST_EXPLOSIONS, NUM, "Explosions seen"},
    {6, ST_POOL, NUM, "Pool games finished"}, {6, ST_POOLWON, NUM, "Pool wins"}, {6, ST_POTTED, NUM, "Pool balls potted"}, {6, ST_BOWLED, NUM, "Bowling games finished"}, {6, ST_BOWLBEST, NUM, "Bowling high score"}, {6, ST_SPARES, NUM, "Bowling spares"}, {6, ST_PERFECT, NUM, "Bowling perfects"}, {6, ST_STRIKES, NUM, "Bowling strikes"},
    {7, ST_BURGERS, NUM, "Meals eaten"}, {7, ST_DRINKS, NUM, "Drinks"}, {7, ST_SHOWS, NUM, "Shows watched"}, {7, ST_PAGES, NUM, "Web pages opened"},
};
int statsRow(int cat, int i, const char **name, char *s) {
    int n; for (n = 0; n < (int)(sizeof ROW / sizeof *ROW); n++) if (ROW[n].cat == cat && !i--) { int v = stat_[ROW[n].k]; *name = ROW[n].t;
        switch (ROW[n].f) { case MILES: sprintf(s, "%.2f", v / 1609.34f); break; case CLOCK: sprintf(s, "%d:%02d:%02d", v / 3600, v / 60 % 60, v % 60); break; case CASH: sprintf(s, "$%d", ROW[n].k == ST_LAST ? dinheiro : v); break; case MPH: sprintf(s, "%d mph", (int)(v * .6214f + .5f)); break; case METRES: sprintf(s, "%d m", v); break;
            case PCT: sprintf(s, "%d%%", stat_[ST_SHOTS] ? (int)(100.0f * stat_[ST_HITS] / stat_[ST_SHOTS]) : 0); break; case SCREENS: sprintf(s, "%d", bits(v)); break; case ZONES: sprintf(s, "%d / 74", bits(v) + bits(stat_[ST_ZONES1]) + bits(stat_[ST_ZONES2])); break; case STARS_: sprintf(s, "%d / 6", v); break; default: sprintf(s, "%d", v); } return 1; }
    return 0;
}
/* memory card: 'LCST', sum, the numbers */
typedef struct { char mark[4]; u32 sum; int v[ST_MAX]; } File_; static File_ F __attribute__((aligned(64)));
static u32 sum(void) { u32 h = 2166136261u; int i; const u8 *p_ = (const u8 *)F.v; for (i = 0; i < (int)sizeof F.v; i++) h = (h ^ p_[i]) * 16777619u; return h; }
void *statsPack(int *n) { memcpy(F.mark, "LCST", 4); memcpy(F.v, stat_, sizeof F.v); F.sum = sum(); *n = sizeof F; return &F; }
void statsUnpack(int n) { if (n == sizeof F && !memcmp(F.mark, "LCST", 4) && F.sum == sum()) memcpy(stat_, F.v, sizeof stat_); else memset(stat_, 0, sizeof stat_); statsBase(); } /* games saved before the r87 have no statistics: they start from zero */

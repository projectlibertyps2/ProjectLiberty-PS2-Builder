/* Runs the instructions of the original scripts (see tools/mission_adapter/sco.py for the list). Addresses of the scripts are real addresses here: locals, stack, texts inside the code and the pages of globals.
   SCRIPTS.DAT: header of 2048-byte sectors {'SCR1', items, 0, 0}, items {char name[24]; u32 sector, bytes}. Items: script "name" {u32 'SCO1', code bytes, locals, natives, code at, locals at, names at}, text table "#TABLE" {u32 keys, recordings, keys at, recordings at; {hash, text at}; Rec}, "=globals" {u32 regions; {first, words, values, at}; {word, value}} */
#include "script.h"
#define P32(q) (((const struct { u32 v; } __attribute__((packed)) *)(q))->v)
typedef struct { char name[24]; u32 sector, bytes; } Item; static Item *toc; static int ntoc; static u32 *G; static Val *Gp[48]; Thread thr[NTHREAD], *thrNow; float scTime; static int nextId = 100; static Script *scripts[12]; char scMiss[32][44]; int scMissN; u32 scTrace[90][3]; int scTraceN = 90, scTraceNew;
#ifdef MEMWHO
u32 scRing[64][3], scWay[1536]; int scRingN, scWayN; static int scMain(const char *n) { return strcmp(n, "speechcontrol") && strncmp(n, "text_", 5); } /* bench: the last 64 calls, for a mission that ends by itself */
#endif
 /* bench: the last frame, call by call */
static u8 *tables[10]; static char tableName[10][16]; static u8 *mainTable; static u32 nothing_[4];
u32 scHash(const char *s) { u32 h = 0; for (; *s; s++) { int c = *s; if (c >= 'A' && c <= 'Z') c += 32; if (c == '\\') c = '/'; h += (u8)c; h += h << 10; h ^= h >> 6; } h += h << 3; h ^= h >> 11; return h + (h << 15); }
static int same(const char *a, const char *b) { for (;; a++, b++) { int x = *a, y = *b; if (x >= 'A' && x <= 'Z') x += 32; if (y >= 'A' && y <= 'Z') y += 32; if (x != y) return 0; if (!x) return 1; } }
int scriptsOpen(void) { static u32 h[512] __attribute__((aligned(64))); u32 z; if (toc) return 1; if (!lePedaco("SCRIPTS.DAT", 0, 2048, h) || h[0] != 0x31524353) return 0; ntoc = h[1]; z = (16 + ntoc * 32 + 2047) & ~2047; u8 *b = memalign(64, z); if (!b || !lePedaco("SCRIPTS.DAT", 0, z, b)) { free(b); return 0; } toc = malloc(ntoc * 32); memcpy(toc, b + 16, ntoc * 32); free(b); return 1; }
void *scBlob(const char *name, u32 *size) { int i; extern int mapaAbre(u32); if (!scriptsOpen()) return 0; for (i = 0; i < ntoc; i++) if (same(toc[i].name, name)) { u32 z = (toc[i].bytes + 2047) & ~2047; u8 *b = memalign(64, z); if (!b && mapaAbre(z)) b = memalign(64, z); if (!b) return 0; if (!lePedaco("SCRIPTS.DAT", toc[i].sector * 2048, z, b)) { free(b); return 0; } if (size) *size = toc[i].bytes; return b; } return 0; }
static void miss(const char *w, u32 h) { int i; char s[44]; snprintf(s, 44, "%s %08x", w, (unsigned)h); for (i = 0; i < scMissN; i++) if (!strcmp(scMiss[i], s)) return; if (scMissN < 32) strcpy(scMiss[scMissN++], s); }
static int unknown(Thread *t, Val *a) { return 0; }
Script *scriptLoad(const char *name) {
    int i, k, f = -1; u32 *b; Script *s; for (i = 0; i < 12; i++) { if (scripts[i] && same(scripts[i]->name, name)) { scripts[i]->refs++; return scripts[i]; } if (!scripts[i]) f = i; }
    if (f < 0 || !(b = scBlob(name, 0)) || b[0] != 0x314F4353) return 0; s = calloc(1, sizeof *s + b[3] * 4); if (!s) { free(b); return 0; } strncpy(s->name, name, 23); s->refs = 1; s->block = b; s->size = b[1]; s->nlocals = b[2]; s->nn = b[3]; s->code = (u8 *)b + b[4]; s->init = b + b[5] / 4; s->hash = b + b[6] / 4; s->fn = (Native *)(s + 1);
    for (i = 0; i < s->nn; i++) { int lo = 0, hi = nativeCount - 1; s->fn[i] = unknown; while (lo <= hi) { k = (lo + hi) >> 1; if (nativeTable[k].hash == s->hash[i]) { s->fn[i] = nativeTable[k].f; break; } if (nativeTable[k].hash < s->hash[i]) lo = k + 1; else hi = k - 1; } }
    return scripts[f] = s;
}
void scriptRelease(Script *s) { int i; if (!s || --s->refs > 0) return; for (i = 0; i < 12; i++) if (scripts[i] == s) scripts[i] = 0; free(s->block); free(s); }
static u32 globalOf(const Val *r) { u32 i; if (G) for (i = 0; i < G[0] && i < 48; i++) if (Gp[i] && r >= Gp[i] && r < Gp[i] + G[2 + i * 4]) return G[1 + i * 4] + (r - Gp[i]); return ~0u; } /* which global is this? */
Val *scGlobal(u32 n) {
    u32 i, k; if (G) for (i = 0; i < G[0] && i < 48; i++) { const u32 *r = G + 1 + i * 4; if (n - r[0] >= r[1]) continue; if (!Gp[i]) { const u32 *v = (u32 *)((u8 *)G + r[3]); if (!(Gp[i] = calloc(r[1], 4))) { miss("memory", n); break; } for (k = 0; k < r[2]; k++) Gp[i][v[k * 2]].u = v[k * 2 + 1]; } return Gp[i] + (n - r[0]); }
    miss("global", n); nothing_[0] = 0; return (Val *)nothing_; }
/* texts: the table of a mission stays while its slot is not taken by another */
static const u8 *find(const u8 *t, u32 h, int kind) { const u32 *H = (const u32 *)t; const u8 *q; int lo = 0, hi, k, st = kind ? 16 : 8; if (!t) return 0; hi = H[kind] - 1; q = t + H[2 + kind]; while (lo <= hi) { k = (lo + hi) >> 1; u32 v = *(u32 *)(q + k * st); if (v == h) return q + k * st; if (v < h) lo = k + 1; else hi = k - 1; } return 0; }
const char *scTextH(u32 h) { int i; const u8 *q; for (i = 0; i < 10; i++) if ((q = find(tables[i], h, 0))) return (char *)tables[i] + ((u32 *)q)[1]; if ((q = find(mainTable, h, 0))) return (char *)mainTable + ((u32 *)q)[1]; return 0; }
const char *scText(const char *key) { return key && *key ? scTextH(scHash(key)) : 0; }
const Rec *scRec(const char *name) { int i; u32 h = scHash(name); const u8 *q; for (i = 0; i < 10; i++) if ((q = find(tables[i], h, 1))) return (const Rec *)q; return 0; }
/* the text messages of the phone: in memory only while Niko reads them */
static u8 *smsTable; const char *smsText(int who, int n) { char k[24]; const u8 *q; if (!smsTable && !(smsTable = scBlob("#SMS", 0))) return 0; snprintf(k, 24, "TM_%d_%d", who, n); return (q = find(smsTable, scHash(k), 0)) ? (char *)smsTable + ((u32 *)q)[1] : 0; } void smsClose(void) { free(smsTable); smsTable = 0; }
int textLoaded(const char *t, int slot) { return slot >= 0 && slot < 10 && tables[slot] && same(tableName[slot], t); }
int textLoad(const char *t, int slot) { char n[20]; if (slot < 0 || slot >= 10) return 0; if (textLoaded(t, slot)) return 1; free(tables[slot]); snprintf(n, 20, "#%s", t); tables[slot] = scBlob(n, 0); strncpy(tableName[slot], t, 15); if (!tables[slot]) { if (scMissN < 32) snprintf(scMiss[scMissN++], 44, "texts %s", t); tables[slot] = calloc(1, 16); } return 1; }
void textFree(int s) { free(tables[s]); tables[s] = 0; } void scTexts(void) { if (!mainTable) mainTable = scBlob("#MAIN", 0); }
int threadAlive(int id) { int i; for (i = 0; i < NTHREAD; i++) if (thr[i].sc && thr[i].id == id && !thr[i].dead) return 1; return 0; }
void threadKill(int id) { int i; for (i = 0; i < NTHREAD; i++) if (thr[i].sc && thr[i].id == id) thr[i].dead = 1; }
static void threadFree(Thread *t) { free(t->stack); free(t->locals); scriptRelease(t->sc); memset(t, 0, sizeof *t); }
void scReset(void) { if (!mainTable) mainTable = scBlob("#MAIN", 0); if (!G) G = scBlob("=globals", 0); }
void threadsStop(void) { int i; for (i = 0; i < NTHREAD; i++) if (thr[i].sc) threadFree(&thr[i]); for (i = 0; i < 10; i++) { free(tables[i]); tables[i] = 0; } for (i = 0; i < 12; i++) if (scripts[i]) { scripts[i]->refs = 0; scriptRelease(scripts[i]); } for (i = 0; i < 48; i++) { free(Gp[i]); Gp[i] = 0; } free(G); G = 0; free(mainTable); mainTable = 0; }
int threadStart(const char *name, const Val *args, int n, int words) {
    Thread *t = 0; int i; scReset(); if (!G) return 0; for (i = 0; i < NTHREAD; i++) if (!thr[i].sc) { t = &thr[i]; break; } if (!t) return 0; Script *s = scriptLoad(name); if (!s) { if (scMissN < 32) snprintf(scMiss[scMissN++], 44, "script %s", name); return 0; } if (words < 1024) words = 1024;
    memset(t, 0, sizeof *t); t->stack = calloc(words + 16, 4); t->locals = malloc(s->nlocals * 4 + 16); if (!t->stack || !t->locals) { free(t->stack); free(t->locals); memset(t, 0, sizeof *t); scriptRelease(s); return 0; }
    memcpy(t->locals, s->init, s->nlocals * 4); t->sc = s; t->id = nextId++; t->sp = t->fp = t->stack; for (i = 0; i < n; i++) t->locals[s->nlocals - n + i] = args[i]; t->sp->i = -1; t->sp++; return t->id;
}
int scriptsMemory(char *o) { int i, n = 0, t = 0, g = G ? malloc_usable_size(G) : 0, k = 0; for (i = 0; i < 12; i++) if (scripts[i]) n += malloc_usable_size(scripts[i]->block) + malloc_usable_size(scripts[i]); for (i = 0; i < 10; i++) if (tables[i]) t += malloc_usable_size(tables[i]); if (mainTable) t += malloc_usable_size((void *)mainTable); for (i = 0; i < 48; i++) if (Gp[i]) g += malloc_usable_size(Gp[i]); for (i = 0; i < NTHREAD; i++) if (thr[i].sc) k += malloc_usable_size(thr[i].stack) + malloc_usable_size(thr[i].locals); return sprintf(o, "scripts %d KB, texts %d KB, globals %d KB, threads %d KB", n >> 10, t >> 10, g >> 10, k >> 10); }
static void run(Thread *t) {
    const u8 *C = t->sc->code; register const u8 *q = C + t->pc; register Val *sp = t->sp; Val *fp = t->fp; int budget = 60000; thrNow = t; nothing_[0] = 0;
#define A sp[-2]
#define B sp[-1]
#define BIN(k, f, e) case k: A.f = e; sp--; break
#define CMP(k, f, op) case k: A.i = A.f op B.f; sp--; break
#define VEC(k, op) case k: sp[-6].f = sp[-6].f op sp[-3].f; sp[-5].f = sp[-5].f op sp[-2].f; sp[-4].f = sp[-4].f op sp[-1].f; sp -= 3; break
    while (budget-- > 0) {
        u32 o = *q++; if (o >= 80) { (sp++)->i = (int)o - 96; continue; }
        switch (o) {
        case 0: break; BIN(1, i, A.i + B.i); BIN(2, i, A.i - B.i); BIN(3, i, A.i * B.i); BIN(4, i, B.i ? A.i / B.i : 0); BIN(5, i, B.i ? A.i % B.i : 0); case 6: B.i = !B.i; break; case 7: B.i = -B.i; break;
        CMP(8, i, ==); CMP(9, i, !=); CMP(10, i, >); CMP(11, i, >=); CMP(12, i, <); CMP(13, i, <=); BIN(14, f, A.f + B.f); BIN(15, f, A.f - B.f); BIN(16, f, A.f * B.f); BIN(17, f, B.f != 0 ? A.f / B.f : 0); BIN(18, f, B.f != 0 ? A.f - B.f * (int)(A.f / B.f) : 0); case 19: B.f = -B.f; break;
        CMP(20, f, ==); CMP(21, f, !=); CMP(22, f, >); CMP(23, f, >=); CMP(24, f, <); CMP(25, f, <=); VEC(26, +); VEC(27, -); VEC(28, *); VEC(29, /); case 30: sp[-1].f = -sp[-1].f; sp[-2].f = -sp[-2].f; sp[-3].f = -sp[-3].f; break;
        BIN(31, i, A.i & B.i); BIN(32, i, A.i | B.i); BIN(33, i, A.i ^ B.i);
        case 34: q = C + P32(q); break; case 35: q = (--sp)->i ? q + 4 : C + P32(q);
#ifdef MEMWHO
            if (scMain(t->sc->name)) { int k_; u32 w_ = q - C; for (k_ = 1; k_ < 40 && scWay[(scWayN + 1536 - k_) % 1536] != w_; k_++); if (k_ == 40) scWay[scWayN++ % 1536] = w_; } /* without the turns of the loops */
#endif
            break; case 36: q = (--sp)->i ? C + P32(q) : q + 4; break;
        case 37: B.f = B.i; break; case 38: B.i = (int)B.f; break; case 39: sp[0] = sp[1] = sp[-1]; sp += 2; break;
        case 40: (sp++)->i = (s16)(q[0] | q[1] << 8); q += 2; break; case 41: case 42: (sp++)->u = P32(q); q += 4; break; case 43: sp[0] = sp[-1]; sp++; break; case 44: sp--; break;
        case 45: { int in = q[0], out = q[1]; u32 k = P32(q + 2); q += 6; sp -= in; t->pc = q - C; t->sp = sp; t->fp = fp; { int r = t->sc->fn[k](t, sp);
#ifdef MEMWHO
{ u32 *g_ = scRing[scRingN++ & 63]; g_[0] = t->sc->hash[k]; g_[1] = r; g_[2] = in ? (u32)sp[0].i : 0; }
#endif
if (scTraceN < 90 && scTraceNew) { int i_; u32 a_ = in ? (u32)sp[0].i : 0; for (i_ = 0; i_ < scTraceN && (scTrace[i_][0] != t->sc->hash[k] || scTrace[i_][1] != (u32)r || scTrace[i_][2] != a_); i_++); if (i_ == scTraceN && t->sc->hash[k] != 0x23f4c8b0) { scTrace[scTraceN][0] = t->sc->hash[k]; scTrace[scTraceN][1] = r; scTrace[scTraceN++][2] = a_; } } else if (scTraceN < 90) { scTrace[scTraceN][0] = t->sc->hash[k]; scTrace[scTraceN][1] = r; scTrace[scTraceN++][2] = in ? (u32)sp[0].i : 0; } if (out) (sp++)->i = r; } if (t->sc->fn[k] == unknown) miss("native", t->sc->hash[k]); if (t->wake > scTime || t->dead) { t->pc = q - C; t->sp = sp; return; } break; }
        case 46: (sp++)->u = q + 4 - C; q = C + P32(q); break;
        case 47: { int in = q[0], all = q[1] | q[2] << 8, k; q += 3; Val back = *--sp; Val *f = sp - in; if (all < in + 2) all = in + 2; for (k = in + 2; k < all; k++) f[k].i = 0; f[in] = back; f[in + 1].p = fp; fp = f; sp = f + all; if (sp > t->stack + 0 + (malloc_usable_size(t->stack) / 4) - 40) { miss("stack", t->pc); t->dead = 1; return; } break; }
        case 48: { int in = q[0], out = q[1], k; Val *f = fp, back = f[in]; fp = f[in + 1].p; for (k = 0; k < out; k++) f[k] = sp[k - out]; sp = f + out; if (back.i == -1) { t->dead = 1; return; } q = C + back.u; break; }
        case 49: B = *(Val *)B.p; break; case 50: sp -= 2; *(Val *)sp[1].p = sp[0]; break; case 51: sp--; *(Val *)sp[-1].p = sp[0]; break;
        case 52: { Val *r = sp[-1].p; int n = sp[-2].i, k; sp -= 2; for (k = 0; k < n; k++) *sp++ = r[k]; break; } case 53: { Val *r = sp[-1].p; int n = sp[-2].i, k; sp -= 2 + n; for (k = 0; k < n; k++) r[k] = sp[k]; break; }
        case 54: case 55: case 56: case 57: case 58: case 59: case 60: case 61: (sp++)->p = fp + (o - 54); break; case 62: B.p = fp + B.i; break; case 63: B.p = t->locals + B.i; break; case 64: B.p = scGlobal(B.u); break;
        case 65: { Val *r = sp[-1].p; int z = sp[-2].i, i = sp[-3].i; sp -= 2; if (i < 0 || i >= r->i) { if (r->i) { static u32 last_; u32 g_ = globalOf(r); if (g_ != last_ && g_ != ~0u) { last_ = g_; miss("table of globals", g_); } } if (r->i) miss("array", (t->pc & 0xffff) | (u32)i << 16); i = 0; } B.p = r + 1 + i * z; break; }
        case 66: { int n = *q++, v = (--sp)->i, k; const u8 *e = q; q += 8 * n; for (k = 0; k < n; k++, e += 8) { int key = (int)P32(e); asm volatile("sll %0, %0, 0" : "+r"(key)); /* the sign goes up to the 64 bits: read in two halves, a negative number came without it and no case below zero was ever taken */ if (key != v) continue; q = C + P32(e + 4); break; } break; }
        case 67: (sp++)->p = (void *)(q + 1); q += 1 + *q; break; case 68: (sp++)->p = nothing_; break;
        case 69: { int n = *q++; char *d = sp[-1].p, *s = sp[-2].p; sp -= 2; if (n) { strncpy(d, s, n - 1); d[n - 1] = 0; } break; } case 70: { int n = *q++; char *d = sp[-1].p; snprintf(d, n, "%d", (int)sp[-2].i); sp -= 2; break; }
        case 71: { int n = *q++; char *d = sp[-1].p, *s = sp[-2].p; int l = strlen(d); sp -= 2; if (l < n - 1) { strncpy(d + l, s, n - 1 - l); d[n - 1] = 0; } break; } case 72: { int n = *q++; char *d = sp[-1].p; int l = strlen(d); if (l < n) snprintf(d + l, n - l, "%d", (int)sp[-2].i); sp -= 2; break; }
        case 75: { char *d = sp[-1].p, *s; int n = sp[-2].i * 4; s = sp[-3].p; sp -= 3; if (n > 0) { strncpy(d, s, n - 1); d[n - 1] = 0; } break; } /* copy of a text into an array of words */
        case 76: B = *(Val *)B.p; break; case 77: sp -= 2; *(Val *)sp[1].p = sp[0]; break; case 78: { int f = sp[-1].i; Val r = sp[-3]; sp -= 3; if (f & 1) *sp++ = r; break; } /* the guarded numbers of the PC version are plain here */
        default: miss("op", o | (u32)(q - C) << 8); t->dead = 1; return;
        }
    }
    miss("budget", q - C); t->pc = q - C; t->sp = sp; t->fp = fp; t->wake = scTime + 1;
}
void threadsStep(float dt) {
    int i; scTime += dt * 1000; for (i = 0; i < NTHREAD; i++) { Thread *t = &thr[i]; if (!t->sc) continue; t->ta += dt * 1000; t->tb += dt * 1000; if (!t->dead && t->wake <= scTime) run(t); }
    for (i = 0; i < NTHREAD; i++) if (thr[i].sc && thr[i].dead) threadFree(&thr[i]); thrNow = 0;
}

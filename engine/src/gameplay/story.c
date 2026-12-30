/* The story: follows the lists of main.sco (item "=flow" of SCRIPTS.DAT, made by tools/mission_adapter/flow.py), one for each character of the story.
   A list is a small program: put the next mission on the map, wait for it, call Niko, wait for another character... Missions, calls, places and conditions are all from the original; the numbers of the commands too.
   What the engine does not have (computers of the police, e-mail, web sites, friends of the phone) is passed over and does not stop the list. */
#include "script_world.h"
#include "script_scene.h"
int missionActive(void); void markerRing(float, float, float, float);
#define NS 28
typedef struct { u8 op; s8 who; s16 idx; s32 p[4]; u16 label, table; } Cmd;
typedef struct { u8 strand, idx, type, ready; u16 number; s16 icon; float x, y, z; u8 foot, car, titled, pad; char key[8], script[24]; } Mission;
typedef struct { u16 first, count; char name[12]; } Strand;
/* what goes to the memory card */
typedef struct { u32 mark; u8 level, begun, paused[NS], active[NS]; s16 pc[NS], ret[NS]; u8 sync[8], flag[16], done[32]; s32 sms[8][6]; /* the last messages, as the scripts keep them */ struct { u8 on, id, who, text; float t; } later[6]; /* messages on their way */ } Saved;
static Saved sv __attribute__((aligned(64))); static u32 *F; static const Cmd *cmds; static const Mission *miss_; static const Strand *str_; static const char *txt_;
static s16 next_[NS]; static u8 result[NS]; /* 0 nothing yet, 1 passed, 2 failed */ static float wait_[NS], quiet; static u8 waiting[NS], rang[NS]; static int nMiss, playing = -1, caller = -1, callLine, callN, called; static float callGap; static const char *callText; static u8 talked[NS]; extern int minutos, dinheiro;
int phoneRing(const char *name), phoneState(void), persNoCarro(int *), policiaMorto(void), falando(void), falaConversa(u32, u32); void phoneEnd(void), falaCorta(void), telaPisca(void), ajuda(const char *), legenda(const char *), armasEnche(int); extern const char *falaArq; extern int estrelas, dirigindo, vida, interior; extern float dtQuadro, px, py, pz, LARG_;
#define BIT(a, i) ((a)[(i) >> 3] >> ((i) & 7) & 1)
#define PUT(a, i, v) ((a)[(i) >> 3] = ((a)[(i) >> 3] & ~(1 << ((i) & 7))) | (v) << ((i) & 7))
static int flowOpen(void) { u32 *h; if (F) return 1; if (!scriptsOpen() || !(h = F = scBlob("=flow", 0))) return 0; nMiss = h[1]; cmds = (Cmd *)((u8 *)h + h[2]); miss_ = (Mission *)((u8 *)h + h[3]); str_ = (Strand *)((u8 *)h + h[4]); txt_ = (char *)h + h[5]; memset(next_, -1, sizeof next_); return 1; }
static int toSave; int salvaCartao(void), salvaJogo(int sala);
static int find(int s, int idx) { int i; for (i = 0; i < nMiss; i++) if (miss_[i].strand == s && miss_[i].idx == idx) return i; return -1; }
static void gotoLabel(int s, int label) { const Strand *q = &str_[s]; int i; for (i = 0; i < q->count; i++) if (cmds[q->first + i].op == 133 && cmds[q->first + i].label == label) { sv.pc[s] = i; return; } sv.pc[s]++; }
static void activate(int s) { if (s < 0 || s >= NS || sv.active[s]) return; sv.active[s] = 1; sv.pc[s] = 0; sv.ret[s] = -1; waiting[s] = 0; next_[s] = -1; }
void storyNew(void) { memset(&sv, 0, sizeof sv); sv.mark = 0x31595453; memset(next_, -1, sizeof next_); memset(waiting, 0, sizeof waiting); playing = -1; caller = -1; if (flowOpen()) { sv.begun = 1; activate(0); } }
const char *storyName(int who) { static char n[24]; char k[20]; const char *t; if (who < 0 || who >= NS || !F) return ""; snprintf(k, 20, "CONT_%s", str_[who].name); scTexts(); t = scText(k); snprintf(n, 24, "%s", t ? t : ""); return n; }
/* ---- calls: the lines and the recordings of the table the original names */
static int callBegin(int who, const Cmd *c) { char k[40]; if (phoneState() || !textLoad(txt_ + c->table, 9)) return 0; for (callN = 0; callN < 40; callN++) { snprintf(k, 40, "%s_%d", txt_ + c->label, callN + 1); if (!scText(k)) break; } if (!callN) { textFree(9); return -1; } if (!phoneRing(storyName(who))) { textFree(9); return 0; } caller = who; callLine = -1; called = 0; callGap = 0; callText = 0; return 1; }
static char callKey[24];
/* ---- text messages: the queue of the original (global 569: [0] text 0..13, answers 14..27, how many 28..31; [1] another answer 0..13, who sent it 14..23, state 24..27: 0 new, 2 with an answer, 3 read, 4 answered).
   A mission has it in its memory; between two missions it is here, and it goes to the memory card */
static s32 (*smsQ(int *n))[6] { if (storyOn()) { *n = scGlobal(569)->i; return (s32 (*)[6])scGlobal(570); } *n = 8; return sv.sms; }
#define SMS_ON(m) ((m)[0] != -1 && (m)[1] != -1 && (m)[0] != 0)
int smsCount(void) { int n, i, k = 0; s32 (*q)[6]; if (!F || !sv.begun) return 0; q = smsQ(&n); for (i = 0; i < n; i++) k += SMS_ON(q[i]); return k; }
static s32 *smsAt(int k) { int n, i; s32 (*q)[6] = smsQ(&n); for (i = n - 1; i >= 0; i--) if (SMS_ON(q[i]) && !k--) return q[i]; return 0; } /* the newest one first */
int smsWho(int k) { s32 *m = smsAt(k); return m ? (u32)m[1] >> 14 & 1023 : -1; } int smsNumber(int k) { s32 *m = smsAt(k); return m ? m[0] & 16383 : -1; } int smsNew(int k) { s32 *m = smsAt(k); int s = m ? (u32)m[1] >> 24 & 15 : 3; return s < 2; }
void smsRead(int k) { s32 *m = smsAt(k); int s; if (!m) return; s = (u32)m[1] >> 24 & 15; if (s > 2) return; m[1] = (m[1] & ~(15 << 24)) | (s == 2 ? 4 : 3) << 24; }
const char *smsName(int who) { char k[24]; const char *t; snprintf(k, 24, "TM_NAME_%d", who); scTexts(); t = scText(k); return t ? t : ""; }
static void smsSend(int who, int text) { int i; void som(const char *, int); s32 *m; for (i = 0; i < 8 && SMS_ON(sv.sms[i]); i++); if (i == 8) { memmove(sv.sms[0], sv.sms[1], 7 * 24); i = 7; } m = sv.sms[i]; memset(m, 0, 24); m[0] = text | 16383 << 14 | 1 << 28; m[1] = 16383 | who << 14; m[2] = -1; som("fone_ok", 90); }
static void smsStep(float dt) { int i; for (i = 0; i < 6; i++) if (sv.later[i].on && (sv.later[i].t -= dt) < 0) { sv.later[i].on = 0; smsSend(sv.later[i].who, sv.later[i].text); } }
/* 0 going on, 1 heard, 2 not answered */
static int callStep(float dt) {
    int s = phoneState(); char k[40]; const char *a; const Rec *r; if (s == 1) return 0; if (s != 2) { int w = called; callText = 0; if (called) falaCorta(); falaArq = "CONVERSA.DAT"; textFree(9); caller = -1; return w ? 1 : 2; }
    if (!called) { called = 1; callGap = .6f; } if (falando() && callLine >= 0) return 0; if ((callGap -= dt) > 0) return 0; callLine++; if (callLine >= callN) { callText = 0; falaArq = "CONVERSA.DAT"; textFree(9); caller = -1; phoneEnd(); return 1; }
    snprintf(k, 40, "%s_%d", callKey, callLine + 1); callText = scText(k); snprintf(k, 40, "%s_%dA", callKey, callLine + 1); a = scText(k); r = a ? scRec(a) : 0; falaArq = "SPEECH.DAT"; if (r) { falaConversa(r->pos, r->bytes); callGap = .12f; } else callGap = 1 + (callText ? strlen(callText) : 0) * .055f; return 0;
}
const char *storyCallLine(void) { return callText; }
/* ---- calls inside a mission: the scripts leave the call in the globals of the original (structure of the phone at 91, contacts at 15946, lines at 8499) and wait for the answer, as "spcellphonecalling" gives it.
   State of the call at the contact: 0 asked, 1 not answered, 2 refused, 3 talking, 4 yes, 5 no, 6 ended, 7 ended with yes, 8 ended with no */
int phoneDial(const char *name); static int spOn, spPart, spBlock, spAsk; static float spWait; extern u16 storyPadNew; void scMissing(const char *, const char *), som(const char *, int);
static const char *spLabel(int i) { int at = spPart == 0 ? 8499 : 91 + (spPart == 1 ? 65 : 78), n = scGlobal(at)->i - 1; const char *s; if (i >= n) return 0; s = (const char *)scGlobal(at + 1 + 4 * i); return *s && strcmp(s, "END") ? s : 0; }
static int spOpen(void) { const char *s = spLabel(spBlock); char k[40]; if (!s) return 0; snprintf(callKey, 24, "%s", s); for (callN = 0; callN < 60; callN++) { snprintf(k, 40, "%s_%d", callKey, callN + 1); if (!scText(k)) break; } if (!callN) scMissing("call", callKey); callLine = -1; return 1; }
/* Niko calls somebody while a mission runs: the phone says who and how many rings, and the mission answers if it was waiting for it */
int storyContact(int who) { return who >= 0 && who < scGlobal(15946)->i && F && (sv.begun || storyOn()) && scGlobal(15946 + 1 + 111 * who + 33)->i; }
/* name of a contact: the label the scripts left in it, or the one of the character of the story */
const char *contactOf(int who) { static char n[24]; char k[24]; const char *t, *l = (const char *)scGlobal(15946 + 1 + 111 * who + 35); if (*l) { snprintf(k, 24, "CONT_%.15s", l); scTexts(); t = scText(k); if (t) { snprintf(n, 24, "%s", t); return n; } } return storyName(who); }
int storyDialRing(int who, int rings) { Val *g = scGlobal(91); if (rings == 1) { g[92].i = g[93].i = 0; scGlobal(15946 + 1 + 111 * who + 39)->i = 0; } g[15].i = who; g[13].i = g[14].i = 1; g[12].i = 0; g[127].i = rings; g[0].i = 1005; return 1; }
void scriptPhone(float dt) {
    Val *g = scGlobal(91), *run = scGlobal(8394), *state; int who = g[15].i, s = phoneState(); char k[40]; const char *a; const Rec *r; if (!spOn) { if (!s) { g[10].i = vida > 0 && !policiaMorto(); g[0].i = 1000; if (run->i != 4) { g[13].i = g[14].i = 0; g[15].i = -1; } } /* the phone of the game gives itself back every frame */ if (run->i != 4) return; } if (who < 0 || who > 60) { run->i = 0; return; } state = scGlobal(15946 + 1 + 111 * who + 39);
    if (!spOn) { int out = g[13].i || !g[12].i; const char *n = contactOf(who); textLoad((char *)&g[36], 9); if (out ? !phoneDial(n) : !phoneRing(n)) return; spOn = out ? 3 : 1; scGlobal(555)->i = 1; /* which script of the phone runs: 1 a call, 9 none */ spPart = spBlock = 0; spAsk = 0; g[126].i = 0; if (!out && g[94].i) { void phoneAuto(void); phoneAuto(); } spWait = s == 3 ? .5f : out ? 3 : .6f; g[0].i = out ? 1005 : 1006; if (out) som("fone_mexe", 60); spOpen(); return; }
    if (spOn == 1) { if (s == 1) return; if (s == 2) { spOn = 2; state->i = 3; g[0].i = 1007; spWait = .6f; } else { state->i = 1; goto done; } }
    if (spOn == 3 && s) { if ((spWait -= dt) > 0) return; spOn = 2; state->i = 3; g[0].i = 1007; spWait = .3f; }
    if (s != 2) { g[126].i = 1; /* Niko hung up */ falaCorta(); state->i = spPart == 1 ? 7 : spPart == 2 ? 8 : g[91].i ? 8 : 6; goto done; }
    if (spAsk) { if (state->i == 0) { spAsk = 0; spPart = spBlock = 0; state->i = 3; spOpen(); return; } if (spAsk == 1) { ajuda("X  Yes     O  No"); if (storyPadNew & (PAD_CROSS | PAD_CIRCLE)) { spPart = storyPadNew & PAD_CROSS ? 1 : 2; state->i = 3 + spPart; spAsk = 2; spWait = .5f; } return; } if ((spWait -= dt) > 0) return; spAsk = 0; spBlock = 0; if (!spOpen()) spBlock = 99; return; }
    if (falando()) return; if ((spWait -= dt) > 0) return; callLine++;
    if (callLine >= callN || spBlock == 99) { callText = 0; spBlock++; if (spOpen()) return; if (!spPart && g[91].i) { spAsk = 1; return; } state->i = spPart == 1 ? 7 : spPart == 2 ? 8 : 6; phoneEnd(); goto done; }
    snprintf(k, 40, "%s_%d", callKey, callLine + 1); callText = scText(k); snprintf(k, 40, "%s_%dA", callKey, callLine + 1); a = scText(k); r = a ? scRec(a) : 0; falaArq = "SPEECH.DAT"; if (r) { falaConversa(r->pos, r->bytes); spWait = .12f; } else spWait = 1 + (callText ? strlen(callText) : 0) * .055f; return;
done: spOn = 0; scGlobal(555)->i = 9; callText = 0; g[0].i = 1000; g[12].i = g[13].i = g[14].i = g[92].i = g[93].i = g[91].i = 0; run->i = 0; textFree(9);
}
int scriptPhoneLine(void) { return spOn == 2 ? callLine : -1; } /* line of the call being spoken: missions ask how much of it was heard */
void scriptPhoneStop(void) { if (spOn) { spOn = 0; callText = 0; phoneEnd(); textFree(9); } }
/* may the story ask something of Niko now? the same conditions as the original: no mission, no police, not dead */
static int calm(void) { int c; return !storyOn() && !missionActive() && !estrelas && vida > 0 && !policiaMorto() && !interior && persNoCarro(&c) != 1; }
/* the globals a mission reads to know what it is (as main.sco leaves them when it starts one) */
/* the shops of clothes tell the scripts, as their own scripts do in the original (binco_brook_s, modo_manhat_5, perseus_manhat_8): 8353 something new was put on, 8355 Niko left the shop */
void storyShop(int shop, int bought) { (void)shop; if (!storyOn()) return; scGlobal(bought ? 8353 : 8355)->i = 1; }
static void shopOnMap(void) { float q[3]; int roomStreet(int, float *), storyBlipAt(float, float, float); Val *b = scGlobal(10324 + 1 + 9 * 6); if (roomStreet(17, q)) { b[0].f = q[0] - 150; b[1].f = 575 - q[2]; b[2].f = q[1]; b[8].i = storyBlipAt(q[0], q[1], q[2]); } } /* the Russian shop is on the map of the original (main.sco puts it there); roman3 lights it up */
static void hand(const Mission *m) { shopOnMap(); { int i, n = scGlobal(569)->i; s32 *q = (s32 *)scGlobal(570); for (i = 0; i < n * 6; i++) q[i] = i < 48 && SMS_ON(sv.sms[i / 6]) ? sv.sms[i / 6][i % 6] : i % 6 < 3 ? -1 : 0; }
    Val *s = scGlobal(13391 + 1 + 73 * m->strand); int i; s[0].i = 4; s[1].i = m->idx; strncpy((char *)&s[2], m->key, 15); strncpy((char *)&s[6], m->script, 31); s[14].i = m->type; s[15].i = st.thread; strncpy((char *)scGlobal(9921), m->key, 15); strncpy((char *)scGlobal(9926), m->key, 15); scGlobal(10978)->i = 1; scGlobal(91)[10].i = 1; /* the phone is there */ scGlobal(91)[0].i = 1000; scGlobal(10981 + 1 + 84 * m->strand)[3].i = 0;
    for (i = 0; i < 76; i++) scGlobal(15654 + 1 + i)->i = BIT(sv.flag, i); for (i = 0; i < 48; i++) scGlobal(15605 + 1 + i)->i = BIT(sv.sync, i);
}
int storyBegin(int k) { const Mission *m = &miss_[k]; if (!m->ready || !storyStart(m->script)) return 0; playing = k; hand(m); scGlobal(9893)[6].i = 1; /* main.sco turns this on before every mission: with it off they skip the opening cutscene */ st.fade = m->type != 1; if (m->type != 1) sv.begun = 1; return 1; }
int storyFlowPassed(void) { return playing >= 0 && scGlobal(10981 + 1 + 84 * miss_[playing].strand)[3].i == 1; } /* the original marks it here; the message "mission passed" only exists for the ones with a title */
void storyEnding(void) { int i; if (playing < 0) return; { int n = scGlobal(569)->i, a = 0, b; s32 (*q)[6] = (s32 (*)[6])scGlobal(570); for (i = b = 0; i < n; i++) b += SMS_ON(q[i]); memset(sv.sms, 0, sizeof sv.sms); for (i = 0; i < n; i++) if (SMS_ON(q[i]) && b-- <= 8) memcpy(sv.sms[a++], q[i], 24); } for (i = 0; i < 76; i++) PUT(sv.flag, i, (scGlobal(15654 + 1 + i)->i != 0)); for (i = 0; i < 48; i++) PUT(sv.sync, i, (scGlobal(15605 + 1 + i)->i != 0)); } /* before the memory of the scripts goes away */
void storyEnded(int passed) { int s; if (playing < 0) return; s = miss_[playing].strand; result[s] = passed ? 1 : 2; if (passed) { PUT(sv.done, playing & 255, 1); next_[s] = -1; if (miss_[playing].titled || miss_[playing].type != 0) toSave = 1; } playing = -1; quiet = 6; }
int storyPassed(void) { int i, n = 0; for (i = 0; i < 256; i++) n += BIT(sv.done, i) && F && miss_[i].titled; return n; }
/* one command of the list of s: 1 = go on, 0 = wait */
static int command(int s, float dt) {
    const Strand *q = &str_[s]; const Cmd *c; int pc = sv.pc[s], k; if (pc >= q->count) { sv.active[s] = 2; return 0; } c = &cmds[q->first + pc];
#define NEXT do { waiting[s] = 0; sv.pc[s]++; return 1; } while (0)
    switch (c->op) {
    case 0: case 1: case 2: case 3: case 4: case 5: case 9:
        if (result[s] == 1) { result[s] = 0; next_[s] = -1; NEXT; }
        if (result[s] == 2) { result[s] = 0; if (c->op == 2 || c->op == 3) { next_[s] = -1; waiting[s] = 0; gotoLabel(s, c->label); return 1; } }
        if ((k = find(s, c->idx)) < 0) NEXT; if (BIT(sv.done, k)) NEXT; next_[s] = k; return 0;
    case 10: k = find(s, c->idx); if (k >= 0 && !BIT(sv.done, k)) next_[s] = k; NEXT;
    case 26 ... 47: {
        int one = c->op >= 36, v = one ? c->op - 36 : c->op - 26, rep = c->p[1], who = one ? c->who : s; /* same order in both groups: plain, quick, (flag), repeat... */ static const s8 REP[] = {0, 0, 0, 1, 1, 0, 0, 2, 2, 3}, ONE[] = {0, 0, 1, 1, 1, 0, 2, 2, 0, 0, 4, 4}; int r = one ? ONE[v] : REP[v]; if (r) rep = r < 4 ? c->p[r] : c->p[3] ; if (rep < 5000 && r) rep = 60000;
        if (caller >= 0 && waiting[s] == 2) { k = callStep(dt); if (!k) return 0; if (k == 1 || !r) NEXT; waiting[s] = 1; wait_[s] = rep * .001f; return 0; }
        if (!waiting[s]) { waiting[s] = 1; wait_[s] = c->p[0] * .001f; } if (caller >= 0) return 0; if (wait_[s] > 0) { wait_[s] -= dt; return 0; }
        if (!calm() || quiet > 0) { if (wait_[s] < 1) wait_[s] = 5; return 0; } if (!*(txt_ + c->label)) NEXT; snprintf(callKey, 24, "%s", txt_ + c->label); k = callBegin(who, c); if (k < 0) NEXT; if (!k) { wait_[s] = 8; return 0; } waiting[s] = 2; return 0; }
    case 53: case 54: { int i; for (i = 0; i < 6 && sv.later[i].on; i++); if (i < 6) { sv.later[i].on = 1; sv.later[i].id = c->p[2]; sv.later[i].who = c->who; sv.later[i].text = c->p[0]; sv.later[i].t = c->p[1] * .001f; } } NEXT;
    case 55: case 56: if (!waiting[s]) { waiting[s] = 1; wait_[s] = c->p[1] * .001f; } if ((wait_[s] -= dt) > 0) return 0; smsSend(c->who, c->p[0]); NEXT;
    case 57: { int i; for (i = 0; i < 6; i++) if (sv.later[i].on && sv.later[i].id == c->p[0]) sv.later[i].on = 0; } NEXT;
    case 68: if (c->p[0] >= 0 && c->p[0] < NS) sv.paused[c->p[0]] = 1; NEXT; case 69: if (c->p[0] >= 0 && c->p[0] < NS) sv.paused[c->p[0]] = 0; NEXT;
    case 113: if (c->p[0] > sv.level) sv.level = c->p[0]; NEXT; case 114: if (sv.level < c->p[0]) return 0; NEXT; case 115: if (sv.level < c->p[0]) { gotoLabel(s, c->label); return 1; } NEXT;
    case 116: activate(c->p[0]); NEXT; case 117: if (sv.active[c->p[0] % NS]) { gotoLabel(s, c->label); return 1; } NEXT; case 118: if (sv.active[c->p[0] % NS] == 1) return 0; NEXT;
    case 119: PUT(sv.sync, c->p[0] & 63, 1); NEXT; case 120: if (!BIT(sv.sync, c->p[0] & 63)) return 0; PUT(sv.sync, c->p[0] & 63, 0); NEXT;
    case 121: if (!waiting[s]) { waiting[s] = 1; wait_[s] = c->p[0] * 1.0f; } if ((wait_[s] -= dt / 2) > 0) return 0; NEXT; /* a minute of the game lasts 2 s */
    case 123: if (!waiting[s]) { waiting[s] = 1; wait_[s] = c->p[0] * .001f; } if ((wait_[s] -= dt) > 0) return 0; NEXT;
    case 126: { int giveWeapon(int, int); giveWeapon(c->p[0], c->p[1]); } NEXT;
    case 128: case 129: PUT(sv.flag, c->p[0] & 127, 1); NEXT; case 130: PUT(sv.flag, c->p[0] & 127, 0); NEXT; case 131: if (!BIT(sv.flag, c->p[0] & 127)) { gotoLabel(s, c->label); return 1; } NEXT; case 132: if (!BIT(sv.flag, c->p[0] & 127)) return 0; NEXT;
    case 134: gotoLabel(s, c->label); return 1; case 135: sv.ret[s] = pc + 1; gotoLabel(s, c->label); return 1; case 136: if (sv.ret[s] >= 0) { sv.pc[s] = sv.ret[s]; sv.ret[s] = -1; return 1; } NEXT; case 137: gotoLabel(s, c->label); return 1; /* not a PS3 */
    case 138: case 139: if (!calm() || quiet > 0) return 0; { const char *t; scTexts(); if ((t = scText(txt_ + c->label))) ajuda(t); quiet = 8; } NEXT;
    case 141: if (c->p[0] >= 0 && c->p[0] < NS) sv.active[c->p[0]] = 2; NEXT; case 142: return 0; case 143: case 146: sv.active[s] = 2; return 0;
    } NEXT;
}
#define USABLE(s) (next_[s] >= 0 && miss_[next_[s]].ready && !sv.paused[s])
void storyRun(float dt) { /* every frame of the world */
    int s, n; if (!sv.begun || !F) return; if (quiet > 0) quiet -= dt; if (storyOn()) return; if (toSave && quiet < 3 && (interior || calm())) { toSave = 0; if (salvaCartao()) salvaJogo(3); } /* the game saves by itself after a mission, as the original */
    if (calm()) smsStep(dt);
    for (s = 0; s < NS; s++) if (sv.active[s] == 1) for (n = 0; n < 12 && command(s, dt); n++);
    if (!calm() || caller >= 0 || quiet > 4) return;
    for (s = 0; s < NS; s++) if (USABLE(s)) { const Mission *m = &miss_[next_[s]]; float x = m->x + 150 - px, z = 575 - m->y - pz, r = dirigindo >= 0 ? 3.4f : 1.7f; if (m->type == 0 && (x * x + z * z > r * r || fabsf(m->z - py) > 3)) continue; if (m->type == 1 && !waiting[s] && interior) continue; if (storyBegin(next_[s])) { waiting[s] = 0; return; } quiet = 10; }
}
int storyBlips(Marca *m, int max) { int s, n = 0; if (!sv.begun || !F || storyOn()) return 0; for (s = 0; s < NS && n < max; s++) if (USABLE(s) && miss_[next_[s]].type == 0) { static char n_[NS][3]; const char *t; if (!n_[s][0]) { t = storyName(s); n_[s][0] = *t ? *t : '?'; if ((t = strchr(t, ' ')) && t[1]) n_[s][1] = t[1]; } m[n++] = (Marca){miss_[next_[s]].x + 150, 575 - miss_[next_[s]].y, n_[s], 226, 196, 76}; } return n; }
void storyPlaces(void) { int s; if (!sv.begun || !F || storyOn()) return; for (s = 0; s < NS; s++) if (USABLE(s) && miss_[next_[s]].type == 0) { const Mission *m = &miss_[next_[s]]; float x = m->x + 150, z = 575 - m->y; if ((x - px) * (x - px) + (z - pz) * (z - pz) < 60 * 60) markerRing(x, m->z - .95f, z, 1.1f); } }
/* a new game: the story starts with the first mission */
int storyFirst(void) { int k; storyNew(); for (k = 0; k < nMiss; k++) if (!strcmp(miss_[k].script, "roman1")) { if (!storyBegin(k)) return 0; st.fade = 1; return 1; } return 0; }
/* bench and menu */
int storyList(int k, const char **script, int *ready) { if (!flowOpen()) return 0; if (k < 0 || k >= nMiss) return 0; *script = miss_[k].script; *ready = miss_[k].ready | (BIT(sv.done, k & 255) << 1); return 1; }
int storySay(char *o) { int s, n = 0; for (s = 0; s < NS; s++) if (sv.active[s]) n += sprintf(o + n, "[%s%s %d op %d%s%s] ", str_[s].name, sv.active[s] == 2 ? " end" : "", sv.pc[s], sv.pc[s] < str_[s].count ? cmds[str_[s].first + sv.pc[s]].op : -1, next_[s] >= 0 ? " " : "", next_[s] >= 0 ? miss_[next_[s]].script : ""); return n; }
int storyPlaying(void) { return playing; } const char *storyCallKey(void) { return caller >= 0 ? callKey : ""; } void storySpot(int k, float *p) { p[0] = miss_[k].x + 150; p[1] = miss_[k].z; p[2] = 575 - miss_[k].y; p[3] = miss_[k].type; }
int storyNext(void) { int s, k = -1; for (s = 0; s < NS; s++) if (sv.active[s] == 1 && next_[s] >= 0 && !sv.paused[s]) { k = next_[s]; if (miss_[k].ready) return k; } return k; } void storyForce(int k, int ok) { playing = k; storyEnded(ok); quiet = 0; } void storyHurry(void) { int s; for (s = 0; s < NS; s++) if (waiting[s] == 1) wait_[s] = 0; quiet = 0; }
void *storySaveData(int *n) { *n = sizeof sv; return &sv; } void storyLoaded(void) { if (sv.mark != 0x31595453 || !sv.begun) { int k; storyNew(); for (k = 0; k < nMiss; k++) if (!strcmp(miss_[k].script, "roman1")) PUT(sv.done, k & 255, 1); return; } /* a game saved before the r88: he has already arrived */ flowOpen(); memset(next_, -1, sizeof next_); memset(waiting, 0, sizeof waiting); memset(result, 0, sizeof result); playing = caller = -1; }

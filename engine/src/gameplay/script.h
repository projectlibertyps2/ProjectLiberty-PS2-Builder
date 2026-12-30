/* The original compiled scripts of the game running on the PS2: script_vm.c reads the instructions, script_natives.c does what they ask with the systems of the engine, actors.c has the people.
   The files come from tools/mission_adapter/pack.py (SCRIPTS.DAT and SPEECH.DAT). Nothing is in memory while no script runs. */
#pragma once
#include "../character/model.h"
typedef union { s32 i; u32 u; float f; void *p; char *s; } Val;
typedef struct Thread Thread; typedef int (*Native)(Thread *t, Val *a);
typedef struct { u32 hash; Native f; } NativeDef; extern const NativeDef nativeTable[]; extern const int nativeCount;
typedef struct Script { char name[24]; int refs; u32 *block; const u8 *code; u32 size, nlocals; const u32 *init; int nn; u32 *hash; Native *fn; } Script;
struct Thread { int id; Script *sc; u32 pc; Val *stack, *sp, *fp, *locals; float wake, ta, tb; int dead; u32 steps; };
#define NTHREAD 8
extern Thread thr[NTHREAD]; extern Thread *thrNow; extern float scTime; /* ms */
int scriptsOpen(void); void *scBlob(const char *name, u32 *size); Script *scriptLoad(const char *name); void scriptRelease(Script *s); int threadStart(const char *name, const Val *args, int nargs, int stackWords); void threadsStep(float dt); void threadsStop(void); int threadAlive(int id); void threadKill(int id);
u32 scHash(const char *s); Val *scGlobal(u32 n); int scriptsMemory(char *o); extern char scMiss[32][44]; extern int scMissN; void scReset(void);
const char *scText(const char *key); const char *scTextH(u32 h); int textLoad(const char *table, int slot); int textLoaded(const char *table, int slot); void textFree(int slot), scTexts(void); typedef struct { u32 hash, pos, bytes, ms; } Rec; const Rec *scRec(const char *name);

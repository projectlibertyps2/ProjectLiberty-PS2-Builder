/* State of the story while an original mission runs (script_scene.c); shared with script_natives.c. */
#pragma once
#define NBLIP 24
#define NCAM 16
typedef struct { u8 on, kind, show, friend_, flash, route, place; short colour; int h, gen; float x, y, z; } Blip;
typedef struct { u8 on, active, look, att; int lh, ah; float p[3], yaw, pit, fov, lp[3], lo[3], ao[3]; /* a camera that travels: through these other cameras, in t of dur seconds */ u8 nn, nd[7], prop; u32 stamp; float t, dur; } Cam;
typedef struct { int who; char rec[24]; u32 text; } TalkLine;
typedef struct {
    int on, mission, thread, speech, flag, passed, failed, jingleOn, hold, cams, bars, noHud, noRadar, hideNiko, safe, placed, lastCar, lastGen, maxStars, mood, rideCar, rideSeat, nm, bgen; float jingle, fade, vFade, tBars, slow, wanted, m[4][4], mt[4]; u32 seed;
    const char *now, *help, *sub; u32 nowKey, helpKey; float tNow, tHelp; Blip b[NBLIP]; Cam c[NCAM]; u8 lock[24];
    TalkLine l[40]; int nl, li, talk, call, paused, nsp, sp[10]; float gap; u16 pad, before; float t0;
} Story;
extern Story st;
const float *actorHand(int i); int objectHeld(void), objectsMemory(char *o); u8 *packTake(u32 h);
void scMissing(const char *what, const char *which), packHold(u32 hash), carModelHold(int type, int on), propAsk(u32 h), actorRagdoll(int i, float s), actorThrow(int i, float dx, float dz, float f), playerSeq(const Task *q, int n), storyPut(float x, float y, float z, float r); int propReady(u32 h), bodyReady(u32 h), bodyFemale(int b), aimedActor(void), tiroAgora(void), nadando_(void), noChao_(void); u32 bodyHash(int b), carHashOf(int type); int carTypeOf(u32 h), carOf(int h), carH_(int i); float nikoClip(const char *clip, int k), headIn(float h), headOut(float r);
int nikoMove(Modelo *mov, Pose *p, float t, int loop), storyNiko(void); float carroRumoDe_(int i); int storyStart(const char *script), storyOn(void); void storyStop(void), storyStep(float dt), storyHud(void), storyDraw(void), storyCamera(void), storyHold(float *lx, float *ly, u16 *t); int storyMarks(Marca *m, int max); float storyFade(void); int storyTalking(void);

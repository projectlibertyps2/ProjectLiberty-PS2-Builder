/* What the natives use: people of the missions (script_people.c), their packs and the vehicles (mission_cars.h). Places here are the ones of the engine; script_natives.c converts from the ones of the game. */
#pragma once
#include "script.h"
#include "../character/ragdoll.h"
#define NA 32 /* playboy3 has more than twenty at once */
enum { TK_NONE, TK_GOTO, TK_STRAIGHT, TK_ENTER, TK_LEAVE, TK_ANIM, TK_HEADING, TK_FACE, TK_WAIT, TK_STAND, TK_COMBAT, TK_FLEE, TK_WANDER, TK_HANDS, TK_COWER, TK_PHONE, TK_DRIVE, TK_AIM, TK_SHOOT, TK_DUCK, TK_FOLLOW, TK_CHAT, TK_DIE, TK_COVER, TK_DRIVEBY, TK_CLIMB, TK_SCENARIO, TK_SLIDE, TK_JUMP };
typedef struct { u8 kind, step, seat, loop, hold, shoot; s8 move; u8 pad; int id; /* number the scripts ask about */ float x, y, z, r, stop, time, t; int who, car, mode; float speed; char clip[28], group[24]; } Task;
typedef struct { int live, body, dead, health, maxHealth, armour, weapon, ammo, group, enemy, player, blocked, mission, invincible, hidden, frozen, car, seat, damagedBy, flags, down, last, room, acc, drop; u8 had[20]; u8 noCritical, hurtBy, wounded, diesInjured, proof, onlyPlayer, fixedCar, exec /* may be executed: 1 yes, 2 the shot was fired */, duck, stayCar /* fights without leaving the vehicle */, relation[32]; u16 gen; float x, y, z, r, cad, blank, nowalk, stuck, lx, lz, tLast, look; int lookAt; Pose *pose; Task q[12]; int nq, at, rep, seq; Task cur, up; void *src; float (*way)[2]; int nw, wi; int bone; float hurt, pace, gaze[3], doneAt; u32 doneClip; /* the movement that has just ended: the scripts still see its last moment */ } Actor;
extern Actor act[NA]; extern int packN;
u32 *packItem(u32 hash); int packAsk(u32 hash), packReady(u32 hash); const u8 *packGet(u32 hash, int *bytes); void packDrop(u32 hash), packsStep(float dt), packsFree(void);
int actorMake(u32 model, float x, float y, float z, float r); void actorFree(int i), actorTask(int i, const Task *t), actorStop(int i, int now), actorSeat(int i, int car, int seat), actorOut(int i, float x, float y, float z), actorsStep(float dt), actorsDraw(void), actorsEnd(void), actorDamage(int i, int hp, int by), actorKill(int i, int by), actorPos(int h, float *q); int actorOf(int handle), actorHandle(int i), actorIn(int car, int seat), actorsN(void);
/* the task of Niko himself, given by a script */
int playerTask(const Task *t); int playerBusy(int *id); void playerStop(void);
int carGen(int i), carAlive(int i), carMission(int i), carMissionMake(int type, float x, float y, float z, float r), carModelAsk(int type), carModelReady(int type), carWindowOk(int i, int w), carPartGone(int i), carSeat(int i, int seat, float *q, float *m), carSeats(int i), carDrive(int i, int mode, float x, float y, float z, int target, float speed, int style, float stop), carArrived(int i), carTempOn(int i), carPlaying(int i), carNear(float x, float z, float r, int type), roadNodeNear(float x, float z, float *q);
void carSetMission(int i, int on), carsMissionEnd(void), carPlace(int i, float *q), carTurn(int i, float r), carSpeed(int i, float v), carPush(int i, float x, float y, float z), carGround(int i), carColour(int i, int c), carDirt(int i, float v), carWork(int i, float v), carFreeze(int i, int on), carDriveStop(int i), carTemp(int i, int kind, float s), carCruise(int i, float v), carPlay(int i, const u8 *rec, int bytes, int no), carPlayStop(int i), carPlaySkip(int i, float ms), carPlaySpeed(int i, float s), missionCarsStep(float dt), carsClear(float x, float z, float r); float carPlayTime(int i), recPlace(const u8 *rec, int n, float t, float *q, float *v);
int carroSome(int), carroQueima(int), carroInteiro(int); float carroDanoDe(int); void carroTras(int, int);
enum { DR_NONE, DR_GO, DR_WANDER, DR_CHASE, DR_FLEE, DR_BLOCK, DR_RAM, DR_STOP, DR_FOLLOW };
/* for a script a motorcycle is a vehicle too: Niko on one is Niko in a vehicle (mission_bikes.h) */
int carProof(int i), carStuck(int i, int kind, float s), actorTied(int i); void carProofs(int i, int bits), carSiren(int i, int on), carHorn(int i, float s), groupHates(int level, int a, int b), groupApply(int i), groupsReset(void); int carFlies(int i); void carFly(int i, float x, float y, float z, float speed), carBlades(int i), actorTie(int i, int c, float x, float y, float z, float r); int playerVeh(void), playerCarState(int *c), carBike(int i); void playerInto(int i), playerOut(void);
#define dirigindo playerVeh()
#define persPoeNoCarro playerInto
#define persForaDoCarro playerOut
#define persNoCarro playerCarState

/* statistics of the player (stats.c). The order is the order in the memory card: add new ones only at the end */
enum { ST_TIME, ST_DAYS, ST_DEATHS, ST_BUSTED, ST_SLEEPS, ST_FOOT, ST_SWIM, ST_FALL, ST_DRUNK, ST_KILLS, ST_RUNOVER, ST_COPS, ST_SHOTS, ST_HITS, ST_EXPLOSIONS, ST_CAR, ST_BIKE, ST_BOAT, ST_HELI, ST_TOPCAR, ST_TOPBIKE, ST_STOLEN, ST_THROWN, ST_WRECKED, ST_TAXIS, ST_TRAINS,
    ST_SPRAY, ST_WASH, ST_EARNED, ST_SPENT, ST_MOSTCASH, ST_BOWLED, ST_BOWLBEST, ST_STRIKES, ST_SPARES, ST_PERFECT, ST_POOL, ST_POOLWON, ST_POTTED, ST_SHOWS, ST_BURGERS, ST_DRINKS, ST_PAGES, ST_ONLINE, ST_STARS, ST_ESCAPED, ST_CHASE, ST_LONGCHASE, ST_ROOMS, ST_ZONES0, ST_ZONES1, ST_ZONES2, ST_LAST };
#define ST_MAX 64
extern int stat_[ST_MAX]; void statAdd(int k, int n); void statTop(int k, int v); /* keeps the biggest */
int statsRow(int cat, int i, const char **name, char *value); /* 0: no more rows */

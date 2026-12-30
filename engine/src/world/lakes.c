/* r85: raised lakes, ponds and fountains (LAGOS.DAT, made by tools/fix_water.py). The sea stays where it was, at y = 0, in player.c.
   The map collision under these surfaces is the real bottom, so everything rests on it; this file only answers "how deep is it here?". */
#include "../character/model.h"
#include <math.h>
float chao(float x, float z, float teto); extern int interior;
typedef struct { float y, x0, x1, z0, z1; } Lake;
static Lake *lk; static int nlk = -1;
/* surface height of the lake at this point for something at height y; -1e9 = no lake */
float lakeLevel(float x, float z, float y) {
    int i; float m = -1e9f; if (nlk < 0) { u32 *d = (u32 *)leTudo("LAGOS.DAT"); nlk = d ? (int)d[0] : 0; lk = d ? (Lake *)(d + 1) : 0; } if (interior) return m;
    for (i = 0; i < nlk; i++) { const Lake *l = &lk[i]; if (x >= l->x0 && x <= l->x1 && z >= l->z0 && z <= l->z1 && y < l->y + 6 && y > l->y - 9 && l->y > m) m = l->y; }
    return m;
}
/* depth of the water at this point, 0 on the shore */
float lakeDepth(float x, float z, float y) { float l = lakeLevel(x, z, y), c; if (l < -1e8f || y > l + .6f) return 0; c = chao(x, z, l + .35f); return c < l - 9 || c > l - .04f ? 0 : l - c; }

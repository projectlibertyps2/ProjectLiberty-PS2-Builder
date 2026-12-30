#include <math.h>
#include <string.h>
#include "bike_body.h"
float chao(float x, float z, float teto); void paredes(float *x, float y, float *z); void somEm(const char *n, int vol, float x, float z);
#define COM_H .52f
/* contact points relative to the centre of mass: right, front, up (metres) */
static const float PT_[14][3] = {{.06f, .74f, -.51f}, {-.06f, .74f, -.51f}, {0, 1.02f, -.20f}, {.06f, -.70f, -.51f}, {-.06f, -.70f, -.51f}, {0, -1.00f, -.18f},
    {.36f, .46f, .50f}, {-.36f, .46f, .50f}, {.27f, -.02f, -.22f}, {-.27f, -.02f, -.22f}, {.17f, .14f, .32f}, {-.17f, .14f, .32f}, {.12f, -.72f, .26f}, {-.12f, -.72f, .26f}};
static const float II_[3] = {2.7f, 9.0f, 3.2f}; /* inverse inertia per unit mass around right, front and up */
static void turn(const BikeBody *b, const float *m, float *o) { int k; float a[3]; for (k = 0; k < 3; k++) a[k] = (b->R[k] * m[0] + b->R[3 + k] * m[1] + b->R[6 + k] * m[2]) * II_[k]; for (k = 0; k < 3; k++) o[k] = b->R[k * 3] * a[0] + b->R[k * 3 + 1] * a[1] + b->R[k * 3 + 2] * a[2]; }
static void cross(const float *a, const float *c, float *o) { o[0] = a[1] * c[2] - a[2] * c[1]; o[1] = a[2] * c[0] - a[0] * c[2]; o[2] = a[0] * c[1] - a[1] * c[0]; }
static void hit(BikeBody *b, const float *r, const float *j) { float m[3], a[3]; int k; cross(r, j, m); turn(b, m, a); for (k = 0; k < 3; k++) { b->v[k] += j[k]; b->w[k] += a[k]; if (b->w[k] > 11) b->w[k] = 11; if (b->w[k] < -11) b->w[k] = -11; } }
static float give(const BikeBody *b, const float *r, const float *d) { float m[3], a[3], c[3]; cross(r, d, m); turn(b, m, a); cross(a, r, c); return 1 + c[0] * d[0] + c[1] * d[1] + c[2] * d[2]; }
void bikeStart(BikeBody *b, float x, float y, float z, float r, float roll, const float *v, const float *n, float force, float pitch) {
    float sh = sinf(r), co = cosf(r), sr = sinf(roll), cr = cosf(roll), side = -n[0] * co + n[1] * sh, tip; int k;
    const float d[3] = {-co * cr, sr, sh * cr}, f[3] = {sh, 0, co}, u[3] = {co * sr, cr, -sh * sr}; memset(b, 0, sizeof *b); b->on = 1;
    for (k = 0; k < 3; k++) { b->R[k * 3] = d[k]; b->R[k * 3 + 1] = f[k]; b->R[k * 3 + 2] = u[k]; b->v[k] = v[k]; }
    b->p[0] = x + u[0] * COM_H; b->p[1] = y + u[1] * COM_H + .03f; b->p[2] = z + u[2] * COM_H; b->g[0] = b->g[1] = b->g[2] = y;
    tip = 1.5f + force * .13f; if (tip > 4) tip = 4; tip *= side >= 0 ? 1 : -1; /* falls to the side it was pushed to */
    for (k = 0; k < 3; k++) b->w[k] = f[k] * tip - d[k] * pitch + u[k] * side * force * .07f;
}
void bikePush(BikeBody *b, const float *dv, float ry) { const float r[3] = {0, ry, 0}; hit(b, r, dv); b->rest = 0; b->still = 0; b->t = 0; }
int bikeStep(BikeBody *b, float dt) {
    int s, k, i; if (!b->on || b->rest) return 0; if (dt > .05f) dt = .05f; if (dt <= 0) return 1; b->t += dt;
    { float nx = b->p[0] + b->v[0] * dt, nz = b->p[2] + b->v[2] * dt, ax = nx, az = nz, ex, ez, l; paredes(&ax, b->p[1] - .5f, &az); ex = ax - nx; ez = az - nz; l = sqrtf(ex * ex + ez * ez);
      if (l > .01f) { float vn = (b->v[0] * ex + b->v[2] * ez) / l; if (vn < 0) { const float j[3] = {-1.3f * vn * ex / l, 0, -1.3f * vn * ez / l}, r[3] = {-ex / l * .4f, 0, -ez / l * .4f}; if (vn < -3) somEm("batida", 45, nx, nz); hit(b, r, j); } b->p[0] += ax - nx; b->p[2] += az - nz; } }
    for (k = 0; k < 3; k++) { float a = (k - 1) * .75f, h = chao(b->p[0] + b->R[1] * a, b->p[2] + b->R[7] * a, b->p[1] + .55f); if (h > -1e8f) b->g[k] = h; else if (k == 1) b->g[k] = -1e9f; }
    if (b->g[1] < -1e8f && fabsf(b->g[0]) < 1e8f && b->g[0] > b->p[1] - 1.4f && b->g[2] > b->p[1] - 1.4f) b->g[1] = (b->g[0] + b->g[2]) * .5f; /* small gap in the ground data */
    for (s = 0; s < 3; s++) {
        float h = dt / 3, deep = 0; int touch = 0; b->v[1] -= 10.5f * h; for (k = 0; k < 3; k++) b->p[k] += b->v[k] * h;
        for (i = 0; i < 3; i++) { float c[3] = {b->R[i], b->R[3 + i], b->R[6 + i]}, q[3]; cross(b->w, c, q); for (k = 0; k < 3; k++) b->R[k * 3 + i] = c[k] + q[k] * h; }
        { float *R = b->R, l, d; l = 1 / sqrtf(R[1] * R[1] + R[4] * R[4] + R[7] * R[7]); R[1] *= l; R[4] *= l; R[7] *= l; d = R[2] * R[1] + R[5] * R[4] + R[8] * R[7]; R[2] -= d * R[1]; R[5] -= d * R[4]; R[8] -= d * R[7]; l = 1 / sqrtf(R[2] * R[2] + R[5] * R[5] + R[8] * R[8]); R[2] *= l; R[5] *= l; R[8] *= l;
          { const float f[3] = {R[1], R[4], R[7]}, u[3] = {R[2], R[5], R[8]}; float r[3]; cross(f, u, r); R[0] = r[0]; R[3] = r[1]; R[6] = r[2]; } }
        for (i = 0; i < 14; i++) {
            const float *q = PT_[i]; float r[3], c[3], u[3], g, pen, jn, ut; for (k = 0; k < 3; k++) r[k] = b->R[k * 3] * q[0] + b->R[k * 3 + 1] * q[1] + b->R[k * 3 + 2] * q[2];
            { float a = q[1] / .75f; a = a > 1 ? 1 : a < -1 ? -1 : a; g = b->g[1] + (a > 0 ? (b->g[2] - b->g[1]) * a : (b->g[1] - b->g[0]) * a); if (fabsf(b->g[a > 0 ? 2 : 0] - b->g[1]) > .7f) g = b->g[1]; }
            pen = g - (b->p[1] + r[1]); if (pen < 0) continue; touch++; if (pen > deep) deep = pen; cross(b->w, r, c); for (k = 0; k < 3; k++) u[k] = b->v[k] + c[k]; if (u[1] >= 0) continue;
            { static const float UP[3] = {0, 1, 0}; jn = -(u[1] < -1.4f ? 1.22f : 1) * u[1] / give(b, r, UP); } if (u[1] < -2.2f && !s) somEm("batida", u[1] < -5 ? 60 : 32, b->p[0], b->p[2]);
            { float j[3] = {0, jn, 0}; ut = sqrtf(u[0] * u[0] + u[2] * u[2]); if (ut > 1e-3f) { const float d[3] = {u[0] / ut, 0, u[2] / ut}; float jt = ut / give(b, r, d), mu = i < 6 ? .75f : .42f; /* rubber grips, metal slides */ if (jt > mu * jn) jt = mu * jn; j[0] = -d[0] * jt; j[2] = -d[2] * jt; } hit(b, r, j); }
        }
        if (touch && b->R[5] < .1f) { float a = (b->R[3] >= 0 ? 7 : -7) * h; for (k = 0; k < 3; k++) b->w[k] += b->R[k * 3 + 1] * a; b->still = 0; } /* upside down is not a resting place: it rolls onto a side */
        if (touch) { b->p[1] += deep * .5f; for (k = 0; k < 3; k++) b->w[k] *= 1 - 2.2f * h; b->v[0] *= 1 - .6f * h; b->v[2] *= 1 - .6f * h; }
        { float e = 0; for (k = 0; k < 3; k++) e += b->v[k] * b->v[k] + .3f * b->w[k] * b->w[k]; if (e < .12f && touch) b->still += h; else b->still = 0; }
    }
    if (b->still > .4f || b->t > 12) { b->rest = 1; memset(b->v, 0, sizeof b->v); memset(b->w, 0, sizeof b->w); }
    return !b->rest;
}
void bikeMatrix(const BikeBody *b, float *L, float solo) { int k; for (k = 0; k < 3; k++) { L[k * 4] = b->R[k * 3]; L[k * 4 + 1] = b->R[k * 3 + 1]; L[k * 4 + 2] = b->R[k * 3 + 2]; L[k * 4 + 3] = b->p[k] - b->R[k * 3 + 2] * (COM_H + solo); } }
void bikePose(const BikeBody *b, float *x, float *y, float *z, float *r, float *roll) { *x = b->p[0]; *z = b->p[2]; *y = b->g[1] > -1e8f && b->p[1] - b->g[1] < 1.2f ? b->g[1] : b->p[1] - .3f; if (b->R[1] * b->R[1] + b->R[7] * b->R[7] > .05f) *r = atan2f(b->R[1], b->R[7]); { float a = b->R[3]; a = a > 1 ? 1 : a < -1 ? -1 : a; *roll = asinf(a); } }

/* r85: rigid body for a motorcycle that is down: two wheels, handlebar, pegs, seat and tail against the ground, with friction and spin */
#ifndef BIKE_BODY_H
#define BIKE_BODY_H
typedef struct { int on, rest; float p[3], R[9], v[3], w[3], g[3], t, still; } BikeBody; /* R: columns right, front, up of the bike; p: centre of mass */
/* n: direction the bike is pushed to; force: size of the hit in m/s; pitch: extra forward somersault (rad/s) */
void bikeStart(BikeBody *b, float x, float y, float z, float r, float roll, const float *v, const float *n, float force, float pitch);
void bikePush(BikeBody *b, const float *dv, float ry); /* another hit while it is already down */
int bikeStep(BikeBody *b, float dt); /* 1 while it still moves */
void bikeMatrix(const BikeBody *b, float *L, float solo);
void bikePose(const BikeBody *b, float *x, float *y, float *z, float *r, float *roll);
#endif

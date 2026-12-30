#include "engine.h"
float cx, cy, cz, yaw, pit;
void cameraMove(float lx, float ly, float rx, float ry, u16 t) {
    yaw -= rx * .04f; pit -= ry * .03f; if (pit > 1.4f) pit = 1.4f; if (pit < -1.4f) pit = -1.4f; float v = t & PAD_R2 ? 1.6f : .5f, a = -ly * v, l = lx * v; cx += sinf(yaw) * cosf(pit) * a - cosf(yaw) * l; cy += sinf(pit) * a + (t & PAD_R1 ? v : 0) - (t & PAD_L1 ? v : 0); cz += cosf(yaw) * cosf(pit) * a + sinf(yaw) * l; 
}

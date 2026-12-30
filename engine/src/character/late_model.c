/* Bodies that stay in memory only while the place needs them (r88): the staff of the rooms, the gangs of the districts, the club of the bikers.
   Before, every one of them was read at the start and stayed until the end. lateStep() reads a little each frame; lateNow() reads at once, behind a loading screen. */
#include "model.h"
u32 arqTamanho(const char *); int mapaAbre(u32), ioAnda(void);
static Late *seen[24]; static int nseen; int lateState(char *o) { int i, w = sprintf(o, " ready:"); for (i = 0; i < nseen; i++) if (seen[i]->est) w += sprintf(o + w, " %s(%d)", seen[i]->file, seen[i]->est); return w; }
int lateStep(Late *l) {
    if (!l->has && !l->est) { int k; for (k = 0; k < nseen && seen[k] != l; k++); if (k == nseen && nseen < 24) seen[nseen++] = l; }
    int i, r, was = modeloIdFixo; if (l->est == 2) return 1; if (l->est == 3) return 0;
    if (!l->est) { u32 z; l->size = arqTamanho(l->file); if (!l->size) { l->est = 3; return 0; } z = (l->size + 2111) & ~63; if (!(l->b = memalign(64, z)) && mapaAbre(z)) l->b = memalign(64, z); if (!l->b) return 0; l->est = 1; l->pos = 0; l->pv = 0; }
    if (l->pv == 1) return 0; if (l->pos && l->pv != 2) { free(l->b); l->b = 0; l->est = 0; return 0; }
    if (l->pos < l->size) { u32 n = l->size - l->pos; if (n > 32768) n = 32768; if (pedePedaco(l->file, l->pos, n, l->b + l->pos, &l->pv)) l->pos += n; return 0; }
    r = animWant(l->anim); if (r < 0) { free(l->b); l->b = 0; l->est = 3; } if (r <= 0) return 0;
    { void *x = memalign(64, 96 * 1024); if (!x && !mapaAbre(96 * 1024)) return 0; free(x); } /* what the body unpacks to has to fit before it starts */
    if (!l->has) { l->ids = texNovo(); for (i = 1; i < (int)((u32 *)l->b)[3] && i < 8; i++) texNovo(); l->has = 1; }
    modeloIdFixo = l->ids; r = modeloLeMem(l->m, l->b, l->anim); modeloIdFixo = was; l->b = 0; if (!r || !l->m->ncl) { memset(l->m, 0, sizeof *l->m); l->est = 3; return 0; } l->m->semVerso = 1; l->est = 2; return 1;
}
int lateNow(Late *l) { u32 t0 = ciclos(); while (!lateStep(l) && l->est != 3 && ciclos() - t0 < 294912000u * 6) ioAnda(); return l->est == 2; }
void lateDrop(Late *l) { int i; if (l->est == 1) { u32 t0 = ciclos(); while (l->pv == 1 && ciclos() - t0 < 294912000u * 5) ioAnda(); free(l->b); l->b = 0; l->est = 0; } if (l->est != 2) return; espera(); for (i = 0; i < (int)l->m->ntx; i++) texSolta(l->m->tex0 + i); modeloSolta(l->m); l->est = 0; }

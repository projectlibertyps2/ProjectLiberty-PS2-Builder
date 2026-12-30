/* Measuring tool, only in the build with -DMEMWHO and the linker's --wrap (malloc, memalign, calloc, realloc, free): who holds the memory.
   Each live block is kept with the address of the code that asked for it; memoryWho() writes the sum by caller, largest first. */
#include "engine.h"
#ifdef MEMWHO
#include <kernel.h>
#include <malloc.h>
#define NH 8192
static struct { u32 p, n, by; } H[NH]; static u32 lost;
void *__real_malloc(size_t), *__real_memalign(size_t, size_t), *__real_calloc(size_t, size_t), *__real_realloc(void *, size_t); void __real_free(void *);
static void *keep(void *p, void *by) { u32 i, k; int d; if (!p) return p; d = DIntr(); i = ((u32)p >> 4) * 2654435761u >> 19; for (k = 0; k < NH; k++, i = (i + 1) & (NH - 1)) if (H[i].p < 2) { H[i].p = (u32)p; H[i].n = malloc_usable_size(p); H[i].by = (u32)by; break; } if (k == NH) lost++; if (d) EIntr(); return p; }
static void drop(void *p) { u32 i, k; int d; if (!p) return; d = DIntr(); i = ((u32)p >> 4) * 2654435761u >> 19; for (k = 0; k < NH && H[i].p; k++, i = (i + 1) & (NH - 1)) if (H[i].p == (u32)p) { H[i].p = 1; break; } if (d) EIntr(); }
void *__wrap_malloc(size_t n) { return keep(__real_malloc(n), __builtin_return_address(0)); }
void *__wrap_memalign(size_t a, size_t n) { return keep(__real_memalign(a, n), __builtin_return_address(0)); }
void *__wrap_calloc(size_t a, size_t n) { return keep(__real_calloc(a, n), __builtin_return_address(0)); }
void *__wrap_realloc(void *p, size_t n) { void *q = __real_realloc(p, n); if (q || !n) drop(p); return keep(q, __builtin_return_address(0)); }
void __wrap_free(void *p) { drop(p); __real_free(p); }
int memoryWho(char *o) {
    static struct { u32 by, n, c; } T[160]; int i, j, nt = 0, w = 0; for (i = 0; i < NH; i++) if (H[i].p > 1) { for (j = 0; j < nt && T[j].by != H[i].by; j++); if (j == nt) { if (nt == 160) continue; T[nt].by = H[i].by; T[nt].n = T[nt].c = 0; nt++; } T[j].n += H[i].n; T[j].c++; }
    w = sprintf(o, "WHO lost %u:", (unsigned)lost); for (i = 0; i < 40; i++) { int m = -1; for (j = 0; j < nt; j++) if (T[j].n && (m < 0 || T[j].n > T[m].n)) m = j; if (m < 0) break; w += sprintf(o + w, " %x=%u*%u", (unsigned)T[m].by, (unsigned)T[m].n >> 10, (unsigned)T[m].c); T[m].n = 0; }
    { int movesWho(char *), filesWho(char *); w += sprintf(o + w, "\n"); w += movesWho(o + w); return w + filesWho(o + w); } }
int memoryLive(void *p) { int i; for (i = 0; i < NH; i++) if (H[i].p == (u32)p) return 1; return 0; }
#else
int memoryWho(char *o) { o[0] = 0; return 0; }
#endif

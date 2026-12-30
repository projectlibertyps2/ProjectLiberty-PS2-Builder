/* amostrador da EE (so em build.ps1 -Def AMOSTRA, nunca no jogo): a cada 0,1 ms um temporizador anota em que instrucao a EE esta.
   No fim do quadro as amostras vao para duas contagens: todos os quadros e so os que passaram de 34 ms. Saida em host:amostra.bin, lida por engine/tools/sampler.py */
#include "engine.h"
#ifdef AMOSTRA
#include <kernel.h>
void grava(const char *, const char *);
#define PASSO 5 /* 32 bytes por casa */
extern char _ftext[], _etext[]; static u16 *hT, *hL; static u32 nCasa, nT, nL, qT, qL; static volatile int nq; static u32 pcs[2048];
/* o nucleo troca o EPC antes de chamar o tratador e guarda o do jogo na memoria dele: a casa certa e achada no comeco, com a EE presa num laco conhecido */
static u32 *onde, l0, l1; static volatile int fase; static u32 cand[64]; static int ncand, nesc; static u32 ant_[64], muda_[64], fora_[64]; /* entre as que servem fica a que mais muda durante 400 tiques de jogo */
static int tique(int c) { u32 *a; int i, j; if (fase == 1) { for (ncand = 0, a = (u32 *)0x80000000; a < (u32 *)0x80040000 && ncand < 64; a++) if (*a >= l0 && *a < l1) cand[ncand++] = (u32)a; fase = 2; }
    else if (fase >= 2 && fase < 12) { for (i = j = 0; i < ncand; i++) { u32 v = *(u32 *)cand[i]; if (v >= l0 && v < l1) cand[j++] = cand[i]; } ncand = j; fase++; } else if (onde == (u32 *)1) { for (i = 0; i < ncand; i++) { u32 v = *(u32 *)cand[i]; if (v != ant_[i]) muda_[i]++; ant_[i] = v; if (v < (u32)_ftext || v >= (u32)_etext) fora_[i]++; } nesc++; } else if (onde && nq < 2048) pcs[nq++] = *onde; *(volatile u32 *)0x10000810 = 0x1 | 0x40 | 0x80 | 0x100 | 0x400; (void)c; asm volatile("sync"); ExitHandler(); return 0; }
static void __attribute__((noinline)) laco(void) { asm volatile("1: la $8, 1b\n la $9, 2f\n sw $8, %0\n sw $9, %1\n 3: lw $8, %2\n nop\n nop\n nop\n nop\n slti $8, $8, 12\n bne $8, $0, 3b\n nop\n 2: nop" : "=m"(l0), "=m"(l1) : "m"(fase) : "$8", "$9"); }
void amostraInicia(void) { nCasa = ((u32)_etext - (u32)_ftext) >> PASSO; hT = calloc(nCasa, 2); hL = calloc(nCasa, 2); if (!hT || !hL) return; *(volatile u32 *)0x10000810 = 0; *(volatile u32 *)0x10000800 = 0; *(volatile u32 *)0x10000820 = 1933;
    AddIntcHandler(10, tique, 0); EnableIntc(10); *(volatile u32 *)0x10000810 = 0x1 | 0x40 | 0x80 | 0x100 | 0x400; }
void amostraQuadro(float ms) { int i, n; if (!hT) return; if (onde == (u32 *)1) { int m = 0; if (nesc < 400) return; for (i = 1; i < ncand; i++) if (muda_[i] > muda_[m] + 0 && fora_[i] <= fora_[m] + 40) m = i; { char s[900]; int o = 0; for (i = 0; i < ncand && o < 800; i++) o += sprintf(s + o, "%x muda %u fora %u%s\n", (unsigned)cand[i], (unsigned)muda_[i], (unsigned)fora_[i], i == m ? " *" : ""); s[o] = 0; grava("host:onde.txt", s); } onde = (u32 *)cand[m]; nq = 0; return; }
    if (!onde) { char s[400]; int o = 0; fase = 1; laco(); for (i = 0; i < ncand; i++) o += sprintf(s + o, "%x ", (unsigned)cand[i]); s[o] = 0; grava("host:onde.txt", s); onde = (u32 *)1; nq = 0; return; } DisableIntc(10); n = nq; if (ms < 200) { for (i = 0; i < n; i++) { u32 k = (pcs[i] - (u32)_ftext) >> PASSO; if (k >= nCasa) continue; if (hT[k] < 65535) hT[k]++; if (ms > 34 && hL[k] < 65535) hL[k]++; } nT += n; qT++; if (ms > 34) { nL += n; qL++; } } nq = 0; EnableIntc(10); }
void amostraGrava(void) { u32 c[8] = {(u32)_ftext, nCasa, nT, nL, qT, qL, PASSO, 0}; int f; if (!hT) return; DisableIntc(10); f = open("host:amostra.bin", O_WRONLY | O_CREAT | O_TRUNC, 0666); if (f < 0) return; write(f, c, 32); write(f, hT, nCasa * 2); write(f, hL, nCasa * 2); close(f); hT = 0; }
#endif

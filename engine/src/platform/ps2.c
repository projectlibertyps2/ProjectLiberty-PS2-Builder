#include "engine.h"
u64 bufs[2][BUFQ * 2] __attribute__((aligned(64))); int bi; u64 *p, *fimb;
// ---- envio ao GS
u64 *bloco = 0; static int emVoo = 0;
/* VIF1: com as tags da DMA indo junto (TTE), o aparelho acusa "DMAtag mismatch" (STAT bit 12) e congela no meio de um quadro bom.
   O emulador nao imita isso; visto na foto do diagnostico num PS2 real (VIF1_STAT 0a001083). Por isso os dois erros ficam mascarados. */
#define VIF1_STAT (*(volatile u32 *)0x10003C00)
#define VIF1_FBRST (*(volatile u32 *)0x10003C10)
#define VIF1_ERR (*(volatile u32 *)0x10003C20)
#define D1_CHCR (*(volatile u32 *)0x10009000)
int vifParadas, vifReinicios; void vuCodigo(void);
void vifMascara(void) { VIF1_ERR = 6; }
static int vifOcupado(void) { return (D1_CHCR & 0x100) || (VIF1_STAT & 0x1F00000F); }
/* ultimo recurso: abandona o quadro preso, reinicia VIF1, GIF e VU1, e o jogo segue */
static void vifReinicia(void) {
    static int dentro; volatile int k; if (dentro) return; dentro = 1; vifReinicios++;
    *(volatile u32 *)0x1000F590 = *(volatile u32 *)0x1000F520 | 0x10000; D1_CHCR = D1_CHCR & ~0x100u; *(volatile u32 *)0x1000F590 = *(volatile u32 *)0x1000F520 & ~0x10000u; /* para a DMA com ela suspensa */
    VIF1_FBRST = 1; *(volatile u32 *)0x10003000 = 1; for (k = 0; k < 2000; k++); asm volatile("sync.l\n sync.p"); { u32 v; asm volatile("cfc2 %0, $28" : "=r"(v)); v |= 0x200; asm volatile("ctc2 %0, $28\n sync.p" : : "r"(v)); } /* FBRST: reinicia a VU1 */
    for (k = 0; k < 2000; k++); vifMascara(); emVoo = 0; { u64 *p0 = p, *f0 = fimb; int b0 = bi; u64 *bl = bloco; bloco = 0; bi ^= 1; p = bufs[bi]; fimb = p + BUFQ * 2 - 128; vuCodigo(); bi = b0; p = p0; fimb = f0; bloco = bl; } dentro = 0;
}
void espera(void) {
    if (!emVoo) return;
    u32 t_ = ciclos(), seg = 0, t1 = t_; const char *e_ = etapaNome; etapa("waiting for the GS/VU1");
    while (vifOcupado()) { ioQuadro(); streamOcioso(); /* enquanto espera o GS, o disco nao fica parado */
        if (VIF1_STAT & 0x3000) { vifParadas++; vifMascara(); VIF1_FBRST = 8; } /* cancela a parada e continua de onde estava */
        if (ciclos() - t1 > 294912000u / 2) { t1 = ciclos(); if (++seg >= 4) { vifReinicia(); break; } }
    }
    etapa(e_); emVoo = 0; perf[14] += ciclos() - t_;
}
void abreGS(void) { if (!bloco) { bloco = p; p += 2; } }
void fechaGS(void) { if (!bloco) return; int q = (p - bloco) / 2 - 1; if (!q) p = bloco; else { bloco[0] = DMAT(q, 1, 0); bloco[1] = 0x11000000ull | ((0x50000000ull | q) << 32); } bloco = 0; }
void manda(void) { fechaGS(); if (p == bufs[bi]) return; *p++ = DMAT(0, 7, 0); *p++ = 0x11000000ull; espera(); FlushCache(0); dma_channel_send_chain(DMA_CHANNEL_VIF1, bufs[bi], 0, DMA_FLAG_TRANSFERTAG, 0); emVoo = 1; bi ^= 1; p = bufs[bi]; fimb = p + BUFQ * 2 - 128; }
void sobe(int blk, int bw, int psm, int w, int h, const void *d, int bytes) {
    int q = bytes >> 4; cabe(q + 8); ad(4); REG(0x50, ((u64)blk << 32) | ((u64)bw << 48) | ((u64)psm << 56)); REG(0x51, 0); REG(0x52, (u64)w | ((u64)h << 32)); REG(0x53, 0);
    *p++ = (u64)q | (1ull << 15) | (2ull << 58); *p++ = 0; memcpy(p, d, bytes); p += q * 2;
}

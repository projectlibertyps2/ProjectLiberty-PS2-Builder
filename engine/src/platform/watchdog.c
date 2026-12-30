/* vigia: uma thread de prioridade alta acompanha o pulso do jogo. Parado por 12 s (ou com uma excecao da CPU), mostra na tela em que etapa foi. */
#include "engine.h"
#include <debug.h>
#include <ee_debug.h>
volatile u32 pulso; const char *volatile etapaNome = "boot"; int quedas;
static int sema; static u8 pilha[8192] __attribute__((aligned(16))); extern void *_gp;
static volatile int excecao; static volatile u32 exCausa, exPc, exEnd, exRa;
void grava(const char *nome, const char *texto_); static volatile u32 ondeV[8]; static volatile int nV; /* por onde o jogo andava nas ultimas interrupcoes */
static int noVblank(int c) { u32 e_; asm volatile("mfc0 %0, $14" : "=r"(e_)); ondeV[nV++ & 7] = e_; (void)c; { extern void ioAcorda(void); ioAcorda(); } iSignalSema(sema); ExitHandler(); return 0; }
extern int vifParadas, vifReinicios;
static void vigia(void *a);
static void relatorio(const char *titulo) {
    u32 L_[8]; int k_; for (k_ = 0; k_ < 8; k_++) L_[k_] = ondeV[k_];
    u32 vpu; asm volatile("cfc2 %0, $29" : "=r"(vpu));
    init_scr(); scr_setXY(2, 3);
    scr_printf("  LIBERTY CITY PS2 - DIAGNOSTIC\n\n  %s\n\n", titulo);
    scr_printf("  stage      : %s\n  last file  : %s\n  read       : %u KB   disk errors: %d\n", etapaNome, lendoNome, (unsigned)(bytesLidos >> 10), errosDisco);
    { extern const char *ps2Trecho; extern int ps2N, ps2Total; if (ps2Trecho) scr_printf("  PS2 TEST   : stopped in part %d of %d, %s\n", ps2N, ps2Total, ps2Trecho); }
    scr_printf("  cd sync    : %d   cd error: %d\n", doDisco ? sceCdSync(1) : -1, doDisco ? sceCdGetError() : -1);
    scr_printf("  VIF1 stat  : %08x  chcr: %08x  tadr: %08x\n", (unsigned)*(volatile u32 *)0x10003C00, (unsigned)*(volatile u32 *)0x10009000, (unsigned)*(volatile u32 *)0x10009030);
    scr_printf("  GIF stat   : %08x  GS csr: %08x\n  VIF stalls : %d   restarts: %d   VIF err: %x   VU1 busy: %x\n", (unsigned)*(volatile u32 *)0x10003020, (unsigned)*(volatile u32 *)0x12001000, vifParadas, vifReinicios, (unsigned)*(volatile u32 *)0x10003C20, (unsigned)(vpu >> 8));
    scr_printf("  code at    :"); for (k_ = 0; k_ < 8; k_++) scr_printf(" %06x%s", (unsigned)L_[k_], k_ == 3 ? "\n              " : ""); scr_printf("\n");
    { extern volatile int marcaEE, marcaSom; ee_thread_status_t st; scr_printf("  waits      : %d %d", marcaEE, marcaSom); char t_[420]; int o_ = sprintf(t_, "marca %d som %d ", marcaEE, marcaSom); for (k_ = 1; k_ < 9; k_++) if (ReferThreadStatus(k_, &st) >= 0) { scr_printf(" %d:%x/%d/%d", k_, st.status, (int)st.waitType, (int)st.waitId); o_ += sprintf(t_ + o_, "t%d:%x/%d/%d ", k_, st.status, (int)st.waitType, (int)st.waitId); } scr_printf("\n"); if (!doDisco) grava("host:parou2.txt", t_); }
    { /* onde a thread do jogo parou: registro dela na tabela do kernel, e os enderecos de retorno na pilha */
        u32 pc_ = 0, sp_ = 0, v_[40]; int n_ = 0; char t_[500]; int o_, eu_ = GetThreadId(); extern int _ftext, _etext; DI(); ee_kmode_enter(); { volatile u32 *c = (volatile u32 *)0x80010000; for (; c < (volatile u32 *)0x80040000; c++) if (c[0] == (u32)vigia && c[3] == (u32)pilha) { c -= 12 + 19 * (eu_ - 1); pc_ = c[3]; sp_ = c[4]; break; } } ee_kmode_exit(); EI();
        if (sp_ > 0x100000 && sp_ < 0x2000000) { u32 *q = (u32 *)(sp_ & ~3), *fim_ = (u32 *)0x2000000; for (k_ = 0; k_ < 3000 && q + k_ < fim_ && n_ < 24; k_++) if (q[k_] > (u32)&_ftext && q[k_] < (u32)&_etext && !(q[k_] & 3)) v_[n_++] = q[k_]; }
        scr_printf("  pc         : %06x sp %07x\n  stack      :", (unsigned)pc_, (unsigned)sp_); for (k_ = 0; k_ < n_ && k_ < 12; k_++) scr_printf(" %06x%s", (unsigned)v_[k_], k_ == 5 ? "\n              " : ""); scr_printf("\n");
        o_ = sprintf(t_, "pc %x sp %x pilha", (unsigned)pc_, (unsigned)sp_); for (k_ = 0; k_ < n_; k_++) o_ += sprintf(t_ + o_, " %x", (unsigned)v_[k_]); if (!doDisco) grava("host:parou2.txt", t_);
    }
    { char t_[160]; sprintf(t_, "%s | %x %x %x %x %x %x %x %x | %s", titulo, (unsigned)L_[0], (unsigned)L_[1], (unsigned)L_[2], (unsigned)L_[3], (unsigned)L_[4], (unsigned)L_[5], (unsigned)L_[6], (unsigned)L_[7], etapaNome); if (!doDisco) grava("host:parou.txt", t_); }
    if (excecao) scr_printf("  exception  : %u  epc: %08x  addr: %08x  ra: %08x\n", (unsigned)exCausa, (unsigned)exPc, (unsigned)exEnd, (unsigned)exRa);
    scr_printf("\n  Take a photo of this screen, please.\n");
}
static void vigia(void *a) {
    u32 ant = 0; int parado = 0; (void)a;
    for (;;) {
        WaitSema(sema);
        if (excecao == 1) { excecao = 2; relatorio("THE CPU STOPPED"); }
        if (pulso != ant) { ant = pulso; parado = 0; } else if (++parado == 720 || (parado > 720 && parado % 300 == 0)) relatorio("THE GAME STOPPED FOR 12 SECONDS");
    }
}
static void dorme(void) { for (;;) SleepThread(); }
static int pegou(EE_RegFrame *f) { exCausa = (f->cause >> 2) & 31; exPc = f->epc; exEnd = f->badvaddr; exRa = (u32)f->ra[0]; excecao = 1; f->epc = (u32)dorme; return 0; }
void vigiaInicia(void) {
    ee_sema_t s = {0}; ee_thread_t t = {0}; int c; static const u8 CAUSAS[] = {1, 2, 3, 4, 5, 6, 7, 10, 11, 12, 13};
    s.max_count = 1; sema = CreateSema(&s); t.func = (void *)vigia; t.stack = pilha; t.stack_size = sizeof pilha; t.gp_reg = &_gp; t.initial_priority = 8; StartThread(CreateThread(&t), 0);
    AddIntcHandler(INTC_VBLANK_E, noVblank, 0); EnableIntc(INTC_VBLANK_E);
    if (ee_dbg_install(1) == 0) for (c = 0; c < (int)sizeof CAUSAS; c++) ee_dbg_set_level1_handler(CAUSAS[c], pegou);
}

/* taxi, celular e passeios com Roman e Little Jacob */
#include "../character/model.h"
#include "stats.h"
extern int vida, dinheiro, minutos; int veiculoMontado(void);
int levaPara(float x, float z);
int carrosPerto(float x, float z); void carroChama(void); void carroSolta(int i);
typedef struct { const char *nome; float x, z; int sala; } Lugar; /* sala: para em frente a porta dela */
static const Lugar L[] = {{"Roman's place", 1045, 1075, 3}, {"Little Jacob", 1480, 444, -1}, {"Burger Shot", -243, -635, 0}, {"Cluckin' Bell", 30, 514, 1}, {"Comedy club", -179, 392, -1}, {"Hospital", 1350, 378, 6}, {"TW@ internet", -166, -817, 7}, {"Superstar Cafe", 178, -405, 5}, {"Airport", 2318, 124, -1}, {"Alderney", -790, -724, -1}, {"Algonquin", -48, 112, -1}, {"Brucie", 1024, 689, -1}, {"Michelle", 1085, 765, -1}};
#define NL ((int)(sizeof L / sizeof *L))
#define NAMIGO 4
static const float BURGER[][2] = {{-243, -635}, {1285, -1032}, {617, -950}, {1754, 364}, {-856, -1037}, {-468, 427}, {12, 272}}; /* portas de verdade */
static float fade; static char msg[96]; static float tmsg;
static void diz(const char *s) { strcpy(msg, s); tmsg = 4; }
/* texto depois de um \t vai alinhado a direita */
static void menu(int x_, int y, const char *titulo, const char **it, int n, int sel) {
    float e = LARG / 512.0f, w = 238 * e, x = LARG - 262 * e; int i; char s[64], *d; (void)x_;
    retangulo(x, y, w, 38 + n * 22, 10, 14, 20, 0x70); retangulo(x, y + 27, w, 1, 90, 130, 140, 0x80); escreve(x + 10 * e, y + 6, .95f * e, 0x80a0a060, titulo);
    for (i = 0; i < n; i++) {
        if (i == sel) { retangulo(x + 3 * e, y + 31 + i * 22, w - 6 * e, 22, 24, 92, 96, 0x80); retangulo(x + 3 * e, y + 31 + i * 22, 3 * e, 22, 240, 190, 60, 0x80); }
        strncpy(s, it[i], 63); s[63] = 0; if ((d = strchr(s, 9))) { *d++ = 0; escreve(x + w - (larguraTexto(d) * .9f + 10) * e, y + 34 + i * 22, .9f * e, 0x80609860, d); }
        escreve(x + 14 * e, y + 34 + i * 22, .9f * e, i == sel ? 0x80808080 : 0x80686868, s);
    }
}
/* taxi */
enum { T_NADA, T_ESCOLHE, T_VIAGEM, T_ENTRA }; /* entra: anda ate a porta de tras e a tela escurece */
static float escuro_; float taxiEscuro(void) { return escuro_; }
static int tx, carroT = -1, destino; static float tT;
static int marcaX(float *x, float *z); /* o X marcado no mapa (mais abaixo) */
static int nDest(void) { float a, b; return NL + marcaX(&a, &b); } /* o ultimo destino e o X do mapa, quando houver */
static int preco(int d) { float mx_, mz_, dx, dz; if (d >= NL && marcaX(&mx_, &mz_)) { dx = mx_ - px; dz = mz_ - pz; return 8 + (int)(sqrtf(dx * dx + dz * dz) * .04f); } dx = L[d].x - px; dz = L[d].z - pz; return 8 + (int)(sqrtf(dx * dx + dz * dz) * .04f); }
int taxiBotao(float dt, u16 t) {
    static float seg; static int alvo = -1;
    if (t & PAD_TRIANGLE) {
        if (alvo < 0 && seg == 0) { int i = carrosPerto(px, pz); if (i < 0 || (carroTipo(i) != 1 && carroTipo(i) != 32)) return 0; alvo = i; float a, b, c, d; carroPorta(i, &a, &b, &c, &d); }
        if (alvo < 0) return 0;
        seg += dt;
        if (seg > .6f) { tx = T_ESCOLHE; carroT = alvo; destino = 0; alvo = -1; seg = 0; }
        return 1;
    }
    if (alvo >= 0) { alvo = -1; seg = 0; return 2; }
    return 0;
}
static float tPorta; extern int carroSegura; int carroContorna(int i, int lado, float *x, float *y, float *z, float *r, float v, float dt, int *parado); void carroAbre2(int i, int aberta), carroEntrada2(int i, float *x, float *z, float *y, float *r, float *alto); void nikoCaminha(int modo, float dt); float nikoCaronaDur(void);
void carroTras(int i, int liga); static int taxiAnda(float dt, u16 novo) {
    float x, z, vx, vz;
    if (tx == T_NADA) return 0;
    carroEstado(carroT, &x, &z, &vx, &vz);
    if (x > 9e5f) { tx = T_NADA; return 0; }
    if (tx == T_ESCOLHE) {
        if (destino >= nDest()) destino = 0;
        if (novo & PAD_DOWN) destino = (destino + 1) % nDest();
        if (novo & PAD_UP) destino = (destino + nDest() - 1) % nDest();
        if (novo & PAD_CIRCLE) { carroSolta(carroT); tx = T_NADA; }
        if (novo & PAD_CROSS) {
            if (dinheiro < preco(destino)) diz("Not enough money for the fare");
            else { tx = T_ENTRA; tT = 0; tPorta = 0; carroSegura = carroT; carroTras(carroT, 1); }
        }
    } else if (tx == T_ENTRA) {
        int par_ = 0; tT += dt; /* anda ate a porta do carona, abre, senta com o clipe do jogo, e so entao a tela escurece */
        if (tPorta <= 0) { if (tT > 9 || carroContorna(carroT, -1, &px, &py, &pz, &rumo, 2.0f, dt, &par_)) { tPorta = .001f; tT = 0; carroAbre2(carroT, 1); som("porta", 80); } else nikoCaminha(par_ ? 0 : 1, dt); }
        if (tPorta > 0) { float x_, z_, y_, r_, al, u, a, dur = nikoCaronaDur(), t_; tPorta += dt; t_ = tPorta - .35f; u = t_ / dur; u = u < 0 ? 0 : u > 1 ? 1 : u; carroEntrada2(carroT, &x_, &z_, &y_, &r_, &al); a = atan2f(sinf(r_ - rumo), cosf(r_ - rumo)); rumo += a * (1 - expf(-12 * dt)); px += (x_ - px) * (1 - expf(-14 * dt)); pz += (z_ - pz) * (1 - expf(-14 * dt)); y_ = chao(px, pz, y_ + 1) > -1e8f ? chao(px, pz, y_ + 1) : y_; py = y_ + al * u * u * (3 - 2 * u); nikoCaminha(2, t_ < 0 ? 0 : dt); if (u >= .92f) carroAbre2(carroT, 0);
          escuro_ = (t_ - dur * .75f) / .5f; if (escuro_ < 0) escuro_ = 0; if (escuro_ >= 1) { escuro_ = 1; statAdd(ST_TAXIS, 1); tx = T_VIAGEM; tT = 0; carroAbre2(carroT, 0); carroSegura = -1; som("porta", 70); carroSolta(carroT); } }
    } else {
        tT += dt; if (escuro_ > 0 && tT < 6) { escuro_ -= dt * 2; if (escuro_ < 0) escuro_ = 0; }
        if ((novo & PAD_CROSS) && tT > .5f && tT < 7) tT = 7;
        if (tT >= 7 && escuro_ < 1) { escuro_ += dt * 2.5f; tT = 7; if (escuro_ > 1) escuro_ = 1; return 1; }
        if (tT >= 7 && destino >= NL) { float mx_, mz_; escuro_ = 0; telaPisca(); dinheiro -= preco(destino); if (marcaX(&mx_, &mz_)) levaPara(mx_, mz_); minutos = (minutos + 25) % 1440; tx = T_NADA; diz("Your marker"); return 1; } /* deixa na rua mais perto do X */
        if (tT >= 7) { void portaVai(int); int portaDe(int, float, float), pt_ = L[destino].sala >= 0 ? portaDe(L[destino].sala, L[destino].x, L[destino].z) : -1; escuro_ = 0; telaPisca(); dinheiro -= preco(destino); if (pt_ >= 0) portaVai(pt_); else levaPara(L[destino].x, L[destino].z); minutos = (minutos + 25) % 1440; tx = T_NADA; diz(L[destino].nome); return 1; }
        float s = sinf(yaw), c = cosf(yaw); px = x; pz = z; cx = x - s * 6.5f; cz = z - c * 6.5f; cy = py + 2.6f; pit = -.25f;
        if (vx * vx + vz * vz > 4) { float a = atan2f(vx, vz) - yaw; yaw += atan2f(sinf(a), cosf(a)) * 2 * dt; }
    }
    return 1;
}
/* amigos */
typedef struct { const char *nome, *dat, *an; int lugar, ok, achou, segue; float x, y, z, r; Modelo m; Pose p; int idle, walk, run; } Amigo;
static Amigo A[NAMIGO] = {{"Roman", "ROMAN.DAT", "ROMANA.DAT", 0}, {"Little Jacob", "JACOB.DAT", "JACOBA.DAT", 1}, {"Brucie", "BRUCIE.DAT", "ROMANA.DAT", 11}, {"Michelle", "MICHELLE.DAT", "MICHELLA.DAT", 12}};
static int programa; static float alvoX, alvoZ; static Assado cgA;
static int amIds = -1, amQual = -1, amEst, amQuer = -1, amTraz; static u8 *amB; static u32 amPos, amTam; static volatile int amPv; /* Brucie e Michelle (r73): so um dos dois na memoria, lido em pedacos quando o jogador se aproxima ou sai com ele */
static void amigoClipes(Amigo *a) { a->ok = 1; a->m.semVerso = 1; a->p.sobre = -1; a->p.mistura = 1; a->p.clipe = -1; a->idle = modeloClipe(&a->m, "idle"); a->walk = modeloClipe(&a->m, "walk"); a->run = modeloClipe(&a->m, "run"); }
static int conversa = -1, sel, programa; static float alvoX, alvoZ;
void amigoChama(int q) { amQuer = q; amTraz = 1; } void amigoPrograma(int q, float x, float z) { programa = q; alvoX = x; alvoZ = z; }
void amigoLugar(int q, float *p) { p[0] = A[q].x; p[1] = A[q].y; p[2] = A[q].z; } /* teste */
static void amigoJa(int q); void amigoTeste(int liga) { if (liga) amigoJa(liga == 2); if (liga == 2) { A[1].segue = A[1].ok; A[1].x = px + 2; A[1].z = pz + 1; A[1].y = py; programa = 0; alvoX = alvoZ = 9999; return; } A[0].segue = liga && A[0].ok; A[0].x = px + 2; A[0].z = pz + 1; A[0].y = py; programa = 0; alvoX = alvoZ = 9999; } /* teste */
int amigoSeguindo(void) { int i; for (i = 0; i < NAMIGO; i++) if (A[i].segue) return i + 1; return 0; }
int amigoTour(void) { return amigoSeguindo() == 3 && programa == 2; } /* o Brucie vai junto no helicoptero, e paga */
void vidaInicia(void) {
    int i; { void trajetoInicia(void); trajetoInicia(); }
    amIds = texNovo(); for (i = 1; i < 8; i++) texNovo();
}
/* o amigo que anda junto entra pela porta do carona, viaja sentado e desce com o Niko: 1 indo ate a porta, 2 entrando, 3 sentado, 4 descendo */
int persNoCarro(int *c), carroInteiro(int i), carroContorna(int i, int lado, float *x, float *y, float *z, float *r, float v, float dt, int *parado); float carroFunda(int i); void carroAbre2(int i, int a), carroEntrada2(int i, float *x, float *z, float *y, float *r, float *alto), carroBanco2(int i, float *x, float *y, float *z), trajetoAnda(float dt, int quem);
static int cgE, cgC; static float cgT; static Assado cgA;
int caronaEstado(int *c) { *c = cgC; return cgE; }
static int friendStays; /* in a mission the friend waits in the car */
static int caronaAnda(Amigo *a, float dt) {
    int c, n = persNoCarro(&c), indo = n == 5 || n == 1 || n == 2, par, ce = modeloClipe(&a->m, "carona_entra"), cs = modeloClipe(&a->m, "carona_sai"); float x, z, y, r, al, u, s, k, dur, g; if (ce < 0 || cs < 0) return 0; cgT += dt;
    if (cgE && !carroInteiro(cgC)) { cgE = 0; assaSolta(&cgA); return 0; }
    if (!cgE) { if (!indo) return 0; cgE = 1; cgC = c; cgT = 0; a->p.tMist = .2f; }
    if (cgE < 3 && (!indo || c != cgC)) { if (cgE == 2) { carroAbre2(cgC, 0); a->p.clipe = -1; a->p.tMist = .2f; } cgE = 0; return 0; }
    a->p.sobre = -1;
    if (cgE == 1) { float vx, vz, d; carroEstado(cgC, &x, &z, &vx, &vz); d = sqrtf((x - a->x) * (x - a->x) + (z - a->z) * (z - a->z));
        if ((n == 2 && carroVel(cgC) > 3.5f) || cgT > 10 || d > 40) { cgE = 3; return 1; } /* o Niko arrancou: ja esta dentro */
        k = d > 3.2f ? 4.2f : 2; if (carroContorna(cgC, -1, &a->x, &a->y, &a->z, &a->r, k, dt, &par)) { cgE = 2; cgT = -.3f; carroAbre2(cgC, 1); a->p.tMist = .2f; } else poseToca(&a->p, par ? a->idle : k > 3 ? a->run : a->walk, k > 3 || par ? dt : dt * 1.25f, 1, &a->m); return 1; }
    carroEntrada2(cgC, &x, &z, &y, &r, &al);
    if (cgE == 3) { a->x = x; a->z = z; a->y = y; a->r = r; if ((indo && n == 2) || friendStays) return 1; assaSolta(&cgA); if (n == 0 || carroFunda(cgC) != 0) { cgE = 0; return 0; } cgE = 4; cgT = n == 4 ? .15f : -.35f; carroAbre2(cgC, 1); a->p.clipe = -1; }
    dur = a->m.cl[cgE == 2 ? ce : cs].dur; u = cgT / dur; u = u < 0 ? 0 : u > 1 ? 1 : u; s = cgE == 2 ? u : 1 - u; s = s * s * (3 - 2 * s); g = chao(x, z, y + 1); if (g < -1e8f || fabsf(g - y) > .6f) g = y;
    if (cgE == 2 && cgT < 0) { float q = r - a->r; k = 1 - expf(-11 * dt); a->x += (x - a->x) * k; a->z += (z - a->z) * k; a->r += atan2f(sinf(q), cosf(q)) * k; poseToca(&a->p, a->idle, dt, 1, &a->m); return 1; }
    a->x = x; a->z = z; a->r = r; a->y = g + (y + al - g) * s; poseToca(&a->p, cgE == 2 ? ce : cs, cgT <= 0 ? 0 : dt, 0, &a->m); if (u > .74f) carroAbre2(cgC, 0);
    if (u >= 1) { if (cgE == 2) cgE = 3; else { float rx, ry, sn = sinf(r), co = cosf(r); modeloRaiz(&a->m, cs, &rx, &ry); a->x = x + sn * ry - co * rx; a->z = z + co * ry + sn * rx; paredes(&a->x, y, &a->z); g = chao(a->x, a->z, y + 1); a->y = g > -1e8f ? g : y; a->p.clipe = -1; a->p.tMist = .25f; cgE = 0; } }
    return 1;
}
/* sentado no banco do carona: pose assada, como o motorista */
void caronaDesenha(int i) {
    int q = amigoSeguindo(), c; float x, y, z, r; Amigo *a; static Pose p; extern int cercaCam; if (cgE != 3 || i != cgC || !q) return; a = &A[q - 1]; c = modeloClipe(&a->m, "carona"); if (c < 0) return;
    if (assaComeca(&a->m, &cgA, q) || (cgA.base && cgA.prox < cgA.nl)) { memset(&p, 0, sizeof p); p.sobre = -1; p.mistura = 1; p.clipe = c; poseLimpa(&p); modeloPose(&a->m, &p); assaAnda(&a->m, &p, &cgA, 99999); }
    carroBanco2(i, &x, &y, &z); { float al, ex, ez, ey; carroEntrada2(i, &ex, &ez, &ey, &r, &al); }
    if (cgA.base) assaDesenha(&cgA, x, y, z, r, cercaCam); else { memset(&p, 0, sizeof p); p.sobre = -1; p.mistura = 1; p.clipe = c; poseLimpa(&p); modeloPose(&a->m, &p); modeloDesenha(&a->m, &p, x, y, z, r); }
}
static void amigoMemoria(void); static void amigoJa(int q) { u32 t0 = ciclos(); int ioAnda(void); while (!A[q].ok && ciclos() - t0 < 294912000u * 8) { amQuer = q; amigoMemoria(); ioAnda(); } }
void friendSeat(int q, int c) { int i; amigoJa(q); for (i = 0; i < NAMIGO; i++) A[i].segue = 0; if (!A[q].ok) return; A[q].segue = 1; A[q].p.clipe = -1; programa = 2; cgE = 3; cgC = c; cgT = 0; friendStays = 1; assaSolta(&cgA); }
void friendLeave(int q) { friendStays = 0; A[q].segue = A[q].achou = 0; programa = 0; cgE = 0; assaSolta(&cgA); }
int missionActive(void), missionStart(void), missionMarks(Marca *, int); void missionStep(float), missionHud(void);
static void amigoMemoria(void) {
    int i, quer = -1; u32 arqTamanho(const char *); float md = 120 * 120; if (interior && !amigoSeguindo() && amEst != 1) return;
    for (i = 0; i < NAMIGO; i++) { float a = L[A[i].lugar].x - px, b = L[A[i].lugar].z - pz; if (A[i].segue) { quer = i; break; } if (a * a + b * b < md) { md = a * a + b * b; quer = i; } }
    { int storyOn(void); if (storyOn() && amQuer < 0 && !amigoSeguindo()) quer = -1; } if (amQuer >= 0) { quer = amQuer; }
    if (amEst == 1) { if (amPv == 1) return; if (amPos && amPv != 2) { free(amB); amB = 0; amEst = 0; return; }
        if (amPos < amTam) { u32 q = amTam - amPos; if (q > 32768) q = 32768; if (pedePedaco(A[amQual].dat, amPos, q, amB + amPos, &amPv)) amPos += q; return; } { int w = animWant(A[amQual].an); if (!w) return; if (w < 0) { free(amB); amB = 0; amEst = 3; return; } }
        { Amigo *a = &A[amQual]; int era = modeloIdFixo, r; modeloIdFixo = amIds; r = modeloLeMem(&a->m, amB, a->an); modeloIdFixo = era; amB = 0; amEst = 2; if (r && a->m.ncl) amigoClipes(a); if (amQuer == amQual) amQuer = -1; } return; }
    if (quer == amQual && amEst == 2) return;
    if (amEst == 2) { Amigo *a = &A[amQual]; int storyOn(void); if (quer < 0 && !storyOn() && (L[a->lugar].x - px) * (L[a->lugar].x - px) + (L[a->lugar].z - pz) * (L[a->lugar].z - pz) < 170 * 170) return; if (a->ok) { espera(); if (cgA.chave == amQual + 1) assaSolta(&cgA); for (i = 0; i < (int)a->m.ntx; i++) texSolta(amIds + i); modeloSolta(&a->m); } if (quer < 0 || strcmp(A[quer].an, a->an)) { void animLarga(const char *); animLarga(a->an); } a->ok = a->achou = 0; amEst = 0; amQual = -1; return; }
    if (quer < 0 || amIds < 0) return; amTam = arqTamanho(A[quer].dat); if (!amTam || !(amB = memalign(64, (amTam + 2111) & ~63))) return; amQual = quer; amEst = 1; amPos = 0; amPv = 0;
}
static void amigosAnda(float dt) {
    int i; amigoMemoria(); if (amTraz && amEst == 2 && amQual >= 0 && A[amQual].ok && !interior) { Amigo *f = &A[amQual]; amTraz = 0; for (i = 0; i < NAMIGO; i++) A[i].segue = 0; f->segue = f->achou = 1; programa = 0; alvoX = L[1].x; alvoZ = L[1].z; f->x = px + cosf(rumo) * 1.3f; f->z = pz - sinf(rumo) * 1.3f; f->y = py; f->p.clipe = -1; }
    for (i = 0; i < NAMIGO; i++) {
        Amigo *a = &A[i]; if (!a->ok) continue;
        float hx = L[a->lugar].x, hz = L[a->lugar].z;
        if (!a->segue) {
            float dx = hx - px, dz = hz - pz;
            if (dx * dx + dz * dz > 150 * 150) { a->achou = 0; continue; }
            if (!a->achou) {
                static int vez; if (++vez % 20) continue;
                float d; int k;
                for (d = 0; d < 70 && !a->achou; d += 2.5f) for (k = 0; k < 16; k++) {
                    float x = hx + sinf(k * PI / 8) * d, z = hz + cosf(k * PI / 8) * d, y;
                    if (!naCalcada(x, z, 12, &y)) continue;
                    a->x = x; a->y = y; a->z = z; a->achou = 1; break;
                }
                continue;
            }
            a->r = atan2f(px - a->x, pz - a->z); poseToca(&a->p, a->idle, dt, 1, &a->m);
        } else {
            if (veiculoMontado() >= 0 && amigoTour()) { a->x = px; a->y = py; a->z = pz; continue; } { int garupaAnda(float, Modelo *, Pose *, float *, float *, float *, float *); if (!friendStays && dirigindo < 0 && A[amigoSeguindo() - 1].nome == a->nome && garupaAnda(dt, &a->m, &a->p, &a->x, &a->y, &a->z, &a->r)) continue; } /* vai na garupa da moto */
            if (A[amigoSeguindo() - 1].nome == a->nome && caronaAnda(a, dt)) continue;
            float dx = px - a->x, dz = pz - a->z, d = sqrtf(dx * dx + dz * dz), v = d > 7 ? 4.2f : d > 2.3f ? 1.55f : 0;
            if (d > 35 || dirigindo >= 0) { a->x = px - sinf(rumo) * 1.6f; a->z = pz - cosf(rumo) * 1.6f; a->y = py; continue; }
            a->r = atan2f(dx, dz);
            if (v > 0) {
                float nx = a->x + dx / d * v * dt, nz = a->z + dz / d * v * dt; paredes(&nx, a->y, &nz); a->x = nx; a->z = nz;
                float y = chao(nx, nz, a->y + .9f); if (y > -1e8) a->y += (y - a->y) * .4f;
            }
            poseToca(&a->p, v > 3 ? a->run : v > 0 ? a->walk : a->idle, dt, 1, &a->m);
            float ex = alvoX - px, ez = alvoZ - pz; if (programa == 2) continue; /* o passeio de helicoptero termina em amigoTourFim */
            if (ex * ex + ez * ez < 45 * 45 && dirigindo < 0 && !cgE) {
                char s[96]; int come = programa == 0;
                sprintf(s, come ? "You and %s had a meal" : "You and %s saw the comedy show", a->nome);
                diz(s); fade = 2.2f; minutos = (minutos + 95) % 1440; vida = 100; dinheiro -= come ? 25 : 40; if (dinheiro < 0) dinheiro = 0;
                a->segue = 0; a->achou = 0; if (i < 2) fala(17 + i, 0, 2, 3);
            }
        }
    }
}
void amigoTourFim(void) { if (!amigoTour()) return; A[2].segue = 0; A[2].achou = 0; programa = 0; minutos = (minutos + 40) % 1440; diz("You and Brucie took the helicopter tour"); }
static const char *OPC_[2][4] = {{"Go eat", "Comedy show", "Not now", 0}, {"Go eat", "Comedy show", "Helicopter tour", "Not now"}}; void passeioTeste(int b, float *x, float *z);
static int conversaAnda(u16 novo) {
    int i, n_ = conversa == 2 ? 4 : 3;
    if (conversa < 0) {
        if (!(novo & PAD_TRIANGLE) || dirigindo >= 0 || amigoSeguindo()) return 0;
        for (i = 0; i < NAMIGO; i++) {
            Amigo *a = &A[i]; float dx = a->x - px, dz = a->z - pz;
            if (a->ok && a->achou && !a->segue && dx * dx + dz * dz < 2.6f * 2.6f) { conversa = i; sel = 0; if (i < 2) fala(17 + i, 1, 2, 3); return 1; }
        }
        return 0;
    }
    if (novo & PAD_DOWN) sel = (sel + 1) % n_;
    if (novo & PAD_UP) sel = (sel + n_ - 1) % n_;
    if ((novo & PAD_CIRCLE) || ((novo & PAD_CROSS) && sel == n_ - 1)) { conversa = -1; return 1; }
    if (novo & PAD_CROSS) {
        programa = sel; A[conversa].segue = 1; conversa = -1;
        if (programa == 0) {
            int k, m = 0; float md = 1e18f;
            for (k = 0; k < 7; k++) { float dx = BURGER[k][0] - px, dz = BURGER[k][1] - pz; if (dx * dx + dz * dz < md) { md = dx * dx + dz * dz; m = k; } }
            alvoX = BURGER[m][0]; alvoZ = BURGER[m][1]; diz(A[3].segue ? "Take her to Burger Shot" : "Take him to Burger Shot");
        } else if (programa == 2) { float x0, z0, x1, z1; passeioTeste(0, &x0, &z0); passeioTeste(1, &x1, &z1); if ((x0 - px) * (x0 - px) + (z0 - pz) * (z0 - pz) > (x1 - px) * (x1 - px) + (z1 - pz) * (z1 - pz)) { x0 = x1; z0 = z1; } alvoX = x0; alvoZ = z0; diz("Go to the helitours. Brucie pays."); }
        else { alvoX = L[4].x; alvoZ = L[4].z; diz(A[3].segue ? "Take her to the comedy club" : "Take him to the comedy club"); }
    }
    return 1;
}
/* celular: tira do bolso, navega pelos menus, liga; a conversa corre em legendas, fala por fala */
enum { C_FORA = -1, C_MENU, C_CHAMA, C_FALA, C_GUARDA, C_RING, C_CALL }; /* C_RING, C_CALL: somebody of the story calls Niko; he goes on walking or driving */
enum { P_INICIO, P_CONTATOS, P_RECADOS, P_ESTADO, P_TESTE, P_IR, P_MUNDO, P_VEIC, P_EU, P_TELA, P_IRG, P_CENA }; /* P_TESTE: o debug em categorias; P_IRG: os grupos de lugares; P_IR: a lista do grupo */
int portaN(void); const char *portaNome(int i); int portaSala(int i, float *x, float *z); void portaVai(int i); static int irTopo; static const Lugar RUA[] = {{"Hospital Holland", 140, -551, -1}, {"Hospital Lancet", -265, -727, -1}, {"Police Bohan", 749, -989, -1}, {"Police Alderney", -790, -724, -1}, {"Airport", 2318, 124, -1}, {"Highway tunnel", -330, 20, -1}, {"Alderney helitours", -697, -207, -1}, {"Statue bay helitours", -4, 1449, -1}, {"Luxury Autos", 196, -240, -1}};
#define NRUA ((int)(sizeof RUA / sizeof *RUA))
int portaDe(int sala, float x, float z) { int i, m = -1; float a, b, md = 1e18f; for (i = 0; i < portaN(); i++) if (portaSala(i, &a, &b) == sala && (a - x) * (a - x) + (b - z) * (b - z) < md) { md = (a - x) * (a - x) + (b - z) * (b - z); m = i; } return m; }
int carroCria(int tipo); int motoCria(int tipo); static int qualVeic; const char *carroNome(int t); static const char *MOTOS_[] = {"Motorbike", "Dirt bike", "PCJ 600 black", "PCJ 600 silver", "Hellfury", "Faggio", "NRG 900", "Zombie", "Hexer", "Bobber", "Helicopter", "Tour helicopter", "Annihilator"}; static const s8 MOTO_T[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 11, 12, 13};
#define NCARRO_ 88
#define NVEIC_ (NCARRO_ + 13)
static const char *veicNome(int i) { return i < NCARRO_ ? carroNome(i) : MOTOS_[i - NCARRO_]; } const char *veicMenu(void) { return veicNome(qualVeic); } extern int filtroFrio, mostraFps; /* debug: todos os carros, dinheiro, filtro, FPS */
extern int dirigindo; static int cel = C_FORA, pagina, item, contato, opcao, recado; static float tc, guia; static float guiaX, guiaZ; static const char *guiaNome;
static const char *INICIO[] = {"Contacts", "Messages", "Status", "Debug", "Put away"}, *AMIGO_N[] = {"Roman", "Little Jacob", "Brucie", "Michelle", "Taxi"};
/* the phone book: the four friends and the taxi first, then everybody the story has put in it (contacts of the original, flag kept by the scripts) */
int sceneOn(void), storyContact(int who), storyOn(void), storyDialRing(int who, int rings); const char *contactOf(int); static u8 more_[24]; static int nMore, bookTop; static const u8 AMIGO_W[5] = {0, 3, 8, 2, 255};
static void book(void) { int i; for (nMore = i = 0; i < 60 && nMore < 24; i++) if (i != 0 && i != 2 && i != 3 && i != 8 && storyContact(i)) more_[nMore++] = i; }
static const char *contactName(int i) { return i < 5 ? AMIGO_N[i] : i - 5 < nMore ? contactOf(more_[i - 5]) : "Back"; } static int contactWho(int i) { return i < 5 ? AMIGO_W[i] : i - 5 < nMore ? more_[i - 5] : 255; }
#define C_TAXI 4
static const char *RECADOS[][3] = {{"City cabs", "Hold Triangle next to a", "cab to choose where to go."}, {"Roman", "Food or a show? Call me", "and I will wait outside."}, {"Little Jacob", "Crouch behind low walls.", "It keeps you breathing."}};
int smsCount(void), smsWho(int), smsNumber(int), smsNew(int); void smsRead(int), smsClose(void); const char *smsName(int), *smsText(int, int); static int smsOpen = -1, smsTop; /* the message on the screen */
int celularAberto(void) { return cel != C_FORA && cel < C_RING; } static char callName[24]; static int callOver; extern int mirando;
static int ringAuto; void phoneAuto(void) { ringAuto = cel == C_RING; } /* a call of a mission that is taken by itself, with the controls held */
static int askStory; /* the call Niko makes is offered to the mission that runs */ int phoneState(void) { return cel == C_RING ? 1 : cel == C_CALL ? 2 : cel == C_CHAMA && askStory ? 3 : 0; } /* 3: Niko is calling somebody and nobody answered yet */ static float scriptCall; /* Niko on the phone by order of a script: 0 no, otherwise the seconds since then */ void phoneScript(int on) { if (!on) scriptCall = 0; else if (scriptCall <= 0) scriptCall = .001f; } int phoneScriptOn(void) { return scriptCall > .53f; }
int phoneInHand(void) { if (scriptCall > 0) return 1; return cel == C_CALL && dirigindo < 0 && !arma && !mirando; }
int phoneRing(const char *name) { if (cel != C_FORA) return 0; ringAuto = 0; cel = C_RING; tc = 0; callOver = 0; snprintf(callName, 24, "%s", name); return 1; } int phoneDial(const char *name) { if (cel != C_FORA && !(cel == C_CHAMA && askStory)) return 0; askStory = 0; cel = C_CALL; tc = 0; callOver = 0; if (dirigindo < 0) arma = 0; snprintf(callName, 24, "%s", name); return 1; } void phoneEnd(void) { if (cel == C_CALL) { cel = dirigindo < 0 ? C_GUARDA : C_FORA; tc = 0; } else if (cel == C_RING) cel = C_FORA; }
/* o aparelho esta na mao: depois de sair do bolso ate quase voltar para ele */
int celularNaMao(void) { return cel == C_FORA || cel == C_RING ? 0 : cel == C_CALL ? phoneInHand() : cel == C_GUARDA ? tc < .31f : cel == C_MENU ? tc > .35f : 1; }
int celularFase(float *t) {
    if (scriptCall > 0 && cel == C_FORA) { extern float dtQuadro; scriptCall += dtQuadro; if (scriptCall < .53f) { *t = scriptCall; return 3; } *t = scriptCall - .53f; return 4; }
    *t = tc;
    switch (cel) {
        case C_MENU: if (tc < .64f) return 1; *t = tc - .64f + .4f; return 2; /* r85: o clipe de tirar do bolso leva o aparelho a orelha depois de 0,64 s: dali passa direto para a pose de olhar a tela */
        case C_CHAMA: case C_FALA: { float u = tc + (cel == C_FALA ? 3.4f : 0); if (u < .53f) { *t = u; return 3; } *t = u - .53f; return 4; }
        case C_CALL: if (tc < .53f) return 3; *t = tc - .53f; return 4;
        case C_GUARDA: *t = .55f + tc * .8f; return 5; /* r85: o clipe de guardar comeca na orelha: entra ja com a mao na altura do peito */
    }
    return 0;
}
/* ---- debug em categorias */
extern int armasTem, arma, acaoPos; extern float buscaX, buscaZ; void armasEnche(int a), carroConserta(int i), acaoLiga(int l); int acaoLigada(void), veiculoMontado(void); void coleteEnche(void);
#define PS2_NO_MENU 0 /* 1 mostra o PS2 Test no menu Debug (oculto a pedido na r79; o teste continua no codigo e na bancada) */
static const char *DEBUG_[] = {"World", "Vehicles", "Player", "Go to", "Screen", "Scenes",
#if PS2_NO_MENU
    "PS2 Test",
#endif
    "Back"}; static const u8 DEBUG_P[] = {P_MUNDO, P_VEIC, P_EU, P_IRG, P_TELA, P_CENA};
static const char *GRUPO[] = {"Homes", "Food", "Shops", "Fun", "Services", "Subway", "Streets", "Back"};
static const s8 GRUPO_S[32] = {1, 1, 3, 0, 0, 1, 4, 4, 5, 3, 0, 5, 4, 4, 1, 0, 0, 2, 2, 2, 3, 2, 2, 3, 0, 3, 3, 3, 3, 3, 3, 3}; /* grupo de cada sala */
extern int trajetoPede; static void vai(int e); static int grupo; static s16 irLista[96]; static int nIr;
static void irMonta(void) { int i; float a, b; nIr = 0; if (grupo == 6) { for (i = 0; i < NRUA; i++) irLista[nIr++] = 1000 + i; return; } for (i = 0; i < portaN() && nIr < 96; i++) { int s_ = portaSala(i, &a, &b); if (s_ >= 0 && s_ < 32 && GRUPO_S[s_] == grupo) irLista[nIr++] = i; } }
static const char *CENAS_[] = {"Opening: the Platypus", "Pegorino's death", "Dmitri's end", "Vlad", "Darko", "It's Your Call", "Bull in a China Shop", "Rigged to Blow", "Wrong is Right"}; static const u8 CENAS_N[] = {5, 1, 2, 3, 4, 7, 8, 9, 10};
#define NCENA_ (int)sizeof CENAS_N
extern int tapaLiga, lodTam;
static int linhasDe(int p) { return p == P_INICIO ? 5 : p == P_TESTE ? 7 + PS2_NO_MENU : p == P_CENA ? NCENA_ + 10 : p == P_IR ? nIr : p == P_CONTATOS ? 6 + nMore : p == P_RECADOS ? 3 + smsCount() : p == P_MUNDO ? 4 : p == P_VEIC ? 4 : p == P_EU ? 6 : p == P_TELA ? 6 : p == P_IRG ? 8 : 1; }
static void linhaDe(int p, int i, char *s) {
    if (p == P_TESTE) strcpy(s, DEBUG_[i]); else if (p == P_IRG) strcpy(s, GRUPO[i]);
    else if (p == P_IR) { int k = irLista[i]; strncpy(s, k < 1000 ? portaNome(k) : RUA[k - 1000].nome, 31); s[31] = 0; }
    else if (i == linhasDe(p) - 1) strcpy(s, "Back");
    else if (p == P_MUNDO) { if (i == 0) sprintf(s, "< %s >", chovendo ? "Rain" : "Clear"); else if (i == 1) sprintf(s, "< %02d:%02d >", minutos / 60, minutos % 60); else sprintf(s, "Blue filter: %s", filtroFrio ? "On" : "Off"); }
    else if (p == P_VEIC) { if (i == 0) sprintf(s, "< %s >", veicNome(qualVeic)); else strcpy(s, i == 1 ? "Spawn it here" : "Repair my car"); }
    else if (p == P_EU) { if (i == 0) sprintf(s, "< $%d >", dinheiro); else if (i == 1) sprintf(s, "< Wanted: %d >", estrelas); else strcpy(s, i == 2 ? "Full health" : i == 3 ? "All weapons" : "Fill ammo"); }
    else if (p == P_CENA) strcpy(s, i == 0 ? "The Cousins Bellic" : i <= NCENA_ ? CENAS_[i - 1] : (i -= NCENA_) == 1 ? "Roman rides with me" : i == 2 ? "Jacob rides with me" : i == 6 ? "Brucie joins me" : i == 7 ? "Michelle joins me" : i == 8 ? "Mission: The Cousins Bellic" : i == 3 ? "Talk in the car now" : i == 4 ? "NOOSE (4 stars)" : "Annihilator (5 stars)");
    else if (i > 2) sprintf(s, i == 3 ? "Skip hidden walls: %s" : "Detail by size: %s", (i == 3 ? tapaLiga : lodTam) ? "On" : "Off");
    else sprintf(s, i == 0 ? "FPS/memory: %s" : i == 1 ? "Position: %s" : "Action cam: %s", (i == 0 ? mostraFps : i == 1 ? acaoPos : acaoLigada()) ? "On" : "Off");
}
static int debugMexe(int s_) { /* esquerda e direita (s_ = -1 ou 1) */
    if (pagina == P_MUNDO) { if (item == 0) climaForca(!chovendo); else if (item == 1) minutos = (minutos + 1440 + s_ * 60) % 1440; else if (item == 2) filtroFrio ^= 1; else return 0; }
    else if (pagina == P_VEIC && item == 0) qualVeic = (qualVeic + NVEIC_ + s_) % NVEIC_;
    else if (pagina == P_EU && item == 0) { dinheiro += s_ * 1000; if (dinheiro < 0) dinheiro = 0; } else if (pagina == P_EU && item == 1) { estrelas = (estrelas + 7 + s_) % 7; buscaX = px; buscaZ = pz; }
    else if (pagina == P_TELA && item == 0) mostraFps ^= 1; else if (pagina == P_TELA && item == 1) acaoPos ^= 1; else if (pagina == P_TELA && item == 2) acaoLiga(!acaoLigada()); else if (pagina == P_TELA && item == 3) tapaLiga ^= 1; else if (pagina == P_TELA && item == 4) lodTam ^= 1; else return 0;
    return 1;
}
static void debugVolta(void) { int i; if (pagina == P_IR) { pagina = P_IRG; item = grupo; } else if (pagina == P_TESTE) { pagina = P_INICIO; item = 3; } else { for (i = 0; i < 6 && DEBUG_P[i] != pagina; i++); pagina = P_TESTE; item = i < 6 ? i : 0; } }
static void debugOk(void) { int a;
    if (pagina == P_TESTE) { if (PS2_NO_MENU && item == 6) { extern int ps2Pede, dirigindo; int veiculoMontado(void); if (veiculoMontado() >= 0 || dirigindo >= 0) { diz("Get out of the vehicle first."); return; } vai(C_FORA); ps2Pede = 1; return; } if (item == 6 + PS2_NO_MENU) debugVolta(); else { pagina = DEBUG_P[item]; item = 0; } return; }
    if (pagina == P_IRG) { if (item == 7) { debugVolta(); return; } grupo = item; irMonta(); if (nIr) { pagina = P_IR; item = irTopo = 0; } return; }
    if (item == linhasDe(pagina) - 1) { debugVolta(); return; }
    if (pagina == P_CENA) { if (item == 0) { void cenaComeca(void); vai(C_FORA); cenaComeca(); telaPisca(); return; } if (item <= NCENA_) { void cenaNova(int); int veiculoMontado(void); extern int dirigindo; if (dirigindo >= 0 || veiculoMontado() >= 0) { diz("Get out of the vehicle first."); return; } estrelas = 0; vai(C_FORA); cenaNova(CENAS_N[item - 1]); telaPisca(); return; } item -= NCENA_; if (item == 8) { if (dirigindo >= 0 || veiculoMontado() >= 0) { diz("Get out of the vehicle first."); return; } vai(C_FORA); if (!missionStart()) diz("MISSION1.DAT is missing."); telaPisca(); return; } if (item >= 6) { if (interior) { diz("Go outside first."); return; } amQuer = item - 4; amTraz = 1; diz(item == 6 ? "Brucie is on the way." : "Michelle is on the way."); return; } if (item == 1 || item == 2) { Amigo *f = &A[item - 1]; if (interior) { diz("Go outside first."); return; } if (!f->ok) return; A[0].segue = A[1].segue = A[2].segue = A[3].segue = 0; f->segue = 1; programa = 0; alvoX = L[1].x; alvoZ = L[1].z; f->x = px + cosf(rumo) * 1.3f; f->z = pz - sinf(rumo) * 1.3f; f->y = py; f->p.clipe = -1; diz("Get in a car: your friend rides with you."); return; }
        if (item == 3) { trajetoPede = 1; diz(amigoSeguindo() ? "The talk starts once you drive." : "Bring Roman or Jacob first."); return; } estrelas = item == 4 ? 4 : 5; buscaX = px; buscaZ = pz; { void anniJa(void); if (item == 5) anniJa(); } diz(item == 4 ? "NOOSE is on the way." : "The Annihilator is coming."); return; }
    if (pagina == P_VEIC && item < 2) { if (interior) diz("Go outside to spawn a vehicle."); else diz((qualVeic < NCARRO_ ? carroCria(qualVeic) : motoCria(MOTO_T[qualVeic - NCARRO_])) ? "Vehicle placed nearby." : "No free spot around here. Try a street."); return; }
    if (pagina == P_VEIC) { a = dirigindo >= 0 ? dirigindo : carrosPerto(px, pz); if (a >= 0) { carroConserta(a); diz("Car repaired."); } else diz("No car next to you."); return; }
    if (pagina == P_EU && item == 0) { dinheiro += 5000; return; } if (pagina == P_EU && item == 2) { vida = 100; diz("Health is full."); return; }
    if (pagina == P_EU && item >= 3) { for (a = 1; a <= 16; a++) { if (item == 3) armasTem |= 1 << a; if (armasTem >> a & 1) armasEnche(a); } diz(item == 3 ? "All weapons. Switch with left/right." : "Ammo is full."); return; }
    debugMexe(1);
}
static int toques_;
static void vai(int e) { cel = e; tc = 0; }
static void desliga(int despede) { if (despede && contato < 2) fala(17 + contato, 1, 0, 3); vai(C_GUARDA); }
static int celularAnda(float dt, u16 novo) {
    if (cel == C_FORA) {
        if ((novo & PAD_UP) && !mirando && !sceneOn()) { vai(C_MENU); askStory = 0; pagina = P_INICIO; item = contato = 0; if (dirigindo < 0) arma = 0; som("fone_ok", 70); return dirigindo >= 0 ? 0 : 2; }
        return 0;
    }
    if (cel == C_RING) { static int rings; if (tc < .1f) rings = 0; if (tc > rings * 3.0f) { rings++; som("fone_toca", 90); } if (novo & PAD_UP || ((novo & PAD_CROSS) && dirigindo < 0 && tc > .6f) || (ringAuto && tc > 2.6f)) { /* X only on foot: in a vehicle it is the throttle */ int byKey = !ringAuto; ringAuto = 0; vai(C_CALL); if (dirigindo < 0) arma = 0; som("fone_ok", 70); return byKey && dirigindo < 0 ? 2 : 0; } else if (((novo & PAD_CIRCLE) && dirigindo < 0) || tc > 14.5f) cel = C_FORA; return 0; }
    if (cel == C_CALL) { if ((novo & PAD_CIRCLE) && dirigindo < 0 && tc > 1) phoneEnd(); return 0; }
    if (cel == C_GUARDA) { smsOpen = -1; smsClose(); if (tc > .95f) cel = C_FORA; return dirigindo >= 0 ? 0 : 2; }
    if (cel == C_MENU) {
        int n = linhasDe(pagina);
        if (pagina != P_RECADOS) { if (smsOpen >= 0) smsOpen = -1; smsClose(); } else if (smsOpen >= 0) { /* reading a message: up and down turn the page, any other key goes back */ if (novo & PAD_DOWN) smsTop++; if (novo & PAD_UP && smsTop) smsTop--; if (novo & (PAD_CROSS | PAD_CIRCLE)) { smsOpen = -1; som("fone_mexe", 70); } return dirigindo >= 0 ? 0 : 2; } else if ((novo & PAD_CROSS) && item < smsCount()) { smsOpen = item; smsTop = 0; smsRead(item); som("fone_ok", 70); return dirigindo >= 0 ? 0 : 2; }
        if (pagina >= P_TESTE && (novo & (PAD_LEFT | PAD_RIGHT)) && debugMexe(novo & PAD_RIGHT ? 1 : -1)) som("fone_mexe", 70);
        if (novo & (PAD_DOWN | PAD_UP)) { item = (item + (novo & PAD_DOWN ? 1 : n - 1)) % n; recado = item; som("fone_mexe", 70); }
        if (novo & PAD_CIRCLE) { som("fone_mexe", 70); if (pagina == P_INICIO) vai(C_GUARDA); else if (pagina >= P_TESTE) debugVolta(); else { item = pagina - 1; pagina = P_INICIO; } return dirigindo >= 0 ? 0 : 2; }
        if (novo & PAD_CROSS) {
            som("fone_ok", 70);
            if (pagina == P_INICIO) { if (item == 4) vai(C_GUARDA); else { pagina = item + 1; item = recado = 0; bookTop = 0; if (pagina == P_CONTATOS) book(); } }
            else if (pagina == P_IR) { int k = irLista[item]; vai(C_FORA); if (k < 1000) portaVai(k); else { void interiorFecha(void); cargaInicia(0); interiorFecha(); levaPara(RUA[k - 1000].x, RUA[k - 1000].z); cargaFim(); } telaPisca(); return 2; }
            else if (pagina >= P_TESTE) debugOk();
            else if (pagina == P_CONTATOS) { if (item == 5 + nMore) { pagina = P_INICIO; item = 0; } else { contato = item; askStory = contactWho(item) < 255 && (storyOn() || item > 4); vai(C_CHAMA); toques_ = 0; } }
        }
    } else if (cel == C_CHAMA) {
        if (novo & PAD_CIRCLE) { askStory = 0; vai(C_GUARDA); }
        else if (askStory) { if (tc > 3 * toques_) { toques_++; som("fone_mexe", 45); if (storyOn()) storyDialRing(contactWho(contato), toques_); } if (tc > 15.5f) { askStory = 0; diz("No answer."); vai(C_GUARDA); } } /* the mission answers through scriptPhone */
        else if (tc > 1.9f * toques_ && toques_ < 2) toques_++; /* a chamada e muda, como na versao de que ele gostava */
        else if (tc > 3.4f) { if (contato < NAMIGO) { vai(C_FALA); opcao = 0; if (contato < 2) fala(17 + contato, 0, 0, 3); } else { carroChama(); fala(16, 8, 0, 3); diz("Taxi on its way. Hold Triangle next to it."); desliga(0); } }
    } else {
        if (novo & (PAD_DOWN | PAD_UP)) { opcao ^= 1; som("fone_mexe", 70); }
        if ((novo & PAD_CROSS) && !opcao) { guia = 1; static const char *ESP_[NAMIGO] = {"Roman is waiting. Follow R on the radar.", "Little Jacob is waiting. Follow LJ on the radar.", "Brucie is waiting. Follow BK on the radar.", "Michelle is waiting. Follow M on the radar."}; const Lugar *g_ = &L[A[contato].lugar]; guiaX = g_->x; guiaZ = g_->z; guiaNome = g_->nome; diz(ESP_[contato]); }
        if (novo & (PAD_CROSS | PAD_CIRCLE)) desliga(1);
    }
    return dirigindo >= 0 ? 0 : 2;
}
/* marcadores do minimapa e do mapa: amigos, destino do passeio e viaturas em perseguicao */
static int marcaDest(Marca *m);
int viaturasMarca(Marca *m, int max);
int marcas(Marca *m, int max) {
    static const char *SIGLA[NAMIGO] = {"R", "LJ", "BK", "M"}; static const u8 SC_[NAMIGO][3] = {{70, 130, 220}, {60, 170, 90}, {220, 120, 40}, {210, 90, 160}}; int i, n = 0;
    { int storyBlips(Marca *, int); n += storyBlips(&m[n], max - n > 8 ? 8 : max - n); } if (missionActive()) n += missionMarks(&m[n], max - n); else if (amigoSeguindo()) m[n++] = (Marca){alvoX, alvoZ, programa == 2 ? "H" : programa ? "C" : "B", 240, 190, 60};
    for (i = 0; i < NAMIGO; i++) {
        Amigo *a = &A[i]; float x = a->achou ? a->x : L[a->lugar].x, z = a->achou ? a->z : L[a->lugar].z;
        if (a->segue || (amigoSeguindo() && !a->segue)) continue;
        if ((guia > 0 && guiaNome == L[a->lugar].nome) || (a->achou && (x - px) * (x - px) + (z - pz) * (z - pz) < 160 * 160)) m[n++] = (Marca){x, z, SIGLA[i], SC_[i][0], SC_[i][1], SC_[i][2]};
    }
    { int passeioMarca(Marca *), lavagemMarca(Marca *); if (n < max) n += passeioMarca(&m[n]); if (n < max) n += lavagemMarca(&m[n]); }
    { int anniEstado(float *, float *, float *); float ax_, ay_, az_; if (n < max && anniEstado(&ax_, &ay_, &az_)) { int v_ = quadroN >> 3 & 1; m[n++] = (Marca){ax_, az_, "", v_ ? 230 : 50, 60, v_ ? 50 : 240}; } }
    if (n < max) n += marcaDest(&m[n]);
    { int portaMarca(int, Marca *), portaN(void); Marca q; for (i = 0; i < portaN() && n < max - 3; i++) { int s_ = portaMarca(i, &q); if ((s_ == 23 || s_ == 24 || s_ >= 27) && (q.x - px) * (q.x - px) + (q.z - pz) * (q.z - pz) < 170 * 170) m[n++] = q; } } /* clube de comedia e hotel aparecem no radar quando estao perto */
    return n + viaturasMarca(m + n, max - n);
}
static void telefone(void) {
    const float K_ = .7f; /* celular menor: ocupava quase a tela toda de altura */ float e = LARG / 512.0f * K_, sobe_ = cel == C_MENU && pagina == P_INICIO ? tc * 2.5f : cel == C_GUARDA ? 1 - tc * 1.6f : cel == C_RING ? tc * 3 : cel == C_CALL ? (tc > 2.5f ? 1 - (tc - 2.5f) * 2 : 1) : 1; int i; char s[32];
    if (sobe_ <= 0) return;
    if (sobe_ > 1) sobe_ = 1;
    sobe_ = sobe_ * sobe_ * (3 - 2 * sobe_);
    extern float foneV[8], inclX, inclY, inclH, inclS; float h = 362 * K_, w = h * foneV[7] * e / K_, x = LARG - w - 22 * e, y = ALT - (h - 14 * K_) * sobe_;
    for (i = 0; i < 4; i++) sprite(24 + i, x + (i & 1) * w / 2, y + (i >> 1) * h / 2, w / 2, h / 2, .5f, .5f, 127.5f, 127.5f, 0x80808080);
    float sx = x + w * foneV[0], sw = w * (foneV[1] - foneV[0]), topo = y + h * foneV[2], sy = y + h * foneV[4] + 2;
    inclX = sx; inclY = topo; inclH = h * (foneV[6] - foneV[2]); inclS = (foneV[3] - foneV[2]) * h / sw;
    for (i = 0; i < 4; i++) retangulo(sx + (7 + i * 5) * e, topo + K_ * (15 - i * 3 + inclS * 12), 3 * e, 3 + i * 3, 235, 240, 240, 0x80);
    { extern int diaSemana; extern const char *DIAS[7]; void semanaAnda(void); semanaAnda(); sprintf(s, "%s %02d:%02d", DIAS[diaSemana], minutos / 60, minutos % 60); } escreve(sx + sw - (larguraTexto(s) * .9f + 6) * e, topo + K_ * (6), .9f * e, 0x80909090, s);
#define ITEM_(i_, y_, t_) do { if ((i_) == 1) retangulo(sx + 3 * e, (y_) - 3 * K_, sw - 6 * e, 20 * K_, 34, 62, 70, 0x80); escreve(sx + 9 * e, (y_), .88f * e, (i_) == 1 ? 0x80ffffff : 0x80e8ecec, t_); } while (0)
    if (cel == C_MENU || cel == C_GUARDA) {
        static const char *TIT[] = {"MENU", "CONTACTS", "MESSAGES", "STATUS", "DEBUG", "GO TO", "WORLD", "VEHICLES", "PLAYER", "SCREEN", "GO TO"};
        escreve(sx + 8 * e, sy + K_ * (1), .8f * e, 0x80ffffff, TIT[pagina]);
        if (pagina <= P_CONTATOS) { if (pagina) { if (item < bookTop) bookTop = item; if (item > bookTop + 5) bookTop = item - 5; } for (i = 0; i < (pagina ? 6 : 5); i++) ITEM_(i + (pagina ? bookTop : 0) == item, sy + K_ * (22 + i * (pagina ? 19.5f : 21)), pagina ? contactName(i + bookTop) : INICIO[i]); }
        else if (pagina >= P_TESTE) { /* debug: ate 6 linhas a vista, com rolagem */
            int n_ = linhasDe(pagina); if (item < irTopo) irTopo = item; if (item > irTopo + 5) irTopo = item - 5; if (n_ <= 6) irTopo = 0;
            for (i = irTopo; i < irTopo + 6 && i < n_; i++) { linhaDe(pagina, i, s); ITEM_(i == item, sy + K_ * (21 + (i - irTopo) * 19.5f), s); }
        }
        else if (pagina == P_RECADOS) {
            int ns_ = smsCount();
            if (smsOpen >= 0) { /* one message of the story, in lines */
                const char *t_ = smsText(smsWho(smsOpen), smsNumber(smsOpen)); int row = 0; char l_[40]; escreve(sx + 9 * e, sy + K_ * 20, .85f * e, 0x80ffffff, smsName(smsWho(smsOpen)));
                while (t_ && *t_) { int m = 0, q; l_[0] = 0; while (*t_) { for (q = 0; t_[q] && t_[q] != ' ' && q < 30; q++); if (m && (m + q > 34 || (memcpy(l_ + m, " ", 1), memcpy(l_ + m + 1, t_, q), l_[m + 1 + q] = 0, larguraTexto(l_) * .62f * e > sw - 14 * e))) break; if (m) m++; memcpy(l_ + m, t_, q); m += q; l_[m] = 0; t_ += q; while (*t_ == ' ') t_++; } l_[m] = 0; if (row >= smsTop && row < smsTop + 7) escreve(sx + 7 * e, sy + K_ * (42 + (row - smsTop) * 15), .62f * e, 0x80e8ecec, l_); row++; }
                if (smsTop > (row > 7 ? row - 7 : 0)) smsTop = row > 7 ? row - 7 : 0;
            } else if (item < ns_) { int top_ = item > 5 ? item - 5 : 0; for (i = top_; i < top_ + 6 && i < ns_ + 3; i++) { snprintf(s, 32, "%s%s", i < ns_ && smsNew(i) ? "* " : "", i < ns_ ? smsName(smsWho(i)) : RECADOS[i - ns_][0]); ITEM_(i == item, sy + K_ * (21 + i * 19.5f - top_ * 19.5f), s); } }
            else {
            for (i = 0; i < 3; i++) ITEM_(i == item - ns_, sy + K_ * (21 + i * 21), RECADOS[i][0]);
            retangulo(sx + 4 * e, sy + K_ * (86), sw - 8 * e, 1, 90, 130, 140, 0x80);
            escreve(sx + 6 * e, sy + K_ * (92), .62f * e, 0x80808080, RECADOS[item - ns_][1]); escreve(sx + 6 * e, sy + K_ * (108), .62f * e, 0x80808080, RECADOS[item - ns_][2]); }
        } else {
            sprintf(s, "Cash  $%d", dinheiro); escreve(sx + 9 * e, sy + K_ * (24), .85f * e, 0x80808080, s); sprintf(s, "Health  %d%%", vida); escreve(sx + 9 * e, sy + K_ * (48), .85f * e, 0x80808080, s);
            sprintf(s, "Wanted  %d / 6", estrelas); escreve(sx + 9 * e, sy + K_ * (72), .85f * e, 0x80808080, s); escreve(sx + 9 * e, sy + K_ * (96), .85f * e, 0x80808080, chovendo ? "Rain" : "Clear sky");
        }
    } else if (cel != C_RING && cel != C_CALL) { /* a call that comes in has its own screen, below */
        const char *n = contactName(contato); float r = 24 * K_; static char l_[2]; int c_ = contato < 5 ? contato : 4; l_[0] = *n;
        Marca m = {0, 0, contato < 5 ? ((const char *[]){"R", "LJ", "BK", "M", "T"})[contato] : l_, ((const u8[]){70, 60, 220, 210, 230})[c_], ((const u8[]){130, 170, 120, 90, 180})[c_], ((const u8[]){220, 90, 40, 160, 50})[c_]};
        bolha(sx + sw / 2, sy + K_ * (30), r, &m); escreve(sx + (sw - larguraTexto(n) * e) / 2, sy + K_ * (58), e, 0x80808080, n);
        if (cel == C_CHAMA) { static const char *p_[] = {"Calling", "Calling.", "Calling..", "Calling..."}; escreve(sx + 30 * e, sy + K_ * (86), .9f * e, 0x80a0a060, p_[(int)(tc * 3) & 3]); }
        else if (contato < NAMIGO) for (i = 0; i < 2; i++) ITEM_(i == opcao, sy + K_ * (82 + i * 25), i ? "Hang up" : "Go meet");
    }
    if (cel == C_RING || cel == C_CALL) { escreve(sx + 8 * e, sy + K_ * 1, .8f * e, 0x80ffffff, cel == C_RING ? "CALLING" : "CALL"); escreve(sx + 9 * e, sy + K_ * 34, .95f * e, 0x80ffffff, callName); if (cel == C_CALL) { sprintf(s, "%02d:%02d", (int)tc / 60, (int)tc % 60); escreve(sx + 9 * e, sy + K_ * 58, .9f * e, 0x80a0a060, s); } else { ITEM_((int)(tc * 2) & 1, sy + K_ * 82, dirigindo < 0 ? "X  Answer" : "Up  Answer"); ITEM_(0, sy + K_ * 107, dirigindo < 0 ? "O  Reject" : ""); } }
    inclS = 0;
}
/* devolve 1 quando um menu ou a viagem esta com o controle */
int vidaAnda(float dt, u16 t, u16 novo) {
    (void)t;
    if (tmsg > 0) tmsg -= dt;
    if (fade > 0) fade -= dt;
    tc += dt;
    if (guia > 0 && (amigoSeguindo() || (px - guiaX) * (px - guiaX) + (pz - guiaZ) * (pz - guiaZ) < 400)) guia = 0;
    missionStep(dt); { void storyRun(float); storyRun(dt); } amigosAnda(dt); trajetoAnda(dt, !missionActive() && cgE == 3 && dirigindo >= 0 && amigoSeguindo() && amigoSeguindo() < 3 ? A[amigoSeguindo() - 1].lugar : -1);
    if (taxiAnda(dt, novo)) return 1;
    if (conversaAnda(novo)) return 1;
    return celularAnda(dt, novo);
}
#ifndef LEVE
int phoneCallBench(int who) { int i; if (cel != C_FORA) return 0; book(); for (i = 0; i < 5 + nMore; i++) if (contactWho(i) == who) { cel = C_CHAMA; tc = 0; contato = i; askStory = 1; toques_ = 0; return 1; } return 0; } /* the bot calls somebody of the phone book */
#endif
int vidaEscondido(void) { return tx == T_VIAGEM; }
void vidaDesenha(void) {
    int i;
    { int passeioAtivo(void); if (passeioAtivo() && amigoSeguindo()) return; } /* esta sentado no helicoptero */
    for (i = 0; i < NAMIGO; i++) {
        Amigo *a = &A[i]; if (!a->ok || (!a->achou && !a->segue) || (a->segue && (cgE == 3 || (dirigindo >= 0 && !cgE) || tx == T_VIAGEM))) continue;
        float dx = a->x - px, dz = a->z - pz; if (dx * dx + dz * dz > 70 * 70) continue;
        modeloPose(&a->m, &a->p); { int garupaEstado(void); const float *garupaMatriz(void); if (a->segue && dirigindo < 0 && garupaEstado() == 3 && A[amigoSeguindo() - 1].nome == a->nome) modeloBase = garupaMatriz(); } modeloDesenha(&a->m, &a->p, a->x, a->y, a->z, a->r); modeloBase = 0;
    }
}
void vidaHud(void) {
    char s[96]; int i; { void trajetoHud(void), notasHud(void); trajetoHud(); notasHud(); missionHud(); }
    if (fade > 0) { int a = (int)(fade * 110); caixa(0, 0, LARG, ALT, a > 128 ? 128 : a); }
    if (tmsg > 0) texto(LARG / 2 - larguraTexto(msg) / 2, ALT - 122, msg);
    { static int had; static float show; extern float dtQuadro; int n = smsCount(), k = 0; for (i = 0; i < n; i++) k += smsNew(i); if (k > had) { som("fone_ok", 90); show = 12; } had = k; if (k && cel == C_FORA && show > 0 && !sceneOn()) { extern const char *scText(const char *); const char *u = scText("UNREAD_MESSAGES"); show -= dtQuadro; float x = 29 * LARG / 512.0f, y = ALT - 158; retangulo(x, y + 3, 16, 11, 235, 240, 240, 0x80); retangulo(x + 1, y + 4, 14, 1, 60, 70, 80, 0x80); retangulo(x + 4, y + 7, 8, 1, 60, 70, 80, 0x80); if (k > 1) snprintf(s, 96, "%s %d", u ? u : "", k); else { for (i = 0; i < n && !smsNew(i); i++); snprintf(s, 96, "%s", smsName(smsWho(i))); } texto(x + 22, y, s); } } /* a message that was not read yet */
    if (tx == T_ESCOLHE) {
        static char linhas[NL + 1][32]; const char *it[NL + 1]; int n_ = nDest();
        for (i = 0; i < n_; i++) { sprintf(linhas[i], "%s\t$%d", i < NL ? L[i].nome : "Your marker (map)", preco(i)); it[i] = linhas[i]; }
        menu(LARG - 260, 90, "TAXI   X Go   O Exit", it, n_, destino);
    } else if (tx == T_VIAGEM) texto(LARG / 2 - 92, 80, "In the taxi...   X Skip trip");
    if (conversa >= 0) {
        menu(LARG - 260, 150, A[conversa].nome, (const char **)OPC_[conversa == 2], conversa == 2 ? 4 : 3, sel);
    }
    if (cel != C_FORA) telefone();
    if (guia > 0 && !amigoSeguindo() && !interior) {
        float dx = guiaX - px, dz = guiaZ - pz, a = atan2f(dx, dz) - yaw; a = atan2f(sinf(a), cosf(a));
        sprintf(s, "%s  %d m  %s", guiaNome, (int)sqrtf(dx * dx + dz * dz), fabsf(a) < .6f ? "ahead" : fabsf(a) > 2.5f ? "behind" : a > 0 ? "left" : "right");
        texto(LARG / 2 - larguraTexto(s) / 2, 108, s);
    }
    if (amigoSeguindo() && !missionActive()) {
        float dx = alvoX - px, dz = alvoZ - pz, a = atan2f(dx, dz) - yaw; a = atan2f(sinf(a), cosf(a));
        sprintf(s, "%s  %d m  %s", programa == 2 ? "Helitours" : programa ? "Comedy club" : "Burger Shot", (int)sqrtf(dx * dx + dz * dz), fabsf(a) < .6f ? "ahead" : fabsf(a) > 2.5f ? "behind" : a > 0 ? "left" : "right");
        texto(LARG / 2 - larguraTexto(s) / 2, 82, s);
    }
}
void vidaTeste(int qual, float *x, float *y, float *z) {
    if (qual < 2) { *x = A[qual].achou || A[qual].segue ? A[qual].x : L[A[qual].lugar].x; *y = A[qual].achou; *z = A[qual].achou || A[qual].segue ? A[qual].z : L[A[qual].lugar].z; }
    else { *x = alvoX; *z = alvoZ; *y = 0; }
}
static const char *DEST = "your marker"; static int marcaX(float *x, float *z) { if (guia > 0 && guiaNome == DEST) { *x = guiaX; *z = guiaZ; return 1; } return 0; } void guiaPoe(float x, float z) { if (guia > 0 && guiaNome == DEST && (x - guiaX) * (x - guiaX) + (z - guiaZ) * (z - guiaZ) < 900) { guia = 0; return; } guia = 1; guiaX = x; guiaZ = z; guiaNome = DEST; } int guiaMarcada(float *x, float *z) { return marcaX(x, z); } /* map of the pause */
static int marcaDest(Marca *m) { if (guia <= 0 || guiaNome != DEST) return 0; *m = (Marca){guiaX, guiaZ, "X", 230, 60, 60}; return 1; }
int guiaLigada(void) { return guia > 0; }
/* for the test bench: the keys that call somebody by the menu of the phone */
u16 phoneKeysTo(int who) { static float w; int i; if ((w -= dtQuadro) > 0) return 0; w = .4f; if (cel == C_FORA) return PAD_UP; if (cel != C_MENU) return 0; if (pagina == P_INICIO) return item ? PAD_UP : PAD_CROSS; for (i = 0; i < 5 + nMore; i++) if (contactWho(i) == who || (who < 0 && i > 4)) break; return item < i ? PAD_DOWN : item > i ? PAD_UP : PAD_CROSS; }

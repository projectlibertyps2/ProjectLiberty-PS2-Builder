/* interiores: porta na calcada; a sala (INTn.DAT) carrega ao entrar e sai da memoria ao sair */
#include "../character/model.h"
#include "stats.h"
extern float M[3][4]; extern int vida, dinheiro, interior;
void cidadeSolta(void);
#define MAXP 220
typedef struct { u32 nv, nt, ntx; float *v; u16 *t; int tex0; float c[3], raio; int miudo; } Ped_;
#include "scene_rooms.h" /* NROOMS: how many rooms there are, with the ones of the cutscenes */
static Ped_ pc[MAXP]; static int npc, nsala, extra[2], dentro = -1, texIds[512], ntexIds, texBase[NROOMS] = {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}; /* uma por sala (eram 13: as salas novas escreviam fora do vetor) */
static u8 *dados, *salaMalha; static int salaNp; static float salaY0; void malhaSala(u8 *base, int np, float y0); static float fx, fy, fz;
#define ALCANCE(q_) ((q_) >= 23 ? 20.f : 9.f) /* ate onde a porta responde (m ao quadrado): clube e hotel tem frente larga */
#define NSALA NROOMS /* 38 a 45: the rooms of the cutscenes of the missions (tools/scene_table.py) */ /* 35 = banco, 36 = central de taxi e 37 = bar do Vlad, feitos para as cenas */ /* 33 = casa do Faustin e 34 = escritorio da U.L. Paper (so para cenas do menu de debug) */ /* 32 = interior do Platypus (so a cena da abertura) */ /* 30 = Maisonette 9, 31 = Bahama Mamas (boates do The Ballad of Gay Tony, Algonquin) */ /* 27 = pub irlandes (Steinway, no Queens, e a esquina de Algonquin), 28 = sede dos Lost (Alderney), 29 = Hercules (Algonquin) */ /* 25 = bar do Vlad (Hove Beach, em frente ao apartamento do Roman), 26 = museu (Libertonian) */ /* 24 = saguao do hotel Majestic (Middle Park) */ /* 23 = clube de comedia (Split Sides, Algonquin), com os stand-ups; */ /* 20 = bar jamaicano (Homebrew Cafe), com bilhar e Massive B; 17 = loja de roupa russa (Hove Beach), 18 e 19 = lojas de roupa; 15 = apartamento de Middle Park East (Algonquin), 16 = apartamento de Alderney City; 13 = (jato do aeroporto, desenhado na cidade), 14 = lanchonete de Hove Beach */ /* 8 = metro, 9 = Perestroika, 10 = apartamento de Algonquin, 11 = (vagao do trem), 12 = central de taxi do Roman (Hove Beach) */
#define SCENE_ROOM (dentro >= 32 && dentro < MROOM) /* rooms made only for a cutscene; from MROOM on they are the ones the missions walk into */
static struct { float x0, x1, y0, y1, portaX, portaY, balcaoX, balcaoY; const char *nome; } INFO[NSALA] = {
    {1.6f, 14.2f, -21.8f, -7.2f, 7.8f, -21.3f, 7.8f, -8.2f, "Burger Shot"},
    {-5.2f, 10.2f, -6.8f, 3.2f, 2.3f, -6.3f, 2.3f, 2.6f, "Cluckin' Bell"},
    {-8.0f, 17.0f, -13.6f, 2.7f, 4.5f, -13.0f, -5.2f, -11.4f, "Memory Lanes"},
    {0, 0, 0, 0, 0, 0, 0, 0, "Roman's apartment"}, {0, 0, 0, 0, 0, 0, 0, 0, "Bohan apartment"}, {0, 0, 0, 0, 0, 0, 0, 0, "Superstar Cafe"}, {0, 0, 0, 0, 0, 0, 0, 0, "hospital"}, {0, 0, 0, 0, 0, 0, 0, 0, "TW@ internet cafe"}, {0, 0, 0, 0, 0, 0, 0, 0, "subway station"}, {0, 0, 0, 0, 0, 0, 0, 0, "Perestroika"}, {0, 0, 0, 0, 0, 0, 0, 0, "Algonquin penthouse"}, {0, 0, 0, 0, 0, 0, 0, 0, "train"}, {0, 0, 0, 0, 0, 0, 0, 0, "Roman's Cab Depot"}, {0, 0, 0, 0, 0, 0, 0, 0, "airport"}, {0, 0, 0, 0, 0, 0, 0, 0, "Diner"}, {0, 0, 0, 0, 0, 0, 0, 0, "Middle Park apartment"}, {0, 0, 0, 0, 0, 0, 0, 0, "Alderney apartment"}, {0, 0, 0, 0, 0, 0, 0, 0, "Russian clothes shop"}, {0, 0, 0, 0, 0, 0, 0, 0, "Clothes shop"}, {0, 0, 0, 0, 0, 0, 0, 0, "Modo"}, {0, 0, 0, 0, 0, 0, 0, 0, "Homebrew Cafe"}, {0, 0, 0, 0, 0, 0, 0, 0, "Gun shop"}, {0, 0, 0, 0, 0, 0, 0, 0, "Gun shop"}, {0, 0, 0, 0, 0, 0, 0, 0, "Split Sides comedy club"}, {0, 0, 0, 0, 0, 0, 0, 0, "Majestic Hotel"}, {0, 0, 0, 0, 0, 0, 0, 0, "Comrades Bar"}, {0, 0, 0, 0, 0, 0, 0, 0, "the Libertonian museum"},
    {0, 0, 0, 0, 0, 0, 0, 0, "Irish pub"}, {0, 0, 0, 0, 0, 0, 0, 0, "the Lost clubhouse"}, {0, 0, 0, 0, 0, 0, 0, 0, "Hercules"}, {0, 0, 0, 0, 0, 0, 0, 0, "Maisonette 9"}, {0, 0, 0, 0, 0, 0, 0, 0, "Bahama Mamas"}, {0, 0, 0, 0, 0, 0, 0, 0, "the Platypus"}, {0, 0, 0, 0, 0, 0, 0, 0, "the mansion"}, {0, 0, 0, 0, 0, 0, 0, 0, "the office"}, {0, 0, 0, 0, 0, 0, 0, 0, "the bank"}, {0, 0, 0, 0, 0, 0, 0, 0, "the taxi depot"}, {0, 0, 0, 0, 0, 0, 0, 0, "Comrades Bar"}
};
#define SALA_BAR (dentro == 20 || dentro == 25 || (dentro >= 27 && dentro < 32))
extern int cenaN, cenaMundo; int salaCena; /* a cena do apartamento do Roman (menu de debug): a sala 3 com os moveis da cena */
#define SALA_SHOW (dentro == 9 || dentro == 23 || (dentro == 3 && salaCena) || SCENE_ROOM || (cenaN && !cenaMundo && dentro >= 0))
/* salas com mapa de piso: altura em cm por celula, -32768 movel, -32767 parede ou fora */
static struct { float x0, y0, cel; int w, h; float sx, sy, sz, px, py; int portas; } *nav; static s16 *navA; static s16 *navH; static int ngente; static float *gente; static float lugar_[4]; /* posicao e giro da sala na cidade */
static void navCamada(void) { if (dentro == 31 && nav) { navH = py < 6 ? navA + nav->w * nav->h : navA; INFO[31].balcaoX = px > 18 ? 32.7f : 6.5f; INFO[31].balcaoY = px > 18 ? .7f : -2.4f; } } /* Bahama Mamas: a escada passa por cima da propria saida (duas camadas de piso) e ha dois balcoes */
static int navL = 1; /* floors one over the other: each has its layer of heights and the one nearest to who asks counts */
static int navEm(float x, float y) { int i = (int)floorf((x - nav->x0) / nav->cel), j = (int)floorf((y - nav->y0) / nav->cel); if (i < 0 || j < 0 || i >= nav->w || j >= nav->h) return -32767; i += j * nav->w; if (navL > 1) { int k, m = -32767, y_ = (int)(py * 100), md = 260; for (k = 0; k < navL; k++) { int h = navA[k * nav->w * nav->h + i], d = h > y_ ? h - y_ : y_ - h; if (h > -32767 && d < md) { md = d; m = h; } } return m; } return navH[i]; }
static int navCabe(float x, float y, float z) { int k; for (k = 0; k < 8; k++) { int h = navEm(x + sinf(k * PI / 4) * .2f, y + cosf(k * PI / 4) * .2f); if (h <= -32767 || fabsf(h * .01f - z) > (dentro == 8 ? 1.4f : .5f)) return 0; } return navEm(x, y) > -32767; }
/* atendentes e clientes, em metros locais */
static float escurece;
typedef struct { float x, y, assento, piso, r; u32 tipo; } Lugar; static Lugar *lug; static int nlug;
static const struct { int sala, mod; float x, y, r, fala; } GENTE[] = { /* de pe e conversando; quem senta e quem atende vem do SALAS.DAT */
    {27, 3, .9f, 10.3f, 1.57f, 1}, {27, 2, 2.1f, 10.3f, -1.57f, 2}, {29, 3, 4.9f, -3.6f, 1.57f, 1}, {29, 2, 6.1f, -3.6f, -1.57f, 2}, /* bares */
    {30, 10, -4.6f, 2.2f, 1.57f, 1}, {30, 8, -3.4f, 2.2f, -1.57f, 2}, {30, 7, 1.6f, 2.4f, PI, 1}, {31, 9, .6f, 2.4f, 1.57f, 1}, {31, 8, 1.8f, 2.4f, -1.57f, 2}, {31, 10, 31.4f, -2.2f, 1.57f, 1}, {31, 3, 32.5f, -2.2f, -1.57f, 2}, /* boates */
    {0, 2, 9.6f, -9.9f, PI, 0}, {0, 3, 4.2f, -15.5f, 1.57f, 1}, {0, 2, 5.4f, -15.5f, -1.57f, 2},
    {1, 3, 3.9f, .9f, PI, 0}, {1, 2, -3.0f, -2.5f, 1.57f, 1}, {1, 3, -1.8f, -2.5f, -1.57f, 2},
    {2, 2, -6.4f, -13.9f, 0, 0}, {2, 3, 1.0f, -0.6f, 1.57f, 1}, {2, 2, 2.3f, -0.6f, -1.57f, 2},
    {9, 3, -1.7f, -2.3f, 1.57f, 1}, {9, 10, -.5f, -2.3f, -1.57f, 2}, {9, 9, 3.4f, -5.2f, PI, 0}, {9, 7, -2.6f, -6.6f, PI, 0}, /* Perestroika: conversa na pista e gente vendo o show */
};
/* portas de rua: PORTAS.DAT (salas) e NAV8.DAT (estacoes) */
static struct { int qual, achou; float ax, az, x, y, z, lx, ly, lz, giro, ay, fora, ix, iy, nx, ny; int esc; } P[128]; /* esc: 0 falta procurar a escada do metro, 1 achou, -1 nao tem */
static int NP, NQ, nMetro; /* NP: the doors anybody may use, that the map and the phone list; from there to NQ: the ones of the missions, that open only while the story runs */ int storyOn(void); static int doorsNow(void) { return storyOn() ? NQ : NP; } static float maisM[43 * 6];
int salaMedo(void); static void sentaTodos(void); static void sentados(void); static const char *aviso_ = ""; static float tAviso; /* nunca nulo: o PS2 cai ao ler o endereco 0 (o PCSX2 nao) */ static int saiuDe;
#define NF 11 /* 0 burger, 1 cluckin, 2 boliche, 3 vendedor, 4 enfermeira, 5 medico, 6 atendente do TW@, 7 paciente, 8 vendedor da Perseus, 9 e 10 vendedoras das lojas de roupa */
static Modelo funcM[NF]; static Pose pose_[8]; static int CF[NF][3], temFunc[NF]; static Late staff[NF]; static u8 staffBad[NF];
/* r88: the staff of a room is read when the room opens and leaves with it; only the man of the carts stays */
static Modelo *staffM(int i) { static const char *cl[] = {"idle", "conversa1", "conversa2"}; int k; if (staff[i].est != 2 && !staffBad[i] && !lateNow(&staff[i])) staffBad[i] = 1; if (funcM[i].ncl && !(CF[i][0] | CF[i][1] | CF[i][2])) for (k = 0; k < 3; k++) CF[i][k] = modeloClipe(&funcM[i], cl[k]); return &funcM[i]; }
#define FUNC(i) (*staffM(i))
static void staffDrop(void); static void staffLeave(void) { int i; staffDrop(); memset(staffBad, 0, sizeof staffBad); for (i = 0; i < NF; i++) if (i != 3) lateDrop(&staff[i]); { void animLarga(const char *); animLarga("FUNC4A.DAT"); } }
static const s8 QUEM[NSALA][6] = {{0}, {0}, {0}, {0}, {0}, {3, 2, 7, 3, 2, 7}, {4, 7, 5, 4, 7, 3}, {6, 2, 3, 7, 2, 3}, {2, 7, 3, 2, 7, 3}, {3, 2, 7, 5, 2, 7}, {0}, {0}, {0}, {0}, {3, 7, 2, 3, 7, 2}, {0}, {0}, {0}, {0}, {0}, {0}, {0}, {0}, {3, 2, 7, 5, 2, 7}, {7, 2, 3, 7, 5, 2}, {3, 7, 2, 3, 2, 7}, {2, 7, 3, 5, 2, 7}, {2, 7, 3, 2, 7, 3}, {2, 7, 2, 3, 2, 7}, {3, 2, 7, 3, 2, 7}, {3, 2, 7, 3, 2, 7}, {3, 2, 7, 3, 2, 7}};
static void lostInicia(void), lostLeave(void); static float lostRaiva;
void interioresInicia(void) {
    int i, k;
    {   u8 *d = leTudo("PORTAS.DAT"); float *q; if (d) for (k = *(int *)d, q = (float *)(d + 4); k > 0 && NP < 48; k--, q += 13, NP++) { if (*(int *)q >= MROOM) { NP--; continue; } /* sala, fora (x y z), rumo, sala (x y z giro), dentro (x y), direcao para fora */
            P[NP].qual = *(int *)q; P[NP].ax = q[1]; P[NP].ay = q[2]; P[NP].az = q[3]; P[NP].fora = q[4]; P[NP].lx = q[5]; P[NP].ly = q[6]; P[NP].lz = q[7]; P[NP].giro = q[8]; P[NP].ix = q[9]; P[NP].iy = q[10]; P[NP].nx = q[11]; P[NP].ny = q[12];
            if (P[NP].qual == 4) { P[NP].ax = 743.5f; P[NP].az = -830.6f; P[NP].ay = 10; P[NP].fora = -PI / 2; }
            if (P[NP].qual == 18) { P[NP].ix = -.4f; P[NP].iy = -5.3f; P[NP].nx = 0; P[NP].ny = -1; } /* Perseus: a porta da vitrine (o vao gravado ficava dentro da parede e nao dava para sair) */ /* falta a fachada de Bohan no mapa: a porta fica na calcada em frente */
        } free(d); }
    {   u8 cab[44 + 24 * 60] __attribute__((aligned(16))); float *q = (float *)(cab + 44); int n; memset(cab, 0, sizeof cab); if (lePedaco("NAV8.DAT", 0, sizeof cab, cab)) { n = *(int *)(cab + 40); nMetro = n; if (n > 60) nMetro = 60; memcpy(maisM, q + 17 * 6, (nMetro > 17 ? nMetro - 17 : 0) * 24); for (k = 0; k < n && k < 17 && NP < 64; k++, q += 6) { P[NP].qual = 8; P[NP].ax = q[0]; P[NP].az = q[1]; P[NP].ay = 1e9f; NP++; } } }
    if (NP < 64) { P[NP].qual = 10; P[NP].ax = -271.8f; P[NP].az = -909.2f; P[NP].ay = 18.5f; P[NP].fora = PI; P[NP].ix = 8.46f; P[NP].iy = -9.4f; P[NP].nx = 0; P[NP].ny = -1; NP++; } /* cobertura: entra pela porta da frente do predio (a varanda com escada, em frente a vaga) e sai do elevador; antes era um quintal nos fundos e a porta da sacada */
    { int m_; for (m_ = 17; m_ < nMetro && NP < 96; m_++) { P[NP].qual = 8; P[NP].ax = maisM[(m_ - 17) * 6]; P[NP].az = maisM[(m_ - 17) * 6 + 1]; P[NP].ay = 1e9f; NP++; } } /* as outras entradas de cada estacao */
    { u8 *d = leTudo("PORTAS.DAT"); float *q; NQ = NP; if (d) for (k = *(int *)d, q = (float *)(d + 4); k > 0 && NQ < 128; k--, q += 13) if (*(int *)q >= MROOM && *(int *)q < NROOMS) { P[NQ].qual = *(int *)q; P[NQ].ax = q[1]; P[NQ].ay = q[2]; P[NQ].az = q[3]; P[NQ].fora = q[4]; P[NQ].lx = q[5]; P[NQ].ly = q[6]; P[NQ].lz = q[7]; P[NQ].giro = q[8]; P[NQ].ix = q[9]; P[NQ].iy = q[10]; P[NQ].nx = q[11]; P[NQ].ny = q[12]; NQ++; } free(d); }
    { static const char *n_[] = {MROOM_NAMES}; for (k = MROOM; k < NROOMS; k++) INFO[k].nome = n_[k - MROOM]; }
    for (i = 0; i < NF; i++) { static char f_[NF][2][16]; u32 arqTamanho(const char *); sprintf(f_[i][0], "FUNC%d.DAT", i); sprintf(f_[i][1], "FUNC%dA.DAT", i); staff[i].m = &funcM[i]; staff[i].file = f_[i][0]; staff[i].anim = f_[i][1]; temFunc[i] = arqTamanho(f_[i][0]) > 0; }
    FUNC(3); /* the man of the street carts: always */
}
static struct { float x, y, z, r; } *carrinho; static int ncar_, perto_[2] = {-1, -1};
/* maquinas de refrigerante do mapa (bm_vend_soda1/2 do GTA IV): x, altura, z */
static const float MAQ[][3] = {{896.05f, 27.62f, -900.40f}, {895.98f, 27.59f, -926.57f}, {1934.32f, 16.52f, -249.49f}, {1995.89f, 22.48f, 226.36f}, {-847.43f, 23.96f, -1055.90f}, {-883.20f, 25.79f, -833.09f}, {-882.78f, 30.43f, -834.15f}, {-881.47f, 39.71f, -826.58f}, {-882.78f, 35.07f, -834.15f}, {-799.79f, 28.08f, -875.54f}, {-800.30f, 42.05f, -882.08f}, {-799.33f, 32.75f, -874.48f}, {-799.33f, 37.38f, -874.48f}, {547.93f, 17.64f, 1080.73f}, {552.72f, 5.77f, 1114.99f}, {556.44f, 17.64f, 1104.26f}, {528.88f, 10.84f, 1073.10f}, {580.58f, 17.64f, 1083.25f}, {598.93f, 10.84f, 1089.51f}, {573.23f, 17.64f, 1058.35f}, {575.79f, 5.77f, 1047.60f}, {207.25f, 14.68f, 380.99f}, {206.15f, 14.68f, 380.99f}, {294.55f, 20.81f, 354.54f}, {294.51f, 20.81f, 341.31f}, {295.65f, 20.81f, 354.54f}, {302.70f, 14.80f, 340.30f}, {302.70f, 14.77f, 355.41f}, {211.19f, 15.38f, 419.29f}, {209.17f, 3.12f, -537.04f}, {207.92f, 3.12f, -537.04f}, {203.05f, 3.12f, -591.98f}, {271.51f, 3.12f, -586.36f}, {271.51f, 3.12f, -585.15f}, {-483.64f, 4.76f, 608.59f}, {-486.38f, 16.06f, 605.24f}, {-486.38f, 12.33f, 603.13f}, {-486.38f, 8.63f, 605.82f}, {-486.38f, 4.79f, 605.24f}, {-453.07f, 4.77f, 644.20f}, {-423.11f, 4.76f, 604.67f}, {-486.38f, 12.33f, 576.37f}, {-486.38f, 4.79f, 571.18f}, {-486.38f, 8.63f, 572.58f}, {-486.38f, 16.06f, 570.32f}, {-472.06f, 4.76f, 287.09f}, {-553.25f, 4.77f, 419.11f}, {-537.51f, 4.99f, 425.57f}, {-537.46f, 4.99f, 423.25f}, {-486.58f, 4.77f, 499.13f}, {-486.58f, 4.76f, 496.79f}, {-489.01f, 4.95f, 425.59f}, {-489.01f, 4.95f, 423.25f}, {-391.19f, 4.61f, 499.48f}, {-423.11f, 4.77f, 486.73f}};
#define NMAQ (int)(sizeof MAQ / sizeof MAQ[0])
void maquinaPos(int k, float *x, float *y, float *z) { *x = MAQ[k][0]; *y = MAQ[k][1]; *z = MAQ[k][2]; } /* teste */
static int maquinaPerto(void) { int k; for (k = 0; k < NMAQ; k++) { float dx = MAQ[k][0] - px, dz = MAQ[k][2] - pz; if (dx * dx + dz * dz < 1.7f * 1.7f && fabsf(MAQ[k][1] - py) < 2.2f) return k; } return -1; }
static void vendedorLugar(int i, float *x, float *z) { *x = carrinho[i].x + sinf(carrinho[i].r) * 1.05f; *z = carrinho[i].z + cosf(carrinho[i].r) * 1.05f; }
static int vendedoresAnda(u16 novo, int aPe, int vez) {
    int i, k;
    if (!carrinho) {
        static int tentou; if (tentou) return 0;
        tentou = 1; u8 *d = leTudo("CACHORRO.DAT"); if (!d) return 0;
        ncar_ = *(u32 *)d; carrinho = (void *)(d + 16);
    }
    if (vez % 15 == 0) {
        float m0 = 45 * 45, m1 = 45 * 45; perto_[0] = perto_[1] = -1;
        for (k = 0; k < ncar_; k++) {
            float dx = carrinho[k].x - px, dz = carrinho[k].z - pz, d2 = dx * dx + dz * dz;
            if (d2 < m0) { m1 = m0; perto_[1] = perto_[0]; m0 = d2; perto_[0] = k; } else if (d2 < m1) { m1 = d2; perto_[1] = k; }
        }
    }
    if (!aPe || !(novo & PAD_TRIANGLE)) return 0;
    if (maquinaPerto() >= 0) { /* Sprunk: $1, um pouco de vida */
        if (dinheiro < 1) aviso_ = "Not enough money";
        else if (vida >= 100) aviso_ = "You are not thirsty";
        else { dinheiro -= 1; vida += 20; if (vida > 100) vida = 100; aviso_ = "Sprunk: +20 health"; som("dinheiro", 70); { void gestoBebe(void); gestoBebe(); } }
        tAviso = 2.5f; return 1;
    }
    for (i = 0; i < 2; i++) {
        if ((k = perto_[i]) < 0) continue;
        float dx = carrinho[k].x - px, dz = carrinho[k].z - pz;
        if (dx * dx + dz * dz > 2.6f * 2.6f || fabsf(carrinho[k].y - py) > 2.5f) continue;
        if (dinheiro < 3) aviso_ = "Not enough money";
        else if (vida >= 100) aviso_ = "You are not hungry";
        else { dinheiro -= 3; vida += 40; if (vida > 100) vida = 100; aviso_ = "Hot dog: +40 health"; fala(10, 2, 2, 3); gestoCome(); }
        tAviso = 2.5f; return 1;
    }
    return 0;
}
int temVendedor(void) { return temFunc[3]; }
void vendedorPoe(float x, float y, float z, float r, float dt) { static Pose p_ __attribute__((aligned(16))); p_.sobre = -1; poseToca(&p_, CF[3][0], dt, 1, staffM(3)); modeloPose(staffM(3), &p_); p_.temPose = 1; modeloDesenha(staffM(3), &p_, x, y, z, r); }
void vendedoresDesenha(void) {
    int i; static u32 antes; u32 ag = ciclos(); float dt = antes ? (ag - antes) / 294912000.0f : 0; antes = ag; if (dt > .1f) dt = .1f;
    if (!carrinho || !temFunc[3]) return;
    for (i = 0; i < 2; i++) {
        int k = perto_[i]; if (k < 0) continue;
        float x, z, y; vendedorLugar(k, &x, &z); y = chao(x, z, carrinho[k].y + 1.5f); if (y < -1e8) y = carrinho[k].y;
        Pose *s = &pose_[i]; s->sobre = -1; poseToca(s, CF[3][0], dt, 1, staffM(3)); modeloPose(staffM(3), s); s->temPose = 1;
        modeloDesenha(staffM(3), s, x, y, z, carrinho[k].r + PI);
    }
}
Modelo *funcionario(int i, int *clipes) { Modelo *m; if (!temFunc[i] || !lateStep(&staff[i])) return 0; m = staffM(i); memcpy(clipes, CF[i], sizeof CF[i]); return m; } void funcionarioSolta(int i) { lateDrop(&staff[i]); } /* in the street: a little each frame */
int salaFalha = -1; /* teste: por que a sala nao abriu (1 mapa de piso, 2 malha) */
/* a sala em duas partes: as texturas passam por uma janela de 256 KB direto para a VRAM e so a malha fica na memoria (bloco continuo bem menor) */
static u8 *geo_[40], *salaResto; static int nGeo; int salaErro; static void geoSolta(void) { while (nGeo) free(geo_[--nGeo]); }
static u8 *salaLe(const char *nome, int base) {
    u32 arqTamanho(const char *); int leParte(const char *, u32, u32, u8 *); u32 tam = arqTamanho(nome), cur = 32, wOff = 0, wLen = 0, j; u8 *w, *d; u32 *cabL;
    if (tam < 64 || !(w = memalign(64, 262144 + 2048))) return 0;
    if (!leParte(nome, 0, 2048, w)) goto falha; cabL = (u32 *)w; { static u32 cb_[8]; memcpy(cb_, cabL, 32); cabL = cb_; } wLen = tam < 2048 ? tam : 2048;
    for (j = 0; j < cabL[7] && ntexIds < 512; j++) {
        if (cur + sizeof(TexD) > wOff + wLen || cur + ((sizeof(TexD) + ((TexD *)(w + cur - wOff))->w * ((TexD *)(w + cur - wOff))->h / 2 + 15) & ~15) > wOff + wLen) {
            espera(); wOff = cur & ~2047u; wLen = tam - wOff < 262144 ? tam - wOff : 262144; if (!leParte(nome, wOff, wLen, w)) goto falha; }
        TexD *x = (TexD *)(w + cur - wOff); u32 sz = (sizeof(TexD) + x->w * x->h / 2 + 15) & ~15; if (cur + sz > wOff + wLen) goto falha;
        x->id = base + j; texIds[ntexIds++] = x->id; texPega(x); manda(); cur += sz;
    }
    /* a malha vai em blocos pequenos: num bloco so, o hospital (3,8 MB), o Perestroika (3,2) e a Modo (2,9) nao cabiam na memoria picada depois de um
       tempo na rua, e o jogo voltava para fora. O endereco de cada lote passa a apontar para o bloco dele */
    espera(); if (cur + 32 > wOff + wLen || wOff + wLen < tam) { wOff = cur & ~2047u; wLen = tam - wOff < 262144 ? tam - wOff : 262144; if (!leParte(nome, wOff, wLen, w)) goto falha; }
    { u32 c_[2], nl = 0, tab, i, fim_; Parte *q; Lote *L; memcpy(c_, w + cur - wOff, 8); fim_ = cur + 32 + c_[0]; q = (Parte *)(w + cur - wOff + 32); if (c_[1] * 16 + 32 > wLen - (cur - wOff)) goto falha;
      for (i = 0; i < c_[1]; i++) if (q[i].ini + q[i].n > nl) nl = q[i].ini + q[i].n;
      tab = c_[1] * 16 + nl * 32; if (tab + 32 > wLen - (cur - wOff) || !(d = memalign(64, 64 + tab))) goto falha;
      memcpy(d, cabL, 32); ((u32 *)d)[7] = 0; memcpy(d + 32, w + cur - wOff, 32 + tab); free(w); w = 0; L = (Lote *)(d + 64 + c_[1] * 16);
      for (i = 0; i < nl; ) {
          u32 a_ = L[i].off, j, z = 0, f0, f1; for (j = i; j < nl; j++) { u32 e = j + 1 < nl ? L[j + 1].off : c_[0]; if (e - a_ > 184320 && j > i) break; z = e; }
          f0 = (cur + 32 + a_) & ~2047u; f1 = cur + 32 + z; u8 *g = nGeo < 40 ? memalign(64, (f1 - f0 + 2047) & ~2047u) : 0; if (!g) { salaErro = 1; goto falhaD; } geo_[nGeo++] = g; if (!leParte(nome, f0, f1 - f0, g)) { salaErro = 2; goto falhaD; }
          for (; i < j; i++) L[i].off = (u32)g + (cur + 32 + L[i].off - f0) - (u32)(d + 64);
      }
      salaResto = 0; if (fim_ < tam) { u32 f0 = fim_ & ~2047u; u8 *g = nGeo < 40 ? memalign(64, (tam - f0 + 2047) & ~2047u) : 0; if (!g) { salaErro = 1; goto falhaD; } geo_[nGeo++] = g; if (!leParte(nome, f0, tam - f0, g)) { salaErro = 2; goto falhaD; } salaResto = g + (fim_ - f0); } }
    return d; /* sem texturas no cabecalho: ja estao na VRAM */
falhaD: free(d); geoSolta();
falha: espera(); free(w); { int i; for (i = 0; i < ntexIds; i++) texSolta(texIds[i]); ntexIds = 0; } return 0;
}
static int salaAbre_(int q);
extern const char *cargaLugar; const char *zonaNome(float, float);
static int salaAbre(int q) { int abriu = !cargaAtiva(), r; if (abriu) { if (q < 32 || q >= MROOM) cargaLugar = INFO[q].nome; cargaInicia(0); } r = salaAbre_(q); if (!r) { static char b_[48]; sprintf(b_, "Door failed (room %d, error %d/%d)", q, salaFalha, salaErro); aviso_ = b_; tAviso = 6; atualiza(); enche(); } if (abriu) cargaFim(); return r; }
static int salaAbre_(int q) {
    char nome[24]; int i; u32 k, j; u8 *p; sprintf(nome, q == 3 && salaCena ? "INT3C.DAT" : "INT%d.DAT", q);
    cidadeSolta(); /* memoria inteira livre para a sala */
    free(nav); nav = 0; { static int lote = -1; if (lote < 0) { lote = texNovo(); for (i = 1; i < 256; i++) texNovo(); } texBase[q] = lote; } ntexIds = 0;
    dados = salaLe(nome, texBase[q]); if (!dados) { void carrosModelosLivres(void), pedsModelosLivres(void); carrosModelosLivres(); pedsModelosLivres(); dados = salaLe(nome, texBase[q]); } /* a sala grande primeiro, no maior espaco livre; se a memoria estiver picada pelos modelos da rua, eles saem e tenta de novo */
    free(nav); nav = 0; if (q >= 3) { sprintf(nome, "NAV%d.DAT", q >= 32 && q < MROOM ? 3 : q); nav = leTudo(nome); if (!nav) { salaFalha = 1; free(dados); dados = 0; geoSolta(); for (i = 0; i < ntexIds; i++) texSolta(texIds[i]); ntexIds = 0; return 0; } { navL = nav->portas >> 16; if (navL < 1) navL = 1; nav->portas &= 0xffff; } { u8 *g_ = (u8 *)(nav + 1) + nav->portas * 24; ngente = *(int *)g_; gente = (float *)(g_ + 4); navH = navA = (s16 *)(gente + ngente * 3); }
        INFO[q].x0 = nav->x0; INFO[q].x1 = nav->x0 + nav->w * nav->cel; INFO[q].y0 = nav->y0; INFO[q].y1 = nav->y0 + nav->h * nav->cel; INFO[q].portaX = nav->sx; INFO[q].portaY = nav->sy; INFO[q].balcaoX = nav->px; INFO[q].balcaoY = nav->py; sprintf(nome, q == 3 && salaCena ? "INT3C.DAT" : "INT%d.DAT", q); }
    if (!dados) { u32 arqTamanho(const char *); u32 tm_ = arqTamanho(nome); void *t_ = tm_ ? memalign(64, tm_ + 2048) : 0; salaFalha = 2 + (tm_ ? 0 : 10) + (t_ ? 0 : 20); free(t_); return 0; } salaFalha = 0;
    u32 *cab = (u32 *)dados; p = dados + 32; npc = 0; nsala = cab[1]; extra[0] = extra[1] = -1; /* ntexIds: ja vem do salaLe */
    /* so uma sala por vez: todas usam os mesmos numeros de textura (o lote e criado antes do salaLe) */
    for (j = 0; j < cab[7] && ntexIds < 512; j++) { TexD *x = (TexD *)p; x->id = texBase[q] + j; texIds[ntexIds++] = x->id; p += texPega(x); manda(); }
    { u32 *c_ = (u32 *)p; salaNp = c_[1]; salaY0 = ((float *)c_)[3]; salaMalha = p + 32; salaColisao(salaMalha, salaNp, salaY0); { Parte *q_ = (Parte *)salaMalha; int w_; for (w_ = 0; w_ < salaNp; w_++) q_[w_].tex += texBase[q]; } p = salaResto; }
    for (i = 0; i < (int)cab[0]; i++) {
        if (i > 0 && i <= 2) extra[i - 1] = npc;
        for (k = 0; k < cab[1 + i] && npc < MAXP; k++) {
            u32 *h = (u32 *)p; Ped_ *m = &pc[npc++]; m->nv = h[0]; m->nt = h[1]; m->v = (float *)(p + 16); m->t = (u16 *)(m->v + m->nv * 6); m->tex0 = texBase[q]; m->miudo = h[3];
            {   float a_[3] = {1e9, 1e9, 1e9}, b_[3] = {-1e9, -1e9, -1e9}; int e; u32 w; /* esfera que envolve o pedaco, para nao desenhar o que a camera nao ve */
                for (w = 0; w < m->nv; w++) for (e = 0; e < 3; e++) { float x = m->v[w * 6 + e]; if (x < a_[e]) a_[e] = x; if (x > b_[e]) b_[e] = x; }
                for (m->raio = 0, e = 0; e < 3; e++) { m->c[e] = (a_[e] + b_[e]) / 2; m->raio += (b_[e] - a_[e]) * (b_[e] - a_[e]) / 4; } m->raio = sqrtf(m->raio); }
            p = dados + ((((u8 *)(m->t + m->nt * 4) - dados) + 15) & ~15);
        }
    }
    espera(); if (q == 5) { RAIO_HD = 0; atualiza(); RAIO_HD = 0; enche(); } /* cafe: a rua volta so na versao simples, para as janelas */
    return 1;
}
enum { V_NADA, V_CHEGA, V_ABRE, V_VIAGEM, V_FIM }; static int trem; static float tTrem, tremLado; static u8 *tremD, *tremM; static int tremNp; static float tremY0; void malhaTrem(u8 *base, int np, float y0, const float *W);
static void clubClose(void);
static void salaFecha(void) {
    int i; espera(); clubClose(); staffLeave(); lostLeave(); free(tremD); tremD = tremM = 0; trem = V_NADA;
    for (i = 0; i < ntexIds; i++) texSolta(texIds[i]);
    salaColisao(0, 0, 0); free(dados); dados = 0; geoSolta(); npc = ntexIds = 0;
}
static float piso(float x, float y) { if (nav && dentro >= 3) { int h = navEm(x, y); return h > -32767 ? h * .01f : py; } return dentro == 2 && y < -8.6f && x > -3.5f ? .4f : 0; }
/* ---- cardapio */
int showAndaSala(float dt, u16 novo, int aPe); int showAtivo(void), showParte(void); const char *showDica(void);
static int cardapio = -1, vitrine = -1; /* vitrine: a arara escolhida (confirma a compra) */
static const struct { s8 sala, roupa; s16 preco; float x, y; const char *nome; } ARARA[] = { /* araras e prateleiras das lojas (posicoes do MLO); cada uma tem uma roupa */
    {17, 2, 75, -3.6f, 3.0f, "Green puffer jacket"}, {17, 12, 120, 3.3f, -1.2f, "Striped tracksuit"}, {17, 13, 120, 3.3f, -2.2f, "Red tracksuit"}, {17, 14, 150, -6.9f, 4.6f, "Black puffer jacket"}, {17, 15, 90, -4.5f, 4.9f, "Grey jacket"}, {17, 16, 90, -1.6f, 4.9f, "Brown jacket"}, {17, 17, 60, 2.1f, -1.7f, "Camo pants"}, {17, 18, 35, -6.6f, -1.2f, "Soviet ushanka"}, {17, 19, 25, -6.6f, -2.2f, "Russian cap"},
    {18, 4, 450, 4.3f, -1.9f, "Black suit, red tie"}, {18, 5, 480, 4.3f, 1.8f, "Grey suit, lilac tie"}, {18, 6, 520, -2.9f, -1.4f, "Dark suit, burgundy tie"}, {18, 7, 400, 1.5f, -1.4f, "Charcoal suit"},
    {19, 8, 180, 4.7f, 1.8f, "Tan sweater"}, {19, 9, 190, -5.5f, -.2f, "Grey sweater"}, {19, 10, 210, -.2f, -4.1f, "Blue knit and jeans"}, {19, 11, 240, 6.9f, -7.7f, "Shirt and chinos"}, {19, 0, 95, 1.5f, -4.1f, "Plaid shirt and jeans"},
    {6, 1, 0, -6.0f, -8.0f, "Doctor's scrubs (locker)"}}; /* a roupa de medico fica no armario do hospital */
static int arara(void) { int k, m = -1; float md = 1.5f * 1.5f; { float a = px - INFO[dentro].portaX, b = pz + INFO[dentro].portaY; if (a * a + b * b < 1.7f) return -1; } /* na porta, o triangulo sai (na Perseus a arara ao lado tomava o botao) */ for (k = 0; k < (int)(sizeof ARARA / sizeof *ARARA); k++) if (ARARA[k].sala == dentro) { float dx = px - ARARA[k].x, dz = pz + ARARA[k].y, d = dx * dx + dz * dz; if (d < md) { md = d; m = k; } } return m; }
int roupasMenu(void), roupasAbre(int loja), roupasAnda(float dt, float rx, u16 novo), roupaCasa(void); void roupasDesenha(float e); /* outfits.c */
static const struct { s8 sala; float x, y, zMin; } ARMARIO[] = {{3, .2f, 3.5f, -9}, {4, 2.8f, 1.95f, -9}, {10, 17.4f, -1.7f, -9}, {15, -15.9f, -1.9f, -9}, {16, -5.1f, -.1f, 3}}; /* o armario de cada casa (posicoes do MLO; em Hove Beach, a comoda; em Middle Park East, a estante ao lado da cama) */
int armarioDe(int sala, float *x, float *y) { int k; for (k = 0; k < 5; k++) if (ARMARIO[k].sala == sala) { *x = ARMARIO[k].x; *y = ARMARIO[k].y; return 1; } return 0; }
int salaParede(float x, float y) { return navEm(x, y) == -32767; }
int interiorCabe(float x, float z) { int h = navEm(x, -z); return h > -32767 && navCabe(x, -z, h * .01f); }
static int armario(void) { int k; for (k = 0; k < 5; k++) if (ARMARIO[k].sala == dentro && py > ARMARIO[k].zMin) { float dx = px - ARMARIO[k].x, dz = pz + ARMARIO[k].y; float bx = px - INFO[dentro].balcaoX, bz = pz + INFO[dentro].balcaoY, d = dx * dx + dz * dz, b = bx * bx + bz * bz; if (d < 1.7f * 1.7f) return b >= 2.6f || sqrtf(d) + .35f < sqrtf(b); } return 0; } /* a cama e o armario ficam lado a lado: vale o que estiver mais perto (o armario tomava o Triangulo e ninguem dormia) */
static void roupasCamera(void) { /* de frente para ele, do lado em que ha mais espaco; ele fica a esquerda do painel */
    static float r_; static int era; int k, j; float m = -1; if (!era) { for (k = 0; k < 12; k++) { float a = rumo + k * PI / 6, d = 0; for (j = 1; j <= 12; j++) { if (navEm(px + sinf(a) * j * .2f, -(pz + cosf(a) * j * .2f)) <= -32767) break; d = j * .2f; } if (d > m + .3f) { m = d; r_ = a; } } rumo = r_; }
    era = roupasMenu(); if (!era) return; { float q = -.75f; cx = px + sinf(r_) * 2.5f + cosf(r_) * -q; cz = pz + cosf(r_) * 2.5f - sinf(r_) * -q; cy = py + 1.25f; yaw = r_ + PI; pit = -.12f; } }
int persRoupa(int n); /* player.c: veste ROUPAnn.DAT (n < 0: a roupa original) */
static const struct { const char *nome; int preco, cura; } COMIDA[2][3] = {
    {{"Heart Stopper", 9, 100}, {"Bleeder Burger", 5, 45}, {"eCola", 2, 15}},
    {{"Fowlburger", 9, 100}, {"Cluckin' Little Meal", 5, 45}, {"Sprunk", 2, 15}},
};
/* ---- boliche */
enum { B_NAO, B_MIRA, B_FORCA, B_ROLA, B_CONTA, B_FIM, B_REAGE };
int cartao(int k, float x, float y, float w, float h, u32 rgba), arte(int q, int k); void titulo(float x, float y, float e, u32 rgba, const char *t); float larguraTitulo(const char *t); void medidor(float x, float y, float w, float v, int n, int ruim), dicaMeio(float y, float s, const char *q);
enum { C_LOGO, C_STRIKE, C_SPARE, C_GUTTER, C_SPLIT, C_TURKEY, C_HOT, C_KINGPIN, C_300 }; /* the screens of the alley, in the order of BOWL.DAT */
static int cartaN = -1, seguidos, novos_, nStrike, nSpare, bateuP, fundo_, canaleta_, reage_; static float cartaT, maquina = 9, camY; /* maquina: s since the pin setter started to bring the pins down */
static int jogo = B_NAO, bola, quadro_, lances[24], nl, emPe;
static u8 jaCaido[10]; /* derrubados na bola anterior: fora do jogo */
static float bx, by, bvx, bvy, bcurva, forca, tJogo, girou, bx0_;
static struct { float x, y, vx, vy, queda, dir; int caiu; } pino[10];
#define PISTA 9.70f
#define FALTA 3.3f
#define PINOS 19.6f
static void arma_(int todos) {
    int i = 0, l, k;
    for (l = 0; l < 4; l++) for (k = 0; k <= l; k++, i++) {
        novos_ = todos; jaCaido[i] = !todos && pino[i].caiu; if (jaCaido[i]) continue;
        pino[i].x = PISTA + (k - l * .5f) * .31f; pino[i].y = PINOS + l * .27f; pino[i].vx = pino[i].vy = pino[i].queda = 0; pino[i].caiu = 0;
    }
    bx = PISTA; by = FALTA; bvx = bvy = bcurva = girou = 0;
}
/* r88: a game against the friend of the mission (michelle1): the two take turns, frame by frame, each with a score; hers is the same ball and the same pins, thrown with an aim that varies */
int storyFriend(void), storyMiniWants(void); void storyMiniStart(void), storyMiniEnd(int result); const char *storyFriendName(void); static int duel, herTurn, herDone; static struct { int l[24], nl, q, b, e, s; } other_; static void arma_(int);
static void sides(void) { int k, v; for (k = 0; k < 24; k++) { v = lances[k]; lances[k] = other_.l[k]; other_.l[k] = v; } v = nl; nl = other_.nl; other_.nl = v; v = quadro_; quadro_ = other_.q; other_.q = v; v = bola; bola = other_.b; other_.b = v; v = emPe; emPe = other_.e; other_.e = v; v = seguidos; seguidos = other_.s; other_.s = v; herTurn ^= 1; }
static int placar(int *jogados) {
    int i = 0, f, s = 0;
    for (f = 0; f < 10 && i < nl; f++) {
        if (lances[i] == 10) { s += 10 + (i + 1 < nl ? lances[i + 1] : 0) + (i + 2 < nl ? lances[i + 2] : 0); i++; }
        else if (i + 1 < nl && lances[i] + lances[i + 1] == 10) { s += 10 + (i + 2 < nl ? lances[i + 2] : 0); i += 2; }
        else { s += lances[i] + (i + 1 < nl ? lances[i + 1] : 0); i += 2; }
    }
    *jogados = f; return s;
}
/* player.c: o Niko no boliche, corpo todo no clipe boliche_joga: segura a bola (0,3 s), leva atras (0,95) e solta la embaixo (1,22); o braco sobe ate 1,6 e ele olha a bola ir */
#define SOLTA 1.22f
static float tClipe(void) { float t = .3f; if (jogo == B_REAGE) return tJogo; if (jogo == B_FORCA) { t = .3f + tJogo * 1.3f; if (t > .95f) t = .95f; } else if (jogo == B_ROLA) t = SOLTA + tJogo; else if (jogo == B_CONTA) t = 3.4f; return t > 3.4f ? 3.4f : t; }
static float mBola[3]; /* mao direita, no mundo da sala */
static int naMaoBola(void) { return jogo == B_MIRA || jogo == B_FORCA || (jogo == B_ROLA && tJogo < 0); }
int bolicheHers(void) { return dentro == 2 && jogo != B_NAO && duel && herTurn; } int bolicheNiko(float *t) { if (dentro != 2 || jogo == B_NAO) return 0; if (bolicheHers() && jogo != B_REAGE) { px = PISTA + 2.3f; pz = -(FALTA - 1.6f); rumo = PI - .5f; return 0; } *t = tClipe(); px = bx - .32f; if (jogo == B_ROLA || jogo == B_CONTA || jogo == B_REAGE) px = bx0_ - .32f; pz = -(FALTA - .5f); rumo = PI; return jogo == B_REAGE ? 1 + reage_ : 1; }
void bolicheMao(const float *G) { float q[3], sh = sinf(rumo), ch_ = cosf(rumo); int i; if (dentro != 2 || jogo == B_NAO) return; for (i = 0; i < 3; i++) q[i] = G[i * 4] * .09f + G[i * 4 + 2] * .05f + G[i * 4 + 3]; mBola[0] = px - ch_ * q[0] + sh * q[1]; mBola[1] = py + 1 + q[2]; mBola[2] = pz + sh * q[0] + ch_ * q[1]; }
/* split: the head pin is down and the ones left do not touch each other's place */
static int split_(void) { int i, j, n = 0, mudou = 1, tem = 0, vi = 0; if (!pino[0].caiu) return 0; for (i = 1; i < 10; i++) if (!pino[i].caiu) { tem |= 1 << i; n++; if (!vi) vi = 1 << i; } if (n < 2) return 0;
    while (mudou) for (mudou = 0, i = 1; i < 10; i++) if (vi >> i & 1) for (j = 1; j < 10; j++) if (tem >> j & 1 && !(vi >> j & 1)) { float dx = pino[i].x - pino[j].x, dy = pino[i].y - pino[j].y, d = dx * dx + dy * dy; if (d < .36f * .36f || (fabsf(dx) < .03f && d < .58f * .58f)) { vi |= 1 << j; mudou = 1; } } return vi != tem; }
static void carta(int k) { cartaN = k; cartaT = 0; arte(6, k); }
/* the ball ended: writes it on the score, picks the screen, the jingle and what Niko does */
static void marca(int d) {
    int strike = novos_ && d == 10, spare = !strike && d == emPe && d > 0; lances[nl++] = d; reage_ = 0; if (herTurn) { seguidos = strike ? seguidos + 1 : 0; if (strike) { carta(C_STRIKE); som("b_vstrike", 75); } else if (spare) carta(C_SPARE); else if (canaleta_ && !d) carta(C_GUTTER); else if (novos_ && split_()) carta(C_SPLIT); return; }
    if (strike) { static const u8 K[7] = {C_STRIKE, C_STRIKE, C_STRIKE, C_TURKEY, C_HOT, C_HOT, C_KINGPIN}; seguidos++; nStrike++; statAdd(ST_STRIKES, 1); carta(K[seguidos > 6 ? 6 : seguidos]); som(seguidos >= 3 ? "b_vturkey" : seguidos == 2 ? "b_vdouble" : "b_vstrike", 75); fala(15, 12, 0, 3); reage_ = 1; return; }
    seguidos = 0; if (spare) { nSpare++; statAdd(ST_SPARES, 1); carta(C_SPARE); som("b_vstrike", 70); fala(15, 13, 0, 3); reage_ = 1; }
    else if (canaleta_ && !d) { carta(C_GUTTER); som("b_vcanal", 70); fala(15, 14, 0, 3); reage_ = 2; }
    else if (!d) fala(15, 14, 0, 3);
    else if (novos_ && split_()) carta(C_SPLIT);
}
static void herThrow(void) { float a = rand() / (float)RAND_MAX - .5f, b = rand() / (float)RAND_MAX, c = rand() / (float)RAND_MAX - .5f; bx = bx0_ = PISTA + a * .42f; by = FALTA; forca = .3f + b * .4f; bvy = 6.5f + forca * 6; bcurva = -a * .18f; bvx = -a * .30f + c * .10f; bateuP = fundo_ = canaleta_ = 0; jogo = B_ROLA; tJogo = .001f; som(bvy > 9 ? "b_rol1" : "b_rol2", 70); }
static void proximo(void) {
    if (quadro_ < 9) {
        int d = lances[nl - 1]; if (bola == 0 && d < 10) { bola = 1; emPe = 10 - d; arma_(0); }
        else { quadro_++; bola = 0; if (duel) sides(); emPe = 10; arma_(1); }
    } else {
        int b0 = nl - bola - 1, a = lances[b0];
        if (bola == 0) { bola = 1; if (a == 10) { emPe = 10; arma_(1); } else { emPe = 10 - a; arma_(0); } }
        else if (bola == 1 && (a == 10 || a + lances[b0 + 1] == 10)) { bola = 2; if (a == 10 && lances[b0 + 1] < 10) { emPe = 10 - lances[b0 + 1]; arma_(0); } else { emPe = 10; arma_(1); } }
        else if (duel && !herTurn) { sides(); emPe = 10; bola = 0; arma_(1); }
        else { int n_, p_, her = 0; if (duel) { her = placar(&n_); sides(); } p_ = placar(&n_); jogo = B_FIM; if (duel) storyMiniEnd(p_ > her ? 0 : p_ < her ? 1 : 2); statAdd(ST_BOWLED, 1); statTop(ST_BOWLBEST, p_); statAdd(ST_PERFECT, p_ == 300); tJogo = 0; som("b_vfim", 80); if (p_ == 300) carta(C_300); else cartaN = -1; return; }
    }
    maquina = 0; tJogo = 0; jogo = reage_ ? B_REAGE : B_MIRA; escurece = .7f; bx0_ = reage_ ? bx0_ : bx; if (duel && herTurn && !reage_) herThrow();
}
static void bolicheComeca(void) { herTurn = 0; memset(&other_, 0, sizeof other_); other_.e = 10; duel = storyMiniWants(); if (duel) storyMiniStart(); nl = quadro_ = bola = seguidos = nStrike = nSpare = reage_ = 0; emPe = 10; arma_(1); jogo = B_MIRA; tJogo = 0; maquina = 0; escurece = .9f; carta(C_LOGO); som("b_vinicio", 75); }
#define CONTA 2.3f /* s with the camera on the pins: the screen, and the setter lifting what is left and sweeping the lane */
static float suave(float t) { return t <= 0 ? 0 : t >= 1 ? 1 : t * t * (3 - 2 * t); }
/* height of a pin that stands: 0 on the lane, up in the setter while it sweeps */
static float pinoAlto(void) { return jogo == B_CONTA ? .62f * suave((tJogo - (CONTA - 1.1f)) / .5f) : .62f * (1 - suave((maquina - .15f) / 1.1f)); }
static int benchTudo;
static void boliche(float dt, float lx, float rx, u16 t, u16 novo) {
    int i, j;
    if (novo & PAD_CIRCLE) { if (duel) { if (herTurn) sides(); storyMiniEnd(3); duel = 0; } jogo = B_NAO; cartaN = -1; escurece = .7f; return; }
    tJogo += dt; cartaT += dt; if (maquina < .15f && maquina + dt >= .15f) som("b_desce", 45); maquina += dt;
    if (jogo == B_MIRA) {
        bx += lx * 1.0f * dt; if (bx < PISTA - .55f) bx = PISTA - .55f; if (bx > PISTA + .55f) bx = PISTA + .55f;
        girou += rx * 1.4f * dt; if (girou < -1) girou = -1; if (girou > 1) girou = 1;
        if (novo & PAD_CROSS) { jogo = B_FORCA; tJogo = 0; }
    } else if (jogo == B_FORCA) {
        forca = .5f - .5f * cosf(tJogo * 3.2f);
        if (!(t & PAD_CROSS) && tJogo > .12f) { float t_ = tClipe(); jogo = B_ROLA; tJogo = t_ - SOLTA; bx0_ = bx; by = FALTA; bvy = 6.5f + forca * 6; bcurva = girou * .55f;
            { /* r78: a mao nao e uma regua: a bola sai com um desvio pequeno, maior quando joga com forca demais (medidor cheio) */ float a_ = 0; int k_; for (k_ = 0; k_ < 3; k_++) a_ += rand() / (float)RAND_MAX - .5f; bvx = a_ * 2 * bvy * (.0045f + (forca > .8f ? (forca - .8f) * .035f : 0)); } } /* o braco ainda vem de tras: a bola so sai quando ele chega embaixo */
    } else if (jogo == B_ROLA && tJogo < 0) { if (tJogo + dt >= 0) { bateuP = fundo_ = canaleta_ = 0; som(bvy > 9 ? "b_rol1" : "b_rol2", 70); }
    } else if (jogo == B_ROLA) {
        int passo;
        for (passo = 0; passo < 3; passo++) {
            float h = dt / 3;
            if (benchTudo && bateuP) for (i = 0; i < 10; i++) if (!pino[i].caiu) { pino[i].caiu = 1; pino[i].vy = 2; pino[i].dir = i; }
            bvx += bcurva * h; bx += bvx * h; by += bvy * h;
            if (fabsf(bx - PISTA) > .66f && by < PINOS + 2) { bx = PISTA + (bx > PISTA ? .72f : -.72f); bvx = bcurva = 0; if (!canaleta_) { canaleta_ = 1; if (by < PINOS) som("b_canaleta", 80); } } if (bvy < 1.5f && by < PINOS + 2.2f) bvy = 1.5f; /* nunca para no meio dos pinos */
            for (i = 0; i < 10; i++) {
                if (pino[i].caiu && jaCaido[i]) continue;
                float dx = pino[i].x - bx, dy = pino[i].y - by, d2 = dx * dx + dy * dy;
                if (d2 < .17f * .17f && fabsf(bx - PISTA) < .67f) { /* choque de verdade: a bola pesa 4,4 pinos e desvia um pouco a cada um */
                    float d = sqrtf(d2) + .001f, nx_ = dx / d, ny_ = dy / d, vr = (bvx - pino[i].vx) * nx_ + (bvy - pino[i].vy) * ny_, q_; if (vr <= 0) continue; if (!bateuP) { bateuP = 1; som("b_pino", 85); }
                    q_ = 1.426f * vr; if (!pino[i].caiu) pino[i].dir = atan2f(dx, -dy); pino[i].caiu = 1; pino[i].vx += q_ * nx_; pino[i].vy += q_ * ny_; bvx -= q_ / 4.4f * nx_; bvy -= q_ / 4.4f * ny_;
                }
            }
            for (i = 0; i < 10; i++) {
                if (!pino[i].caiu || jaCaido[i]) continue;
                for (j = 0; j < 10; j++) {
                    if (j == i || jaCaido[j]) continue;
                    float dx = pino[j].x - pino[i].x, dy = pino[j].y - pino[i].y;
                    float l_ = pino[j].caiu ? .11f : .15f, /* era .165: um pino em pe era derrubado sem ser tocado e quase toda bola virava strike */ d2 = dx * dx + dy * dy, d, nx_, ny_, q_; if (d2 >= l_ * l_) continue; d = sqrtf(d2) + .001f; nx_ = dx / d; ny_ = dy / d;
                    q_ = .8f * ((pino[i].vx - pino[j].vx) * nx_ + (pino[i].vy - pino[j].vy) * ny_); if (q_ <= .2f) continue; pino[i].vx -= q_ * nx_; pino[i].vy -= q_ * ny_; pino[j].vx += q_ * nx_; pino[j].vy += q_ * ny_;
                    if (!pino[j].caiu) { pino[j].caiu = 1; pino[j].dir = atan2f(dx, -dy); }
                }
                pino[i].x += pino[i].vx * h; pino[i].y += pino[i].vy * h; pino[i].vx *= 1 - 1.4f * h; pino[i].vy *= 1 - 1.4f * h; if (fabsf(pino[i].x - PISTA) > .95f) { pino[i].x = PISTA + (pino[i].x > PISTA ? .95f : -.95f); pino[i].vx *= -.5f; } if (pino[i].y > PINOS + 1.9f) { pino[i].y = PINOS + 1.9f; pino[i].vy *= -.3f; }
            }
        }
        for (i = 0; i < 10; i++) if (pino[i].caiu && pino[i].queda < 1) { pino[i].queda += dt * 3; if (pino[i].queda > 1) pino[i].queda = 1; }
        if (bateuP == 1) { int c_ = 0; for (i = 0; i < 10; i++) c_ += pino[i].caiu && !jaCaido[i]; if (c_ >= 4) { bateuP = 2; som("b_strike", 60 + c_ * 4); } } /* the crash of many pins (the sounds of the game) */
        if (by > PINOS + 2.2f) { by = PINOS + 2.2f; if (!fundo_) { fundo_ = 1; som("b_fundo", 55); } if (tJogo > 3.6f) { int caidos = 0; for (i = 0; i < 10; i++) caidos += pino[i].caiu; jogo = B_CONTA; tJogo = 0; forca = caidos - (10 - emPe); marca((int)forca); } }
    } else if (jogo == B_CONTA) {
        if (tJogo - dt < CONTA - .9f && tJogo >= CONTA - .9f) som("b_varre", 55);
        if (tJogo > CONTA - .7f) for (i = 0; i < 10; i++) if (pino[i].caiu && !jaCaido[i]) pino[i].y += 3.2f * dt; /* the bar sweeps the fallen ones to the pit */
        if (tJogo > CONTA || (tJogo > .5f && (novo & PAD_CROSS))) proximo();
    } else if (jogo == B_REAGE) { if (tJogo > 2.0f || (tJogo > .3f && (novo & PAD_CROSS))) { jogo = B_MIRA; tJogo = 0; cartaN = -1; escurece = .5f; if (duel && herTurn) herThrow(); }
    } else if (jogo == B_FIM && tJogo > .6f && (novo & PAD_CROSS)) { jogo = B_NAO; cartaN = -1; escurece = .9f; }
    if (jogo == B_REAGE) { cx = bx0_ - .32f + .55f; cz = -(FALTA + 1.75f); cy = 1.72f; yaw = -.27f; pit = -.12f; } /* seen from the lane: he celebrates or curses */
    else if (jogo == B_CONTA || jogo == B_FIM) { camY += (PINOS - 2.15f - camY) * (1 - expf(-1.2f * dt)); cx += (PISTA - cx) * (1 - expf(-3 * dt)); cz = -camY; cy += (1.2f - cy) * (1 - expf(-2 * dt)); pit += (-.29f - pit) * (1 - expf(-2 * dt)); yaw = PI; } /* closes in on the pins, slowly */
    else { float y0 = FALTA - 3.3f, y = jogo == B_ROLA ? by - 3.4f : y0, f, g; if (y < y0) y = y0; if (y > PINOS - 2.9f) y = PINOS - 2.9f; f = suave((y - y0) / 4); g = suave((y - 9) / (PINOS - 11.9f)); camY = y; cx = (bx + .5f * (1 - f)) * (1 - g) + PISTA * g; cz = -y; cy = 1.8f - .45f * f - .15f * g; yaw = PI; pit = -.17f - .05f * f - .07f * g; } /* behind Niko; then runs after the ball and stops before the pins, with no cut */
}
/* bench: a game already at frame q with these balls; tudo: the next balls take all the pins */
void bolichePoe(const int *l, int n, int q, int seg, int tudo) { int k; for (k = 0; k < n; k++) lances[k] = l[k]; nl = n; quadro_ = q; bola = 0; emPe = 10; seguidos = seg; benchTudo = tudo; arma_(1); } int bolicheFase(void) { return jogo; }
/* bancada: 200 bolas; caso 0 mira no meio com forca solta ao acaso, 1 mira ate 20 cm do meio, 2 no meio com o medidor cheio */
void bolicheTeste(int caso, int *h) {
    float c_[5] = {cx, cy, cz, yaw, pit}; int n, k, q; for (n = 0; n < 200; n++) { arma_(1); emPe = 10; bola = 0; tJogo = 0; if (caso == 1) bx = PISTA + (rand() / (float)RAND_MAX - .5f) * .4f; jogo = B_FORCA; q = caso == 2 ? 28 : 8 + rand() % 24;
        for (k = 0; k < 400 && jogo != B_CONTA; k++) boliche(1 / 30.0f, 0, 0, k < q ? PAD_CROSS : 0, 0); if (jogo == B_CONTA) h[(int)forca]++; }
    jogo = B_NAO; cx = c_[0]; cy = c_[1]; cz = c_[2]; yaw = c_[3]; pit = c_[4];
}
/* ---- */
int interiorPorta(int i, float *x, float *y, float *z) { *x = P[i].achou ? P[i].x : P[i].ax; *y = P[i].achou ? P[i].y : -999; *z = P[i].achou ? P[i].z : P[i].az; return dentro; }
float ry_; /* analogico direito na vertical, posto por player.c */
int salaCobre(float x, float z) { /* a casca do predio em volta da sala nao pode tapar as janelas */
    float dx = x - lugar_[0], dz = z - lugar_[2], c = cosf(lugar_[3]), s = sinf(lugar_[3]), lx = dx * c - dz * s, ly = -(dx * s + dz * c); if (dentro < 0) return 0; return lx > INFO[dentro].x0 - 1.2f && lx < INFO[dentro].x1 + 1.2f && ly > INFO[dentro].y0 - 1.2f && ly < INFO[dentro].y1 + 1.2f;
}
void salaCamera(float *x, float *y, float *z, float *a) { float c = cosf(lugar_[3]), s = sinf(lugar_[3]); *x = lugar_[0] + c * cx + s * cz; *z = lugar_[2] - s * cx + c * cz; *y = lugar_[1] + cy; *a = yaw + lugar_[3]; }
/* metro: do saguao aos trilhos (no jogo original a ligacao e outra sala) */
static const float TRILHO[2][3] = {{-10.58f, 2.74f, 2.11f}, {-18.0f, 17.5f, -12.4f}};
static int trilho(void) { int k; if (0) for (k = 0; k < 2; k++) { float dx = px - TRILHO[k][0], dz = pz + TRILHO[k][1]; if (dx * dx + dz * dz < 2.2f && fabsf(py - TRILHO[k][2]) < 2) return k + 1; } return 0; }
static int camaFase; static int portaLonge; /* a porta automatica so vale depois de se afastar dela */
static int primeira;
/* ---- trem: chega na plataforma, viagem dentro do vagao com o tunel passando, e a estacao seguinte (as subterraneas usam a mesma sala) */
int tremAtivo(void) { return trem; }
/* as duas linhas do jogo, na ordem das paradas; as de altura positiva sao estacoes ao ar livre */
static const struct { s16 x, z; float h; } PARADA[28] = {{539, -1061, 24.7f}, {862, -909, 25.5f}, {-242, -818, -6.6f}, {-219, -95, -4}, {-224, 255, -3.9f}, {-125, 750, -4.1f}, {72, 1068, -3.9f}, {93, 575, -3.9f}, {85, -88, -4}, {6, -569, -2.7f}, {-211, -846, 25.9f},
    {133, 570, -3.9f}, {252, 839, -5.5f}, {258, 1297, -14.8f}, {-182, 962, -14.8f}, {-370, 601, -9.9f}, {-333, 68, -9.9f}, {-386, -340, -5}, {-362, -721, -14.2f}, {28, -838, -.5f}, {262, -368, -4}, {261, 15, -5.4f}, {1554, 183, 31.3f}, {1804, 183, 36.3f}, {2442, 120, 19.7f}, {1574, 176, 38.4f}, {1468, 652, 37.4f}, {1201, 1143, 22.6f}};
/* altura do trilho da estacao ao ar livre a ate 70 m do ponto; 0 se nao ha */
float vaoEstacao(float x, float z) { int k; for (k = 0; k < 28; k++) if (PARADA[k].h > 5) { float a = PARADA[k].x - x, b = PARADA[k].z - z; if (a * a + b * b < 4900) return PARADA[k].h; } return 0; }
static int parada, sentido = 1;
static int aberta(int k) { return PARADA[k].h > 5; }
static int proxima(int k) { return k < 11 ? (k + sentido + 11) % 11 : 11 + (k - 11 + sentido + 17) % 17; }
static int paradaPerto(float x, float z, int ar) { int k, m = 0; float md = 1e18f; for (k = 0; k < 28; k++) if (aberta(k) == ar) { float a = PARADA[k].x - x, b = PARADA[k].z - z; if (a * a + b * b < md) { md = a * a + b * b; m = k; } } return m; }
static int portaDaParada(int k) { int i, m = -1; float md = 1e18f; for (i = 0; i < NP; i++) if (P[i].qual == 8) { float a = P[i].ax - PARADA[k].x, b = P[i].az - PARADA[k].z; if (a * a + b * b < md) { md = a * a + b * b; m = i; } } return m; }
static void salaFecha(void); void interiorFecha(void);
static void paradaVai(int k) { /* desembarca na plataforma ao ar livre */
    float d, h = PARADA[k].h; int j; cargaInicia(0); interiorFecha(); cx = PARADA[k].x; cz = PARADA[k].z; cy = h + 3; px = cx; pz = cz; py = h; atualiza(); enche(); soloEspera = 1;
    /* o ponto da linha fica no trilho; estes sao os da plataforma, medidos no mapa de alturas de cada estacao */
    static const struct { u8 k; float x, z; } PL[] = {{0, 534.5f, -1061}, {1, 862, -906.2f}, {10, -208, -846}, {22, 1555.6f, 180.2f}, {23, 1805.6f, 180.2f}, {24, 2444.6f, 120}, {25, 1576.8f, 177.6f}, {26, 1471.7f, 652}, {27, 1202.2f, 1140.8f}};
    for (d = 0, j = 0; j < 9; j++) if (PL[j].k == k) { float y, m = 9, r = 0; int q; cx = PL[j].x; cz = PL[j].z; atualiza(); enche(); y = chao(cx, cz, h + 3.2f); if (y < h - 1.5f) break; for (q = 0; q < 16; q++) { float a = chao(cx + sinf(q * PI / 8) * 3.6f, cz + cosf(q * PI / 8) * 3.6f, y + .6f) - y; if (a > -2 && a < -.3f && a + fabsf(q % 4) * .01f < m) { m = a + (q % 4) * .01f; r = q * PI / 8; } } persPoeY(PL[j].x, y, PL[j].z, r); d = 99; break; }
    if (d < 99) for (d = 0; d < 40; d += 1) for (j = 0; j < 16; j++) { float x = PARADA[k].x + sinf(j * PI / 8) * d, z = PARADA[k].z + cosf(j * PI / 8) * d, y = chao(x, z, h + 3.2f), ax = x, az = z; if (y < h - 1.5f || y > h + 3) continue; paredes(&ax, y, &az); if (fabsf(ax - x) + fabsf(az - z) > .05f) continue; persPoeY(x, y, z, j * PI / 8); d = 99; break; }
    if (d < 99) levaPara(PARADA[k].x, PARADA[k].z); cx = px; cz = pz; cy = py + 2; atualiza(); enche(); soloEspera = 0; cargaFim(); telaPisca();
}
int paradaAberta(int k, float *x, float *y, float *z) { *x = PARADA[k].x; *y = PARADA[k].h; *z = PARADA[k].z; return aberta(k); } void paradaTeste(int k) { paradaVai(k); } /* teste */
/* nas duas plataformas do cruzamento de East Hook (22 e 25) a escada ate a calcada nao veio no mapa: Quadrado desce, e na calcada Triangulo sobe */
int portaEsc(int i) { return P[i].esc; } void portaDados(int i, float *q) { q[0] = P[i].ax; q[1] = P[i].az; q[2] = P[i].x; q[3] = P[i].y; q[4] = P[i].z; q[5] = P[i].fora; } /* teste */
static float ruaE[3]; static int ruaEk = -1;
static int semEscada(float x, float z) { int k = paradaPerto(x, z, 1); float a = PARADA[k].x - x, b = PARADA[k].z - z; return (k == 22 || k == 25) && a * a + b * b < 60 * 60 ? k : -1; }
static int noAcesso(void) { return ruaEk >= 0 && dentro < 0 && (px - ruaE[0]) * (px - ruaE[0]) + (pz - ruaE[2]) * (pz - ruaE[2]) < 2.2f * 2.2f && fabsf(py - ruaE[1]) < 2.5f; }
static void acessoAcha(int vez) { float d; int j; if (ruaEk >= 0 || dentro >= 0 || vez % 40 || semEscada(px, pz) < 0 || !chaoTodoPronto(px, pz)) return; for (d = 6; d < 45; d += 3) for (j = 0; j < 12; j++) { float x = PARADA[22].x + sinf(j * PI / 6) * d, z = PARADA[22].z + cosf(j * PI / 6) * d, y; if (!naCalcada(x, z, 24, &y) || y > PARADA[22].h - 6) continue; ruaE[0] = x; ruaE[1] = y; ruaE[2] = z; ruaEk = 22; return; } }
#define TREM_PISO -2.35f /* altura do trilho na sala */
static void tremAbre(void) {
    u32 j, *cab; u8 *p; if (tremD || !(tremD = leTudo("INT11.DAT"))) return; cab = (u32 *)tremD; p = tremD + 32;
    if (texBase[11] < 0) { texBase[11] = texNovo(); for (j = 1; j < cab[7]; j++) texNovo(); }
    for (j = 0; j < cab[7] && ntexIds < 512; j++) { TexD *x = (TexD *)p; x->id = texBase[11] + j; texIds[ntexIds++] = x->id; p += texPega(x); manda(); }
    { u32 *c_ = (u32 *)p; Parte *q; tremNp = c_[1]; tremY0 = ((float *)c_)[3]; tremM = p + 32; q = (Parte *)tremM; for (j = 0; (int)j < tremNp; j++) q[j].tex += texBase[11]; }
}
static void tremDesenha(void) {
    if (!tremM || trem == V_NADA) return; float z = trem == V_CHEGA ? (1 - tTrem / 4.5f) : 0; if (z < 0) z = 0; z = z * z * 70;
    const float dentroX = trem == V_VIAGEM, W[12] = {1, 0, 0, dentroX ? 0 : 1.4f + tremLado * 2.1f, 0, 1, 0, dentroX ? 0 : TREM_PISO + 1.12f, 0, 0, 1, dentroX ? 0 : -17 - z}; int k;
    malhaTrem(tremM, tremNp, tremY0, W); if (!dentroX) { float W2[12]; memcpy(W2, W, sizeof W2); W2[11] -= 17.5f; malhaTrem(tremM, tremNp, tremY0, W2); }
    else for (k = 0; k < 10; k++) { float f = fmodf(k * .1f + tTrem * .9f, 1) * 60 - 30; brilho(-2.6f, 2.4f, f, .5f, 255, 226, 170, 110); brilho(2.6f, 2.4f, f + 2, .5f, 255, 226, 170, 110); }
}
static float gx, gz, gy; /* onde o jogador desembarca na estacao subterranea */
static int tremAnda(float dt) { /* devolve 1 enquanto a cena manda na camera */
    if (trem == V_NADA) return 0; tTrem += dt;
    if (trem == V_CHEGA) { cx = px + tremLado * .7f; cy = py + 1.75f; cz = pz + 3.4f; yaw = atan2f(1.4f + tremLado * 2 - cx, pz - 5 - cz); pit = -.12f; if (tTrem > 5.2f) { trem = V_ABRE; tTrem = 0; som("porta", 80); } }
    else if (trem == V_ABRE) { escurece = tTrem; if (tTrem > 1) { trem = V_VIAGEM; tTrem = 0; escurece = 1; gx = px; gy = py; gz = pz; } }
    else if (trem == V_VIAGEM) { px = 0; py = -.09f; pz = 1.2f; rumo = PI; cx = .35f; cz = pz + 2.6f; cy = py + 1.65f + sinf(tTrem * 9) * .012f; yaw = PI; pit = -.1f; if (tTrem < 1) escurece = 1 - tTrem; else if (tTrem > 9) escurece = tTrem - 9; if (tTrem > 10) { parada = proxima(parada); if (aberta(parada)) { trem = V_NADA; escurece = 0; paradaVai(parada); return 1; } saiuDe = portaDaParada(parada); trem = V_FIM; tTrem = 0; px = gx; py = gy; pz = gz; rumo = yaw = tremLado > 0 ? -PI / 2 : PI / 2; rumo = -rumo; yaw = rumo; som("porta", 80); } }
    else { escurece = 1 - tTrem; if (tTrem > 1) trem = V_NADA; return 0; }
    return 1;
}
static int naParada(void) { int k; if (dentro >= 0 || py < 8) return 0; k = paradaPerto(px, pz, 1); float a = PARADA[k].x - px, b = PARADA[k].z - pz; return a * a + b * b < 45 * 45 && fabsf(py - PARADA[k].h) < 3.5f; }
static void portaVaiAntes(int i) { if (!P[i].achou) { P[i].x = P[i].ax; P[i].z = P[i].az; P[i].y = P[i].ay < 1e8f ? P[i].ay : 14; } fx = P[i].x; fy = P[i].y; fz = P[i].z; primeira = 1; }
static void entra(int i) {
    portaLonge = 0; /* a porta automatica so vale depois de se afastar dela nesta visita (antes ficava valendo da visita anterior: o hospital expulsava na hora) */
    dentro = P[i].qual; sentaTodos(); { void showComeca(void); if (SALA_SHOW) showComeca(); } interior = dentro == 5 ? 2 : 1; lugar_[0] = P[i].lx; lugar_[1] = P[i].ly; lugar_[2] = P[i].lz; lugar_[3] = P[i].giro; saiuDe = i; arma = 0; cardapio = -1; vitrine = -1; jogo = B_NAO;
    if (dentro >= MROOM) py = P[i].ay - P[i].ly; /* by the height of the floor map: this room may have several floors */
    if ((P[i].ay < 1e8f || dentro == 10) && (!nav || navEm(P[i].ix, P[i].iy) > -32767)) { /* cobertura: o elevador */ INFO[dentro].portaX = P[i].ix; INFO[dentro].portaY = P[i].iy; } /* so se o ponto da porta estiver no piso da sala: no apartamento de Hove Beach ele caia no pe da escada, fora do piso, e a saida ficava inalcancavel */
    px = INFO[dentro].portaX; pz = -INFO[dentro].portaY; if (dentro >= MROOM && nav) { int h_ = navEm(px, -pz); py = h_ > -32767 ? h_ * .01f : nav->sz; } else py = nav ? nav->sz : 0; { float c = chao(px, pz, py + 1.2f); if (c > -1e8f) py = c; } rumo = yaw = P[i].ay < 1e8f || dentro == 10 ? atan2f(-P[i].nx, P[i].ny) : nav ? atan2f(nav->px - px, -nav->py - pz) : PI; if (dentro == 8 && nav) { /* olha para o lado mais livre, nao para as maquinas */ float m = 0, d; int k; for (k = 0; k < 16; k++) { float s_ = sinf(k * PI / 8), c_ = cosf(k * PI / 8); for (d = .5f; d < 20 && navEm(px + s_ * d, -(pz + c_ * d)) > -32767; d += .5f); if (d > m) { m = d; rumo = yaw = k * PI / 8; } } } pit = -.15f; portaLonge = 0; som("porta", 80);
}
/* voz de quem atende em cada sala (FALAS.DAT) */
int salaDentro(void) { return dentro; }
void salaBalcao(float *x, float *z) { *x = INFO[dentro].balcaoX; *z = -INFO[dentro].balcaoY; } /* teste: perto do movel de interesse da sala */
static int vozSala(void) { static const s8 V[NSALA] = {8, 9, 10, -1, -1, 13, 11, 13, -1, 71, -1, -1, -1, -1, 13, -1, -1, -1, -1, -1, 71, 72, 72, 71, 73, 30, 74, 71, 71, 71, 71, 71}; /* 71 a 74: barman, armeiro, porteiro e seguranca (r86); 30: russo mais velho (Mickey) */ /* 17-19: lojas de roupa sem falas */ /* 17: o vendedor da loja russa fala russo */ return dentro < 0 ? -1 : V[dentro]; }
int salaAtendeOnde(float *q) { int k; for (k = 0; k < nlug; k++) if (lug[k].tipo == 2) { q[0] = lug[k].x; q[1] = lug[k].piso; q[2] = -lug[k].y; q[3] = lug[k].r; return 1; } return 0; } /* bancada */
int vozSala_(void) { return vozSala(); } int salaAtende(int k) { return k >= 0 && k < nlug && lug[k].tipo == 2; }
void showPara(void);
void interiorFecha(void) { if (dentro < 0) return; if (SALA_SHOW) showPara(); salaFecha(); if (RAIO_HD < HD0) RAIO_HD = HD0; dentro = -1; interior = 0; primeira = 0; }
/* lista para o teleporte e para o mapa */
int portaN(void) { return NP; } int roomStreet(int room, float *q) { int i; for (i = 0; i < NQ; i++) if (P[i].qual == room) { q[0] = P[i].achou ? P[i].x : P[i].ax; q[1] = P[i].achou ? P[i].y : P[i].ay; q[2] = P[i].achou ? P[i].z : P[i].az; return 1; } return 0; }
int portaInfo(int i, float *x, float *y, float *z, float *f) { *x = P[i].ax; *y = P[i].ay > 1e8f ? py : P[i].ay; *z = P[i].az; *f = P[i].fora; return P[i].qual; } /* o ponto de fora (PORTAS.DAT) */
const char *portaNome(int i) { static char s_[40]; int k, n = 0, t = 0; for (k = 0; k < NP; k++) if (P[k].qual == P[i].qual) { t++; if (k <= i) n++; } const char *o = INFO[P[i].qual].nome; if (t > 1) sprintf(s_, "%s %d", o, n); else strcpy(s_, o); return s_; }
int portaSala(int i, float *x, float *z) { *x = P[i].ax; *z = P[i].az; return P[i].qual; }
/* poe o jogador na calcada em frente a porta */
static int achaPorta(int i); static void achaEscada(int i);
static void stepOut(int i); static int inStreet(int i, float x, float y, float z);
/* the scripts look for Niko on the threshold of the clothes shop he has just left, which is inside the building; here he already stands on the pavement in front of it */
static int shopDoor = -1; int shopThreshold(float x, float y, float z) { float a, b; if (shopDoor < 0 || interior) return 0; a = px - P[shopDoor].ax; b = pz - P[shopDoor].az; if (a * a + b * b > 36) { shopDoor = -1; return 0; } a = x - P[shopDoor].ax; b = z - P[shopDoor].az; return a * a + b * b < 36 && fabsf(y - P[shopDoor].ay) < 3; }
void portaVai(int i) {
    cargaInicia(0); interiorFecha(); cx = P[i].ax; cz = P[i].az; cy = 20; px = cx; pz = cz; atualiza(); enche(); soloEspera = 1; P[i].achou = 0;
    px = P[i].ax; pz = P[i].az; /* a busca da rua so e rapida perto do jogador: com ele ainda na outra estacao, a saida parava por varios segundos */
    if (achaPorta(i)) { if (P[i].qual != 8 && P[i].ay < 1e8f) { stepOut(i); cx = px; cz = pz; atualiza(); enche(); soloEspera = 0; cargaFim(); return; } if (P[i].qual == 8) achaEscada(i); float x = P[i].x + sinf(P[i].fora) * 1.6f, z = P[i].z + cosf(P[i].fora) * 1.6f, y = chao(x, z, P[i].y + 1.2f); if (P[i].ay < 1e8f && P[i].qual != 8 && !inStreet(i, x, y, z)) { x = P[i].x; z = P[i].z; y = P[i].y; } if (P[i].ay > 1e8f || y < P[i].y - 1.2f) { x = P[i].x; z = P[i].z; y = P[i].y; } persPoeY(x, y, z, P[i].fora); cx = x; cz = z; atualiza(); enche(); } else levaPara(P[i].ax, P[i].az);
    soloEspera = 0; cargaFim();
}
void interiorPortaDentro(float *x, float *z) { *x = INFO[dentro].portaX; *z = -INFO[dentro].portaY; }
static int achaPorta(int i); /* comecou o jogo dentro da sala: a rua ainda nao existe */
void interiorComeca(int sala) {
    int i; for (i = 0; i < NP && P[i].qual != sala; i++); camaFase = 0; escurece = 0; tAviso = 0; if (dentro >= 0) interiorFecha();
    if (i == NP || !salaAbre(sala)) { levaPara(-48, 112); return; }
    entra(i); primeira = 1; if (nav) { /* chao livre ao lado da cama, sem encostar em nada, virado para o meio da sala */
        float d, q_ = 1e9f, mx = INFO[dentro].portaX, my = INFO[dentro].portaY; int k;
        for (d = .8f; d < 4; d += .2f) for (k = 0; k < 16; k++) {
            float x = nav->px + sinf(k * PI / 8) * d, z = -nav->py + cosf(k * PI / 8) * d, c, ax = x, az = z; if (!navCabe(x, -z, nav->sz) || (c = chao(x, z, nav->sz + 1.2f)) > nav->sz + .12f || c < nav->sz - .3f) continue;
            paredes(&ax, c, &az); if (fabsf(ax - x) + fabsf(az - z) > .01f || d > q_) continue; q_ = d; px = x; pz = z; py = c; rumo = yaw = atan2f(mx - x, -my - z);
        }
    } cx = px - sinf(yaw) * 2; cy = py + 1.7f; cz = pz - cosf(yaw) * 2;
}

static int pedeCarro;
static void sai(void) {
    if (!primeira) cargaLugar = zonaNome(fx, fz); cargaInicia(primeira); if (SALA_SHOW) showPara(); salaFecha(); if (RAIO_HD < HD0) RAIO_HD = HD0; dentro = -1; interior = 0;
    { void storyShop(int, int); if (P[saiuDe].qual >= 17 && P[saiuDe].qual <= 19) storyShop(P[saiuDe].qual, 0), shopDoor = saiuDe; }
    if (primeira) { primeira = 0; portaVai(saiuDe); } else { cx = fx; cz = fz; cy = fy + 2; atualiza(); enche(); if (P[saiuDe].ay < 1e8f && !P[saiuDe].esc && P[saiuDe].qual != 8 && P[saiuDe].achou) stepOut(saiuDe); else persPoeY(fx, fy, fz, P[saiuDe].ay < 1e8f || P[saiuDe].esc > 0 ? P[saiuDe].fora : rumo); }
    P[saiuDe].achou = P[saiuDe].achou ? 3 : 0; cargaFim(); som("porta", 80);
    if (pedeCarro) { int carroCria(int); pedeCarro = 0; carroCria(7); } /* o carro da central (o do Roman) espera na porta */
}
/* escada do metro: os degraus sao do mapa. Parte de um ponto fundo a ceu aberto e sobe reto ate a calcada; a entrada fica no alto, virada para a descida */
int escadaTeste; /* bancada: a busca longa desenha quadros */
static void achaEscada_(int i) {
    float x0 = P[i].ax, z0 = P[i].az, y0 = P[i].y, md = 1e9f, a, b, t; int k; P[i].esc = -1;
    for (a = -14; a <= 14; a += .7f) for (b = -14; b <= 14; b += .7f) {
        if (escadaTeste && b < -13.9f) quadro(0);
        float q = a * a + b * b, x = x0 + a, z = z0 + b, y = q < md ? chao(x, z, y0 + 2.4f) : -2e9f; if (y > y0 - .6f || y < y0 - 3.9f) continue;
        float mt = 9; int mk = -1, buraco = 0; float ty = 0;
        for (k = 0; k < 16; k++) {
            float s_ = sinf(k * PI / 8), c_ = cosf(k * PI / 8), ya = y, vazio = 0; int degraus = 0, furo = 0;
            for (t = .4f; t < 6.4f && t < mt; t += .4f) {
                float v = chao(x + s_ * t, z + c_ * t, ya + 1.1f); if (v < -1e8f || v < ya - 1) { vazio += .4f; furo = 1; if (vazio > 1.3f) break; continue; }
                float d = v - ya; if (d > .48f + vazio * 1.2f || d < -.08f) break;
                if (d > .12f) degraus++; else if (v - y > 1.5f && degraus >= 4) { mt = t; mk = k; ty = v; buraco = furo; break; } else if (degraus) break;
                ya = v; vazio = 0;
            }
        }
        if (mk < 0) continue; float s_ = sinf(mk * PI / 8), c_ = cosf(mk * PI / 8), m = mt - 1.7f, l0 = 0, l1 = 0; /* centra entre os dois lados dos degraus */
        for (t = .2f; t < 2; t += .2f) { float v = chao(x + s_ * m + c_ * t, z + c_ * m - s_ * t, ty - .2f); if (v < ty - 2 || v > ty - .15f) break; l1 = t; }
        for (t = .2f; t < 2; t += .2f) { float v = chao(x + s_ * m - c_ * t, z + c_ * m + s_ * t, ty - .2f); if (v < ty - 2 || v > ty - .15f) break; l0 = t; }
        float l = (l1 - l0) / 2; md = q; P[i].x = x + s_ * (mt + .5f) + c_ * l; P[i].z = z + c_ * (mt + .5f) - s_ * l; P[i].y = ty; P[i].fora = mk * PI / 8; P[i].esc = buraco ? 2 : 1;
    }
}
#include "subway_entrances.h"
#include "../graphics/shapes.h"
/* a escada do mapa acaba a 3 m de fundo e dali em diante aparecia o ceu: mais degraus, paredes, teto e o corredor aceso la embaixo */
void bocasDesenha(void) {
    int i, k, q; float M_[12]; if (dentro >= 0) return;
    for (i = 0; i < (int)(sizeof BOCA / sizeof *BOCA); i++) { float dx = BOCA[i].x - cx, dz = BOCA[i].z - cz, f = BOCA[i].fim - .03f, p = BOCA[i].prof, W = 2.3f, g, h; if (dx * dx + dz * dz > 38 * 38 || fabsf(BOCA[i].y - cy) > 14) continue;
        fComeca(); for (k = 0; k < 8; k++) { float a = f + k * .3f, b = a + .3f, l = 1.15f - k * .06f, c; h = p - .19f * (k + 1); { float A[3] = {-W, a, h + .19f}, B[3] = {W, a, h + .19f}, C[3] = {W, a, h}, D[3] = {-W, a, h}, E[3] = {-W, b, h}, G[3] = {W, b, h}; fPlaca(A, B, C, D, F_CINZA, l * .7f); fPlaca(D, C, G, E, F_CINZA, l); { float H[3] = {-W, a + .05f, h + .004f}, I[3] = {W, a + .05f, h + .004f}, J[3] = {W, a, h + .004f}, K[3] = {-W, a, h + .004f}; fPlaca(H, I, J, K, F_AMARELO, l * .8f); } } (void)c; }
        g = f + 2.4f; h = p - .19f * 8; { float A[3] = {-W, g, h}, B[3] = {W, g, h}, C[3] = {W, g + 5, h}, D[3] = {-W, g + 5, h}; fPlaca(A, B, C, D, F_CINZA, .42f); } /* piso do corredor */
        for (q = -1; q <= 1; q += 2) for (k = 0; k < 6; k++) { float a = f + k * 1.24f, b = a + 1.24f, l = 1.15f - k * .07f, X_ = q * W, lo = h - .05f; float A[3] = {X_, a, lo}, B[3] = {X_, b, lo}, C[3] = {X_, b, h + 1.1f}, D[3] = {X_, a, h + 1.1f}, E[3] = {X_, b, h + 1.25f}, G[3] = {X_, a, h + 1.25f}, H[3] = {X_, b, -.35f}, I[3] = {X_, a, -.35f}; fPlaca(A, B, C, D, F_CREME, l * .85f); fPlaca(D, C, E, G, F_VERDE, l * .7f); fPlaca(G, E, H, I, F_CREME, l); }
        for (k = 0; k < 6; k++) { float a = f + k * 1.24f, b = a + 1.24f, t0 = -.42f - k * .30f, t1 = t0 - .30f, l = .75f - k * .05f, A[3] = {-W, a, t0}, B[3] = {W, a, t0}, C[3] = {W, b, t1}, D[3] = {-W, b, t1}; fPlaca(A, B, C, D, F_CINZA, l); } /* teto, descendo junto */
        { float A[3] = {-W, f + 7.4f, h}, B[3] = {W, f + 7.4f, h}, C[3] = {W, f + 7.4f, -.3f}, D[3] = {-W, f + 7.4f, -.3f}; fPlaca(A, B, C, D, F_CREME, .8f); }
        fMatriz(M_, BOCA[i].x, BOCA[i].y, BOCA[i].z, BOCA[i].fora + PI); fMostra(M_); }
}
static void achaEscada(int i) { extern int semRuaChao; int k; for (k = 0; k < (int)(sizeof BOCA / sizeof *BOCA) && !escadaTeste; k++) if (fabsf(BOCA[k].ax - P[i].ax) + fabsf(BOCA[k].az - P[i].az) < .1f) { P[i].x = BOCA[k].x; P[i].y = BOCA[k].y; P[i].z = BOCA[k].z; P[i].fora = BOCA[k].fora; P[i].esc = BOCA[k].esc; return; }
    semRuaChao = 1; achaEscada_(i); semRuaChao = 0; }
/* a place in front of a street door: nothing between it and the street (4 m along the way out), looked at from both sides because the front of a building only stops who comes from the street */
float raioMapa(const float *o, const float *d, float max, float *n);
static int inStreet(int i, float x, float y, float z) { float s = sinf(P[i].fora), c = cosf(P[i].fora), o[3] = {x, y + 1, z}, d[3] = {s, 0, c}, e[3] = {-s, 0, -c}, n[3]; if ((x - P[i].ax) * s + (z - P[i].az) * c < -.6f) return 0; if (raioMapa(o, d, 3, n) < 2.98f) return 0; o[0] += s * 3; o[2] += c * 3; return raioMapa(o, e, 3, n) > 2.98f; }
/* Niko comes out on the pavement, a step and a half from the door, and the camera looks along the front: behind him it would start inside the building */
static void stepOut(int i) {
    static const float D_[4] = {2.2f, 1.6f, 1, 0}; float s = sinf(P[i].fora), c = cosf(P[i].fora), n[3], x = P[i].x, y = P[i].y, z = P[i].z, best = -1; int k; extern float yaw;
    for (k = 0; k < 4; k++) { float a = P[i].x + s * D_[k], b = P[i].z + c * D_[k], g = chao(a, b, P[i].y + 1.2f), u = a, v = b; if (g < P[i].y - .5f) continue; paredes(&u, g, &v); if (fabsf(u - a) + fabsf(v - b) > .05f || !inStreet(i, a, g, b)) continue; x = a; y = g; z = b; break; }
    persPoeY(x, y, z, P[i].fora); if (k == 4) return; /* a door at the foot of a stair: as it was */
    for (k = 0; k < 2; k++) { float a = P[i].fora + (k ? 1.25f : -1.25f), o[3] = {x, y + 1.5f, z}, d[3] = {-sinf(a), .1f, -cosf(a)}, f = raioMapa(o, d, 5, n); if (f > best + .2f) { best = f; yaw = a; } } }
static int achaPorta(int i) {
    float d, x, y, z; int k;
    if (P[i].ay < 1e8f) { /* o lugar e conhecido: so confere o chao, no mesmo andar, perto do vao */
        int pass; for (pass = 0; pass < 2; pass++) for (d = 0; d < 6; d += .5f) for (k = 0; k < (d ? 16 : 1); k++) { x = P[i].ax + sinf(k * PI / 8) * d; z = P[i].az + cosf(k * PI / 8) * d; y = chao(x, z, P[i].ay + 1.3f); if (y < P[i].ay - 1.6f) continue; float ax = x, az = z; paredes(&ax, y, &az); if (fabsf(ax - x) + fabsf(az - z) > .05f || (!pass && !inStreet(i, x, y, z))) continue; P[i].x = x; P[i].y = y; P[i].z = z; return P[i].achou = 1; }
        return 0;
    }
    for (d = 0; d < 60; d += 2.5f) for (k = 0; k < 16; k++) { x = P[i].ax + sinf(k * PI / 8) * d; z = P[i].az + cosf(k * PI / 8) * d; if (!naCalcada(x, z, 12, &y)) continue; P[i].x = x; P[i].y = y; P[i].z = z; return P[i].achou = 1; }
    return 0;
}
/* ---- cama dos apartamentos: deita (clipe do jogo, amb@savegame), a tela escurece, passam 6 horas, o jogo salva no cartao e o Niko levanta */
static int salvou; static float tCama, camaR;
int camaNiko(float *r, int *fase, float *t) { if (!camaFase) return 0; *r = camaR; *fase = camaFase; *t = tCama; return 1; } /* player.c: o clipe da cama */
static float camaX, camaZ; int camaAlto; static float camaRumo_(void);
/* onde o corpo termina em cada cama e o rumo de quem deita (medido na malha das salas): a cabeca cai para a direita de quem chega, entao o travesseiro
   tem de ficar desse lado. Antes o rumo vinha do lado em que o Niko estava: em Hove Beach ele deitava atravessado e em Algonquin, fora da cama */
static const struct { s8 sala; float x, z, r; } CAMA[] = {{4, .6f, -.5f, -PI / 2}, {15, -16.7f, 2.7f, -PI / 2}, {3, -2.23f, -1.2f, 0}, {10, 12.7f, 3.2f, 0}, {16, -4.6f, -2.55f, -PI / 2}};
static float camaRumo(void) {
    int q; for (q = 0; q < (int)(sizeof CAMA / sizeof *CAMA); q++) if (CAMA[q].sala == dentro) { float r = CAMA[q].r, a = .1f, x = CAMA[q].x + cosf(r) * a, z = CAMA[q].z - sinf(r) * a, y; int h; camaX = x; camaZ = z; px = x - sinf(r) * 1.04f; pz = z - cosf(r) * 1.04f; h = navEm(px, -pz); y = h > -32767 ? h * .01f : py; py = y; return r; }
    camaX = INFO[dentro].balcaoX; camaZ = -INFO[dentro].balcaoY;
    return camaRumo_(); }
static float camaRumo_(void) { /* fica no piso ao lado da cama (a ~1,1 m do ponto da cama, o mais perto de onde esta) e vira para ela */
    float bx = INFO[dentro].balcaoX, by = INFO[dentro].balcaoY, melhor = 1e9f, mx = px, mz = pz, chao_ = 1e9f; int k, j;
    for (k = 0; k < 16; k++) for (j = 0; j < 4; j++) { int h = navEm(bx + sinf(k * PI / 8) * (.9f + j * .2f), by + cosf(k * PI / 8) * (.9f + j * .2f)); if (h > -32767 && h * .01f < chao_) chao_ = h * .01f; }
    for (k = 0; k < 16; k++) for (j = 0; j < 4; j++) { float d = .9f + j * .2f, x = bx + sinf(k * PI / 8) * d, y = by + cosf(k * PI / 8) * d, e; int h = navEm(x, y);
        if (h <= -32767 || h * .01f > chao_ + .15f || !navCabe(x, y, h * .01f)) continue; e = (x - px) * (x - px) + (-y - pz) * (-y - pz) + j * .05f; if (e < melhor) { melhor = e; mx = x; mz = -y; } }
    if (melhor < 1e8f) { px = mx; pz = mz; py = chao_; }
    { float r_ = atan2f(bx - px, -by - pz); px = bx - sinf(r_) * 1.04f; pz = -by - cosf(r_) * 1.04f; return r_; } /* o clipe anda 1,04 m: comeca a essa distancia para terminar deitado no meio da cama */
}
static void camaAnda(float dt) {
    int salvaJogo(int sala); void semanaAnda(void); extern int minutos;
    tCama += dt; if (camaAlto > 1 && camaFase == 2 && tCama > 1.4f) tCama = 1.4f; /* bancada: parado para a foto */
    { float bx = camaX, bz = camaZ; cx = bx - sinf(camaR) * 1.6f; cz = bz - cosf(camaR) * 1.6f; cy = py + 2.9f; yaw = camaR; pit = -.95f; if (camaAlto) { cx = bx; cz = bz; cy = py + 3.4f; pit = -1.55f; yaw = 0; } if (camaAlto > 1) { extern float olhoCab[3]; float a_ = camaR + (camaAlto == 2 ? 0 : camaAlto == 3 ? PI / 2 : -PI / 2); cx = olhoCab[0] - sinf(a_) * .75f; cz = olhoCab[2] - cosf(a_) * .75f; cy = olhoCab[1] + .75f; yaw = a_; pit = -.785f; } } /* bancada: a cabeca de perto */ /* camera no alto, olhando a cama de cima */
    if (camaFase == 1) { if (tCama >= 7.9f) { camaFase = 2; tCama = 0; } } /* deita, com a tela clara */
    else if (camaFase == 2) { /* deitado: escurece, passam as horas, salva (tela preta) e clareia ainda na cama */
        if (tCama > 1.5f && tCama < 2.5f) escurece = (tCama - 1.5f) * 1.3f + dtQuadro; else if (tCama >= 2.5f && tCama < 3.2f) escurece = 1.3f; else if (tCama >= 3.2f && tCama < 4.2f) escurece = (4.2f - tCama) * 1.3f;
        if (tCama >= 2.5f && !salvou) { minutos = (minutos + 6 * 60) % 1440; semanaAnda(); statAdd(ST_SLEEPS, 1); vida = 100; { void bebadoCura(void); bebadoCura(); } salvou = 1 + salvaJogo(dentro); tCama = 2.55f; }
        if (tCama > 4.6f) { camaFase = 3; tCama = 0; } }
    else if (tCama >= 6.0f) { camaFase = 0; { const char *salvaTexto(void); aviso_ = salvaTexto(); tAviso = 3; } }
}
float webRy; int interiorAnda(float dt, float lx, float ly, float rx, u16 t, u16 novo, int aPe) {
    if (camaFase) { camaAnda(dt); return 1; } /* dormindo: nada mais anda */
    { extern void pedTexAnda(float); pedTexAnda(dt); } navCamada();
    static int vez; int i; vez++;
    if (tAviso > 0) tAviso -= dt;
    if (SALA_SHOW && showAndaSala(dt, novo, aPe)) return 1;
    if (dentro == 7) { int webAnda(float, float, float, float, u16, u16, int); if (webAnda(dt, lx, ly, webRy, t, novo, aPe)) return 1; }
    { int bilharAtivo(void), bilharAnda(float, float, u16, u16); void bilharComeca(void); /* bilhar do bar jamaicano: Triangulo perto da mesa */
        if (dentro == 20 && bilharAtivo()) { void bilharCamera(void); int pr = bilharAnda(dt, lx, t, novo); bilharCamera(); if (pr >= 0) { dinheiro += pr; aviso_ = pr > 20 ? "Pool: you won the bet ($40)" : pr == 20 ? "Pool: draw, bet returned" : "Pool: you lost the bet"; tAviso = 3; } return 1; }
        if (dentro == 20 && (novo & PAD_TRIANGLE) && (px - 11.86f) * (px - 11.86f) + (pz - 4.5f) * (pz - 4.5f) < 1.9f * 1.9f) { if (dinheiro < 20) { aviso_ = "Pool: the bet is $20"; tAviso = 2; } else { dinheiro -= 20; bilharComeca(); } return 1; } }
    if (dentro < 0) {
        if (vendedoresAnda(novo, aPe, vez)) return 0;
        acessoAcha(vez);
        if (aPe && (novo & PAD_SQUARE) && naParada() && semEscada(px, pz) >= 0 && ruaEk >= 0) { som("porta", 60); telaPisca(); cx = ruaE[0]; cz = ruaE[2]; atualiza(); enche(); persPoeY(ruaE[0], ruaE[1], ruaE[2], 0); return 1; }
        if (aPe && (novo & PAD_TRIANGLE) && noAcesso()) { som("porta", 60); paradaVai(22); return 1; }
        if (aPe && (novo & PAD_TRIANGLE) && naParada() && dinheiro >= 2) { int n_ = portaDaParada(paradaPerto(px, pz, 0)); if (n_ < 0) return 0; parada = paradaPerto(px, pz, 1); som("porta", 80); if (!salaAbre(8)) return 0; dinheiro -= 2; portaVaiAntes(n_); entra(n_); tremAbre(); trem = V_VIAGEM; tTrem = 0; escurece = 1; tremLado = 1; gx = 9.6f; gz = -17; gy = -1.3f; return 1; }
        for (i = 0; i < doorsNow(); i++) {
            float dx = P[i].ax - px, dz = P[i].az - pz;
            if (!P[i].achou) {
                if (dx * dx + dz * dz > 110 * 110 || (vez + i * 5) % 45) continue;
                achaPorta(i);
                continue;
            }
            dx = P[i].x - px; dz = P[i].z - pz;
            float d2_ = dx * dx + dz * dz, mv = lx * lx + ly * ly; if (P[i].achou == 3 && d2_ > 9) P[i].achou = 1;
            if (P[i].qual == 8 && !P[i].esc && d2_ < 34 * 34 && (vez + i) % 8 == 0) { achaEscada(i); continue; }
            if (P[i].esc > 0) { /* metro: desce a escada andando; onde falta o primeiro degrau no mapa, vale pisar na beirada indo para baixo */
                float fs_ = sinf(P[i].fora), fc_ = cosf(P[i].fora), ao = dx * fs_ + dz * fc_, la = fabsf(dx * fc_ - dz * fs_); if (d2_ < 16) P[i].achou = P[i].achou == 3 && d2_ < 1 ? 3 : 1;
                if (aPe && ((d2_ < 64 && P[i].y - py > 1.6f && P[i].y - py < 5) || (P[i].esc == 2 && ao > .45f && ao < 3 && la < 1.3f && mv > .2f && sinf(rumo) * fs_ + cosf(rumo) * fc_ < -.6f))) { fx = P[i].x; fz = P[i].z; fy = P[i].y; if (!salaAbre(8)) return 0; entra(i); return 1; } continue; }
            /* todas as portas, hospital inclusive: so com Triangulo */
            if (aPe && d2_ < ALCANCE(P[i].qual) && fabsf(P[i].y - py) < 2.5f && (novo & PAD_TRIANGLE)) {
                fx = px; fy = py; fz = pz;
                if (!salaAbre(P[i].qual)) return 0;
                entra(i); return 1;
            }
        }
        return 0;
    }
    {   /* o atendente cumprimenta quem chega ao balcao e se despede de quem sai */
        static int sala_ = -1, disse; int k, v = vozSala(); if (sala_ != saiuDe) { sala_ = saiuDe; disse = 0; }
        for (k = 0; v >= 0 && k < nlug; k++) if (lug[k].tipo == 2) { float ax = lug[k].x - px, az = -lug[k].y - pz, d2 = ax * ax + az * az; if (!disse && d2 < 5 * 5) { if (fala(v, 0, sqrtf(d2), 2)) disse = 1; } else if (disse == 1 && d2 > 8 * 8) { if (fala(v, 1, 6, 1)) disse = 2; } }
    }
    if (jogo != B_NAO) { boliche(dt, lx, rx, t, novo); return 1; }
    if (vitrine >= 0) { /* arara: confirma a compra e veste */
        if (novo & PAD_CIRCLE) vitrine = -1;
        else if (novo & PAD_CROSS) {
            int pr = ARARA[vitrine].preco;
            if (dinheiro < pr) aviso_ = "Not enough money";
            else { escurece = 1.2f; if (persRoupa(ARARA[vitrine].roupa)) { dinheiro -= pr; if (pr) som("dinheiro", 80); aviso_ = pr ? "Looking sharp" : "Changed clothes"; } else aviso_ = "Not in your size today"; }
            vitrine = -1; tAviso = 2.5f;
        }
        return 1;
    }
    if (roupasMenu()) { roupasAnda(dt, rx, novo); roupasCamera(); return 1; }
    if ((novo & PAD_TRIANGLE) && ((dentro >= 17 && dentro <= 19 && arara() >= 0) || armario()) && roupasAbre(dentro == 17 ? 1 : dentro == 19 ? 2 : dentro == 18 ? 4 : 0)) { roupasCamera(); return 1; }
    if ((novo & PAD_TRIANGLE) && (vitrine = arara()) >= 0) { som("menu_ok", 70); tAviso = 0; return 1; }
    if (cardapio >= 0) {
        if (novo & (PAD_DOWN | PAD_UP)) { cardapio = (cardapio + (novo & PAD_DOWN ? 1 : 2)) % 3; som("menu_mexe", 70); }
        if (novo & PAD_CIRCLE) cardapio = -1;
        else if (novo & PAD_CROSS) {
            int pr = COMIDA[dentro][cardapio].preco;
            if (dinheiro < pr) aviso_ = "Not enough money";
            else { dinheiro -= pr; vida += COMIDA[dentro][cardapio].cura; if (vida > 100) vida = 100; som("dinheiro", 80); aviso_ = "Enjoy your meal"; fala(vozSala() < 0 ? 10 : vozSala(), 2, 2, 3); if (cardapio < 2) { gestoCome(); cardapio = -1; } else { void gestoBebe(void); gestoBebe(); cardapio = -1; } }
            tAviso = 2.5f;
        }
        return 1;
    }
    {   /* porta automatica do hospital, para sair */
        float ex = px - INFO[dentro].portaX, ez = pz + INFO[dentro].portaY, d2_ = ex * ex + ez * ez; if (d2_ > 6) portaLonge = 1;
        if (dentro == 8 && trem == V_NADA && lx * lx + ly * ly > .2f) { /* tres escadas para a rua; as duas do saguao saem nas outras entradas da mesma estacao */
            static const float SAI8[2][3] = {{-9.3f, 4.03f, 5.95f}, {11.1f, 4.03f, 5.95f}}; int k, i, v; float a, b;
            for (k = 0; k < 2; k++) { a = px - SAI8[k][0]; b = pz + SAI8[k][1]; if (fabsf(a) > 1.8f || fabsf(b) > .8f || fabsf(py - SAI8[k][2]) > 1) continue;
                float md = 60 * 60, m2 = 60 * 60; int o1 = -1, o2 = -1; for (i = 0; i < NP; i++) if (P[i].qual == 8 && i != saiuDe) { a = P[i].ax - P[saiuDe].ax; b = P[i].az - P[saiuDe].az; a = a * a + b * b; if (a < md) { m2 = md; o2 = o1; md = a; o1 = i; } else if (a < m2) { m2 = a; o2 = i; } }
                v = k && o2 >= 0 ? o2 : o1; if (v >= 0) { saiuDe = v; portaVaiAntes(v); } sai(); return 1; }
        }
        if (dentro >= MROOM) { int k, m = -1; float md = 1e9f; for (k = NP; k < NQ; k++) if (P[k].qual == dentro) { float a = px - P[k].ix, b = pz + P[k].iy, c = (py + P[k].ly - P[k].ay) * 2; a = a * a + b * b + c * c; if (a < md) { md = a; m = k; } } if (m >= 0) { INFO[dentro].portaX = P[m].ix; INFO[dentro].portaY = P[m].iy; if (md < 2.6f && m != saiuDe) { saiuDe = m; portaVaiAntes(m); } } } /* leaves by the door it is at */
        if (dentro == 23) { int k, m = -1; float md = 1e9f; for (k = 0; k < NP; k++) if (P[k].qual == 23) { float a = px - P[k].ix, b = pz + P[k].iy; a = a * a + b * b; if (a < md) { md = a; m = k; } } if (m >= 0) { INFO[23].portaX = P[m].ix; INFO[23].portaY = P[m].iy; if (md < 2.6f && m != saiuDe) { saiuDe = m; portaVaiAntes(m); } } } /* clube: duas saidas, o pe da escada em caracol (rua da frente) e a porta ao lado do bar (rua de tras) */
        if (dentro == 8 && portaLonge && trem == V_NADA && fabsf(ez) < 2 && fabsf(ex) < 1 && fabsf(py - (nav ? nav->sz : py)) < 1 && lx * lx + ly * ly > .2f) { sai(); return 1; } /* subiu o corredor: ja sai na rua */
        /* hospital: sai so com Triangulo na porta (a porta automatica entrava e saia sozinha) */
    }
    if (dentro == 8 && tremAnda(dt)) return 1;
    if (dentro == 8 && (novo & PAD_TRIANGLE) && py < .5f) { if (dinheiro < 2) { aviso_ = "Not enough money"; tAviso = 2; } else { tremAbre(); dinheiro -= 2; statAdd(ST_TRAINS, 1); trem = V_CHEGA; tTrem = 0; tremLado = px > 1.4f ? 1 : -1; sentido = (int)tremLado; parada = paradaPerto(P[saiuDe].ax, P[saiuDe].az, 0); } return 1; }
    if (dentro == 8 && (novo & PAD_TRIANGLE)) { int k = trilho(); if (k) { const float *q = TRILHO[k == 1]; px = q[0]; pz = -q[1]; py = q[2]; escurece = 1.2f; som("porta", 60); return 1; } }
    if (novo & PAD_TRIANGLE) {
        float dx = px - INFO[dentro].balcaoX, dz = pz + INFO[dentro].balcaoY, ex = px - INFO[dentro].portaX, ez = pz + INFO[dentro].portaY;
        if (dentro == 2 && fabsf(px - PISTA) < 3.2f && -pz > .3f) {
            if (dinheiro < 10) { aviso_ = "Not enough money"; tAviso = 2.5f; }
            else { dinheiro -= 10; bolicheComeca(); } 
        }
        else if (dentro == 28 && lostRaiva > 0 && dx * dx + dz * dz < 2.6f) { aviso_ = "Nobody will serve you now"; tAviso = 2.5f; }
        else if (dentro < 2 && dx * dx + dz * dz < 6.5f && salaMedo()) { aviso_ = "Nobody will serve you now"; tAviso = 2.5f; }
        else if (dentro < 2 && dx * dx + dz * dz < 6.5f) { cardapio = 0; som("menu_ok", 70); }
        else if (dentro >= 3 && dx * dx + dz * dz < 2.6f) {
            extern int minutos; tAviso = 3;
            if (dentro <= 4 || dentro == 10 || dentro == 15 || dentro == 16) { (void)minutos; tAviso = 0; camaR = rumo = camaRumo(); camaFase = 1; tCama = 0; salvou = 0; } /* deita: camaAnda faz o resto */
            else if (dentro == 5 || SALA_SHOW || dentro == 14 || SALA_BAR) { if (dinheiro < 4) aviso_ = "Not enough money"; else { int bebadoBebe(void); void gestoBebe(void); dinheiro -= 4; vida = vida > 75 ? 100 : vida + 25; aviso_ = SALA_BAR || SALA_SHOW ? bebadoBebe() ? "You're getting drunk. Don't drive!" : "Drink: +25 health" : "Coffee: +25 health"; gestoBebe(); fala(vozSala() < 0 ? 10 : vozSala(), 2, 2, 3); } }
            else if (dentro == 7) ; /* r87: internet.c, sentado num dos computadores */
            else if (dentro == 8) aviso_ = "Tickets are sold on the train. Go down to the platform.";
            else if (dentro >= 17 && dentro <= 19) { extern int roupaAtual; if (roupaAtual < 0) aviso_ = "Look at the racks to buy clothes"; else { escurece = 1.2f; roupaCasa(); aviso_ = "Back in your old clothes"; } } /* no balcao: volta a roupa de antes */
            else if (dentro == 24) { extern int minutos; int salvaJogo(int); if (dinheiro < 60) aviso_ = "A room costs $60"; else { dinheiro -= 60; escurece = 1.2f; minutos = (minutos + 6 * 60) % 1440; { void semanaAnda(void); semanaAnda(); } vida = 100; aviso_ = "You slept for six hours"; { const char *salvaTexto(void); if (!salvaJogo(dentro)) aviso_ = salvaTexto(); } tAviso = 4; } } /* hotel: um quarto por seis horas; salva como a cama */
            else if (dentro == 26) { static int g_; static const char *G_[] = {"Guide: The skeletons are upstairs of the main hall.", "Guide: Please do not climb on the exhibits.", "Guide: The collection has five hundred years of history.", "Guide: The west wing is quieter at this hour."}; tAviso = 4; aviso_ = G_[g_++ & 3]; fala(vozSala(), 2, 2, 3); }
            else if (dentro == 12) { pedeCarro = 1; aviso_ = "Roman: Cousin! Take a car, it waits outside."; }
            else if (vida >= 100) aviso_ = "You are in good health"; else if (dinheiro < 50) aviso_ = "Treatment costs $50"; else { dinheiro -= 50; vida = 100; aviso_ = "Patched up: full health"; fala(vozSala() < 0 ? 10 : vozSala(), 2, 2, 3); }
        }
        else if (dentro == 2 && dx * dx + dz * dz < 6.5f) { aviso_ = "The lanes are at the back. $10 a game."; tAviso = 3.5f; fala(vozSala() < 0 ? 10 : vozSala(), 2, 2, 3); }
        else if (ex * ex + ez * ez < (dentro >= 3 ? 2.6f : 6.5f)) { sai(); return 1; }
    }
    return 0; /* o resto e o mesmo movimento da rua */
}
static void peca(const Ped_ *m, float ox, float oy, float oz, float tomba, float dir) {
    if (m->nv > 8192) return;
    float ct = cosf(tomba), st = sinf(tomba), cd = cosf(dir), sd = sinf(dir);
    /* gira em torno de dir, tomba e desgira; depois (x, y, z) local -> (x, z, -y) do mundo */
    float A[3][3] = {{cd * cd + sd * sd * ct, cd * sd - sd * cd * ct, sd * st}, {sd * cd - cd * sd * ct, sd * sd + cd * cd * ct, -cd * st}, {-sd * st, cd * st, ct}};
    float L[12] = {A[0][0], A[0][1], A[0][2], ox, A[2][0], A[2][1], A[2][2], oz, -A[1][0], -A[1][1], -A[1][2], -oy};
    int eraNoite = noite; noite = 0; luzFator = 1; cortaV = m->v; projeta(L, m->v, 6, m->nv, 1); triTela(m->tex0, m->nt, m->t, -3); cortaV = 0; noite = eraNoite;
}
void bolaDesenha(int k, float x, float y, float z) { if (k >= 0 && k < npc) peca(&pc[k], x, y, z, 0, 0); } /* bilhar: uma bola (peca do extra da sala 20) */
static void olhaJogador(Pose *s, float x, float z, float r) {
    float dx = px - x, dz = pz - z, quer = 0; if (dx * dx + dz * dz < 12) { quer = atan2f(dx, dz) - r; quer = atan2f(sinf(quer), cosf(quer)); if (fabsf(quer) > 1.8f) quer = 0; if (quer > 1) quer = 1; if (quer < -1) quer = -1; }
    s->olha += (quer - s->olha) * .1f;
}
/* ---- quem esta na sala reage: arma apontada ou tiro faz levantar as maos ou se abaixar; quem leva tiro cai. 0 a 7: gente em pe; 8 a 15: sentados e atendentes */
#define NRE 96 /* 0 to 7 who attends standing, 8 to 15 chairs and counters, 16 on the people of a nightclub (nightclub.h) */
enum { R_NADA, R_RENDE, R_ABAIXA, R_CAIDO, R_MORTOSENTA };
static struct { int est, saude, vivo_; float t, x, y, z, r, m; u32 visto; } RE[NRE]; static float medo_; static int tirosV; extern int baleados, atropelos;
static void reageZera(void) { int i; memset(RE, 0, sizeof RE); for (i = 0; i < NRE; i++) RE[i].saude = 100; medo_ = 0; tirosV = tiros; }
int salaMedo(void) { return interior && medo_ > 0; }
static int vozDe(int i) { static const s8 V_[NF] = {8, 9, 10, 10, 11, 12, 13, 2, 39, 40, 41}; int k, g = 0; if (i < 8) { for (k = 0; k < (int)(sizeof GENTE / sizeof *GENTE); k++) if (GENTE[k].sala == dentro && g++ == i) return V_[(int)GENTE[k].mod]; return i & 7; } { int salaAtende(int), vozSala_(void); if (salaAtende(i - 8) && vozSala_() >= 0) return vozSala_(); } return (i * 5 + dentro) & 7; }
int salaAlvo(int i, float *x, float *y, float *z) { if (!interior || dentro < 0 || i < 0 || i >= NRE || !RE[i].visto || quadroN - RE[i].visto > 3 || RE[i].est >= R_CAIDO) return 0; *x = RE[i].x; *y = RE[i].y; *z = RE[i].z; return RE[i].saude; }
int salaEstado(int i) { return RE[i].est; } /* teste */
/* parede de verdade entre os dois (balcao e mesa nao escondem ninguem) */
int salaVisao(float x, float z) { float dx = x - px, dz = z - pz, d = sqrtf(dx * dx + dz * dz); int k, n = (int)(d / .3f), s = 0; if (!nav || dentro < 3) return 1; for (k = 2; k < n - 2; k++) { float u = k / (float)n; s = navEm(px + dx * u, -(pz + dz * u)) == -32767 ? s + 1 : 0; if (s > 1) return 0; } return 1; }
static int lostSenta(int k); static void lostBriga(void); static int lostTem(void);
static void assusta(int i, float t) { if (RE[i].est >= R_CAIDO) return; if (dentro == 28 && lostTem() && i != 12) { lostBriga(); return; } if (RE[i].est == R_NADA) { RE[i].est = (i * 7 + dentro) % 5 < 3 ? R_RENDE : R_ABAIXA; RE[i].m = 1; if (i % 3 == 0) fala(vozDe(i), 5, 2, 2); } if (RE[i].t < t) RE[i].t = t; }
void salaFere(int i, int dano, int bala) { float dx = px - RE[i].x, dz = pz - RE[i].z, d = sqrtf(dx * dx + dz * dz); int k; if (i < 0 || i >= NRE || RE[i].est >= R_CAIDO) return; RE[i].saude -= dano; fala(vozDe(i), bala ? 9 : 4, d, 2);
    if (RE[i].saude <= 0) { RE[i].est = R_CAIDO; RE[i].vivo_ = cosf(atan2f(dx, dz) - RE[i].r) >= 0; RE[i].m = 1; RE[i].t = 0; if (bala) { void notasPoe(float, float, float); baleados++; notasPoe(RE[i].x, RE[i].y, RE[i].z); } } for (k = 0; k < NRE; k++) assusta(k, 12); medo_ = 12; }
static void reageAnda(void) { /* uma vez por quadro, antes de desenhar a gente */
    int i; float dt = dtQuadro; if (pausado) return; if (medo_ > 0) medo_ -= dt; if (tiros != tirosV) { tirosV = tiros; medo_ = 12; for (i = 0; i < NRE; i++) assusta(i, 9 + i % 4); }
    for (i = 0; i < NRE; i++) { float x, y, z; if (mirando && arma && salaAlvo(i, &x, &y, &z)) { float g = atan2f(x - px, z - pz) - yaw, d = (x - px) * (x - px) + (z - pz) * (z - pz); g = fabsf(atan2f(sinf(g), cosf(g))); if (dentro == 28 && lostTem() && i != 12) { if (d < 196 && g < .25f && salaVisao(x, z)) lostBriga(); continue; } /* apontar a arma para um dos Lost ja comeca a briga */ if (d < 81 && g < .4f) { assusta(i, 5); medo_ = medo_ > 5 ? medo_ : 5; } }
        if (RE[i].est == R_RENDE || RE[i].est == R_ABAIXA) { RE[i].t -= dt; if (RE[i].t <= 0) { RE[i].est = R_NADA; RE[i].m = 1; } } }
}
/* ---- os Lost (sala 28): membros do moto clube, com pistola. Conversam e bebem; com um tiro ou com a arma apontada para eles, viram inimigos e atiram. Nao saem do bar.
   0 a 4 em pe (alvos 0 a 4 da mira); 5 a 8 nas banquetas (alvos 8 a 11): estes levantam quando a briga comeca */
#define NLOST 9
static Modelo lostM[3]; static Late lost_[3]; static int lostOk, lostMao, lostC[8];
static struct { float x, y, r, cad, clarao; int anda, queda; Pose p; } LO[NLOST];
int quedaDe(float r, float dx, float dz);
static void lostInicia(void) {
    static const char *cl[8] = {"idle", "run", "mira", "cai", "cai_t", "cai_e", "cai_d", "conversa1"}; int i, k; static char a[3][16];
    for (i = 0; i < 3; i++) { sprintf(a[i], "LOST%d.DAT", i); lost_[i].m = &lostM[i]; lost_[i].file = a[i]; lost_[i].anim = "GANG0A.DAT"; if (!lateNow(&lost_[i])) return; }
    for (k = 0; k < 8; k++) lostC[k] = modeloClipe(&lostM[0], cl[k]); for (k = 0; k < (int)lostM[0].nb; k++) if (!strcmp(lostM[0].os[k].nome, "Char_R_Hand")) lostMao = k; lostOk = 1;
}
static void lostLeave(void) { int i; if (!lost_[0].m) return; for (i = 0; i < 3; i++) lateDrop(&lost_[i]); lostOk = 0; }
static int lostTem(void) { return lostOk; }
static int lostAlvo(int i) { return i < 5 ? i : i + 3; }
static void lostEntra(void) {
    static const float P0[5][3] = {{-3.2f, 5.9f, 1.57f}, {-2.0f, 1.0f, 1.57f}, {-.8f, 1.0f, -1.57f}, {1.6f, -4.2f, PI}, {9.6f, .6f, -1.57f}}; int i; lostRaiva = 0; memset(LO, 0, sizeof LO);
    for (i = 0; i < NLOST; i++) { if (i < 5) { LO[i].x = P0[i][0]; LO[i].y = P0[i][1]; LO[i].r = P0[i][2]; } LO[i].cad = 1 + i * .37f; LO[i].p.sobre = -1; LO[i].p.mistura = 1; LO[i].p.clipe = -1; LO[i].p.tempo = i * .7f; }
}
static int lostSenta(int k) { return dentro == 28 && lostOk && k < 4; } /* banquetas: membros do clube */
static void lostBriga(void) { int i; if (lostRaiva <= 0) { for (i = 5; i < NLOST; i++) if (!LO[i].anda && i - 5 < nlug) { LO[i].x = lug[i - 5].x - .55f; LO[i].y = lug[i - 5].y; LO[i].r = lug[i - 5].r; LO[i].anda = 1; } fala(1, 5, 2, 3); } lostRaiva = 25; }
int lostEstado(int *vivos) { int i, n = 0; for (i = 0; i < NLOST; i++) n += RE[lostAlvo(i)].est != R_CAIDO; *vivos = n; return lostRaiva > 0; } /* teste */
static void lostAnda(void) {
    int i, j; float dt = pausado ? 0 : dtQuadro; if (dentro != 28 || !lostOk) return; if (lostRaiva > 0) { lostRaiva -= dt * .5f; if (vida <= 0) lostRaiva = 0; }
    for (i = 0; i < NLOST; i++) {
        int a = lostAlvo(i), h; Modelo *m = &lostM[i % 3]; Pose *s = &LO[i].p; if (i >= 5 && !LO[i].anda) continue; /* ainda na banqueta */
        h = navEm(LO[i].x, LO[i].y); float y = h > -32767 ? h * .01f : nav->sz, z = -LO[i].y, dx = px - LO[i].x, dz = pz - z, d = sqrtf(dx * dx + dz * dz) + .01f;
        RE[a].x = LO[i].x; RE[a].y = y; RE[a].z = z; RE[a].visto = quadroN ? quadroN : 1; s->sobre = -1;
        if (RE[a].est == R_CAIDO) { if (!LO[i].queda) { LO[i].queda = 1 + quedaDe(LO[i].r, dx, dz); s->clipe = -1; s->olha = 0; } poseToca(s, lostC[2 + LO[i].queda], dt, 0, m); }
        else if (lostRaiva <= 0) { olhaJogador(s, LO[i].x, z, LO[i].r); poseToca(s, i == 1 || i == 2 ? lostC[7] : lostC[0], dt, 1, m); }
        else {
            int ve = salaVisao(LO[i].x, z); float q = atan2f(dx, dz) - LO[i].r; q = atan2f(sinf(q), cosf(q)); LO[i].r += q * (1 - expf(-9 * dt)); s->olha = 0;
            if ((!ve || d > 9) && d > 2.2f) { /* procura o jogador: tenta em frente e desvia dos moveis e dos colegas */
                static const float DV[7] = {0, .5f, -.5f, 1, -1, 1.6f, -1.6f}; float g0 = atan2f(dx, dz); int foi = 0;
                for (j = 0; j < 7 && !foi; j++) { float g = g0 + (i & 1 ? DV[j] : -DV[j]), nx = LO[i].x + sinf(g) * 3.4f * dt, nz = z + cosf(g) * 3.4f * dt; int o_, livre = navCabe(nx + sinf(g) * .15f, -(nz + cosf(g) * .15f), y) && navEm(nx, -nz) < 25; /* nao sobe em sofa nem mesa */ for (o_ = 0; o_ < NLOST && livre; o_++) if (o_ != i && RE[lostAlvo(o_)].est != R_CAIDO && (o_ < 5 || LO[o_].anda)) { float ex = LO[o_].x - nx, ey = LO[o_].y + nz; if (ex * ex + ey * ey < .36f && ex * sinf(g) - ey * cosf(g) > 0) livre = 0; }
                    if (livre) { LO[i].x = nx; LO[i].y = -nz; LO[i].r = g; foi = 1; } }
                poseToca(s, foi ? lostC[1] : lostC[0], dt, 1, m);
            } else { poseToca(s, lostC[0], dt, 1, m); }
            if (ve && d < 14) { s->sobre = lostC[2]; s->tSobre = m->cl[lostC[2]].dur * .5f; LO[i].cad -= dt; if (LO[i].cad <= 0 && fabsf(q) < .4f && vida > 0) { LO[i].cad = 1.8f + (i * 7 + quadroN) % 5 * .3f; som("pistola", 75); LO[i].clarao = .07f; if ((quadroN * 13 + i * 5) % 10 < 7) vida -= coberto && !mirando ? 1 : 4; } }
        }
        modeloPose(m, s); s->temPose = 1; modeloDesenha(m, s, LO[i].x, y, z, LO[i].r);
        if (lostRaiva > 0 && RE[a].est != R_CAIDO) { armaDesenha(0, s->G[lostMao], LO[i].x, y, z, LO[i].r); if (LO[i].clarao > 0) { LO[i].clarao -= dt; brilho(LO[i].x + sinf(LO[i].r) * .75f, y + 1.45f, z + cosf(LO[i].r) * .75f, .35f, 255, 200, 110, 110); } }
    }
}
/* escolhe o clipe de quem reage; 0: segue a rotina normal. senta: fica na cadeira, so o tronco e os bracos reagem */
static int reagePose(int i, Modelo *m, Pose *s, float x, float y, float z, float r, int senta) {
    int c = -1, e = RE[i].est; float u; RE[i].x = x; RE[i].y = y; RE[i].z = z; RE[i].r = r; RE[i].visto = quadroN ? quadroN : 1; if (RE[i].m > 0) { RE[i].m = 0; s->tMist = .3f; if (!senta) s->clipe = -1; }
    if (senta) { c = modeloClipe(m, "rende_fica"); if (e == R_CAIDO) { s->sobre = -1; s->olha = 0; u = s->inclina; s->inclina = u + (1.05f - u) * .16f; s->torce = .25f; return 0; } if (e != R_NADA && c > 0) { s->sobre = c; s->tSobre = fmodf(s->tSobre + dtQuadro, m->cl[c].dur); s->inclina = e == R_ABAIXA ? .35f : 0; } else { s->sobre = -1; s->inclina = 0; } return 0; }
    s->inclina = s->torce = 0; if (e == R_NADA) return 0; s->sobre = -1; s->olha = 0;
    c = modeloClipe(m, e == R_RENDE ? "rende_fica" : e == R_ABAIXA ? "agacha" : RE[i].vivo_ ? "cai" : "cai_t"); if (c < 0 || !m->ncl) return 0; poseToca(s, c, dtQuadro, e == R_RENDE, m);
    if (e == R_ABAIXA && s->tempo > m->cl[c].dur * .45f && RE[i].t > .8f) s->tempo = m->cl[c].dur * .45f; return 1; }
/* SALAS.DAT: lugares de sentar e balcoes tirados dos moveis de cada sala. Os corpos sao os dos pedestres, com os clipes de sentar do jogo */

#include "nightclub.h"
static struct { Modelo m; const Modelo *de; Pose p; int pronto, clipe, dg; float ox, oy, oz; } *sent;
Modelo *pedModelo(int i);
/* r86: quem atende em cada casa. Ate a r85 a tabela mandava o atendente da lan house (FUNC6) para o Superstar, o Perestroika, a lanchonete, o clube de comedia, o Comrades e o pub, e vendedores de roupa para boates, hotel e museu.
   -1 a -7: STAFF0..6.DAT (barman, garconete, atendente do cafe, porteiro do hotel, armeiro, Mickey do Comrades, seguranca): so o da sala fica na memoria */
#define STAFF(k) (-1 - (k))
static const s8 ATENDE[NSALA] = {0, 1, 2, 3, 3, STAFF(2), 4, 6, 3, STAFF(0), 3, 3, 3, 3, STAFF(1), 3, 3, 9, 8, 10, STAFF(0), STAFF(4), STAFF(4), STAFF(0), STAFF(3), STAFF(5), STAFF(6), STAFF(0), STAFF(0), STAFF(0), STAFF(7), STAFF(7)}; /* 7: the barman of the clubs of Tony Prince */
static Modelo staff_; static int staffQ = -1, staffId = -1;
static Modelo *staffDe(int k) { extern int modeloIdFixo; int i, era = modeloIdFixo; char a[16]; if (staffQ == k) return staff_.nv ? &staff_ : staffM(3); if (staffId < 0) { staffId = texNovo(); for (i = 1; i < 8; i++) texNovo(); }
    if (staff_.nv) { espera(); for (i = 0; i < (int)staff_.ntx; i++) texSolta(staffId + i); modeloSolta(&staff_); } sprintf(a, "STAFF%d.DAT", k); modeloIdFixo = staffId; if (!modeloLe(&staff_, a, 0)) memset(&staff_, 0, sizeof staff_); modeloIdFixo = era; staff_.semVerso = 1; staffQ = k; return staff_.nv ? &staff_ : staffM(3); }
static void staffDrop(void) { int i; if (staff_.nv) { espera(); for (i = 0; i < (int)staff_.ntx; i++) texSolta(staffId + i); modeloSolta(&staff_); } staffQ = -1; }
static Modelo *atendente(void) { int a = ATENDE[dentro]; return a < 0 ? staffDe(-1 - a) : staffM(a); }
int atendeQual(void) { return dentro < 0 || dentro >= 32 ? 99 : ATENDE[dentro]; } /* bancada */
/* o corpo sai dos pedestres carregados: se ainda nao havia nenhum pronto (jogo comecando na sala, textura subindo), sentados() tenta de novo */
static void sentaUm(int k) {
    if (lug[k].tipo == 3 && clubN) return; /* r87: the club has its own dancers */
    static const char *MESA[] = {"sentado_come", "sentado", "sentado_come", "conversa1"};
    Modelo *pedModeloSexo(int, int); int dg_ = lug[k].tipo == 3 ? (k + segundos / 40) & 3 : 0;
    Modelo *b = lug[k].tipo == 3 ? pedModeloSexo(!(dg_ & 1), k * 5 + dentro) : lug[k].tipo == 2 ? atendente() : dentro == 6 && lug[k].tipo == 1 ? staffM(4) : lostSenta(k) ? &lostM[(k + 5) % 3] : pedModelo((k * 5 + dentro * 3) & 15); if (!b || !FUNC(2).ncl) return;
    sent[k].m = *b; sent[k].de = b; modeloAnimDe(&sent[k].m, staffM(2)); /* mesmo esqueleto */
    sent[k].clipe = modeloClipe(staffM(2), lug[k].tipo == 2 ? "idle" : lug[k].tipo == 1 ? (k % 3 == 2 ? "sentado" : "sentado_digita") : dentro == 6 ? "sentado" : MESA[k % 3]);
    if (lug[k].tipo == 3) { char c_[8]; sprintf(c_, "danca%d", dg_); modeloAnim(&sent[k].m, "DANCA.DAT"); sent[k].clipe = modeloClipe(&sent[k].m, c_); sent[k].dg = sent[k].m.an != FUNC(2).an; if (!sent[k].dg) sent[k].clipe = modeloClipe(staffM(2), "idle"); /* a danca nao coube: fica parado */ } else sent[k].dg = 0; /* boate: dancando com os clipes do jogo */
    sent[k].p.sobre = -1; sent[k].p.mistura = 1; sent[k].p.clipe = sent[k].clipe; sent[k].p.tempo = k * 1.37f; sent[k].pronto = 1;
}
int sentadosProntos(void) { int k, m = 0; for (k = 0; k < nlug; k++) if (sent && sent[k].pronto) m |= 1 << k; return m; } /* bancada */
int sentadosInfo(char *r) { int k, o = 0; for (k = 0; k < nlug; k++) { Pose *s = &sent[k].p; o += sprintf(r + o, " [%d p%d e%d c%d t%.1f o %.2f %.2f %.2f G %.2f %.2f %.2f nv %d]", k, sent[k].pronto, RE[8 + k].est, sent[k].clipe, s->tempo, sent[k].ox, sent[k].oy, sent[k].oz, s->G[1][3], s->G[1][7], s->G[1][11], *(int *)&sent[k].m); } r[o++] = 10; r[o] = 0; return o; }
int salaLugarOcupado(float x, float z) { int k; for (k = 0; k < nlug; k++) if (sent && sent[k].pronto) { float a = lug[k].x - x, b = -lug[k].y - z; if (a * a + b * b < .8f * .8f) return 1; } return 0; } /* r87: a cadeira do computador ja tem dono */
static void sentaTodos(void) {
    static u8 *arq; int k; nlug = 0; reageZera(); if (dentro >= 32 || (!arq && !(arq = leTudo("SALAS.DAT")))) return; /* SALAS.DAT tem todas as salas (as lojas de armas, 21 e 22, ficavam sem vendedor) */
    u8 *d = arq + dentro * (4 + 8 * 24); nlug = *(u32 *)d; lug = (Lugar *)(d + 4); if (nlug > 8) nlug = 8;
    if (!sent) sent = memalign(16, 8 * sizeof *sent);
    if (!sent) { nlug = 0; return; }
    memset(sent, 0, 8 * sizeof *sent); if (dentro == 28) lostInicia(); lostEntra(); { int i_; for (i_ = 0; i_ < (int)(sizeof GENTE / sizeof *GENTE); i_++) if (GENTE[i_].sala == dentro && temFunc[GENTE[i_].mod]) staffM(GENTE[i_].mod); if (dentro == 6 || dentro == 8) for (i_ = 0; i_ < 4 && i_ < ngente; i_++) if (temFunc[QUEM[dentro][i_]]) staffM(QUEM[dentro][i_]); }
    if (dentro > 7 && dentro != 9 && dentro != 14 && dentro < 17) return;
    clubOpen(); for (k = 0; k < nlug && !clubN; k++) if (lug[k].tipo == 3) { int mapaAbre(u32); mapaAbre(640 * 1024); animPrepara("DANCA.DAT"); break; } /* boate: garante o lugar da danca antes de tudo */
    for (k = 0; k < nlug; k++) sentaUm(k);
}
static void sentados(void) {
    int k, j;
    for (k = 0; k < nlug; k++) {
        if (lostSenta(k) && LO[k + 5].anda) continue; /* levantou para brigar */
        if (!sent[k].pronto && (quadroN + k * 3) % 20 == 0 && (dentro <= 7 || dentro == 9 || dentro == 14 || dentro >= 17)) sentaUm(k);
        if (!sent[k].pronto) continue;
        { int pedSegura(const Modelo *), q_ = lostSenta(k) ? 1 : pedSegura(sent[k].de); if (q_ < 0) sent[k].pronto = 0; if (q_ <= 0) continue; } /* a textura saia da memoria de video durante o show e a pessoa sumia */
        Lugar *l = &lug[k]; Pose *s = &sent[k].p; Modelo *m = &sent[k].m; float sr = sinf(l->r), cr = cosf(l->r), z0 = -l->y;
        float W = M[2][0] * l->x + M[2][1] * (l->piso + 1) + M[2][2] * z0 + M[2][3]; if (W < -1 || W > 22 || (W < 2.4f && SALA_SHOW && showParte() >= 0)) continue;
        if (l->tipo == 3) { /* dancando; com tiro ou briga larga a danca e reage como os outros */
            if (RE[8 + k].est && sent[k].dg) { sent[k].dg = 0; modeloAnimDe(m, staffM(2)); sent[k].clipe = modeloClipe(m, "idle"); s->clipe = -1; s->sobre = -1; }
            if (!reagePose(8 + k, m, s, l->x, l->piso, z0, l->r, 0)) { s->sobre = -1; poseToca(s, sent[k].clipe, dtQuadro, 1, m); } modeloPose(m, s); modeloDesenha(m, s, l->x, l->piso, z0, l->r); continue;
        }
        if (l->tipo == 2) { /* atende: parado, e de vez em quando fala */
            int c = modeloClipe(m, ((segundos + k * 5) % 13) < 4 ? "conversa1" : "idle"); if (!reagePose(8 + k, m, s, l->x, l->piso, z0, l->r, 0)) { olhaJogador(s, l->x, z0, l->r); poseToca(s, c, dtQuadro, 1, m); } modeloPose(m, s); modeloDesenha(m, s, l->x, l->piso, z0, l->r); continue;
        }
        if (sent[k].pronto == 1) { /* uma vez: quadril no assento, pes no chao */
            modeloPose(m, s); const float *g = s->G[1]; float dy = l->assento + .13f - (l->piso + 1 + g[11]); if (dy > .35f) dy = .35f; if (dy < -.25f) dy = -.25f;
            sent[k].ox = g[3]; sent[k].oy = dy; sent[k].oz = g[7]; sent[k].pronto = 2;
            if (dy < .12f) for (j = 2; j < 4; j++) if (m->memb[j][2] >= 0) { const float *f = s->G[m->memb[j][2]]; s->ik[j].alvo[0] = f[3]; s->ik[j].alvo[1] = f[7]; s->ik[j].alvo[2] = f[11] - dy; s->ik[j].peso = 1; }
        }
        float x = l->x + cr * sent[k].ox - sr * sent[k].oz, z = z0 - sr * sent[k].ox - cr * sent[k].oz;
        reagePose(8 + k, m, s, x, l->piso, z, l->r, 1); if (!RE[8 + k].est) olhaJogador(s, l->x, z0, l->r); poseToca(s, sent[k].clipe, RE[8 + k].est ? 0 : dtQuadro * (.85f + k * .05f), 1, m);
        if (((quadroN + k) & 1) || !s->temPose || W < 3) modeloPose(m, s);
        modeloDesenha(m, s, x, l->piso + sent[k].oy, z, l->r);
    }
}
/* bilhar: o adversario e um pedestre carregado, com os clipes da atendente (mesmo esqueleto) */
static void bilharOutro(void) {
    int bilharAtivo(void), pedSegura(const Modelo *); void bilharAdversario(const Modelo *, float); Modelo *pedModeloSexo(int, int); static Modelo m; static const Modelo *de; if (!bilharAtivo()) { de = 0; return; } if (!FUNC(2).ncl) return;
    if (!de) { Modelo *b = pedModeloSexo(1, 2); if (!b) b = pedModelo(2); if (!b) return; de = b; m = *b; modeloAnimDe(&m, staffM(2)); }
    { int q_ = pedSegura(de); if (q_ < 0) de = 0; if (q_ <= 0) return; } { int bilharAndando(void); bilharAdversario(bilharAndando() ? de : &m, dtQuadro); } /* r80: a atendente nao tem o clipe de andar: em volta da mesa vale o do proprio corpo (deslizava) */
}
/* na rua: a entrada do clube de comedia (no fundo do recuo) e a do hotel acesas, para achar a porta */
void portasBrilham(void) { int i; float t = .8f + .2f * sinf(quadroN * .08f); if (interior) return; for (i = 0; i < NP; i++) { if (P[i].qual != 23 && P[i].qual != 24 && P[i].qual < 27) continue; float dx = P[i].x - px, dz = P[i].z - pz, s = sinf(P[i].fora), c = cosf(P[i].fora); int c_ = P[i].qual == 23, k; if (dx * dx + dz * dz > 70 * 70) continue;
        int b_ = P[i].qual >= 27; float f_ = b_ ? -.8f : 1.1f, e_ = b_ ? .85f : 1.5f; for (k = -1; k <= 1; k += b_ + 1) brilho(P[i].x + s * f_ + c * k * e_, P[i].y + (c_ ? 2.5f : 2.9f), P[i].z + c * f_ - s * k * e_, .75f, 255, c_ ? 90 : 190, c_ ? 220 : 110, (int)(60 * t)); } }
void interiorDesenha(void) {
    int k, g_ = 0;
    if (dentro < 0) return;
    reageAnda();
    if (dentro == 32) { void marNoite(float); marNoite(-13.33f); }
    if (dentro == 32) { void malhaSalaFaixa(u8 *, int, float, int, int, float); const Parte *q_ = (const Parte *)salaMalha; int a_ = 0; while (a_ < salaNp && !(q_[a_].fl & 1)) a_++; malhaSalaFaixa(salaMalha, salaNp, salaY0, 0, a_, 0); malhaSalaFaixa(salaMalha, salaNp, salaY0, a_, salaNp, -100); } else if (trem != V_VIAGEM) malhaSala(salaMalha, salaNp, salaY0); { void screensDraw(void), shardsStep(float), shardsDraw(void); screensDraw(); if (!pausado) shardsStep(dtQuadro); shardsDraw(); } if (dentro == 8) tremDesenha(); if (trem == V_VIAGEM) return;
    if (dentro == 20) { void bilharMesa(const void *, int); bilharMesa(0, extra[0]); bilharOutro(); } /* bolas de bilhar */
    if (dentro == 9) { /* Perestroika: as luzes dos lustres e luminarias (achadas na malha: pecas claras no alto) brilham laranja */
        /* o halo fica do tamanho da luminaria e na posicao dela (lista de objetos da sala): lustre do salao, arandelas e luzes de teto. Antes eram 25 halos de 2 a 4 m soltos pelo teto */
        static const float ARAN[][3] = {{11.0f, 2.82f, -.36f}, {11.0f, 2.82f, 6.57f}, {-10.53f, 2.87f, 3.13f}, {2.52f, 3.93f, -9.38f}, {-2.02f, 3.93f, -9.38f}}, TETO_[][3] = {{.23f, 4.2f, 15.77f}, {6.93f, 3.97f, 15.0f}, {-6.19f, 4.37f, -13.94f}, {-1.93f, 5.37f, -12.28f}, {2.28f, 5.37f, -12.28f}, {-5.12f, 4.2f, 15.77f}};
        int l_; float tr_ = .95f + .05f * sinf(quadroN * .07f); brilho(.25f, 4.0f, 3.64f, 2.3f, 255, 125, 35, (int)(78 * tr_)); brilho(.25f, 3.5f, 3.64f, .7f, 255, 190, 100, 60);
        for (l_ = 0; l_ < 8; l_++) brilho(.25f + 1.05f * cosf(l_ * PI / 4), 3.75f, 3.64f + 1.05f * sinf(l_ * PI / 4), .3f, 255, 150, 55, (int)(58 * tr_)); /* a coroa de cristais do lustre */
        {   /* as 23 velas das mesas, na posicao da chama do modelo do jogo (cabaret_flame); cada uma treme no seu ritmo */
            static const float VELA[][3] = {{-7.14f, 1.13f, 3.07f}, {-7.14f, 1.13f, 6.87f}, {-5.99f, 1.00f, -0.61f}, {5.85f, 0.99f, 5.91f}, {6.47f, 0.99f, -1.84f}, {5.08f, 2.62f, -6.62f}, {-4.71f, 2.62f, -6.62f}, {-9.31f, 2.62f, -6.62f}, {-8.05f, 1.15f, 3.07f}, {-6.21f, 1.15f, 3.07f}, {-8.05f, 1.15f, 6.87f}, {-6.21f, 1.15f, 6.87f}, {-9.24f, 1.00f, -1.06f}, {-6.74f, 0.99f, -3.54f}, {-2.47f, 1.00f, -3.24f}, {5.91f, 1.00f, 8.24f}, {6.04f, 1.00f, 1.10f}, {2.98f, 1.00f, -3.20f}, {9.19f, 1.00f, -3.77f}, {2.89f, 2.62f, -6.62f}, {7.47f, 2.62f, -6.62f}, {-7.01f, 2.62f, -6.62f}, {-2.56f, 2.62f, -6.62f}};
            for (l_ = 0; l_ < (int)(sizeof VELA / sizeof *VELA); l_++) { float t_ = quadroN * .11f + l_ * 2.3f, v_ = .85f + .1f * sinf(t_) + .07f * sinf(t_ * 2.7f); brilho(VELA[l_][0], VELA[l_][1] + .02f, VELA[l_][2], .5f * v_, 255, 120, 30, (int)(84 * v_)); brilho(VELA[l_][0], VELA[l_][1] + .02f, VELA[l_][2], .07f, 255, 215, 130, 110); } }
        for (l_ = 0; l_ < 5; l_++) brilho(ARAN[l_][0], ARAN[l_][1], ARAN[l_][2], .34f, 255, 170, 80, (int)(80 * tr_)); for (l_ = 0; l_ < 6; l_++) brilho(TETO_[l_][0], TETO_[l_][1], TETO_[l_][2], .3f, 255, 215, 160, 60);
        }
    if (SALA_SHOW) { void showDesenha(void); showDesenha(); }
    if (dentro == 2 && extra[0] >= 0) {
        if (jogo != B_NAO) {
            float a_ = pinoAlto(); for (k = 0; k < 10; k++) if (!pino[k].caiu || ((jogo == B_ROLA || jogo == B_CONTA) && !jaCaido[k] && pino[k].y < PINOS + 1.9f)) peca(&pc[extra[0]], pino[k].x, pino[k].y, .1f + (pino[k].caiu ? 0 : a_), pino[k].queda * 1.5f, pino[k].dir);
            if (jogo == B_MIRA || jogo == B_FORCA) { /* the way of the ball with this spin and strength, only its first half */
                float v = 6.5f + (jogo == B_FORCA ? forca : .5f) * 6, y; for (y = .9f; y < 8.5f; y += .45f) { float t = y / v, x = bx + .5f * girou * .55f * t * t; if (fabsf(x - PISTA) > .64f) break; brilho(x, .135f, -(FALTA + y), .035f, 255, 170, 95, (int)(105 * (1 - y / 9))); } }
            if (extra[1] >= 0 && jogo != B_FIM) { float h_; if (jogo == B_FORCA || jogo == B_MIRA || naMaoBola()) peca(&pc[extra[1]], mBola[0], -mBola[2], mBola[1], 0, 0); else if (jogo == B_ROLA) { h_ = .42f - 4.9f * tJogo * tJogo; peca(&pc[extra[1]], bx, by, h_ > .14f ? h_ : .14f, by * 6, 0); } }
        }
    }
    for (k = 0; k < (int)(sizeof GENTE / sizeof *GENTE) && g_ < 8; k++) {
        if (GENTE[k].sala != dentro || !temFunc[GENTE[k].mod]) continue; if (dentro == 9 && showParte() >= 0) continue; /* cena: ninguem em pe na frente da camera */
        Modelo *m = staffM(GENTE[k].mod); Pose *s = &pose_[g_++];
        int c = CF[GENTE[k].mod][(int)GENTE[k].fala]; static u32 antes[8]; u32 ag = ciclos(); float dt = antes[g_ - 1] ? (ag - antes[g_ - 1]) / 294912000.0f : 0; antes[g_ - 1] = ag; if (dt > .1f) dt = .1f;
        float y_ = nav && dentro >= 3 ? (navEm(GENTE[k].x, GENTE[k].y) > -32767 ? navEm(GENTE[k].x, GENTE[k].y) * .01f : nav->sz) : piso(GENTE[k].x, GENTE[k].y);
        if (!reagePose(g_ - 1, m, s, GENTE[k].x, y_, -GENTE[k].y, GENTE[k].r, 0)) { s->sobre = -1; poseToca(s, c, dt, 1, m); } modeloPose(m, s); s->temPose = 1;
        modeloDesenha(m, s, GENTE[k].x, y_, -GENTE[k].y, GENTE[k].r);
    }
    if (dentro == 6 || dentro == 8) for (k = 0; nav && k < ngente && k < 4 && g_ < 8; k++) { /* hospital: medicos e visitas de pe */
        int q_ = QUEM[dentro][k]; if (!temFunc[q_]) continue;
        Modelo *m = staffM(q_); Pose *s = &pose_[g_++]; float *l_ = gente + k * 3; int h_ = navEm(l_[0], l_[1]);
        float y_ = h_ > -32767 ? h_ * .01f : py; if (!reagePose(g_ - 1, m, s, l_[0], y_, -l_[1], l_[2], 0)) { olhaJogador(s, l_[0], -l_[1], l_[2]); s->sobre = -1; poseToca(s, CF[q_][k % 3], dtQuadro, 1, m); } modeloPose(m, s); modeloDesenha(m, s, l_[0], y_, -l_[1], l_[2]);
    }
    sentados(); clubDraw(); lostAnda(); { void actorsRoom(float dt); actorsRoom(dtQuadro); }
}
int assentoTeste(int k, float *x, float *y, float *z, float *r) { if (k >= nlug) return -1; *x = lug[k].x; *y = lug[k].piso; *z = -lug[k].y; *r = lug[k].r; return lug[k].tipo;
}
int salaAtual(void) { return dentro; } int minijogo(void) { int bilharAtivo(void); return dentro >= 0 && (jogo != B_NAO || bilharAtivo()); } /* bowling or pool: they have their own screen */ void avisoTela(const char *s, float t) { aviso_ = s; tAviso = t; } void avisoAnda(float dt) { if (tAviso > 0) tAviso -= dt; }
int interiorOcupado(void) { int bilharAtivo(void), webAtiva(void); return dentro >= 0 && (showAtivo() || roupasMenu() || vitrine >= 0 || cardapio >= 0 || jogo != B_NAO || camaFase || trem != V_NADA || bilharAtivo() || webAtiva()); }
void cenaComeca(void) { if (interior) interiorFecha(); salaCena = 1; interiorComeca(3); if (dentro != 3) salaCena = 0; } 
/* cenas avulsas do menu de debug. 1 a 4 e 6 na cidade, 5 dentro do navio (e emenda na 6, o desembarque) */
extern int minutos; extern float cenaBase[3]; static struct { int sala, minutos; float x, y, z, r; int put; } cv;
void showComeca(void), showCarrega(void), carrosCena(int), carrosModelosLivres(void), pedsModelosLivres(void);
static void cenaFecha(void) { if (cenaMundo) showPara(); if (interior) interiorFecha(); cenaMundo = 0; }
/* a script puts Niko somewhere while a scene is on: he goes there when it ends (closing the room of the scene left it hung) */
int scenePut(float x, float y, float z, float r) { if (!cenaN) return 0; cv.sala = -1; cv.x = x; cv.y = y; cv.z = z; cv.r = r; cv.put = 1; return 1; }
void storyPut(float x, float y, float z, float r);
static void cenaFim(void) { cargaInicia(0); cenaFecha(); cenaN = 0; carrosCena(0); minutos = cv.minutos; if (cv.sala >= 0) interiorComeca(cv.sala); else { cx = cv.x; cz = cv.z; cy = cv.y + 2; px = cv.x; pz = cv.z; atualiza(); enche(); persPoeY(cv.x, cv.y, cv.z, cv.r); } cargaFim(); if (cv.put) { cv.put = 0; storyPut(cv.x, cv.y, cv.z, cv.r); } }
/* r88: the scenes the missions ask for, from 12 on */
typedef struct { const char *name; s8 room; float at[3]; } MoreScene; static const MoreScene MORE_[] = {
#include "scene_table.h"
};
#define NMORE (int)(sizeof MORE_ / sizeof *MORE_)
void cenaNova(int n) {
    static const float ONDE[11][3] = {{-650, -697, 8}, {-650, -697, 8}, {776, 233, 4}, {2307, 172, 5}, {0, 0, 0}, {752, -212, 5}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {1381, 621, 41}}; static const s16 HORA[11] = {-1, -1, -1, 23 * 60, 23 * 60, 23 * 60, -1, -1, -1, -1, -1};
    static const s8 SALA_C[11] = {-1, -1, -1, -1, 32, -1, 36, 37, 33, 34, 35}; const MoreScene *more = n > 11 && n <= 11 + NMORE ? &MORE_[n - 12] : 0; int room = more ? more->room : SALA_C[n - 1], hour = more ? -1 : HORA[n - 1]; /* sala de cada cena; -1: na cidade */
    if (!cenaN) { cv.sala = interior ? dentro : -1; cv.minutos = minutos; cv.x = px; cv.y = py; cv.z = pz; cv.r = rumo; cv.put = 0; }
    cargaInicia(0); cenaFecha(); cenaN = n; arma = 0; minutos = hour < 0 ? cv.minutos : hour;
    if (room >= 0) { cenaBase[0] = cenaBase[1] = cenaBase[2] = 0; if (!salaAbre(room)) { cenaFim(); cargaFim(); return; } dentro = room; nlug = 0; interior = 1; px = pz = 0; py = 0; showComeca(); showCarrega(); }
    else { const float *o = more ? more->at : ONDE[n - 1]; cenaBase[0] = o[0] + 150; cenaBase[1] = o[2]; cenaBase[2] = 575 - o[1]; cenaMundo = 1; carrosCena(1); pedsModelosLivres(); carrosModelosLivres(); cidadeSolta(); px = cx = cenaBase[0]; py = cenaBase[1]; cy = py + 2; pz = cz = cenaBase[2]; showComeca(); showCarrega(); atualiza(); enche(); }
    cargaFim();
}
/* r76: primeira partida, sem jogo salvo: Platypus, desembarque, The Cousins Bellic e o apartamento */
static int abertura; int cenaAbertura(void) { return abertura; }
void cenaPrimeira(void) { abertura = 1; cenaNova(5); }
void cenaVolta(void) { if (cenaN) { if (cenaN == 5) cenaNova(6); else if (abertura) { abertura = 0; cenaFecha(); cenaN = 0; carrosCena(0); minutos = cv.minutos; cenaComeca(); } else cenaFim(); return; } interiorFecha(); salaCena = 0; interiorComeca(3); }
/* r88: the names the original scripts give to the rooms, and the place of the door in the city (for them Niko is there while he is inside) */
u32 scHash(const char *s); u32 roomKey(void) { static const struct { s8 n; const char *s; } R_[] = {{2, "Bowl_GtaMloRoom"}, {3, "shitholerm"}, {4, "bronxsaveroom01"}, {9, "Caberet_room"}, {10, "PlayXroom"}, {25, "vladsbaroom"}, {37, "vladsbaroom"}}; u32 i; if (dentro < 0 || cenaN || salaCena) return 0; for (i = 0; i < sizeof R_ / sizeof *R_; i++) if (R_[i].n == dentro) return scHash(R_[i].s); return 1000 + dentro; }
/* the frame of the room: for the scripts the people and Niko keep their places of the city while the room is drawn at the origin */
int roomFrame(void) { return dentro >= 0 && (nav || dentro < 3) && !cenaN && !salaCena; }
void roomIn(float *x, float *y, float *z, float *r) { float c = cosf(lugar_[3]), s = sinf(lugar_[3]), dx = *x - lugar_[0], dz = *z - lugar_[2]; *x = dx * c - dz * s; *z = dx * s + dz * c; if (y) *y -= lugar_[1]; if (r) *r -= lugar_[3]; }
void roomOut(float *x, float *y, float *z, float *r) { float c = cosf(lugar_[3]), s = sinf(lugar_[3]), lx = *x, lz = *z; *x = lugar_[0] + c * lx + s * lz; *z = lugar_[2] - s * lx + c * lz; if (y) *y += lugar_[1]; if (r) *r += lugar_[3]; }
int roomPlace(float x, float y, float z); int roomAt(float x, float y, float z) { int i, m = 0; float md = 16 * 16; if (roomFrame() && salaCobre(x, z) && fabsf(y - lugar_[1]) < 7 && (dentro < MROOM || roomPlace(x, y, z) == dentro || roomPlace(x, y + 1, z) == dentro)) return 1000 + dentro; if ((i = roomPlace(x, y, z)) >= MROOM) return 1000 + i; for (i = 0; i < NP; i++) if (P[i].qual >= 0 && P[i].qual < 3 && fabsf(P[i].ly - y) < 3) { float a = x - P[i].lx, b = z - P[i].lz, c = cosf(P[i].giro), s = sinf(P[i].giro), u = a * c - b * s, v = -(a * s + b * c); if (u > INFO[P[i].qual].x0 - 1.5f && u < INFO[P[i].qual].x1 + 1.5f && v > INFO[P[i].qual].y0 - .3f && v < INFO[P[i].qual].y1 + 1.5f) return 1000 + P[i].qual; } /* the restaurants and the bowling, of one floor */
    for (i = 0; i < NP; i++) if (P[i].qual >= 3 && P[i].qual != 8 && fabsf(P[i].ly - y) < 5) { float a = P[i].lx - x, b = P[i].lz - z, d = a * a + b * b; if (d < md) { md = d; m = 1000 + P[i].qual; } } return m; }
/* the box of a room goes past its street door: on the pavement in front of the door it is not inside any more */
int roomPast(int k, float x, float y, float z) { int i; if (k < MROOM) return 0; for (i = 0; i < NQ; i++) if (P[i].qual == k && fabsf(P[i].ay - y) < 3) { float a = x - P[i].lx, b = z - P[i].lz, c = cosf(P[i].giro), s = sinf(P[i].giro), u = a * c - b * s - P[i].ix, v = -(a * s + b * c) - P[i].iy, d = u * P[i].nx + v * P[i].ny, l = u * P[i].ny - v * P[i].nx; if (d > 1.2f && d < 8 && fabsf(l) < 5) return 1; } return 0; }
int roomDoor(float *q) { if (dentro < 0 || cenaN || salaCena || saiuDe < 0 || !P[saiuDe].achou) return 0; q[0] = P[saiuDe].x; q[1] = P[saiuDe].y; q[2] = P[saiuDe].z; q[3] = 0; return 1; }
void interiorSai(void) { if (dentro >= 0) sai(); } int benchRoom(int n) { int i, m = -1; float md = 1e9f; for (i = 0; i < NQ; i++) if (P[i].qual == n) { float a = P[i].ax - px, b = P[i].az - pz; if (a * a + b * b < md) { md = a * a + b * b; m = i; } } if (m < 0 || !salaAbre(n)) return 0; { float x = px, y = py, z = pz; int near_ = md < 8 * 8; portaVaiAntes(m); P[m].achou = 1; if (near_) { fx = x; fy = y; fz = z; primeira = 0; } } entra(m); return 1; } void benchBowl(void) { px = PISTA; pz = -1.5f; } void benchBowlEnd(void) { if (jogo == B_NAO) return; if (nl < 14 && !herTurn) { int k; for (k = 0; k < 18; k++) lances[k] = other_.l[k] = 4; nl = other_.nl = 18; quadro_ = other_.q = 9; bola = 0; other_.b = 0; emPe = 10; } }
/* r88: the scenes the original scripts ask for by name (START_CUTSCENE_NOW). 0: this one is not converted */
void carsScene(int on); static int sceneAsked; static const struct { const char *name; s8 n; } SCENE[] = {{"intro", 5}, {"rom1_b", 0}, {"rom2_a", 7}, {"vla1_a", 8}, {"fau5_a", 9}, {"n1_a2", 10}, {"rom8_c", 3}, {"rp_14", 4}, {"fin_1bb", 1}, {"fin_1ab", 2}};
int sceneOn(void) { return sceneAsked && (cenaN || salaCena || showAtivo()); }
int sceneStart(const char *name) { u32 i; char b[20]; extern int dirigindo; void persForaDoCarro(void); for (i = 0; i < 19 && name[i]; i++) b[i] = name[i] >= 'A' && name[i] <= 'Z' ? name[i] + 32 : name[i]; b[i] = 0;
    for (i = 0; i < sizeof SCENE / sizeof *SCENE; i++) if (!strcmp(SCENE[i].name, b)) { if (dirigindo >= 0) persForaDoCarro(); carsScene(1); sceneAsked = 1; if (SCENE[i].n) cenaNova(SCENE[i].n); else cenaComeca(); if (!cenaN && !salaCena) { sceneAsked = 0; carsScene(0); return 0; } return 1; }
    { u32 arqTamanho(const char *); char f[16]; for (i = 0; i < (u32)NMORE; i++) if (!strcmp(MORE_[i].name, b)) { sprintf(f, "CENA%d.DAT", (int)i + 12); if (!arqTamanho(f)) return 0; if (dirigindo >= 0) persForaDoCarro(); carsScene(1); sceneAsked = 1; cenaNova(i + 12); if (!cenaN) { sceneAsked = 0; carsScene(0); return 0; } return 1; } } return 0; }
void sceneStep(void) { if (sceneAsked && !cenaN && !salaCena) { sceneAsked = 0; carsScene(0); } }
int interiorEsconde(void) { return (salaCena && dentro == 3) || SCENE_ROOM || (cenaN && dentro >= 0) || jogo == B_CONTA || jogo == B_FIM; }
/* ---- the score of the alley: ten frames in the colours of its own screens */
static int inicioQ(int f) { int i = 0, k; for (k = 0; k < f; k++) i += i < nl && lances[i] == 10 ? 1 : 2; return i; }
static int somaAte(int f) { int s = 0, k, i = 0, d; for (k = 0; k <= f; k++) { if (i >= nl) return -1; if (lances[i] == 10) { if (i + 2 >= nl) return -1; s += 10 + lances[i + 1] + lances[i + 2]; i++; } else { if (i + 1 >= nl) return -1; d = lances[i] + lances[i + 1]; if (d == 10) { if (i + 2 >= nl) return -1; s += lances[i + 2]; } s += d; i += 2; } } return s; } /* -1: still waits for the next balls */
static void meio(float x, float y, float s, u32 c, const char *t) { escreve(x - larguraTexto(t) * s * .5f, y, s, c, t); }
static void placarBoliche(float e) {
    const float W = 38 * e, U = 56 * e, X0 = LARG / 2 - (9 * W + U + 48 * e) / 2, Y = 26; int f, i, tot = 0; char s[16];
    for (f = 0; f < 10; f++) {
        float x = X0 + f * W, w = f == 9 ? U : W, q = f == 9 ? w / 3 : w / 2; int agora = f == quadro_ && jogo != B_FIM, n = f == 9 ? 3 : 2, c; char m[3] = {0, 0, 0}; i = inicioQ(f);
        if (f < 9) { if (i < nl) { int a = lances[i]; if (a == 10) m[1] = 'X'; else { m[0] = a ? '0' + a : '-'; if (i + 1 < nl) { int b = lances[i + 1]; m[1] = a + b == 10 ? '/' : b ? '0' + b : '-'; } } } }
        else { int de = 10, novo = 1; for (c = 0; c < 3 && i + c < nl; c++) { int v = lances[i + c]; if (novo && v == 10) m[c] = 'X'; else if (v == de && v) { m[c] = '/'; de = 10; novo = 1; } else { m[c] = v ? '0' + v : '-'; de -= v; novo = 0; } } }
        retangulo(x, Y, w - 1.5f, 14, agora ? 198 : 120, agora ? 0 : 0, agora ? 112 : 58, 0x78); caixa(x, Y + 14, w - 1.5f, 40, 0x58); sprintf(s, "%d", f + 1); meio(x + w / 2, Y - .5f, .72f, agora ? 0x80808080 : 0x80606060, s);
        for (c = 0; c < n; c++) { if (c == n - 1 || f == 9) retangulo(x + c * q, Y + 14, q - 1.5f, 19, 172, 74, 140, agora && c == bola ? 0x50 : 0x24); if (m[c]) { s[0] = m[c]; s[1] = 0; meio(x + (c + .5f) * q, Y + 15, .95f, m[c] == 'X' || m[c] == '/' ? 0x80426080 : 0x806b6b6b, s); } }
        if ((i = somaAte(f)) >= 0) { tot = i; sprintf(s, "%d", i); meio(x + w / 2, Y + 35, .95f, 0x806b6b6b, s); }
    }
    { float x = X0 + 9 * W + U; retangulo(x, Y, 48 * e, 14, 188, 130, 74, 0x78); caixa(x, Y + 14, 48 * e, 40, 0x58); meio(x + 24 * e, Y - .5f, .72f, 0x80808080, "TOTAL"); sprintf(s, "%d", tot); meio(x + 24 * e, Y + 21, 1.35f, 0x80426080, s); }
    if (duel) { const char *w = herTurn ? storyFriendName() : "Niko"; int a, n_; float x = X0; sides(); for (tot = a = 0; a < 10; a++) if ((i = somaAte(a)) >= 0) tot = i; (void)n_; sides(); escreve(x, Y + 58, .95f, 0x80808080, w); sprintf(s, "%s  %d", herTurn ? "Niko" : storyFriendName(), tot); escreve(X0 + 9 * W + U + 48 * e - larguraTexto(s) * .8f, Y + 59, .8f, 0x80606060, s); }
}
static void fimBoliche(float e) { /* the end: the score counts up */
    int n, p = placar(&n), v = tJogo < 1.2f ? (int)(p * suave(tJogo / 1.2f)) : p; float a = tJogo < .3f ? tJogo / .3f : 1, x = LARG / 2 - 120 * e, y = 112; char s[32]; u32 A = (u32)(128 * a) << 24;
    caixa(x, y, 240 * e, 214, (int)(0x60 * a)); retangulo(x, y, 240 * e, 3, 198, 0, 112, (int)(128 * a)); cartao(p == 300 ? C_300 : C_LOGO, x + 40 * e, y + 10, 160 * e, 80, A | 0x808080);
    sprintf(s, "%d", v); titulo(LARG / 2 - larguraTitulo(s) * .5f * 1.5f, y + 94, 1.5f, A | 0x426080, s);
    { static const char *N[3] = {"Strikes", "Spares", "Best game"}; int q[3], k; q[0] = nStrike; q[1] = nSpare; q[2] = stat_[ST_BOWLBEST]; for (k = 0; k < 3; k++) { escreve(x + 24 * e, y + 146 + k * 20, .95f, A | 0x606060, N[k]); sprintf(s, "%d", q[k]); escreve(x + 216 * e - larguraTexto(s) * .95f, y + 146 + k * 20, .95f, A | 0x808080, s); } }
    if (tJogo > .6f) dicaMeio(ALT - 40, .85f, "X: done");
}
void interiorHud(void) {
    int i; char s[64]; float e = LARG / 512.0f;
    if (dentro < 0) {
        if (tAviso > 0) texto(LARG / 2 - larguraTexto(aviso_) / 2, ALT - 148, aviso_);
        for (i = 0; i < 2; i++) {
            int k = perto_[i]; if (k < 0) continue;
            float dx = carrinho[k].x - px, dz = carrinho[k].z - pz;
            if (dx * dx + dz * dz < 2.6f * 2.6f && fabsf(carrinho[k].y - py) < 2.5f) { texto(LARG / 2 - 84, ALT - 122, "Triangle: hot dog ($3)"); return; }
        }
        if (maquinaPerto() >= 0) { const char *q_ = "Triangle: buy a Sprunk ($1)"; texto(LARG / 2 - larguraTexto(q_) / 2, ALT - 122, q_); return; }
        if (noAcesso()) { const char *q_ = "Triangle: up to the platform"; texto(LARG / 2 - larguraTexto(q_) / 2, ALT - 122, q_); return; }
        if (naParada()) { const char *q_ = semEscada(px, pz) >= 0 && ruaEk >= 0 ? "Triangle: take the train ($2)   Square: street" : "Triangle: take the train ($2)"; texto(LARG / 2 - larguraTexto(q_) / 2, ALT - 122, q_); return; }
        for (i = 0; i < doorsNow(); i++) {
            float dx = P[i].x - px, dz = P[i].z - pz;
            if (!P[i].achou || dx * dx + dz * dz > ALCANCE(P[i].qual) || fabsf(P[i].y - py) > 2.5f) continue;
            if (P[i].qual == 15) strcpy(s, "Triangle: take the elevator"); else sprintf(s, P[i].esc > 0 ? "Subway: walk down the stairs" : "Triangle: enter %s", INFO[P[i].qual].nome); /* Middle Park East: o elevador do saguao */ texto(LARG / 2 - larguraTexto(s) / 2, ALT - 122, s); break;
        }
        return;
    }
    if (escurece > 0) { escurece -= dtQuadro; int a = (int)(escurece * 110); caixa(0, 0, LARG, ALT, a > 128 ? 128 : a); }
    if (tAviso > 0) texto(LARG / 2 - larguraTexto(aviso_) / 2, ALT - 148, aviso_);
    if (jogo != B_NAO) {
        if (jogo != B_REAGE) placarBoliche(e);
        if (jogo == B_MIRA || jogo == B_FORCA) {
            float x = LARG / 2 - 90 * e, w = 180 * e; int lit = (int)(forca * 24 + .5f); caixa(x - 12 * e, ALT - 98, w + 24 * e, 46, 0x48); retangulo(x - 12 * e, ALT - 98, w + 24 * e, 2, 188, 130, 74, 0x70);
            escreve(x, ALT - 93, .55f, 0x80606060, "SPIN"); retangulo(x + 40 * e, ALT - 85, w - 40 * e, 2, 110, 110, 110, 0x60); retangulo(x + (40 + 70) * e, ALT - 88, 1, 8, 160, 160, 160, 0x60); retangulo(x + (110 + girou * 66 - 3) * e, ALT - 89, 6 * e, 10, 230, 160, 92, 0x80);
            escreve(x, ALT - 74, .55f, 0x80606060, "POWER"); if (jogo != B_FORCA) lit = 0;
medidor(x + 40 * e, ALT - 72, 139 * e, lit / 24.0f, 24, 19); /* the red end is where the throw loses its aim */
            if (jogo == B_MIRA) dicaMeio(ALT - 40, .8f, "Left stick  position      Right stick  spin      X: hold for power      O: quit");
        }
        if (jogo == B_FIM) fimBoliche(e);
        else if (cartaN >= 0) { float T = cartaN == C_LOGO ? 1.9f : jogo == B_CONTA ? CONTA : 0, t_ = cartaT, z_, a_; if (t_ < T) { z_ = t_ < .16f ? .55f + t_ / .16f * .53f : t_ < .28f ? 1.08f - (t_ - .16f) / .12f * .08f : 1; a_ = t_ < .1f ? t_ * 10 : T - t_ < .3f ? (T - t_) / .3f : 1; if (!cartao(cartaN, LARG / 2 - 115 * z_ * e, 164 - 57 * z_, 230 * z_ * e, 114 * z_, (u32)(128 * a_) << 24 | 0x808080)) cartaT = 0; } }
        return;
    }
    if (SALA_SHOW) { void showHud(void); showHud(); if (showAtivo()) return; }
    if (roupasMenu()) { roupasDesenha(e); return; }
    if (vitrine >= 0) {
        caixa(LARG - 290 * e, 110, 268 * e, 96, 0x68); escreve(LARG - 274 * e, 122, 1.0f * e, 0x8040c8ff, ARARA[vitrine].nome);
        sprintf(s, ARARA[vitrine].preco ? "Price: $%d" : "Free", ARARA[vitrine].preco); escreve(LARG - 274 * e, 150, .9f * e, 0x80609860, s);
        escreve(LARG - 274 * e, 180, .8f * e, 0x80606060, "X: buy and wear     O: back");
        return;
    }
    if (cardapio >= 0) {
        caixa(LARG - 290 * e, 110, 268 * e, 160, 0x68); escreve(LARG - 274 * e, 122, 1.1f * e, 0x8040c8ff, INFO[dentro].nome);
        for (i = 0; i < 3; i++) {
            if (i == cardapio) retangulo(LARG - 282 * e, 154 + i * 30, 252 * e, 26, 210, 130, 30, 0x60);
            escreve(LARG - 272 * e, 159 + i * 30, .9f * e, 0x80808080, COMIDA[dentro][i].nome);
            sprintf(s, "$%d", COMIDA[dentro][i].preco); escreve(LARG - (40 + larguraTexto(s) * .9f) * e, 159 + i * 30, .9f * e, 0x80609860, s);
        }
        escreve(LARG - 274 * e, 248, .8f * e, 0x80606060, "X: buy     O: leave");
        return;
    }
    float dx = px - INFO[dentro].balcaoX, dz = pz + INFO[dentro].balcaoY, ex = px - INFO[dentro].portaX, ez = pz + INFO[dentro].portaY;
    const char *d_ = 0; { void bilharDesenha(void); int bilharAtivo(void); if (bilharAtivo()) { bilharDesenha(); return; } }
    if (dentro == 2 && fabsf(px - PISTA) < 3.2f && -pz > .3f) d_ = "Triangle: play bowling ($10)";
    else if (dentro == 8 && trem == V_VIAGEM) { static char v_[48]; int n_ = proxima(parada); sprintf(v_, "%s line. Next: stop %d%s", n_ < 11 ? "Algonquin" : "Broker", n_ < 11 ? n_ + 1 : n_ - 10, aberta(n_) ? ", elevated" : ""); d_ = v_; }
    else if (dentro == 20 && (px - 11.86f) * (px - 11.86f) + (pz - 4.5f) * (pz - 4.5f) < 1.9f * 1.9f) d_ = "Triangle: play pool ($20 bet)";
    else if (dentro == 8 && trem != V_NADA) d_ = 0;
    else if (dentro == 8 && py < .5f) d_ = "Triangle: take the train ($2)";
    else if (trilho()) d_ = trilho() == 1 ? "Triangle: down to the tracks" : "Triangle: back to the station";
    else if (dentro >= 3) { if (dx * dx + dz * dz < 2.6f) d_ = dentro <= 4 || dentro == 10 || dentro == 15 || dentro == 16 ? "Triangle: sleep" : SALA_SHOW || SALA_BAR ? "Triangle: drink ($4)" : dentro == 5 || dentro == 14 ? "Triangle: coffee ($4)" : dentro == 7 ? "" : dentro == 8 ? "Go down to the platform" : dentro == 12 ? "Triangle: borrow a car" : dentro >= 17 && dentro <= 19 ? "Triangle: your old clothes" : dentro == 24 ? "Triangle: rent a room and save ($60)" : dentro == 26 ? "Triangle: ask the guide" : dentro >= 21 ? "" : "Triangle: treatment ($50)"; else if (ex * ex + ez * ez < 2.6f) d_ = "Triangle: exit"; }
    else if (dx * dx + dz * dz < 6.5f) d_ = dentro < 2 ? "Triangle: order" : "Triangle: talk";
    else if (ex * ex + ez * ez < 6.5f) d_ = "Triangle: exit";
    if (SALA_SHOW && !d_ && showDica()) d_ = showDica();
    if (armario()) d_ = "Triangle: change clothes";
    { int k_ = arara(); static char a_[64]; if (k_ >= 0 && dentro >= 17 && dentro <= 19) d_ = "Triangle: browse the clothes"; else if (k_ >= 0) { sprintf(a_, ARARA[k_].preco ? "Triangle: look at %s" : "Triangle: take %s", ARARA[k_].nome); d_ = a_; } } /* arara da loja (ou o armario do hospital) */
    if (d_ && !camaFase) texto(LARG / 2 - larguraTexto(d_) / 2, ALT - 122, d_);
}
int interiorQual(int i) { return i < NP ? P[i].qual : -1; }
#ifndef LEVE
/* bench: goes in and out of every street door; reports the ones that leave Niko behind the front */
void benchCena(const char *n, int q); void benchWrite(const char *f, const char *t);
int benchSel(void); static void cena88(char *b, int i) { benchCena(0, 120); sprintf(b, "e%02d", i); benchCena(b, 1); benchCena(0, 60); }
void doorsBench(void) { static char r[12000]; int o = 0, i, bad = 0; char b[24]; for (i = 0; i < NQ; i++) { int q = P[i].qual, a, c; float x, z; if (q == 8 || P[i].ay > 1e8f || q >= MROOM || (benchSel() && i != benchSel())) continue; portaVai(i); benchCena(0, 10); a = inStreet(i, px, py, pz); x = px; z = pz; if (salaAbre(q)) { fx = px; fy = py; fz = pz; primeira = 0; entra(i); benchCena(0, 20); sai(); benchCena(0, 20); } c = inStreet(i, px, py, pz); bad += !a || !c; o += sprintf(r + o, "door %d %s room %d: at %.1f %.1f %.1f found %.1f %.1f, arrives %.1f %.1f %d, leaves %.1f %.1f %.1f %d%s\n", i, INFO[q].nome, q, P[i].ax, P[i].ay, P[i].az, P[i].x, P[i].z, x, z, a, px, py, pz, c, a && c ? "" : " BAD"); if (benchSel()) { extern float yaw, pit; int k, f; cena88(b, i); for (k = 0; k < 5; k++) { static const float D_[5] = {2, 4, 9, 14, 24}; px = P[i].ax + sinf(P[i].fora) * D_[k]; pz = P[i].az + cosf(P[i].fora) * D_[k]; py = chao(px, pz, P[i].ay + 1.5f); for (f = 0; f < 150; f++) { yaw = P[i].fora + PI; pit = -.02f; if (f == 80) { sprintf(b, "d%02d%d", i, k); benchCena(b, 1); } else benchCena(0, 1); } }
        if (salaAbre(q)) { entra(i); benchCena(0, 60); for (k = 0; k < 2; k++) for (f = 0; f < 120; f++) { yaw = rumo + PI + k * .7f; if (f == 60) { sprintf(b, "i%02d%d", i, k); benchCena(b, 1); } else benchCena(0, 1); } } } }
    o += sprintf(r + o, "END bad %d\n", bad); benchWrite("host:resultado.txt", r); for (;;) benchCena(0, 1); }
#endif

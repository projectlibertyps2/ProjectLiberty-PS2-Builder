/* lava-rapido e oficina de pintura (r73): Triangulo com o carro parado no ponto; a camera passeia em volta enquanto a agua, a espuma ou a nevoa de tinta trabalham */
#include "../character/model.h"
#include "stats.h"
extern int dinheiro, estrelas, buscaVisto, minutos; void brilho(float, float, float, float, int, int, int, int); void fumacaPoe(float, float, float); void cameraFixa(float, float, float, float, float);
void carroConserta(int), carroPoe(int, float, float, float), carroPintaServico(int, int); int carroCorServico(int); float carroRumoDe(int), carroAltura(int);
static const struct { float x, z; int pinta; } PT[] = {{1663.1f, 450.5f, 0}, {1995.8f, 214.6f, 0}, {-1153.4f, -1176.2f, 0}, {-1234.1f, 531.9f, 0}, {-349.8f, 79.9f, 0}, {-363.6f, 202.6f, 1}, {-157.9f, -970.0f, 1}, {861.2f, -930.0f, 1}, {1087.0f, -973.0f, 1}, {1208.2f, 865.6f, 1}};
#define NP ((int)(sizeof PT / sizeof *PT))
static float t; static int tipo = -1, qual, trocou, ponto, porta_; /* porta_: a oficina tem garagem de verdade atras da porta (1, 2 ou 3: qual modelo) */
#define DUR (tipo ? porta_ ? 12.0f : 9.0f : 16.0f) /* os oito cortes do lava-rapido pedem mais tempo */
/* r85: pecas do jogo que se mexem (LAVA.DAT): rolos, porticos e portas. So na memoria durante a cena */
void malhaObjeto(u8 *, int, float, const float *); void carroRodaGira(int, float); int mapaEsconde(float, float, float, float, float, float); void mapaDevolve(void);
#define NPC_ 7
static struct { u8 *d, *m; int np; float y0; } pc_[NPC_]; static int t0L[NPC_] = {-1, -1, -1, -1, -1, -1, -1};
static const struct { float a; } EIXOL[5] = {{0}, {-PI / 2}, {0}, {1.0126f}, {0}}; /* giro de cada lava-rapido no mapa */
static const float PORTA_Y[3] = {7.15f, 21.25f, 22.32f};
static int precisa(int i) { return tipo ? i == 3 + porta_ : i < 4; }
/* cada peca e lida sozinha (cabe em memoria apertada): LAVA.DAT = u32 n, u32 inicio[n], ..., fim; pecas alinhadas a 2048 */
int leParte(const char *, u32, u32, u8 *);
static void pecasPega(void) {
    static u32 c[16] __attribute__((aligned(64))); u32 i, j; if (!c[0] && !leParte("LAVA.DAT", 0, 64, (u8 *)c)) return;
    for (i = 0; i < NPC_ && i < c[0]; i++) { u32 tam = c[2 + i] - c[1 + i], n; u8 *p; if (!precisa(i) || pc_[i].d || !(p = memalign(64, tam))) continue; if (!leParte("LAVA.DAT", c[1 + i], tam, p)) { free(p); continue; }
        pc_[i].d = p; n = ((u32 *)p)[7]; p += 32; if (t0L[i] < 0) { t0L[i] = texNovo(); for (j = 1; j < n; j++) texNovo(); }
        for (j = 0; j < n; j++) { TexD *x = (TexD *)p; x->id = t0L[i] + j; p += texPega(x); manda(); }
        { u32 *k = (u32 *)p; Parte *q; pc_[i].np = k[1]; pc_[i].y0 = ((float *)k)[3]; pc_[i].m = p + 32; q = (Parte *)pc_[i].m; for (j = 0; j < (u32)pc_[i].np; j++) q[j].tex += t0L[i]; } }
}
static void pecasLarga(void) { u32 i, j; mapaDevolve(); espera(); for (i = 0; i < NPC_; i++) { u8 *p = pc_[i].d; u32 n; if (!p) continue; n = ((u32 *)p)[7]; p += 32; for (j = 0; j < n; j++) { TexD *x = (TexD *)p; texSolta(x->id); p += (sizeof(TexD) + x->w * x->h / 2 + 15) & ~15; } free(pc_[i].d); pc_[i].d = pc_[i].m = 0; } }
static void pecaPoe(int i, float a, float lx, float ly, float lz, float giro) { /* no lugar do lava-rapido (ou da porta), virado como ele; giro: em volta do proprio eixo de pe */
    float c = cosf(a), s = sinf(a), g = a + giro, W[12] = {cosf(g), 0, sinf(g), PT[ponto].x + c * lx + s * lz, 0, 1, 0, ly, -sinf(g), 0, cosf(g), PT[ponto].z - s * lx + c * lz}; if (pc_[i].m) malhaObjeto(pc_[i].m, pc_[i].np, pc_[i].y0, W); }
/* lava-rapido: o portico dos rolos vai da frente ate o fim e volta, devagar; o dos jatos molha antes e enxagua depois. Medidas do trilho do jogo: 3,5 m para cada lado */
static float suave(float a, float b) { float u = (t - a) / (b - a); u = u < 0 ? 0 : u > 1 ? 1 : u; return u * u * (3 - 2 * u); }
static float zRolo(void) { return 3.15f - 6.1f * suave(2.6f, 6.6f) + 6.1f * suave(7.2f, 11.2f); }
static float zJato(void) { float z = -3.3f + 5.6f * suave(.3f, 1.5f) - 5.6f * suave(1.5f, 2.8f) + 5.6f * suave(11.4f, 13) - 5.6f * suave(13.2f, 14.8f), m = zRolo() - .72f; return z > m ? m : z; }
static int jatoLiga(void) { return t < 2.8f || t > 11.3f; }
static int roloLiga(void) { return t > 2.2f && t < 11.6f; } static float t, X, Y, Z, R, tMsg_; static const char *msg_;
static const u8 TINTA[4][3] = {{200, 60, 40}, {60, 110, 200}, {210, 210, 200}, {70, 150, 80}};
void lavagemSegura(float s) { if (tipo >= 0) t = s; } /* teste */
int lavagemAtiva(void) { return tipo >= 0; }
int lavagemPonto(int i, float *x, float *z) { if (i < 0 || i >= NP) return -1; *x = PT[i].x; *z = PT[i].z; return PT[i].pinta; }
static int perto(void) { int i, m = -1; float md = 11 * 11; if (dirigindo < 0 || interior) return -1; for (i = 0; i < NP; i++) { float a = PT[i].x - px, b = PT[i].z - pz; a = a * a + b * b; if (a < md) { md = a; m = i; } } return m; }
float lavagemEscuro(void) { float a, b; if (tipo < 0) return 0; a = 1 - t / .4f; b = (t - (DUR - .5f)) / .5f; if (b > a) a = b; if (tipo) { float m = 1 - fabsf(t - DUR * .55f) / .45f; if (m > a) a = m; } return a < 0 ? 0 : a > 1 ? 1 : a; }
#define HORAS 180 /* r87: a pintura leva tres horas do relogio do jogo; elas passam com a porta fechada, no escuro, e a rua ja aparece na hora nova quando ela abre */
static void pinta_(int salto) { trocou = 1; carroConserta(qual); carroPintaServico(qual, (carroCorServico(qual) + salto) % 14); estrelas = 0; minutos = (minutos + HORAS) % 1440; }
/* devolve 1 enquanto o servico corre: os controles ficam com ele */
int lavagemAnda(float dt, u16 novo) {
    int p_; if (tMsg_ > 0) tMsg_ -= dt;
    if (tipo < 0) {
        float vx, vz; if (!(novo & PAD_TRIANGLE) || (p_ = perto()) < 0) return 0; carroEstado(dirigindo, &X, &Z, &vx, &vz); if (vx * vx + vz * vz > 9) return 0;
        { int preco = PT[p_].pinta ? 100 : 5; if (PT[p_].pinta && estrelas && buscaVisto) { msg_ = "Lose the police first"; tMsg_ = 3; som("menu_erro", 80); return 1; } if (dinheiro < preco) { msg_ = "Not enough money"; tMsg_ = 3; som("menu_erro", 80); return 1; } dinheiro -= preco; }
        som("dinheiro", 80); qual = dirigindo; tipo = PT[p_].pinta; statAdd(tipo ? ST_SPRAY : ST_WASH, 1); ponto = p_; porta_ = p_ == 5 ? 1 : p_ == 6 ? 2 : p_ == 9 ? 3 : 0; t = 0; trocou = 0; Y = carroAltura(qual); R = carroRumoDe(qual); pecasPega();
        if (!tipo) { float e = EIXOL[p_].a, d = atan2f(sinf(R - e), cosf(R - e)), g; X = PT[p_].x; Z = PT[p_].z; R = fabsf(d) < PI / 2 ? e : e + PI; if ((g = chao(X, Z, Y + 1)) > Y - 1) Y = g; } /* no meio do trilho */
        else if (porta_) { X = PT[p_].x; if (!pc_[3 + porta_].m || !mapaEsconde(X, PORTA_Y[porta_ - 1] - 2.1f, PORTA_Y[porta_ - 1] + 2.2f, PT[p_].z, 2.6f, .12f)) porta_ = 0; else { R = 0; Z = PT[p_].z - 6.5f; } }
        return 1;
    }
    if (qual != dirigindo) { pecasLarga(); tipo = -1; return 0; }
    t += dt;
    if (tipo && porta_) { float z0 = Z, g; R = t < 6.6f ? 0 : PI; Z = PT[ponto].z + (t < 6.6f ? -6.5f + 11.7f * suave(.5f, 2.7f) : 5.2f - 11.7f * suave(8.8f, 11.4f)); if ((g = chao(X, Z, Y + .8f)) > Y - .8f) Y += (g - Y) * (1 - expf(-10 * dt)); carroRodaGira(qual, fabsf(Z - z0) / .33f); }
    if (!tipo && t < 6) pecasPega(); /* o que nao coube no comeco tenta de novo */
    if (tipo == 0 || porta_) { void carroRumo(int, float); carroRumo(qual, R); } carroPoe(qual, X, Y, Z);
    { static float s_; if ((s_ -= dt) <= 0) { s_ = tipo ? 1.3f : jatoLiga() ? .7f : 1.1f; if (!porta_ || (t > 4.2f && t < 8)) som(tipo ? "rec1" : "agua", tipo ? 45 : jatoLiga() ? 90 : 60); } }
    if (!tipo && t > 6) { void carroLava(int, float); carroLava(qual, t > 13.4f ? 0 : 1 - (t - 6) / 7.4f); } /* r87: a sujeira sai com as escovas e o enxague */
    if (tipo && !trocou && t > DUR * .55f) pinta_(1 + (int)(ciclos() >> 9) % 12);
    if ((novo & PAD_CROSS) && t > 1 && t < DUR - .5f) { if (tipo && !trocou) pinta_(5); t = DUR - .5f; if (porta_) trocou = 1; }
    if (t >= DUR) { pecasLarga(); msg_ = tipo ? "Repaired and resprayed" : "Clean as new"; tMsg_ = 4; if (!tipo) minutos = (minutos + 5) % 1440; tipo = -1; }
    return 1;
}
/* lava-rapido: os oito planos do carwash.sco do jogo (camera e alvo no espaco do carro: direita, frente, altura), em cortes. Oficina: quatro planos, frente baixa, lado, alto e traseira, cada um andando devagar */
static const float CW[8][6] = {{2.4f, 8, 2, -1.2f, 0, 0}, {0, 8, 2.5f, 0, 0, 0}, {-2.4f, 8, 2, 1.2f, 0, 0}, {-2.4f, 8, .5f, 1.2f, 0, 0}, {0, 8, .25f, 0, 0, 0}, {2.4f, 8, .5f, -1.2f, 0, 0}, {-2, 4, .5f, -.8f, 0, 0}, {-2.4f, 5, .25f, -.5f, 0, 0}};
int lavagemPlano = -1; /* teste */
void lavagemCamera(void) {
    static const float C[4][4] = {{.5f, 6.2f, 1.1f, .10f}, {1.7f, 5.4f, 1.5f, -.12f}, {2.6f, 6.0f, 3.4f, .10f}, {3.9f, 5.8f, 1.2f, .12f}}, T_[4][4] = {{.16f, 6.2f, 1.1f, -.05f}, {2.98f, 6.0f, 2.2f, .05f}, {-.14f, 5.4f, 2.3f, .06f}, {3.30f, 6.4f, 1.0f, -.05f}}; int k = (int)(t / DUR * 4); float u, a, d; if (tipo < 0) return; if (k > 3) k = 3;
    if (!tipo) { int i = lavagemPlano >= 0 ? lavagemPlano : (int)(t / DUR * 8); const float *q; float s_ = sinf(R), c_ = cosf(R), o_[3], m_[3]; if (i > 7) i = 7; q = CW[i]; o_[0] = X - c_ * q[0] + s_ * q[1]; o_[1] = Y + .55f + q[2]; o_[2] = Z + s_ * q[0] + c_ * q[1]; m_[0] = X - c_ * q[3] + s_ * q[4]; m_[1] = Y + .55f + q[5]; m_[2] = Z + s_ * q[3] + c_ * q[4]; cameraFixa(o_[0], o_[1], o_[2], atan2f(m_[0] - o_[0], m_[2] - o_[2]), atan2f(m_[1] - o_[1], sqrtf((m_[0] - o_[0]) * (m_[0] - o_[0]) + (m_[2] - o_[2]) * (m_[2] - o_[2])))); return; }
    if (porta_) { float z = PT[ponto].z, ox, oy, oz, ax = X, ay = Y + .7f, az = Z; if (t < 3.6f) { ox = X + 3.6f; oz = z - 10.5f + t * .25f; oy = Y + 1.5f; az = z - 1 + suave(.5f, 2.7f) * 2; ay = Y + 1.2f; } /* de fora: entra e a porta desce */
        else if (t < 6.6f) { u = (t - 3.6f) / 3; ox = X - 1.75f + .5f * u; oz = Z - 3.9f + .7f * u; oy = Y + 1.75f; } /* dentro: a tinta */
        else if (t < 8.2f) { u = (t - 6.6f) / 1.6f; ox = X + 1.8f - .4f * u; oz = Z - 3.6f; oy = Y + 1.1f + .3f * u; }
        else { ox = X - 3.4f; oz = z - 11.5f; oy = Y + 1.25f; ay = Y + .9f; }
        cameraFixa(ox, oy, oz, atan2f(ax - ox, az - oz), atan2f(ay - oy, sqrtf((ax - ox) * (ax - ox) + (az - oz) * (az - oz)))); return; }
    if (ponto == 7 && k < 2) k = 3; else if (ponto == 8 && !k) k = 1; /* a parede da oficina fica na frente do primeiro angulo */
    { const float *q = tipo ? C[k] : T_[k]; /* o tunel do lava-rapido e estreito: a camera fica no eixo do carro */ u = fmodf(t, DUR / 4); a = R + q[0] + u * q[3]; d = q[1] - u * .25f; float ox = X + sinf(a) * d, oy = Y + q[2], oz = Z + cosf(a) * d; cameraFixa(ox, oy, oz, atan2f(X - ox, Z - oz), atan2f(Y + .7f - oy, d)); }
}
static float acaso(int i, int k) { u32 h = (u32)(i * 7919 + k * 104729 + 13); h ^= h >> 7; h *= 2654435761u; h ^= h >> 15; return (h & 1023) / 1023.0f; }
void lavagemDesenha(void) {
    int i; float s = sinf(R), c = cosf(R); if (tipo < 0) return;
#define LOCAL(l, f, x_, z_) float x_ = X + c * (l) + s * (f), z_ = Z - s * (l) + c * (f)
    if (!tipo) {
        float e = EIXOL[ponto].a, vira = cosf(R - e) > 0 ? 1 : -1, zr = zRolo(), zj = zJato(), arco = zj * vira, f_ = (fabsf(zr) - 2.05f) / .5f, ab, gr = roloLiga() ? t * 5.5f : 0; f_ = f_ < 0 ? 0 : f_ > 1 ? 1 : f_; ab = 1.30f - .52f * f_ * roloLiga(); /* os rolos fecham na frente e atras do carro */
        pecaPoe(2, e, 0, Y, zj - 2.38f, 0); pecaPoe(3, e, 0, Y, zr, 0); { int a_ = pc_[0].m ? 0 : 1, b_ = pc_[1].m ? 1 : 0; pecaPoe(a_, e, -ab, Y + 1.72f, zr, gr); pecaPoe(b_, e, ab, Y + 1.72f, zr, -gr); } /* memoria apertada: um rolo serve pelos dois */
        if (jatoLiga()) for (i = 0; i < 44; i++) { float v = t * 1.9f + acaso(i, 1), f = v - (int)v, a = acaso(i, 2) * PI, l = cosf(a) * 1.7f * (1 - f * .55f), h = .35f + sinf(a) * 1.75f * (1 - f * .4f); LOCAL(l, arco + (acaso(i, 3) - .5f) * .5f, x, z); brilho(x, Y + h, z, .09f + .16f * f, 170, 205, 235, (int)(126 * (1 - f * .8f))); }
        if (roloLiga()) for (i = 0; i < 18; i++) { float v = t * 2.6f + acaso(i, 11), f = v - (int)v; LOCAL((i & 1 ? 1 : -1) * (ab - .45f + .5f * f), zr * vira + (acaso(i, 12) - .5f) * 1.2f, x, z); brilho(x, Y + .4f + acaso(i, 13) * 1.7f - f * .3f, z, .07f + .10f * f, 200, 215, 230, (int)(110 * (1 - f))); } /* espirro das escovas */
        if (t > 2.4f && t < 12.2f) for (i = 0; i < 26; i++) { float w = .5f + .5f * sinf(t * 1.3f + i); LOCAL((acaso(i, 4) - .5f) * 1.7f, (acaso(i, 5) - .5f) * 4.0f, x, z); brilho(x, Y + .55f + acaso(i, 6) * .8f, z, .24f + .10f * w, 215, 222, 230, 96); } /* espuma */
        for (i = 0; i < 12; i++) { float v = t * 1.2f + acaso(i, 7), f = v - (int)v; LOCAL((acaso(i, 8) - .5f) * 3.2f, (acaso(i, 9) - .5f) * 5.0f, x, z); brilho(x, Y + .08f + f * .35f, z, .45f * (.4f + f), 150, 170, 185, (int)(84 * (1 - f))); } /* respingo no chao */
    } else {
        if (porta_) { float s_ = suave(2.9f, 4.1f) - suave(7.6f, 8.8f); pecaPoe(3 + porta_, 0, 0, PORTA_Y[porta_ - 1] + 3.55f * (1 - s_), .02f, 0); if (t < 4.2f || t > 7.9f) return; }
        const u8 *q = TINTA[carroCorServico(qual) & 3]; for (i = 0; i < 30; i++) { float v = t * .8f + acaso(i, 1), f = v - (int)v, lado = i & 1 ? 1 : -1; LOCAL(lado * (1.9f - f * .8f), (acaso(i, 2) - .5f) * 4.2f + sinf(t * 2) * .6f, x, z); brilho(x, Y + .5f + acaso(i, 3) * 1.0f + f * .3f, z, .28f + f * .5f, q[0], q[1], q[2], (int)(104 * (1 - f))); }
    }
}
void lavagemHud(void) {
    int p_, a; if (interior || pausado) return; if (tipo >= 0) { a = (int)(lavagemEscuro() * 128); if (a > 0) caixa(0, 0, LARG, ALT, a); if (t < 4) texto(LARG / 2 - 52, ALT - 60, "X: skip"); return; }
    if (tMsg_ > 0) { texto(LARG / 2 - larguraTexto(msg_) / 2, ALT - 122, msg_); return; }
    if ((p_ = perto()) >= 0) { const char *s = PT[p_].pinta ? "Triangle: repair and respray ($100)" : "Triangle: car wash ($5)"; texto(LARG / 2 - larguraTexto(s) / 2, ALT - 122, s); }
}
int lavagemMarca(Marca *m) { int i; for (i = 0; i < NP; i++) if ((PT[i].x - px) * (PT[i].x - px) + (PT[i].z - pz) * (PT[i].z - pz) < 220 * 220) { *m = (Marca){PT[i].x, PT[i].z, PT[i].pinta ? "P" : "W", PT[i].pinta ? 200 : 80, PT[i].pinta ? 90 : 160, PT[i].pinta ? 60 : 220}; return 1; } return 0; }

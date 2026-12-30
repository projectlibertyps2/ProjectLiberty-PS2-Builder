#include "../character/model.h"
#include "../character/ragdoll.h"
extern float M[3][4];
#define NMOD 72 /* 52 a 71: gente nova da r66, com as animacoes do PED0A (homens) e PED1A (mulheres) */ /* 50 e 51: paramedico e bombeiro, so para o socorro */
#define NRUA 50
#define DARUA(s_) ((s_) < NRUA || (s_) >= NRUA + 2) /* anda na rua (50 e 51 sao do socorro) */
#define NPED 22 /* um pouco menos gente: menos repeticao na tela */
#define VISIVEIS 9
#define RAIO_VISAO 18.0f
#define RAIO_PERTO 5.0f
enum { ANDA, PARA, CONVERSA, FOGE, AGACHA, PULA, CAIDO, LEVANTA, MORTO, BRIGA };
static const char SEXO_[] = "mfmmfmfmmfmfmfmmmmfmmmmmmmmmfffffmmfmfmmfmmfmmfmfmmm" "mmfmfmfmfmfmfmfmfmmf"; /* PED0.DAT a PED49.DAT, paramedico, bombeiro, r66 */
#define HOMEM(m) (SEXO_[m] == 'm')
enum { K_PARADO, K_ANDA, K_CORRE, K_FOGE, K_AGACHA, K_CAI, K_LEVANTA, K_PULA_E, K_PULA_D, K_FALA1, K_FALA2, K_GUARDA, K_JORNAL, K_CAI_T, K_CAI_E, K_CAI_D, K_LUTA, K_G0, K_G1, K_G2, K_AP0, K_AP1, K_EMP_F, K_EMP_T, K_DIRIGE, K_ARRANCA, K_FONE, K_DISC, K_FRIO, K_RELOG, K_FUMA, K_ESPERA, K_APRESS, NK };
static const float DUR_G[3] = {.56f, 1.28f, 1.03f}; /* clipes a 1,3x */
typedef struct { int vivo, mod, estado, clipe, par, saude, raiva, golpe, acertou; float x, y, z, r, t, susto, ex, ez, tGolpe, cad, tDor, tReage; int reage; float devolve; Pose pose; float vy; float espera, alto, base; int segurou, passo; float rBase, rAlvo, bloq, tVolta, ira, ax, az, tMede; int lado, desvia, irritou; float tDesvio; int depois; float tDepois; } Ped; /* r84: depois: o que ele faz se recupera o equilibrio */  /* r83, desvio: rBase: para onde ele ia; rAlvo: para onde vai agora; bloq: segundos sem conseguir andar; ira: segundos reclamando; ax, az, tMede: quanto andou de verdade; lado: por onde contorna */ /* espera, alto, base: motorista arrancado: quanto falta para comecar, altura do banco e altura da rua */ void carroEntrada(int i, float *x, float *z, float *y, float *r, float *alto); void poseVira(Pose *s, float a); int voa(float *x, float *y, float *z, float *v, float dt);
static Modelo mod_[NMOD]; static int nmod, C[NMOD][NK], mao[NMOD]; static Ped P[NPED]; static u8 arqDe[NMOD], gen_[NMOD], hov_[NMOD]; static int ngen_, nhov_;
static struct { u8 quer, res; float ocio; } txP[NMOD];

static float calado; static void comenta(Ped *p, float d2, int sit, int prio); static float sorte(void); extern int vida;
static int vitrine_;
/* bancada: poe a fila num clipe, parada na fracao u */
void pedsPoseTeste(int k, float u) { int i; for (i = 0; i < 5; i++) { Ped *p = &P[i]; int c; if (!p->vivo) continue; c = C[p->mod][k]; if (c < 0) continue; p->clipe = k; p->pose.clipe = c; p->pose.sobre = -1; p->pose.mistura = 1; p->pose.tempo = mod_[p->mod].cl[c].dur * u; p->pose.temPose = 0; } }
int objTeste; /* bancada: todo mundo com jornal (2) ou guarda-chuva (1) */
static int objeto(int i) { if (objTeste) return objTeste - 1; if (vitrine_) return i == 1 ? 0 : i == 2 ? 1 : -1; if (chovendo) return i % 3 == 1 ? 0 : i % 3 == 2 ? 1 : -1; return i == 2 || i == 6 ? 1 : -1; }
/* voz de cada modelo no FALAS.DAT */
static const u8 VOZ_[NMOD] = {0, 1, 2, 3, 4, 5, 6, 7, 19, 20, 21, 22, 23, 24, 25, 26, 29, 30, 31, 32, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 40, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 1, 1, 0, 3, 6, 5, 20, 7, 1, 19, 4, 21, 23, 24, 6, 2, 20, 26, 1, 29, 30, 4};
#define VOZ(m) VOZ_[m]
int naRodovia(float x, float z, float y); static float sorte(void);
/* 16 a 19: eslavos, so em Hove Beach */
static int hove(float x, float z) { return x > 900 && x < 1270 && z > 790 && z < 1230; }
/* em Hove Beach a gente fala russo: vozes do Leste Europeu do jogo (FALAS.DAT 30-38), homem ou mulher, uma por pedestre */
static const u8 RUSSO_H[5] = {30, 32, 33, 34, 35}, RUSSA_M[4] = {31, 36, 37, 38};
int pedsVivos, pedsFugindo, pedsNaRua, atropelos, baleados;
static u32 *indice; static float gx0, gz0, gcel; static int gw, gh;
#define NCAL 24 /* o minimapa ve ate 16 blocos de 64 m; sobra para os pedestres fora dele */
static struct { int bloco; volatile int pronto; u32 uso; u8 d[4096]; } cache[NCAL]; static u32 usoN; static int ncache; int soloEspera, soloFalta; /* soloEspera: pode parar o jogo para ler (troca de lugar); fora disso o que falta vale 0 e soloFalta avisa */
int solo(float x, float z) {
    if (!indice) return 1;
    int i = (int)((x - gx0) / gcel), k = (int)((z - gz0) / gcel);
    if (i < 0 || k < 0 || i >= gw * 128 || k >= gh * 128) return 0;
    int b = (k >> 7) * gw + (i >> 7), j; if (!indice[b]) return 0;
    for (j = 0; j < ncache; j++) if (cache[j].bloco == b) break;
    if (j == ncache) {
        if (ncache < NCAL) { ncache++; cache[j].bloco = -1; cache[j].pronto = 0; } else { int q, m = -1; for (q = 0; q < NCAL; q++) if (cache[q].pronto != 1 && (m < 0 || cache[q].uso < cache[m].uso)) m = q; if (m < 0) { soloFalta = 1; return 0; } j = m; }
        cache[j].bloco = -1; cache[j].pronto = 0;
        if (soloEspera || cargaAtiva()) { if (!lePedaco("CALCADA.DAT", indice[b], 4096, cache[j].d)) return 0; cache[j].pronto = 2; }
        else if (!pedePedaco("CALCADA.DAT", indice[b], 4096, cache[j].d, &cache[j].pronto)) { soloFalta = 1; return 0; }
        cache[j].bloco = b;
    }
    cache[j].uso = ++usoN; if (!cache[j].pronto) { cache[j].bloco = -1; soloFalta = 1; return 0; } /* o leitor desistiu: pede de novo na proxima */
    while (cache[j].pronto == 1 && (soloEspera || cargaAtiva())) { ioQuadro(); carregando(); }
    if (cache[j].pronto != 2) { soloFalta = 1; return 0; }
    int c = (k & 127) * 128 + (i & 127); return cache[j].d[c >> 2] >> ((c & 3) * 2) & 3;
}
/* calcada no nivel da rua: recusa telhado, marquise e subsolo. ref = altura provavel quando ha mais de um nivel */
/* viaduto, ponte e tunel nao tem pedestre: agua ou outra rua bem abaixo, ou outra rua bem acima e teto por cima */
static int viaduto(float x, float z, float y) { float tetoRua(float, float, float), a; int aguaEm(float, float); if (y > 4 && aguaEm(x, z)) return 1; a = alturaRuaPerto(x, z, y - 9, 11); if (a > -1e8f && y - a > 4.5f && y - a < 30) return 1; a = alturaRuaPerto(x, z, y + 9, 11); if (a > -1e8f && a - y > 4.5f && a - y < 30 && tetoRua(x, z, y + 1) < y + 14) return 1; return y < -2.5f; }
int naCalcada(float x, float z, float ref, float *y) {
    if (solo(x, z) != 1) return 0;
    float rua = alturaRua(x, z, ref); if (rua < -1e8) return 0;
    *y = chao(x, z, rua + 1.6f); return *y > -1e8 && fabsf(*y - rua) < 1.6f;
}
static int pisa(float x, float z) { int c = solo(x, z); return c == 1 || c == 2; }
static float paraCalcada(float x, float z, float r) {
    float d; int k;
    for (d = 1.5f; d < 25; d += 1.5f) for (k = 0; k < 16; k++) if (solo(x + sinf(k * PI / 8) * d, z + cosf(k * PI / 8) * d) == 1) return k * PI / 8;
    return r;
}
static float rumoLivre(float x, float z, float r) {
    static const float giro[] = {0, .5f, -.5f, 1.05f, -1.05f, 1.57f, -1.57f, 2.3f, -2.3f, PI}; int k;
    for (k = 0; k < 10; k++) { float a = r + giro[k]; if (pisa(x + sinf(a) * .8f, z + cosf(a) * .8f) && pisa(x + sinf(a) * 1.6f, z + cosf(a) * 1.6f)) return a; }
    return r + PI;
}
static float sorte(void) { static u32 s = 0x1234567; s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (s & 0xffff) / 65535.0f; }
/* ---- etapa B: corpos por regiao, como os grupos de pedestres do GTA III. Todos os 50 continuam no jogo; so os da regiao (ate RESP) ficam na RAM */
#define RESP 8 /* 8 corpos na memoria (~115 KB cada): com 5, dois iguais lado a lado era o comum */
static const char *nomes_[NK] = {"idle", "walk", "run", "flee", "agacha", "cai", "levanta", "pula_e", "pula_d", "conversa1", "conversa2", "guarda", "jornal", "cai_t", "cai_e", "cai_d", "luta", "golpe0", "golpe1", "golpe2", "apanha0", "apanha1", "empurrado_f", "empurrado_t", "dirige", "arrancado", "fone", "discute", "frio", "relogio", "fuma", "espera", "apressado"};
/* parado na calcada: cada um faz uma coisa, sem repetir o que o vizinho esta fazendo */
static int paradoComo(const Ped *p) { static const u8 Q[8] = {K_FONE, K_RELOG, K_FUMA, K_ESPERA, K_FONE, K_PARADO, K_FALA1, K_FALA2}; int t, j, k = K_PARADO; for (t = 0; t < 6; t++) { k = chovendo && t < 3 ? K_FRIO : Q[(int)(sorte() * 7.99f)]; if (C[p->mod][k] < 0) continue; for (j = 0; j < NPED; j++) if (&P[j] != p && P[j].vivo && P[j].estado == PARA && P[j].clipe == k && (P[j].x - p->x) * (P[j].x - p->x) + (P[j].z - p->z) * (P[j].z - p->z) < 15 * 15) break; if (j == NPED) return k; } return K_PARADO; }
static struct { u8 existe, est; u32 tam, pos; u8 *b; volatile int pv; float uso, idade; int id0; } pm[NMOD]; static int pedSai = -1; /* rodizio: este corpo nao nasce mais; quando o ultimo some da rua, outro entra */ static int lendoP = -1; /* est: 0 fora, 1 lendo, 2 pronto */
extern float velFoco; u32 arqTamanho(const char *nome);
static int pronto_(int s) { return s >= 0 && s < NMOD && pm[s].est == 2; }
static void monta(int s) { int j; Modelo *m = &mod_[s]; m->semVerso = 1; arqDe[s] = s; for (j = 0; j < NK; j++) { C[s][j] = modeloClipe(m, nomes_[j]); if (C[s][j] >= (int)m->ncl || strcmp(m->cl[C[s][j]].nome, nomes_[j])) C[s][j] = -1; } /* r80: clipe que o corpo nao tem e -1; valia 0 (parado) e as mulheres "apressadas" deslizavam em pe */ mao[s] = 0; for (j = 0; j < (int)m->nb; j++) if (!strcmp(m->os[j].nome, "Char_R_Hand")) mao[s] = j; txP[s].res = !m->txn; pm[s].est = 2; pm[s].uso = pm[s].idade = 0; }
static const char *animDe(int s) { static char b[16]; if (s < NRUA) sprintf(b, "PED%dA.DAT", s); else strcpy(b, s < NRUA + 2 || HOMEM(s) ? "PED0A.DAT" : s == 64 ? "PED13A.DAT" : "PED1A.DAT"); return b; }
static void pedCarregaJa(int s) { char a[16], b[16]; if (s >= NMOD || !pm[s].existe || pm[s].est) return; sprintf(a, "PED%d.DAT", s); strcpy(b, animDe(s)); modeloTexDepois = 1; modeloIdFixo = pm[s].id0;
    if (modeloLe(&mod_[s], a, b) && mod_[s].ncl) monta(s); else modeloSolta(&mod_[s]); modeloTexDepois = 0; modeloIdFixo = -1; }
static int pedEmUso(int s) { int i; for (i = 0; i < NPED; i++) if (P[i].vivo && P[i].mod == s) return 1; return 0; }
static Assado assaP[NMOD]; /* motoristas do transito, um por corpo carregado */
static void pedSolta(int s) { int i; u8 *q; Modelo *m = &mod_[s]; espera(); assaSolta(&assaP[s]); if (txP[s].res && m->txn) for (i = 0, q = m->txb; i < m->txn; i++) { TexD *x = (TexD *)q; texSolta(x->id); q += (sizeof(TexD) + x->w * x->h / 2 + 15) & ~15; } txP[s].res = 0; modeloSolta(m); pm[s].est = 0; }
static void pedPede(int s) { if (s >= NMOD || !pm[s].existe || pm[s].est || lendoP >= 0 || velFoco > 14) return; if (!(pm[s].b = memalign(64, (pm[s].tam + 63) & ~63))) return; pm[s].est = 1; pm[s].pos = 0; pm[s].pv = 0; lendoP = s; }
static void pedLeAnda(void) { /* leitura do corpo em pedacos de 16 KB, sem parar o jogo; no fim monta como na partida */
    int s = lendoP; char a[16], b[16]; if (s < 0 || pm[s].pv == 1) return; sprintf(a, "PED%d.DAT", s);
    if (pm[s].pos && pm[s].pv != 2) { free(pm[s].b); pm[s].b = 0; pm[s].est = 0; lendoP = -1; return; }
    if (pm[s].pos >= pm[s].tam) { strcpy(b, animDe(s)); pm[s].est = 0; modeloTexDepois = 1; modeloIdFixo = pm[s].id0; if (modeloLeMem(&mod_[s], pm[s].b, b) && mod_[s].ncl) monta(s); else modeloSolta(&mod_[s]); modeloTexDepois = 0; modeloIdFixo = -1; pm[s].b = 0; lendoP = -1; return; }
    { u32 n = pm[s].tam - pm[s].pos, l = 16384 - (pm[s].pos % 2048); if (n > l) n = l; if (pedePedaco(a, pm[s].pos, n, pm[s].b + pm[s].pos, &pm[s].pv)) pm[s].pos += n; }
}
/* regioes (eixos do PS2) e os corpos de cada uma, pelo bairro de origem no GTA IV */
static int regiao(float x, float z) { if (hove(x, z)) return 2; if (x < -650) return 4; if (x < 560) return 0; if (z < -500) return 1; if (z > 300) return 2; return 3; }
static const s8 GRUPO[5][44] = {{0, 1, 4, 5, 7, 8, 9, 10, 11, 12, 13, 25, 26, 30, 31, 33, 34, 35, 39, 40, 41, 44, 45, 46, 48, 52, 53, 54, 55, 57, 58, 59, 65, 66, 67, 69, 71, -1}, {2, 6, 14, 15, 20, 21, 22, 23, 24, 29, 34, 35, 42, 43, 44, 47, 52, 61, 56, 63, 68, 53, -1}, {16, 17, 18, 19, 3, 14, 28, 6, 13, 38, 41, 47, 40, 61, 64, 53, 62, 52, 70, -1}, {3, 15, 20, 22, 24, 27, 28, 29, 32, 12, 39, 41, 42, 43, 49, 45, 56, 55, 70, 68, 63, 59, 52, 71, -1}, {15, 27, 32, 2, 14, 23, 26, 11, 36, 37, 42, 44, 49, 41, 53, 60, 57, 62, 65, 67, 55, 64, -1}};
static int doGrupo(int r, int s) { int k; for (k = 0; GRUPO[r][k] >= 0; k++) if (GRUPO[r][k] == s) return 1; return 0; }
#define ATRAS_(x_, y_, z_) (M[2][0] * (x_) + M[2][1] * (y_) + M[2][2] * (z_) + M[2][3] < -4) /* atras da camera */
static void pedRegiaoAnda(float dt) {
    static float t_, troca; static int pedEspera; int s, r = regiao(px, pz), n = 0, nr = 0, ng = 0; pedLeAnda(); for (s = 0; s < nmod; s++) if (pm[s].est == 2) { pm[s].uso = pedEmUso(s) ? 0 : pm[s].uso + dt; if (!DARUA(s)) { if (pm[s].uso > 6) pedSolta(s); continue; } n++; nr += doGrupo(r, s); pm[s].idade += dt * (doGrupo(r, s) ? 1 : 6); }
    if ((t_ += dt) < 1) return; t_ = 0; troca += 1; while (GRUPO[r][ng] >= 0) ng++;
    if (pedSai >= 0 && pm[pedSai].est != 2) pedSai = -1;
    if (pedSai >= 0 && !txP[pedSai].quer && pm[pedSai].uso > 1.5f) { pedSolta(pedSai); n--; pedSai = -1; troca = 41; }
    else if (pedSai >= 0 && ++pedEspera > 15) { pm[pedSai].idade = 0; pedSai = -1; }
    if (pedSai < 0 && n >= RESP && troca > (velFoco > 5 ? 14 : 3) && (n > RESP || troca < 41)) { float mi = -1e9f; for (s = 0; s < nmod; s++) if (DARUA(s) && pm[s].est == 2 && pm[s].idade > 12) { int i; float v = pm[s].idade; for (i = 0; i < NPED; i++) if (P[i].vivo && P[i].mod == s && ((P[i].x - px) * (P[i].x - px) + (P[i].z - pz) * (P[i].z - pz) < 15 * 15 || !ATRAS_(P[i].x, P[i].y, P[i].z))) v -= 200; if (v > mi) { mi = v; pedSai = s; } } pedEspera = 0; } /* primeiro quem ninguem esta vendo */
    if (n > RESP) { int m = -1; float mu = 3; for (s = 0; s < nmod; s++) if (DARUA(s) && pm[s].est == 2 && !doGrupo(r, s) && !txP[s].quer && pm[s].uso > mu) { mu = pm[s].uso; m = s; } /* sai quem nao e da regiao e ninguem usa ha 3 s */
        if (m < 0 && troca > 40) for (s = 0; s < nmod; s++) if (DARUA(s) && pm[s].est == 2 && !txP[s].quer && pm[s].uso > mu) { mu = pm[s].uso; m = s; } /* variedade: de tempos em tempos troca um da propria regiao */
        if (m >= 0) { pedSolta(m); n--; if (troca > 40) troca = 0; } }
    if (n < RESP + 1 && (nr < RESP - 1 || troca > 40)) { int k, s0 = GRUPO[r][(int)(sorte() * ng) % ng]; for (k = 0; k < ng; k++) { s = GRUPO[r][(s0 + k) % ng]; if (pm[s].existe && !pm[s].est) { pedPede(s); troca = 0; break; } } }
}
static int carregados(u8 *L) { int s, n = 0; for (s = 0; s < nmod; s++) if (DARUA(s) && pm[s].est == 2 && s != pedSai) L[n++] = s; return n; }
void pedsInicia(void) {
    int i, j; char a[16], b[16];
    u32 cab[8]; propsInicia();
    if (lePedaco("CALCADA.DAT", 0, 32, cab)) {
        float *f = (float *)cab; int k; gx0 = f[0]; gz0 = f[1]; gcel = f[2]; gw = cab[3]; gh = cab[4]; indice = malloc(gw * gh * 4);
        for (k = 0; k < gw * gh; k += 1024) { int n = gw * gh - k < 1024 ? gw * gh - k : 1024; if (!lePedaco("CALCADA.DAT", 32 + k * 4, n * 4, indice + k)) { free(indice); indice = 0; break; } }
    }
    (void)j; (void)nomes_; /* etapa B: os corpos entram e saem conforme a regiao; cada PEDn.DAT tem o seu lugar fixo (o numero do arquivo) */
    for (i = 0; i < NMOD; i++) {
        sprintf(a, "PED%d.DAT", i); sprintf(b, "PED%dA.DAT", i); pm[i].tam = arqTamanho(a); if (!pm[i].tam) continue;
        pm[i].existe = 1; nmod = i + 1; animPrepara(animDe(i)); if (i == NRUA) animPrepara("PED50A.DAT"); pm[i].id0 = texNovo(); for (j = 1; j < 8; j++) texNovo(); /* 8 numeros de textura fixos por corpo */
    }
    { static const u8 INI[] = {0, 1, 2, 6, 5}; for (i = 0; i < (int)sizeof INI; i++) pedCarregaJa(INI[i]); } /* comeco: alguns corpos comuns, ja na partida */
}
int pedVelho; /* bancada: 1 = troca de corpo sem limpar a pose, como ate a r78 */ int pedsTrocas_, pedsTexSobe_; /* medidores */ int pedGemeos; /* bancada: 1 = regra antiga de repeticao */
static int naVista_(float x, float z) { float ex = x - cx, ez = z - cz; return ex * sinf(yaw) + ez * cosf(yaw) > sqrtf(ex * ex + ez * ez) * .62f; }
static void nasce(Ped *p, int i, int longe) {
    float a = sorte() * 2 * PI, d = (longe ? 22 : 6) + sorte() * 22, x, z, y;
    /* r78: ninguem aparece do nada na frente da camera: dentro da vista so nasce la no fim da rua (48 a 62 m, ja na neblina); de carro, quase todos a frente */
    if (longe && velFoco > 5 && sorte() < .8f) { a = yaw + (sorte() - .5f) * 1.5f; d = 48 + sorte() * 14; } else if (longe && sorte() < .3f) d = 48 + sorte() * 14;
    x = px + sinf(a) * d; z = pz + cosf(a) * d; if (longe && d < 48 && naVista_(x, z)) return;
    { int areaClosed(int, float, float, float); if (!naCalcada(x, z, py, &y) || naRodovia(x, z, y) || viaduto(x, z, y) || areaClosed(2, x, y, z)) return; }
    memset(p, 0, sizeof *p); p->vivo = 1; p->saude = 100; { u8 L[NMOD]; int nl = carregados(L), r = regiao(x, z), k, m = -1, nr = 0; for (k = 0; k < nl; k++) nr += doGrupo(r, L[k]); if (!nl) { p->vivo = 0; return; }
      { float melhor = 1e9f; int j; for (k = 0; k < nl; k++) { float n_ = doGrupo(r, L[k]) || !nr ? 0 : 3; for (j = 0; j < NPED; j++) { Ped *o = &P[j]; if (o == p || !o->vivo || o->mod != L[k]) continue; float a_ = o->x - x, b_ = o->z - z; n_ += a_ * a_ + b_ * b_ < (pedGemeos ? 20 * 20 : 35 * 35) ? 10 : 1; } n_ += sorte() * .9f; if (n_ < melhor) { melhor = n_; m = L[k]; } } }
      if (m < 0) m = L[(i + (int)(sorte() * nl)) % nl]; p->mod = m; } /* so corpos ja na memoria: o menos usado na tela, e nunca igual a quem esta a menos de 20 m se houver outro; os da regiao primeiro */ p->x = x; p->y = y; p->z = z; p->r = sorte() * 2 * PI; p->t = 2 + sorte() * 6; p->rAlvo = p->rBase = p->r; p->ax = x; p->az = z; p->pose.sobre = -1; p->pose.mistura = 1;
}
static int vozPed(const Ped *p) { int i = (int)(p - P); if (!hove(p->x, p->z)) return VOZ(p->mod); return HOMEM(p->mod) ? RUSSO_H[i % 5] : RUSSA_M[i % 4]; }
static int ve(const Ped *p, float d2) {
    float dx = px - p->x, dz = pz - p->z, d = sqrtf(d2), s; int k, n;
    if (d > RAIO_PERTO && sinf(p->r) * dx + cosf(p->r) * dz < -.17f * d) return 0;
    n = (int)(d / .5f);
    for (k = 1; k < n; k++) {
        s = k / (float)n; float x = p->x + dx * s, z = p->z + dz * s, ax = x, az = z;
        paredes(&ax, p->y + (py - p->y) * s, &az);
        if (fabsf(ax - x) + fabsf(az - z) > .01f) return 0;
    }
    return 1;
}
void pedsTeste(float x, float z, float r) {
    Ped *p = &P[0]; float y = chao(x, z, py + 1.5f);
    memset(p, 0, sizeof *p); p->vivo = 1; p->saude = 100; p->x = x; p->y = y > -1e8 ? y : py; p->z = z; p->r = r; p->estado = PARA; p->t = 999; p->pose.sobre = -1; p->pose.mistura = 1;
}
/* texturas sob demanda: cada modelo guarda as suas na RAM e so ocupa VRAM enquanto alguem com ele esta perto; 5 s sem uso, saem */
static int pedPronto(int m) { txP[m].quer = 1; return txP[m].res; }
void pedTexAnda(float dt) { int i, k; u8 *q; static int vez_ = -1; if (vez_ == quadroN) return; vez_ = quadroN; pedRegiaoAnda(dt); for (i = 0; i < NPED; i++) if (P[i].vivo) txP[P[i].mod].quer = 1;
    for (k = 0; k < nmod; k++) { Modelo *m = &mod_[k]; if (pm[k].est != 2 || !m->txn) continue;
        if (txP[k].quer) { txP[k].ocio = 0; if (!txP[k].res) { for (i = 0, q = m->txb; i < m->txn; i++) { q += texPega((TexD *)q); manda(); } pedsTexSobe_++; txP[k].res = 1; } }
        else if (txP[k].res && (txP[k].ocio += dt) > 5) { espera(); for (i = 0, q = m->txb; i < m->txn; i++) { TexD *x = (TexD *)q; texSolta(x->id); q += (sizeof(TexD) + x->w * x->h / 2 + 15) & ~15; } txP[k].res = 0; }
        txP[k].quer = 0; } }
Modelo *pedModelo(int i) { u8 L[NMOD]; int n = carregados(L); if (!n) return 0; i = L[(unsigned)i % n]; return pedPronto(i) ? &mod_[i] : 0; }
Modelo *pedModeloSexo(int homem, int i) { u8 L[NMOD], Q[NMOD]; int n = carregados(L), k, q = 0; for (k = 0; k < n; k++) if (HOMEM(L[k]) == homem) Q[q++] = L[k]; if (!q) return 0; i = Q[(unsigned)i % q]; return pedPronto(i) ? &mod_[i] : 0; }
int pedSegura(const Modelo *m) { int i = (int)(m - mod_); if (i < 0 || i >= nmod) return 1; if (pm[i].est != 2) return -1; return pedPronto(i); } /* quem esta sentado numa sala: pede a textura todo quadro. -1 = o corpo saiu da memoria, 0 = textura a caminho */
int pedMantem(const Modelo *m) { int i = (int)(m - mod_); return i >= 0 && i < nmod && pm[i].est == 2 && pedPronto(i); } /* quem esta em cena nao sai da memoria; 0 = ja saiu */
/* socorro: q 0 paramedico, 1 bombeiro. Le o corpo se preciso; 0 enquanto nao chega. Chamar em todo quadro em que ele esta em cena */
Modelo *pedSocorro(int q) { int s = NRUA + q; if (s >= nmod || !pm[s].existe) return 0; if (!pm[s].est) pedPede(s); if (pm[s].est != 2) return 0; pm[s].uso = 0; return pedPronto(s) ? &mod_[s] : 0; }
int pedVitima(float x, float z) { int i, m = -1; float md = 5 * 5; for (i = 0; i < NPED; i++) if (P[i].vivo && (P[i].estado == MORTO || P[i].estado == CAIDO)) { float a = P[i].x - x, b = P[i].z - z, d = a * a + b * b; if (d < md) { md = d; m = i; } } return m; }
/* o corpo no chao: peito no mundo e a direcao da cintura para a cabeca; segura = o corpo fica mais um pouco */
int pedCorpo(int i, float *c, float *dir) { Ped *p = &P[i]; const Modelo *m = &mod_[p->mod]; const float *g, *h; float s, k, a[2], b[2]; if (i < 0 || !p->vivo || (p->estado != MORTO && p->estado != CAIDO) || !m->nb) return 0; if (p->t < 6) p->t = 6; s = sinf(p->r); k = cosf(p->r); g = p->pose.G[1]; h = p->pose.G[mao[p->mod] ? 13 : 1]; { u32 j; for (j = 0; j < m->nb; j++) if (!strcmp(m->os[j].nome, "Char_Head")) h = p->pose.G[j]; }
    a[0] = p->x - k * g[3] + s * g[7]; a[1] = p->z + s * g[3] + k * g[7]; b[0] = p->x - k * h[3] + s * h[7]; b[1] = p->z + s * h[3] + k * h[7]; *dir = atan2f(b[0] - a[0], b[1] - a[1]); c[0] = a[0] + (b[0] - a[0]) * .55f; c[1] = p->y; c[2] = a[1] + (b[1] - a[1]) * .55f; return 1; }
void pedReanima(int i, int vive) { Ped *p = &P[i]; if (i < 0 || !p->vivo || (p->estado != MORTO && p->estado != CAIDO)) return; if (vive) { p->estado = CAIDO; p->saude = 60; p->t = .1f; } else p->t = 8; }
int pedsNoAlto(void) { int i, n = 0; for (i = 0; i < NPED; i++) n += P[i].vivo && P[i].y > alturaRua(P[i].x, P[i].z, P[i].y) + 3; return n; }
int pedsConversando(void) { int i, n = 0; for (i = 0; i < NPED; i++) n += P[i].vivo && P[i].estado == CONVERSA; return n; }
void pedsVitrine(void) {
    int i; vitrine_ = 1;
    for (i = 0; i < NPED; i++) P[i].vivo = 0;
    for (i = 0; i < 4; i++) {
        Ped *p = &P[i]; memset(p, 0, sizeof *p); p->vivo = 1; p->saude = 100; { u8 L[NMOD]; int nl = carregados(L); p->mod = nl ? L[i % nl] : 0; } p->pose.sobre = -1; p->pose.mistura = 1; p->t = 999;
        p->x = px - 2.4f + i * 1.6f; p->z = pz - 3.6f; p->y = py; p->r = 0; p->estado = i == 1 || i == 2 ? PULA : CONVERSA;
        p->clipe = i == 1 ? K_GUARDA : i == 2 ? K_JORNAL : i ? K_FALA2 : K_FALA1;
    }
}
/* motorista do transito; e quem e arrancado do volante foge a pe */
void motoristaPed(int i, float x, float y, float z, float r) { static Pose s; u8 L[NMOD]; int nl = carregados(L), m; if (!nl) return; m = L[(i * 5 + 3) % nl]; if (C[m][K_DIRIGE] < 0 || !pedPronto(m)) return; extern int cercaCam; if (assaComeca(&mod_[m], &assaP[m], 0) || (assaP[m].base && assaP[m].prox < assaP[m].nl)) { s.sobre = -1; s.mistura = 1; s.clipe = C[m][K_DIRIGE]; s.tempo = 0; poseLimpa(&s); modeloPose(&mod_[m], &s); assaAnda(&mod_[m], &s, &assaP[m], 99999); }
    if (assaP[m].base) { assaDesenha(&assaP[m], x, y, z, r, cercaCam); return; }
    s.sobre = -1; s.mistura = 1; s.clipe = C[m][K_DIRIGE]; s.tempo = 0; poseLimpa(&s); modeloPose(&mod_[m], &s); modeloDesenha(&mod_[m], &s, x, y, z, r); }
void pedExpulsa(int carro) {
    int i, k = -1; float md = -1, x, z, y, r; for (i = 0; i < NPED; i++) { float a = P[i].x - px, b = P[i].z - pz, d = P[i].vivo ? a * a + b * b : 1e9f; if (d > md) { md = d; k = i; } } u8 L[NMOD]; int nl = carregados(L); if (k < 0 || !nl) return; carroPorta(carro, &x, &z, &y, &r); Ped *p = &P[k];
    memset(p, 0, sizeof *p); p->vivo = 1; p->saude = 100; p->mod = L[(carro * 5 + 3) % nl]; p->x = x + cosf(r) * 1.1f - sinf(r) * 1.3f; p->z = z - sinf(r) * 1.1f - cosf(r) * 1.3f; p->y = y; p->r = r + PI * .7f; p->estado = FOGE; p->t = 7; p->pose.sobre = -1; p->pose.mistura = 1; fala(vozPed(p), 11, 2, 3);
    if (C[p->mod][K_ARRANCA] >= 0) { /* r77: o clipe dele e o do Niko puxando nascem do mesmo ponto da rua; e o clipe que o poe sentado no banco */ carroEntrada(carro, &p->x, &p->z, &p->y, &p->r, &p->alto); p->base = chao(p->x, p->z, p->y + 1); if (p->base < -1e8f || fabsf(p->base - p->y) > .6f) p->base = p->y; p->y = p->base + p->alto; p->espera = .42f; p->estado = PARA; p->t = 99; p->reage = K_ARRANCA; p->tReage = mod_[p->mod].cl[C[p->mod][K_ARRANCA]].dur; p->pose.clipe = -1; } /* o motorista e arrancado do banco (jack_driver_ds); depois foge */
}
int pedMod(int i) { return i < NPED && P[i].vivo ? P[i].mod : -1; }
void pedsClear(float x, float z, float r) { int i; for (i = 0; i < NPED; i++) { float a = P[i].x - x, b = P[i].z - z; if (P[i].vivo && a * a + b * b < r * r) P[i].vivo = 0; } } /* a mission empties a place */
void pedsSolta_(void) { int i; vitrine_ = 0; for (i = 0; i < NPED; i++) P[i].vivo = 0; }
void pedsFila(int ini) { int i; vitrine_ = 1; for (i = 0; i < NPED; i++) P[i].vivo = 0; for (i = 0; i < 5; i++) { Ped *p = &P[i]; if (ini + i >= nmod) break; pedCarregaJa(ini + i); if (!pronto_(ini + i)) continue; memset(p, 0, sizeof *p); p->vivo = 1; p->saude = 100; p->mod = ini + i; p->pose.sobre = -1; p->pose.mistura = 1; p->t = 99; p->x = px - 1.9f + i * .95f; p->z = pz - 2.6f; p->y = py; p->r = 0; p->estado = PULA; p->clipe = i & 1 ? K_FALA1 : K_PARADO; } }
int pedsDerrubados(void) { int i, n = 0; for (i = 0; i < NPED; i++) n += P[i].vivo && (P[i].estado == CAIDO || P[i].estado == LEVANTA); return n; }
int pedsPulando(void) { int i, n = 0; for (i = 0; i < NPED; i++) n += P[i].vivo && P[i].estado == PULA; return n; }
#define MB_(p) &mod_[(p)->mod], &(p)->pose, (p)->x, (p)->y, (p)->z, &(p)->r
static int perto84(const Ped *p) { float a = p->x - px, b = p->z - pz; return !interior && a * a + b * b < 48 * 48 && mod_[p->mod].ncl && pedPronto(p->mod); } /* longe fica a animacao: ninguem ve a diferenca e a vaga e de quem esta perto */
static void transito_(Ped *p) {
    int k, n = carrosN();
    if (p->estado >= CAIDO) return;
    { float vx, vz, v; int c = carroAtinge(p->x, p->y, p->z, &vx, &vz); if (c && perto84(p)) { v = sqrtf(vx * vx + vz * vz); if (bonecoAtropela(MB_(p), vx, vz, v < 14)) { if (atropeloMeu(c)) atropelos++; som("batida", v > 9 ? 70 : 45); p->estado = CAIDO; p->clipe = K_CAI; p->t = v > 14 ? 14 : 2.2f; p->ex = p->ez = p->vy = 0; p->tReage = p->tDor = 0; p->depois = 0; return; } } }
    for (k = 0; k < n; k++) {
        float x, z, vx, vz; carroEstado(k, &x, &z, &vx, &vz);
        float v2 = vx * vx + vz * vz; if (v2 < 9) continue;
        float v = sqrtf(v2), dx = p->x - x, dz = p->z - z, f = (dx * vx + dz * vz) / v, l = (dx * vz - dz * vx) / v;
        if (f > -2.4f && f < 2.6f && fabsf(l) < 1.15f) {
            if (k == dirigindo) atropelos++;
            p->estado = CAIDO; p->clipe = K_CAI; p->t = v > 14 ? 14 : 3.5f; p->ex = vx * .55f; p->ez = vz * .55f; p->r = atan2f(-vx, -vz); return;
        }
        if (p->estado != PULA && f >= 2.6f && f < 3 + v * .75f && fabsf(l) < 1.9f) {
            float s = l >= 0 ? 1 : -1;
            p->estado = PULA; p->t = .95f; p->ex = vz / v * s * 3.4f; p->ez = -vx / v * s * 3.4f; p->r = atan2f(-vx, -vz); p->clipe = s > 0 ? K_PULA_D : K_PULA_E; comenta(p, (p->x - px) * (p->x - px) + (p->z - pz) * (p->z - pz), 8, 2); return;
        }
    }
}
int quedaDe(float r, float dx, float dz) {
    float a = atan2f(dx, dz) - r; a = atan2f(sinf(a), cosf(a));
    return fabsf(a) < PI / 4 ? 0 : fabsf(a) > 3 * PI / 4 ? 1 : a > 0 ? 2 : 3;
}
/* r85: quem ja estava na mira continua nela enquanto vive, mesmo caido ou cambaleando; morto, por um instante */
int pedPreso(int i, float *x, float *y, float *z) { Ped *p = &P[i]; if (interior || i < 0 || i >= NPED || !p->vivo || (p->estado == MORTO && p->t < 17)) return 0; *x = p->x; *y = p->y; *z = p->z; return p->estado == MORTO ? 1 : p->saude; } int pedNoChao(int i) { return i >= 0 && i < NPED && (P[i].estado == CAIDO || P[i].estado == MORTO) && bonecoModo(&P[i].pose) != B_EQUIL; }
int pedAlvo(int i, float *x, float *y, float *z) { Ped *p = &P[i]; if (interior || i >= NPED || !p->vivo || p->estado == MORTO || p->estado == CAIDO) return 0; *x = p->x; *y = p->y; *z = p->z; return p->saude; }
/* r76: a explosao joga a pessoa longe; quem sobrevive levanta */
void pedArremessa(int i, float dx, float dz, float f) { static const int k[4] = {K_CAI, K_CAI_T, K_CAI_E, K_CAI_D}; Ped *p = &P[i]; float d = sqrtf(dx * dx + dz * dz) + .01f; if (i >= NPED || !p->vivo) return;
    if (perto84(p) && bonecoJoga(MB_(p), dx / d * (2.5f + 9 * f), 2.4f + 5.5f * f, dz / d * (2.5f + 9 * f), (sorte() - .35f) * 9 * f, p->estado != MORTO)) { p->ex = p->ez = p->vy = 0; p->tDor = p->tReage = 0; p->depois = 0; if (p->estado != MORTO) { p->estado = CAIDO; p->t = 2 + 2 * f; } return; }
    p->ex = dx / d * (2.5f + 9 * f); p->ez = dz / d * (2.5f + 9 * f); p->vy = 2.2f + 5.5f * f; p->clipe = k[quedaDe(p->r, -dx, -dz)]; p->pose.clipe = -1; p->pose.olha = 0; p->tDor = 0; if (p->estado != MORTO) { p->estado = CAIDO; p->t = 3.5f + 2 * f; } }
void pedMuda(int i, float x, float y, float z) { P[i].x = x; P[i].y = y; P[i].z = z; P[i].estado = PARA; P[i].clipe = K_PARADO; P[i].t = 9; P[i].saude = 100; } /* teste */
float pedRumo(int i) { return P[i].r; }
int pedDado(int i, float *q) { Ped *p = &P[i]; if (i >= NPED || !p->vivo) return -1; q[0] = p->x; q[1] = p->y; q[2] = p->z; q[3] = p->vy; return p->estado; } /* teste */
/* tiro derruba de vez; soco cansa: homem pode revidar, quem apaga cai e levanta */
void pedFere(int i, int dano, int bala) {
    static const int k[4] = {K_CAI, K_CAI_T, K_CAI_E, K_CAI_D}; Ped *p = &P[i]; float dx = px - p->x, dz = pz - p->z, d = sqrtf(dx * dx + dz * dz) + .01f;
    p->saude -= dano; p->tDor = .35f; if (!bala) { p->tReage = HOMEM(p->mod) ? .7f : 0; p->reage = K_AP0 + (p->saude / 7 & 1); p->pose.clipe = -1; p->tGolpe = 0; } fala(vozPed(p), bala ? 9 : 4, d, 2);
    if (p->saude <= 0) { void socorroChama(int, float, float); socorroChama(0, p->x, p->z); } /* pedestre caido: chama a ambulancia */
    if (p->saude <= 0) {
        p->clipe = k[quedaDe(p->r, dx, dz)]; p->estado = bala ? MORTO : CAIDO; p->t = bala ? 18 : 7; p->ex = p->ez = 0; p->pose.clipe = -1; p->pose.olha = 0; p->saude = bala ? 0 : 60; p->raiva = 0; if (bala) { void notasPoe(float, float, float); baleados++; notasPoe(p->x, p->y, p->z); }
        p->depois = 0; if (perto84(p)) { if (bala) bonecoTiro(MB_(p), -dx / d, -dz / d, 1, dano >= 100 ? 2 : -1); else if (bonecoJoga(MB_(p), -dx / d * 1.2f, .2f, -dz / d * 1.2f, .6f, 1)) { bonecoGolpe(&p->pose, 2, -dx / d * 22, 4, -dz / d * 22); bonecoTonus(&p->pose, .3f); } }
        return;
    }
    if (bala) { p->tDor = 0; flinchPoe(&p->pose, p->r, -dx, -dz, .8f + dano * .006f); } /* r86: tiro que nao mata: reacao aditiva e foge; o corpo so vai para a fisica com tiro forte ou ferido de verdade */
    if (bala && (dano >= 60 || (p->saude < 35 && (p->saude / 7 & 1))) && p->estado != CAIDO && perto84(p) && bonecoTiro(MB_(p), -dx / d, -dz / d, 0, -1)) { p->estado = CAIDO; p->t = 1.5f; p->depois = FOGE; p->tDepois = 10; p->ex = p->ez = 0; p->tReage = p->tDor = 0; return; }
    p->ex = -dx / d * 1.6f; p->ez = -dz / d * 1.6f;
    if (bala) { if (p->estado < AGACHA || p->estado == BRIGA) { p->estado = FOGE; p->t = 10; p->r = atan2f(-dx, -dz); } return; }
    if (p->estado == BRIGA) return;
    if (HOMEM(p->mod) && sorte() < .85f) { p->estado = BRIGA; p->t = 25; p->cad = .5f + sorte() * .5f; } else { p->estado = FOGE; p->t = 8; p->r = atan2f(-dx, -dz); }
}
/* r86: pancada de taco: o corpo vai para onde a madeira ia. Forte derruba; o gancho comum so desequilibra */
void pedBat(int i, int dano, int forte, float dx, float dz) { Ped *p = &P[i]; int morre = p->saude <= dano, caido = p->estado == CAIDO; if (p->estado == MORTO) return;
    if (caido && !morre) { p->saude -= dano; bonecoGolpe(&p->pose, 1, dx * 20, 6, dz * 20); if (p->t < 2) p->t = 2; return; }
    pedFere(i, dano, morre); if (morre) { bonecoGolpe(&p->pose, 1, dx * 45, 8, dz * 45); return; }
    flinchPoe(&p->pose, p->r, dx, dz, 1.7f); p->ex = dx * 1.8f; p->ez = dz * 1.8f;
    if (forte && perto84(p) && bonecoJoga(MB_(p), dx * 1.7f, .5f, dz * 1.7f, .6f, 1)) { bonecoGolpe(&p->pose, 1, dx * 30, 6, dz * 30); p->depois = p->estado == BRIGA && sorte() < .5f ? BRIGA : FOGE; p->tDepois = 10; p->estado = CAIDO; p->t = 2.2f; p->ex = p->ez = 0; p->tReage = p->tDor = 0; } }
static void conversam(float dt) {
    static float espera_ = 1; int i, melhor = -1; float md = 20 * 20;
    if ((espera_ -= dt) > 0) return;
    for (i = 0; i < NPED; i++) {
        if (!P[i].vivo || P[i].estado != CONVERSA) continue;
        float dx = P[i].x - px, dz = P[i].z - pz, d2 = dx * dx + dz * dz;
        if (d2 < md) { md = d2; melhor = i; }
    }
    if (melhor < 0) { espera_ = .5f; return; }
    if (!fala(vozPed(&P[melhor]), 7, sqrtf(md), 0)) { espera_ = .6f; return; }
    espera_ = 9 + sorte() * 9;
}
static void comenta(Ped *p, float d2, int sit, int prio) { if (calado > 0 && prio < 2) return; if (fala(vozPed(p), sit, sqrtf(d2), prio)) calado = 11 + sorte() * 13; }
/* fala de reacao: fura a fila de quem so comentava */
/* corpo contra corpo: andando devagar so separa, com pressa empurra e o outro perde o equilibrio */
static float velJog;
static void esbarra(Ped *p, float dx, float dz, float d2) {
    if (interior || dirigindo >= 0 || veiculoMontado() >= 0 || d2 > .36f || p->estado == CAIDO || p->estado == MORTO || p->estado == LEVANTA || fabsf(p->y - py) > 1) return;
    float d = sqrtf(d2) + .001f, bx = p->x + dx / d * (.6f - d), bz = p->z + dz / d * (.6f - d); paredes(&bx, p->y, &bz); p->x = bx; p->z = bz;
    if (velJog < 1.2f || p->tDor > 0 || (dx * sinf(rumo) + dz * cosf(rumo)) / d < .3f) return;
    p->tDor = .55f; p->ex = dx / d * (1.2f + velJog * .5f); p->ez = dz / d * (1.2f + velJog * .5f); tEmpurra = .4f; som("soco", 45); comenta(p, d2, 3, 2); p->raiva++;
    if (velJog > 2.4f && perto84(p) && bonecoEmpurra(MB_(p), dx / d * velJog * .42f, dz / d * velJog * .42f)) { /* r84: o tamanho do empurrao decide: um passo, varios, ou o chao */ bonecoGolpe(&p->pose, 1, dx / d * velJog * 7, 0, dz / d * velJog * 7); p->ex = p->ez = 0; p->tReage = 0; p->estado = CAIDO; p->t = 1.5f; if (p->raiva >= 3 && HOMEM(p->mod)) { p->depois = BRIGA; p->tDepois = 20; } else { p->depois = PARA; p->tDepois = 2.5f; } return; }
    p->reage = quedaDe(p->r, -dx, -dz) ? K_EMP_F : K_EMP_T; p->tReage = p->reage == K_EMP_F ? .8f : 1.1f; p->pose.clipe = -1;
    if (velJog > 5.5f && sorte() < .6f) { p->clipe = quedaDe(p->r, -dx, -dz) ? K_CAI_T : K_CAI; p->estado = CAIDO; p->t = 3; p->pose.clipe = -1; }
    else if (p->estado < FOGE) { if (p->raiva >= 3 && HOMEM(p->mod)) { p->estado = BRIGA; p->t = 20; p->cad = .6f; } else { p->estado = PARA; p->clipe = K_FALA2; p->t = 2.5f; p->r = atan2f(-dx, -dz); if (C[p->mod][K_G1] >= 0 && sorte() < (HOMEM(p->mod) ? .5f : .2f)) p->devolve = p->tReage + .25f; } }
}
int empurroesDeVolta;
/* alguns nao deixam barato: viram para o Niko, dao um passo e empurram de volta */
static void devolveEmpurrao(Ped *p, float dx, float dz, float d2, float dt) { void jogadorEmpurrado(float dx, float dz); float d = sqrtf(d2) + .01f, g; if (p->devolve <= 0) return; if (p->estado != PARA || dirigindo >= 0) { p->devolve = 0; return; } g = atan2f(-dx, -dz) - p->r; p->r += atan2f(sinf(g), cosf(g)) * (1 - expf(-10 * dt)); if (p->tReage > 0) { p->devolve -= dt; if (p->devolve < .25f) p->devolve = .25f; return; }
    if (d > 2.6f || fabsf(p->y - py) > 1) { p->devolve = 0; return; } if (d > .85f) { p->passo = 1; float a = p->x - dx / d * 1.9f * dt, b = p->z - dz / d * 1.9f * dt; paredes(&a, p->y, &b); p->x = a; p->z = b; }
    if ((p->devolve -= dt) <= 0) { p->devolve = 0; if (d < 1.25f) { p->reage = K_G0; p->tReage = .45f; p->pose.clipe = -1; empurroesDeVolta++; som("soco", 45); comenta(p, d2, 4, 2); jogadorEmpurrado(-dx / d, -dz / d); } } }
/* ---- r83: desvio. Cada pedestre olha 3 m adiante; com carro, moto ou gente no caminho escolhe o lado que custa menos (menor volta, calcada antes do asfalto, o lado que ja tinha escolhido) e volta ao rumo antigo quando ele fica livre.
   Sem passagem ele para, espera, reclama e, se nao abrir, desiste e vai para outro lado. Ninguem marcha contra a lataria */
float carroNoCaminho(float x, float z, float y, float s, float co, float alcance, float folga, int *qual); float motoNoCaminho(float x, float z, float y, float s, float co, float alcance, float folga);
int semPapo; int desvioLiga = 1; /* 0: bancada, como na r82 */ int pedsDesvios, pedsIrritados, pedsDesistiram;
static float genteNoCaminho(const Ped *p, float s, float co, float alcance, float folga) { int j; float m = 999; for (j = 0; j <= NPED; j++) { const Ped *q = &P[j]; float dx, dz, f, l, h; if (j == NPED) { if (dirigindo >= 0 || fabsf(py - p->y) > 1.2f) continue; dx = px - p->x; dz = pz - p->z; } else { if (q == p || !q->vivo || q->estado == MORTO || fabsf(q->y - p->y) > 1.2f) continue; dx = q->x - p->x; dz = q->z - p->z; if (q->estado == ANDA && q->ira <= 0 && sinf(q->r) * s + cosf(q->r) * co > .5f) continue; /* vai para o mesmo lado: nao e obstaculo */ }
        f = dx * s + dz * co; if (f <= .05f || f > alcance + folga) continue; l = fabsf(dx * co - dz * s); if (l > folga) continue; if (f * f + l * l < folga * folga) { if (f > .5f * folga) return 0; continue; } h = f - sqrtf(folga * folga - l * l); if (h < 0) h = 0; if (h < m) m = h; } return m; }
static float livreAte(const Ped *p, float r, float alcance) { float s = sinf(r), co = cosf(r), a = carroNoCaminho(p->x, p->z, p->y, s, co, alcance, .42f, 0), b = motoNoCaminho(p->x, p->z, p->y, s, co, alcance, .42f), c = p->bloq > 1 ? 999 : genteNoCaminho(p, s, co, alcance < 1.8f ? alcance : 1.8f, p->desvia ? .38f : .55f); /* apertado ha mais de 1 s: passa raspando em quem vem */ if (b < a) a = b; return c < a ? c : a; }
static int paredeAdiante(const Ped *p, float r) { float ax = p->x + sinf(r) * .9f, az = p->z + cosf(r) * .9f, bx = ax, bz = az; paredes(&bx, p->y, &bz); return fabsf(bx - ax) + fabsf(bz - az) > .02f; }
/* escolhe o lado olhando a passagem inteira: o ponto ao lado do carro tem de ser pisavel, sem parede e sem outro carro; o mais curto ganha, e a calcada vale mais que o asfalto */
void carroLados(int i, float x, float z, float s, float co, float *f, float *l0, float *l1);
static int ladoBom(const Ped *p) { float s = sinf(p->rBase), co = cosf(p->rBase), f, l[2], n[2]; int q = -1, k; carroNoCaminho(p->x, p->z, p->y, s, co, 4, .42f, &q); if (q < 0) return 0; carroLados(q, p->x, p->z, s, co, &f, &l[0], &l[1]);
    for (k = 0; k < 2; k++) { int v, o_; for (v = 0; v < 4; v++) { float a_ = l[k] + (k ? .75f : -.75f), f_, m0, m1; o_ = -1; if (carroNoCaminho(p->x + co * a_ + s * (f - 2.5f), p->z - s * a_ + co * (f - 2.5f), p->y, s, co, 5, .35f, &o_) > 5 || o_ < 0) break; carroLados(o_, p->x, p->z, s, co, &f_, &m0, &m1); if (k ? m1 <= l[1] : m0 >= l[0]) break; l[k] = k ? m1 : m0; } /* fila de carros encostados: conta ate o fim dela */
        float a = l[k] + (k ? .75f : -.75f), x = p->x + s * f + co * a, z = p->z + co * f - s * a, x0 = p->x + co * a, z0 = p->z - s * a, bx = x, bz = z; int c = solo(x, z), c0 = solo(x0, z0); n[k] = fabsf(a); if (!c || !c0) n[k] += 50; if (c == 3) n[k] += 2; paredes(&bx, p->y, &bz); if (fabsf(bx - x) + fabsf(bz - z) > .02f) n[k] += 50; bx = x0; bz = z0; paredes(&bx, p->y, &bz); if (fabsf(bx - x0) + fabsf(bz - z0) > .02f) n[k] += 50;
        if (carroNoCaminho(x - s * 2, z - co * 2, p->y, s, co, 4, .35f, 0) < 4) n[k] += 30; }
    return n[1] < n[0] ? 1 : -1; }
/* 1 se o rumo de agora serve; 0: nao ha para onde ir (fica parado) */
static int desviar(Ped *p, float d2) {
    static const float G[] = {.3f, .6f, .9f, 1.2f, 1.5f, 1.8f, 2.2f}; float agora = livreAte(p, p->r, 3), melhor = 1e9f, alvo = 0; int k, l;
    if (!p->desvia) { if (agora > 2.6f) return 1; p->desvia = 1; p->tDesvio = 0; p->rBase = p->r; p->lado = ladoBom(p); pedsDesvios++; }
    else if (livreAte(p, p->rBase, 2.6f) > 2.5f && !paredeAdiante(p, p->rBase)) { /* passou: retoma o caminho; quem desceu para o asfalto volta para a calcada em diagonal, do lado de onde saiu */
        int c0 = solo(p->x, p->z); p->rAlvo = p->rBase; if (c0 == 1 || c0 == 2 || p->tDesvio > 12) { p->desvia = 0; return 1; }
        for (k = 0; k < 8; k++) { float g = (k & 1 ? 1 : -1) * (p->lado ? p->lado : 1) * (.45f + .4f * (k >> 1)), r = p->rBase + g; if ((solo(p->x + sinf(r) * 1.6f, p->z + cosf(r) * 1.6f) == 1 || solo(p->x + sinf(r) * 3.2f, p->z + cosf(r) * 3.2f) == 1) && livreAte(p, r, 2.6f) > 2.4f && !paredeAdiante(p, r)) { p->rAlvo = r; return 1; } }
        return 1; }
    for (k = 0; k < 14; k++) { float g = (k & 1 ? -1 : 1) * G[k >> 1], r = p->rBase + g, f = livreAte(p, r, 2.2f), nota; int c; l = g > 0 ? 1 : -1; if (f < 1.1f) continue; c = solo(p->x + sinf(r) * 1.2f, p->z + cosf(r) * 1.2f); if (!c || naRodovia(p->x, p->z, p->y)) continue;
        nota = fabsf(g) + (2.2f - (f > 2.2f ? 2.2f : f)) * .5f + (c == 3 ? 1.1f : 0) + (p->lado && l != p->lado ? 2.2f : 0); if (nota >= melhor || paredeAdiante(p, r)) continue; melhor = nota; alvo = r; }
    if (melhor > 1e8f) { p->rAlvo = p->r; return agora > .5f && d2 > 1; }
    p->rAlvo = alvo; if (!p->lado || p->tDesvio > 6) p->lado = atan2f(sinf(alvo - p->rBase), cosf(alvo - p->rBase)) > 0 ? 1 : -1; return 1; }
/* reclama: gesto de discussao e a voz da copia do jogador, virado para o que atrapalha; depois de duas vezes, meia-volta */
static void irrita(Ped *p, float d2) { int q = -1; float x, z, a, b; carroNoCaminho(p->x, p->z, p->y, sinf(p->rBase), cosf(p->rBase), 4, .42f, &q); if (q >= 0) { carroEstado(q, &x, &z, &a, &b); p->r = atan2f(x - p->x, z - p->z); }
    p->ira = 2.2f + sorte() * 1.6f; p->clipe = C[p->mod][K_DISC] >= 0 ? K_DISC : K_FALA2; p->irritou++; p->bloq = 0; pedsIrritados++; comenta(p, d2, q >= 0 && q == dirigindo ? 8 : 4, 2); }
static void desiste(Ped *p) { float r = p->rBase + PI + (sorte() - .5f) * .8f; int k; for (k = 0; k < 6 && (livreAte(p, r, 2.2f) < 1.6f || !pisa(p->x + sinf(r), p->z + cosf(r)) || paredeAdiante(p, r)); k++) r += (k & 1 ? -1 : 1) * (k + 1) * .5f; p->rAlvo = p->rBase = r; p->desvia = 0; p->bloq = 0; p->irritou = 0; p->lado = 0; p->tVolta = 4; p->t = 6; pedsDesistiram++; }
/* r80: o passo acompanha a velocidade do corpo; metros por segundo de cada clipe no jogo original */
static float ritmo(const Ped *p, int k, float vel) { float n = k == K_ANDA || k == K_GUARDA || k == K_JORNAL ? (HOMEM(p->mod) ? 2.06f : 1.46f) : k == K_CORRE ? 5.14f : k == K_FOGE ? 4.35f : 0; if (n <= 0 || vel <= 0) return 1; n = vel / n; return n < .65f ? .65f : n > 1.4f ? 1.4f : n; }
/* homem irritado: chega perto, fica de guarda e troca socos */
static float luta(Ped *p, float dx, float dz, float d2, float dt) {
    float d = sqrtf(d2) + .001f, g = atan2f(-dx, -dz) - p->r; p->r += atan2f(sinf(g), cosf(g)) * (1 - expf(-9 * dt));
    if (d > 14 || vida <= 0 || dirigindo >= 0 || interior) { p->estado = ANDA; p->t = 4; p->raiva = 0; return 0; }
    if (p->tGolpe > 0) {
        p->tGolpe -= dt; float u = 1 - p->tGolpe / DUR_G[p->golpe];
        if (u > .4f && !p->acertou) { p->acertou = 1; if (d < 1.35f && fabsf(p->y - py) < 1) { int batBlocks(void); if (batBlocks()) { som("taco", 40); p->cad += .8f; } else jogadorApanha(5); } }
    } else if (d < 1.25f && p->tDor <= 0 && (p->cad -= dt) <= 0) { p->golpe = (int)(sorte() * 2.99f); p->tGolpe = DUR_G[p->golpe]; p->pose.clipe = -1; p->acertou = 0; p->cad = .7f + sorte() * .9f; }
    return d > 1.15f && p->tGolpe <= 0 && p->tReage <= 0 ? (d > 3 ? 3.2f : 1.5f) : 0;
}
/* o que ele tem na mao agora (0 guarda-chuva, 1 jornal, -1 nada): so andando ou parado, com o clipe certo no corpo dele e sem estar apanhando */
static int segura(const Ped *p, int i) { int o = objeto(i); if (o < 0 || !(p->estado == ANDA || p->estado == PARA || p->t > 100) || p->tReage > 0 || p->tDor > 0 || !mao[p->mod] || C[p->mod][o ? K_JORNAL : K_GUARDA] < 0) return -1; return o; }
static void pedPose(Ped *p, float dt) {
    Pose *s = &p->pose; poseLimpa(s);
    if (p->estado == CAIDO || p->estado == MORTO || p->estado == LEVANTA) return;
    if (p->tDor > 0) { float e = sinf(PI * p->tDor / .55f); p->tDor -= dt; if (p->tReage > 0) return; s->inclina -= .42f * e; s->torce += (p - P) & 1 ? .3f * e : -.3f * e; }
}
/* repetido perto de um igual e fora da vista da camera: troca de corpo pelo menos usado ali (ninguem ve a troca) */
int pedsNaTela_, pedsIguais_; /* medidor: desenhados neste quadro e quantos deles tem um igual na tela */
/* r79: quem vai aparecer na tela agora (ainda nao estava desenhado) e e igual a alguem ja a vista troca de corpo antes do primeiro quadro: ninguem ve a troca. Usa so os corpos que ja estao na memoria. 0 = espera um quadro pela textura */
static int semGemeo(Ped *p, const int *ord, int n, const u8 *antes) {
    u8 L[NMOD], usado[NMOD]; int j, k, nl, m = -1, q = -1; float melhor = -1; if (pedGemeos || (p->estado != ANDA && p->estado != PARA) || p->t >= 100 || p->reage > 0 || vitrine_) return 1;
    memset(usado, 0, sizeof usado); for (j = 0; j < n; j++) usado[P[ord[j]].mod] = 1; for (j = 0; j < NPED; j++) if (antes[j] && P[j].vivo && &P[j] != p) usado[P[j].mod] = 1; if (!usado[p->mod]) return 1;
    nl = carregados(L); for (k = 0; k < nl; k++) { float d_; if (usado[L[k]]) continue; if (p->mod < NRUA + 2 && HOMEM(p->mod) != HOMEM(L[k])) d_ = sorte() * .5f; else d_ = .5f + sorte(); if (!txP[L[k]].res) { q = L[k]; continue; } if (d_ > melhor) { melhor = d_; m = L[k]; } }
    if (m < 0) { if (q >= 0) { txP[q].quer = 1; return 0; } return 1; } p->mod = m; pedsTrocas_++; p->pose.clipe = -1; p->pose.sobre = -1; p->pose.temPose = 0; p->pose.mistura = 1; return 1; }
static void desrepete(void) {
    static int i; Ped *p; int j, k, nl, m = -1; u8 L[NMOD]; float melhor, atual = 0; i = (i + 1) % NPED; p = &P[i];
    if (!p->vivo || (p->estado != ANDA && p->estado != PARA)) return;
    { float ex = p->x - cx, ez = p->z - cz; if (ex * sinf(yaw) + ez * cosf(yaw) > -2 && ex * ex + ez * ez < 70 * 70) return; } /* so atras da camera ou longe */
    nl = carregados(L); if (nl < 2) return; melhor = 1e9f;
    for (k = 0; k < nl; k++) { float n_ = 0; for (j = 0; j < NPED; j++) { Ped *o = &P[j]; if (j == i || !o->vivo || o->mod != L[k]) continue; float a_ = o->x - p->x, b_ = o->z - p->z; n_ += a_ * a_ + b_ * b_ < (pedGemeos ? 20 * 20 : 35 * 35) ? 10 : 1; } if (L[k] == p->mod) atual = n_; if (n_ < melhor) { melhor = n_; m = L[k]; } }
    if (m >= 0 && m != p->mod && atual >= 10 && melhor < atual) { p->mod = m; p->pose.clipe = -1; p->pose.sobre = -1; if (!pedVelho) { p->pose.temPose = 0; p->pose.mistura = 1; } pedsTrocas_++; }
}
void pedsAnda(float dt) {
    pedTexAnda(dt); desrepete();
    {   static float ax, az; velJog = sqrtf((px - ax) * (px - ax) + (pz - az) * (pz - az)) / (dt + 1e-4f); ax = px; az = pz; if (velJog > 9) velJog = 0; }
    if (calado > 0) calado -= dt;
    conversam(dt);
    static int vez, tirosVistos; int i, j, barulho = tiros != tirosVistos; tirosVistos = tiros;
    if (!nmod || interior) return;
    vez++; pedsVivos = pedsFugindo = pedsNaRua = 0;
    /* rua com transito: menos gente, para sobrar quadro para os carros; praca, beco e calcadao ficam como antes */
    static int lotacao = 15; if (vez % 30 == 0) { int carrosTransito(void), n_ = 15 - carrosTransito() / 3; extern float pedDensity; lotacao = (n_ < 12 ? 12 : n_) * pedDensity; } /* r78: uns 7 ou 8 a vista, que ficam, em vez de 22 aparecendo e sumindo */
    for (i = 0; i < NPED; i++) {
        Ped *p = &P[i];
        if (!p->vivo) { if (i < lotacao && (vez + i * 7) % 4 == 0) nasce(p, i, vez > 300); continue; }
        float dx = p->x - px, dz = p->z - pz, d2 = dx * dx + dz * dz;
        if (d2 > 72 * 72 || (d2 > 40 * 40 && velFoco > 5 && p->estado < FOGE && !naVista_(p->x, p->z)) || (i >= lotacao && p->estado < FOGE && d2 > 12 * 12 && ATRAS_(p->x, p->y, p->z)) || invalido(d2) || (p->mod == pedSai && p->estado < FOGE && p->t < 100 && d2 > 15 * 15 && ATRAS_(p->x, p->y, p->z)) || p->y < -70 || (p->mod >= 16 && p->mod <= 19 && d2 > 900 && !hove(p->x, p->z)) || (p->estado < FOGE && p->t < 100 && d2 > 400 && (vez + i * 5) % 90 == 0 && (naRodovia(p->x, p->z, p->y) || viaduto(p->x, p->z, p->y)))) { bonecoLarga(&p->pose); p->vivo = 0; continue; }
        if (p->pose.boneco > 0) { /* r84: a fisica manda no corpo; ele so volta a ser pedestre quando assenta ou recupera o equilibrio */ int st_ = bonecoSegue(&p->pose, &p->x, &p->y, &p->z, &p->r, dt); p->t -= dt; if (barulho && d2 < 1600 && p->depois == PARA) { p->depois = FOGE; p->tDepois = 8; } if (st_ == 1) { if (p->t < .5f) p->t = .5f; continue; }
            if (st_ == 3 && p->estado == CAIDO) { const int m_ = p->mod, e_ = p->depois ? p->depois : FOGE; bonecoErgue(&p->pose, &mod_[m_], C[m_][e_ == FOGE ? K_FOGE : K_PARADO], .35f, &p->x, &p->y, &p->z, &p->r); p->estado = e_; p->t = p->tDepois > 0 ? p->tDepois : 7; p->rAlvo = p->rBase = p->r; if (e_ == FOGE) p->r = atan2f(dx, dz); else if (e_ == PARA) { p->clipe = K_FALA2; p->rAlvo = p->rBase = p->r; if (C[m_][K_G1] >= 0 && sorte() < (HOMEM(m_) ? .5f : .2f)) p->devolve = .4f; } else p->cad = .6f; continue; }
            if (st_ == 2 && p->estado != CAIDO && p->estado != MORTO) { p->estado = CAIDO; p->t = 1; } if (st_ == 0) p->pose.clipe = -1; continue; }
        if (d2 < 81 && (p->estado == ANDA || p->estado == FOGE) && mod_[p->mod].ncl) { /* passos de quem esta perto */ static u8 pAnt[NPED]; int c_ = p->pose.clipe; float du = c_ >= 0 && c_ < (int)mod_[p->mod].ncl ? mod_[p->mod].cl[c_].dur : 1; u8 f_ = (u8)(int)(p->pose.tempo / du * 2 + .5f); if (f_ != pAnt[i]) { pAnt[i] = f_; { extern int somDeOutro; somDeOutro = 1; som("passo", (int)((p->estado == FOGE ? 46 : 26) * (1 - d2 / 81))); somDeOutro = 0; } } }
        const int preso_ = p->reage == K_ARRANCA && p->tReage > 0; /* sendo arrancado do banco: nada o tira do lugar do clipe */ p->passo = 0; if (!preso_) { transito_(p); esbarra(p, dx, dz, d2); devolveEmpurrao(p, dx, dz, d2, dt); } if (!preso_ && ((vez + i) & 1) && p->estado != CAIDO && p->estado != MORTO) { float ax = p->x, az = p->z; carrosEmpurra(&ax, p->y, &az); if (ax != p->x || az != p->z) { paredes(&ax, p->y, &az); p->x = ax; p->z = az; } } /* ninguem entra na lataria */
        int medo = barulho && d2 < 40 * 40;
        if (arma && mirando && p->estado < FOGE && d2 < RAIO_VISAO * RAIO_VISAO) {
            if (p->susto > 0) { p->susto -= dt; if (p->susto <= 0) { p->susto = 0; medo = 1; } }
            else if ((vez + i) % 6 == 0 && ve(p, d2)) p->susto = .25f + sorte() * .45f;
        } else p->susto = 0;
        { extern int crowdFlees; if (crowdFlees && p->estado < FOGE) medo = 1; }
        if (medo && p->estado < PULA) {
            if (p->estado < FOGE) p->estado = d2 < 7 * 7 && (i & 1) ? AGACHA : FOGE;
            if (p->estado == FOGE) p->r = atan2f(dx, dz) + (sorte() - .5f);
            p->t = 7 + sorte() * 5;
        }
        p->t -= dt;
        if (p->t <= 0) {
            if (p->estado == MORTO) { p->vivo = 0; continue; }
            if (p->estado == CAIDO && p->pose.boneco) { p->depois = 0; bonecoErgue(&p->pose, &mod_[p->mod], C[p->mod][K_LEVANTA], .55f, &p->x, &p->y, &p->z, &p->r); p->estado = LEVANTA; p->t = mod_[p->mod].cl[C[p->mod][K_LEVANTA]].dur; }
            else if (p->estado == CAIDO) { /* levanta de onde o corpo parou */
                float rx, ry; modeloRaiz(&mod_[p->mod], C[p->mod][p->clipe], &rx, &ry); p->x += sinf(p->r) * ry - cosf(p->r) * rx; p->z += cosf(p->r) * ry + sinf(p->r) * rx; p->pose.temPose = 0;
                p->estado = LEVANTA; p->t = mod_[p->mod].cl[C[p->mod][K_LEVANTA]].dur; }
            else if (p->estado == LEVANTA || p->estado == PULA) { p->estado = FOGE; p->r = atan2f(dx, dz); p->t = 6; }
            else if (p->estado == ANDA && !p->desvia && sorte() < (chovendo ? .06f : .3f)) { p->estado = PARA; p->clipe = paradoComo(p); p->t = C[p->mod][p->clipe] >= 0 ? mod_[p->mod].cl[C[p->mod][p->clipe]].dur * (p->clipe == K_RELOG ? 1 : 1 + (int)(sorte() * 2.5f)) : 4; if (p->t < 3) p->t = 3 + sorte() * 3; }
            else { p->estado = ANDA; p->r += (sorte() - .5f) * 1.2f; p->rAlvo = p->r; p->t = 3 + sorte() * 7; }
        }
        if (p->estado < CONVERSA && !chovendo && !semPapo && !p->desvia && p->ira <= 0 && (vez + i) % 10 == 0)
            for (j = 0; j < NPED; j++) {
                Ped *q = &P[j]; if (j == i || !q->vivo || q->estado >= CONVERSA || q->desvia || q->ira > 0) continue;
                float ex = q->x - p->x, ez = q->z - p->z, e2 = ex * ex + ez * ez;
                if (e2 < .6f || e2 > 6 || sorte() > .5f) continue;
                p->estado = q->estado = CONVERSA; p->par = j; q->par = i; p->t = q->t = 7 + sorte() * 8;
                p->r = atan2f(ex, ez); q->r = p->r + PI; p->clipe = K_FALA1; q->clipe = K_FALA2; if (sorte() < .35f && C[p->mod][K_DISC] >= 0) p->clipe = K_DISC; if (sorte() < .25f && C[q->mod][K_FUMA] >= 0) q->clipe = K_FUMA; break;
            }
        int pressa = chovendo && objeto(i) < 0;
        float vel = p->estado == ANDA ? (pressa ? 3.6f : chovendo && objeto(i) == 1 ? 1.9f : i % 5 == 3 ? (HOMEM(p->mod) ? 2.06f : 1.8f) : HOMEM(p->mod) ? 1.6f : 1.4f) : p->estado == FOGE ? 4.6f : p->estado == BRIGA ? luta(p, dx, dz, d2, dt) : 0; if (p->tReage > 0) vel = 0; /* levando empurrao ou soco: as pernas nao andam, o corpo tambem nao (antes deslizava) */
        if (desvioLiga && p->estado == ANDA && p->ira <= 0 && (vez + i) % 4 == 0 && d2 < 45 * 45) { int d_ = p->desvia, ok = desviar(p, d2); if (!ok) p->bloq += dt * 4; else if (!d_ && !p->desvia) p->rAlvo = p->r; if (!p->desvia && !d_) p->bloq = 0; p->passo = 0; if (!ok) p->tVolta = -1; else if (p->tVolta < 0) p->tVolta = 0; }
        if (desvioLiga && p->estado == ANDA) { /* quanto andou em 1,5 s: menos de um quarto do passo e estar preso, mesmo que o caminho pareca livre */
            if ((p->tMede += dt) > 1.5f) { float a_ = p->x - p->ax, b_ = p->z - p->az; if (p->ira <= 0 && p->tMede < 2 && a_ * a_ + b_ * b_ < .36f) p->bloq += 1.5f; p->ax = p->x; p->az = p->z; p->tMede = 0; }
            if (p->desvia) p->tDesvio += dt;
            if (p->bloq > 2.4f + (i % 4) * .5f) { if (p->irritou >= 2) desiste(p); else irrita(p, d2); }
            if (p->ira > 0) { p->ira -= dt; vel = 0; if (p->ira <= 0) p->r = p->rBase; } else if (p->tVolta < 0) vel = 0;
            if (p->tVolta > 0) p->tVolta -= dt; if (p->t < 1 && (p->desvia || p->ira > 0)) p->t = 1; /* nao para para fumar no meio do desvio */
        } else { p->desvia = 0; p->bloq = 0; p->ira = 0; p->tMede = 9; p->tVolta = 0; p->rAlvo = p->rBase = p->r; }
        if (p->estado == ANDA && p->ira <= 0 && (p->desvia || fabsf(p->rAlvo - p->r) > .01f)) { float g_ = atan2f(sinf(p->rAlvo - p->r), cosf(p->rAlvo - p->r)), m_ = 4.2f * dt; p->r += g_ > m_ ? m_ : g_ < -m_ ? -m_ : g_; if (fabsf(g_) > 1.2f) vel *= .4f; }
        if (p->estado == ANDA && !p->desvia && p->ira <= 0 && p->tVolta <= 0 && (vez + i) % 3 == 0) p->rAlvo = p->r = pisa(p->x, p->z) ? rumoLivre(p->x, p->z, p->r) : paraCalcada(p->x, p->z, p->r);
        pedsNaRua += p->estado < FOGE && solo(p->x, p->z) == 3;
        if (p->pose.boneco < 0) { p->ex = p->ez = p->vy = 0; if (perto84(p)) bonecoCorpo(MB_(p), p->estado != MORTO); continue; } /* assentado: fica como parou */
        if (p->vy != 0 && (p->estado == CAIDO || p->estado == MORTO)) { float v_[3] = {p->ex, p->vy, p->ez}; if (p->t < 1.2f) p->t = 1.2f; voa(&p->x, &p->y, &p->z, v_, dt); p->ex = v_[0]; p->vy = v_[1]; p->ez = v_[2]; }
        else if (p->estado == PULA || p->estado == CAIDO || p->estado == MORTO || p->tDor > 0) {
            float nx = p->x + p->ex * dt, nz = p->z + p->ez * dt, bx = nx, bz = nz; paredes(&bx, p->y, &bz);
            p->x = bx; p->z = bz; float freia = 1 - (p->estado == PULA ? 2.2f : 3.5f) * dt; p->ex *= freia; p->ez *= freia;
        }
        if (vel) {
            float nx = p->x + sinf(p->r) * vel * dt, nz = p->z + cosf(p->r) * vel * dt;
            if ((vez + i) % NPED == 0) {
                float ax = p->x + sinf(p->r) * .9f, az = p->z + cosf(p->r) * .9f, bx = ax, bz = az, y = chao(ax, az, p->y + .7f);
                paredes(&bx, p->y, &bz);
                float rua = alturaRua(ax, az, p->y); if (p->estado == ANDA && !viaduto(p->x, p->z, p->y) && (viaduto(ax + sinf(p->r) * 3, az + cosf(p->r) * 3, y > -1e8f ? y : p->y) || naRodovia(ax + sinf(p->r) * 3, az + cosf(p->r) * 3, p->y))) { p->r += PI; p->rAlvo = p->rBase = p->r; p->desvia = 0; } /* nao entra em viaduto nem tunel */ /* escada ou rampa que leva para cima de predio: volta */
                if (y < -1e8 || fabsf(y - p->y) > .6f || (rua > -1e8 && y > rua + 2.2f && y > p->y) || fabsf(bx - ax) + fabsf(bz - az) > .02f) { p->r += 1.6f + sorte() * 1.6f; p->rAlvo = p->rBase = p->r; p->desvia = 0; nx = p->x; nz = p->z; }
                else p->y += (y - p->y) * .7f;
            }
            p->x = nx; p->z = nz;
        }
        int k = p->estado == ANDA && p->ira > 0 ? p->clipe : p->estado == ANDA && vel == 0 && p->tReage <= 0 ? K_PARADO : p->estado == ANDA ? (segura(p, i) == 0 ? K_GUARDA : segura(p, i) == 1 ? K_JORNAL : pressa ? K_CORRE : K_ANDA) : p->estado == PARA ? (p->passo ? K_ANDA : p->t > 100 || segura(p, i) >= 0 ? K_PARADO : p->clipe) : p->estado == BRIGA ? (vel > 2 ? K_CORRE : vel > 0 ? K_ANDA : K_LUTA) : p->estado == FOGE ? K_FOGE : p->estado == AGACHA ? K_AGACHA : p->estado == LEVANTA ? K_LEVANTA : p->clipe;
        if (p->tReage > 0 && p->estado != CAIDO && p->estado != MORTO && p->estado != LEVANTA) { float an_ = p->reage == K_ARRANCA ? 1 : 1.2f; if (p->reage == K_ARRANCA && p->espera > 0) { p->espera -= dt; an_ = 0; } else p->tReage -= dt; poseToca(&p->pose, C[p->mod][p->reage], dt * an_, 0, &mod_[p->mod]); if (p->reage == K_ARRANCA) { float u_ = (p->pose.tempo - .8f) / 1.1f; u_ = u_ < 0 ? 0 : u_ > 1 ? 1 : u_; p->y = p->base + p->alto * (1 - u_ * u_ * (3 - 2 * u_)); } /* do banco para a rua */
            if (p->reage == K_ARRANCA && p->tReage <= 0) { float rx_, ry_, s_ = sinf(p->r), c_ = cosf(p->r), y_; modeloRaiz(&mod_[p->mod], C[p->mod][K_ARRANCA], &rx_, &ry_); p->x += s_ * ry_ - c_ * rx_; p->z += c_ * ry_ + s_ * rx_; { float ax_ = p->x, az_ = p->z; paredes(&ax_, p->base, &az_); p->x = ax_; p->z = az_; } y_ = chao(p->x, p->z, p->base + 1); if (y_ > -1e8f) p->y = y_; p->estado = FOGE; p->t = 7; p->pose.clipe = -1; p->pose.tMist = .4f; { float r1_ = p->r + 2.3f; poseVira(&p->pose, p->r - r1_); p->r = r1_; } } } /* fim do arranque: o corpo fica onde o clipe o deixou e sai correndo */
        else if (p->estado == BRIGA && p->tGolpe > 0) poseToca(&p->pose, C[p->mod][K_G0 + p->golpe], dt * 1.3f, 0, &mod_[p->mod]);
        else poseToca(&p->pose, C[p->mod][k], dt * ritmo(p, k, p->passo ? 1.9f : vel), p->estado <= FOGE || p->estado == BRIGA || p->t > 100, &mod_[p->mod]);
        { /* r78: parado com o jornal ou o guarda-chuva, o corpo para e os bracos continuam segurando (antes tocava o clipe do telefone ou do cigarro com o jornal atravessado na mao) */
            int ob_ = segura(p, i), c_ = ob_ < 0 ? -1 : C[p->mod][ob_ ? K_JORNAL : K_GUARDA]; if (ob_ >= 0 && p->estado == PARA) { p->pose.sobre = c_; p->pose.tSobre = fmodf(p->pose.tSobre + dt, mod_[p->mod].cl[c_].dur); p->segurou = 1; }
            else if (p->estado == ANDA && i % 5 == 3 && ob_ < 0 && !pressa && C[p->mod][K_APRESS] >= 0 && p->tReage <= 0) { c_ = C[p->mod][K_APRESS]; p->pose.sobre = c_; p->pose.tSobre = fmodf(p->pose.tSobre + dt, mod_[p->mod].cl[c_].dur); p->segurou = 1; } /* r80: o clipe do apressado so tem tronco e bracos (olha o relogio andando): vai por cima da caminhada; tocado sozinho, ele deslizava em pe */
            else if (p->segurou) { p->segurou = 0; p->pose.sobre = -1; } }
        pedPose(p, dt);
        {   /* quem esta perto acompanha o jogador com a cabeca e, as vezes, fala com ele */
            float quer = 0;
            if (p->estado < FOGE && d2 < 49) { quer = atan2f(-dx, -dz) - p->r; quer = atan2f(sinf(quer), cosf(quer)); if (fabsf(quer) > 1.9f) quer = 0; else if (quer > 1.1f) quer = 1.1f; else if (quer < -1.1f) quer = -1.1f; }
            p->pose.olha += (quer - p->pose.olha) * (1 - expf(-6 * dt));
            if (d2 < 14 && p->estado < CONVERSA && (vez + i) % 40 == 0 && sorte() < .22f) comenta(p, d2, arma ? 6 : sorte() < .45f ? 0 : 7, 1);
            if (p->estado == FOGE && d2 < 300 && (vez + i) % 20 == 0) comenta(p, d2, 5, 1);
            if (p->estado == BRIGA && d2 < 60 && (vez + i) % 70 == 0) comenta(p, d2, 4, 1);
        }
        pedsVivos++; pedsFugindo += p->estado == FOGE || p->estado == AGACHA;
    }
}
static int pedVisto[NPED];
int pedOnde(int i, float *a) { a[0] = P[i].x; a[1] = P[i].y; a[2] = P[i].z; return P[i].vivo; }
int pedAndaTeste(int i, float x, float y, float z, float r) { Ped *p = &P[i]; u8 L[NMOD]; int n = carregados(L); if (!n) return -1; memset(p, 0, sizeof *p); p->vivo = 1; p->saude = 100; p->mod = L[i % n]; p->x = p->ax = x; p->y = y; p->z = p->az = z; p->r = p->rBase = p->rAlvo = r; p->t = 60; p->pose.sobre = -1; p->pose.mistura = 1; return p->mod; } int pedClipeAndando(int i) { Ped *p = &P[i]; return p->pose.clipe >= 0 && (p->pose.clipe == C[p->mod][K_ANDA] || p->pose.clipe == C[p->mod][K_GUARDA] || p->pose.clipe == C[p->mod][K_JORNAL]); } int pedEstadoDesvio(int i) { return P[i].desvia | (P[i].ira > 0) << 1; } /* bancada */
int pedApressaTeste(int homem, float x, float z, float r) { Ped *p = &P[3]; u8 L[NMOD]; int n = carregados(L), k; for (k = 0; k < n && (HOMEM(L[k]) != homem || !pedPronto(L[k])); k++); if (k == n) return 0; memset(p, 0, sizeof *p); p->vivo = 1; p->saude = 100; p->mod = L[k]; p->x = x; p->z = z; p->y = chao(x, z, py + 1); p->r = r; p->estado = ANDA; p->t = 60; p->pose.sobre = -1; p->pose.mistura = 1; p->pose.clipe = -1; for (k = 0; k < NPED; k++) if (k != 3) P[k].vivo = 0; return 1; }
/* bancada (r80): conta quem anda sem mexer as pernas: em 40 quadros, mais de 0,7 m de caminho e os pes quase juntos. o: descricao do ultimo */
int pedsDeslizam(char *o, int *andando) {
    static struct { int mod, n; float x, z, cam, mn, mx; } J[NPED]; int i, r = 0; *andando = 0;
    for (i = 0; i < NPED; i++) { Ped *p = &P[i]; const Modelo *m = &mod_[p->mod]; float f, dx, dz;
        if (!p->vivo || pedVisto[i] + 1 < quadroN || !p->pose.temPose || p->estado >= PULA && p->estado <= MORTO || p->tDor > 0 || J[i].mod != p->mod || m->memb[2][2] < 0 || m->memb[3][2] < 0) { J[i].n = 0; J[i].mod = p->mod; continue; }
        f = p->pose.G[m->memb[2][2]][7] - p->pose.G[m->memb[3][2]][7]; if (!J[i].n) { J[i].x = p->x; J[i].z = p->z; J[i].cam = 0; J[i].mn = J[i].mx = f; }
        dx = p->x - J[i].x; dz = p->z - J[i].z; J[i].x = p->x; J[i].z = p->z; J[i].cam += sqrtf(dx * dx + dz * dz); if (f < J[i].mn) J[i].mn = f; if (f > J[i].mx) J[i].mx = f;
        if (++J[i].n >= 40) { J[i].n = 0; if (J[i].cam > .7f) { ++*andando; if (J[i].mx - J[i].mn < .3f) { r++; sprintf(o, "corpo %d %s clipe %s estado %d: %.1f m, pes %.2f", p->mod, HOMEM(p->mod) ? "h" : "m", (u32)p->pose.clipe < m->ncl ? m->cl[p->pose.clipe].nome : "?", p->estado, J[i].cam, J[i].mx - J[i].mn); } } } }
    return r; }
void pedsDesenha(void) {
    int i, n = 0, ord[NPED], lim_; float w[NPED]; static u8 na_[NPED]; static int lm_ = 8, tq_; u8 nv_[NPED]; memset(nv_, 0, sizeof nv_);
    /* o limite muda devagar (1 a cada 20 quadros) e quem ja estava desenhado fica: ninguem pisca quando o quadro aperta */
    lim_ = 6 + (folga + 1) / 2; if (lim_ > 8) lim_ = 8; if (lm_ != lim_ && ++tq_ > 20) { tq_ = 0; lm_ += lim_ > lm_ ? 1 : -1; }
    for (i = 0; i < NPED; i++) {
        Ped *p = &P[i]; if (!p->vivo || !pedPronto(p->mod)) continue;
        float W = M[2][0] * p->x + M[2][1] * (p->y + 1) + M[2][2] * p->z + M[2][3], X = M[0][0] * p->x + M[0][1] * (p->y + 1) + M[0][2] * p->z + M[0][3];
        if (W < .3f || W > 55 || fabsf(X) > (LARG / 2) * W + 200) continue;
        if (na_[i]) W = W > 9 ? W - 8 : W * .12f; int j = n++; while (j && w[j - 1] > W) { w[j] = w[j - 1]; ord[j] = ord[j - 1]; j--; }
        w[j] = W; ord[j] = i;
    }
    pedsNaTela_ = pedsIguais_ = 0;
    for (i = 0; i < n && i < lm_; i++) { Ped *p = &P[ord[i]]; if (!na_[ord[i]] && !semGemeo(p, ord, i, na_)) continue; { int j_; pedsNaTela_++; for (j_ = 0; j_ < i; j_++) if (P[ord[j_]].mod == p->mod) { pedsIguais_++; break; } } nv_[ord[i]] = 1; pedVisto[ord[i]] = quadroN; if (w[i] < 10 || ((quadroN + i) & 1) || !p->pose.temPose) modeloPose(&mod_[p->mod], &p->pose); if (w[i] < 28) sombraPessoa(p->x, p->y, p->z, 0); modeloDesenha(&mod_[p->mod], &p->pose, p->x, p->y, p->z, p->r);
        { int o_ = segura(p, ord[i]); if (o_ >= 0) propDesenha(o_, p->pose.G[mao[p->mod]], p->x, p->y, p->z, p->r); } }
    memcpy(na_, nv_, sizeof na_);
}

/* bancada: maior esticao de uma aresta da malha entre os pedestres com pose (metros alem do tamanho de origem); 999 = pose com numero invalido */
static void pele_(const Modelo *m, const Pose *s, int v, float *o) { const VertP *q = &m->vs[v]; int j, k; o[0] = o[1] = o[2] = 0; for (j = 0; j < 4; j++) if (q->w[j]) { const float *I = m->inv[q->b[j]], *G = s->G[q->b[j]]; float t[3], w = q->w[j] / 255.0f; for (k = 0; k < 3; k++) t[k] = I[k * 4] * q->p[0] + I[k * 4 + 1] * q->p[1] + I[k * 4 + 2] * q->p[2] + I[k * 4 + 3]; for (k = 0; k < 3; k++) o[k] += w * (G[k * 4] * t[0] + G[k * 4 + 1] * t[1] + G[k * 4 + 2] * t[2] + G[k * 4 + 3]); } }
float pedsEstica(char *onde) { static int g_; float pior = 0; int i; g_ = (g_ + 7) % 24; for (i = 0; i < NPED; i++) { Ped *p = &P[i]; const Modelo *m = &mod_[p->mod]; u32 k; if (!p->vivo || !p->pose.temPose || pm[p->mod].est != 2 || !m->ncl) continue;
        for (k = g_; k < m->nt; k += 24) { const u16 *f = m->ts + k * 4; float a[3], b[3], l, l0; const float *A = m->vs[f[0]].p, *B = m->vs[f[1]].p; pele_(m, &p->pose, f[0], a); pele_(m, &p->pose, f[1], b); l0 = sqrtf((A[0] - B[0]) * (A[0] - B[0]) + (A[1] - B[1]) * (A[1] - B[1]) + (A[2] - B[2]) * (A[2] - B[2])); l = sqrtf((a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]) + (a[2] - b[2]) * (a[2] - b[2])); l = invalido(l) ? 999 : l - l0;
            if (l > pior) { pior = l; sprintf(onde, "corpo %d clipe %s t %.2f mistura %.2f sobre %d estado %d", p->mod, (u32)p->pose.clipe < m->ncl ? m->cl[p->pose.clipe].nome : "?", p->pose.tempo, p->pose.mistura, p->pose.sobre, p->estado); } } }
    return pior; }
int pedsCorpos;
/* teste: pares de pedestres com o mesmo corpo a menos de 10 m, e quantos vivos */
int pedsRepetidos(int *vivos) { int i, j, n = 0; *vivos = 0; { u8 L_[NMOD]; extern int pedsCorpos; pedsCorpos += carregados(L_); } for (i = 0; i < NPED; i++) { if (!P[i].vivo) continue; ++*vivos; for (j = i + 1; j < NPED; j++) if (P[j].vivo && P[j].mod == P[i].mod && (P[i].x - P[j].x) * (P[i].x - P[j].x) + (P[i].z - P[j].z) * (P[i].z - P[j].z) < 100) n++; } return n; }

/* entrar numa sala: a rua fica sem pedestres e os corpos que vieram por regiao saem (voltam sozinhos ao sair) */
void pedsModelosLivres(void) { static const u8 INI[] = {0, 1, 2, 6, 5}; int s, i, k; for (i = 0; i < NPED; i++) P[i].vivo = 0; if (lendoP >= 0 && pm[lendoP].pv != 1) { espera(); free(pm[lendoP].b); pm[lendoP].b = 0; pm[lendoP].est = 0; lendoP = -1; }
    for (s = 0; s < nmod; s++) { int fixo_ = 0; for (k = 0; k < (int)sizeof INI; k++) fixo_ |= INI[k] == s; if (pm[s].est == 2 && !fixo_) pedSolta(s); } }
Pose *pedPose84(int i) { return &P[i].pose; } int pedEmpurraTeste(int i, float vx, float vz) { Ped *p = &P[i]; if (!perto84(p) || !bonecoEmpurra(MB_(p), vx, vz)) return 0; bonecoGolpe(&p->pose, 1, vx * 12, 0, vz * 12); p->estado = CAIDO; p->t = 1.5f; p->depois = PARA; p->tDepois = 5; return 1; } /* teste */

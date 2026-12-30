#include "../character/model.h"
#include "weapon_info.h"
extern float M[3][4];
const WeaponInfo weapon_[NWEAPON] = {
    {"Unarmed"},
    {"Pistol", 'p', 0, 7, 25, 17, 1, 0, 2, .333f, 2.0f, 50, .24f, "pistola", "rec1", 600, 35},
    {"Micro SMG", 'u', 1, 12, 20, 50, 1, 0, 4, .066f, 2.266f, 50, .12f, "uzi", "rec2", 1200, 100},
    {"Pump shotgun", 's', 2, 10, 20, 8, 6, 1, 3, 1.233f, 2.933f, 35, .42f, "escopeta", "rec3", 1200, 100, {.445f, .012f, .015f}},
    {"Assault rifle", 'a', 3, 14, 30, 30, 1, 1, 5, .133f, 2.066f, 65, .12f, "ak47", "rec4", 3500, 80, {.388f, .012f, .031f}},
    {"Grenades", 'g', 4, 4, 0, 8, 0, 0, 8, 1, 1, 35, 0, 0, 0, 1000, 1000},
    {"Rocket launcher", 'r', 5, 18, 0, 1, 0, 0, 7, .8f, 2.066f, 100, .12f, "foguete", "rec4", 15000, 5000},
    {"SMG", 'm', 6, 13, 20, 30, 1, 0, 4, .066f, 1.666f, 60, .12f, "mp5", "rec2", 2500, 150, {.255f, .045f, -.02f}},
    {"Carbine rifle", 'a', 7, 15, 30, 30, 1, 1, 5, .133f, 2.066f, 70, .12f, "m4", "rec4", 5000, 100, {.324f, .028f, .053f}},
    {"Baseball bat", 0, 9, 1, 0, 1, 0, 0, 1, 0, 0, 1.6f, 0, 0, 0, 5},
    {"Combat pistol", 'd', 10, 9, 40, 9, 1, 0, 2, .333f, 2.0f, 50, .30f, "deagle", "rec1", 1500, 100},
    {"Combat shotgun", 'b', 11, 11, 10, 10, 6, 1, 3, .433f, 2.933f, 40, .36f, "escopeta2", "rec3", 2500, 200, {.461f, .022f, .009f}},
    {"Combat sniper", 'n', 12, 16, 75, 10, 1, 1, 6, .4f, 2.066f, 300, .30f, "sniper", "rec4", 8500, 500, {.437f, .025f, .061f}},
    {"Sniper rifle", 'n', 13, 17, 75, 5, 1, 1, 6, .333f, 1.3f, 300, .30f, "sniper", "rec4", 6000, 800, {.374f, .012f, .047f}},
    {"Knife", 0, 14, 3, 0, 1, 0, 0, 1, 0, 0, 1.6f},
    {"Molotov cocktails", 'g', 15, 5, 0, 8, 0, 0, 8, 1, 1, 35, 0, 0, 0, 500, 500},
    {"Pool cue", 0, 16, 2, 0, 1, 0, 0, 1, 0, 0, 1.6f}};
static const u8 ORDER[NWEAPON] = {0, W_BAT, W_KNIFE, W_CUE, W_PISTOL, W_DEAGLE, W_SHOTGUN, W_BARETTA, W_UZI, W_MP5, W_AK47, W_M4, W_PSG1, W_M40, W_ROCKET, W_GRENADE, W_MOLOTOV}; /* left and right walk by kind, as the slots of the game */
int weaponOfGame(int g) { int k; for (k = 1; k < NWEAPON; k++) if (weapon_[k].game == g) return k; return 0; }
int weaponMesh(int g) { int k = weaponOfGame(g); return k ? weapon_[k].mesh : -1; }
typedef struct { u32 nv, nt; float *v; u16 *t; int tex0; } Arma;
static Arma A[NWEAPON]; static int na; void batInit(const Modelo *), batWhere(const float *, float, float, float, float); int batBusy(void); void bombaSai(int tipo, float x, float y, float z, float vx, float vy, float vz); /* a ultima malha (FOGUETE) e o foguete no ar */
#define FOGUETE 8
#define FUZIL(a) (WEAPON(a)->two) /* duas maos, com o corpo inteiro nos clipes de fuzil */
int armaLonga; /* arma de duas maos na mao, sem mirar: o corpo inteiro usa os clipes de fuzil do jogo */
int arma = 0, mirando = 0, atirando = 0, tiros = 0;
static int dirigindoAlgo(void) { return dirigindo >= 0; } static int quer = 0, fase; static float tf, espera_, aviso_;
int armasTem = 1 << 1; /* armas que o Niko tem: comeca com a pistola; as outras se compram nas lojas escondidas (gun_shop.c) */
int bulletHit; /* bancada: 1 lataria, 2 vidro, 3 tela, 4 e 5 farol e lanterna */
void miraTiro(float alto, int dano, int balins, int marca); int miraLanca(const float *o, float v, float g, float *d); void miraPonto(float *P); extern int coberto, agachado;
static int hurl, hurlAsk, hurlAim; void armaArremessa(int aim) { hurlAsk = 1; hurlAim = aim; } /* r88: Niko throws the object he holds with the movement of the grenade */
static void balaMarca(void) { static int vez; const WeaponInfo *w = WEAPON(arma); miraTiro(agachado ? 1 : 1.45f, w->damage, w->pellets, !(++vez & 1 && w->every < .2f)); } /* automaticas: marca um tiro sim, um nao */
static int cSaca[NWEAPON], cGuarda[NWEAPON], cTiro[NWEAPON], cRec[NWEAPON], balas[NWEAPON]; static float clarao;
#define PENTE(a) (WEAPON(a)->mag)
void armasEnche(int a) { if (a > 0 && a < NWEAPON) balas[a] = PENTE(a); }
/* r88: the scope of the two sniper rifles: first person, the left stick brings it closer. The picture is hud.wtd of the game (scope_bit_1 and 2) */
int scoped; float retY = -34; static float zoom_ = 3.2f; void scopeZoom(float ly, float dt) { if (!scoped) return; zoom_ *= 1 + ly * 1.6f * dt; if (zoom_ < 2) zoom_ = 2; if (zoom_ > 10) zoom_ = 10; }
float scopeNow(void) { return zoom_; } static void scopeSet(int on) { extern float camZoom; if (on) { scoped = 1; retY = 0; camZoom = zoom_; } else if (scoped) { scoped = 0; retY = -34; camZoom = 1; zoom_ = 3.2f; } }
int armaPronta(void) { return fase == 0; } int balasAgora(void) { return balas[arma]; }
void armasInicia(const Modelo *m) {
    u8 *d = leTudo("ARMAS.DAT"), *q; int i; u32 j; char s[20]; if (!d || !m->ncl) return;
    na = *(u32 *)d; if (na > NWEAPON) na = NWEAPON; q = d + 16; for (i = 1; i < NWEAPON; i++) balas[i] = PENTE(i);
    for (i = 0; i < na; i++) {
        u32 *h = (u32 *)q; Arma *a = &A[i]; a->nv = h[0]; a->nt = h[1]; a->v = (float *)(q + 16); a->t = (u16 *)(a->v + a->nv * 5);
        q = d + ((((u8 *)(a->t + a->nt * 4) - d) + 15) & ~15);
        for (j = 0; j < h[2]; j++) { TexD *x = (TexD *)q; x->id = texNovo(); if (!j) a->tex0 = x->id; q += texPega(x); manda(); }
    }
    for (i = 1; i < NWEAPON; i++) { char p = weapon_[i].clip; if (IS_MELEE(i)) { cSaca[i] = modeloClipe(m, i == W_KNIFE ? "knife_unholster" : "bat_unholster"); cGuarda[i] = modeloClipe(m, i == W_KNIFE ? "knife_holster" : "bat_holster"); continue; }
        sprintf(s, "%c_unholster", p); cSaca[i] = modeloClipe(m, s); sprintf(s, "%c_holster", p); cGuarda[i] = modeloClipe(m, s); sprintf(s, "%c_fire", p); cTiro[i] = modeloClipe(m, s); sprintf(s, "%c_reload", p); cRec[i] = modeloClipe(m, s); }
    batInit(m);
    espera();
}
void armasAnda(const Modelo *m, Pose *s, float dt, u16 t, u16 novo, int livre) {
    static float atirouHa; if (atirouHa > 0) atirouHa -= dt; enum { NADA, GUARDANDO, SACANDO, RECARREGA, LANCA }; static int foi; const WeaponInfo *w_; int thrown; s->sobre = -1; mirando = 0; atirando = 0; armaLonga = 0;
    if (!na) return; if (arma < 0 || arma >= NWEAPON) arma = 0;
    static int tv_; static float coice; int k_; float quer_ = 0;
    if (tiros != tv_) { tv_ = tiros; coice = WEAPON(arma)->kick; clarao = .07f; } if (clarao > 0) clarao -= dt;
    coice *= expf(-13 * dt); s->coice = coice; for (k_ = 0; k_ < 3; k_++) s->apoio[k_] = (FUZIL(arma) || (arma == W_MP5 && atirouHa > 0)) && fase == NADA ? WEAPON(arma)->support[k_] : 0;
    if (espera_ > 0) espera_ -= dt;
    if (aviso_ > 0) aviso_ -= dt;
    if (livre && fase == NADA && !batBusy()) {
        int d = novo & PAD_RIGHT ? 1 : novo & PAD_LEFT ? NWEAPON - 1 : 0;
        if (d) { int k_; int at = 0; for (k_ = 0; k_ < NWEAPON; k_++) if (ORDER[k_] == arma) at = k_; for (k_ = 0; k_ < NWEAPON; k_++) { at = (at + d) % NWEAPON; quer = ORDER[at]; if (!quer || (armasTem >> quer & 1)) break; } fase = arma ? GUARDANDO : SACANDO; if (!arma) arma = quer; tf = 0; aviso_ = 2; } /* so as armas que o Niko tem (lojas de armas) */
    }
    if (hurlAsk) { hurlAsk = 0; if (fase == NADA && !arma) { fase = LANCA; tf = 0; foi = 0; hurl = 1; mirando = hurlAim; } } if (fase != LANCA) hurl = 0;
    w_ = WEAPON(arma); thrown = IS_THROWN(arma); if (fase == GUARDANDO) {
        int c = cGuarda[arma]; tf += dt * 1.8f; s->sobre = c; s->tSobre = tf < m->cl[c].dur ? tf : m->cl[c].dur;
        if (tf >= m->cl[c].dur) { arma = quer; fase = arma ? SACANDO : NADA; tf = 0; }
    } else if (fase == RECARREGA) { /* o clipe de recarga do jogo, no tempo do som */
        int c = cRec[arma]; tf += dt; s->sobre = c; s->tSobre = tf / w_->reload * m->cl[c].dur; if (s->tSobre > m->cl[c].dur) s->tSobre = m->cl[c].dur; if (tf >= w_->reload) { fase = NADA; balas[arma] = PENTE(arma); }
    } else if (fase == LANCA) { /* granada: sai da mao no meio do arremesso */
        int c = cTiro[5]; tf += dt * 1.25f; s->sobre = c; s->tSobre = tf < m->cl[c].dur ? tf : m->cl[c].dur; atirando = 1;
        if (!foi && tf > m->cl[c].dur * .42f) { float sy = sinf(yaw), cy_ = cosf(yaw), p_ = pit + .32f, v = mirando ? 16 : 13; foi = 1; if (!hurl) { balas[arma]--; tiros++; } float o_[3] = {px + sy * .5f - cy_ * .25f, py + 1.75f, pz + cy_ * .5f + sy * .25f}, d_[3] = {sy * cosf(p_) * v, sinf(p_) * v, cy_ * cosf(p_) * v}; if (mirando) miraLanca(o_, v, 9.8f, d_); if (hurl) { void objectThrown(const float *, const float *); objectThrown(o_, d_); } else bombaSai(arma == W_MOLOTOV ? 3 : 1, o_[0], o_[1], o_[2], d_[0], d_[1], d_[2]); }
        if (tf >= m->cl[c].dur) fase = NADA;
    } else if (fase == SACANDO) {
        int c = cSaca[arma]; tf += dt * 1.6f; s->sobre = c; s->tSobre = tf < m->cl[c].dur ? tf : m->cl[c].dur;
        if (tf >= m->cl[c].dur) fase = NADA;
    } else if (IS_MELEE(arma)) { /* os golpes sao de melee_bat.c */
    } else if (arma && livre && ((balas[arma] <= 0 && (t & PAD_R2)) || ((novo & PAD_CIRCLE) && balas[arma] < PENTE(arma)))) { if (w_->load) som(w_->load, 90); fase = RECARREGA; tf = 0;
    } else if (thrown && livre && (novo & PAD_R2)) { fase = LANCA; tf = 0; foi = 0; mirando = (t & PAD_L2) != 0;
    } else if (thrown && livre && (t & PAD_L2)) { int c = cTiro[5]; mirando = atirando = 1; s->sobre = c; s->tSobre = m->cl[c].dur * .12f;
    } else if (arma && !thrown && livre && (t & (PAD_L2 | PAD_R2))) {
        atirouHa = .1f; int c = cTiro[arma]; float u_; mirando = (t & PAD_L2) != 0; atirando = 1;
        if ((t & PAD_R2) && espera_ <= 0) { espera_ = w_->every; tiros++; balas[arma]--; if (arma != 6) balaMarca(); if (arma == 6) { float sy = sinf(yaw), cy_ = cosf(yaw), cp_ = cosf(pit); float o_[3] = {px + sy * 1.1f - cy_ * .2f, py + 1.55f, pz + cy_ * 1.1f + sy * .2f}, P_[3], l_; miraPonto(P_); for (int k = 0; k < 3; k++) P_[k] -= o_[k]; l_ = sqrtf(P_[0] * P_[0] + P_[1] * P_[1] + P_[2] * P_[2]); if (l_ < 1.5f || P_[0] * sy + P_[2] * cy_ < 0) { P_[0] = sy * cp_; P_[1] = sinf(pit); P_[2] = cy_ * cp_; l_ = 1; } l_ = 15 / l_; bombaSai(2, o_[0], o_[1], o_[2], P_[0] * l_, P_[1] * l_, P_[2] * l_); } if (arma == 6) { void fumacaPoe(float, float, float); fumacaPoe(px - sinf(yaw) * .9f, py + 1.6f, pz - cosf(yaw) * .9f); fumacaPoe(px - sinf(yaw) * 1.6f, py + 1.5f, pz - cosf(yaw) * 1.6f); fumacaPoe(px + sinf(yaw) * 1.2f, py + 1.6f, pz + cosf(yaw) * 1.2f); } som(w_->shot, 85); }
        s->sobre = c; u_ = espera_ > 0 ? (w_->every - espera_) * .5f : 0; s->tSobre = u_ < m->cl[c].dur ? u_ : m->cl[c].dur - .001f; /* ANIM.DAT keeps the clip from the shot on */
    } else if (FUZIL(arma) && livre && !coberto) armaLonga = 1;
    scopeSet(IS_SNIPER(arma) && mirando && fase == NADA && !dirigindoAlgo()); if (fase == NADA && s->sobre < 0 && livre && !coberto) { if (thrown && balas[arma] > 0) { s->sobre = cSaca[5]; s->tSobre = m->cl[cSaca[5]].dur * .98f; } else if (arma == 6) { s->sobre = cTiro[6]; s->tSobre = .02f; } } /* granada na mao; bazuca no ombro */
    s->baixa += (quer_ - s->baixa) * (1 - expf(-(quer_ > 0 ? 9 : 20) * dt)); if (!quer_ && s->baixa < .02f) s->baixa = 0;
}
static Arma PR[5]; static int npr; static void naMao(const Arma *a, const float *G, float px_, float py_, float pz_, float r);
float claraoTiro(void) { return clarao > 0 ? clarao / .07f : 0; }
void armasDesenha(const Pose *s, float px_, float py_, float pz_, float r) {
    int celularNaMao(void); if (!arma && npr > 2 && celularNaMao()) { naMao(&PR[2], s->G[71], px_, py_, pz_, r); return; }
    if (!arma || arma >= NWEAPON || scoped || (IS_THROWN(arma) && (balas[arma] <= 0 || (fase == 4 && tf > .5f)))) return;
    const WeaponInfo *w_ = WEAPON(arma); const Arma *a = &A[w_->mesh]; float q = claraoTiro(), antes = luzFator; if (q > 0) luzFator = 1 + 1.1f * q; if (IS_MELEE(arma)) { batWhere(s->G[71], px_, py_, pz_, r); armaDesenha(w_->mesh, s->G[71], px_, py_, pz_, r); luzFator = antes; return; } armaDesenha(w_->mesh, s->G[71], px_, py_, pz_, r); if (arma == 6 && balas[6] > 0 && na > FOGUETE) { /* o foguete carregado aparece na boca do tubo */ const float *g = s->G[71]; float N[12]; int k; for (k = 0; k < 3; k++) { N[k * 4] = -g[k * 4 + 1]; N[k * 4 + 1] = g[k * 4]; N[k * 4 + 2] = g[k * 4 + 2]; N[k * 4 + 3] = g[k * 4] * .50f + g[k * 4 + 1] * .029f + g[k * 4 + 2] * .066f + g[k * 4 + 3]; } naMao(&A[FOGUETE], N, px_, py_, pz_, r); } luzFator = antes; if (q <= 0) return;
    /* clarao na boca do cano: o ponto da malha mais longe do punho */
    if (IS_THROWN(arma)) return; static int boca[NWEAPON]; static int boca0; u32 j; if (!boca0) { boca0 = 1; memset(boca, 255, sizeof boca); } if (boca[arma] < 0) { float md = 0; for (j = 0; j < a->nv; j++) { const float *v = a->v + j * 5; if (v[0] > md) { md = v[0]; boca[arma] = j; } } if (boca[arma] < 0) boca[arma] = 0; }
    const float *v = a->v + boca[arma] * 5, *G = s->G[71]; float sh = sinf(r), ch_ = cosf(r), p_[3], L = w_->pellets > 1 ? 1.5f : w_->two ? 1.2f : .9f; int k; for (k = 0; k < 3; k++) p_[k] = G[k * 4] * (v[0] + .05f) + G[k * 4 + 1] * v[1] + G[k * 4 + 2] * v[2] + G[k * 4 + 3];
    float x = px_ - ch_ * p_[0] + sh * p_[1], y = py_ + 1 + p_[2], z = pz_ + sh * p_[0] + ch_ * p_[1], gx = -ch_ * G[0] + sh * G[4], gz = sh * G[0] + ch_ * G[4], gy = G[8];
    brilho(x, y, z, .30f * L, 255, 236, 180, (int)(128 * q)); brilho(x + gx * .16f * L, y + gy * .16f * L, z + gz * .16f * L, .20f * L, 255, 190, 90, (int)(120 * q)); brilho(x, y, z, 1.3f * L, 255, 170, 80, (int)(34 * q));
}
static void naMao(const Arma *a, const float *G, float px_, float py_, float pz_, float r) {
    float sh = sinf(r), ch_ = cosf(r), L[12]; int j;
    for (j = 0; j < 4; j++) { float f = j == 3; L[j] = -ch_ * G[j] + sh * G[4 + j] + px_ * f; L[4 + j] = G[8 + j] + (py_ + 1) * f; L[8 + j] = sh * G[j] + ch_ * G[4 + j] + pz_ * f; }
    projeta(L, a->v, 5, a->nv, 0); triTela(a->tex0, a->nt, a->t, -3);
}
void foguetePoe(float x, float y, float z, float r) { static const float G_[12] = {0, -1, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0}; if (na > FOGUETE) naMao(&A[FOGUETE], G_, x, y - 1, z, r); }
/* granada no ar ou no chao: o modelo dela mesma (o da mao), rolando em volta do proprio meio */
void granadaPoe(float x, float y, float z, float r, float gira, int molotov) {
    static float mm[2][3], *m_; static int tem_[2]; int w = molotov ? W_MOLOTOV : W_GRENADE; const Arma *a = &A[weapon_[w].mesh]; float s = sinf(r), c = cosf(r), u = cosf(gira), v = sinf(gira), L[12]; int k; u32 j; if (na <= (int)weapon_[w].mesh) return; m_ = mm[molotov];
    if (!tem_[molotov]) { float lo[3] = {9, 9, 9}, hi[3] = {-9, -9, -9}; tem_[molotov] = 1; for (j = 0; j < a->nv; j++) for (k = 0; k < 3; k++) { float q = a->v[j * 5 + k]; if (q < lo[k]) lo[k] = q; if (q > hi[k]) hi[k] = q; } for (k = 0; k < 3; k++) m_[k] = (lo[k] + hi[k]) / 2; }
    { const float d[3] = {-c, 0, s}, f[3] = {s * u, -v, c * u}, w[3] = {s * v, u, c * v}, o[3] = {x, y, z}; for (k = 0; k < 3; k++) { L[k * 4] = d[k]; L[k * 4 + 1] = f[k]; L[k * 4 + 2] = w[k]; L[k * 4 + 3] = o[k] - d[k] * m_[0] - f[k] * m_[1] - w[k] * m_[2]; } }
    projeta(L, a->v, 5, a->nv, 0); triTela(a->tex0, a->nt, a->t, -3);
}
/* o foguete no ar aponta para onde voa; na boca da bazuca, segue a arma. O modelo dele e comprido no y, com o bico no +y */
void fogueteVoa(float x, float y, float z, float r, float sobe) { float s = sinf(r), c = cosf(r), u = cosf(sobe), v = sinf(sobe), L[12] = {-c, s * u, -s * v, x, 0, v, u, y, s, c * u, -c * v, z}; if (na > FOGUETE) { luzFator = 1.5f; projeta(L, A[FOGUETE].v, 5, A[FOGUETE].nv, 0); triTela(A[FOGUETE].tex0, A[FOGUETE].nt, A[FOGUETE].t, -3); luzFator = 1; } }
void armaDesenha(int qual, const float *G, float px_, float py_, float pz_, float r) { if (qual < na && A[qual].nv <= 8192) naMao(&A[qual], G, px_, py_, pz_, r); }
void propsInicia(void) {
    u8 *d = leTudo("PROPS.DAT"), *q; int i; u32 j; if (!d) return;
    npr = *(u32 *)d; if (npr > 5) npr = 5; q = d + 16;
    for (i = 0; i < npr; i++) {
        u32 *h = (u32 *)q; Arma *a = &PR[i]; a->nv = h[0]; a->nt = h[1]; a->v = (float *)(q + 16); a->t = (u16 *)(a->v + a->nv * 5);
        q = d + ((((u8 *)(a->t + a->nt * 4) - d) + 15) & ~15);
        for (j = 0; j < h[2]; j++) { TexD *x = (TexD *)q; x->id = texNovo(); if (!j) a->tex0 = x->id; q += texPega(x); manda(); }
    }
    espera();
}
void propDesenhaL(int k, const float *L) { if (k >= 0 && k < npr && PR[k].nv <= 8192) { projeta(L, PR[k].v, 5, PR[k].nv, 0); triTela(PR[k].tex0, PR[k].nt, PR[k].t, -3); } } /* com a matriz pronta (capacete) */
void propDesenha(int k, const float *G, float px_, float py_, float pz_, float r) { if (k >= 0 && k < npr && PR[k].nv <= 8192) naMao(&PR[k], G, px_, py_, pz_, r); }
void armasHud(void) {
    extern float hudY; float hudDir(void), R = hudDir(), e = LARG / 512.0f; int armaIcone(int, float, float, float, float, u32); void digitos(float, float, float, u32, const char *);
    if (arma || aviso_ > 0) { /* r87: icone da arma do proprio jogo, municao nos algarismos contornados; o nome so por um instante, ao trocar */
        int ic = armaIcone(arma, R - 84 * telaX * e, hudY - 4, 84 * e, 42, 0x80808080); if (ic) hudY += 33;
        if (arma && !IS_MELEE(arma)) { char b_[16]; sprintf(b_, "%d-%d", balas[arma] < 0 ? 0 : balas[arma], PENTE(arma)); digitos(R, hudY, .55f * e, 0x80707070, b_); hudY += 18; }
        if (aviso_ > 0 || !ic) { escreve(R - larguraTexto(WEAPON(arma)->name) * .85f * e, hudY, .85f * e, 0x80909090, WEAPON(arma)->name); hudY += 16; } }
    miraHud();
}

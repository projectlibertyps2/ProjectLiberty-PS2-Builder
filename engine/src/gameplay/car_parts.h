/* r86: partes moveis do carro (portas de tras, porta-malas, portas que soltam) e vidros que quebram. Incluido por cars.c, depois de peca().
   As pecas e as dobradicas vem dos ossos do modelo do jogo (engine/tools/cars.py): carro sem porta de tras no original continua sem ela. */
enum { DOOR_LF, DOOR_RF, DOOR_LR, DOOR_RR, TRUNK, NPART };
enum { WIN_FRONT, WIN_REAR, WIN_LR, WIN_RR, WIN_LF, WIN_RF, WIN_FIXED, NWIN }; /* FIXED: vidro sem osso proprio; trinca, nao cai */
#define NMARK 96 /* r87: 24 nao davam para os riscos de um carro so */
#define NDEBRIS 4
#define NSHARD 48
void quadroFogo(int tex, int q, float x, float y, float z, float raio, u32 rgba, int soma); void somEm(const char *n, int vol, float x, float z); void paredes(float *x, float y, float *z);
enum { MK_GLASS, MK_BULLET, MK_BANG, MK_SCRAPE, MK_SHOTGUN }; static struct { s8 car; u8 win; u8 metal, quad; float c[3], u[3], v[3]; } mark_[NMARK]; static int markNext; /* trincas e furos, presos ao carro (coordenadas dele) */
static struct { Carro c; int part; float L[12], v[3], w, t; } debris_[NDEBRIS]; static int debrisNext;
static struct { float p[3], v[3], t, size; u8 q; } shard_[NSHARD]; static int shardNext;
int glassBroken, partsLost; /* bancada */

static void carMatrix(const Carro *c, float *L) {
    const Tipo *tp = &tipos[c->tipo]; float sh = sinf(c->rumo), co = cosf(c->rumo), sa = sinf(c->arfa), ca = cosf(c->arfa);
    L[0] = -co; L[1] = sh * ca; L[2] = -sh * sa; L[3] = c->x + sh * sa * tp->solo; L[4] = 0; L[5] = sa; L[6] = ca; L[7] = c->y - ca * tp->solo; L[8] = sh; L[9] = co * ca; L[10] = -co * sa; L[11] = c->z + co * sa * tp->solo;
    if (c->rig) peMatriz(c, L); else L[7] += c->susp;
}
static void toLocal(const float *L, const float *p, float *q) { float a = p[0] - L[3], b = p[1] - L[7], e = p[2] - L[11]; int k; for (k = 0; k < 3; k++) q[k] = a * L[k] + b * L[4 + k] + e * L[8 + k]; }
static void toWorld(const float *L, const float *p, float *q) { int k; for (k = 0; k < 3; k++) q[k] = L[k * 4] * p[0] + L[k * 4 + 1] * p[1] + L[k * 4 + 2] * p[2] + L[k * 4 + 3]; }
static float *partOpen(Carro *c, int k) { return k == DOOR_LF ? &c->porta : k == DOOR_RF ? &c->porta2 : k == DOOR_LR ? &c->porta3 : k == DOOR_RR ? &c->porta4 : &c->mala; }
static int partWanted(const Carro *c, int k) { return k == DOOR_LF ? c->aberta : k == DOOR_RF ? c->aberta2 : k == DOOR_LR ? c->aberta3 : k == DOOR_RR ? c->aberta4 : 0; }
/* a peca, os lotes dela e o vidro que vai junto */
static int partExists(const Carro *c, int k) { const Tipo *t = &tipos[c->tipo]; int f = (int)t->hinge[9]; return mc[c->tipo].est == 2 && (k == DOOR_LF ? t->m[PORTA].nl > 0 : k == DOOR_RF ? t->m[PORTA2].nl > 0 : k == TRUNK ? f & 4 && t->m[CORPO].g[2] > t->m[CORPO].g[1] : f & (k == DOOR_LR ? 1 : 2) && t->m[CORPO].g[k == DOOR_LR ? 3 : 4] > t->m[CORPO].g[k == DOOR_LR ? 2 : 3]); }
static int partWindow(const Carro *c, int k) { return k == DOOR_LF ? WIN_LF : k == DOOR_RF ? WIN_RF : k == DOOR_LR ? WIN_LR : k == DOOR_RR ? WIN_RR : (int)tipos[c->tipo].hinge[9] & 8 ? WIN_REAR : -1; }
static void partPose(const Carro *c, int k, float o, float *R, float *T) { /* giro na dobradica do modelo; o: quanto esta aberta, 0 a 1 */
    const Tipo *t = &tipos[c->tipo]; const float *h = t->hinge; float an, cs, sn, x, y;
    if (k == TRUNK) { an = h[8] * o; cs = cosf(an); sn = sinf(an); R[0] = 1; R[1] = R[2] = R[3] = R[6] = 0; R[4] = cs; R[5] = sn; R[7] = -sn; R[8] = cs; T[0] = 0; T[1] = h[6] - cs * h[6] - sn * h[7]; T[2] = h[7] + sn * h[6] - cs * h[7]; return; }
    if (k == DOOR_LF || k == DOOR_RF) { x = k == DOOR_LF ? t->dobra[0] : -t->dobra[0]; y = t->dobra[1]; an = k == DOOR_LF ? -1.15f * o : 1.15f * o; } else { h += k == DOOR_RR ? 3 : 0; x = h[0]; y = h[1]; an = h[2] * o; }
    cs = cosf(an); sn = sinf(an); R[0] = cs; R[1] = -sn; R[2] = 0; R[3] = sn; R[4] = cs; R[5] = 0; R[6] = R[7] = 0; R[8] = 1; T[0] = x - cs * x + sn * y; T[1] = y - sn * x - cs * y; T[2] = 0;
}
static int winLots(const Carro *c, int w, int *a, int *b) { const Tipo *t = &tipos[c->tipo]; const Malha *m = &t->m[w == WIN_LF ? VIDROPORTA : w == WIN_RF ? VIDROPORTA2 : VIDRO]; if (mc[c->tipo].est != 2) return 0; if (w == WIN_LF || w == WIN_RF) { *a = 0; *b = m->nl; } else if (w == WIN_FIXED) { *a = 0; *b = m->g[1]; } else { *a = m->g[w + 1]; *b = m->g[w + 2]; } return *b > *a; }
static const Malha *winMesh(const Carro *c, int w) { return &tipos[c->tipo].m[w == WIN_LF ? VIDROPORTA : w == WIN_RF ? VIDROPORTA2 : VIDRO]; }
static void lotsBox(const Malha *m, int a, int b, float *lo, float *hi) { int i, k; lo[0] = lo[1] = lo[2] = 1e9f; hi[0] = hi[1] = hi[2] = -1e9f; for (; a < b; a++) { const LoteC *l = &m->l[a]; const s16 *P = (const s16 *)(m->base + l->off); for (i = 0; i < l->n; i++, P += 4) for (k = 0; k < 3; k++) { float f = P[k] * (1 / 4096.0f); if (f < lo[k]) lo[k] = f; if (f > hi[k]) hi[k] = f; } } }

/* cacos: quadros da folha de efeitos do jogo, com gravidade */
static void shardsAt(const float *p, const float *n, float vx, float vz, int q) { int i; for (i = 0; i < q; i++) { int k = shardNext; float *v = shard_[k].v; u32 r = acaso(); shardNext = (shardNext + 1) % NSHARD;
        shard_[k].p[0] = p[0] + ((r & 31) - 15.5f) * .018f; shard_[k].p[1] = p[1] + ((r >> 5 & 31) - 15.5f) * .012f; shard_[k].p[2] = p[2] + ((r >> 10 & 31) - 15.5f) * .018f; v[0] = vx + n[0] * 1.6f + ((r >> 15 & 15) - 7.5f) * .16f; v[1] = 1.2f + (r >> 19 & 15) * .09f; v[2] = vz + n[2] * 1.6f + ((r >> 23 & 15) - 7.5f) * .16f; shard_[k].t = .001f; shard_[k].q = i ? 1 + (r >> 27) % 3 : 0; shard_[k].size = i ? .10f + (r >> 28) * .008f : .42f; } }
void shardsWorld(const float *p, const float *n, int q) { shardsAt(p, n, 0, 0, q); }
static void windowBreak(Carro *c, int w) { /* o vidro sai de vez; o estado dura enquanto o carro existir */
    int a, b, i; float lo[3], hi[3], m[3], p[3], L[12], n[3]; if (w < 0 || w >= WIN_FIXED || c->vid >> w & 1 || !winLots(c, w, &a, &b)) return;
    c->vid |= 1 << w; glassBroken++; for (i = 0; i < NMARK; i++) if (mark_[i].car == c - car && mark_[i].win == w && !mark_[i].metal) mark_[i].car = -1;
    lotsBox(winMesh(c, w), a, b, lo, hi); for (i = 0; i < 3; i++) m[i] = (lo[i] + hi[i]) * .5f; carMatrix(c, L); toWorld(L, m, p); n[0] = p[0] - c->x; n[1] = 0; n[2] = p[2] - c->z; { float d = sqrtf(n[0] * n[0] + n[2] * n[2]) + .01f; n[0] /= d; n[2] /= d; }
    if ((p[0] - cx) * (p[0] - cx) + (p[2] - cz) * (p[2] - cz) < 45 * 45) shardsAt(p, n, c->vx, c->vz, w < 2 ? 12 : 8);
    somEm(w == WIN_FRONT ? "parabrisa" : w & 1 ? "vidro1" : "vidro0", 95, p[0], p[2]);
}
/* quadrado colado na face atingida. r: meio lado; dir: direcao do risco (coordenadas do carro), 0 para girar ao acaso; k: comprimento sobre a largura */
static void markPut(Carro *c, int w, int metal, int quad, const float *q, const float *n, float r, const float *dir, float k) {
    int m = -1, i, j; float u[3], v[3], l; for (i = 0; i < NMARK; i++) if (mark_[i].car < 0 || !car[mark_[i].car].vivo) { m = i; break; }
    if (m < 0) for (i = 0; i < NMARK; i++) { int t = (markNext + i) % NMARK; const Carro *o = &car[mark_[t].car]; if (&car[mark_[t].car] == c || mark_[t].car == dirigindo) continue; if ((o->x - px) * (o->x - px) + (o->z - pz) * (o->z - pz) > 26 * 26) { m = t; break; } } /* sem vaga: primeiro as dos carros longe, depois a mais antiga */
    if (m < 0) m = markNext; markNext = (m + 1) % NMARK;
    if (dir) memcpy(u, dir, 12); else if (fabsf(n[2]) < .9f) { u[0] = -n[1]; u[1] = n[0]; u[2] = 0; } else { u[0] = 1; u[1] = u[2] = 0; }
    l = u[0] * n[0] + u[1] * n[1] + u[2] * n[2]; for (j = 0; j < 3; j++) u[j] -= n[j] * l; l = 1 / (sqrtf(u[0] * u[0] + u[1] * u[1] + u[2] * u[2]) + 1e-6f); for (j = 0; j < 3; j++) u[j] *= l; v[0] = n[1] * u[2] - n[2] * u[1]; v[1] = n[2] * u[0] - n[0] * u[2]; v[2] = n[0] * u[1] - n[1] * u[0];
    { float g = dir ? 0 : (acaso() & 63) * .1f, cg = cosf(g) * r, sg = sinf(g) * r; for (j = 0; j < 3; j++) { mark_[m].c[j] = q[j] + n[j] * .012f; mark_[m].u[j] = (u[j] * cg + v[j] * sg) * k; mark_[m].v[j] = v[j] * cg - u[j] * sg; } }
    mark_[m].car = c - car; mark_[m].win = w; mark_[m].metal = metal; mark_[m].quad = quad; c->marcas = 1; }
static void markAdd(Carro *c, int w, int metal, const float *q, const float *n, float r) { markPut(c, w, metal, metal ? 3 : 0, q, n, r, 0, 1); }
/* r87: o vidro aguenta por energia, como no jogo: cada golpe soma e deixa a marca dele; a lateral (temperado) cede com 3 balas, o para-brisa (laminado) com umas 8.
   O carro-forte tem no handling.dat dano de tiro 0,3: o vidro dele aguenta mais. kind: 0 bala, 1 escopeta, 2 taco ou soco, 3 batida; e: energia (uma bala de pistola = 34) */
static float vidroForca(const Carro *c, int w) { const float *f = ficha(c->tipo); float k = f && f[53] > .05f ? 1 / f[53] : 1; return (w == WIN_FRONT ? 260 : w == WIN_REAR ? 170 : 95) * k; }
int vidroGolpes; static void windowHurt(Carro *c, int w, const float *q, const float *n, int kind, float e) {
    float L[12], p[3], r = kind == 0 ? .20f + (acaso() & 15) * .010f : kind == 1 ? .50f : kind == 2 ? .52f : .45f; if (w != WIN_FIXED) { vidroGolpes++; c->vh[w] += e; if (c->vh[w] >= vidroForca(c, w)) { windowBreak(c, w); return; } } else r *= .7f;
    { int a, b, i; float lo[3], hi[3], m = 9; if (winLots(c, w, &a, &b)) { lotsBox(winMesh(c, w), a, b, lo, hi); for (i = 0; i < 3; i++) { float s = i == 2 ? (hi[2] - lo[2]) * 1.1f : hi[i] - lo[i]; if (s > .3f && s < m) m = s; } if (m < 9 && r > m * .5f) r = m * .5f; } } /* a trinca nao passa da moldura */
    markPut(c, w, kind == 1 ? MK_SHOTGUN : MK_GLASS, kind == 0 ? 2 + (acaso() & 1) : (int)(acaso() & 1), q, n, r, 0, 1); carMatrix(c, L); toWorld(L, q, p); somEm("vidro1", 60, p[0], p[2]); shardsAt(p, (float[3]){0, 0, 0}, c->vx, c->vz, 3); }
static void windowHit(Carro *c, int w, const float *q, const float *n, int heavy) { static const u8 E_[17] = {30, 34, 24, 0, 36, 0, 0, 25, 38, 60, 48, 0, 100, 100, 40, 0, 60}; if (heavy == 3) windowHurt(c, w, q, n, 2, 60); else if (heavy) windowHurt(c, w, q, n, 1, 100); else windowHurt(c, w, q, n, 0, E_[arma > 0 && arma < 17 ? arma : 0]); }

/* a peca se solta do carro e cai na rua */
static void partDrop(Carro *c, int k, float push) { int i = debrisNext, w = partWindow(c, k); float R[9], T[3], L[12], s; int r, q; if (c->sem >> k & 1 || !partExists(c, k)) return; if (w >= 0) windowBreak(c, w); partPose(c, k, *partOpen(c, k), R, T); carMatrix(c, L); c->sem |= 1 << k; partsLost++; debrisNext = (debrisNext + 1) % NDEBRIS;
    for (r = 0; r < 3; r++) { for (q = 0; q < 3; q++) debris_[i].L[r * 4 + q] = L[r * 4] * R[q] + L[r * 4 + 1] * R[3 + q] + L[r * 4 + 2] * R[6 + q]; debris_[i].L[r * 4 + 3] = L[r * 4] * T[0] + L[r * 4 + 1] * T[1] + L[r * 4 + 2] * T[2] + L[r * 4 + 3]; }
    s = k == TRUNK ? 0 : k & 1 ? 1 : -1; debris_[i].c = *c; debris_[i].part = k; debris_[i].t = .001f; debris_[i].v[0] = c->vx * .7f + L[0] * s * push; debris_[i].v[1] = 1.5f + push * .4f; debris_[i].v[2] = c->vz * .7f + L[8] * s * push; debris_[i].w = 2 + push; somEm("batida", 60, c->x, c->z); }
static void partCenter(const Carro *c, int k, float *m) { const Tipo *t = &tipos[c->tipo]; const Malha *g = &t->m[k == DOOR_LF ? PORTA : k == DOOR_RF ? PORTA2 : CORPO]; int e = k == TRUNK ? 1 : k, j; float lo[3], hi[3]; if (k < DOOR_LR) lotsBox(g, 0, g->nl, lo, hi); else lotsBox(g, g->g[e], g->g[e + 1], lo, hi); for (j = 0; j < 3; j++) m[j] = (lo[j] + hi[j]) * .5f; }
/* batida em (a, b), coordenadas do carro: trinco cede, vidro perto estoura, porta ja solta cai */
static float rayLots(const Malha *m, int a, int b, const float *o, const float *d, float best, float *n);
static void partsCrash(Carro *c, float force, float a, float b) {
    const Tipo *t = &tipos[c->tipo]; int w, k, over = c->rig && c->cp.R[5] < .35f; float m[3], lo[3], hi[3]; if (mc[c->tipo].est != 2 || c->funda != 0) return;
    for (w = 0; w < WIN_FIXED; w++) { int i, j; float d, need = w == WIN_FRONT ? 6.5f : w == WIN_REAR ? 6 : 5; if (c->vid >> w & 1 || !winLots(c, w, &i, &j)) continue; lotsBox(winMesh(c, w), i, j, lo, hi); d = sqrtf((a - (lo[0] + hi[0]) * .5f) * (a - (lo[0] + hi[0]) * .5f) + (b - (lo[1] + hi[1]) * .5f) * (b - (lo[1] + hi[1]) * .5f)); if (over && force > 4) { windowBreak(c, w); continue; } if (d > (w < 2 ? 2.3f : 1.1f) || force < need) continue;
        { float n[3] = {0, 0, 0}, q[3], o[3], v[3], t; int e_ = w > 1; for (k = 0; k < 3; k++) o[k] = (lo[k] + hi[k]) * .5f; if (e_) { v[0] = o[0] < 0 ? 1 : -1; v[1] = v[2] = 0; o[1] += (hi[1] - lo[1]) * .15f; } else { v[0] = 0; v[1] = w == WIN_FRONT ? -.8f : .8f; v[2] = -.6f; o[0] = a * .4f; } for (k = 0; k < 3; k++) o[k] -= v[k] * 1.2f; t = rayLots(winMesh(c, w), i, j, o, v, 3, n); for (k = 0; k < 3; k++) q[k] = o[k] + v[k] * t; /* a batida soma na conta do vidro: 40 km/h trinca, 60 estoura */
          { float e = (force - need + 1) * (w == WIN_FRONT ? 45 : w == WIN_REAR ? 48 : 38); if (t < 3) windowHurt(c, w, q, n, 3, e); else if ((c->vh[w] += e) >= vidroForca(c, w)) windowBreak(c, w); } } }
    for (k = 0; k < NPART; k++) { float d; if (c->sem >> k & 1 || !partExists(c, k)) continue; partCenter(c, k, m); d = k == TRUNK ? (b < t->meio - t->hc + .8f ? 0 : 9) : sqrtf((a - m[0]) * (a - m[0]) + (b - m[1]) * (b - m[1])); if (d > 1.0f) continue;
        if (c->solta >> k & 1 && force > 8.5f) partDrop(c, k, force * .25f); else if (force > (k == TRUNK ? 6 : 7.5f)) { c->solta |= 1 << k; c->pv[k] += .8f; } }
}
void partsBlast(int i) { Carro *c = &car[i]; int w; if (i < 0 || i >= NC || !c->vivo) return; for (w = 0; w < WIN_FIXED; w++) windowBreak(c, w); c->solta |= 31; if (partExists(c, TRUNK)) partDrop(c, TRUNK, 3); } /* explodiu */

/* r87: marcas de batida e de raspao (materialFx.dat, linha 3301 e 3333): pancada a partir de 4,5 m/s (3,5 entre carros), risco a partir de 2 m/s de lado; tamanhos de la.
   (a, b): contato, coordenadas do carro; vt: velocidade de raspao; alt: altura do contato */
int marcasFeitas; static void bodyMark(Carro *c, float vn, float vt, float a, float b, int carro) {
    const Tipo *t = &tipos[c->tipo]; const Malha *g = &t->m[CORPO]; float o[3], d[3], n[3], q[3], h, la = fabsf(a) / t->hl, lb = fabsf(b - t->meio) / t->hc; int k, s, tipo = vn > (carro ? 3.5f : 4.5f) ? MK_BANG : fabsf(vt) > (carro ? 1.8f : 2) ? MK_SCRAPE : -1, lado = la > lb; u32 r = acaso(); static u32 ult; if (tipo < 0 || mc[c->tipo].est != 2 || c->funda != 0) return; if ((c->x - cx) * (c->x - cx) + (c->z - cz) * (c->z - cz) > 40 * 40) return;
    if (tipo == MK_SCRAPE) { if (quadroN - ult < 3) return; ult = quadroN; }
    for (k = 0; k < (tipo == MK_BANG ? 2 : 1); k++, r = acaso()) { 
        d[2] = 0; if (lado) { d[0] = a < 0 ? 1 : -1; d[1] = 0; o[0] = a < 0 ? -t->hl - .4f : t->hl + .4f; o[1] = b + ((r >> 5 & 31) - 15.5f) * .025f; } else { d[0] = 0; d[1] = b < t->meio ? 1 : -1; o[1] = b < t->meio ? t->meio - t->hc - .4f : t->meio + t->hc + .4f; o[0] = a + ((r >> 5 & 31) - 15.5f) * .02f; } o[2] = t->solo + .38f + (r & 31) * .016f; h = 1e9f;
        if (lado) { if (o[1] > t->meio + t->hc * .8f) o[1] = t->meio + t->hc * .8f; if (o[1] < t->meio - t->hc * .8f) o[1] = t->meio - t->hc * .8f; } else { if (o[0] > t->hl * .75f) o[0] = t->hl * .75f; if (o[0] < -t->hl * .75f) o[0] = -t->hl * .75f; } /* contato na quina: a lata comeca um pouco para dentro */
        { const Malha *M_[3] = {g, &t->m[PORTA], &t->m[PORTA2]}; float best = 1.3f, m[3]; for (s = 0; s < 3; s++) { if (s && (c->sem >> (s - 1) & 1)) continue; float u = rayLots(M_[s], 0, M_[s]->nl, o, d, best, m); if (u < best) { best = u; memcpy(n, m, 12); h = u; } } } if (h > 1.29f) continue; { int q_; for (q_ = 0; q_ < 3; q_++) q[q_] = o[q_] + d[q_] * h; }
        marcasFeitas++; if (tipo == MK_BANG) markPut(c, 0, MK_BANG, (r >> 10) % 3, q, n, (.13f + (r >> 12 & 15) * .008f) * (vn > 12 ? 1.6f : 1 + (vn - 4) * .07f), 0, 1); /* .2 a .55 m de lado, no jogo */
        else { float dir[3] = {lado ? 0 : 1, lado ? 1 : 0, ((r >> 20 & 7) - 3.5f) * .02f}, w = .05f + (r >> 12 & 15) * .004f; if ((lado ? vt : -vt) < 0) { dir[0] = -dir[0]; dir[1] = -dir[1]; } markPut(c, 0, MK_SCRAPE, r >> 10 & 3, q, n, w, dir, 4 + (fabsf(vt) > 8 ? 2 : fabsf(vt) * .25f)); } } }

static void partsStep(Carro *c, float dt) { /* portas: com trinco obedecem a quem entra e sai; sem trinco balancam com a freada, a curva e o vento */
    int k; float s = sinf(c->rumo), co = cosf(c->rumo), v = c->vx * s + c->vz * co, al = dt > 0 ? (v - c->vL) / dt : 0, lat = v * c->giro, bump = fabsf(c->vy) * 3 + fabsf(c->suspV) * 2; c->vL = v; if (al > 25) al = 25; if (al < -25) al = -25;
    for (k = 0; k < NPART; k++) { float *o = partOpen(c, k), acc, lim = k == TRUNK ? .85f : 1; int want = partWanted(c, k); if (!(c->solta >> k & 1) || want) { if (k != TRUNK) *o += ((want ? 1 : 0) - *o) * (1 - expf(-9 * dt)); c->pv[k] = 0; continue; }
        if (k == TRUNK) acc = bump - 5 * (*o - .10f) + (al < 0 ? -al * .12f : 0) - v * fabsf(v) * .004f; else acc = -al * .22f + lat * (k & 1 ? .3f : -.3f) - v * .22f * *o + (fabsf(v) < .5f ? -(*o - .25f) * .6f : 0);
        c->pv[k] += (acc - 1.4f * c->pv[k]) * dt; *o += c->pv[k] * dt; if (*o < 0) { *o = 0; if (c->pv[k] < -.9f) somEm("porta", 45, c->x, c->z); c->pv[k] *= -.25f; } if (*o > lim) { *o = lim; c->pv[k] *= -.3f; } }
    if (v * v > 9) for (k = 0; k < TRUNK; k++) if (*partOpen(c, k) > .45f && !(c->sem >> k & 1)) { /* porta aberta em movimento: a ponta bate em parede ou em outro carro */
        const Tipo *t = &tipos[c->tipo]; int left = !(k & 1), j; float x = left ? t->dobra[0] : -t->dobra[0], y = k < DOOR_LR ? t->dobra[1] : t->hinge[k == DOOR_LR ? 1 : 4], tip[3] = {x + (left ? -.85f : .85f), y - .35f, .2f}, p[3], ax, az, L[12]; if (k >= DOOR_LR && (int)t->hinge[9] & 16) continue; carMatrix(c, L); toWorld(L, tip, p); ax = p[0]; az = p[2]; paredes(&ax, p[1] - .6f, &az); j = fabsf(ax - p[0]) + fabsf(az - p[2]) > .06f;
        if (!j) { int i; for (i = 0; i < NC && !j; i++) { const Carro *q = &car[i]; float dx = p[0] - q->x, dz = p[2] - q->z, f, l; if (!q->vivo || q == c || dx * dx + dz * dz > 36 || fabsf(q->y - c->y) > 1.5f) continue; f = dx * sinf(q->rumo) + dz * cosf(q->rumo) - tipos[q->tipo].meio; l = dx * cosf(q->rumo) - dz * sinf(q->rumo); j = fabsf(f) < tipos[q->tipo].hc && fabsf(l) < tipos[q->tipo].hl; } }
        if (j) { if (fabsf(v) > 6) { partDrop(c, k, 2.5f); if (k == DOOR_LF) c->aberta = 0; } else { c->solta |= 1 << k; c->pv[k] = -3; } } }
}
void shardsStep(float dt);
void partsDebrisStep(float dt) { int i, k; for (i = 0; i < NDEBRIS; i++) if (debris_[i].t > 0) { float *L = debris_[i].L, *v = debris_[i].v, g, m[3], p[3]; if ((debris_[i].t += dt) > 14 || mc[debris_[i].c.tipo].est != 2) { debris_[i].t = 0; continue; } partCenter(&debris_[i].c, debris_[i].part, m); toWorld(L, m, p);
        if (debris_[i].w > 0) { float a = debris_[i].w * dt, ca = cosf(a), sa = sinf(a), q[3]; v[1] -= 11 * dt; for (k = 0; k < 4; k++) { if (k == 3) break; { float y = L[4 + k], h = L[k]; L[4 + k] = y * ca + h * sa; L[k] = h * ca - y * sa; } } p[0] += v[0] * dt; p[1] += v[1] * dt; p[2] += v[2] * dt; g = chao(p[0], p[2], p[1] + 1); { float ax = p[0], az = p[2]; paredes(&ax, p[1] - .4f, &az); if (fabsf(ax - p[0]) + fabsf(az - p[2]) > .02f) { v[0] *= -.3f; v[2] *= -.3f; p[0] = ax; p[2] = az; } }
            if (g > -1e8f && p[1] < g + .12f) { p[1] = g + .12f; if (v[1] < -2) somEm("batida", 35, p[0], p[2]); v[1] = v[1] < -1.5f ? -.3f * v[1] : 0; v[0] *= .6f; v[2] *= .6f; debris_[i].w *= .6f; if (v[0] * v[0] + v[2] * v[2] < .1f) { /* deita no chao */ debris_[i].w = 0; if (debris_[i].part != TRUNK) { float r = atan2f(L[9 - 8], L[9]); L[0] = 0; L[1] = sinf(r); L[2] = cosf(r); L[4] = 1; L[5] = 0; L[6] = 0; L[8] = 0; L[9] = cosf(r); L[10] = -sinf(r); } } }
            for (k = 0; k < 3; k++) q[k] = L[k * 4] * m[0] + L[k * 4 + 1] * m[1] + L[k * 4 + 2] * m[2]; for (k = 0; k < 3; k++) L[k * 4 + 3] = p[k] - q[k]; } }
    shardsStep(dt);
}
void shardsStep(float dt) { int i, k;
    for (i = 0; i < NSHARD; i++) if (shard_[i].t > 0) { float *v = shard_[i].v; if ((shard_[i].t += dt) > (shard_[i].q ? 1.3f : .22f)) { shard_[i].t = 0; continue; } if (shard_[i].q) { v[1] -= 9.8f * dt; for (k = 0; k < 3; k++) shard_[i].p[k] += v[k] * dt; } }
}

/* bala ou golpe contra os carros: raio em coordenadas do carro contra os triangulos de verdade */
static float rayLots(const Malha *m, int a, int b, const float *o, const float *d, float best, float *n) { /* o, d em metros; devolve a distancia */
    int i, k; for (; a < b; a++) { const LoteC *l = &m->l[a]; const s16 *P = (const s16 *)(m->base + l->off); float e[3], t = 0, q = 0; for (k = 0; k < 3; k++) { e[k] = l->c[k] * (1 / 4096.0f) - o[k]; t += e[k] * d[k]; } for (k = 0; k < 3; k++) q += (e[k] - d[k] * t) * (e[k] - d[k] * t); if (q > l->r * l->r + .001f || t + l->r < 0 || t - l->r > best) continue;
        for (i = 0; i < l->n; i += 3, P += 12) { float A[3], B[3], C[3], N[3], H[3], S_[3], det, u, v, h; for (k = 0; k < 3; k++) { A[k] = P[k] * (1 / 4096.0f); B[k] = P[4 + k] * (1 / 4096.0f) - A[k]; C[k] = P[8 + k] * (1 / 4096.0f) - A[k]; S_[k] = o[k] - A[k]; }
            H[0] = d[1] * C[2] - d[2] * C[1]; H[1] = d[2] * C[0] - d[0] * C[2]; H[2] = d[0] * C[1] - d[1] * C[0]; det = B[0] * H[0] + B[1] * H[1] + B[2] * H[2]; if (fabsf(det) < 1e-7f) continue; det = 1 / det; u = (S_[0] * H[0] + S_[1] * H[1] + S_[2] * H[2]) * det; if (u < 0 || u > 1) continue;
            N[0] = S_[1] * B[2] - S_[2] * B[1]; N[1] = S_[2] * B[0] - S_[0] * B[2]; N[2] = S_[0] * B[1] - S_[1] * B[0]; v = (d[0] * N[0] + d[1] * N[1] + d[2] * N[2]) * det; if (v < 0 || u + v > 1) continue; h = (C[0] * N[0] + C[1] * N[1] + C[2] * N[2]) * det; if (h < 0 || h > best) continue;
            best = h; N[0] = B[1] * C[2] - B[2] * C[1]; N[1] = B[2] * C[0] - B[0] * C[2]; N[2] = B[0] * C[1] - B[1] * C[0]; det = 1 / (sqrtf(N[0] * N[0] + N[1] * N[1] + N[2] * N[2]) + 1e-9f); if (N[0] * d[0] + N[1] * d[1] + N[2] * d[2] > 0) det = -det; for (k = 0; k < 3; k++) n[k] = N[k] * det; } }
    return best;
}
static int shotCar(Carro *c, const float *o, const float *d, float max, float *t, float *n, float *q, int *win) { /* 0 nada, 1 lataria, 2 vidro, 4 farol, 5 lanterna */
    const Tipo *tp = &tipos[c->tipo]; float L[12], lo[3], ld[3], best = max, h, m[3]; int k, r = 0, a, b; carMatrix(c, L); toLocal(L, o, lo); for (k = 0; k < 3; k++) ld[k] = d[0] * L[k] + d[1] * L[4 + k] + d[2] * L[8 + k];
    for (k = 0; k < 4; k++) if (tp->m[CORPO].g[k + 1] > tp->m[CORPO].g[k]) { int part = k == 1 ? TRUNK : k == 2 ? DOOR_LR : DOOR_RR; if (k && (c->sem >> part & 1 || *partOpen(c, part) > .35f)) continue; h = rayLots(&tp->m[CORPO], tp->m[CORPO].g[k], tp->m[CORPO].g[k + 1], lo, ld, best, m); if (h < best) { best = h; r = 1; memcpy(n, m, 12); } }
    if (!(c->sem & 1) && c->porta < .35f && (h = rayLots(&tp->m[PORTA], 0, tp->m[PORTA].nl, lo, ld, best, m)) < best) { best = h; r = 1; memcpy(n, m, 12); }
    if (!(c->sem & 2) && c->porta2 < .35f && (h = rayLots(&tp->m[PORTA2], 0, tp->m[PORTA2].nl, lo, ld, best, m)) < best) { best = h; r = 1; memcpy(n, m, 12); }
    for (k = 0; k < NWIN; k++) if (!(c->vid >> k & 1) && winLots(c, k, &a, &b) && (h = rayLots(winMesh(c, k), a, b, lo, ld, best + .01f, m)) < best + .01f) { best = h; r = 2; *win = k; memcpy(n, m, 12); }
    for (k = FAROL; k <= LANTERNA; k++) if ((h = rayLots(&tp->m[k], 0, tp->m[k].nl, lo, ld, best + .02f, m)) < best + .02f) { best = h; r = k == FAROL ? 4 : 5; memcpy(n, m, 12); }
    for (k = 0; k < 4; k++) { const float *w = tp->roda[k], out = w[0] < 0 ? -.12f : .12f; float u = 1e9f, y, z; if (c->flat >> k & 1) continue; if (fabsf(ld[0]) > .15f) { u = (w[0] + out - lo[0]) / ld[0]; if (ld[0] * out > 0) continue; } else { float a_ = ld[1] * ld[1] + ld[2] * ld[2]; u = ((w[1] - lo[1]) * ld[1] + (w[2] - lo[2]) * ld[2]) / a_; if (fabsf(lo[0] + ld[0] * u - w[0]) > .14f) continue; u -= tp->raio * .9f; }
        y = lo[1] + ld[1] * u - w[1]; z = lo[2] + ld[2] * u - w[2]; if (u < 0 || u > best + .06f || y * y + z * z > tp->raio * tp->raio * 1.02f) continue; best = u; r = 6; *win = k; n[0] = out < 0 ? -1 : 1; n[1] = n[2] = 0; } /* r88: the tyres */
    if (r) { *t = best; for (k = 0; k < 3; k++) q[k] = lo[k] + ld[k] * best; } return r;
}
/* r87: so a distancia ate a lataria ou o vidro, sem estragar nada: a mira usa para saber o que esta debaixo do ponto */
float carsRay(const float *o, const float *d, float max, int skip) {
    int i, w; float t, n[3], q[3]; if (!posto || !nmal) return max; for (i = 0; i < NC; i++) { Carro *c = &car[i]; const Tipo *tp = &tipos[c->tipo]; float dx, dy, dz, a, r2, R = tp->hc + fabsf(tp->meio) + .4f; if (!c->vivo || i == skip || mc[c->tipo].est != 2) continue; dx = c->x - o[0]; dy = c->y + .7f - o[1]; dz = c->z - o[2]; a = dx * d[0] + dy * d[1] + dz * d[2]; r2 = dx * dx + dy * dy + dz * dz - a * a; if (r2 > R * R || a < -R || a > max + R) continue; if (shotCar(c, o, d, max, &t, n, q, &w)) max = t; } return max; }
/* r88: where the bullet went in: the engine (damage of the weapon over 1000 points, with the factor of handling.dat), the tank low at the back, or only the body */
int tyresBurst, shotPower = 25; static void tyreBurst(Carro *c, int k) { float L[12], w[3]; if (c->flat >> k & 1 || c->noBurst) return; c->flat |= 1 << k; tyresBurst++; c->cp.parado = 0; carMatrix(c, L); toWorld(L, tipos[c->tipo].roda[k], w); somEm("pneufura", 110, w[0], w[2]); { void fumacaPoe(float, float, float); fumacaPoe(w[0], w[1], w[2]); } }
static void shotRegion(Carro *c, const float *q, int power) { if (proof_[c - car] & 1) return; const Tipo *t = &tipos[c->tipo]; const float *f = ficha(c->tipo); float b = (q[1] - t->meio) / t->hc, m = (f && f[53] > 0 ? f[53] : 1) * power * .001f; int rear = c->tipo == T_COMET || c->tipo == T_INFERNUS, i = (int)(c - car);
    if (rear ? b < -.45f : b > .45f) c->dano += m * 1.5f; else if ((rear ? b > .3f && b < .7f : b < -.45f && b > -.9f) && q[2] < t->solo + .95f && fabsf(q[0]) > t->hl * .3f) { c->dano += m * .3f; if (c->tank < 1 && (c->tank += m * 3.2f) >= 1) { void fogoCarro(int); fogoCarro(i); } } else c->dano += m * .3f;
    if (c->dano > 1) c->dano = 1; }
int carTyre(int i, int w, int set) { int k, r = -1; const Tipo *t; if (i < 0 || i >= NC || !car[i].vivo) return 0; t = &tipos[car[i].tipo]; for (k = 0; k < 4; k++) if ((t->roda[k][0] * t->banco[0] > 0) == (w < 2) && (t->roda[k][1] < t->meio) == (w & 1)) r = k; if (r < 0) return 0; if (set == 1) tyreBurst(&car[i], r); else if (set == 2) car[i].flat &= ~(1 << r); return car[i].flat >> r & 1; } /* scripts: 0 left front, 1 left rear, 2 right front, 3 right rear */
void carTyresHold(int i, int on) { if (i >= 0 && i < NC) car[i].noBurst = on; } float carTank(int i) { return car[i].tank; } int carWheelAt(int i, int k, float *o) { float L[12]; carMatrix(&car[i], L); toWorld(L, tipos[car[i].tipo].roda[k], o); return car[i].flat; } /* bench */
/* o, d: raio no mundo (d unitario). skip: carro ignorado. heavy: escopeta ou taco. Vidro nao para a bala: ela segue. Devolve ate onde a bala foi (max se nada solido) */
int shotKind; float carsShot(const float *o, const float *d, float max, int skip, int heavy, int melee) {
    float p[3] = {o[0], o[1], o[2]}, gone = 0; int pass, k; shotKind = 0; if (!posto || !nmal) return max;
    for (pass = 0; pass < 4; pass++) { float bt = max - gone, bn[3] = {0}, bq[3] = {0}, t, n[3], q[3], L[12], w_[3]; int bc = -1, br = 0, bw = 0, i, w = 0; if (bt <= 0) break;
        for (i = 0; i < NC; i++) { Carro *c = &car[i]; const Tipo *tp = &tipos[c->tipo]; float dx, dy, dz, a, r2, R = tp->hc + fabsf(tp->meio) + .4f; if (!c->vivo || i == skip || mc[c->tipo].est != 2) continue; dx = c->x - p[0]; dy = c->y + .7f - p[1]; dz = c->z - p[2]; a = dx * d[0] + dy * d[1] + dz * d[2]; r2 = dx * dx + dy * dy + dz * dz - a * a; if (r2 > R * R || a < -R || a > bt + R) continue; if ((k = shotCar(c, p, d, bt, &t, n, q, &w))) { bt = t; bc = i; br = k; bw = w; memcpy(bn, n, 12); memcpy(bq, q, 12); } }
        if (bc < 0) break; { Carro *c = &car[bc]; carMatrix(c, L); toWorld(L, bq, w_); shotKind = shotKind == 2 && br == 1 ? 1 : br;
            if (br == 2) { windowHit(c, bw, bq, bn, melee ? 3 : heavy); if (melee && !(c->vid >> bw & 1)) return gone + bt; for (k = 0; k < 3; k++) p[k] += d[k] * (bt + .03f); gone += bt + .03f; if (melee) { shotKind = 2; return gone; } continue; }
            if (br == 6) { if (!melee && c->funda == 0) tyreBurst(c, bw); shotKind = 1; return gone + bt; }
            if (br >= 4) { int l = bq[0] < 0 ? 1 : 2; if (br == 5) l <<= 2; if (l & ~c->luz) { c->luz |= l; c->falha = .4f; somEm("vidro1", 70, w_[0], w_[2]); shardsAt(w_, (float[3]){-d[0], 0, -d[2]}, c->vx, c->vz, 4); } }
            else if (!melee) { markAdd(c, 0, 1, bq, bn, heavy ? .28f : .065f + (acaso() & 7) * .003f); shardsAt(w_, (float[3]){-d[0], 0, -d[2]}, c->vx, c->vz, 0); brilho(w_[0], w_[1], w_[2], .25f, 255, 210, 130, 110); }
            if (!melee && c->funda == 0) shotRegion(c, bq, shotPower); return gone + bt; } }
    return max;
}
int batCars(const float *p, float dx, float dz) { float o[3] = {p[0] - dx * .22f, p[1], p[2] - dz * .22f}, d[3] = {dx, 0, dz}; int i; float t = carsShot(o, d, .40f, dirigindo, 0, 1); if (!shotKind) return 0; if (shotKind != 2) { for (i = 0; i < NC; i++) { Carro *c = &car[i]; float a = p[0] - c->x, b = p[2] - c->z; if (c->vivo && a * a + b * b < (tipos[c->tipo].hc + .8f) * (tipos[c->tipo].hc + .8f) && fabsf(c->y - py) < 2) { amassa(c, 4.6f, p[0], p[2]); break; } } return 1; } (void)t; return 2; } /* taco: 1 lataria, 2 vidro */
/* tiro de alguem na rua contra o carro onde o jogador esta */
void carShotFrom(float x, float z) { Carro *c; u32 r = acaso(); float o[3], d[3], l; if (dirigindo < 0 || interior) return; c = &car[dirigindo]; o[0] = x; o[1] = c->y + 1.4f; o[2] = z; d[0] = c->x + ((r & 31) - 15.5f) * .07f - x; d[1] = ((r >> 5 & 31) - 13) * .025f; d[2] = c->z + ((r >> 10 & 31) - 15.5f) * .07f - z; l = 1 / (sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]) + .01f); d[0] *= l; d[1] *= l; d[2] *= l; carsShot(o, d, 60, -1, 0, 0); }
void carWindowOut(int i, int w) { if (i >= 0 && i < NC && car[i].vivo) windowBreak(&car[i], w); }
int carWindowAt(int i, int w, float *o) { int a, b, k; float lo[3], hi[3], m[3], L[12]; if (!winLots(&car[i], w, &a, &b)) return 0; lotsBox(winMesh(&car[i], w), a, b, lo, hi); for (k = 0; k < 3; k++) m[k] = (lo[k] + hi[k]) * .5f; carMatrix(&car[i], L); toWorld(L, m, o); return 1; } /* bancada */
void carDoorsTest(int i, int a) { car[i].aberta = car[i].aberta2 = car[i].aberta3 = car[i].aberta4 = a; car[i].porta = car[i].porta2 = car[i].porta3 = car[i].porta4 = a; car[i].mala = a && partExists(&car[i], TRUNK) ? .9f : 0; } /* bancada */
/* what the scripts ask about the doors, in the order of the game: left and right in front, left and right behind, bonnet, boot */
static int doorPart(int d) { return d == 0 ? DOOR_LF : d == 1 ? DOOR_RF : d == 2 ? DOOR_LR : d == 3 ? DOOR_RR : d == 5 ? TRUNK : -1; } float carDoor(int i, int d) { int k = doorPart(d); return i >= 0 && i < NC && k >= 0 ? car[i].sem >> k & 1 ? 1 : *partOpen(&car[i], k) : 0; } void carTrunk(int i, int on) { if (i < 0 || i >= NC || !partExists(&car[i], TRUNK)) return; if (on) { car[i].solta |= 1 << TRUNK; car[i].pv[TRUNK] += 2.5f; } }
void carDoorBreak(int i, int d) { int k = doorPart(d); if (i >= 0 && i < NC && car[i].vivo && k >= 0) partDrop(&car[i], k, 2); } int carSize(int t, float *h) { if (t < 0 || t >= nmal || tipos[t].hc <= 0) return 0; h[0] = tipos[t].hc; h[1] = tipos[t].hl; h[2] = 1; return 1; }
int carGlassState(int i) { return car[i].vid | car[i].solta << 8 | car[i].sem << 16; } /* bancada */

static void groupDraw(Carro *c, int k, int a, int b, int verso, const float *R, const float *T) { if (b <= a) return; lotA = a; lotB = b; peca(c, k, verso, R, T); lotB = 0; }
static void bodyDraw(Carro *c) { /* carroceria com as pecas moveis: tudo fechado sai de uma vez */
    const Malha *m = &tipos[c->tipo].m[CORPO]; static const u8 PART[4] = {0, TRUNK, DOOR_LR, DOOR_RR}; float R[9], T[3]; int k; if (c->mala < .02f && c->porta3 < .02f && c->porta4 < .02f && !(c->sem & 28)) { peca(c, CORPO, -2, 0, 0); return; }
    groupDraw(c, CORPO, 0, m->g[1], -2, 0, 0); for (k = 1; k < 4; k++) { float o = *partOpen(c, PART[k]); if (c->sem >> PART[k] & 1) continue; if (o < .02f) groupDraw(c, CORPO, m->g[k], m->g[k + 1], -2, 0, 0); else { partPose(c, PART[k], o, R, T); groupDraw(c, CORPO, m->g[k], m->g[k + 1], -3, R, T); } }
}
static void glassDraw(Carro *c) { const Malha *m = &tipos[c->tipo].m[VIDRO]; static const s8 PART[4] = {-1, TRUNK, DOOR_LR, DOOR_RR}; float R[9], T[3]; int k; if (!(c->vid & 15) && c->mala < .02f && c->porta3 < .02f && c->porta4 < .02f && !(c->sem & 28)) { peca(c, VIDRO, -2, 0, 0); return; }
    groupDraw(c, VIDRO, 0, m->g[1], -2, 0, 0); for (k = 0; k < 4; k++) { int q = PART[k]; if (q == TRUNK && !((int)tipos[c->tipo].hinge[9] & 8)) q = -1; if (c->vid >> k & 1 || (q >= 0 && c->sem >> q & 1)) continue; if (q < 0 || *partOpen(c, q) < .02f) groupDraw(c, VIDRO, m->g[k + 1], m->g[k + 2], -2, 0, 0); else { partPose(c, q, *partOpen(c, q), R, T); groupDraw(c, VIDRO, m->g[k + 1], m->g[k + 2], -3, R, T); } } }
void decalQuad(int tex, float u0, float v0, float du, const float *c, const float *u, const float *v, u32 rgba); void decalQuad2(int tex, float u0, float v0, float du, float dv, const float *c, const float *u, const float *v, u32 rgba);
void shardsDraw(void) { int i;
    for (i = 0; i < NSHARD; i++) if (shard_[i].t > 0) { float t = shard_[i].t, k = shard_[i].q ? 1 - t / 1.3f : 1 - t / .22f; quadroFogo(5, shard_[i].q, shard_[i].p[0], shard_[i].p[1], shard_[i].p[2], shard_[i].size * (shard_[i].q ? 1 : 1 + t * 3), (u32)(128 * k) << 24 | (noite && !luzDia ? 0x404444u : 0x808080u), 0); }
}
static void partsDraw(void) { /* pecas caidas, trincas, furos e cacos: depois de todos os carros */
    int i, j; float a[3], b[3], e[3], L[12]; for (i = 0; i < NDEBRIS; i++) if (debris_[i].t > 0 && mc[debris_[i].c.tipo].est == 2) { Carro *c = &debris_[i].c; const Malha *m = &tipos[c->tipo].m[CORPO]; int k = debris_[i].part, g = k == TRUNK ? 1 : k; float W = M[2][0] * debris_[i].L[3] + M[2][1] * debris_[i].L[7] + M[2][2] * debris_[i].L[11] + M[2][3]; if (W < -3 || W > 60) continue; cercaCam = W < 6; luzFator = 1 - c->dano * .45f; temAm = 0; queimado_ = 0; fixedL = debris_[i].L; if (k < DOOR_LR) peca(c, k == DOOR_LF ? PORTA : PORTA2, -3, 0, 0); else groupDraw(c, CORPO, m->g[g], m->g[g + 1], -3, 0, 0); fixedL = 0; luzFator = 1; }
    for (i = 0; i < NMARK; i++) { Carro *c; float R[9], T[3], dx, dz, *mc_ = mark_[i].c; int part = -1; if (mark_[i].car < 0) continue; c = &car[mark_[i].car]; if (!c->vivo || !c->marcas) { mark_[i].car = -1; continue; } dx = c->x - cx; dz = c->z - cz; if (dx * dx + dz * dz > 26 * 26 || carroQueima(mark_[i].car)) continue; if (!mark_[i].metal) { if (mark_[i].win == WIN_LR) part = DOOR_LR; else if (mark_[i].win == WIN_RR) part = DOOR_RR; else if (mark_[i].win == WIN_REAR && (int)tipos[c->tipo].hinge[9] & 8) part = TRUNK; }
        (void)R; (void)T; if (part >= 0 && *partOpen(c, part) > .05f) continue; { /* r87: a marca acompanha a lata amassada (a mesma conta da VU) */ static float mq_[3]; int k_; float t0 = 0, t1 = 0, dz_ = 0, f_ = (mc_[2] - tipos[c->tipo].solo - .6f) / .2f; if (f_ < 0) f_ = 0; if (f_ > 1) f_ = 1; for (k_ = 0; k_ < c->namassa; k_++) { float ex = mc_[0] - c->am[k_][0], ey = mc_[1] - c->am[k_][1], q = 1 - (ex * ex + ey * ey) / 1.44f, l_; if (q <= 0) continue; l_ = sqrtf(c->am[k_][0] * c->am[k_][0] + c->am[k_][1] * c->am[k_][1]) + .01f; q *= q * c->am[k_][2] / l_; t0 += c->am[k_][0] * q; t1 += c->am[k_][1] * q; dz_ += .22f * l_ * q; } mq_[0] = mc_[0] - t0; mq_[1] = mc_[1] - t1; mq_[2] = mc_[2] - dz_ * f_; mc_ = mq_; }
        carMatrix(c, L); for (j = 0; j < 3; j++) { a[j] = L[j * 4] * mc_[0] + L[j * 4 + 1] * mc_[1] + L[j * 4 + 2] * mc_[2] + L[j * 4 + 3]; b[j] = L[j * 4] * mark_[i].u[0] + L[j * 4 + 1] * mark_[i].u[1] + L[j * 4 + 2] * mark_[i].u[2]; e[j] = L[j * 4] * mark_[i].v[0] + L[j * 4 + 1] * mark_[i].v[1] + L[j * 4 + 2] * mark_[i].v[2]; }
        { int k = mark_[i].metal, q = mark_[i].quad, esc = noite && !luzDia; u32 cor = k == MK_GLASS || k == MK_SHOTGUN ? esc ? 0x80404444u : 0x80808080u : k == MK_BULLET ? esc ? 0x80282828u : 0x80505050u : esc ? 0x70404040u : 0x78909090u;
          if (k == MK_SHOTGUN) decalQuad(4, 0, 0, 1, a, b, e, cor); else if (k == MK_SCRAPE) decalQuad2(9, 0, q * .25f, 1, .25f, a, b, e, cor); else decalQuad(k == MK_GLASS ? 8 : 10, (q & 1) * .5f + .004f, (q >> 1) * .5f + .004f, .492f, a, b, e, cor); } }
    shardsDraw();
}

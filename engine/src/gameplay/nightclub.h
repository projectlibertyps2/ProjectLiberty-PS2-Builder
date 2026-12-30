/* r87: the people of Maisonette 9 and Bahama Mamas (tools/nightclubs.py): places, bodies and movements of the club scripts of the game. Included by interiors.c.
   Everything of a house is read when Niko enters it and freed when he leaves. Everybody exists all the time (walks, gets scared, can be hit); only the nearest ones in front of the camera are posed and drawn */
#define CB 10 /* bodies of one house */
#define CPOSE 18 /* drawn at once */
#define CLUB_WOMAN(b) ((b) < 4 || (b) == 8 || (b) == 9)
typedef struct { float x, y, z, r; u8 body, kind, seat, pad; /* pad: stays where the script puts him, off the walkable floor */ char clip[8]; } ClubPed; typedef struct { float x, y, z, r; } ClubPoint;
typedef struct { ClubPed *d; float x, y, z, r, t, w, tx, tz; s8 body, slot, clip, act; float dist; } ClubLive;
static u8 *clubData; static int clubN, clubNp, clubIds = -1; static ClubPoint *clubP; static ClubLive *clubL; static Pose *clubPose; static s16 clubWho[CPOSE];
static struct { Modelo m, far_; u8 file; int st; u8 *b; u32 pos, len; volatile int pv; } clubB[CB]; static int clubNb; static char clubAnim[2][16]; int clubDrawn, clubLost; /* bench */
int texBlocos(int); void animPrepara(const char *), animLarga(const char *); u32 arqTamanho(const char *); extern int modeloIdFixo; int mapaAbre(u32);
static float clubRnd(void) { static u32 s = 77; s = s * 1103515245u + 12345u; return (s >> 16 & 1023) / 1023.f; }
static void clubClose(void) {
    int i, k; if (!clubData) return;
    for (i = 0; i < clubNb; i++) { if (clubB[i].st == 1 && clubB[i].b) { while (clubB[i].pos && !clubB[i].pv) espera(), ioAnda(); free(clubB[i].b); } if (clubB[i].st == 2) { for (k = 0; k < (int)clubB[i].m.ntx; k++) texSolta(clubIds + i * 6 + k); modeloSolta(&clubB[i].m); modeloSolta(&clubB[i].far_); } }
    memset(clubB, 0, sizeof clubB); free(clubPose); free(clubL); free(clubData); clubPose = 0; clubL = 0; clubData = 0; clubN = clubNp = clubNb = 0; animLarga(clubAnim[0]); animLarga(clubAnim[1]);
}
static void clubOpen(void) {
    char a[16]; int i, k; clubClose(); if (dentro != 30 && dentro != 31) return; sprintf(a, "CLUB%d.DAT", dentro); if (!(clubData = leTudo(a)) || memcmp(clubData, "CLUB", 4)) { free(clubData); clubData = 0; return; }
    clubN = ((u32 *)clubData)[1]; clubNp = ((u32 *)clubData)[2]; if (clubN > NRE - 16) clubN = NRE - 16; clubP = (ClubPoint *)(clubData + 12 + ((u32 *)clubData)[1] * sizeof(ClubPed));
    for (i = 0; i < 2; i++) { sprintf(clubAnim[i], "CLUB%d%c.DAT", dentro, "MF"[i]); animPrepara(clubAnim[i]); } clubL = calloc(clubN, sizeof *clubL); clubPose = memalign(16, CPOSE * sizeof *clubPose); if (!clubL || !clubPose) { clubN = clubNp = 0; return; }
    memset(clubPose, 0, CPOSE * sizeof *clubPose); for (i = 0; i < CPOSE; i++) clubWho[i] = -1; clubLost = 0;
    if (clubIds < 0) { clubIds = texNovo(); for (i = 1; i < CB * 6; i++) texNovo(); }
    for (i = 0; i < clubN; i++) { ClubPed *d = (ClubPed *)(clubData + 12) + i; ClubLive *l = &clubL[i]; int h = navEm(d->x, d->y), q, busy = 0; l->d = d; l->slot = -1; l->x = d->x; l->z = -d->y; l->y = d->z; l->r = d->r; l->t = i * 1.37f; l->clip = -1;
        for (k = 1; k < 9 && (h == -32767 || fabsf(h * .01f - d->z) > 1.3f); k++) h = navEm(d->x + sinf(k * PI / 4) * .7f, d->y + cosf(k * PI / 4) * .7f); /* a sofa has no floor to walk on, but there is floor beside it */
        for (q = 0; q < nlug; q++) busy |= lug[q].tipo == 2 && (lug[q].x - d->x) * (lug[q].x - d->x) + (lug[q].y - d->y) * (lug[q].y - d->y) < 2.5f * 2.5f && d->kind == 5;
        if (!d->pad && (h == -32767 || fabsf(h * .01f - d->z) > 1.3f || busy)) { l->d = 0; clubLost++; continue; } if (!d->seat && !d->pad && fabsf(h * .01f - d->z) > .02f) l->y = fabsf(h * .01f - d->z) < .5f || d->kind == 8 || d->kind == 4 ? h * .01f : d->z;
        for (k = 0; k < clubNb && clubB[k].file != d->body; k++); if (k == clubNb) { if (k == CB) { l->d = 0; continue; } clubB[clubNb++].file = d->body; } l->body = k; }
}
static void clubLoad(void) { /* one body at a time, in pieces */
    int i; char a[16]; for (i = 0; i < clubNb && clubB[i].st >= 2; i++); if (i >= clubNb) return; sprintf(a, "CLUBP%d.DAT", clubB[i].file);
    if (!clubB[i].st) { clubB[i].len = arqTamanho(a); if (!clubB[i].len || !(clubB[i].b = memalign(64, (clubB[i].len + 2111) & ~63))) { clubB[i].st = 3; return; } clubB[i].st = 1; clubB[i].pos = clubB[i].pv = 0; }
    if (clubB[i].pos && !clubB[i].pv) return; if (clubB[i].pv == 1) return; if (clubB[i].pos && clubB[i].pv != 2) { free(clubB[i].b); clubB[i].b = 0; clubB[i].st = 3; return; }
    if (clubB[i].pos < clubB[i].len) { u32 n = clubB[i].len - clubB[i].pos; if (n > 32768) n = 32768; if (pedePedaco(a, clubB[i].pos, n, clubB[i].b + clubB[i].pos, &clubB[i].pv)) clubB[i].pos += n; return; }
    { int era = modeloIdFixo, r; extern int modeloSemTex; u8 *b = clubB[i].b, *f = 0; u32 at, n; memcpy(&at, b + clubB[i].len - 4, 4); n = clubB[i].len - 4 - at; if (n < 200000 && (f = memalign(64, n))) memcpy(f, b + at, n); modeloIdFixo = clubIds + i * 6; r = modeloLeMem(&clubB[i].m, clubB[i].b, clubAnim[CLUB_WOMAN(clubB[i].file)]); if (f && r) { modeloSemTex = 1; if (!modeloLeMem(&clubB[i].far_, f, clubAnim[CLUB_WOMAN(clubB[i].file)])) memset(&clubB[i].far_, 0, sizeof(Modelo)); modeloSemTex = 0; clubB[i].far_.semVerso = 1; } else free(f); modeloIdFixo = era; clubB[i].b = 0; clubB[i].st = r && clubB[i].m.ncl ? 2 : 3; if (clubB[i].st == 2) clubB[i].m.semVerso = 1; }
}
static int clubFree(float x0, float z0, float x1, float z1, float y) { float dx = x1 - x0, dz = z1 - z0; int k, n = 1 + (int)(sqrtf(dx * dx + dz * dz) / .3f); for (k = 1; k <= n; k++) { int h = navEm(x0 + dx * k / n, -(z0 + dz * k / n)); if (h == -32767 || fabsf(h * .01f - y) > .7f || !navCabe(x0 + dx * k / n, -(z0 + dz * k / n), h * .01f)) return 0; y = h * .01f; } return 1; }
static int clubClip(ClubLive *l, const Modelo *m) { /* what this one does now */
    static const char *G_[4] = {"guard0", "guard1", "idle", "guard2"}; ClubPed *d = l->d; int c;
    if (d->clip[0]) c = modeloClipe(m, d->clip); else if (d->kind == 4) c = modeloClipe(m, l->act ? "walk" : "idle"); else if (d->kind == 8) c = modeloClipe(m, G_[l->act & 3]); else if (d->kind == 5) c = modeloClipe(m, l->act & 1 ? "glass" : "wipe"); else c = modeloClipe(m, "idle");
    return c < 0 ? modeloClipe(m, "idle") : c;
}
static void clubWalk(ClubLive *l, float dt) { /* goes from one patrol point of the script to another it can reach in a straight line; between them, a few steps in a free direction */
    int k; if (l->act) { float ax = l->tx - l->x, az = l->tz - l->z, e = sqrtf(ax * ax + az * az), g = atan2f(ax, az) - l->r, v = 1.15f * dt, nx, nz; int h; g = atan2f(sinf(g), cosf(g)); l->r += g * (1 - expf(-6 * dt)); if (e < .25f) { l->act = 0; l->w = 3 + clubRnd() * 7; return; }
        nx = l->x + ax / e * v; nz = l->z + az / e * v; if ((nx - px) * (nx - px) + (nz - pz) * (nz - pz) < .7f * .7f && fabsf(l->y - py) < 1.5f) { l->act = 0; l->w = 1.5f; return; } h = navEm(nx, -nz); if (h == -32767 || fabsf(h * .01f - l->y) > .7f) { l->act = 0; l->w = 1; return; } l->x = nx; l->z = nz; l->y += (h * .01f - l->y) * (1 - expf(-12 * dt)); return; }
    if ((l->w -= dt) > 0) return; l->w = .4f;
    for (k = 0; k < 3; k++) { float x, z; if (clubNp && k < 2) { ClubPoint *p = &clubP[(int)(clubRnd() * (clubNp - .01f))]; x = p->x; z = -p->y; } else { float a = clubRnd() * 6.283f, d = 1.5f + clubRnd() * 3; x = l->x + sinf(a) * d; z = l->z + cosf(a) * d; } if ((x - l->x) * (x - l->x) + (z - l->z) * (z - l->z) < 1 || !clubFree(l->x, l->z, x, z, l->y)) continue; l->tx = x; l->tz = z; l->act = 1; break; }
}
static void clubDraw(void) {
    int i, k, n = 0; s16 pick[CPOSE]; float dt = pausado ? 0 : dtQuadro, wide = sqrtf(M[0][0] * M[0][0] + M[0][1] * M[0][1] + M[0][2] * M[0][2]); if (!clubN) return; clubLoad(); clubDrawn = 0;
    for (i = 0; i < clubN; i++) { ClubLive *l = &clubL[i]; float w, dx, dz, X; if (!l->d || clubB[l->body].st != 2) continue; l->t += dt; l->dist = 1e9f;
        RE[16 + i].x = l->x; RE[16 + i].y = l->y; RE[16 + i].z = l->z; RE[16 + i].r = l->r; if (!RE[16 + i].est) { if (l->d->kind == 4) clubWalk(l, dt); else if (l->d->kind == 8 || l->d->kind == 5) { if (l->t > 9 + (i & 3) * 2) { l->t = 0; l->act++; } } }
        dx = l->x - px; dz = l->z - pz; if (!l->d->seat && dx * dx + dz * dz < .5f * .5f && fabsf(l->y - py) < 1.2f && RE[16 + i].est != R_CAIDO && dirigindo < 0) { float e = sqrtf(dx * dx + dz * dz) + .001f, nx = l->x - dx / e * .5f, nz = l->z - dz / e * .5f; if (navCabe(nx, -nz, py)) { px = nx; pz = nz; } } /* Niko does not walk through them */
        w = M[2][0] * l->x + M[2][1] * (l->y + 1) + M[2][2] * l->z + M[2][3]; if (w < -.6f || w > 26 || (w < 3 && SALA_SHOW && showParte() >= 0)) continue; X = M[0][0] * l->x + M[0][1] * (l->y + 1) + M[0][2] * l->z + M[0][3]; if (fabsf(X) > w * 330 + 1.2f * wide) continue;
        l->dist = w + (l->slot >= 0 ? -.6f : 0); for (k = n < CPOSE ? n++ : CPOSE; k > 0 && clubL[pick[k - 1]].dist > l->dist; k--) if (k < CPOSE) pick[k] = pick[k - 1]; if (k < CPOSE) pick[k] = i; }
    for (k = 0; k < CPOSE; k++) if (clubWho[k] >= 0) { for (i = 0; i < n && pick[i] != clubWho[k]; i++); if (i == n) { clubL[clubWho[k]].slot = -1; clubWho[k] = -1; } }
    for (i = 0; i < n; i++) { ClubLive *l = &clubL[pick[i]]; Modelo *m = &clubB[l->body].m; Pose *s; int new_ = 0, re, c, far_ = i > 9 ? 3 : i > 3 ? 2 : 1;
        if (l->slot < 0) { for (k = 0; k < CPOSE && clubWho[k] >= 0; k++); if (k == CPOSE) continue; clubWho[k] = pick[i]; l->slot = k; s = &clubPose[k]; s->sobre = -1; s->mistura = 1; s->clipe = -1; s->olha = s->inclina = s->torce = 0; s->temPose = 0; poseLimpa(s); new_ = 1; } s = &clubPose[(int)l->slot];
        re = RE[16 + pick[i]].est; if (l->d->seat || !reagePose(16 + pick[i], m, s, l->x, l->y, l->z, l->r, 0)) { if (l->d->seat) reagePose(16 + pick[i], m, s, l->x, l->y, l->z, l->r, 1); else s->sobre = -1; c = clubClip(l, m); if (s->clipe != c && !new_ && !s->tMist) s->tMist = .25f; poseToca(s, c, re ? 0 : dt, 1, m); if (new_ && c >= 0) { s->tempo = fmodf(l->t, m->cl[c].dur); s->mistura = 1; } if (!re && (l->d->kind == 5 || l->d->kind == 8)) olhaJogador(s, l->x, l->z, l->r); }
        RE[16 + pick[i]].visto = quadroN ? quadroN : 1; if (new_ || !s->temPose || far_ == 1 || (quadroN + l->slot) % far_ == 0) { modeloPose(m, s); s->temPose = 1; } modeloDesenha(clubB[l->body].far_.nv && l->dist > 4.5f && i > 2 ? &clubB[l->body].far_ : m, s, l->x, l->y, l->z, l->r); clubDrawn++; }
}
int clubCount(int *pending) { int i; for (*pending = i = 0; i < clubNb; i++) *pending += clubB[i].st < 2; return clubN; }
void clubPerson(int i, float *p, int *k) { ClubLive *l = &clubL[i]; k[0] = l->d ? l->d->kind : -1; k[1] = l->d ? l->d->body : -1; p[0] = l->x; p[1] = l->y; p[2] = l->z; p[3] = l->r; }

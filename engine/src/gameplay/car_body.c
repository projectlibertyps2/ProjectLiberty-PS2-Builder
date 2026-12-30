/* r84: corpo rigido com quatro molas. Cada roda sente o proprio chao, a propria carga e o proprio pneu; as forcas entram onde a roda toca, entao a carroceria mergulha, inclina,
   levanta roda, salta, gira e capota pela conta, sem animacao. O que e do pneu segue physics.c (r83): curva com pico, circulo de atrito, freio dividido. Sem mapa aqui dentro: quem chama entrega a altura do chao */
#include "engine.h"
#include "car_body.h"
#define PICO 1.654f
#define G_ 9.81f
static float pneu(float x, float cai) { float a = fabsf(x), g; if (a < PICO) { g = 1 - a / PICO; g = 1 - g * g; } else { g = 1 - (a - PICO) * .06f; if (g < cai) g = cai; } return x < 0 ? -g : g; }
float corpoEstercoMax(const Chassi *q, float u) { float g = q->L * q->mu * G_ / (u * u + 1) + PICO / q->Bf * 1.45f; return g > q->ester ? q->ester : g; }
int corpoTombado(const Corpo *c) { return c->R[5] < 0; }
/* R por linhas do mundo: R[linha * 3 + eixo] */
#define EIXO_(o, k) {o[k], o[3 + (k)], o[6 + (k)]}
static inline float pt(const float *a, const float *b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
static inline void vet(float *o, const float *a, const float *b) { float x = a[1] * b[2] - a[2] * b[1], y = a[2] * b[0] - a[0] * b[2], z = a[0] * b[1] - a[1] * b[0]; o[0] = x; o[1] = y; o[2] = z; }
static void arruma(float *R) { float b[3] = EIXO_(R, 1), e[3] = EIXO_(R, 2), a[3], l; int k; l = 1 / sqrtf(pt(b, b) + 1e-12f); for (k = 0; k < 3; k++) b[k] *= l; l = pt(b, e); for (k = 0; k < 3; k++) e[k] -= b[k] * l; l = 1 / sqrtf(pt(e, e) + 1e-12f); for (k = 0; k < 3; k++) e[k] *= l; vet(a, b, e); for (k = 0; k < 3; k++) { R[k * 3] = a[k]; R[k * 3 + 1] = b[k]; R[k * 3 + 2] = e[k]; } }
void corpoPoe(Corpo *c, const Chassi *q, float x, float y, float z, float r, float arf) { float s = sinf(r), co = cosf(r), sa = sinf(arf), ca = cosf(arf); int k; memset(c, 0, sizeof *c); { float R[9] = {-co, s * ca, -s * sa, 0, sa, ca, s, co * ca, -co * sa}; memcpy(c->R, R, sizeof R); } c->p[0] = x + s * q->cb; c->p[1] = y + q->h + sa * q->cb; c->p[2] = z + co * q->cb; for (k = 0; k < 4; k++) c->g[k] = y; for (k = 0; k < 8; k++) c->gc[k] = -1e9f; }
void corpoGira(Corpo *c, float d) { float s = sinf(d), co = cosf(d); int k; for (k = 0; k < 3; k++) { float x = c->R[k], z = c->R[6 + k]; c->R[k] = x * co + z * s; c->R[6 + k] = z * co - x * s; } }
/* giro que um momento (mundo) da: passa para os eixos do carro, divide pela inercia de cada um e volta */
static void giroDe(const Chassi *q, const Corpo *c, const float *M, float *o) { const float *R = c->R; float a = (R[0] * M[0] + R[3] * M[1] + R[6] * M[2]) / q->ip, b = (R[1] * M[0] + R[4] * M[1] + R[7] * M[2]) / q->ir, e = (R[2] * M[0] + R[5] * M[1] + R[8] * M[2]) / q->ig; int k; for (k = 0; k < 3; k++) o[k] = R[k * 3] * a + R[k * 3 + 1] * b + R[k * 3 + 2] * e; }
void corpoImpulso(const Chassi *q, Corpo *c, const float *onde, const float *J) { float r[3], M[3], d[3]; int k; for (k = 0; k < 3; k++) { r[k] = onde[k] - c->p[k]; c->v[k] += J[k]; } vet(M, r, J); giroDe(q, c, M, d); for (k = 0; k < 3; k++) c->w[k] += d[k]; c->parado = 0; }
/* lataria no chao: batida com atrito no ponto que encostou */
static void lataria(const Chassi *q, Corpo *c, const float *r, float funda) {
    float v[3], vn, t[3], l, J[3], M[3], d[3], K, j, jt; const float n[3] = {0, 1, 0}; int k; vet(v, c->w, r); for (k = 0; k < 3; k++) v[k] += c->v[k]; vn = v[1]; c->bate++; { float f = funda * .25f; c->p[1] += f > .04f ? .04f : f; } if (vn >= 0) return;
    vet(M, r, n); giroDe(q, c, M, d); vet(t, d, r); K = 1 + t[1]; j = -(vn < -2 ? 1.18f : 1.0f) * vn / K; if (-vn > c->forte) { c->forte = -vn; c->fx = c->p[0] + r[0]; c->fz = c->p[2] + r[2]; }
    t[0] = v[0]; t[1] = 0; t[2] = v[2]; l = sqrtf(t[0] * t[0] + t[2] * t[2]); jt = l > 1e-4f ? .42f * j : 0; if (jt > l * .5f) jt = l * .5f; J[0] = l > 1e-4f ? -t[0] / l * jt : 0; J[1] = j; J[2] = l > 1e-4f ? -t[2] / l * jt : 0;
    vet(M, r, J); giroDe(q, c, M, d); for (k = 0; k < 3; k++) { c->v[k] += J[k]; c->w[k] += d[k]; } }
float corpoPassoMax = .0072f; /* cars.c afrouxa quando ha varios soltos no mesmo quadro */
void corpoPasso(const Chassi *q, Corpo *c, const Pedais *d, float dt) {
    int n = (int)(dt / corpoPassoMax) + 1, k, r, i; float h, sd = sinf(d->ester), cd = cosf(d->ester), nn[3]; if (n > 12) n = 12; h = dt / n; c->bate = 0; c->forte = 0;
    { float l = 1 / sqrtf(1 + c->gs[0] * c->gs[0] + c->gs[1] * c->gs[1]); nn[0] = -c->gs[0] * l; nn[1] = l; nn[2] = -c->gs[1] * l; }
    float x0[4], z0[4]; for (r = 0; r < 4; r++) { float a = q->ra[r], b = q->rb[r] - q->cb; x0[r] = c->p[0] + c->R[0] * a + c->R[1] * b - c->R[2] * q->h; z0[r] = c->p[2] + c->R[6] * a + c->R[7] * b - c->R[8] * q->h; }
    for (k = 0; k < n; k++) {
        const float *R = c->R; float F[3] = {0, -G_, 0}, T[3] = {0, 0, 0}, f[3] = EIXO_(R, 1), S[3] = {-R[0], -R[3], -R[6]}, up = R[5], l, u, v, au, sg, sol = 0, fre = 0, Fx = 0, Fy = 0; int no = 0;
        l = pt(f, nn); for (i = 0; i < 3; i++) f[i] -= nn[i] * l; l = 1 / sqrtf(pt(f, f) + 1e-6f); for (i = 0; i < 3; i++) f[i] *= l; l = pt(S, nn); { float m = pt(S, f); for (i = 0; i < 3; i++) S[i] -= nn[i] * l + f[i] * m; } l = 1 / sqrtf(pt(S, S) + 1e-6f); for (i = 0; i < 3; i++) S[i] *= l;
        u = pt(c->v, f); v = pt(c->v, S); au = fabsf(u); sg = u < 0 ? -1 : 1;
        if (up > .35f) for (r = 0; r < 4; r++) {
            const int fr = q->rb[r] > q->cb; float a = q->ra[r], b = q->rb[r] - q->cb, rr[3], pv[3], g, e, vc, N, mu, m, fx, fy, wf[3], ws[3], vl, vs, x, den;
            for (i = 0; i < 3; i++) rr[i] = R[i * 3] * a + R[i * 3 + 1] * b - R[i * 3 + 2] * q->h; vet(pv, c->w, rr); for (i = 0; i < 3; i++) pv[i] += c->v[i];
            g = c->g[r]; if (g < -1e8f) { c->comp[r] = -q->desce; continue; } g += c->gs[0] * (c->p[0] + rr[0] - x0[r]) + c->gs[1] * (c->p[2] + rr[2] - z0[r]); e = g - (c->p[1] + rr[1]) - (c->flat >> r & 1 ? .07f : 0); /* r88: on the rim the corner sits lower */
            { const float s0 = G_ / q->k; /* parada, a mola ja segura o peso: compressao 0 e o carro como a malha foi desenhada */ if (e < -s0 || e < -q->desce) { c->comp[r] = -(s0 < q->desce ? s0 : q->desce); continue; } if (e > .6f) continue; c->comp[r] = e > q->sobe ? q->sobe : e;
              vc = -pt(pv, nn); N = q->k * .25f * (e + s0) + (vc > 0 ? q->cC : q->cV) * .25f * vc; if (e > q->sobe) N += q->k * 2.2f * (e - q->sobe) + (vc > 0 ? q->cC * .8f * vc : 0); } /* fim de curso: o batente e bem mais duro */
            if (N <= 0) continue; if (N > 40) N = 40; no++;
            if (fr) for (i = 0; i < 3; i++) { wf[i] = f[i] * cd + S[i] * sd; ws[i] = S[i] * cd - f[i] * sd; } else { memcpy(wf, f, 12); memcpy(ws, S, 12); }
            vl = pt(pv, wf); vs = pt(pv, ws); mu = q->mu * (fr ? q->gf : q->gr) * (N > 4.6f ? 1 - (N - 4.6f) * .022f : 1); if (mu < q->mu * .55f) mu = q->mu * .55f; m = mu * N * (c->flat >> r & 1 ? .58f : 1); /* pneu carregado demais segura um pouco menos por quilo */
            if (c->trava > 0 && fabsf(vs) > 2.5f) m *= 2.2f; /* roda de lado contra a guia: ela segura, e e assim que um carro capota */
            fx = d->motor * (fr ? q->trac : 1 - q->trac) * .5f; if (fx > .94f * m) fx = .94f * m; if (fx < -.94f * m) fx = -.94f * m;
            { float bf = d->freio * (fr ? q->freioF : 1 - q->freioF) * .5f, mx = fabsf(vl) * .22f / h; if (d->mao && !fr) bf = m * .72f; if (bf > .95f * m) bf = .95f * m; if (bf > mx) bf = mx; if (c->flat >> r & 1) { bf += N * .11f; if (bf > mx) bf = mx; } fx -= vl < 0 ? -bf : bf; }
            x = m * m - fx * fx * .85f; x = x > 0 ? sqrtf(x) : 0; if (d->mao && !fr && x > m * .20f) x = m * .20f; den = fabsf(vl) > 3 ? fabsf(vl) : 3; { float al = atan2f(vs, den) * (fr ? q->Bf : q->Br), g_; g_ = pneu(al, q->cai); fy = -x * g_; { float mx = fabsf(vs) * .30f / h; if (fy > mx) fy = mx; if (fy < -mx) fy = -mx; } if (fr) { if (fabsf(al) - PICO > fre) fre = fabsf(al) - PICO; } else if (fabsf(al) - PICO > sol) sol = fabsf(al) - PICO; }
            { float P[3], M[3]; for (i = 0; i < 3; i++) P[i] = nn[i] * N + wf[i] * fx + ws[i] * fy; Fx += fx * cd - (fr ? fy * sd : 0); Fy += fy; vet(M, rr, P); for (i = 0; i < 3; i++) { F[i] += P[i]; T[i] += M[i]; } } }
        c->toque = no; c->solta = sol; c->frente = fre; { float a_ = h * 10; c->ax += (Fx - c->ax) * a_; c->ay += (Fy - c->ay) * a_; }
        { float s = sqrtf(pt(c->v, c->v)), ar = q->arr * s; for (i = 0; i < 3; i++) F[i] -= c->v[i] * ar; if (no) for (i = 0; i < 3; i++) F[i] -= f[i] * u * q->rola; }
        { float W[3], A[3], g1; giroDe(q, c, T, A); for (i = 0; i < 3; i++) c->w[i] += A[i] * h; /* o mesmo motorista que corrige da r83: passou do angulo permitido, um momento puxa o nariz de volta */
          if (no >= 2 && up > .7f) { float b = v / (au + 1.5f), ex = b > d->livre ? b - d->livre : b < -d->livre ? b + d->livre : 0, wy = c->w[1]; if (ex != 0 && au > 3) { if (ex > .5f) ex = .5f; if (ex < -.5f) ex = -.5f; wy += (sg * ex * 42 - wy * 3.0f) * h; } wy -= wy * .35f * h; c->w[1] = wy; }
          if (d->rola != 0) { W[0] = R[1]; W[1] = R[4]; W[2] = R[7]; for (i = 0; i < 3; i++) c->w[i] += W[i] * d->rola * h; }
          g1 = 1 - (no ? .25f : .12f) * h; for (i = 0; i < 3; i++) c->w[i] *= g1; l = pt(c->w, c->w); if (l > 100) { l = 10 / sqrtf(l); for (i = 0; i < 3; i++) c->w[i] *= l; } }
        for (i = 0; i < 3; i++) c->v[i] += F[i] * h;
        if (c->medido) for (r = 0; r < 8; r++) { const float a = (r & 1 ? 1 : -1) * (r < 4 ? q->l : q->l * .78f), b = (r < 4 ? (r & 2 ? q->a1 - .1f : q->a0 + .1f) : (r & 2 ? q->a0 + (q->a1 - q->a0) * .60f : q->a0 + (q->a1 - q->a0) * .22f)) - q->cb, e = (r < 4 ? .24f : q->hT) - q->h; float rr[3], fu; if (c->gc[r] < -1e8f) continue; for (i = 0; i < 3; i++) rr[i] = R[i * 3] * a + R[i * 3 + 1] * b + R[i * 3 + 2] * e; fu = c->gc[r] - (c->p[1] + rr[1]); if (fu > 0 && fu < .9f) lataria(q, c, rr, fu); }
        for (i = 0; i < 3; i++) c->p[i] += c->v[i] * h;
        { float N_[9]; const float *w = c->w; for (i = 0; i < 3; i++) { float x = R[i], y = R[3 + i], z = R[6 + i]; N_[i] = x + (w[1] * z - w[2] * y) * h; N_[3 + i] = y + (w[2] * x - w[0] * z) * h; N_[6 + i] = z + (w[0] * y - w[1] * x) * h; } memcpy(c->R, N_, sizeof N_); arruma(c->R); }
    }
    if (c->toque || c->bate) c->ar = 0; else c->ar += dt; if (c->trava > 0) c->trava -= dt;
}

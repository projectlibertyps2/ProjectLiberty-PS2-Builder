/* bebedeira, como no GTA IV: cada bebida de bar sobe o nivel, que passa sozinho em alguns minutos. Bebado, o Niko anda cambaleando (clipes do jogo), cai se correr,
   a camera balanca, a imagem deixa rastro e o volante puxa para os lados; dirigir assim chama a policia */
#include "../character/model.h"
static float nivel, t_; float bebRola, bebZoom = 1; static float vel_; /* velocidade de quem esta no veiculo, medida pelo caminho andado */
int visao(float x, float y, float z), carroPolicial(float raio), veiculoMontado(void); float carroVel(int i); void avisoTela(const char *s, float t), avisoAnda(float dt);
float bebadoNivel(void) { return nivel; }
void bebadoPoe(float v) { nivel = v < 0 ? 0 : v > 1 ? 1 : v; }
void bebadoCura(void) { nivel = 0; }
/* uma bebida alcoolica: devolve 1 quando ja nao da para dirigir */
int bebadoBebe(void) { bebadoPoe(nivel + .35f); return nivel >= .2f; }
static float onda(float a) { return sinf(t_ * a) * .6f + sinf(t_ * a * 1.73f + 1.1f) * .4f; }
/* muda o direcional: a pe a linha entorta; no volante, moto ou barco, o carro puxa para um lado e para o outro */
void bebadoAnda(float dt, float *lx, float *ly) {
    int m = veiculoMontado(); if (pausado) return; { static float ax, az; float a = px - ax, b = pz - az, v = dt > .001f ? sqrtf(a * a + b * b) / dt : 0; ax = px; az = pz; if (v < 90) vel_ += (v - vel_) * (1 - expf(-3 * dt)); if (dirigindo >= 0 || m >= 0) avisoAnda(dt); /* a pe quem conta o tempo do aviso e interiorAnda */ } t_ += dt; if (t_ > 6000) t_ = 0; if (nivel > 0) { nivel -= dt / 90; /* o nivel cheio passa em um minuto e meio */ if (nivel < 0) nivel = 0; }
    float k = nivel; bebRola += (onda(.9f) * .055f * k - bebRola) * (1 - expf(-4 * dt)); if (fabsf(bebRola) < 1e-4f && k <= 0) bebRola = 0; bebZoom = 1 + .045f * k * (1 + onda(1.3f));
    if (k <= 0) return;
    if (dirigindo >= 0 || m >= 0) { float v = dirigindo >= 0 ? fabsf(carroVel(dirigindo)) : vel_, q = v < 3 ? 0 : v > 11 ? 1 : (v - 3) / 8; *lx = *lx * (1 - .15f * k) + onda(1.05f) * .5f * k * q; if (*lx > 1) *lx = 1; if (*lx < -1) *lx = -1; }
    else { float a = onda(1.2f) * .62f * k, c = cosf(a), s = sinf(a), x = *lx, y = *ly; *lx = x * c - y * s; *ly = x * s + y * c; }
}
/* a policia: quem dirige bebado perto de uma viatura e visto na hora; sem viatura por perto, alguem avisa depois de um tempo ziguezagueando */
int bebadoPolicia(float dt, int procurado) {
    static float tDir, folga; static int q; int m = veiculoMontado(); float v = dirigindo >= 0 ? fabsf(carroVel(dirigindo)) : m >= 0 && m < 10 ? vel_ : 0; /* barco e helicoptero nao contam */
    if (procurado) { tDir = 0; folga = 20; return 0; } if (folga > 0) { folga -= dt; return 0; }
    if (nivel < .2f || v < 4) { if (nivel < .2f) tDir = 0; return 0; }
    tDir += dt; if (tDir < 1.5f || (tDir < 8 && !(++q % 10 == 0 && carroPolicial(45)))) return 0;
    tDir = 0; avisoTela("Drunk driving! The police are after you", 4); return 1;
}

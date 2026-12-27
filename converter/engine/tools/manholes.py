"""Grades de chao (respiro do metro, bueiro, grelha na calcada) -> BUEIROS.DAT. Uso: manholes.py <pasta com MUNDO.*> <builds/redux> <saida> [de N em N chunks, so para medir]
O desenho delas e uma textura vazada (camada 1), que o COLIS nao conta como chao: quem pisava caia ou travava na beirada.
Vale como chao a peca plana da camada vazada, sem chao embaixo, com calcada na mesma altura em volta (folha de arvore nao passa).
BUEIROS.DAT: u32 chunks; por chunk {s16 ix, iy; u32 primeiro, u32 quantos}; depois os triangulos, 20 bytes: s16 x, z de cada ponto (1/256 m do canto do chunk), f32 y do mais baixo, u8 altura de cada ponto (1 cm), 0."""
import os, struct, sys, numpy as np, multiprocessing as mp
aqui = os.path.dirname(os.path.abspath(__file__)); s_ = open(os.path.join(aqui, 'collision.py'), encoding='utf-8').read()
argv_ = sys.argv; sys.argv = argv_[:4]; exec(s_[:s_.index('def um(i):')]); sys.argv = argv_
def dentro_(q, x, z, y0, y1):
    A, B, C_ = q[:, 0], q[:, 1], q[:, 2]; v0, v1 = B - A, C_ - A; D = v0[:, 0] * v1[:, 2] - v1[:, 0] * v0[:, 2]; D = np.where(np.abs(D) < 1e-9, 1e9, D); px, pz = x - A[:, 0], z - A[:, 2]
    u = (px * v1[:, 2] - v1[:, 0] * pz) / D; w = (v0[:, 0] * pz - px * v0[:, 2]) / D; k = (u > -.02) & (w > -.02) & (u + w < 1.02); y = A[:, 1] + u * v0[:, 1] + w * v1[:, 1]; return (k & (y > y0) & (y < y1)).any()
def um_(i):
    ix, iy, y0, *b, m = G['c'][i]; T = G['T']; setor, tam, geo, nl, np_ = m
    if not nl: return b''
    f = G.setdefault('f', {}); k = setor // SETP
    if k not in f: f[k] = open(os.path.join(R, f'MUNDO{k}.DAT'), 'rb')
    ey = 64 if b[4] - y0 > 254 else 128; f[k].seek(setor % SETP * 2048); d = f[k].read(geo); A, B = [], []
    for j in range(np_):
        tex, fl, ini, n = struct.unpack_from('<2H2I', d, 16 * j)
        if fl & 15 > 1: continue
        for l in range(ini, ini + n):
            c = struct.unpack_from('<2I', d, 16 * np_ + 32 * l + 24); v = np.frombuffer(d, '<i2', c[1] * 4, c[0]).reshape(-1, 4)[:, :3]; (B if fl & 15 else A).append(v[:len(v) // 3 * 3].reshape(-1, 3, 3))
    if not A or not B: return b''
    p = lambda L: np.concatenate(L).astype(float) / [512, ey, 512] + [ix * T, y0, -iy * T]; a, g = p(A), p(B)
    def horiz(t, lim): n = np.cross(t[:, 1] - t[:, 0], t[:, 2] - t[:, 0]); l = np.linalg.norm(n, axis=1) + 1e-12; return t[(np.abs(n[:, 1]) / l > lim) & (l > .02)]
    a, g = horiz(a, .35), horiz(g, .97)
    if not len(a) or not len(g): return b''
    # pecas: triangulos que dividem ponto
    pai = list(range(len(g))); dono = {}
    def raiz(q):
        while pai[q] != q: pai[q] = pai[pai[q]]; q = pai[q]
        return q
    for q, t in enumerate(np.round(g * 20).astype(int).tolist()):
        for v in t: r = dono.setdefault(tuple(v), q); pai[raiz(q)] = raiz(r)
    gr = {}
    for q in range(len(g)): gr.setdefault(raiz(q), []).append(q)
    lo, hi = a.min(1), a.max(1); out = []
    for L in gr.values():
        t = g[L]; ar = np.linalg.norm(np.cross(t[:, 1] - t[:, 0], t[:, 2] - t[:, 0]), axis=1).sum() / 2; P = t.reshape(-1, 3); mn, mx = P.min(0), P.max(0)
        if ar < .25 or ar > 150 or mx[1] - mn[1] > 1.2: continue
        c = (mn + mx) / 2; q = a[(lo[:, 0] < mx[0] + 1) & (hi[:, 0] > mn[0] - 1) & (lo[:, 2] < mx[2] + 1) & (hi[:, 2] > mn[2] - 1) & (lo[:, 1] < mx[1] + .4) & (hi[:, 1] > mn[1] - .4)]
        if not len(q): continue
        ce = t.mean(1); vao = np.array([not dentro_(q, x, z, y - .3, y + .3) for x, y, z in ce])
        if not vao.any(): continue
        viz = 0; n_ = 0
        for x, y, z in P[:: max(1, len(P) // 24)]:  # um pouco para fora de cada ponto da borda ha calcada?
            u = np.array([x - c[0], z - c[2]]); u = u / (np.linalg.norm(u) + 1e-6) * .35; n_ += 1; viz += dentro_(q, x + u[0], z + u[1], y - .3, y + .3)
        if viz < .6 * n_: continue
        for w in t[vao]:
            e = w - [ix * T, 0, -iy * T]; y_ = w[:, 1].min(); out.append(struct.pack('<6hf4B', *(int(np.clip(round(v * 256), -32767, 32767)) for r in e for v in (r[0], r[2])), y_, *(int(min(255, (r[1] - y_) * 100)) for r in w), 0))
    return b''.join(out)
def inicia(c, o, T, e): G.update(c=c, o=o, T=T, e=e)
if __name__ == '__main__':
    T, C = le_idx(); passo = int(argv_[4]) if len(argv_) > 4 else 1; Q = range(0, len(C), passo)
    with mp.Pool(min(NP, 8), inicia, (C, {}, T, {})) as pool: R_ = pool.map(um_, Q, 8)
    cab, ini = b'', 0
    for i, r in zip(Q, R_):
        if r: cab += struct.pack('<2h2I', C[i][0], C[i][1], ini, len(r) // 20); ini += len(r) // 20
    n = len(cab) // 12; open(os.path.join(saida, 'BUEIROS.DAT'), 'wb').write(struct.pack('<I', n) + cab + b''.join(R_)); print(f'BUEIROS.DAT {(4 + len(cab) + ini * 20) // 1024} KB: {ini} triangulos em {n} chunks')
    if passo > 1:
        for i, r in list((i, r) for i, r in zip(Q, R_) if r)[:14]: v = struct.unpack_from('<6hf', r); print('  %.1f %.1f %.1f (%d)' % (C[i][0] * T + v[0] / 256, v[6], -C[i][1] * T + v[1] / 256, len(r) // 20))

"""Rigs que esticam (r79): a reducao da malha deixa arestas com uma ponta no braco e outra no tronco, que viram membrana quando a pessoa anda ou gesticula.
Mede cada corpo nos proprios clipes e suaviza o peso dos ossos so nas arestas que esticam demais. Geometria, texturas e tamanho do arquivo nao mudam. Pode rodar de novo.
Uso: fix_stretching.py <pasta com os .DAT> <saida>"""
import os, struct, sys, numpy as np
ent, sai = sys.argv[1:3]
SEXO = 'mfmmfmfmmfmfmfmmmmfmmmmmmmmmfffffmmfmfmmfmmfmmfmfmmm' 'mmfmfmfmfmfmfmfmfmmf'  # o mesmo de pedestrians.c
ALVO = [(f'PED{i}', f'PED{i}A' if i < 50 else 'PED0A' if i < 52 or SEXO[i] == 'm' else 'PED13A' if i == 64 else 'PED1A') for i in range(72)] + [(b, b + 'A') for b in ['COP', 'COP1', 'COP2', 'ROMAN', 'JACOB'] + [f'GANG{i}' for i in range(4)] + [f'FUNC{i}' for i in range(16)]] + [(f'LOST{i}', 'GANG0A') for i in range(3)]
QUEDA = ('cai', 'levanta', 'pula', 'empurrado', 'arrancado', 'apanha', 'agacha', 'golpe', 'luta')
rd = lambda n: open(os.path.join(ent, n + '.DAT'), 'rb').read()
def rot(Q):
    x, y, z, w = (Q / np.linalg.norm(Q, axis=-1, keepdims=True)).T
    return np.stack([1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w), 2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w), 2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)], -1).reshape(-1, 3, 3)
def um(cn, an):
    d = bytearray(rd(cn)); nb, nv, nt, _ = struct.unpack_from('<4I', d); O = [struct.unpack_from('<19fi24s', d, 16 + 104 * i) for i in range(nb)]; nome = [o[20].split(b'\0')[0] for o in O]; pai = [o[19] for o in O]
    tv = np.dtype([('p', '<f4', 3), ('uv', '<f4', 2), ('b', 'u1', 4), ('w', 'u1', 4)]); pv = 16 + 104 * nb; v = np.frombuffer(d, tv, nv, pv); t = np.frombuffer(bytes(d), '<u2', nt * 4, pv + 28 * nv).reshape(-1, 4)[:, :3]
    a = rd(an); a = rd(a[16:32].split(b'\0')[0].decode()[:-4]) if a[:5] == b'IGUAL' else a; nc, na = struct.unpack_from('<2I', a)
    if na != nb: return None
    # vertices repetidos no mesmo lugar (costura da textura) andam juntos, senao abre fresta
    _, prim, w = np.unique(np.round(v['p'] / 1e-4).astype(int), axis=0, return_index=True, return_inverse=True); w = w.ravel(); n = len(prim); P = np.c_[v['p'][prim], np.ones(n)].astype(float); W = np.zeros((n, nb))
    for j in range(4): np.add.at(W, (np.arange(n), v['b'][prim, j]), v['w'][prim, j] / 255.0)
    W /= W.sum(1, keepdims=True); W0 = W.copy(); E = np.unique(np.sort(w[np.concatenate([t[:, [0, 1]], t[:, [1, 2]], t[:, [2, 0]]])], 1), axis=0); E = E[E[:, 0] != E[:, 1]]; l0 = np.linalg.norm(P[E[:, 0], :3] - P[E[:, 1], :3], axis=1)
    T0 = np.array([o[:3] for o in O]); Q0 = np.array([o[3:7] for o in O]); inv = np.array([o[7:19] for o in O]).reshape(-1, 3, 4); ex = np.array([x.startswith(b'Extra') for x in nome]); passo = nb * 8 + 24; M = []; lim = []
    for c in range(nc):
        nm, dur, q, off = struct.unpack_from('<20sf2I', a, 8 + 32 * c); queda = nm.startswith(tuple(x.encode() for x in QUEDA))
        for k in sorted({0, q // 2} if queda else {0, q // 4, q // 2, 3 * q // 4}):
            Q = np.frombuffer(a, '<i2', nb * 4, off + k * passo).reshape(-1, 4) / 32767.0; Q = np.where(ex[:, None], Q0, Q); T = T0.copy(); T[:2] = np.frombuffer(a, '<f4', 6, off + k * passo + nb * 8).reshape(2, 3); R = rot(Q); G = np.zeros((nb, 3, 4))
            for i, p in enumerate(pai): G[i] = np.c_[R[i], T[i]] if p < 0 else np.c_[G[p][:, :3] @ R[i], G[p][:, :3] @ T[i] + G[p][:, 3]]
            M.append(np.concatenate([G[:, :, :3] @ inv[:, :, :3], G[:, :, :3] @ inv[:, :, 3:] + G[:, :, 3:]], 2)); lim.append(.22 if queda else .10)
    M = np.array(M); lim = np.array(lim)[:, None]
    def pele(W, idx): return np.einsum('vb,fbij,vj->fvi', W[idx], M, P[idx], optimize=True)
    def mede(W, E, l0): u, i = np.unique(E, return_inverse=True); X = pele(W, u); i = i.reshape(E.shape); return np.linalg.norm(X[:, i[:, 0]] - X[:, i[:, 1]], axis=2) - l0
    x = mede(W, E, l0); antes = (float((x - lim).max() + .10), int((x > lim).any(0).sum())); viz = [[] for _ in range(n)]
    for p, q in E: viz[p].append(q); viz[q].append(p)
    nota = lambda x: float(np.maximum(x - lim, 0).max(0).sum() + 3 * np.maximum(x - lim, 0).max()); melhor = (nota(x), W, x)
    for volta in range(24):
        ruim = np.where((x > lim).any(0) & ((x + l0) > 1.6 * l0).any(0))[0]
        if not len(ruim): break
        N = W.copy()
        for i in np.unique(E[ruim]): N[i] = .6 * W[i] + .4 * W[viz[i]].mean(0)
        N[N < .02] = 0; k = np.argsort(-N, axis=1)[:, 4:]; np.put_along_axis(N, k, 0, 1); W = N / N.sum(1, keepdims=True); x = mede(W, E, l0)
        if nota(x) < melhor[0]: melhor = (nota(x), W, x)  # fica a melhor volta, nao a ultima
    _, W, x = melhor
    mud = np.abs(W - W0).max(1) > 1e-6; desl = float(np.linalg.norm(pele(W, np.where(mud)[0]) - pele(W0, np.where(mud)[0]), axis=2).max()) if mud.any() else 0
    novo = v.copy()
    for i in np.where(mud[w])[0]:
        o = np.argsort(-W[w[i]])[:4]; q = np.round(W[w[i], o] * 255).astype(int); q[0] += 255 - q.sum(); novo['b'][i] = np.where(q > 0, o, 0); novo['w'][i] = q
    d[pv:pv + 28 * nv] = novo.tobytes(); f = os.path.join(sai, cn + '.DAT'); open(f + '.n', 'wb').write(d); os.replace(f + '.n', f); return antes, (float((x - lim).max() + .10), int((x > lim).any(0).sum())), int(mud.sum()), n, desl
if len(sys.argv) < 4:  # sem lista de corpos: divide entre 4 processos (cada corpo so mexe no proprio arquivo)
    import subprocess
    L = [subprocess.Popen([sys.executable, '-B', '-u', os.path.abspath(__file__), ent, sai, ','.join(c for c, _ in ALVO[i::4])]) for i in range(4)]; sys.exit(max([abs(p.wait()) for p in L]))
for cn, an in ALVO:
    if not os.path.exists(os.path.join(ent, cn + '.DAT')) or not os.path.exists(os.path.join(ent, an + '.DAT')): continue
    if len(sys.argv) > 3 and cn not in sys.argv[3].split(','): continue
    r = um(cn, an)
    if r: print(f'{cn}: pior {r[0][0]:.2f} -> {r[1][0]:.2f} m; arestas ruins {r[0][1]} -> {r[1][1]}; pontos mexidos {r[2]} de {r[3]}; maior deslocamento {r[4]:.2f} m', flush=True)

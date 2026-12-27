"""Grades e cercas -> GRADES.DAT. Uso: railings.py <pasta com MUNDO.*> <builds/redux> <saida>
Hastes finas de grade e cerca (triangulos em pe, estreitos demais para virar parede no COLIS) agrupadas em celulas de 0,5 m:
cada celula com hastes do chao ate 0,7-3,2 m de altura vira um pilar de colisao; barras baixas (0,4 a 0,9 m) feitas de hastes tambem. O mapa no disco nao muda.
GRADES.DAT: u32 chunks; por chunk com grade {s16 ix, iy; f32 y0; u32 primeiro segmento, u32 segmentos}; depois os segmentos, 8 bytes: u8 x0, z0, x1, z1 (1/8 m a partir de ix*32 e de -iy*32-32), u8 pe (0,1 m acima de y0 - 20 m), u8 altura (0,05 m), u16 o mesmo pe sem limite (o u8 parava 5,5 m acima do ponto mais baixo do pedaco: grade de viaduto e de morro ficava enterrada)."""
import os, struct, sys, numpy as np, multiprocessing as mp
def limpa(run, arq):
    """Tira do arquivo o segmento que atravessa rua, faixa de pedestre, porta de sala ou boca de metro: ali grade e portao aberto, viga ou guia, e viraria parede invisivel. Uso avulso: railings.py limpa <run> <GRADES.DAT>"""
    import re
    d = open(arq, 'rb').read(); n = struct.unpack_from('<I', d)[0]; o = 4 + 16 * n; ru = open(os.path.join(run, 'RUAS.DAT'), 'rb').read(); nn, nl = struct.unpack_from('<2I', ru); N = np.frombuffer(ru, np.dtype([('p', '<i2', 3), ('n', '<u2'), ('i', '<u4')]), nn, 16); lig = np.frombuffer(ru, '<u2', nl, 16 + 12 * nn); A = N['p'] / [4, 4, 16]; g = {}
    def poe(p, q, folga):
        for a in range(int(min(p[0], q[0]) // 32), int(max(p[0], q[0]) // 32) + 1):
            for b in range(int(min(p[1], q[1]) // 32), int(max(p[1], q[1]) // 32) + 1): g.setdefault((a, b), []).append((*p, *q, folga))
    for a in range(nn):
        for k in range(N['n'][a] & 0x7fff):
            b = lig[N['i'][a] + k]
            if a < b: poe(A[a], A[b], 1.)
    po = open(os.path.join(run, 'PORTAS.DAT'), 'rb').read()
    for k in range(struct.unpack_from('<i', po)[0]):
        _, x, y, z, r = struct.unpack_from('<i4f', po, 4 + 52 * k); s, c = np.sin(r), np.cos(r)
        for l in (-.5, 0, .5): poe((x - s + c * l, z - c - s * l, y if y < 1e8 else 0), (x + s * 2.5 + c * l, z + c * 2.5 - s * l, y if y < 1e8 else 0), 2. if y < 1e8 else 99.)
    for l in re.findall(r'^    \{(.*?)\}', open(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'src', 'gameplay', 'subway_entrances.h')).read(), re.M):
        v = [float(x.rstrip('f')) for x in l.split(', ')]; s, c = np.sin(v[5]), np.cos(v[5]); poe((v[2] + s * 2, v[4] + c * 2, v[3]), (v[2] - s * 4.5, v[4] - c * 4.5, v[3] - 2), 2.5)
    ca = open(os.path.join(run, 'CALCADA.DAT'), 'rb').read(); X0, Z0, CE, BX, BZ = struct.unpack_from('<3f2I', ca)
    def solo(x, z):
        i, j = int((x - X0) / CE), int((z - Z0) / CE); q = struct.unpack_from('<I', ca, 32 + 4 * (j // 128 * BX + i // 128))[0] if 0 <= i < BX * 128 and 0 <= j < BZ * 128 else 0
        if not q: return 0
        e = (j % 128) * 128 + i % 128; return ca[q + e // 4] >> (e % 4 * 2) & 3
    cab, corpo, ini, fora = b'', b'', 0, 0
    for k in range(n):
        ix, iy, y0, i, q = struct.unpack_from('<2hf2I', d, 4 + 16 * k); L = b''
        for j in range(i, i + q):
            s = d[o + 8 * j:o + 8 * j + 8]; ox, oz = ix * 32, -iy * 32 - 32; x0, z0, x1, z1 = ox + s[0] / 8, oz + s[1] / 8, ox + s[2] / 8, oz + s[3] / 8; y = y0 - 20 + (s[6] | s[7] << 8) * .1; ruim = False
            for a, b in {(int(x // 32), int(z // 32)) for x, z in ((x0, z0), (x1, z1), ((x0 + x1) / 2, (z0 + z1) / 2))}:
                for px, pz, py, qx, qz, qy, fo in g.get((a, b), ()):
                    r, t = (qx - px, qz - pz), (x1 - x0, z1 - z0); D = r[0] * t[1] - r[1] * t[0]
                    if abs(D) < 1e-6: continue
                    u = ((x0 - px) * t[1] - (z0 - pz) * t[0]) / D; w = ((x0 - px) * r[1] - (z0 - pz) * r[0]) / D; yy = py + (qy - py) * u
                    if 0 <= u <= 1 and -.05 <= w <= 1.05 and y - .6 < yy + fo and yy - (fo > 1) * fo < y + s[5] * .05 - .25: ruim = True; break
                if ruim: break
            if not ruim: ruim = sum(solo(x0 + (x1 - x0) * h, z0 + (z1 - z0) * h) == 2 for h in np.linspace(0, 1, 7)) >= 5
            if ruim: fora += 1
            else: L += s
        if L: cab += struct.pack('<2hf2I', ix, iy, y0, ini, len(L) // 8); ini += len(L) // 8; corpo += L
    m = len(cab) // 16; open(arq, 'wb').write(struct.pack('<I', m) + cab + corpo); print(f'limpa: {fora} segmentos atravessavam passagem; ficam {ini} em {m} chunks')
if sys.argv[1:2] == ['limpa']: limpa(*sys.argv[2:4]); sys.exit()
aqui = os.path.dirname(os.path.abspath(__file__)); s_ = open(os.path.join(aqui, 'collision.py'), encoding='utf-8').read()
argv_ = sys.argv; sys.argv = argv_[:4]; exec(s_[:s_.index('def um(i):')]); sys.argv = argv_
def tris(i):
    ix, iy, y0, *b, m = G['c'][i]; T = G['T']; setor, tam, geo, nl, np_ = m
    if not nl: return None
    f = G.setdefault('f', {}); k = setor // SETP
    if k not in f: f[k] = open(os.path.join(R, f'MUNDO{k}.DAT'), 'rb')
    ey = 64 if b[4] - y0 > 254 else 128; A = []; f[k].seek(setor % SETP * 2048); d = f[k].read(geo)
    for j in range(np_):
        tex, fl, ini, n = struct.unpack_from('<2H2I', d, 16 * j)
        if fl & 15: continue
        for l in range(ini, ini + n):
            c = struct.unpack_from('<2I', d, 16 * np_ + 32 * l + 24); v = np.frombuffer(d, '<i2', c[1] * 4, c[0]).reshape(-1, 4)[:, :3]; A.append(v[:len(v) // 3 * 3].reshape(-1, 3, 3))
    if not A: return None
    return np.concatenate(A).astype(float) / [512, ey, 512] + [ix * T, y0, -iy * T]
def um_(i):
    t = tris(i); ix, iy, y0 = G['c'][i][:3]; T = G['T']
    if t is None: return b''
    n = np.cross(t[:, 1] - t[:, 0], t[:, 2] - t[:, 0]); l = np.linalg.norm(n, axis=1); ar = l / 2; ny = np.abs(n[:, 1]) / (l + 1e-12); maior = np.linalg.norm(t - np.roll(t, 1, 1), axis=2).max(1); fino = l / (maior + 1e-9)
    ch = (ny > .35) & (ar > CH_MIN) & (fino > .11); pa = (ny <= .6) & (ar > PA_MIN) & (maior > .45) & (fino > .13)
    alto = np.ptp(t[:, :, 1], axis=1); h = (ny <= .5) & ~pa & (alto > .25)  # hastes: em pe e finas (o COLIS jogou fora)
    if not h.any() or not ch.any(): return b''
    c = t[ch]; g = {}
    for q0, q1, y in zip(*(np.floor(c[:, :, e].mean(1) / 2).astype(int) for e in (0, 2)), c[:, :, 1].mean(1)): g.setdefault((q0, q1), []).append(y)
    # hastes e paineis em pe (cerca de tela, grade de chapa, mureta): amostras pelas bordas a cada 0,4 m; cada celula de 0,5 m guarda de onde ate onde vai
    # Cada celula guarda os trechos na vertical separados: a grade debaixo de um viaduto ou de um toldo nao vira "parede alta"
    cru = {}
    for tr, hs in [(x, 1) for x in t[h]] + [(x, 0) for x in t[pa & (alto > .25)]]:
        lo, hi = tr[:, 1].min(), tr[:, 1].max(); P_ = [tr.mean(0)]
        for a_, b_ in ((0, 1), (1, 2), (0, 2)):
            m_ = max(1, int(np.linalg.norm(tr[b_] - tr[a_]) / .4)); P_ += [tr[a_] + (tr[b_] - tr[a_]) * (q_ / m_) for q_ in range(m_ + 1)]
        for k_ in {(int(np.floor(p[0] * 2)), int(np.floor(p[2] * 2))) for p in P_}: cru.setdefault(k_, []).append((lo, hi, hs))
    cel, alta = {}, {}
    for (cx, cz), v in cru.items():
        v.sort(); g_ = []
        for lo, hi, hs in v:
            if g_ and lo <= g_[-1][1] + .35: g_[-1][1] = max(g_[-1][1], hi); g_[-1][2] += 1; g_[-1][3] += hs
            else: g_.append([lo, hi, 1, hs])
        for e in g_:
            (alta if e[1] - e[0] > 3.2 else cel).setdefault((cx, cz), []).append(e)
    muro = {k_ for k_ in alta if sum((k_[0] + a_, k_[1] + b_) in alta for a_ in (-1, 0, 1) for b_ in (-1, 0, 1)) >= 3}  # parede alta e linha; um poste sozinho nao apaga a grade ao lado
    perto = {(qx + a_, qz + b_) for qx, qz in muro for a_ in range(-2, 3) for b_ in range(-2, 3)}
    colado = {(qx + a_, qz + b_) for qx, qz in muro for a_ in (-1, 0, 1) for b_ in (-1, 0, 1)}
    boa = {}
    for (cx, cz), v in cel.items():
        ys = g.get((int(np.floor(cx / 4)), int(np.floor(cz / 4))))
        if not ys: continue
        for lo, hi, nn, hs in v:
            if min(abs(lo - y) for y in ys) > .5: continue  # de pe no chao
            d = hi - lo; so = hs >= max(2, nn * .5)  # feita de hastes (grade, barra), nao de chapa
            if (nn >= 2 and .9 <= d <= 2.6 and (cx, cz) not in perto) or (so and .9 <= d <= 2.6 and (cx, cz) not in colado) or (so and nn >= 3 and .4 <= d < .9 and (cx, cz) not in colado): boa[cx, cz] = (lo, hi, so); break
    out = []; viz = lambda cx, cz, lo, n_: sum(1 for a_ in range(-n_, n_ + 1) for b_ in range(-n_, n_ + 1) if (cx + a_, cz + b_) in boa and abs(boa[cx + a_, cz + b_][0] - lo) < 1)
    for (cx, cz), (lo, hi, so) in boa.items():
        if viz(cx, cz, lo, 1) < 3 - so or viz(cx, cz, lo, 3) < (4 if so else 6): continue  # grade e linha: precisa de vizinhas
        x = (cx + .5) / 2 - ix * T; z = (cz + .5) / 2 + iy * T + T  # z do chunk vai de -iy*T-32 a -iy*T
        if not (0 <= x < 32 and 0 <= z < 32): continue
        out.append((x, z, lo, hi, so))
    # celulas vizinhas viram segmentos de reta (uma cerca de 20 m = 8 bytes): componente ligado, reta pela PCA, divide onde se afasta mais de 0,4 m
    sobra = {(int(x * 2), int(z * 2)): (x, z, lo, hi, so) for x, z, lo, hi, so in out}; segs = []
    def corta(P):
        if len(P) < 2: return
        A = np.array([q[:2] for q in P]); m = A.mean(0); u = np.linalg.svd(A - m)[2][0]; t_ = (A - m) @ u; d_ = np.abs((A - m) @ np.array([-u[1], u[0]]))
        if len(P) > 3 and (d_.max() > .4 or np.ptp([q[2] for q in P]) > .9):  # ladeira: em pedacos, cada um na sua altura
           
            o_ = np.argsort(t_); h_ = len(P) // 2; corta([P[i] for i in o_[:h_]]); corta([P[i] for i in o_[h_:]]); return
        a_ = m + u * t_.min(); b_ = m + u * t_.max(); lo_ = min(q[2] for q in P); hi_ = max(q[3] for q in P)
        if np.linalg.norm(b_ - a_) < (1.4 if sum(q[4] for q in P) > len(P) * .6 else 2): return  # mais curto que 2 m (1,4 m se for toda de hastes): banco, caixa de correio, placa (nao e cerca)
        segs.append(struct.pack('<6BH', *(int(np.clip(v * 8, 0, 255)) for v in (a_[0], a_[1], b_[0], b_[1])), int(np.clip((lo_ - y0 + 20) * 10, 0, 255)), int(np.clip((hi_ - lo_) * 20, 0, 255)), int(np.clip((lo_ - y0 + 20) * 10, 0, 65535))))
    while sobra:
        k0 = next(iter(sobra)); pilha = [k0]; comp = []; vist = {k0}
        while pilha:
            k_ = pilha.pop(); comp.append(sobra[k_])
            for a_ in (-1, 0, 1):
                for b_ in (-1, 0, 1):
                    q_ = (k_[0] + a_, k_[1] + b_)
                    if q_ in sobra and q_ not in vist: vist.add(q_); pilha.append(q_)
        for k_ in vist: del sobra[k_]
        if len(comp) >= 3: corta(comp)
    return b''.join(segs)
def inicia(c, o, T, e): G.update(c=c, o=o, T=T, e=e)
if __name__ == '__main__':
    T, C = le_idx()
    with mp.Pool(NP, inicia, (C, {}, T, {})) as pool: R_ = pool.map(um_, range(len(C)), 16)
    cab = b''; ini = 0; k = 0
    for i, r in enumerate(R_):
        if r: cab += struct.pack('<2hfHH', C[i][0], C[i][1], C[i][2], ini, len(r) // 4) if False else struct.pack('<2hf2I', C[i][0], C[i][1], C[i][2], ini, len(r) // 8); ini += len(r) // 8; k += bool(r)
    open(os.path.join(saida, 'GRADES.DAT'), 'wb').write(struct.pack('<I', k) + cab + b''.join(R_)); n = sum(len(r) for r in R_) // 4
    print(f'GRADES.DAT {(len(cab) + n * 4) // 1024} KB: {n // 2} segmentos de grade em {sum(1 for r in R_ if r)} chunks')
    limpa(R, os.path.join(saida, 'GRADES.DAT'))

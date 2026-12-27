"""Cercas e grades pelos proprios modelos do jogo (cj_fence_*, railing...) e pelas texturas vazadas de grade nos outros modelos -> acrescenta ao GRADES.DAT o que falta.
Uso: fences.py <run (MUNDO.IDX, RUAS.DAT...)> <builds/redux> <GRADES.DAT de entrada> <GRADES.DAT de saida>
O railings.py acha haste pelo formato na malha convertida e pula textura com transparencia: alambrado inteiro ficava sem colisao. Aqui cada modelo vira linhas uma vez, e cada instancia so gira e desloca."""
import collections, json, os, re, struct, sys, numpy as np
R, X, ent, saida = sys.argv[1:5]; X = os.path.join(X, 'redux'); T = 32
NOME = re.compile(r'fence|fnc|railing|_rail\d|pierrail|handrail|hndrail|barrier|grill|gate|bars?$'); NAO = re.compile(r'track|trail|elrail|railway|railroad|light|glow|shad|lod|sign|decal|bar_|barge|navigate|cj_barrier_(1|6|7|8)$|_door|litter|fire_?esc|firescape|bleacher|porta_cabin|scaff')
TEX = re.compile(r'fence|chain_?link|railing|_rail|mesh|wire|grille?|grate|ironwork|bars|barb|netting|fenc|fnc|cipdecwall|freewayrail|buildyardgrid|const_grid|handrail|eastrail|balc'); NTEX = re.compile(r'floor|grnd|ground|sidewalk|track|road|roof|window|win_|glass|brick|vent|cable|wires|barrel|bark|air_?con|bin')
VIA = re.compile(r'freewaybarrier|crashbarrier') if os.environ.get('VIADUTO') else None  # r79: VIADUTO=1 acrescenta so o guarda-corpo opaco dos viadutos e rampas (o material nao tem furo e ficava de fora: em Broker o carro caia no telhado)
ARAME = re.compile(r'chain_?link|linkfence|meshfenc|_mesh|mesh_|wirefenc|wire_?mesh|netting|cyclone')  # alambrado: o carro derruba (a pe e de moto, nao)
I = json.load(open(os.path.join(X, 'instancias.json'))); I = I if isinstance(I, list) else next(v for v in I.values() if isinstance(v, list)); I = [o for o in I if o.get('folha', 1) and not o.get('motivo') and o['nome']]
def rot(q):
    x, y, z, w = -q[0], -q[1], -q[2], q[3]; return np.array([[1-2*(y*y+z*z), 2*(x*y-z*w), 2*(x*z+y*w)], [2*(x*y+z*w), 1-2*(x*x+z*z), 2*(y*z-x*w)], [2*(x*z-y*w), 2*(y*z+x*w), 1-2*(x*x+y*y)]])
CE = .25
def linhas(t):
    """triangulos (z para cima) -> segmentos (ax, ay, bx, by, pe, topo)"""
    P = []
    for a, b, c in t:
        n = max(1, int(np.ceil(max(np.hypot(*(b - a)[:2]), np.hypot(*(c - a)[:2]), np.hypot(*(c - b)[:2])) / .2))); n = min(n, 80)
        i, j = np.meshgrid(np.arange(n + 1), np.arange(n + 1)); k = i + j <= n; i, j = i[k] / n, j[k] / n; P.append(a + i[:, None] * (b - a) + j[:, None] * (c - a))
    P = np.concatenate(P); K = np.floor(P[:, :2] / CE).astype(int); cel = {}
    o = np.lexsort((K[:, 1], K[:, 0])); K, P = K[o], P[o]; cor = np.flatnonzero(np.any(np.diff(K, axis=0), 1)) + 1
    for q, kk in zip(np.split(P, cor), K[np.r_[0, cor]]): cel[tuple(kk)] = (q[:, 0].mean(), q[:, 1].mean(), q[:, 2].min(), q[:, 2].max())
    out = []; A = np.array(list(cel.values())); vivo = np.ones(len(A), bool); AN = np.arange(36) * np.pi / 36; U = np.column_stack([np.cos(AN), np.sin(AN)]); cen = A[:, :2].mean(0)
    while vivo.sum() > 2 and len(out) < 400:  # tira a reta mais comprida que passa pela celula mais afastada, ate acabar
        B = A[vivo]; ids = np.flatnonzero(vivo); s0 = int(((B[:, :2] - cen) ** 2).sum(1).argmax()); D = B[:, :2] - B[s0, :2]; sx = D @ U.T; dx = np.abs(D[:, :1] * -U[:, 1] + D[:, 1:] * U[:, 0]); mel = None
        for a in range(36):
            k = np.flatnonzero(dx[:, a] < .19)
            if len(k) < 2 or (mel and len(k) <= mel[0]): continue
            q = np.argsort(sx[k, a]); k = k[q]; v = sx[k, a]; g = np.cumsum(np.r_[0, np.diff(v) > .6]); k = k[g == g[np.flatnonzero(k == s0)[0]]]
            if not mel or len(k) > mel[0]: mel = (len(k), k)
        if not mel or mel[0] < 2: vivo[ids[s0]] = False; continue
        k = mel[1]; vivo[ids[k]] = False; Q = B[k]
        m = Q[:, :2].mean(0); u = np.linalg.svd(Q[:, :2] - m, full_matrices=False)[2][0]; v = (Q[:, :2] - m) @ u; L_ = np.ptp(v)
        if L_ < .45: continue
        inc = abs(np.polyfit(v, Q[:, 3], 1)[0]) * L_ if len(Q) > 3 else 0; np_ = 1 + int(inc / .8); lim = np.linspace(v.min(), v.max(), np_ + 1)
        for a, b in zip(lim, lim[1:]):
            q = Q[(v >= a - .1) & (v <= b + .1)]
            if len(q) and .4 <= q[:, 3].max() - q[:, 2].min() <= 7: out.append((*(m + u * a), *(m + u * b), q[:, 2].min(), q[:, 3].max()))
    return out
def arame(nome): return modelo(nome, True)
def modelo(nome, so=False):
    f = os.path.join(X, 'modelos', nome + '.npz')
    if not os.path.exists(f) or re.search(r'fire_?esc|firescape|bleacher|porta_cabin|scaff', nome): return []
    cerca = bool(NOME.search(nome) and not NAO.search(nome)) and not VIA; t = []
    with np.load(f, allow_pickle=True) as z:
        me = json.loads(bytes(z['meta'])); mats = me['mats'] if isinstance(me, dict) else me
        for m in mats:
            tx = (m.get('nome') or '').lower()
            if so and not (m.get('alfa') and ARAME.search(tx) and not NTEX.search(tx)): continue
            if VIA and (so or not VIA.search(tx)): continue
            if not VIA and not (cerca or (m.get('alfa') and TEX.search(tx) and not NTEX.search(tx))): continue
            k = f"{m['id']}_pos"
            if k in z.files:
                v = z[k].astype(float)[z[f"{m['id']}_tri"].astype(int)]
                if so or not cerca: n = np.cross(v[:, 1] - v[:, 0], v[:, 2] - v[:, 0]); v = v[np.abs(n[:, 2]) < .5 * np.linalg.norm(n, axis=1)]
                if len(v): t.append(v)
    if not t: return []
    t = np.concatenate(t)
    if len(t) < 6000 and not VIA: return linhas(t)  # viaduto: sempre por quadros, senao o limite de 400 linhas cortava a rampa no meio
    out = []; c = np.floor(t.mean(1)[:, :2] / 16).astype(int)  # modelo grande (quarteirao inteiro com alambrado): por quadros de 16 m; antes era pulado
    for k in np.unique(c, axis=0): q = t[(c == k).all(1)]; out += linhas(q) if len(q) < 9000 else []
    return out
def filtra(a):
    """segmentos novos de um chunk: fora os que ja tem parede no COLIS e os que nao tem chao perto (telhado alheio, enfeite)"""
    ix, iy, ini, tam, L = a; ar_ = np.array([w_ == 2 for _, _, w_ in L])
    with open(os.path.join(R, 'COLIS.DAT'), 'rb') as f: f.seek(ini); d = f.read(tam)
    nb, no = struct.unpack_from('<2H', d); o = 4 + 16 * nb; Ts = []
    for k in range(nb):
        x, z, y, nv, nt, cls, _, pxz, py = struct.unpack_from('<2hf4B2H', d, 4 + 16 * k); v = np.frombuffer(d, '<u4', nv + 1, o); f = np.frombuffer(d, 'u1', nt * 3, o + 4 * nv + 4).reshape(-1, 3); o += 4 * nv + 4 + (3 * nt + 3 & ~3)
        Ts.append(np.column_stack([(v & 1023) * pxz / 4096 + x / 256, (v >> 10 & 4095) * py / 4096 + y, (v >> 22) * pxz / 4096 + z / 256 + T])[f])
    if not Ts: return ix, iy, [], 0., 0.
    t = np.concatenate(Ts); N = np.cross(t[:, 1] - t[:, 0], t[:, 2] - t[:, 0]); chao = np.abs(N[:, 1]) > .6 * np.linalg.norm(N, axis=1); mn, mx = t.min(1), t.max(1); H = np.hypot(N[:, 0], N[:, 2]) + 1e-9
    fica, comp, sem = [], 0., 0.; E = np.array([e for e, _, _ in L], float); y0 = L[0][1]; lo = (y0 - 20 + E[:, 6] * .1)[:, None]; hi = lo + E[:, 5:6] * .05; al = hi - lo; c = np.hypot(E[:, 2] - E[:, 0], E[:, 3] - E[:, 1]) / 8; p_ = np.zeros(len(E), int); s_ = p_.copy()
    for w in np.linspace(0, 1, 5):
        x = ((E[:, 0] + (E[:, 2] - E[:, 0]) * w) / 8)[:, None]; z = ((E[:, 1] + (E[:, 3] - E[:, 1]) * w) / 8)[:, None]
        g = .35; q = ~chao; dentro = (mn[q, 0] - g < x) & (mx[q, 0] + g > x) & (mn[q, 2] - g < z) & (mx[q, 2] + g > z); plano = np.abs((x - t[q, 0, 0]) * N[q, 0] + (z - t[q, 0, 2]) * N[q, 2]) / H[q] < .5
        if VIA:  # em ladeira a caixa do triangulo engana (a lateral da pista parecia parede acima do piso): altura da parede no proprio ponto
            tq = t[q]; lx = np.where(np.abs(N[q, 0]) > np.abs(N[q, 2]), 2, 0); sv = np.take_along_axis(tq, lx[:, None, None].repeat(3, 1), 2)[..., 0]; yv = tq[..., 1]; p0 = np.where(lx == 0, x, z); y0_ = np.full(p0.shape, 1e9); y1_ = np.full(p0.shape, -1e9)
            for i0, i1 in ((0, 1), (1, 2), (2, 0)):
                sa, sb = sv[:, i0], sv[:, i1]; d_ = np.where(np.abs(sb - sa) < 1e-6, 1e-6, sb - sa); u = (np.clip(p0, sv.min(1), sv.max(1)) - sa) / d_; ok = (u >= -.001) & (u <= 1.001); yy = yv[:, i0] + (yv[:, i1] - yv[:, i0]) * u; y0_ = np.where(ok, np.minimum(y0_, yy), y0_); y1_ = np.where(ok, np.maximum(y1_, yy), y1_)
            p_ += (dentro & plano & (y0_ < lo + np.minimum(1.2, al * .8)) & (y1_ > lo + np.minimum(.7, al * .6))).any(1)
        else: p_ += (dentro & plano & (mn[q, 1] < lo + np.minimum(1.2, al * .8)) & (mx[q, 1] > lo + np.minimum(.7, al * .6))).any(1)
        g = 1.; q = chao; s_ += ((mn[q, 0] - g < x) & (mx[q, 0] + g > x) & (mn[q, 2] - g < z) & (mx[q, 2] + g > z) & (lo - 1.6 < mx[q, 1]) & (mn[q, 1] < lo + 1.2)).any(1)
    for k in range(len(E)):
        if s_[k] < 2: continue
        comp += c[k]
        if ar_[k]: fica.append(L[k][0])  # alambrado entra mesmo com parede no COLIS: e por ele que o motor sabe que o carro derruba
        elif p_[k] < 4: fica.append(L[k][0]); sem += c[k]
    return ix, iy, fica, comp, sem
if __name__ == '__main__':
    import multiprocessing as mp, time
    t0 = time.time(); nomes = sorted({o['nome'] for o in I})
    with mp.Pool(6) as p: M = dict(zip(nomes, p.map(modelo, nomes, 8))); W = {k: v for k, v in zip(nomes, p.map(arame, nomes, 8)) if v}
    M = {k: v for k, v in M.items() if v}; print(f'{len(M)} modelos com grade ({sum(1 for k in M if NOME.search(k) and not NAO.search(k))} pelo nome), {time.time() - t0:.0f} s')
    d = open(ent, 'rb').read(); n = struct.unpack_from('<I', d)[0]; o0 = 4 + 16 * n; V = {}; Y0 = {}
    for k in range(n):
        ix, iy, y0, i, q = struct.unpack_from('<2hf2I', d, 4 + 16 * k); Y0[ix, iy] = y0; V[ix, iy] = [struct.unpack_from('<6BH', d, o0 + 8 * j) for j in range(i, i + q)]
    ci = open(os.path.join(R, 'MUNDO.IDX'), 'rb').read(); nc = struct.unpack_from('<i', ci)[0]
    for i in range(nc): a, b, y = struct.unpack_from('<2hf', ci, 32 + 64 * i); Y0.setdefault((a, b), y)
    tem = {}; nant = {k: len(v) for k, v in V.items()}
    def poe(x0, z0, x1, z1, lo, hi, c):
        for w in np.linspace(0, 1, max(2, int(np.hypot(x1 - x0, z1 - z0) / .25) + 1)): tem.setdefault((int((x0 + (x1 - x0) * w) // .5), int((z0 + (z1 - z0) * w) // .5)), []).append((x0 + (x1 - x0) * w, z0 + (z1 - z0) * w, lo, hi))
    for (ix, iy), L in V.items():
        for e in L: lo = Y0[ix, iy] - 20 + (e[6] or e[4]) * .1; poe(ix * T + e[0] / 8, -iy * T - T + e[1] / 8, ix * T + e[2] / 8, -iy * T - T + e[3] / 8, lo, lo + e[5] * .05, 0)
    def coberto(x, z, lo, hi): a, b = int(x // .5), int(z // .5); return any((q[0] - x) ** 2 + (q[1] - z) ** 2 < .2 and q[2] < lo + .9 and q[3] > hi - .7 for da in (-1, 0, 1) for db in (-1, 0, 1) for q in tem.get((a + da, b + db), ()))
    tot = novo = 0; mt = mn = 0.; por = collections.Counter(); visto = set()
    for o in I:
        L = M.get(o['nome'])
        if not L: continue
        k_ = (o['nome'], *np.round(o['pos'], 1))
        if k_ in visto: continue
        visto.add(k_); Q = rot(o['quat'])
        for ax, ay, bx, by, lo, hi in L:
            a, b, c = (Q @ np.array(v) + o['pos'] for v in ((ax, ay, lo), (bx, by, lo), (ax, ay, hi)))
            if c[2] - a[2] < .4 * (hi - lo): continue  # tombada
            x0, z0, x1, z1 = a[0] + 150, 575 - a[1], b[0] + 150, 575 - b[1]; c_ = np.hypot(x1 - x0, z1 - z0)
            if c_ < .4: continue
            m = max(2, int(c_ / .4) + 1); w = np.linspace(0, 1, m); falta = [not coberto(x0 + (x1 - x0) * q, z0 + (z1 - z0) * q, a[2] + (b[2] - a[2]) * q, a[2] + (b[2] - a[2]) * q + c[2] - a[2]) for q in w]; tot += 1; mt += c_; f_ = sum(falta) / m; mn += c_ * f_
            if f_ < .3: continue
            por[o['nome']] += 1
            i0, i1 = falta.index(True), m - 1 - falta[::-1].index(True); w0, w1 = w[max(0, i0 - 1)], w[min(m - 1, i1 + 1)]
            cortes = sorted({w0, w1} | {q for e0, e1 in ((x0, x1), (z0, z1)) if abs(e1 - e0) > 1e-6 for g in range(int(np.floor(min(e0, e1) / T)), int(np.floor(max(e0, e1) / T)) + 2) for q in [(g * T - e0) / (e1 - e0)] if w0 < q < w1} | set(np.linspace(w0, w1, 1 + int(abs(b[2] - a[2]) * (w1 - w0) / .7) + 1)))
            for p, q in zip(cortes, cortes[1:]):
                xa, za, xb, zb = x0 + (x1 - x0) * p, z0 + (z1 - z0) * p, x0 + (x1 - x0) * q, z0 + (z1 - z0) * q; ix, iy = int(np.floor((xa + xb) / 2 / T)), int(np.floor(-(za + zb) / 2 / T)); lo_ = a[2] + min((b[2] - a[2]) * p, (b[2] - a[2]) * q)
                if (ix, iy) not in Y0 or np.hypot(xb - xa, zb - za) < .15: continue
                e = [int(np.clip(round(v * 8), 0, 255)) for v in (xa - ix * T, za + iy * T + T, xb - ix * T, zb + iy * T + T)]; al = c[2] - a[2]
                if VIA and al > 1.2: lo_ += al - 1.2; al = 1.2  # so o guarda-corpo, sem a lateral da pista embaixo dele
                pe = int(np.clip(round((lo_ - Y0[ix, iy] + 20) * 10), 1, 65535))
                V.setdefault((ix, iy), []).append((*e, min(pe, 255), int(np.clip(round(al * 20), 8, 255)), pe)); poe(xa, za, xb, zb, lo_, lo_ + al, 1); novo += 1
    print(f'{tot} linhas de cerca no mapa ({mt / 1000:.1f} km); sem colisao antes: {mn / 1000:.1f} km ({100 * mn / max(mt, 1):.0f}%); {novo} segmentos novos'); print(por.most_common(40))
    if VIA:  # longe da faixa por onde se dirige: nada de parede no meio da rua
        ru = open(os.path.join(R, 'RUAS.DAT'), 'rb').read(); nn, nl = struct.unpack_from('<2I', ru); N_ = np.frombuffer(ru, np.dtype([('p', '<i2', 3), ('n', '<u2'), ('i', '<u4')]), nn, 16); lg = np.frombuffer(ru, '<u2', nl, 16 + 12 * nn); P_ = N_['p'] / [4, 4, 16]; de = np.repeat(np.arange(nn), N_['n'] & 0x7fff); pa = np.concatenate([lg[i:i + (q & 0x7fff)] for i, q in zip(N_['i'], N_['n'])]); A_, B_ = P_[de], P_[pa]; perto_ = 0
        for (ix, iy), v in V.items():
            q0 = nant.get((ix, iy), 0)
            if len(v) == q0: continue
            ox, oz = ix * T, -iy * T - T; s_ = (np.minimum(A_[:, 0], B_[:, 0]) < ox + T + 5) & (np.maximum(A_[:, 0], B_[:, 0]) > ox - 5) & (np.minimum(A_[:, 1], B_[:, 1]) < oz + T + 5) & (np.maximum(A_[:, 1], B_[:, 1]) > oz - 5); a_, b_ = A_[s_], B_[s_]; f_ = v[:q0]
            for e in v[q0:]:
                y = Y0[ix, iy] - 20 + e[6] * .1; ok = True
                for w in np.linspace(0, 1, 5):
                    x, z = ox + (e[0] + (e[2] - e[0]) * w) / 8, oz + (e[1] + (e[3] - e[1]) * w) / 8; d_ = b_ - a_; t = np.clip(((x - a_[:, 0]) * d_[:, 0] + (z - a_[:, 1]) * d_[:, 1]) / (d_[:, 0] ** 2 + d_[:, 1] ** 2 + 1e-9), 0, 1); ds = np.hypot(x - a_[:, 0] - d_[:, 0] * t, z - a_[:, 1] - d_[:, 1] * t); dy = np.abs(a_[:, 2] + d_[:, 2] * t - y)
                    if ((ds < 3.2) & (dy < 3)).any(): ok = False; break
                if ok: f_.append(e)
                else: perto_ += 1
            V[ix, iy] = f_
        print(f'viadutos: {perto_} segmentos perto demais da faixa ficaram de fora')
    # alambrado: segmentos marcados (5o byte = 1; o pe vale nos dois ultimos). As linhas antigas coladas neles saem, para nao testar duas vezes
    if not VIA: V = {k: [e for e in v if not (e[4] == 1 and e[6])] for k, v in V.items()}
    feito = set(); visto = set(); na = tira = 0; ma = 0.; AR = []
    nant = {k: min(nant.get(k, 0), len(v)) for k, v in V.items()}
    for o in I:
        L = W.get(o['nome']); k_ = (o['nome'], *np.round(o['pos'], 1))
        if not L or k_ in visto: continue
        visto.add(k_); Q = rot(o['quat'])
        for ax, ay, bx, by, lo, hi in L:
            a, b, c = (Q @ np.array(v) + o['pos'] for v in ((ax, ay, lo), (bx, by, lo), (ax, ay, hi))); al = c[2] - a[2]
            if al < .9 or al < .4 * (hi - lo): continue
            x0, z0, x1, z1 = a[0] + 150, 575 - a[1], b[0] + 150, 575 - b[1]
            if np.hypot(x1 - x0, z1 - z0) < .4: continue
            c4 = (round(x0 * 2), round(z0 * 2), round(x1 * 2), round(z1 * 2), round(a[2]))
            if c4 in feito: continue
            feito.add(c4); cortes = sorted({0., 1.} | {q for e0, e1 in ((x0, x1), (z0, z1)) if abs(e1 - e0) > 1e-6 for g in range(int(np.floor(min(e0, e1) / T)), int(np.floor(max(e0, e1) / T)) + 2) for q in [(g * T - e0) / (e1 - e0)] if 0 < q < 1} | set(np.linspace(0, 1, 1 + int(abs(b[2] - a[2]) / .7) + 1)))
            for p, q in zip(cortes, cortes[1:]):
                xa, za, xb, zb = x0 + (x1 - x0) * p, z0 + (z1 - z0) * p, x0 + (x1 - x0) * q, z0 + (z1 - z0) * q; ix, iy = int(np.floor((xa + xb) / 2 / T)), int(np.floor(-(za + zb) / 2 / T)); lo_ = a[2] + min((b[2] - a[2]) * p, (b[2] - a[2]) * q)
                if (ix, iy) not in Y0 or np.hypot(xb - xa, zb - za) < .15: continue
                e = [int(np.clip(round(v * 8), 0, 255)) for v in (xa - ix * T, za + iy * T + T, xb - ix * T, zb + iy * T + T)]; pe = int(np.clip(round((lo_ - Y0[ix, iy] + 20) * 10), 1, 65535)); s_ = (*e, 1, int(np.clip(round(al * 20), 8, 255)), pe); AR.append((ix, iy, s_)); na += 1; ma += np.hypot(xb - xa, zb - za)
    porC = collections.defaultdict(list)
    for ix, iy, s_ in AR: porC[ix, iy].append(s_)
    for k_, A_ in porC.items():
        def perto(e):
            for w in (.1, .5, .9):
                x, z = (e[0] + (e[2] - e[0]) * w) / 8, (e[1] + (e[3] - e[1]) * w) / 8; ok = False
                for s in A_:
                    ux, uz = (s[2] - s[0]) / 8, (s[3] - s[1]) / 8; l2 = ux * ux + uz * uz + 1e-9; t = np.clip(((x - s[0] / 8) * ux + (z - s[1] / 8) * uz) / l2, 0, 1)
                    if (x - s[0] / 8 - ux * t) ** 2 + (z - s[1] / 8 - uz * t) ** 2 < .09 and abs((e[6] or e[4]) - s[6]) < 12 and e[5] <= s[5] + 12: ok = True; break
                if not ok: return False
            return True
        v = V.get(k_, []); q = nant.get(k_, 0); a_ = [e for e in v[:q] if not perto(e)]; b_ = [e for e in v[q:] if not perto(e)]; tira += len(v) - len(a_) - len(b_); V[k_] = a_ + b_ + A_; nant[k_] = len(a_)
    print(f'alambrado: {len(W)} modelos, {na} segmentos, {ma / 1000:.1f} km; {tira} linhas antigas trocadas')
    pos = {(struct.unpack_from('<2h', ci, 32 + 64 * i)): i for i in range(nc)}; cx = open(os.path.join(R, 'COLIS.IDX'), 'rb').read(); tar = []; velho = {}
    for (ix, iy), L in V.items(): q = nant.get((ix, iy), 0); velho[ix, iy] = L[:q]; tar += [(ix, iy, *struct.unpack_from('<2I', cx, 8 * pos[ix, iy]), [(e, Y0[ix, iy], 2 if e[4] == 1 else 0) for e in L[q:]])] if L[q:] and (ix, iy) in pos else []
    with mp.Pool(6) as p: rs = p.map(filtra, tar, 16)
    for ix, iy, f_, *_ in rs: velho[ix, iy] = velho[ix, iy] + f_
    V = {k: v for k, v in velho.items() if v}; a_, b_ = sum(r[3] for r in rs), sum(r[4] for r in rs); print(f'com chao perto: {a_ / 1000:.1f} km; {b_ / 1000:.1f} km nao tinham parede nenhuma; {sum(len(r[2]) for r in rs)} segmentos entram')
    cab = b''; ini = 0; corpo = b''
    for (ix, iy), L in V.items(): cab += struct.pack('<2hf2I', ix, iy, Y0[ix, iy], ini, len(L)); ini += len(L); corpo += b''.join(struct.pack('<6BH', *e) for e in L)
    open(saida, 'wb').write(struct.pack('<I', len(V)) + cab + corpo); print(f'GRADES.DAT {(4 + len(cab) + len(corpo)) // 1024} KB, {ini} segmentos, {time.time() - t0:.0f} s')

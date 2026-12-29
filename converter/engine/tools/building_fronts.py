"""Frentes de predio que a reducao da malha furou (r80): a parede estragada sai (APAGA.DAT) e a original do jogo entra no EXTRA, com a porta de verdade.
Uso: building_fronts.py <pasta do GTA IV> <run> <builds/redux>   roda depois do storefronts.py e do newsstands.py; rodar de novo nao muda nada"""
import glob, json, os, struct, sys, numpy as np
AQ = os.path.dirname(os.path.abspath(__file__)); RX = os.path.join(AQ, '..', '..', 'tools', 'redux'); sys.path += [os.path.join(RX, 'read'), os.path.join(RX, 'reduce'), RX]; import png, rage, texture as X
g_, run, REDUX = sys.argv[1:4]; import disc_layout as RZ
fo = open(os.path.join(AQ, 'storefronts.py'), encoding='utf8').read(); L_ = lambda a, p=run: open(os.path.join(p, a), 'rb').read(); exec(fo[fo.index("d = RZ.G['I']"):fo.index("e = L_('EXTRA.IDX'")].replace('if not nv or fl & 6', 'if not nv'))
# modelo do mapa, partes que voltam inteiras, caixa (eixos do jogo), partes do mapa reduzido que saem, portas (modelo, posicao e giro no mapa)
FRENTES = [('sw24build03xxx', (48, 62, 63), (-822.8, 12.5, -319.4, -809.2, 18.6, -318.3), 'cj_ext_door_6', 'jerssave', (2.79761, 4.08072, .944507, 0, 0, -1, 0)),
    ('shitholesave', (), (1045.5, 14.0, 1079.0, 1046.5, 16.9, 1081.0), 'cj_ext_door_17', 'shitholesave', (2.88254, -8.0852, -2.99804, 0, 0, .707107, -.707107)),
    ('qw2_blkcj3_2', (28,), (1426.2, 21.0, 175.4, 1437.0, 24.8, 175.95), None, None, None)]  # China shop of Vlad's mission: only the wall, the door comes with the room
SO = os.environ.get('FRONTS_ONLY')  # one front more in a folder already done
if SO: FRENTES = [f for f in FRENTES if f[0] == SO]
e = L_('EXTRA.IDX'); cab, nx = struct.unpack_from('<2I', e); nt = cab & 0xFFFF; velhas = cab >> 16 & 1023; D = L_('EXTRA.DAT'); B = {}; JA = []; fim = e[8 + 20 * nx:]
if b'FREN' in fim and not SO: sys.exit('frentes ja postas')
for i in range(nx): 
    c, s, t, gg, n = struct.unpack_from('<5I', e, 8 + 20 * i); r_ = (D[s * 2048:s * 2048 + t], gg, n)
    if c in B: JA.append((c, r_))  # an entrance on its own, from an earlier run
    else: B[c] = r_
ap = L_('APAGA.DAT'); A, o = {}, 4
for _ in range(struct.unpack_from('<I', ap)[0]): c, n = struct.unpack_from('<2I', ap, o); A[c] = set(struct.unpack_from(f'<{n}I', ap, o + 8)); o += 8 + 4 * n
I_ = json.load(open(os.path.join(REDUX, 'cru', 'instancias.json'))); I_ = I_ if isinstance(I_, list) else next(v for v in I_.values() if isinstance(v, list)); pad = lambda b: b + b'\0' * (-len(b) % 16); novas = 0
def matriz(c): x, y, z, w = -c['quat'][0], -c['quat'][1], -c['quat'][2], c['quat'][3]; return np.array([[1-2*(y*y+z*z), 2*(x*y-z*w), 2*(x*z+y*w)], [2*(x*y+z*w), 1-2*(x*x+z*z), 2*(y*z-x*w)], [2*(x*z-y*w), 2*(y*z+x*w), 1-2*(x*x+y*y)]])
jogo = lambda p: np.stack([p[..., 0] + 150, p[..., 2], 575 - p[..., 1]], -1)
def textura(a, lado):
    global novas
    a = a[0] if isinstance(a, tuple) else a; h, w = a.shape[:2]; W, H = min(lado, w), min(lado, h)
    a = a[:h // H * H, :w // W * W, :3].reshape(H, h // H, W, w // W, 3).astype(float).mean((1, 3)).astype('u1'); a = np.concatenate([a, np.full((H, W, 1), 255, 'u1')], 2); at, _ = X.paleta(a, 16); co, ix = np.unique(at.reshape(-1, 4), axis=0, return_inverse=True); ix = ix.reshape(H, W).astype('u1'); pal = np.zeros((16, 4), 'u1'); pal[:len(co)] = co; pal[:, 3] = 128
    TX = ntex + 1200 + nt + novas; novas += 1; return TX, pad(struct.pack('<4H8x', TX, W, H, 0) + pal.tobytes() + (ix[:, ::2] | ix[:, 1::2] << 4).tobytes())
for nome, partes, cx, porta, mlo, onde in FRENTES:
    lo, hi = np.array(cx[:3]), np.array(cx[3:]); dentro = lambda V: ((V > lo) & (V < hi)).all((1, 2)); novo = {}
    # originais
    c = next(c for c in I_ if c['nome'] == nome); peca = []  # without parts: only the door
    if partes: q = np.load(os.path.join(REDUX, 'cru', 'modelos', nome + '.npz'), allow_pickle=True); meta = json.loads(q['meta'].tobytes().decode()); peca = []
    for k in partes:
        V = jogo(q[f'{k}_pos'] @ matriz(c).T + c['pos'])[q[f'{k}_tri']]; s = dentro(V); peca.append((V[s], q[f'{k}_uv'][q[f'{k}_tri']][s].astype(float), png.le(os.path.join(REDUX, 'cru', 'texturas', meta['mats'][meta['lods'][0][k]['mat']]['tex'] + '.png')), 128))
    plo = phi = np.full(3, 1e9)
    if porta:
        m_ = next(c for c in I_ if c['nome'] == mlo); ch_ = rage.chave(os.path.join(g_, 'GTAIV.exe')); achou = None
        for f in glob.glob(os.path.join(g_, 'pc', '**', '*.img'), recursive=True):
            im = rage.Img(f, ch_)
            if porta + '.wdr' in im.itens: achou = im; break
        r = rage.Rsc(achou.ler(porta + '.wdr')); dr = rage.drawable(r, 0); TX = dict(rage.texturas(r, dr['txd'])) if dr['txd'] else {}
        for w_ in achou.itens:
            if w_.endswith('.wtd') and any(m['tex'] not in TX for m in dr['lods'][0]):
                t_ = dict(rage.texturas(rage.Rsc(achou.ler(w_)))); TX.update({a: b for a, b in t_.items() if any(m['tex'] == a for m in dr['lods'][0]) and a not in TX})
        pq = 0; pv = []
        for m in dr['lods'][0]:
            if m['tex'] not in TX: print('  sem textura', m['tex']); continue
            a = rage.decodifica(*TX[m['tex']][:3], TX[m['tex']][4], 128, TX[m['tex']][3]); V = jogo((m['pos'] @ matriz(dict(quat=onde[3:])).T + np.array(onde[:3])) @ matriz(m_).T + m_['pos'])[m['tri']]; pv.append(V); peca.append((V, m['uv'][m['tri']].astype(float), a, 128)); pq += len(V)
        pv = np.concatenate(pv).reshape(-1, 3); plo, phi = pv.min(0) - .06, pv.max(0) + .06; print('  porta', pq, 'triangulos', pv.min(0).round(2), pv.max(0).round(2))
    # saem: no mapa, as mesmas texturas da parede dentro da caixa; no EXTRA, a porta reduzida e a parede do corredor que atravessava o vao e tapava a porta
    base = []; saem = 0
    for ix in range(int(lo[0] // T), int(hi[0] // T) + 1):
        for iy in range(int(-hi[2] // T), int(-lo[2] // T) + 1):
            if (ix, iy) not in CH: continue
            i, y0, ey = CH[ix, iy]; st, tam, geo, nl, np_ = ML[i]; b = bloco(st, geo); V, U, C, C2, X_, O = tris(b, np_, y0, ey, ix * T, -iy * T); base.append((V.reshape(-1, 3), C.ravel(), C2.ravel())); N = np.cross(V[:, 1] - V[:, 0], V[:, 2] - V[:, 0]); chao = np.abs(N[:, 1]) > .8 * np.linalg.norm(N, axis=1)
            alvo = [v.reshape(-1, 3) for v, *_ in peca[:len(partes)]]; alvo = np.concatenate(alvo) if alvo else np.full((1, 3), 1e9); s = dentro(V) & ~(chao & (V[..., 1].max(1) < lo[1] + .3)); perto = np.array([np.sqrt(((alvo[None] - V[j][:, None]) ** 2).sum(2)).min(1).max() if s[j] else 9 for j in range(len(V))]); s &= perto < .06  # so o que e vertice da propria parede; lixo, planta e luz ficam
            if not s.any(): continue
            dl = 16 * (RZ.celulas(b, np_, i)[1] - np_); A.setdefault(i, set()).update((int(k) + dl) >> 3 | ((int(v[0]) * 7 ^ int(v[1]) * 131 ^ int(v[2]) * 8209) & 0xFFF) << 20 for k in O[s] for v in [np.frombuffer(b, '<i2', 3, int(k))]); saem += int(s.sum()); print('  saem do mapa', int(s.sum()), dict(zip(*np.unique(X_[s], return_counts=True))))
            if i in B:
                d_, gg, n = B[i]; d_ = bytearray(d_); V, U, C, C2, X_, O = tris(bytes(d_[:gg]), n, y0, ey, ix * T, -iy * T); s = ((V > plo) & (V < phi)).all(2).any(1); alvo_ = np.unique(X_[s], return_counts=True); print('  saem do EXTRA', alvo_)
                for k in O[s]: p0 = d_[k:k + 6]; d_[k + 8:k + 14] = p0; d_[k + 16:k + 22] = p0
                B[i] = (bytes(d_), gg, n)
    bp, bc, bn = (np.concatenate([b[j] for b in base]) for j in range(3)); s = ((bp > lo - 3) & (bp < hi + 3)).all(1); bp, bc, bn = bp[s], bc[s], bn[s]
    meio = lambda c: np.stack([c & 31, c >> 5 & 31, c >> 10 & 31], -1).astype(float)
    for V, U, a, lado in peca:
        tx, tb = textura(a, lado); U = U - np.floor(U.min(1))[:, None]; v = V.reshape(-1, 3); d2 = ((v[:, None] - bp[None]) ** 2).sum(2) + .04; w = 1 / d2 ** 2; w /= w.sum(1, keepdims=True); cor = [np.clip((w @ meio(c)).round(), 0, 31).astype('u2') for c in (bc, bn)]; cor = [(c[:, 0] | c[:, 1] << 5 | c[:, 2] << 10 | 0x8000).reshape(-1, 3) for c in cor]
        ce = V.mean(1); cel = np.column_stack([np.floor(ce[:, 0] / T), np.floor(-ce[:, 2] / T)]).astype(int); esc = max(float(np.abs(U).max()), 1e-3) / 32000
        for ix, iy in np.unique(cel, axis=0).tolist():
            s = (cel == (ix, iy)).all(1); i, y0, ey = CH[ix, iy]; tudo, geo, n = B.get(i, (struct.pack('<I12x', 0), 0, 0)); P = [list(struct.unpack_from('<2H2If', tudo, 16 * j)) for j in range(n)]; nl = sum(p[3] for p in P); Lo = [list(struct.unpack_from('<6f2I', tudo, 16 * n + 32 * j)) for j in range(nl)]; h0 = 16 * n + 32 * nl; Da = tudo[h0:geo]; ntx = struct.unpack_from('<I', tudo, geo)[0]; cauda = tudo[geo + 16:]; V_, U_, cd, cn = V[s], U[s], cor[0][s], cor[1][s]; nb = (len(V_) + 25) // 26; h1 = 16 * (n + 1) + 32 * (nl + nb)
            for l in Lo: l[6] += h1 - h0
            for j in range(0, len(V_), 26):
                g = np.round((V_[j:j + 26].reshape(-1, 3) - [ix * T, y0, -iy * T]) * [512, ey, 512]).clip(-32767, 32767); a_, b_ = g.min(0), g.max(0); Lo.append([*((a_ + b_) / 2), *((b_ - a_) / 2 + 1), h1 + len(Da), len(g)])
                Da += pad(np.column_stack([g, np.zeros(len(g))]).astype('<i2').tobytes()) + pad(np.round(U_[j:j + 26].reshape(-1, 2) / esc).astype('<i2').tobytes()) + pad(cd[j:j + 26].astype('<u2').tobytes()) + pad(cn[j:j + 26].astype('<u2').tobytes())
            P.append([tx, 0, nl, nb, esc]); geo = b''.join(struct.pack('<2H2If', *p) for p in P) + b''.join(struct.pack('<6f2I', *l) for l in Lo) + Da; assert ntx * 1 >= 0; B[i] = (geo + struct.pack('<I12x', ntx + 1) + cauda + tb, len(geo), n + 1)
    print(nome, ': saem', saem, 'triangulos do mapa, voltam', sum(len(p[0]) for p in peca))
# entrances that must never wait for a heavy piece: the Hove Beach door was inside one of 1.3 MB, asked for only from 25 m and often without room in memory. Each becomes a small piece of its own
ENTRADAS = [(1043.6, 13.9, 1078.5, 1046.5, 18.4, 1081.4)]
def separa(i, cx):
    d_, gg, n = B[i]; d_ = bytearray(d_); ix, iy = next(k for k, v in CH.items() if v[0] == i); _, y0, ey = CH[ix, iy]; lo, hi = np.array(cx[:3]), np.array(cx[3:]); P, Lo, Da, usa = [], [], b'', []; g_ = 0
    for j in range(n):
        tx, fl, ini, nl, e_ = struct.unpack_from('<2H2If', d_, 16 * j); q = [[], [], [], []]
        if fl & 6: continue
        for l in range(ini, ini + nl):
            off, nv = struct.unpack_from('<2I', d_, 16 * n + 32 * l + 24); nv -= nv % 3
            if not nv: continue
            qp, qu, qc = (nv * 8 + 15) & ~15, (nv * 4 + 15) & ~15, (nv * 2 + 15) & ~15; v = np.frombuffer(bytes(d_[off:off + nv * 8]), '<i2').reshape(-1, 3, 4); w = v[:, :, :3] / [512, ey, 512.] + [ix * T, y0, -iy * T]; s = ((w > lo) & (w < hi)).all((1, 2))
            if not s.any(): continue
            for a, (o, tp, k) in zip(q, ((off, '<i2', 4), (off + qp, '<i2', 2), (off + qp + qu, '<u2', 1), (off + qp + qu + qc, '<u2', 1))): a.append(np.frombuffer(bytes(d_[o:o + nv * k * 2]), tp).reshape(-1, 3, k)[s])
            for k in np.nonzero(s)[0]: o = off + 24 * int(k); p0 = d_[o:o + 6]; d_[o + 8:o + 14] = p0; d_[o + 16:o + 22] = p0
        if not q[0]: continue
        q = [np.concatenate(a) for a in q]; ini = len(Lo); usa.append(tx); g_ += len(q[0])
        for k in range(0, len(q[0]), 26):
            v = q[0][k:k + 26].reshape(-1, 4)[:, :3].astype(float); a, b = v.min(0), v.max(0); Lo.append([*((a + b) / 2), *((b - a) / 2 + 1), len(Da), len(v)]); Da += b''.join(pad(x[k:k + 26].tobytes()) for x in q)
        P.append((tx, fl, ini, len(Lo) - ini, e_))
    B[i] = (bytes(d_), gg, n); tex, o = {}, gg + 16
    for _ in range(struct.unpack_from('<I', d_, gg)[0]): x, W, H = struct.unpack_from('<3H', d_, o); tex[x] = bytes(d_[o:o + 80 + W * H // 2]); o += 80 + W * H // 2
    h = 16 * len(P) + 32 * len(Lo); usa = sorted(set(usa))
    for l in Lo: l[6] += h
    geo = b''.join(struct.pack('<2H2If', *p) for p in P) + b''.join(struct.pack('<6f2I', *l) for l in Lo) + Da; r = geo + struct.pack('<I12x', len(usa)) + b''.join(tex[x] for x in usa); print('  entrance on its own:', g_, 'triangles,', len(P), 'parts,', len(r) >> 10, 'KB'); return r, len(geo), len(P)
SOLTAS = JA
for cx in [] if SO else ENTRADAS:
    for i in {CH[k][0] for k in ((int(x // T), int(-z // T)) for x in (cx[0], cx[3]) for z in (cx[2], cx[5])) if k in CH and CH[k][0] in B}: SOLTAS.append((i, separa(i, cx)))
out = bytearray(); ind = b''; TODAS = sorted([(i, 0, B[i]) for i in B] + [(i, 1 + k, b) for k, (i, b) in enumerate(SOLTAS) if b[2]])
for i, _, (t, gg, n) in TODAS: ind += struct.pack('<5I', i, len(out) // 2048, len(t), gg, n); out += t + b'\0' * (-len(t) % 2048)
assert velhas + novas < 1024
def grava(a, b): open(os.path.join(run, a + '.n'), 'wb').write(b); os.replace(os.path.join(run, a + '.n'), os.path.join(run, a))
grava('EXTRA.DAT', bytes(out)); grava('EXTRA.IDX', struct.pack('<2I', nt + novas | (velhas + novas) << 16 | (cab >> 31) << 31, len(TODAS)) + ind + (fim if SO else fim[:-4] + b'FREN' + fim[-4:]))  # os bits 16 a 25 dizem quantas texturas vieram depois da do vidro
grava('APAGA.DAT', struct.pack('<I', len(A)) + b''.join(struct.pack('<2I', c, len(v)) + b''.join(struct.pack('<I', x) for x in sorted(v)) for c, v in sorted(A.items())))

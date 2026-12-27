"""BANCA.DAT: a porta da geladeira das bancas de jornal (magkiosk_door) e onde ficam as bancas. O jogo prende a porta com magvendor.sco.
Uso: newsstands.py <pasta do GTA IV> <saida>. u32 n bancas, nv, nt, ntex; n x 12 f32 {porta x, altura, z, rumo, cliente x, z, vendedor x, z, origem x, altura, z, 1 = bm_newskiosk}; nv x 6 f32 {x, y, z, u, v, luz}; nt x u16[4]; texturas"""
import glob, os, struct, sys, numpy as np
sys.path.append(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'tools', 'redux', 'read')); import rage
g, saida = sys.argv[1:3]; k = rage.chave(os.path.join(g, 'GTAIV.exe')); f = glob.glob(os.path.join(g, 'pc', '**', 'st_vend.img'), recursive=True)[0]; im = rage.Img(f, k)
# no espaco da banca (x direita, y fundo): porta (x, y, altura), cliente (x, y), vendedor: numeros do magvendor.sco
TIPO = {rage.jenkins('gb_magkiosk01'): ((-1.395, -.16, .77), (0, -.5), (0, 1.3)), rage.jenkins('bm_newskiosk'): ((-1.68, -.92, 1.142), (-.2, -1.25), (-.2, 0))}
B = []
for x in glob.glob(os.path.join(g, 'pc', 'data', 'maps', '**', '*.img'), recursive=True):
    i_ = rage.Img(x, k)
    for n in i_.itens:
        if not n.endswith('.wpl'): continue
        for p, q, h, *_ in rage.wpl(i_.ler(n)):
            if h not in TIPO: continue
            a = 2 * np.arctan2(q[2], q[3]); c, s = np.cos(a), np.sin(a); mundo = lambda v: (p[0] + c * v[0] - s * v[1] + 150, 575 - (p[1] + s * v[0] + c * v[1])); (px, py, pz), cl, ve = TIPO[h]; mx, mz = mundo((px, py)); b = (mx, p[2] + pz, mz, a, *mundo(cl), *mundo(ve), p[0] + 150, p[2], 575 - p[1], float(h == rage.jenkins('bm_newskiosk')))
            if not any(abs(b[0] - o[0]) + abs(b[2] - o[2]) < 1 for o in B): B.append(b)
r = rage.Rsc(im.ler('magkiosk_door.wdr')); D = rage.drawable(r, 0); TX = dict(rage.texturas(r, D['txd'])) if D['txd'] else {}
for w_ in ('gb_vend.wtd', 'news_vend.wtd', 'bm_newskiosk.wtd', 'iceboxthing.wtd'): TX.update({a: b for a, b in rage.texturas(rage.Rsc(im.ler(w_))).items() if a not in TX})
V, T, nomes, ini = [], [], [], 0
for m in D['lods'][0]:
    vidro = 'glass' in m['tex']
    if vidro: continue  # o vidro nao se ve: o que aparece atras sao as latas
    P = m['pos']; N = np.cross(P[m['tri'][:, 1]] - P[m['tri'][:, 0]], P[m['tri'][:, 2]] - P[m['tri'][:, 0]]); luz = np.full(len(P), .75)
    for t, n in zip(m['tri'], N / (np.linalg.norm(N, axis=1)[:, None] + 1e-9)): luz[t] = .72 + .2 * abs(n[1]) + .12 * n[2]
    if m['tex'] not in nomes: nomes.append(m['tex'])
    V.append(np.column_stack([P[:, 0], P[:, 1], P[:, 2], m['uv'], luz])); T.append(np.column_stack([m['tri'] + ini, np.full(len(m['tri']), nomes.index(m['tex']))])); ini += len(P)
V = np.concatenate(V).astype('<f4'); T = np.concatenate(T).astype('<u2'); out = struct.pack('<4I', len(B), len(V), len(T), len(nomes)) + np.array(B, '<f4').tobytes() + V.tobytes() + T.tobytes(); out += b'\0' * (-len(out) % 16)
for n in nomes:
    a = rage.decodifica(*TX[n][:3], TX[n][4], 64, TX[n][3]) if n in TX else np.full((8, 8, 4), 150, 'u1'); a = a[0] if isinstance(a, tuple) else a; h, w = a.shape[:2]; px = a[..., :3].reshape(-1, 3).astype(float); c = px[np.linspace(0, len(px) - 1, 16).astype(int)].copy()
    for _ in range(12):
        i = ((px[:, None] - c) ** 2).sum(2).argmin(1); c = np.array([px[i == j].mean(0) if (i == j).any() else c[j] for j in range(16)])
    i = ((px[:, None] - c) ** 2).sum(2).argmin(1).astype('u1'); pal = np.column_stack([c.round(), np.full(16, 128)]).astype('u1'); out += struct.pack('<3H10x', 0, w, h) + pal.tobytes() + (i[::2] | i[1::2] << 4).tobytes(); out += b'\0' * (-len(out) % 16)
if len(sys.argv) > 3:  # terceiro argumento: a pasta com MUNDO*.DAT. A malha do mapa destas bancas chega estragada: os triangulos dela saem (APAGA.DAT) e o motor desenha a banca inteira (BANCAM.DAT)
    run = sys.argv[3]; sys.path += [os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'tools', 'redux', 'reduce'), os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'tools', 'redux')]; import disc_layout as RZ
    fo = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'storefronts.py'), encoding='utf8').read(); L_ = lambda a, p=run: open(os.path.join(p, a), 'rb').read(); exec(fo[fo.index("d = RZ.G['I']"):fo.index("e = L_('EXTRA.IDX'")].replace('if not nv or fl & 6', 'if not nv'))  # aqui entram tambem as partes com recorte e vidro
    ap = L_('APAGA.DAT'); A, o = {}, 4
    for _ in range(struct.unpack_from('<I', ap)[0]): c, n = struct.unpack_from('<2I', ap, o); A[c] = set(struct.unpack_from(f'<{n}I', ap, o + 8)); o += 8 + 4 * n
    antes = sum(map(len, A.values()))
    for b in B:
        if not b[11]: continue
        ca, sa = np.cos(b[3]), np.sin(b[3]); txs = set()
        for ix in [k_ for _ in (0, 1) for k_ in range(int(b[8] // T) - 1, int(b[8] // T) + 2)]:
            for iy in range(int(-b[10] // T) - 1, int(-b[10] // T) + 2):
                if (ix, iy) not in CH: continue
                c, y0, ey = CH[ix, iy]; st, tam, geo, nl, np_ = ML[c]
                if not nl: continue
                m_ = bloco(st, geo); V_, _u, _c, _d, X_, O = tris(m_, np_, y0, ey, ix * T, -iy * T)
                if not len(V_): continue
                dx, dy = V_[..., 0] - b[8], b[10] - V_[..., 2]; x, y, z = ca * dx + sa * dy, -sa * dx + ca * dy, V_[..., 1] - b[9]; s = ((x > -2.25) & (x < 2.3) & (y > -1.5) & (y < .85) & (z > -.15) & (z < 2.95)).all(1) & (z.max(1) > .14); txs |= set(X_[s].tolist()); da_ = np.isin(X_, sorted(txs)); grande = np.maximum(np.ptp(x, axis=1), np.ptp(y, axis=1)) > 1; s = s | (da_ & grande & (abs(x) < 2.6).all(1) & (y > -2.6).all(1) & (y < 1).all(1) & (z > .1).all(1) & (z < 2.95).all(1)); dl = 16 * (RZ.celulas(m_, np_, c)[1] - np_)
                A.setdefault(c, set()).update((int(k) + dl) >> 3 | ((int(v[0]) * 7 ^ int(v[1]) * 131 ^ int(v[2]) * 8209) & 0xFFF) << 20 for k in O[s] for v in [np.frombuffer(m_, '<i2', 3, int(k))]); print('  banca em', np.round(b[8:11], 1), 'pedaco', c, 'saem', int(s.sum()))
    open(os.path.join(saida, 'APAGA.DAT'), 'wb').write(struct.pack('<I', len(A)) + b''.join(struct.pack('<2I', c, len(v)) + b''.join(struct.pack('<I', e) for e in sorted(v)) for c, v in sorted(A.items()))); print('APAGA.DAT', antes, '->', sum(map(len, A.values())))
open(os.path.join(saida, 'BANCA.DAT'), 'wb').write(out); print('BANCA.DAT', len(out), 'bytes;', len(B), 'bancas')

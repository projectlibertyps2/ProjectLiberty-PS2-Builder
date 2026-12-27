"""Pecas do mapa que a reducao estragou, repostas na forma original por cima. Uso: patches.py <pasta com EXTRA.DAT/IDX> <pasta com MUNDO.IDX> <builds/redux>
Roda depois do window_glass.py e antes do collision.py. As texturas novas vao depois da do vidro (quantas: bits 16 a 22 da contagem)."""
import json, os, struct, sys, numpy as np
RX = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'tools', 'redux'); sys.path += [os.path.join(RX, 'read'), os.path.join(RX, 'reduce')]; import png, texture as X
saida, MUNDO, REDUX = sys.argv[1:4]
PECAS = [('r_star_mh8', (14, 15))]  # toldos do Superstar Cafe de Algonquin norte
d = open(os.path.join(MUNDO, 'MUNDO.IDX'), 'rb').read(); nch, ntex, T = struct.unpack_from('<3i', d); CH = {}
for i in range(nch): ix, iy, y0, *b = struct.unpack_from('<2h7f', d, 32 + 64 * i); CH[ix, iy] = (i, y0, 64 if b[4] - y0 > 254 else 128)
e = open(os.path.join(saida, 'EXTRA.IDX'), 'rb').read(); cab, nx = struct.unpack_from('<2I', e); nt = cab & 0xFFFF; D = open(os.path.join(saida, 'EXTRA.DAT'), 'rb').read(); B = {}; fim = e[8 + 20 * nx:]
if cab >> 16 & 127: sys.exit('remendos ja postos')
for i in range(nx): c, s, t, gg, n = struct.unpack_from('<5I', e, 8 + 20 * i); B[c] = (D[s * 2048:s * 2048 + t], gg, n)
I_ = json.load(open(os.path.join(REDUX, 'cru', 'instancias.json'))); I_ = I_ if isinstance(I_, list) else next(v for v in I_.values() if isinstance(v, list)); pad = lambda b: b + b'\0' * (-len(b) % 16); novas = 0
for nome, quais in PECAS:
    c = next(c for c in I_ if c['nome'] == nome); q = np.load(os.path.join(REDUX, 'cru', 'modelos', nome + '.npz'), allow_pickle=True); meta = json.loads(q['meta'].tobytes().decode()); x, y, z, w_ = -c['quat'][0], -c['quat'][1], -c['quat'][2], c['quat'][3]
    M = np.array([[1-2*(y*y+z*z), 2*(x*y-z*w_), 2*(x*z+y*w_)], [2*(x*y+z*w_), 1-2*(x*x+z*z), 2*(y*z-x*w_)], [2*(x*z-y*w_), 2*(y*z+x*w_), 1-2*(x*x+y*y)]])
    for k in quais:
        mat = meta['mats'][meta['lods'][0][k]['mat']]; a = png.le(os.path.join(REDUX, 'cru', 'texturas', mat['tex'] + '.png')); a = a[0] if isinstance(a, tuple) else a; a = X.encolhe(a, 128, 128) if min(a.shape[:2]) >= 128 else a[np.arange(128) * a.shape[0] // 128][:, np.arange(128) * a.shape[1] // 128]
        if a.shape[2] == 3: a = np.concatenate([a, np.full((128, 128, 1), 255, 'u1')], 2)
        a = a.copy(); a[..., 3] = 255; at, _ = X.paleta(a, 16); cores, ix_ = np.unique(at.reshape(-1, 4), axis=0, return_inverse=True); ix_ = ix_.reshape(128, 128).astype('u1'); pal = np.zeros((16, 4), 'u1'); pal[:len(cores)] = cores; pal[:, 3] = 128
        TX = ntex + 1200 + nt + novas; novas += 1; tx = struct.pack('<4H8x', TX, 128, 128, 0) + pal.tobytes() + (ix_[:, ::2] | ix_[:, 1::2] << 4).tobytes(); tx += b'\0' * (-len(tx) % 16)
        p, uv, t, co = (q[f'{k}_' + n] for n in ('pos', 'uv', 'tri', 'cor')); p = p.astype(float); N = np.cross(p[t[:, 1]] - p[t[:, 0]], p[t[:, 2]] - p[t[:, 0]]); N /= np.linalg.norm(N, axis=1)[:, None] + 1e-9
        v = (p[t] + N[:, None] * .03) @ M.T + c['pos']; v = np.stack([v[..., 0] + 150, v[..., 2], 575 - v[..., 1]], -1); u = uv[t].astype(float); u = u - np.floor(u.min(1))[:, None]; lz = np.clip(np.round(.62 * 16 + 5 * np.abs(N[:, 2])), 7, 16).astype(int); ce = v.mean(1); cel = np.column_stack([np.floor(ce[:, 0] / T), np.floor(-ce[:, 2] / T)]).astype(int); esc = max(float(np.abs(u).max()), 1e-3) / 32000
        for cx, cy in np.unique(cel, axis=0).tolist():
            if (cx, cy) not in CH: continue
            s = (cel == (cx, cy)).all(1); i, y0, ey = CH[cx, cy]; tudo, geo, n = B.get(i, (struct.pack('<I12x', 0), 0, 0)); P = [list(struct.unpack_from('<2H2If', tudo, 16 * j)) for j in range(n)]; nl = sum(g[3] for g in P); Lo = [list(struct.unpack_from('<6f2I', tudo, 16 * n + 32 * j)) for j in range(nl)]; h0 = 16 * n + 32 * nl; Da = tudo[h0:geo]; cauda = tudo[geo + 16:]; V_, U_, Z_ = v[s], u[s], lz[s]; nb = (len(V_) + 25) // 26; h1 = 16 * (n + 1) + 32 * (nl + nb)
            for l in Lo: l[6] += h1 - h0
            for j in range(0, len(V_), 26):
                g = np.round((V_[j:j + 26].reshape(-1, 3) - [cx * T, y0, -cy * T]) * [512, ey, 512]).clip(-32767, 32767); lo, hi = g.min(0), g.max(0); cz = np.repeat(Z_[j:j + 26], 3); cor = (cz | cz << 5 | cz << 10 | 0x8000).astype('<u2'); Lo.append([*((lo + hi) / 2), *((hi - lo) / 2 + 1), h1 + len(Da), len(g)]); Da += pad(np.column_stack([g, np.zeros(len(g))]).astype('<i2').tobytes()) + pad(np.round(U_[j:j + 26].reshape(-1, 2) / esc).astype('<i2').tobytes()) + pad(cor.tobytes()) * 2
            P.append([TX, 0, nl, nb, esc]); geo = b''.join(struct.pack('<2H2If', *g) for g in P) + b''.join(struct.pack('<6f2I', *l) for l in Lo) + Da; B[i] = (geo + struct.pack('<I12x', n + 1) + cauda + tx, len(geo), n + 1)
        print(nome, k, len(t), 'triangulos', mat['nome'])
out = bytearray(); ind = b''
for i in sorted(B): t, gg, n = B[i]; ind += struct.pack('<5I', i, len(out) // 2048, len(t), gg, n); out += t + b'\0' * (-len(t) % 2048)
for a, b in (('EXTRA.DAT', bytes(out)), ('EXTRA.IDX', struct.pack('<2I', (nt + novas) | novas << 16 | (cab >> 31) << 31, len(B)) + ind + fim)): open(os.path.join(saida, a + '.n'), 'wb').write(b); os.replace(os.path.join(saida, a + '.n'), os.path.join(saida, a))

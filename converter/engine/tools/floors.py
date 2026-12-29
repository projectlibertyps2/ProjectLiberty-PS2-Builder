"""Piso de seguranca nos predios ocos: uma laje 6 cm abaixo da calcada sob cada sala sem chao, para ninguem cair no vazio. Uso: floors.py <pasta com EXTRA.DAT/IDX> <pasta com MUNDO.IDX>
Roda depois do extra.py e antes do collision.py; pode repetir. Onde ja existe chao a laje fica escondida embaixo."""
import os, struct, sys, numpy as np
saida, MUNDO = sys.argv[1:3]
# x0, z0, x1, z1 e altura (eixos do jogo), medidos pelo teste de predios ocos
LAJES = [(-1435, 546, -1404, 574, 8.88), (-1274, -62, -1260, -45, 20.14), (-1249, -910, -1238, -889, 24.19), (-892, -775, -877, -758, 27.83), (-892, -761, -877, -744, 23.44), (-892, -747, -877, -730, 23.39), (-853, -660, -837, -645, 23.09), (-839, -660, -823, -645, 23.07), (-478, 426, -458, 453, 3.75), (-293, 116, -276, 127, 8.87), (-278, -832, -253, -812, 12.78), (-198, -631, -174, -611, 14.22), (-192, 394, -178, 415, 13.7), (-190, -826, -170, -810, 14.22), (-174, -795, -162, -777, 17.58), (-158, -756, -146, -738, 23.54), (-139, -793, -122, -777, 22.72), (-57, -756, -45, -738, 19.34), (-52, -833, -38, -815, 19.37), (-51, -833, -37, -815, 23.91), (-51, -833, -36, -816, 19.37), (-35, -34.8, 2, -9, 13.72), (-26, 207, -10, 218, 13.75), (10, -815, 28, -803, 19.37), (12, 496, 35, 520, 13.72), (27, -795, 39, -777, 19.35), (28, 829, 55, 859, 11.68), (66, 510, 81, 527, 13.71), (201, -724, 222, -700, 19.12), (560, -814, 589, -788, 10.6), (642, -866, 668, -850, 31.59), (662, -825, 675, -805, 13.81), (696, -865, 710, -848, 10.05), (696, -865, 710, -848, 21.83), (751, -932, 767, -916, 23.78), (905, -897, 924, -879, 13.92), (1012, 673, 1039, 701, 4.89), (1095, 818, 1119, 865, 17.24), (1321, 199, 1345, 221, 24.24), (1458, 503, 1472, 520, 31.23), (1514, -57, 1542, -36, 38.12), (1541, 330, 1552, 348, 29.61)]
d = open(os.path.join(MUNDO, 'MUNDO.IDX'), 'rb').read(); nch, ntex, T = struct.unpack_from('<3i', d); CH = {}
for i in range(nch): ix, iy, y0, *b = struct.unpack_from('<2h7f', d, 32 + 64 * i); CH[ix, iy] = (i, y0, 64 if b[4] - y0 > 254 else 128)
e = open(os.path.join(saida, 'EXTRA.IDX'), 'rb').read(); nt, nx = struct.unpack_from('<2I', e); D = open(os.path.join(saida, 'EXTRA.DAT'), 'rb').read(); B = {}
for i in range(nx): c, s, t, g_, n = struct.unpack_from('<5I', e, 8 + 20 * i); B[c] = (D[s * 2048:s * 2048 + t], g_, n)
if len(e) > 8 + 20 * nx or nt >> 31: sys.exit('laje ja posta')
pad = lambda b: b + b'\0' * (-len(b) % 16); rg = np.random.default_rng(3); pal = np.zeros((16, 4), 'u1'); pal[:, :3] = (74 + np.arange(16) * 3)[:, None]; pal[:, 3] = 128
ix_ = np.clip(8 + rg.normal(size=(64, 64)) * 2.4, 0, 15).astype('u1'); TEX = ntex + 1200 + nt; tx = struct.pack('<4H8x', TEX, 64, 64, 0) + pal.tobytes() + (ix_[:, ::2] | ix_[:, 1::2] << 4).tobytes(); tx += b'\0' * (-len(tx) % 16); novos = {}
for x0, z0, x1, z1, h in LAJES:
    for cx in range(int(x0 // T), int(x1 // T) + 1):
        for cy in range(int(-z1 // T), int(-z0 // T) + 1):
            a0, a1, b0, b1 = max(x0, cx * T), min(x1, cx * T + T), max(z0, -cy * T - T), min(z1, -cy * T)
            if (cx, cy) not in CH or a1 - a0 < .5 or b1 - b0 < .5: continue
            for u in np.arange(a0, a1 - .01, 8):
                for v in np.arange(b0, b1 - .01, 8):
                    p, q = min(u + 8, a1), min(v + 8, b1); novos.setdefault((cx, cy), []).append([(u, h, v), (p, h, v), (p, h, q), (u, h, v), (p, h, q), (u, h, q), (u, h, v), (p, h, q), (p, h, v), (u, h, v), (u, h, q), (p, h, q)])
for (cx, cy), Q in novos.items():
    i, y0, ey = CH[cx, cy]; tudo, geo, n = B.get(i, (struct.pack('<I12x', 0), 0, 0)); P = [list(struct.unpack_from('<2H2If', tudo, 16 * k)) for k in range(n)]; nl = sum(p[3] for p in P); Lo = [list(struct.unpack_from('<6f2I', tudo, 16 * n + 32 * k)) for k in range(nl)]; h0 = 16 * n + 32 * nl; Da = tudo[h0:geo]; cauda = tudo[geo + 16:]; h1 = 16 * (n + 1) + 32 * (nl + len(Q))
    for l in Lo: l[6] += h1 - h0
    for q in Q:
        w = np.array(q, float); g = np.round((w - [cx * T, y0, -cy * T]) * [512, ey, 512]).clip(-32767, 32767); lo, hi = g.min(0), g.max(0); uv = np.round(w[:, [0, 2]] % 1024 / 2.5 % 64 / 64 * 32000) ; uv = np.round((w[:, [0, 2]] - w[:, [0, 2]].min(0)) / 2.5 / 4 * 32000); cor = np.full(12, 7 | 7 << 5 | 7 << 10 | 0x8000, '<u2'); Lo.append([*((lo + hi) / 2), *((hi - lo) / 2 + 1), h1 + len(Da), 12])
        Da += pad(np.column_stack([g, np.zeros(12)]).astype('<i2').tobytes()) + pad(uv.astype('<i2').tobytes()) + pad(cor.tobytes()) * 2
    P.append([TEX, 0, nl, len(Q), 4 / 32000]); geo = b''.join(struct.pack('<2H2If', *p) for p in P) + b''.join(struct.pack('<6f2I', *l) for l in Lo) + Da; B[i] = (geo + struct.pack('<I12x', n + 1) + cauda + tx, len(geo), n + 1)
ordem = sorted(B); out = bytearray(); idx = b''
for i in ordem: t, g_, n = B[i]; idx += struct.pack('<5I', i, len(out) // 2048, len(t), g_, n); out += t + b'\0' * (-len(t) % 2048)
open(os.path.join(saida, 'EXTRA.DAT'), 'wb').write(out); open(os.path.join(saida, 'EXTRA.IDX'), 'wb').write(struct.pack('<2I', nt + 1, len(B)) + idx + b'LAJE'); print(len(LAJES), 'lajes em', len(novos), 'pedacos; EXTRA.DAT', len(out) >> 20, 'MB')

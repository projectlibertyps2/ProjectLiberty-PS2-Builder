"""Onde da para andar a pe, pelos nomes dos materiais do chao -> CALCADA.DAT. Uso: sidewalks.py <pasta cru do redux> <saida> [previa.png]
CALCADA.DAT: f32 x0, z0, celula; u32 blocos em x, blocos em z; 12 bytes livres; u32 offset por bloco (0 = vazio); bloco de 128x128 celulas, 2 bits por celula (0 outro, 1 calcada, 2 faixa de pedestre, 3 rua). Eixos do PS2."""
import json, os, re, struct, sys, zlib, numpy as np
S, saida = sys.argv[1], sys.argv[2]; OX, OY, C = -150., 575., .5; X0, Z0, BX, BZ = -2304., -1728., 84, 56; NX, NZ = BX * 128, BZ * 128
CLASSES = [(2, r'pedcross|crosswalk|zebra'), (3, r'road|junc|tarmac|asphalt'), (1, r'pave|pavers|sidewalk|cobble|_path_|curb')]
def classe(n):
    for c, e in CLASSES:
        if re.search(e, n): return c
    return 0
def rot(q):
    x, y, z, w = np.array(q) / np.linalg.norm(q); return np.array([[1-2*(y*y+z*z), 2*(x*y-z*w), 2*(x*z+y*w)], [2*(x*y+z*w), 1-2*(x*x+z*z), 2*(y*z-x*w)], [2*(x*z-y*w), 2*(y*z+x*w), 1-2*(x*x+y*y)]])
G = np.zeros((NZ, NX), 'u1'); H = np.full((NZ, NX), -1e9, 'f4')
for r in json.load(open(os.path.join(S, 'instancias.json'))):
    p = r['pos']
    if not r['folha'] or r['motivo']: continue
    f = os.path.join(S, 'modelos', r['nome'] + '.npz')
    if not os.path.exists(f): continue
    z = np.load(f); me = json.loads(z['meta'].tobytes()); M = rot(r['quat'])
    if not me['lods'] or not me['lods'][0]: continue
    for g in me['lods'][0]:
        c = classe(me['mats'][g['mat']]['nome'].lower() if me['mats'][g['mat']]['nome'] else '')
        if not c: continue
        v = z[f"{g['g']}_pos"][z[f"{g['g']}_tri"]] @ M.T + p
        n = np.cross(v[:, 1] - v[:, 0], v[:, 2] - v[:, 0]); a = np.linalg.norm(n, axis=1)
        for t in v[(a > 1e-6) & (np.abs(n[:, 2]) > .8 * a)]:
            x = (t[:, 0] - OX - X0) / C; y = (-(t[:, 1] - OY) - Z0) / C
            x0, x1, y0, y1 = max(int(x.min()), 0), min(int(x.max()) + 1, NX), max(int(y.min()), 0), min(int(y.max()) + 1, NZ)
            if x0 >= x1 or y0 >= y1: continue
            d = (y[1] - y[2]) * (x[0] - x[2]) + (x[2] - x[1]) * (y[0] - y[2])
            if abs(d) < 1e-9: continue
            gx, gy = np.meshgrid(np.arange(x0, x1) + .5, np.arange(y0, y1) + .5)
            u = ((y[1] - y[2]) * (gx - x[2]) + (x[2] - x[1]) * (gy - y[2])) / d; w = ((y[2] - y[0]) * (gx - x[2]) + (x[0] - x[2]) * (gy - y[2])) / d; k = 1 - u - w
            alt = u * t[0, 2] + w * t[1, 2] + k * t[2, 2]; h = H[y0:y1, x0:x1]; m = (u >= -.02) & (w >= -.02) & (k >= -.02) & (alt > h + (-.04 if c != 1 else 0))
            h[m] = alt[m]; G[y0:y1, x0:x1][m] = c
del H
idx = np.zeros(BX * BZ, '<u4'); corpo = bytearray(); base = 32 + idx.nbytes
for bz in range(BZ):
    for bx in range(BX):
        b = G[bz * 128:bz * 128 + 128, bx * 128:bx * 128 + 128]
        if not b.any(): continue
        idx[bz * BX + bx] = base + len(corpo); q = b.reshape(-1, 4); corpo += (q[:, 0] | q[:, 1] << 2 | q[:, 2] << 4 | q[:, 3] << 6).tobytes()
open(os.path.join(saida, 'CALCADA.DAT'), 'wb').write(struct.pack('<3f2I12x', X0, Z0, C, BX, BZ) + idx.tobytes() + corpo)
print(f'CALCADA.DAT {(base + len(corpo)) // 1024} KB:', {nome: f'{(G == i).sum() * C * C / 1e6:.2f} km2' for i, nome in ((1, 'calcada'), (2, 'faixa'), (3, 'rua'))})

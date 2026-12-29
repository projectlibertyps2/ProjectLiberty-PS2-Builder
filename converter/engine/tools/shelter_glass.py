"""Acha no mapa convertido as texturas de vidro dos abrigos de onibus -> VIDROS.DAT (u32 n; u16 id da textura). Uso: shelter_glass.py <pasta do GTA IV> <pasta com MUNDO.IDX e MUNDO*.DAT>
O conversor do mapa grava vidro como recorte opaco; o jogo desenha as texturas desta lista translucidas e por ultimo."""
import collections, glob, os, re, struct, sys, numpy as np
sys.path.append(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'tools', 'redux', 'read')); import rage
g, saida = sys.argv[1], sys.argv[2]; k = rage.chave(os.path.join(g, 'GTAIV.exe')); N = {rage.jenkins(f'bm_busstop{i}') for i in range(4, 9)} | {rage.jenkins('ec_busstoprus')}; L = []
for p in glob.glob(os.path.join(g, 'pc', 'data', '**', '*.img'), recursive=True):
    try: im = rage.Img(p, k)
    except Exception: continue
    for n in im.itens:
        if not n.endswith('.wpl'): continue
        d = im.ler(n)
        for o in range(0, len(d) - 48, 4):
            if struct.unpack_from('<I', d, o + 28)[0] not in N: continue
            v = struct.unpack_from('<7f', d, o)
            if all(abs(x) < 4000 for x in v) and abs(sum(x * x for x in v[3:]) - 1) < .05: L.append((v[0] + 150, v[2], 575 - v[1]))
I = open(os.path.join(saida, 'MUNDO.IDX'), 'rb').read(); nch, _, T = struct.unpack_from('<3i', I); C, F, cont, cinza = {}, {}, collections.Counter(), set()
for c in range(nch):
    o = 32 + 64 * c; ix, iy, y0 = struct.unpack_from('<2hf', I, o); C[ix, iy] = (y0, struct.unpack_from('<f', I, o + 24)[0], struct.unpack_from('<4I', I, o + 32))
for x, y, z in L:
    q = (int(x // T), int(-z // T))
    if q not in C or not C[q][2][3] & 0xffff: continue
    y0, b4, (setor, tam, geo, c) = C[q]; np_ = c >> 16; f = F.setdefault(setor // 976000, open(os.path.join(saida, f'MUNDO{setor // 976000}.DAT'), 'rb')); f.seek(setor % 976000 * 2048); d = f.read(tam); esc = 64 if b4 - y0 > 254 else 128; S = set()
    for j in range(np_):
        t, fl, l0, ln, _ = struct.unpack_from('<2H2If', d, 16 * j)
        if not fl & 1: continue
        for l in range(l0, l0 + ln):
            a, b, e, mx, _, mz = struct.unpack_from('<6f', d, 16 * np_ + 32 * l)
            if abs(q[0] * T + a / 512 - x) < 2.6 and abs(-q[1] * T + e / 512 - z) < 2.6 and .4 < y0 + b / esc - y < 2.4 and max(mx, mz) / 512 < 2.4: S.add(t)
    for t in S: cont[t] += 1
    o = geo; n = struct.unpack_from('<I', d, o)[0]; o += 16
    for _ in range(n):
        i, w, h = struct.unpack_from('<3H', d, o); pal = np.frombuffer(d, 'u1', 64, o + 16).reshape(16, 4).astype(int); o += (80 + w * h // 2 + 15) & ~15; v = pal[pal[:, 3] > 0]
        if len(v) and (pal[:, 3] == 0).any() and np.ptp(v[:, :3], axis=1).mean() < 34: cinza.add(i)
# vitrines de rua feitas como recorte (recorte serrilhado na tela): viram vidro fosco. So as texturas usadas apenas em chapas chamadas 'glass'
import json; R2 = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'builds', 'redux', 'cru'); dentro, total = collections.Counter(), collections.Counter()
if os.path.exists(os.path.join(R2, 'instancias.json')):
    Ic = json.load(open(os.path.join(R2, 'instancias.json'))); Ic = Ic if isinstance(Ic, list) else next(v for v in Ic.values() if isinstance(v, list)); CX = {}; BB = {}
    for c in Ic:
        n = c['nome'] or ''
        if not re.search('glass', n) or n.startswith(('lod', 'slod')) or not os.path.exists(os.path.join(R2, 'modelos', n + '.npz')): continue
        if n not in BB:
            with np.load(os.path.join(R2, 'modelos', n + '.npz'), allow_pickle=True) as q: pp = [q[k] for k in q.files if k.endswith('_pos')]
            BB[n] = np.concatenate(pp).astype(float) if pp else None
        if BB[n] is None: continue
        x, y, z, w = -c['quat'][0], -c['quat'][1], -c['quat'][2], c['quat'][3]; M = np.array([[1-2*(y*y+z*z), 2*(x*y-z*w), 2*(x*z+y*w)], [2*(x*y+z*w), 1-2*(x*x+z*z), 2*(y*z-x*w)], [2*(x*z-y*w), 2*(y*z+x*w), 1-2*(x*x+y*y)]]); v = BB[n] @ M.T + c['pos']; v = np.stack([v[:, 0] + 150, v[:, 2], 575 - v[:, 1]], 1); lo, hi = v.min(0) - .35, v.max(0) + .35
        for a in range(int(lo[0] // T), int(hi[0] // T) + 1):
            for b in range(int(-hi[2] // T), int(-lo[2] // T) + 1): CX.setdefault((a, b), []).append((lo, hi))
    for q, L2 in CX.items():
        if q not in C or not C[q][2][3] & 0xffff: continue
        y0, b4, (setor, tam, geo, c) = C[q]; np_ = c >> 16; f = F.setdefault(setor // 976000, open(os.path.join(saida, f'MUNDO{setor // 976000}.DAT'), 'rb')); f.seek(setor % 976000 * 2048); d = f.read(geo); esc = 64 if b4 - y0 > 254 else 128
        for j in range(np_):
            t, fl, l0, ln, _ = struct.unpack_from('<2H2If', d, 16 * j)
            if not fl & 1: continue
            for l in range(l0, l0 + ln):
                a, b, e = struct.unpack_from('<3f', d, 16 * np_ + 32 * l); w = np.array([q[0] * T + a / 512, y0 + b / esc, -q[1] * T + e / 512]); total[t] += 1; dentro[t] += any((w > lo).all() and (w < hi).all() for lo, hi in L2)
fosco = sorted(t for t, n in dentro.items() if n >= 2 and n > .7 * total[t]); print('vitrines foscas:', len(fosco), 'texturas')
ids = sorted(t for t, n in cont.items() if n >= 4 and t in cinza); fosco = [t for t in fosco if t not in ids]; open(os.path.join(saida, 'VIDROS.DAT'), 'wb').write(struct.pack(f'<I{len(ids)}H', len(ids), *ids) + bytes(len(ids) % 2 * 2) + struct.pack(f'<I{len(fosco)}H', len(fosco), *fosco)); print('VIDROS.DAT', ids, len(L), 'abrigos')

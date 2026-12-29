"""Vidros foscos e semitransparentes nas fachadas das salas (hospital, lojas, saguoes). Uso: window_glass.py <pasta do GTA IV> <pasta com EXTRA.DAT/IDX> <pasta com MUNDO.IDX> <builds/redux>
Roda depois do floors.py e antes do collision.py. Pega so as chapas de vidro grandes e em pe de cada sala da copia do jogador; a ultima textura do EXTRA passa a ser o vidro (bit 31 da contagem)."""
import glob, json, os, re, struct, sys, numpy as np
g_, saida, MUNDO, REDUX = sys.argv[1:5]; aqui = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'interiors.py'); src = open(aqui, encoding='utf-8').read(); __file__ = aqui; sys.argv = ['x', g_, saida, 'nada']
exec(src[:src.index('TEX = {}')]); i = src.index('def gira('); exec(src[i:src.index('# peca grande', i)]); TEX = {}; i = src.index('def abre('); exec(src[i:src.index('def procura(')])
OB = {}; cur = None
for f_ in glob.glob(os.path.join(g_, 'pc', 'data', 'maps', '**', '*.ide'), recursive=True):
    t_ = open(f_, encoding='latin1').read(); a_ = t_.lower().find('\nmlo')
    if a_ < 0: continue
    for l in t_[a_ + 1:].splitlines()[1:]:
        if l.strip().lower() == 'end': break
        if not l.startswith('\t') and l.count(',') >= 5 and re.match(r'\w', l): cur = l.split(',')[0].strip().lower(); OB.setdefault(cur, [])
        elif cur and l.startswith('\t') and l.count(',') >= 9: OB[cur].append([x.strip() for x in l.split(',')])
MEM = {}
def vidros(n):
    if n in MEM: return MEM[n]
    out = []
    if n + '.wdr' in idx or n + '.wft' in idx:
        try: L = abre(n)[0]
        except Exception: L = []
        out = [m['pos'][m['tri']].astype(float) for m in L if 'glass' in m['shader'] and len(m['tri'])]
    MEM[n] = np.concatenate(out) if out else np.zeros((0, 3, 3)); return MEM[n]
def sala(n):
    out = []
    for o in OB.get(n, []):
        try: q = [float(x) for x in o[1:8]]
        except ValueError: continue
        if abs(sum(x * x for x in q[3:]) - 1) > .1 or re.search('lod|bottle|case|cabinet|table|screen|monitor|tv', o[0].lower()): continue
        t = vidros(o[0].lower())
        if not len(t): continue
        t = t @ gira(q[3:]).T + q[:3]; N = np.cross(t[:, 1] - t[:, 0], t[:, 2] - t[:, 0]); a = np.linalg.norm(N, axis=1) + 1e-9; pe = np.abs(N[:, 2]) / a < .4
        if a[pe].sum() / 2 > 1.0 and np.ptp(t[pe].reshape(-1, 3), axis=0).max() > 1.0: out.append(t[pe])
    return np.concatenate(out) if out else np.zeros((0, 3, 3))
d = open(os.path.join(MUNDO, 'MUNDO.IDX'), 'rb').read(); nch, ntex, T = struct.unpack_from('<3i', d); CH = {}
for i in range(nch): ix, iy, y0, *b = struct.unpack_from('<2h7f', d, 32 + 64 * i); CH[ix, iy] = (i, y0, 64 if b[4] - y0 > 254 else 128)
e = open(os.path.join(saida, 'EXTRA.IDX'), 'rb').read(); nt, nx = struct.unpack_from('<2I', e); D = open(os.path.join(saida, 'EXTRA.DAT'), 'rb').read(); B = {}; fim = e[8 + 20 * nx:]
if nt >> 31: sys.exit('vidros ja postos')
for i in range(nx): c, s, t, gg, n = struct.unpack_from('<5I', e, 8 + 20 * i); B[c] = (D[s * 2048:s * 2048 + t], gg, n)
I_ = json.load(open(os.path.join(REDUX, 'cru', 'instancias.json'))); I_ = I_ if isinstance(I_, list) else next(v for v in I_.values() if isinstance(v, list)); novos = {}; SALA = {}; nv = 0
for c in I_:
    if c.get('motivo') != 'interior (MLO)' or c.get('ide') in ('subwayxr',) or c['nome'] in ('limo', 'safe1', 'ss_submilo01', 'subsmall'): continue
    if c['nome'] not in SALA: SALA[c['nome']] = sala(c['nome'])
    t = SALA[c['nome']]
    if not len(t): continue
    w = t @ gira(c['quat'], -1).T + c['pos']; w = np.stack([w[..., 0] + 150, w[..., 2], 575 - w[..., 1]], -1); ce = w.mean(1); nv += len(w)
    for q, (x, z) in zip(w, np.column_stack([np.floor(ce[:, 0] / T), np.floor(-ce[:, 2] / T)]).astype(int)):
        if (x, z) in CH: novos.setdefault((x, z), []).append(q)
pad = lambda b: b + b'\0' * (-len(b) % 16); rg = np.random.default_rng(9); k = np.zeros((64, 64))
for q, p in ((4, 2.2), (8, 1.6), (16, 1.0)): k += np.kron(rg.normal(size=(q, q)), np.ones((64 // q, 64 // q))) * p
for _ in range(7): k = (k + np.roll(k, 1, 0) + np.roll(k, -1, 0) + np.roll(k, 1, 1) + np.roll(k, -1, 1)) / 5
k += np.repeat(rg.normal(size=(1, 64)), 64, 0) * .7; ix_ = np.clip(8 + k * 1.6, 0, 15).astype('u1'); pal = np.zeros((16, 4), 'u1'); pal[:, :3] = np.array([104, 116, 120]) + np.arange(16)[:, None] * np.array([4, 4, 3.8]); pal[:, 3] = 128
TX = ntex + 1200 + nt; tx = struct.pack('<4H8x', TX, 64, 64, 0) + pal.tobytes() + (ix_[:, ::2] | ix_[:, 1::2] << 4).tobytes(); tx += b'\0' * (-len(tx) % 16)
for (cx, cy), Q in novos.items():
    i, y0, ey = CH[cx, cy]; tudo, geo, n = B.get(i, (struct.pack('<I12x', 0), 0, 0)); P = [list(struct.unpack_from('<2H2If', tudo, 16 * j)) for j in range(n)]; nl = sum(p[3] for p in P); Lo = [list(struct.unpack_from('<6f2I', tudo, 16 * n + 32 * j)) for j in range(nl)]; h0 = 16 * n + 32 * nl; Da = tudo[h0:geo]; cauda = tudo[geo + 16:]
    blocos_ = [np.concatenate(Q[j:j + 26]) for j in range(0, len(Q), 26)]; h1 = 16 * (n + 1) + 32 * (nl + len(blocos_))
    for l in Lo: l[6] += h1 - h0
    for w in blocos_:
        q = np.round((w - [cx * T, y0, -cy * T]) * [512, ey, 512]).clip(-32767, 32767); lo, hi = q.min(0), q.max(0); u = np.abs(w[:, 0] - w[:, 0].min()) + np.abs(w[:, 2] - w[:, 2].min()); uv = np.round(np.column_stack([u, w[:, 1] - w[:, 1].min()]) / 3.2 / 16 * 32000).clip(-32000, 32000); cor = np.full(len(w), 15 | 15 << 5 | 15 << 10 | 0x8000, '<u2')
        Lo.append([*((lo + hi) / 2), *((hi - lo) / 2 + 1), h1 + len(Da), len(w)]); Da += pad(np.column_stack([q, np.zeros(len(w))]).astype('<i2').tobytes()) + pad(uv.astype('<i2').tobytes()) + pad(cor.tobytes()) * 2
    P.append([TX, 0, nl, len(blocos_), 16 / 32000]); geo = b''.join(struct.pack('<2H2If', *p) for p in P) + b''.join(struct.pack('<6f2I', *l) for l in Lo) + Da; B[i] = (geo + struct.pack('<I12x', n + 1) + cauda + tx, len(geo), n + 1)
out = bytearray(); ind = b''
for i in sorted(B): t, gg, n = B[i]; ind += struct.pack('<5I', i, len(out) // 2048, len(t), gg, n); out += t + b'\0' * (-len(t) % 2048)
open(os.path.join(saida, 'EXTRA.DAT'), 'wb').write(out); open(os.path.join(saida, 'EXTRA.IDX'), 'wb').write(struct.pack('<2I', (nt + 1) | 1 << 31, len(B)) + ind + fim); print('vidros:', nv, 'triangulos em', len(novos), 'pedacos; salas com vidro', sum(len(v) > 0 for v in SALA.values()), '; hospital', len(SALA.get('hospmilo01', [])))

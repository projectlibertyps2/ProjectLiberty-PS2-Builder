"""The objects the missions create (bricks, boxes, barriers, doors...) -> small models for MPEDS.DAT.   Use: objects.py <GTA IV folder> <work folder>
One file <name>.OBJ for each: u32 {vertices, triangles, textures, triangles of the original}, f32 box[6], u32 0, 0; vertices {f32 pos[3], uv[2]}; triangles {u16 v[3], texture}, aligned to 16; textures TexD of 64 x 64, 16 colours.
Same reducer as engine/tools/weapons.py. Used by people.py; the names come from the scripts (resources.py)."""
import glob, os, re, struct, subprocess, sys, tempfile, numpy as np
HERE = os.path.dirname(os.path.abspath(__file__)); RX = os.path.join(HERE, '..', 'redux'); sys.path[:0] = [HERE, os.path.join(RX, 'read'), os.path.join(RX, 'reduce')]
import rage, resources, texture as X
SRC = open(os.path.join(HERE, '..', '..', 'engine', 'tools', 'weapons.py'), encoding='utf-8').read(); REDUCER = re.search(r'REDUTOR = r"""\n(.*?)"""', SRC, re.S).group(1)
def triangles(n, size): return n if n <= 60 else int(min(n, max(60, min(420, 110 + 90 * size))))
def build(game, names, work):
    """names: {model: texture dictionary}; returns the ones that could not be made"""
    os.makedirs(work, exist_ok=True); key = rage.chave(os.path.join(game, 'GTAIV.exe')); where = {}; bad = {}; ent = {}; meta = {}
    todo = {n: t for n, t in names.items() if not os.path.exists(os.path.join(work, n + '.OBJ'))}
    if not todo: return bad
    for f in glob.glob(os.path.join(game, 'pc', '**', '*.img'), recursive=True):
        try: im = rage.Img(f, key)
        except Exception: continue
        for x in im.itens:
            if x.endswith(('.wdr', '.wft', '.wtd', '.wdd')): where.setdefault(x, im)
    for n, txd in todo.items():
        try:
            ext = '.wdr' if n + '.wdr' in where else '.wft'
            if n + ext not in where: bad[n] = 'no model in the game files'; continue
            r = rage.Rsc(where[n + ext].ler(n + ext)); D = rage.drawable(r) if ext == '.wdr' else rage.fragmento(r); T = {}
            if D['txd']: T.update(rage.texturas(r, D['txd']))
            if txd + '.wtd' in where:
                for k, v in rage.texturas(rage.Rsc(where[txd + '.wtd'].ler(txd + '.wtd'))).items(): T.setdefault(k, v)
            ms = [m for m in next(l for l in D['lods'] if l) if len(m['tri'])]
            miss = [m['tex'] for m in ms if m['tex'] not in T]
            if miss and len(miss) == len(ms):
                if not T: bad[n] = f'no texture {miss[:3]}'; continue
            tn = [m['tex'] if m['tex'] in T else next(iter(T)) for m in ms]; L = list(dict.fromkeys(tn))
            if len(L) > 4: # four pictures at most: the ones of most triangles
                q = {}
                for t, m in zip(tn, ms): q[t] = q.get(t, 0) + len(m['tri'])
                L = sorted(q, key=lambda t: -q[t])[:4]; tn = [t if t in L else L[0] for t in tn]
            off = np.cumsum([0] + [len(m['pos']) for m in ms[:-1]]); P = np.concatenate([m['pos'] for m in ms]); tri = np.concatenate([m['tri'].astype(int) + o for m, o in zip(ms, off)])
            ent.update({n + '|p': P, n + '|uv': np.concatenate([m['uv'] for m in ms]), n + '|t': tri, n + '|m': np.concatenate([np.full(len(m['tri']), L.index(t)) for m, t in zip(ms, tn)]), n + '|alvo': triangles(len(tri), float(np.ptp(P, 0).max()))}); meta[n] = [T[t] for t in L], len(tri)
        except Exception as e: bad[n] = f'{type(e).__name__}: {e}'
    if meta:
        blender = os.path.abspath(os.path.join(os.path.dirname(sys.executable), '..', '..', '..', 'blender.exe'))
        with tempfile.TemporaryDirectory() as tmp:
            a, b, s = (os.path.join(tmp, x) for x in ('in.npz', 'out.npz', 'reducer.py')); np.savez(a, **ent); open(s, 'w').write(REDUCER); r = subprocess.run([blender, '-b', '--factory-startup', '-P', s, '--', a, b], stdin=subprocess.DEVNULL, capture_output=True, text=True)
            if not os.path.exists(b): sys.exit('Blender did not reduce the objects:\n' + r.stdout[-1500:] + r.stderr[-1500:])
            with np.load(b) as z: M = {x: z[x] for x in z.files}
    for n, (tex, was) in meta.items():
        p, uv, t = (M[n + '|' + x] for x in ('p', 'uv', 't'))
        if not len(t): bad[n] = 'empty after the reduction'; continue
        d = struct.pack('<4I6f2I', len(p), len(t), len(tex), was, *p.min(0), *p.max(0), 0, 0) + np.column_stack([p, uv]).astype('<f4').tobytes() + t.astype('<u2').tobytes(); d += b'\0' * (-len(d) % 16)
        for w, h, f, lv, data in tex:
            a = X.encolhe(rage.decodifica(w, h, f, data, 256, lv), 64, 64)
            if a.shape[2] == 3: a = np.concatenate([a, np.full((64, 64, 1), 255, 'u1')], 2)
            a = a.copy(); a[..., 3] = np.where(a[..., 3] < 90, 0, 255); at, _ = X.paleta(a, 16); c, ix = np.unique(at.reshape(-1, 4), axis=0, return_inverse=True); ix = ix.reshape(64, 64).astype('u1'); pal = np.zeros((16, 4), 'u1'); pal[:len(c)] = c; pal[:, 3] = np.where(pal[:, 3] < 128, 0, 128)
            d += struct.pack('<4H8x', 0, 64, 64, 0) + pal.tobytes() + (ix[:, ::2] | ix[:, 1::2] << 4).tobytes(); d += b'\0' * (-len(d) % 16)
        open(os.path.join(work, n + '.OBJ'), 'wb').write(d); print(n, was, '->', len(t), 'triangles', len(tex), 'textures', len(d) >> 10, 'KB', p.min(0).round(2), p.max(0).round(2))
    return bad
def wanted(game):
    import pack, sco
    I = sco.images(game)['iv']; M = resources.models(game); W = {}; H = {v[1]: v[2] for v in M.values() if v[0] == 'object'}
    for s in pack.reach(I, pack.order()).values():
        r = resources.scan(s, M)
        for o in r['object']: W[o] = H.get(o, '')
        for _, n, a in s.ops():  # small models are created by number, sometimes kept in a variable first
            if n == 'push' and a[0] & 0xffffffff in M and M[a[0] & 0xffffffff][0] == 'object': W[M[a[0] & 0xffffffff][1]] = M[a[0] & 0xffffffff][2]
    return W
if __name__ == '__main__': W = wanted(sys.argv[1]); print(len(W), 'objects'); print('not made:', build(sys.argv[1], W, sys.argv[2]))

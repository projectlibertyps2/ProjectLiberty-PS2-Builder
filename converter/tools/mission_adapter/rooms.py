"""Rooms of the interiors the missions go into, by the names the original scripts use -> ROOMS.DAT. Use: rooms.py <GTA IV folder> <output folder>
The scripts ask in which room of an interior somebody is; every interior of the map keeps its rooms as boxes with a name.
ROOMS.DAT: 'ROOM', u32 places, u32 rooms, u32 0; places {f32 x, y, z, cos, sin; u16 first, count; u32 name of the interior; u32 room of the engine made for the missions, or 0} (map axes of the game); rooms {u32 name; s16 x0, x1, y0, y1, z0, z1 in centimetres} (axes of the interior)."""
import glob, math, os, re, struct, sys, numpy as np
sys.path[:0] = [os.path.dirname(os.path.abspath(__file__)), os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'redux', 'read')]
import pack, rage, sco
sys.path.append(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'engine', 'tools')); import scene_table
J = rage.jenkins
def interiors(game):
    """name -> its rooms [(name, max xyz, min xyz)]"""
    o = {}
    for p in glob.glob(os.path.join(game, 'pc', 'data', 'maps', '**', '*.ide'), recursive=True):
        m = re.search(r'(?im)^mlo\s*$(.*?)^end', open(p, encoding='latin1').read(), re.S); cur = room = None
        for l in m.group(1).split('\n') if m else ():
            c = [x.strip() for x in l.split(',')]
            if l and not l[0].isspace() and len(c) > 5 and re.match('[a-z]', l, re.I): cur = c[0].lower(); o.setdefault(cur, []); room = False
            elif l.strip().lower() == 'mloroomstart': room = True
            elif l.strip().lower() in ('mloportalstart', 'mloend'): room = False
            elif room and cur and len(c) >= 10 and re.match('[a-z]', c[0], re.I): o[cur].append((c[0], [float(x) for x in c[3:6]], [float(x) for x in c[6:9]]))
    return o
def places(game, names):
    """every place of the map where one of these interiors stands: (name, x, y, z, quaternion)"""
    H = {J(n): n for n in names}; K = rage.chave(os.path.join(game, 'GTAIV.exe')); want = np.array(list(H), 'u4'); L = []
    F = [open(p, 'rb').read() for p in glob.glob(os.path.join(game, 'pc', 'data', 'maps', '**', '*.wpl'), recursive=True)]
    for p in glob.glob(os.path.join(game, 'pc', 'data', 'maps', '**', '*.img'), recursive=True):
        try: im = rage.Img(p, K)
        except Exception: continue
        F += [im.ler(n) for n in im.itens if n.endswith('.wpl')]
    for d in F:
        a = np.frombuffer(d[:len(d) // 4 * 4], '<u4')
        for i in np.nonzero(np.isin(a, want))[0]:
            if i < 7: continue
            v = struct.unpack_from('<7f', d, int(i - 7) * 4)
            if all(abs(x) < 4000 for x in v) and abs(v[2]) < 500 and abs(sum(x * x for x in v[3:]) - 1) < .05: L.append((H[int(a[i])], v))
    return L
def spots(game):
    """the coordinates written in the missions"""
    P = set(); I = sco.images(game)['iv']
    for s in pack.reach(I, pack.order()).values():
        v = []
        for _, o, a in s.ops():
            if o == 'pushf': v.append(a[0])
            elif o == 'fneg' and v: v[-1] = -v[-1]
            else:
                P |= {(round(a_), round(b_), round(c_)) for a_, b_, c_ in zip(v, v[1:], v[2:]) if abs(a_) > 30 and abs(b_) > 20}
                if o == 'native' or len(v) > 40: v = []
    return np.array(sorted(P), float)
def main(game, out):
    M = interiors(game); C = spots(game); b, r, n, k = b'', b'', 0, 0; seen = set()
    for name, v in places(game, M):
        key = (name, *(round(x) for x in v[:3])); R = [x for x in M[name] if x[0].lower() != 'limbo']
        if key in seen or not R: continue
        a = 2 * math.atan2(v[5], v[6]); c, s = math.cos(a), math.sin(a); d = C - np.array(v[:3]); lx, ly = c * d[:, 0] + s * d[:, 1], -s * d[:, 0] + c * d[:, 1]
        if not any(((lx > mn[0] - 1) & (lx < mx[0] + 1) & (ly > mn[1] - 1) & (ly < mx[1] + 1) & (d[:, 2] > mn[2] - 2) & (d[:, 2] < mx[2] + 2)).any() for _, mx, mn in R): continue
        seen.add(key); b += struct.pack('<5f2H2I', *v[:3], c, s, k, len(R), J(name), next((q for q, m in scene_table.MISSION.items() for i, p in m[1] if i == name and math.dist(p, v[:3]) < 1), 0)); n += 1; k += len(R)
        for x, mx, mn in R: r += struct.pack('<I6h', J(x.lower()), *(int(max(-32000, min(32000, q * 100))) for i in range(3) for q in (mn[i], mx[i])))
    open(os.path.join(out, 'ROOMS.DAT'), 'wb').write(struct.pack('<4s3I', b'ROOM', n, k, 0) + b + r); print('ROOMS.DAT', n, 'interiors', k, 'rooms', len(b) + len(r) + 16, 'bytes', sorted({x[0] for x in seen}))
if __name__ == '__main__': main(*sys.argv[1:3])

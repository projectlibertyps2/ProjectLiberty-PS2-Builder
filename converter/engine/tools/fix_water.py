"""r85: lakes with a real bottom, and no parked cars on the sea.
Usage: fix_water.py <folder with MUNDO.*, COLIS.*, RUAS.DAT> <builds/redux> <output folder>
1. RUAS.DAT: parking spots with nothing solid under them (the list of the game also has boat moorings) are dropped.
2. COLIS.DAT: the surface of raised lakes and fountains stops being solid where the map has a bottom below it. Blocks and objects keep their numbers.
3. LAGOS.DAT: u32 count; per lake 5 x f32 {surface height, x0, x1, z0, z1}. The game uses it to float, swim and stop engines."""
import json, os, struct, sys, numpy as np
from collision import R, X, SETP, le_idx
out = sys.argv[3]; T, C = le_idx(); CH = {(c[0], c[1]): c for c in C}; F, MESH = {}, {}
def mesh(ix, iy):
    k = (ix, iy)
    if k in MESH: return MESH[k]
    MESH[k] = None; c = CH.get(k)
    if c is None: return None
    y0, b, (sector, size, geo, nl, np_) = c[2], c[3:9], c[9]
    if not nl: return None
    q = sector // SETP; f = F.setdefault(q, None) or open(os.path.join(R, f'MUNDO{q}.DAT'), 'rb'); F[q] = f; f.seek(sector % SETP * 2048); d = f.read(geo); ey = 64 if b[4] - y0 > 254 else 128; A = []
    for j in range(np_):
        tex, fl, ini, n = struct.unpack_from('<2H2I', d, 16 * j)
        if fl & 14: continue
        for l in range(ini, ini + n): o, m = struct.unpack_from('<2I', d, 16 * np_ + 32 * l + 24); v = np.frombuffer(d, '<i2', m * 4, o).reshape(-1, 4)[:, :3]; A.append(v[:len(v) // 3 * 3].reshape(-1, 3, 3))
    if A: t = np.concatenate(A) / [512, ey, 512] + [ix * T, y0, -iy * T]; MESH[k] = (t, t.min(1), t.max(1))
    return MESH[k]
def ray(x, z):
    """heights of every surface of the map at one point"""
    out = []; cx, cz = int(np.floor(x / T)), int(np.floor(-z / T))
    for a in (-1, 0, 1):
        for b in (-1, 0, 1):
            m = mesh(cx + a, cz + b)
            if m is None: continue
            t, lo, hi = m; i = np.flatnonzero((lo[:, 0] <= x) & (hi[:, 0] >= x) & (lo[:, 2] <= z) & (hi[:, 2] >= z)); t = t[i]
            if not len(t): continue
            p = t[:, :, [0, 2]] - [x, z]; c = [p[:, k, 0] * p[:, (k + 1) % 3, 1] - p[:, k, 1] * p[:, (k + 1) % 3, 0] for k in range(3)]; w = c[0] + c[1] + c[2]
            s = (((c[0] >= 0) & (c[1] >= 0) & (c[2] >= 0)) | ((c[0] <= 0) & (c[1] <= 0) & (c[2] <= 0))) & (abs(w) > 1e-4); out += ((c[1] * t[:, 0, 1] + c[2] * t[:, 1, 1] + c[0] * t[:, 2, 1])[s] / w[s]).tolist()
    return out
def save(name, data):
    p = os.path.join(out, name)
    if os.path.exists(p): os.remove(p)  # may be a hard link: never written in place
    open(p, 'wb').write(data)
water = [np.array(q, float) for q in json.load(open(os.path.join(X, 'cru', 'agua.json')))]; water = [(q[0, 2], q[:, 0].min() + 150, q[:, 0].max() + 150, 575 - q[:, 1].max(), 575 - q[:, 1].min()) for q in water]; os.makedirs(out, exist_ok=True)
is_water = lambda x, z, y: any(abs(y - w[0]) < .07 and w[1] - .5 <= x <= w[2] + .5 and w[3] - .5 <= z <= w[4] + .5 for w in water)
# 1. parking
d = open(os.path.join(R, 'RUAS.DAT'), 'rb').read(); nn, nl, nv, ns = struct.unpack_from('<4I', d); a = 16 + 12 * nn + 2 * nl
while a % 4 and len(d) - a > nv * 8 + ns * 8: a += 1
V = np.frombuffer(d, '<i2', nv * 4, a).reshape(-1, 4); keep = np.ones(nv, bool)
for i in np.lexsort((V[:, 1] // 128, V[:, 0] // 128)):
    x, z, y = V[i, 0] / 4, V[i, 1] / 4, V[i, 2] / 16
    if len(MESH) > 60: MESH.clear()
    keep[i] = any(y - 4 < h < y + 1.5 and not is_water(x, z, h) for h in ray(x, z))
gone = V[~keep]; save('RUAS.DAT', struct.pack('<4I', nn, nl, int(keep.sum()), ns) + d[16:a] + V[keep].tobytes() + d[a + 8 * nv:]); print(f'{nv} parking spots, {len(gone)} without ground dropped ({int((abs(gone[:, 2]) < 16).sum())} at sea level)')
# 2. lakes
ci = np.fromfile(os.path.join(R, 'COLIS.IDX'), '<u4').reshape(-1, 2); D = bytearray(open(os.path.join(R, 'COLIS.DAT'), 'rb').read()); lakes, opened, solid = [], 0, 0; used = set()
for y, x0, x1, z0, z1 in water:
    if abs(y) < .05: continue
    n0 = opened
    for i, c in enumerate(C):
        cx0, cz1 = c[0] * T, -c[1] * T
        if cx0 > x1 + 1 or cx0 + T < x0 - 1 or cz1 < z0 - 1 or cz1 - T > z1 + 1: continue
        o, t = map(int, ci[i]); nb, no = struct.unpack_from('<2H', D, o); p = o + 4 + 16 * nb; end = o + t - 16 * no; parts = []; dirty = False
        for k in range(nb):
            h = o + 4 + 16 * k; bx, bz, by, nvt, nt, cls, _, pxz, py = struct.unpack_from('<2hf4B2H', D, h); v = np.frombuffer(bytes(D[p:p + 4 * (nvt + 1)]), '<u4'); f = np.frombuffer(bytes(D[p + 4 * (nvt + 1):p + 4 * (nvt + 1) + 3 * nt]), 'u1').reshape(-1, 3); p += (4 * (nvt + 1) + 3 * nt + 3) & ~3
            P = np.column_stack([cx0 + bx / 256 + (v & 1023) * pxz / 4096, by + (v >> 10 & 4095) * py / 4096, cz1 + bz / 256 + (v >> 22) * pxz / 4096]); keep_ = np.ones(nt, bool)
            for j in range(nt if cls != 2 else 0):
                q = P[f[j]]
                if abs(q[:, 1] - y).max() > .06 or not (x0 - .3 <= q[:, 0].mean() <= x1 + .3 and z0 - .3 <= q[:, 2].mean() <= z1 + .3): continue
                S = [q.T @ w for w in ((1/3, 1/3, 1/3), (.7, .15, .15), (.15, .7, .15), (.15, .15, .7), (.45, .45, .1), (.1, .45, .45), (.45, .1, .45))]; ok = bad = 0
                for s in S:
                    hs = ray(s[0], s[2])
                    if any(y + .08 < u < y + 5 for u in hs): continue  # under the shore
                    if any(y - 6 < u < y - .1 for u in hs): ok += 1
                    else: bad += 1
                if ok + bad == 0 or bad * 6 <= ok: keep_[j] = False
                else: solid += 1
            if not keep_.all(): opened += int((~keep_).sum()); dirty = True; f = f[keep_]; D[h + 9] = len(f)
            b = v.tobytes() + f.tobytes(); parts.append(b + b'\0' * (-len(b) % 4))
        if dirty: b = b''.join(parts); D[o + 4 + 16 * nb:end] = b + b'\0' * (end - (o + 4 + 16 * nb) - len(b))
    if opened > n0: lakes.append((y, x0, x1, z0, z1))
save('COLIS.DAT', bytes(D)); save('COLIS.IDX', ci.tobytes()); save('LAGOS.DAT', struct.pack('<I', len(lakes)) + b''.join(struct.pack('<5f', *l) for l in lakes)); print(f'{len(lakes)} lakes opened, {opened} surface triangles removed, {solid} kept (no bottom)')

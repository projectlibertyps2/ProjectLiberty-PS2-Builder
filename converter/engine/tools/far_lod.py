"""Far version of the city with fewer triangles (r86). Used by disc_layout.py --vista; only the far meshes change, the near ones are never touched.
Each chunk goes through the project's own quadric collapse (tools/redux/reduce/mesh.py): shape and texture position count in the same error, and open edges
(roof line, wall base, chunk border) move at most 3 cm, so silhouettes and seams stay. Parts that are cut-outs, glass or lit signs are copied as they are."""
import os, struct, sys
import numpy as np
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'tools', 'redux'))
from reduce import mesh
ERROR = .18  # metres: under 2 pixels at the 50 m where the far version starts
A16 = lambda n: (n + 15) & ~15


def soup(g, count, sy):
    """strips or lists of a finished mesh -> triangles with their winding: positions (metres), uv, the two colours, part"""
    P, U, C, M = [], [], [], []
    for i in range(count):
        tex, fl, first, n = struct.unpack_from('<2H2I', g, 16 * i)
        for l in range(first, first + n):
            off, nv = struct.unpack_from('<2I', g, 16 * count + 32 * l + 24); v = np.frombuffer(g, '<i2', nv * 4, off).reshape(-1, 4); pu = off + A16(nv * 8); pa = pu + A16(nv * 4); pb = pa + A16(nv * 2)
            uv = np.frombuffer(g, '<i2', nv * 2, pu).reshape(-1, 2); a = np.frombuffer(g, 'u1', nv * 2, pa).reshape(-1, 2); b = np.frombuffer(g, 'u1', nv * 2, pb).reshape(-1, 2)
            if fl & 0x8000:
                w = v[:, 3]; s = np.flatnonzero(w == 0); turn = (np.arange(1, nv + 1) + np.cumsum((w & 8192) != 0)) & 1; t = np.column_stack([s - 2, s - 1, s]); f = turn[s] == 0; t[f] = t[f][:, [1, 0, 2]]
            else: t = np.arange(nv - nv % 3).reshape(-1, 3)
            P.append(v[t][..., :3]); U.append(uv[t]); C.append(np.concatenate([a, b], 1)[t]); M.append(np.full(len(t), i))
    if not P: return None
    return dict(p=np.concatenate(P) / np.array([512., sy, 512.]), uv=np.concatenate(U).astype('f8'), cor=np.concatenate(C), mat=np.concatenate(M))


def simplify(g, count, sy, error=ERROR):
    """-> (list mesh ready for tristrips.cs, number of parts, triangles before, after); None when there is nothing to gain"""
    s = soup(g, count, sy)
    if s is None: return None
    parts = [struct.unpack_from('<2H2If', g, 16 * i) for i in range(count)]; plain = np.array([not p[1] & 0x7FFE for p in parts]); k = plain[s['mat']]
    if k.sum() < 40: return None
    q = mesh.reduz(mesh.pega(s, k), error); s2 = mesh.junta(q, mesh.pega(s, ~k)) if (~k).any() else q; before, after = len(s['mat']), len(s2['mat'])
    if after > before * .93: return None
    p = np.round(s2['p'] * np.array([512., sy, 512.])).astype('i4'); u = np.round(s2['uv']).astype('i4')
    if np.abs(p).max() > 32767 or np.abs(u).max() > 32767: return None
    tab = struct.unpack_from('<4I', g, len(g) - 16); NP, lots, new = [], [], []
    for cell in range(4):
        start = len(NP)
        for i in range(tab[cell] & 0xFFFF, tab[cell] >> 16):
            t = np.flatnonzero(s2['mat'] == i)
            if len(t): NP.append((parts[i][0], parts[i][1] & 0x7FFF, len(lots), (len(t) + 25) // 26, parts[i][4])); lots += [t[j:j + 26] for j in range(0, len(t), 26)]
        new.append(start | len(NP) << 16)
    head, data, pos = [], [], 16 * len(NP) + 32 * len(lots)
    for t in lots:
        v = p[t].reshape(-1, 3); n = len(v); lo, hi = v.min(0), v.max(0); head.append(struct.pack('<6f2I', *((lo + hi) * .5), *((hi - lo) * .5), pos, n)); c = s2['cor'][t].reshape(-1, 4).astype('u1')
        for b in (np.column_stack([v, np.zeros(n, 'i4')]).astype('<i2').tobytes(), u[t].reshape(-1, 2).astype('<i2').tobytes(), c[:, :2].tobytes(), c[:, 2:].tobytes()): b += bytes(-len(b) % 16); data.append(b); pos += len(b)
    return b''.join(struct.pack('<2H2If', *q) for q in NP) + b''.join(head) + b''.join(data) + struct.pack('<4I', *new), len(NP), before, after

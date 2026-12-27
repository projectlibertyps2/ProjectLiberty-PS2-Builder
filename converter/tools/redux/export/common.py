"""Geometria comum aos exportadores: corte na grade, subdivisao perto de luz e luz assada."""
import json, math, os
import numpy as np
A = json.load(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "config.json")))["athena"]
def rot(q): x, y, z, w = np.array(q) / math.sqrt(sum(a * a for a in q)); return np.array([[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)], [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)], [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]])
def junta(L): return [np.concatenate([x[i] for x in L]) for i in range(2)]
def corta(v, m, eixo, t):
    """v (n,3,5) = posicao + uv. Corta os triangulos nas linhas multiplas de t."""
    prontos = []
    while len(v):
        a = v[:, :, eixo]; lo, hi = a.min(1), a.max(1); k = (np.floor(lo / t + 1e-5) + 1) * t; c = hi > k + 1e-3; prontos.append((v[~c], m[~c])); v, m, k = v[c], m[c], k[c]
        if not len(v): break
        ac = v[:, :, eixo] > k[:, None]; so = np.where(ac.sum(1) == 1, ac.argmax(1), (~ac).argmax(1)); i = np.arange(len(v)); p, q, r = v[i, so], v[i, (so + 1) % 3], v[i, (so + 2) % 3]
        pq = p + (q - p) * ((k - p[:, eixo]) / (q[:, eixo] - p[:, eixo]))[:, None]; pr = p + (r - p) * ((k - p[:, eixo]) / (r[:, eixo] - p[:, eixo]))[:, None]; pq[:, eixo] = pr[:, eixo] = k
        v = np.concatenate([np.stack(x, 1) for x in ((p, pq, pr), (pq, q, r), (pq, r, pr))]); m = np.tile(m, 3); a = np.linalg.norm(np.cross(v[:, 1, :3] - v[:, 0, :3], v[:, 2, :3] - v[:, 0, :3]), axis=1) > 1e-5; v, m = v[a], m[a]
    return junta(prontos)
def normais(v): n = np.cross(v[:, 1, :3] - v[:, 0, :3], v[:, 2, :3] - v[:, 0, :3]); return n / np.maximum(np.linalg.norm(n, axis=1), 1e-9)[:, None]
def subdivide(v, m, luzes, aresta):
    """Chao perto de luz: divide a maior aresta para a mancha de luz aparecer nos vertices."""
    if not len(luzes): return v, m
    lp, lr = luzes[:, :3], luzes[:, 6]
    for _ in range(6):
        e = np.linalg.norm(v[:, [1, 2, 0], :3] - v[:, :, :3], axis=2); c = np.flatnonzero((e.max(1) > aresta) & (np.abs(normais(v)[:, 2]) > .7)); ce = v[c][:, :, :3].mean(1); perto = np.zeros(len(c), bool)
        for i in range(0, len(c), 4000): perto[i:i + 4000] = (np.linalg.norm(ce[i:i + 4000, None] - lp, axis=2) < lr * .9 + e[c[i:i + 4000]].max(1)[:, None] * .4).any(1)
        c = c[perto]
        if not len(c): break
        k = e[c].argmax(1); j = np.arange(len(c)); p, q, r = v[c, k], v[c, (k + 1) % 3], v[c, (k + 2) % 3]; h = (p + q) / 2; f = np.ones(len(v), bool); f[c] = False; v = np.concatenate([v[f], np.stack([p, h, r], 1), np.stack([h, q, r], 1)]); m = np.concatenate([m[f], m[c], m[c]])
    return v, m
def ilumina(P, N, luzes):
    c = np.tile(np.array(A['ambiente_noite'], 'f4'), (len(P), 1))
    for l in luzes:
        d = l[:3] - P; q = (d * d).sum(1); i = np.flatnonzero(q < l[6] ** 2)
        if not len(i): continue
        x = np.sqrt(q[i]); u = d[i] / np.maximum(x, .05)[:, None]; f = (1 - (x / l[6]) ** 2) ** 2 * np.clip(np.abs((u * N[i]).sum(1)) * .8 + .2, 0, 1) * A['luz_forca'] * min(l[7] / 12, 1.5)
        if l[8:11].any(): f *= np.clip((-(u @ l[8:11]) - math.cos(math.radians(min(l[11], 89)))) * 4 + .15, .08, 1)
        c[i] += f[:, None] * l[3:6]
    return np.clip(c, 0, 1)

"""Reducao de malha com numpy. Sopa = dict(p (t,3,3), uv (t,3,2), cor (t,3,4), mat (t,)). Nada aqui conhece GTA nem PS2."""
import numpy as np
from . import stairs as escadas
def pega(s, k): return {n: v[k] for n, v in s.items()}
def junta(*ss): return {n: np.concatenate([s[n] for s in ss]) for n in ss[0]}
def normal(p): n = np.cross(p[:, 1] - p[:, 0], p[:, 2] - p[:, 0]); l = np.linalg.norm(n, axis=1); return n / np.maximum(l, 1e-12)[:, None], l / 2
def solda(p, eps=.002): _, i = np.unique(np.round(p.reshape(-1, 3) / eps).astype('i8'), axis=0, return_inverse=True); return i.reshape(-1, 3)
def limpa(s):
    """Tira degenerados e triangulos repetidos no mesmo lugar (mesma posicao e material)."""
    t = solda(s['p']); ok = (t[:, 0] != t[:, 1]) & (t[:, 1] != t[:, 2]) & (t[:, 0] != t[:, 2]) & (normal(s['p'])[1] > 1e-7); s, t = pega(s, ok), t[ok]
    if not len(t): return s
    _, i = np.unique(np.column_stack([np.sort(t, 1), s['mat']]), axis=0, return_index=True); return pega(s, np.sort(i))
def grupos(t, n=None):
    """Componente conexo de cada triangulo."""
    r = np.arange(t.max() + 1)
    while True:
        m = r[t].min(1); a = r.copy()
        for k in range(3): np.minimum.at(a, t[:, k], m)
        a = a[a]
        if (a == r).all(): return np.unique(r[t[:, 0]], return_inverse=True)[1]
        r = a
def caixas(p, g): n = g.max() + 1; lo, hi = np.full((n, 3), 1e9), np.full((n, 3), -1e9); np.minimum.at(lo, g, p.min(1)); np.maximum.at(hi, g, p.max(1)); return lo, hi
def sem_miudos(s, minimo):
    if not len(s['mat']): return s
    g = grupos(solda(s['p'])); lo, hi = caixas(s['p'], g); return pega(s, (hi - lo).max(1)[g] >= minimo)
def visiveis(s, opaco, rng):
    """Tira faces que nao aparecem de nenhuma direcao acima do chao. Conservador: na duvida, mantem."""
    n, ar = normal(s['p']); T = ar.sum()
    if len(ar) < 30: return s
    c = float(np.clip(np.sqrt(T / 60000), .05, 1)); q = np.maximum(3, np.minimum(ar / c ** 2 * 3, 4000)).astype(int); i = np.repeat(np.arange(len(ar)), q); r = rng.random((len(i), 2)); r = np.where(r.sum(1)[:, None] > 1, 1 - r, r)
    P = (s['p'][i] * np.column_stack([1 - r.sum(1), r])[..., None]).sum(1); ve = ~opaco[s['mat']]; op = opaco[s['mat']][i]
    for el in (-15, 5, 25, 50, 88):
        for az in range(0, 360, 30 if el < 60 else 360):
            e, a = np.radians((el, az + el)); d = np.array([np.cos(e) * np.cos(a), np.cos(e) * np.sin(a), np.sin(e)]); u = np.cross(d, [0, 0, 1]); u /= np.linalg.norm(u); v = np.cross(u, d)
            x, y, h = np.floor(P @ u / c).astype('i8'), np.floor(P @ v / c).astype('i8'), P @ d; x -= x.min(); y -= y.min(); k = x * (y.max() + 1) + y; z = np.full(k.max() + 1, -1e18); np.maximum.at(z, k[op], h[op])
            f = (h >= z[k] - 2.5 * c) & (n @ d > 0)[i]; ve[i[f]] = True
    return pega(s, ve)
def rampas(s, ang):
    n, ar = normal(s['p']); z = np.abs(n[:, 2]) > .97
    if z.sum() < 8: return s, 0
    fs = [dict(p=p, n=m, mat=k, area=a, i=i) for i, (p, m, k, a) in enumerate(zip(s['p'].tolist(), n.tolist(), s['mat'].tolist(), ar.tolist()))]; L = escadas.lances(fs, ang); fora = np.zeros(len(ar), bool); N = []
    for l in L:
        rem = [f for f in l['remove'] if not fora[f['i']]]; up = [f for f in rem if f['n'][2] > .9]
        if len(rem) < 12 or not up: continue
        ref = max(up, key=lambda f: f['area'])['i']; e = s['p'][ref], s['uv'][ref]; J = np.linalg.lstsq(np.column_stack([e[0][:, :2], np.ones(3)]), e[1], rcond=None)[0]  # continua o mapeamento do piso do degrau
        at = lambda u, v, z: [u * l['u'][0] + v * l['v'][0], u * l['u'][1] + v * l['v'][1], z]; a, b, c, d, g, h = at(l['u0'], l['v0'], l['z0']), at(l['u0'], l['v1'], l['z0']), at(l['u1'], l['v1'], l['z1']), at(l['u1'], l['v0'], l['z1']), at(l['end'], l['v1'], l['z1']), at(l['end'], l['v0'], l['z1'])
        p = np.array([[a, d, c], [a, c, b]] + ([[d, h, g], [d, g, c]] if l['end'] - l['u1'] > .02 else [])); cor = np.broadcast_to(s['cor'][ref].mean(0).astype('u1'), (len(p), 3, 4)); N.append(dict(p=p, uv=np.concatenate([p[..., :2], np.ones(p.shape[:2] + (1,))], 2) @ J, cor=cor, mat=np.full(len(p), s['mat'][ref]))); fora[[f['i'] for f in rem]] = True
    return (junta(pega(s, ~fora), *N), len(N)) if N else (s, 0)
def escala_uv(s):
    """Metros por unidade de UV, por material."""
    u = s['uv']; e, f = u[:, 1] - u[:, 0], u[:, 2] - u[:, 0]; au = np.abs(e[:, 0] * f[:, 1] - e[:, 1] * f[:, 0]) / 2; a = normal(s['p'])[1]; R = np.ones(s['mat'].max() + 1)
    for m in np.unique(s['mat']):
        k = (s['mat'] == m) & (au > 1e-9)
        if k.any(): R[m] = np.sqrt(a[k].sum() / au[k].sum())
    return R
BORDA = .03  # m
def reduz(s, erro, voltas=80, borda=BORDA):
    """Colapso de vertice para vizinho com quadricas em 5D (x, y, z, u, v em metros): forma e UV contam no mesmo erro.
    Beirada aberta (onde a malha acaba e encosta em outra peca: pe de muro, meio-fio, telhado) nao foge mais que `borda`, qualquer que seja o erro:
    cada modelo e reduzido sozinho, e a folga grande abria fresta entre a parede e a calcada (r83)."""
    if len(s['mat']) < 3: return s
    sc = escala_uv(s); T = solda(s['p']); m = s['mat'].astype('i8'); uv = s['uv'].astype('f8') * sc[m][:, None, None]; nc = len(m) * 3
    ch = np.column_stack([T.ravel(), np.repeat(m, 3), np.round(uv.reshape(-1, 2) / .004).astype('i8')]); _, prim, W = np.unique(ch, axis=0, return_index=True, return_inverse=True); W = W.reshape(-1, 3); nw = len(prim); dono = T.ravel()[prim]
    X = np.column_stack([s['p'].reshape(-1, 3)[prim], uv.reshape(-1, 2)[prim]]); X0 = X.mean(0); X = X - X0; cor = s['cor'].reshape(-1, 4)[prim]; A, B, C = np.zeros((nw, 5, 5)), np.zeros((nw, 5)), np.zeros(nw)
    def soma(w, a, b, c): np.add.at(A, w, a); np.add.at(B, w, b); np.add.at(C, w, c)
    x = X[W]; e1 = x[:, 1] - x[:, 0]; e1 /= np.maximum(np.linalg.norm(e1, axis=1), 1e-12)[:, None]; e2 = x[:, 2] - x[:, 0]; e2 -= (e2 * e1).sum(1)[:, None] * e1; e2 /= np.maximum(np.linalg.norm(e2, axis=1), 1e-12)[:, None]
    a = np.eye(5) - e1[:, :, None] * e1[:, None] - e2[:, :, None] * e2[:, None]; o = x[:, 0]; b = -np.einsum('nij,nj->ni', a, o); c = -(b * o).sum(1)
    for k in range(3): soma(W[:, k], a, b, c)
    n3 = normal(X[W][..., :3])[0]; E = np.concatenate([np.column_stack([W[:, k], W[:, (k + 1) % 3]]) for k in range(3)]); ti = np.tile(np.arange(len(W)), 3); _, inv, q = np.unique(np.sort(E, 1), axis=0, return_inverse=True, return_counts=True); bo = q[inv.ravel()] != 2; tE = np.sort(dono[E], 1); _, i3, q3 = np.unique(tE, axis=0, return_inverse=True, return_counts=True); pe = np.where(q3[i3.ravel()] == 1, max(1., (erro / borda) ** 2) if borda else 1., 1.)[bo]; E, ti = E[bo], ti[bo]
    d = X[E[:, 1], :3] - X[E[:, 0], :3]; h = np.cross(d, n3[ti]); h /= np.maximum(np.linalg.norm(h, axis=1), 1e-12)[:, None]; h = np.column_stack([h, np.zeros((len(h), 2))]); o = X[E[:, 0]]; k0 = -(h * o).sum(1)
    for k in (0, 1): soma(E[:, k], h[:, :, None] * h[:, None] * pe[:, None, None], h * (k0 * pe)[:, None], k0 ** 2 * pe)
    T = T.copy(); rng = np.random.default_rng(0)
    for _ in range(voltas):
        if len(T) < 3: break
        D = np.concatenate([np.column_stack([W[:, i], W[:, j]]) for i in range(3) for j in range(3) if i != j]); D = np.unique(D, axis=0); u, v = dono[D[:, 0]], dono[D[:, 1]]; nv = len(dono) + int(dono.max()) + 1
        cw = X[D[:, 1]]; cu = np.einsum('ni,nij,nj->n', cw, A[D[:, 0]], cw) + 2 * (B[D[:, 0]] * cw).sum(1) + C[D[:, 0]]
        par, ip, np_ = np.unique(u * nv + v, return_inverse=True, return_counts=True); usados = np.unique(W); nwd = np.bincount(dono[usados], minlength=nv); pu, pv = par // nv, par % nv; du = np.unique(np.column_stack([ip, D[:, 0]]), axis=0); nd = np.bincount(du[:, 0], minlength=len(par)); custo = np.bincount(ip, np.maximum(cu, 0), len(par))
        ok = (np_ == nwd[pu]) & (nd == np_) & (custo <= erro * erro)
        if not ok.any(): break
        # teste de virada: todo triangulo de u que nao tem v
        ci = np.flatnonzero(ok); cant_u = T.ravel(); ordem = np.argsort(cant_u, kind='stable'); ini = np.searchsorted(cant_u[ordem], pu[ci]); fim = np.searchsorted(cant_u[ordem], pu[ci], 'right'); qt = fim - ini; rep = np.repeat(np.arange(len(ci)), qt); of = np.arange(qt.sum()) - np.repeat(np.cumsum(qt) - qt, qt); can = ordem[ini[rep] + of]; tt, kk = can // 3, can % 3
        pos = np.zeros((nv, 3)); pos[dono] = X[:, :3]; tem = (T[tt] == pv[ci][rep][:, None]).any(1); q0 = pos[T[tt]]; q1 = q0.copy(); q1[np.arange(len(tt)), kk] = pos[pv[ci][rep]]; n0, a0 = normal(q0); n1, a1 = normal(q1); ruim = ~tem & (((n0 * n1).sum(1) < .5) | (a1 < 1e-6)); mau = np.bincount(rep, ruim, len(ci)) > 0; ci = ci[~mau]
        if not len(ci): break
        o = np.lexsort((custo[ci], pu[ci])); ci = ci[o]; ci = ci[np.unique(pu[ci], return_index=True)[1]]; pr = np.full(nv, np.inf); pr[pu[ci]] = custo[ci] + rng.random(len(ci)) * 1e-6 * (1 + erro); tp = pr[T]; mi = tp.min(1); perde = np.zeros(nv, bool); perde[T[(tp > mi[:, None])]] = True; ci = ci[~perde[pu[ci]]]
        sel = np.zeros(len(par), bool); sel[ci] = True; dd = D[sel[ip]]; mw = np.arange(nw); mw[dd[:, 0]] = dd[:, 1]; np.add.at(A, dd[:, 1], A[dd[:, 0]]); np.add.at(B, dd[:, 1], B[dd[:, 0]]); np.add.at(C, dd[:, 1], C[dd[:, 0]]); W = mw[W]; T = dono[W]; k = (T[:, 0] != T[:, 1]) & (T[:, 1] != T[:, 2]) & (T[:, 0] != T[:, 2]); W, T, m = W[k], T[k], m[k]
    x = X + X0; return dict(p=x[W][..., :3], uv=x[W][..., 3:] / sc[m][:, None, None], cor=cor[W], mat=m)
def ralear(s, alvo, rng):
    """Folhagem: mantem uma parte dos cartoes e aumenta os que ficam para a copa nao sumir."""
    if len(s['mat']) <= alvo: return s
    g = grupos(solda(s['p'])); n = g.max() + 1; fica = max(1, int(n * alvo / len(g))); esc = rng.permutation(n)[:fica]; m = np.zeros(n, bool); m[esc] = True; s = pega(s, m[g]); g = g[m[g]]
    lo, hi = caixas(s['p'], g); c = ((lo + hi) / 2)[g][:, None]; f = min(2.6, (n / fica) ** .5); s['p'] = c + (s['p'] - c) * f; return s
def teste_uv(a, b, rng, n=240):
    """Compara b (reduzida) com a (original): para pontos sorteados em b acha o ponto mais perto em a, com o mesmo material.
    -> (erro de UV em metros no percentil 95, fracao da area com esticamento fora do limite 1.15)"""
    if not len(b['mat']): return 0., 0.
    nb, ar = normal(b['p']); i = rng.choice(len(ar), n, p=ar / ar.sum()); r = rng.random((n, 2)); r = np.where(r.sum(1)[:, None] > 1, 1 - r, r); w = np.column_stack([1 - r.sum(1), r]); P = (b['p'][i] * w[..., None]).sum(1); U = (b['uv'][i] * w[..., None]).sum(1); sc = escala_uv(a); na, _ = normal(a['p'])
    def sing(p, u):
        e = np.stack([p[:, 1] - p[:, 0], p[:, 2] - p[:, 0]], 2); f = np.stack([u[:, 1] - u[:, 0], u[:, 2] - u[:, 0]], 2); G = np.einsum('nki,nkj->nij', e, e); d = np.linalg.det(G); G[d < 1e-14] = np.eye(2); M = np.einsum('nij,njk,nlk->nil', f, np.linalg.inv(G), f); return np.sqrt(np.maximum(np.linalg.eigvalsh(M), 1e-12)), d > 1e-12
    sb, obb = sing(b['p'][i], b['uv'][i]); ea, es = np.zeros(n), np.zeros(n, bool)
    for k in range(n):
        c = np.flatnonzero((a['mat'] == b['mat'][i[k]]) & (na @ nb[i[k]] > .5))
        if not len(c): continue
        t = a['p'][c]; e, f, q = t[:, 1] - t[:, 0], t[:, 2] - t[:, 0], P[k] - t[:, 0]; d00, d01, d11, d20, d21 = (e * e).sum(1), (e * f).sum(1), (f * f).sum(1), (q * e).sum(1), (q * f).sum(1); den = np.maximum(d00 * d11 - d01 ** 2, 1e-14); y, z = (d11 * d20 - d01 * d21) / den, (d00 * d21 - d01 * d20) / den; B = np.clip(np.column_stack([1 - y - z, y, z]), 0, 1); B /= B.sum(1)[:, None]; dist = np.linalg.norm((t * B[..., None]).sum(1) - P[k], axis=1)
        pe = np.flatnonzero(dist < dist.min() + .01); uu = (a['uv'][c[pe]] * B[pe][..., None]).sum(1); er = np.linalg.norm(uu - U[k], axis=1); j = pe[er.argmin()]; ea[k] = er.min() * sc[b['mat'][i[k]]]; sa, oa = sing(a['p'][c[j]][None], a['uv'][c[j]][None])
        if obb[k] and oa[0] and sa[0, 0] > 1e-4: x = sb[k] / sa[0]; es[k] = max(x.max(), 1 / x.min()) > 1.15
    return float(np.percentile(ea, 95)), float(es.mean())

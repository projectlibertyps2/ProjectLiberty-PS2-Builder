"""Telao em camadas (imagem + malha de LED + letras animadas + copia noturna) -> uma textura opaca e parada."""
import numpy as np
from . import mesh as M, texture as X
def _bar(t, P):
    """Baricentricas de P (n,3) no plano do triangulo t (3,3)."""
    e, f, q = t[1] - t[0], t[2] - t[0], P - t[0]; a, b, c = e @ e, e @ f, f @ f; d = max(a * c - b * b, 1e-14); y, z = (c * (q @ e) - b * (q @ f)) / d, (a * (q @ f) - b * (q @ e)) / d; return np.column_stack([1 - y - z, y, z])
def _amostra(im, uv): h, w = im.shape[:2]; return im[np.floor(uv[:, 1] % 1 * h).astype(int) % h, np.floor(uv[:, 0] % 1 * w).astype(int) % w].astype('f4')
def estatico(s, mats, alfa, imagem, px, folga=.8):
    """alfa(m) -> material recortado?; imagem(m) -> array. Devolve (sopa, mats, quantos teloes viraram imagem unica)."""
    em = lambda m: 'emissive' in m['shader'] and m['tex']; n, ar = M.normal(s['p']); area = np.bincount(s['mat'], ar, len(mats)); sc = M.escala_uv(s); sc = np.pad(sc, (0, len(mats) - len(sc)), constant_values=1); fora = np.zeros(len(mats), bool)
    copia = np.zeros(len(s['mat']), bool); acesa = np.zeros(len(s['mat']), bool); s = dict(s, mat=s['mat'].copy()); mats = [dict(m) for m in mats]
    for m in mats:
        i = m['id']
        if not em(m) or not area[i]: continue
        if 'emissivenight' in m['shader']:  # copia noturna: so sai a face que tem outra, de dia, com a mesma imagem no mesmo lugar
            dia = [d['id'] for d in mats if d['nome'] == m['nome'] and 'emissive' not in d['shader']]; dt = np.flatnonzero(np.isin(s['mat'], dia)); nt = np.flatnonzero(s['mat'] == i); ce = s['p'][nt].mean(1)
            for j in dt:
                w = _bar(s['p'][j], ce); q = (w > -.01).all(1) & (np.abs((ce - s['p'][j][0]) @ n[j]) < .15) & (n[nt] @ n[j] > .9); copia[nt] |= q; acesa[j] |= q.any()
            if copia[nt].any():
                for d in dia: mats[d]['painel'] = True
        elif alfa(m) and area[i] > 10 and sc[i] < 1.5 and imagem(m)[..., :3].mean() < 60: fora[i] = True  # malha preta furada do painel de LED
    for i in np.unique(s['mat'][acesa]):  # a face de dia guarda a marca 'luz': fica acesa a noite no lugar da copia
        mats.append(dict(mats[i], id=len(mats), luz=True)); s['mat'][acesa & (s['mat'] == i)] = len(mats) - 1
    fora = np.pad(fora, (0, len(mats) - len(fora))); sc = np.pad(sc, (0, len(mats) - len(sc)), constant_values=1)
    k = ~fora[s['mat']] & ~copia; s, n, ar = M.pega(s, k), n[k], ar[k]; cam = [m['id'] for m in mats if em(m) and alfa(m) and not fora[m['id']]]; ov = np.flatnonzero(np.isin(s['mat'], cam)); feitos = 0; some = np.zeros(len(s['mat']), bool)
    if not len(ov): return s, mats, 0
    s = {a: b.copy() for a, b in s.items()}
    for m in list(mats):
        bi = np.flatnonzero(s['mat'] == m['id'])
        if not len(bi) or not em(m) or alfa(m): continue
        g = M.grupos(M.solda(s['p'][bi]))
        for c in range(g.max() + 1):
            t = bi[g == c]
            if ar[t].sum() < 4: continue
            u = s['uv'][t]; lo, hi = u.min((0, 1)), u.max((0, 1)); sp = hi - lo
            if sp.min() < 1e-4: continue
            q = (u - lo) / sp; e, f = q[:, 1] - q[:, 0], q[:, 2] - q[:, 0]; soma = np.abs(e[:, 0] * f[:, 1] - e[:, 1] * f[:, 0]).sum() / 2; ww, hh = sc[m['id']] * sp; W, H = px, px
            while W > 16 and ww / hh < W / H / 1.5: W //= 2
            while H > 16 and ww / hh > W / H * 1.5: H //= 2
            W2, H2 = 2 * W, 2 * H; y, x = np.mgrid[0:H2, 0:W2]; T = np.column_stack([(x.ravel() + .5) / W2, (y.ravel() + .5) / H2]); Pw, Nw, ok = np.zeros((len(T), 3)), np.zeros((len(T), 3)), np.zeros(len(T), bool)
            for a, j in enumerate(t):
                w = _bar(np.column_stack([q[a], np.zeros(3)]), np.column_stack([T, np.zeros(len(T))])); i = (w > -1e-6).all(1) & ~ok; Pw[i] = w[i] @ s['p'][j]; Nw[i] = n[j]; ok |= i
            if soma > 1.2 * ok.mean(): continue  # UV sobreposto: nao da para assar sem misturar partes
            L = []
            for j in ov:
                if np.linalg.norm(s['p'][j].mean(0) - s['p'][t].reshape(-1, 3).mean(0)) > np.ptp(s['p'][t].reshape(-1, 3), 0).max() * 1.2 + 2: continue
                h = np.einsum('ij,ij->i', s['p'][j][0] - Pw, Nw); w = _bar(s['p'][j], Pw); i = np.flatnonzero(ok & (w > -1e-6).all(1) & (h > -.03) & (h < folga) & (Nw @ n[j] > .85))
                if len(i): L.append((h[i].mean(), j, i, w[i]))
            if not L: continue
            img = _amostra(imagem(m), T * sp + lo)[:, :3]
            for _, j, i, w in sorted(L, key=lambda v: v[0]): o = _amostra(imagem(mats[s['mat'][j]]), w @ s['uv'][j]); a = o[:, 3:] / 255; img[i] = img[i] * (1 - a) + o[:, :3] * a
            img[~ok] = img[ok].mean(0); novo = dict(m, id=len(mats), nome=f"{m['nome']}_telao{c}", shader='gta_emissive', alfa=False, img=np.clip(X.encolhe(img.reshape(H2, W2, 3), W, H), 0, 255).astype('u1')); mats.append(novo); s['mat'][t] = novo['id']; s['uv'][t] = q; feitos += 1
            for j in {v[1] for v in L}:  # so sai a camada que ficou inteira dentro da imagem
                pi = s['p'][j].mean(0) * .15 + s['p'][j] * .85; den = np.zeros(3, bool)
                for b in t: w = _bar(s['p'][b], pi); h = (pi - s['p'][b][0]) @ n[b]; den |= (w > -.02).all(1) & (h > -.05) & (h < folga)
                some[j] |= den.all()
    return M.pega(s, ~some), mats, feitos

"""Tapadores (r81): paredes verticais cheias e opacas de cada setor, para o motor nao desenhar o que esta inteiro atras delas (como os occluders do San Andreas).
Uma parede so vale se a area toda e coberta por triangulos opacos no mesmo plano (3 cm): cada celula de 0,5 m precisa ter o meio coberto e nenhuma borda aberta dentro.
A visibilidade so decide o que se desenha; nunca o que se carrega."""
import os, struct, sys, math, numpy as np
CEL = .5; TOL = .03; AMIN = 10.
def cobre(Q, T2):
    """quais pontos Q (n,2) estao dentro de algum triangulo T2 (m,3,2)"""
    r = np.zeros(len(Q), bool)
    if not len(T2) or not len(Q): return r
    a, b, c = T2[:, 0], T2[:, 1], T2[:, 2]; ar = (b[:, 0] - a[:, 0]) * (c[:, 1] - a[:, 1]) - (b[:, 1] - a[:, 1]) * (c[:, 0] - a[:, 0]); s = np.sign(ar)
    for i in range(0, len(Q), 512):
        q = Q[i:i + 512, None]; f = lambda p, k: ((k[:, 0] - p[:, 0]) * (q[..., 1] - p[:, 1]) - (k[:, 1] - p[:, 1]) * (q[..., 0] - p[:, 0])) * s
        r[i:i + 512] = ((f(a, b) >= -1e-7) & (f(b, c) >= -1e-7) & (f(c, a) >= -1e-7) & (s != 0)).any(1)
    return r
def maior(M):
    """maior retangulo cheio: (area, i0, j0, i1, j1) com j na vertical"""
    n, m = M.shape; h = np.zeros(n, int); me = (0, 0, 0, 0, 0)
    for j in range(m):
        h = np.where(M[:, j], h + 1, 0); pi = []
        for i in range(n + 1):
            k = h[i] if i < n else 0; ini = i
            while pi and pi[-1][1] >= k:
                a, hh = pi.pop(); ini = a
                if hh * (i - a) > me[0]: me = (hh * (i - a), a, j - hh + 1, i, j + 1)
            pi.append((ini, k))
    return me
def paredes(P, maxn=6, cel=None):
    """P: triangulos opacos (n,3,3) em metros. Devolve [(x0, z0, x1, z1, y0, y1)]; com cel (celula de 16 m de cada triangulo), mais o mapa de bits das celulas de que a parede depende"""
    e1 = P[:, 1] - P[:, 0]; e2 = P[:, 2] - P[:, 0]; N = np.cross(e1, e2); L = np.linalg.norm(N, axis=1); ok = L > 1e-5; cel = np.zeros(len(P), int) if cel is None else np.asarray(cel); cel = cel[ok]; P = P[ok]; N = N[ok] / L[ok][:, None]; L = L[ok] / 2
    v = np.abs(N[:, 1]) < .02; cel = cel[v]; P = P[v]; N = N[v]; L = L[v]; N = np.where((N[:, 0] + N[:, 2] * 1e-3 < 0)[:, None], -N, N); livre = np.ones(len(P), bool); R = []
    for i in np.argsort(-L):
        if not livre[i] or L[i] < .5: continue
        n = N[i].copy(); n[1] = 0; n /= np.linalg.norm(n); d = (P @ n); d0 = P[i].mean(0) @ n; no = (np.abs(d - d0) < TOL).all(1); livre[no] = False
        if L[no].sum() < AMIN: continue
        ms = int(np.bitwise_or.reduce(1 << cel[no]))
        u = np.array([-n[2], 0, n[0]]); T2 = np.stack([P[no] @ u, P[no][..., 1]], 2); lo = T2.reshape(-1, 2).min(0); lo = np.floor(lo / CEL) * CEL; g = np.ceil((T2.reshape(-1, 2).max(0) - lo) / CEL).astype(int)
        if g[0] < 5 or g[1] < 5 or g[0] * g[1] > 40000: continue
        ii, jj = np.meshgrid(np.arange(g[0]), np.arange(g[1]), indexing='ij'); C = np.column_stack([ii.ravel() + .5, jj.ravel() + .5]) * CEL + lo; M = cobre(C, T2).reshape(g)
        if M.sum() * CEL * CEL < AMIN: continue
        # bordas abertas: pontos a cada 10 cm nas arestas, 1 cm para fora do triangulo, que ninguem cobre
        ar = (T2[:, 1, 0] - T2[:, 0, 0]) * (T2[:, 2, 1] - T2[:, 0, 1]) - (T2[:, 1, 1] - T2[:, 0, 1]) * (T2[:, 2, 0] - T2[:, 0, 0]); B = []
        for a, b in ((0, 1), (1, 2), (2, 0)):
            A_, B_ = T2[:, a], T2[:, b]; D = B_ - A_; l = np.linalg.norm(D, axis=1); k = np.maximum(1, np.ceil(l / .1)).astype(int); q = np.repeat(np.arange(len(l)), k); t = (np.arange(len(q)) - np.repeat(np.cumsum(k) - k, k) + .5) / k[q]
            f = np.column_stack([D[:, 1], -D[:, 0]]) / np.maximum(l, 1e-6)[:, None] * np.sign(ar)[:, None]; B.append(A_[q] + D[q] * t[:, None] + f[q] * .01)
        B = np.vstack(B); B = B[~cobre(B, T2)]; k = np.floor((B - lo) / CEL).astype(int); k = k[((k >= 0) & (k < g)).all(1)]; M[k[:, 0], k[:, 1]] = False
        for _ in range(3):
            a, i0, j0, i1, j1 = maior(M)
            if a * CEL * CEL < AMIN or i1 - i0 < 5 or j1 - j0 < 4: break
            M[i0:i1, j0:j1] = False; o = n * d0; q0 = o + u * (lo[0] + i0 * CEL); q1 = o + u * (lo[0] + i1 * CEL); R.append((a * CEL * CEL, (q0[0], q0[2], q1[0], q1[2], lo[1] + j0 * CEL, lo[1] + j1 * CEL), ms))
    R.sort(key=lambda r: -r[0]); return [r[1] + (r[2],) for r in R[:maxn]]

"""Separa no VEIC.DAT a parte da moto que gira com o guidao (garfo, paralama, farol, punhos) e completa com tubos proprios
o que o modelo reduzido nao tem (canos do garfo, barra do guidao, hastes dos espelhos). Roda sobre o arquivo ja convertido; rodar de novo nao muda nada.
  python handlebars.py <pasta com VEIC.DAT>
No arquivo: o numero de texturas guarda na metade de cima quantos triangulos do corpo giram (os ultimos antes das rodas)."""
import os, struct, sys
import numpy as np
ANG = {0: 26, 1: 32, 2: 26, 3: 26, 4: 30, 5: 23, 6: 23, 7: 26, 8: 36, 9: 34}  # inclinacao do garfo de cada moto, medida no modelo
# tubos: (x, frente, altura) de ponta a ponta e raio; espelhados nos dois lados. ('g', x, d0, u0, d1, u1, raio): no plano do garfo, a partir do eixo da roda
SPT = [('g', .085, -.05, .03, .015, .72, .021), (.05, .47, .42, .20, .43, .43, .012), (.21, .44, .44, .31, .47, .60, .007)]
TUBOS = {0: SPT, 2: SPT, 3: SPT,
         1: [('g', .10, -.02, .20, .0, .90, .023), (0, .37, .63, .13, .35, .635, .012), (.13, .35, .635, .27, .33, .68, .012)],
         4: [('g', .085, .06, .02, -.03, .92, .022), (0, .45, .49, .12, .40, .53, .013), (.12, .40, .53, .28, .25, .46, .013), (0, .64, .435, 0, .762, .435, .044)],
         5: [('g', .095, -.06, .02, -.05, .30, .018), (.20, .41, .48, .28, .36, .64, .006)],
         7: [('g', .145, .07, .05, .04, .40, .026)],
         8: [(0, .37, .50, .13, .33, .52, .013), (.13, .33, .52, .27, .25, .495, .013), (0, .57, .47, 0, .71, .475, .06)],
         9: [('g', .085, .03, .02, -.05, .90, .022), (0, .54, .355, 0, .69, .355, .085)]}
CROMO = (150, 153, 160)
def tubo(a, b, r, n=5):
    a, b = np.array(a, float), np.array(b, float); e = b - a; e /= np.linalg.norm(e); k = np.cross(e, (0, 0, 1) if abs(e[2]) < .9 else (0, 1, 0)); k /= np.linalg.norm(k); m = np.cross(e, k); V, F = [], []
    for i in range(n):
        g = 2 * np.pi * i / n; d = k * np.cos(g) + m * np.sin(g); lz = .55 + .4 * max(d[2], 0) + .15 * abs(d[0])
        V += [(*(a + d * r), i / n, 0, lz), (*(b + d * r), i / n, 1, lz)]
    for i in range(n): p, q = i * 2, (i + 1) % n * 2; F += [(p, q, p + 1), (q, q + 1, p + 1)]
    return np.array(V, 'f4'), np.array(F)
def gira(i, v, t, y0, z0):
    _, w = np.unique(np.round(v[:, :3], 3), axis=0, return_inverse=True); w = w.ravel(); p = np.arange(w.max() + 1)
    def f(a):
        while p[a] != a: p[a] = p[p[a]]; a = p[a]
        return a
    for a, b, c in w[t[:, :3]]: p[f(a)] = f(b); p[f(b)] = f(c)
    c = np.array([f(a) for a in w[t[:, 0]]]); A = np.radians(ANG[i]); m = np.zeros(len(t), bool)
    for k in np.unique(c):
        q = v[t[c == k][:, :3].ravel()][:, :3]; d = (q[:, 1] - y0) * np.cos(A) + (q[:, 2] - z0) * np.sin(A); u = -(q[:, 1] - y0) * np.sin(A) + (q[:, 2] - z0) * np.cos(A); x = np.abs(q[:, 0])
        if i == 6: ok = q[:, 1].min() > .38 and d.min() > -.2 and (u.max() < .5 or (t[c == k][0, 3] in (0, 1) and d.max() < .05))  # esportiva: a carenagem e do quadro
        else: ok = (q[:, 1].max() > .3 and (d.min() > -.14 or (d.mean() > -.02 and d.min() > -.32))) or (x.max() > .17 and q[:, 2].min() > .3 and q[:, 1].min() > -.05 and np.ptp(q[:, 1]) < .3 and np.ptp(x) > .03)
        if ok: m |= c == k
    if i == 6:
        q = v[t[:, :3]][:, :, :3]; d = (q[:, :, 1] - y0) * np.cos(A) + (q[:, :, 2] - z0) * np.sin(A)
        m |= (t[:, 3] == 1) & (np.abs(q[:, :, 0]).min(1) > .09) & (q[:, :, 2].min(1) > .3) & (q[:, :, 1].min(1) > .28) & (d.max(1) < .1)
    return m
def separa(pasta):
    arq = os.path.join(pasta, 'VEIC.DAT'); d = open(arq, 'rb').read(); n = struct.unpack_from('<I', d)[0]; q = 16; out = d[:16]
    for i in range(n):
        ini = q; med = d[q:q + 16]; nv, nt, ntx, nvB, ntB = struct.unpack_from('<3I2H', d, q + 16); ja = ntx >> 16; ntx &= 0xffff; a = q + 32
        v = np.frombuffer(d, '<f4', nv * 6, a).reshape(-1, 6); t = np.frombuffer(d, '<u2', nt * 4, a + nv * 24).reshape(-1, 4).astype(int)
        q += (32 + nv * 24 + nt * 8 + 15) & ~15; tx = q
        for _ in range(ntx): w, h = struct.unpack_from('<2H', d, q + 2); q += (80 + w * h // 2 + 15) & ~15
        if i not in ANG or ja or not nvB: out += d[ini:q]; continue
        nr = (nv - nvB) // 2; W = v[nvB:nvB + nr]; y0, z0 = ((W[:, k].min() + W[:, k].max()) / 2 for k in (1, 2)); A = np.radians(ANG[i])
        vb, tb = v[:nvB], t[:ntB]; lamp = vb[tb[:, 0], 5] >= 10; m = np.zeros(ntB, bool); m[~lamp] = gira(i, vb, tb[~lamp], y0, z0); m[lamp] = (vb[tb[lamp][:, 0], 1] > .2) & ((i not in (5, 6)) | ((i == 5) & (vb[tb[lamp][:, 0], 5] == 10))); P, F = [], []
        for g in (tb[~m], tb[m]):
            us, ix = np.unique(g[:, :3], return_inverse=True); F.append(np.column_stack([ix.reshape(-1, 3) + sum(map(len, P)), g[:, 3]])); P.append(vb[us])
        for c in TUBOS.get(i, []):
            for s in (1, -1):
                if c[0] == 'g':
                    _, x, d0, u0, d1, u1, r = c; pt = lambda d_, u_: (s * x, y0 + d_ * np.cos(A) - u_ * np.sin(A), z0 + d_ * np.sin(A) + u_ * np.cos(A)); p, f = tubo(pt(d0, u0), pt(d1, u1), r)
                else: p, f = tubo((s * c[0], c[1], c[2]), (s * c[3], c[4], c[5]), c[6])
                F.append(np.column_stack([f + sum(map(len, P)), np.full(len(f), ntx)])); P.append(p)
        nvB2, ntB2, ntF = sum(map(len, P)), sum(map(len, F)), sum(map(len, F[1:])); r = t[ntB:].copy(); r[:, :3] += nvB2 - nvB
        P = np.concatenate(P + [v[nvB:]]); F = np.concatenate(F + [r]); novo = i in TUBOS
        b = med + struct.pack('<3I2H', len(P), len(F), (ntx + novo) | ntF << 16, nvB2, ntB2) + P.astype('<f4').tobytes() + F.astype('<u2').tobytes(); b += b'\0' * (-len(b) % 16); b += d[tx:q]
        if novo: b += struct.pack('<4H8x', 0, 16, 16, 0) + bytes((*CROMO, 128)) * 16 + bytes(128)
        out += b; print('moto', i, ntF, 'triangulos giram com o guidao;', len(P), 'vertices')
    if out != d: open(arq, 'wb').write(out)
if __name__ == '__main__': separa(sys.argv[1])

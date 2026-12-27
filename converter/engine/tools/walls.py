"""Procura paredes invisiveis nas ruas. Uso: walls.py <pasta run>
Anda por todas as faixas de RUAS.DAT a cada 1 m e testa, com as regras de colisao.c (paredes: triangulo inclinado,
raio 0,28 m, alturas do para-choque), o que barraria o carro. Para cada parede achada, ve se ha geometria visivel ali
(caixas dos lotes do detalhe e da vista). Parede sem nada visivel = parede invisivel: lista onde e qual bloco."""
import os, struct, sys, math
sys.path.insert(0, os.path.dirname(__file__))
import disc_layout as R

T = 32; RAIO = .28; ALT = (.6, 1.0, 1.4)


def tri_dist2(p, a, b, c):
    # distancia ao quadrado do ponto p ao triangulo abc (Ericson)
    ab = [b[i] - a[i] for i in range(3)]; ac = [c[i] - a[i] for i in range(3)]; ap = [p[i] - a[i] for i in range(3)]
    d = lambda u, v: u[0] * v[0] + u[1] * v[1] + u[2] * v[2]
    d1, d2 = d(ab, ap), d(ac, ap)
    if d1 <= 0 and d2 <= 0: q = a
    else:
        bp = [p[i] - b[i] for i in range(3)]; d3, d4 = d(ab, bp), d(ac, bp)
        if d3 >= 0 and d4 <= d3: q = b
        else:
            vc = d1 * d4 - d3 * d2
            if vc <= 0 and d1 >= 0 and d3 <= 0: v = d1 / (d1 - d3); q = [a[i] + ab[i] * v for i in range(3)]
            else:
                cp = [p[i] - c[i] for i in range(3)]; d5, d6 = d(ab, cp), d(ac, cp)
                if d6 >= 0 and d5 <= d6: q = c
                else:
                    vb = d5 * d2 - d1 * d6
                    if vb <= 0 and d2 >= 0 and d6 <= 0: w = d2 / (d2 - d6); q = [a[i] + ac[i] * w for i in range(3)]
                    else:
                        va = d3 * d6 - d5 * d4
                        if va <= 0 and d4 - d3 >= 0 and d5 - d6 >= 0: w = (d4 - d3) / ((d4 - d3) + (d5 - d6)); q = [b[i] + (c[i] - b[i]) * w for i in range(3)]
                        else:
                            den = 1 / (va + vb + vc); v = vb * den; w = vc * den; q = [a[i] + ab[i] * v + ac[i] * w for i in range(3)]
    e = [p[i] - q[i] for i in range(3)]; return d(e, e)


def main():
    pasta = sys.argv[1]; R.inicia(pasta); I = R.G['I']; n = struct.unpack_from('<i', I, 0)[0]
    CI = R.G['CI']; C = R.G['C']
    P = [struct.unpack_from('<2hf', I, 32 + 64 * i) for i in range(n)]; grade = {(p[0], p[1]): i for i, p in enumerate(P)}
    paredes = {}; caixas = {}; objs = {}; chaos = {}
    ei = open(os.path.join(pasta, 'EXTRA.IDX'), 'rb').read(); ne = struct.unpack_from('<I', ei, 4)[0]; EX = {}; FX = open(os.path.join(pasta, 'EXTRA.DAT'), 'rb')
    for i in range(ne): c_, se, ta, ge, npe = struct.unpack_from('<5I', ei, 8 + 20 * i); EX.setdefault(c_, []).append((se, ta, ge, npe))

    def carrega(c):
        if c in paredes: return
        W = []; O = []; F = []; ini, tam = struct.unpack_from('<2I', CI, 8 * c)
        if tam:
            C.seek(ini); d = C.read(tam); nb, no = struct.unpack_from('<2H', d, 0); ox = P[c][0] * T; oz = -P[c][1] * T; o = 4 + 16 * nb
            for k in range(nb):
                bx, bz, by, nv, nt, cls, _, pxz, py = struct.unpack_from('<2hf4B2H', d, 4 + 16 * k); sx = pxz / 4096; sy = py / 4096
                v = struct.unpack_from(f'<{nv + 1}I', d, o); t = d[o + (nv + 1) * 4: o + (nv + 1) * 4 + nt * 3]
                if cls != 2:
                    V2 = [(ox + bx / 256 + (q & 1023) * sx, by + (q >> 10 & 4095) * sy, oz + bz / 256 + (q >> 22) * sx) for q in v]
                    for j in range(nt): F.append((V2[t[3 * j]], V2[t[3 * j + 1]], V2[t[3 * j + 2]]))
                if cls:
                    V = [(ox + bx / 256 + (q & 1023) * sx, by + (q >> 10 & 4095) * sy, oz + bz / 256 + (q >> 22) * sx) for q in v]
                    for j in range(nt):
                        a, b_, cc = V[t[3 * j]], V[t[3 * j + 1]], V[t[3 * j + 2]]
                        e1 = [b_[i] - a[i] for i in range(3)]; e2 = [cc[i] - a[i] for i in range(3)]
                        nx = e1[1] * e2[2] - e1[2] * e2[1]; ny = e1[2] * e2[0] - e1[0] * e2[2]; nz = e1[0] * e2[1] - e1[1] * e2[0]; nn = nx * nx + ny * ny + nz * nz
                        if nn < 1e-10 or ny * ny > .36 * nn: continue
                        W.append((a, b_, cc, k, cls))
                o += ((nv + 1) * 4 + nt * 3 + 3) & ~3
            for j in range(no):
                x, z, y, h, hx, hz, r, tipo, dx, dz, _ = struct.unpack_from('<2hf5B2bB', d, tam - 16 * no + 16 * j)
                mx = ox + x / 256; mz = oz + z / 256
                if not tipo: mx += dx * .04; mz += dz * .04; ex = ez = r * .01 * .8
                else: ex = hx * .02; ez = hz * .02
                O.append((mx, mz, y, y + h * .05, ex, ez, tipo, j))
        paredes[c] = W; objs[c] = O; chaos[c] = F
        bx = []  # caixas visiveis: lotes do detalhe e da vista
        ix, iy, y0 = P[c]; b6 = struct.unpack_from('<6f', I, 40 + 64 * c); sy = 64 if b6[4] - y0 > 254 else 128
        for k in (0, 1):
            m = R.malha(c, k)
            if not m: continue
            g = m[0]; np_ = struct.unpack_from('<H', I, 64 + 64 * c + 16 * k + 14)[0]
            if not np_: continue
            Pp = [struct.unpack_from('<2H2If', g, 16 * i) for i in range(np_)]; nl = max([p[2] + p[3] for p in Pp] or [0])
            for i in range(nl):
                l = struct.unpack_from('<6f', g, 16 * np_ + 32 * i)
                bx.append((ix * T + (l[0] - l[3]) / 512, ix * T + (l[0] + l[3]) / 512, y0 + (l[1] - l[4]) / sy, y0 + (l[1] + l[4]) / sy, -iy * T + (l[2] - l[5]) / 512, -iy * T + (l[2] + l[5]) / 512))
        for e in EX.get(c, []):  # pecas extras (fachadas)
            setor, tam, geo, npe = e; FX.seek(setor * 2048); b = FX.read(geo)
            Pp = [struct.unpack_from('<2H2If', b, 16 * i) for i in range(npe)]; nl = max([p[2] + p[3] for p in Pp] or [0])
            for i in range(nl):
                l = struct.unpack_from('<6f', b, 16 * npe + 32 * i)
                bx.append((ix * T + (l[0] - l[3]) / 512, ix * T + (l[0] + l[3]) / 512, y0 + (l[1] - l[4]) / sy, y0 + (l[1] + l[4]) / sy, -iy * T + (l[2] - l[5]) / 512, -iy * T + (l[2] + l[5]) / 512, 'x'))
        caixas[c] = bx

    def chao(c, x, z, teto):
        m = None
        for A, B, Cc in chaos[c]:
            if min(A[0], B[0], Cc[0]) > x + .05 or max(A[0], B[0], Cc[0]) < x - .05 or min(A[2], B[2], Cc[2]) > z + .05 or max(A[2], B[2], Cc[2]) < z - .05: continue
            d = (B[2] - Cc[2]) * (A[0] - Cc[0]) + (Cc[0] - B[0]) * (A[2] - Cc[2])
            if abs(d) < 1e-4: continue
            u = ((B[2] - Cc[2]) * (x - Cc[0]) + (Cc[0] - B[0]) * (z - Cc[2])) / d; w = ((Cc[2] - A[2]) * (x - Cc[0]) + (A[0] - Cc[0]) * (z - Cc[2])) / d; k = 1 - u - w
            if u < -.01 or w < -.01 or k < -.01: continue
            y = u * A[1] + w * B[1] + k * Cc[1]
            if y < teto and (m is None or y > m): m = y
        return m

    def chunk(x, z): return grade.get((math.floor(x / T), math.floor(-z / T)))

    d = open(os.path.join(pasta, 'RUAS.DAT'), 'rb').read(); nn, nlg = struct.unpack_from('<2I', d, 0)
    nos = [struct.unpack_from('<3hHI', d, 16 + 12 * i) for i in range(nn)]; lig = struct.unpack_from(f'<{nlg}H', d, 16 + 12 * nn)
    achados = {}; testados = 0
    for i, (x, z, y, nflag, ini) in enumerate(nos):
        for k in range(nflag & 0x7fff):
            j = lig[ini + k]
            if j <= i or j >= nn: continue
            x1, z1, y1 = x / 4, z / 4, y / 4; x2, z2, y2 = nos[j][0] / 4, nos[j][1] / 4, nos[j][2] / 4; L = math.hypot(x2 - x1, z2 - z1)
            if L < .5: continue
            ux, uz = (x2 - x1) / L, (z2 - z1) / L
            for s in range(int(L)):
                f = (s + .5) / L; cxp, czp, cyp = x1 + (x2 - x1) * f, z1 + (z2 - z1) * f, y1 + (y2 - y1) * f; testados += 1
                for lat in (-.7, 0, .7):
                    px, pz = cxp - uz * lat, czp + ux * lat; c = chunk(px, pz)
                    if c is None: continue
                    carrega(c); fy = chao(c, px, pz, cyp + 2)
                    if fy is None: continue
                    cyp_ = fy
                    for a, b_, cc, blk, cls in paredes[c]:
                        if min(a[0], b_[0], cc[0]) > px + RAIO or max(a[0], b_[0], cc[0]) < px - RAIO or min(a[2], b_[2], cc[2]) > pz + RAIO or max(a[2], b_[2], cc[2]) < pz - RAIO: continue
                        hit = False
                        for h in ALT:
                            if tri_dist2((px, cyp_ - .15 + h, pz), a, b_, cc) < RAIO * RAIO: hit = True; break
                        if not hit: continue
                        vb = [b for b in caixas[c] if len(b) == 6 and b[0] - .4 <= px <= b[1] + .4 and b[4] - .4 <= pz <= b[5] + .4 and b[2] - .5 <= cyp_ + 1 <= b[3] + .5]; vis = bool(vb); soExtra = vis and all(len(b) > 6 for b in vb)
                        key = (c, blk, 'parede' if lat else 'CENTRO')
                        r = achados.setdefault(key, [0, 0, px, pz, cyp_, cls])
                        r[0] += 1; r[1] += 0 if vis else 1
                        if soExtra: r.append(1)
                    for mx, mz, oy0, oy1, ex, ez, tipo, oj in objs[c]:
                        if oy0 > cyp_ + 1.6 or oy1 < cyp_ + .42: continue
                        dx = abs(px - mx) - ex; dz = abs(pz - mz) - ez
                        if max(dx, 0) ** 2 + max(dz, 0) ** 2 >= RAIO * RAIO: continue
                        vis = any(b[0] - .4 <= mx <= b[1] + .4 and b[4] - .4 <= mz <= b[5] + .4 for b in caixas[c])
                        r = achados.setdefault((c, oj, ('OBJCENTRO' if not lat else 'objeto') + str(tipo)), [0, 0, mx, mz, oy0, tipo]); r[0] += 1; r[1] += 0 if vis else 1
    cen = sorted(((v[0], k, v) for k, v in achados.items() if k[2].upper().startswith(('CENTRO', 'OBJCENTRO'))), reverse=True)
    print(f'no centro da faixa: {len(cen)}; sem nada visivel: {sum(1 for v in cen if v[2][1])}; visiveis so pela peca extra: {sum(1 for v in cen if len(v[2]) > 6)}')
    for n_, (c, blk, tipo), v in cen[:40]: print(f'  {tipo:10s} chunk {c} ({P[c][0]},{P[c][1]}) bloco/obj {blk} cls {v[5]}: {v[0]} pontos ({v[1]} sem geometria visivel) em x={v[2]:.1f} z={v[3]:.1f} y={v[4]:.1f}')
    inv = sorted(((v[1], k, v) for k, v in achados.items() if v[1]), reverse=True)
    print(f'pontos de rua testados {testados}; paredes/objetos que barram a rua: {len(achados)}; sem nada visivel ali: {len(inv)}')
    for nv_, (c, blk, tipo), v in inv[:60]:
        print(f'  {tipo:8s} chunk {c} ({P[c][0]},{P[c][1]}) bloco/obj {blk} cls {v[5]}: {v[1]} de {v[0]} pontos sem geometria visivel; em x={v[2]:.1f} z={v[3]:.1f} y={v[4]:.1f}')
    with open(os.environ.get('PAREDES_SAIDA') or os.path.join(os.path.dirname(os.path.abspath(__file__)), 'paredes-achadas.txt'), 'w') as f:
        for nv_, (c, blk, tipo), v in inv:
            if tipo in ('CENTRO', 'OBJCENTRO0', 'OBJCENTRO1', 'OBJCENTRO2', 'OBJCENTRO3') or v[1] * 2 >= v[0]: f.write(f'{tipo} {c} {blk} {v[5]} {v[1]} {v[0]} {v[2]:.2f} {v[3]:.2f} {v[4]:.2f}\n')


if __name__ == '__main__':
    main()

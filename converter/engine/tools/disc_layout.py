"""Regrava o mapa para o streaming (etapas E3, E4 e E5). Uso: disc_layout.py <pasta run>
Le MUNDO.IDX, MUNDO*.DAT, COLIS.IDX e COLIS.DAT e grava MZ.IDX e MZ*.DAT na mesma pasta. Os arquivos de entrada ficam como estao.
- E3: cada bairro de 4x4 chunks fica junto no disco (vista, chao, texturas do bairro, detalhe), e os bairros seguem uma curva de Hilbert,
  entao vizinhos no mapa ficam vizinhos no disco e uma leitura so traz varios pedacos.
- E4: textura que dois ou mais chunks do mesmo bairro usam no detalhe e gravada uma vez so, num pacote do bairro.
- E5: geometria, texturas e chao em LZ4 (cada pedaco separado, para continuar lendo so o que precisa).
Nada muda no conteudo: o motor descompacta e recebe exatamente os mesmos bytes.
Modo --ruas <pasta de saida> (experimento, nao toca na pasta de entrada): os bairros seguem as ruas (RUAS.DAT) em vez da curva de Hilbert,
  e o disco tem dois trechos: primeiro vista+chao de todos os bairros, depois texturas+detalhe. Assim bairros seguidos numa rua ficam
  seguidos no disco e uma leitura so atravessa varios. O motor reconhece pelo campo 6 do cabecalho (primeiro pedaco do segundo trecho)."""
import os, struct, sys, random, math
from multiprocessing import Pool

SETP = 976000 * 2048
MAGIC = 0x5A4D0003  # v3: malhas em 4 celulas de 16 m e caixas de recorte reais


def lz4(b):
    """LZ4 em bloco (formato padrao), guloso."""
    n = len(b); out = bytearray(); H = {}; i = a = 0; lim = n - 12; miss = 0
    def emite(lit_ini, lit_fim, off, m):
        l = lit_fim - lit_ini; ml = m - 4 if m else 0
        out.append((min(l, 15) << 4) | (min(ml, 15) if m else 0))
        if l >= 15:
            r = l - 15
            while r >= 255: out.append(255); r -= 255
            out.append(r)
        out.extend(b[lit_ini:lit_fim])
        if m:
            out.extend((off & 255, off >> 8))
            if ml >= 15:
                r = ml - 15
                while r >= 255: out.append(255); r -= 255
                out.append(r)
    while i < lim:
        k = b[i:i + 4]; j = H.get(k); H[k] = i
        if j is not None and i - j < 65536:
            while i > a and j > 0 and b[i - 1] == b[j - 1]: i -= 1; j -= 1
            m = 4; mx = n - 5 - i
            while m + 32 <= mx and b[j + m:j + m + 32] == b[i + m:i + m + 32]: m += 32
            while m < mx and b[j + m] == b[i + m]: m += 1
            emite(a, i, i - j, m); i += m; a = i; miss = 0
            if i - 2 > 0 and i - 2 < lim: H[b[i - 2:i + 2]] = i - 2
        else:
            miss += 1; i += 1 + (miss >> 6)
    emite(a, n, 0, 0)
    return bytes(out)


def unlz4(c, n):
    o = bytearray(); i = 0
    while i < len(c):
        t = c[i]; i += 1; l = t >> 4
        if l == 15:
            while True:
                s = c[i]; i += 1; l += s
                if s != 255: break
        o += c[i:i + l]; i += l
        if i >= len(c): break
        off = c[i] | c[i + 1] << 8; i += 2; m = t & 15
        if m == 15:
            while True:
                s = c[i]; i += 1; m += s
                if s != 255: break
        m += 4; p = len(o) - off
        if off >= m: o += o[p:p + m]
        else:
            for q in range(m): o.append(o[p + q])
    assert len(o) == n, (len(o), n)
    return bytes(o)


def pack(b):
    """devolve o que vai no disco: LZ4 se ganhar, senao os bytes crus (o motor reconhece pelo tamanho igual)"""
    if not b: return b''
    c = lz4(b)
    if len(c) >= len(b): return b
    if random.random() < .02: assert unlz4(c, len(b)) == b
    return c


def hilbert(n, x, y):
    d = 0; s = n // 2
    while s:
        rx = 1 if x & s else 0; ry = 1 if y & s else 0; d += s * s * ((3 * rx) ^ ry)
        if not ry:
            if rx: x = s - 1 - x; y = s - 1 - y
            x, y = y, x
        s //= 2
    return d


def ordemRuas(pasta, B, nbx, bx0, by0, N):
    """bairros encadeados pelas ruas: cada bairro liga a no maximo dois vizinhos, os mais ligados por rua primeiro (vias expressas valem 3)"""
    d = open(os.path.join(pasta, 'RUAS.DAT'), 'rb').read(); nn, nl = struct.unpack_from('<2I', d, 0)
    nos = [struct.unpack_from('<3hHI', d, 16 + 12 * i) for i in range(nn)]; lig = struct.unpack_from(f'<{nl}H', d, 16 + 12 * nn)
    def blk(x, z):
        ix = math.floor(x / 32); iy = math.floor(-z / 32); b = ((ix >> 2) - bx0) + ((iy >> 2) - by0) * nbx
        return b if b in B else None
    W = {}
    for i, (x, z, y, n, ini) in enumerate(nos):
        w = 3 if n & 0x8000 else 1
        for k in range(n & 0x7fff):
            j = lig[ini + k]
            if j <= i or j >= nn: continue
            x1, z1 = x / 4, z / 4; x2, z2 = nos[j][0] / 4, nos[j][1] / 4; L = math.hypot(x2 - x1, z2 - z1); m = max(1, int(L / 8)); a = blk(x1, z1)
            for q in range(1, m + 1):
                b = blk(x1 + (x2 - x1) * q / m, z1 + (z2 - z1) * q / m)
                if a is not None and b is not None and a != b: e = (min(a, b), max(a, b)); W[e] = W.get(e, 0) + w
                if b is not None: a = b
    pai = {b: b for b in B}; deg = {b: 0 for b in B}; viz = {b: [] for b in B}
    def acha(b):
        while pai[b] != b: pai[b] = pai[pai[b]]; b = pai[b]
        return b
    for (a, b), w in sorted(W.items(), key=lambda e: -e[1]):
        if deg[a] < 2 and deg[b] < 2 and acha(a) != acha(b): pai[acha(a)] = acha(b); deg[a] += 1; deg[b] += 1; viz[a].append(b); viz[b].append(a)
    vis = set(); cadeias = []
    for b in sorted(B, key=lambda b: hilbert(N, b % nbx, b // nbx)):
        if b in vis or deg[b] > 1: continue
        c = [b]; vis.add(b); p, q = None, b
        while True:
            nx = [v for v in viz[q] if v != p and v not in vis]
            if not nx: break
            p, q = q, nx[0]; c.append(q); vis.add(q)
        cadeias.append(c)
    assert len(vis) == len(B), (len(vis), len(B))
    h = lambda b: hilbert(N, b % nbx, b // nbx)
    cadeias = [c if h(c[0]) <= h(c[-1]) else c[::-1] for c in cadeias]; cadeias.sort(key=lambda c: h(c[0]))
    print(f'  ruas: {len(W)} ligacoes, {len(cadeias)} cadeias, maior {max(len(c) for c in cadeias)} bairros')
    return [b for c in cadeias for b in c]


G = {}
def inicia(pasta):
    G['F'] = [open(os.path.join(pasta, f'MUNDO{k}.DAT'), 'rb') for k in range(4) if os.path.exists(os.path.join(pasta, f'MUNDO{k}.DAT'))]
    G['C'] = open(os.path.join(pasta, 'COLIS.DAT'), 'rb')
    G['I'] = open(os.path.join(pasta, 'MUNDO.IDX'), 'rb').read()
    G['CI'] = open(os.path.join(pasta, 'COLIS.IDX'), 'rb').read()


def malha(i, k):
    s, t, g, nl, np_ = struct.unpack_from('<3I2H', G['I'], 64 + 64 * i + 16 * k)
    if not nl: return None
    f = G['F'][s // 976000]; f.seek(s % 976000 * 2048); b = f.read(t)
    n = struct.unpack_from('<I', b, g)[0]; o = g + 16; tx = []
    for _ in range(n):
        tid, w, h = struct.unpack_from('<3H', b, o); z = (80 + w * h // 2 + 15) & ~15; tx.append((tid, b[o:o + z])); o += z
    return b[:g], tx


def celulas(g, np_, c):
    """reordena as partes da malha por celula de 16 m (pelo centro de cada lote) e poe no fim a tabela das celulas.
    Os bytes dos vertices nao mudam, so andam para frente; devolve a malha nova, o novo numero de partes e a caixa real"""
    ix, iy, y0 = struct.unpack_from('<2hf', G['I'], 32 + 64 * c); b = struct.unpack_from('<6f', G['I'], 40 + 64 * c)
    P = [struct.unpack_from('<2H2If', g, 16 * i) for i in range(np_)]; nl = max([p[2] + p[3] for p in P] or [0])
    L = [list(struct.unpack_from('<6f2I', g, 16 * np_ + 32 * i)) for i in range(nl)]; vert = g[16 * np_ + 32 * nl:]
    cel = [min(1, max(0, int(l[0] / 512 // 16))) + 2 * min(1, max(0, int(-l[2] / 512 // 16))) for l in L]
    NP, NL, tab = [], [], []
    for q in range(4):
        a = len(NP)
        for tex, fl, ini, n, uv in P:
            ls = [L[j] for j in range(ini, ini + n) if cel[j] == q]
            if ls: NP.append((tex, fl, len(NL), len(ls), uv)); NL += ls
        tab.append(a | len(NP) << 16)
    assert len(NL) == nl and len(NP) < 65536
    delta = 16 * (len(NP) - np_)
    for l in NL: l[6] += delta
    out = b''.join(struct.pack('<2H2If', *p) for p in NP) + b''.join(struct.pack('<6f2I', *l) for l in NL) + vert + struct.pack('<4I', *tab)
    sy = 64 if b[4] - y0 > 254 else 128; ox = ix * 32; oz = -iy * 32
    cx = [ox + (l[0] - l[3]) / 512 for l in L] + [ox + (l[0] + l[3]) / 512 for l in L]; cz = [oz + (l[2] - l[5]) / 512 for l in L] + [oz + (l[2] + l[5]) / 512 for l in L]
    cy = [y0 + (l[1] - l[4]) / sy for l in L] + [y0 + (l[1] + l[4]) / sy for l in L]
    caixa = (min(cx), min(cy), min(cz), max(cx), max(cy), max(cz)) if L else None
    return out, len(NP), caixa


def bairro(arg):
    """um bairro: lista de (k, c, bytes no disco, parte da geometria, tamanho cru extra)"""
    bi, chunks = arg; random.seed(bi); un = []
    M = {(c, k): malha(c, k) for c in chunks for k in (0, 1)}; NPs = {}; CX = {}
    for (c, k), m in list(M.items()):
        if m:
            np_ = struct.unpack_from('<H', G['I'], 64 + 64 * c + 16 * k + 14)[0]; g2, n2, cx = celulas(m[0], np_, c); M[c, k] = (g2, m[1]); NPs[c, k] = n2
            if cx: o = CX.get(c, cx); CX[c] = tuple(min(o[i], cx[i]) for i in range(3)) + tuple(max(o[i], cx[i]) for i in range(3, 6))
    for c in chunks:  # vista
        m = M[c, 1]
        if m:
            g, tx = m; tb = struct.pack('<4I', len(tx), 0, 0, 0) + b''.join(t for _, t in tx)
            gc, tc = pack(g), pack(tb); un.append((1, c, gc + tc, len(gc), len(g) + len(tb), len(g), NPs[c, 1]))
    for c in chunks:  # chao
        ini, tam = struct.unpack_from('<2I', G['CI'], 8 * c)
        if tam:
            G['C'].seek(ini); b = G['C'].read(tam); bc = pack(b); un.append((2, c, bc, len(bc), tam))
    uso = {}
    for c in chunks:
        if M[c, 0]:
            for tid, t in M[c, 0][1]: uso.setdefault(tid, [t, 0])[1] += 1
    pk = b''; ofs = {}
    for tid in sorted(uso):
        if uso[tid][1] > 1: ofs[tid] = len(pk); pk += uso[tid][0]
    if pk:
        pc = pack(pk); un.append((3, bi, pc, len(pk), len(pk)))
    for c in chunks:  # detalhe
        m = M[c, 0]
        if m:
            g, tx = m; prop = [t for tid, t in tx if tid not in ofs]; com = [ofs[tid] for tid, _ in tx if tid in ofs]
            tb = struct.pack('<4I', len(prop), len(com), 0, 0) + b''.join(prop) + struct.pack(f'<{len(com)}I', *com)
            gc, tc = pack(g), pack(tb); un.append((0, c, gc + tc, len(gc), len(g) + len(tb), len(g), NPs[c, 0]))
    return bi, un, CX


class Saida:
    def __init__(s, pasta): s.p = pasta; s.pos = 0; s.f = None; s.k = -1
    def grava(s, b):
        while b:
            k = s.pos // SETP
            if k != s.k:
                if s.f: s.f.close()
                s.f = open(os.path.join(s.p, f'MZ{k}.DAT'), 'wb'); s.k = k
            n = min(len(b), SETP - s.pos % SETP); s.f.write(b[:n]); s.pos += n; b = b[n:]


def main():
    pasta = sys.argv[1]; modo = sys.argv[2] if len(sys.argv) > 3 else ''; ruas = modo == '--ruas'; ruas1 = modo == '--ruas1'; dest = os.path.abspath(sys.argv[3]) if modo else pasta  # --ruas1: so a ordem das ruas, um trecho so (cada bairro junto como antes)
    assert not modo or os.path.abspath(pasta) != dest, 'a saida do experimento precisa ser outra pasta'
    os.makedirs(dest, exist_ok=True)
    for a in os.listdir(dest):
        if a.startswith('MZ') and (a.endswith('.DAT') or a.endswith('.IDX')): os.remove(os.path.join(dest, a))
    inicia(pasta); d = G['I']; n, nt, T, gx0, gy0, gnx, gny, _ = struct.unpack_from('<8i', d)
    P = [struct.unpack_from('<2h', d, 32 + 64 * i) for i in range(n)]
    bx0 = min(p[0] >> 2 for p in P); by0 = min(p[1] >> 2 for p in P); nbx = max(p[0] >> 2 for p in P) - bx0 + 1; nby = max(p[1] >> 2 for p in P) - by0 + 1
    B = {}
    for i, (ix, iy) in enumerate(P): B.setdefault((ix >> 2) - bx0 + ((iy >> 2) - by0) * nbx, []).append(i)
    for v in B.values(): v.sort(key=lambda i: (P[i][1], P[i][0]))
    N = 1
    while N < max(nbx, nby): N *= 2
    ordem = ordemRuas(pasta, B, nbx, bx0, by0, N) if ruas or ruas1 else sorted(B, key=lambda b: hilbert(N, b % nbx, b // nbx))
    s = Saida(dest); un = []; segB = []; tmpB = open(os.path.join(dest, 'B.tmp'), 'wb') if ruas else None; posB = 0; uid = {}; colU = [0xFFFFFFFF] * n; pkU = [0xFFFFFFFF] * (nbx * nby); mx = 0; cru = 0; caixas = {}
    with Pool(max(1, os.cpu_count() - 2), initializer=inicia, initargs=(pasta,)) as pool:
        for q, (bi, us, cxs) in enumerate(pool.imap(bairro, [(b, B[b]) for b in ordem], chunksize=2)):
            caixas.update(cxs)
            for k, c, b, cg, raw, *gn in us:
                if ruas and k in (0, 3):  # segundo trecho: texturas e detalhe, gravados depois de toda a vista e chao
                    pad = -posB % 16; tmpB.write(bytes(pad)); posB += pad; segB.append((posB, k, c, len(b), cg, raw, gn)); tmpB.write(b); posB += len(b); cru += raw; continue
                pad = -s.pos % 16
                if pad: s.grava(bytes(pad))
                assert s.pos < 1 << 32 and len(b) < 1 << 23 and cg < 1 << 23 and c < 1 << 18
                un.append(struct.pack('<3I', s.pos >> 4 | k << 28, len(b) | (c & 511) << 23, cg | (c >> 9) << 23))
                if k == 2: colU[c] = len(un) - 1; mx = max(mx, raw)
                elif k == 3: pkU[c] = len(un) - 1
                else: uid[c, k] = (len(un) - 1, raw, gn[0], gn[1]); mx = max(mx, raw - gn[0])
                s.grava(b); cru += raw
            if q % 100 == 0: print(f'  bairro {q}/{len(ordem)}  {s.pos / 1e9:.2f} GB', flush=True)
    sB = 0
    if ruas:  # junta o segundo trecho depois do primeiro, comecando num setor novo
        tmpB.close(); s.grava(bytes(-s.pos % 2048)); base = s.pos; sB = len(un)
        for rel, k, c, nb, cg, raw, gn in segB:
            un.append(struct.pack('<3I', (base + rel) >> 4 | k << 28, nb | (c & 511) << 23, cg | (c >> 9) << 23))
            if k == 3: pkU[c] = len(un) - 1
            else: uid[c, k] = (len(un) - 1, raw, gn[0], gn[1]); mx = max(mx, raw - gn[0])
        with open(os.path.join(dest, 'B.tmp'), 'rb') as f:
            while True:
                q = f.read(64 << 20)
                if not q: break
                s.grava(q)
        os.remove(os.path.join(dest, 'B.tmp'))
    s.grava(bytes(-s.pos % 2048)); s.f.close()
    I = bytearray(d); struct.pack_into('<i', I, 28, MAGIC)
    for (c, k), (u, raw, geo, np_) in uid.items(): struct.pack_into('<3I', I, 64 + 64 * c + 16 * k, u, raw, geo); struct.pack_into('<H', I, 64 + 64 * c + 16 * k + 14, np_)
    for c, cx in caixas.items():  # caixa de recorte: cobre toda a geometria; o topo so cresce sem trocar a escala dos vertices
        y0 = struct.unpack_from('<f', I, 32 + 64 * c + 4)[0]; b = list(struct.unpack_from('<6f', I, 40 + 64 * c)); top = max(b[4], cx[4])
        if (top - y0 > 254) != (b[4] - y0 > 254): top = b[4]
        struct.pack_into('<6f', I, 40 + 64 * c, min(b[0], cx[0]), min(b[1], cx[1]), min(b[2], cx[2]), max(b[3], cx[3]), top, max(b[5], cx[5]))
    I += struct.pack('<8i', len(un), bx0, by0, nbx, nby, (mx + 15) & ~15, sB, 0) + b''.join(un) + struct.pack(f'<{n}I', *colU) + struct.pack(f'<{nbx * nby}I', *pkU)
    open(os.path.join(dest, 'MZ.IDX'), 'wb').write(I)
    print(f'MZ: {len(un)} pedacos, {s.pos / 1e9:.2f} GB no disco de {cru / 1e9:.2f} GB crus; bairros {nbx}x{nby}; maior parte solta {mx // 1024} KB')


if __name__ == '__main__':
    main()

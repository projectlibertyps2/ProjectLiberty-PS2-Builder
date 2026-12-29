"""Regrava o mapa para o streaming (etapas E3, E4 e E5). Uso: disc_layout.py <pasta run>
Le MUNDO.IDX, MUNDO*.DAT, COLIS.IDX e COLIS.DAT e grava MZ.IDX e MZ*.DAT na mesma pasta. Os arquivos de entrada ficam como estao.
- E3: cada bairro de 4x4 chunks fica junto no disco (vista, chao, texturas do bairro, detalhe), e os bairros seguem uma curva de Hilbert,
  entao vizinhos no mapa ficam vizinhos no disco e uma leitura so traz varios pedacos.
- E4: textura que dois ou mais chunks do mesmo bairro usam no detalhe e gravada uma vez so, num pacote do bairro.
- r81: malhas em tiras de triangulos (tristrips.cs), sem os triangulos que o motor ja apagava (APAGA.DAT, entao storefronts.py e building_fronts.py vem antes). Sem o compilador do Windows ficam em lista, como antes.
- E5: geometria, texturas e chao em LZ4 (cada pedaco separado, para continuar lendo so o que precisa).
Nada muda no conteudo: o motor descompacta e recebe exatamente os mesmos bytes.
Modo --para <pasta de saida>: igual, mas grava em outra pasta.
Modo --ruas <pasta de saida> (experimento, nao toca na pasta de entrada): os bairros seguem as ruas (RUAS.DAT) em vez da curva de Hilbert,
  e o disco tem dois trechos: primeiro vista+chao de todos os bairros, depois texturas+detalhe. Assim bairros seguidos numa rua ficam
  seguidos no disco e uma leitura so atravessa varios. O motor reconhece pelo campo 6 do cabecalho (primeiro pedaco do segundo trecho)."""
import os, struct, subprocess, sys, tempfile, random, math, shutil
from multiprocessing import Pool
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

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


AP = {}
def apertaExe():
    """compila tools/compress.cs (LZ4 com escolha otima) com o compilador que ja vem no Windows; sem ele, vale o compressor simples daqui"""
    aq = os.path.dirname(os.path.abspath(__file__)); cs = os.path.join(aq, 'compress.cs'); ts = os.path.join(aq, 'tristrips.cs'); csc = os.path.join(os.environ.get('WINDIR', 'C:/Windows'), 'Microsoft.NET', 'Framework64', 'v4.0.30319', 'csc.exe')
    if not all(map(os.path.exists, (cs, ts, csc))): return ''
    d = tempfile.mkdtemp(prefix='aperta'); exe = os.path.join(d, 'aperta.exe'); r = subprocess.run([csc, '/nologo', '/optimize+', '/out:' + exe, cs, ts], capture_output=True, text=True, errors='replace')
    if r.returncode or not os.path.exists(exe): print('  compress.cs nao compilou:', (r.stdout or '')[-300:]); return ''
    return exe
def ajuda():
    if not AP.get('p'): AP['p'] = subprocess.Popen([G['exe'], '4'], stdin=subprocess.PIPE, stdout=subprocess.PIPE)
    return AP['p']
def tiras(g, np_, c, k):
    """malha (ja em celulas) em tiras; o ajudante confere triangulo por triangulo, com o sentido, e a malha errada nunca passa"""
    if 'A' not in G:
        G['A'] = {}; t = os.path.join(G['pasta'], 'APAGA.DAT'); d = open(t, 'rb').read() if os.path.exists(t) else bytes(4); o = 4
        for _ in range(struct.unpack_from('<I', d)[0]): q, n = struct.unpack_from('<2I', d, o); G['A'][q] = struct.unpack_from(f'<{n}I', d, o + 8); o += 8 + 4 * n
    y0 = struct.unpack_from('<f', G['I'], 36 + 64 * c)[0]; top = struct.unpack_from('<f', G['I'], 56 + 64 * c)[0]; fora = []
    for e in G['A'].get(c, ()) if k == 0 else ():  # a mesma conferencia de apaga() em streaming.c
        p = (e & 0xFFFFF) << 3
        if p + 24 <= len(g) and (lambda x, y, z: (x * 7 ^ y * 131 ^ z * 8209) & 0xFFF)(*struct.unpack_from('<3h', g, p)) == e >> 20: fora.append(p)
    p = ajuda(); p.stdin.write(struct.pack('<iifii', -len(g), np_, 64 if top - y0 > 254 else 128, len(fora), 1) + struct.pack(f'<{len(fora)}i', *fora) + g); p.stdin.flush()
    n, nl, ok = struct.unpack('<3i', p.stdout.read(12)); m = p.stdout.read(n); assert ok and len(m) == n and nl < 65536, ('tiras', c, k, ok, nl); return m, nl
def aperta(b):
    """mesmo formato LZ4, cerca de 25% menor na geometria e com menos trechos para descompactar"""
    if not G.get('exe'): return lz4(b)
    p = ajuda()
    p.stdin.write(struct.pack('<i', len(b))); p.stdin.write(b); p.stdin.flush(); return p.stdout.read(struct.unpack('<i', p.stdout.read(4))[0])


def pack(b):
    """devolve o que vai no disco: LZ4 se ganhar, senao os bytes crus (o motor reconhece pelo tamanho igual)"""
    if not b: return b''
    c = aperta(b)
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
        for k in range(n & 0x3fff):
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
def inicia(pasta, exe='', perto=()):
    G['exe'] = exe; G['pasta'] = pasta; G['perto'] = perto
    G['F'] = [open(os.path.join(pasta, f'MUNDO{k}.DAT'), 'rb') for k in range(8) if os.path.exists(os.path.join(pasta, f'MUNDO{k}.DAT'))]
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


NTAPA = 4
def tapa(g, np_, c, k, tx):
    """as 4 maiores paredes cheias e opacas da malha (tools/occluders.py), 16 bytes cada: x0 z0 x1 z1 y0 y1 (escala dos vertices), celulas, 0. So servem para nao desenhar o que esta inteiro atras delas"""
    import occluders as tapadores, numpy as np
    y0 = struct.unpack_from('<f', G['I'], 36 + 64 * c)[0]; top = struct.unpack_from('<f', G['I'], 56 + 64 * c)[0]; sy = 64 if top - y0 > 254 else 128
    if 'V' not in G:
        a = os.path.join(G['pasta'], 'VIDROS.DAT'); G['V'] = set()
        if os.path.exists(a):
            d = open(a, 'rb').read(); q = struct.unpack_from('<I', d)[0]; G['V'] |= set(struct.unpack_from(f'<{q}H', d, 4)); o = 4 + 2 * (q + (q & 1)); q2 = struct.unpack_from('<I', d, o)[0]
            if q2 < 4000: G['V'] |= set(struct.unpack_from(f'<{q2}H', d, o + 4))
    opaca = {i for i, t in tx if i not in G['V'] and min(t[19:80:4]) >= 0x7E}
    if k == 0 and G['A'].get(c): return bytes(16 * NTAPA)  # poucos setores perdem triangulos pelo APAGA.DAT: ficam sem tapador
    T_, C_ = [], []; tab = struct.unpack_from('<4I', g, len(g) - 16)
    for q in range(4):
        for i in range(tab[q] & 0xFFFF, tab[q] >> 16):
            tex, fl, ini, n, _ = struct.unpack_from('<2H2If', g, 16 * i)
            if fl & ~1 or tex not in opaca: continue
            for l in range(ini, ini + n):
                of, nv = struct.unpack_from('<2I', g, 16 * np_ + 32 * l + 24); v = np.frombuffer(g, '<i2', nv * 4, of).reshape(-1, 3, 4)[:, :, :3] / (512., sy, 512.)
                T_.append(v); C_ += [q] * len(v)
    if not T_: return bytes(16 * NTAPA)
    r = b''
    for x0, z0, x1, z1, a, b, ms in tapadores.paredes(np.vstack(T_), NTAPA, C_):
        w = [round(x0 * 512), round(z0 * 512), round(x1 * 512), round(z1 * 512), math.ceil(a * sy), math.floor(b * sy)]
        if max(map(abs, w)) < 32767: r += struct.pack('<8h', *w, ms, 0)
    return r + bytes(16 * NTAPA - len(r))


def quadra(I, c): ix, iy = struct.unpack_from('<2h', I, 32 + 64 * c); return (ix >> 1 & 1) + (iy >> 1 & 1) * 2
def pacoteVista(vis):
    """r86: {chunk: [(id, textura)]} -> (pacote da quadra, {chunk: lista propria}). Antes cada chunk trazia copia das mesmas texturas. Um pacote por bairro cortaria mais, mas atrasava a primeira imagem"""
    uso = {}; pk = b''; ofs = {}
    for tx in vis.values():
        for tid, t in tx: uso.setdefault(tid, [t, 0])[1] += 1
    for tid in sorted(uso):
        if uso[tid][1] > 1: ofs[tid] = len(pk); pk += uso[tid][0]
    r = {}
    for c, tx in vis.items():
        prop = [t for tid, t in tx if tid not in ofs]; com = [ofs[tid] for tid, _ in tx if tid in ofs]
        r[c] = struct.pack('<4I', len(prop), len(com), 0, 0) + b''.join(prop) + struct.pack(f'<{len(com)}I', *com)
    return pk, r


def len_partes(g): return struct.unpack_from('<4I', g, len(g) - 16)[3] >> 16
def escalaY(c): return 64 if struct.unpack_from('<f', G['I'], 56 + 64 * c)[0] - struct.unpack_from('<f', G['I'], 36 + 64 * c)[0] > 254 else 128
def longe(g, np_, c):
    """r86: malha da cidade de longe com menos triangulos (far_lod.py), em lista"""
    import far_lod
    r = far_lod.simplify(g, np_, escalaY(c)); return (r[0], r[1]) if r else (g, np_)
def meia(t, w, h):
    """textura 4 bits com metade do lado: media de cada 2x2, na mesma paleta"""
    import numpy as np
    pal = np.frombuffer(t, 'u1', 64, 16).reshape(16, 4).astype('f4'); b = np.frombuffer(t, 'u1', w * h // 2, 80); x = np.column_stack([b & 15, b >> 4]).reshape(h, w); m = pal[x].reshape(h // 2, 2, w // 2, 2, 4).mean((1, 3)); i = ((m[:, :, None] - pal) ** 2).sum(-1).argmin(-1).astype('u1')
    r = struct.pack('<3H', struct.unpack_from('<H', t)[0], w // 2, h // 2) + t[6:80] + (i[:, ::2] | i[:, 1::2] << 4).tobytes(); return r + bytes(-len(r) % 16)
def menores(tx):
    """r86: textura de 128 que so a cidade de longe usa vai com 64: a 50 m ela nao mostra mais que isso. A que o detalhe tambem usa nao muda (a memoria de video guarda uma por numero)"""
    r = []
    for tid, t in tx: w, h = struct.unpack_from('<2H', t, 2); r.append((tid, meia(t, w, h) if w * h >= 128 * 64 and min(w, h) > 32 and tid not in G['perto'] else t))
    return r
def doDetalhe(pasta, u=None):
    """numeros das texturas que o detalhe e as pecas extras usam"""
    r = set(); I = open(os.path.join(pasta, 'MUNDO.IDX'), 'rb').read(); fs = [open(os.path.join(pasta, f'MUNDO{k}.DAT'), 'rb') for k in range(8) if os.path.exists(os.path.join(pasta, f'MUNDO{k}.DAT'))]
    for c in range(struct.unpack_from('<i', I)[0]):
        s, t, g, nl, np_ = struct.unpack_from('<3I2H', I, 64 + 64 * c)
        if nl: f = fs[s // 976000]; f.seek(s % 976000 * 2048); b = f.read(16 * np_); r.update(struct.unpack_from('<H', b, 16 * i)[0] for i in range(np_))
    x = os.path.join(pasta, 'EXTRA.IDX')
    if os.path.exists(x):
        d = open(x, 'rb').read(); f = open(os.path.join(pasta, 'EXTRA.DAT'), 'rb')
        for i in range(struct.unpack_from('<I', d, 4)[0]):
            c, s, t, g, np_ = struct.unpack_from('<5I', d, 8 + 20 * i); f.seek(s * 2048); b = f.read(16 * np_); r.update(struct.unpack_from('<H', b, 16 * j)[0] for j in range(np_))
    return r


def bairro(arg):
    """um bairro: lista de (k, c, bytes no disco, parte da geometria, tamanho cru extra)"""
    bi, chunks = arg; random.seed(bi); un = []
    M = {(c, k): malha(c, k) for c in chunks for k in (0, 1)}; NPs = {}; CX = {}
    for (c, k), m in list(M.items()):
        if m:
            np_ = struct.unpack_from('<H', G['I'], 64 + 64 * c + 16 * k + 14)[0]; g2, n2, cx = celulas(m[0], np_, c); nl2 = struct.unpack_from('<H', G['I'], 64 + 64 * c + 16 * k + 12)[0]
            if G.get('exe') and k == 1: g2, n2 = longe(g2, n2, c)
            if G.get('exe'): g1 = celulas(m[0], np_, c)[0] if k == 1 else g2; g2, nl2 = tiras(g2, n2, c, k); t_ = tapa(g1, len_partes(g1), c, k, m[1]); g2 = g2[:-16] + t_ + g2[-16:]
            M[c, k] = (g2, m[1]); NPs[c, k] = nl2 | n2 << 16
            if cx: o = CX.get(c, cx); CX[c] = tuple(min(o[i], cx[i]) for i in range(3)) + tuple(max(o[i], cx[i]) for i in range(3, 6))
    for q in range(4):  # vista, por quadra de 2x2 chunks: as texturas repartidas e depois os chunks
        vis = {c: menores(M[c, 1][1]) for c in chunks if M[c, 1] and quadra(G['I'], c) == q}; pv, tbs = pacoteVista(vis)
        if pv: un.append((3, -1 - (bi * 4 + q), pack(pv), len(pv), len(pv)))
        for c in vis: g = M[c, 1][0]; gc, tc = pack(g), pack(tbs[c]); un.append((1, c, gc + tc, len(gc), len(g) + len(tbs[c]), len(g), NPs[c, 1]))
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


def reparte(arg):
    """um bairro do MZ pronto: so a cidade de longe muda (malha, texturas e o lugar delas), o resto e copiado byte a byte"""
    bi, L = arg; f = open(os.path.join(G['pasta'], 'MZ0.DAT'), 'rb'); vis = {}; geo = {}; out = []; random.seed(bi)
    def le(o, n): f.seek(o); return f.read(n)
    for o, k, ct, cg, c, tb in L:
        if k != 1: continue
        b = le(o, ct); g = b[:cg]; ng, _, n0 = struct.unpack_from('<I2H', G['I'], 64 + 64 * c + 24); g = g if cg == ng else unlz4(g, ng); g2, n2 = longe(g, n0, c); nn = struct.unpack_from('<I', G['I'], 64 + 64 * c + 28)[0]; t = b[cg:]
        if g2 is not g: g3, nl = tiras(g2, n2, c, 1); g3 = g3[:-16] + g[-80:-16] + g3[-16:]; geo[c] = (pack(g3), len(g3), nl | n2 << 16)
        else: geo[c] = (b[:cg], ng, nn)
        t = t if len(t) == tb else unlz4(t, tb); n, com = struct.unpack_from('<2I', t); assert not com; p = 16; tx = []
        for _ in range(n): tid, w, h = struct.unpack_from('<3H', t, p); z = (80 + w * h // 2 + 15) & ~15; tx.append((tid, t[p:p + z])); p += z
        assert p <= tb < p + 16; vis[c] = menores(tx)
    for q in range(4):
        v = {c: t for c, t in vis.items() if quadra(G['I'], c) == q}; pv, tbs = pacoteVista(v)
        if pv: out.append((3, -1 - (bi * 4 + q), pack(pv), len(pv), 0))
        for c in v: out.append((1, c, geo[c][0] + pack(tbs[c]), len(geo[c][0]), (len(tbs[c]) + geo[c][1], *geo[c][1:])))
    for o, k, ct, cg, c, tb in L:
        if k != 1: out.append((k, c, le(o, ct), cg, 0))
    return bi, out


def soVista(pasta, dest):
    """--vista: passa um MZ v5 pronto para o v6 sem refazer o mapa (guarda o chao e os acertos feitos depois dele)"""
    I = bytearray(open(os.path.join(pasta, 'MZ.IDX'), 'rb').read()); n = struct.unpack_from('<i', I)[0]; e = 32 + 64 * n; assert struct.unpack_from('<i', I, 28)[0] == MAGIC + 2
    nu, bx0, by0, nbx, nby, mx, sB, _ = struct.unpack_from('<8i', I, e); assert not sB and os.path.abspath(pasta) != os.path.abspath(dest); w = struct.unpack_from(f'<{3 * nu}I', I, e + 32); L = {}
    for u in range(nu):
        a, b, g = w[3 * u:3 * u + 3]; k = a >> 28 & 3; c = b >> 23 | (g >> 23) << 9
        if k == 3: bi, tb = c, 0
        else: ix, iy = struct.unpack_from('<2h', I, 32 + 64 * c); bi = (ix >> 2) - bx0 + ((iy >> 2) - by0) * nbx; r = struct.unpack_from('<3I', I, 64 + 64 * c + 16) ; tb = r[1] - r[2] if k == 1 else 0
        L.setdefault(bi, []).append(((a & 0x0FFFFFFF) << 4, k, b & 0x7FFFFF, g & 0x7FFFFF, c, tb))
    os.makedirs(dest, exist_ok=True); exe = apertaExe(); s = Saida(dest); un = []; colU = [0xFFFFFFFF] * n; G['pasta'] = pasta; antes = sum(x[2] for l in L.values() for x in l)
    with Pool(max(1, os.cpu_count() - 4), initializer=preparaVista, initargs=(pasta, exe, doDetalhe(pasta))) as pool:
        for bi, us in pool.imap(reparte, list(L.items()), chunksize=4):
            for k, c, b, cg, tb in us:
                s.grava(bytes(-s.pos % 16)); u = len(un)
                if c < 0: c = nbx * nby - 1 - c
                un.append(struct.pack('<3I', s.pos >> 4 | k << 28, len(b) | (c & 511) << 23, cg | (c >> 9) << 23)); s.grava(b)
                if k == 2: colU[c] = u
                elif k < 2:
                    struct.pack_into('<I', I, 64 + 64 * c + 16 * k, u)
                    if k == 1: struct.pack_into('<3I', I, 64 + 64 * c + 20, *tb)
    s.grava(bytes(-s.pos % 2048)); s.f.close(); shutil.rmtree(os.path.dirname(exe), ignore_errors=True) if exe else None
    struct.pack_into('<i', I, 28, MAGIC + 3); struct.pack_into('<i', I, e, len(un))
    open(os.path.join(dest, 'MZ.IDX'), 'wb').write(bytes(I[:e + 32]) + b''.join(un) + struct.pack(f'<{n}I', *colU)); print(f'MZ v6: {nu} -> {len(un)} pedacos, {antes >> 20} -> {s.pos >> 20} MB')
def preparaVista(pasta, exe, perto): G['perto'] = perto; G['pasta'] = pasta; G['exe'] = exe; G['I'] = open(os.path.join(pasta, 'MZ.IDX'), 'rb').read()


def main():
    if sys.argv[2:3] == ['--vista']: return soVista(sys.argv[1], sys.argv[3])
    pasta = sys.argv[1]; modo = sys.argv[2] if len(sys.argv) > 3 else ''; ruas = modo == '--ruas'; ruas1 = modo == '--ruas1'; dest = os.path.abspath(sys.argv[3]) if modo else pasta  # --ruas1: so a ordem das ruas, um trecho so (cada bairro junto como antes)
    assert not modo or os.path.abspath(pasta) != dest, 'a saida do experimento precisa ser outra pasta'
    os.makedirs(dest, exist_ok=True)
    for a in os.listdir(dest):
        if a.startswith('MZ') and (a.endswith('.DAT') or a.endswith('.IDX')): os.remove(os.path.join(dest, a))
    inicia(pasta); d = G['I']; n, nt, T, gx0, gy0, gnx, gny, _ = struct.unpack_from('<8i', d)
    P = [struct.unpack_from('<2h', d, 32 + 64 * i) for i in range(n)]
    bx0 = min(p[0] >> 2 for p in P); by0 = min(p[1] >> 2 for p in P); nbx = max(p[0] >> 2 for p in P) - bx0 + 1; nby = max(p[1] >> 2 for p in P) - by0 + 1
    exe = apertaExe(); print('  compressor:', 'compress.cs' if exe else 'simples')
    B = {}
    for i, (ix, iy) in enumerate(P): B.setdefault((ix >> 2) - bx0 + ((iy >> 2) - by0) * nbx, []).append(i)
    for v in B.values(): v.sort(key=lambda i: (P[i][1], P[i][0]))
    N = 1
    while N < max(nbx, nby): N *= 2
    ordem = ordemRuas(pasta, B, nbx, bx0, by0, N) if ruas or ruas1 else sorted(B, key=lambda b: hilbert(N, b % nbx, b // nbx))
    s = Saida(dest); un = []; segB = []; tmpB = open(os.path.join(dest, 'B.tmp'), 'wb') if ruas else None; posB = 0; uid = {}; colU = [0xFFFFFFFF] * n; mx = 0; cru = 0; caixas = {}
    with Pool(max(1, os.cpu_count() - 2), initializer=inicia, initargs=(pasta, exe, doDetalhe(pasta))) as pool:
        for q, (bi, us, cxs) in enumerate(pool.imap(bairro, [(b, B[b]) for b in ordem], chunksize=2)):
            caixas.update(cxs)
            for k, c, b, cg, raw, *gn in us:
                if c < 0: c = nbx * nby - 1 - c  # pacote da vista: quantidade de bairros + bairro * 4 + quadra
                if ruas and (k == 0 or k == 3 and c < nbx * nby):  # segundo trecho: texturas e detalhe, gravados depois de toda a vista e chao
                    pad = -posB % 16; tmpB.write(bytes(pad)); posB += pad; segB.append((posB, k, c, len(b), cg, raw, gn)); tmpB.write(b); posB += len(b); cru += raw; continue
                pad = -s.pos % 16
                if pad: s.grava(bytes(pad))
                assert s.pos < 1 << 32 and len(b) < 1 << 23 and cg < 1 << 23 and c < 1 << 18
                un.append(struct.pack('<3I', s.pos >> 4 | k << 28, len(b) | (c & 511) << 23, cg | (c >> 9) << 23))
                if k == 2: colU[c] = len(un) - 1; mx = max(mx, raw)
                elif k != 3: uid[c, k] = (len(un) - 1, raw, gn[0], gn[1]); mx = max(mx, raw - gn[0])
                s.grava(b); cru += raw
            if q % 100 == 0: print(f'  bairro {q}/{len(ordem)}  {s.pos / 1e9:.2f} GB', flush=True)
    sB = 0
    if ruas:  # junta o segundo trecho depois do primeiro, comecando num setor novo
        tmpB.close(); s.grava(bytes(-s.pos % 2048)); base = s.pos; sB = len(un)
        for rel, k, c, nb, cg, raw, gn in segB:
            un.append(struct.pack('<3I', (base + rel) >> 4 | k << 28, nb | (c & 511) << 23, cg | (c >> 9) << 23))
            if k != 3: uid[c, k] = (len(un) - 1, raw, gn[0], gn[1]); mx = max(mx, raw - gn[0])
        with open(os.path.join(dest, 'B.tmp'), 'rb') as f:
            while True:
                q = f.read(64 << 20)
                if not q: break
                s.grava(q)
        os.remove(os.path.join(dest, 'B.tmp'))
    s.grava(bytes(-s.pos % 2048)); s.f.close()
    if exe: shutil.rmtree(os.path.dirname(exe), ignore_errors=True)
    I = bytearray(d); struct.pack_into('<i', I, 28, MAGIC + 3 if exe else MAGIC)  # v4: malhas em tiras; v5: mais as paredes que tapam (4 x 16 bytes antes da tabela das celulas); v6: texturas da vista em pacotes de 2x2 chunks, sem a tabela de pacotes no fim
    for (c, k), (u, raw, geo, np_) in uid.items(): struct.pack_into('<3I', I, 64 + 64 * c + 16 * k, u, raw, geo); struct.pack_into('<I', I, 64 + 64 * c + 16 * k + 12, np_)  # numero de lotes | partes << 16
    for c, cx in caixas.items():  # caixa de recorte: cobre toda a geometria; o topo so cresce sem trocar a escala dos vertices
        y0 = struct.unpack_from('<f', I, 32 + 64 * c + 4)[0]; b = list(struct.unpack_from('<6f', I, 40 + 64 * c)); top = max(b[4], cx[4])
        if (top - y0 > 254) != (b[4] - y0 > 254): top = b[4]
        struct.pack_into('<6f', I, 40 + 64 * c, min(b[0], cx[0]), min(b[1], cx[1]), min(b[2], cx[2]), max(b[3], cx[3]), top, max(b[5], cx[5]))
    I += struct.pack('<8i', len(un), bx0, by0, nbx, nby, (mx + 15) & ~15, sB, 0) + b''.join(un) + struct.pack(f'<{n}I', *colU)
    open(os.path.join(dest, 'MZ.IDX'), 'wb').write(I)
    print(f'MZ: {len(un)} pedacos, {s.pos / 1e9:.2f} GB no disco de {cru / 1e9:.2f} GB crus; bairros {nbx}x{nby}; maior parte solta {mx // 1024} KB')


if __name__ == '__main__':
    main()

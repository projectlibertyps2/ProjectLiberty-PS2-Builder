"""Leitura dos arquivos do GTA IV de PC: IMG v3, RSC5, WDR/WDD/WFT, WTD, WPL. So leitura."""
import ctypes, functools, hashlib, struct, zlib
import numpy as np
SHA_CHAVE = bytes.fromhex('dea375ef1e6ef2223a1221c2c575c47bf17efa5e')
def chave(exe):
    e = open(exe, 'rb').read()
    for i in range(0, len(e) - 32, 4):
        if hashlib.sha1(e[i:i + 32]).digest() == SHA_CHAVE: return e[i:i + 32]
    raise SystemExit('chave dos arquivos nao encontrada no GTAIV.exe')
def aes(k, dados):
    """AES-256 ECB, 16 passadas, pelo bcrypt do Windows. Bytes que nao fecham um bloco ficam como estao."""
    b = ctypes.WinDLL('bcrypt'); n = len(dados) & ~15; buf = ctypes.create_string_buffer(dados[:n], n); alg, hk, r = ctypes.c_void_p(), ctypes.c_void_p(), ctypes.c_ulong()
    def ok(x):
        if x: raise OSError(hex(x & 0xffffffff))
    ok(b.BCryptOpenAlgorithmProvider(ctypes.byref(alg), 'AES', None, 0)); m = 'ChainingModeECB'
    ok(b.BCryptSetProperty(alg, 'ChainingMode', ctypes.c_wchar_p(m), 2 * len(m) + 2, 0)); ok(b.BCryptGenerateSymmetricKey(alg, ctypes.byref(hk), None, 0, k, 32, 0))
    for _ in range(16): ok(b.BCryptDecrypt(hk, buf, n, None, None, 0, buf, n, ctypes.byref(r), 0))
    b.BCryptDestroyKey(hk); b.BCryptCloseAlgorithmProvider(alg, 0)
    return buf.raw + dados[n:]
def jenkins(s):
    h = 0
    for c in s.lower().encode('latin1'):
        h = (h + c) & 0xffffffff; h = (h + (h << 10)) & 0xffffffff; h ^= h >> 6
    h = (h + (h << 3)) & 0xffffffff; h ^= h >> 11
    return (h + (h << 15)) & 0xffffffff
class Img:
    def __init__(s, caminho, k):
        s.caminho = caminho; s.itens = {}
        with open(caminho, 'rb') as f:
            c = f.read(20); cif = struct.unpack_from('<I', c)[0] != 0xA94E2A52
            if cif: c = aes(k, c[:16]) + c[16:]
            mag, ver, n, tam, _, _ = struct.unpack('<4I2H', c)
            if mag != 0xA94E2A52 or ver != 3: raise ValueError(f'IMG invalido {caminho}')
            t = f.read(tam); t = aes(k, t) if cif else t
        nomes = t[16 * n:].split(b'\0')
        for i in range(n):
            a, tipo, off, blocos, resto = struct.unpack_from('<3I2H', t, 16 * i)
            s.itens[nomes[i].decode('latin1').lower()] = (off * 2048, blocos * 2048 - (resto & 0x7ff), tipo)
    def ler(s, nome):
        off, tam, _ = s.itens[nome]
        with open(s.caminho, 'rb') as f: f.seek(off); return f.read(tam)
class Rsc:
    def __init__(s, d):
        m, s.tipo, f = struct.unpack_from('<3I', d)
        if m != 0x05435352: raise ValueError('nao e RSC5')
        b = zlib.decompressobj().decompress(d[12:]); n = (f & 0x7ff) << (((f >> 11) & 0xf) + 8); s.s, s.g = b[:n], b[n:]
    def u32(s, o): return struct.unpack_from('<I', s.s, o)[0]
    def u16(s, o): return struct.unpack_from('<H', s.s, o)[0]
    def p(s, o):
        v = s.u32(o)
        if v and v >> 28 != 5: raise ValueError(f'ponteiro {v:#x} em {o:#x}')
        return v & 0xfffffff
    def dado(s, o):
        v = s.u32(o); return (s.g if v >> 28 == 6 else s.s), v & 0xfffffff
    def lista(s, o): a = s.p(o); return [s.p(a + 4 * i) for i in range(s.u16(o + 4))] if a else []
    def txt(s, o): return s.s[o:s.s.index(b'\0', o)].decode('latin1')
TAM = {0: 2, 1: 4, 2: 6, 3: 8, 4: 4, 5: 8, 6: 12, 7: 16, 8: 4, 9: 4, 10: 4}
DIFUSA = (0x2B5170FD, 0xD52B11DF)  # sampler difuso; camada 0 dos shaders de terreno
@functools.lru_cache(256)
def _decl(mask, tipos):
    o, r = 0, {}
    for i in range(16):
        if mask >> i & 1: t = tipos >> 4 * i & 15; r[i] = (o, t); o += TAM[t]
    return r
def _campo(v, o, t):
    if t in (5, 6, 7): n = t - 3; return v[:, o:o + 4 * n].copy().view('<f4')
    if t in (1, 3): n = 2 if t == 1 else 4; return v[:, o:o + 2 * n].copy().view('<f2').astype('f4')
    if t in (8, 9): return v[:, o:o + 4].copy()
    raise ValueError(f'tipo de vertice {t}')
def nome_tex(n): return n.lower().replace('\\', '/').split('/')[-1].split(':')[-1].removesuffix('.dds')
def drawable(r, o=0, sg=None):
    """-> {dist:[4], lods:[[malha]], txd: offset|0}; malha = {pos, uv, cor|None, tri, tex, shader}"""
    sg = sg or r.p(o + 8); mats = []
    for m in (r.lista(sg + 8) if sg else []):
        par, n, tipos, hs = r.p(m + 0x14), r.u32(m + 0x1c), r.p(m + 0x24), r.p(m + 0x34); tex = None
        for i in range(n):
            if tex is None and r.s[tipos + i] == 0 and r.u32(hs + 4 * i) in DIFUSA:
                t = r.p(par + 4 * i)
                if t and r.p(t + 0x14): tex = nome_tex(r.txt(r.p(t + 0x14)))
        mats.append((tex, r.txt(r.p(m + 0x48)).removesuffix('.sps') if r.p(m + 0x48) else ''))
    lods = []
    for l in range(4):
        col = r.p(o + 0x40 + 4 * l); malhas = []
        for mo in (r.lista(col) if col else []):
            mapa = r.p(mo + 0x10)
            for gi, ge in enumerate(r.lista(mo + 4)):
                vb, ib = r.p(ge + 0xc), r.p(ge + 0x1c); nv, st, dec = r.u16(vb + 4), r.u32(vb + 0xc), r.p(vb + 0x10)
                d = _decl(r.u32(dec), struct.unpack_from('<Q', r.s, dec + 8)[0]); b, vo = r.dado(vb + 8); v = np.frombuffer(b, 'u1', nv * st, vo).reshape(nv, st)
                b, io = r.dado(ib + 8); tri = np.frombuffer(b, '<u2', r.u32(ib + 4) // 3 * 3, io).reshape(-1, 3).copy()
                tex, sh = mats[r.u16(mapa + 2 * gi)] if mats else (None, '')
                malhas.append(dict(pos=_campo(v, *d[0])[:, :3], uv=_campo(v, *d[6])[:, :2] if 6 in d else np.zeros((nv, 2), 'f4'), uv2=_campo(v, *d[7])[:, :2] if 7 in d else None, cor=_campo(v, *d[4]) if 4 in d else None, tri=tri, tex=tex, shader=sh))
        lods.append(malhas)
    return dict(dist=struct.unpack_from('<4f', r.s, o + 0x50), lods=lods, txd=r.p(sg + 4) if sg else 0)
def ossos(r, o):
    """Esqueleto de um drawable -> ([matriz 4x4 de cada osso no espaco do modelo, vetor linha], {etiqueta: indice})."""
    sk = r.p(o + 0xc); G = []
    if not sk: return [], {}
    n = r.u16(sk + 0x14); pais = struct.unpack_from(f'<{n}i', r.s, r.p(sk + 4)); L = np.frombuffer(r.s, '<f4', n * 16, r.p(sk + 0x10)).reshape(n, 4, 4)[:, :, :3]
    for b in range(n): l = np.eye(4); l[:, :3] = L[b]; G.append(l @ G[pais[b]] if 0 <= pais[b] < b else l)
    q = r.p(sk + 0x20); return G, dict(struct.unpack_from('<2H', r.s, q + 4 * i) for i in range(r.u16(sk + 0x24))) if q else {}
def fragmento(r):
    """WFT (objeto quebravel): junta a peca principal e os pedacos, cada um na posicao do seu osso."""
    m = r.p(0xB4); D = drawable(r, m); sg, tab = r.p(m + 8), r.p(0xD4); G, _ = ossos(r, m)
    if not G: return D
    for k in range(r.s[0x1f3]):
        c = r.p(tab + 4 * k)
        if not r.p(c + 0x90): continue
        b = r.u16(c + 0xe); g = G[b if b < len(G) else 0]
        for i, l in enumerate(drawable(r, r.p(c + 0x90), sg)['lods']):
            for x in l: x['pos'] = (x['pos'] @ g[:3, :3] + g[3, :3]).astype('f4'); D['lods'][i].append(x)
    return D
def wdd(r): return dict(zip(struct.unpack_from(f'<{r.u16(0x14)}I', r.s, r.p(0x10)), r.lista(0x18)))
def texturas(r, o=0):
    """-> {nome: (w, h, formato, niveis, bytes do mip 0 em diante)}"""
    R = {}
    for t in r.lista(o + 0x18):
        if r.u32(t + 0x48) >> 28 != 6: continue  # so o nome, sem imagem
        w, h = r.u16(t + 0x1c), r.u16(t + 0x1e); f = r.s[t + 0x20:t + 0x24]; b, off = r.dado(t + 0x48); R[nome_tex(r.txt(r.p(t + 0x14)))] = (w, h, f, r.s[t + 0x27], memoryview(b)[off:])
    return R
def decodifica(w, h, f, dados, alvo=256, niveis=99):
    a = _decodifica(w, h, f, dados, alvo, niveis)
    while max(a.shape[:2]) > alvo and min(a.shape[:2]) > 4:  # sem mips suficientes: media 2x2
        y, x = a.shape[0] // 2, a.shape[1] // 2; a = a[:2 * y, :2 * x].reshape(y, 2, x, 2, 4).mean((1, 3)).astype('u1')
    return a
def _decodifica(w, h, f, dados, alvo, niveis):
    """Pula mips ate o lado maior <= alvo. -> RGBA u8 (h, w, 4)"""
    d = f in (b'DXT1', b'DXT3', b'DXT5'); bl = 8 if f == b'DXT1' else 16; off = 0
    while max(w, h) > alvo and min(w, h) > 4 and niveis > 1:
        niveis -= 1; off += (w + 3) // 4 * ((h + 3) // 4) * bl if d else w * h * (4 if f[0] == 21 else 1); w //= 2; h //= 2
    if not d:
        if f[0] == 21: a = np.frombuffer(dados, 'u1', w * h * 4, off).reshape(h, w, 4); return a[..., [2, 1, 0, 3]].copy()
        if f[0] == 50: a = np.frombuffer(dados, 'u1', w * h, off).reshape(h, w, 1); return np.concatenate([a, a, a, np.full_like(a, 255)], 2)
        raise ValueError(f'formato {f}')
    bw, bh = (w + 3) // 4, (h + 3) // 4; B = np.frombuffer(dados, 'u1', bw * bh * bl, off).reshape(-1, bl); C = B[:, -8:]
    c = C[:, :4].copy().view('<u2').astype('i4'); rgb = np.stack([(c >> 11) * 255 // 31, (c >> 5 & 63) * 255 // 63, (c & 31) * 255 // 31], 2)
    p = np.zeros((len(B), 4, 4), 'i4'); p[..., 3] = 255; p[:, :2, :3] = rgb; a, b = rgb[:, 0], rgb[:, 1]; q = ((c[:, 0] > c[:, 1]) | (bl == 16))[:, None]
    p[:, 2, :3] = np.where(q, (2 * a + b) // 3, (a + b) // 2); p[:, 3, :3] = np.where(q, (a + 2 * b) // 3, 0); p[:, 3, 3] = np.where(q[:, 0], 255, 0)
    ix = C[:, 4:].copy().view('<u4') >> (2 * np.arange(16, dtype='u4')) & 3; px = np.take_along_axis(p, ix[..., None].astype('i8'), 1)
    if f == b'DXT3': v = B[:, :8].copy().view('<u8') >> (4 * np.arange(16, dtype='u8')) & 15; px[..., 3] = v * 17
    if f == b'DXT5':
        a0, a1 = B[:, 0].astype('i4'), B[:, 1].astype('i4'); k = np.arange(1, 7); A = np.zeros((len(B), 8), 'i4'); A[:, 0], A[:, 1] = a0, a1
        A[:, 2:] = (a0[:, None] * (7 - k) + a1[:, None] * k) // 7; k5 = np.arange(1, 5); alt = np.concatenate([(a0[:, None] * (5 - k5) + a1[:, None] * k5) // 5, np.zeros((len(B), 1), 'i4'), np.full((len(B), 1), 255)], 1)
        A[:, 2:] = np.where((a0 > a1)[:, None], A[:, 2:], alt); bits = np.concatenate([B[:, 2:8], np.zeros((len(B), 2), 'u1')], 1).copy().view('<u8')
        px[..., 3] = np.take_along_axis(A, (bits >> (3 * np.arange(16, dtype='u8')) & 7).astype('i8'), 1)
    return px.reshape(bh, bw, 4, 4, 4).transpose(0, 2, 1, 3, 4).reshape(bh * 4, bw * 4, 4)[:h, :w].astype('u1')
def wpl(d):
    """-> [(pos, quat, hash, flags, lod, dist)]; quat ja no sentido local -> mundo (x, y, z, w)"""
    v, n = struct.unpack_from('<2I', d)
    if v != 3: raise ValueError(f'WPL versao {v}')
    R = []
    for i in range(n):
        x = struct.unpack_from('<7f2I2if', d, 68 + 48 * i); R.append((x[:3], (-x[3], -x[4], -x[5], x[6]), x[7], x[8], x[9], x[11]))
    return R

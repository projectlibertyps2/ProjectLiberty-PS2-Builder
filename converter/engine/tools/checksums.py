"""Somas de conferencia dos dados lidos do disco (o OPL pode devolver dados velhos sem avisar do erro). Mesma conta de somaDe() em filesystem.c.
SOMA.DAT: u32 nu, nex, soma e tamanho do MZ.IDX; u32 por peca do EXTRA.DAT; u16 por pedaco do mapa. Uso: checksums.py <pasta run>"""
import array, os, struct, sys
from itertools import accumulate
M = 0xFFFFFFFF
try: import numpy as np
except ImportError: np = None
def soma(b):
    n = len(b) // 4
    if np is not None:
        c = np.cumsum(np.frombuffer(b, '<u4', n), dtype=np.uint32); c += np.uint32(0x9E3779B9); a = int(c[-1]) if n else 0x9E3779B9; s = int(np.add.reduce(c, dtype=np.uint32)) if n else 0
    else:
        w = array.array('I'); w.frombytes(b[:n * 4]); k = 0; a = 0x9E3779B9; s = 0
        for x in accumulate(w, initial=a): s += x; k = x
        s = (s - a) & M; a = k & M
    for x in b[n * 4:]: a = (a + x) & M; s = (s + a) & M
    return a ^ ((s << 7 | s >> 25) & M)
def arquivo(p):
    with open(p, 'rb') as f: return soma(f.read())
def faz(pasta):
    P = lambda a: os.path.join(pasta, a); b = open(P('MZ.IDX'), 'rb').read(); nch = struct.unpack_from('<I', b)[0]
    o = 32 + nch * 64; nu = struct.unpack_from('<I', b, o)[0]; un = struct.unpack_from(f'<{nu * 3}I', b, o + 32)
    x = open(P('EXTRA.IDX'), 'rb').read(); nex = struct.unpack_from('<I', x, 4)[0]; ex = [struct.unpack_from('<5I', x, 8 + 20 * i) for i in range(nex)]
    fs = [open(P(f'MZ{i}.DAT'), 'rb') for i in range(4) if os.path.exists(P(f'MZ{i}.DAT'))]; SETP = 976000 * 2048
    def le(p, n):
        r = b''
        while n: k = min(n, SETP - p % SETP); f = fs[p // SETP]; f.seek(p % SETP); q = f.read(k); assert len(q) == k; r += q; p += k; n -= k
        return r
    su = array.array('H', bytes(2 * nu))
    for u in sorted(range(nu), key=lambda u: un[u * 3] & 0x0FFFFFFF):
        s = soma(le((un[u * 3] & 0x0FFFFFFF) << 4, un[u * 3 + 1] & 0x7FFFFF)); su[u] = (s ^ s >> 16) & 0xFFFF
    with open(P('EXTRA.DAT'), 'rb') as f:
        se = []
        for e in ex: f.seek(e[1] * 2048); se.append(soma(f.read(e[2])))
    t = P('SOMA.DAT')
    if os.path.exists(t): os.remove(t)
    with open(t, 'wb') as f: f.write(struct.pack('<4I', nu, nex, soma(b), len(b)) + struct.pack(f'<{nex}I', *se) + su.tobytes())
    print(f'SOMA.DAT: {nu} pedacos do mapa, {nex} pecas')
def atualiza(pasta):
    t = os.path.join(pasta, 'SOMA.DAT'); de = [os.path.join(pasta, a) for a in os.listdir(pasta) if a in ('MZ.IDX', 'EXTRA.IDX', 'EXTRA.DAT') or a.startswith('MZ') and a.endswith('.DAT')]
    if not os.path.exists(t) or os.path.getmtime(t) < max(map(os.path.getmtime, de)): faz(pasta)
if __name__ == '__main__': faz(sys.argv[1])

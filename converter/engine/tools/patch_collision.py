"""r85: puts a new COLIS.DAT inside the streaming map without rebuilding it.
Usage: patch_collision.py <folder with MZ.IDX, MZ*.DAT, COLIS.* (old)> <folder with the new COLIS.*> <output folder>
Every other piece of the map is copied byte for byte; each old collision piece is checked against the old COLIS.DAT before it is replaced."""
import os, struct, sys, numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import disc_layout as Z
SETP = Z.SETP
class Reader:
    def __init__(s, p): s.p, s.f = p, {}
    def read(s, o, n):
        b = b''
        while n:
            k = o // SETP; f = s.f.get(k) or s.f.setdefault(k, open(os.path.join(s.p, f'MZ{k}.DAT'), 'rb')); f.seek(o % SETP); m = min(n, SETP - o % SETP); c = f.read(m); assert len(c) == m; b += c; o += m; n -= m
        return b
def main():
    run, new, out = sys.argv[1:4]; assert os.path.abspath(run) != os.path.abspath(out); os.makedirs(out, exist_ok=True)
    I = bytearray(open(os.path.join(run, 'MZ.IDX'), 'rb').read()); n = struct.unpack_from('<i', I)[0]; h = 32 + 64 * n; nu, _, _, _, _, biggest, second, _ = struct.unpack_from('<8i', I, h); U = np.frombuffer(bytes(I[h + 32:h + 32 + 12 * nu]), '<u4').reshape(-1, 3).copy()
    ci, cn = (np.fromfile(os.path.join(p, 'COLIS.IDX'), '<u4').reshape(-1, 2) for p in (run, new)); fo, fn = (open(os.path.join(p, 'COLIS.DAT'), 'rb') for p in (run, new)); assert len(ci) == len(cn) == n and not second
    for a in os.listdir(out):
        if a.startswith('MZ') and a[-4:] in ('.DAT', '.IDX'): os.remove(os.path.join(out, a))
    Z.G['exe'] = exe = Z.apertaExe(); r = Reader(run); s = Z.Saida(out); changed = same = 0; off = (U[:, 0] & 0x0FFFFFFF).astype('i8') << 4; assert (np.diff(off) > 0).all()
    for i in range(nu):
        k, ct, c = int(U[i, 0] >> 28 & 3), int(U[i, 1] & 0x7FFFFF), int(U[i, 1] >> 23 | (U[i, 2] >> 23) << 9); b = r.read(int(off[i]), ct)
        if k == 2:
            o, t = map(int, ci[c]); fo.seek(o); old = fo.read(t); raw = b if ct == t else Z.unlz4(b, t); assert bytes(raw) == old, f'chunk {c}: the map was made from another COLIS.DAT'
            o, t = map(int, cn[c]); fn.seek(o); d = fn.read(t); assert t <= biggest
            if d != old: b = Z.pack(d); assert bytes(b if len(b) == t else Z.unlz4(b, t)) == d; changed += 1; U[i, 1] = len(b) | (c & 511) << 23; U[i, 2] = len(b) | (c >> 9) << 23
            else: same += 1
        s.grava(bytes(-s.pos % 16)); U[i, 0] = s.pos >> 4 | k << 28; s.grava(b)
        if i % 10000 == 0: print(f'  {i}/{nu}', flush=True)
    s.grava(bytes(-s.pos % 2048)); s.f.close(); I[h + 32:h + 32 + 12 * nu] = U.astype('<u4').tobytes(); open(os.path.join(out, 'MZ.IDX'), 'wb').write(I); print(f'{changed} collision pieces replaced, {same} unchanged, {nu} pieces, {s.pos} bytes')
if __name__ == '__main__': main()

"""Makes the app icon and the header art from the two originals (icon.png, logo.png). Usage: python images.py <folder with the originals> <output folder>"""
import os, struct, sys, zlib, numpy as np
a, s = sys.argv[1:3]
def read(f):
    d = open(f, 'rb').read(); w, h = struct.unpack('>2I', d[16:24]); assert d[24:26] == b'\x08\x06' and d[28] == 0; o = 8; z = b''
    while o < len(d):
        n = struct.unpack('>I', d[o:o + 4])[0]; z += d[o + 8:o + 8 + n] if d[o + 4:o + 8] == b'IDAT' else b''; o += 12 + n
    r = np.frombuffer(zlib.decompress(z), 'u1').reshape(h, -1); out = np.zeros((h, w * 4), 'u1'); p = [0] * (w * 4)
    for y in range(h):
        t = r[y, 0]
        if t == 0: q = r[y, 1:].tolist()
        elif t == 2: q = ((r[y, 1:].astype(int) + p) & 255).tolist()
        else:
            q = r[y, 1:].tolist()
            for x in range(w * 4):
                l = q[x - 4] if x > 3 else 0; u = p[x]; c = p[x - 4] if x > 3 else 0
                if t == 1: e = l
                elif t == 3: e = (l + u) // 2
                else: k = l + u - c; i, j, m = abs(k - l), abs(k - u), abs(k - c); e = l if i <= j and i <= m else u if j <= m else c
                q[x] = (q[x] + e) & 255
        out[y] = q; p = q
    return out.reshape(h, w, 4)
def write(im):
    h, w = im.shape[:2]; c = lambda t, b: struct.pack('>I', len(b)) + t + b + struct.pack('>I', zlib.crc32(t + b))
    return b'\x89PNG\r\n\x1a\n' + c(b'IHDR', struct.pack('>2I5B', w, h, 8, 6, 0, 0, 0)) + c(b'IDAT', zlib.compress(np.concatenate([np.zeros((h, 1), 'u1'), im.reshape(h, -1)], 1).tobytes(), 9)) + c(b'IEND', b'')
def crop(im): y, x = np.where(im[..., 3] > 0); return im[y.min():y.max() + 1, x.min():x.max() + 1]
def scale(im, w, h):  # area average, on premultiplied colour
    f = im.astype(float); f[..., :3] *= f[..., 3:] / 255
    for ax, n in ((0, h), (1, w)):
        c = np.concatenate([np.zeros_like(f.take([0], ax)), np.cumsum(f, ax)], ax); e = np.linspace(0, f.shape[ax], n + 1); i = np.minimum(e.astype(int), f.shape[ax] - 1); t = (e - i).reshape([-1 if k == ax else 1 for k in range(3)])
        v = c.take(i, ax) * (1 - t) + c.take(i + 1, ax) * t; f = np.diff(v, axis=ax) / (f.shape[ax] / n)
    return f  # premultiplied
def over(top, w, h, x, y, back):  # back: premultiplied canvas
    r = back.copy(); q = r[y:y + top.shape[0], x:x + top.shape[1]]; q[:] = top + q * (1 - top[..., 3:] / 255); return r
def final(f): g = f.copy(); g[..., :3] /= np.maximum(g[..., 3:], 1) / 255; return g.round().clip(0, 255).astype('u1')
DARK = (18, 20, 24); ic, lo = crop(read(os.path.join(a, 'icon.png'))), crop(read(os.path.join(a, 'logo.png')))
def tile(n):  # white letters vanish on a white Explorer window: they sit on a dark rounded tile
    m = n * 4; y, x = np.mgrid[0:m, 0:m] + .5; r = m * .18; d = np.hypot(np.maximum(abs(x - m / 2) - m / 2 + r, 0), np.maximum(abs(y - m / 2) - m / 2 + r, 0)) <= r
    b = np.zeros((m, m, 4)); b[d] = (*DARK, 255); b = scale(b.astype('u1'), n, n); k = n * (.76 if n > 32 else .86) / max(ic.shape[:2]); w, h = max(1, round(ic.shape[1] * k)), max(1, round(ic.shape[0] * k)); return final(over(scale(ic, w, h), w, h, (n - w) // 2, (n - h) // 2, b))
E_, B_ = [], []
for n in (16, 20, 24, 32, 40, 48, 64, 256):
    t = tile(n)
    if n == 256: b = write(t)
    else: b = struct.pack('<3I2H6I', 40, n, n * 2, 1, 32, 0, 0, 0, 0, 0, 0) + t[::-1][..., [2, 1, 0, 3]].tobytes() + b'\0' * (((n + 31) // 32) * 4 * n)
    E_.append((n, len(b))); B_.append(b)
o = 6 + 16 * len(E_); d = struct.pack('<3H', 0, 1, len(E_))
for (n, z) in E_: d += struct.pack('<4B2H2I', n & 255, n & 255, 0, 0, 1, 32, z, o); o += z
open(os.path.join(s, 'app.ico'), 'wb').write(d + b''.join(B_))
w = 1000; h = round(lo.shape[0] * w / lo.shape[1]); L = scale(lo, w, h); open(os.path.join(s, 'header.png'), 'wb').write(write(final(L)))
b = np.zeros((h + 160, 1280, 4)); b[:] = (*DARK, 255); open(os.path.join(s, 'banner.png'), 'wb').write(write(final(over(L, w, h, 140, 80, b))))

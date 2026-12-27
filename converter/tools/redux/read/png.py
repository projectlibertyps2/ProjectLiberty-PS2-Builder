"""PNG minimo (RGBA/RGB 8 bits, sem filtro na escrita; a leitura so aceita o que este modulo escreve)."""
import struct, zlib
import numpy as np
def escreve(f, a):
    h, w, c = a.shape; b = np.concatenate([np.zeros((h, 1), 'u1'), a.reshape(h, -1)], 1).tobytes(); p = lambda t, d: struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d))
    open(f, 'wb').write(b'\x89PNG\r\n\x1a\n' + p(b'IHDR', struct.pack('>2I5B', w, h, 8, {3: 2, 4: 6}[c], 0, 0, 0)) + p(b'IDAT', zlib.compress(b, 6)) + p(b'IEND', b''))
def le(f):
    d = open(f, 'rb').read(); w, h, _, t = struct.unpack_from('>2I2B', d, 16); c = {2: 3, 6: 4}[t]; o, z = 8, b''
    while o < len(d):
        n = struct.unpack_from('>I', d, o)[0]
        if d[o + 4:o + 8] == b'IDAT': z += d[o + 8:o + 8 + n]
        o += n + 12
    return np.frombuffer(zlib.decompress(z), 'u1').reshape(h, w * c + 1)[:, 1:].reshape(h, w, c).copy()

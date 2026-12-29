"""Cobertura de Algonquin (sala 10): fecha as duas folhas da porta da sacada, que vinham abertas para fora, e tira o vao do mapa de piso.
Uso: balcony.py <pasta com INT10.DAT e NAV10.DAT> <saida>. Nada e apagado: as folhas giram 90 graus nas dobradicas. Pode rodar de novo."""
import os, struct, sys, numpy as np
ent, sai = sys.argv[1:3]; d = bytearray(open(os.path.join(ent, 'INT10.DAT'), 'rb').read()); c = struct.unpack_from('<8I', d); p = 32
for _ in range(c[7]): w, h = struct.unpack_from('<2H', d, p + 2); t = 80 + w * h // 2; p += t + -t % 16
_, np_, nl, y0 = struct.unpack_from('<3If', d, p); m = p + 32; L = m + 16 * np_; n = 0
ESC = np.array([512., 128., 512.]); Z = -1.54  # plano do batente
for l in range(nl):
    o, nv = struct.unpack_from('<2I', d, L + 32 * l + 24); v = np.frombuffer(d, '<i2', nv * 4, m + o).reshape(-1, 4).copy(); P = v[:, :3] / ESC + [0, y0, 0]; mexeu = False
    for i in range(0, nv - 2, 3):
        t = P[i:i + 3]
        if t[:, 1].min() < .05 or t[:, 1].max() > 2.62 or t[:, 2].max() > Z + .02 or t[:, 2].min() < -2.75: continue
        for x0, a, b, s in ((9.87, 9.85, 9.97, 1), (12.23, 12.13, 12.25, -1)):
            if t[:, 0].min() > a and t[:, 0].max() < b: t[:] = np.column_stack([x0 + s * (Z - t[:, 2]), t[:, 1], Z + s * (t[:, 0] - x0)]); mexeu = True; n += 1; break
    if mexeu:
        q = np.round((P - [0, y0, 0]) * ESC); v[:, :3] = q.astype('<i2'); d[m + o:m + o + nv * 8] = v.tobytes(); a, b = q.min(0), q.max(0); struct.pack_into('<6f', d, L + 32 * l, *((a + b) / 2), *((b - a) / 2 + 1))
open(os.path.join(sai, 'INT10.DAT.n'), 'wb').write(d); os.replace(os.path.join(sai, 'INT10.DAT.n'), os.path.join(sai, 'INT10.DAT'))
N = bytearray(open(os.path.join(ent, 'NAV10.DAT'), 'rb').read()); x0, yy, cel, w, h = struct.unpack_from('<3f2i', N); po = struct.unpack_from('<i', N, 40)[0]; o = 44 + 24 * po; o += 4 + 12 * struct.unpack_from('<i', N, o)[0]; k = 0
for j in range(h):
    for i in range(w):
        if yy + j * cel > 1.2 and 9.6 < x0 + i * cel < 12.5 and struct.unpack_from('<h', N, o + 2 * (j * w + i))[0] > -32767: struct.pack_into('<h', N, o + 2 * (j * w + i), -32767); k += 1
open(os.path.join(sai, 'NAV10.DAT.n'), 'wb').write(N); os.replace(os.path.join(sai, 'NAV10.DAT.n'), os.path.join(sai, 'NAV10.DAT')); print('sacada fechada:', n, 'triangulos girados;', k, 'celulas de piso')

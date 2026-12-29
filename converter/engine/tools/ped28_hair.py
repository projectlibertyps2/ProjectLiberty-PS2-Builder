"""PED28.DAT: o cabelo chegou com a coordenada horizontal da textura presa na borda (0 ou 1), que e transparente: parecia um chapeu cortado. Refaz a coordenada pela volta da cabeca.
Uso: ped28_hair.py <PED28.DAT> <saida>. Nenhum vertice ou triangulo sai."""
import struct, sys, numpy as np
d = bytearray(open(sys.argv[1], 'rb').read()); nb, nv, nt, nx = struct.unpack_from('<4I', d); ov = 16 + nb * 104; ot = ov + nv * 28
V = np.frombuffer(d, np.dtype([('p', '<f4', 3), ('u', '<f4', 2), ('b', 'u1', 4), ('w', 'u1', 4)]), nv, ov).copy(); T = np.frombuffer(d, '<u2', nt * 4, ot).reshape(-1, 4)
c = np.unique(T[T[:, 3] == 1][:, :3]); U = V['u'][c]; ruim = (U[:, 0] < .02) | (U[:, 0] > .98); print('pontos do cabelo', len(c), 'presos na borda', ruim.sum())
v = c[ruim]; P = V['p'][v]; m = P.mean(0); a = np.abs(np.arctan2(P[:, 0] - m[0], P[:, 1] - m[1])) / np.pi  # 0 na testa, 1 na nuca; os dois lados iguais, sem emenda
z0, z1 = P[:, 2].min(), P[:, 2].max(); V['u'][v] = np.column_stack([.36 + .5 * a, .12 + .55 * (z1 - P[:, 2]) / (z1 - z0)]); d[ov:ov + nv * 28] = V.tobytes(); open(sys.argv[2], 'wb').write(d)

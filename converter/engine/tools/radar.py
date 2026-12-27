"""Mapa do menu de pause, a partir do CALCADA.DAT -> MAPA.DAT. Uso: radar.py <saida>
MAPA.DAT: 4 texturas TexD de 128x128 (2x2), cobrindo a cidade inteira."""
import os, struct, sys, numpy as np
saida = sys.argv[1]; d = open(os.path.join(saida, 'CALCADA.DAT'), 'rb').read()
x0, z0, cel = struct.unpack_from('<3f', d); bx, bz = struct.unpack_from('<2I', d, 12)
idx = np.frombuffer(d, '<u4', bx * bz, 32); N = 8; R = np.zeros((bz * N, bx * N, 2), 'f4')
for b, off in enumerate(idx):
    if not off: continue
    q = np.frombuffer(d, 'u1', 4096, off); c = ((q[:, None] >> np.arange(4) * 2) & 3).reshape(N, 128 // N, N, 128 // N)
    k, i = divmod(b, bx); R[k * N:k * N + N, i * N:i * N + N, 0] = (c == 3).mean((1, 3)); R[k * N:k * N + N, i * N:i * N + N, 1] = ((c == 1) | (c == 2)).mean((1, 3))
L = max(bx, bz) * N; Q = np.zeros((L, L, 2), 'f4'); Q[(L - bz * N) // 2:(L - bz * N) // 2 + bz * N, :bx * N] = R
ix = (np.arange(256) * L / 256).astype(int); passo = L // 256
P = np.stack([Q[a:a + passo + 1][:, b:b + passo + 1].mean((0, 1)) for a in ix for b in ix]).reshape(256, 256, 2)
v = np.where(P[..., 0] > .12, 3, np.where(P[..., 1] > .08, 1, 0)).astype('u1')
pal = np.zeros((16, 4), 'u1'); pal[:4] = [[38, 46, 58, 128], [150, 156, 164, 128], [190, 190, 180, 128], [226, 210, 150, 128]]
out = b''
for t in range(4):
    s = v[t // 2 * 128:t // 2 * 128 + 128, t % 2 * 128:t % 2 * 128 + 128]
    out += struct.pack('<4H8x', 0, 128, 128, 0) + pal.tobytes() + (s[:, ::2] | s[:, 1::2] << 4).tobytes()
open(os.path.join(saida, 'MAPA.DAT'), 'wb').write(out); print(f'MAPA.DAT {len(out) // 1024} KB, {L * 512 / N / 8:.0f} unidades, origem {x0:.0f} {z0 - (L - bz * N) / 2 * 128 * cel / N:.0f}, lado {L * 128 * cel / N:.0f} m')

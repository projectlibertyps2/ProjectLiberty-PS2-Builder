"""Mapa de alturas da cidade inteira (para a luz do sol no jogo: sombra dos predios) -> ALTURA.DAT. Uso: heights.py <pasta com MUNDO.IDX e MUNDO*.DAT> <saida> [cel em m]
Le a malha de longe de cada chunk (ou o detalhe, se nao houver); nada e alterado nos arquivos do mapa. Cada triangulo e amostrado por dentro
(telhados grandes tem vertices so nos cantos) e cada celula guarda a maior altura que cai nela.
ALTURA.DAT: f32 x0, z0 (canto, metros do jogo), f32 cel, u32 largura (x), altura (z), f32 base, f32 passo; u32 0; depois u8 por celula,
altura = base + valor * passo (0 = vazio ou abaixo da base), linha a linha em z."""
import os, struct, sys, numpy as np
pasta, saida = sys.argv[1:3]; CEL = float(sys.argv[3]) if len(sys.argv) > 3 else 8.0
I = open(os.path.join(pasta, 'MUNDO.IDX'), 'rb').read(); nch, _, T = struct.unpack_from('<3I', I)
F = [open(os.path.join(pasta, f'MUNDO{k}.DAT'), 'rb') for k in range(4) if os.path.exists(os.path.join(pasta, f'MUNDO{k}.DAT'))]
ix_ = [struct.unpack_from('<2h', I, 32 + 64 * c) for c in range(nch)]
X0 = min(a for a, _ in ix_) * T; X1 = (max(a for a, _ in ix_) + 1) * T; Z0 = -(max(b for _, b in ix_) + 1) * T; Z1 = -min(b for _, b in ix_) * T + T
W = int(np.ceil((X1 - X0) / CEL)); H = int(np.ceil((Z1 - Z0) / CEL)); BASE, PASSO = -20.0, 2.0
SUB = 4; CF = CEL / SUB; WF, HF = W * SUB, H * SUB  # mede a 2 m; a celula de 8 m fica com a mediana: poste, placa e semaforo nao fazem sombra de predio
A = np.full(WF * HF, -1e9, 'f4')
def tris(c):
    ix, iy, y0 = struct.unpack_from('<2hf', I, 32 + 64 * c); b4 = struct.unpack_from('<f', I, 40 + 64 * c + 16)[0]
    for k in (1, 0):
        s, t, g, nl, np_ = struct.unpack_from('<3I2H', I, 64 + 64 * c + 16 * k)
        if nl: break
    else: return None
    f = F[s // 976000]; f.seek(s % 976000 * 2048); d = f.read(g)
    sy = 64 if b4 - y0 > 254 else 128; P_ = []
    for p in range(np_):
        tex, fl, ini, nlo, uv = struct.unpack_from('<2H2If', d, 16 * p)
        if fl & 6: continue  # luzes de janela
        for l in range(ini, ini + nlo):
            off, nv = struct.unpack_from('<2I', d, 16 * np_ + 32 * l + 24); nv -= nv % 3
            if nv <= 0: continue
            q = np.frombuffer(d, '<i2', nv * 4, off).reshape(-1, 4)[:, :3].astype('f4')
            P_.append(np.column_stack([ix * T + q[:, 0] / 512, y0 + q[:, 1] / sy, -iy * T + q[:, 2] / 512]))
    return np.concatenate(P_).reshape(-1, 3, 3) if P_ else None
rng = np.random.default_rng(1)
for c in range(nch):
    Tr = tris(c)
    if Tr is None: continue
    a, b, e = Tr[:, 0], Tr[:, 1], Tr[:, 2]
    area = .5 * np.abs((b[:, 0] - a[:, 0]) * (e[:, 2] - a[:, 2]) - (e[:, 0] - a[:, 0]) * (b[:, 2] - a[:, 2]))
    n = np.clip(np.ceil(area / (CF * CF / 3)), 1, 3000).astype(int)  # ~3 amostras por celula fina
    rep = np.repeat(np.arange(len(Tr)), n); u = rng.random(len(rep)); v = rng.random(len(rep)); fo = u + v > 1; u[fo] = 1 - u[fo]; v[fo] = 1 - v[fo]
    pts = a[rep] + (b[rep] - a[rep]) * u[:, None] + (e[rep] - a[rep]) * v[:, None]; pts = np.concatenate([pts, Tr.reshape(-1, 3)])
    gx = ((pts[:, 0] - X0) / CF).astype(int); gz = ((pts[:, 2] - Z0) / CF).astype(int); ok = (gx >= 0) & (gx < WF) & (gz >= 0) & (gz < HF)
    np.maximum.at(A, gz[ok] * WF + gx[ok], pts[ok, 1])
    if c % 2000 == 0: print(c, '/', nch, flush=True)
A = np.median(A.reshape(H, SUB, W, SUB).transpose(0, 2, 1, 3).reshape(H, W, SUB * SUB), axis=2).ravel()
U = np.where(A < BASE, 0, np.clip(np.round((A - BASE) / PASSO), 1, 255)).astype('u1')
open(os.path.join(saida, 'ALTURA.DAT'), 'wb').write(struct.pack('<3f2I2fI', X0, Z0, CEL, W, H, BASE, PASSO, 0) + U.tobytes())
print('ALTURA.DAT', W, 'x', H, 'celulas de', CEL, 'm;', (U > 0).mean().round(3), 'cheias; maior', A.max())

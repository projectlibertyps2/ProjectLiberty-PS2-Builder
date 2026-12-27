"""Icone 3D do jogo salvo (navegador do PS2), feito de um modelo da copia do jogador -> ICONE.DAT e ICONSYS.DAT.
Uso: save_icon.py <pasta do GTA IV> <saida> [modelo de weapons.img, padrao w_glock]
ICONE.DAT: u32 tamanho, 12 bytes zerados e o arquivo .ico (formato do navegador: 1 forma, vertices s16 /4096, textura 128x128 RGB5A1).
ICONSYS.DAT: o icon.sys de 964 bytes (titulo em Shift-JIS, fundo, luzes e o nome do .ico)."""
import os, struct, sys, numpy as np
sys.path.append(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'tools', 'redux', 'read'))
import rage
g, saida = sys.argv[1], sys.argv[2]; nome = sys.argv[3] if len(sys.argv) > 3 else 'w_glock'
K = rage.chave(os.path.join(g, 'GTAIV.exe')); im = rage.Img(os.path.join(g, 'pc', 'models', 'cdimages', 'weapons.img'), K)
TEX = {}
for x in im.itens:
    if x.endswith('.wtd'):
        try: TEX.update(rage.texturas(rage.Rsc(im.ler(x))))
        except Exception: pass
TETO = 400  # triangulos: o navegador do PS2 (medido na BIOS v1.60) abre 1500 vertices e da "Corrupted data" com 1998; a pistola inteira tinha 2334. 400 x 3 = 1200, com folga
def reduz(P, U, T, alvo):
    """colapso de arestas por erro quadratico, com os vertices soldados por posicao; cada canto fica com a uv original mais perto da sua"""
    W, ix = np.unique(np.round(P, 5), axis=0, return_inverse=True); ix = ix.reshape(-1); F = ix[T]; UV = U[T].copy(); ok = (F[:, 0] != F[:, 1]) & (F[:, 1] != F[:, 2]) & (F[:, 0] != F[:, 2]); F, UV = F[ok], UV[ok]; uvs = {}
    for f, u in zip(F, UV):
        for v, c in zip(f, u): uvs.setdefault(int(v), []).append(c)
    while len(F) > alvo:
        n = np.cross(W[F[:, 1]] - W[F[:, 0]], W[F[:, 2]] - W[F[:, 0]]); a = np.linalg.norm(n, axis=1) + 1e-12; n /= a[:, None]; pl = np.column_stack([n, -(n * W[F[:, 0]]).sum(1)]); K_ = pl[:, :, None] * pl[:, None, :] * a[:, None, None]
        Q = np.zeros((len(W), 4, 4)); [np.add.at(Q, F[:, k], K_) for k in range(3)]
        E = np.concatenate([F[:, [0, 1]], F[:, [1, 2]], F[:, [2, 0]]]); E = np.unique(np.concatenate([E, E[:, ::-1]]), axis=0); h = np.column_stack([W, np.ones(len(W))]); q = Q[E[:, 0]] + Q[E[:, 1]]; d = h[E[:, 1]]
        custo = np.einsum('ij,ijk,ik->i', d, q, d) + 1e-4 * a.mean() * ((W[E[:, 0]] - W[E[:, 1]]) ** 2).sum(1)
        for e in np.argsort(custo):
            v, w = E[e]; t = (F == v).any(1); fica = t & ~(F == w).any(1); G = F[fica].copy(); G[G == v] = w; n2 = np.cross(W[G[:, 1]] - W[G[:, 0]], W[G[:, 2]] - W[G[:, 0]])
            if len(G) and ((n2 * n[fica]).sum(1) < .2 * np.linalg.norm(n2, axis=1)).any(): continue  # viraria do avesso
            break
        for i in np.where(fica)[0]:
            for k in range(3):
                if F[i, k] == v: c = np.array(uvs[int(w)]); UV[i, k] = c[((c - UV[i, k]) ** 2).sum(1).argmin()]
        F[F == v] = w; ok = (F[:, 0] != F[:, 1]) & (F[:, 1] != F[:, 2]) & (F[:, 0] != F[:, 2]); F, UV = F[ok], UV[ok]
    return W[F], UV
D = rage.drawable(rage.Rsc(im.ler(nome + '.wdr')), 0)
ms = [m for m in D['lods'][0] if m['tex'] != 'icon' and len(m['tri'])]
# uma textura so (128x128): cada malha ganha uma faixa da textura, na ordem
faixa = 128 // len(ms); T = np.zeros((128, 128, 3), 'u1'); P, N, UV = [], [], []
for i, m in enumerate(ms):
    t = TEX.get(m['tex']); a = rage.decodifica(*t[:3], t[4], alvo=128)[:, :, :3] if t else np.full((8, 8, 3), 90, 'u1')
    ys = (np.arange(faixa) * a.shape[0] // faixa); xs = (np.arange(128) * a.shape[1] // 128); T[i * faixa:(i + 1) * faixa] = a[ys][:, xs]
    p, uv = reduz(m['pos'].astype(float), m['uv'].astype(float), m['tri'], max(8, TETO * len(m['tri']) // sum(len(q_['tri']) for q_ in ms))); p, uv = p.reshape(-1, 3), uv.reshape(-1, 2) % 1.0
    uv[:, 1] = (i * faixa + uv[:, 1] * (faixa - 1)) / 128
    tr = p.reshape(-1, 3, 3); n = np.cross(tr[:, 1] - tr[:, 0], tr[:, 2] - tr[:, 0]); n /= np.linalg.norm(n, axis=1)[:, None] + 1e-9
    P.append(p); N.append(np.repeat(n, 3, axis=0)); UV.append(uv)
P, N, UV = np.concatenate(P), np.concatenate(N), np.concatenate(UV)
# o navegador: y para baixo, o pe do icone em y = 0; o modelo (cano em x, z para cima) fica de lado, com ~3 unidades de largura
lo, hi = P.min(0), P.max(0); s = 3.0 / max(hi[0] - lo[0], hi[2] - lo[2]); c = (lo + hi) / 2
V = np.column_stack([(P[:, 0] - c[0]) * s, -(P[:, 2] - lo[2]) * s, (P[:, 1] - c[1]) * s]); NN = np.column_stack([N[:, 0], -N[:, 2], N[:, 1]])
q = lambda v: np.clip(np.round(v * 4096), -32768, 32767).astype('<i2')
ico = struct.pack('<5I', 0x010000, 1, 0x07, 0x3F800000, len(V))
vq, nq, uq = q(V), q(NN), q(np.column_stack([UV[:, 0], UV[:, 1]]))
for i in range(len(V)): ico += struct.pack('<4h4h2h4B', *vq[i], 0, *nq[i], 0, *uq[i], 128, 128, 128, 128)
ico += struct.pack('<IIfII', 1, 1, 1.0, 0, 1) + struct.pack('<2I2f', 0, 1, 1.0, 1.0)  # 1 chave = 16 bytes; antes iam 8 a mais, a textura saia do lugar e o navegador do PS2 dava o arquivo como corrompido
r, gg, b = (T[..., k].astype(int) >> 3 for k in range(3)); ico += (r | gg << 5 | b << 10 | 0x8000).astype('<u2').tobytes()
open(os.path.join(saida, 'ICONE.DAT'), 'wb').write(struct.pack('<I12x', len(ico)) + ico)
assert len(V) <= 1500, 'icone pesado demais para o navegador do PS2'
# icon.sys
sj = lambda t: ''.join(chr(ord(ch) + 0xFEE0) if '!' <= ch <= '~' else '\u3000' for ch in t).encode('shift_jis')
l1, l2 = sj('Liberty City'), sj('Niko Bellic')
sy = bytearray(964); sy[0:4] = b'PS2D'; struct.pack_into('<H', sy, 6, len(l1)); struct.pack_into('<I', sy, 12, 0)
for k, cor in enumerate(((20, 28, 60), (20, 28, 60), (70, 50, 20), (70, 50, 20))): struct.pack_into('<4I', sy, 16 + 16 * k, *cor, 0)
struct.pack_into('<12f', sy, 80, .5, .5, .5, 0, 0, -.4, -.1, 0, -.5, -.5, .5, 0)
struct.pack_into('<12f', sy, 128, .48, .46, .40, 0, .30, .30, .34, 0, .25, .22, .20, 0)
struct.pack_into('<4f', sy, 176, .45, .45, .45, 0)
t_ = l1 + l2; sy[192:192 + len(t_)] = t_
for o in (260, 324, 388): sy[o:o + 9] = b'ICONE.ICO'
open(os.path.join(saida, 'ICONSYS.DAT'), 'wb').write(bytes(sy))
print('icone', nome, len(V), 'vertices', len(ico), 'bytes')

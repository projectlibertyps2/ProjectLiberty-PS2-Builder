"""Telas de loading da copia do jogador -> LOAD.DAT. Uso: loading.py <pasta do GTA IV> <saida>
LOAD.DAT: u32 imagens, 12 bytes livres; por imagem, paleta de 256 RGBA (ordem CSM1 do GS) e 512x512 indices de 8 bits."""
import os, struct, sys, numpy as np
sys.path.append(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'tools', 'redux', 'read'))
import rage
g, saida = sys.argv[1], sys.argv[2]
T = rage.texturas(rage.Rsc(open(os.path.join(g, 'pc', 'textures', 'loadingscreens.wtd'), 'rb').read()))
def le(n):
    t = T[n]; return rage.decodifica(*t[:3], t[4], 512, t[3])
def paleta(px):
    am = px[::7].astype(int); caixas = [am]
    while len(caixas) < 256:
        i = max(range(len(caixas)), key=lambda j: np.ptp(caixas[j], 0).max() * len(caixas[j]) ** .5); c = caixas.pop(i)
        if len(c) < 2: caixas.append(c); break
        e = np.ptp(c, 0).argmax(); c = c[c[:, e].argsort()]; caixas += [c[:len(c) // 2], c[len(c) // 2:]]
    P = np.array([c.mean(0) for c in caixas]); P = np.pad(P, ((0, 256 - len(P)), (0, 0)))
    ix = np.concatenate([((b[:, None].astype('f4') - P[None].astype('f4')) ** 2).sum(2).argmin(1) for b in np.array_split(px, 128)])
    return P.round().astype('u1'), ix.astype('u1')
nomes = sorted(n[:-2] for n in T if n.endswith('_1') and n[:-2] + '_2' in T)
out = struct.pack('<I12x', len(nomes))
for n in nomes:
    c = le(n + '_1')[..., :3].astype('f4'); f = le(n + '_2'); h, w = f.shape[:2]; x = 512 - w
    a = f[..., 3:] / 255.; c[:h, x:x + w] = c[:h, x:x + w] * (1 - a) + f[..., :3] * a
    P, ix = paleta(c.round().astype('u1').reshape(-1, 3))
    ordem = np.arange(256); ordem = (ordem & ~0x18) | (ordem & 8) << 1 | (ordem & 16) >> 1
    out += np.column_stack([P[ordem], np.full(256, 128, 'u1')]).astype('u1').tobytes() + ix.tobytes()
open(os.path.join(saida, 'LOAD.DAT'), 'wb').write(out); print(f'LOAD.DAT {len(out) // 1024} KB, {len(nomes)} telas')

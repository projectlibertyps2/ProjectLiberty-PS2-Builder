"""Explosao, fogo e fumaca da copia do jogador (gta_core.wpfl) -> FOGO.DAT. Uso: fire.py <pasta do GTA IV> <saida>
FOGO.DAT: quatro texturas TexD de 128 x 128, com 4 quadros de 64 x 64 cada: explosao 0-3, explosao 4-7, chama, fumaca."""
import os, struct, sys, numpy as np
RX = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'tools', 'redux'); sys.path += [os.path.join(RX, 'read'), os.path.join(RX, 'reduce')]
import rage, texture as X
g, saida = sys.argv[1:3]; r = rage.Rsc(open(os.path.join(g, 'pc', 'data', 'effects', 'gta_core.wpfl'), 'rb').read()); T = {}
for o in range(0, len(r.s) - 0x50, 4):
    if r.s[o + 0x20:o + 0x23] != b'DXT' or r.u32(o + 0x48) >> 28 != 6: continue
    try: b, off = r.dado(o + 0x48); n = rage.nome_tex(r.txt(r.p(o + 0x14)))
    except Exception: continue
    T[n] = (r.u16(o + 0x1c), r.u16(o + 0x1e), r.s[o + 0x20:o + 0x24], r.s[o + 0x27], memoryview(b)[off:])
def folha(nome, col, lin, quais):
    w, h, f, niv, d = T[nome]; a = rage.decodifica(w, h, f, d, 512, niv).astype(float); out = np.zeros((128, 128, 4))
    for k, q in enumerate(quais):
        y0, x0 = q // col * a.shape[0] / lin, q % col * a.shape[1] / col; i = (y0 + (np.arange(64) + .5) / 64 * a.shape[0] / lin).astype(int); j = (x0 + (np.arange(64) + .5) / 64 * a.shape[1] / col).astype(int); out[k // 2 * 64:k // 2 * 64 + 64, k % 2 * 64:k % 2 * 64 + 64] = a[i][:, j]
    return out
out = b''
for a, soma in ((folha('explosion_a_anim', 6, 6, (1, 5, 8, 10)), 1), (folha('explosion_a_anim', 6, 6, (12, 13, 14, 15)), 1), (folha('flames_anim', 7, 7, (3, 15, 27, 40)), 1), (folha('smoke_bulge', 2, 2, (0, 1, 2, 3)), 0)):
    if soma: # somada a tela: preto nao aparece
        c = np.concatenate([a[..., :3] * a[..., 3:] / 255, np.full((128, 128, 1), 255)], 2).round().astype('u1'); at, _ = X.paleta(c, 16); cores, ix = np.unique(at.reshape(-1, 4), axis=0, return_inverse=True); pal = np.zeros((16, 4), 'u1'); pal[:len(cores)] = cores; pal[:, 3] = 128
        fundo = int(np.argmin(pal[:len(cores), :3].astype(int).sum(1))); pal[fundo, :3] = 0
    else: ix = (a[..., 3] / 255 * 15).round().astype('u1'); cz = [int(a[..., :3][ix == k].mean()) if (ix == k).any() else 90 for k in range(16)]; pal = np.array([[v, v, v, k * 128 // 15] for k, v in enumerate(cz)], 'u1')
    ix = ix.reshape(128, 128).astype('u1'); t_ = struct.pack('<4H8x', 0, 128, 128, 0) + pal.tobytes() + (ix[:, ::2] | ix[:, 1::2] << 4).tobytes(); out += t_ + b'\0' * (-len(t_) % 16)
open(os.path.join(saida, 'FOGO.DAT'), 'wb').write(out); print('FOGO.DAT', len(out) // 1024, 'KB')

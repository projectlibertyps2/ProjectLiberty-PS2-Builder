"""Vidro trincado e estilhacos da copia do jogador -> GLASS.DAT. Uso: glass.py <pasta do GTA IV> <saida>
GLASS.DAT: sete texturas TexD em 4 bits. 0: a trinca do jogo (glass_shotgun, fxprojtex.wtd), 128 x 128.
1: folha de 64 x 64 com 4 quadros de 32: estouro (glass_shards_3d), dois recortes de cacos (windscreen_chunk_sheet) e poeira (glass_dots_sheet), todos de gta_core.wpfl.
2 e 3: a tela rachada das TVs e monitores de tubo (bm_crackedscreen) e a das telas planas (bm_crackedscreen_lcd)."""
import os, struct, sys, numpy as np
RX = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'tools', 'redux'); sys.path.append(os.path.join(RX, 'read'))
import rage
g, saida = sys.argv[1:3]; r = rage.Rsc(open(os.path.join(g, 'pc', 'data', 'effects', 'gta_core.wpfl'), 'rb').read()); T = {}
for o in range(0, len(r.s) - 0x50, 4):
    if r.s[o + 0x20:o + 0x23] != b'DXT' or r.u32(o + 0x48) >> 28 != 6: continue
    try: b, off = r.dado(o + 0x48); n = rage.nome_tex(r.txt(r.p(o + 0x14)))
    except Exception: continue
    T[n] = (r.u16(o + 0x1c), r.u16(o + 0x1e), r.s[o + 0x20:o + 0x24], r.s[o + 0x27], memoryview(b)[off:])
def le(v): return rage.decodifica(v[0], v[1], v[2], v[4], 512, v[3]).astype(float)
def reduz(a, n):
    while a.shape[0] > n: a = (a[::2, ::2] + a[1::2, ::2] + a[::2, 1::2] + a[1::2, 1::2]) / 4
    return a.repeat(n // a.shape[0], 0).repeat(n // a.shape[0], 1)
def grava(a, forca):
    n = len(a); ix = (np.clip(a[..., 3] * forca, 0, 255) / 255 * 15).round().astype('u1'); pal = np.zeros((16, 4), 'u1')
    for k in range(16): c = a[..., :3][ix == k]; pal[k] = *(c.mean(0) if len(c) else (225, 232, 230)), k * 128 // 15
    b = struct.pack('<4H8x', 0, n, n, 0) + pal.tobytes() + (ix[:, ::2] | ix[:, 1::2] << 4).tobytes(); return b + b'\0' * (-len(b) % 16)
f = rage.texturas(rage.Rsc(open(os.path.join(g, 'pc', 'textures', 'fxprojtex.wtd'), 'rb').read()))['glass_shotgun']; a = le((*f[:3], f[3], f[4])); m = len(a) // 2
trinca = reduz(a[:m, :m], 128); trinca[..., 3] *= np.clip(1.25 - np.hypot(*np.meshgrid(np.linspace(-1, 1, 128), np.linspace(-1, 1, 128))), 0, 1) ** .5  # a borda some, nao corta
e = reduz(le(T['glass_shards_3d']), 32); r_ = np.hypot(*np.meshgrid(np.linspace(-1, 1, 32), np.linspace(-1, 1, 32))); e[..., 3] = np.clip(e[..., 3] - 60, 0, 255) * np.clip(1.6 * (1 - r_), 0, 1)  # o estouro acaba em nada na borda do quadro
c = le(T['windscreen_chunk_sheet']); q = len(c) // 128
folha = np.zeros((64, 64, 4)); folha[:32, :32] = e; folha[:32, 32:] = reduz(c[24 * q:56 * q, 80 * q:112 * q], 32); folha[32:, :32] = reduz(c[70 * q:102 * q, 16 * q:48 * q], 32); folha[32:, 32:] = reduz(le(T['glass_dots_sheet'])[:64, :64], 32)
sys.path.append(os.path.join(RX, 'reduce')); import texture as X
def opaca(img, wtd, nome, w, h):  # telas rachadas do jogo, so para a superficie da tela
    im = rage.Img(os.path.join(g, 'pc', 'data', 'maps', 'props', *img), rage.chave(os.path.join(g, 'GTAIV.exe'))); v = rage.texturas(rage.Rsc(im.ler(wtd)))[nome]; a = le(v)[..., :3]
    a = a.reshape(h, a.shape[0] // h, w, a.shape[1] // w, 3).mean((1, 3)).round().astype('u1'); a = np.concatenate([a, np.full((h, w, 1), 255, 'u1')], 2); at, _ = X.paleta(a, 16); cores, ix = np.unique(at.reshape(-1, 4), axis=0, return_inverse=True); ix = ix.reshape(h, w).astype('u1'); pal = np.zeros((16, 4), 'u1'); pal[:len(cores)] = cores; pal[:, 3] = 128
    b = struct.pack('<4H8x', 0, w, h, 0) + pal.tobytes() + (ix[:, ::2] | ix[:, 1::2] << 4).tobytes(); return b + b'\0' * (-len(b) % 16)
out = grava(trinca, 1.2) + grava(folha, 1.3) + opaca(('commercial', 'bar.img'), 'bar_tvs.wtd', 'bm_crackedscreen', 128, 128) + opaca(('residential', 'electrical.img'), 'playboytv.wtd', 'bm_crackedscreen_lcd', 128, 64); 
# r87: as marcas que o jogo cola nos carros (materialFx.dat e weaponFx.dat dizem qual, de que tamanho e a partir de que velocidade), 128 x 128 cada:
# 4: trincas (materials_10: 0 e 1 pancada, 2 e 3 bala); 5: riscos de raspao (materials_07, 4 tiras); 6: pancadas (materials_03: 0 a 2) e furo de bala (sheet_01)
F = rage.texturas(rage.Rsc(open(os.path.join(g, 'pc', 'textures', 'fxprojtex.wtd'), 'rb').read())); fx = lambda n: le((*F[n][:3], F[n][3], F[n][4]))
def quadros(a, f):  # a borda de cada quadro acaba em nada
    n = len(a) // 2; k = np.clip((1 - np.abs(np.linspace(-1, 1, n))) * f, 0, 1); a = a.copy(); a[..., 3] *= np.tile(np.outer(k, k), (2, 2)); return a
pancada = reduz(fx('materials_03'), 128); pancada[64:, 64:] = reduz(fx('sheet_01')[:64, :64], 64); out += grava(reduz(quadros(fx('materials_10'), 12), 128), 1.7) + grava(reduz(fx('materials_07'), 128), 1.6) + grava(pancada, 1.2)
open(os.path.join(saida, 'GLASS.DAT'), 'wb').write(out); print('GLASS.DAT', len(out), 'bytes')

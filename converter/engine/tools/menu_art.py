"""Art of the pause menu, from the player's own copy -> MENU.DAT. Usage: menu_art.py <GTA IV folder> <out> [sheet.png]
2048 bytes: 'MENU', u16 number of map tiles, u16 0; 96 bytes with the advance of each letter (ASCII 32 on, in 1/32 of a cell); then col, row of each map tile (128 dots of the 1016x1016 map, the first one at MX, MY; a dot is 5.8268 m and dot 0, 0 is x -2807, z -2385 of the game, measured against radar.img).
Then TexD textures: 3 sheets of Helvetica Bold (font2 of fonts_streamed_1.wtd, cells of 16x32), 2 of blips (blips.wtd, 32x32, order of BLIPS), 1 of buttons (buttons_360.wtd, 32x32, order of BUTTONS),
the pad (256x192 in 4 parts, 128x128, 128x128, 128x64, 128x64), and the tiles of the map (frontend_360.wtd, map1 to map4), filled with blank ones to a multiple of 8."""
import os, struct, sys, numpy as np
RX = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'tools', 'redux'); sys.path += [os.path.join(RX, 'read'), os.path.join(RX, 'reduce')]
import rage, texture as X
g, saida = sys.argv[1], sys.argv[2]; T = os.path.join(g, 'pc', 'textures'); MX, MY = 116, 128
def txd(n): return rage.texturas(rage.Rsc(open(os.path.join(T, n + '.wtd'), 'rb').read()))
def abre(t):
    a = rage.decodifica(*t[:3], t[4], 1024, t[3]); return a if a.shape[2] == 4 else np.dstack([a, np.full(a.shape[:2], 255, 'u1')])
def escala(a, w, h):  # box filter, colours weighted by alpha
    f = a.astype('f4'); f[..., :3] *= f[..., 3:] / 255
    for ax, n in ((0, h), (1, w)):
        N = f.shape[ax]; c = np.concatenate([np.zeros_like(f.take([0], ax)), f.cumsum(ax)], ax); e = np.linspace(0, N, n + 1); i = np.minimum(e.astype(int), N - 1); r = (e - i).reshape((-1, 1, 1) if ax == 0 else (1, -1, 1)); s = c.take(i, ax) + r * f.take(i, ax); f = np.diff(s, axis=ax) * n / N
    f[..., :3] = np.where(f[..., 3:] > .5, f[..., :3] / np.maximum(f[..., 3:], .5) * 255, 0); return f.clip(0, 255)
def texd(a):
    a = np.round(a).astype('u1'); h, w = a.shape[:2]; c, ix = np.unique(a.reshape(-1, 4), axis=0, return_inverse=True)
    if len(c) > 16: c, ix = np.unique(np.asarray(X.paleta(a, 16)[0]).reshape(-1, 4), axis=0, return_inverse=True)
    pal = np.zeros((16, 4), 'u1'); pal[:len(c)] = c[:16]; pal[:, 3] = (pal[:, 3].astype('u2') + 1) // 2; ix = ix.reshape(h, w).astype('u1')
    return struct.pack('<4H8x', 0, w, h, 0) + pal.tobytes() + (ix[:, ::2] | ix[:, 1::2] << 4).tobytes()
ORDEM = '!"#$%&\'()+,-./01' + '23456789:;<=>?@A' + 'BCDEFGHIJKLMNOPQ' + 'RSTUVWXYZ\\abcdef' + 'ghijklmnopqrstuv' + 'wxyz'
PROP = [24, 17, 13, 8, 2, 6, 24, 21, 21, 14, 24, 19, 24, 17, 12, 17, 12, 12, 12, 12, 12, 13, 12, 12, 24, 24, 13, 13, 13, 13, 6, 7, 9, 8, 8, 11, 13, 7, 9, 23, 14, 8, 13, 4, 9, 6, 10, 7, 9, 10, 10, 9, 9, 1, 8, 8, 10, 17, 13, 12, 13, 12, 12, 19, 12, 12, 23, 22, 13, 24, 3, 13, 12, 13, 13, 19, 14, 18, 13, 12, 3, 13, 13, 14]  # layout of the letters: the blank at the right of each cell, fonts.dat
F = abre(txd('fonts_streamed_1')['font2']); av = bytearray([10] * 96); fol = np.zeros((3, 128, 128, 4), 'f4'); fol[..., :3] = 255
for k, ch in enumerate(ORDEM):
    c = F[k // 16 * 80:k // 16 * 80 + 80, k % 16 * 64:k % 16 * 64 + 64]; n = ord(ch) - 32; y, x = n % 32 // 8 * 32, n % 8 * 16; fol[n // 32, y:y + 32, x:x + 16, 3] = np.round(escala(c, 16, 32)[..., 3] / 17) * 17; av[n] = 32 - PROP[k] - 1
BLIPS = 'burgershot chicken restaurant bar club bowling comedy cabaret internet police hospital safehouse station helitour taxi sprayshop carwash clothes weapons roman littlejacob brucie michelle waypoint centre objective 8ball stripclub boattour car light level'.split()
B = txd('blips'); blp = np.zeros((2, 128, 128, 4), 'f4')
for i, n in enumerate(BLIPS): blp[i // 16, i % 16 // 4 * 32:i % 16 // 4 * 32 + 32, i % 4 * 32:i % 4 * 32 + 32] = escala(abre(B['radar_' + n]), 32, 32)
BUTTONS = 'a_butt b_butt x_butt y_butt lt_butt rt_butt lb_butt rb_butt lstick_all lstick_updown start_butt left_arrow right_arrow up_arrow down_arrow rstick_updown'.split()
K = txd('buttons_360'); ps = 'ps3_controller' in K; W = txd('browser') if not ps else {}; bot = np.zeros((128, 128, 4), 'f4')
for i, n in enumerate(BUTTONS):
    t = K.get('ps3_' + n) or (W.get({'a_butt': 'p_cross', 'b_butt': 'p_circle', 'x_butt': 'p_square', 'y_butt': 'p_triangle'}.get(n)) if not ps else None) or K.get(n)
    if t: bot[i // 4 * 32:i // 4 * 32 + 32, i % 4 * 32:i % 4 * 32 + 32] = escala(abre(t), 32, 32)
pad = np.zeros((192, 256, 4), 'f4')  # the DualShock drawing is in the buttons of the copy when it has the PlayStation set; without it the engine shows only the names
if ps: a = escala(abre(K['ps3_controller']), 256, 256)[:192]; pad[..., :3] = np.round(a[..., :3] * a[..., 3:] / 255 * 1.12); pad[..., 3] = np.where(a[..., 3] > 8, 255, 0); pad = pad.clip(0, 255)
R = txd('frontend_360'); m = [abre(R[f'map{i}'])[2:510, 2:510] for i in (1, 2, 3, 4)]; M = np.concatenate([np.concatenate(m[:2], 1), np.concatenate(m[2:], 1)]).astype('f4'); v = np.round(M[..., :3].mean(2) * M[..., 3] / 255 / 13) * 13; v = np.pad(v, ((0, 200), (0, 200))); pos, til = bytearray(), []
for j in range(5):
    for i in range(7):
        q = v[MY + j * 128:MY + j * 128 + 128, MX + i * 128:MX + i * 128 + 128]
        if q.max() > 12: pos += bytes((i, j)); til.append(np.dstack([q] * 3 + [np.full(q.shape, 255, 'f4')]))
nt = len(til); til += [np.zeros((128, 128, 4), 'f4')] * (-nt % 8)
out = (b'MENU' + struct.pack('<HH', nt, int(ps)) + bytes(av) + bytes(pos)).ljust(2048, b'\0') + b''.join(map(texd, list(fol) + list(blp) + [bot, pad[:128, :128], pad[:128, 128:], pad[128:, :128], pad[128:, 128:]] + til))
open(os.path.join(saida, 'MENU.DAT'), 'wb').write(out); print(f'MENU.DAT {len(out) // 1024} KB, {nt} map tiles, pad {ps}')
if len(sys.argv) > 3:
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); sys.argv[1:] = [g, saida]; q = np.zeros((420, 1100, 3), 'f4') + (60, 70, 110)
    def cola(a, x, y): h, w = a.shape[:2]; k = a[..., 3:] / 255; q[y:y + h, x:x + w] = a[..., :3] * k + q[y:y + h, x:x + w] * (1 - k)
    for i, a in enumerate(list(fol) + list(blp) + [bot]): cola(a, i * 132, 0)
    cola(pad, 0, 150); cola(np.dstack([np.repeat(v[MY:MY + 576:2, MX:MX + 896:2, None], 3, 2), np.full((288, 448), 255)]), 300, 132); np.save(os.path.join(saida, 'sheet.npy'), q.clip(0, 255).astype('u1'))

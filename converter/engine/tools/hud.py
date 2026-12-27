"""Fonte, radar, mira, logos das radios e mapa do menu, da copia do jogador -> HUD.DAT. Uso: hud.py <pasta do GTA IV> <saida>
HUD.DAT: 96 bytes de avanco por caractere (a partir do espaco), depois texturas TexD: 2 de fonte, anel do radar, mira, 4 logos, 16 ladrilhos do mapa."""
import os, struct, sys, numpy as np
RX = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'tools', 'redux')
sys.path += [os.path.join(RX, 'read'), os.path.join(RX, 'reduce')]
import rage, texture as X
g, saida = sys.argv[1], sys.argv[2]
def txd(n): return rage.texturas(rage.Rsc(open(os.path.join(g, 'pc', 'textures', n), 'rb').read()))
def abre(t, lado):
    a = rage.decodifica(*t[:3], t[4], lado, t[3])
    return a if a.shape[2] == 4 else np.concatenate([a, np.full(a.shape[:2] + (1,), 255, 'u1')], 2)
def escala(a, w, h):
    H, W = a.shape[:2]; f = a.astype('f4')
    ys = np.linspace(0, H, h + 1); xs = np.linspace(0, W, w + 1); out = np.zeros((h, w, a.shape[2]), 'f4')
    for j in range(h):
        y0, y1 = int(ys[j]), max(int(ys[j]) + 1, int(np.ceil(ys[j + 1])))
        for i in range(w):
            x0, x1 = int(xs[i]), max(int(xs[i]) + 1, int(np.ceil(xs[i + 1]))); out[j, i] = f[y0:y1, x0:x1].mean((0, 1))
    return out
def texd(a):
    a = np.clip(np.round(a), 0, 255).astype('u1'); h, w = a.shape[:2]
    cores, ix = np.unique(a.reshape(-1, 4), axis=0, return_inverse=True)
    if len(cores) > 16:
        q, _ = X.paleta(a, 16); cores, ix = np.unique(q.reshape(-1, 4), axis=0, return_inverse=True)
    pal = np.zeros((16, 4), 'u1'); pal[:len(cores)] = cores[:16]; pal[:, 3] = (pal[:, 3].astype('u2') + 1) // 2
    ix = ix.reshape(h, w).astype('u1'); b = struct.pack('<4H8x', 0, w, h, 0) + pal.tobytes() + (ix[:, ::2] | ix[:, 1::2] << 4).tobytes()
    return b + b'\0' * (-len(b) % 16)
ORDEM = '!"#$%&\'()+,-./0123456789:;<=>?@ABCDEFGHIJKLMNOPQRSTUVWXYZ\\abcdefghijklmnopqrstuvwxyz'
f1 = abre(txd('fonts.wtd')['font1'], 1024); al = f1[..., 3] if f1[..., 3].min() < 200 else f1[..., 0]; L = al.shape[0]; cw, chh = L // 16, L * 80 // 1024
folhas = [np.zeros((128, 128, 4), 'f4') for _ in range(2)]; avanco = bytearray([5] * 96)
for k, c in enumerate(ORDEM):
    cel = al[k // 16 * chh:(k // 16 + 1) * chh, k % 16 * cw:(k % 16 + 1) * cw]; cols = np.flatnonzero((cel > 40).any(0))
    if not len(cols): continue
    cel = cel[:, cols[0]:cols[-1] + 1]; w = min(15, max(2, round(cel.shape[1] * 16 / chh))); p = escala(cel[..., None], w, 16)[..., 0]
    n = ord(c) - 32; F = folhas[n // 64]; y, x = n % 64 // 8 * 16, n % 8 * 16
    F[y:y + 16, x:x + w, :3] = 255; F[y:y + 16, x:x + w, 3] = np.clip(p * 1.15, 0, 255) // 17 * 17; avanco[n] = w + 1
for F in folhas: F[..., :3] = 255
out = bytes(avanco) + texd(folhas[0]) + texd(folhas[1])
H = txd('hud.wtd')
out += texd(escala(abre(H['radarringfront'], 256), 128, 128)) + texd(escala(abre(H['hud_crosshair'], 32), 32, 32))
def recorta(a):
    """Fundo preto vira transparente: so o preto ligado a borda, com a beirada suavizada."""
    h, w = a.shape[:2]; br = a[..., :3].max(2) * (a[..., 3] / 255); fundo = np.zeros((h, w), bool); fila = [(y, x) for y in range(h) for x in (0, w - 1)] + [(y, x) for x in range(w) for y in (0, h - 1)]
    while fila:
        y, x = fila.pop()
        if 0 <= y < h and 0 <= x < w and not fundo[y, x] and br[y, x] < 60: fundo[y, x] = True; fila += [(y + 1, x), (y - 1, x), (y, x + 1), (y, x - 1)]
    a = a.copy(); a[fundo, 3] = 0; a[fundo, :3] = 0; return a
R = txd('radio_hud_colored.wtd')
for n in ('lrr_col', 'jnr_col', 'vladivostok_col', 'thevibe_col'): out += texd(recorta(escala(abre(R[n], 256), 128, 64)))
T = txd('frontend_360.wtd'); m = [abre(T[f'map{i}'], 512) for i in (1, 2, 3, 4)]
M = np.concatenate([np.concatenate(m[:2], 1), np.concatenate(m[2:], 1)], 0); S = M.shape[0]
u0, v0, lado = .085, -.04, .92; big = np.zeros((int(S * 1.2), int(S * 1.2), 4), 'u1'); b0 = int(S * .1); big[b0:b0 + S, b0:b0 + S] = M; big[..., 3] = 255
y0, x0, n = b0 + int(v0 * S), b0 + int(u0 * S), int(lado * S); C = escala(big[y0:y0 + n, x0:x0 + n], 512, 512)
C[..., :3] = np.clip(C[..., :3] * 1.45 + 14, 0, 255); C[..., :3] = C[..., :3] // 17 * 17; C[..., 3] = 255
for j in range(4):
    for i in range(4): out += texd(C[j * 128:j * 128 + 128, i * 128:i * 128 + 128])
open(os.path.join(saida, 'HUD.DAT'), 'wb').write(out); print(f'HUD.DAT {len(out) // 1024} KB')

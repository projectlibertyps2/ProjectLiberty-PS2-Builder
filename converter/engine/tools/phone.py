"""Corpo do celular na tela -> FONE.DAT. Uso: phone.py <pasta do GTA IV> <saida> [celular.png]
Com a imagem (PNG de 8 bits com fundo transparente, 324 x 474, a que o usuario escolheu) ela vira o aparelho; sem ela, monta um com as teclas da copia do jogador.
FONE.DAT: quatro texturas TexD de 128 x 128 e 8 floats: visor (esquerda, direita, topo esq, topo dir, fim da barra esq, dir, fim do visor) e largura / altura."""
import glob, os, struct, sys, numpy as np
RX = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'tools', 'redux'); sys.path += [os.path.join(RX, 'read'), os.path.join(RX, 'reduce')]
import rage, texture as X, png
g, saida = sys.argv[1:3]; k = rage.chave(os.path.join(g, 'GTAIV.exe')); im = rage.Img(glob.glob(os.path.join(g, 'pc', '**', 'scripttxds.img'), recursive=True)[0], k); T = rage.texturas(rage.Rsc(im.ler('phone3d_hq.wtd')))
def tx(n): w, h, f, niv, d = T[n]; a = rage.decodifica(w, h, f, d, 512, niv).astype(float); return a if a.shape[2] == 4 else np.concatenate([a, np.full(a.shape[:2] + (1,), 255.)], 2)
W, H = 512, 1024; C = np.zeros((H, W, 4)); y, x = np.mgrid[0:H, 0:W]; r = 26
dx, dy = np.maximum(np.abs(x - W / 2 + .5) - (W / 2 - 6 - r), 0), np.maximum(np.abs(y - H / 2 + .5) - (H / 2 - 6 - r), 0); d = np.hypot(dx, dy) - r; C[d < 0] = (13, 13, 15, 255); C[(d < 0) & (d > -7)] = (52, 54, 58, 255); C[(d < -7) & (d > -12)] = (26, 27, 30, 255)
def poe(a, cx, cy, w, h):
    w, h = int(w), int(h); b = a[(np.arange(h) * a.shape[0] // h)][:, np.arange(w) * a.shape[1] // w]; x0, y0 = int(cx - w / 2), int(cy - h / 2); al = b[..., 3:] / 255; D = C[y0:y0 + h, x0:x0 + w]; D[..., :3] = D[..., :3] * (1 - al) + b[..., :3] * al
L = [['1', '2', '3'], ['4', '5', '6'], ['7', '8', '9'], ['star', '0', 'hash']]
for j, linha in enumerate(L):
    for i, n in enumerate(linha): poe(tx('keypad' + n), W * (.29 + .215 * i), H * (.69 + .064 * j), 124, 62)
for n, cx, cor in (('left', .105, (40, 190, 60)), ('right', .895, (215, 40, 36))): a = tx('keypadphone' + n); a[..., :3] *= np.array(cor) / 255; poe(a, W * cx, H * .675, 46, 92)
V = (.118, .885, .071, .071, .13, .13, .577, .5); yy, xx = y / H, x / W; C[(xx > V[0]) & (xx < V[1]) & (yy > V[2]) & (yy < V[6] + .05), :3] = (34, 54, 60); C[(xx > V[0]) & (xx < V[1]) & (yy > V[4]) & (yy < V[6]), :3] = (108, 135, 135)
if len(sys.argv) > 3 and os.path.exists(sys.argv[3]):
    C = png.le(sys.argv[3]); C = (C[0] if isinstance(C, tuple) else C).astype(float); assert C.shape[:2] == (474, 324), 'a imagem do celular mudou: medir o visor de novo'
    for cx in range(72, 243): t = (cx - 72) / 170; C[int(53 - 12 * t):int(78 - 10 * t), cx, :3] = (36, 56, 61)  # apaga o sinal e a hora da foto: o jogo escreve os dele
    C = C[17:450, 46:270]; n_ = [(a + .5) * C.shape[0] / 1024 for a in range(1024)]; C = C[np.array(n_).astype(int)][:, ((np.arange(512) + .5) * C.shape[1] / 512).astype(int)]
    V = (.114, .880, .0785, .0508, .1455, .1224, .538, 224 / 433)
al = C[..., 3:] / 255; A = np.concatenate([C[..., :3] * al, al], 2).reshape(256, 4, 256, 2, 4).mean((1, 3)); A[..., :3] /= np.maximum(A[..., 3:], 1e-6); im_ = np.concatenate([A[..., :3].round().clip(0, 255), np.where(A[..., 3:] > .5, 255, 0)], 2).astype('u1'); im_[im_[..., 3] == 0] = 0; out = b''
for k_ in range(4):
    q = im_[k_ // 2 * 128:k_ // 2 * 128 + 128, k_ % 2 * 128:k_ % 2 * 128 + 128]; f = q[..., 3] > 0; at, _ = X.paleta(q[f][None], 15); cores, ix = np.unique(at.reshape(-1, 4), axis=0, return_inverse=True); pal = np.zeros((16, 4), 'u1'); pal[1:1 + len(cores)] = cores; pal[1:, 3] = 128; n = np.zeros((128, 128), 'u1'); n[f] = ix.ravel() + 1
    t_ = struct.pack('<4H8x', 0, 128, 128, 0) + pal.tobytes() + (n[:, ::2] | n[:, 1::2] << 4).tobytes(); out += t_ + b'\0' * (-len(t_) % 16)
out += struct.pack('<8f', *V); open(os.path.join(saida, 'FONE.DAT'), 'wb').write(out); print('FONE.DAT', len(out) // 1024, 'KB')

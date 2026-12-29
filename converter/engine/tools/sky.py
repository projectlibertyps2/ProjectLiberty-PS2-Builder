"""Nuvens com o ruido do proprio GTA IV (skydome.wtd, baseperlinnoise3channel) -> NUVEM.DAT. Uso: sky.py <pasta do GTA IV> <saida> [previa.png]
O jogo soma os canais do ruido em varias escalas num shader; aqui a soma ja vai pronta numa TexD de 128 x 128 que se repete sem emenda: a paleta traz a opacidade, e a base da nuvem e um pouco mais cinza."""
import os, struct, sys, numpy as np
sys.path.append(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'tools', 'redux', 'read')); import rage
r = rage.Rsc(open(os.path.join(sys.argv[1], 'pc', 'textures', 'skydome.wtd'), 'rb').read()); w, h, f, niv, d = rage.texturas(r)['baseperlinnoise3channel'][:5] if len(next(iter(rage.texturas(r).values()))) >= 5 else (*rage.texturas(r)['baseperlinnoise3channel'],)
a = rage.decodifica(w, h, f, d, 128, niv).astype(float)[..., :3] / 255
n = a.shape[0]; ix = np.arange(128)
def oitava(c, k): j = (ix * k) % n; return a[j][:, j, c]
s = oitava(0, 1) * .5 + oitava(1, 2) * .27 + oitava(2, 4) * .15 + oitava(0, 8) * .08
s = (s - s.min()) / (s.max() - s.min()); lim = np.quantile(s, .52); v = np.clip((s - lim) / (np.quantile(s, .95) - lim), 0, 1) ** .8
q = (v * 15).round().astype('u1')
pal = np.array([[int(255 - 46 * (k / 15) ** 2)] * 2 + [int(255 - 38 * (k / 15) ** 2), int(128 * min(1, k / 12))] for k in range(16)], 'u1')
t = struct.pack('<4H8x', 0, 128, 128, 0) + pal.tobytes() + (q[:, ::2] | q[:, 1::2] << 4).tobytes(); t += b'\0' * (-len(t) % 16)
open(os.path.join(sys.argv[2], 'NUVEM.DAT'), 'wb').write(t); print('NUVEM.DAT', len(t), 'bytes; cobertura %.0f%%' % (100 * (q > 0).mean()))
if len(sys.argv) > 3:
    from PIL import Image; c = pal[q].astype(float); al = c[..., 3:] / 128; Image.fromarray(np.tile((c[..., :3] * al + np.array([110, 150, 200]) * (1 - al)).astype('u1'), (2, 2, 1))).save(sys.argv[3])

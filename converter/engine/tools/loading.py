"""Loading screens of the player's own copy -> LOAD.DAT. Usage: loading.py <GTA IV folder> <out>
r87: the original screens are two layers, the city behind and the character in front, and loadingscreens_pc.dat says how each one moves and grows every 20 ms.
LOAD.DAT: u32 screens, u32 2, 8 free bytes; per screen: 32 floats (4:3 then 16:9; city then character; position, movement, size, growth: x and y),
two palettes of 256 RGBA (CSM1 order of the GS), the city 512x256 and the character 256x512, 8 bits. Same bytes on the disc and in the video memory as the single picture of before."""
import os, re, struct, sys, numpy as np
sys.path.append(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'tools', 'redux', 'read'))
import rage
g, saida = sys.argv[1], sys.argv[2]
T = rage.texturas(rage.Rsc(open(os.path.join(g, 'pc', 'textures', 'loadingscreens.wtd'), 'rb').read()))
def le(n):
    t = T[n]; a = rage.decodifica(*t[:3], t[4], 1024, t[3]); return a if a.shape[2] == 4 else np.dstack([a, np.full(a.shape[:2], 255, 'u1')])
def reduz(a, w, h):
    H, W = a.shape[:2]; f = a.astype('f4'); k = f[..., 3:] / 255; f = np.concatenate([f[..., :3] * k, f[..., 3:]], 2)
    c = np.pad(f.cumsum(0).cumsum(1), ((1, 0), (1, 0), (0, 0))).astype('f8'); y = np.linspace(0, H, h + 1); x = np.linspace(0, W, w + 1)
    def le_(v, n): i = np.minimum(v.astype(int), n - 1); return i, v - i
    yi, yf = le_(y, H); xi, xf = le_(x, W); A = c[yi] * (1 - yf)[:, None, None] + c[yi + 1] * yf[:, None, None]; B = A[:, xi] * (1 - xf)[None, :, None] + A[:, xi + 1] * xf[None, :, None]
    m = (B[1:, 1:] - B[:-1, 1:] - B[1:, :-1] + B[:-1, :-1]) * (h / H) * (w / W); m[..., :3] = np.where(m[..., 3:] > 1, m[..., :3] / np.maximum(m[..., 3:], 1) * 255, 0); return m.clip(0, 255)
def paleta(px):
    am = px[(px[:, 3] > 4) | (np.arange(len(px)) % 400 == 0)][::3].astype(int); caixas = [am]
    while len(caixas) < 256:
        i = max(range(len(caixas)), key=lambda j: np.ptp(caixas[j], 0).max() * len(caixas[j]) ** .5); c = caixas.pop(i)
        if len(c) < 2: caixas.append(c); break
        e = np.ptp(c, 0).argmax(); c = c[c[:, e].argsort()]; caixas += [c[:len(c) // 2], c[len(c) // 2:]]
    P = np.array([c.mean(0) for c in caixas]); P[P[:, 3] < 5] = 0; P = np.pad(P, ((0, 256 - len(P)), (0, 0)))
    ix = np.concatenate([((b[:, None].astype('f4') - P[None].astype('f4')) ** 2).sum(2).argmin(1) for b in np.array_split(px, 128)]); P[:, 3] = (P[:, 3] + 1) // 2; ordem = np.arange(256); ordem = (ordem & ~0x18) | (ordem & 8) << 1 | (ordem & 16) >> 1
    return P.round().astype('u1')[ordem].tobytes(), ix.astype('u1').tobytes()
def roteiro(texto):
    """[BEGIN] ... [END] of one screen format: the texture names of the screen -> its 16 numbers"""
    R = {}
    for b in re.findall(r'\[BEGIN\](.*?)\[END\]', texto, re.S):
        v = dict((k.strip(), x.split('#')[0].strip()) for k, x in re.findall(r'^([^#:\n]+):([^\n]*)', b, re.M))
        if not v.get('Texture 1', '').split() or 'Texture 2' not in v: continue
        n = v['Texture 1'].split()[0][:-2]; R.setdefault(n, [float(q) for c in (1, 2) for k in ('StartPos', 'MoveAmount', 'StartSize', 'ScaleAmount') for q in v[f'{k} {c}'].split()[:2]])
    return R
t = open(os.path.join(g, 'common', 'data', 'loadingscreens_pc.dat'), encoding='latin-1').read(); i, j = t.index('[16:9]'), t.index('[4:3]'); larga, tubo = (t[i:j], t[j:]) if i < j else (t[i:], t[j:i]); larga, tubo = roteiro(larga), roteiro(tubo)
nomes = [n for n in tubo if n in larga and n + '_1' in T and n + '_2' in T]
def tela(n):
    a, b = paleta(reduz(le(n + '_1'), 512, 256).round().reshape(-1, 4)); c, d = paleta(reduz(le(n + '_2'), 256, 512).round().reshape(-1, 4))
    return struct.pack('<32f', *tubo[n], *larga[n]) + a + c + b + d
if __name__ == '__main__':
    import concurrent.futures as cf
    with cf.ProcessPoolExecutor(4) as ex: out = struct.pack('<2I8x', len(nomes), 2) + b''.join(ex.map(tela, nomes))
    open(os.path.join(saida, 'LOAD.DAT'), 'wb').write(out); print(f'LOAD.DAT {len(out) // 1024} KB, {len(nomes)} screens')

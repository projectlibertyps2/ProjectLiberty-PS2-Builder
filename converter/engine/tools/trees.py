"""Arvores de longe (billboards) da copia do jogador -> ARVORES.DAT. Uso: trees.py <pasta do GTA IV> <saida> <builds/redux>
Cada tipo de arvore mais comum do mapa e "fotografado" de lado, a partir do proprio modelo e das texturas do jogo, numa imagem 64 x 128
com fundo transparente; as posicoes vem das instancias do mapa (cru/instancias.json).
ARVORES.DAT: u32 tipos, u32 arvores, f32 x0, z0 (grade), u32 nx, nz, f32 cel, u32 0;
  por tipo {f32 altura, largura, base, 0}; as texturas TexD (64 x 128, 4 bits, cor 0 transparente);
  u32 inicio[nx * nz + 1] (arvores de cada celula); arvores {f32 x, y, z; u32 tipo} (eixos do PS2)."""
import glob, json, math, os, re, struct, sys, numpy as np
aqui = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'interiors.py'); s_ = open(aqui, encoding='utf-8').read(); __file__ = aqui
REDUX = sys.argv[3]; sys.argv = sys.argv[:3]
exec(s_[:s_.index('TEX = {}')])  # g, saida, rage, idx (modelos de todos os .img), todos
import texture as X
TEX = {}
for nome_, im_ in todos:
    for x in im_.itens:
        if x.endswith('.wtd'):
            try:
                for k_, v_ in rage.texturas(rage.Rsc(im_.ler(x))).items(): TEX.setdefault(k_, v_)
            except Exception: pass
def abre(n):
    ext = '.wdr' if n + '.wdr' in idx else '.wft'; r_ = rage.Rsc(idx[n + ext].ler(n + ext)); D_ = rage.drawable(r_, 0) if ext == '.wdr' else rage.fragmento(r_)
    if D_['txd']:
        try:
            for a_, b_ in rage.texturas(r_, D_['txd']).items(): TEX[a_] = b_
        except Exception: pass
    return D_['lods']
I_ = json.load(open(os.path.join(REDUX, 'cru', 'instancias.json')))
ARV = [i for i in I_ if i['motivo'] is None and re.search(r'tree|bushy', i['nome']) and not re.search(r'hole|pot|guard|planter|lod|stump|light|art|deco', i['nome'])]
conta = {}
for i in ARV: conta[i['nome']] = conta.get(i['nome'], 0) + 1
TIPOS = [n for n, c in sorted(conta.items(), key=lambda t: -t[1]) if c >= 25 and (n + '.wdr' in idx or n + '.wft' in idx)][:12]
print('tipos', [(n, conta[n]) for n in TIPOS])
W_, H_ = 64, 128
def foto(n):
    """Vista de lado (eixo X do modelo na horizontal, Z para cima), com a textura de cada triangulo; profundidade pelo eixo Y."""
    L = abre(n); ms = [m for m in (L[0] if L else []) if len(m['tri'])]
    if not ms: return None
    P = np.concatenate([m['pos'] for m in ms]); lo, hi = P.min(0), P.max(0); larg = max(hi[0] - lo[0], hi[1] - lo[1]); alt = hi[2] - lo[2]
    esc = max(alt / H_, larg / W_) * 1.02; cx = (lo[0] + hi[0]) / 2
    img = np.zeros((H_, W_, 4)); fundo = np.full((H_, W_), -1e9)
    for m in ms:
        t = TEX.get(m['tex'])
        if t is None: continue
        a = rage.decodifica(*t[:3], t[4], 128, t[3]).astype(float); th, tw = a.shape[:2]
        p = m['pos']; uv = m['uv']; px_ = (p[:, 0] - cx) / esc + W_ / 2; py_ = H_ - (p[:, 2] - lo[2]) / esc; pz_ = p[:, 1]
        for tri in m['tri']:
            xs, ys = px_[tri], py_[tri]; x0, x1 = int(max(0, np.floor(xs.min()))), int(min(W_ - 1, np.ceil(xs.max()))); y0, y1 = int(max(0, np.floor(ys.min()))), int(min(H_ - 1, np.ceil(ys.max())))
            if x1 < x0 or y1 < y0: continue
            gx, gy = np.meshgrid(np.arange(x0, x1 + 1) + .5, np.arange(y0, y1 + 1) + .5)
            d = (ys[1] - ys[2]) * (xs[0] - xs[2]) + (xs[2] - xs[1]) * (ys[0] - ys[2])
            if abs(d) < 1e-9: continue
            b0 = ((ys[1] - ys[2]) * (gx - xs[2]) + (xs[2] - xs[1]) * (gy - ys[2])) / d; b1 = ((ys[2] - ys[0]) * (gx - xs[2]) + (xs[0] - xs[2]) * (gy - ys[2])) / d; b2 = 1 - b0 - b1
            den = (b0 >= -.02) & (b1 >= -.02) & (b2 >= -.02)
            if not den.any(): continue
            u = b0 * uv[tri[0], 0] + b1 * uv[tri[1], 0] + b2 * uv[tri[2], 0]; v = b0 * uv[tri[0], 1] + b1 * uv[tri[1], 1] + b2 * uv[tri[2], 1]
            c = a[(np.mod(v, 1) * th).astype(int) % th, (np.mod(u, 1) * tw).astype(int) % tw]
            z = b0 * pz_[tri[0]] + b1 * pz_[tri[1]] + b2 * pz_[tri[2]]
            ok = den & (c[..., 3] > 90) & (-z > fundo[y0:y1 + 1, x0:x1 + 1])  # o mais perto de quem olha (Y menor) fica na frente
            if not ok.any(): continue
            sub = img[y0:y1 + 1, x0:x1 + 1]; sub[ok] = np.concatenate([c[ok][:, :3], np.full((ok.sum(), 1), 255.)], 1); fundo[y0:y1 + 1, x0:x1 + 1][ok] = -z[ok]
    if (img[..., 3] > 0).sum() < 60: return None
    return img, alt, larg, lo[2]
out_t, out_c, nomes = b'', b'', []
for n in TIPOS:
    r = foto(n)
    if r is None: print('  sem imagem:', n); continue
    img, alt, larg, base = r; cheio = img[..., 3] > 0
    if alt < 3: print('  baixa demais para ver de longe:', n); continue
    c = img[..., :3].copy(); c[~cheio] = c[cheio].mean(0)  # o fundo com a cor media: a borda filtrada nao escurece
    at, _ = X.paleta(np.concatenate([c, np.full((H_, W_, 1), 255)], 2).round().astype('u1'), 15); cores, ix = np.unique(at.reshape(-1, 4), axis=0, return_inverse=True)
    ix = ix.reshape(H_, W_) + 1; ix[~cheio] = 0; pal = np.zeros((16, 4), 'u1'); pal[1:1 + len(cores), :3] = cores[:15, :3]; pal[1:, 3] = 128; pal[0] = (*cores[:, :3].mean(0).astype('u1'), 0)
    ix = np.minimum(ix, 15).astype('u1'); t_ = struct.pack('<4H8x', 0, W_, H_, 0) + pal.tobytes() + (ix[:, ::2] | ix[:, 1::2] << 4).tobytes(); out_t += t_ + b'\0' * (-len(t_) % 16)
    out_c += struct.pack('<4f', alt, larg * .85, base, 0); nomes.append(n); print(f'  {n}: {alt:.1f} m de altura, {larg:.1f} m de largura, {conta[n]} no mapa')
    if os.environ.get('PREVIA'):
        import zlib
        def png(a, f):
            a = a.astype('u1'); raw = b''.join(b'\0' + a[y].tobytes() for y in range(a.shape[0])); ch = lambda t, d: struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d))
            open(f, 'wb').write(b'\x89PNG\r\n\x1a\n' + ch(b'IHDR', struct.pack('>2I5B', a.shape[1], a.shape[0], 8, 6, 0, 0, 0)) + ch(b'IDAT', zlib.compress(raw)) + ch(b'IEND', b''))
        png(img, os.path.join(os.environ['PREVIA'], n + '.png'))
pos = []
for i in ARV:
    if i['nome'] not in nomes: continue
    x, y, z = i['pos']; pos.append((x + 150, z, 575 - y, nomes.index(i['nome'])))
P = np.array([p[:3] for p in pos]); CEL = 64.0; x0, z0 = P[:, 0].min() - 1, P[:, 2].min() - 1; nx, nz = int((P[:, 0].max() - x0) // CEL) + 1, int((P[:, 2].max() - z0) // CEL) + 1
cel = ((P[:, 2] - z0) // CEL).astype(int) * nx + ((P[:, 0] - x0) // CEL).astype(int); ordem = np.argsort(cel, kind='stable'); ini = np.searchsorted(cel[ordem], np.arange(nx * nz + 1)).astype('<u4')
arv = b''.join(struct.pack('<3fI', *pos[k][:3], pos[k][3]) for k in ordem)
d = struct.pack('<2I2f2IfI', len(nomes), len(pos), x0, z0, nx, nz, CEL, 0) + out_c + out_t + ini.tobytes() + arv
open(os.path.join(saida, 'ARVORES.DAT'), 'wb').write(d); print(f'ARVORES.DAT {len(d) // 1024} KB: {len(nomes)} tipos, {len(pos)} arvores, grade {nx} x {nz}')

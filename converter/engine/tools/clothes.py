"""Guarda-roupa do Niko por pecas: PECAS.DAT, da copia do jogador. Uso: clothes.py <pasta do GTA IV> <saida>
As lojas, os nomes e os precos sao os dos scripts do jogo (binco_brook_s = loja russa, modo_manhat_5 = MODO, perseus_manhat_8 = Perseus) e do american.gxt.
Arquivo: u32 'PEC1', itens, tamanho da base, 0; item (64 bytes): u8 tipo, loja, numero da peca e da cor no jogo (os scripts das missoes perguntam por eles); u32 inicio, verts, tris, textura (inicio no bloco), bytes do bloco; s16 preco, conjunto; char nome[36].
Tudo em multiplos de 2048: base = ossos + cabeca + cabelo + maos no formato do PERS.DAT; bloco = verts, tris (sem a textura no indice), texturas das cores."""
import glob, os, struct, subprocess, sys, tempfile, numpy as np
from concurrent.futures import ThreadPoolExecutor
AQUI = os.path.dirname(os.path.abspath(__file__)); RX = os.path.join(AQUI, '..', '..', 'tools', 'redux'); sys.path += [os.path.join(RX, 'read'), os.path.join(RX, 'reduce')]
import rage, texture as X
g, saida = sys.argv[1], sys.argv[2]; k = rage.chave(os.path.join(g, 'GTAIV.exe'))
RUSSA, MODO, PERSEUS = 1, 2, 4
# (tipo, peca, loja, preco, nomes por cor)
ITENS = [
    (0, 0, RUSSA, 36, ['Leather jacket, cream top', 'Leather jacket, blue top', 'Leather jacket, black top']), (0, 2, RUSSA, 26, ['Flight jacket in sand', 'Flight jacket in gray', 'Flight jacket in black']),
    (0, 3, RUSSA, 26, ['Down jacket in black', 'Down jacket in green', 'Down jacket in brown']), (0, 10, RUSSA, 24, ['Spyde track top in green', 'Spyde track top in maroon', 'Spyde track top in navy']),
    (0, 14, RUSSA, 36, ['Hinterland coat in sand', 'Hinterland coat in navy', 'Hinterland coat in brown']),
    (0, 1, MODO, 160, ['Ski jacket in black', 'Ski jacket in gray', 'Ski jacket in brown']), (0, 4, MODO, 80, ['Striped shirt', 'Plaid shirt', 'Silk shirt']),
    (0, 9, MODO, 120, ['Golf jacket in sand', 'Golf jacket in green', 'Golf jacket in gray']), (0, 15, MODO, 110, ['Dark knit', 'Brown knit', 'Striped knit']),
    (0, 13, PERSEUS, 600, ['Ash suit, silk shirt', 'Charcoal suit, floral shirt', 'Slate suit, red shirt']), (0, 5, PERSEUS, 1000, ['Onyx suit', 'Obsidian suit', 'Charcoal suit']),
    (0, 12, PERSEUS, 1000, ['Iron jacket and vest', 'Granite jacket and vest', 'Ebony jacket and vest', 'Lead jacket and vest']), (0, 11, PERSEUS, 2000, ['Mustard sport coat', 'Cream sport coat', 'Slate sport coat']),
    (1, 0, RUSSA, 24, ['Track pants, black and white', 'Track pants, black and yellow', 'Track pants, navy and black', 'Track pants, olive and black']), (1, 1, RUSSA, 24, ['Jeans']),
    (1, 7, RUSSA, 24, ['Fatigues in green', 'Fatigues in brown', 'Fatigues in camo']),
    (1, 5, MODO, 80, ['Stonewashed jeans', 'Black jeans', 'Blue jeans']), (1, 6, MODO, 90, ['Brown pants', 'Chinos in black', 'Chinos']),
    (1, 4, PERSEUS, 300, ['Espresso slacks', 'Charcoal slacks', 'Carbon suit slacks', 'Slate suit slacks']),
    (1, 2, PERSEUS, 300, ['Onyx suit pants', 'Obsidian suit pants', 'Charcoal suit pants', 'Basalt suit pants', 'Ash suit pants']),
    (2, 0, RUSSA, 14, ['Hinterland boots', 'Hinterland boots, dark']), (2, 3, RUSSA, 14, ['Brown boots', 'Black boots']), (2, 6, RUSSA, 12, ['Gray sneakers', 'Brown sneakers', 'Blue sneakers']),
    (2, 1, MODO, 70, ['White tennis shoes', 'White and brown tennis shoes', 'White and red tennis shoes']), (2, 4, MODO, 95, ['Brown moccasins', 'Black moccasins', 'Gray moccasins']),
    (2, 2, PERSEUS, 200, ['Black oxford', 'Brown oxford', 'Beige oxford']), (2, 5, PERSEUS, 200, ['Suede bucks', 'Black wingtips', 'Brown wingtips']),
    (3, 0, RUSSA, 8, ['Winter hat', 'Winter hat, dark', 'Winter hat, gray']), (3, 1, RUSSA, 8, ['Army cap', 'Army cap, dark']),
    (4, 0, RUSSA, 12, ['Glasses']), (4, 1, RUSSA, 12, ['Sunglasses']), (4, 2, RUSSA, 12, ['Sunglasses, wide'])]
CH, LADO = ['uppr', 'lowr', 'feet', 'chap', 'olho'], [128, 128, 64, 64, 32]
fila = [[(t, p) for t, p, *_ in ITENS if t == q] for q in range(5)]; voltas = max(map(len, fila))
def roda(i, pasta):
    env = dict(os.environ, ROUPA=','.join(f'{CH[t]}={p:03d}a' for t, p in (f[i % len(f)] for f in fila))); d = os.path.join(pasta, str(i)); os.mkdir(d)
    r = subprocess.run([sys.executable, '-B', os.path.join(AQUI, 'character.py'), g, d], env=env, capture_output=True, text=True)
    if r.returncode: sys.exit(r.stderr[-1500:])
    return open(os.path.join(d, 'PERS.DAT'), 'rb').read()
with tempfile.TemporaryDirectory() as tmp, ThreadPoolExecutor(4) as ex: corpos = list(ex.map(lambda i: roda(i, tmp), range(voltas)))
def abre(d):
    nb, nv, nt, tx = struct.unpack_from('<4I', d); o = 16 + nb * 128 - 0; tam = (len(d) - 16) and struct.calcsize('<19fi24s'); o = 16 + nb * tam
    v = np.frombuffer(d, 'u1', nv * 28, o).reshape(-1, 28); t = np.frombuffer(d, '<u2', nt * 4, o + nv * 28).reshape(-1, 4); e = (o + nv * 28 + nt * 8 + 15) & ~15; T = []
    for _ in range(tx): w, h = struct.unpack_from('<2H', d, e + 2); n = (16 + 64 + w * h // 2 + 15) & ~15; T.append(d[e:e + n]); e += n
    P = []
    for i in range(tx): f = t[t[:, 3] == i].copy(); a, b = int(f[:, :3].min()), int(f[:, :3].max()) + 1; f[:, :3] -= a; P.append((v[a:b], f))
    return d[16:o], nb, P, T
GEO = {}
for i, d in enumerate(corpos):
    ossos, nb, P, T = abre(d)
    for q in range(5): t, p = fila[q][i % len(fila[q])]; GEO[t, p] = P[{0: 2, 1: 3, 2: 5, 3: 6, 4: 7}[q]]
def fecha(b, n=2048): return b + b'\0' * (-len(b) % n)
# base: cabeca, cabelo e maos
bv, bt, nv = b'', [], 0
for j, q in enumerate((0, 1, 4)): v, f = P[q]; f = f.copy(); f[:, :3] += nv; f[:, 3] = j; bv += v.tobytes(); bt.append(f); nv += len(v)
bt = np.concatenate(bt); base = fecha(fecha(struct.pack('<4I', nb, nv, len(bt), 3) + ossos + bv + bt.astype('<u2').tobytes(), 16) + T[0] + T[1] + T[4])
# texturas das cores
d = open(os.path.join(g, 'pc', 'models', 'cdimages', 'playerped.rpf'), 'rb').read(); _, ts, n, _, enc = struct.unpack_from('<4s4I', d); toc = d[0x800:0x800 + ts]; toc = rage.aes(k, toc) if enc else toc; F = {}
for i in range(1, n):
    a, b, c, e = struct.unpack_from('<4I', toc, i * 16)
    if c & 0x80000000: continue
    res = (e & 0xc0000000) == 0xc0000000; off = c & 0x7fffff00 if res else c; o = n * 16 + a; F[toc[o:toc.index(b'\0', o)].decode('latin1').lower()] = d[off:off + (b if res else e & 0xbfffffff)]
pp = rage.Img(glob.glob(os.path.join(g, 'pc', '**', 'pedprops.img'), recursive=True)[0], k); TP = rage.texturas(rage.Rsc(pp.ler('player_p.wtd')))
def tex(t, p, c):
    lado = LADO[t]
    if t < 3: nome = sorted(x for x in F if x.startswith(f'{CH[t]}_diff_{p:03d}_{c}') and x.endswith('.wtd'))[0]; t_ = list(rage.texturas(rage.Rsc(F[nome])).values())[0]
    else: t_ = TP[f"p_{'head' if t == 3 else 'eyes'}_diff_{p:03d}_{c}"]
    im = X.encolhe(rage.decodifica(*t_[:3], t_[4], 256, t_[3]), lado, lado); im = np.concatenate([im[..., :3], np.full((lado, lado, 1), 255, 'u1')], 2); at, _ = X.paleta(im, 16)
    cores, ix = np.unique(at.reshape(-1, 4), axis=0, return_inverse=True); ix = ix.reshape(lado, lado).astype('u1'); pal = np.zeros((16, 4), 'u1'); pal[:len(cores)] = cores; pal[:, 3] = np.where(pal[:, 3] < 128, 0, 128)
    return fecha(struct.pack('<4H8x', 0, lado, lado, 0) + pal.tobytes() + (ix[:, ::2] | ix[:, 1::2] << 4).tobytes(), 16)
nit = sum(len(x[4]) for x in ITENS); cab = (16 + 64 * nit + 2047) & ~2047; out = b''; regs = []; ini = cab + len(base)
# calca que acompanha cada terno (nomes do jogo: onyx, obsidian, charcoal, carbon, slate, basalt, ash)
CONJ = {(5, 0): (2, 0), (5, 1): (2, 1), (5, 2): (2, 2), (11, 0): (2, 0), (11, 1): (4, 2), (11, 2): (4, 3), (12, 0): (2, 1), (12, 1): (2, 3), (12, 2): (2, 2), (12, 3): (2, 4), (13, 0): (2, 4), (13, 1): (2, 2), (13, 2): (4, 3)}
pos = {}; i = 0
for t, p, l, pr, nomes in ITENS:
    for c in range(len(nomes)): pos[t, p, c] = i; i += 1
for t, p, l, pr, nomes in ITENS:
    v, f = GEO[t, p]; f = f.copy(); f[:, 3] = 0; b = fecha(v.tobytes() + f.astype('<u2').tobytes(), 16); o0 = len(b); tx = [tex(t, p, chr(97 + c)) for c in range(len(nomes))]; b = fecha(b + b''.join(tx))
    for c, nm in enumerate(nomes): cj = pos[(1, *CONJ[p, c])] if t == 0 and (p, c) in CONJ else -1; regs.append(struct.pack('<4B5I2h36s', t, l, p, c, ini + len(out), len(v), len(f), o0 + c * len(tx[0]), len(b), pr, cj, nm.encode()[:35]))
    out += b
fim = fecha(b'PEC1' + struct.pack('<3I', nit, len(base), 0) + b''.join(regs)) + base + out
open(os.path.join(saida, 'PECAS.DAT'), 'wb').write(fim); print('PECAS.DAT', len(fim) // 1024, 'KB,', nit, 'itens, base', len(base) // 1024, 'KB')

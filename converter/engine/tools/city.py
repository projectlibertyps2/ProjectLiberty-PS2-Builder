"""Cidade simples permanente (camada extra, como os modelos de ilha do GTA III) -> CIDADE.DAT. Uso: city.py <pasta com MUNDO.IDX e MUNDO*.DAT> <saida> [cel em m]
Le a malha de longe de cada chunk (nada e alterado nos arquivos do mapa), junta os vertices numa grade grossa por bairro (4 x 4 chunks)
e grava cada bairro no formato de malha que a VU1 ja desenha, com uma parte por chunk: o jogo desenha so as partes dos chunks
que ainda nao tem nem a malha de longe nem o detalhe. A cor de cada vertice e a media da textura original vezes a luz assada.
CIDADE.DAT: u32 bairros, u32 0, 0, 0; textura TexD branca 8 x 8; por bairro {s16 ix, iy do centro (a parte j e relativa ao chunk ix - 2 + j % 4, iy - 2 + j / 4); f32 y0, y1; u32 inicio, tamanho comprimido, tamanho cru; u32 chunk[16]};
(cada malha vai comprimida no LZ do mapa: fica toda na RAM e o jogo abre so os bairros perto da camera)
depois as malhas: partes, lotes e vertices como em MUNDO*.DAT (posicao s16 x4, uv s16 x2, cor u16 de dia e de noite)."""
import os, random, struct, subprocess, sys, tempfile, numpy as np
_r = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'disc_layout.py'), encoding='utf-8').read(); exec(_r[_r.index('def lz4('):_r.index('def hilbert')])  # o mesmo LZ que o jogo descompacta
G = {'exe': apertaExe()}  # the packer that disc_layout.py builds: the city in the distance is packed the same way
pasta, saida = sys.argv[1:3]; CEL = float(sys.argv[3]) if len(sys.argv) > 3 else 10.0; AREA = float(sys.argv[4]) if len(sys.argv) > 4 else .9
I = open(os.path.join(pasta, 'MUNDO.IDX'), 'rb').read(); nch = struct.unpack_from('<I', I)[0]; T = struct.unpack_from('<I', I, 8)[0]
F = [open(os.path.join(pasta, f'MUNDO{k}.DAT'), 'rb') for k in range(4) if os.path.exists(os.path.join(pasta, f'MUNDO{k}.DAT'))]
media = {}  # textura -> cor media (r, g, b)
def tex_media(b):
    tid, w, h = struct.unpack_from('<3H', b); pal = np.frombuffer(b, 'u1', 64, 16).reshape(16, 4)[:, :3].astype(float); px = np.frombuffer(b, 'u1', w * h // 2, 80)
    n = np.bincount(px & 15, minlength=16) + np.bincount(px >> 4, minlength=16); return (pal * n[:, None]).sum(0) / max(n.sum(), 1)
def chunk(c):
    """triangulos da malha de longe (ou do detalhe, se nao houver) em metros do mundo, com cor"""
    ix, iy, y0 = struct.unpack_from('<2hf', I, 32 + 64 * c); b4 = struct.unpack_from('<f', I, 40 + 64 * c + 16)[0]
    for k in (1, 0):
        s, t, g, nl, np_ = struct.unpack_from('<3I2H', I, 64 + 64 * c + 16 * k)
        if nl: break
    else: return None
    f = F[s // 976000]; f.seek(s % 976000 * 2048); d = f.read(t)
    n = struct.unpack_from('<I', d, g)[0]; o = g + 16
    for _ in range(n):
        tid, w, h = struct.unpack_from('<3H', d, o); z = (80 + w * h // 2 + 15) & ~15
        if tid not in media: media[tid] = tex_media(d[o:o + z])
        o += z
    sy = 64 if b4 - y0 > 254 else 128; P_, C_ = [], []
    for p in range(np_):
        tex, fl, ini, nlo, uv = struct.unpack_from('<2H2If', d, 16 * p)
        if fl & 6: continue  # luzes de janela que acendem de noite: fora
        cor = media.get(tex, np.array([120., 120., 120.]))
        for l in range(ini, ini + nlo):
            off, nv = struct.unpack_from('<2I', d, 16 * np_ + 32 * l + 24); nv -= nv % 3
            if nv <= 0: continue
            q = np.frombuffer(d, '<i2', nv * 4, off).reshape(-1, 4)[:, :3].astype(float)
            pos = np.column_stack([ix * T + q[:, 0] / 512, y0 + q[:, 1] / sy, -iy * T + q[:, 2] / 512])
            a = off + ((nv * 8 + 15) & ~15) + ((nv * 4 + 15) & ~15); luz = np.frombuffer(d, '<u2', nv, a).astype(int)
            lz = np.column_stack([luz & 31, luz >> 5 & 31, luz >> 10 & 31]) / 16.0
            P_.append(pos); C_.append(np.clip(lz * cor, 0, 255))
    if not P_: return None
    return np.concatenate(P_), np.concatenate(C_)
pad = lambda b: b + b'\0' * (-len(b) % 16)
def malha_bairro(tris_por_chunk, ixc, iyc):
    """partes (uma por chunk, na ordem) e lotes de 26 triangulos; posicoes relativas ao chunk do centro"""
    todos = [p for p, c in tris_por_chunk if p is not None and len(p)]
    if not todos: return None
    allp = np.concatenate(todos); y0 = float(np.floor(allp[:, 1].min())); y1 = float(np.ceil(allp[:, 1].max())); sy = 64 if y1 - y0 > 254 else 128
    Pa, Lo, Da, nd = [], [], [], 0
    for j_, (P, C) in enumerate(tris_por_chunk):
        ixc_, iyc_ = ixc - 2 + j_ % 4, iyc - 2 + j_ // 4  # cada chunk relativo ao proprio canto (como no mapa): 64 m de alcance, sobra para quem passa da borda
        l0 = len(Lo)
        if P is not None and len(P):
            q = np.column_stack([(P[:, 0] - ixc_ * T) * 512, (P[:, 1] - y0) * sy, (P[:, 2] + iyc_ * T) * 512]).round()
            fora = (np.abs(q) > 32700).any(1).reshape(-1, 3).any(1).repeat(3)  # triangulo que passa da borda do bairro: sai inteiro (cortar a coordenada esticava a forma)
            q = q[~fora].astype('<i2'); C = C[~fora]
            c5 = np.clip(np.round(C / 255 * 16), 0, 31).astype(int); dia = (c5[:, 0] | c5[:, 1] << 5 | c5[:, 2] << 10 | 0x8000).astype('<u2')
            cn = np.clip(np.round(c5 * .45), 0, 31).astype(int); noite = (cn[:, 0] | cn[:, 1] << 5 | cn[:, 2] << 10 | 0x8000).astype('<u2')
            for i in range(0, len(q), 78):
                p_ = q[i:i + 78]; lo_, hi_ = p_.min(0).astype(float), p_.max(0).astype(float); nv = len(p_)
                Lo.append((*((lo_ + hi_) / 2), *((hi_ - lo_) / 2 + 1), nd, nv))
                b = pad(np.column_stack([p_, np.zeros(nv, 'i2')]).astype('<i2').tobytes()) + pad(np.zeros(nv * 2, '<i2').tobytes()) + pad(dia[i:i + 78].tobytes()) + pad(noite[i:i + 78].tobytes())
                Da.append(b); nd += len(b)
        Pa.append((0, 0, l0, len(Lo) - l0, 1.0))
    cab_ = 16 * len(Pa) + 32 * len(Lo)
    m = b''.join(struct.pack('<2H2If', *p_) for p_ in Pa) + b''.join(struct.pack('<6f2I', *l[:6], l[6] + cab_, l[7]) for l in Lo) + b''.join(Da)
    return y0, y1, m
def simplifica(P, C, cel):
    """agrupamento de vertices numa grade: cada celula vira um vertice (media); somem os triangulos que encolhem a uma linha"""
    k = np.floor(P / [cel, cel * .6, cel]).astype(np.int64); chave = (k[:, 0] + 100000) * 10**10 + (k[:, 1] + 1000) * 10**5 + (k[:, 2] + 100000)
    u, inv = np.unique(chave, return_inverse=True); inv = inv.ravel()
    soma = np.zeros((len(u), 3)); np.add.at(soma, inv, P); cnt = np.bincount(inv, minlength=len(u))[:, None]; rep = soma / cnt
    ku = np.zeros((len(u), 3)); ku[inv] = k  # celula de cada grupo
    rep[:, 0] = (ku[:, 0] + .5) * cel; rep[:, 2] = (ku[:, 2] + .5) * cel  # x e z no centro da celula: topo e base da mesma fachada ficam na mesma vertical (a media entortava as paredes em placas inclinadas); so a altura e a media
    cs = np.zeros((len(u), 3)); np.add.at(cs, inv, C); cr = cs / cnt
    t = inv.reshape(-1, 3); ok = (t[:, 0] != t[:, 1]) & (t[:, 1] != t[:, 2]) & (t[:, 0] != t[:, 2]); t = t[ok]
    if not len(t): return None, None
    s = np.sort(t, 1); _, um = np.unique(s, axis=0, return_index=True); t = t[np.sort(um)]
    v = rep[t]; ar = np.linalg.norm(np.cross(v[:, 1] - v[:, 0], v[:, 2] - v[:, 0]), axis=1) / 2; t = t[ar > cel * cel * AREA]  # so as superficies grandes (chao, fachadas, telhados): o miudo nao se ve de longe
    if not len(t): return None, None
    return rep[t].reshape(-1, 3), cr[t].reshape(-1, 3)
# bairros de 4 x 4 chunks
pos = {}
for c in range(nch):
    ix, iy = struct.unpack_from('<2h', I, 32 + 64 * c); pos[c] = (ix, iy)
bairros = {}
for c, (ix, iy) in pos.items(): bairros.setdefault((ix >> 2, iy >> 2), []).append(c)
cab, blob, ntri = b'', b'', 0
LIM = int(os.environ.get('CIDADE_LIM', '0'))
for nb, ((bx, by), cs) in enumerate(sorted(bairros.items())):
    if LIM and nb >= LIM: break
    ixc, iyc = bx * 4 + 2, by * 4 + 2; lista, chunks = [], []
    dados = {c: chunk(c) for c in cs}
    for j in range(16):
        ix, iy = bx * 4 + j % 4, by * 4 + j // 4; c = next((q for q in cs if pos[q] == (ix, iy)), None); chunks.append(c if c is not None else 0xFFFFFFFF)
        if c is None or dados[c] is None: lista.append((None, None)); continue
        P, C = dados[c]
        if os.environ.get('CIDADE_SO_CHAO', '1') == '1':  # so o chao e o que fica ate 8 m dele: evita o vazio sem desenhar placas no ceu (o alto dos predios vem pela malha de longe)
            ys = P[:, 1].reshape(-1, 3); chao_ = np.percentile(ys.min(1), 10); ok_ = (ys.max(1) < chao_ + 8).repeat(3); P, C = P[ok_], C[ok_]
            if not len(P): lista.append((None, None)); continue
        P2, C2 = simplifica(P, C, CEL); lista.append((P2, C2)); ntri += 0 if P2 is None else len(P2) // 3
    r = malha_bairro(lista, ixc, iyc)
    if r is None: continue
    y0, y1, m = r; mc = pack(m); cab += struct.pack('<2h2f3I16I', ixc, iyc, y0, y1, len(blob), len(mc), len(m), *chunks); blob += pad(mc)
    if nb % 100 == 0: print(f'  bairro {nb}/{len(bairros)}: {ntri} triangulos, {len(blob) // 1024} KB', flush=True)
branca = struct.pack('<4H8x', 0, 8, 8, 0) + bytes([255, 255, 255, 128] * 16) + bytes(32); branca += b'\0' * (-len(branca) % 16)
n = len(cab) // struct.calcsize('<2h2f3I16I')
out = struct.pack('<4I', n, 0, 0, 0) + branca + cab; out = pad(out) + blob
import city_tiles; out = city_tiles.tiles(out)  # r87: blocos de 512 m, para o jogo guardar so os que estao por perto
open(os.path.join(saida, 'CIDADE.DAT'), 'wb').write(out)
print(f'CIDADE.DAT {len(out) // 1024} KB: {n} bairros, {ntri} triangulos (grade de {CEL} m)')

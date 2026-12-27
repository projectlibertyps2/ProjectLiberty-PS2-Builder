"""Formato neutro Redux -> arquivos do programa nativo, por regioes (cidade inteira ou um pedaco).
Uso: export_map.py [--centro x,y --raio m] [--saida pasta] [--processos n]
MUNDO.IDX: cabecalho 8i (nchunks, ntex, chunk_m, ix0, iy0, nx, ny, 0); chunks {i16 ix, iy; f32 ymin; f32 caixa[6]; {u32 setor, tam, geo, nlotes | npartes << 16} x2 (hd, lod)}
MUNDO0.DAT, MUNDO1.DAT...: um espaco continuo de setores, 976000 por arquivo, sem malha partida entre dois. Cada malha alinhada a 2048: partes {u16 tex, flags; u32 lote0, nlotes; f32 uvesc}; lotes {f32 centro[3], meio[3]; u32 off, nvert}; dados por lote, cada fluxo alinhado a 16
  (pos i16 x4, uv i16 x2, cor de dia RGBA5551, cor de noite RGBA5551); em 'geo': u32 ntex e, alinhadas a 16, {u16 id, w, h, 0; 8 bytes; paleta RGBA 64 bytes; pixels de 4 bits}.
flags: 1 recorte, 2 brilho, 4 so de noite, 8 semaforo (bits 4-5: 0 vermelho, 1 amarelo, 2 verde; bit 6: eixo leste-oeste). x,z em 1/512 m desde o canto do chunk; y em 1/128 m desde ymin (1/64 se a caixa do chunk passa de 254 m). Eixos do PS2: x, altura, -y do jogo, com origem em ORIGEM."""
import argparse, collections, functools, json, math, multiprocessing as mp, os, struct, sys
AQUI = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, os.path.join(AQUI, '..', '..'))
import numpy as np
from read import png
from progress import Progresso, RAIZ
from reduce.texture import paleta
from export.common import A, corta, ilumina, junta, normais, rot, subdivide
B = os.path.join(RAIZ, 'builds', 'redux'); S = os.path.join(B, 'redux'); ORIGEM = (-150., 575.); T = float(A['chunk_m']); REG = 8; LOTE = 26; G = {}
def inicia(inst, luzes, agua, pais): G.update(i=inst, l=luzes, a=agua, p=pais, m=[], im={})
@functools.lru_cache(700)
def modelo(n):
    z = np.load(os.path.join(S, 'modelos', n + '.npz')); me = json.loads(z['meta'].tobytes()); V, K = [], []
    for g in me['lods'][0]:
        m = me['mats'][g['mat']]; k = (m['tex'] or '_branco', bool(m['alfa']), bool(m.get('luz')) and not (m['nome'] or '').startswith('bm_traff'))  # lente de semaforo: quem acende e o brilho da vez
        if k not in G['im']: G['im'][k] = len(G['m']); G['m'].append(k)
        t = z[f"{g['g']}_tri"]; V.append(np.concatenate([z[f"{g['g']}_pos"][t], z[f"{g['g']}_uv"][t]], 2).astype('f4')); K.append(np.full(len(t), G['im'][k]))
    return np.concatenate(V), np.concatenate(K)
def tex(n):
    if n == '_branco': im = np.full((8, 8, 4), 255, 'u1')
    elif n == '_brilho': y, x = np.mgrid[0:32, 0:32] - 15.5; im = np.full((32, 32, 4), 255, 'u1'); im[..., 3] = np.round(np.clip(1 - np.hypot(x, y) / 15.5, 0, 1) ** 1.7 * 15) * 17
    elif n == '_agua':
        y, x = np.mgrid[0:64, 0:64] * 2 * np.pi / 64; h = sum(np.sin(a * x + b * y + c) for a, b, c in ((1, 2, 0), (3, -1, 1), (-2, 4, 2), (5, 3, 4), (4, -6, 3), (7, 1, 5))); h = np.round((h - h.min()) / np.ptp(h) * 15) / 15; im = np.concatenate([(np.array([34, 52, 62]) + h[..., None] ** 2 * [34, 40, 40]), np.full((64, 64, 1), 255)], 2).astype('u1')
    else: im = png.le(os.path.join(S, 'texturas', n + '.png'))
    if im.shape[2] == 3: im = np.concatenate([im, np.full(im.shape[:2] + (1,), 255, 'u1')], 2)
    h, w = im.shape[:2]; pal, ix = np.unique(im.reshape(-1, 4), axis=0, return_inverse=True)
    if len(pal) > 16: im, _ = paleta(im, 16); pal, ix = np.unique(im.reshape(-1, 4), axis=0, return_inverse=True)
    ix = ix.reshape(h, w).astype('u1'); p = np.zeros((16, 4), 'u1'); p[:len(pal)] = pal; p[:, 3] = (p[:, 3].astype('u2') + 1) // 2; d = struct.pack('<4H8x', 0, w, h, 0) + p.tobytes() + (ix[:, ::2] | ix[:, 1::2] << 4).tobytes(); return d + b'\0' * (-len(d) % 16)
SETP = 976000  # setores por arquivo MUNDOn.DAT (menos de 2 GB cada)
def cor5(c): c = np.clip(np.round(np.nan_to_num(c) * 16), 0, 31).astype('<u2'); return c[:, 0] | c[:, 1] << 5 | c[:, 2] << 10 | 0x8000  # o VIF abre como c*8, com 128 = cor cheia
def malha(V, K, FL, dia, noite, ix, iy, y0, ey):
    """V (t,3,5) ja nos eixos do PS2; K material; FL flags. -> (bytes da geometria, nomes das texturas, nlotes, npartes)"""
    X = np.zeros((len(V) * 3, 4), '<i2'); p = V[..., :3].reshape(-1, 3)
    for e, o, f in ((0, ix * T, 512), (1, y0, ey), (2, -iy * T, 512)): X[:, e] = np.clip(np.round((p[:, e] - o) * f), -32767, 32767)
    C = [cor5(c) for c in (dia, noite)]; ch = FL * 100000 + K; P, L, D, nomes = [], [], [], []; nd = 0; ce = V[..., :3].mean(1)
    for q0 in sorted(np.unique(ch).tolist()):
        it = np.flatnonzero(ch == q0); nome = G['m'][q0 % 100000][0]; u = np.clip(V[it][..., 3:].reshape(-1, 2), -64, 64); esc = max(float(np.abs(u).max()), 1.) / 32000; U = np.round(u / esc).astype('<i2'); pilha, fo = [np.arange(len(it))], []
        while pilha:
            q = pilha.pop()
            if len(q) <= LOTE: fo.append(q); continue
            c = ce[it[q]]; o = q[np.argsort(c[:, np.ptp(c, 0).argmax()], kind='stable')]; m = max(LOTE, (len(q) // 2 + LOTE - 1) // LOTE * LOTE); m = m if m < len(q) else LOTE; pilha += [o[m:], o[:m]]
        if nome not in nomes: nomes.append(nome)
        P.append(struct.pack('<2H2If', nomes.index(nome), q0 // 100000, len(L), len(fo), esc))
        for q in fo:
            v = (q[:, None] * 3 + np.arange(3)).ravel(); g = (it[q][:, None] * 3 + np.arange(3)).ravel(); lo, hi = X[g, :3].min(0).astype('f4'), X[g, :3].max(0).astype('f4'); L.append((*((lo + hi) / 2), *((hi - lo) / 2), nd, len(g)))
            for y in (X[g], U[v], C[0][g], C[1][g]): y = y.tobytes(); y += b'\0' * (-len(y) % 16); D.append(y); nd += len(y)
    base = 16 * len(P) + 32 * len(L); return b''.join(P) + b''.join(struct.pack('<6f2I', *l[:6], l[6] + base, l[7]) for l in L) + b''.join(D), nomes, len(L), len(P)
def mat(k):
    if k not in G['im']: G['im'][k] = len(G['m']); G['m'].append(k)
    return G['im'][k]
def regiao(r):
    """Devolve (r, arquivo temporario, [(ix, iy, y0, caixa, {hd|lod: (off, tam, nomes, nl, np)})], falhas)."""
    rx, ry = r; R = REG * T; x0, y0r = rx * R, ry * R; I, falhas = G['i'], []; so = {'hd': [], 'lod': []}; ps, ra = I['pos'], I['raio']; per = np.flatnonzero((np.maximum(np.abs(ps[:, 0] - x0 - R / 2), np.abs(ps[:, 1] - y0r - R / 2)) < R / 2 + ra))
    def apara(v, k):  # so o que toca a regiao, cortado nas bordas dela
        d = (v[..., 0].min(1) < x0 + R) & (v[..., 0].max(1) > x0) & (v[..., 1].min(1) < y0r + R) & (v[..., 1].max(1) > y0r); return v[d], k[d]
    def poe(v, k, f, onde):
        v, k = apara(v, k)
        if not len(v): return
        for e, o in ((0, x0), (1, y0r)):
            if np.ptp(v[..., e]) > R: v = v.copy(); v[..., e] -= o; v, k = corta(v, k, e, R); v[..., e] += o; v, k = apara(v, k)
        for w in onde: so[w].append((v, k, np.full(len(v), f)))
    for i in per:
        n = I['nome'][i]; fo, dist, nt = I['folha'][i], I['dist'][i], I['noite'][i]; onde = (['hd'] if fo else []) + (['lod'] if i in G['p'] or fo and I['pai'][i] < 0 and dist >= A['lod_dist_min_m'] else [])
        if not onde: continue
        try: v, k = modelo(n)
        except Exception as e: falhas.append(f'{n}: {e!r}'); continue
        w = np.empty(v.shape, 'f8'); w[..., :3] = v[..., :3] @ rot(I['quat'][i]).T + ps[i]; w[..., 3:] = v[..., 3:]; poe(w, k, 4 if nt else 0, onde)
    ag = mat(('_agua', False, False))
    for q in G['a']:
        q = np.array(q) - [*ORIGEM, 0]; v = np.zeros((2, 3, 5)); v[0, :, :3], v[1, :, :3] = q[[0, 1, 2]], q[[1, 3, 2]]; v[..., 3:] = v[..., :2] / 12; v = v[np.linalg.norm(np.cross(v[:, 1, :3] - v[:, 0, :3], v[:, 2, :3] - v[:, 0, :3]), axis=1) > .01]; poe(v, np.full(len(v), ag), 0, ['hd', 'lod'])
    S0 = collections.defaultdict(dict); Z = G['l']; Z = Z[(Z[:, 0] > x0 - 31) & (Z[:, 0] < x0 + R + 31) & (Z[:, 1] > y0r - 31) & (Z[:, 1] < y0r + R + 31)]; tmp = os.path.join(B, f'_r{rx}_{ry}.tmp'); pos = 0
    with open(tmp, 'wb') as fp:
        for w in ('hd', 'lod'):
            if not so[w]: continue
            v, k, f = (np.concatenate([x[j] for x in so[w]]) for j in range(3)); k = k + f.astype('i8') * 1000000; v, k = corta(*corta(v, k, 0, T), 1, T)
            if w == 'hd': v, k = subdivide(v, k, Z, A['luz_aresta_m'])
            ce = v[..., :2].mean(1); d = (ce[:, 0] > x0) & (ce[:, 0] < x0 + R) & (ce[:, 1] > y0r) & (ce[:, 1] < y0r + R); v, k, ce = v[d], k[d], ce[d]; f, k = k // 1000000, k % 1000000; cel = np.floor(ce / T).astype(int); N = normais(v); v[..., 3:] -= np.floor(v[..., 3:].min(1))[:, None]
            ma = np.array([1 if m[1] else 0 for m in G['m']]); lu = np.array([m[2] for m in G['m']]); f = f + ma[k]; s = np.lexsort((cel[:, 1], cel[:, 0])); _, ini = np.unique(cel[s], axis=0, return_index=True)
            for a, b in zip(sorted(ini), [*sorted(ini)[1:], len(s)]):
                q = s[a:b]; c = tuple(cel[q[0]].tolist()); V, K, F, n3 = v[q], k[q], f[q], np.repeat(N[q], 3, 0); p = V[..., :3].reshape(-1, 3); lo, hi = p.min(0), p.max(0); lz = Z[(np.maximum(np.maximum(lo - Z[:, :3], Z[:, :3] - hi), 0) ** 2).sum(1) < Z[:, 6] ** 2]
                dia = np.repeat((.6 + .4 * np.clip(n3 @ np.array([.45, -.35, .82]), 0, 1))[:, None], 3, 1); nt = ilumina(p, n3, lz[lz[:, 12] < 0]); nt[np.repeat(lu[K] | (F & 4 > 0), 3)] = .95; W = np.empty(V.shape); W[..., 0], W[..., 1], W[..., 2], W[..., 3:] = V[..., 0], V[..., 2], -V[..., 1], V[..., 3:]
                L = Z[(np.floor(Z[:, :2] / T) == c).all(1)]
                if len(L):  # brilho das lampadas: dois retangulos cruzados (no LOD, um so a cada luz forte)
                    sm = L[:, 12] >= 0; r0 = np.where(sm, A['semaforo_m'], A['corona_m'])[:, None, None] / 2; L = L.copy(); L[sm, :3] += L[sm, 8:11] * .12; q4 = np.array([[-1, -1], [1, -1], [1, 1], [-1, -1], [1, 1], [-1, 1]]); z0 = 0 * q4[:, 0]; qd = np.concatenate([np.column_stack([q4[:, 0], q4[:, 1], z0]), np.column_stack([z0, q4[:, 1], q4[:, 0]])])[None] * r0; g = np.zeros((len(L) * 4, 3, 5)); g[..., :3] = (np.column_stack([L[:, 0], L[:, 2], -L[:, 1]])[:, None] + qd).reshape(-1, 3, 3); g[..., 3:] = np.tile(np.concatenate([q4, q4]) / 2 + .5, (len(L), 1)).reshape(-1, 3, 2); cl = np.repeat(L[:, 3:6], 12, 0); W = np.concatenate([W, g]); K = np.concatenate([K, np.full(len(g), mat(('_brilho', True, True)))]); F = np.concatenate([F, np.repeat(np.where(sm, 2 + 8 + 16 * np.maximum(L[:, 12], 0), 6).astype(F.dtype), 4)]); dia, nt = np.concatenate([dia, cl]), np.concatenate([nt, cl])
                S0[c].setdefault('y', float(np.floor(lo[2]))); S0[c]['y'] = min(S0[c]['y'], float(np.floor(lo[2]))); bx = [lo[0], lo[2], -hi[1], hi[0], hi[2], -lo[1]]; o = S0[c].get('b', bx); S0[c]['b'] = [*np.minimum(o[:3], bx[:3]), *np.maximum(o[3:], bx[3:])]; S0[c][w] = (W, K, F, dia, nt)
        out = []
        for c, d in S0.items():
            e = {}
            for w in ('hd', 'lod'):
                if w in d: g, no, nl, npa = malha(*d[w], *c, d['y'], 64 if np.float32(d['b'][4]) - np.float32(d['y']) > 254 else 128); fp.write(g); e[w] = (pos, len(g), no, nl, npa); pos += len(g)
            out.append((*c, d['y'], [float(x) for x in d['b']], e))
    return r, tmp, out, falhas
def semaforo(r, l, d):
    """-1 = luz comum; senao cor (0 vermelho, 1 amarelo, 2 verde) + 4 se aponta no eixo leste-oeste."""
    if r.get('ide') != 'traffic' or not l['dir'] or l['cor'][2] > 60: return -1
    return (2 if l['cor'][0] < 100 else 1 if l['cor'][1] > 60 else 0) + (4 if abs(d[0]) > abs(d[1]) else 0)
def main():
    a = argparse.ArgumentParser(); a.add_argument('--centro'); a.add_argument('--raio', type=float, default=0); a.add_argument('--saida', default='nativo'); a.add_argument('--processos', type=int, default=6); a = a.parse_args(); O = os.path.join(B, a.saida); os.makedirs(O, exist_ok=True); P = Progresso('tudo' if not a.centro else 'chunks')
    I = json.load(open(os.path.join(S, 'instancias.json'))); LZ = json.load(open(os.path.join(B, 'cru', 'luzes.json'))); ag = json.load(open(os.path.join(B, 'cru', 'agua.json'))); cx, cy = map(float, a.centro.split(',')) if a.centro else (0, 0); tem = {f[:-4] for f in os.listdir(os.path.join(S, 'modelos'))}
    per = lambda r, e: not a.centro or max(abs(r['pos'][0] - cx), abs(r['pos'][1] - cy)) < a.raio + e; luzes = []
    for r in I:
        if r['folha'] and r['nome'] in LZ and per(r, 40) and (not r['motivo'] or r['motivo'].startswith('redux') or r['motivo'] == 'objeto noturno'): M = rot(r['quat']); luzes += [[*(M @ l['pos'] + np.array(r['pos']) - [*ORIGEM, 0]), *(np.array(l['cor']) / 255), min(l['alcance'], 30), l['forca'], *((M @ l['dir']) if l['dir'] else (0, 0, 0)), l['cone'] or 60, semaforo(r, l, M @ (l['dir'] or [0, 0, 0]))] for l in LZ[r['nome']] if l['alcance'] > 2]
    luzes = np.array(luzes); _, u = np.unique(np.round(luzes[:, :3] / np.where(luzes[:, 12:] >= 0, .1, .7)), axis=0, return_index=True); luzes = luzes[np.sort(u)]; pais = {r['pai'] for r in I if r['folha'] and r['pai'] >= 0}; us = [(j, r) for j, r in enumerate(I) if r['motivo'] in (None, 'objeto noturno') and r['nome'] in tem and per(r, 700)]; novo = {j: n for n, (j, _) in enumerate(us)}; no = sorted({r['nome'] for _, r in us}); P.etapa('medindo modelos', len(no), 0, 5); raio = {}
    with mp.Pool(a.processos) as pool:
        for n, x in zip(no, pool.imap(medida, no, 64)): raio[n] = x; P.passo()
    inst = dict(nome=[r['nome'] for _, r in us], pos=np.array([r['pos'] for _, r in us]) - [*ORIGEM, 0], quat=[r['quat'] for _, r in us], folha=[r['folha'] for _, r in us], pai=[r['pai'] for _, r in us], dist=[r['dist'] for _, r in us], noite=[r['motivo'] is not None for _, r in us], raio=np.array([raio[r['nome']] for _, r in us])); ps = inst['pos']; R = REG * T
    # regioes com alguma peca (agua so onde ha cidade por perto)
    if a.centro: lo, hi = (np.array([cx, cy]) - ORIGEM - a.raio) / R, (np.array([cx, cy]) - ORIGEM + a.raio) / R
    else: lo, hi = ps[:, :2].min(0) / R, ps[:, :2].max(0) / R
    oc = {tuple(x) for x in np.floor(ps[:, :2] / R).astype(int)}; tar = [(x, y) for x in range(math.floor(lo[0]), math.ceil(hi[0])) for y in range(math.floor(lo[1]), math.ceil(hi[1])) if any((x + i, y + j) in oc for i in (-1, 0, 1) for j in (-1, 0, 1))]; P.etapa('regioes da cidade', len(tar), 5, 85); res, falhas = [], []
    with mp.Pool(a.processos, inicia, (inst, luzes, ag, {novo[p] for p in pais if p in novo}), maxtasksperchild=12) as pool:
        for r, t, o, f in pool.imap_unordered(regiao, sorted(tar)): res.append((r, t, o)); falhas += f; P.passo(); [P.erro(x) for x in f[:3]]
    res.sort(); nomes = sorted({n for _, _, o in res for c in o for e in c[4].values() for n in e[2]}); ids = {n: i for i, n in enumerate(nomes)}; P.etapa('texturas', len(nomes), 85, 90); TX = {}
    with mp.Pool(a.processos) as pool:
        for n, d in zip(nomes, pool.imap(tex, nomes, 32)): TX[n] = struct.pack('<H', ids[n]) + d[2:]; P.passo()
    ch = []; st = collections.defaultdict(list); P.etapa('gravando a cidade', sum(len(o) for _, _, o in res), 90, 99)
    for x in os.listdir(O):
        if x.startswith('MUNDO'): os.remove(os.path.join(O, x))
    f = open(os.path.join(O, 'MUNDO0.DAT'), 'wb'); np_ = 0
    if True:
        for _, t, o in res:
            D = open(t, 'rb').read()
            Q = {}; blo = lambda c: (c[0] // 4, c[1] // 4)  # no disco: os LODs de cada bloco de 4x4 chunks colados (uma leitura so), depois os detalhes dele
            for ix, iy, w, e in sorted(((c[0], c[1], w, c[4]) for c in o for w in ('lod', 'hd')), key=lambda v: (blo(v), v[2] == 'hd', v[1], v[0])):
                if True:
                    q = Q[ix, iy, w] = []
                    if w not in e: q += [0] * 4; continue
                    off, tam, no, nl, npa = e[w]; g = bytearray(D[off:off + tam])
                    for j in range(npa): struct.pack_into('<H', g, 16 * j, ids[no[struct.unpack_from('<H', g, 16 * j)[0]]])
                    d = bytes(g) + struct.pack('<I12x', len(no)) + b''.join(TX[n] for n in no); assert f.tell() % 2048 == 0 and nl < 65536
                    if f.tell() + len(d) + 2048 > SETP * 2048: f.write(b'\0' * (SETP * 2048 - f.tell())); f.close(); np_ += 1; f = open(os.path.join(O, f'MUNDO{np_}.DAT'), 'wb')
                    q += [np_ * SETP + f.tell() // 2048, len(d), tam, nl | npa << 16]; f.write(d); f.write(b'\0' * (-f.tell() % 2048)); st[w].append((tam, ix, iy))
            for ix, iy, y0, b, e in o: ch.append((iy, ix, struct.pack('<2h7f8I', ix, iy, y0, *b, *Q[ix, iy, 'hd'], *Q[ix, iy, 'lod']))); P.passo()
            os.remove(t)
        fim = np_ * SETP * 2048 + f.tell(); f.close()
    ch.sort(); X = [c[1] for c in ch]; Y = [c[0] for c in ch]; open(os.path.join(O, 'MUNDO.IDX'), 'wb').write(struct.pack('<8i', len(ch), len(nomes), int(T), min(X), min(Y), max(X) - min(X) + 1, max(Y) - min(Y) + 1, 0) + b''.join(c[2] for c in ch)); P.fim(99)
    print(len(ch), 'chunks', len(nomes), 'texturas', len(luzes), 'luzes', f'{fim / 1e6:.0f} MB', 'falhas', len(falhas), falhas[:3])
    for w in st: s = sorted(st[w], reverse=True); print(w, 'media KB', sum(x[0] for x in s) // len(s) // 1024, 'piores', [(x[0] // 1024, x[1:]) for x in s[:6]])
def medida(n):
    z = np.load(os.path.join(S, 'modelos', n + '.npz')); return max((float(np.abs(z[k]).max()) * 1.74 for k in z.files if k.endswith('_pos') and z[k].size), default=0.)
if __name__ == '__main__': main()

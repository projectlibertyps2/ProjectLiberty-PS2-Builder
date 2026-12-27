"""Fachadas das salas com vitrine (hospitais, Perseus e MODO). No jogo original o vao da fachada mostra a sala por dentro; no mapa reduzido ele ficou vazio e a parede em volta,
com triangulos trocados e sem letreiro. Aqui: (1) APAGA.DAT diz ao motor quais triangulos do detalhe saem (o mapa no disco nao muda); (2) a parede original entra no lugar, no EXTRA;
(3) atras do vao entra uma caixa com a imagem da propria sala (INTn.DAT, com a luz assada) em cada face, vista da porta, e as portas e caixilhos originais (molduras.npz, tools/frames.py). Uso: storefronts.py <EXTRA de entrada> <run> <builds/redux> <molduras.npz>   (le EXTRA.DAT/IDX da 1a pasta, grava na 2a)"""
import json, math, os, re, struct, sys, zlib, numpy as np
RX = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'tools', 'redux'); sys.path += [os.path.join(RX, 'read'), os.path.join(RX, 'reduce')]; import png, texture as X, disc_layout as RZ
ent, run, REDUX, MOLD = sys.argv[1:5]; MO = np.load(MOLD); L_ = lambda a, p=run: open(os.path.join(p, a), 'rb').read()
# sala: meia largura, altura, frente e fundo da caixa da parede; meia largura e altura do vao; meia largura, fundo e altura da caixa
SITIO = {6: (5.6, 8.5, 4.5, -2.6, 2.2, 2.9, 3.4, 4.5, 3.2), 18: (7.2, 6.2, 2.2, -2.0, 4.6, 3.3, 5.6, 3.6, 3.6), 19: (7.6, 13.5, 2.2, -2.6, 6.2, 3.3, 6.6, 4.0, 3.6), 24: (15.0, 6.6, 3.0, -2.6, 12.9, 5.0, 13.0, 6.0, 5.5)}  # 24: hotel de Middle Park
d = RZ.G['I'] = L_('MUNDO.IDX'); nch, ntex, T = struct.unpack_from('<3i', d); CH = {}; ML = {}
for i in range(nch):
    ix, iy, y0, *b = struct.unpack_from('<2h7f', d, 32 + 64 * i); CH[ix, iy] = (i, y0, 64 if b[4] - y0 > 254 else 128); ML[i] = struct.unpack_from('<3I2H', d, 32 + 64 * i + 32)
def bloco(setor, n):
    q, r = divmod(setor, 976000); f = open(os.path.join(run, f'MUNDO{q}.DAT'), 'rb'); f.seek(r * 2048); return f.read(n)
def tris(base, np_, y0, ey, ox, oz):
    """todos os triangulos de uma malha: pos (mundo), uv, cor dia, cor noite, textura, posicao no bloco"""
    V, U, C, C2, X_, O = [], [], [], [], [], []
    for j in range(np_):
        tx, fl, ini, n, e = struct.unpack_from('<2H2If', base, 16 * j)
        for l in range(ini, ini + n):
            off, nv = struct.unpack_from('<2I', base, 16 * np_ + 32 * l + 24); nv -= nv % 3; qp, qu, qc = (nv * 8 + 15) & ~15, (nv * 4 + 15) & ~15, (nv * 2 + 15) & ~15
            if not nv or fl & 6: continue
            v = np.frombuffer(base, '<i2', nv * 4, off).reshape(-1, 4)[:, :3] / np.array([512, ey, 512.]) + [ox, y0, oz]; V.append(v.reshape(-1, 3, 3)); U.append((np.frombuffer(base, '<i2', nv * 2, off + qp) * e).reshape(-1, 3, 2))
            a = np.frombuffer(base, '<u2', nv, off + qp + qu); b = np.frombuffer(base, '<u2', nv, off + qp + qu + qc) if off + qp + qu + 2 * qc <= len(base) else a; C.append(a.reshape(-1, 3)); C2.append(b.reshape(-1, 3)); X_ += [tx] * (nv // 3); O += list(range(off, off + nv * 8, 24))
    return tuple(np.concatenate(x) if x else np.zeros((0, 3, 3)) for x in (V, U, C, C2)) + (np.array(X_), np.array(O))
e = L_('EXTRA.IDX', ent); cab, nx = struct.unpack_from('<2I', e); nt = cab & 0xFFFF; velhas = cab >> 16 & 1023; D = L_('EXTRA.DAT', ent); B = {}; fim = e[8 + 20 * nx:]
if fim.endswith(b'FACH'): sys.exit('fachadas ja postas')
for i in range(nx): c, s, t, gg, n = struct.unpack_from('<5I', e, 8 + 20 * i); B[c] = (D[s * 2048:s * 2048 + t], gg, n)
I_ = json.load(open(os.path.join(REDUX, 'cru', 'instancias.json'))); I_ = I_ if isinstance(I_, list) else next(v for v in I_.values() if isinstance(v, list))
pad = lambda b: b + b'\0' * (-len(b) % 16); texs, TXB = {}, {}; novos = {}; APAGA = {}; mudou = set(); SOL = set(); gir = [0, 0]; JUNTO = None
def tex(chave, im=None, bruto=None):
    if chave in texs: return texs[chave]
    i = ntex + 1200 + nt + len(texs); texs[chave] = i
    if bruto is not None: b = struct.pack('<H', i) + bruto[2:]
    else:
        h, w = im.shape[:2]; at, _ = X.paleta(im, 16); co, ix = np.unique(at.reshape(-1, 4), axis=0, return_inverse=True); ix = ix.reshape(h, w).astype('u1'); pal = np.zeros((16, 4), 'u1'); pal[:len(co)] = co; pal[:, 3] = np.where(pal[:, 3] < 128, 0, 128)
        b = struct.pack('<4H8x', i, w, h, 0) + pal.tobytes() + (ix[:, ::2] | ix[:, 1::2] << 4).tobytes()
    TXB[i] = pad(b); return i
def original(nome, area):
    a = png.le(os.path.join(REDUX, 'cru', 'texturas', nome + '.png')); a = a[0] if isinstance(a, tuple) else a; h, w = a.shape[:2]; g_ = 128 if area > 3 else 64; W, H = (128, 64) if w >= 4 * h or w == 2 * h and 1.5 < area < 12 else (g_, g_);  # o motor aceita ate 128
    W, H = min(W, w), min(H, h)
    if a.shape[2] == 3: a = np.concatenate([a, np.full((h, w, 1), 255, 'u1')], 2)
    a = a[:h // H * H, :w // W * W].reshape(H, h // H, W, w // W, 4).astype(float).mean((1, 3)).astype('u1'); a[..., 3] = np.where(a[..., 3] < 100, 0, 255); return a
def poe(t, uv, cd, cn, tx):
    ce = t.mean(1); cel = np.column_stack([np.floor(ce[:, 0] / T), np.floor(-ce[:, 2] / T)]).astype(int)
    if JUNTO: cel[:] = JUNTO  # hotel: o pedaco de tras tem a cobertura do predio (800 KB) e quase nunca carrega; vai tudo no pedaco da calcada
    for c in np.unique(cel, axis=0).tolist():
        s = (cel == c).all(1)
        if tuple(c) in CH: novos.setdefault(tuple(c), {}).setdefault(tx, []).append((t[s], uv[s], cd[s], cn[s]))
def decod(t):
    w, h = struct.unpack_from('<2H', t, 2); pal = np.frombuffer(t, 'u1', 64, 16).reshape(16, 4); x = np.frombuffer(t, 'u1', w * h // 2, 80); ix = np.stack([x & 15, x >> 4], 1).reshape(h, w); return pal[ix]
def foto(p, U, C, X_, PX, olho, k0, eu, ev, tw_, th_):
    """a sala vista de 'olho' atraves do retangulo k0 + u eu + v ev: zbuffer com textura e luz assada"""
    Mi = np.linalg.inv(np.array([eu, ev, k0 - olho]))  # ponto - olho = a eu + b ev + c (k0 - olho) -> u = a / c, v = b / c
    Q = (p - olho) @ Mi; Z = np.full((th_, tw_), 1e9); im = np.zeros((th_, tw_, 4), 'u1'); im[..., 3] = 255; cc = np.stack([C & 31, C >> 5 & 31, C >> 10 & 31], -1) / 16.
    A = np.concatenate([Q, U, cc], 2); viv = (Q[..., 2] > .02).any(1); u_, v_ = Q[..., 0], Q[..., 1]; c = np.maximum(Q[..., 2], .02); viv &= ~((u_ < 0).all(1) | (v_ < 0).all(1) | (u_ > c).all(1) & (Q[..., 2] > 0).all(1) | (v_ > c).all(1) & (Q[..., 2] > 0).all(1))
    for i in np.flatnonzero(viv):
        P = A[i]; tx = PX.get(int(X_[i]))
        if tx is None: continue
        if (P[:, 2] < .02).any(): # corta no plano da frente
            R_ = []
            for j in range(3):
                a, b = P[j], P[(j + 1) % 3]
                if a[2] >= .02: R_.append(a)
                if (a[2] >= .02) != (b[2] >= .02): R_.append(a + (b - a) * (.02 - a[2]) / (b[2] - a[2]))
            P = np.array(R_)
        for j in range(1, len(P) - 1):
            t = P[[0, j, j + 1]]; iz = 1 / t[:, 2]; x, y = t[:, 0] * iz * tw_, t[:, 1] * iz * th_; x0, x1, y0, y1 = max(int(x.min() - .5), 0), min(int(x.max() + 1), tw_), max(int(y.min() - .5), 0), min(int(y.max() + 1), th_)
            if x0 >= x1 or y0 >= y1: continue
            d = (x[1] - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (y[1] - y[0])
            if abs(d) < 1e-9: continue
            X0, Y0 = np.meshgrid(np.arange(x0, x1) + .5, np.arange(y0, y1) + .5); b1 = ((X0 - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (Y0 - y[0])) / d; b2 = ((x[1] - x[0]) * (Y0 - y[0]) - (X0 - x[0]) * (y[1] - y[0])) / d; b0 = 1 - b1 - b2; w_ = b0 * iz[0] + b1 * iz[1] + b2 * iz[2]
            m = (b0 >= -1e-4) & (b1 >= -1e-4) & (b2 >= -1e-4) & (w_ > 0); z = 1 / np.where(m, w_, 1); m &= z < Z[y0:y1, x0:x1]
            if not m.any(): continue
            g = ((b0 * iz[0])[..., None] * t[0, 3:] + (b1 * iz[1])[..., None] * t[1, 3:] + (b2 * iz[2])[..., None] * t[2, 3:]) * z[..., None]; h, w = tx.shape[:2]; c_ = tx[(np.floor(g[..., 1] * h).astype(int)) % h, (np.floor(g[..., 0] * w).astype(int)) % w]; m &= c_[..., 3] > 40
            r = np.clip(c_[..., :3] * g[..., 2:5], 0, 255).astype('u1'); Z[y0:y1, x0:x1][m] = z[m]; im[y0:y1, x0:x1, :3][m] = r[m]
    return im
b = L_('PORTAS.DAT') if not os.environ.get('SO_RELUZ') else struct.pack('<I', 0)  # SO_RELUZ: so a loja e o saguao, para ver depressa
for i in range(struct.unpack_from('<I', b)[0]):
    q, x, y, z, f, lx, ly, lz, gi, *_ = struct.unpack_from('<I12f', b, 4 + 52 * i)
    if q not in SITIO: continue
    W, H, fr, fu, wv, hv, ws, fs, hs = SITIO[q]; o = np.array([x, y, z]); Mx = np.array([[math.cos(f), 0, -math.sin(f)], [0, 1, 0], [math.sin(f), 0, math.cos(f)]]); loc = lambda p: (p - o) @ Mx.T  # lado, altura, para fora
    JUNTO = [int(x // T), int(-z // T)] if q == 24 else None; R = 24; base = []; ap = 0
    for cx in range(int((x - R) // T), int((x + R) // T) + 1):
        for cy in range(int((-z - R) // T), int((-z + R) // T) + 1):
            if (cx, cy) not in CH: continue
            c, y0, ey = CH[cx, cy]; st, tam, geo, nl, np_ = ML[c]
            if not nl: continue
            g = bloco(st, geo); V, U, C, C2, X_, O = tris(g, np_, y0, ey, cx * T, -cy * T)
            if not len(V): continue
            p = loc(V); N = np.cross(V[:, 1] - V[:, 0], V[:, 2] - V[:, 0]); chao = np.abs(N[:, 1]) > .8 * np.linalg.norm(N, axis=1); base.append((p.reshape(-1, 3), C.ravel(), C2.ravel()))
            dentro = ((np.abs(p[..., 0]) < W) & (p[..., 1] > -.4) & (p[..., 1] < H) & (p[..., 2] < fr) & (p[..., 2] > fu)).all(1) & ~(chao & (p[..., 1].max(1) < 1.2))
            w = np.array([(a, b_, 12 - a - b_) for a in range(13) for b_ in range(13 - a)]) / 12.; am = np.einsum('kj,njc->nkc', w, p)
            vao = ((np.abs(am[..., 0]) < wv) & (am[..., 1] > .25) & (am[..., 1] < hv) & (am[..., 2] > fu) & (am[..., 2] < -.5)).any(1) & ~chao
            s = dentro | vao; ap += s.sum(); dl = 16 * (RZ.celulas(g, np_, c)[1] - np_)  # o motor le a malha reordenada (disc_layout.py)
            APAGA.setdefault(c, set()).update((int(k) + dl, *np.frombuffer(g, '<i2', 3, int(k)).tolist()) for k in O[s]); caixas = p[s]
            base[-1] += (caixas,)
    if not base: continue
    bp, bc, bn = (np.concatenate([r[k] for r in base]) for k in range(3)); pt = (np.abs(bp[:, 0]) < W + 4) & (np.abs(bp[:, 2]) < 7) & (bp[:, 1] < H + 5) & (bp[:, 1] > -2); bp, bc, bn = bp[pt], bc[pt], bn[pt]; cx_ = np.concatenate([r[3] for r in base]); lo, hi = cx_.min(1) - .05, cx_.max(1) + .05; fora = ~((np.abs(lo[:, 0]) < W + .2) & (np.abs(hi[:, 0]) < W + .2) & (hi[:, 1] < H + .2)); lo, hi = lo[fora], hi[fora]; no = 0
    for c in I_:
        if c.get('motivo') or not c.get('folha') or c.get('pai') is None and 0: continue
        pc = np.array([c['pos'][0] + 150, c['pos'][2], 575 - c['pos'][1]])
        if math.hypot(pc[0] - x, pc[2] - z) > 110 or not os.path.exists(os.path.join(REDUX, 'cru', 'modelos', c['nome'] + '.npz')) or c['nome'].startswith(('road', 'cj_dm', 'azalea', 'cj_ny', 'bm_ny')): continue
        m = np.load(os.path.join(REDUX, 'cru', 'modelos', c['nome'] + '.npz'), allow_pickle=True); meta = json.loads(m['meta'].tobytes()); qx, qy, qz, qw = c['quat']
        Q = np.array([[1-2*(qy*qy+qz*qz), 2*(qx*qy-qz*qw), 2*(qx*qz+qy*qw)], [2*(qx*qy+qz*qw), 1-2*(qx*qx+qz*qz), 2*(qy*qz-qx*qw)], [2*(qx*qz-qy*qw), 2*(qy*qz+qx*qw), 1-2*(qx*qx+qy*qy)]])
        for gr in next((l for l in meta['lods'] if l), []):
            k = gr['g']; mt = meta['mats'][gr['mat']]
            if not mt['tex'] or not os.path.exists(os.path.join(REDUX, 'cru', 'texturas', mt['tex'] + '.png')): continue
            w = m[f'{k}_pos'].astype(float) @ Q.T + c['pos']; w = np.stack([w[:, 0] + 150, w[:, 2], 575 - w[:, 1]], -1); t = w[m[f'{k}_tri'].astype(int)]; p = loc(t); ce = p.mean(1); N = np.cross(t[:, 1] - t[:, 0], t[:, 2] - t[:, 0]); a2 = np.linalg.norm(N, axis=1) + 1e-9; ch_ = (np.abs(N[:, 1]) > .8 * a2) & (p[..., 1].max(1) < 1.2)
            s = (np.abs(ce[:, 0]) < W) & (ce[:, 1] > -.2) & (ce[:, 1] < H) & (ce[:, 2] < fr) & (ce[:, 2] > fu)
            if len(lo): s |= ((ce[:, None] > lo) & (ce[:, None] < hi)).all(2).any(1)
            s &= ~ch_
            if not s.any(): continue
            t, N, ar = t[s], N[s] / a2[s][:, None], a2[s].sum() / 2; no += s.sum(); uv = m[f'{k}_uv'].astype(float)[m[f'{k}_tri'].astype(int)][s]; uv = uv - np.floor(uv.min(1))[:, None]
            pl = p[s].reshape(-1, 3); prox = np.concatenate([((bp[None] - pl[j:j + 256, None]) ** 2).sum(2).argmin(1) for j in range(0, len(pl), 256)])
            im = original(mt['tex'], ar); poe(t + N[:, None] * .012, uv, bc[prox].reshape(-1, 3), bn[prox].reshape(-1, 3), tex(('o', mt['tex']), im)); SOL.add(texs['o', mt['tex']]); gir[0] += (N[:, 1] * a2[s])[N[:, 1] > .8].sum(); gir[1] += -(N[:, 1] * a2[s])[N[:, 1] < -.8].sum()
    # a sala, da frente para o fundo
    r = L_(f'INT{q}.DAT'); cb = struct.unpack_from('<8I', r); p_ = 32; TS = {}
    for j in range(cb[7]): tid, w, h = struct.unpack_from('<3H', r, p_); n = (80 + w * h // 2 + 15) & ~15; TS[tid] = TS[j] = r[p_:p_ + n]; p_ += n
    sz, np_ = struct.unpack_from('<2I', r, p_); y0 = struct.unpack_from('<f', r, p_ + 12)[0]; V, U, C, C2, X_, O = tris(r[p_ + 32:], np_, y0, 128, 0, 0)
    c_, s_ = math.cos(gi), math.sin(gi); w = np.stack([lx + V[..., 0] * c_ + V[..., 2] * s_, V[..., 1] + ly, lz - V[..., 0] * s_ + V[..., 2] * c_], -1); p = loc(w); n0 = -4.0 if q == 24 else -3.3 if ly < y and abs(lz - z) > 8 else -2.1; nf = -1.0; ce = p.mean(1)
    nm = 0
    for k in MO.files: # portas, caixilhos e parapeitos na malha original
        a_ = k.split('|')
        if a_[0] != str(i) or a_[2] != 't': continue
        n, tx, vd = MO[k[:-1] + 'n'].tolist(); t = MO[k].astype(float); uv = MO[k[:-1] + 'uv'].astype(float)
        if vd == '1' or 'T|' + tx not in MO.files or len(t) > 1000 or 'chrome' in tx or not re.match('hospint$|nhospmaindoors|hospitnfloor|c_retail_14x10_(shell|extra)$|cloth_retail_(shell|extra)$|cj_per_door_|ab_ritzmaindoor|l2_ritz_main$|itslobby', n): continue
        s = (np.abs(t[..., 0]).max(1) < W) & (t[..., 2].min(1) > (n0 if 'door' in n or 'shell' in n else -1.9)); t, uv = t[s], uv[s]; nm += len(t)
        if not len(t): continue
        N = np.cross(t[:, 1] - t[:, 0], t[:, 2] - t[:, 0]); N /= np.linalg.norm(N, axis=1)[:, None] + 1e-9; l_ = np.clip(11 + 4 * np.abs(N[:, 2]) + 2 * np.abs(N[:, 1]), 6, 16).astype(int); cor = np.repeat((l_ | l_ << 5 | l_ << 10 | 0x8000)[:, None], 3, 1).astype('u2')
        a = MO['T|' + tx]; h, w_ = a.shape[:2]; H2, W2 = min(h, 64), min(w_, 64); a = a.reshape(H2, h // H2, W2, w_ // W2, 4).astype(float).mean((1, 3)).astype('u1'); a[..., 3] = 255; poe(t @ Mx + o, uv - np.floor(uv.min(1))[:, None], cor, cor, tex(('m', tx), a))
    # o que ja havia ali no EXTRA (frente reduzida, com caixilho atravessado no vidro, e o resto da sala, que ninguem ve da rua e ocupava ate 2 MB) sai
    nv_ = 0; b0, b1 = p.reshape(-1, 3).min(0) - .3, p.reshape(-1, 3).max(0) + .3; b1[2] = min(b1[2], .3)
    for (cx, cy), (c, y0, ey) in CH.items():
        if c not in B or abs(cx * T + 16 - x) > 90 or abs(-cy * T - 16 - z) > 90 or not B[c][2]: continue
        tudo, gg, n = B[c]; tudo = bytearray(tudo); v = loc(tris(bytes(tudo[:gg]), n, y0, ey, cx * T, -cy * T)[0]); O = tris(bytes(tudo[:gg]), n, y0, ey, 0, 0)[5]
        s = ((np.abs(v[..., 0]) < W + .5) & (v[..., 1] > -.7) & (v[..., 1] < 4.8) & (v[..., 2] < .8) & (v[..., 2] > -14)).all(1) | ((v > b0) & (v < b1)).all((1, 2)); nv_ += s.sum()
        if not s.any(): continue
        mudou.add((cx, cy))
        for k in O[s]: tudo[k + 8:k + 14] = tudo[k:k + 6]; tudo[k + 16:k + 22] = tudo[k:k + 6]
        B[c] = (bytes(tudo), gg, n)
    print('porta', i, 'sala', q, ': apagados', ap, 'mais', nv_, 'do extra; originais', no, 'molduras', nm)
    y1, y2 = ly - y + .02, ly - y + hs; olho = np.array([0, 2.2 if q == 24 else 1.6, n0]); PX = {k: decod(v) for k, v in TS.items()}
    # faces: canto, eixo u, eixo v (metros), olhando de dentro; tamanho da imagem
    FC = [((-ws, y2, n0 - fs), (ws, 0, 0), (0, y1 - y2, 0), (128, 128)), ((0, y2, n0 - fs), (ws, 0, 0), (0, y1 - y2, 0), (128, 128)), ((-ws, y2, n0), (0, 0, -fs), (0, y1 - y2, 0), (64, 64)), ((ws, y2, n0 - fs), (0, 0, fs), (0, y1 - y2, 0), (64, 64)), ((-ws, y1, n0 - fs), (2 * ws, 0, 0), (0, 0, fs), (128, 64)), ((-ws, y2, n0), (2 * ws, 0, 0), (0, 0, -fs), (128, 64))]
    for j, (k0, eu, ev, (tw_, th_)) in enumerate(FC):
        k0, eu, ev = (np.array(v, float) for v in (k0, eu, ev)); im = foto(p, U, C, X_, PX, olho, k0, eu, ev, tw_, th_); q4 = np.array([k0, k0 + eu, k0 + eu + ev, k0 + ev]); q4[np.abs(q4[:, 2] - n0) < .01, 2] = nf; q4 = q4 @ Mx + o; uv4 = np.array([[.004, .004], [.996, .004], [.996, .996], [.004, .996]]); nd = 6
        for a_ in range(nd): # tiras: o recorte perto da camera e a luz ficam melhores
            u0, u1 = a_ / nd, (a_ + 1) / nd; A_ = lambda m_, u_, v_: (m_[0] + (m_[1] - m_[0]) * u_) * (1 - v_) + (m_[3] + (m_[2] - m_[3]) * u_) * v_
            t = np.array([[A_(q4, u0, 0), A_(q4, u1, 0), A_(q4, u1, 1)], [A_(q4, u0, 0), A_(q4, u1, 1), A_(q4, u0, 1)]]); uv = np.array([[A_(uv4, u0, 0), A_(uv4, u1, 0), A_(uv4, u1, 1)], [A_(uv4, u0, 0), A_(uv4, u1, 1), A_(uv4, u0, 1)]]); cor = np.full((2, 3), 16 | 16 << 5 | 16 << 10 | 0x8000, 'u2'); poe(t, uv, cor, cor, tex(('f', i, j), im))
        if len(sys.argv) > 5: png.escreve(os.path.join(sys.argv[5], f'face{i}_{j}.png'), im)
# ---- salas que fazem parte da cidade (r66): a loja de carros de luxo e o saguao de Middle Park East. A malha do mapa sai (APAGA) e volta com luz de lampada assada, igual de dia e de noite
def agrupa(P, raio):
    out = []
    for p in P:
        for g in out:
            if np.linalg.norm(p - g[0] / g[1]) < raio: g[0] = g[0] + p; g[1] += 1; break
        else: out.append([p.copy(), 1])
    return [g[0] / g[1] for g in out]
def racha(t, uv, lado):
    """parte os triangulos grandes ao meio ate o maior lado caber: a luz e por vertice"""
    pr = []
    while len(t):
        l = np.linalg.norm(t - np.roll(t, -1, 1), axis=2); j = l.argmax(1); g = l.max(1) > lado; pr.append((t[~g], uv[~g])); t, uv, j = t[g], uv[g], j[g]
        if not len(t): break
        k = np.arange(len(t)); a, b, c = j, (j + 1) % 3, (j + 2) % 3; m, mu = (t[k, a] + t[k, b]) / 2, (uv[k, a] + uv[k, b]) / 2
        t = np.concatenate([np.stack([t[k, a], m, t[k, c]], 1), np.stack([m, t[k, b], t[k, c]], 1)]); uv = np.concatenate([np.stack([uv[k, a], mu, uv[k, c]], 1), np.stack([mu, uv[k, b], uv[k, c]], 1)])
    return np.concatenate([p[0] for p in pr]), np.concatenate([p[1] for p in pr])
def tapado(P, L, B):
    """raio de cada ponto ate a lampada L corta algum dos triangulos B?"""
    e1, e2 = B[:, 1] - B[:, 0], B[:, 2] - B[:, 0]; out = np.zeros(len(P), bool)
    for i in range(0, len(P), 400):
        o = P[i:i + 400, None]; d = L - o; h = np.cross(d, e2[None]); a = (e1[None] * h).sum(2); a = np.where(np.abs(a) < 1e-9, 1e-9, a); s = o - B[None, :, 0]; u = (s * h).sum(2) / a; q = np.cross(s, e1[None]); v = (d * q).sum(2) / a; t = (e2[None] * q).sum(2) / a
        out[i:i + 400] = ((u > 0) & (v > 0) & (u + v < 1) & (t > .02) & (t < .97)).any(1)
    return out
# o numero da textura muda de uma conversao para outra (e a ordem dela na lista da cidade): aqui ela e reconhecida pelo conteudo e ganha o numero usado nas listas abaixo
NUM = {0x1ffd8291: 1209, 0xdc7bb61c: 3046, 0xd81ace57: 4023, 0xdf87967b: 4156, 0xc04056ac: 4165, 0xe019d61f: 5156, 0x9155fa33: 6536, 0x84aefc90: 7148, 0x33a0fbdf: 7277,
    0xacb6fb82: 8504, 0x103dca70: 8958, 0x328c7d89: 9095, 0xe3ad80da: 10685, 0x198fb437: 11483, 0x21d3d4f4: 12255, 0x6a95b2bf: 12425, 0x61b35018: 12675, 0x4e00d422: 12768,
    0x2e602522: 13349, 0x1dc335bf: 13649, 0x06c0ac5e: 13674, 0x79e03a23: 14425, 0xcbf98e99: 15065, 0xfeace9a1: 16551, 0x73a2393b: 16754, 0x70fe89fb: 17156, 0xc28aa8ad: 17367,
    0x169a47b6: 18210, 0xfd376e3c: 19688, 0xc90ab0e9: 19934, 0x3110fb4c: 20096, 0x03717230: 20457, 0xb4717cdf: 20905, 0xebac2288: 21169}
def reluz(nome, dentro, some, lamps, tom, amb, lado, brilho=(), novas=(), teto=0, sem=None):
    TXM, L, num = {}, [], {}
    lo_, hi_ = dentro[0], dentro[1]; ap = 0
    for cx in range(int(lo_[0] // T), int(hi_[0] // T) + 1):
        for cy in range(int(-hi_[2] // T), int(-lo_[2] // T) + 1):
            if (cx, cy) not in CH: continue
            c, y0, ey = CH[cx, cy]; st, tam, geo, nl, np_ = ML[c]; g = bloco(st, tam); q_, _ = struct.unpack_from('<2I', g, geo); k = geo + 16
            for _ in range(q_): tid, w, h = struct.unpack_from('<3H', g, k); z = (80 + w * h // 2 + 15) & ~15; n_ = num.setdefault(tid, NUM.get(zlib.crc32(g[k + 2:k + z]), 100000 + tid)); TXM.setdefault(n_, g[k:k + z]); k += z
            V, U, C, C2, X_, O = tris(g[:geo], np_, y0, ey, cx * T, -cy * T); X_ = np.array([num[int(x)] for x in X_], int); s = ((V > lo_) & (V < hi_)).all((1, 2)) & dentro[2](V, X_); f = some(V, X_) & s; f |= sem(V, X_) if sem else False; s |= f; L.append((V[s & ~f], U[s & ~f], X_[s & ~f])); ap += int(s.sum()); dl = 16 * (RZ.celulas(g[:geo], np_, c)[1] - np_)
            APAGA.setdefault(c, set()).update((int(k) + dl, *np.frombuffer(g, '<i2', 3, int(k)).tolist()) for k in O[s])
    V, U, X_ = (np.concatenate([l[j] for l in L]) for j in range(3)); ar = np.linalg.norm(np.cross(V[:, 1] - V[:, 0], V[:, 2] - V[:, 0]), axis=1) / 2; BL = V[ar > .35]; lamps = lamps(V, X_) if callable(lamps) else lamps; tot = 0
    if ap < 1000: print('AVISO', nome, 'texturas do lugar nao reconhecidas:', ap, 'triangulos')
    for t_, u_, x in [(V[X_ == x], U[X_ == x], int(x)) for x in np.unique(X_)] + list(novas):
        t, uv = racha(t_, u_, lado); N = np.cross(t[:, 1] - t[:, 0], t[:, 2] - t[:, 0]); N /= np.linalg.norm(N, axis=1)[:, None] + 1e-9; p, volta = np.unique(np.concatenate([t.reshape(-1, 3), np.repeat(N, 3, 0)], 1).round(2), axis=0, return_inverse=True); volta = volta.ravel(); p, n = p[:, :3], p[:, 3:]; luz_ = np.full(len(p), amb)
        for lp, f, al in lamps:
            d = np.array(lp) - p; r = np.linalg.norm(d, axis=1); perto = r < al * 2.4
            if not perto.any(): continue
            cs = np.abs((n * d).sum(1)) / (r + 1e-6); g = f * (.35 + .65 * cs) / (1 + (r / al) ** 2); i_ = np.flatnonzero(perto); q = p[i_] + d[i_] / (r[i_][:, None] + 1e-6) * .06; mn, mx = np.minimum(q.min(0), lp), np.maximum(q.max(0), lp); g[i_[tapado(q, np.array(lp), BL[((BL.max(1) > mn) & (BL.min(1) < mx)).all(1)])]] *= .22; luz_ += np.where(perto, g, 0)
        if teto: luz_ = teto * (1 - np.exp(-luz_ / teto))  # muitas lampadas juntas: satura devagar, sem estourar o branco
        if x in brilho: luz_[:] = 1.9
        luz_ = luz_[volta]
        c5 = np.clip(np.round(luz_[:, None] * np.array(tom) * 16), 3, 31).astype('u2'); cor = (c5[:, 0] | c5[:, 1] << 5 | c5[:, 2] << 10 | 0x8000).reshape(-1, 3).astype('u2')
        uv = uv - np.floor(uv.min(1))[:, None]; poe(t, uv, cor, cor, tex(('r', nome, x), None, TXM[x]) if isinstance(x, int) else x[1]); tot += len(t)
    print(nome, ': saem', ap, 'triangulos do mapa, voltam', tot, 'com', len(lamps), 'lampadas')
JUNTO = None
# loja: 6536 piso, 13649 placas de luz do teto; 16551 e 18210/13349/19688 trilhos cromados e miudezas (3900 triangulos em 230 m2); 12675 folhas da porta da esquina (fica aberta)
LOJA = {6536, 7277, 9095, 12255, 13349, 13649, 14425, 16551, 18210, 19688, 20096, 20457, 12675}
def l_dentro(V, X_): ce = V.mean(1); return np.isin(X_, list(LOJA)) & ((ce[:, 0] - 201.2) + (ce[:, 2] + 235.2) > (1.0 if 0 else 1.6)) | (X_ == 12675)
def l_some(V, X_): ar = np.linalg.norm(np.cross(V[:, 1] - V[:, 0], V[:, 2] - V[:, 0]), axis=1) / 2; return np.isin(X_, [18210, 13349, 19688, 12675]) | (X_ == 16551) & (ar < .10) | np.isin(X_, [20457, 7277, 12255, 14425]) & (ar < .02)
def l_lamp(V, X_):
    b = agrupa(V[X_ == 13649].mean(1), 1.6); b = [p - [0, .25, 0] for p in b]; baixo = [(p, .62, 5.) for p in b if p[1] < 18.9]
    alto = [(np.array([x, 23.0, z]), .55, 6.) for x in (208., 215., 222., 229.) for z in (-230., -223.)]; foco = [(np.array([x, 17.6, z]), .55, 3.) for x, z in ((219.5, -231.), (225.5, -231.), (229.5, -226.))]
    print('  placas de luz', [p.round(1).tolist() for p in b][:12], len(b)); return baixo + ([(np.array([x, 17.9, z]), .55, 5.) for x in (211., 218., 225., 231.) for z in (-231., -225.)] if len(baixo) < 5 else []) + alto + foco
reluz('loja', (np.array([200.6, 13.6, -235.6]), np.array([235.2, 24.1, -211.0]), l_dentro), l_some, l_lamp, (1.06, 1.0, .90), .30, 3.4, brilho=(13649,), teto=1.45, sem=lambda V, X_: (X_ == 4023) & (np.abs(V[:, :, 0].mean(1) - 203.2) < 1.8) & (np.abs(V[:, :, 2].mean(1) + 233.2) < 1.8) & (np.abs(V[:, 0, 0] - V[:, 1, 0]) + np.abs(V[:, 1, 0] - V[:, 2, 0]) > 1) & (np.abs(V[:, 0, 2] - V[:, 1, 2]) + np.abs(V[:, 1, 2] - V[:, 2, 2]) > 1))  # o vidro da porta da esquina sai
# saguao: 13674, 16754 e 21169 sao as folhas da porta da rua (sai); 17367 as arandelas; elevador na alcova sul (x 252, z -279)
def s_dentro(V, X_): return np.isin(X_, [1209, 3046, 4156, 4165, 5156, 7148, 8504, 8958, 10685, 11483, 12768, 15065, 17156, 17367, 19934, 20905, 12425, 13674, 16754, 21169])
def s_lamp(V, X_):
    b = [p for p in agrupa(V[X_ == 17367].mean(1), .7) if p[0] < 259.5]; m = np.array([253., 16.6, -270.]); a = [(p + (m - p) / np.linalg.norm(m - p) * .35, .60, 2.6) for p in b]; print('  arandelas', [p.round(1).tolist() for p in b])
    return a + [(np.array([257.1, 18.2, -269.9]), .9, 4.2), (np.array([250.4, 17.8, -270.]), .75, 4.2), (np.array([251.9, 17.7, -277.8]), 1.0, 2.8), (np.array([251.0, 17.6, -266.0]), .5, 3.)]
reluz('saguao', (np.array([245.0, 13.6, -281.0]), np.array([261.05, 19.3, -261.5]), s_dentro), lambda V, X_: np.isin(X_, [13674, 16754, 21169]) | np.isin(X_, [17367, 8958]) & (V[:, :, 0].min(1) > 259.6), s_lamp, (1.22, 1.0, .72), .24, 2.3, brilho=(17367, 8958))
# segunda entrada do clube de comedia: porta de servico de aco na rua de tras (parede x -159,71), com letreiro
LETRA = dict(C='01110100011000010000100001000101110', O='01110100011000110001100011000101110', M='10001110111010110101100011000110001', E='11111100001000011110100001000011111', D='11110100011000110001100011000111110', Y='10001100010101000100001000010000100', L='10000100001000010000100001000011111', U='10001100011000110001100011000101110', B='11110100011000111110100011000111110')
def letreiro(s, w=128, h=32):
    im = np.zeros((h, w, 4), 'u1'); im[..., :3] = (46, 8, 40); im[:2], im[-2:], im[:, :2], im[:, -2:] = ((255, 120, 230, 255),) * 4; x = (w - len(s) * 11 + 1) // 2
    for ch in s:
        if ch != ' ': b = np.array([int(q) for q in LETRA[ch]]).reshape(7, 5).repeat(2, 0).repeat(2, 1); im[9:23, x:x + 10][b > 0] = (255, 236, 250, 255)
        x += 11
    im[..., 3] = 255; return im
def porta_aco():
    im = np.zeros((128, 64, 4), 'u1'); im[..., :3] = (74, 78, 84); r = np.random.default_rng(3).integers(-5, 6, (128, 64, 1)); im[..., :3] = np.clip(im[..., :3].astype(int) + r, 0, 255); im[:5], im[:, :4], im[:, -4:] = ((112, 60, 100, 255),) * 3; im[5:, 31:33] = (18, 18, 20, 255)
    for x in (8, 36): im[14:44, x + 4:x + 16] = (150, 120, 160, 255); im[14:44, x + 9:x + 11] = (60, 60, 66, 255); im[68:72, x:x + 20] = (170, 170, 176, 255); im[112:122, x - 2:x + 22] = (104, 106, 110, 255)
    im[..., 3] = 255; return im
def painel(x, z0, z1, y0, y1, tx, dia, noite):  # virado para +x; z0 fica a esquerda de quem olha
    p = np.array([[x, y1, z0], [x, y0, z0], [x, y0, z1], [x, y1, z1]], float); u = np.array([[0, 0], [0, 1], [1, 1], [1, 0]], float); t = np.array([[0, 1, 2], [0, 2, 3]]); c = lambda v: np.full((2, 3), v | v << 5 | v << 10 | 0x8000, 'u2'); poe(p[t], u[t], c(dia), c(noite), tx)
painel(-159.66, 396.6, 394.6, 13.64, 16.24, tex(('clube', 'porta'), porta_aco()), 15, 13); painel(-159.60, 397.1, 394.1, 16.42, 17.17, tex(('clube', 'letreiro'), letreiro('COMEDY CLUB')), 24, 28)
def reboco():
    r = np.random.default_rng(5); im = np.zeros((32, 64, 4), 'u1'); im[..., :3] = np.clip(92 + r.integers(-10, 11, (32, 64, 1)) + np.array([4, 0, -4]), 0, 255); im[:3, :, :3] = 60; im[..., 3] = 255; return im
# bar do Vlad e a loja ao lado (Hove Beach): a parede comeca 40 cm acima da calcada e o ceu aparecia por baixo
for z_ in np.arange(1056.4, 1064.3, 2.0): painel(1077.85, z_, min(z_ + 2.0, 1064.3), 14.05, 14.85, tex(('vlad', 'rodape'), reboco()), 11, 6)
painel(1078.3, 1060.7, 1062.3, 14.8, 17.6, tex(('vlad', 'rodape'), None), 7, 4)
# bares de rua (r67): o pub irlandes (Algonquin e Queens), a sede dos Lost e o Hercules. A frente ja existe no mapa; aqui os vidros, que eram cinza, mostram o salao de verdade (sem letreiros: o usuario pediu para tirar)
LETRA.update(H='10001100011000111111100011000110001', R='11110100011000111110101001001010001', S='01111100001000001110000010000111110', I='01110001000010000100001000010001110', P='11110100011000111110100001000010000', T='11111001000010000100001000010000100')
def placa(c, n, w, h, tx, dia, noite):  # quadro de w por h metros com o centro em c, virado para n
    c, n, up = np.array(c, float), np.array(n, float), np.array([0, 1., 0]); r = np.cross(-n, up); q = np.array([c - r * w / 2 + up * h / 2, c - r * w / 2 - up * h / 2, c + r * w / 2 - up * h / 2, c + r * w / 2 + up * h / 2]); u = np.array([[.004, .004], [.004, .996], [.996, .996], [.996, .004]])
    k = 4; A = lambda m, a, b: (m[0] * (1 - a) + m[3] * a) * (1 - b) + (m[1] * (1 - a) + m[2] * a) * b; T_, U_ = [], []
    for i in range(k):
        a, b = i / k, (i + 1) / k
        for m, l in ((q, T_), (u, U_)): l += [[A(m, a, 0), A(m, a, 1), A(m, b, 1)], [A(m, a, 0), A(m, b, 1), A(m, b, 0)]]
    f = lambda v: np.full((2 * k, 3), v | v << 5 | v << 10 | 0x8000, 'u2'); poe(np.array(T_), np.array(U_), f(dia), f(noite), tx)
def sala_(q):
    r = L_(f'INT{q}.DAT'); cb = struct.unpack_from('<8I', r); p_ = 32; PX = {}
    for j in range(cb[7]): tid, w, h = struct.unpack_from('<3H', r, p_); n = (80 + w * h // 2 + 15) & ~15; PX[tid] = PX[j] = decod(r[p_:p_ + n]); p_ += n
    _, np_ = struct.unpack_from('<2I', r, p_); y0 = struct.unpack_from('<f', r, p_ + 12)[0]; V, U, C, _, X_, _ = tris(r[p_ + 32:], np_, y0, 128, 0, 0); return V, U, C, X_, PX
def vista(S_, c, n, w, h, corte, barras, olho=2.6):  # o salao visto pelo vidro: centro c, para fora n (eixos da sala: x, altura, -y); 'corte' tira a parede e a cortina
    V, U, C, X_, PX = S_; c, n, up = np.array(c, float), np.array(n, float), np.array([0, 1., 0]); r = np.cross(-n, up); ok = (((V - c) @ n) < -corte).all(1); im = foto(V[ok], U[ok], C[ok], X_[ok], PX, c + n * olho, c - r * w / 2 + up * h / 2, r * w, -up * h, 128, 128)
    im[..., :3] = np.clip(im[..., :3].astype(float) * (1.45 if olho == 2.6 else 1.1) + (16, 11, 5), 0, 255)
    for k in range(barras + 1): x = int(k * 124 / barras); im[:, x:x + (5 if 0 < k < barras else 4), :3] = (26, 20, 16)
    im[:4, :, :3] = im[-4:, :, :3] = (26, 20, 16); return im
b = L_('PORTAS.DAT'); SB = {}
for i in range(struct.unpack_from('<I', b)[0]):
    q, x, y, z, f, lx, ly, lz, gi, *_ = struct.unpack_from('<I12f', b, 4 + 52 * i)
    if q < 27 or q > 29: continue  # as boates (30 e 31) usam a frente que ja esta no mapa
    if q not in SB: SB[q] = sala_(q)
    c_, s_ = math.cos(gi), math.sin(gi); W_ = lambda p: np.array([lx + p[0] * c_ + p[2] * s_, p[1] + ly, lz - p[0] * s_ + p[2] * c_]); D_ = lambda n: np.array([n[0] * c_ + n[2] * s_, n[1], -n[0] * s_ + n[2] * c_]); fo = np.array([math.sin(f), 0, math.cos(f)]); di = np.cross(-fo, [0, 1., 0]); o = np.array([x, y, z])
    if q == 27:
        Vz = []
        for (cx, cy), (c, y0, ey) in CH.items():
            if np.abs(cx * T + T / 2 - x) > T + 8 or abs(-cy * T - T / 2 - z) > T + 8: continue
            st, tam, geo, nl, np_ = ML[c]
            if nl: Vz.append(tris(bloco(st, geo), np_, y0, ey, cx * T, -cy * T)[0])
            if c in B and B[c][2]: Vz.append(tris(B[c][0][:B[c][1]], B[c][2], y0, ey, cx * T, -cy * T)[0])
        Vz = np.concatenate(Vz)
        def parede(c, n):  # ate onde a parede da rua sai do plano do vao (arvores e guarda-sois na frente nao contam)
            e1, e2 = Vz[:, 1] - Vz[:, 0], Vz[:, 2] - Vz[:, 0]; h = np.cross(n, e2); a = (e1 * h).sum(1); a = np.where(abs(a) < 1e-9, 1e-9, a); s0 = c - Vz[:, 0]; u = (s0 * h).sum(1) / a; k = np.cross(s0, e1); v = (k @ n) / a; t = (e2 * k).sum(1) / a; m = (u >= 0) & (v >= 0) & (u + v <= 1) & (abs(t) < .32); return t[m & (abs(t) < .18)].max() if (m & (abs(t) < .18)).any() else None
        for j, (cx, cy, n) in enumerate(((-1.47, .93, (-1, 0, 0)), (-1.47, 3.78, (-1, 0, 0)), (-1.47, 6.49, (-1, 0, 0)), (1.37, -1.76, (0, 0, 1)), (4.04, -1.76, (0, 0, 1)))):
            c = np.array([cx, 2.55, -cy]); d_ = [parede(W_(c + np.array([0, dy, 0])), D_(n)) for dy in (-.8, 0, .8)]; d_ = [v for v in d_ if v is not None]; print('  pub', i, 'vidro', j, 'parede', np.round(d_, 2))
            if not d_: continue
            if ('pub', j) not in texs: tex(('pub', j), vista(SB[27], c, n, 2.1, 2.4, .30, 3 if j < 3 else 2))
            placa(W_(c) + D_(n) * (max(d_) + .03), D_(n), 2.1, 2.4, texs['pub', j], 19, 24)
    elif q == 29:
        for j, (l0, l1) in enumerate(((1.5, 4.3), (5.95, 7.65))):
            placa(o + fo * -1.24 + di * (l0 + l1) / 2 + np.array([0, 2.34, 0]), fo, l1 - l0, 1.95, tex(('herc', j), vista(SB[29], (-3.4, 1.9, 3.6 + 2.2 * j), (-1, 0, 0), (l1 - l0) * 1.1, 2.1, .25, 3 - j, 2.7)), 19, 24)
for cx, cy in sorted(mudou | set(novos)):
    P_ = novos.get((cx, cy), {})
    i, y0, ey = CH[cx, cy]; tudo, geo, n = B.get(i, (struct.pack('<I12x', 0), 0, 0)); P = [list(struct.unpack_from('<2H2If', tudo, 16 * j)) for j in range(n)]; nl = sum(g[3] for g in P); Lo = [list(struct.unpack_from('<6f2I', tudo, 16 * n + 32 * j)) for j in range(nl)]; h0 = 16 * n + 32 * nl; cauda = tudo[geo + 16:]; ntx = struct.unpack_from('<I', tudo, geo)[0]; L2 = []; Da = bytearray(); of_ = sorted({l[6] for l in Lo}) + [geo]; of_ = dict(zip(of_, of_[1:])); L3 = []
    for g in P: # lotes em que tudo foi apagado nao ocupam memoria
        ini = len(L3)
        for l in Lo[g[2]:g[2] + g[3]]:
            v = np.frombuffer(tudo, '<i2', l[7] * 4, l[6]).reshape(-1, 4)[:, :3]
            if (v.reshape(-1, 3, 3) == v.reshape(-1, 3, 3)[:, :1]).all(): continue
            b = tudo[l[6]:of_[l[6]]]; l[6] = len(Da) + h0; Da += b; L3.append(l)
        g[2], g[3] = ini, len(L3) - ini
    Lo, nl = L3, len(L3); TT = {}; k = 0
    for _ in range(ntx): tid, w, h = struct.unpack_from('<3H', cauda, k); z = (80 + w * h // 2 + 15) & ~15; TT[tid] = cauda[k:k + z]; k += z
    if ntx == n and all(g[0] in TT for g in P): P = [g for g in P if g[3]]; n = ntx = len(P); cauda = b''.join(TT[g[0]] for g in P)
    else: print('  texturas fora de ordem', cx, cy, ntx, n)
    Pn = []; tx = b''
    for t_, G in P_.items():
        t, uv, cd, cn = (np.concatenate([g[j] for g in G]) for j in range(4)); esc = max(np.abs(uv).max(), .01) / 32000; k0 = nl + len(L2); o_ = np.lexsort(np.floor(t.mean(1) / 3).T); t, uv, cd, cn = t[o_], uv[o_], cd[o_], cn[o_]
        for j in range(0, len(t), 26):
            g = np.round((t[j:j + 26].reshape(-1, 3) - [cx * T, y0, -cy * T]) * [512, ey, 512]).clip(-32767, 32767); lo, hi = g.min(0), g.max(0); L2.append([*((lo + hi) / 2), *((hi - lo) / 2 + 1), len(Da), len(g)])
            Da += pad(np.column_stack([g, np.zeros(len(g))]).astype('<i2').tobytes()) + pad(np.round(uv[j:j + 26].reshape(-1, 2) / esc).astype('<i2').tobytes()) + pad(cd[j:j + 26].astype('<u2').tobytes()) + pad(cn[j:j + 26].astype('<u2').tobytes())
        Pn.append([t_, 512 if t_ in SOL else 0, k0, nl + len(L2) - k0, esc]); tx += TXB[t_]
    h1 = 16 * (n + len(Pn)) + 32 * (nl + len(L2))
    for l in Lo: l[6] += h1 - h0
    for l in L2: l[6] += h1
    geo = b''.join(struct.pack('<2H2If', *g) for g in P + Pn) + b''.join(struct.pack('<6f2I', *l) for l in Lo + L2) + bytes(Da); B[i] = (geo + struct.pack('<I12x', ntx + len(Pn)) + cauda + tx, len(geo), n + len(Pn)); print('  pedaco', cx, cy, len(tudo) >> 10, '->', len(B[i][0]) >> 10, 'KB,', len(Pn), 'texturas')
out = bytearray(); ind = b''
for i in sorted(B): t, gg, n = B[i]; ind += struct.pack('<5I', i, len(out) // 2048, len(t), gg, n); out += t + b'\0' * (-len(t) % 2048)
assert velhas + len(texs) < 1024, len(texs)
assert all(e_[0] < 1 << 23 and not e_[0] & 7 for v in APAGA.values() for e_ in v)
ap = struct.pack('<I', len(APAGA)) + b''.join(struct.pack('<2I', c, len(v)) + b''.join(struct.pack('<I', k >> 3 | ((a_ * 7 ^ b_ * 131 ^ c_ * 8209) & 0xFFF) << 20) for k, a_, b_, c_ in sorted(v)) for c, v in sorted(APAGA.items()) )
for a, b in (('EXTRA.DAT', bytes(out)), ('EXTRA.IDX', struct.pack('<2I', (nt + len(texs)) | (velhas + len(texs)) << 16 | (cab >> 31) << 31, len(B)) + ind + fim + b'FACH'), ('APAGA.DAT', ap)): open(os.path.join(run, a + '.n'), 'wb').write(b); os.replace(os.path.join(run, a + '.n'), os.path.join(run, a))
print('para cima', gir); print(len(texs), 'texturas novas;', sum(map(len, APAGA.values())), 'triangulos apagados;', len(out) >> 20, 'MB')

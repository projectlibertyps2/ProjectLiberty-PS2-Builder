"""Colisao separada da malha visual, e objetos de rua que podem ser derrubados -> COLIS.DAT e COLIS.IDX. Uso: collision.py <pasta com MUNDO.*> <builds/redux> <saida> [processos]
O jogo le isto antes de qualquer malha, com raio maior que a neblina: o chao nunca depende do detalhe visual.
COLIS.IDX: por chunk do MUNDO.IDX, na mesma ordem, {u32 inicio em bytes, u32 tamanho}.
Chunk: u16 blocos, u16 objetos; blocos de 16 bytes {s16 x, z (1/256 m do canto do chunk); f32 y; u8 nvert - 1, ntri, classe (0 chao, 1 rampa: chao e parede, 2 parede), 0; u16 passo em x e z, passo em y (1/4096 m)},
depois, por bloco, nvert x u32 (x 10 bits, y 12, z 10) e ntri x 3 u8, alinhado a 4; no fim, por objeto, 16 bytes {s16 x, z do meio (1/256 m); f32 y do pe; u8 altura (5 cm), meia largura em x e em z (2 cm), raio do pe (1 cm), tipo (0 poste, 1 leve, 2 pesado), s8 desvio do pe em x e z (4 cm), 0}."""
import json, multiprocessing as mp, os, re, struct, sys, numpy as np
R, X, saida = sys.argv[1:4]; NP = int(sys.argv[4]) if len(sys.argv) > 4 else max(1, mp.cpu_count() - 2)
SETP = 976000; G = {}; CH_MIN, PA_MIN = .05, .09  # m2: lasca menor que isto nao segura nem barra ninguem (a conta do jogo tem folga de 4 cm)
TIPOS = ((0, r'^(bm_nylamp|cj_nylamp|bm_nytraflite|bm_ny_sign|cj_ny_sign|cj_parking|bm_parking)'), (1, r'^(cj_bin_(\d+|bag_\d+)$|cj_wheelie|bm_cone|cj_card_(pile|sheet)|cj_box_pile|dyn_box_pile|rubbish_box|cj_white_(chair|table)|cj_rest_chair|cj_beer_table|cj_fruitcrate|cj_trolley|gb_box|cj_barrier_(7|8)|cj_rub_pile|bm_rub_tire)'),
    (2, r'^(cj_ny_postbox|cj_ny_pap_disp|bm_ny_fire_h|cj_ny_phone|bm_drum|cj_oil_drum|cj_bench|cj_gb_bench|cj_barrier_(1|6)$|cj_elec_box|cj_pot|gb_plantpotext)'))
def le_idx():
    d = open(os.path.join(R, 'MUNDO.IDX'), 'rb').read(); n, nt, T = struct.unpack_from('<3i', d)
    return T, [(*struct.unpack_from('<2h7f', d, 32 + 64 * i), struct.unpack_from('<3I2H', d, 64 + 64 * i)) for i in range(n)]
def rot(q, s=1):  # r85: a lista ja traz o giro do modelo para o mundo; antes ia invertido e o braco dos postes ficava do lado errado
    x, y, z, w = s * q[0], s * q[1], s * q[2], q[3]; return np.array([[1-2*(y*y+z*z), 2*(x*y-z*w), 2*(x*z+y*w)], [2*(x*y+z*w), 1-2*(x*x+z*z), 2*(y*z-x*w)], [2*(x*z-y*w), 2*(y*z+x*w), 1-2*(x*x+y*y)]])
def objetos(T):
    """Por chunk: caixa no mundo (eixos do PS2), pe e tipo de cada objeto que o jogo deixa derrubar."""
    I = json.load(open(os.path.join(X, 'redux', 'instancias.json'))); I = I if isinstance(I, list) else next(v for v in I.values() if isinstance(v, list)); pontos, O = {}, {}; n = 0
    for c in I:
        nome = c['nome'] or ''
        if not c.get('folha', 1) or c.get('motivo'): continue
        t = next((t for t, r in TIPOS if re.match(r, nome)), None)
        if t is None: continue
        if nome not in pontos:
            f = os.path.join(X, 'redux', 'modelos', nome + '.npz'); pontos[nome] = None
            if os.path.exists(f):
                with np.load(f, allow_pickle=True) as z: P = [z[k] for k in z.files if k.endswith('_pos')]
                if P: pontos[nome] = np.concatenate(P).astype(float)
        P = pontos[nome]
        if P is None: continue
        w = P @ rot(c['quat']).T + c['pos']; w = np.column_stack([w[:, 0] + 150, w[:, 2], 575 - w[:, 1]]); a, b = w.min(0), w.max(0); tam = b - a
        if tam[1] < .25 or max(tam[0], tam[2]) > 9 or tam[1] > 12.5: continue
        pe = w[w[:, 1] < a[1] + max(.5, min(1.2, tam[1] * .4))]; pc = (pe.min(0) + pe.max(0)) / 2; r = max(np.ptp(pe[:, 0]), np.ptp(pe[:, 2])) / 2
        ch = (int(np.floor(pc[0] / T)), int(np.floor(-pc[2] / T))); O.setdefault(ch, []).append((a, b, pc, min(r, 1.2), t)); n += 1
    print(n, 'objetos derrubaveis'); return O
def blocos(t, cls, T, ix, iy):
    """Divide em grupos vizinhos de ate 40 triangulos; os enormes ficam a parte para nao inchar a caixa dos outros."""
    out = []; g = np.ptp(t, axis=1)[:, [0, 2]].max(1) > 10
    pilha = [t[g], t[~g]]
    while pilha:
        q = pilha.pop()
        if not len(q): continue
        if len(q) > 40:
            c = q.mean(1); e = int(np.ptp(c, axis=0).argmax()); o = np.argsort(c[:, e], kind='stable'); m = len(q) // 2; pilha += [q[o[:m]], q[o[m:]]]; continue
        p = q.reshape(-1, 3); a, b = p.min(0), p.max(0); x0, z0 = np.floor((a[[0, 2]] - [ix * T, -iy * T]) * 256).astype(int)
        o = np.array([x0 / 256 + ix * T, a[1], z0 / 256 - iy * T]); pxz = max(1, int(np.ceil((b - o)[[0, 2]].max() / 1023 * 4096))); py = max(1, int(np.ceil((b[1] - a[1]) / 4095 * 4096)))
        v = np.round((p - o) * 4096 / [pxz, py, pxz]).astype('i8'); v = np.clip(v, 0, [1023, 4095, 1023]); u, ind = np.unique(v[:, 0] | v[:, 1] << 10 | v[:, 2] << 22, return_inverse=True); f = ind.reshape(-1, 3)
        f = f[(f[:, 0] != f[:, 1]) & (f[:, 1] != f[:, 2]) & (f[:, 0] != f[:, 2])]
        if not len(f): continue
        d = u.astype('<u4').tobytes() + f.astype('u1').tobytes(); out.append((struct.pack('<2hf4B2H', x0, z0, a[1], len(u) - 1, len(f), cls, 0, pxz, py), d + b'\0' * (-len(d) % 4)))
    return out
def um(i):
    ix, iy, y0, *b, m = G['c'][i]; T = G['T']; setor, tam, geo, nl, np_ = m; O = [o for dx in (-1, 0, 1) for dy in (-1, 0, 1) for o in G['o'].get((ix + dx, iy + dy), ())]; B = []
    if nl or i in G['e']:
        f = G.setdefault('f', {}); k = setor // SETP
        if k not in f: f[k] = open(os.path.join(R, f'MUNDO{k}.DAT'), 'rb')
        ey = 64 if b[4] - y0 > 254 else 128; A = []; fontes = []
        if nl: f[k].seek(setor % SETP * 2048); fontes.append((f[k].read(geo), np_))
        if i in G['e']:
            e = G['e'][i]; fe = f.setdefault('e', None) or open(os.path.join(saida, 'EXTRA.DAT'), 'rb'); f['e'] = fe; fe.seek(e[0] * 2048); fontes.append((fe.read(e[2]), e[3]))
        for d, np_, j in ((d, n_, j) for d, n_ in fontes for j in range(n_)):
            tex, fl, ini, n = struct.unpack_from('<2H2I', d, 16 * j)
            if fl & 15: continue
            for l in range(ini, ini + n):
                c = struct.unpack_from('<2I', d, 16 * np_ + 32 * l + 24); v = np.frombuffer(d, '<i2', c[1] * 4, c[0]).reshape(-1, 4)[:, :3]; A.append(v[:len(v) // 3 * 3].reshape(-1, 3, 3))
        if A:
            t = np.concatenate(A).astype(float) / [512, ey, 512] + [ix * T, y0, -iy * T]; fora = np.zeros(len(t), bool)
            for a, b_, pc, r, tp in O: fora |= ((t >= a - .04) & (t <= b_ + .04)).all((1, 2)) & (t[:, :, 1].max(1) > a[1] + .07)
            t = t[~fora]; n = np.cross(t[:, 1] - t[:, 0], t[:, 2] - t[:, 0]); l = np.linalg.norm(n, axis=1); ar = l / 2; ny = np.abs(n[:, 1]) / (l + 1e-12); maior = np.linalg.norm(t - np.roll(t, 1, 1), axis=2).max(1); fino = l / (maior + 1e-9)
            ch = (ny > .35) & (ar > CH_MIN) & (fino > .11); pa = (ny <= .6) & (ar > PA_MIN) & (maior > .45) & (fino > .13)
            # parede so interessa onde alguem alcanca: perto de algum chao logo abaixo, ou grande
            if pa.any() and ch.any():
                c = t[ch]; cel = {}
                for q0, q1, ya, yb in zip(*(np.floor(c[:, :, e].mean(1) / 4).astype(int) for e in (0, 2)), c[:, :, 1].min(1), c[:, :, 1].max(1)): cel.setdefault((q0, q1), []).append((ya, yb))
                chaos = {}
                for (q0, q1), v in cel.items():
                    for e0 in (-1, 0, 1):
                        for e1 in (-1, 0, 1): chaos.setdefault((q0 + e0, q1 + e1), []).extend(v)
                chaos = {k_: np.array(v) for k_, v in chaos.items()}; idx = np.flatnonzero(pa & (ar < 8)); cw = np.floor(t[idx].mean(1)[:, [0, 2]] / 4).astype(int); lo, hi = t[idx][:, :, 1].min(1), t[idx][:, :, 1].max(1)
                for i_, (q0, q1), a0, a1 in zip(idx, cw, lo, hi):
                    v = chaos.get((q0, q1))
                    if v is not None and not ((v[:, 0] < a1) & (v[:, 1] > a0 - 2.6)).any(): pa[i_] = False
            for cls, s in ((0, ch & ~pa), (1, ch & pa), (2, pa & ~ch)): B += blocos(t[s], cls, T, ix, iy)
    P = b''
    for a, b_, pc, r, tp in G['o'].get((ix, iy), ())[:200]:
        mx, mz = (a[0] + b_[0]) / 2, (a[2] + b_[2]) / 2; u8 = lambda v: int(np.clip(round(v), 0, 255)); s8 = lambda v: int(np.clip(round(v), -127, 127))
        P += struct.pack('<2hf5B2bB', int((mx - ix * T) * 256), int((mz + iy * T) * 256), a[1], u8((b_[1] - a[1]) * 20), u8((b_[0] - a[0]) * 25), u8((b_[2] - a[2]) * 25), u8(r * 100), tp, s8((pc[0] - mx) * 25), s8((pc[2] - mz) * 25), 0)
    B = B[:65535]; return struct.pack('<2H', len(B), len(P) // 16) + b''.join(h for h, _ in B) + b''.join(d for _, d in B) + P
def inicia(c, o, T, e): G.update(c=c, o=o, T=T, e=e)
if __name__ == '__main__':
    T, C = le_idx(); O = objetos(T); ini = 0; idx = b''
    E = {}; fe = os.path.join(saida, 'EXTRA.IDX')
    if os.path.exists(fe): d = open(fe, 'rb').read(); E = {x[0]: x[1:] for x in struct.iter_unpack('<5I', d[8:8 + 20 * struct.unpack_from('<I', d, 4)[0]])}
    with mp.Pool(NP, inicia, (C, O, T, E)) as pool, open(os.path.join(saida, 'COLIS.DAT'), 'wb') as f:
        for d in pool.imap(um, range(len(C)), 16): f.write(d); idx += struct.pack('<2I', ini, len(d)); ini += len(d)
    open(os.path.join(saida, 'COLIS.IDX'), 'wb').write(idx); t = np.frombuffer(idx, '<u4')[1::2]; print(f'COLIS.DAT {ini / 2**20:.0f} MB; por chunk media {t.mean() / 1024:.1f} KB, p90 {np.percentile(t, 90) / 1024:.1f}, maior {t.max() / 1024:.0f}')

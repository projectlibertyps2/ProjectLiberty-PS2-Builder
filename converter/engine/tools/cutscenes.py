"""As apresentacoes originais do Perestroika (show_1 a show_8 da copia do jogador) -> CABARE.DAT (modelos, animacao e camera) e SHOW.DAT (som).
Com CLUBE=1 no ambiente: os stand-ups do clube de comedia (cm1 a cm3 Ricky Gervais, cm5 a cm7 Katt Williams) -> COMEDIA.DAT e STANDUP.DAT, no mesmo formato.
Uso: cutscenes.py <pasta do GTA IV> <saida> <pasta de trabalho> [modelos|cenas|som N]
A cena do jogo usa a origem do MLO do cabare virada 180 graus: sala do motor = (-x, z - .1638, y).
CABARE.DAT, em setores: u32 {marca, modelos, partes, bytes do cabecalho}; modelo {u32 setor, bytes}; parte {u32 show; f32 inicio, dur; u32 quadros, objetos, bytes por quadro, quadros por bloco, setores por bloco, setor, onde estao os objetos};
objeto {u16 modelo, ossos}, osso {u32 o que muda (1 giro, 2 posicao); s16 q[4]; f32 p[3]}. Quadro (15 por s): s16 {corte, x, y, z (/1024), rumo, altura, tombo (/10430), fov (/100)}, depois por objeto e osso o que muda: q[4] (/32767), p[3] (/1024)."""
import os, re, struct, subprocess, sys, numpy as np
AQUI = os.path.dirname(os.path.abspath(__file__)); RX = os.path.join(AQUI, '..', '..', 'tools', 'redux'); sys.path += [os.path.join(RX, 'read'), os.path.join(RX, 'reduce'), AQUI]
import rage, texture as X
g, saida, trab, modo = sys.argv[1:5]; k = rage.chave(os.path.join(g, 'GTAIV.exe')); img = lambda *p: rage.Img(os.path.join(g, *p), k)
cu, pr = img('pc', 'anim', 'cuts.img'), img('pc', 'anim', 'cutsprops.img'); FPS, POR = 15, 30
MANSAO = bool(os.environ.get('MANSAO')); CENA = int(os.environ.get('CENA', 0)); CLUBE = bool(os.environ.get('CLUBE')) or MANSAO or CENA > 0  # MANSAO=1: a cena 'The Cousins Bellic' (rom1_b) no apartamento de Hove Beach -> MANSAO.DAT e MANSAOS.DAT
CENAS = [f'cm{n}' for n in (1, 5, 2, 6, 3, 7)] if CLUBE else [f'show_{n}' for n in range(1, 9)]; ARQ, ARQ_SOM = ('COMEDIA.DAT', 'STANDUP.DAT') if CLUBE else ('CABARE.DAT', 'SHOW.DAT')
if MANSAO: CENAS, ARQ, ARQ_SOM = ['rom1_b'], 'MANSAO.DAT', 'MANSAOS.DAT'
# CENA=1 a 6: cenas da historia no proprio lugar do mapa -> CENAn.DAT e CENASS.DAT (o som das seis). 5 e 6 sao a abertura: a parte dentro do navio (sala 32) e a do cais. Centro: ponto do mapa que vira a origem da cena
HIST = [('fin_1bb', '', (-650., -697., 8.)), ('fin_1ab', '', (-650., -697., 8.)), ('rom8_c', '', (776., 233., 4.)), ('rp_14', '', (2307., 172., 5.)), ('intro', 'intro', (-342.237, -1500.245, 14.086)), ('intro', 'rom1', (752., -212., 5.)),
        # r73: cenas de abertura de cinco missoes. Dentro de sala: a origem e a da sala no mapa, com o giro dela (y, w do quaternio z)
        ('rom2_a', '', (810.7222, -272.6082, 14.3378)), ('vla1_a', '', (930.3748, -494.2084, 14.4846)), ('fau5_a', '', (1315.5872, -848.5546, 14.9737)), ('n1_a2', '', (-83.3306, 56.0897, 72.4122)), ('imbhst', '', (-13.012, -469.463, 14.407))]  # r74: a 11 e o assalto ao banco (Three Leaf Clover)
import scene_table as ST
assert len(HIST) == 11; HIST += [(ST.MORE[n_][0], '', ST.origin(n_)) for n_ in range(12, ST.LAST + 1)]  # r88: the scenes the missions ask for
EMPURRA = {7: ((112.47, 121, .80),), 9: ((12.17, 15.37, .85),)}  # cena: (de, ate, metros)
GIRO_ = {7: (-1., 0.), 8: (.7071068, .7071068), 9: (.7071068, .7071068), 10: (.7071068, .7071068)}  # giro da sala no arquivo do mapa
GIRO_.update({n_: ST.turn(n_) for n_ in ST.MORE if ST.turn(n_)})
if CENA: CENAS, ARQ, ARQ_SOM = [HIST[CENA - 1][0]], f'CENA{CENA}.DAT', 'CENASS.DAT'
AQUI_ = np.zeros(3); CARN = re.findall(r'"([a-z0-9_]+)"', re.search(r'CARN\[\] = \{(.*?)\};', open(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'src', 'gameplay', 'car_names.h'), encoding='utf-8').read()).group(1)); CARRO = {'police', 'speedo', 'rom', 'schafter'} | (set(CARN) if CENA > 11 else set())  # AQUI_: origem da parte em relacao ao centro; os carros sao os do proprio jogo no PS2, o arquivo so diz onde param
if CENA in (39, 40): CARRO = CARRO - {'banshee'}  # Brucie's garage is a room, where the engine draws no traffic cars: the car goes in the scene as an object
MLO = np.array([-329.3514, 182.6002, 13.7959]); ORIGEM = np.array([-330.43, 170.663, 18.59])  # o clube no mapa (virado 90 graus) e a origem das cenas dele
def lugar(l, q):
    """cena do clube -> eixos que o motor espera (sala virada 180 graus, +.1638 na altura)"""
    if CENA in GIRO_:  # tira o giro da sala: o mapa guarda o giro ao contrario, entao aplicar o do arquivo ja desfaz
        gq = np.tile([0, 0, *GIRO_[CENA]], (len(q), 1)); l = gira(gq[:len(l)] if len(l) <= len(q) else np.tile(gq[:1], (len(l), 1)), l + AQUI_); q = qmul(gq, q); return np.column_stack([-l[:, 0], -l[:, 1], l[:, 2] + .1638]), qmul(np.tile([0, 0, 1., 0], (len(q), 1)), q)
    if MANSAO or CENA: l = l + AQUI_; return np.column_stack([-l[:, 0], -l[:, 1], l[:, 2] + .1638]), qmul(np.tile([0, 0, 1., 0], (len(q), 1)), q)  # a origem da cena e a do apartamento (MLO shitholesave, sem giro)
    if not CLUBE: return l, q
    w = l + ORIGEM - MLO; h = np.sqrt(.5); return np.column_stack([-w[:, 1], w[:, 0], w[:, 2] + .1638]), qmul(np.tile([0, 0, h, h], (len(q), 1)), q)
PASSO = np.array([7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767])
def codifica(x):
    """todos os blocos ao mesmo tempo: cada um comeca na propria amostra, com um passo tirado do proprio sinal"""
    n = len(x) // 4096; s = np.clip(x[:n * 4096], -32768, 32767).astype(int).reshape(n, 4096); p = s[:, 0].copy(); ix = np.clip(np.searchsorted(PASSO, np.abs(np.diff(s[:, :64])).mean(1)), 0, 88); cab = np.stack([p & 255, p >> 8 & 255, ix, ix * 0], 1).astype('u1'); q4 = np.zeros((n, 4096), 'u1'); A = np.array([-1, -1, -1, -1, 2, 4, 6, 8])
    for j in range(8, 4096):
        st = PASSO[ix]; d = s[:, j] - p; sg = d < 0; d = np.abs(d); a = d >= st; d = d - a * st; b = d >= st >> 1; d = d - b * (st >> 1); c = d >= st >> 2; dl = (st >> 3) + a * st + b * (st >> 1) + c * (st >> 2); q = a * 4 + b * 2 + c
        p = np.clip(np.where(sg, p - dl, p + dl), -32768, 32767); ix = np.clip(ix + A[q], 0, 88); q4[:, j] = q + sg * 8
    return np.concatenate([cab, q4[:, 8::2] | q4[:, 9::2] << 4], 1)
FORA = ('cs_cord', 'cscabdrape', 'cscabsidecurt', 'csliberty', 'csiv') + tuple('cstitle' + x for x in ('bg', 'sb', 'sc', 'sd', 'sintroa2', 'sintroa3', 'srom1a'))  # paradas o tempo todo: a sala ja tem as dela
def partes():
    out = []
    for n, cena_ in enumerate(CENAS):
        t = cu.ler(cena_ + '.cut').split(b'\0')[0].decode('latin1'); ini = 0
        for s in t.split('[SECTION_START]')[1:]:
            f = lambda x: [l.strip() for l in re.search(rf'\[{x}\](.*?)\[/{x}\]', s, re.S).group(1).split('\n') if l.strip()] if f'[{x}]' in s else []
            if not f('ANIM') or CENA and not f('ANIM')[0].lower().startswith(HIST[CENA - 1][1]): continue
            dur = float(f('DURATION')[0]) / 1000; ms = [l.lower().split() for l in f('MODELS')]
            if CENA == 5: ms = [m for m in ms if m[1] not in CARRO]
            out.append(dict(cam=f('CAMERA')[0].split()[0].lower() if f('CAMERA') else 'camera_0', off=np.array([float(x) for x in f('OFFSET')[0].split()[:3]]) if f('OFFSET') else np.zeros(3), show=n, ini=ini, dur=dur, wad=f('ANIM')[0], objs=[(m[1], m[2], m[3] if len(m) > 3 and (m[1].startswith('cs_') or m[1] == 'player' or CENA and len(m) > 4) else None) for m in ms if m[1] not in FORA])); ini += dur
    return out
def mat(p, q):
    x, y, z, w = q; M = np.eye(4); M[:3, 3] = p
    M[:3, :3] = [[1-2*(y*y+z*z), 2*(x*y-z*w), 2*(x*z+y*w)], [2*(x*y+z*w), 1-2*(x*x+z*z), 2*(y*z-x*w)], [2*(x*z-y*w), 2*(y*z+x*w), 1-2*(x*x+y*y)]]; return M
def qmul(a, b):
    ax, ay, az, aw = np.moveaxis(a, -1, 0); bx, by, bz, bw = np.moveaxis(b, -1, 0)
    return np.stack([aw*bx + ax*bw + ay*bz - az*by, aw*by - ax*bz + ay*bw + az*bx, aw*bz + ax*by - ay*bx + az*bw, aw*bw - ax*bx - ay*by - az*bz], -1)
def gira(q, v): t = 2 * np.cross(q[..., :3], v); return v + q[..., 3:4] * t + np.cross(q[..., :3], t)
def canal(r, o, nq):
    t = r.u32(o + 4)
    if t == 0x400: return np.full(nq, struct.unpack_from('<f', r.s, o + 8)[0], 'f8')
    if t == 0x100: v = np.frombuffer(r.s, '<f4', r.u16(o + 12), r.p(o + 8)).astype('f8')
    elif t in (0x900, 0xd00): return np.tile(np.frombuffer(r.s, '<f4', 4 if t == 0x900 else 3, r.p(o + 8)).astype('f8'), (nq, 1))
    elif t == 0x600:
        p, bits, q = r.p(o + 8), r.u32(o + 12), r.u32(o + 16); sc, b0 = struct.unpack_from('<2f', r.s, o + 20)
        x = np.unpackbits(np.frombuffer(r.s, 'u1', (bits * q + 7) // 8, p), bitorder='little')[:bits * q].reshape(q, bits); v = b0 + sc * (x.astype('i8') << np.arange(bits)).sum(1)
    else: raise ValueError(hex(t))
    return np.full(nq, v[0]) if len(v) == 1 else np.pad(v, (0, max(nq - len(v), 0)), 'edge')[:nq]
W_ = {}
def trilhas(wad, nome):
    """{(tipo, osso): valores por quadro}, com todos os blocos emendados"""
    if wad not in W_: r = rage.Rsc(cu.ler(next(x for x in cu.itens if x.lower() == wad.lower() + '.wad'))); n = r.u16(0x14); W_[wad] = r, dict(zip(struct.unpack_from(f'<{n}I', r.s, r.p(0x10)), r.lista(0x18)))
    r, D = W_[wad]; an = D.get(rage.jenkins(nome))
    if an is None: return None
    tot = r.u16(an + 8); P = []
    for bl in r.lista(an + 0x14):
        nq = r.u32(bl + 12); T = {}
        for t in r.lista(bl):
            c = [canal(r, r.p(t + 4 + 4 * j), nq) for j in range(r.u32(t + 20))]
            if c: T[r.s[t], r.u16(t + 2)] = (c[0] if c[0].ndim == 2 else np.column_stack(c))[:, :3 if r.s[t] in (0, 5, 7) else 4]
        P.append((nq, T))
    out = {}
    for ch in P[0][1]:
        v = np.concatenate([T[ch] if i == len(P) - 1 or nq * len(P) == tot else T[ch][:-1] if nq * len(P) > tot else T[ch] for i, (nq, T) in enumerate(P)]); out[ch] = v[:tot] if len(v) >= tot else np.pad(v, ((0, tot - len(v)), (0, 0)), 'edge')
    return out
GENTE = {'cs_magician': 0, 'cs_assistant': 0, 'cs_melody': 0, 'cs_eli_jester': 0, 'm_y_cowboy_01': 0, 'cs_ricky': 0, 'cs_kat': 0, 'cs_roman_d': 0, 'player': 0}
ehGente = lambda m: m in GENTE or bool(CENA and re.match(r'cs_|ig_|[mf]_[ymo]_', m))
MANTEM = ('Char', 'Char_Pelvis', 'Char_Spine', 'Char_Spine1', 'Char_Spine2', 'Char_Spine3', 'Char_Neck', 'Char_Head', 'C_jawJnt') + tuple(f'Char_{l}_{x}' for l in 'LR' for x in ('Thigh', 'Calf', 'Foot', 'Clavicle', 'UpperArm', 'Forearm', 'Hand'))
ROSTO = tuple(f'{l}_{x}' for l in 'lr' for x in ('cornerLipJnt', 'uppLipJnt', 'loLipJnt', 'browaJnt', 'browbJnt', 'uppLidJnt', 'loLidJnt', 'EyeJnt'))  # so nos comediantes: um artista por cena, visto de perto
# r74: o rosto inteiro (bochechas, testa, e os ossos FB_ dos pedestres comuns). Faltando as bochechas, a pele esticava entre elas e os labios, que se mexem
eRosto = lambda n: bool(re.match(r'([lr]_\w+|C_jaw|C_fore)', n) and not re.search('roll', n, re.I) and (n.endswith('Jnt') or n == 'C_forehead') or re.match(r'(Point)?FB_', n)) if CLUBE else n in ('C_jawJnt', 'FB_C_Jaw')
# ossos de torcao do jogo: no esqueleto pendem do osso de cima (o do punho, do BRACO; o do braco, da clavicula) e a cena nao os anima, quem gira e o jogo. Sem isso o punho ficava para tras e esticava.
# osso -> (osso que ele segue, de quem vem a torcao, quanto)
TORCE = {f'Char_{l}_ForeTwist': (f'Char_{l}_Forearm', f'Char_{l}_Hand', .85) for l in 'LR'} | {f'{l}_ArmRoll': (f'Char_{l}_UpperArm', f'Char_{l}_UpperArm', -.6) for l in 'LR'}; MANTEM += tuple(TORCE)
def torcao(TR, E, O, alvo):
    """giro do osso auxiliar em volta do proprio eixo (x), quadro a quadro, no espaco do osso que ele segue"""
    _, fonte, f = TORCE[alvo]; j = next(i for i, o in enumerate(O) if o[0] == fonte); q = TR.get((1, E[j])); r = np.array(O[j][3]); inv = r * [-1, -1, -1, 1]
    if q is None: return None
    q = q[:, :4] / np.linalg.norm(q[:, :4], axis=1, keepdims=True); R = np.tile(inv, (len(q), 1)); d = qmul(q, R) if f > 0 else qmul(R, q); a = 2 * np.arctan2(d[:, 0], d[:, 3]); a = (a + np.pi) % (2 * np.pi) - np.pi; a = np.unwrap(a) if np.ptp(a) < 6 else a; a = a * f / 2
    return np.column_stack([np.sin(a), a * 0, a * 0, np.cos(a)])
def ossos(m):
    """[(nome, etiqueta, pai, p, q, inv)] do esqueleto do jogo"""
    if m + '.wdr' in pr.itens: r = rage.Rsc(pr.ler(m + '.wdr')); sk = r.p(0xC)
    else: r = rage.Rsc(img('pc', 'models', 'cdimages', 'vehicles.img').ler(m + '.wft')); sk = r.p(r.p(0xB4) + 0xC)  # a vehicle that takes part in the scene
    if not sk: return r, [('raiz', 0, -1, np.zeros(3), np.array([0, 0, 0, 1.]))]
    b = r.p(sk); n = r.u16(sk + 0x14); pai = [-1] * n
    for i in range(n):
        c = r.p(b + 0xE0 * i + 0xC)
        while c: pai[(c - b) // 0xE0] = i; c = r.p(c + 8)
    return r, [(r.txt(r.p(b + 0xE0 * i)), r.u16(b + 0xE0 * i + 0x16), pai[i], np.array(struct.unpack_from('<3f', r.s, b + 0xE0 * i + 0x20)), np.array(struct.unpack_from('<4f', r.s, b + 0xE0 * i + 0x40))) for i in range(n)]
def quat(M):
    K = np.array([[M[0, 0] - M[1, 1] - M[2, 2], 0, 0, 0], [M[0, 1] + M[1, 0], M[1, 1] - M[0, 0] - M[2, 2], 0, 0], [M[0, 2] + M[2, 0], M[1, 2] + M[2, 1], M[2, 2] - M[0, 0] - M[1, 1], 0], [M[2, 1] - M[1, 2], M[0, 2] - M[2, 0], M[1, 0] - M[0, 1], M[0, 0] + M[1, 1] + M[2, 2]]]); v = np.linalg.eigh(K)[1][:, -1]; return v if v[3] >= 0 else -v
def lePed(m):
    d = open(os.path.join(trab, m + '.ped'), 'rb').read(); nb, nv, nt, nx = struct.unpack_from('<4I', d); O = []
    for i in range(nb): f = struct.unpack_from('<19fi24s', d, 16 + 104 * i); O.append((f[20].split(b'\0')[0].decode(), f[19], np.array(f[:3]), np.array(f[3:7])))
    q = 16 + 104 * nb; V = np.frombuffer(d, np.dtype([('p', '<f4', 3), ('uv', '<f4', 2), ('b', 'u1', 4), ('w', 'u1', 4)]), nv, q); q += nv * 28; T = np.frombuffer(d, '<u2', nt * 4, q); q += nt * 8; q += -q % 16
    nm = [o[0] for o in O]; G = globais(O)
    for i, (n, pa, l, q_) in enumerate(O):  # os de torcao passam a pender do osso que seguem
        if n in TORCE and TORCE[n][0] in nm: pa = nm.index(TORCE[n][0]); L = np.linalg.inv(G[pa]) @ G[i]; O[i] = (n, pa, L[:3, 3], quat(L)); assert pa < i
    return O, V.copy(), T, nx, d[q:]
def etiquetaNiko():
    d = open(os.path.join(g, 'pc', 'models', 'cdimages', 'playerped.rpf'), 'rb').read(); _, ts, n, _, enc = struct.unpack_from('<4s4I', d); t = d[0x800:0x800 + ts]; t = rage.aes(k, t) if enc else t
    for i in range(1, n):
        a, b, c, e = struct.unpack_from('<4I', t, i * 16); o = n * 16 + a
        if not c & 0x80000000 and t[o:t.index(b'\0', o)].lower() == b'player.wft':
            res = (e & 0xc0000000) == 0xc0000000; off = c & 0x7fffff00 if res else c; r = rage.Rsc(d[off:off + (b if res else e & 0xbfffffff)]); sk = r.p(r.p(0xB4) + 0xC); b_ = r.p(sk); return [r.u16(b_ + 0xE0 * j + 0x16) for j in range(r.u16(sk + 0x14))]
def etiquetas(m):
    if m == 'player': return etiquetaNiko()
    im = pr if m + '.wft' in pr.itens else img('pc', 'models', 'cdimages', 'componentpeds.img'); r = rage.Rsc(im.ler(m + '.wft')); sk = r.p(r.p(0xB4) + 0xC); b = r.p(sk)
    return [r.u16(b + 0xE0 * i + 0x16) for i in range(r.u16(sk + 0x14))]
def globais(O):
    G = []
    for n, p, l, q in O: G.append((G[p] if p >= 0 else np.eye(4)) @ mat(l, q))
    return G
def grava(nome, O, V, T, nx, tx):
    """O: (nome, pai, p, q, inv 4x4)"""
    b = struct.pack('<4I', len(O), len(V), len(T) // 4, nx)
    for n, p, l, q, inv in O: b += struct.pack('<19fi24s', *l, *q, *inv[:3].ravel(), p, n.encode()[:23])
    b += V.tobytes() + T.astype('<u2').tobytes(); b += b'\0' * (-len(b) % 16) + tx; open(os.path.join(trab, nome + '.mod'), 'wb').write(b); print(nome, len(O), 'ossos', len(V), 'vertices', len(T) // 4, 'triangulos', len(b) // 1024, 'KB')
def modeloGente(m):
    O, V, T, nx, tx = lePed(m); E = etiquetas(m); pose = next(p for p in PARTES if any(o[0] == m for o in p['objs'])); nome = next(o[1] for o in pose['objs'] if o[0] == m); TR = trilhas(pose['wad'], nome)
    dedo = lambda n: 'Finger' in n; comRosto = not CENA or any(o[0] == m and o[2] for p in PARTES for o in p['objs']); fica = [i for i, o in enumerate(O) if (o[0] in MANTEM or eRosto(o[0]) and comRosto) and (o[1] < 0 or O[o[1]][0] in MANTEM or eRosto(O[o[1]][0]))]; fica += [i for i, o in enumerate(O) if m == 'player' and dedo(o[0])]; novo = {b: i for i, b in enumerate(fica)}; G = globais(O); inv = [np.linalg.inv(x) for x in G]; quem, B = [], []
    for i, (n, p, l, q) in enumerate(O):
        c = i; cad = []
        while c not in novo: cad.append(c); c = O[c][1]
        R = np.eye(4)
        for j in reversed(cad):  # os dedos ficam na pose media do numero; o resto acompanha o osso que segue
            qj = O[j][3]
            if dedo(O[j][0]) and (1, E[j]) in TR: v = TR[1, E[j]]; v = v * np.sign((v @ v[len(v) // 2]))[:, None]; qj = v.mean(0); qj /= np.linalg.norm(qj)
            R = R @ mat(O[j][2], qj)
        quem.append(novo[c]); B.append(G[c] @ R @ inv[i])
    B = np.array(B); P = np.column_stack([V['p'], np.ones(len(V))]); w = V['w'] / 255; V['p'] = np.einsum('vk,vkij,vj->vi', w, B[V['b']], P)[:, :3]; nb = np.array(quem)[V['b']]
    for i in range(len(V)):
        d = {}
        for b, x in zip(nb[i], V['w'][i]): d[int(b)] = d.get(int(b), 0) + int(x)
        s = sorted(d.items(), key=lambda t: -t[1])[:4]; s = [x for x in s if x[1]] + [(s[0][0], 0)] * 4; V['b'][i] = [x[0] for x in s[:4]]; V['w'][i] = [x[1] for x in s[:4]]
    pai = lambda i: next((novo[p] for p in iter(lambda c=[i]: c.__setitem__(0, O[c[0]][1]) or c[0], -1) if p in novo), -1); N = []
    for i in fica: pa = pai(i); L = (np.linalg.inv(G[fica[pa]]) if pa >= 0 else np.eye(4)) @ G[i]; N.append((O[i][0], pa, L[:3, 3], O[i][3], inv[i])); assert O[i][1] < 0 or O[i][1] in novo, O[i][0]
    grava(m, N, V, T, nx, tx)
    if m == 'player': open(os.path.join(AQUI, '..', 'src', 'gameplay', 'niko_bones.h'), 'w').write('/* ossos do Niko gravados nas cenas (cutscenes.py), na ordem do arquivo: nome e pai */\n' + ', '.join('{"%s", %d}' % (x[0], x[1]) for x in N) + '\n')
def modeloObj(m):
    r, O = ossos(m)
    if m + '.wdr' not in pr.itens:  # a vehicle: one stiff piece on the first bone
        vi = img('pc', 'models', 'cdimages', 'vehicles.img'); TX = {**rage.texturas(rage.Rsc(vi.ler('vehshare.wtd'))), **rage.texturas(rage.Rsc(vi.ler(m + '.wtd')))} if 'vehshare.wtd' in vi.itens else rage.texturas(rage.Rsc(vi.ler(m + '.wtd'))); G = globais([(o[0], o[2], o[3], o[4]) for o in O]); V, T, tx, usa, nv = [], [], b'', {}, 0
        for ma in rage.fragmento(r)['lods'][0]:
            if ma['tex'] not in TX or len(ma['pos']) < 3: continue
            A = np.zeros(len(ma['pos']), np.dtype([('p', '<f4', 3), ('uv', '<f4', 2), ('b', 'u1', 4), ('w', 'u1', 4)])); A['p'] = ma['pos']; A['uv'] = ma['uv']; A['w'][:, 0] = 255
            if ma['tex'] not in usa:
                if len(usa) == 8: continue
                usa[ma['tex']] = len(usa); tx += textura(TX[ma['tex']], 64)
            V.append(A); T.append(np.column_stack([ma['tri'].astype(int) + nv, np.full(len(ma['tri']), usa[ma['tex']])])); nv += len(A)
        V, T = reduz(m, V, T); grava(m, [(o[0], o[2], o[3], o[4], np.linalg.inv(x)) for o, x in zip(O, G)], np.concatenate(V), np.concatenate(T).ravel(), len(usa), tx); return
    D = rage.drawable(r); TX = rage.texturas(r, D['txd']) if D['txd'] else {}; G = globais([(o[0], o[2], o[3], o[4]) for o in O]); V, T, tx, usa, nv, gi = [], [], b'', {}, 0, 0
    for mo in r.lista(r.p(0x40)):
        skin = r.s[mo + 0x15] if len(O) > 1 else 0
        for ge in r.lista(mo + 4):
            ma = D['lods'][0][gi]; gi += 1; vb = r.p(ge + 0xc); n, st, dc = r.u16(vb + 4), r.u32(vb + 0xc), r.p(vb + 0x10); de = rage._decl(r.u32(dc), struct.unpack_from('<Q', r.s, dc + 8)[0]); bb, vo = r.dado(vb + 8); v = np.frombuffer(bb, 'u1', n * st, vo).reshape(n, st)
            A = np.zeros(n, np.dtype([('p', '<f4', 3), ('uv', '<f4', 2), ('b', 'u1', 4), ('w', 'u1', 4)])); A['p'] = ma['pos']; A['uv'] = ma['uv']; A['w'][:, 0] = 255
            if 1 in de and 2 in de and len(O) > 1:
                pal = np.frombuffer(r.s, '<u2', r.u16(ge + 0x3e), r.p(ge + 0x38)) if r.u16(ge + 0x3e) else np.arange(256); w = rage._campo(v, *de[1])[:, [2, 1, 0, 3]].astype('f8') / 255; bi = pal[np.minimum(rage._campo(v, *de[2])[:, [2, 1, 0, 3]].astype(int), len(pal) - 1)]; o = np.argsort(-w, 1); w, bi = np.take_along_axis(w, o, 1), np.take_along_axis(bi, o, 1)
                w8 = np.round(w / np.maximum(w.sum(1, keepdims=True), 1e-6) * 255).astype(int); w8[:, 0] += 255 - w8.sum(1); A['b'], A['w'] = np.where(w8 > 0, bi, bi[:, :1]), w8
            elif len(O) > 1: print('  sem pele:', m, 'osso do pedaco', r.s[mo + 0x14: mo + 0x18].hex())
            nome = ma['tex'] if ma['tex'] in TX else next(iter(TX), None)
            if nome not in usa: usa[nome] = len(usa); tx += textura(TX[nome], 128 if m in ('cscabaretcurtain', 'cscastleset', 'cscowboyset', 'csmagicbox', 'cssawtable', 'csboard') else 64)
            V.append(A); T.append(np.column_stack([ma['tri'].astype(int) + nv, np.full(len(ma['tri']), usa[nome])])); nv += n
    if CENA: V, T = reduz(m, V, T)
    if len(usa) > 8:  # o jogo aceita 8 texturas por modelo: as menos usadas passam a usar a de cor mais parecida
        tam_ = len(tx) // len(usa); peda = [tx[i * tam_:(i + 1) * tam_] for i in range(len(usa))]; TT = np.concatenate(T); qt = np.bincount(TT[:, 3], minlength=len(usa)); fica = sorted(np.argsort(-qt)[:8]); med = []
        for x in peda: pal = np.frombuffer(x, 'u1', 64, 16).reshape(16, 4)[:, :3].astype(float); px = np.frombuffer(x, 'u1', offset=80, count=2048); med.append(pal[np.concatenate([px & 15, px >> 4])].mean(0))
        novo_ = np.array([fica.index(i) if i in fica else int(np.argmin([np.linalg.norm(med[i] - med[j]) for j in fica])) for i in range(len(usa))]); TT[:, 3] = novo_[TT[:, 3]]; print('  texturas', m, len(usa), '-> 8'); T = [TT]; tx = b''.join(peda[i] for i in fica); usa = dict.fromkeys(fica)
    grava(m, [(o[0], o[2], o[3], o[4], np.linalg.inv(x)) for o, x in zip(O, G)], np.concatenate(V), np.concatenate(T).ravel(), len(usa), tx)
TETO = {'zombieb': 1500, 'csak47': 520, 'csshotgun': 420, 'cspistol': 300, 'cshandcuff': 260, 'cstrolley': 1100, 'csjewel': 260, 'csmarbellawhe': 130, 'cscrane': 1700, 'csramp': 450}
def reduz(m, V, T):
    """objetos densos: cada material reduzido no Blender, com o mesmo redutor dos personagens"""
    tot = sum(len(t) for t in T); alvo = TETO.get(m, 2600 if m == 'banshee' else 400)
    if tot <= alvo * 1.2: return V, T
    import tempfile
    src = open(os.path.join(AQUI, 'character.py'), encoding='utf-8').read(); i = src.index('REDUTOR = r"""') + 14; cod = src[i:src.index('"""', i)]; ent = {}; ini = 0; tx_ = []
    for j, (v, t) in enumerate(zip(V, T)): n = f'{j:03d}'; ent.update({n + '|p': v['p'], n + '|uv': v['uv'], n + '|w': v['w'] / 255, n + '|b': v['b'].astype(int), n + '|t': t[:, :3] - ini, n + '|alvo': max(6, int(alvo * len(t) / tot))}); ini += len(v); tx_.append(int(t[0, 3]))
    with tempfile.TemporaryDirectory() as tmp:
        a_, b_, s_ = (os.path.join(tmp, x) for x in ('in.npz', 'out.npz', 'r.py')); np.savez(a_, **ent); open(s_, 'w').write(cod); subprocess.run([os.path.abspath(os.path.join(os.path.dirname(sys.executable), '..', '..', '..', 'blender.exe')), '-b', '--factory-startup', '-P', s_, '--', a_, b_], capture_output=True)
        with np.load(b_) as z: M = {x: z[x] for x in z.files}
    V2, T2, nv = [], [], 0
    for j in range(len(V)):
        n = f'{j:03d}'; t = M[n + '|t'].reshape(-1, 3)
        if not len(t): continue
        A = np.zeros(len(M[n + '|p']), V[0].dtype); A['p'] = M[n + '|p']; A['uv'] = M[n + '|uv']; A['b'] = M[n + '|b']; w = np.round(M[n + '|w'] * 255).astype(int); w[:, 0] += 255 - w.sum(1); A['w'] = np.clip(w, 0, 255); V2.append(A); T2.append(np.column_stack([t + nv, np.full(len(t), tx_[j])])); nv += len(A)
    print('  reduzido', m, tot, '->', sum(map(len, T2))); return V2, T2
def textura(t, lado):
    im = X.encolhe(rage.decodifica(*t[:3], t[4], 256, t[3]), lado, lado)
    if im.shape[2] == 3: im = np.concatenate([im, np.full((lado, lado, 1), 255, 'u1')], 2)
    im = im.copy(); im[..., 3] = np.where(im[..., 3] < 90, 0, 255); at, _ = X.paleta(im, 16); cor, ix = np.unique(at.reshape(-1, 4), axis=0, return_inverse=True); ix = ix.reshape(lado, lado).astype('u1'); pal = np.zeros((16, 4), 'u1'); pal[:len(cor)] = cor; pal[:, 3] = np.where(pal[:, 3] < 128, 0, 128)
    b = struct.pack('<4H8x', 0, lado, lado, 0) + pal.tobytes() + (ix[:, ::2] | ix[:, 1::2] << 4).tobytes(); return b + b'\0' * (-len(b) % 16)
def variacao(m):
    """roupa da cena: linhas 'modelo peca desenho cor' (sem hora marcada) do .cut"""
    t = cu.ler(CENAS[0] + '.cut').split(b'\0')[0].decode('latin1').lower(); s = next(s for s in t.split('[section_start]')[1:] if re.search(rf'\d+ {m} ', s)); i = re.search(rf'(\d+) {m} ', s).group(1); v = {}
    for l in re.search(r'\[variation\](.*?)\[/variation\]', t, re.S).group(1).split('\n') if '[variation]' in t else []:
        c = l.split()
        if len(c) >= 4 and c[0] == i and (len(c) < 5 or c[4] == '0') and c[1] in ('0', '1', '2', '4', '5', '7'): v.setdefault({'0': 'head', '1': 'uppr', '2': 'lowr', '4': 'hand', '5': 'feet', '7': 'hair'}[c[1]], c[2].zfill(3))
    return ','.join(f'{a}={b}' for a, b in v.items() if b != '000')
def acessorios(m):
    """oculos e chapeus da cena: linhas 'modelo numero lugar' (0 cabeca, 1 olhos) da secao [PROPS] do .cut"""
    t = cu.ler(CENAS[0] + '.cut').split(b'\0')[0].decode('latin1').lower(); s = next(s for s in t.split('[section_start]')[1:] if re.search(rf'\d+ {m} ', s)); q = re.findall(rf'(\d+) {m} ', s); v = {}; b = re.search(r'\[props\](.*?)\[/props\]', t, re.S)
    for c in (l.split() for l in (b.group(1).split('\n') if b else [])):
        if len(c) >= 3 and c[0] in q and c[2] in ('0', '1'): v.setdefault(('head', 'eyes')[int(c[2])], c[1].zfill(3))
    return ','.join(f'{a}={b}' for a, b in v.items())
PARTES = partes(); MODS = sorted({o[0] for p in PARTES for o in p['objs']})
if modo == 'ossos':  # so refaz a passagem dos .ped ja prontos para os ossos da cena
    for m in sys.argv[5:] or [x for x in MODS if ehGente(x)]: modeloGente(m)
if modo == 'gente':
    m = sys.argv[5]; amb = dict(os.environ, PED_IMG='componentpeds.img' if m + '.wft' not in pr.itens else 'cutsprops.img', PED_ALVO=('1.7' if m.startswith('cs_') else '1.0') if CENA else '2.3' if CLUBE else '1.55', PED_DENTE='1' if CLUBE and (m.startswith('cs_') or not CENA) else '', PED_VAR=variacao(m) if CENA else 'uppr=001,lowr=001,feet=001' if m == 'cs_roman_d' else '', PED_PROP=acessorios(m) if CENA else '', PED_OLHO='1' if not CENA and (m == 'cs_kat' or m.startswith('cs_liljacob')) else '')
    pasta_ = os.environ.get('PED_CACHE'); ch_ = os.path.join(pasta_, '_'.join([m, amb['PED_ALVO'], amb['PED_DENTE'], amb['PED_VAR'], amb['PED_PROP'], amb['PED_OLHO']]).replace('=', '').replace(',', '-') + '.ped') if pasta_ else ''; import shutil  # the same body, dressed the same, serves every scene
    if ch_ and os.path.exists(ch_): shutil.copyfile(ch_, os.path.join(trab, m + '.ped')); modeloGente(m); sys.exit(0)
    x = subprocess.run([sys.executable, '-B', os.path.join(AQUI, 'character.py'), g, trab, m, m + '.ped'], env=amb, capture_output=True, text=True); print(x.stdout[:300], *[l for l in x.stdout.split('\n') if 'acessorio' in l], x.stderr[-600:]); modeloGente(m)
    if ch_: shutil.copyfile(os.path.join(trab, m + '.ped'), ch_)
if modo == 'objetos':
    for m in MODS:
        if m in CARRO and CENA: open(os.path.join(trab, m + '.mod'), 'wb').write(b'')
        elif not ehGente(m): modeloObj(m)
if modo == 'nomes': print(' '.join(m for m in MODS if ehGente(m)))
def abre(q, r, cima):  # r80: na tela do PS2 o aperto leve das palpebras escondia a pupila: fica com metade; a piscada (giro grande da de cima) continua inteira
    r = np.tile(r / np.linalg.norm(r), (len(q), 1)); s = np.sign((q * r).sum(1)); s[s == 0] = 1; q = q * s[:, None]; a = 2 * np.degrees(np.arccos(np.clip((q * r).sum(1), 0, 1)))
    f = np.interp(a, [8, 15], [.5, 1]) if cima else np.full(len(q), .45); q = r + (q - r) * f[:, None]; return q / np.linalg.norm(q, axis=1, keepdims=True)
def amostra(v, dur):  # 15 por segundo, sem misturar dois lados de um corte
    n = int(dur * FPS) + 1; return v[np.minimum(np.round(np.arange(n) / FPS * (len(v) - 1) / dur).astype(int), len(v) - 1)]
if modo == 'cenas':
    arqs = [open(os.path.join(trab, m + '.mod'), 'rb').read() for m in MODS]; OBJ, REG, BLO = [], [], []
    for p in PARTES:
        if CENA: AQUI_[:] = p['off'] - HIST[CENA - 1][2]
        cam = trilhas(p['wad'], p['cam'] if CENA else 'camera_' + p['wad'][-1] if CLUBE else 'camera_0'); P0, Q0 = cam[7, 0], cam[8, 0]; F0 = cam[136, 0][:, 0]; ang = lambda a, b: 2 * np.degrees(np.arccos(np.clip(np.abs((a * b).sum(-1)), 0, 1)))
        salto = np.r_[False, (np.linalg.norm(np.diff(P0, axis=0), axis=1) > .35) | (ang(Q0[1:], Q0[:-1]) > 6) | (np.abs(np.diff(F0)) > 3)]; corte = np.cumsum(salto); n = int(p['dur'] * FPS) + 1
        P0, Q0 = lugar(P0, Q0)
        P_, Q_, F_, C_ = (amostra(v, p['dur']) for v in (P0, Q0, F0, corte)); fr = gira(Q_, np.tile([0, 1., 0], (n, 1))); di = gira(Q_, np.tile([1., 0, 0], (n, 1)))
        fixa_ = None
        if CENA == 5 and not BLO:  # abertura: a primeira tomada e o mar com os letreiros do jogo, que aqui nao entram; no lugar, o navio visto de lado
            m_ = C_ == 0; u_ = np.linspace(0, 1, m_.sum())[:, None]; loc = np.array([-52., 2, 7]) * (1 - u_) + np.array([-50., 30, 8]) * u_; P_ = P_.copy(); P_[m_] = np.column_stack([-loc[:, 0], -loc[:, 1], loc[:, 2]]); al_ = np.array([0., 34, 3]) - loc; fixa_ = m_, al_ / np.linalg.norm(al_, axis=1, keepdims=True); F_ = np.where(m_, 46., F_)
        for t0_, t1_, d_ in EMPURRA.get(CENA, ()):  # r74: tomada atras de uma parede que no jogo so aparece de um lado: a camera entra na sala, com o zoom compensado
            t_ = p['ini'] + np.arange(n) / FPS; m_ = (t_ >= t0_) & (t_ < t1_)
            if m_.any(): P_ = P_ + fr * (d_ * m_)[:, None]; F_ = np.where(m_, 2 * np.degrees(np.arctan(np.tan(np.radians(F_ / 2)) * 3.2 / (3.2 - d_))), F_)
        if CLUBE and not MANSAO and not CENA:  # duas cameras do jogo ficam atras da parede do fundo (la ela so aparece de um lado): entram 1,9 m na sala, com o zoom compensado
            fora = P_[:, 1] < -12.3; d_ = np.maximum((-1.5 - P_[:, 1]) / np.maximum(fr[:, 1], .3), 4); P_ = P_ + fr * 1.9 * fora[:, None]; F_ = np.where(fora, 2 * np.degrees(np.arctan(np.tan(np.radians(F_ / 2)) * d_ / (d_ - 1.9))), F_)
        rumo = np.arctan2(-fr[:, 0], fr[:, 1]); alt = np.arcsin(np.clip(fr[:, 2], -1, 1)); tomba = np.arcsin(np.clip(di[:, 2], -1, 1))
        if fixa_: al_ = fixa_[1]; rumo[fixa_[0]] = np.arctan2(al_[:, 0], -al_[:, 1]); alt[fixa_[0]] = np.arcsin(al_[:, 2]); tomba[fixa_[0]] = 0
        col = [np.r_[0, np.diff(C_) != 0].astype(int), *(np.round(np.column_stack([-P_[:, 0], P_[:, 2] - .1638, P_[:, 1]]) * 1024).T), np.round(rumo * 10430), np.round(alt * 10430), np.round(tomba * 10430), np.round(F_ * 100)]; ob = b''; linha = []; nobj_ = 0
        if CENA: B_ = np.round(np.column_stack([P_[:, 0], P_[:, 1], P_[:, 2] - .1638]) / 4) * 4; col[1:4] = list(np.round((np.column_stack([-P_[:, 0], P_[:, 2] - .1638, P_[:, 1]]) - np.column_stack([-B_[:, 0], B_[:, 2], B_[:, 1]])) * 512).T); col += list(np.column_stack([-B_[:, 0], B_[:, 2], B_[:, 1]]).T)  # -> x, altura, z do motor, em metros
        for mod, nome, cab in p['objs']:
            if CENA and mod in CARRO:  # um carro: so o lugar (posicao e giro da raiz)
                TR = trilhas(p['wad'], nome)
                if TR is None: print('carro parado?', nome); continue
                tot = next(iter(TR.values())).shape[0]; um = np.tile([0, 0, 0, 1.], (tot, 1)); q = TR.get((1, 0), um)[:, :4]; l = TR.get((0, 0), np.zeros((tot, 3)))[:, :3]
                if (6, 0) in TR: q = qmul(TR[6, 0][:, :4], q); l = gira(TR[6, 0][:, :4], l) + TR[5, 0][:, :3]
                q = q / np.linalg.norm(q, axis=1, keepdims=True); l, q = lugar(l, q); q, l = amostra(q, p['dur']), amostra(l, p['dur']); s = np.sign((q[1:] * q[:-1]).sum(1)); s[s == 0] = 1; q[1:] *= np.cumprod(s)[:, None]; print('  carro', nome, l[0].round(1), l[-1].round(1), 'giro', q[0].round(2))
                ob += struct.pack('<2H', MODS.index(mod), 1) + struct.pack('<I4h3f', 3, *np.round(q[0] * 32767).astype(int), *l[0]); linha += list(np.round(q * 32767).T) + list(np.round(np.column_stack([-(l - B_)[:, 0], (l - B_)[:, 2], (l - B_)[:, 1]]) * 512).T); nobj_ += 1; continue
            d = arqs[MODS.index(mod)]; nb = struct.unpack_from('<I', d)[0]; O = [struct.unpack_from('<19fi24s', d, 16 + 104 * i) for i in range(nb)]; TR = trilhas(p['wad'], nome); H = trilhas(p['wad'], cab) if cab else None
            if TR is None: print('sem animacao', p['wad'], nome); continue
            nobj_ += 1
            if ehGente(mod): E = etiquetas(mod); OP = lePed(mod)[0]; nomesP = [o[0] for o in OP]; et = [E[nomesP.index(o[20].split(b'\0')[0].decode())] for o in O]
            else: et = [o[1] for o in ossos(mod)[1]]
            if H: TR = {**TR, **{c: v for c, v in H.items() if c[1] in et}}
            ob += struct.pack('<2H', MODS.index(mod), nb)
            for i, (o, e) in enumerate(zip(O, et)):
                tot = next(iter(TR.values())).shape[0]; q = TR.get((1, e), np.tile(o[3:7], (tot, 1)))[:, :4].copy(); q /= np.linalg.norm(q, axis=1, keepdims=True); l = TR.get((0, e), np.tile(o[:3], (tot, 1)))[:, :3].copy()
                nm = o[20].split(b'\0')[0].decode() if ehGente(mod) else ''
                if nm in TORCE: q = torcao(TR, E, OP, nm); q = np.tile(o[3:7], (tot, 1)) if q is None else qmul(q, np.tile(np.array(o[3:7]) / np.linalg.norm(o[3:7]), (len(q), 1)))
                if 'LidJnt' in nm and mod != 'player': q = abre(q, np.array(o[3:7]), 'upp' in nm)
                if ehGente(mod) and i > 1 and not eRosto(nm): l = np.tile(o[:3], (tot, 1)).astype(float)
                if i == 0 and (6, 0) in TR: gq = TR[6, 0][:, :4] / np.linalg.norm(TR[6, 0][:, :4], axis=1, keepdims=True); q = qmul(gq, q); l = gira(gq, l) + TR[5, 0][:, :3]
                if i == 0: l, q = lugar(l, q)
                s = np.sign((q[1:] * q[:-1]).sum(1)); s[s == 0] = 1; q[1:] *= np.cumprod(s)[:, None]; q, l = amostra(q, p['dur']), amostra(l, p['dur']); f = (np.ptp(q, 0).max() > .004) | (np.ptp(l, 0).max() > (.0015 if eRosto(nm) else .004)) << 1
                if CENA and i == 0: f = f & 1 | 2
                ob += struct.pack('<I4h3f', f, *np.round(q[0] * 32767).astype(int), *l[0])
                if f & 1: linha += list(np.round(q * 32767).T)
                if f & 2: linha += list(np.round(np.column_stack([-(l - B_)[:, 0], (l - B_)[:, 2], (l - B_)[:, 1]]) * 512 if CENA and i == 0 else l * 1024).T)
        if CENA: m_ = np.abs(np.column_stack(col[1:4] + linha)); print('  fora do alcance:', int((m_ > 32767).any(1).sum()), 'quadros; camera ate', int(np.abs(np.column_stack(col[1:4])).max() / 1024), 'm')
        R = np.clip(np.column_stack(col + linha), -32768, 32767).astype('<i2'); by = R.shape[1] * 2; POR = min(30, (16 if MANSAO else 40) * 2048 // by - 1); se = (by * (POR + 1) + 2047) // 2048; b = b''
        for i in range(0, n, POR):  # cada bloco traz tambem o primeiro quadro do seguinte
            z = R[np.minimum(np.arange(i, i + POR + 1), n - 1)].tobytes(); b += z.ljust(se * 2048, b'\0')
        OBJ.append(ob); BLO.append(b); REG.append((p['show'], p['ini'], p['dur'], n, nobj_ if CENA else len([1 for _ in p['objs']]), by, POR, se)); print(p['wad'], n, 'quadros', by, 'bytes cada', int(corte[-1]), 'cortes, fov', F0.min().round(1), F0.max().round(1), len(b) // 1024, 'KB; camera', P0.min(0).round(1), P0.max(0).round(1))
    base = 16 + 8 * len(MODS) + 40 * len(REG); cab = base + sum(map(len, OBJ)); s = (cab + 2047) // 2048; M1 = b''; corpo = b''
    for m_, a in zip(MODS, arqs): M1 += struct.pack('<2I', 0x80000000 | CARN.index(m_) if CENA > 11 and m_ in CARRO else s, len(a)); a = a.ljust((len(a) + 2047) // 2048 * 2048, b'\0'); corpo += a; s += len(a) // 2048
    M2 = b''; o = base
    for r_, b, ob in zip(REG, BLO, OBJ): M2 += struct.pack('<I2f7I', *r_, s, o); corpo += b; s += len(b) // 2048; o += len(ob)
    d = struct.pack('<4I', 0x42414331, len(MODS) | (MODS.index('player') + 1 << 16 if 'player' in MODS and CLUBE else 0), len(REG), cab) + M1 + M2 + b''.join(OBJ); open(os.path.join(saida, ARQ), 'wb').write(d.ljust((len(d) + 2047) // 2048 * 2048, b'\0') + corpo); print(ARQ, s * 2, 'KB; cabecalho', cab, 'bytes;', len(MODS), 'modelos:', MODS)
if modo == 'som':  # tres canais: esquerda, direita e o do meio (voz). Decodifica todos os pacotes ao mesmo tempo, cada um a partir do estado guardado no arquivo
    n = int(sys.argv[5]); f = open(os.path.join(g, 'pc', 'audio', 'sfx', 'cutscenes.rpf'), 'rb'); h = f.read(20); ts, ne = struct.unpack('<2I', h[4:12]); f.seek(0x800); t = rage.aes(k, f.read(ts)); E = {a: (c, b) for a, b, c, d in (struct.unpack_from('<4I', t, i * 16) for i in range(ne))}; nome_ = CENAS[n - 1]; o, sz = E[rage.jenkins('introm' if nome_ == 'intro' else nome_ if rage.jenkins(nome_) in E else re.sub(r'([a-z])(\d)', r'\1_\2', nome_))]; f.seek(o); d = f.read(sz)
    w = struct.unpack_from('<16I', d); nbl, bs, do, nc = w[2], w[3], w[11], w[9]; est = struct.unpack_from('<I', d, 48 + 12)[0]; C = [[] for _ in range(nc)]; resto = [0] * nc
    for b in range(nbl):
        q = do + b * bs
        if q + 2048 > len(d): break
        ini = [struct.unpack_from('<I', d, q + 24 + 16 * c)[0] for c in range(nc)]; num = [struct.unpack_from('<I', d, q + 28 + 16 * c)[0] for c in range(nc)]
        for c in range(nc): P1 = [q + 2048 + (ini[c] + j) * 2048 for j in range(num[c])]; C[c] += [resto[c]] * (CENA in (5, 6) and b > 0) + P1[1 if CENA in (5, 6) and b else 0:]; resto[c] = P1[-1] + 2048  # na abertura o ultimo pacote de cada bloco fica logo depois dos contados, e o primeiro do bloco seguinte so repete
    N = min(map(len, C)); tot = struct.unpack_from('<I', d, 48 + 24 * nc + 12)[0]; print('pacotes', [len(c) for c in C], 'w', w, 'estados', est)
    A = np.array([-1, -1, -1, -1, 2, 4, 6, 8]); raw = np.frombuffer(d, 'u1')
    def dec(c, t0):
        ix = np.array([struct.unpack_from('<hBx', d + b'\0\0\0\0', t0 + 3 * j)[:2] for j in range(N)]); p, i = ix[:, 0].astype(int), np.minimum(ix[:, 1].astype(int), 88); D = np.stack([raw[x:x + 2048] if x + 2048 <= len(raw) else np.zeros(2048, 'u1') for x in C[c][:N]]); s = np.empty((N, 4096), 'i2'); D4 = np.empty((N, 4096), 'u1'); D4[:, ::2] = D & 15; D4[:, 1::2] = D >> 4
        for j in range(4096): st = PASSO[i]; x = D4[:, j]; dl = (st >> 3) + (x >> 2 & 1) * st + (x >> 1 & 1) * (st >> 1) + (x & 1) * (st >> 2); p = np.clip(np.where(x & 8, p - dl, p + dl), -32768, 32767); i = np.clip(i + A[x & 7], 0, 88); s[:, j] = p
        return s, p
    def anda(b, p, i):
        for x in b:
            for y in (x & 15, x >> 4): st = int(PASSO[i]); dl = (st >> 3) + (y >> 2 & 1) * st + (y >> 1 & 1) * (st >> 1) + (y & 1) * (st >> 2); p = max(-32768, min(32767, p - dl if y & 8 else p + dl)); i = max(0, min(88, i + int(A[y & 7])))
        return p, i
    def acha(c):  # onde esta a tabela de estados do canal: o fim de tres pacotes seguidos tem de bater com a entrada seguinte
        for t in range(96, do - 3 * N + 1):
            if d[t + 3 * (N // 2) + 2] <= 88 and all(d[t + 3 * j + 2] <= 88 and anda(d[C[c][j]:C[c][j] + 2048], *struct.unpack_from('<hB', d, t + 3 * j)) == struct.unpack_from('<hB', d, t + 3 * j + 3) for j in range(N // 2, N // 2 + 3)): return t
    Y = []
    for c in range(nc):
        t0 = 181 + c * est if CENA in (5, 6) else acha(c); s, fim = dec(c, t0); e = np.array([struct.unpack_from('<h', d, t0 + 3 * j)[0] for j in range(1, N)]); print('canal', c, 'tabela em', t0, 'emenda certa em', round(float((e == fim[:-1]).mean()) * 100, 1), '%'); Y.append(s.ravel().astype('f4'))
    r_ = lambda a, b: float(np.corrcoef(a[::7], b[::7])[0, 1]); print('som', n, N * 4096 / 32000 , 's; correlacao 01 02 12', round(r_(Y[0], Y[1]), 2), round(r_(Y[0], Y[2]), 2), round(r_(Y[1], Y[2]), 2), 'rms', [int(np.sqrt((y ** 2).mean())) for y in Y])
    if nc == 5 and not MANSAO and not CENA:  # stand-ups: cinco canais em ordem que muda; a voz e o que mais acompanha os tempos das falas da cena, e vai no meio; plateia dos lados
        T_ = re.findall(r'^\s*(\d+)\s+(\d+)\s+(?:GERV|WILL)', cu.ler(CENAS[n - 1] + '.cut').decode('latin1'), re.M); fr_ = len(Y[0]) // 320; f_ = np.zeros(fr_, bool)
        for x_, y_ in T_: f_[int(x_) // 10:(int(x_) + int(y_)) // 10] = 1
        en = [np.log(np.sqrt((y[:fr_ * 320].reshape(-1, 320) ** 2).mean(1)) + 20) for y in Y]; cc = [float(np.corrcoef(e_, f_)[0, 1]) for e_ in en]; v_ = int(np.argmax(cc)); O_ = [Y[c] for c in range(5) if c != v_]; print('voz no canal', v_, np.round(cc, 2)); Y = [.45 * (O_[0] + O_[2]), .45 * (O_[1] + O_[3]), Y[v_] / .75]
    if CENA in (5, 6): Y = [.8 * Y[1] + .4 * Y[0], .8 * Y[4] + .4 * Y[2], Y[3]]  # frente, ambiente atras e a voz (canal 3) no meio
    if CENA in (5, 6):  # a abertura: um som so, repartido entre o navio e o cais
        d1 = sum(float(x) for x in re.findall(r'\[DURATION\]\s*([\d.]+)', cu.ler('intro.cut').decode('latin1'))[:3]) / 1000; q_ = int(d1 * 32000); Y = [y[:q_] if CENA == 5 else y[q_:] for y in Y]
    m = np.array([Y[0] + .75 * Y[2], Y[1] + .75 * Y[2]]) if os.environ.get('MEIO', '2') == '2' else np.array(Y[:2]); q = np.arange(int(m.shape[1] * 22050 / 32000)) * (32000 / 22050); m = np.array([np.convolve(c, np.array([-.03, .1, .36, .43, .36, .1, -.03][:7]) / 1.29, 'same') for c in m]); y = np.array([np.interp(q, np.arange(len(c)), c) for c in m]); y *= min(26000 / np.percentile(np.abs(y), 99.98), 3); e, z = codifica(y[0]), codifica(y[1]); open(os.path.join(trab, f'cena{CENA}.bin' if CENA else f'{CENAS[n - 1]}.bin'), 'wb').write(np.concatenate([e, z], 1).tobytes())
    import wave
    with wave.open(os.path.join(trab, f'{CENAS[n - 1]}.wav'), 'wb') as w_: w_.setparams((len(Y), 2, 32000, 0, 'NONE', '')); w_.writeframes(np.array(Y).T.astype('<i2').tobytes())
if modo == 'junta':
    def feito(i):  # the sound of a scene converted now, or the one already in the file (empty when there is none)
        a_ = os.path.join(trab, '..', f'cena{i}', f'cena{i}.bin'); v_ = os.path.join(saida, ARQ_SOM)
        if os.path.exists(a_): return open(a_, 'rb').read()
        if not os.path.exists(v_): return b''
        with open(v_, 'rb') as f_: h_ = f_.read(2048); q_ = struct.unpack_from('<I', h_, 8)[0]; ini_, n_ = struct.unpack_from('<2I', h_, 12 + 8 * (i - 1)) if i <= q_ else (0, 0); f_.seek(2048 + ini_ * 4096); return f_.read(n_ * 4096)
    P_ = [feito(i) for i in range(1, len(HIST) + 1)] if CENA else [open(os.path.join(trab, n + '.bin'), 'rb').read() for n in CENAS]; cab, ini = [], 0
    for b in P_: cab += [ini, len(b) // 4096]; ini += len(b) // 4096
    open(os.path.join(saida, ARQ_SOM), 'wb').write(struct.pack(f'<3I{len(cab)}I', ini, 22050, len(P_), *cab).ljust(2048, b'\0') + b''.join(P_)); print(ARQ_SOM, ini * 4 // 1024, 'MB', cab)

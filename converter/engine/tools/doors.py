"""Portas de rua de cada sala, tiradas dos portais e das posicoes da copia do jogador -> PORTAS.DAT. Uso: doors.py <pasta do GTA IV> <saida>
PORTAS.DAT: u32 n; n x {u32 sala; f32 x, y, z do lado de fora (eixos do PS2); f32 rumo para fora; f32 x, y, z, giro da sala na cidade; f32 x, y de dentro e direcao para fora (eixos da sala)}."""
import glob, math, os, re, struct, sys, numpy as np
aqui = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'interiors.py'); s_ = open(aqui, encoding='utf-8').read(); __file__ = aqui
exec(s_[:s_.index('TEX = {}')]); i_ = s_.index('def gira('); exec(s_[i_:s_.index('# peca grande', i_)])
# sala -> (nome do MLO, ponto de dentro conhecido; None = o vao de rua mais baixo)
# 15: apartamento no alto: a porta sai com altura 1e9 e o jogo a poe na calcada mais perto
SALAS = {0: ('burgershot', (7.8, -22.5)), 1: ('km_cbmilo01', None), 2: ('bowl', (-8.8, -9.6)), 3: ('shitholesave', (2.1, -8.85)), 4: ('bronxsavehouse', None), 5: ('ts_rockcafe1', None), 6: ('hospmilo01', (-13.2, 2.15)), 7: ('intcafe', None), 9: ('cabaret', (.2, 14.7)), 12: ('limo', (-4.19, -14.0)), 14: ('ss_dinermilo01', (-2.4, 3.76)), 15: ('studioapt', (-11.0, 5.0)), 25: ('vladsbar', (-4.18, -1.98)), 26: ('museum2', None), 16: ('jerssave', None), 17: ('rus_retail_18x13', None), 18: ('cloth_retail_14x10', None), 19: ('cloth_retail_corn', None), 20: ('jammilo01', None), 21: ('gunchinatown', (-8.5, -3.9)), 22: ('gunshop', (-8.5, -3.9)), 23: ('nj01comedyclub', (-1.34, 7.98)), 24: ('ritz', (.04, -15.3)), 27: ('irishbargen2', (-.7, -1.12)), 28: ('e1_lost', (.27, 7.56)), 29: ('e2_hercules', (-6.72, .93)), 30: ('e2_maison', (12.84, 0.)), 31: ('e2_gayclub', (-7.38, 8.2))}  # 14: lanchonete de Hove Beach (porta da frente)  # 12: porta do escritorio da central de taxi do Roman
CENTRO = {24: np.array([0., -5.]), 27: np.array([2.2, 5.]), 28: np.array([0., 0.]), 29: np.array([1., -3.]), 30: np.array([9., 0.]), 31: np.array([-4., 8.])}  # hotel: os tres vaos ficam na mesma parede; o meio da sala diz para que lado e a rua
VAOS = {}
for f_ in glob.glob(os.path.join(g, 'pc', 'data', 'maps', '**', '*.ide'), recursive=True) + [x_ for p_ in ('TLAD/pc/data/maps/interiors/int_1.ide', 'TBoGT/pc/data/maps/interiors/e2_int_10.ide', 'TBoGT/pc/data/maps/interiors/e2_int_7.ide', 'TBoGT/pc/data/maps/interiors/e2_int_1.ide') for x_ in glob.glob(os.path.join(g, *p_.split('/')))]:
    cur = None; dentro = portal = False
    for l in open(f_, encoding='latin1'):
        t = l.strip().lower()
        if t == 'mlo': dentro = True; continue
        if t == 'end': dentro = False; continue
        if not dentro: continue
        if not l.startswith('\t') and l.count(',') >= 5 and re.match('[a-z]', l, re.I): cur = l.split(',')[0].strip().lower()
        if t == 'mloportalstart': portal = True; continue
        if t == 'mloend': portal = False; continue
        c = [x.strip() for x in l.split(',')]
        if portal and len(c) > 14:
            a, b = int(c[0]), int(c[1]); P = np.array([float(x) for x in c[2:14]]).reshape(4, 3); lado = np.ptp(P[:, :2], axis=0)
            if 0 in (a, b): VAOS.setdefault(cur, []).append((P.mean(0), P[:, 2].min(), float(np.hypot(*lado)), float(np.ptp(P[:, 2])), (P[0] if np.ptp(P[0] - P[1]) else P[1], P)))
import scene_table as ST
H = {**{rage.jenkins(m): 'm:' + m for q in ST.MISSION.values() for m, _ in q[1]}, **{rage.jenkins(v[0]): k for k, v in SALAS.items()}}; onde = {}
def ver(d):
    for o in range(0, len(d) - 48, 4):
        h = struct.unpack_from('<I', d, o + 28)[0]
        if h in H:
            v = struct.unpack_from('<7f', d, o)
            if all(abs(x) < 4000 for x in v) and abs(sum(x * x for x in v[3:]) - 1) < .05: onde.setdefault(H[h], set()).add(tuple(round(x, 4) for x in v))
for _, im_ in todos:
    for n in im_.itens:
        if n.endswith('.wpl'): ver(im_.ler(n))
for p in glob.glob(os.path.join(g, 'pc', 'data', 'maps', '**', '*.wpl'), recursive=True): ver(open(p, 'rb').read())
# lugares que so existem nos episodios (x, y, z e giro da sala no mapa do jogo)
onde.setdefault(27, set()).add((-439.9, 455.3, 9.4, 0., 0., .7071, -.7071)); onde.setdefault(28, set()).add((-1719.4, 347.6, 25.3, 0., 0., .2588, -.9659)); onde.setdefault(29, set()).add((-433.6, 356., 10.7, 0., 0., 0., 1.)); onde.setdefault(30, set()).add((-480.9, 153.4, 6.8, 0., 0., 0., -1.)); onde.setdefault(31, set()).add((-390.85, 404.92, 5.1, 0., 0., -.7071, -.7071))
out, n = b'', 0
for k, (nome, pt) in SALAS.items():
    V = [v for v in VAOS.get(nome, []) if v[3] > 1.7 and v[2] > .8]; print(k, nome, 'vaos:', [(tuple(v[0].round(1)), 'piso %.1f larg %.1f alt %.1f' % v[1:4]) for v in V])
    if not V and pt is None: print('  sem vao'); continue
    if pt is not None: perto = sorted(V, key=lambda v: np.hypot(*(v[0][:2] - pt))); v = perto[0] if perto and np.hypot(*(perto[0][0][:2] - pt)) < 2.5 else None; m = np.array([*(v[0][:2] if v else pt)]); z0 = v[1] if v else 0
    else: v = min(V, key=lambda v: (round(v[1] * 2), abs(v[2] - 2))); m = v[0][:2]; z0 = v[1]
    meio = np.mean([v_[0][:2] for v_ in V] + [m], axis=0) if len(V) > 2 else np.zeros(2)
    if v is not None: Q = v[4][1]; e = Q[:, :2] - Q[:, :2].mean(0); d = e[np.hypot(*e.T).argmax()]; nrm = np.array([-d[1], d[0]]) / np.hypot(*d)
    else: nrm = (m - meio) / (np.hypot(*(m - meio)) + 1e-9)
    if k == 6: nrm = np.array([-1., 0])
    elif k == 15: nrm = np.array([0., 1.]); z0 = 0  # a porta do apartamento e o nicho da parede norte, em frente a TV e ao sofa (o vao achado era a janela)
    elif nrm @ (m - CENTRO.get(k, meio) if 'CENTRO' in globals() else m - meio) < 0: nrm = -nrm
    for w in sorted(onde.get(k, ())):
        R = gira(w[3:]); q = R @ np.array([*(m + nrm * 1.3), z0]) + w[:3]; fx, fy, _ = R @ np.array([*nrm, 0]); de = m - nrm * 1.1
        if q[2] > 500: continue  # copia do predio fora do mapa (altura 1200)
        if k == 15: q = np.array([101.9, 837.3, 14.9]); fx, fy = 0., 1.  # Middle Park East: a porta de fora e o elevador do saguao (alcova sul do andar de cima); sai virado para o saguao
        if k == 23: q = q + np.array([fx, fy, 0]) * ((q[0] + 150 + 194.9) if abs(fx) > .9 else 0); q[2] = 13.8; de, nrm = np.array([-3.4, 2.7]), np.array([-1., 0])  # entra pelo pe da escada em caracol: a saida fica nela. clube de comedia: o vao do modelo fica atras do painel da fachada; a porta que se ve (e onde o jogador para) e em x = -194,2
        if k == 26: q = np.array([-88., 821., 17.6]); fx, fy = 1., 0.; de, nrm = np.array([-2.2, -10.6]), np.array([0., -1.])  # museu: a escadaria do lado leste, com as quatro portas de madeira
        out += struct.pack('<I12f', k, q[0] + 150, q[2], 575 - q[1], math.atan2(fx, -fy), w[0] + 150, w[2], 575 - w[1], math.atan2(R[1, 0], R[0, 0]), *de, *nrm); n += 1; print('  porta', [round(x, 1) for x in (q[0] + 150, q[2], 575 - q[1])], 'fora', round(math.atan2(fx, -fy), 2), 'dentro', de.round(1))
# segunda entrada do clube (23): a porta de servico na rua de tras; por dentro, ao lado do bar (o ponto da porta de cima)
_c = next(struct.unpack_from('<I12f', out, 52 * i_) for i_ in range(n) if struct.unpack_from('<I', out, 52 * i_)[0] == 23) if any(struct.unpack_from('<I', out, 52 * i_)[0] == 23 for i_ in range(n)) else None
if _c: out += struct.pack('<I12f', 23, -158.9, 13.7, 395.6, math.pi / 2, *_c[5:9], -1.34, 6.88, 0., 1.); n += 1
# Perseus (18): o vao achado fica dentro do predio; a porta de verdade da para a calcada (pontos medidos: meio do predio -> calcada)
CAL_ = {18: [((160, 1240), (160, 1231.5)), ((172, -229), (172.9, -236.2))]}
out = bytearray(out)
for i_ in range(n):
    v_ = list(struct.unpack_from('<I12f', out, 52 * i_))
    for (mx_, mz_), (cx_, cz_) in CAL_.get(v_[0], []):
        if (v_[1] - cx_) ** 2 + (v_[3] - cz_) ** 2 < 15 ** 2: v_[1], v_[3], v_[4] = cx_, cz_, math.atan2(cx_ - mx_, cz_ - mz_); struct.pack_into('<I12f', out, 52 * i_, *v_)
out = bytes(out)
# r88: the rooms the missions walk into. The side of the opening where the floor map has floor is the inside
for k, (nome, partes, doors, _) in ST.MISSION.items():
    f_ = os.path.join(saida, f'NAV{k}.DAT')
    if not os.path.exists(f_): print(k, nome, 'without floor map: left out'); continue
    d_ = open(f_, 'rb').read(); x0, y0, cel, w_, h_ = struct.unpack_from('<3f2i', d_); lay = struct.unpack_from('<i', d_, 40)[0] >> 16; M_ = np.frombuffer(d_, '<i2', lay * w_ * h_, 48).reshape(lay, h_, w_)
    def has(p, z):
        i, j = int((p[0] - x0) / cel), int((p[1] - y0) / cel); return 0 <= i < w_ and 0 <= j < h_ and bool((np.abs(M_[:, j, i] / 100. - z) < .6).any())
    def put(m, p): return min(onde.get('m:' + m, ()) or onde.get(next(q for q, v in SALAS.items() if v[0] == m)), key=lambda v: math.dist(v[:3], p))
    W0 = put(*partes[0]); R0 = gira(W0[3:])
    for d in doors:
        best = None
        for m, p in partes:
            w = put(m, p); R = gira(w[3:])
            for v in VAOS.get(m, []):
                q = R @ np.array([*v[0][:2], v[1]]) + w[:3]; e = math.dist(q, d)
                if best is None or e < best[0]: best = e, q, v, R
        _, q, v, R = best; Q = v[4][1]; e = Q[:, :2] - Q[:, :2].mean(0); t = e[np.hypot(*e.T).argmax()]; N = R0.T @ (R @ np.array([-t[1], t[0], 0]) / np.hypot(*t)); L = R0.T @ (q - W0[:3])
        side = [sum(has(L[:2] + N[:2] * s * r, L[2]) for r in (.5, .8, 1.1, 1.5, 2.)) for s in (1, -1)]
        if side[0] > side[1]: N = -N
        inside = next((L[:2] - N[:2] * r for r in (1.1, .8, 1.5, 2., .5) if has(L[:2] - N[:2] * r, L[2])), None)
        if inside is None: print(k, nome, 'no floor behind the door', np.round(d, 1)); continue
        o = q + R0 @ N * 1.3; f = R0 @ N; giro = math.atan2(R0[1, 0], R0[0, 0]); out += struct.pack('<I12f', k, o[0] + 150, o[2], 575 - o[1], math.atan2(f[0], -f[1]), W0[0] + 150, W0[2], 575 - W0[1], giro, *inside, N[0], N[1]); n += 1; print(k, nome, 'door', np.round(d, 1), 'inside', np.round(inside, 1), 'outwards', np.round(N[:2], 2))
open(os.path.join(saida, 'PORTAS.DAT'), 'wb').write(struct.pack('<I', n) + out); print(n, 'portas')

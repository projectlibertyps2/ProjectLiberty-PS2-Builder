"""Luz e sombra assadas nos interiores: abre cada INTn.DAT no Blender, lanca raios e grava a cor por vertice (nao custa nada no PS2).
Uso: blender -b -P lighting.py -- <pasta com INTn.DAT> <saida>. Pode rodar de novo: so troca as cores."""
import bpy, math, os, random, struct, sys, time, numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree
ent, saida = sys.argv[sys.argv.index('--') + 1:][:2]
# sala: luz media, cor da lampada, peso da lampada sobre a luz geral
SALA = {32: (.74, (1.06, 1.0, .90), .74), 30: (.80, (1.12, .92, .86), .74), 31: (.80, (1.10, .88, 1.04), .74), 27: (.86, (1.12, .95, .74), .72), 28: (.88, (1.10, .94, .78), .72), 29: (.84, (1.10, .93, .86), .72), 25: (.56, (1.12, .96, .78), .75), 26: (.76, (1.05, 1.0, .93), .62), 24: (.70, (1.06, .98, .86), .72), 0: (.56, (1.03, 1, .96), .45), 1: (.60, (1.03, 1, .96), .45), 2: (.74, (1.05, .98, .92), .75), 3: (.62, (1.04, .99, .92), .45), 4: (.62, (1.04, .99, .92), .45), 5: (.74, (1.05, .99, .90), .5), 6: (.78, (.98, 1, 1.01), .35), 7: (.74, (.98, 1, 1.02), .5), 8: (.80, (1.03, 1.03, .93), .62), 9: (.84, (1.20, .95, .70), .62), 10: (.66, (1.02, 1, .96), .5), 11: (.78, (1, 1.02, .93), .6), 12: (.66, (1.04, 1, .94), .5), 14: (.74, (1.04, 1, .95), .5), 15: (.64, (1.04, .99, .92), .45), 16: (.62, (1.04, .99, .92), .45), 17: (.78, (1.02, 1, .97), .5), 18: (.80, (1.02, 1, .97), .5), 19: (.80, (1.02, 1, .97), .5), 20: (.62, (1.18, .92, .70), .7), 21: (.58, (1.12, .98, .82), .6), 22: (.56, (1.08, 1.0, .88), .6), 23: (.92, (1.10, .97, .92), .66)}  # 21, 22: lojas de armas (lampadas fortes no teto, cantos escuros)  # 20: bar jamaicano, luz quente  # 9: Perestroika com luz laranja nos lustres e luminarias (lustre conta como lampada); 14: lanchonete
FORTE = {32: .74, 30: .76, 31: .76, 27: .74, 28: .74, 29: .74, 25: .72, 26: .66, 1: .64, 2: .74, 5: .68, 12: .66, 14: .66, 15: .62, 16: .64, 17: .68, 18: .70, 19: .70}  # r65: estas salas pareciam sem luz assada (tudo no mesmo tom): mais peso da lampada, pocas de luz sob as luminarias e cantos escuros. Burger Shot, hospital e internet ficam fora: paredes de um triangulo so viram manchas
MORNA = {32: (1.10, 1.0, .86), 30: (1.16, .92, .78), 31: (1.10, .88, 1.02), 27: (1.18, .97, .72), 28: (1.14, .95, .76), 29: (1.14, .92, .84), 25: (1.16, .97, .76), 26: (1.06, 1.0, .92), 0: (1.10, 1.0, .88), 1: (1.12, 1.0, .84), 2: (1.08, .96, .98), 5: (1.16, 1.0, .80), 6: (.96, 1.0, 1.05), 7: (.98, 1.0, 1.04), 12: (1.10, 1.0, .86), 14: (1.14, 1.0, .84), 15: (1.12, 1.0, .84), 16: (1.10, 1.0, .84), 17: (1.10, 1.0, .88), 18: (1.10, 1.0, .87), 19: (1.04, 1.0, .96)}
# abajures: luz laranja quente num ponto (x, altura, z da sala), cor e forca
MORNA[3] = (1.42, .90, .46)  # r71: o apartamento do Roman todo mais alaranjado, e o abajur mais forte
ABAJUR = {3: [((-2.93, 6.05, -2.70), (1.0, .5, .16), 1.35)]}  # Hove Beach: o abajur do Roman (romslamp); a altura no INT vem somada de 5 m (y0 = -5)
# Perestroika: as 23 velas das mesas (chamas do cabaret_flame) e o lustre (lev3chandelier), laranja: x, altura, z da sala, forca, alcance
VELAS = [(-7.14, 1.13, 3.07), (-7.14, 1.13, 6.87), (-5.99, 1.0, -0.61), (5.85, 0.99, 5.91), (6.47, 0.99, -1.84), (5.08, 2.62, -6.62), (-4.71, 2.62, -6.62), (-9.31, 2.62, -6.62), (-8.05, 1.15, 3.07), (-6.21, 1.15, 3.07), (-8.05, 1.15, 6.87), (-6.21, 1.15, 6.87), (-9.24, 1.0, -1.06), (-6.74, 0.99, -3.54), (-2.47, 1.0, -3.24), (5.91, 1.0, 8.24), (6.04, 1.0, 1.1), (2.98, 1.0, -3.2), (9.19, 1.0, -3.77), (2.89, 2.62, -6.62), (7.47, 2.62, -6.62), (-7.01, 2.62, -6.62), (-2.56, 2.62, -6.62)]
LUSTRE = (.25, 3.64); FOGO9 = [(x, y + .05, z, 1.5, 1.3) for x, y, z in VELAS] + [(LUSTRE[0] + math.cos(a * math.pi / 3), 3.3, LUSTRE[1] + math.sin(a * math.pi / 3), .42, 14.) for a in range(6)] + [(LUSTRE[0] + 1.5 * math.cos(a * math.pi / 2), 4.6, LUSTRE[1] + 1.5 * math.sin(a * math.pi / 2), .45, 5.) for a in range(4)]
COLADAS = {7, 18, 23, 26, 34}  # 34 (r75): o escritorio piscava quando a camera andava
# r73: comedy club mais escuro, com luz amarelada natural; museu e internet com pocas de luz mais claras e cantos mais fundos; Perseus mais clara e limpa
SALA[23] = (.50, (1.10, .97, .78), .82); FORTE[23] = .82; MORNA[23] = (1.16, .98, .74); SALA[26] = (.74, (1.05, 1.0, .93), .70); FORTE[26] = .74; MORNA[26] = (1.10, 1.0, .86); SALA[7] = (.70, (.98, 1, 1.02), .66); FORTE[7] = .66; SALA[18] = (.86, (1.04, 1, .94), .72); FORTE[18] = .72
SALA[33] = (.80, (1.06, 1.0, .90), .66); FORTE[33] = .66; MORNA[33] = (1.10, 1.0, .86); SALA[34] = (.74, (.98, 1.0, 1.02), .62); FORTE[34] = .62; MORNA[34] = (1.0, 1.0, 1.0)  # r73: salas que so aparecem nas cenas
SALA[32] = (.96, (1.10, .98, .82), .70); FORTE[32] = .70; MORNA[32] = (1.18, .98, .72)  # r73: o navio da abertura estava escuro
SALA[32] = (.86, (1.12, .98, .80), .74); FORTE[32] = .74; MORNA[32] = (1.20, .98, .70)  # r74: agora com as cabines e os corredores: luz de lampada nos quartos, cantos fundos
SALA[33] = (.80, (1.08, 1.0, .88), .72); FORTE[33] = .72; MORNA[33] = (1.14, 1.0, .82); SALA[34] = (.72, (.98, 1.0, 1.03), .68); FORTE[34] = .68
SALA[35] = (1.02, (1.06, 1.0, .90), .74); FORTE[35] = .74; MORNA[35] = (1.12, 1.0, .82); SALA[36] = (.80, (1.04, 1.0, .92), .72); FORTE[36] = .72; MORNA[36] = (1.08, 1.0, .88); SALA[37] = (.98, (1.10, .96, .80), .72); FORTE[37] = .72; MORNA[37] = (1.16, .97, .76)
SALA[32] = (1.02, (1.12, .99, .84), .70); FORTE[32] = .70; MORNA[32] = (1.15, .99, .80)  # r76: luz mais limpa por dentro
# r88: the rooms of the cutscenes and of the missions (38 on) had no light at all: lamp light by default, and the mood of each one below. {room: (average, how much the lamps count, tint)}
for n_ in range(38, 66): SALA[n_] = (.78, (1.04, 1.0, .92), .72); FORTE[n_] = .72; MORNA[n_] = (1.08, 1.0, .88)
for n_, (a_, f_, m_) in {38: (.86, .76, (1.16, 1.0, .78)), 39: (.80, .72, (1.08, 1.0, .88)), 40: (.74, .76, (1.16, .97, .74)), 41: (.70, .78, (1.18, .92, .70)), 42: (.80, .70, (1.02, 1.0, .94)), 43: (.72, .76, (1.12, .90, .92)), 44: (.70, .74, (1.0, 1.0, .96)), 45: (.76, .74, (1.12, .98, .82)), 46: (.90, .70, (1.04, 1.0, .94)), 47: (.88, .72, (1.08, 1.0, .88)),
                         48: (.76, .74, (1.12, .98, .80)), 49: (.70, .76, (1.10, .98, .80)), 50: (.84, .68, (.98, 1.0, 1.02)), 51: (.92, .70, (1.04, 1.0, .94)), 52: (.88, .70, (1.0, 1.0, .98)), 53: (.74, .74, (1.08, 1.0, .86)), 54: (.76, .74, (1.12, .98, .80)), 55: (.72, .78, (1.14, .88, .92)), 57: (.84, .70, (1.04, 1.0, .92)), 60: (.72, .74, (1.0, 1.0, .96)), 62: (.72, .74, (1.0, 1.0, .96))}.items(): SALA[n_] = (a_, m_, f_); FORTE[n_] = f_; MORNA[n_] = m_
random.seed(4); H = []
while len(H) < 20:
    v = Vector((random.gauss(0, 1), random.gauss(0, 1), random.gauss(0, 1))).normalized(); H.append(v)
for n, (alvo, tom, peso) in SALA.items():
    peso = FORTE.get(n, peso); tom = MORNA.get(n, tom); alvo += .08 if n in FORTE else 0
    f = os.path.join(ent, f'INT{n}.DAT')
    if not os.path.exists(f): continue
    d = bytearray(open(f, 'rb').read()); c = struct.unpack_from('<8I', d); p = 32; media = []
    for _ in range(c[7]):
        w, h = struct.unpack_from('<2H', d, p + 2); pal = np.frombuffer(d, 'u1', 64, p + 16).reshape(16, 4)[:, :3].astype(float); px = np.frombuffer(d, 'u1', w * h // 2, p + 80); media.append(pal[np.concatenate([px & 15, px >> 4])].min(1).mean()); t = 80 + w * h // 2; p += t + -t % 16
    tam, np_, nl, y0 = struct.unpack_from('<3If', d, p); m = p + 32; L = m + 16 * np_; V, onde, tx, POS, TEXL = [], [], [], [], []
    for i in range(np_):
        tex, fl, ini, q, _ = struct.unpack_from('<2H2If', d, m + 16 * i)
        for l in range(ini, ini + q):
            o, nv = struct.unpack_from('<2I', d, L + 32 * l + 24); v = np.frombuffer(d, '<i2', nv * 4, m + o).reshape(-1, 4)[:, :3] / [512., 128., 512.] - [0, 0, 100 if fl & 1 and n == 32 else 0]; V.append(v); onde.append((m + o + (nv * 8 + 15 & ~15) + (nv * 4 + 15 & ~15), nv)); POS.append(m + o); TEXL.append(tex); tx += [media[tex] if tex < len(media) else 0] * (nv // 3)
    P = np.concatenate(V); T = P.reshape(-1, 3, 3); tx = np.array(tx); N = np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0]); A = np.linalg.norm(N, axis=1) + 1e-9; N /= A[:, None]
    if n in COLADAS:  # r73: faces de texturas diferentes no mesmo plano piscavam (tapete do museu, logo do palco): a menor sobe 2 cm para dentro da sala
        bvh = BVHTree.FromPolygons([Vector(x) for x in P], [(3 * i, 3 * i + 1, 3 * i + 2) for i in range(len(T))]); ce_ = T.mean(1); eixo = np.abs(N).argmax(1); reto = (np.abs(N).max(1) > .995) & (A > 1e-4); dono = np.concatenate([[k_] * (nv_ // 3) for k_, nv_ in zip(TEXL, [x[1] for x in onde])]); mov = np.zeros((len(T), 3))
        for e_ in range(3):
            u_, w_ = [k_ for k_ in range(3) if k_ != e_]; q_ = np.where(reto & (eixo == e_))[0]; q_ = q_[np.argsort(ce_[q_, e_])]; k0 = 0
            while k0 < len(q_):
                k1 = k0 + 1
                while k1 < len(q_) and ce_[q_[k1], e_] - ce_[q_[k1 - 1], e_] < .004 and ce_[q_[k1], e_] - ce_[q_[k0], e_] < .017: k1 += 1
                g_ = q_[k0:k1]; k0 = k1; tx_ = np.unique(dono[g_])
                if len(tx_) < 2: continue
                ar_ = {t_: A[g_][dono[g_] == t_].sum() for t_ in tx_}; ordem = sorted(tx_, key=lambda t_: -ar_[t_]); nivel = {ordem[0]: 0}
                cheio = {t_: set() for t_ in tx_}
                for i_ in g_:  # celulas de 12 cm cobertas por cada textura
                    a_, b_, c_ = T[i_][:, [u_, w_]]; k_ = max(2, min(80, int(max(np.ptp(T[i_][:, u_]), np.ptp(T[i_][:, w_])) / .1)))
                    s_, t_ = np.meshgrid((np.arange(k_) + .5) / k_, (np.arange(k_) + .5) / k_); ok_ = s_ + t_ < 1; q2 = a_ + s_[ok_][:, None] * (b_ - a_) + t_[ok_][:, None] * (c_ - a_); cheio[dono[i_]] |= set(map(tuple, np.floor(q2 / .12).astype(int)))
                for z_, t_ in enumerate(ordem[1:], 1):
                    co_ = [nivel[o_] for o_ in ordem[:z_] if len(cheio[t_] & cheio[o_]) > .25 * len(cheio[t_])]; nivel[t_] = max(co_) + 1 if co_ else 0
                for t_, v_ in nivel.items():
                    if not v_: continue
                    for i_ in g_[dono[g_] == t_]:
                        d_ = Vector(np.eye(3)[e_]); c_ = Vector(ce_[i_]); sinal = 1 if (bvh.ray_cast(c_ + d_ * .06, d_, 40)[3] or 40) > (bvh.ray_cast(c_ - d_ * .06, -d_, 40)[3] or 40) else -1; mov[i_, e_] = sinal * .022 * v_
        print('  faces coladas afastadas:', int((np.abs(mov).max(1) > 0).sum())); P = P + np.repeat(mov, 3, 0); T = P.reshape(-1, 3, 3); k_ = 0
        for (o_, nv_), po_ in zip(onde, POS): v_ = np.frombuffer(d, '<i2', nv_ * 4, po_).reshape(-1, 4).copy(); v_[:, :3] += np.round(np.repeat(mov, 3, 0)[k_:k_ + nv_] * [512, 128, 512]).astype('<i2'); d[po_:po_ + nv_ * 8] = v_.tobytes(); k_ += nv_
    bvh = BVHTree.FromPolygons([Vector(x) for x in P], [(3 * i, 3 * i + 1, 3 * i + 2) for i in range(len(T))]); t0 = time.time()
    # lampadas: placas quase brancas viradas para baixo, no alto; sem elas, uma grade de pontos sob o teto
    alto = P[:, 1].max(); ce = T.mean(1); lamp = (tx > 215) & (np.abs(N[:, 1]) > .8) & (ce[:, 1] > (-9e9 if n == 8 else np.percentile(ce[:, 1], 70))) & (A < 6); luzes = []
    if n == 9:  # Perestroika: uma luz forte logo abaixo de cada lustre (aglomerado de pecas claras no alto), antes das outras lampadas
        cr = (tx > 150) & (ce[:, 1] > np.percentile(ce[:, 1], 80)) & (A < 1.5); gr_ = {}
        for x in ce[cr]: gr_.setdefault((round(x[0] / 3), round(x[2] / 3)), []).append(x)
        for v_ in sorted(gr_.values(), key=len, reverse=True):
            if len(v_) < 25: break
            v_ = np.array(v_); luzes.append(Vector((v_[:, 0].mean(), v_[:, 1].min() - 1.0, v_[:, 2].mean())))
        luzes += [Vector(v_) for v_ in ((-3.6, 4.3 - y0, 9.6), (.25, 4.3 - y0, 9.6), (4.1, 4.3 - y0, 9.6))]  # refletores do palco
        print('  lustres:', len(luzes))
    for x in ce[lamp]:
        if all((x[0] - y[0]) ** 2 + (x[2] - y[2]) ** 2 > 2.2 ** 2 for y in luzes) and len(luzes) < (140 if n == 8 else 60): luzes.append(Vector((x[0], x[1] - (.7 if n == 8 else .25), x[2])))
    if n == 8:  # corredor, escadas e pontos longe das lampadas do modelo: luminaria de 4 em 4 m onde ha piso com teto por cima (menos sobre os trilhos)
        na_ = len(luzes)
        for x in ce[(np.abs(N[:, 1]) > .8) & (ce[:, 1] + y0 > -2)][::3]:
            b = bvh.ray_cast(Vector((x[0], x[1] + .3, x[2])), Vector((0, 1, 0)), 7)
            if b[0] and b[3] > 1.8 and len(luzes) < 260:
                v = Vector((x[0], b[0][1] - .7, x[2]))
                if all((v - y).length > 3.6 for y in luzes): luzes.append(v)
        print('  luminarias acrescentadas', len(luzes) - na_)
    if len(luzes) < 4:
        lo, hi = np.percentile(P, 2, axis=0), np.percentile(P, 98, axis=0)
        for x in np.arange(lo[0] + 1.6, hi[0], 3.4):
            for z in np.arange(lo[2] + 1.6, hi[2], 3.4):
                b = bvh.ray_cast(Vector((x, lo[1] + 1.2, z)), Vector((0, 1, 0)), 9)
                if b[0] and b[3] > .8: luzes.append(Vector((x, b[0][1] - .3, z)))
    if n == 23:  # clube de comedia: refletores do palco (varios no mesmo ponto = mais forte)
        luzes += [Vector((x_, 8.2 - y0, z_)) for x_ in (-13., -11.06, -9.1) for z_ in (-3.4, -1.6) for _ in range(2)]
    if n == 3:  # Hove Beach: o quarto so tinha o abajur; uma lampada de teto no meio dele (centro achado pelas paredes)
        o = Vector((ABAJUR[3][0][0][0], ABAJUR[3][0][0][1] + 1.1, ABAJUR[3][0][0][2]))
        for _ in range(3):
            for e_ in (Vector((1, 0, 0)), Vector((0, 0, 1))): a = bvh.ray_cast(o, e_, 12)[3] or 2; b = bvh.ray_cast(o, -e_, 12)[3] or 2; o = o + e_ * ((a - b) / 2)
        t_ = bvh.ray_cast(o, Vector((0, 1, 0)), 6)[3] or 1; luzes += [o + Vector((0, t_ - .45, 0))] * 2
    aberto = np.zeros(len(T), bool)  # sala 32: triangulos ao ar livre
    memo = {}; S = np.zeros((len(P), 3)); fo_ = .11 if n == 8 else .03  # metro: ha placas quase coladas na parede; de mais perto o raio batia nelas e o pe da parede ficava preto
    lado = 0
    if n == 34:  # escritorio (r75): vale o lado da frente do proprio modelo. Escolher pelo lado mais livre dava lados trocados a triangulos vizinhos da mesma parede e a luz saia em cunhas
        for sg in (1, -1):
            v = sum(float(A[i]) for i in range(len(T)) if abs(N[i][1]) > .95 and A[i] > .05 and bvh.ray_cast(Vector(ce[i]) + Vector(N[i]) * sg * fo_, Vector(N[i]) * sg, 30)[3] is not None); print('  lado', sg, 'com a sala pela frente:', round(v, 1)); lado = sg if sg == 1 or v > v_ else lado; v_ = v
    for i in range(len(T)):
        nn = Vector(N[i]); cc = Vector(ce[i]); a = bvh.ray_cast(cc + nn * fo_, nn, 30)[3]; b = bvh.ray_cast(cc - nn * fo_, -nn, 30)[3]
        if n == 9 and (a is None) != (b is None): nn = -nn if a is None else nn  # sala fechada: o lado sem nada pela frente e o de fora (o piso do salao ficava virado para baixo e sem luz)
        elif n == 34: nn = nn * lado
        elif (b or 31) > (a or 31): nn = -nn
        ch = tuple(round(x * 4) for x in nn); pux = .22 if n == 32 else .06; aberto[i] = n == 32 and bvh.ray_cast(cc + nn * .05, Vector((.25, .95, .18)).normalized(), 60)[3] is None  # r76: no navio a amostra sai mais do canto: canto encostado em outra peca escurecia o triangulo grande inteiro
        for j in range(3):
            q = P[3 * i + j]; k = (round(q[0] * 12), round(q[1] * 12), round(q[2] * 12), ch) if n != 32 else (i, j)
            if k not in memo:
                o = Vector(q) * (1 - pux) + cc * pux + nn * (fo_ + .01); livre = 0; soma = 0
                for r in H:
                    s = r if r.dot(nn) > 0 else -r; s = (s + nn * .6).normalized(); h_ = bvh.ray_cast(o, s, 3.0)[3]; livre += 1 if h_ is None else (h_ / 3.0) ** .7
                for q_ in sorted(luzes, key=lambda y: (y - o).length_squared)[:5]:
                    r = q_ - o; dist = r.length; r /= dist; co = r.dot(nn)
                    if co > .02 and bvh.ray_cast(o, r, dist - .12)[3] is None: soma += co / (1 + dist * dist / (24 if n == 9 else 9 if n == 8 else 5))  # metro: pe direito alto, a luz da lampada chega mais longe
                ab_ = 0
                for (lx, ly, lz), _, _ in ABAJUR.get(n, []):
                    r = Vector((lx, ly, lz)) - o; dist = r.length; r /= dist; co = max(r.dot(nn), 0) * .8 + .2
                    if dist < .5 or bvh.ray_cast(o, r, dist - .5)[3] is None: ab_ += co / (1 + dist * dist / 2.6)
                for lx, ly, lz, f_, al_ in FOGO9 if n == 9 else ():
                    r = Vector((lx, ly - y0, lz)) - o; dist = r.length
                    if dist * dist > al_ * 14: continue
                    r /= max(dist, 1e-4); co = max(r.dot(nn), 0) * .7 + .3
                    if dist < .3 or bvh.ray_cast(o, r, dist - .25)[3] is None: ab_ += f_ * co / (1 + dist * dist / al_)
                memo[k] = (livre / len(H), soma, ab_)
            S[3 * i + j] = memo[k]
    if n == 32:  # r76: vertices juntos e virados para o mesmo lado ficam com a mesma luz, e ela se espalha pelos vizinhos: sem cunhas de sombra no conves e nas paredes
        ch_ = np.column_stack([np.round(P * 12), np.round(np.abs(np.repeat(N, 3, 0)) * 2)]).astype('i8'); _, no_ = np.unique(ch_, axis=0, return_inverse=True); no_ = no_.ravel(); w_ = np.repeat(np.sqrt(A) + 1e-3, 3); den = np.bincount(no_, w_)
        for v_ in range(4):
            if v_: S = .45 * S + .55 * np.repeat(S.reshape(-1, 3, 3).mean(1), 3, 0)
            S = np.column_stack([np.bincount(no_, w_ * S[:, k_]) / den for k_ in range(3)])[no_]
    ao, lu = S[:, 0], S[:, 1]; w = np.repeat(A, 3); me = lambda x: float((x * w).sum() / w.sum()); ao = ao / me(ao); lu = lu / max(me(lu), 1e-6); lu = np.minimum(lu, 2.5) ** .72 if n in FORTE else np.minimum(lu, 2.6) ** .85 if n == 8 else np.minimum(lu, 2.0) ** .6 if n != 9 else np.minimum(lu, 2.6) ** .8; ao = ao ** .8  # Perestroika: morna e mais forte perto dos lustres, sem breu longe deles (antes quem clareava o salao eram halos soltos no ar)
    cor = (1 - peso) * ao[:, None] * np.ones(3) + peso * (.25 * ao + .75 * lu)[:, None] * np.array(tom); cor *= alvo / me(cor.mean(1));
    if n == 32:  # o luar passa aos poucos de um triangulo para o outro
        ar_ = np.repeat(aberto, 3).astype(float); _, n2_ = np.unique(np.round(P * 8).astype('i8'), axis=0, return_inverse=True); n2_ = n2_.ravel(); d2_ = np.bincount(n2_, w_)
        for v_ in range(12): ar_ = (np.bincount(n2_, w_ * ar_) / d2_)[n2_]; ar_ = .3 * ar_ + .7 * np.repeat(ar_.reshape(-1, 3).mean(1), 3)
        ar_ = (np.bincount(n2_, w_ * ar_) / d2_)[n2_]; ar_ = ar_ * ar_ * (3 - 2 * ar_)
    if n == 32: a_ = ar_[:, None]; g_ = cor.mean(1)[:, None]; cor = cor * (1 - a_) + a_ * (.35 * cor + .65 * g_) * np.array((.90, .97, 1.07)); print('  ao ar livre', int(aberto.sum()), 'de', len(aberto))  # luar por fora, lampada por dentro
    for _, c_, f_ in ABAJUR.get(n, []): a_ = np.minimum(S[:, 2:3] * f_, .85); cor = cor * (1 - a_) + a_ * np.array(c_) * .95  # perto do abajur a cor vira laranja (somar estourava o limite de brilho)
    fogo_ = np.zeros(len(P), bool)
    if n == 9:
        a_ = np.minimum(S[:, 2:3], .88); cor = cor * (1 - a_) + a_ * np.array((1.75, .60, .24))
        Q_ = P + [0, y0, 0]; dl_ = np.hypot(Q_[:, 0] - LUSTRE[0], Q_[:, 2] - LUSTRE[1]); fogo_ = (dl_ < 1.35) & (Q_[:, 1] > 2.9) & (Q_[:, 1] < 5.2)
        for v_ in VELAS: fogo_ |= np.linalg.norm(Q_ - v_, axis=1) < .09
        print('  vertices acesos (cristais e chamas):', int(fogo_.sum()))
    cor = np.where(cor > .9, .9 + (cor - .9) * .45, cor); cor = np.clip(np.round(cor * 16), np.where(S[:, 2:3] > .08, 2, 7 if n in (3, 4, 10) else 5) if n in ABAJUR or n == 9 else 7 if n in (3, 4, 10) else 6 if n == 8 else 5, 11 if n == 0 else 13 if n == 1 else 14 if n in (6, 7) else 15 + np.minimum(S[:, 2:3], .88) * np.array((12, 0, 0)) if n == 9 else 15).astype('u2')  # perto do abajur o piso minimo nao apaga o laranja
    if n == 3:  # Hove Beach (r72): laranja so de leve; o que manda e a sombra: cantos e debaixo dos moveis escuros, pocas de luz sob as lampadas e no abajur
        print('  lampadas da sala:', [tuple(round(c, 1) for c in y) for y in luzes])
        l_ = np.clip(S[:, 1] / max(me(S[:, 1]), 1e-6), 0, 3) ** .8; a3 = S[:, 0] / me(S[:, 0]); a3 = a3 ** 1.5
        cor = (.40 * a3)[:, None] * np.array((1.12, .98, .80)) + (.40 * l_ * (.35 + .65 * np.minimum(a3, 1.2)))[:, None] * np.array((1.28, 1.0, .66))
        cor *= .78 / me(cor.mean(1)); b_ = np.minimum(S[:, 2:3] * 1.1, .7); cor = cor * (1 - b_ * .5) + b_ * np.array((1.05, .70, .36)) * .8
        cor = np.where(cor > .95, .95 + (cor - .95) * .4, cor); cor = np.clip(np.round(cor * 16), (4, 3, 2), (21, 17, 13)).astype('u2')
    cor[fogo_] = (28, 18, 8)
    c16 = (cor[:, 0] | cor[:, 1] << 5 | cor[:, 2] << 10 | 0x8000).astype('<u2'); i = 0
    for o, nv in onde: b = c16[i:i + nv].tobytes(); e = nv * 2 + 15 & ~15; d[o:o + nv * 2] = b; d[o + e:o + e + nv * 2] = b; i += nv
    open(os.path.join(saida, f'INT{n}.DAT'), 'wb').write(d); print(f'INT{n}.DAT: {len(T)} triangulos, {len(luzes)} lampadas ({int(lamp.sum())} achadas), {len(memo)} pontos, {time.time() - t0:.0f} s', flush=True)

"""Onde as pessoas sentam e onde ficam os atendentes, tirado dos moveis das salas da copia do jogador -> SALAS.DAT. Uso: seats.py <pasta do GTA IV> <saida>
SALAS.DAT: por sala (8), u32 quantos e 8 x {f32 x, y, altura do assento, altura do piso, rumo; u32 tipo: 0 mesa, 1 computador, 2 balcao (em pe, atendendo)}."""
import math, os, re, struct, sys
aqui = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'interiors.py'); s_ = open(aqui, encoding='utf-8').read(); __file__ = aqui
exec(s_[:s_.index('for chave_, sim, nao, alvo_, extras in INTS:')])
ENTRA = {30: (11.4, 0), 31: (-1.5, 3), 27: (.1, -.3), 28: (.3, 6.5), 29: (-5.6, .9), 25: (-4.2, -.6), 26: (-2.2, -8.0), 24: (0, -7.5), 23: (-1.34, 6.9), 21: (-7.4, -3.4), 22: (-7.4, -3.4), 0: (7.8, -21.3), 1: (2.3, -6.3), 5: (-13.1, -7.94), 6: (-12, 2.1), 7: (0, -10.1), 9: (.2, 4.0), 14: (-1.5, 3.76), 17: (-1.6, -6.5), 18: (1.0, -2.5), 19: (.5, -8.3), 20: (13.4, -8.3)}; QTD = {30: 0, 31: 0, 27: 4, 28: 4, 29: 3, 25: 4, 26: 0, 24: 0, 23: 0, 21: 0, 22: 0, 20: 3, 0: 5, 1: 5, 5: 5, 6: 6, 7: 6, 9: 5, 14: 0, 17: 0, 18: 0, 19: 0}
DANCA = {30: [(-1.6, -4.9, -.1, .4), (-.2, -5.6, -.1, -1.9), (-2.6, -6.2, -.1, 2.2), (.6, -7.0, -.1, 3.3), (-1.2, -7.3, -.1, 1.0)], 31: [(20.5, 1.0, 0, .6), (22.0, 2.2, 0, -1.4), (23.2, .4, 0, 2.6), (21.0, -1.2, 0, 1.9), (24.4, 2.6, 0, -2.6)]}  # boates: quem danca na pista (x, y, piso, rumo)
CAIXA = {30: [(-2.2, 6.0, -.1, 0)], 31: [(6.6, .6, -.4, 0), (35.0, .7, 0, -1.5708)], 27: [(4.15, 6.4, 0, -1.5708)], 28: [(5.0, 1.0, 0, -1.5708)], 29: [(-1.0, -1.65, 0, 0)], 25: [(-3.95, 5.4, 0, 1.5708)], 26: [(21.7, -2.6, 0, 0)], 24: [(2.2, -.55, 0, 0), (-2.2, -.55, 0, 0)], 23: [(-19.2, 2.9, 4.3, 1.5708)], 21: [(2.4, -3.5, 0, -1.64)], 22: [(2.4, 2.9, 0, -0.98)], 0: [(6.53, -8.72, 0, 0), (8.92, -8.72, 0, 0)], 1: [(.8, 6.0, 0, 0), (2.43, 6.0, 0, 0)], 5: [(-2.75, -7.1, 0, -1.5708)], 7: [(4.05, -4.92, 0, -1.5708)], 9: [(10.2, -3.2, .1, -1.5708)], 14: [(2.9, 5.5, 0, 1.5708)], 17: [(-6.24, -4.6, 0, 1.1815)], 18: [(0.0, 2.5, 0, 0.1974)], 19: [(0.39, 1.3, 0, 0.0114)], 20: [(5.81, -7.41, -4.1, 1.4541)]}  # vendedores das lojas de roupa
out = b''
for n_, (chave_, *_r) in enumerate(INTS):
    L = []
    if n_ in ENTRA:
        objs = next(b for a, b in blocos if a == chave_ or any(o[0].lower() == chave_ for o in b)); vistos, usados = set(), []
        for o in objs:
            if tuple(o[:4]) not in vistos: vistos.add(tuple(o[:4])); usados.append((o[0].lower(), np.array([float(v) for v in o[1:4]]), gira([float(v) for v in o[4:8]])))
        teclas = [p for n, p, _ in usados if 'keyboard' in n]; mesas = [p for n, p, _ in usados if re.search(r'table(?!ssmal)|bar$', n)]; forma = {}
        for n, p, R in usados:
            if not re.search(r'dinerchair|dinerbench|dinstool|km_cbtables$|cj_chair_6|barstool|officechair|diningchr|mp_chair', n): continue
            if n_ == 29 and 'chair_6' in n or n_ >= 30: continue  # cadeira do vestiario, fora do salao
            if n not in forma:
                m = [x for x in abre(n)[0] if len(x['tri'])]; A = {}; lo = min(x['pos'][:, 2].min() for x in m); C = []
                for x in m:
                    t = [x['pos'][x['tri'][:, j]].astype(float) for j in range(3)]; N = np.cross(t[1] - t[0], t[2] - t[0]); l = np.linalg.norm(N, axis=1) + 1e-12; c = sum(t) / 3
                    ok = (np.abs(N[:, 2]) / l > .8) & (c[:, 2] - lo > .41) & (c[:, 2] - lo < (.80 if 'stool' in n else .60)); C.append(np.column_stack([c[ok], l[ok] / 2]))
                C = np.concatenate(C); h = np.round(C[:, 2], 2); alto = max(set(h), key=lambda z: C[np.abs(C[:, 2] - z) < .04, 3].sum()); k = np.abs(C[:, 2] - alto) < .05
                V = np.concatenate([x['pos'] for x in m]); enc = V[V[:, 2] > alto + .22]; forma[n] = (lo, float(np.average(C[k, 2], weights=C[k, 3])), np.average(C[k, :2], axis=0, weights=C[k, 3]), float(enc[:, 1].mean()) if len(enc) > 5 else 0)
                print(chave_, n, 'assento a %.2f m' % (forma[n][1] - lo), 'encosto', round(forma[n][3], 2))
            lo, z, meio, enc = forma[n]
            if 'km_cbtables' in n: locais = [((x, y), (0, -np.sign(y))) for x in (-.45, .45) for y in (-.72, .72)]
            elif 'bench' in n: locais = [((x, meio[1]), (0, -np.sign(enc))) for x in (-.45, .45)]
            elif abs(enc) > .08: locais = [(tuple(meio), (0, -np.sign(enc)))]
            else: locais = [(tuple(meio), None)]
            for (x, y), f in locais:
                q = R @ np.array([x, y, z]) + p
                if f is None:
                    if n_ in (27, 28, 29): d = np.array([1., 0]) if n_ == 27 and 2.1 < p[0] < 2.6 and p[1] < 9 or n_ == 28 and 3.2 < p[0] < 3.6 else np.array([0, 1.]) if n_ == 29 and p[1] > -3.3 else None  # banquetas de frente para o balcao
                    elif 'barstool' in n: d = np.array([1., 0]) if q[0] < -4 else None
                    else: d = None
                    if d is None: continue
                else: d = (R @ np.array([*f, 0.]))[:2]
                pc = any(np.linalg.norm(q[:2] + d * .55 - t[:2]) < .45 for t in teclas)
                if n_ == 7 and not pc: continue
                L.append((q[0], q[1], q[2], p[2] + lo, math.atan2(d[0], -d[1]), int(pc)))
        E = np.array(ENTRA[n_]); piso_ = 0 if not L else min((l for l in L), key=lambda l: np.hypot(l[0] - E[0], l[1] - E[1]))[3]
        L = [l for l in L if abs(l[3] - piso_) < (2 if n_ == 9 else .6) and np.hypot(l[0] - E[0], l[1] - E[1]) < (30 if n_ == 6 else 17)]; esc = sorted((l for l in L if l[5]), key=lambda l: np.hypot(l[0] - E[0], l[1] - E[1]))[:2] if n_ == 6 else []; L = [l for l in L if l not in esc]  # hospital: primeiro os computadores
        while L and len(esc) < QTD[n_]:  # espalhados, sem dois no mesmo lugar
            k = max(range(len(L)), key=lambda i: (min([np.hypot(L[i][0] - e[0], L[i][1] - e[1]) for e in esc] + [4.0])) - .12 * np.hypot(L[i][0] - E[0], L[i][1] - E[1])); esc.append(L.pop(k))
        if n_ == 9:  # Perestroika: a plateia, nas cadeiras de mesa com vista para o palco (encosto em -x)
            esc = []
            for x, y in ((5.34, -7.49), (5.02, -5.99), (6.83, -5.90), (-5.14, -8.03), (-4.71, -7.0), (-5.21, -4.24), (5.35, -.91)):
                _, p, R = min((u for u in usados if u[0] == 'cabaret_chair'), key=lambda u: np.hypot(u[1][0] - x, u[1][1] - y)); d = (R @ np.array([1., 0, 0]))[:2]; esc.append((p[0] + d[0] * .02, p[1] + d[1] * .02, p[2] + .07, p[2] - .43, math.atan2(d[0], -d[1]), 0))
        if n_ == 6: esc = sorted(esc, key=lambda l: -l[5])
        if n_ == 23:  # clube de comedia: a plateia nas poltronas perto do palco (frente em +y)
            esc = []
            for x, y in ((-9.99, 5.47), (-12.23, 5.5), (-14.88, 7.01), (-3.27, 6.48), (-13.15, 8.13), (-9.98, 8.86), (-4.85, 7.35)):  # as duas da mesa a direita aparecem nas tomadas da plateia
               
                _, p, R = min((u for u in usados if u[0] == 'ab_clubchair'), key=lambda u: np.hypot(u[1][0] - x, u[1][1] - y)); d = (R @ np.array([0, 1., 0]))[:2]; esc.append((p[0], p[1], p[2] - .01, p[2] - .43, math.atan2(d[0], -d[1]), 0))
        L = esc + [(x, y, 0, z, r, 3) for x, y, z, r in DANCA.get(n_, [])] + [(x, y, 0, z, r, 2) for x, y, z, r in CAIXA.get(n_, [])]
        if n_ == 6: # enfermeiras em pe nos computadores da recepcao
            for n, p, R in sorted((u for u in usados if re.search('keyboard|monitor[0-9]|_pc[0-9]', u[0])), key=lambda u: np.hypot(u[1][0] - E[0], u[1][1] - E[1])):
                d = (R @ np.array([0, 1., 0]))[:2]; q = p[:2] - d * .62
                if len(L) < 8 and all(np.hypot(q[0] - l[0], q[1] - l[1]) > 1.2 for l in L): L.append((q[0], q[1], 0, 0, math.atan2(d[0], -d[1]), 2))
        print(chave_, len(esc), 'sentados', [tuple(round(v, 2) for v in l) for l in L])
    out += struct.pack('<I', len(L)) + b''.join(struct.pack('<5fI', *l) for l in L) + b'\0' * (24 * (8 - len(L)))
open(os.path.join(saida, 'SALAS.DAT'), 'wb').write(out)

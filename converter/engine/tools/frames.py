"""Frente de cada sala com vitrine (portas, batentes, caixilhos, o que fica na vitrine) na malha original, sem reducao: molduras.npz, usado por storefronts.py.
Uso: frames.py <pasta do GTA IV> <run> <builds/redux> <saida.npz>   (o arquivo fica em builds/, fora do Git)"""
import json, math, os, re, struct, sys, numpy as np
g_, run, REDUX, ALVO = sys.argv[1:5]; aqui = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'interiors.py'); src = open(aqui, encoding='utf-8').read(); __file__ = aqui; sys.argv = ['x', g_, run, 'nada']
i = src.index('def gira('); exec(src[:i] + src[i:src.index('# peca grande', i)]); i = src.index('def abre('); exec(src[i:src.index('METRO, PORTAS_M')])
NAO_ = r'lod|shad|glow|beam|volum|_lite?ray'
NOME = {6: 'hospmilo01', 18: 'cloth_retail_14x10', 19: 'cloth_retail_corn', 24: 'ritz'}; I_ = json.load(open(os.path.join(REDUX, 'cru', 'instancias.json'))); I_ = I_ if isinstance(I_, list) else next(v for v in I_.values() if isinstance(v, list)); BL = dict(blocos)
for n in NOME.values():
    if n in BL: continue
    for f_ in glob.glob(os.path.join(g, 'pc', 'data', 'maps', '**', '*.ide'), recursive=True):
        t = open(f_, encoding='latin1').read(); m_ = re.search(r'(?im)^' + n + r', \d+,[^\n]*\n\t', t)
        if m_: BL[n] = [[y.strip() for y in x.split(',')] for x in re.split(r'(?im)^\s*mlo(?:roomstart|end)', t[m_.start():])[0].splitlines() if x.startswith('\t') and x.count(',') >= 9]; break
b = open(os.path.join(run, 'PORTAS.DAT'), 'rb').read(); out = {}; nomes = set(); MEM = {}
for i in range(struct.unpack_from('<I', b)[0]):
    q, x, y, z, f, *_ = struct.unpack_from('<I12f', b, 4 + 52 * i)
    if q not in NOME: continue
    d_ = [(math.dist((c['pos'][0] + 150, 575 - c['pos'][1]), (x, z)), k) for k, c in enumerate(I_) if c['nome'] == NOME[q]]; c = I_[min(d_)[1]]; assert min(d_)[0] < 40, (i, min(d_)); Mx = np.array([[math.cos(f), 0, -math.sin(f)], [0, 1, 0], [math.sin(f), 0, math.cos(f)]]); R = []
    for o in BL[NOME[q]]:
        n = o[0].lower()
        if re.search(NAO_ + '|procobj|decal', n) or n + '.wdr' not in idx and n + '.wft' not in idx: continue
        if n not in MEM:
            try: MEM[n] = next((l for l in abre(n) if l), [])
            except Exception as e: MEM[n] = []
        for m in MEM[n]:
            if not len(m['tri']): continue
            t = m['pos'][m['tri']].astype(float) @ gira([float(v) for v in o[4:8]]).T + [float(v) for v in o[1:4]]; t = t @ gira(c['quat'], -1).T + c['pos']; t = (np.stack([t[..., 0] + 150, t[..., 2], 575 - t[..., 1]], -1) - [x, y, z]) @ Mx.T; ce = t.mean(1)
            s = (np.abs(ce[:, 0]) < (14 if q == 24 else 8)) & (ce[:, 1] > -.4) & (ce[:, 1] < (6 if q == 24 else 4.2)) & (ce[:, 2] > -3.6) & (ce[:, 2] < 1)
            if s.any(): R.append((n, m['tex'] or '', 'glass' in m['shader'], t[s], m['uv'][m['tri']][s])); nomes.add(m['tex'] or '')
    print('porta', i, NOME[q]); 
    for k, (n, tx, v, t, uv) in enumerate(R): print('   ', n, tx, 'VIDRO' if v else '', len(t), t.reshape(-1, 3).min(0).round(1), t.reshape(-1, 3).max(0).round(1)); out.update({f'{i}|{k}|t': t.astype('f4'), f'{i}|{k}|uv': uv.astype('f4'), f'{i}|{k}|n': np.array([n, tx, str(int(v))])})
procura(nomes)
for t in nomes:
    if t in TEX: out['T|' + t] = rage.decodifica(*TEX[t][:3], TEX[t][4], 128, TEX[t][3])
np.savez_compressed(ALVO, **out)

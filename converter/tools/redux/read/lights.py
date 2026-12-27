"""Luzes do jogo (secao 2dfx dos IDE, tipo 0) -> cru/luzes.json: {modelo: [{pos, dir | null, cone (graus), cor, forca, alcance (m)}]} em coordenadas locais do modelo."""
import collections, csv, glob, json, os, sys
sys.path.insert(0, os.path.abspath(os.path.join(os.path.dirname(__file__), '..')))
import numpy as np
from read import rage
from read.map_data import Jogo
RAIZ = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..', '..')); CFG = json.load(open(os.path.join(os.path.dirname(__file__), '..', 'config.json')))
def main():
    R = collections.defaultdict(list); ruins = 0; col = collections.defaultdict(list)
    for f in glob.glob(os.path.join(CFG['jogo'], 'pc', 'data', 'maps', '**', '*.ide'), recursive=True):
        sec = None
        for l in open(f, encoding='latin1'):
            l = l.strip()
            if ',' not in l: sec = l.lower() if l and l.lower() != 'end' else None if l else sec; continue
            if sec != '2dfx': continue
            c = [x.strip().strip('"') for x in next(csv.reader([l]))]
            if len(c) != 42 or c[4] != '0': continue
            try: v = [float(x) if i not in (0, 14, 15) else x for i, x in enumerate(c)]
            except ValueError: ruins += 1; continue
            for i, x in enumerate(v):
                if i not in (0, 14, 15): col[i].append(x)
            R[c[0].lower()].append(dict(pos=v[1:4], dir=v[32:35] if v[9] == 2 else None, cone=v[26], cor=[int(x) for x in v[10:13]], forca=v[27], alcance=v[31], osso=int(v[38])))
    # a posicao de muitas luzes (postes, semaforos) e relativa ao osso da lampada, nao ao pe do objeto
    J = Jogo(CFG['jogo']); movidas = perdidas = 0
    for n, ls in R.items():
        if any(l['osso'] for l in ls):
            d = J.defs.get(n); a = None if not d else d['wdd'] + '.wdd' if d['wdd'] != 'null' else next((n + e for e in ('.wdr', '.wft') if n + e in J.arq), None); G = M = None
            if a in J.arq: r = rage.Rsc(J.ler(a)); G, M = rage.ossos(r, r.p(0xB4) if a.endswith('wft') else rage.wdd(r)[rage.jenkins(n)] if a.endswith('wdd') else 0)
            for l in ls:
                if not l['osso']: continue
                if not M or l['osso'] not in M: perdidas += 1; continue
                g = G[M[l['osso']]]; l['pos'] = (np.array(l['pos']) @ g[:3, :3] + g[3, :3]).tolist(); movidas += 1
                if l['dir']: l['dir'] = (np.array(l['dir']) @ g[:3, :3]).tolist()
        for l in ls: del l['osso']
    print('luzes levadas ao osso', movidas, '| sem osso encontrado', perdidas)
    o = os.path.join(RAIZ, CFG['saida'], 'cru', 'luzes.json'); json.dump(R, open(o, 'w')); print('modelos', len(R), 'luzes', sum(map(len, R.values())), 'ilegiveis', ruins); return col
if __name__ == '__main__':
    import sys; col = main()
    if '-v' in sys.argv:
        for i, x in col.items(): x.sort(); n = len(x); print(i, [x[0], x[n // 4], x[n // 2], x[3 * n // 4], x[-1]])

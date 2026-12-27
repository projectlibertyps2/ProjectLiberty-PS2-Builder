"""Superficies de agua do jogo (water.dat) -> cru/agua.json: lista de [[x, y, z] x4] (triangulos 0-1-2 e 1-3-2)."""
import json, os
RAIZ = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..', '..')); CFG = json.load(open(os.path.join(os.path.dirname(__file__), '..', 'config.json')))
def main():
    R = []
    for l in open(os.path.join(CFG['jogo'], 'common', 'data', 'water.dat')):
        v = l.split()
        if len(v) != 30: continue
        v = list(map(float, v)); q = [v[i:i + 3] for i in (0, 7, 14, 21)]
        if max(p[0] for p in q) - min(p[0] for p in q) > .5: R.append(q)
    json.dump(R, open(os.path.join(RAIZ, CFG['saida'], 'cru', 'agua.json'), 'w')); print(len(R), 'superficies de agua')
if __name__ == '__main__': main()

"""Pilhas de caixas (varias caixas num modelo so) -> PILHAS.DAT: u32 quantas; por pilha u32 chunk << 8 | numero do objeto no COLIS.DAT, em ordem. Cada caixa cai por si (collision.c).
Uso: piles.py <run> <builds/redux>"""
import os, re, struct, sys, numpy as np
run, rx = sys.argv[1:3]; aqui = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'collision.py'); s = open(aqui, encoding='utf-8').read(); sys.argv = [aqui, run, rx, run]
s = s[:s.index("if __name__ == '__main__':")]; a = "append((a, b, pc, min(r, 1.2), t)); n += 1"; assert s.count(a) == 1; exec(s.replace(a, "append((a, b, pc, min(r, 1.2), t, nome)); n += 1"))
PILHA = r'^(cj_box_pile|dyn_box_pile|cj_card_pile|cj_rub_pile|cj_fruitcrate|gb_box|rubbish_box)'
T, C = le_idx(); O = objetos(T); ix = open(os.path.join(run, 'COLIS.IDX'), 'rb').read(); D = open(os.path.join(run, 'COLIS.DAT'), 'rb'); L = []
for i, c in enumerate(C):
    ob = O.get((c[0], c[1]), ())[:200]
    if not ob: continue
    ini, tam = struct.unpack_from('<2I', ix, 8 * i); D.seek(ini); d = D.read(tam); assert struct.unpack_from('<2H', d)[1] == len(ob), 'COLIS.DAT de outra geracao'
    for k, o in enumerate(ob):
        q = struct.unpack_from('<2hf5B', d, tam - 16 * (len(ob) - k)); assert abs(q[2] - o[0][1]) < .01 and q[7] == o[4]
        if re.match(PILHA, o[5]): L.append(i << 8 | k)
open(os.path.join(run, 'PILHAS.DAT'), 'wb').write(struct.pack(f'<{len(L) + 1}I', len(L), *L)); print('PILHAS.DAT', len(L), 'pilhas')

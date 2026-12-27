"""Escadas de mao da copia do jogador -> ESCADAS.DAT. Uso: ladders.py <pasta do GTA IV> <builds/redux> <saida>
As escadas sao efeitos 2dfx do tipo 14 nos IDE (base, topo e normal no espaco do modelo); cada instancia do modelo no mapa vira uma escada no mundo.
ESCADAS.DAT: u32 n; n x {f32 base x, y, z; f32 topo x, y, z; f32 normal x, z} (eixos do PS2)."""
import glob, json, os, struct, sys, numpy as np
g, X, saida = sys.argv[1:4]
def rot(q):  # o mesmo giro de collision.py
    x, y, z, w = -q[0], -q[1], -q[2], q[3]; return np.array([[1-2*(y*y+z*z), 2*(x*y-z*w), 2*(x*z+y*w)], [2*(x*y+z*w), 1-2*(x*x+z*z), 2*(y*z-x*w)], [2*(x*z-y*w), 2*(y*z+x*w), 1-2*(x*x+y*y)]])
E_ = {}
for f in glob.glob(os.path.join(g, 'pc', 'data', 'maps', '**', '*.ide'), recursive=True):
    sec = None
    for l in open(f, encoding='latin1'):
        t = l.strip()
        if not t or t.startswith('#'): continue
        if t.lower() in ('2dfx', 'end') or (',' not in t and len(t) < 12): sec = t.lower(); continue
        if sec != '2dfx': continue
        c = [x.strip() for x in t.split(',')]
        if len(c) >= 18 and c[4] == '14':
            try: v = [float(x) for x in c[9:18]]
            except ValueError: continue
            E_.setdefault(c[0].lower(), []).append((np.array(v[0:3]), np.array(v[3:6]), np.array(v[6:9])))
print(len(E_), 'modelos com escada,', sum(len(v) for v in E_.values()), 'escadas')
I = json.load(open(os.path.join(X, 'cru', 'instancias.json'))); I = I if isinstance(I, list) else next(v for v in I.values() if isinstance(v, list))
out = []; vistos = set()
for c in I:
    n = (c.get('nome') or '').lower()
    if n not in E_: continue
    R = rot(c['quat']); p = np.array(c['pos'])
    for a, b, nr in E_[n]:
        A = R @ a + p; B = R @ b + p; N = R @ nr
        if B[2] < A[2]: A, B = B, A
        if B[2] - A[2] < 1.5: continue
        k = (round(A[0]), round(A[1]), round(A[2]))
        if k in vistos: continue
        vistos.add(k); nn = np.array([N[0], -N[1]]); nn /= (np.linalg.norm(nn) + 1e-9)
        out.append(struct.pack('<8f', A[0] + 150, A[2], 575 - A[1], B[0] + 150, B[2], 575 - B[1], nn[0], nn[1]))
open(os.path.join(saida, 'ESCADAS.DAT'), 'wb').write(struct.pack('<I', len(out)) + b''.join(out)); print('ESCADAS.DAT', len(out), 'escadas no mapa')

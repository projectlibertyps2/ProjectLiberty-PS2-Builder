"""Confere os clipes convertidos: altura da cabeca, da pelve e do ponto mais baixo no comeco, meio e fim. Uso: check_anim.py <malha.DAT> <anim.DAT> [filtro]"""
import struct, sys, numpy as np
m = open(sys.argv[1], 'rb').read(); a = open(sys.argv[2], 'rb').read(); fil = sys.argv[3] if len(sys.argv) > 3 else ''
nb = struct.unpack_from('<I', m)[0]; O = [struct.unpack_from('<19fi24s', m, 16 + 104 * i) for i in range(nb)]; nome = [o[20].split(b'\0')[0].decode() for o in O]
def mat(q, p):
    x, y, z, w = q; M = np.eye(4); M[:3, :3] = [[1-2*(y*y+z*z), 2*(x*y-z*w), 2*(x*z+y*w)], [2*(x*y+z*w), 1-2*(x*x+z*z), 2*(y*z-x*w)], [2*(x*z-y*w), 2*(y*z+x*w), 1-2*(x*x+y*y)]]; M[:3, 3] = p; return M
cab = next(i for i, n in enumerate(nome) if 'Head' in n); n, _ = struct.unpack_from('<2I', a); passo = nb * 8 + 24
print('ossos', nb, 'cabeca', cab, nome[cab], 'pelve', nome[1])
for c in range(n):
    nm, dur, q, off = struct.unpack_from('<20sf2I', a, 8 + 32 * c); nm = nm.split(b'\0')[0].decode()
    if fil and not any(f in nm for f in fil.split(',')): continue
    L = []
    for k in np.linspace(0, q - 1, 6).astype(int):
        Q = np.frombuffer(a, '<i2', nb * 4, off + k * passo).reshape(-1, 4) / 32767; P = np.frombuffer(a, '<f4', 6, off + k * passo + nb * 8).reshape(2, 3); G = []
        for i in range(nb): M = mat(Q[i] / np.linalg.norm(Q[i]), P[i] if i < 2 else O[i][:3]); G.append(M if O[i][19] < 0 else G[O[i][19]] @ M)
        z = np.array([x[2, 3] for x in G]); L.append(f'{z[cab]:5.2f}/{z[1]:5.2f}/{z.min():5.2f}')
    print(f'{nm:12}{dur:5.2f}s {q:3}q  cabeca/pelve/minimo  ' + '  '.join(L))

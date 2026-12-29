"""Acrescenta carros feitos um a um (SO_CARROS=nome cars.py ...) ao fim do CARROS.DAT/IDX que ja existe. Uso: cars_merge.py <pasta com CARROS.*> <saida> <pasta de um carro>..."""
import os, struct, sys
base, saida, novos = sys.argv[1], sys.argv[2], sys.argv[3:]
le = lambda p, n: open(os.path.join(p, n), 'rb').read()
dat, idx = le(base, 'CARROS.DAT'), le(base, 'CARROS.IDX'); n = struct.unpack_from('<I', idx)[0]; corpo, tab = dat[16:], idx[16:16 + 96 * n]; assert len(corpo) % 16 == 0
for p in novos:
    d, i = le(p, 'CARROS.DAT'), le(p, 'CARROS.IDX'); assert struct.unpack_from('<I', i)[0] == 1
    o, t, nt, lama = struct.unpack_from('<4I', i, 16 + 80); assert o == 16 and o + t == len(d) and t % 16 == 0
    tab += i[16:96] + struct.pack('<4I', 16 + len(corpo), t, nt, lama); corpo += d[16:]; n += 1
for nome, b in (('CARROS.DAT', struct.pack('<I12x', n) + corpo), ('CARROS.IDX', struct.pack('<I12x', n) + tab)):
    q = os.path.join(saida, nome)
    if os.path.exists(q): os.remove(q)  # nunca por cima: pode ser ligacao de outra pasta
    open(q, 'wb').write(b)
print(n, 'carros', len(corpo) // 1024, 'KB')

"""r87: poe os bairros da cidade simples (CIDADE.DAT) em ordem de bloco de 512 m, cada bloco alinhado ao setor do disco.
Antes o arquivo inteiro (2,4 MB) ficava na memoria; agora ficam a tabela e os blocos em volta da camera (engine/src/world/city.c).
Uso: city_tiles.py <CIDADE.DAT> <saida>   (converte um arquivo pronto; city.py ja grava assim)"""
import struct, sys
F = '<2h2f3I16I'; N = struct.calcsize(F)  # ix, iy, y0, y1, ini, cs, rs, chunk[16]
def tiles(d):
    n, m = struct.unpack_from('<2I', d)
    if m == 0x454C4954: return d
    o = 16 + ((struct.unpack_from('<2H', d, 18)[0] * struct.unpack_from('<2H', d, 18)[1] // 2 + 80 + 15) & ~15); L = None
    for t in (o, 16 + 128):  # textura branca de 8 x 8: cabecalho de 80 bytes + 32
        r = [list(struct.unpack_from(F, d, t + i * N)) for i in range(n)]
        if all(q[4] < len(d) and 0 < q[5] < 1 << 20 for q in r) and r[0][4] == 0: L, o = r, t; break
    assert L, 'cabecalho'
    b0 = (o + n * N + 15) & ~15; g = {}
    for i, q in enumerate(L): g.setdefault(((q[0] - 2) >> 4, (q[1] - 2) >> 4), []).append(i)
    ini = (b0 + 2047) & ~2047; blob = b''
    for k in sorted(g):
        blob += bytes(-len(blob) % 2048)
        for i in g[k]: q = L[i]; a = b0 + q[4]; q[4] = len(blob); blob += d[a:a + q[5]] + bytes(-q[5] % 16)
    h = struct.pack('<4I', n, 0x454C4954, ini, o) + d[16:o] + b''.join(struct.pack(F, *q) for q in L)
    print('blocos', len(g), 'maior KB', max(sum(L[i][5] for i in g[k]) for k in g) >> 10, 'tabela KB', ini >> 10)
    return h + bytes(ini - len(h)) + blob
if __name__ == '__main__': open(sys.argv[2], 'wb').write(tiles(open(sys.argv[1], 'rb').read()))

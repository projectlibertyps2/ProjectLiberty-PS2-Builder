"""Maisonette 9 (INT30.DAT): boate escura e paredes amarelas e laranja pintadas de preto. Uso: maisonette.py <INT30.DAT> <saida>
Roda depois de interiors.py e lighting.py; pode rodar de novo (so mexe no que ainda esta claro). Nenhum triangulo ou objeto muda."""
import struct, sys, numpy as np
b = bytearray(open(sys.argv[1], 'rb').read()); n = struct.unpack_from('<8I', b)[7]; p = 32; pint = 0
for j in range(n):
    w, h = struct.unpack_from('<2H', b, p + 2); pal = np.frombuffer(b, 'u1', 64, p + 16).reshape(16, 4).copy(); ix = np.frombuffer(b, 'u1', w * h // 2, p + 80)
    m = pal[np.concatenate([ix & 15, ix >> 4])][:, :3].mean(0)
    if j in (52, 91) and m[0] > 100:  # as duas tintas da parede: faixa amarela de cima e laranja de baixo. Guarda o relevo da textura
        l = pal[:, :3] @ np.array([.3, .59, .11]); pal[:, :3] = np.clip(np.array([20, 20, 23]) * (l / l.mean())[:, None] ** 1.6, 5, 60); b[p + 16:p + 80] = pal.tobytes(); pint += 1
    p += (80 + w * h // 2 + 15) & ~15
_, np_, nl, _ = struct.unpack_from('<3If', b, p); g = p + 32 ; pad = lambda x: (x + 15) & ~15; L = [struct.unpack_from('<6f2I', b, g + 16 * np_ + 32 * i) for i in range(nl)]
topo = max(int((np.frombuffer(b, '<u2', l[7], g + l[6] + pad(l[7] * 8) + pad(l[7] * 4)) & 31).max()) for l in L)
if topo > 11:  # curva que derruba a luz geral e deixa as pocas debaixo das lampadas; puxa um pouco para o violeta
    for l in L:
        for o in (g + l[6] + pad(l[7] * 8) + pad(l[7] * 4), g + l[6] + pad(l[7] * 8) + pad(l[7] * 4) + pad(l[7] * 2)):  # as duas copias da cor (dia e noite)
            c = np.frombuffer(b, '<u2', l[7], o); v = np.stack([c & 31, c >> 5 & 31, c >> 10 & 31], 1).astype(float); v = np.clip(np.round((v / 15) ** 1.7 * 15 * np.array([.74, .67, .80])), 2, 31).astype('u2')
            b[o:o + 2 * l[7]] = (v[:, 0] | v[:, 1] << 5 | v[:, 2] << 10 | 0x8000).astype('<u2').tobytes()
open(sys.argv[2], 'wb').write(b); print('INT30.DAT: tintas pintadas', pint, 'luz maxima era', topo, 'lotes', nl)

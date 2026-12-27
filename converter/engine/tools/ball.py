"""Sons do bilhar, feitos por sintese (nada vem do jogo): choque das bolas, taco e bola caindo na cacapa. Acrescenta ao SOM.DAT; pode rodar de novo. Uso: ball.py <pasta run>"""
import os, struct, sys, numpy as np
aqui = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'sounds.py'); s_ = open(aqui, encoding='utf-8').read(); exec(s_[s_.index('FILTROS ='):s_.index('def prepara(')]); f = os.path.join(sys.argv[1], 'SOM.DAT'); d = open(f, 'rb').read(); n = struct.unpack_from('<I', d)[0]; E = []
for i in range(n): nome, o, t = struct.unpack_from('<16s2I', d, 4 + 24 * i); E.append((nome.split(b'\0')[0], d[o:o + t]))
SR = 22050; rg = np.random.default_rng(3)
def tons(dur, L, ruido=0., cr=400.): t = np.arange(int(dur * SR)) / SR; return sum(a * np.sin(2 * np.pi * h * t) * np.exp(-t * q) for h, a, q in L) + ruido * rg.normal(size=len(t)) * np.exp(-t * cr)
cac = tons(.45, [(140, .9, 14), (95, .7, 11), (310, .3, 40)], .25, 60); r = tons(.45, [(1900, .5, 160), (3200, .3, 220)], .1, 500); cac[int(.13 * SR):] += r[:len(cac) - int(.13 * SR)] * .8; cac[int(.22 * SR):] += r[:len(cac) - int(.22 * SR)] * .5
S = {b'bola': tons(.09, [(2350, 1, 95), (3900, .6, 130), (6100, .35, 190), (1150, .25, 80)], .5, 1800), b'taco': tons(.10, [(620, .9, 75), (1250, .7, 95), (2700, .35, 160)], .5, 900), b'cacapa': cac}
E = [e for e in E if e[0] not in S]
for k, x in S.items():
    x = np.concatenate([x, np.zeros(200)]); x = (x / np.abs(x).max() * 26000).astype('i2'); b = struct.pack('<4s4BII', b'APCM', 1, 1, 0, 0, SR * 4096 // 48000, len(x)) + spu(x, False); E.append((k, b))
cab = struct.pack('<I', len(E)); ini = 4 + 24 * len(E); ini += -ini % 16; dados = bytearray()
for k, b in E: cab += struct.pack('<16s2I', k, ini + len(dados), len(b)); dados += b + bytes(-len(b) % 16)
open(f + '.n', 'wb').write(cab + bytes(ini - len(cab)) + dados); os.replace(f + '.n', f); print('SOM.DAT', len(E), 'sons,', (ini + len(dados)) >> 10, 'KB')

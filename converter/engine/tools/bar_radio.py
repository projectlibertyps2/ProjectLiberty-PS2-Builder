"""Massive B (Bobby Konders) inteira, para tocar no fundo do bar jamaicano -> MASSIVEB.DAT, no formato do PAUSA.DAT (pedacos de 4096: 2048 esquerda + 2048 direita, IMA, 22050 Hz).
Uso: bar_radio.py <pasta do GTA IV> <saida>. A estacao no jogo e um stream unico de ~24 min (as faixas ja vem emendadas)."""
import os, struct, sys, numpy as np
aqui = os.path.dirname(os.path.abspath(__file__)); s_ = open(os.path.join(aqui, 'music.py'), encoding='utf-8').read()
g, saida = sys.argv[1], sys.argv[2]; sys.argv = sys.argv[:3]
exec(s_[:s_.index('g, saida = ')]); exec(s_[s_.index('passos = '):s_.index('ch = [[] for')])  # imports, passos, salto, ima
f = open(os.path.join(g, 'pc', 'audio', 'sfx', 'radio_bobby_konders.rpf'), 'rb'); _, tsz, n, _, _ = struct.unpack('<4s4I', f.read(20)); f.seek(0x800); t = rage.aes(rage.chave(os.path.join(g, 'GTAIV.exe')), f.read(tsz))
i0 = s_.index('def faixa_('); exec(s_[i0:s_.index('ES_ = ', i0)])
ES_ = [struct.unpack_from('<4I', t, 16 * i) for i in range(n)]; gr_ = max((e for e in ES_ if not e[2] & 0x80000000), key=lambda e: e[1]); print('stream', gr_[1] // 1048576, 'MB')
f.seek(gr_[2]); HZ = struct.unpack_from('<H', f.read(112), 104)[0]; assert 8000 <= HZ <= 48000, HZ  # a taxa vem do cabecalho: esta estacao e gravada a 32 kHz (tratada como 44,1 ela tocava 1,38x mais rapida e aguda)
x = faixa_(gr_[1], gr_[2]); print('duracao', len(x) / HZ, 's a', HZ, 'Hz')
i1 = s_.index('TP = 22050;'); corpo = s_[i1:]
assert 'len(x) * TP / 44100' in corpo; corpo = corpo.replace('len(x) * TP / 44100', 'len(x) * TP / HZ')
corpo = corpo.replace("'PAUSA.DAT'", "'MASSIVEB.DAT'").replace("print(f'PAUSA.DAT", "print(f'MASSIVEB.DAT")
exec(corpo)

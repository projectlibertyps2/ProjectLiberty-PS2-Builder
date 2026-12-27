"""Motores de moto, lambreta, barco e helicoptero da copia do jogador -> MOTOV.DAT (o MOTOR.DAT tem so o do carro). Uso: engines.py <pasta do GTA IV> <run>
MOTOV.DAT: u32 jogos; por jogo {u32 posicao, amostras do laco grave, amostras do laco agudo}; PCM de 16 kHz, 16 bits. O motor do jogo le um jogo por vez, ao subir no veiculo; o 0 (moto de rua) fica na memoria para o transito."""
import os, re, struct, sys, numpy as np
aqui = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'sounds.py'); src = open(aqui, encoding='utf-8').read(); __file__ = aqui; exec(src[:src.index("for b in ('amb_resident'")])
R = {}
for a, bs in (('resident.rpf', ('helicopter', 'engine_resident')), ('streamed_vehicles.rpf', ('600_streetbike', '1000_racebike', 'sanchez', 'chopper_1', 'chopper_2', 'chopper_3', 'moped', 'speedboat'))):
    f_, E_ = rpf(a)
    for b in bs:
        if rage.jenkins(b) in E_: BD[b] = banco(f_, E_, b); BH[b] = ids(BD[b]); BW[b] = ondas_(BD[b])
IDX = nomesom.Indice(g, BH)
def acha(*pad):
    for p in pad:
        for n in sorted(IDX.nome):
            if not re.search(p, n): continue
            for b, h in IDX.ondas(n):
                w = BW[b][BH[b].index(h)]
                if w and w['loop'] >= 0 and w['n'] / w['sr'] > .15: return n, b, h, w
    return None
def laco(a):
    n, b, h, w = a; x = pcm(BD[b], w).astype('f8')[max(w['loop'], 0):]; x = x[:int(1.5 * w['sr'])]; x = x - x.mean()
    if w['n'] / w['sr'] > 1.5 or w['loop'] == 0 and b == 'helicopter': k = len(x) // 14; r = np.linspace(0, 1, k); y = x[:len(x) - k].copy(); y[:k] = y[:k] * r + x[len(x) - k:] * (1 - r); x = y
    if w['sr'] > 16000: fc = .46 * 16000 / w['sr']; t = np.arange(-32, 33); hh = 2 * fc * np.sinc(2 * fc * t) * np.kaiser(65, 7); x = np.convolve(np.concatenate([x[-32:], x, x[:32]]), hh / hh.sum(), 'valid')
    y = np.interp(np.arange(0, len(x), w['sr'] / 16000), np.arange(len(x)), x); return np.round(y / np.sqrt((y ** 2).mean()) * 5200).clip(-30000, 30000).astype('<i2')
J = [((r'600_STREETBIKE_EXHAUST_LOW$', r'600_STREETBIKE_ENGINE_LOW$'), (r'600_STREETBIKE_EXHAUST_HIGH$',)), ((r'1000_RACEBIKE_EXHAUST_LOW$', r'1000_RACEBIKE_ENGINE_LOW$'), (r'1000_RACEBIKE_EXHAUST_HIGH$',)), ((r'SANCHEZ_EXHAUST_LOW$',), (r'SANCHEZ_EXHAUST_HIGH$',)),
     ((r'CHOPPER_3_EX_LOW$', r'JESSES_LOW_EX$'), (r'CHOPPER_3_EX_HIGH$', r'JESSES_HIGH_EX$')), ((r'MOPED.*(EX|EXHAUST).*LOW', r'MOPED.*LOW', r'MOPED.*IDLE'), (r'MOPED.*(EX|EXHAUST).*HIGH', r'MOPED.*HIGH')), ((r'SPEEDBOAT_SPEEDBOAT_ENGINE_1$',), (r'SPEEDBOAT_SPEEDBOAT_ENGINE_2$',)),
     ((r'HELICOPTER_MAVERICK_ROTOR_LOOP$',), (r'^HELI_EXHAUST_BACKUP$', r'^HELI_EXHAUST$'))]
cab = struct.pack('<I', len(J)); c = b''; ini = 2048
for a, b in J:
    A, B = acha(*a), acha(*b); assert A and B, (a, b); x, y = laco(A), laco(B); print(A[0], round(len(x) / 16000, 2), 's |', B[0], round(len(y) / 16000, 2), 's |', (len(x) + len(y)) * 2 >> 10, 'KB'); cab += struct.pack('<3I', ini + len(c), len(x), len(y)); c += x.tobytes() + y.tobytes(); c += bytes(-len(c) % 2048)
open(os.path.join(saida, 'MOTOV.DAT'), 'wb').write(cab + bytes(ini - len(cab)) + c); print('MOTOV.DAT', len(c) >> 10, 'KB')

"""Sons proprios, feitos por sintese (nada vem do jogo) -> SOM2.DAT, no mesmo formato do SOM.DAT. Uso: synth.py <saida> [pasta para previas .wav]
So a musica de pausa (a sirene agora e a do jogo); pausa: musica lenta de 24 s em laco."""
import os, struct, sys, wave, numpy as np
src = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'sounds.py'), encoding='utf-8').read()
exec(src[src.index('FILTROS ='):src.index('def prepara(')])
saida = sys.argv[1]; previa = sys.argv[2] if len(sys.argv) > 2 else None
R = 22050
def fase(f): return 2 * np.pi * np.cumsum(f) / R
def apito(f):
    """tom com poucos harmonicos; o numero de ciclos e arredondado para o laco fechar sem estalo"""
    ciclos = f.sum() / R; f = f * round(ciclos) / ciclos; a = fase(f)
    return np.sin(a) + .45 * np.sin(2 * a) + .28 * np.sin(3 * a) + .1 * np.sin(5 * a)
def sirene(dur, lo, hi, forma):
    t = np.arange(int(dur * R) // 28 * 28) / R / dur
    return apito(lo + (hi - lo) * forma(t))
def pausa():
    """Composicao propria: lenta e escura, 24 s. Contrabaixo dedilhado, cordas graves, poucas notas de piano e vassourinha."""
    T = 24.0; n = int(T * R) // 28 * 28; x = np.zeros(n); rng = np.random.default_rng(11); bt = T / 32   # 32 tempos, 80 por minuto
    def soma(ini, y): i = (int(ini * R) + np.arange(len(y))) % n; np.add.at(x, i, y)
    def nota(m): return 440 * 2 ** ((m - 69) / 12)
    def cordas(m, ini, dur, g):
        t = np.arange(int(dur * R)) / R; env = np.clip(t / .9, 0, 1) * np.clip((dur - t) / 1.3, 0, 1); f = nota(m) * (1 + .003 * np.sin(2 * np.pi * 4.6 * t) * np.clip(t - .5, 0, 1)); y = np.zeros(len(t))
        for des in (-.07, .06): a = 2 * np.pi * np.cumsum(f * 2 ** (des / 12)) / R; y += sum(np.sin(k * a) / k ** 1.75 for k in range(1, 8))
        soma(ini, y * env * g)
    def baixo(m, ini, g=.62): t = np.arange(int(1.5 * R)) / R; f = nota(m); a = 2 * np.pi * f * t; soma(ini, (np.sin(a) + .55 * np.exp(-t * 5) * np.sin(2 * a) + .25 * np.exp(-t * 11) * np.sin(3 * a)) * np.exp(-t * 2.3) * np.clip(t * 260, 0, 1) * g)
    def piano(m, ini, g=.22): t = np.arange(int(2.6 * R)) / R; f = nota(m); soma(ini, sum(np.sin(2 * np.pi * f * k * (1 + .0004 * k * k) * t) * np.exp(-t * (1.1 + .8 * k)) / k ** 1.3 for k in range(1, 6)) * np.clip(t * 400, 0, 1) * g)
    compassos = [(40, (52, 59, 67)), (40, (52, 59, 66)), (36, (48, 55, 64)), (35, (47, 54, 63)), (40, (52, 59, 67)), (45, (45, 52, 60)), (36, (48, 55, 64)), (35, (47, 54, 63))]
    for c, (b0, ac) in enumerate(compassos):
        t0 = c * 4 * bt
        for m in ac: cordas(m, t0, 4 * bt + 1.2, .085)
        for q, d in ((0, 0), (1.5, 0), (2, 7), (3.5, -2 if c % 2 else 12)): baixo(b0 + d, t0 + q * bt)
        for q in (1, 3): t = np.arange(int(.22 * R)) / R; soma(t0 + q * bt, np.diff(rng.normal(size=len(t) + 1)) * np.clip(t * 60, 0, 1) * np.exp(-t * 17) * .16)
        for q in (0, .66, 2, 2.66): t = np.arange(int(.05 * R)) / R; soma(t0 + q * bt, np.diff(rng.normal(size=len(t) + 1)) * np.exp(-t * 90) * .05)
    for q, m in ((2, 71), (3, 74), (3.5, 71), (6, 66), (10.5, 67), (11, 64), (14, 63), (18, 71), (19, 76), (19.5, 74), (22, 72), (26.5, 67), (27, 64), (30, 66), (31, 63)): piano(m, q * bt)
    return x
sons = [('pausa', pausa(), 24000)]
cab = struct.pack('<I', len(sons)); dados = bytearray(); ini = 4 + 24 * len(sons); ini += -ini % 16
for nome, x, pico in sons:
    x = np.round(x / np.abs(x).max() * pico).astype('i2'); b = struct.pack('<4s4BII', b'APCM', 1, 1, 1, 0, R * 4096 // 48000, len(x)) + spu(x, True)
    cab += struct.pack('<16s2I', nome.encode(), ini + len(dados), len(b)); dados += b + b'\0' * (-len(b) % 16); print(f'{nome:9} {len(x) / R:5.2f} s {len(b) // 1024:3} KB')
    if previa:
        os.makedirs(previa, exist_ok=True)
        with wave.open(os.path.join(previa, nome + '.wav'), 'wb') as o: o.setparams((1, 2, R, 0, 'NONE', '')); o.writeframes(np.tile(x, 2).tobytes())
open(os.path.join(saida, 'SOM2.DAT'), 'wb').write(cab + b'\0' * (ini - len(cab)) + dados); print(f'SOM2.DAT {(ini + len(dados)) // 1024} KB')

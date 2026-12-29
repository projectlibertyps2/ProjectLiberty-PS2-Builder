"""Sounds of the bowling alley and of the pool table, from the player's copy (banks SCRIPT_AMBIENT\\BOWLING_ALLEY and POOL_TABLE, collisions) -> added to SOM.DAT; can run again.
Usage: minigame_sounds.py <GTA IV folder> <folder with SOM.DAT>. The jingles are not recordings: the game plays one note in several pitches, with the numbers of sounds.dat15; the same is done here."""
import os, struct, sys, numpy as np
g, saida = sys.argv[1:3]; aqui = os.path.dirname(os.path.abspath(__file__)); sys.argv = ['x', g, saida]; __file__ = os.path.join(aqui, 'sounds.py'); t = open(__file__, encoding='utf-8').read()
exec(t[:t.index("CHAVE = k; f, E = rpf('resident.rpf')")]); import sound_names as nomesom; exec(t[t.index('def ids(d)'):t.index("for b in ('amb_resident'")])
BD, BH, BW = {}, {}, {}
for arq, bancos in (('resident.rpf', ('collisions', 'amb_resident')), ('script_ambient.rpf', ('bowling_alley', 'pool_table'))):
    f, E = rpf(arq)
    for b in bancos: BD[b] = banco(f, E, b); BH[b] = ids(BD[b]); BW[b] = ondas_(BD[b])
IDX = nomesom.Indice(g, BH)
def pega(nome, k=0, teto=4.0):
    L = [(b, h) for b, h in IDX.ondas(nome) if BW[b][BH[b].index(h)]]; b, h = L[min(k, len(L) - 1)]; w = BW[b][BH[b].index(h)]; x = pcm(BD[b], w, teto).astype('f8'); return x / (np.abs(x).max() + 1e-9), w['sr'], w['loop']
N = []
def poe(nome, x, sr, taxa, volume=1.0): y, r = prepara(x * 22000 * volume, sr, taxa, False) if sr > taxa * 1.02 else ((x * 22000 * volume).astype('i2'), sr); N.append((nome, y, r))
R = 'SCRIPT_AMBIENT_BOWLING_ALLEY_'; pre = R if R + 'NOTE_LOOP' in IDX.nome else next(k for k in IDX.nome if k.endswith('BOWLING_ALLEY_NOTE_LOOP'))[:-9]
x, sr, _ = pega('BOWLING_ALLEY_ROLLING_BALL') if IDX.ondas('BOWLING_ALLEY_ROLLING_BALL') else (lambda w: (pcm(BD['bowling_alley'], w).astype('f8') / 20000, w['sr'], 0))(BW['bowling_alley'][BH['bowling_alley'].index(0x2d5bc252)])
f_ = sr // 20; a = np.linspace(0, 1, f_); y = x.copy()  # the ball rolling is a loop: long enough for the slowest throw
while len(y) < 3.2 * sr: y[-f_:] = y[-f_:] * (1 - a) + x[:f_] * a; y = np.concatenate([y, x[f_:]])
for nm, du in (('b_rol1', 1.6), ('b_rol2', 2.5)): z = y[:int(du * sr)].copy(); z[-sr // 3:] *= np.linspace(1, 0, sr // 3); z[:sr // 30] *= np.linspace(0, 1, sr // 30); poe(nm, z, sr, 11025)
for k in range(3): x, sr, _ = pega('BOWLING_ALLEY_STRIKE', k); poe(f'b_strike{k}', x, sr, 22050)
x, sr, _ = pega('BOWLING_ALLEY_BALL_HIT'); poe('b_pino', x, sr, 22050)
x, sr, _ = pega('BOWLING_ALLEY_GUTTER'); poe('b_canaleta', x, sr, 16000)
x, sr, _ = pega('BOWLING_ALLEY_HIT_BACK_OF_ALLEY'); poe('b_fundo', x, sr, 16000)
w = BW['bowling_alley'][BH['bowling_alley'].index(0xf424cbb2)]; x, sr = pcm(BD['bowling_alley'], w).astype('f8') / 32768, w['sr']; poe('b_varre', x, sr, 16000)
x, sr, _ = pega('BOWLING_ALLEY_LIFT_THEN_CLEAR_PINS_MT_CLANGS_DOWN'); poe('b_desce', x, sr, 16000)
nota, sn, laco = pega(pre + 'NOTE_LOOP')
def reg(nome): a, b = IDX.nome[nome]; return IDX.reg[a:a + b]
def vinheta(base, n, extra=0):
    """the notes of a jingle: pitch in cents (flag 4), silence before (flag 0x40), time held"""
    s = []
    for i in range(1, n + 1):
        r = reg(f'BOWLING_ALLEY_JINGLES_{base}_NOTE_{i:02d}'); fl = r[11]; q = 15; tom = antes = 0  # 1 kind, 4 name, 4 bits, 2, flags, ...
        if fl & 4: tom = struct.unpack_from('<h', r, q)[0]; q += 2
        if fl & 0x40: antes = struct.unpack_from('<h', r, q)[0]; q += 2
        s.append((tom, antes, struct.unpack_from('<I', r, q + 6)[0]))
    out = np.zeros(0); SR = 11025
    for tom, antes, ms in s:
        m = int(ms * SR / 1000); passo = 2 ** ((tom + extra - 800) / 1200) * sn / SR; i = np.arange(m) * passo; L = len(nota) - laco; i = np.where(i < len(nota) - 1, i, laco + (i - laco) % (L - 1)); y = np.interp(i, np.arange(len(nota)), nota)
        e = np.minimum(1, np.minimum(np.arange(m) / (.004 * SR), (m - np.arange(m)) / ((.35 if ms > 500 else .03) * SR))); out = np.concatenate([out, np.zeros(int(antes * SR / 1000)), y * e])
    print(base, extra, s, round(len(out) / SR, 2), 's'); return out, SR
for nome, b, n, e in (('b_vinicio', 'START_GAME', 6, 0), ('b_vstrike', 'STRIKE', 4, 0), ('b_vdouble', 'STRIKE', 4, 300), ('b_vturkey', 'STRIKE', 4, 600), ('b_vcanal', 'GUTTER', 4, 0), ('b_vfim', 'WIN', 8, 0)): x, sr = vinheta(b, n, e); poe(nome, x * .8, sr, 11025)
for k in range(3): x, sr, _ = pega('POOL_TABLE_BALL_HIT_BALL', k); poe(f's_bola{k}', x, sr, 32000)
x, sr, _ = pega('POOL_TABLE_POCKET_BALL'); poe('s_cacapa', x, sr, 22050)
for k in range(2): x, sr, _ = pega('POOL_TABLE_CUE_HIT_BALL', k); poe(f's_taco{k}', x, sr, 32000)
x, sr, _ = pega('POOL_TABLE_BALL_HIT_CUSHION'); poe('s_tabela', x, sr, 22050); x, sr, _ = pega('POOL_TABLE_PLACE_BALL'); poe('s_poe', x, sr, 22050)
for k in range(3): i = [j for j, (b, h) in enumerate(IDX.ondas('POOL_TABLE_CHALK_CUE_SEQ_RND')) if b == 'pool_table'][k]; x, sr, _ = pega('POOL_TABLE_CHALK_CUE_SEQ_RND', i); poe(f's_giz{k}', x, sr, 22050)
d = open(os.path.join(saida, 'SOM.DAT'), 'rb').read(); n = struct.unpack_from('<I', d)[0]; S = []
for i in range(n):
    nm, o, z = struct.unpack_from('<16s2I', d, 4 + 24 * i); nm = nm.rstrip(b'\0')
    if nm.decode() not in [q[0] for q in N] + ['b_rola']: S.append((nm, d[o:o + z]))
for nm, x, sr in N: b = struct.pack('<4s4BII', b'APCM', 1, 1, 0, 0, sr * 4096 // 48000, len(x)) + spu(x, False); S.append((nm.encode(), b)); print(f'{nm:11} {len(x) / sr:5.2f} s {sr:5} Hz {len(b) // 1024:3} KB')
o = 4 + 24 * len(S); o += -o % 16; cab = struct.pack('<I', len(S)); c = b''
for nm, b in S: cab += struct.pack('<16s2I', nm, o + len(c), len(b)); c += b + b'\0' * (-len(b) % 16)
q = os.path.join(saida, 'SOM.DAT'); open(q + '.n', 'wb').write(cab + b'\0' * (o - len(cab)) + c); os.replace(q + '.n', q); print('SOM.DAT', len(S), 'sounds', (o + len(c)) // 1024, 'KB')

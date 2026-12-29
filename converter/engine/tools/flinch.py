"""Reacao a tiro do jogo original (dam_ad.wad: clipes ADITIVOS de 0,33 s, um por lado) -> FLINCH.DAT. Uso: flinch.py <pasta do GTA IV> <saida>
Cada clipe guarda so o desvio de cada osso (identidade no comeco e no fim), por isso vale por cima de qualquer movimento, com arma na mao ou andando.
FLINCH.DAT: u32 clipes, quadros, ossos; f32 duracao; nomes char[ossos][16]; s16 quat[clipes][quadros][ossos][4] (x32767). Clipes na ordem frente, costas, esquerda, direita (o lado atingido)."""
import os, struct, sys, numpy as np
aqui = os.path.dirname(os.path.abspath(__file__)); g, saida = sys.argv[1:3]
# o leitor de clipes e o mesmo de animations.py: usa a parte dele que vem antes da montagem dos arquivos
fonte = open(os.path.join(aqui, 'animations.py'), encoding='utf-8').read(); fonte = fonte[:fonte.index('nomes, C = [], []')]
A = {'__file__': os.path.join(aqui, 'animations.py'), '__name__': 'leitor'}; exec(compile(fonte, 'animations.py', 'exec'), A)
rage, qmul, nomeO = A['rage'], A['qmul'], A['nomeO']; r = rage.Rsc(A['im'].ler('dam_ad.wad'))
OSSOS = ['Char_Spine1', 'Char_Spine2', 'Char_Spine3', 'Char_Neck', 'Char_Head', 'Char_L_UpperArm', 'L_ArmRoll', 'Char_R_UpperArm', 'R_ArmRoll']; NQ = 11
def canal(o):
    if r.u32(o + 4) == 0xb00: return np.frombuffer(r.s, '<f4', 4, o + 20).astype('f8')[None]  # rotacao constante guardada no proprio canal
    return A['canal'](o)
n = r.u16(0x14); D = dict(zip(struct.unpack_from(f'<{n}I', r.s, r.p(0x10)), r.lista(0x18))); A['r'] = r; out = []
for nome in ('front', 'back', 'left', 'right'):
    an = D[rage.jenkins(nome)]; dur = struct.unpack_from('<f', r.s, an + 12)[0]; T = {}
    for bl in r.lista(an + 0x14):
        for t in r.lista(bl):
            i = A['osso'].get(r.u16(t + 2))
            if r.s[t] != 1 or i is None: continue
            ch = [canal(r.p(t + 4 + 4 * j)) for j in range(r.u32(t + 20))]
            v = np.tile(ch[0][:, :4], (NQ, 1))[:NQ] if ch[0].ndim == 2 else np.column_stack([np.resize(x, NQ) if len(x) == 1 else x[:NQ] for x in ch]); T[nomeO[i]] = v / np.linalg.norm(v, axis=1)[:, None]
    for i, j in A['seguem']:  # o osso de torcao do ombro acompanha o braco de cima
        if nomeO[i] in OSSOS: c = qmul(np.array(A['bind'][j][3:7]) * [-1, -1, -1, 1], np.array(A['bind'][i][3:7])); T[nomeO[i]] = qmul(qmul(c * [-1, -1, -1, 1], T[nomeO[j]]), c)
    Q = np.stack([T[o] for o in OSSOS], 1); Q[Q[..., 3] < 0] *= -1; out.append(Q); print(f'{nome:6} {dur:.2f} s, maior desvio {np.degrees(2 * np.arccos(np.clip(Q[..., 3], -1, 1))).max(0).round(0).tolist()}')
b = struct.pack('<3If', 4, NQ, len(OSSOS), dur) + b''.join(o.encode().ljust(16, b'\0') for o in OSSOS) + np.round(np.stack(out) * 32767).astype('<i2').tobytes()
open(os.path.join(saida, 'FLINCH.DAT'), 'wb').write(b); print('FLINCH.DAT', len(b), 'bytes')

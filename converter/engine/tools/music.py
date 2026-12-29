"""Musica do loading da copia do jogador -> MUSICA.DAT (ADPCM do SPU2, mono). Uso: music.py <pasta do GTA IV> <saida> [previa.wav]
loading.rpf e um RPF3 com tabela cifrada; a faixa e um stream em blocos, IMA ADPCM, um canal depois do outro dentro de cada bloco."""
import os, struct, sys, wave, numpy as np
sys.path.append(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'tools', 'redux', 'read'))
import rage
g, saida = sys.argv[1], sys.argv[2]; TAXA = 28000; SEG = 40
f = open(os.path.join(g, 'pc', 'audio', 'sfx', 'loading.rpf'), 'rb'); _, tsz, n, _, _ = struct.unpack('<4s4I', f.read(20))
f.seek(0x800); t = rage.aes(rage.chave(os.path.join(g, 'GTAIV.exe')), f.read(tsz)); h = rage.jenkins('loading_tune')
for i in range(n):
    a, tam, off, _ = struct.unpack_from('<4I', t, 16 * i)
    if a == h: break
else: sys.exit('loading_tune nao esta em loading.rpf')
f.seek(off); d = f.read(tam); w = struct.unpack_from('<12I', d); nb, bloco, can, ini = w[2], w[3], w[9], w[11]
passos = [7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767]
salto = [-1,-1,-1,-1,2,4,6,8] * 2
def ima(b):
    out = np.empty(len(b) * 2, 'i2'); p = ix = k = 0
    for x in b:
        for q in (x & 15, x >> 4):
            s = passos[ix]; v = s >> 3
            if q & 1: v += s >> 2
            if q & 2: v += s >> 1
            if q & 4: v += s
            p = p - v if q & 8 else p + v; p = 32767 if p > 32767 else -32768 if p < -32768 else p
            ix += salto[q]; ix = 0 if ix < 0 else 88 if ix > 88 else ix; out[k] = p; k += 1
    return out
ch = [[] for _ in range(can)]
for b in range(nb):
    o = ini + b * bloco; B = d[o:o + bloco]; cont = struct.unpack_from('<I', B, 28)[0]; dados = bloco - cont * can * 2048
    for c in range(can):
        s = dados + c * cont * 2048; ch[c].append(B[s:s + cont * 2048])
x = np.mean([ima(b''.join(c)).astype('f4') for c in ch], 0)
m = int(len(x) * TAXA / 44100); F = np.fft.rfft(x)[:m // 2 + 1]; y = np.fft.irfft(F, m) * (m / len(x))
vivo = np.flatnonzero(np.abs(y) > 200); y = y[vivo[0]:vivo[-1] + 1]; todo = y.copy(); y = y[:SEG * TAXA]; y *= 26000 / np.abs(y).max()
y = y[:len(y) // 28 * 28]
# menu de pausa: o tema do proprio jogo, 30 s em laco, emendado sem corte -> SOM2.DAT
f_ = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'sounds.py'), encoding='utf-8').read(); exec(f_[f_.index('FILTROS ='):f_.index('def prepara(')]); R_ = 18000
t0 = min(SEG, max(0, len(todo) / TAXA - 34)); z = todo[int(t0 * TAXA):int((t0 + 32) * TAXA)]; z = np.fft.irfft(np.fft.rfft(z)[:int(len(z) * R_ / TAXA) // 2 + 1], int(len(z) * R_ / TAXA)) * (R_ / TAXA); k_ = 2 * R_; r_ = np.linspace(0, 1, k_); z[:k_] = z[:k_] * r_ + z[-k_:] * (1 - r_); z = z[:len(z) - k_]; z = z[:len(z) // 28 * 28]; z = np.round(z / np.abs(z).max() * 25000).astype('i2')
b_ = struct.pack('<4s4BII', b'APCM', 1, 1, 1, 0, R_ * 4096 // 48000, len(z)) + spu(z, True); open(os.path.join(saida, 'SOM2.DAT'), 'wb').write(struct.pack('<I16s2I', 1, b'pausa', 32, len(b_)) + bytes(4) + b_); print('SOM2.DAT', len(b_) // 1024, 'KB', round(len(z) / R_, 1), 's')
if len(sys.argv) > 3:
    with wave.open(sys.argv[3], 'wb') as wv: wv.setparams((1, 2, TAXA, 0, 'NONE', '')); wv.writeframes(y.astype('<i2').tobytes())
K = [(0, 0), (60, 0), (115, -52), (98, -55), (122, -60)]
out = bytearray(); h1 = h2 = 0; L = y.tolist(); N = len(L) // 28
for bi in range(N):
    s = L[bi * 28:bi * 28 + 28]; melhor = None
    for fi, (k1, k2) in enumerate(K):
        a1, a2, pico = h1, h2, 0.0
        for v in s:
            e = abs(v - (a1 * k1 + a2 * k2) / 64); pico = e if e > pico else pico; a2, a1 = a1, v
        if melhor is None or pico < melhor[0]: melhor = (pico, fi)
    pico, fi = melhor; k1, k2 = K[fi]; sh = 12
    while sh > 0 and (7 << (12 - sh)) < pico: sh -= 1
    esc = 1 << (12 - sh); qs = []
    for v in s:
        pr = (h1 * k1 + h2 * k2) / 64; q = int(round((v - pr) / esc)); q = -8 if q < -8 else 7 if q > 7 else q
        r = pr + q * esc; r = 32767 if r > 32767 else -32768 if r < -32768 else r; h2, h1 = h1, r; qs.append(q & 15)
    out += bytes([fi << 4 | sh, 4 if bi == 0 else 3 if bi == N - 1 else 2] + [qs[j] | qs[j + 1] << 4 for j in range(0, 28, 2)])
open(os.path.join(saida, 'MUSICA.DAT'), 'wb').write(struct.pack('<4s3I', b'APCM', 1 | 1 << 8 | 1 << 16, TAXA * 4096 // 48000, N * 28) + out)
print(f'MUSICA.DAT {len(out) // 1024} KB, {N * 28 / TAXA:.1f} s, {TAXA} Hz mono')
# menu de pausa, faixa inteira (~9 min): PAUSA.DAT no formato de pedacos das radios (lido do disco aos poucos; nao cabe na memoria)
# setor 0: u32 pedacos, u32 taxa; depois pedacos de 4096 bytes: 2048 esquerda + 2048 direita, cada um {s16 preditor, u8 passo, u8 0, 2044 bytes IMA}
def faixa_(tam_, off_):  # decodifica uma faixa do loading.rpf (mesmo formato do tema de carregamento): media dos canais, 44,1 kHz
    f.seek(off_); d_ = f.read(tam_); w_ = struct.unpack_from('<12I', d_); nb_, bl_, can_, ini_ = w_[2], w_[3], w_[9], w_[11]; ch_ = [[] for _ in range(can_)]
    for b in range(nb_):
        o = ini_ + b * bl_; B = d_[o:o + bl_]; cont = struct.unpack_from('<I', B, 28)[0]; da = bl_ - cont * can_ * 2048
        for c in range(can_): s_ = da + c * cont * 2048; ch_[c].append(B[s_:s_ + cont * 2048])
    return np.mean([ima(b''.join(c)).astype('f4') for c in ch_], 0)
ES_ = [struct.unpack_from('<4I', t, 16 * i) for i in range(n)]; gr_ = max((e for e in ES_ if not e[2] & 0x80000000), key=lambda e: e[1])  # a faixa mais longa do loading.rpf: a musica do menu inteira (~9 min)
xP = faixa_(gr_[1], gr_[2]); print('faixa do menu:', len(xP) / 44100, 's')
x = xP
TP = 22050; mP = int(len(x) * TP / 44100); zP = np.fft.irfft(np.fft.rfft(x)[:mP // 2 + 1], mP) * (mP / len(x)); vP = np.flatnonzero(np.abs(zP) > 200); zP = zP[vP[0]:vP[-1] + 1]; zP *= 26000 / np.abs(zP).max()
nP = len(zP) // 4096; zP = np.clip(zP[:nP * 4096], -32768, 32767).astype(np.int32).tolist(); pedP = bytearray(); ixP = 0
for b in range(nP):
    s = zP[b * 4096:(b + 1) * 4096]; p = s[0]; blk = bytearray(struct.pack('<hBB', p, ixP, 0)); ix = ixP
    for j in range(8, 4096, 2):
        byte = 0
        for h in (0, 1):
            st = passos[ix]; dif = s[j + h] - p; q = 0
            if dif < 0: q = 8; dif = -dif
            dl = st >> 3
            if dif >= st: q |= 4; dif -= st; dl += st
            if dif >= st >> 1: q |= 2; dif -= st >> 1; dl += st >> 1
            if dif >= st >> 2: q |= 1; dl += st >> 2
            p = p - dl if q & 8 else p + dl; p = 32767 if p > 32767 else -32768 if p < -32768 else p
            ix += salto[q]; ix = 0 if ix < 0 else 88 if ix > 88 else ix; byte |= q << (4 * h)
        blk.append(byte)
    ixP = ix; pedP += blk + blk
open(os.path.join(saida, 'PAUSA.DAT'), 'wb').write(struct.pack('<2I', nP, TP).ljust(2048, b'\0') + pedP)
print(f'PAUSA.DAT {len(pedP) // 1024} KB, {nP * 4096 / TP:.0f} s, {TP} Hz')

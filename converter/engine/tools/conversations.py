"""As conversas de carro do jogo entre Niko, Roman e Little Jacob -> CONVERSA.DAT. Uso: conversations.py <pasta do GTA IV> <saida>
Texto: tabelas FCRC*AU / FCJC*AU do american.gxt; a chave do nome do audio e a chave do texto + 'a' (o jenkins final e reversivel). Som: scripted_speech.rpf, onda = nome do audio + '_01'.
CONVERSA.DAT: setor 0: u32 {marca, n}; n x {u16 quem (0 Roman, 1 Jacob), u16 bebado; u32 setor, falas, bytes}. Conversa: falas x {u32 posicao, bytes; f32 segundos; u32 texto (posicao na conversa)}, textos. Depois os blocos APCM."""
import os, re, struct, sys, numpy as np
from concurrent.futures import ProcessPoolExecutor
AQUI = os.path.dirname(os.path.abspath(__file__)); g, saida = sys.argv[1], sys.argv[2]; src = open(os.path.join(AQUI, 'sounds.py'), encoding='utf-8').read(); src = src[:src.index('\ndef pega(')]; src = src[:src.rindex('\ndef ids(')] + src[src.rindex('\ndef ids('):]
exec(src); M32 = 0xffffffff; TETO = 36864 - 16
def des(h):  # desfaz o fim do jenkins
    h = h * pow(0x8001, -1, 1 << 32) & M32; x = h
    for _ in range(4): x = h ^ (x >> 11)
    return x * pow(9, -1, 1 << 32) & M32
def mais(h, s):
    for c in s: h = h + ord(c) & M32; h = h + (h << 10) & M32; h ^= h >> 6
    h = h + (h << 3) & M32; h ^= h >> 11; return h + (h << 15) & M32
def gxt():
    d = open(os.path.join(g, 'common', 'text', 'american.gxt'), 'rb').read(); p = 4 if d[4:8] == b'TABL' else 0; T = {}
    for i in range(struct.unpack_from('<I', d, p + 4)[0] // 12):
        nm, o = struct.unpack_from('<8sI', d, p + 8 + 12 * i); nm = nm.split(b'\0')[0].decode(); q = o if d[o:o + 4] == b'TKEY' else o + 8; m = struct.unpack_from('<I', d, q + 4)[0] // 8; dt = q + 16 + m * 8
        if nm[:2] == 'FC': T[nm] = {kk: d[dt + oo:dt + oo + 800].decode('utf-16le', 'ignore').split('\0')[0] for oo, kk in (struct.unpack_from('<2I', d, q + 8 + 8 * j) for j in range(m))}
    return T
def faz(w):
    y, sr, alvo = w; y, sr = prepara(y, sr, alvo, False); b = struct.pack('<4s4BII', b'APCM', 1, 1, 0, 0, sr * 4096 // 48000, len(y)) + spu(y, False); return b + bytes(-len(b) % 16), len(y) / sr
if __name__ == '__main__':
    T = gxt(); f, E = rpf('scripted_speech.rpf'); B = {}; conv = []; trab = []
    for tab, quem, beb in (('FCRC1AU', 0, 0), ('FCRC2AU', 0, 0), ('FCJC1AU', 1, 0), ('FCJC2AU', 1, 0), ('FCRDCAU', 0, 1), ('FCJDCAU', 1, 1)):
        K = T[tab]; G_ = {}
        for h, v in K.items():
            a = K.get(mais(des(h), 'a'))
            if v.startswith('~z~') and a and '~' not in a: G_.setdefault(a[:-1], []).append((a, re.sub('~.*?~', '', v).strip()))
        for nome, L in sorted(G_.items()):
            falas = []
            for a, texto in sorted(L):
                bn = a.split('_')[0].lower()
                if bn not in B: d_ = banco(f, E, bn); B[bn] = d_, dict(zip(ids(d_), ondas_(d_)))
                d_, H_ = B[bn]; w = H_.get(rage.jenkins(a.lower() + '_01'))
                if not w: print('sem som', a); continue
                y = pcm(d_, w, 30); dur = len(y) / w['sr']; alvo = min(16000, int(TETO / 16 * 28 / (dur + .02))); falas.append((len(trab), texto.encode('latin1', 'replace').replace(b'\x92', b"'"))); trab.append((y, w['sr'], alvo))
            if len(falas) > 1: conv.append((nome, quem, beb, falas))
    print(len(conv), 'conversas', len(trab), 'falas; a mais longa', round(max(len(y) / s for y, s, _ in trab), 1), 's')
    with ProcessPoolExecutor(6) as ex: R = list(ex.map(faz, trab, chunksize=8))
    s = 1; blo = []
    for nome, q, b, F in conv:
        n = 16 * len(F) + sum(len(t) + 1 for _, t in F); assert n <= 4096, (nome, n); blo.append((s, n)); s += (n + 2047) // 2048
    pos = {}; corpo = b''; ini = s * 2048
    for _, _, _, F in conv:
        for i, _ in F: pos[i] = ini + len(corpo); corpo += R[i][0]
    out = struct.pack('<2I', 0x31564E43, len(conv)) + b''.join(struct.pack('<2H3I', q, b, se, len(F), n) for (_, q, b, F), (se, n) in zip(conv, blo)); out = out.ljust(2048, b'\0')
    for (_, _, _, F), (_, n) in zip(conv, blo):
        c = b''; tx = b''
        for i, t in F: c += struct.pack('<2IfI', pos[i], len(R[i][0]), R[i][1], 16 * len(F) + len(tx)); tx += t + b'\0'
        c += tx; out += c.ljust((n + 2047) // 2048 * 2048, b'\0')
    assert len(out) == ini; open(os.path.join(saida, 'CONVERSA.DAT'), 'wb').write(out + corpo); print('CONVERSA.DAT', (len(out) + len(corpo)) // 1024, 'KB', [(n, len(F)) for n, _, _, F in conv])

"""Logos em preto e branco das 21 radios, da copia do jogador -> LOGOS.DAT. Uso: logos.py <pasta do GTA IV> <saida>
Na ordem de RADIOS do radios.py; cada um numa vaga de 6144 bytes: TexD de 128 x 64 (o jogo so guarda na memoria o da radio que esta tocando)."""
import os, sys
aqui = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'hud.py'); s_ = open(aqui, encoding='utf-8').read(); __file__ = aqui; exec(s_[:s_.index("ORDEM = '")]); exec(s_[s_.index('def recorta(a):'):s_.index("R = txd('radio_hud_colored.wtd')")])
L = 'lrr jnr vladivostok thevibe plr wktt integrity k109 radiobroker sanjuan lchc vicecityfm thejourney selfactualizationfm if99 fusion tuffgong beat theclassics electrochoc ramjamfm'.split()
R = {**txd('radio_hud_noncolored_eflc.wtd'), **txd('radio_hud_noncolored.wtd')}; out = b''; folha = []
for n in L:
    a = abre(R[n + '_bw'], 256).astype('f4'); a = escala(a, 128, 64) if a.shape[:2] != (64, 128) else a
    if a[..., 3].min() > 250: a = recorta(a)
    v = a[..., :3].mean(2, keepdims=True); a[..., :3] = np.clip(v * 255 / max(np.percentile(v[a[..., 3] > 200], 97), 1), 0, 255); folha.append(a); out += texd(a).ljust(6144, b'\0')
open(os.path.join(saida, 'LOGOS.DAT'), 'wb').write(out); print(f'LOGOS.DAT {len(out) // 1024} KB, {len(L)} logos')
if len(sys.argv) > 3:  # folha de conferencia em PNG
    import zlib; f = np.concatenate([np.concatenate([(x[..., :3] * x[..., 3:] / 255 + 90 * (1 - x[..., 3:] / 255)) for x in folha[i:i + 7]], 1) for i in (0, 7, 14)], 0).clip(0, 255).astype('u1'); h, w = f.shape[:2]; c = lambda k, d: struct.pack('>I', len(d)) + k + d + struct.pack('>I', zlib.crc32(k + d))
    open(sys.argv[3], 'wb').write(b'\x89PNG\r\n\x1a\n' + c(b'IHDR', struct.pack('>2I5B', w, h, 8, 2, 0, 0, 0)) + c(b'IDAT', zlib.compress(b''.join(b'\0' + f[y].tobytes() for y in range(h)))) + c(b'IEND', b''))

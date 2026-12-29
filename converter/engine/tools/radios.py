"""Radios da copia do jogador -> RADIO.DAT. Uso: radios.py <pasta do GTA IV> <saida> [MB por radio de musica]
Cada estacao de musica alterna vinheta, faixa, locutor e anuncio, como no jogo; as de conversa vao inteiras. Se a copia tiver o pacote Radio Restoration (update/pc/audio/sfx), as faixas devolvidas entram primeiro.
As faixas do jogo ja sao IMA ADPCM de 32 kHz: os dois canais sao copiados sem recomprimir.
RADIO.DAT: setor 0 {u32 radios; por radio char nome[22], u16 taxa / 10, u32 primeiro pedaco, u32 pedacos}; depois pares de 2048 bytes esquerda + 2048 direita (4096 amostras)."""
import os, random, re, struct, sys
sys.path.append(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'tools', 'redux', 'read'))
import rage
g, saida = sys.argv[1], sys.argv[2]; teto = float(sys.argv[3] if len(sys.argv) > 3 else 52) * 2**20
PASSO = [7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767]
def anda(b, p, i):
    for x in b:
        for c in (x & 15, x >> 4):
            s = PASSO[i]; q = s >> 3
            if c & 1: q += s >> 2
            if c & 2: q += s >> 1
            if c & 4: q += s
            p = max(-32768, min(32767, p - q if c & 8 else p + q)); i = max(0, min(88, i + (-1, -1, -1, -1, 2, 4, 6, 8)[c & 7]))
    return p, i
k = rage.chave(os.path.join(g, 'GTAIV.exe'))
def abre(p):
    if not os.path.exists(p): return None, {}
    f = open(p, 'rb'); h = f.read(20); ts, ne = struct.unpack('<2I', h[4:12]); f.seek(0x800); t = rage.aes(k, f.read(ts))
    return f, {hh: (off, sz) for hh, sz, off, fl in (struct.unpack_from('<4I', t, i * 16) for i in range(ne)) if not (off & 0x80000000 or fl & 0x80000000)}
SFX = os.path.join(g, 'pc', 'audio', 'sfx'); novo = os.path.join(g, 'update', 'pc', 'audio')
rest, REST = abre(os.path.join(novo, 'sfx', 'RADIO_RESTORATION.rpf'))
cfg = os.path.join(novo, 'config', 'SOUNDS.DAT15'); cfg = cfg if os.path.exists(cfg) else os.path.join(g, 'pc', 'audio', 'config', 'SOUNDS.DAT15')
NOMES = {}
for m in re.finditer(rb'(?:RR_CELL_)?(RADIO_[A-Z0-9_]+)\\([A-Z0-9_]{2,})', open(cfg, 'rb').read()): NOMES.setdefault(m.group(1).decode().lower(), set()).add(m.group(2).decode().lower())
def cabeca(f, o): f.seek(o); q = f.read(112); w = struct.unpack_from('<16I', q); return (struct.unpack_from('<H', q, 104)[0], struct.unpack_from('<I', q, 96)[0]) if w[9] == 2 and not w[3] % 2048 and w[3] > 2048 else (0, 0)
def pedacos(f, o, sz):
    """Todos os pedacos (4096 amostras, dois canais) de uma faixa, ja com o estado do ADPCM no comeco de cada um."""
    f.seek(o); d = f.read(sz); w = struct.unpack_from('<16I', d); nb, bs, do = w[2], w[3], w[11]; L, R = [], []
    for b in range(nb):
        o = do + b * bs; n = struct.unpack_from('<I', d, o + 36)[0] // 4096; r0 = struct.unpack_from('<I', d, o + 40)[0]
        if not 0 < n <= bs // 4096: break
        L += [d[o + 2048 + j * 2048:o + 4096 + j * 2048] for j in range(n)]; R += [d[o + 2048 + (r0 + j) * 2048:o + 4096 + (r0 + j) * 2048] for j in range(n)]
    N = len(L)
    if N < 6: return []
    def confere(t, c):
        for j in range(N // 2, min(N // 2 + 3, N - 1)):
            e0 = struct.unpack_from('<hB', d, t + 3 * j)
            if e0[1] > 88 or anda(c[j], *e0) != struct.unpack_from('<hB', d, t + 3 * j + 3): return False
        return True
    tl = 136 if confere(136, L) else None; tr_ = next((t for t in range(136 + 3 * N, min(do - 3 * N, 136 + 3 * N + 512) + 1) if confere(t, R)), None)
    if tl is None or tr_ is None: return []
    out = []
    for j in range(N):
        s = b''
        for c, t in ((L[j], tl), (R[j], tr_)): p0, i0 = struct.unpack_from('<hB', d, t + 3 * j); s += struct.pack('<hBx', *anda(c[:4], p0, min(i0, 88))) + c[4:]
        out.append(s)
    return out
# nome na tela, arquivo; as quatro primeiras na ordem de sempre (logotipos do HUD)
RADIOS = [('LIBERTY ROCK RADIO', 'liberty_rock'), ('JAZZ NATION RADIO', 'jazz_nation'), ('VLADIVOSTOK FM', 'vladivostok'), ('THE VIBE 98.8', 'the_vibe'),
    ('PUBLIC LIBERTY RADIO', 'plr'), ('WKTT RADIO', 'wktt'), ('INTEGRITY 2.0', 'lazlow'), ('K109 THE STUDIO', 'k109_the_studio'), ('RADIO BROKER', 'dance_rock'), ('SAN JUAN SOUNDS', 'san_juan_sounds'), ('L.C. HARDCORE', 'hardcore'), ('VICE CITY FM', 'vcfm'),
    ('THE JOURNEY', 'classical_ambient'), ('SELF-ACTUALIZATION', 'meditation'), ('IF99', 'afro_beat'), ('FUSION FM', 'fusion_fm'), ('TUFF GONG RADIO', 'babylon'), ('THE BEAT 102.7', 'beat_95'), ('THE CLASSICS 104.1', 'ny_classics'), ('ELECTRO-CHOC', 'dance_mix'), ('RAMJAM FM', 'ramjamfm')]
# r87: o pacote devolvido tem uma fala so por numero, mas varias estacoes tem falas com o mesmo numero; o locutor de San Juan saia em Vladivostok e na Hardcore.
# De quem e cada uma: a voz comparada com as falas que so existem no arquivo de cada estacao (47 de 48 certas na conferencia); bate com os numeros que faltam em cada uma
DONO = {f'solo_{i:02d}': 'san_juan_sounds' if i < 19 else 'hardcore' if i < 21 else 'vladivostok' for i in range(10, 26)}; DONO.update({f'id_{i:02d}': 'liberty_rock' for i in (7, 8, 11, 22)})
FALADAS = ('plr', 'wktt', 'lazlow'); so = sys.argv[4].split(',') if len(sys.argv) > 4 else None
fa, AN = abre(os.path.join(SFX, 'radio_adverts.rpf')); anuncios = sorted(AN); random.Random(5).shuffle(anuncios)
cab = struct.pack('<I', len(RADIOS)); ini = 0; saiu = open(os.path.join(saida, 'RADIO.DAT'), 'wb'); saiu.write(bytes(2048))
for nome, arq in RADIOS:
    f, E = abre(os.path.join(SFX, f'radio_{arq}.rpf')); N = NOMES.get('radio_' + arq, set()); D, taxa, sobra = [], 0, set(E); nr = 0
    vistos = set()
    for n in sorted(N):
        serve = lambda x, n_: x in E or x in REST and DONO.get(n_, arq) == arq
        h = next((x for x, n_ in ((rage.jenkins(n[:len(n) - c]), n[:len(n) - c]) for c in range(4)) if serve(x, n_)), 0); veio = 'r' if h in REST else 'j' if h in E else None  # o texto da tabela pode trazer lixo no fim
        if h in vistos: continue
        vistos.add(h)
        # solo_NN e id_NN existem em varias estacoes com o mesmo nome: o do proprio arquivo vale mais
        if h in E and not (h in REST and arq in ('beat_95', 'ny_classics')): veio = 'j'  # nestas duas a mixagem inteira foi refeita com as faixas devolvidas
        if not veio: continue
        ff, (o, sz) = (rest, REST[h]) if veio == 'r' else (f, E[h]); hz, am_ = cabeca(ff, o); sobra.discard(h)
        if hz: D.append((n, veio, ff, o, sz, hz, am_ / hz))
    for h in sorted(sobra):  # no arquivo mas sem nome na tabela
        hz, am_ = cabeca(f, E[h][0])
        if hz: D.append(('%08x' % h, 'j', f, *E[h], hz, am_ / hz))
    taxa = max({x[5] for x in D}, key=lambda t: sum(x[6] for x in D if x[5] == t)); D = [x for x in D if x[5] == taxa]; rnd = random.Random(arq)
    ids = [x for x in D if x[0].startswith('id_') and x[6] < 60]; solo = [x for x in D if x[0].startswith('solo_')]; mus = [x for x in D if x not in ids and x not in solo and x[6] > 60]
    for q in (ids, solo): rnd.shuffle(q)
    if len(mus) > 1 and max(x[6] for x in mus) > 1200 and arq not in FALADAS: mus = sorted(mus, key=lambda x: x[1] == 'j')[:1]  # mixagem unica: a restaurada no lugar da curta
    if arq not in FALADAS: a, b = [x for x in mus if x[1] == 'r'], [x for x in mus if x[1] == 'j']; rnd.shuffle(a); rnd.shuffle(b); mus = [x for i in range(max(len(a), len(b))) for x in (a[i * 2:i * 2 + 2] + b[i:i + 1])]  # duas devolvidas para cada uma do jogo
    fila = []; ia = iter(anuncios[RADIOS.index((nome, arq)) * 4:] + anuncios)
    for i, x in enumerate(mus):
        if ids: fila.append(ids[i % len(ids)])
        fila.append(x)
        if solo: fila.append(solo[i % len(solo)])
        if i % 3 == 2 and taxa == 32000 and (solo or arq in FALADAS): h = next(ia); fila.append(('anuncio', 'a', fa, *AN[h], 32000, 0))
    alvo = 10**9 if arq in FALADAS else int(teto * (2 if sum(x[6] for x in mus if x[1] == 'r') > 900 else 1) / 4096); n = 0; conta = {}
    for x in fila:
        if n >= alvo: break
        P = pedacos(*x[2:5])
        if not P: print('  sem tabela de estados:', arq, x[0]); continue
        P = P[:alvo - n] if len(mus) == 1 else P  # mixagem unica: corta no tamanho pedido; as outras terminam a faixa
        saiu.write(b''.join(P)); n += len(P); c = 'locutor' if x[0].startswith('solo') else 'vinheta' if x[0].startswith('id_') else 'anuncio' if x[1] == 'a' else 'restaurada' if x[1] == 'r' else 'faixa'; conta[c] = conta.get(c, 0) + 1
    cab += struct.pack('<22sH2I', nome.encode(), taxa // 10, ini, n); ini += n
    print(f'{nome}: {n * 4096 / taxa / 60:.0f} min, {n * 4 // 1024} MB, {taxa} Hz, {conta}', flush=True)
saiu.seek(0); saiu.write(cab.ljust(2048, b'\0')); saiu.close(); print(f'RADIO.DAT {(ini * 4096 + 2048) // 2**20} MB, {len(RADIOS)} estacoes')

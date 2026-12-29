"""Efeitos e falas da copia do jogador -> SOM.DAT, no ADPCM do SPU2. Uso: sounds.py <pasta do GTA IV> <saida> [pasta para previas .wav]
Origem: bancos ivaud (IMA ADPCM mono) dentro dos .rpf de pc/audio/sfx. SOM.DAT: u32 sons; por som {char nome[16]; u32 offset, tamanho}; blocos APCM do audsrv."""
import os, struct, sys, wave, numpy as np
sys.path += [os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'tools', 'redux', 'read'), os.path.dirname(os.path.abspath(__file__))]
import rage
g, saida = sys.argv[1], sys.argv[2]; previa = sys.argv[3] if len(sys.argv) > 3 else None
k = rage.chave(os.path.join(g, 'GTAIV.exe'))
def rpf(n):
    f = open(os.path.join(g, 'pc', 'audio', 'sfx', n), 'rb'); h = f.read(20); ts, ne = struct.unpack('<2I', h[4:12])
    f.seek(0x800); t = rage.aes(k, f.read(ts)); E = [struct.unpack_from('<4I', t, i * 16) for i in range(ne)]
    return f, {hh: (off, sz) for hh, sz, off, fl in E if not (off & 0x80000000 or fl & 0x80000000)}
PASSO = [7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767]
def ima(b, n):
    out = np.zeros(n, 'i2'); p = i = 0; A = (-1, -1, -1, -1, 2, 4, 6, 8)
    for j in range(min(n, len(b) * 2)):
        c = b[j >> 1] >> (j & 1) * 4 & 15; s = PASSO[i]; d = s >> 3
        if c & 1: d += s >> 2
        if c & 2: d += s >> 1
        if c & 4: d += s
        p = max(-32768, min(32767, p - d if c & 8 else p + d)); i = max(0, min(88, i + A[c & 7])); out[j] = p
    return out
def ondas(d):
    tb, hs, nw, dof = struct.unpack_from('<Q I 4x I 4x I', d); out = []
    for j in range(nw):
        o, wh, ws = struct.unpack_from('<QII', d, tb + 16 * j); p = tb + 16 * nw + o
        off, _, nby, ns, loop, sr = struct.unpack_from('<QIIIiH', d, p)
        if 0 < ns < 4_000_000 and 4000 <= sr <= 48000 and dof + off + nby <= len(d): out.append(dict(off=dof + off, n=ns, pcm=nby >= 2 * ns - 2, loop=loop, sr=sr))
    return out
def banco(f, E, nome, pasta='resident'):
    off, sz = E[rage.jenkins(nome)]; f.seek(off); return f.read(sz)
def pcm(d, w, teto=6.0):
    n = min(w['n'], int(teto * w['sr']))
    return np.frombuffer(d, '<i2', n, w['off']).copy() if w['pcm'] else ima(d[w['off']:w['off'] + n // 2 + 1], n)
def estalo(x, w):
    a = np.abs(x.astype('f8')); k = max(1, w['sr'] // 20)
    return -rms(x[:2 * k]) / (rms(x[-len(x) // 3:]) + 300) if a.argmax() < 3 * k else 0.
FILTROS = ((0, 0), (60, 0), (115, -52), (98, -55), (122, -60))
def spu(x, laco):
    x = np.concatenate([x.astype('f8'), np.zeros(-len(x) % 28)]); out = bytearray(); h1 = h2 = 0.; nb = len(x) // 28
    for b in range(nb):
        s = x[b * 28:b * 28 + 28]; melhor = None
        for fi, (k1, k2) in enumerate(FILTROS):
            a = np.concatenate([[h2, h1], s]); r = s - (a[1:-1] * k1 + a[:-2] * k2) / 64; m = np.abs(r).max()
            sh = 12
            while sh > 0 and m > 7 * (1 << (12 - sh)): sh -= 1
            e1, e2 = h1, h2; q = []; err = 0.; esc = 1 << (12 - sh)
            for v in s:
                pr = (e1 * k1 + e2 * k2) / 64; c = int(max(-8, min(7, round((v - pr) / esc)))); y = max(-32768, min(32767, pr + c * esc)); err += (y - v) ** 2; q.append(c & 15); e2, e1 = e1, y
            if melhor is None or err < melhor[0]: melhor = (err, fi, sh, q, e1, e2)
        _, fi, sh, q, h1, h2 = melhor
        fl = (6 if b == 0 else 3 if b == nb - 1 else 2) if laco else (1 if b == nb - 1 else 0)
        out += bytes([fi << 4 | sh, fl] + [q[i] | q[i + 1] << 4 for i in range(0, 28, 2)])
    return bytes(out)
def prepara(x, sr, alvo, laco):
    x = x.astype('f8')
    if sr > alvo:
        fc = .46 * alvo / sr; t = np.arange(-48, 49); h = 2 * fc * np.sinc(2 * fc * t) * np.kaiser(97, 7); x = np.convolve(x, h / h.sum(), 'same')
        x = np.interp(np.arange(0, len(x), sr / alvo), np.arange(len(x)), x); sr = alvo
    pico = np.abs(x).max() or 1; x *= 26000 / pico
    if not laco:
        f = min(len(x), sr // 40); x[len(x) - f:] *= np.linspace(1, 0, f)
    return np.clip(np.round(x), -32768, 32767).astype('i2'), sr
def rms(x): return float(np.sqrt((x.astype('f8') ** 2).mean())) if len(x) else 0.
# ---- efeitos: cada um pelo nome que o proprio jogo usa (sounds.dat15)
import sound_names as nomesom
CHAVE = k; f, E = rpf('resident.rpf'); escolhidos = []; BD, BH, BW = {}, {}, {}
def ids(d): tb, _, nw, _ = struct.unpack_from('<Q I 4x I 4x I', d); return [struct.unpack_from('<QII', d, tb + 16 * j)[1] for j in range(nw)]
def ondas_(d):
    """Como ondas(), mas com None no lugar das que nao servem: mantem a ordem dos nomes."""
    tb, hs, nw, dof = struct.unpack_from('<Q I 4x I 4x I', d); out = []
    for j in range(nw):
        o = struct.unpack_from('<Q', d, tb + 16 * j)[0]; p = tb + 16 * nw + o; off, _, nby, ns, loop, sr = struct.unpack_from('<QIIIiH', d, p)
        out.append(dict(off=dof + off, n=ns, pcm=nby >= 2 * ns - 2, loop=loop, sr=sr) if 0 < ns < 4_000_000 and 4000 <= sr <= 48000 and dof + off + nby <= len(d) else None)
    return out
for b in ('amb_resident', 'doors', 'extras', 'feet_resident', 'frontend_game', 'frontend_menu', 'horns', 'speech_related', 'water', 'collisions', 'melee', 'rain', 'weapons', 'explosions', 'wheel_loops'): BD[b] = banco(f, E, b); BH[b] = ids(BD[b]); BW[b] = ondas_(BD[b])
IDX = nomesom.Indice(g, BH)
def pega(nome, k=0, taxa=32000, teto=4.0):
    """k-esima onda tocada pelo efeito, ja na taxa pedida."""
    L = [(b, h) for b, h in IDX.ondas(nome) if BW[b][BH[b].index(h)]] if nome in IDX.nome else []
    if not L: print('  efeito sem onda:', nome); return np.zeros(0)
    b, h = L[min(k, len(L) - 1)]; w = BW[b][BH[b].index(h)]; x = pcm(BD[b], w, teto).astype('f8'); sr = w['sr']
    if sr > taxa * 1.02: x, _ = prepara(x, sr, taxa, False); x = x.astype('f8')
    elif sr < taxa: x = np.interp(np.arange(0, len(x), sr / taxa), np.arange(len(x)), x)
    return x / (np.abs(x).max() + 1e-9)
def soma(*partes):
    """(onda, segundo em que entra, volume)"""
    n = max([int(t * 32000) + len(x) for x, t, v in partes] + [64]); y = np.zeros(n)
    for x, t, v in partes: a = int(t * 32000); y[a:a + len(x)] += x * v
    return y
def poe(nome, x, taxa=32000, laco=False, volume=1.0):
    if not len(x): return
    if taxa != 32000: x = prepara(x * 20000, 32000, taxa, laco)[0].astype('f8')
    y, sr = prepara(x * 20000, taxa, taxa, laco); escolhidos.append((nome, (y * volume).astype('i2'), sr, laco))
for nome, tiro, cauda in (('pistola', 'BARETTA', 'BARETTA_TAIL'), ('uzi', 'UZI', 'UZI_TAIL'), ('ak47', 'AK47', 'AK47_TAIL'), ('escopeta', 'SHOTGUN', 'SHOTGUN_TAIL')):
    base = pega(tiro + '_SHOT_1') if tiro + '_SHOT_1' in IDX.nome and IDX.ondas(tiro + '_SHOT_1') else pega('SHOTGUN_FIRE', 1); t_ = pega(cauda) if cauda in IDX.nome and IDX.ondas(cauda) else pega('SHOTGUN_FIRE', 4); poe(nome, soma((base, 0, 1), (t_, .02, .45)), 22050)
for nome, tiro, cauda in (('deagle', 'EAGLE_SHOT_1', 'EAGLE_TAIL'), ('escopeta2', 'GENERAL_GUNS_PUMPACTION_SHOT_L', 'GENERAL_GUNS_PUMPACTION_TAIL_L'), ('mp5', 'MP5_SHOT_1', 'MP5_TAIL'), ('m4', 'M4_SHOT1', 'M4_TAIL'), ('sniper', 'GENERAL_GUNS_SNIPERRIFLE_SHOT1_L', 'GENERAL_GUNS_SNIPERRIFLE_TAIL_L')): poe(nome, soma((pega(tiro), 0, 1), (pega(cauda, teto=1.1), .02, .45)), 22050)  # r88: every weapon with its own shot
for k in range(2): poe(f'faca{k}', pega(f'GENERAL_MELEE_KNIFE_STAB_{k + 1}'), 22050)
poe('pneufura', soma((pega('FLAT_TYRE_BLOWOUT', teto=.6), 0, 1), (pega('FLAT_TYRE_AIR_HISS', teto=.7), .05, .5)), 22050)
poe('molotov', soma((pega('BOTTLE_BREAK_FULL', teto=.6), 0, 1), (pega('GENERAL_EXPLOSIONS_MOLOTOV_WOOF_NEAR1_1'), .05, .9)), 22050)
poe('seco', pega('BARETTA_DRY'))
for n_ in ('RADIO_RETUNE_MONO_ONE_SHOT', 'RADIO_RETUNE_MONO', 'RADIO_RETUNE_POSITIONED', 'GENERAL_FRONTEND_GAME_RADIO_STATIC_LOOP'):  # r87: chiado do jogo ao trocar de estacao
    x_ = pega(n_, teto=.7)
    if len(x_): print('sintonia:', n_, len(x_)); poe('sintonia', x_ * np.minimum(1, (len(x_) - np.arange(len(x_))) / 3200), 16000); break
poe('rec1', soma((pega('UZI_RELOAD_REMOVE_CLIP'), 0, .8), (pega('UZI_RELOAD_INSERT_CLIP_A'), .62, 1), (pega('UZI_RELOAD_COCK'), 1.0, .9)), 22050)
poe('rec2', soma((pega('UZI_RELOAD_REMOVE_CLIP', 1), 0, .8), (pega('UZI_RELOAD_INSERT_CLIP_A', 1), .7, 1), (pega('UZI_RELOAD_COCK'), 1.15, .9)), 22050)
poe('rec3', soma((pega('SHOTGUN_RELOAD_INSERT_SHELL'), 0, .9), (pega('SHOTGUN_RELOAD_INSERT_SHELL', 1), .55, .9), (pega('SHOTGUN_RELOAD_INSERT_SHELL', 2), 1.1, .9), (pega('SHOTGUN_RELOAD_COCK_A'), 1.75, 1), (pega('SHOTGUN_RELOAD_COCK_B'), 1.95, 1)), 22050)
poe('rec4', soma((pega('AK47_REMOVE_MAG'), 0, .9), (pega('AK47_INSERT_MAG_A'), .75, 1), (pega('AK47_COCK_PULL'), 1.25, .9), (pega('AK47_COCK_RELEASE'), 1.55, .9)), 22050)
for nome, ef in (('menu_mexe', 'FRONTEND_MENU_HIGHLIGHT'), ('menu_ok', 'FRONTEND_MENU_SELECT'), ('menu_volta', 'FRONTEND_MENU_BACK'), ('menu_erro', 'FRONTEND_MENU_ERROR'), ('dinheiro', 'FRONTEND_GAME_PICKUP_MONEY')): poe(nome, pega(ef), 22050)
# bipes do celular: o PHONE_PRESS_KEY do jogo e um seno de 982 Hz em laco (17 ms); aqui ganha a duracao e o envelope do toque de tecla
sr_ = 22050  # o laco de 17 ms do jogo nao fecha um numero inteiro de ciclos: o mesmo seno de 982 Hz feito aqui, sem estalo na emenda
for nome, dur in (('fone_mexe', .06), ('fone_ok', .13)):
    n_ = int(dur * sr_); e_ = np.minimum(1, np.minimum(np.arange(n_), n_ - np.arange(n_)) / (.006 * sr_)); x_ = np.sin(2 * np.pi * 982 * np.arange(n_) / sr_) * e_ * .55
    escolhidos.append((nome, *prepara(x_ * 32767, sr_, 22050, False), False))
poe('fone_toca', pega('MOBILE_PHONE_RING_00', teto=2.9), 11025)  # r88: the first ringtone of the phone of the game, for the calls of the story
poe('explosao', soma((pega('BOMB_DA_BASS_2_EXPLOSION_MT_MAIN'), 0, 1), (pega('BOMB_DA_BASS_2_EXPLOSION_MT_LOW'), .01, .8), (pega('BOMB_DA_BASS_2_EXPLOSION_MT_TAIL', teto=2.2), .15, .5)), 22050)
poe('foguete', pega('CHOPPER_CHASE_ROCKET_MULTITRACK_LOOP', teto=.9), 22050); poe('quica', pega('COLLISIONS_COLLISIONS_GRENADE'), 22050)
poe('agua', pega('MAIN_PED_SPLASH'), 22050)
for k in range(2): poe(f'porta{k}', pega('AMBIENT_CAR_DOOR_SLAM_INDUSTRIAL', k + 1), 22050); poe(f'poste{k}', soma((pega(f'COLLISIONS_COLLISIONS_LAMPOST_COLLISION_{k * 2 + 1}'), 0, 1), (pega('COLLISIONS_COLLISIONS_LAMPOST_RESO_1'), .05, .5)), 22050)
for k, n_ in enumerate(('BIN_1_COLLISION', 'WIRE_TRASHCAN_2')): poe(f'lixeira{k}', pega('COLLISIONS_COLLISIONS_' + n_), 22050)
poe('caixa', pega('COLLISIONS_COLLISIONS_MAILBOX_COLLISION_1'), 22050)
for k in range(3): poe(f'batida{k}', pega(f'COLLISIONS_COLLISIONS_MAIN_METAL_VEHICLE_COLLISION_{k * 2 + 1}'), 22050)
for k in range(3): poe(f'soco{k}', soma((pega('ANIM_MELEE_PUNCH_TO_FACE', k), 0, 1), (pega('ANIM_MELEE_PUNCH_TO_FACE', 3 + k), .01, .9)))
poe('chute', pega('ANIM_MELEE_KICK_TO_FACE'))
# r86: taco, vidro de carro, tela de TV e porta-malas (os efeitos do jogo)
for k, n_ in enumerate(('TO_FACE', 'UPPERCUT', 'TO_TORSO')): poe(f'taco{k}', pega('ANIM_MELEE_BASEBALLBAT_' + n_), 22050)
for k in range(2): poe(f'vento{k}', pega(f'GENERAL_MELEE_COMBAT_SWIPE_{k + 1}', teto=.6), 16000)
for k, n_ in enumerate(('VEH_WINDSCREEN_SIDE_WEAK_SMASH', 'VEH_WINDSCREEN_SIDE_MED_SMASH')): poe(f'vidro{k}', pega(n_, teto=1.0), 22050)
poe('parabrisa', pega('VEH_WINDSCREEN_FRONT_SMASH', teto=1.2), 22050)
for k in range(2): poe(f'tela{k}', pega(f'COLLISIONS_COLLISIONS_TV_SMASH_NEW_{k + 1}', teto=1.0), 22050)
poe('mala_abre', pega('VEHICLES_EXTRAS_NEW_SALOON_TRUNK_OPEN', teto=.8), 16000); poe('mala_fec', pega('VEHICLES_EXTRAS_NEW_SALOON_TRUNK_CLOSE', teto=.8), 16000)
passos = sorted(k for k in IDX.nome if 'FEET' not in k and ('CONCRETE' in k or 'PAVEMENT' in k) and ('WALK' in k or 'RUN' in k or 'FOOT' in k or 'STEP' in k or 'HEEL' in k) and IDX.ondas(k)); print('passos possiveis:', passos[:12])
L_ = [w for w in (BW['feet_resident']) if w and .07 < w['n'] / w['sr'] < .2 and w['loop'] < 0]; L_.sort(key=lambda w: -rms(pcm(BD['feet_resident'], w)))
for k in range(4):
    poe(f'passo{k}', pega('LEATHER_BOOTS_CONCRETE_RUN', k), 22050, volume=.8)
trovao = max((w for w in BW['rain'] if w and 2.5 < w['n'] / w['sr'] < 6), key=lambda w: w['n']); escolhidos.append(('trovao', *prepara(pcm(BD['rain'], trovao), trovao['sr'], 22050, False), False))  # ate a r72 este trovao de 3 s tocava em laco no lugar da chuva
def emenda(L, f=2800):
    """Lacos de chuva emendados um no outro (e o fim no comeco) sem estalo."""
    a = np.sqrt(np.linspace(0, 1, f)); y = L[0].astype('f8')
    for x in L[1:]: x = x.astype('f8'); y[-f:] = y[-f:] * a[::-1] + x[:f] * a; y = np.concatenate([y, x[f:]])
    y[:f] = y[:f] * a + y[-f:] * a[::-1]; return y[:-f]
firmes = [w for w in BW['rain'] if w and w['loop'] == 0 and w['sr'] == 28000 and 1.1 < w['n'] / w['sr'] < 1.3 and .23 < (np.diff(np.sign(pcm(BD['rain'], w))) != 0).mean() < .3][:3]
escolhidos.append(('chuva', *prepara(emenda([pcm(BD['rain'], w) for w in firmes]), 28000, 22050, True), True))
sir = next((w for h, w in zip(BH['horns'], BW['horns']) if h == rage.jenkins('siren_1')), None)
if sir: escolhidos.append(('sirene', *prepara(pcm(BD['horns'], sir, 5.0), sir['sr'], 16000, True), True))
k = CHAVE; fa, EA = rpf('ambient_streams.rpf')
off, sz = sorted(EA.values(), key=lambda x: -x[1])[0]; fa.seek(off); d = fa.read(sz); w = struct.unpack_from('<16I', d)
o = w[11] + 2048 + 30 * 2048
escolhidos.append(('cidade', *prepara(ima(d[o:o + 60 * 2048], 60 * 4096), 32000, 16000, True), True))
poe('partida', soma((pega('IGNITION_SWITCH_1', 0), 0, .9), (pega('IGNITION_SWITCH_1', 1), .3, 1)), 22050)
for k in range(3): poe(f'passom{k}', pega('LEATHER_BOOTS_WOOD_RUN', k), 22050, volume=.8)
# motor, pneu e buzina: lacos em PCM de 16 kHz, com o tom mudado pelo jogo -> MOTOR.DAT
BD['engine_resident'] = banco(f, E, 'engine_resident'); BH['engine_resident'] = ids(BD['engine_resident']); BW['engine_resident'] = ondas_(BD['engine_resident'])
def laco16(b, h, corta=None):
    w = BW[b][BH[b].index(h)]; x = pcm(BD[b], w).astype('f8'); x = x[max(w['loop'], 0):] if corta is None else x[int(corta[0] * w['sr']):int(corta[1] * w['sr'])]; x = x - x.mean(); n = len(x) // 12; r = np.linspace(0, 1, n); y = x[:len(x) - n].copy(); y[:n] = y[:n] * r + x[len(x) - n:] * (1 - r)  # emenda sem estalo
    y = np.interp(np.arange(0, len(y), w['sr'] / 16000), np.arange(len(y)), y); return np.round(y / np.sqrt((y ** 2).mean()) * 5200).clip(-30000, 30000).astype('<i2')
freada = next(h for b, h in IDX.ondas('AMBIENT_SKID')); bz = next(h for b, h in IDX.ondas('ADMIRAL_HORN')); L4 = [laco16('engine_resident', 98694343), laco16('engine_resident', 241563471), laco16('wheel_loops', freada), laco16('horns', bz)]
cab_ = struct.pack('<I', 4); ini_ = 4 + 8 * 4; ini_ += -ini_ % 16; corpo_ = b''
for x in L4: cab_ += struct.pack('<2I', ini_ + len(corpo_), len(x)); corpo_ += x.tobytes(); corpo_ += b'\0' * (-len(corpo_) % 16)
open(os.path.join(saida, 'MOTOR.DAT'), 'wb').write(cab_ + b'\0' * (ini_ - len(cab_)) + corpo_); print('MOTOR.DAT', len(corpo_) // 1024, 'KB', [round(len(x) / 16000, 2) for x in L4])
# ---- falas: FALAS.DAT, lidas do disco na hora. u32 pessoas, situacoes; [pessoa][situacao]{u16 primeira, quantas}; u32 n; n x {u32 posicao, bytes}; blocos APCM
SIT = (('GENERIC_HI', 'BURGER_HI', 'MOBILE_INTRO'), ('GENERIC_BYE', 'BURGER_BYE', 'MOBILE_OUTRO'), ('FOOD_SERVE_MEAL', 'THANKS'), ('BUMP', 'BLOCKED_PED', 'KNOCK_OVER_PED', 'GENERIC_INSULT'), ('FIGHT',), ('GUN_RUN', 'TRAPPED'), ('SHOCKED', 'SURPRISED', 'SHIT'), ('CONV_BIZ_STATE', 'CONV_BIZ_RESP', 'CONV_SMOKE_STATE', 'CONV_SMOKE_RESP', 'TWO_WAY_PHONE_CHAT', 'MOBILE_CHAT', 'DIRECTIONS_ASK', 'GENERIC_DEJECTED', 'MOBILE_UH_HUH'),
    ('DODGE', 'CRASH_CAR', 'CRASH_GENERIC', 'BLOCKED_VEHICLE'), ('BEEN_SHOT', 'SHOT_IN_LEG', 'PAIN_HIGH', 'PAIN_LOW'), ('SPOT_SUSPECT', 'ARREST_PLAYER', 'GET_DOWN', 'DRAW_GUN', 'CHASE_SOLO', 'TAKE_COVER'), ('JACKED_ON_STREET', 'JACKING_GENERIC', 'JACKING_CAR_BACK', 'JACKING_CAR_GANG', 'JACKED_IN_CAR'), ('BOWLING_STRIKE',), ('BOWLING_SPARE',), ('BOWLING_GUTTER',), ('HIGH_FALL',))  # 15: grito de queda (r85), do banco de dor extra do jogo
QUEM_ = (('M_Y_BOHO_01',), ('F_Y_BUSINESS_01',), ('M_Y_BRONX_01',), ('M_Y_PINDUS_01',), ('F_Y_BANK',), ('M_Y_DOWNTOWN_02',), ('F_Y_STREET_12',), ('M_Y_BUSINESS_02',), ('M_Y_FASTFOODBLACK',), ('M_Y_FASTFOODWHITES',), ('M_Y_VENDOR',), ('F_Y_NURSE',), ('M_M_DOCTOR_01',), ('F_Y_WAITRESS',), ('M_Y_COP_WHITE',), ('NIKO_NORMAL_2', 'NIKO_ANGRY_1', 'NIKO_NORMAL_1'), ('CABBY',), ('ROMAN_NORMAL_1',), ('JACOB_1',),
    ('M_M_BUSINESS_02',), ('F_Y_PMANHAT_02',), ('M_M_PMANHAT_01',), ('F_Y_TOURIST_01',), ('M_Y_RUNNER',), ('F_M_BUSINESS_02',), ('M_O_STREET_01',), ('M_Y_CONSTRUCT_01',), ('M_M_FATCOP_01_BLACK',), ('M_Y_COP_TRAFFIC_WHITE',), ('M_Y_LEASTSIDE_01',), ('M_O_EASTEURO_01',), ('F_Y_PEASTEURO_01',), ('M_O_PEASTEURO_02',),
    ('M_M_EE_HEAVY_01',), ('M_M_EE_HEAVY_02',), ('M_Y_EASTEURO_01',), ('F_O_PEASTEURO_01',), ('F_O_PEASTEURO_02',), ('F_M_PEASTEURO_01',),  # 32-37: vozes russas, para os pedestres de Hove Beach
    ('M_Y_SHOPASST',), ('F_Y_SHOP_03',), ('F_Y_SHOP_04',),
    # 42 em diante: uma voz para cada corpo que ainda nao tinha a sua (pedestres 20 a 33) e para os pedestres 34 a 49
    ('M_Y_GENSTREET_11',), ('M_Y_GENSTREET_16',), ('M_Y_GENSTREET_20',), ('M_Y_GENSTREET_34',), ('M_Y_HARLEM_01',), ('M_M_PMANHAT_02',), ('M_M_PLATIN_01',), ('M_M_PITALIAN_01',), ('F_Y_PCOOL_02',), ('F_Y_STREET_05',), ('F_M_PMANHAT_01',), ('F_Y_PLATIN_01',), ('M_Y_DOWNTOWN_01',),
    ('M_Y_STREETBLK_02',), ('F_Y_PHARLEM_01',), ('M_Y_PJERSEY_01',), ('F_M_PJERSEY_01',), ('M_O_HASID_01',), ('M_Y_SKATEBIKE_01',), ('F_Y_GYMGAL_01',), ('M_M_POSTAL_01',), ('M_Y_GARBAGE',), ('F_Y_STREET_09',), ('M_M_GENBUM_01',), ('M_Y_CHINATOWN_03',), ('F_M_CHINATOWN',), ('M_Y_STREETPUNK_04',), ('F_Y_SOCIALITE',), ('M_M_TRUCKER_01',),
    ('M_Y_BARMAN_01',), ('M_M_GUNNUT_01',), ('M_O_HOTEL_FOOT',), ('M_M_SECURITYMAN',))  # 38-40: vendedores das lojas de roupa (Perseus, loja russa, boutique)
k = CHAVE; fs, ES = rpf('speech.rpf'); tab = b''; clipes = []
for pessoa in (() if os.environ.get('SOM_ONLY') else QUEM_):  # SOM_ONLY=1: only the effects (the voices take minutes)
    B_ = []
    for b in pessoa:
        if rage.jenkins(b.lower()) in ES: d_ = banco(fs, ES, b.lower()); B_.append((d_, dict(zip(ids(d_), ondas_(d_)))))
        else: print('  voz nao achada:', b)
    n_ = QUEM_.index(pessoa); b = f"pain_{'female' if pessoa[0].startswith('F_') else 'male'}_{n_ % 8 + 1:02d}"; d_ = banco(fs, ES, b); d2_ = banco(fs, ES, 'pain_male_extras'); DOR_ = [(d_, dict(zip(ids(d_), ondas_(d_))))]; EXTRA_ = [(d2_, dict(zip(ids(d2_), ondas_(d2_))))] if pessoa[0].startswith('NIKO') else []  # gemidos: bancos a parte
    for sit in SIT:
        ini = len(clipes); por = 3 if len(sit) < 4 or 'PAIN_LOW' in sit else 2
        for c in sit:
            q = 0
            for d_, H_ in DOR_ if c.startswith('PAIN') else EXTRA_ if c == 'HIGH_FALL' else B_:
                for k in range(1, 8):
                    w = next((H_[h] for h in (rage.jenkins(f'{c}_{k:02d}'.lower()), rage.jenkins(f'{c}_{k}'.lower())) if h in H_ and H_[h]), None)
                    if not w or q >= (6 if len(sit) == 1 else por) or not .25 < w['n'] / w['sr'] < 3.4: continue
                    y, sr = prepara(pcm(d_, w), w['sr'], 16000, False); b_ = struct.pack('<4s4BII', b'APCM', 1, 1, 0, 0, sr * 4096 // 48000, len(y)) + spu(y, False); clipes.append(b_ + bytes(-len(b_) % 16)); q += 1
        tab += struct.pack('<2H', ini, len(clipes) - ini)
    print(pessoa[0], 'falas ate aqui', len(clipes))
h_ = struct.pack('<2I', len(QUEM_), len(SIT)) + tab + struct.pack('<I', len(clipes)); p_ = len(h_) + 8 * len(clipes); p_ += -p_ % 2048; ind = b''; corpo_ = b''
for b_ in clipes: ind += struct.pack('<2I', p_ + len(corpo_), len(b_)); corpo_ += b_
h_ += ind
if clipes: open(os.path.join(saida, 'FALAS.DAT'), 'wb').write(h_ + bytes(-len(h_) % 2048) + corpo_); print(f'FALAS.DAT {len(clipes)} falas, {(len(h_) + len(corpo_)) // 1024} KB, indice de {len(h_)} bytes')
cab = struct.pack('<I', len(escolhidos)); dados = bytearray(); ini = 4 + 24 * len(escolhidos); ini += -ini % 16
if previa: os.makedirs(previa, exist_ok=True)
for nome, x, sr, laco in escolhidos:
    b = struct.pack('<4s4BII', b'APCM', 1, 1, int(laco), 0, sr * 4096 // 48000, len(x)) + spu(x, laco)
    cab += struct.pack('<16s2I', nome.encode(), ini + len(dados), len(b)); dados += b + b'\0' * (-len(b) % 16)
    print(f'{nome:9} {len(x) / sr:5.2f} s  {sr:5} Hz  {len(b) // 1024:3} KB')
    if previa:
        with wave.open(os.path.join(previa, nome + '.wav'), 'wb') as o: o.setparams((1, 2, sr, 0, 'NONE', '')); o.writeframes(x.tobytes())
open(os.path.join(saida, 'SOM.DAT'), 'wb').write(cab + b'\0' * (ini - len(cab)) + dados); print(f'SOM.DAT {(ini + len(dados)) // 1024} KB')

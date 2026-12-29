"""Animacoes do jogador na copia do jogador -> ANIM.DAT, para o esqueleto do PERS.DAT. Uso: animations.py <pasta do GTA IV> <saida>
WAD (RSC5): animacao {+8 u16 quadros; +12 f32 duracao; +0x14 lista de blocos; +0x20 lista de descritores}; bloco = lista de trilhas;
trilha {u8 tipo (0 posicao, 1 rotacao, 5 e 6 posicao e rotacao do corpo inteiro em relacao ao ponto de apoio), u8, u16 id do osso, ptr canal[4], u32 ncanais};
canal 0x400 {vt, u32, f32 valor}; canal 0x100 {vt, u32, ptr f32[], u16 n}; canal 0x900 / 0xd00 {vt, u32, ptr f32[4] rotacao / posicao constante}; canal 0x600 {vt, u32, ptr dados, u32 bits, u32 n, f32 escala, f32 base}, bits do menos significativo.
ANIM.DAT: u32 clipes, ossos; por clipe {char nome[20]; f32 duracao; u32 quadros; u32 offset}; dados: por quadro, por osso, s16 quat[4] (x32767), depois f32 pos[3] do osso raiz e da pelve."""
import collections, glob, os, struct, sys, numpy as np
sys.path.append(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'tools', 'redux', 'read'))
import rage
g, saida = sys.argv[1], sys.argv[2]; k = rage.chave(os.path.join(g, 'GTAIV.exe'))
ped, malhaArq, arq, sexo = sys.argv[3:7] if len(sys.argv) > 6 else (None, 'PERS.DAT', 'ANIM.DAT', 'm')
MISSION = sexo == 'y'  # r88: the movements a mission asks (tools/mission_adapter/people.py), for a pedestrian or, with the name 'player', for Niko
if ped == 'player': ped = None
pers = open(os.path.join(saida, malhaArq), 'rb').read(); nb = struct.unpack_from('<I', pers)[0]
bind = [struct.unpack_from('<7f', pers, 16 + 104 * i) for i in range(nb)]
d = open(os.path.join(g, 'pc', 'models', 'cdimages', 'playerped.rpf'), 'rb').read()
_, tocsize, count, _, enc = struct.unpack_from('<4s4I', d); toc = d[0x800:0x800 + tocsize]
if enc: toc = rage.aes(k, toc)
for i in range(1, count):
    a, b, c, e = struct.unpack_from('<4I', toc, i * 16)
    if c & 0x80000000: continue
    o = count * 16 + a
    if toc[o:toc.index(b'\0', o)].decode('latin1').lower() == 'player.wft':
        res = (e & 0xc0000000) == 0xc0000000; off = c & 0x7fffff00 if res else c; w = rage.Rsc(d[off:off + (b if res else e & 0xbfffffff)])
nomeO = [pers[16 + 104 * i + 80:16 + 104 * (i + 1)].split(b'\0')[0].decode() for i in range(nb)]
# ossos de torcao nao tem trilha (o jogo os calcula): seguem o osso que acompanham, mantendo o desvio do bind
seguem = [(nomeO.index(a), nomeO.index(b)) for l in 'LR' for a, b in ((f'Char_{l}_ForeTwist', f'Char_{l}_Forearm'), (f'{l}_ArmRoll', f'Char_{l}_UpperArm'))]
def qmul(a, b):
    ax, ay, az, aw = np.moveaxis(a, -1, 0); bx, by, bz, bw = np.moveaxis(b, -1, 0)
    return np.stack([aw*bx + ax*bw + ay*bz - az*by, aw*by - ax*bz + ay*bw + az*bx, aw*bz + ax*by - ay*bx + az*bw, aw*bw - ax*bx - ay*by - az*bz], -1)
EP = os.path.join(g, os.environ.get('EPISODE', ''))  # r87: people and movements of an episode (TBoGT)
if ped: w = rage.Rsc(rage.Img(glob.glob(os.path.join(EP, 'pc', '**', 'componentpeds.img'), recursive=True)[0], k).ler(ped + '.wft'))
sk = w.p(w.p(0xB4) + 0x0C); base = w.p(sk)
osso = {w.u16(base + 0xE0 * i + 0x16): i for i in range(nb)}
im = rage.Img(glob.glob(os.path.join(g, 'pc', '**', 'anim.img'), recursive=True)[0], k)
if os.environ.get('EPISODE'):
    class Both:
        a, b = rage.Img(glob.glob(os.path.join(EP, 'pc', '**', 'anim.img'), recursive=True)[0], k), im
        def ler(s, n): return (s.a if n in s.a.itens else s.b).ler(n)
    im = Both()
armas = [(f'gun@{w}.wad', tuple((c, f'{p}_{c}') for c in ('unholster', 'holster', 'fire', 'reload'))) for p, w in (('p', 'handgun'), ('u', 'uzi'), ('s', 'shotgun'), ('a', 'ak47'), ('r', 'rocket'), ('m', 'mp5k'), ('d', 'deagle'), ('b', 'baretta'), ('n', 'rifle'))] + [('throw_grenade.wad', (('unholster', 'g_unholster'), ('holster', 'g_holster'), ('grenade_throw_overarm', 'g_fire'), ('unholster', 'g_reload')))]
# motos: um jogo de movimentos para cada tipo (esportiva, trilha, estradeira, chopper, scooter)
TM_ = (('spt', 'spt'), ('dirt', 'dirt'), ('freeway', 'free'), ('chopper', 'chop'), ('scooter', 'scoot'))
MOTO_N = [(f'veh@bike_{w}.wad', (*((('sit_drive', f'moto_{n}'),) if n != 'spt' else ()), ('get_in_ds', f'sobe_{n}'), ('get_out_ds', f'desce_{n}'))) for w, n in TM_] + [('veh@bike_spt.wad', (('helmet_on', 'capa_poe'), ('helmet_off', 'capa_tira')))]
MOTO_G = [(f'veh@bike_{w}.wad', (('sit_pass', f'garupa_{n}'),)) for w, n in TM_]  # quem vai na garupa
MOTO_GA = MOTO_G + [('veh@bike_freeway.wad', (('get_in_ps', 'garupa_sobe'), ('get_out_ps', 'garupa_desce')))]
fontes = [('move_player.wad', ('idle', 'walk', 'run', 'sprint'))] + armas + [
          ('jump_std.wad', ('jump_takeoff_l', 'jump_inair_l', 'jump_land_l', 'jump_on_spot')),
          ('dam_ko.wad', (('ko_front', 'cai'), ('ko_back', 'cai_t'), ('ko_left', 'cai_e'), ('ko_right', 'cai_d'), ('ko_collapse', 'desaba'))),
          ('veh@std_jack_unarmed.wad', (('jack_perp_ds', 'roubo'),)), ('veh@std_jack_pistol.wad', (('jack_perp_ds', 'roubo_arma'),)),  # roubo de carro: tira o motorista, desarmado e armado
          ('climb_std.wad', (('ladder_climb', 'escada_sobe'), ('ladder_climb_down', 'escada_desce'), ('ladder_idle', 'escada_parado'), ('fall_fall', 'queda_livre'))),  # escadas de mao
          ('mini_pool.wad', (('med_shot_start', 'sinuca_in'), ('med_shot_idle', 'sinuca_mira'), ('med_shot_fire', 'sinuca_tacada'), ('med_shot_end', 'sinuca_fim'))), ('mini_bowling.wad', (('shot', 'boliche_joga'), ('celeb_a', 'boliche_vibra'), ('curse_a', 'boliche_xinga'))), ('mini_pool.wad', (('chalk_cue', 'sinuca_giz'),)),  # minijogos do bar e do boliche; r87: a reacao dele e o giz no taco
          ('busted.wad', (('idle_2_hands_up', 'rende'), (0x7938b290, 'rende_fica'))), ('move_m@h_cuffed.wad', (('idle', 'algemado'),)),  # prisao: maos ao alto e algemado
          ('cellphone.wad', (('cellphone_talk', 'cel_fala'), ('cellphone_in', 'cel_tira'), ('cellphone_text', 'cel_olha'), ('cell_text_to_ear', 'cel_ouvido'), ('cellphone_out', 'cel_guarda'))),
          ('move_crouch.wad', (('idle', 'ag_parado'), ('walk', 'ag_anda'), ('run', 'ag_corre'))),
          ('climb_std.wad', (('waist_to_stand_unarmed', 'sobe'), ('vault_start', 'cerca'), ('vault_to_stand_unarmed', 'cerca_fim'))),
          ('cover_r_high_centre.wad', (('unarmed_idle', 'cob_alta_d'), ('pistol_idle', 'cob_alta_da'))),
          ('cover_l_high_centre.wad', (('unarmed_idle', 'cob_alta_e'), ('pistol_idle', 'cob_alta_ea'))),
          ('cover_r_low_centre.wad', (('unarmed_idle', 'cob_baixa_d'), ('pistol_idle', 'cob_baixa_da'))),
          ('cover_l_low_centre.wad', (('unarmed_idle', 'cob_baixa_e'), ('pistol_idle', 'cob_baixa_ea'))),
          ('veh@bike_spt.wad', (('sit_drive', 'moto'),)),
          ('veh@std.wad', ('get_in_ds', 'get_out_ds', ('get_in_ps', 'carona_entra'), ('jump_out_ds', 'pula_carro'), ('sit_drive', 'dirige'), ('steer_l', 'dirige_e'), ('steer_r', 'dirige_d'))),
          ('move_rifle.wad', (('idle', 'longa_parado'), ('walk', 'longa_anda'), ('run', 'longa_corre'), ('sprint', 'longa_dispara'))),
          ('move_crouch_rifle.wad', (('idle', 'longa_ag'), ('walk', 'longa_ag_anda'), ('run', 'longa_ag_corre'))),
          ('move_melee.wad', (('idle', 'luta'), ('walk', 'luta_anda'))),
          ('melee_unarmed_base.wad', (('jab', 'golpe0'), ('cross_r', 'golpe1'), ('low_kick_r', 'golpe3'), ('hit_jab', 'apanha0'), ('hit_cross_r', 'apanha1'), ('block', 'defende'))),
          ('melee_player_unarmed.wad', (('hook_l', 'golpe2'),)),
          ('melee_ped_unarmed.wad', (('shove', 'empurra'),)),
          ('swimming.wad', (('idle', 'nado_parado'), ('walk', 'nado_anda'), ('run', 'nado_corre'))),
          ('amb@burger_idle.wad', ((0x4637d218, 'come'),)), ('amb@burger_destroy.wad', ((0x6d1de2cf, 'joga_fora'),)),
          ('amb@savegame.wad', ((0x9e101f32, 'deita'), (0xb47c89ab, 'dormindo'), (0xaa3d6bec, 'levanta_cama'))),  # cama dos apartamentos: deita, dorme (repete) e levanta
          ('amb@kiosk.wad', ((0xde06ba74, 'banca_pega'),)),  # r74: compra de suco na banca de jornal: abre a geladeira, abaixa, pega e paga
          ('amb@int_cafe_idles.wad', ((0xdab64b19, 'digita'),)),  # r87: no computador do TW@
          ('misscabaret.wad', (('sit_idle_a', 'senta_fica'),)),  # cadeiras do Perestroika
          ('playidles_std.wad', ((0xddd5b72f, 'espera0'), (0xf115a03c, 'espera1'), (0x5d6072f, 'espera2'), (0xae7123c5, 'espera3'))),
          ('amb@tripup.wad', (('trip_up', 'tropeca'),)), ('dam_ko.wad', (('ko_back', 'tomba'),)), ('jump_std.wad', (('jump_land_roll', 'queda_rola'),)), ('get_up.wad', (('get_up_fast', 'ergue'),)), ('swimming.wad', (('sprint', 'nado_dispara'),)),
          ('amb@drunk.wad', ((0xd0117c69, 'bebado_fica'), (0x3510412e, 'bebado_cai'), (0x13416f39, 'bebado_ergue'))), ('move_m@bum.wad', (('walk', 'bebado_anda'),)),  # bebado: em pe balancando, desaba, levanta e anda arrastado
          ('move_crouch_rifle.wad', (('crouch_roll_fwd', 'rola_f'), ('crouch_roll_bwd', 'rola_t'), ('crouch_roll_l', 'rola_e'), ('crouch_roll_r', 'rola_d')))] + MOTO_N  # rolamento de combate do jogo (mirando + Quadrado), com a arma nas maos; tropeco, queda alta com rolamento, levantar e bracada rapida
if not ped: fontes += [  # r86: taco de beisebol (os clipes do proprio jogo): segurar, andar, correr, sacar, guardar, a sequencia de golpes, batida que ricocheteia, golpe correndo, em quem esta no chao, defesa e a pausa parado
    ('move_melee_baseball.wad', (('idle', 'bat_idle'), ('walk', 'bat_walk'), ('run', 'bat_run'))), ('melee_holsters.wad', (('unholster', 'bat_unholster'), ('holster', 'bat_holster'))),
    ('melee_baseball_core.wad', (('hook_r', 'bat_hook_r'), ('hook_l', 'bat_hook_l'), ('hook_r_recoil', 'bat_recoil_r'), ('hook_l_recoil', 'bat_recoil_l'), ('p_punch', 'bat_run_swing'), ('ground_attack_a', 'bat_ground'), ('block', 'bat_block'), ('hit_hook_r', 'bat_hit'))),
    ('melee_baseball_extra.wad', (('uppercut_l', 'bat_upper_l'), ('uppercut_r', 'bat_upper_r'))), ('playidles_bat.wad', ((0xcb0e47d7, 'bat_play'),)),
    # r88: the knife
    ('melee_knife_core.wad', (('idle', 'knife_idle'), ('walk', 'knife_walk'), ('run', 'knife_run'), ('med_swipe_start_a', 'knife_med'), ('partial_swipe', 'knife_run_swing'), ('block', 'knife_block'))),
    ('melee_knife_extra.wad', (('short_swipe_start_a', 'knife_start'), ('short_swipe_link_a', 'knife_link'), ('short_swipe_finish_a', 'knife_finish'), ('ground_attack', 'knife_ground')))]
if ped: fontes = [(f'move_{sexo}@generic.wad', ('idle', 'walk', 'run')), ('amb@flee_a.wad', (('run_flee_lookaround_b', 'flee'),)), ('amb@flee.wad', (('stand_into_ball', 'agacha'),)), ('dam_ko.wad', (('ko_front', 'cai'), ('ko_back', 'cai_t'), ('ko_left', 'cai_e'), ('ko_right', 'cai_d'))), ('get_up.wad', (('get_up_normal', 'levanta'),)), ('ev_dives.wad', (('avoid_lf', 'pula_e'), ('avoid_rf', 'pula_d'))),
    ('gestures@male.wad' if sexo == 'm' else 'gestures@female.wad', (('agree', 'conversa1'), ('how' if sexo == 'm' else 'let_me_tell_u', 'conversa2'))),
    ('amb@umbrella_hold.wad', (('walk_hold', 'guarda'),)), ('amb@newspaper_idles.wad', (('walk_read', 'jornal'),)), ('veh@std.wad', (('sit_drive', 'dirige'),)), ('veh@std_jack_unarmed.wad', (('jack_driver_ds', 'arrancado'),))] + ([('melee_ped_unarmed.wad', (('idle', 'luta'), ('jab', 'golpe0'), ('hook_r', 'golpe1'), ('knee', 'golpe2'))),
    ('melee_unarmed_base.wad', (('hit_jab', 'apanha0'), ('hit_cross_r', 'apanha1')))] if sexo == 'm' else []) + [('melee_hits_common.wad', (('shoved_b', 'empurrado_f'), ('shoved_f', 'empurrado_t')))]
if ped and sexo in 'mf' and not os.environ.get('GARUPA'):  # vida na calcada (r73): telefone, discussao, frio, relogio, cigarro, espera e passo apressado
    fontes += [('amb@phone_m_a.wad', ((0xbfd6b6df, 'fone'),)), ('amb@argue.wad', ((0x339e3986, 'discute'),)), ('amb@cold.wad', ((0xe806ad8f, 'frio'),)), ('amb@standing_male.wad', (('look_at_watch', 'relogio'),)), ('amb@smoking_idles.wad', ((0x53c5566f, 'fuma'),)), ('amb@hang_thin_idls.wad', (('idle_c', 'espera'),)), ('amb@hurry_walk.wad', ((0x704cb69f, 'apressado'),))] if sexo == 'm' else \
              [('amb@phone_f.wad', ((0xbfd6b6df, 'fone'),)), ('amb@argue.wad', ((0x339e3986, 'discute'),)), ('amb@cold.wad', ((0xe806ad8f, 'frio'),)), ('amb@standing_female.wad', (('look_at_watch', 'relogio'), (0xbff915fd, 'espera'))), ('amb@smoking_idles_f.wad', ((0x53c5566f, 'fuma'),))]
if ped and os.environ.get('GARUPA'): fontes = [f for f in fontes if f[0] not in ('veh@std.wad', 'veh@std_jack_unarmed.wad')] + MOTO_GA + [('veh@std.wad', (('get_in_ps', 'carona_entra'), ('get_out_ps', 'carona_sai'), ('sit_pass', 'carona')))]  # Roman e Jacob vao na garupa do Niko e no banco do carona
if ped and sexo == 'w': fontes = [('move_m@generic.wad', ('idle',)), ('gestures@male.wad', (('agree', 'conversa1'), ('how', 'conversa2'))),
    ('amb_sit_chair_m.wad', (('sit_down_idle_01', 'sentado'),)), ('amb@cafe_eat_idles.wad', ((0xab6a2f50, 'sentado_come'),)), ('amb@int_cafe_idles.wad', ((0xdab64b19, 'sentado_digita'),)), ('amb@service_idles_b.wad', (('work_a', 'atende'),)),
    ('busted.wad', (('idle_2_hands_up', 'rende'), (0x7938b290, 'rende_fica'))), ('amb@flee.wad', (('stand_into_ball', 'agacha'),)), ('dam_ko.wad', (('ko_front', 'cai'), ('ko_back', 'cai_t')))]  # tiro dentro da loja: maos ao alto, encolhe, cai
if ped and sexo == 'n': fontes = [('move_m@generic.wad', ('idle',))] + [(f'amb@dance_{w_}.wad', (('loop_' + w_[-1], f'danca{i_}'),)) for i_, w_ in enumerate(('maleidl_a', 'femidl_a', 'maleidl_c', 'femidl_b'))]  # boates: homens nos pares, mulheres nos impares
if ped and sexo == 'x': fontes = eval(os.environ['CLIPS'])  # r87: the list comes from nightclubs.py
if MISSION: fontes = eval(os.environ['CLIPS'])
if ped and sexo == 'b': fontes = [('move_m@generic.wad', ('idle',)), ('veh@bike_spt.wad', (('sit_drive', 'moto_spt'),)), ('veh@bike_dirt.wad', (('sit_drive', 'moto_dirt'),)), ('veh@bike_freeway.wad', (('sit_drive', 'moto_free'),)), ('veh@bike_chopper.wad', (('sit_drive', 'moto_chop'),)), ('veh@bike_scooter.wad', (('sit_drive', 'moto_scoot'),))] + MOTO_G  # motoqueiros do transito: sentado pilotando cada tipo de moto
if ped and sexo == 'd': fontes = [('move_m@generic.wad', ('idle',)), ('medic.wad', (('medic_cpr_in', 'cpr_in'), ('medic_cpr_loop', 'cpr'), ('medic_cpr_out', 'cpr_out')))]  # paramedicos: so a massagem cardiaca do jogo; andar e correr vem do PED0A.DAT
if ped and sexo == 'p': fontes = [('move_m@generic.wad', ('idle', 'walk', 'run')), ('dam_ko.wad', (('ko_front', 'cai'), ('ko_back', 'cai_t'), ('ko_left', 'cai_e'), ('ko_right', 'cai_d'))), ('gun@handgun.wad', (('fire', 'mira'),)), ('arrest.wad', (('cop_std_arrest_in', 'prende_in'), ('cop_std_arrest', 'prende'))), ('cop.wad', (('cop_cuff', 'algema'),)), ('veh@std.wad', (('sit_drive', 'dirige'), 'get_out_ds')), ('gun@mp5k.wad', (('fire', 'mira2'), ('reload', 'recarrega2'))),
    ('move_m@swat.wad', (('run_strafe_l', 'lado_e'), ('run_strafe_r', 'lado_d'), ('walk', 'anda_arma'))), ('swat.wad', (('signal_advance', 'sinal_avanca'), ('signal_gofwd', 'sinal_frente'))), ('cop_search_idles.wad', (('idle_answer_radio_a', 'radio'), ('idle_lookaround', 'procura'), ('idle_point', 'aponta'))), ('gun@handgun.wad', (('reload', 'recarrega'), ('unholster', 'saca'))), ('gun@cops.wad', (('swat_rifle_crouch', 'agachado'),))]  # r87: strafe, signals of the NOOSE, radio, search, reload, draw, crouch
# o guarda ao volante e descendo da viatura; mira2: a NOOSE com a MP5 nas duas maos
tipos = collections.Counter()
paiO = [struct.unpack_from('<i', pers, 16 + 104 * i + 76)[0] for i in range(nb)]
def frente(q, p):
    G = []
    for i in range(8):
        x, y, z, w_ = q[i]; M = np.eye(4); M[:3, 3] = p[i] if i < 2 else bind[i][:3]
        M[:3, :3] = [[1-2*(y*y+z*z), 2*(x*y-z*w_), 2*(x*z+y*w_)], [2*(x*y+z*w_), 1-2*(x*x+z*z), 2*(y*z-x*w_)], [2*(x*z-y*w_), 2*(y*z+x*w_), 1-2*(x*x+y*y)]]
        G.append(M if paiO[i] < 0 else G[paiO[i]] @ M)
    d = G[7][:3, 3] - G[2][:3, 3]; return np.arctan2(d[1], d[0])
def canal(o):
    t = r.u32(o + 4); tipos[hex(t)] += 1
    if t == 0x400: return np.frombuffer(r.s, '<f4', 1, o + 8).astype('f8')
    if t == 0x100: return np.frombuffer(r.s, '<f4', r.u16(o + 12), r.p(o + 8)).astype('f8')
    if t in (0x900, 0xd00): return np.frombuffer(r.s, '<f4', 4, r.p(o + 8)).astype('f8')[None]
    if t == 0x600:
        p, bits, q = r.p(o + 8), r.u32(o + 12), r.u32(o + 16); sc, b0 = struct.unpack_from('<2f', r.s, o + 20)
        x = np.unpackbits(np.frombuffer(r.s, 'u1', (bits * q + 7) // 8, p), bitorder='little')[:bits * q].reshape(q, bits)
        return b0 + sc * (x.astype('i8') << np.arange(bits)).sum(1)
    raise ValueError(f'canal {t:#x}: {r.s[o:o + 48].hex(" ", 4)}')
ESC_ = {}
LOCAL = ('sobe', 'cerca', 'cerca_fim', 'moto', 'moto_spt', 'moto_dirt', 'moto_free', 'moto_chop', 'moto_scoot', 'garupa_spt', 'garupa_dirt', 'garupa_free', 'garupa_chop', 'garupa_scoot')  # o jogo ja move o corpo: so o giro
LIVRE = ('banca_pega', 'deita', 'dormindo', 'levanta_cama', 'roubo', 'roubo_arma', 'arrancado', 'cai', 'cai_t', 'cai_e', 'cai_d', 'desaba', 'levanta', 'get_in_ds', 'get_out_ds', 'pula_carro', 'garupa_sobe', 'garupa_desce', 'carona_entra', 'carona_sai', *(a + b for a in ('sobe_', 'desce_') for b in ('spt', 'dirt', 'free', 'chop', 'scoot')))            # quedas: o corpo desloca de verdade
apoio = [None]; padrao = [None]
def ombros(q, p):
    G = []
    for i in range(nb):
        x, y, z, w_ = q[i]; M = np.eye(4); M[:3, 3] = p[i] if i < 2 else bind[i][:3]
        M[:3, :3] = [[1-2*(y*y+z*z), 2*(x*y-z*w_), 2*(x*z+y*w_)], [2*(x*y+z*w_), 1-2*(x*x+z*z), 2*(y*z-x*w_)], [2*(x*z-y*w_), 2*(y*z+x*w_), 1-2*(x*x+y*y)]]
        G.append(M if paiO[i] < 0 else G[paiO[i]] @ M)
    L_, R_ = (G[nomeO.index(f'Char_{l}_UpperArm')][:3, 3] for l in 'LR'); d = R_ - L_; return np.degrees(np.arctan2(d[1], d[0]))
def clipe(nome, novo):
    an = D[nome if isinstance(nome, int) else rage.jenkins(nome)]; blocos = r.lista(an + 0x14); partes = []
    for bl in blocos:
        T = {}; nq = r.u32(bl + 12)
        for t in r.lista(bl):
            tipo, ident = r.s[t], r.u16(t + 2)
            if tipo in (5, 6): ident = min(osso, key=osso.get)
            if tipo not in (0, 1, 5, 6) or ident not in osso: continue
            ch = [canal(r.p(t + 4 + 4 * j)) for j in range(r.u32(t + 20))]
            if ch[0].ndim == 2: T[tipo, osso[ident]] = np.tile(ch[0][:, :4 if tipo in (1, 6) else 3], (nq, 1)); continue
            T[tipo, osso[ident]] = np.column_stack([np.resize(x, nq) if len(x) == 1 else np.pad(x, (0, max(nq - len(x), 0)), 'edge')[:nq] for x in ch])
        partes.append(T)
    T = {key: np.concatenate([p[key] for p in partes]) for key in partes[0]}
    nq = len(next(iter(T.values()))); Q = np.tile(padrao[0] if padrao[0] is not None else np.array([b[3:7] for b in bind]), (nq, 1, 1)); P = np.tile(np.array([bind[0][:3], bind[1][:3]]), (nq, 1, 1)); erro = 0
    for (tipo, i), v in T.items():
        if tipo == 1:
            nm = np.linalg.norm(v, axis=1); erro = max(erro, float(np.abs(nm - 1).max())); Q[:, i] = v / nm[:, None]
        elif tipo == 0 and i < 2: P[:, i] = v[:, :3]
    for i, j in seguem:
        if (1, i) not in T: Q[:, i] = qmul(Q[:, j], qmul(np.array(bind[j][3:7]) * [-1, -1, -1, 1], np.array(bind[i][3:7])))
    if (6, 0) in T:
        g_ = T[6, 0] / np.linalg.norm(T[6, 0], axis=1)[:, None]; Q[:, 0] = qmul(g_, Q[:, 0])
        if novo not in LOCAL:
            x, y, z, w_ = np.moveaxis(g_, -1, 0); p0 = P[:, 0]; t_ = 2 * np.cross(g_[:, :3], p0); P[:, 0] = p0 + w_[:, None] * t_ + np.cross(g_[:, :3], t_)
            mv = T[5, 0][:, :3].copy()
            if novo not in LIVRE and not (MISSION and not novo.startswith(('run_look', 'walk', 'idle', 'run', 'sprint')) or novo.startswith('run_fall')): mv[:, :2] = mv[0, :2]
            if novo.startswith('escada'):  # escada de mao: o jogo sobe o corpo (0,81 m/s); a altura do clipe fica fixa, a mesma nos tres
                if 'z' not in ESC_: ESC_['z'] = float(mv[:, 2].mean())
                mv[:, 2] = ESC_['z']
            if novo == 'jump_on_spot': mv[:, 2] = np.minimum(mv[:, 2], 0)
            P[:, 0] += mv
        if novo == 'idle': apoio[0] = Q[0, :2].copy()
    if novo == 'idle': padrao[0] = Q[0].copy(); padrao[0][0] = [0, 0, 0, 1]
    if (6, 0) in T: pass
    elif apoio[0] is not None: Q[:, :2] = apoio[0]   # clipe so de bracos: feito por cima do parado
    ang = 0 if (6, 0) in T or apoio[0] is not None else frente(Q[0], P[0])
    if abs(ang) > np.pi / 4:  # parte dos clipes vem virada 90 graus em relacao ao andar
        Q[:, 0] = qmul(np.array([0, 0, np.sin(-ang / 2), np.cos(-ang / 2)]), Q[:, 0]); c_, s_ = np.cos(-ang), np.sin(-ang)
        P[:, 0, :2] = np.column_stack([P[:, 0, 0] * c_ - P[:, 0, 1] * s_, P[:, 0, 0] * s_ + P[:, 0, 1] * c_])
    if novo in ('get_in_ds', 'get_out_ds', 'pula_carro') or novo.startswith(('rola_', 'sobe_', 'desce_', 'garupa_', 'capa_', 'moto')):
        for q_ in (0, nq // 4, nq // 2, 3 * nq // 4, nq - 1): print('   ', novo, q_, 'raiz', P[q_, 0].round(2), 'pelve', P[q_, 1].round(2), 'giro', Q[q_, 0].round(2), 'mover', (T[5, 0][q_, :3].round(2) if (5, 0) in T else None), (T[6, 0][q_].round(2) if (6, 0) in T else None))
    dur = struct.unpack_from('<f', r.s, an + 12)[0]
    print(f'{novo:14} {dur:5.3f} s  {nq:3} quadros  {len(blocos)} bloco(s)  {sum(x[0] == 1 for x in T):2} ossos girando  pior |norma-1| = {erro:.5f}  ombros {ombros(Q[0], P[0]):.0f} {ombros(Q[-1], P[-1]):.0f}  raiz {P[0,0].round(2)} -> {P[-1,0].round(2)}')
    girados[0] = sorted(i for t_, i in T if t_ == 1)
    return dur, Q, P
girados = [None]
def sobrepoe(base, cima, ossos_):
    """Clipes de segurar objeto so trazem tronco e bracos: vao por cima da caminhada."""
    (db, Qb, Pb), (dc, Qc, _) = base, cima; n = max(1, round(dc / db)); q = len(Qb)
    Q = np.concatenate([Qb[:-1]] * n + [Qb[-1:]]); P = np.concatenate([Pb[:-1]] * n + [Pb[-1:]])
    ix = np.round(np.linspace(0, len(Qc) - 1, len(Q))).astype(int)
    for i in ossos_:
        if i >= 13: Q[:, i] = Qc[ix, i]
    for i, j in seguem:  # r78: o osso de torcao vai com o braco de cima; preso na caminhada, esticava a manga e o punho de quem segura jornal ou guarda-chuva
        if j in ossos_: Q[:, i] = Qc[ix, i]
    return db * n, Q, P
nomes, C = [], []
for wad, lista in fontes:
    r = rage.Rsc(im.ler(wad)); n = r.u16(0x14); D = dict(zip(struct.unpack_from(f'<{n}I', r.s, r.p(0x10)), r.lista(0x18)))
    for x in lista:
        x, novo = x if isinstance(x, tuple) else (x, x)
        if (x if isinstance(x, int) else rage.jenkins(x)) not in D: print(f'{x}: nao esta em {wad}'); continue
        c_ = clipe(x, novo)
        if novo in ('guarda', 'jornal'): c_ = sobrepoe(C[nomes.index('walk')], c_, girados[0])
        C.append(c_); nomes.append(novo)
print('tipos de canal:', dict(tipos))
if ped and sexo == 'd': nomes, C = nomes[1:], C[1:]  # o parado so serviu de base
for i, (nome, (dur, Q, P)) in enumerate(zip(nomes, C)):
    n_ = len(Q); taxa = (n_ - 1) / max(dur, .01)
    if nome.endswith('_fire') or nome in ('mira', 'mira2', 'moto', 'defende'):
        m_ = (n_ - 1) // 2; l_ = min(m_, round(.6 * taxa)); Q, P = Q[m_ - l_:m_ + l_ + 1], P[m_ - l_:m_ + l_ + 1]; dur = 2 * l_ / taxa; n_ = len(Q)
        if not ped and not MISSION and nome.endswith('_fire') and nome != 'g_fire': Q, P = Q[l_:], P[l_:]; n_ = len(Q); dur = l_ / taxa  # r88: the game only shows it from the shot on
    if nome == 'dirige' and ped and sexo in 'mf': Q, P = Q[:2], P[:2]; dur = .5; n_ = 2; taxa = 2  # o motorista e assado no primeiro quadro
    if nome == 'carona': m_ = min(n_, max(2, round(1.0 * taxa))); Q, P = Q[:m_], P[:m_]; dur = (m_ - 1) / taxa; n_ = m_
    if nome.startswith('garupa_') and nome not in ('garupa_sobe', 'garupa_desce') or nome.startswith('moto_') and not ped: m_ = min(n_, max(2, round(1.0 * taxa))); Q, P = Q[:m_], P[:m_]; dur = (m_ - 1) / taxa; n_ = m_  # sentado quase parado: um segundo basta
    alvo_ = 15 if nome in ('bat_idle', 'bat_walk', 'bat_unholster', 'bat_holster', 'bat_block', 'bat_hit', 'bat_recoil_r', 'bat_recoil_l', 'knife_idle', 'knife_walk', 'knife_run', 'knife_block', 'knife_ground') or not ped and not MISSION and nome.endswith(('_holster', '_unholster')) and nome != 'g_unholster' else 10 if nome == 'bat_play' else 5 if nome == 'carona' else 15 if nome.startswith('carona_') else 5 if nome.startswith('garupa_') and nome not in ('garupa_sobe', 'garupa_desce') or nome.startswith('moto_') and not ped else 15 if nome.startswith(('sobe_', 'desce_', 'garupa_', 'capa_')) else 30 if dur <= 1.45 or nome.startswith('rola_') else 15 if dur <= 3.2 else 5 if nome == 'fuma' else 7 if ped and sexo in 'mf' else 10
    if ped and sexo == 'x' and nome not in ('idle', 'walk', 'walk_f'):  # clubs: loops of at most 8 s; the end melts into the frames before the start, so it never jumps
        alvo_ = 12 if nome[0] == 'd' else 15 if nome in ('cai', 'cai_t', 'agacha') else 7; b_ = round(.7 * taxa); m_ = round(8 * taxa)
        if n_ > m_ + b_ + 2 and nome[0] in 'cdi':
            Q0, P0 = Q, P; Q, P = Q0[b_:b_ + m_].copy(), P0[b_:b_ + m_].copy()
            for j_ in range(b_):
                u_ = (j_ + 1) / b_; a_, c_ = Q[m_ - b_ + j_], Q0[j_]; c_ = np.where((a_ * c_).sum(1)[:, None] < 0, -c_, c_); x_ = a_ * (1 - u_) + c_ * u_; Q[m_ - b_ + j_] = x_ / np.linalg.norm(x_, axis=1)[:, None]; P[m_ - b_ + j_] = P[m_ - b_ + j_] * (1 - u_) + P0[j_] * u_
            n_ = m_; dur = (n_ - 1) / taxa
    if MISSION: alvo_ = 5 if nome == 'carona' or nome.startswith('sit') else 15 if dur < 6 else 10
    k_ = max(1, round(taxa / alvo_))
    if k_ > 1: ix_ = np.round(np.linspace(0, n_ - 1, (n_ - 1) // k_ + 1)).astype(int); Q, P = Q[ix_], P[ix_]
    if ped and sexo == 'p' and arq == 'COPA.DAT':  # r87: only what the game shows: aiming and driving are one still picture each, the rest at 15 a second where nobody notices
        if nome in ('mira', 'mira2', 'dirige'): m_ = 0 if nome == 'dirige' else len(Q) // 2; Q, P = Q[[m_, m_]], P[[m_, m_]]; dur = .5
        if nome in ('algema', 'procura'): m_ = min(len(Q), int(3.6 * (len(Q) - 1) / dur) + 1); dur *= (m_ - 1) / (len(Q) - 1); Q, P = Q[:m_], P[:m_]
        if nome in ('algema', 'procura', 'radio', 'recarrega', 'recarrega2', 'sinal_avanca', 'sinal_frente', 'aponta', 'saca'): ix_ = np.round(np.linspace(0, len(Q) - 1, (len(Q) - 1) // 2 + 1)).astype(int); Q, P = Q[ix_], P[ix_]
    C[i] = (dur, Q, P)
if os.environ.get('SO_CLIPES'): f_ = os.environ['SO_CLIPES'].split(','); j_ = [i for i, n in enumerate(nomes) if n in f_ or n.startswith(('garupa', 'carona'))]; C = [C[i] for i in j_]; nomes = [nomes[i] for i in j_]  # r73: amiga que so anda junto
cab = struct.pack('<2I', len(C), nb); dados = b''; ini = 8 + 32 * len(C); feito = {}  # r88: movements that are equal in the game (holsters) share one copy
for nome, (dur, Q, P) in zip(nomes, C):
    d_ = b''.join(np.round(q * 32767).astype('<i2').tobytes() + p.astype('<f4').tobytes() for q, p in zip(Q, P)); novo_ = arq != 'ANIM.DAT' or d_ not in feito
    if novo_: feito[d_] = len(dados)
    cab += struct.pack('<20sf2I', nome.encode(), dur, len(Q), ini + feito[d_])
    if novo_: dados += d_
open(os.path.join(saida, arq), 'wb').write(cab + dados); print(f'{arq} {(len(cab) + len(dados)) // 1024} KB')

"""Interiores da copia do jogador -> INT.DAT. Uso: interiors.py <pasta do GTA IV> <saida>
INT.DAT: u32 interiores; por interior {f32 caixa[6], u32 pedacos, 3 u32} e os pedacos, cada um uma malha no formato do CARROS.DAT (posicoes locais, Z para cima)."""
import os, re, sys
aqui = os.path.dirname(os.path.abspath(__file__)); base = open(os.path.join(aqui, 'cars.py'), encoding='utf-8').read()
exec(base[:base.index('def cilindro(')])
K = rage.chave(os.path.join(g, 'GTAIV.exe'))
idx = {}; todos = []
for x_ in glob.glob(os.path.join(g, 'pc', 'data', '**', '*.img'), recursive=True):
    try: im_ = rage.Img(x_, K)
    except Exception: continue
    todos.append((os.path.basename(x_).lower(), im_))
    for n_ in im_.itens:
        if n_.endswith(('.wdr', '.wft')): idx.setdefault(n_, im_)
epis = []  # bares dos episodios (The Lost and Damned, The Ballad of Gay Tony) da mesma copia do jogador: entram so como complemento, o jogo base tem preferencia
for x_ in glob.glob(os.path.join(g, 'T*', 'pc', '**', '*.img'), recursive=True):
    if not re.search(r'interiors|props|playerped|manhat03|nj_03|gtxd', x_, re.I): continue
    try: im_ = rage.Img(x_, K)
    except Exception: continue
    epis.append((os.path.basename(x_).lower(), im_))
    for n_ in im_.itens:
        if n_.endswith(('.wdr', '.wft')): idx.setdefault(n_, im_)
idx['subway_hi.wft'] = rage.Img(glob.glob(os.path.join(g, 'pc', '**', 'vehicles.img'), recursive=True)[0], K)  # o vagao do metro e um veiculo
TEX = {}
BASE = ('indust_1.img', 'props_ab.img', 'level_6.img', 'props_ld.img', 'minigame.img')
for nome_, i_ in sorted(todos, key=lambda t: t[0] in BASE):
    if nome_ not in BASE: continue
    for x in i_.itens:
        if x.endswith('.wtd'):
            try: TEX.update(rage.texturas(rage.Rsc(i_.ler(x))))
            except Exception: pass
blocos = []
for f_ in ('indust_1.ide', 'level_6.ide', 'brownstones.ide', 'homes_2.ide', *(('blocks.ide', 'blocks_2.ide', 'brook_s.ide', 'level_4.ide', 'level_5.ide') if len(sys.argv) > 3 and sys.argv[3].startswith('mission') else ()), 'retail_1.ide', 'bars_2.ide', 'public_2.ide', 'level_3.ide', 'level_1.ide', 'retail_2.ide', 'retail_3.ide', 'retail_4.ide', 'bars_3.ide', 'level_2.ide', 'bars_1.ide', 'TLAD/int_1.ide', 'TBoGT/e2_int_10.ide', 'TBoGT/e2_int_7.ide', 'TBoGT/e2_int_1.ide', *(('public_3.ide', 'blocks_3.ide') if len(sys.argv) > 3 and (sys.argv[3] in ('newmansionmilo01', 'corpofficemilo01') or sys.argv[3].startswith('cena')) else ())):  # as duas ultimas: salas so de cena
    ide = open(glob.glob(os.path.join(g, *(f_.split('/')[:-1]), 'pc', 'data', 'maps', '**', f_.split('/')[-1]), recursive=True)[0], encoding='latin1').read()
    for b in re.split(r'(?im)^\s*mloend.*$', ide):
        m_ = re.search(r'(?im)^([a-z_0-9]+), \d+,[^\n]*\n\t', b)
        if m_: blocos.append((m_.group(1).lower(), [[y.strip() for y in x.split(',')] for x in b[m_.start():].split('mloroomstart')[0].splitlines() if x.startswith('\t') and x.count(',') >= 9]))
def gira(q, s_=1):
    """s_ = 1 para os objetos da sala (IDE); -1 para a sala no mapa (WPL guarda o giro ao contrario)."""
    x, y, z, w = s_ * q[0], s_ * q[1], s_ * q[2], q[3]
    return np.array([[1-2*(y*y+z*z), 2*(x*y-z*w), 2*(x*z+y*w)], [2*(x*y+z*w), 1-2*(x*x+z*z), 2*(y*z-x*w)], [2*(x*z-y*w), 2*(y*z+x*w), 1-2*(x*x+y*y)]])
# peca grande (alvo negativo): so junta faces do mesmo plano, sem mexer na forma; peca pequena: reduz ate o alvo
a_ = "    if len(me.polygons) > alvo:\n"; assert REDUTOR.count(a_) == 1
REDUTOR = REDUTOR.replace(a_, "    if alvo < 0:\n        d = ob.modifiers.new('d', 'DECIMATE'); d.decimate_type = 'DISSOLVE'; d.angle_limit = 0.06; d.delimit = {'MATERIAL', 'UV'}\n        bpy.ops.object.modifier_apply(modifier='d')\n    elif len(me.polygons) > alvo:\n")
for a_, b_ in (("me.materials.append(bpy.data.materials.new('m'))", "me.materials.append(bpy.data.materials.get('m') or bpy.data.materials.new('m'))"), ("bpy.data.objects.remove(ob)", "bpy.data.objects.remove(ob); bpy.data.meshes.remove(me)")): assert REDUTOR.count(a_) == 1; REDUTOR = REDUTOR.replace(a_, b_)  # sem juntar sobras: o Blender ia ficando cada vez mais lento
NAO_ = r'lod|shad|glow|beam|volum|_lite?ray' + ('|' + os.environ['SEM'] if os.environ.get('SEM') else '')  # SEM=nomes: a sala da cena da mansao sai sem os moveis que a cena traz
INTS = [('ab_burger_main', r'(ab_burger_|ab_diner|gz_burger|ind1_burgercounter|bm_|cj_)', r'lod|glass|win|glu', 16000, []), ('cluckin_main', r'(cluckin|ind1_cluck|km_cb|bm_|cj_)', r'lod|glass|grime|overlay|clucktoys|notboard|nutboard|doortm|doortw|mainlight', 15000, []), ('bowl', r'.', r'lod|glass|alpha|dirt|wires|ceil_light|bowlball|shelfs|bm_acout|napkin', 12500, ['cj_bowling_pin', 'cj_bowling_ball3']),
    ('shitholesave', r'.', NAO_, 15000, []), ('bronxsavehouse', r'.', NAO_, 15000, []), ('ts_rockcafe1', r'.', NAO_, 16000, []), ('hospmilo01', r'.', NAO_ + r'|junk|plugswitches|hospendroom|hospint_cutroom|drip|magazine', 21000, []), ('intcafe', r'.', NAO_, 18000, []), ('metro', r'.', NAO_ + '|limbo|debris|sub_s_railings|cj_new_bin|lev6ldsubtracks', int(os.environ.get('METRO_TRI', 16000)), []), ('cabaret', r'.', NAO_ + r'|limbo|smoke|fog|int_door', 27000, []), ('playboyx', r'.', NAO_ + r'|limbo|skyline', 17000, []), ('subway_hi', r'.', 'lod', 5200, []), ('limo', r'.', NAO_, 15000, []), ('aviao', r'.', 'lod', 7000, []), ('ss_dinermilo01', r'.', NAO_ + r'|limbo', 15000, []), ('studioapt', r'.', NAO_ + r'|limbo', 15000, []), ('jerssave', r'.', NAO_ + r'|limbo|int_door|ext_door_1|doormat', 15000, []), ('rus_retail_18x13', r'.', NAO_ + r'|limbo', 15000, []), ('cloth_retail_14x10', r'.', NAO_ + r'|limbo', 15000, []), ('cloth_retail_corn', r'.', NAO_ + r'|limbo', 15000, []), ('jammilo01', r'.', NAO_ + r'|limbo', 18000, ['#bolas']), ('gunchinatown', r'.', NAO_ + r'|limbo', 16000, []), ('gunshop', r'.', NAO_ + r'|limbo', 16000, []), ('nj01comedyclub', r'.', NAO_ + r'|limbo|spotlite|smoke', 18000, []), ('ritz', r'.', NAO_ + r'|limbo|glassdoor|mainglass5b|maindoor', 18000, []), ('vladsbar', r'.', NAO_ + r'|limbo|bm_bong', 17000, []), ('museum2', r'.', NAO_ + r'|limbo|paint_pot|stepladder|scaf[bct]|mus_sheet|mu_crate|blocker|wrklight|mus2_work|mus2_store|vents|fire_exting|mus2_pipe', 26000, []), ('irishbargen2', r'.', NAO_ + r'|limbo|irishadow|irishdirt|flyzapper|irishglass', 16000, []), ('e1_lost', r'.', NAO_ + r'|limbo|_lost_1_|_lost_s\d?_|_shad_|lost_shad|phot|slutpole|debr|memorial|little_joe|lil_joe|stepladder|e1_door_lost', 17000, []), ('e2_hercules', r'.', NAO_ + r'|limbo|smapovs|litex|mapov|hercdoorint', 16000, []),
    ('e2_maison', r'.', NAO_ + r'|limbo|shad|glow|camera|_exit|barrier|fence|pics0|maisonmag', 24000, []), ('e2_gayclub', r'.', NAO_ + r'|limbo|shad|overs?$|frntovers|danceover|_lod|purplights|napkin|straws|glass|waterdisp|cleantrolley|cashmachine|bahdoors|bahexits', 17000, []), ('platypus', r'.', NAO_, 48000, [])]
if len(sys.argv) > 3 and sys.argv[3] in ('newmansionmilo01', 'corpofficemilo01'): INTS += [('newmansionmilo01', r'.', NAO_ + r'|limbo', 26000, []), ('corpofficemilo01', r'.', NAO_ + r'|limbo', 22000, [])]  # r73: 33 = casa do Faustin, 34 = escritorio da U.L. Paper: so para as cenas do menu de debug  # 27: pub irlandes (Steinway e Lucky Winkles); 28: sede dos Lost; 29: Hercules
# r74: salas feitas para as cenas (32 navio, 33 casa do Faustin, 34 escritorio, 35 banco, 36 central de taxi, 37 bar do Vlad): uso 'interiors.py jogo saida cenaNN'. O caminho da camera (CENAn.DAT, ja na pasta de saida) diz o que aparece: o detalhe vai so para isso
SALAC = {32: (5, None, 60), 34: (10, 'corpofficemilo01', 0), 35: (11, 'bank3', 40)}  # sala: (cena, mlo, raio da rua em volta)
CENAS_ = {5: 'intro', 7: 'rom2_a', 8: 'vla1_a', 9: 'fau5_a', 10: 'n1_a2', 11: 'imbhst'}; import scene_table as ST; CENAS_.update({n_: v_[0] for n_, v_ in ST.MORE.items()}); SALAC.update({r_: (v_[1], v_[0], v_[2]) for r_, v_ in ST.ROOMS.items()}); SALAC = {r_: (v_[0] if isinstance(v_[0], list) else [v_[0]], *v_[1:]) for r_, v_ in SALAC.items()}
NC = int(SO_[4:]) if (SO_ := sys.argv[3] if len(sys.argv) > 3 else '').startswith('cena') else 0; CORTE = set()
if NC: INTS = INTS[:32] + [(f'cena{n}', r'.', NAO_ + r'|limbo|occl|_col$|proxy', 34000, []) for n in range(32, max(46, max(ST.ROOMS) + 1))]
NM = int(SO_[7:]) if SO_.startswith('mission') else 0  # a room the missions walk into (scene_table.MISSION)
if NM: INTS = INTS[:32] + [(f'none{n}', r'.', NAO_, 1, []) for n in range(32, NM)] + [(SO_, r'.', NAO_ + r'|limbo|occl|_col$|proxy|smoke|fog|door(?!fr|way|step|_?mat)', ST.MISSION[NM][3], [])]; GAPS = []
if SO_ == 'banca': INTS = INTS + [('banca', r'.', NAO_, 1500, [])]  # r74: a banca de jornal inteira (a do mapa chega estragada)
FORA_ = {'e2_maison': lambda x, y, z: x > 4.5 and y > 3.0 or 6 < x < 9.9 and -9.4 < y < -2.9 or x < 3.6 and y > 7.6 and z < 3.4, 'e2_gayclub': lambda x, y, z: x > 26.5 and y < -7.75}  # escritorios e banheiros dos clubes: sem acesso
EXTERIOR = float(os.environ.get('EXTERIOR', 2.6))
TETO_ = {'e1_lost': 4.6}  # sede dos Lost: so o terreo (o bar); os objetos dos andares de cima ficam fora
INTS[:] = INTS  # 25: bar do Vlad (Hove Beach); 26: museu  # 24: saguao do hotel Majestic (Middle Park)  # 20: bar jamaicano (Homebrew Cafe), com bilhar  # 17: loja de roupa russa (Hove Beach); 18 e 19: lojas de roupa  # 15: apartamento de Middle Park East (Algonquin); 16: apartamento de Alderney City  # 14: lanchonete (diner) de Hove Beach  # 13: jato do aeroporto (ec_jet), desenhado na cidade  # 12: central de taxi do Roman em Hove Beach (garagem e escritorio)
# salas com mapa de piso (NAVn.DAT): onde se entra (x, y, z) e o movel de interesse (pedaco do nome)
FORA = {'shitholesave': (2.1, -8.85, -4.3), 'ss_dinermilo01': (-3.6, 3.76, 0)}  # porta da rua, quando a sala comeca depois da escada
NAV = {'e2_maison': ((11.4, 0, 2.05), 'barframe|bm_pos|till'), 'e2_gayclub': ((-6.2, 8.2, 8.4), 'cashtill'), 'irishbargen2': ((.1, -.3, .1), 'mainpump|blrnypump|bm_pos'), 'e1_lost': ((.3, 6.4, .1), 'barpump|e1_pos'), 'e2_hercules': ((-5.7, .9, .1), 'barpump|bm_pos'), 'vladsbar': ((-4.2, -.6, .1), 'barpump|bm_pos'), 'museum2': ((-2.2, -8.0, .1), 'info_booth1'), 'ritz': ((0, -7.5, .1), 'lobby_tables'), 'nj01comedyclub': ((-5.6, 4.6, 4.4), 'comclub_bar|till|barstool'), 'gunchinatown': ((-7.4, -3.4, .1), 'gunchinafurn|guntables'), 'gunshop': ((-7.4, -3.4, .1), 'guntables'), 'jammilo01': ((13.4, -8.3, -4.2), 'bar|till|counter|pump'), 'rus_retail_18x13': ((-1.6, -6.5, .1), 'till|counter'), 'cloth_retail_14x10': ((1.0, -2.5, .1), 'till|counter|desk'), 'cloth_retail_corn': ((.5, -8.3, .1), 'till|counter'), 'studioapt': ((-11.0, 3.9, .1), 'bed'), 'jerssave': ((3.6, 3.0, .1), 'bed'), 'ss_dinermilo01': ((-1.5, 3.76, .1), 'pos_fastfood|dinermergedprops'), 'shitholesave': ((-.55, -4.75, .1), 'bed'), 'bronxsavehouse': ((2.4, -5.5, -.2), 'bed'), 'ts_rockcafe1': ((-13.1, -7.94, -1.0), 'till|coffee|beer_?pump|bar'), 'hospmilo01': ((-12.0, 2.1, .1), 'recep|desk|counter'), 'intcafe': ((0, -10.1, .1), 'monitor'), 'metro': ((1.5, 63.4, 8.5) if os.environ.get('METRO_NOVO') else (5.1, 6.6, 3.2), 'ticketpoint'), 'cabaret': ((.2, 13.4, 1.8), 'bm_pos|barmat'), 'playboyx': ((8.4, -9.4, .1), 'bed'), 'limo': ((-5.0, -14.0, .1), 'pc2|faxmachine|monitor')}
ent, info = {}, []; MIUDO = {}; SO = sys.argv[3] if len(sys.argv) > 3 else ''  # terceiro argumento: refaz so esta sala
# metro: uma estacao e os trechos de tunel encostados nela, que no jogo sao salas separadas, viram uma sala so (no referencial da estacao)
SAIDAS_M = []
ESTACAO, ESTACOES = 'gta_milo41', [f'gta_milo{i}' for i in range(37, 54)]
def metro():
    t = open(glob.glob(os.path.join(g, 'pc', 'data', 'maps', '**', 'subwayxr.ide'), recursive=True)[0], encoding='latin1').read(); cur, S_, onde = None, {}, {}
    for l in t[t.lower().index('\nmlo') + 1:].splitlines()[1:]:
        if l.strip().lower() == 'end': break
        if not l.startswith('\t') and l.count(',') >= 5 and re.match('[a-z]', l, re.I): cur = l.split(',')[0].strip().lower(); S_[cur] = []
        elif cur and l.startswith('\t') and l.count(',') >= 9: S_[cur].append([x.strip() for x in l.split(',')])
    esc_ = [f'subent_{x}' for x in ('big_ms', 'med_ms', 'sml_1_ms', 'sml_2_ms', 'sml_3_ms', 'big_mh06')]; H_ = {rage.jenkins(k): k for k in [*S_, *esc_]}; fontes = [i_.ler(n) for _, i_ in todos for n in i_.itens if n.endswith('.wpl')] + [open(p, 'rb').read() for p in glob.glob(os.path.join(g, 'pc', 'data', 'maps', '**', '*.wpl'), recursive=True)]
    for d_ in fontes:
        for o_ in range(0, len(d_) - 48, 4):
            h_ = struct.unpack_from('<I', d_, o_ + 28)[0]
            if h_ in H_:
                v_ = struct.unpack_from('<7f', d_, o_)
                if all(abs(x) < 4000 for x in v_) and abs(sum(x * x for x in v_[3:]) - 1) < .05: onde.setdefault(H_[h_], []).append(v_)
    E_ = onde[ESTACAO][0]; Re, te = gira(E_[3:], 1), np.array(E_[:3]); objs = []; vistos = set()
    for n, vs in onde.items():
        if n in esc_: continue
        for v_ in vs:
            rel = np.array(v_[:3]) - te
            if np.linalg.norm(rel) > 68 or (n, *np.round(v_[:3], 1)) in vistos: continue
            vistos.add((n, *np.round(v_[:3], 1))); Rv = Re.T @ gira(v_[3:], 1); tv = Re.T @ rel; print('  metro usa', n, tv.round(1))
            for o in S_[n]:
                try: p_ = np.array([float(x) for x in o[1:4]]); q_ = [float(x) for x in o[4:8]]
                except ValueError: continue
                if len(q_) < 4 or abs(sum(x * x for x in q_) - 1) > .1: continue
                objs.append([o[0], *(Rv @ p_ + tv), None, None, None, None, Rv @ gira(q_)])
    ruas_ = [v_ for n in esc_ for v_ in onde.get(n, [])]; PR_ = [min(ruas_, key=lambda v_: np.hypot(v_[0] - onde[n][0][0], v_[1] - onde[n][0][1])) for n in ESTACOES if n in onde]; MAIS = []
    for a in PR_:  # as outras entradas da mesma estacao (ate duas), depois das principais: o motor conta com essa ordem
        for v_ in sorted(ruas_, key=lambda v_: np.hypot(v_[0] - a[0], v_[1] - a[1])):
            if np.hypot(v_[0] - a[0], v_[1] - a[1]) < 60 and all(np.hypot(v_[0] - o[0], v_[1] - o[1]) > 8 for o in PR_ + MAIS) and sum(np.hypot(o[0] - a[0], o[1] - a[1]) < 60 for o in MAIS) < 2: MAIS.append(v_)
    print('  estacoes', len(PR_), 'outras entradas', len(MAIS)); return objs, PR_ + MAIS
for x_ in ('vehshare.wtd', 'subway_hi.wtd'):
    if x_ in idx['subway_hi.wft'].itens: TEX.update({a_: b_ for a_, b_ in rage.texturas(rage.Rsc(idx['subway_hi.wft'].ler(x_))).items() if a_ not in TEX})
def abre(n):
    """Malhas do objeto; as texturas embutidas no proprio arquivo entram na lista."""
    ext = '.wdr' if n + '.wdr' in idx else '.wft'; r_ = rage.Rsc(idx[n + ext].ler(n + ext)); D_ = rage.drawable(r_, 0) if ext == '.wdr' else rage.fragmento(r_)  # quebraveis (mesas, garrafas, TVs) sao WFT
    if D_['txd']:
        try:
            for a_, b_ in rage.texturas(r_, D_['txd']).items(): TEX.setdefault(a_, b_)
        except Exception as e: print(n, 'textura embutida pulada', e)
    if n == 'gb_playboytv01_main':  # r79: TV da cobertura. O osso raiz tem um giro que so vale para a fisica: o corpo saia deitado, atravessando a parede por cima da cama. E a tela rachada (estado quebrado) ficava por cima da boa
        G_ = rage.ossos(r_, r_.p(0xB4))[0][0]
        for l_ in D_['lods']:
            for x in l_:
                if x['tex'] in ('bm_chrome_small', 'bm_tv02_big'): x['pos'] = ((x['pos'] - G_[3, :3]) @ G_[:3, :3].T).astype('f4')
                elif x['tex'] != 'bm_crackedscreen_lcd': x['pos'] = x['pos'] - np.array([0, .012, 0], 'f4')
            l_[:] = [dict(x, tex='#c_12_16_18', shader='gta_default') if x['tex'] == 'script_rt' else x for x in l_ if x['tex'] != 'bm_crackedscreen_lcd']  # script_rt e a imagem ao vivo do jogo, aqui branca: aparecia uma linha na borda
    if ext == '.wdr':  # pecas presas a um osso (ventilador de teto da loja russa): a malha vem no espaco do osso
        G_, _ = rage.ossos(r_, 0)
        if len(G_) > 1:
            for l_ in range(4):
                col = r_.p(0x40 + 4 * l_); k_ = 0
                for mo in (r_.lista(col) if col else []):
                    b_ = r_.s[mo + 0x17]; ng_ = len(r_.lista(mo + 4))
                    if r_.s[mo + 0x15] == 0 and 0 < b_ < len(G_):
                        for x in D_['lods'][l_][k_:k_ + ng_]: x['pos'] = (x['pos'] @ G_[b_][:3, :3] + G_[b_][3, :3]).astype('f4')
                    k_ += ng_
    return D_['lods']
def procura(nomes):
    """O que ainda falta esta em dicionarios de outros arquivos do jogo."""
    falta = {x for x in nomes if x and x not in TEX}
    for nome_, i_ in sorted(todos, key=lambda t: t[0] not in ('fastfood.img', 'kitchen.img', 'props_km.img', 'bar.img')) + epis:
        if not falta: break
        for x in i_.itens:
            if not x.endswith('.wtd'): continue
            try: T_ = rage.texturas(rage.Rsc(i_.ler(x)))
            except Exception: continue
            for k_ in falta & set(T_): TEX[k_] = T_[k_]
            falta -= set(T_)
    print('texturas que continuam faltando:', len(falta), sorted(falta)[:20])
METRO, PORTAS_M = metro() if not SO or SO == 'metro' else ([], [])
METRO = [[*o[:8], gira([float(v) for v in o[4:8]])] for n_, b in blocos if n_ == 'subsmall' for o in b if not re.search('lod|limbo|turnstyle', o[0].lower())]; # corredor de entrada com a saida para a rua (gta_milo39), que no mapa encosta nesta estacao: vai para o mesmo referencial
CORR = []; cur_ = None
for f_ in glob.glob(os.path.join(g, 'pc', 'data', 'maps', '**', 'subwayxr.ide'), recursive=True):
    for l in open(f_, encoding='latin1'):
        if not l.startswith('\t') and l.count(',') >= 5: cur_ = l.split(',')[0].strip().lower()
        elif cur_ == 'gta_milo39' and l.startswith('\t') and l.count(',') >= 9: CORR.append([x.strip() for x in l.split(',')])
def poe_corr(o):
    try: q = [float(x) for x in o[1:8]]
    except ValueError: return None
    return None if abs(sum(x * x for x in q[3:]) - 1) > .1 or re.search('lod|limbo|debris|shadow|turnstyle', o[0].lower()) else [o[0], *(str(a) for a in GB_.T @ (GV_ @ np.array(q[:3]) + DESL)), *o[4:8], GB_.T @ GV_ @ gira(q[3:])]
def onde_(k_, perto=None):
    for _, i_ in todos:
        for n_ in i_.itens:
            if not n_.endswith('.wpl'): continue
            d_ = i_.ler(n_)
            for o_ in range(0, len(d_) - 48, 4):
                if struct.unpack_from('<I', d_, o_ + 28)[0] == rage.jenkins(k_):
                    v_ = struct.unpack_from('<7f', d_, o_)
                    if all(abs(x) < 4000 for x in v_) and (perto is None or abs(v_[0] - perto[0]) + abs(v_[1] - perto[1]) < 70): return v_
if not SO or SO == 'metro':
    v_ = onde_('gta_milo39'); b_ = onde_('subsmall', v_); DESL = np.array(v_[:3]) - np.array(b_[:3]); GV_, GB_ = gira(v_[3:]), gira(b_[3:]); print('corredor do metro', len(CORR), 'pecas, deslocado', [round(x, 2) for x in DESL]); METRO += [x for x in map(poe_corr, CORR) if x]
blocos.append(('metro', METRO)); blocos.append(('subway_hi', [['subway_hi', '0', '0', '0', '0', '0', '0', '1', '1']])); blocos.append(('aviao', [['ec_jet', '0', '0', '0', '0', '0', '0', '1', '1']]))
if not SO or SO == 'platypus':  # 32: o interior do Platypus, o navio da abertura (nj_liberty.img, shipintro.wpl), no referencial da cena
    im_ = next(i_ for n_, i_ in todos if n_ == 'nj_liberty.img'); hn_ = {rage.jenkins(x[:-4]): x[:-4] for x in idx}; O_ = (-342.237, -1500.245, 14.086); NAVIO = []
    for p_, q_, h_, *_ in rage.wpl(im_.ler('shipintro.wpl')):
        if h_ in hn_: NAVIO.append([hn_[h_], *(str(p_[i] - O_[i]) for i in range(3)), *(str(x) for x in q_), '1'])
        else:  # porao, ponte e cabines sao salas (mlo) dentro do navio: entram os objetos delas
            sala_ = next((b_ for n2_, b_ in blocos if rage.jenkins(n2_) == h_), None); print('  navio: sala', hex(h_), len(sala_ or []))
            for o_ in (sala_ or []) if h_ == 0x41312375 else []:  # so o porao: ponte e cabines estouram as 256 texturas
                c_, u_ = [float(v) for v in o_[1:4]], [float(v) for v in o_[4:8]]; (ax, ay, az, aw), (bx, by, bz, bw) = q_, u_; m_p = gira(q_) @ np.array(c_) + [p_[i] - O_[i] for i in range(3)]
                NAVIO.append([o_[0], *(str(v) for v in m_p), *(str(v) for v in (aw*bx + ax*bw + ay*bz - az*by, aw*by - ax*bz + ay*bw + az*bx, aw*bz + ax*by - ay*bx + az*bw, aw*bw - ax*bx - ay*by - az*bz)), '1'])
    CAM32 = [(-1, -1, 1), (-3, -1, 2), (-5, 130, 4), (-4, 15, -8), (-2, 20, 10), (-12, 71, -4), (-12, 68, 12), (-13, 63, -4), (-1, 6, 1), (1, 8, 0), (8, 8, -3), (4, 3, -4), (8, 5, -4), (-1, -2, -4)]
    blocos.append(('platypus', NAVIO))
def conj(q): return [-q[0], -q[1], -q[2], q[3]]
def qmul_(a, b): (ax, ay, az, aw), (bx, by, bz, bw) = a, b; return [aw*bx + ax*bw + ay*bz - az*by, aw*by - ax*bz + ay*bw + az*bx, aw*bz + ax*by - ay*bx + az*bw, aw*bw - ax*bx - ay*by - az*bz]
def sala_da_cena(n):
    """objetos da sala, das salas vizinhas e da rua em volta, no referencial da sala (navio: o da cena), sem os que a propria cena traz ([REMOVE] do .cut)"""
    cena_, mlo_, raio_ = SALAC[n]; O_ = np.array((-342.237, -1500.245, 14.086)); QO = [0, 0, 0, 1.]; hn_ = {rage.jenkins(x[:-4]): x[:-4] for x in idx}; hm_ = {rage.jenkins(a): (a, b) for a, b in reversed(blocos)}; todas = []
    fontes = [i_.ler(x) for _, i_ in todos for x in i_.itens if x.endswith('.wpl')] + [open(x, 'rb').read() for x in glob.glob(os.path.join(g, 'pc', 'data', 'maps', '**', '*.wpl'), recursive=True)] if n != 32 else [next(i_ for n_, i_ in todos if n_ == 'nj_liberty.img').ler('shipintro.wpl')]
    for d_ in fontes:
        try: todas += [(np.array(p_), conj(q_), h_) for p_, q_, h_, *_ in rage.wpl(d_)]  # o mapa guarda o giro ao contrario
        except Exception: pass
    if mlo_: O_, QO, _ = min((t for t in todas if t[2] == rage.jenkins(mlo_) and abs(t[0][2]) < 500), key=lambda t: np.linalg.norm(t[0] - ST.MLO[mlo_][0]) if mlo_ in ST.MLO else 0)  # the same interior may stand in several places
    im_ = rage.Img(os.path.join(g, 'pc', 'anim', 'cuts.img'), K); cu_ = '\n'.join(im_.ler(CENAS_[c_] + '.cut').decode('latin1') for c_ in cena_); tira = {(round(float(a), 1), round(float(b), 1), round(float(c), 1), d.lower()) for bl_ in re.findall(r'\[REMOVE\](.*?)\[/REMOVE\]', cu_, re.S) for a, b, c, d in re.findall(r'(-?[\d.]+)\s+(-?[\d.]+)\s+(-?[\d.]+)\s+(\w+)', bl_)}
    R_ = gira(QO).T; qi = conj(QO); L_, fora_, vis_ = [], 0, set()
    def poe(nome, p, q):
        nonlocal fora_
        if any(t[3] == nome.lower() and np.linalg.norm(p - np.array(t[:3])) < 1.7 for t in tira): fora_ += 1; return
        k_ = (nome.lower(), *np.round(p, 2))
        if k_ in vis_: return
        vis_.add(k_); L_.append([nome, *(str(v) for v in R_ @ (p - O_)), *(str(v) for v in qmul_(qi, q)), '1'])
    for p_, q_, h_ in todas:
        if np.linalg.norm(p_ - O_) > (raio_ if n != 32 else 400) and not (mlo_ and h_ == rage.jenkins(mlo_)): continue
        if h_ in hm_:
            print('  sala', hm_[h_][0], len(hm_[h_][1]), (R_ @ (p_ - O_)).round(1))
            if n != 32 and hm_[h_][0] != mlo_ and np.linalg.norm(p_ - O_) > 25: continue
            for o_ in hm_[h_][1]: poe(o_[0], gira(q_) @ np.array([float(v) for v in o_[1:4]]) + p_, qmul_(q_, [float(v) for v in o_[4:8]]))
        elif h_ in hn_: poe(hn_[h_], p_, q_)
    print('  sala da cena', n, len(L_), 'objetos;', fora_, 'tirados porque a cena traz os dela'); return L_
def cameras_da_cena(n):
    out = []; passo_ = 5 * len(SALAC[n][0]) if n != 32 else 5  # several scenes in one room: fewer moments of each
    for d, i in ((d, i) for d in (open(os.path.join(saida, f'CENA{c_}.DAT'), 'rb').read() for c_ in SALAC[n][0]) for i in range(struct.unpack_from('<I', d, 8)[0])):
        nm = struct.unpack_from('<I', d, 4)[0] & 0xffff
        _, ini, dur, nq, _, by, por, se, setor, _ = struct.unpack_from('<I2f7I', d, 16 + 8 * nm + 40 * i)
        for k in range(0, nq, passo_): q = np.frombuffer(d, '<i2', 11, setor * 2048 + k // por * se * 2048 + k % por * by).astype(float); x, h, z = q[1:4] / 512 + q[8:11]; out.append((x, -z, h, q[4] / 10430, q[5] / 10430, q[6] / 10430, q[7] / 100))
    return np.array(out)
VISTA = r"""
import sys, numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree
Z = np.load(sys.argv[-2]); P, dono, vaz, C = Z['P'], Z['dono'], Z['vaz'], Z['C']; b = BVHTree.FromPolygons([Vector(x) for x in P], [(3 * i, 3 * i + 1, 3 * i + 2) for i in range(len(dono))]); n = int(dono.max()) + 1; mx = np.zeros(n); rng = np.random.default_rng(3); W, H = 44, 34; livres = 0
for x, y, h, ru, al, to, fov in C:
    f = np.array([np.sin(ru) * np.cos(al), -np.cos(ru) * np.cos(al), np.sin(al)]); r = np.cross(f, [0, 0, 1.]); r /= np.linalg.norm(r); u = np.cross(r, f); t = np.tan(np.radians(fov / 2)) * 1.06; o0 = Vector((x, y, h)); c = np.zeros(n); j = rng.random((H, W, 2))
    for a in range(H):
        for e in range(W):
            d = Vector(f + r * ((e + j[a, e, 0]) / W * 2 - 1) * t * 1.36 + u * ((a + j[a, e, 1]) / H * 2 - 1) * t).normalized(); o = o0; resto = 4
            while resto:
                q = b.ray_cast(o, d, 300); resto -= 1
                if q[0] is None: livres += 1; break
                k = dono[q[2]]; c[k] += 1
                if not vaz[q[2]]: break
                o = q[0] + d * .01
    mx = np.maximum(mx, c / (W * H))
np.savez(sys.argv[-1], mx=mx); print('raios sem nada pela frente: %.1f%%' % (100 * livres / len(C) / W / H))
"""
def visiveis(grupos, n):
    P, dono, vaz = [], [], []
    for i, ms_ in enumerate(grupos):
        for m in ms_: P.append(m['pos'][m['tri']].astype(float).reshape(-1, 3)); dono.append(np.full(len(m['tri']), i)); vaz.append(np.full(len(m['tri']), m['tex'] in CORTE))
    with tempfile.TemporaryDirectory() as tmp:
        a_, b_, s_ = (os.path.join(tmp, x) for x in ('in.npz', 'out.npz', 'v.py')); np.savez(a_, P=np.concatenate(P), dono=np.concatenate(dono), vaz=np.concatenate(vaz), C=cameras_da_cena(n)); open(s_, 'w').write(VISTA)
        r_ = subprocess.run([os.path.abspath(os.path.join(os.path.dirname(sys.executable), '..', '..', '..', 'blender.exe')), '-b', '--factory-startup', '-P', s_, '--', a_, b_], capture_output=True, text=True); print(' ', next((l for l in r_.stdout.splitlines() if 'raios' in l), r_.stdout[-900:] + r_.stderr[-900:]))
        with np.load(b_) as z: mx = z['mx']
    print('  objetos', len(grupos), 'aparecem', int((mx > 0).sum())); f_ = [i for i in range(len(grupos)) if mx[i] > 0]; return [grupos[i] for i in f_], mx[f_]
if SO_ == 'banca': blocos.insert(0, ('banca', [[os.environ.get('OBJETO', 'bm_newskiosk'), '0', '0', '0', '0', '0', '0', '1', '1']]))
if NC: blocos.insert(0, (SO_, sala_da_cena(NC)))
def mission_room(n):
    """the objects of every interior of the room, in the axes of the first one; GAPS: the inside of its doors"""
    H_ = {rage.jenkins(m) for m, _ in ST.MISSION[n][1]}; at = []; B = dict(reversed(blocos)); L_ = []
    for d_ in [i_.ler(x) for _, i_ in todos for x in i_.itens if x.endswith('.wpl')] + [open(x, 'rb').read() for x in glob.glob(os.path.join(g, 'pc', 'data', 'maps', '**', '*.wpl'), recursive=True)]:
        a_ = np.frombuffer(d_[:len(d_) // 4 * 4], '<u4')
        for i in np.nonzero(np.isin(a_, np.array(list(H_), 'u4')))[0]:
            if i >= 7: v_ = struct.unpack_from('<7f', d_, int(i - 7) * 4); at.append((int(a_[i]), np.array(v_[:3]), list(v_[3:])))
    def near(m, p): return min((t for t in at if t[0] == rage.jenkins(m)), key=lambda t: np.linalg.norm(t[1] - np.array(p)))[1:]
    T0, Q0 = near(*ST.MISSION[n][1][0]); R0 = gira(Q0)
    for m, p in ST.MISSION[n][1]:
        T1, Q1 = near(m, p); R1 = gira(Q1); print('  ', m, T1.round(2), len(B[m]), 'objects')
        for o_ in B[m]: L_.append([o_[0], *(str(v) for v in R0.T @ (R1 @ np.array([float(v) for v in o_[1:4]]) + T1 - T0)), *(str(v) for v in qmul_(qmul_(conj(Q0), Q1), [float(v) for v in o_[4:8]])), '1'])
    for d in ST.MISSION[n][2]: GAPS.append(tuple(R0.T @ (np.array(d) - T0)))
    return L_
if NM: blocos.insert(0, (SO_, mission_room(NM))); NAV = {SO_: ((GAPS[0][0], GAPS[0][1], GAPS[0][2]), 'till|counter|desk|bar|bed')}; print('  doors inside', np.round(GAPS, 1).tolist())
def blocos_limpos(m):
    """Fileiras de cadeiras numa malha so: acha os assentos pelo tecido deitado e refaz cada lugar com almofada, encosto inclinado e pes, no mesmo tecido."""
    p, t = m['pos'].astype(float), m['tri'].astype(int); n_ = np.cross(p[t[:, 1]] - p[t[:, 0]], p[t[:, 2]] - p[t[:, 0]]); a_ = np.linalg.norm(n_, axis=1) + 1e-9; ce = p[t].mean(1); chao_ = ALTURA_CHAO
    dei = (np.abs(n_[:, 2]) / a_ > .85) & (ce[:, 2] > chao_ + .30) & (ce[:, 2] < chao_ + .58); enc = (ce[:, 2] > chao_ + .66)
    if dei.sum() < 4: return None
    cel = {}
    for k in np.flatnonzero(dei):
        b0, b1 = p[t[k]][:, :2].min(0), p[t[k]][:, :2].max(0)
        for x in range(int(b0[0] // .1), int(b1[0] // .1) + 1):
            for y in range(int(b0[1] // .1), int(b1[1] // .1) + 1): cel[x, y] = max(cel.get((x, y), -9), ce[k, 2])
    falta = set(cel); P, U, T = [], [], []
    def caixa(c, ex, ey, ez, hx, hy, hz):
        for e, f_, n3, a, b in ((ez, 1, hz, (ex, hx), (ey, hy)), (ez, -1, hz, (ey, hy), (ex, hx)), (ex, 1, hx, (ey, hy), (ez, hz)), (ex, -1, hx, (ez, hz), (ey, hy)), (ey, 1, hy, (ez, hz), (ex, hx)), (ey, -1, hy, (ex, hx), (ez, hz))):
            o = c + e * f_ * n3; b0 = len(P) * 4; P.append(np.array([o - a[0] * a[1] - b[0] * b[1], o + a[0] * a[1] - b[0] * b[1], o + a[0] * a[1] + b[0] * b[1], o - a[0] * a[1] + b[0] * b[1]])); U.append(np.array([[0, 0], [a[1] * 4, 0], [a[1] * 4, b[1] * 4], [0, b[1] * 4]])); T.extend([[b0, b0 + 1, b0 + 2], [b0, b0 + 2, b0 + 3]])
    while falta:
        g_ = [falta.pop()]; k = 0
        while k < len(g_):
            x, y = g_[k]; k += 1
            for d in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                v = (x + d[0], y + d[1])
                if v in falta: falta.discard(v); g_.append(v)
        q = (np.array(g_) + .5) * .1
        if len(q) < 9: continue
        c = q.mean(0); _, _, V = np.linalg.svd(q - c, full_matrices=False); e = (q - c) @ V.T; L_, W_ = np.ptp(e[:, 0]) + .1, np.ptp(e[:, 1]) + .1; c = c + ((e[:, 0].max() + e[:, 0].min()) / 2) * V[0] + ((e[:, 1].max() + e[:, 1].min()) / 2) * V[1]; alto = float(np.median([cel[v] for v in g_])); filas = 2 if W_ > .85 else 1; quantos = max(1, int(round(L_ / .58)))
        perto = enc & (np.abs((ce[:, :2] - c) @ V[0]) < L_ / 2 + .1) & (np.abs((ce[:, :2] - c) @ V[1]) < W_ / 2 + .35); lado_ = np.sign(((ce[perto][:, :2] - c) @ V[1]).mean()) if perto.any() and filas == 1 else 1
        for f_ in range(filas):
            s_ = lado_ if filas == 1 else 0; meia = W_ / 2 / filas; cy = 0 if filas == 1 else (f_ - .5) * W_ / 2 * 1.0; cost = s_ if filas == 1 else (-1 if f_ else 1)
            for k in range(quantos):
                ex, ey = np.append(V[0], 0), np.append(V[1], 0); ez = np.array([0, 0, 1.]); cc = np.array([*(c + V[0] * ((k + .5) / quantos - .5) * L_ + V[1] * cy), 0]); hx = L_ / quantos / 2 - .025; hy = min(meia, .27)
                caixa(cc + ez * (alto - .05), ex, ey, ez, hx, hy, .05); ti = .22; er = ez * np.cos(ti) + ey * cost * np.sin(ti); en = ey * np.cos(ti) - ez * cost * np.sin(ti); caixa(cc + ey * cost * hy + ez * alto + er * .24, ex, en, er, hx, .035, .23)
                caixa(cc + ez * (chao_ + (alto - .1 - chao_) / 2), ex, ey, ez, .025, hy * .75, (alto - .1 - chao_) / 2)
    return dict(m, pos=np.concatenate(P), uv=np.concatenate(U), tri=np.array(T)) if P else None
# metro refeito (a sala do jogo, reduzida, virava blocos soltos e vazios, sem escada): estacao montada aqui com as texturas do metro do jogo.
# Eixos da sala (x, y, altura). Medidas que o motor usa: plataformas na altura 0, trilhos (centro do trem) em x = -0,7 e 3,5, trem de y 8 a 43, chegando de y 87.
def metro_novo():
    precisa = {'ws_whitetunneltile', 'tl_ss_subwhitetiles', 'mo_sl_projectslabs01', 'ws_metaledgedsteps1', 'ws_subwayrail1', 'ws_test_subconcdirty2', 'ws_concrete5', 'tl_subpillarconc_base', 'ws_subwaypaint4',
              'genic_poster', 'maxrenda_poster', 'sneaky_poster', 'ws_subway_sign_master_generic', 'ws_lamp_glass', 'ws_mural_skyline4', 'tl_sub_steel', 'db_subfilthbot'}
    for nome_, i_ in todos:
        if nome_ != 'subwayxr.img': continue
        for x in i_.itens:
            if not (precisa - set(TEX)): break
            if x.endswith('.wdr'):
                try: abre(x[:-4])
                except Exception: pass
    print('  metro novo: texturas que faltam', sorted(precisa - set(TEX)))
    G = {}
    def quad(a, b, c, d, tex, rep=2.0):  # quatro cantos em ordem; textura repetida a cada rep metros (dos dois lados)
        a, b, c, d = (np.array(v, float) for v in (a, b, c, d)); L1, L2 = np.linalg.norm(b - a), np.linalg.norm(d - a)
        n1, n2 = (1, 1) if rep > 50 else (max(1, int(np.ceil(L1 / 2))), max(1, int(np.ceil(L2 / 2))))  # placas de ate 2 m: o mapa de piso amostra no maximo 60 pontos por triangulo
        g_ = G.setdefault(tex, [[], [], []])
        for i in range(n1):
            for j in range(n2):
                f = lambda u, v: a + (b - a) * u + (d - a) * v + (c - b - d + a) * u * v; u0, u1, v0, v1 = i / n1, (i + 1) / n1, j / n2, (j + 1) / n2
                P = np.array([f(u0, v0), f(u1, v0), f(u1, v1), f(u0, v1)]); uv = np.array([[u0 * L1, v0 * L2], [u1 * L1, v0 * L2], [u1 * L1, v1 * L2], [u0 * L1, v1 * L2]]) / (1 if rep > 50 else rep) / ([L1, L2] if rep > 50 else 1)
                o = sum(len(x) for x in g_[0]); g_[0].append(P); g_[1].append(uv); g_[2].append(np.array([[o, o + 1, o + 2], [o, o + 2, o + 3], [o, o + 2, o + 1], [o, o + 3, o + 2]]))
    def caixa(x0, x1, y0, y1, h0, h1, tex, rep=2.0, base=False):
        quad((x0, y0, h1), (x1, y0, h1), (x1, y1, h1), (x0, y1, h1), tex, rep)
        quad((x0, y0, h0), (x1, y0, h0), (x1, y0, h1), (x0, y0, h1), tex, rep); quad((x1, y1, h0), (x0, y1, h0), (x0, y1, h1), (x1, y1, h1), tex, rep)
        quad((x0, y1, h0), (x0, y0, h0), (x0, y0, h1), (x0, y1, h1), tex, rep); quad((x1, y0, h0), (x1, y1, h0), (x1, y1, h1), (x1, y0, h1), tex, rep)
        if base: quad((x0, y0, h0), (x0, y1, h0), (x1, y1, h0), (x1, y0, h0), tex, rep)
    def parede_x(x, y0, y1, h0, h1, tex, rep=2.0): quad((x, y0, h0), (x, y1, h0), (x, y1, h1), (x, y0, h1), tex, rep)
    def parede_y(y, x0, x1, h0, h1, tex, rep=2.0): quad((x0, y, h0), (x1, y, h0), (x1, y, h1), (x0, y, h1), tex, rep)
    def piso(x0, x1, y0, y1, h, tex, rep=2.0): quad((x0, y0, h), (x1, y0, h), (x1, y1, h), (x0, y1, h), tex, rep)
    def escada(x0, x1, y0, y1, h0, h1, n):  # degraus subindo de y0 (h0) a y1 (h1), com as paredes de lado
        for k in range(n): ya, yb = y0 + (y1 - y0) * k / n, y0 + (y1 - y0) * (k + 1) / n; caixa(x0, x1, ya, yb, h0, h0 + (h1 - h0) * (k + 1) / n, 'ws_metaledgedsteps1', 1.0)
    TUN, AZ, PISO, TETO, TRILHO = 'ws_test_subconcdirty2', 'ws_whitetunneltile', 'mo_sl_projectslabs01', 'ws_concrete5', 'ws_subwayrail1'
    XE, XD, TE, TD = -6.0, 8.8, -2.4, 5.2  # paredes da estacao; bordas das plataformas (vala dos trilhos entre TE e TD)
    FUNDO, HT, HE = -2.35, 2.6, 7.0          # fundo da vala, teto do tunel, teto da estacao
    # vala e tuneis: de y -30 a 110, fechados nas pontas
    piso(TE, TD, -30, 110, FUNDO, 'db_subfilthbot', 3.0)
    for x_ in (-.7, 3.5):
        for dx in (-.72, .72): caixa(x_ + dx - .05, x_ + dx + .05, -30, 110, FUNDO, FUNDO + .16, TRILHO, 2.0)
        for k in range(-30, 110, 2): caixa(x_ - 1.1, x_ + 1.1, k, k + .25, FUNDO, FUNDO + .08, 'ws_woodblock_damp' if 'ws_woodblock_damp' in TEX else TUN, 1.0)
    for y0, y1 in ((-30, 0), (50, 110)):
        parede_x(TE, y0, y1, FUNDO, HT, TUN, 3.0); parede_x(TD, y0, y1, FUNDO, HT, TUN, 3.0); piso(TE, TD, y0, y1, HT, TUN, 3.0)
    parede_y(-30, TE, TD, FUNDO, HT, TUN, 3.0); parede_y(110, TE, TD, FUNDO, HT, TUN, 3.0)
    # estacao: plataformas, bordas amarelas, paredes de azulejo, teto, pilares entre os trilhos
    for x0, x1, xb in ((XE, TE, TE), (TD, XD, TD)):
        piso(x0, x1, 0, 50, 0, PISO, 2.0); parede_x(xb, 0, 50, FUNDO, 0, TUN, 2.0)
        piso(xb - .45 if xb == TE else xb, xb if xb == TE else xb + .45, 0, 50, .005, 'ws_subwaypaint4', 1.0)
    parede_x(XE, 0, 50, 0, HE, AZ, 1.5); parede_x(XD, 0, 50, 0, HE, AZ, 1.5); piso(XE, XD, 0, 50, HE, TETO, 3.0)
    for k in range(4, 50, 6): caixa(1.2, 1.6, k, k + .4, FUNDO, HE, 'tl_subpillarconc_base', 1.5)
    for k, cart in zip(range(5, 46, 8), ('genic_poster', 'maxrenda_poster', 'sneaky_poster', 'genic_poster', 'maxrenda_poster', 'sneaky_poster')):  # cartazes nas paredes
        quad((XE + .02, k, 1.2), (XE + .02, k + 1.6, 1.2), (XE + .02, k + 1.6, 3.4), (XE + .02, k, 3.4), cart, 99); quad((XD - .02, k + 1.6, 1.2), (XD - .02, k, 1.2), (XD - .02, k, 3.4), (XD - .02, k + 1.6, 3.4), cart, 99)
    for k in range(3, 50, 6):  # luminarias no teto, sobre as plataformas
        for xc in ((XE + TE) / 2, (TD + XD) / 2): piso(xc - .5, xc + .5, k, k + 2.2, HE - .05, 'ws_lamp_glass', 9)
    # ponta sul fechada; acima do tunel norte, parede com as aberturas das escadas
    parede_y(0, XE, TE, 0, HE, AZ, 1.5); parede_y(0, TD, XD, 0, HE, AZ, 1.5); parede_y(0, TE, TD, HT, HE, AZ, 1.5)
    parede_y(50, TE, TD, HT, HE, AZ, 1.5); parede_y(50, XE + 2.4, TE, 0, HE, AZ, 1.5); parede_y(50, TD, XD - 2.4, 0, HE, AZ, 1.5); parede_y(50, XE, XE + 2.4, 0, 4.2, AZ, 1.5); parede_y(50, XD - 2.4, XD, 0, 4.2, AZ, 1.5)
    # escadas das plataformas: sobem de y 42 a 50, ate o corredor de cima (altura 4,2)
    escada(XE, XE + 2.4, 42, 50, 0, 4.2, 24); escada(XD - 2.4, XD, 42, 50, 0, 4.2, 24)
    for xs in (XE + 2.4, XD - 2.4): caixa(xs - .05, xs + .05, 42, 50, 0, 1.0, 'tl_sub_steel', 1.0)  # corrimao/mureta do lado da plataforma
    # corredor de cima: y 50 a 54, de parede a parede, por cima do tunel
    piso(XE, XD, 50, 54, 4.2, PISO, 2.0); piso(XE, XD, 50, 54, HE, TETO, 3.0); parede_x(XE, 50, 54, 4.2, HE, AZ, 1.5); parede_x(XD, 50, 54, 4.2, HE, AZ, 1.5)
    parede_y(54, XE, 0, 4.2, HE, AZ, 1.5); parede_y(54, 3, XD, 4.2, HE, AZ, 1.5); parede_y(54, 0, 3, 7.0, HE, AZ, 1.5)
    quad((4.0, 53.98, 5.0), (7.0, 53.98, 5.0), (7.0, 53.98, 6.3), (4.0, 53.98, 6.3), 'ws_subway_sign_master_generic', 99)
    for xc in (-3.5, 1.5, 6.5): piso(xc - .5, xc + .5, 51, 53, HE - .05, 'ws_lamp_glass', 9)
    # escada da rua: x 0 a 3, sobe de y 54 (4,2) a y 62 (8,4); patamar ate y 65 com a saida
    escada(0, 3, 54, 62, 4.2, 8.4, 24); parede_x(0, 54, 65, 4.2, 11.2, AZ, 1.5); parede_x(3, 54, 65, 4.2, 11.2, AZ, 1.5)
    quad((0, 54, 7.0), (3, 54, 7.0), (3, 62, 11.2), (0, 62, 11.2), TETO, 3.0); piso(0, 3, 62, 65, 8.4, PISO, 2.0); piso(0, 3, 62, 65, 11.2, TETO, 3.0)
    parede_y(65, 0, 3, 8.4, 11.2, 'ws_mural_skyline4', 3.0); piso(1.0, 2.0, 57, 59, 9.8, 'ws_lamp_glass', 9); piso(1.0, 2.0, 63, 64, 11.15, 'ws_lamp_glass', 9)
    grupos_ = []
    for tex, (P, U, T) in G.items():
        m = dict(pos=np.concatenate(P).astype('f4'), uv=np.concatenate(U).astype('f4'), tri=np.concatenate(T).astype(int), tex=tex, shader='gta_default', nome='metro_' + tex); grupos_.append([m])
    print('  metro novo:', sum(len(g_[0]['tri']) for g_ in grupos_), 'triangulos')
    return grupos_
ALTURA_CHAO = 0.0
def toalha_(m, R, t, n):
    G_ = 28; a = np.arange(G_) * 2 * np.pi / G_; s, c = np.sin(a), np.cos(a); onda = .5 + .5 * np.cos(a * 7)
    P = [np.array([[0, 0, .122]])] + [np.column_stack([s * r_, c * r_, np.full(G_, z_)]) for r_, z_ in ((.36, .122), (.545, .12), (.565, .095))]; topo = np.concatenate(P); uv = topo[:, :2] / 1.16 + .5
    T = [[0, 1 + i, 1 + (i + 1) % G_] for i in range(G_)]
    for k in range(2):
        for i in range(G_): p, q = 1 + k * G_ + i, 1 + k * G_ + (i + 1) % G_; T += [[p, p + G_, q], [q, p + G_, q + G_]]
    saia = np.concatenate([np.column_stack([s * .565, c * .565, np.full(G_, .095)]), np.column_stack([s * (.585 + .012 * onda), c * (.585 + .012 * onda), np.full(G_, -.09)]), np.column_stack([s * (.60 + .035 * onda), c * (.60 + .035 * onda), -.27 - .03 * onda])])
    us = np.concatenate([np.column_stack([s * q_, c * q_]) + .5 for q_ in (.487, .40, .30)]); S = []  # a mesma estampa do tampo, espelhada na dobra
    for k in range(2):
        for i in range(G_): p, q = k * G_ + i, k * G_ + (i + 1) % G_; S += [[p, p + G_, q], [q, p + G_, q + G_]]
    S += [[x[0], x[2], x[1]] for x in S]  # dos dois lados
    return [dict(m, pos=(p_ @ R.T + t).astype('f4'), uv=u_.astype('f4'), tri=np.array(t_), tex=x_, nome=n) for p_, u_, t_, x_ in ((topo, uv, T, 'ld_rc_tablecloth'), (saia, us, S, 'ld_rc_tablecloth'))]
# r86: SCREENS=1 so escreve SCREENS.DAT: onde fica cada tela que quebra (TVs e monitores que tem a tela rachada no arquivo do jogo), sala por sala
SCREENS = {}
def telas(n):
    """Telas do modelo, no espaco dele: [(centro, meio lado u, meio lado v, normal, 1 se LCD)]. O retangulo vem da malha rachada; o plano, da frente mais avancada entre ela e a tela boa."""
    if n + '.wft' not in idx: return []
    r_ = rage.Rsc(idx[n + '.wft'].ler(n + '.wft')); L = rage.fragmento(r_)['lods'][0]; out = []
    if n == 'gb_playboytv01_main': L = [x for x in L if 'cracked' in str(x['tex'])]
    corpo = np.concatenate([x['pos'][x['tri'].ravel()] for x in L]); meio = (corpo.min(0) + corpo.max(0)) / 2
    for x in L:
        if 'crackedscreen' not in str(x['tex']): continue
        _, inv = np.unique(np.round(x['pos'], 3), axis=0, return_inverse=True); inv = inv.ravel(); pai = list(range(inv.max() + 1))
        def raiz(a):
            while pai[a] != a: a = pai[a]
            return a
        for t in x['tri']:
            a, b, c = (raiz(inv[i]) for i in t); pai[b] = a; pai[raiz(c)] = a
        gr = np.array([raiz(inv[t[0]]) for t in x['tri']])
        for q in np.unique(gr):
            P = x['pos'][x['tri'][gr == q].ravel()].astype(float); lo, hi = P.min(0), P.max(0); d = hi - lo; e = int(d.argmin()); o_ = [i for i in range(3) if i != e]
            if min(d[o_[0]], d[o_[1]]) < .1: continue
            f = (P[1::3] - P[0::3]); nrm = np.cross(f, P[2::3] - P[0::3]).sum(0)[e]; s_ = 1 if (nrm > 0 if abs(nrm) > 1e-6 else (lo + hi)[e] / 2 > meio[e]) else -1; frente = hi[e] if s_ > 0 else lo[e]
            for y in L:
                if y is x or not len(y['tri']): continue
                Q = y['pos'][y['tri'].ravel()]; a_, b_ = Q.min(0), Q.max(0)
                if all(abs(a_[i] - lo[i]) < .05 and abs(b_[i] - hi[i]) < .05 for i in o_) and abs((b_ if s_ > 0 else a_)[e] - frente) < .06: frente = max(frente, b_[e]) if s_ > 0 else min(frente, a_[e])
            c = (lo + hi) / 2; c[e] = frente + s_ * .006; n_ = np.zeros(3); n_[e] = s_; alto = 2 if 2 in o_ else o_[1]; lado = [i for i in o_ if i != alto][0]; u = np.zeros(3); v = np.zeros(3); u[lado] = d[lado] / 2; v[alto] = -d[alto] / 2; out.append((c, u, v, n_, int('lcd' in x['tex'])))
    return out
for chave_, sim, nao, alvo_, extras in INTS:
    if SO and chave_ != SO: info.append(None); continue
    objs = next(b for n_, b in blocos if n_ == chave_ or any(o[0].lower() == chave_ for o in b)) if chave_ != 'metro' else ([] if os.environ.get('METRO_NOVO') else METRO)  # METRO_NOVO=1: estacao montada (metro_novo); o padrao e a estacao do jogo
    def faz(k, grupos, alvo):
        """Cada objeto e reduzido sozinho: paredes e pisos (poucos triangulos) ficam intactos e o corte cai nos enfeites densos."""
        mats, partes_ = [], []
        def mat(m):
            c = ('fosco', 0) if m['tex'] == '#fosco' else ('aco', 0) if m['tex'] == '#aco' else ('cor', tuple(int(v) for v in m['tex'][3:].split('_'))) if str(m['tex']).startswith('#c') else ('tex', TEX[m['tex']]) if m['tex'] in TEX else ('cor', (120, 110, 100))
            for i, x in enumerate(mats):
                if x[0] == c[0] and (x[1] is c[1] if x[0] == 'tex' else x[1] == c[1]): return i
            mats.append(c); return len(mats) - 1
        N_ = np.array([sum(len(m['tri']) for m in ms_) for ms_ in grupos], float); D_ = np.array([np.linalg.norm(np.ptp(np.concatenate([m['pos'] for m in ms_]), axis=0)) for ms_ in grupos])
        grande = (D_ > 3.2) & (N_ / np.maximum(D_, 1) < (150 if k == 'metro' else 900))
        if NM: grande &= N_ < 420
        if k == 'museum2': grande &= N_ < 700; print('  pesados', sorted(((int(n_), round(float(d_), 1), ms_[0].get('nome', '')) for n_, d_, ms_ in zip(N_, D_, grupos)), reverse=True)[:25])  # colunas e arcos trabalhados: reduzidos como os moveis
        if k == 'metro': grande |= np.array([bool(re.search('stair|subtracks|sleepers|platform|grnd|ground|topfloor|substat|pillar', ms_[0].get('nome', ''))) for ms_ in grupos])  # estacao do jogo: piso, escada e trilho ficam inteiros (reduzidos viravam blocos)
        # mesas do Perestroika (rctable): a toalha reduzida virava triangulos escuros pendurados; fica inteira
        piso_ = np.minimum(N_, np.where(D_ > 3, 260, np.where(D_ > 1, 70, np.where(D_ > .35, 26, 10)))); piso_ = np.where([bool(re.search('partition|curtain', ms_[0].get('nome', ''))) for ms_ in grupos], np.minimum(N_, 340), piso_); piso_ = np.where([bool(re.search('rctable', ms_[0].get('nome', ''))) for ms_ in grupos], N_, piso_); grande |= np.array(['seatblock' in ms_[0].get('nome', '') for ms_ in grupos]); piso_[grande] = 0
        if k == 'platypus':  # o casco e os poroes do navio sao malhas enormes e densas: tambem reduzem (as outras salas mantem as paredes inteiras)
            piso_[grande] = np.minimum(N_[grande], 2600); grande &= N_ < 700
            print('  pesados', sorted(((int(n_), round(float(d_), 1), ms_[0].get('nome', '')) for n_, d_, ms_ in zip(N_, D_, grupos)), reverse=True)[:30])
        if k == 'museum2':  # paredes, arcos e cupula: reduzidos demais viravam tendas; os esqueletos e as grades cedem
            for i, ms_ in enumerate(grupos):
                for p_, q_ in (('mus2_walls', 3200), ('archbig', 4200), ('mus_dome', 2800), ('column6', 2200), ('mus2_base', 2400), ('mus2_box', 1800), ('trex_partb|triceratops_partb', 1100), ('skel_1', 900)):
                    if re.search(p_, ms_[0].get('nome', '')): piso_[i] = min(N_[i], q_)
        peso = np.sqrt(N_) * np.clip(D_, .15, 4); lo_, hi_ = 0., 1e4
        for _ in range(60):
            me_ = (lo_ + hi_) / 2; alvo_i = np.where(grande, 0, np.clip(peso * me_, piso_, N_))
            if alvo_i.sum() > alvo: hi_ = me_
            else: lo_ = me_
        if NC:  # detalhe conforme o tamanho que o objeto chega a ter na tela
            grande &= N_ < 1500; piso_ = np.where(grande, 0, np.minimum(N_, 12 + 260 * np.sqrt(COB))); peso = np.sqrt(N_ * (COB + .002)); lo_, hi_ = 0., 1e5; livre_ = max(alvo - N_[grande].sum() * .6, alvo * .45)
            for _ in range(70):
                me_ = (lo_ + hi_) / 2; alvo_i = np.where(grande, 0, np.clip(peso * me_, piso_, N_)); lo_, hi_ = (lo_, me_) if alvo_i.sum() > livre_ else (me_, hi_)
            if NC == 32:  # r85: the hull, cranes, masts and deck of the Platypus get their own budget on top; nothing is taken from the rooms inside
                fora_ = np.array([bool(re.search('^et_ship|cargo_?deck|crane', ms_[0].get('nome', ''))) for ms_ in grupos]) & ~grande; antes_ = alvo_i[fora_].sum(); alvo_i = np.where(fora_, np.minimum(N_, alvo_i * EXTERIOR), alvo_i); print('  exterior', int(fora_.sum()), 'objetos', int(antes_), '->', int(alvo_i[fora_].sum()))
            print('  pesados', [(int(N_[i]), int(alvo_i[i]), round(float(COB[i]), 3), grupos[i][0].get('nome', '')) for i in np.argsort(-N_)[:22]])
        if k == 'museum2': alvo_i = np.where(grande, 0, np.maximum(piso_, np.minimum(alvo_i, 700)))
        for i, ms_ in enumerate(grupos):
            p_, uv, t, mi = junta(ms_, mat); q = f'{k}@{i}'; partes_.append(q); ent.update({f'{q}|p': p_, f'{q}|uv': uv, f'{q}|t': t, f'{q}|m': mi, f'{q}|alvo': -1 if grande[i] else int(max(4, alvo_i[i]))}); MIUDO[q] = D_[i] < 2.4
        print(' ', k, 'objetos', len(grupos), 'grandes', int(grande.sum()), 'com', int(N_[grande].sum()),  'triangulos', int(N_.sum()), '->', int(alvo_i.sum())); return (k, mats, partes_)
    ms, vistos, grupos = [], set(), []
    if os.environ.get('SCREENS'):
        q_ = SCREENS.setdefault([i[0] for i in INTS].index(chave_), []); ja = set()
        for o in objs:
            n = o[0].lower()
            if chave_ == 'metro' or not re.match(sim, n) or re.search(nao, n) or tuple(o[:4]) in ja or float(o[3]) > TETO_.get(chave_, 1e9) or chave_ in FORA_ and FORA_[chave_](*[float(v_) for v_ in o[1:4]]): continue
            ja.add(tuple(o[:4])); R = gira([float(v) for v in o[4:8]]); t = np.array([float(v) for v in o[1:4]])
            try: w = telas(n)
            except Exception as e: print(n, 'pulado', e); continue
            for c, u, v, m_, l in w: q_.append((*(c @ R.T + t), *(u @ R.T), *(v @ R.T), *(m_ @ R.T), l)); print(chave_, n, np.round(q_[-1], 2).tolist())
        info.append(None); continue
    for o in objs:
        n = o[0].lower()
        if not re.match(sim, n) or re.search(nao, n) or tuple(o[:4]) in vistos or float(o[3]) > TETO_.get(chave_, 1e9) or chave_ in FORA_ and FORA_[chave_](*[float(v_) for v_ in o[1:4]]): continue
        vistos.add(tuple(o[:4]))
        if n + '.wdr' not in idx and n + '.wft' not in idx: print('  sem modelo:', n); continue
        try: L = abre(n)
        except Exception as e: print(n, 'pulado', e); continue
        R = o[8] if chave_ == 'metro' else gira([float(v) for v in o[4:8]]); t = np.array([float(v) for v in o[1:4]])
        lod_ = L[min(1, len(L) - 1)] if chave_ == 'bowl' and len(L) > 1 and L[1] else L[0]
        grupo = []
        for m in lod_:
            if os.environ.get('LISTA'): print('  malha', n, m['tex'], m['shader'], len(m['tri']))
            if n == 'ld_rctable_' and m['tex'] in ('ah_cloth', 'ld_rc_tablecloth'):  # Perestroika: as duas toalhas ficam na mesma altura (uma atravessava a outra) e a saia era de pregas soltas; vira uma toalha so, com caimento
                if m['tex'] == 'ld_rc_tablecloth': grupo += (t_ := toalha_(m, R, t, n)); ms += t_
                continue
            if 'decal' in m['shader']: continue  # sujeira e sombra pintadas por cima: sem transparencia no PS2 viram placas escuras
            if chave_ == 'metro' and 'subway_s_lights' in n and 'emissive' not in m['shader']: continue  # das luminarias do metro so as lampadas (a carcaca, reduzida, virava bloco)
            if 'e2_lazer' in str(m['tex']): continue  # Bahama Mamas: os leques de laser sao luz somada; aqui saiam como uma tenda opaca
            if 'alpha' in m['shader'] and 'emissive' not in m['shader'] and re.search('filth|dirt|grime|stain', m['tex'] or ''): m = dict(m, tex='#liso')  # e malha de verdade (piso, parede): fica, mas na cor lisa em vez da mancha escura
            if m['tex'] == 'ss_glasstinted' and chave_ != 'subway_hi': m = dict(m, shader='glass')
            if 'glass' in m['shader'] or 'glass' in n:
                if chave_ in ('subway_hi', 'bowl') or not len(m['tri']): continue
                t_ = m['pos'][m['tri']].astype(float); nv_ = np.cross(t_[:, 1] - t_[:, 0], t_[:, 2] - t_[:, 0]); ar_ = np.linalg.norm(nv_, axis=1) + 1e-9; pe_ = np.abs(nv_ @ R[2]) / ar_ < .35
                if 'glass' in m['shader'] and (nv_[pe_].size and ar_[pe_].sum() / 2 > 1.1) and np.ptp(m['pos'], axis=0).max() > 1.0: m = dict(m, tri=m['tri'][pe_], tex='#fosco')
                elif 'glass' in m['shader']: continue
            if re.search('alpha|cutout|tree|hair', m['shader']): CORTE.add(m['tex'])  # recorte (folhas, flores, grades): o jogo pula os pontos vazios
            if m['shader'].startswith('gta_decal'): continue  # sujeira e sombra por cima do piso: dependem de mistura, aqui tapariam tudo
            if 'seatblock' in n: m = dict(m, pos=m['pos'] @ R.T + t); m = (blocos_limpos(m) if 'fabric' in str(m['tex']) else None) or dict(m, tri=m['tri'][:0]); m = dict(m, pos=(m['pos'] - t) @ R)
            if m['tex'] == 'ss_hotelfabric2' and chave_ == 'hospmilo01' and 'seat' not in n: m = dict(m, tex='ss_ceilingtile5')  # o forro verde da sala de espera vira placa clara
            if len(m['tri']): ms.append(dict(m, pos=m['pos'] @ R.T + t, nome=n)); grupo.append(ms[-1])
        if chave_ == 'subway_hi':  # a pintura do vagao vinha branca pura (a cor vem do jogo, nao da textura): vira aco inox sujo, projetado pela lateral
            for m in grupo:
                if m['tex'] not in TEX or not len(m['tri']): continue
                v = TEX[m['tex']]; a = rage.decodifica(*v[:3], v[4], 256, v[3]); 
                if a[..., :3].min() < 235: continue
                p3 = m['pos'][m['tri']].astype(float).reshape(-1, 3); nv = np.abs(np.cross(p3[1::3] - p3[0::3], p3[2::3] - p3[0::3])).repeat(3, 0); lado_ = nv.argmax(1); alt_ = 1 - (p3[:, 2] - 1.35) / 2.9
                m.update(pos=p3.astype('f4'), uv=np.column_stack([np.where(lado_ == 1, p3[:, 0], p3[:, 1]) / 5.7 + .5, np.where(lado_ == 2, .03 + np.abs(p3[:, 0]) * .02, alt_)]).astype('f4'), tri=np.arange(len(p3)).reshape(-1, 3), tex='#aco')
        if grupo and chave_ == 'subway_hi': print('trem', [(m['shader'], len(m['tri']), str(m['tex'])[:24]) for m in grupo]); grupos += [[m] for m in grupo]
        elif grupo and chave_ == 'platypus':  # so fica o que alguma tomada da abertura mostra: objeto pequeno longe de todas as cameras sai
            pp_ = np.concatenate([m['pos'] for m in grupo]); a_, b_ = pp_.min(0), pp_.max(0); d_ = min(float(np.linalg.norm(np.maximum(np.maximum(a_ - c_, c_ - b_), 0))) for c_ in np.array(CAM32))
            q_ = np.array(CAM32[3]); fora_ = np.linalg.norm(b_ - a_) < 9 and (a_[:2] < q_[:2] + 1.2).all() and (b_[:2] > q_[:2] - 1.2).all() and b_[2] > q_[2] - 2.2 and a_[2] < q_[2] + .3  # caixote entre a camera de cima e as pessoas
            if fora_: print('  navio: tapa a camera', a_.round(1), b_.round(1)); continue
            if (l_ := np.linalg.norm(b_ - a_)) > 25 or d_ < (22 if l_ > 5 else 6): grupos.append(grupo)
        elif grupo: grupos.append(grupo)
    if chave_ in ('platypus', 'cena32'):  # mar em volta do casco, para as tomadas de fora
        gx_, gy_ = np.arange(-60, 61, 10.), np.arange(-60, 191, 10.); pm_ = np.array([(x, y, -13.4) for y in gy_ for x in gx_], 'f4'); q_ = len(gx_); tm_ = [t_ for j in range(len(gy_) - 1) for i in range(q_ - 1) for a in [j * q_ + i] for t_ in ([a, a + 1, a + q_], [a + 1, a + q_ + 1, a + q_])]
        m_ = dict(pos=pm_, uv=pm_[:, :2] / 8, uv2=None, cor=None, tri=np.array(tm_, 'u2'), tex='#c_22_36_44', shader='gta_default', nome='mar'); ms.append(m_); grupos.append([m_])
    if chave_ == 'metro' and not os.environ.get('METRO_NOVO'):  # estacao do jogo: fecha as bocas do tunel e a ponta do corredor (vazios)
        TQ_ = []
        def tq_(a, b, c, d): TQ_.append(np.array([a, b, c, d], float))
        for y_ in (-14.5, 48.6): tq_((-3.4, y_, -3.2), (6.0, y_, -3.2), (6.0, y_, 6.5), (-3.4, y_, 6.5))
        for a_ in ((-44.4, -45.6, 10.2, 15.4), (-49.7, -50.6, 10.2, 15.4), (-45.6, -49.7, 14.62, 15.4), (-45.6, -49.7, 10.2, 12.04)): tq_((-8.95, a_[0], a_[2]), (-8.95, a_[1], a_[2]), (-8.95, a_[1], a_[3]), (-8.95, a_[0], a_[3]))  # em volta do vao da escada da rua
        tq_((-9.0, -50.4, 10.2), (-1.4, -50.4, 10.2), (-1.4, -50.4, 15.0), (-9.0, -50.4, 15.0))
        for x_ in (-.7, 3.5):  # trilhos simples no lugar do modelo detalhado (9 mil triangulos)
            for dx_ in (-.72, .72):
                for e_ in (-.04, .04): tq_((x_ + dx_ + e_, -14.5, -2.51), (x_ + dx_ + e_, 48.6, -2.51), (x_ + dx_ + e_, 48.6, -2.35), (x_ + dx_ + e_, -14.5, -2.35))
                tq_((x_ + dx_ - .04, -14.5, -2.35), (x_ + dx_ + .04, -14.5, -2.35), (x_ + dx_ + .04, 48.6, -2.35), (x_ + dx_ - .04, 48.6, -2.35))
        NT_ = len(TQ_) - 12; assert NT_ == 7
        for k_, q_ in enumerate(TQ_):
            L1, L2 = np.linalg.norm(q_[1] - q_[0]), np.linalg.norm(q_[3] - q_[0]); uv_ = np.array([[0, 0], [L1 / 3, 0], [L1 / 3, L2 / 3], [0, L2 / 3]])
            m = dict(pos=q_.astype('f4'), uv=uv_.astype('f4'), tri=np.array([[0, 1, 2], [0, 2, 3], [0, 2, 1], [0, 3, 2]]), tex=('ws_concrete5' if 1 < k_ < 6 else 'ws_test_subconcdirty2') if k_ < NT_ else 'ws_subwayrail1', shader='gta_default', nome='metro_tampa' if k_ < NT_ else 'metro_trilho'); ms.append(m); grupos.append([m])
        # as escadas que sobem para a rua: a do fim do corredor e duas novas, abertas na parede do saguao (o vao e recortado na malha)
        def corta_(m, planos):
            p_, uv_, t_ = m['pos'].astype(float), m['uv'].astype(float), m['tri']; T_ = np.concatenate([p_[t_], uv_[t_]], 2); fica, mexeu = [], False
            for t in T_:
                resto = t; fora_ = []
                for n, d in planos:  # dentro: n.p < d
                    s = resto[:, :3] @ np.array(n, float) - d
                    if (s >= -1e-6).all(): fora_.append(resto); resto = None; break
                    if (s > 1e-6).any():
                        a, b = [], []
                        for j in range(len(resto)):
                            u, v, su, sv = resto[j], resto[(j + 1) % len(resto)], s[j], s[(j + 1) % len(resto)]; (a if su <= 0 else b).append(u)
                            if su * sv < 0: x = u + (v - u) * su / (su - sv); a.append(x); b.append(x)
                        if len(b) > 2: fora_.append(np.array(b))
                        resto = np.array(a)
                        if len(resto) < 3: resto = None; break
                if resto is None: fica.append(t)
                else: mexeu = True; fica += [np.array([q[0], q[j], q[j + 1]]) for q in fora_ for j in range(1, len(q) - 1)]
            if mexeu: f_ = np.array(fica).reshape(-1, 5); m.update(pos=f_[:, :3].astype('f4'), uv=f_[:, 3:].astype('f4'), tri=np.arange(len(f_)).reshape(-1, 3))
        ar_ = {}  # o azulejo das paredes do corredor, no mesmo tamanho
        for m in ms:
            t = m['pos'][m['tri']].astype(float); nv = np.cross(t[:, 1] - t[:, 0], t[:, 2] - t[:, 0]); s = (t[..., 1].mean(1) < -20) & (np.abs(nv[:, 2]) < .2 * np.linalg.norm(nv, axis=1)) & (t[..., 2].mean(1) > 10.6)
            if s.any(): u = m['uv'][m['tri']][s].astype(float); e = ar_.setdefault(m['tex'], [0, []]); e[0] += np.linalg.norm(nv[s], axis=1).sum(); e[1] += (np.linalg.norm(t[s][:, 1] - t[s][:, 0], axis=1) / (np.linalg.norm(u[:, 1] - u[:, 0], axis=1) + 1e-6)).tolist()
        AZJ = max(ar_, key=lambda k: ar_[k][0]); RAZ = float(np.median(ar_[AZJ][1])); print('  azulejo', AZJ, round(RAZ, 2), 'm')
        def saida_(o, d, meia, alt, n, fura):
            o, d = np.array(o, float), np.array([*d, 0.]); l = np.array([-d[1], d[0], 0.]); z = np.array([0, 0, 1.]); pt = lambda a, b, c: o + d * a + l * b + z * c; dg, sb = .3, .18; ini_, fim_ = .35, .35 + n * dg; topo = n * sb; pat = fim_ + 1.5; Q = []
            if fura:
                pl = [(l, l @ o + meia), (-l, -(l @ o) + meia), (d, d @ o + pat), (-d, -(d @ o) + .55), (-z, -(o[2] + .05)), (z - d * sb / dg, o[2] + alt - (sb / dg) * (d @ o)), (d * sb / dg - z, -(o[2] - .1) + (sb / dg) * (d @ o - 0) - (sb / dg) * 0)]
                for m in ms: corta_(m, pl[:6])
            def q(a, b, c, e, tex, rep=2.0): Q.append((np.array([a, b, c, e]), tex, rep))
            q(pt(-.05, -meia, 0), pt(-.05, meia, 0), pt(ini_, meia, 0), pt(ini_, -meia, 0), 'mo_sl_projectslabs01')
            for k in range(n):
                a, h = ini_ + k * dg, k * sb; q(pt(a, -meia, h), pt(a, meia, h), pt(a, meia, h + sb), pt(a, -meia, h + sb), 'ws_metaledgedsteps1', 1.0); q(pt(a, -meia, h + sb), pt(a, meia, h + sb), pt(a + dg, meia, h + sb), pt(a + dg, -meia, h + sb), 'ws_metaledgedsteps1', 1.0)
            q(pt(fim_, -meia, topo), pt(fim_, meia, topo), pt(pat, meia, topo), pt(pat, -meia, topo), 'mo_sl_projectslabs01')
            for s in (-meia, meia):
                q(pt(-.05, s, -.1), pt(ini_, s, -.1), pt(ini_, s, alt), pt(-.05, s, alt), AZJ, RAZ); q(pt(ini_, s, -.1), pt(fim_, s, topo - .1), pt(fim_, s, topo + alt), pt(ini_, s, alt), AZJ, RAZ); q(pt(fim_, s, topo - .1), pt(pat, s, topo - .1), pt(pat, s, topo + alt), pt(fim_, s, topo + alt), AZJ, RAZ)
                c = s - np.sign(s) * .1; q(pt(ini_, c, .92), pt(fim_, c, topo + .92), pt(fim_, c, topo + .98), pt(ini_, c, .98), '#c_70_72_76'); q(pt(ini_, c, .98), pt(fim_, c, topo + .98), pt(fim_, s, topo + .98), pt(ini_, s, .98), '#c_120_122_128')  # corrimao
            q(pt(-.05, -meia, alt), pt(-.05, meia, alt), pt(ini_, meia, alt), pt(ini_, -meia, alt), 'ws_concrete5'); q(pt(ini_, -meia, alt), pt(ini_, meia, alt), pt(fim_, meia, topo + alt), pt(fim_, -meia, topo + alt), 'ws_concrete5'); q(pt(fim_, -meia, topo + alt), pt(fim_, meia, topo + alt), pt(pat, meia, topo + alt), pt(pat, -meia, topo + alt), 'ws_concrete5')
            for k, c_ in enumerate(((150, 158, 162), (186, 204, 218), (204, 224, 240), (222, 236, 248))): h0_, h1_ = topo - .1 + (alt + .1) * k / 4, topo - .1 + (alt + .1) * (k + 1) / 4; q(pt(pat, -meia, h0_), pt(pat, meia, h0_), pt(pat, meia, h1_), pt(pat, -meia, h1_), '#c_%d_%d_%d' % c_)  # o dia la fora
            porT = {}
            for p4, tex, r_ in Q:
                L1, L2 = np.linalg.norm(p4[1] - p4[0]), np.linalg.norm(p4[3] - p4[0]); porT.setdefault(tex, []).append((p4, np.array([[0, 0], [L1 / r_, 0], [L1 / r_, L2 / r_], [0, L2 / r_]]) if tex != 'ws_metaledgedsteps1' else np.array([[0, 0], [L1 / r_, 0], [L1 / r_, 1], [0, 1]])))
            for tex, v in porT.items():
                k_ = np.arange(len(v))[:, None] * 4; m = dict(pos=np.concatenate([a for a, _ in v]).astype('f4'), uv=np.concatenate([b for _, b in v]).astype('f4'), tri=np.concatenate([k_ + f for f in ([[0, 1, 2]], [[0, 2, 3]], [[0, 2, 1]], [[0, 3, 2]])]), tex=tex, shader='gta_default', nome='metro_stair_rua'); ms.append(m); grupos.append([m])
            SAIDAS_M.append(pt(pat - .7, 0, topo)); print('  saida da estacao em', SAIDAS_M[-1].round(2))
        # manchas de sujeira viravam placas cinza lisas no piso, na parede e no teto: recebem o material que mais aparece em volta, no mesmo tamanho
        inf_ = []
        for m in ms:
            if str(m['tex'])[0] == '#' or m['tex'] not in TEX or re.search('cable|pipe|rail|lamp|light|step|sign|metal|wood', m['tex']): continue
            t = m['pos'][m['tri']].astype(float); u = m['uv'][m['tri']].astype(float); nv = np.cross(t[:, 1] - t[:, 0], t[:, 2] - t[:, 0]); ar = np.linalg.norm(nv, axis=1) / 2 + 1e-9; nz = nv[:, 2] / ar / 2; ce_ = t.mean(1); e_ = np.linalg.norm(t[:, 1] - t[:, 0], axis=1) / (np.linalg.norm(u[:, 1] - u[:, 0], axis=1) + 1e-6)
            for q_ in range(3):
                for lado_ in (0, 1):
                    s = ((nz > .7) if q_ == 0 else (np.abs(nz) < .3) if q_ == 1 else (nz < -.7)) & ((ce_[:, 1] < -4) == (lado_ == 0))
                    if s.any(): inf_.append((q_, lado_, m['tex'], ar[s].sum(), float(np.median(e_[s]))))
        DOM = {}
        for q_ in range(3):
            for lado_ in (0, 1):
                so_ = {}
                for a in inf_:
                    if a[:2] == (q_, lado_): v = so_.setdefault(a[2], [0, 0]); v[0] += a[3]; v[1] += a[3] * min(a[4], 8)
                if so_: x = max(so_, key=lambda k: so_[k][0]); DOM[q_, lado_] = (x, so_[x][1] / so_[x][0])
        print('  materiais dominantes', DOM); nov_ = []
        for g_ in grupos:
            for m in list(g_):
                if m['tex'] != '#liso': continue
                t = m['pos'][m['tri']].astype(float); nv = np.cross(t[:, 1] - t[:, 0], t[:, 2] - t[:, 0]); nz = nv[:, 2] / (np.linalg.norm(nv, axis=1) + 1e-9); ce_ = t.mean(1); cl_ = np.where(nz > .5, 0, np.where(nz < -.5, 2, 1)); la_ = (ce_[:, 1] >= -4).astype(int); fz = []
                for q_ in range(3):
                    for lado_ in (0, 1):
                        s = (cl_ == q_) & (la_ == lado_)
                        if not s.any() or (q_, lado_) not in DOM: continue
                        p3 = t[s].reshape(-1, 3); tx_, r_ = DOM[q_, lado_]; hx_ = np.repeat(np.abs(nv[s][:, 0]) > np.abs(nv[s][:, 1]), 3); uv_ = np.column_stack([p3[:, 0], p3[:, 1]]) if q_ != 1 else np.column_stack([np.where(hx_, p3[:, 1], p3[:, 0]), -p3[:, 2]])
                        fz.append(dict(pos=p3.astype('f4'), uv=(uv_ / r_).astype('f4'), tri=np.arange(len(p3)).reshape(-1, 3), tex=tx_, shader='gta_default', nome=m['nome']))
                print('  mancha', m['nome'], len(t), [(x['tex'], len(x['tri'])) for x in fz]); g_[:] = [x for x in g_ if x is not m] + fz; ms[:] = [x for x in ms if x is not m] + fz
        # dos dois lados do pe da escada da rua sobrava um vao preto: fecha com o azulejo
        for a_, b_ in (((-8.85, -45.6), (-8.88, -46.28)), ((-8.85, -49.7), (-7.94, -49.67))):
            L_ = np.hypot(b_[0] - a_[0], b_[1] - a_[1]); q_ = np.array([(*a_, 10.2), (*b_, 10.2), (*b_, 15.2), (*a_, 15.2)]); m = dict(pos=q_.astype('f4'), uv=np.array([[0, 0], [L_ / RAZ, 0], [L_ / RAZ, -5 / RAZ], [0, -5 / RAZ]], 'f4'), tri=np.array([[0, 1, 2], [0, 2, 3], [0, 2, 1], [0, 3, 2]]), tex=AZJ, shader='gta_default', nome='metro_tampa'); ms.append(m); grupos.append([m])
        saida_((-9.3, 9.68, 3.25), (0, -1), 1.75, 2.35, 15, True); saida_((11.1, 9.68, 3.25), (0, -1), 1.75, 2.35, 15, True); saida_((-8.9, -47.65, 12.05), (-1, 0), 2.05, 2.57, 14, False)
    if chave_ == 'metro' and os.environ.get('METRO_NOVO'):
        for g_ in metro_novo(): ms.extend(g_); grupos.append(g_)
    if chave_ in ('gunchinatown', 'gunshop') and ms:  # as armas a venda, deitadas em cima das mesas (no jogo o script as poe; aqui viram parte da sala)
        WI_ = rage.Img(os.path.join(g, 'pc', 'models', 'cdimages', 'weapons.img'), K)
        for x_ in WI_.itens:
            if x_.endswith('.wtd'):
                try: TEX.update({a_: b_ for a_, b_ in rage.texturas(rage.Rsc(WI_.ler(x_))).items() if a_ not in TEX})
                except Exception: pass
        cel_ = {}
        for m in ms:
            if not re.search('guntables|gunchinafurn', m['nome']): continue
            t_ = m['pos'][m['tri']].astype(float); nv_ = np.cross(t_[:, 1] - t_[:, 0], t_[:, 2] - t_[:, 0]); ar_ = np.linalg.norm(nv_, axis=1) + 1e-9; c_ = t_.mean(1)
            for k_ in np.flatnonzero((nv_[:, 2] / ar_ > .97) & (c_[:, 2] > .62) & (c_[:, 2] < 1.1)):
                lo_, hi_ = t_[k_].min(0), t_[k_].max(0)
                for xx in np.arange(lo_[0], hi_[0] + .01, .1):
                    for yy in np.arange(lo_[1], hi_[1] + .01, .1): cel_[(round(xx, 1), round(yy, 1))] = max(cel_.get((round(xx, 1), round(yy, 1)), 0), c_[k_, 2])
        livre_ = [k_ for k_ in cel_ if all((k_[0] + a, k_[1] + b) in cel_ and abs(cel_[(k_[0] + a, k_[1] + b)] - cel_[k_]) < .03 for a in (-.3, 0, .3) for b in (-.2, 0, .2))]  # tampo com folga de 30 x 20 cm
        livre_.sort(key=lambda k_: (round(k_[0] / .9), k_[1])); poe_ = []
        for k_ in livre_:
            if all(np.hypot(k_[0] - q[0], k_[1] - q[1]) > .75 for q in poe_): poe_.append(k_)
        ARMAS_ = ['w_ak47', 'w_glock', 'w_pumpshot', 'w_uzi', 'w_m4', 'w_eagle', 'w_mp5', 'w_psg1', 'w_shotgun', 'w_grenade', 'w_rifle']
        for i_, k_ in enumerate(poe_[:14]):
            n = ARMAS_[i_ % len(ARMAS_)]; D_ = rage.drawable(rage.Rsc(WI_.ler(n + '.wdr')), 0); a_ = (i_ * 2.1) % 6.283
            Rz_ = np.array([[np.cos(a_), -np.sin(a_), 0], [np.sin(a_), np.cos(a_), 0], [0, 0, 1]]); R_ = Rz_ @ np.array([[1, 0, 0], [0, 0, -1], [0, 1, 0.]])  # deitada de lado: o eixo fino (y) vira a altura
            ps_ = [m['pos'] @ R_.T for m in D_['lods'][0] if m['tex'] != 'icon']; z0_ = min(p[:, 2].min() for p in ps_) if ps_ else 0; grupo = []
            for m in D_['lods'][0]:
                if m['tex'] == 'icon' or not len(m['tri']): continue
                ms.append(dict(m, pos=(m['pos'] @ R_.T + [k_[0], k_[1], cel_[k_] - z0_ + .005]).astype('f4'), nome=n)); grupo.append(ms[-1])
            if grupo: grupos.append(grupo)
        print('  armas nas mesas:', len(poe_[:14]), 'de', len(livre_), 'lugares')
    if chave_ in ('rus_retail_18x13', 'cloth_retail_14x10') and ms and NAV:  # o piso dessas lojas e do predio de fora, nao da sala: um piso liso do tamanho dela
        P_ = np.concatenate([m['pos'] for m in ms]); P_ = P_[P_[:, 2] < 3]; a_, b_ = P_.min(0), P_.max(0); a_ = np.percentile(P_, 2, axis=0); b_ = np.percentile(P_, 98, axis=0); e_ = np.array(NAV[chave_][0][:2], float); a_[:2] = np.minimum(a_[:2], e_ - .8); b_[:2] = np.maximum(b_[:2], e_ + .8)  # cobre tambem a entrada
        xs_ = np.linspace(a_[0], b_[0], max(2, int((b_[0] - a_[0]) / .5) + 1)); ys_ = np.linspace(a_[1], b_[1], max(2, int((b_[1] - a_[1]) / .5) + 1)); gx_, gy_ = np.meshgrid(xs_, ys_)  # placas de 0,5 m: o mapa de piso amostra cada triangulo
        pf_ = np.column_stack([gx_.ravel(), gy_.ravel(), np.full(gx_.size, -.03)]).astype('f4');  # 3 cm abaixo: onde houver piso de verdade, ele fica por cima (sem briga na tela)
        uf_ = (pf_[:, :2] - a_[:2]) / 2; nx_ = len(xs_); tf_ = []
        for j_ in range(len(ys_) - 1):
            for i_ in range(nx_ - 1): q_ = j_ * nx_ + i_; tf_ += [[q_, q_ + 1, q_ + nx_ + 1], [q_, q_ + nx_ + 1, q_ + nx_]]
        m_ = dict(pos=pf_, uv=uf_.astype('f4'), uv2=None, cor=None, tri=np.array(tf_, 'u2'), tex='#liso', shader='gta_default', nome='piso_loja'); ms.append(m_); grupos.append([m_]); print('  piso acrescentado', a_[:2], b_[:2])
    if chave_ == 'cloth_retail_corn' and NAV:  # as duas portas da esquina abriam para o ceu: porta de vidro fosco (os cantos sao os portais do MLO)
        for Q_ in (((5.85, -3.27), (5.85, -4.97)), ((1.32, -9.37), (-.38, -9.37))):
            (x0_, y0_), (x1_, y1_) = Q_; pv_ = np.array([[x0_, y0_, -.1], [x0_, y0_, 2.6], [x1_, y1_, 2.6], [x1_, y1_, -.1]], 'f4'); uv_ = np.array([[0, 1], [0, 0], [1, 0], [1, 1]], 'f4')
            m_ = dict(pos=pv_, uv=uv_, uv2=None, cor=None, tri=np.array([[0, 1, 2], [0, 2, 3], [0, 2, 1], [0, 3, 2]], 'u2'), tex='#fosco', shader='glass', nome='porta_vidro'); ms.append(m_); grupos.append([m_])
    if chave_ == 'irishbargen2' and NAV:  # o vao da porta da esquina dava para o ceu: porta de madeira com vidro fosco em cima
        a_, b_ = np.array([-1.32, -.50]), np.array([-.08, -1.74])
        for i in range(2):
            for j in range(4):
                p0_, p1_ = a_ + (b_ - a_) * i / 2, a_ + (b_ - a_) * (i + 1) / 2; z0_, z1_ = -.12 + .69 * j, .57 + .69 * j
                for q_, c_ in ((0, '#c_44_30_22'), (.07, '#c_70_46_30' if j < 2 or j == 3 else '#c_150_140_104')):
                    f_ = np.array([.707, .707]) * q_ * .3; e_ = (p1_ - p0_) / np.hypot(*(p1_ - p0_)) * q_; u0_, u1_ = p0_ + e_ + f_, p1_ - e_ + f_
                    pv_ = np.array([[*u0_, z0_ + q_], [*u0_, z1_ - q_], [*u1_, z1_ - q_], [*u1_, z0_ + q_]], 'f4'); m_ = dict(pos=pv_, uv=np.zeros((4, 2), 'f4'), uv2=None, cor=None, tri=np.array([[0, 1, 2], [0, 2, 3], [0, 2, 1], [0, 3, 2]], 'u2'), tex=c_, shader='gta_default', nome='porta_pub'); ms.append(m_); grupos.append([m_])
    if chave_ == 'e1_lost' and NAV:  # NAV vazio = extra.py, que nao leva os remendos das salas. a escada dos fundos subia para os andares que ficaram fora: parede com porta de madeira
        for x0_, x1_, z0_, z1_, y_, c_ in [(-3.2 + .8 * i, -2.4 + .8 * i, -.25 + 1.0 * j, .75 + 1.0 * j, -14.15, '#c_74_64_56') for i in range(5) for j in range(5)] + [(-2.1, -1.1, -.2 + .75 * j, .55 + .75 * j, -14.11, '#c_52_34_24') for j in range(3)]:
            pv_ = np.array([[x0_, y_, z0_], [x0_, y_, z1_], [x1_, y_, z1_], [x1_, y_, z0_]], 'f4'); m_ = dict(pos=pv_, uv=np.zeros((4, 2), 'f4'), uv2=None, cor=None, tri=np.array([[0, 1, 2], [0, 2, 3], [0, 2, 1], [0, 3, 2]], 'u2'), tex=c_, shader='gta_default', nome='parede_fundos'); ms.append(m_); grupos.append([m_])
    COB = None
    if NC: grupos, COB = visiveis(grupos, NC); ms = [m for g_ in grupos for m in g_]
    procura({m['tex'] for m in ms}); lista = [faz(chave_, grupos, alvo_)]
    if chave_ in NAV: NAV[chave_] += ([(np.array([float(v) for v in o[1:4]]), o[0].lower()) for o in objs], [(m['pos'], m['tri']) for m in ms])
    for e_ in extras:
        if e_ == '#bolas':  # bilhar: 8 esferas de 2,8 cm, uma peca por bola, na cor de cada uma
            CB_ = ((240, 240, 235), (230, 200, 30), (30, 60, 200), (210, 40, 40), (110, 30, 150), (240, 120, 20), (30, 140, 60), (25, 25, 25)); gs_ = []
            u_, v_ = np.meshgrid(np.linspace(0, np.pi, 6), np.linspace(0, 2 * np.pi, 9)); P_ = np.column_stack([(np.sin(u_) * np.cos(v_)).ravel(), (np.sin(u_) * np.sin(v_)).ravel(), np.cos(u_).ravel()]) * .028; T_ = []
            for j_ in range(8):
                for i_ in range(5): a = j_ * 6 + i_; T_ += [[a, a + 1, a + 7], [a, a + 7, a + 6]]
            for r_, g_, b_ in CB_: gs_.append([dict(pos=P_.astype('f4'), uv=np.zeros((len(P_), 2), 'f4'), uv2=None, cor=np.full((len(P_), 4), 255, 'u1'), tri=np.array(T_, 'u2'), tex=f'#c_{r_}_{g_}_{b_}', shader='gta_default', nome='bola')])
            lista.append(faz(e_, gs_, 90 * 8)); continue
        L = abre(e_)
        lista.append(faz(e_, [[m for m in L[0] if len(m['tri'])]], 90))
    info.append(lista)
bl = os.path.abspath(os.path.join(os.path.dirname(sys.executable), '..', '..', '..', 'blender.exe'))
with tempfile.TemporaryDirectory() as tmp:
    if os.environ.get('SCREENS'):  # x, altura, -y, como a malha da sala
        W = [(k, q) for k in sorted(SCREENS) for q in SCREENS[k]]; e_ = lambda a: (a[0], a[2], -a[1]); open(os.path.join(saida, 'SCREENS.DAT'), 'wb').write(struct.pack('<I12x', len(W)) + b''.join(struct.pack('<12f2h', *e_(q[0:3]), *e_(q[3:6]), *e_(q[6:9]), *e_(q[9:12]), k, q[12]) for k, q in W)); print('SCREENS.DAT', len(W), 'telas'); os._exit(0)
    s_ = os.path.join(tmp, 'redutor.py'); open(s_, 'w').write(REDUTOR); L_ = []; M = {}; q_ = sorted({x.split('|')[0] for x in ent}, key=lambda q: -len(ent[f'{q}|t'])); NB = max(1, min(8, (os.cpu_count() or 4) // 2, len(q_)))
    for n_ in range(NB):  # varios Blenders ao mesmo tempo; cada peca e reduzida sozinha
        g_ = set(q_[n_::NB]); a_, b_ = (os.path.join(tmp, f'{x}{n_}.npz') for x in ('in', 'out')); np.savez(a_, **{x: v for x, v in ent.items() if x.split('|')[0] in g_}); L_.append((subprocess.Popen([bl, '-b', '--factory-startup', '-P', s_, '--', a_, b_], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL), b_))
    for pr_, b_ in L_:
        pr_.wait()
        if not os.path.exists(b_): sys.exit('o Blender nao reduziu os interiores')
        with np.load(b_) as z: M.update({x: z[x] for x in z.files})
def divide(P, U, T, F_, lado=7.0):
    """Lados curtos o bastante para a luz por vertice; o recorte perto da camera e feito no jogo."""
    P, U = list(P), list(U); T = [[*x, f_] for x, f_ in zip(T, F_)]; meio = {}
    while True:
        novo, mudou = [], False
        for a, b, c, m, f_ in T:
            d = [np.linalg.norm(np.subtract(P[x], P[y])) for x, y in ((a, b), (b, c), (c, a))]; j = int(np.argmax(d))
            if d[j] <= lado: novo.append([a, b, c, m, f_]); continue
            x, y, z_ = [(a, b, c), (b, c, a), (c, a, b)][j]; kk = (min(x, y), max(x, y))
            if kk not in meio: meio[kk] = len(P); P.append((np.array(P[x]) + P[y]) / 2); U.append((np.array(U[x]) + U[y]) / 2)
            h = meio[kk]; novo += [[x, h, z_, m, f_], [h, y, z_, m, f_]]; mudou = True
        T = novo
        if not mudou: return np.array(P), np.array(U), np.array(T)
TX = []
def reune(k, partes_):  # uv: the shared reducer now returns two maps side by side (the second is the dirt of the cars); the rooms take the first
    P, U, T, F_, n = [], [], [], [], 0
    for q in partes_:
        if f'{q}|p' not in M or not len(M[f'{q}|t']): continue
        P.append(M[f'{q}|p']); U.append(M[f'{q}|uv'][:, :2]); t = M[f'{q}|t'].copy(); t[:, :3] += n; T.append(t); n += len(P[-1]); F_.append(np.full(len(t), MIUDO[q]))
    M.update({f'{k}|p': np.concatenate(P), f'{k}|uv': np.concatenate(U), f'{k}|t': np.concatenate(T), f'{k}|f': np.concatenate(F_)})
def pedacos(k, mats, sala):
    base_ = len(TX)
    T0 = M[f'{k}|t']
    for im, (tipo, v) in enumerate(mats):
        area = (T0[:, 3] == im).sum()
        lado = (128 if area > len(T0) / 400 else 64) if tipo == 'tex' else 64 if tipo == 'fosco' else 128 if tipo == 'aco' else 16
        if not sala: lado = 32
        if tipo == 'fosco':  # vidro jateado e sujo: claro, com manchas largas e escorridos
            rg_ = np.random.default_rng(5); g_ = np.zeros((64, 64))
            for q_, p_ in ((4, 9), (8, 6), (32, 3)): b_ = rg_.normal(size=(q_, q_)); g_ += np.kron(b_, np.ones((64 // q_, 64 // q_))) * p_
            for _ in range(5): g_ = (g_ + np.roll(g_, 1, 0) + np.roll(g_, -1, 0) + np.roll(g_, 1, 1) + np.roll(g_, -1, 1)) / 5
            g_ += np.repeat(rg_.normal(size=(1, 64)), 64, 0) * 3; a = np.zeros((64, 64, 4), 'u1'); a[..., :3] = (np.array([150, 160, 160]) + g_[..., None] * [1.4, 1.35, 1.2]).clip(90, 200)
        elif tipo == 'aco':  # inox encardido: frisos embaixo, escorridos do teto, ferrugem e fuligem no pe, duas pichacoes
            rg_ = np.random.default_rng(11); Y_, X_ = np.mgrid[0:128, 0:128] / 128.; g_ = np.full((128, 128), 138.)
            for q_, p_ in ((4, 9), (16, 7), (32, 4)): b_ = np.kron(rg_.normal(size=(q_, q_)), np.ones((128 // q_, 128 // q_))) * p_; b_ = sum(np.roll(b_, (i, j), (0, 1)) for i in range(-3, 4) for j in range(-3, 4)) / 49; g_ += b_ * 1.6
            esc_ = np.convolve(np.concatenate([rg_.gamma(1.1, 1, 128)] * 3), [.25, .5, .25], 'same')[128:256]; g_ -= esc_[None] * 15 * np.clip(1.15 - Y_ * 1.1, 0, 1); g_ -= 26 * np.clip((Y_ - .62) / .38, 0, 1) ** 1.2 + 24 * (Y_ < .07)
            fr_ = (Y_ > .60) & (Y_ < .93); g_ += np.where(fr_, np.where((Y_ * 128).astype(int) % 5 == 0, -24, np.where((Y_ * 128).astype(int) % 5 == 1, 12, 0)), 0); g_[np.abs(Y_ - .585) < .008] -= 30
            fer_ = np.clip((Y_ - .72) / .28, 0, 1) * np.clip(esc_[None] / 1.6, .25, 1.3); a = np.zeros((128, 128, 4), 'u1'); c3 = g_[..., None] * np.array([1, 1.005, .985]) - fer_[..., None] * np.array([4, 24, 38])
            for x0_, y0_, c_, sem_ in ((.10, .47, (58, 62, 92), 1), (.60, .53, (112, 44, 40), 2)):  # assinaturas de spray, gastas
                r2 = np.random.default_rng(sem_); t_ = np.linspace(0, 1, 260); xx = x0_ + t_ * .24 + .018 * np.sin(t_ * 41 + sem_); yy = y0_ + .045 * np.sin(t_ * 29 + sem_ * 2) + .02 * np.sin(t_ * 57)
                for x, y in zip(xx, yy): m2 = ((X_ - x) ** 2 + (Y_ - y) ** 2) < .0075 ** 2; c3[m2] = c3[m2] * .35 + np.array(c_) * .65
            a[..., :3] = c3.clip(18, 190)
        elif tipo != 'tex':
            a = np.zeros((lado, lado, 4), 'u1'); a[..., :3] = {'cj_bowling_pin': (242, 240, 232), 'cj_bowling_ball3': (34, 48, 150)}.get(k, v)
        else:
            a = rage.decodifica(*v[:3], v[4], 256, v[3])
            if min(a.shape[:2]) < lado or ((a[..., 3] < 30).mean() > .9): a = a[np.arange(lado) * a.shape[0] // lado][:, np.arange(lado) * a.shape[1] // lado]  # menor que o alvo, ou quase toda transparente (neon): a media com alfa daria preto
            else: a = X.encolhe(a, lado, lado)
            if a.shape[2] == 3: a = np.concatenate([a, np.full((lado, lado, 1), 255, 'u1')], 2)
            a = a.copy()
        nome_ = next((x for x in CORTE if tipo == 'tex' and TEX.get(x) is v), None); furo_ = a[..., 3] < 90; recorta_ = nome_ is not None and .03 < furo_.mean() < .985; a[..., 3] = np.where(furo_, 0, 255) if recorta_ else 255
        with np.errstate(all='ignore'): at = a if len(np.unique(a.reshape(-1, 4), axis=0)) <= 16 else X.paleta(np.clip(a.astype('i4') + np.random.default_rng(1).integers(-1, 2, a.shape), 0, 255).astype('u1'), 16)[0]
        cores, ix = np.unique(at.reshape(-1, 4), axis=0, return_inverse=True); ix = ix.reshape(lado, lado).astype('u1')
        pal = np.zeros((16, 4), 'u1'); pal[:len(cores)] = cores; pal[:, 3] = np.where(pal[:, 3] < 128, 0, 128) if recorta_ else 128
        t_ = struct.pack('<4H8x', 0, lado, lado, 0) + pal.tobytes() + (ix[:, ::2] | ix[:, 1::2] << 4).tobytes(); TX.append(t_ + b'\0' * (-len(t_) % 16))
    P, U, T = (M[f'{k}|' + y] for y in ('p', 'uv', 't'))
    F_ = M[f'{k}|f']
    if k == 'metro' and 'tl_sub_cable_black' in TEX:  # fio que a reducao achatou numa placa preta atravessada na parede: sai (o leito dos trilhos usa o mesmo material e fica)
        cb_ = [i for i, (tp_, v_) in enumerate(mats) if tp_ == 'tex' and v_ is TEX['tl_sub_cable_black']]; ar_ = np.linalg.norm(np.cross(P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]]), axis=1) / 2; ru_ = np.isin(T[:, 3], cb_) & (ar_ > .06) & (P[T[:, :3]][..., 2].min(1) > -1); print('  placas de fio fora', int(ru_.sum())); T, F_ = T[~ru_], F_[~ru_]
    r_ = pedacos_geo(k, P, U, T, base_, sala, F_); print('  texturas', len(mats)); return r_
def malha_vu(k, P, U, T, base_, S):
    """Sala no formato de malha da cidade (o de MUNDO*.DAT, desenhado pela VU1): partes por textura, lotes de 26 triangulos vizinhos. x, altura, -y."""
    W = np.column_stack([P[:, 0], P[:, 2], -P[:, 1]]); y0 = float(np.floor(W[:, 1].min())); q = np.column_stack([W[:, 0] * 512, (W[:, 1] - y0) * 128, W[:, 2] * 512]).round().clip(-32767, 32767).astype('i2')
    luz_ = np.clip(np.round(S * 16), 6, 18).astype('u2'); cor = (luz_ | luz_ << 5 | luz_ << 10 | 0x8000).astype('<u2'); ce = W[T[:, :3]].mean(1); cel = np.floor(ce / [2.5, 2.5, 2.5]).astype(int)
    q2 = None
    if k in ('platypus', 'cena32'):  # 167 m nao cabem em 16 bits: a metade da proa vai recuada 100 m e com a marca 1; o motor a devolve ao lugar
        proa = W[T[:, :3]][..., 2].mean(1) < -57; T = T.copy(); T[proa, 4] += 2; q2 = np.column_stack([W[:, 0] * 512, (W[:, 1] - y0) * 128, (W[:, 2] + 100) * 512]).round().clip(-32767, 32767).astype('i2')
    T = T[np.lexsort((cel[:, 1], cel[:, 2], cel[:, 0], T[:, 3], T[:, 4]))]; Pa, Lo, Da, nd = [], [], [], 0
    pad = lambda b: b + b'\0' * (-len(b) % 16)
    for mi in sorted({(int(a), int(b)) for a, b in T[:, [4, 3]]}):
        t = T[(T[:, 4] == mi[0]) & (T[:, 3] == mi[1])]; uv = U[t[:, :3]].reshape(-1, 2); base_uv = np.floor(uv.reshape(-1, 3, 2).min(1)); uv = (uv.reshape(-1, 3, 2) - base_uv[:, None]).reshape(-1, 2); esc = max(float(np.abs(uv).max()), 1e-3) / 32000; l0 = len(Lo)
        for i in range(0, len(t), 26):
            v = t[i:i + 26, :3].ravel(); p_ = (q2 if mi[0] & 2 else q)[v]; lo_, hi_ = p_.min(0).astype(float), p_.max(0).astype(float); Lo.append((*((lo_ + hi_) / 2), *((hi_ - lo_) / 2 + 1), nd, len(v)))
            b = pad(np.column_stack([p_, np.zeros(len(v), 'i2')]).astype('<i2').tobytes()) + pad(np.round(uv[i * 3:i * 3 + len(v)] / esc).astype('<i2').tobytes()) + pad(cor[v].tobytes()) * 2; Da.append(b); nd += len(b)
        Pa.append((base_ + mi[1], (128 if mi[0] & 1 else 0) | mi[0] >> 1, l0, len(Lo) - l0, esc))
    cab_ = 16 * len(Pa) + 32 * len(Lo); m = b''.join(struct.pack('<2H2If', *p_) for p_ in Pa) + b''.join(struct.pack('<6f2I', *l[:6], l[6] + cab_, l[7]) for l in Lo) + b''.join(Da)
    print(k, len(T), 'triangulos', len(Pa), 'partes', len(Lo), 'lotes'); return struct.pack('<3If16x', len(m), len(Pa), len(Lo), y0) + m
def pedacos_geo(k, P, U, T, base_, sala, F_):
    if sala and NC >= 38:  # finer mesh for the light, only while the room fits in the memory of the PS2 (about 55 bytes a triangle)
        for lado_ in (1.7, 2.2, 2.8, 3.5, 4.2, 5.5, 7.0):
            r_ = divide(P, U, T, F_, lado_)
            if len(r_[2]) <= 52000: break
        P, U, T = r_; print('  mesh of', lado_, 'm,', len(T), 'triangles')
    elif sala: P, U, T = divide(P, U, T, F_, 4.8 if k == 'metro' else 9.0 if k in ('platypus', 'cena32') else 1.3 if k == 'cena34' else 4.2 if NC else 7.0)  # metro: malha mais fina para a luz das lampadas desenhar pocas no piso e na parede
    else: T = np.column_stack([T, F_])
    # luz simples assada: teto mais escuro, paredes com lados diferentes e sombra junto do piso
    N = np.cross(P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]]); a_ = np.linalg.norm(N, axis=1) + 1e-9; N /= a_[:, None]
    f_ = .80 + .15 * np.abs(N[:, 2]) + .07 * np.abs(N[:, 0]); S, W_ = np.zeros(len(P)), np.zeros(len(P))
    for j in range(3): np.add.at(S, T[:, j], f_ * a_); np.add.at(W_, T[:, j], a_)
    S /= np.maximum(W_, 1e-9)
    if sala: h_ = P[:, 2] - np.percentile(P[:, 2], 2); S *= .86 + .14 * np.clip(h_ / 1.1, 0, 1); S[np.abs(h_) < .06] = .93
    if k == 'metro':  # a claridade da rua desce pelas escadas
        for s_ in SAIDAS_M: S = S + .32 * np.exp(-(((P - s_ - [0, 0, 1]) ** 2).sum(1)) / 22)
    if sala: return 0, malha_vu(k, P, U, T, base_, S)
    # por regiao da sala (o jogo so desenha as que a camera ve) e, dentro dela, por textura
    ce = np.floor(P[T[:, :3]].mean(1)[:, :2] / 6.5).astype(int) if sala else np.column_stack([T[:, 3], T[:, 3]]) if k == '#bolas' else np.zeros((len(T), 2), int)  # bolas de bilhar: uma peca por cor (por bola)
    ce = np.column_stack([T[:, 4], ce])  # miudos em pedacos proprios: somem de longe
    _, reg = np.unique(ce, axis=0, return_inverse=True); reg = reg.ravel(); T = T[np.lexsort((T[:, 3], reg))]; reg = np.sort(reg)
    partes = [p_[i:i + 1500] for r_ in range(reg.max() + 1) for p_ in [T[reg == r_]] for i in range(0, len(p_), 1500)]
    b_ = b''
    for S_ in partes:
        us, inv = np.unique(S_[:, :3], return_inverse=True); Tp = np.column_stack([inv.reshape(-1, 3), S_[:, 3]]); miudo_ = int(S_[0, 4] and sala)
        Tp[:, 3] += base_; Pp = P[us]
        b = struct.pack('<4I', len(Pp), len(Tp), 0, miudo_) + np.column_stack([Pp, U[us], np.clip(S[us], .5, 1.05)]).astype('<f4').tobytes() + Tp.astype('<u2').tobytes()
        b += b'\0' * (-len(b) % 16)
        b_ += b
    print(k, len(T), 'triangulos', len(partes), 'pedacos', 'caixa', P.min(0).round(2), P.max(0).round(2))
    return len(partes), b_
for n_, lista in enumerate(info):
    if lista is None: continue
    TX.clear(); ps = [pedacos(k, mats, j == 0) for j, (k, mats, pt_) in enumerate(lista) if reune(k, pt_) is None]
    out = struct.pack('<8I', *([len(ps)] + [x[0] for x in ps] + [0] * (6 - len(ps)) + [len(TX)])) + b''.join(TX) + b''.join(x[1] for x in ps)
    open(os.path.join(saida, f'INT{n_}.DAT'), 'wb').write(out); print(f'INT{n_}.DAT {len(out) // 1024} KB')
if NC or SO_ == 'banca': sys.exit(0)  # sala de cena nao tem mapa de piso
# ---- mapa de piso: inunda a partir da entrada, subindo degraus de ate 25 cm, onde cabe uma pessoa em pe
import math
lugares = {}
for _, i_ in todos:
    for n_ in i_.itens:
        if not n_.endswith('.wpl'): continue
        d_ = i_.ler(n_)
        for o_ in range(0, len(d_) - 48, 4):
            h_ = struct.unpack_from('<I', d_, o_ + 28)[0]
            for k_ in NAV:
                if h_ == rage.jenkins(k_):
                    v_ = struct.unpack_from('<7f', d_, o_)
                    if all(abs(x) < 4000 for x in v_) and abs(sum(x * x for x in v_[3:]) - 1) < .05: lugares.setdefault(k_, []).append(v_)
def nav(n_, malhas, ini, poi, portas, alto_min=.35, desce=.5, outra=None):
    cel = .2; A = []
    for p_, t_ in malhas:
        a, b, c = (p_[t_[:, j]].astype(float) for j in range(3)); nrm = np.cross(b - a, c - a); ar = np.linalg.norm(nrm, axis=1) / 2; plano = np.abs(nrm[:, 2]) > 1.2 * ar
        lado_ = np.maximum(np.maximum(np.linalg.norm(b - a, axis=1), np.linalg.norm(c - b, axis=1)), np.linalg.norm(a - c, axis=1)); ns = np.clip(np.ceil(lado_ / (cel * .6)), 1, 60).astype(int)
        for q in np.unique(ns):
            s_ = ns == q; u_, v_ = np.meshgrid(np.arange(q + 1) / q, np.arange(q + 1) / q); k_ = (u_ + v_) <= 1.0001; u_, v_ = u_[k_][None, :, None], v_[k_][None, :, None]
            pts_ = a[s_][:, None] * (1 - u_ - v_) + b[s_][:, None] * u_ + c[s_][:, None] * v_; A.append(np.column_stack([pts_.reshape(-1, 3), np.repeat(plano[s_], pts_.shape[1])]))
    A = np.concatenate(A); lo = A[:, :2].min(0) - .4; w, h = (np.ceil((A[:, :2].max(0) + .4 - lo) / cel)).astype(int); ix = ((A[:, :2] - lo) / cel).astype(int); chave = ix[:, 1] * w + ix[:, 0]; ordem = np.lexsort((A[:, 2], chave)); A, chave = A[ordem], chave[ordem]
    ini_ = np.searchsorted(chave, np.arange(w * h + 1)); H = np.full(w * h, np.nan)
    def piso_(c, z):
        g_ = A[ini_[c]:ini_[c + 1]]; s_ = g_[(g_[:, 3] > 0) & (g_[:, 2] < z + .26) & (g_[:, 2] > z - desce)]
        if not len(s_): return None
        f_ = s_[:, 2].max()
        if n_ == 31 and .5 < f_ < 3 and lo[0] + (c % w + .5) * cel > 0: return None  # Bahama: assento e encosto dos sofas subiam em degraus ate o balcao
        return f_ if not ((g_[:, 2] > f_ + .30) & (g_[:, 2] < f_ + 1.65)).any() else None
    c0 = int((ini[1] - lo[1]) / cel) * w + int((ini[0] - lo[0]) / cel); fila = []
    for raio_ in range(0, 12):
        for dj in range(-raio_, raio_ + 1):
            for di in range(-raio_, raio_ + 1):
                c_ = c0 + dj * w + di
                if 0 <= c_ < w * h and not fila and (z_ := piso_(c_, ini[2])) is not None: H[c_] = z_; fila.append(c_)
        if fila: break
    if not fila: print(n_, 'sem piso na entrada'); return
    c0 = fila[0]; k = 0
    while k < len(fila):
        c_ = fila[k]; k += 1
        for d_ in (1, -1, w, -w):
            v_ = c_ + d_
            if 0 <= v_ < w * h and np.isnan(H[v_]) and (d_ in (w, -w) or v_ // w == c_ // w) and (z_ := piso_(v_, H[c_])) is not None: H[v_] = z_; fila.append(v_)
    if outra:  # segundo andar sem escada no modelo (trilhos do metro): inunda a partir de outro ponto
        c1 = int((outra[1] - lo[1]) / cel) * w + int((outra[0] - lo[0]) / cel); alto_ = [c_ for c_ in fila]; c1 = next(c for q in range(0, 20) for dj in range(-q, q + 1) for di in range(-q, q + 1) for c in [c1 + dj * w + di] if (z_ := piso_(c, outra[2])) is not None and z_ < -9); H[c1] = piso_(c1, outra[2]); print('trilhos em', (c1 % w * cel + lo[0], c1 // w * cel + lo[1])); print('trilhos', outra, 'piso', H[c1]); f2 = [c1]
        for c_ in f2:
            for d_ in (1, -1, w, -w):
                v_ = c_ + d_
                if 0 <= v_ < w * h and np.isnan(H[v_]) and (z_ := piso_(v_, H[c_])) is not None and z_ < -6.3: H[v_] = z_; f2.append(v_)
        pa = np.array([[c_ % w, c_ // w] for c_ in alto_]) * cel + lo + cel / 2; dentro2 = [k_ for k_, c_ in enumerate(alto_) if all(not np.isnan(H[c_ + v_]) for v_ in (1, -1, 2, -2, w, -w, 2 * w, -2 * w))]; k_ = min(dentro2, key=lambda i: np.hypot(*(pa[i] - np.array(outra[:2])))); print('saguao mais perto', pa[k_].round(2), H[alto_[k_]], 'area dos trilhos', len(f2) * cel * cel)
    if n_ == 8:  # metro: a saida e o ponto andavel mais alto do corredor, com espaco em volta
        cand = [c_ for c_ in fila if all(0 <= c_ + v_ < w * h and not np.isnan(H[c_ + v_]) for v_ in (1, -1, 2, -2, w, -w, 2 * w, -2 * w))]; c0 = max(cand, key=lambda c_: (round(float(H[c_]), 1), -(c_ // w))); x0, y0 = c0 % w, c0 // w; print('saida do metro', round(lo[0] + x0 * cel, 1), round(lo[1] + y0 * cel, 1), 'altura', round(float(H[c0]), 2))
    H2 = None
    if n_ == 31:  # Bahama Mamas: a escada passa por cima da propria saida; a segunda camada e a de quem esta embaixo (o motor troca pela altura do jogador)
        H1, H = H, np.full(w * h, np.nan); c1 = next(c for q in range(0, 12) for dj in range(-q, q + 1) for di in range(-q, q + 1) for c in [int((-2.6 - lo[1]) / cel + dj) * w + int((-1.5 - lo[0]) / cel) + di] if piso_(c, 0) is not None); H[c1] = piso_(c1, 0); f2 = [c1]
        for c_ in f2:
            for d_ in (1, -1, w, -w):
                v_ = c_ + d_
                if 0 <= v_ < w * h and np.isnan(H[v_]) and (d_ in (w, -w) or v_ // w == c_ // w) and (z_ := piso_(v_, H[c_])) is not None: H[v_] = z_; f2.append(v_)
        H2 = np.where(np.isnan(H), H1, H); fila += [c_ for c_ in f2 if np.isnan(H1[c_])]; H = np.where(np.isnan(H1), H, H1); print('camada de baixo', len(f2), 'celulas; diferem', int((np.abs(H2 - H) > .05).sum()))
    M_ = np.full(w * h, -32767, 'i2'); ok = ~np.isnan(H); M_[ok] = np.round(H[ok] * 100)
    # movel baixo nao segura a camera: so parede (algo a 1,6 m) fica -32767
    zmin, zmax = np.nanmin(H), np.nanmax(H)
    for c_ in np.flatnonzero(~ok):
        g_ = A[ini_[c_]:ini_[c_ + 1], 2]
        if len(g_) and not ((g_ > zmin + 1.5) & (g_ < zmax + 2.0)).any(): M_[c_] = -32768
    y0, x0 = divmod(c0, w); dentro_ = [c_ for c_ in fila]; dx = np.array([[c_ % w, c_ // w] for c_ in dentro_]) * cel + lo + cel / 2; pq = dx[np.linalg.norm(dx - np.array(poi[:2]), axis=1).argmin()]
    # lugares para gente: longe da porta e uns dos outros, virados para o vizinho
    gente = []; esc = np.random.default_rng(n_); livre_ = np.array([k_ for k_ in range(len(dentro_)) if all(0 <= dentro_[k_] + v_ < w * h and M_[dentro_[k_] + v_] > -32767 for v_ in (1, -1, 2, -2, w, -w, 2 * w, -2 * w))], int)
    if len(livre_):
        dd = np.linalg.norm(dx[livre_] - np.array([lo[0] + (x0 + .5) * cel, lo[1] + (y0 + .5) * cel]), axis=1); livre_ = livre_[(dd > 2.4) & (dd < 13) & (np.abs(np.array([H[dentro_[k_]] for k_ in livre_]) - H[c0]) < .12)]
        while len(livre_) and len(gente) < 6:
            i_ = esc.choice(livre_); gente.append(dx[i_]); livre_ = livre_[np.linalg.norm(dx[livre_] - dx[i_], axis=1) > 1.1]
            perto_ = livre_[np.linalg.norm(dx[livre_] - dx[i_], axis=1) < 1.5]
            if len(perto_) and len(gente) < 6: gente.append(dx[perto_[0]]); livre_ = livre_[np.linalg.norm(dx[livre_] - dx[perto_[0]], axis=1) > 2.2]
    G_ = []
    for i_, p_ in enumerate(gente): o_ = min((q_ for j_, q_ in enumerate(gente) if j_ != i_), key=lambda q_: np.linalg.norm(q_ - p_), default=pq); G_.append((p_[0], p_[1], math.atan2(o_[0] - p_[0], -(o_[1] - p_[1]))))
    out = struct.pack('<3f2i5fi', lo[0], lo[1], cel, w, h, lo[0] + (x0 + .5) * cel, lo[1] + (y0 + .5) * cel, H[c0], pq[0], pq[1], len(portas)) + b''.join(struct.pack('<6f', *q) for q in portas) + struct.pack('<i', len(G_)) + b''.join(struct.pack('<3f', *q) for q in G_)
    open(os.path.join(saida, f'NAV{n_}.DAT'), 'wb').write(out + M_.tobytes() + (b'' if H2 is None else np.where(np.isnan(H2), M_, np.round(np.nan_to_num(H2) * 100)).astype('<i2').tobytes())); print(f'NAV{n_}.DAT {w}x{h}, {len(fila) * cel * cel:.0f} m2 andaveis, piso de {zmin:.1f} a {zmax:.1f}, interesse em {pq.round(1)}, portas', [tuple(round(x, 1) for x in q) for q in portas])
def nav_floors(n_, malhas, seeds):
    """floor map of a room with several floors one over the other: layers of heights; the engine takes the one nearest to who asks. Header of NAV with the number of layers in the high half of the doors"""
    cel = .2; A = []
    for p_, t_ in malhas:
        a, b, c = (p_[t_[:, j]].astype(float) for j in range(3)); nrm = np.cross(b - a, c - a); ar = np.linalg.norm(nrm, axis=1) / 2; flat = np.abs(nrm[:, 2]) > 1.2 * ar
        side = np.maximum(np.maximum(np.linalg.norm(b - a, axis=1), np.linalg.norm(c - b, axis=1)), np.linalg.norm(a - c, axis=1)); ns = np.clip(np.ceil(side / (cel * .6)), 1, 90).astype(int)
        for q in np.unique(ns):
            s_ = ns == q; u_, v_ = np.meshgrid(np.arange(q + 1) / q, np.arange(q + 1) / q); k_ = (u_ + v_) <= 1.0001; u_, v_ = u_[k_][None, :, None], v_[k_][None, :, None]
            pts = a[s_][:, None] * (1 - u_ - v_) + b[s_][:, None] * u_ + c[s_][:, None] * v_; A.append(np.column_stack([pts.reshape(-1, 3), np.repeat(flat[s_], pts.shape[1])]))
    A = np.concatenate(A); lo = A[:, :2].min(0) - .4; w, h = (np.ceil((A[:, :2].max(0) + .4 - lo) / cel)).astype(int); ix = ((A[:, :2] - lo) / cel).astype(int); key = ix[:, 1] * w + ix[:, 0]; order = np.lexsort((A[:, 2], key)); A, key = A[order], key[order]; first = np.searchsorted(key, np.arange(w * h + 1)); H = {}
    def floor(c, z):
        g_ = A[first[c]:first[c + 1]]; s_ = g_[(g_[:, 3] > 0) & (g_[:, 2] < z + .26) & (g_[:, 2] > z - .5)]
        if not len(s_): return None
        f_ = s_[:, 2].max(); return f_ if not ((g_[:, 2] > f_ + .30) & (g_[:, 2] < f_ + 1.65)).any() else None
    def cell(x, y): return int((y - lo[1]) / cel) * w + int((x - lo[0]) / cel)
    starts = []
    for x, y, z in seeds:
        found = None
        for q in range(0, 14):
            for dj in range(-q, q + 1):
                for di in range(-q, q + 1):
                    c_ = cell(x, y) + dj * w + di
                    if found is None and max(abs(di), abs(dj)) == q and 0 <= c_ < w * h and (z_ := floor(c_, z)) is not None and all(floor(c_ + v_, z_) is not None for v_ in (1, -1, w, -w) if 0 <= c_ + v_ < w * h): found = c_, z_
            if found: break
        if not found: print('  door', np.round((x, y, z), 1), 'has no floor'); continue
        starts.append(found); seen = H.setdefault(found[0], [])
        if any(abs(found[1] - e_) < .6 for e_ in seen): continue
        seen.append(found[1]); queue = [found]; before = sum(map(len, H.values()))
        for c_, z_ in queue:
            for d_ in (1, -1, w, -w):
                v_ = c_ + d_
                if not 0 <= v_ < w * h or (abs(d_) == 1 and v_ // w != c_ // w): continue
                f_ = floor(v_, z_)
                if f_ is None or any(abs(f_ - e_) < .6 for e_ in H.setdefault(v_, [])): continue
                H[v_].append(f_); queue.append((v_, f_))
        print('  from door', np.round((x, y, z), 1), round((sum(map(len, H.values())) - before) * cel * cel), 'm2')
    H = {c_: sorted(v_) for c_, v_ in H.items() if v_}; layers = max(len(v_) for v_ in H.values()); M = np.full((layers, w * h), -32767, 'i2')
    for c_, v_ in H.items():
        for j, z_ in enumerate(v_): M[j, c_] = round(z_ * 100)
    zs = [z_ for v_ in H.values() for z_ in v_]; c0, z0 = starts[0]; far = max(((c_, z_) for c_, v_ in H.items() for z_ in v_ if abs(z_ - z0) < .3), key=lambda t: abs(t[0] % w - c0 % w) + abs(t[0] // w - c0 // w))[0]
    low = np.flatnonzero(M[0] == -32767)  # low furniture does not hold the camera: only what reaches 1.5 m over the lowest floor is a wall
    for c_ in low:
        g_ = A[first[c_]:first[c_ + 1], 2]
        if layers == 1 and len(g_) and not ((g_ > min(zs) + 1.5) & (g_ < max(zs) + 2.0)).any(): M[0, c_] = -32768
    at = lambda c_: (lo[0] + (c_ % w + .5) * cel, lo[1] + (c_ // w + .5) * cel)
    open(os.path.join(saida, f'NAV{n_}.DAT'), 'wb').write(struct.pack('<3f2i5fi', lo[0], lo[1], cel, w, h, *at(c0), z0, *at(far), layers << 16) + struct.pack('<i', 0) + M.tobytes())
    print(f'NAV{n_}.DAT {w}x{h}, {layers} layers, {len(zs) * cel * cel:.0f} m2, floors from {min(zs):.1f} to {max(zs):.1f}, enters at', np.round(at(c0), 1))
if NM: nav_floors(NM, NAV[SO_][3], GAPS); sys.exit(0)
for n_, (chave_, *_) in enumerate(INTS):
    if chave_ not in NAV or (SO and chave_ != SO): continue
    ini, nome_, objs_, malhas = NAV[chave_]; achados = [p_ for p_, o_ in objs_ if re.search(nome_, o_)]; print(chave_, 'moveis:', sorted({o_ for _, o_ in objs_ if re.search(nome_, o_)})[:8]); poi = {'e2_maison': (-2.2, 3.3, 0), 'e2_gayclub': (6.5, -2.4, 0), 'irishbargen2': (2.0, 6.6, 0), 'e1_lost': (2.7, 1.6, 0), 'e2_hercules': (-1.0, -3.7, 0)}.get(chave_) or (achados[0] if achados else ini); portas = []
    for v_ in lugares.get(chave_, []):
        R = gira(v_[3:], -1); q = R @ np.array(FORA.get(chave_, ini)) + np.array(v_[:3]); portas.append((q[0] + 150, 575 - q[1], v_[0] + 150, v_[2], 575 - v_[1], math.atan2(R[1, 0], R[0, 0])))
    if chave_ == 'hospmilo01': portas = [(x, z, *q[2:]) for (x, z), q in zip(((1375, 370), (-1169, -663), (-265, -727), (140, -551)), (portas + portas)[:4])]  # as quatro entradas de hospital da cidade
    if chave_ == 'ss_dinermilo01': portas = [(1034.4, 1053.8, *q[2:]) for q in portas]  # porta da frente (lado da calcada), vista no jogo
    if chave_ == 'metro': portas = [(v_[0] + 150, 575 - v_[1], v_[0] + 150, v_[2], 575 - v_[1], 0.) for v_ in PORTAS_M]
    if chave_ == 'metro': np.savez(os.path.join(saida, 'metro.npz'), *[x for m_ in malhas for x in m_])
    nav(n_, malhas, ini, poi, portas, desce=.5, outra=None)  # da plataforma da para descer aos trilhos
alvo_ = {rage.jenkins(f'gb_hotdogstand0{i}') for i in range(1, 5)}; pts = []
for _, i_ in todos:
    for n_ in i_.itens:
        if not n_.endswith('.wpl'): continue
        d_ = i_.ler(n_)
        for o_ in range(0, len(d_) - 48, 4):
            if struct.unpack_from('<I', d_, o_ + 28)[0] not in alvo_: continue
            v_ = struct.unpack_from('<7f', d_, o_)
            if not all(abs(x) < 4000 for x in v_) or abs(sum(x * x for x in v_[3:]) - 1) > .05: continue
            x, y, z = v_[:3]
            if any((x + 150 - a) ** 2 + (575 - y - c) ** 2 < 49 for a, _, c, _ in pts): continue
            pts.append((x + 150, z, 575 - y, -2 * math.atan2(v_[5], v_[6])))
open(os.path.join(saida, 'CACHORRO.DAT'), 'wb').write(struct.pack('<I12x', len(pts)) + b''.join(struct.pack('<4f', *q) for q in pts))
print(f'CACHORRO.DAT {len(pts)} carrinhos')

"""Receita completa: da copia do GTA IV de PC do jogador ate a ISO. Quem chama e o MontarJogo.exe; tambem roda sozinho.
Uso: build.py --jogo <pasta do GTA IV> --saida <pasta> [--motor <pasta com LIBERTY.ELF e AUDSRV.IRX>] [--processos n] [--raio m] [--so passo,passo] [--sem passo,passo] [--refaz passo,passo] [--lista]
A pasta do jogo so e lida. Tudo cai em <saida>\\trabalho e a ISO em <saida>\\LibertyCityPS2.iso. Se parar no meio, rode de novo: o que ja ficou pronto e pulado.
Cada pasta temporaria some assim que nenhum passo que falta precisa dela, e tudo menos os registros some depois da ISO. --guarda: nao apaga nada.
--raio: so um pedaco da cidade em volta do comeco (para testar). Python: o que vem no Blender 5.2 (tem NumPy; as ferramentas acham o blender.exe por ele)."""
import argparse, concurrent.futures as cf, itertools, os, shutil, subprocess, sys, threading, time
AQ = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, AQ); import scene_table as ST; SALAS_ = sorted({32, 34} | set(ST.ROOMS)); BL = os.path.abspath(os.path.join(os.path.dirname(sys.executable), '..', '..', '..', 'blender.exe'))
a = argparse.ArgumentParser(); [a.add_argument('--' + x, default=d) for x, d in (('jogo', ''), ('saida', ''), ('motor', ''), ('so', ''), ('sem', ''), ('refaz', ''))]
a.add_argument('--processos', type=int, default=max(2, min(8, (os.cpu_count() or 4) // 2))); a.add_argument('--raio', type=float, default=0); a.add_argument('--lista', action='store_true'); a.add_argument('--english', action='store_true'); a.add_argument('--guarda', action='store_true'); a = a.parse_args()
EN = a.english; fala = lambda pt, en: en if EN else pt  # --english: o ProjectLibertyBuilder.exe (pasta builder)
G = a.jogo.replace('\\', '/').rstrip('/'); SAI = os.path.abspath(a.saida or '.'); W = os.path.join(SAI, fala('trabalho', 'work')); RUN = os.path.join(W, 'run'); RX = os.path.join(W, 'builds', 'redux'); T = os.path.join(W, 'engine', 'tools'); X = os.path.join(W, 'tools', 'redux'); TMP = os.path.join(W, 'tmp')
AREA = [f'--centro=-150,575', '--raio', str(int(a.raio))] if a.raio else []; PASSOS = []
def tmp(*n): p = os.path.join(TMP, *n); os.makedirs(p, exist_ok=True); return p
def r(*n): return os.path.join(RUN, *n)
def py(arq, *args, dir=None, **env): return ('py', os.path.join(dir or T, arq), [str(x) for x in args], {k: str(v) for k, v in env.items()})
def blender(ent, sai): return ('bl', os.path.join(T, 'lighting.py'), [ent, sai], {})
def faz(f, *args): return ('fn', f, args, {})
def passo(nome, titulo, depois, *cmds, junto=False, opcional=False, sai=()): PASSOS.append(dict(n=nome, t=titulo, d=depois.split(), c=list(cmds), j=junto, o=opcional, s=sai))
def copia(de, para):
    os.makedirs(os.path.dirname(para), exist_ok=True); shutil.copyfile(de, para)
def move(de, para): os.makedirs(os.path.dirname(para), exist_ok=True); os.replace(de, para)
def apaga(*l):
    for x in l:
        if os.path.exists(x): os.remove(x)
# ---- mapa
passo('ler', 'Lendo a cidade do GTA IV (modelos e texturas)', '', py('__main__.py', '--fase', 'ler', *AREA, dir=os.path.join(X, 'read')))
passo('luzes', 'Luzes e agua da cidade', 'ler', py('lights.py', dir=os.path.join(X, 'read')), py('water.py', dir=os.path.join(X, 'read')))
passo('reduzir', 'Reduzindo a cidade para o PS2', 'ler', py('__main__.py', '--fase', 'tudo', '--processos', a.processos, *AREA, dir=os.path.join(X, 'reduce')))
def mapaPronto():
    n = os.path.join(RX, 'nativo'); [os.replace(os.path.join(n, f), r(f)) for f in os.listdir(n) if f.startswith('MUNDO')]
passo('mapa', 'Dividindo a cidade em pedacos', 'luzes reduzir', py('export_map.py', '--processos', max(2, a.processos * 5 // 8), *AREA, dir=os.path.join(X, 'export', 'native')), faz(mapaPronto), sai=['MUNDO.IDX', 'MUNDO0.DAT'])
# ---- gente
def gente(nome, arq, sexo=None, anim=None, **env):
    c = [py('character.py', G, RUN, nome, arq + '.DAT', **{k: v for k, v in env.items() if k.startswith('PED_')})]
    if sexo: c.append(py('animations.py', G, RUN, nome, arq + '.DAT', (anim or arq + 'A') + '.DAT', sexo, **{k: v for k, v in env.items() if not k.startswith('PED_')}))
    return ('seq', arq, c, {})
passo('niko', 'Niko e as animacoes dele', '', py('character.py', G, RUN), py('animations.py', G, RUN), py('flinch.py', G, RUN), sai=['PERS.DAT', 'ANIM.DAT', 'FLINCH.DAT'])
ROUPA = ['uppr=004b,lowr=001a,feet=001a', 'uppr=006a,lowr=000b,feet=001a', 'uppr=003b,lowr=006b,feet=003a', 'uppr=008a,lowr=005a,feet=001b', 'uppr=012a,lowr=002a,feet=004a', 'uppr=012b,lowr=002b,feet=004a', 'uppr=013c,lowr=002c,feet=004b', 'uppr=005a,lowr=004b,feet=004a', 'uppr=009a,lowr=006c,feet=002a', 'uppr=014b,lowr=004c,feet=002b', 'uppr=010a,lowr=005b,feet=005a', 'uppr=011c,lowr=006a,feet=005b', 'uppr=010a,lowr=000a', 'uppr=010b,lowr=000c', 'uppr=003a,lowr=001a', 'uppr=009c,lowr=001a', 'uppr=009a,lowr=005a', 'uppr=000a,lowr=007c', 'chap=000a', 'chap=001a']
def roupa(i, q): d = os.path.join(TMP, 'roupa', str(i)); return ('seq', 'roupa', [faz(tmp, 'roupa', str(i)), py('character.py', G, d, ROUPA=q), faz(move, os.path.join(d, 'PERS.DAT'), r(f'ROUPA{i:02d}.DAT'))], {})
passo('roupas', 'Roupas do Niko', 'niko', *[roupa(i, q) for i, q in enumerate(ROUPA)], junto=True, sai=[f'ROUPA{i:02d}.DAT' for i in range(len(ROUPA))])
passo('pecas', 'Guarda-roupa por pecas', 'niko', py('clothes.py', G, RUN), sai=['PECAS.DAT'])
P0 = 'm_y_boho_01 m,f_y_business_01 f,m_y_bronx_01 m,m_y_bowl_01 m,f_y_bank_01 f,m_y_downtown_02 m,f_y_street_12 f,m_y_business_02 m,m_m_pbusiness_01 m,f_y_pmanhat_02 f,m_m_pmanhat_01 m,f_y_tourist_01 f,m_y_runner m,f_m_business_02 f,m_o_street_01 m,m_y_construct_01 m,m_y_grus_lo_02 m,m_m_peasteuro_01 m,f_y_peasteuro_01 f,m_o_peasteuro_02 m,m_y_genstreet_11 m,m_y_genstreet_16 m,m_y_genstreet_20 m,m_y_genstreet_34 m,m_y_harlem_01 m,m_m_pmanhat_02 m,m_m_platin_01 m,m_m_pitalian_01 m,f_y_pcool_01 f,f_y_street_05 f,f_y_shop_03 f,f_m_pmanhat_01 f,f_y_platin_01 f,m_y_downtown_01 m,m_y_streetblk_02 m,f_y_pharlem_01 f,m_y_pjersey_01 m,f_m_pjersey_01 f,m_o_hasid_01 m,m_y_skatebike_01 m,f_y_gymgal_01 f,m_m_postal_01 m,m_y_garbage m,f_y_street_09 f,m_m_genbum_01 m,m_y_chinatown_03 m,f_m_chinatown f,m_y_streetpunk_04 m,f_y_socialite f,m_m_trucker_01 m'.split(',')
P52 = 'm_y_construct_03 m_m_fatmob_01 f_o_rich_01 m_y_courier f_y_street_34 m_m_tennis f_y_prich_01 m_y_gymguy_01 f_m_prich_01 m_o_pharbron_01 f_y_villbo_01 m_y_streetpunk_02 f_o_peasteuro_01 m_m_business_03 f_y_shopper_05 m_y_tourist_02 f_y_pbronx_01 m_y_soho_01 m_m_porient_01 f_y_pvillbo_02'.split()
passo('pedestres', 'Pedestres (72)', 'niko', *[gente(*p.split()[:1], f'PED{i}', p.split()[1]) for i, p in enumerate(P0)], gente('m_y_pmedic', 'PED50', 'd'), gente('m_y_fireman', 'PED51'), *[gente(n, f'PED{52 + i}') for i, n in enumerate(P52)], junto=True, sai=[f'PED{i}.DAT' for i in range(72)] + [f'PED{i}A.DAT' for i in range(51)])
passo('cabelo', 'Cabelo de um pedestre', 'pedestres', py('ped28_hair.py', r('PED28.DAT'), r('PED28.DAT')))
F_ = 'm_y_ff_burger_r w,m_y_ff_cluck_r w,m_y_bowl_01 w,m_y_vendor w,f_y_doctor_01 w,m_m_doctor_01 w,f_y_ff_twcafe w,f_y_shopper_05 w,m_y_perseus w,f_y_shop_03 w,f_y_shop_04 w'.split(',')
passo('atendentes', 'Atendentes das lojas', 'niko', *[gente(*p.split()[:1], f'FUNC{i}', p.split()[1]) for i, p in enumerate(F_)], junto=True, sai=[f'FUNC{i}{s}.DAT' for i in range(11) for s in ('', 'A')])
BARES = 'm_y_barman_01 f_y_waitress_01 f_y_ff_rscafe m_o_hotel_foot m_m_gunnut_01 ig_mickey m_m_securityman'.split()  # r86: um corpo por tipo de casa (barman, garconete, cafe, porteiro, armeiro, Mickey do Comrades, seguranca); so o da sala fica na memoria
passo('balcoes', 'Barmen, garconetes e outros atendentes', 'niko', *[gente(n, f'STAFF{i}') for i, n in enumerate(BARES)], junto=True, sai=[f'STAFF{i}.DAT' for i in range(len(BARES))])
passo('boates', 'Gente e dancas da Maisonette 9 e da Bahama Mamas', 'niko', py('nightclubs.py', G, RUN), sai=['CLUB30.DAT', 'CLUB31.DAT', *[f'CLUB{q}{x}.DAT' for q in (30, 31) for x in 'FM'], *[f'CLUBP{i}.DAT' for i in range(15)], 'STAFF7.DAT'])  # r87
passo('danca', 'Dancas das boates', 'atendentes', py('animations.py', G, RUN, 'm_y_business_01', 'FUNC2.DAT', 'DANCA.DAT', 'n'), sai=['DANCA.DAT'])
passo('policia', 'Policia, NOOSE e FIB', 'niko', gente('m_y_cop', 'COP', 'p'), gente('m_y_cop_traffic', 'COP1', 'p'), gente('m_m_fatcop_01', 'COP2', 'p'), gente('m_y_swat', 'COP3'), gente('m_m_fbi', 'COP4'), junto=True, sai=['COP.DAT', 'COPA.DAT', 'COP1.DAT', 'COP1A.DAT', 'COP2.DAT', 'COP2A.DAT', 'COP3.DAT', 'COP4.DAT'])
passo('amigos', 'Roman, Little Jacob, Brucie e Michelle', 'niko', gente('ig_roman', 'ROMAN', 'm', GARUPA=1), gente('ig_liljacob', 'JACOB', 'm', GARUPA=1, PED_OLHO=1, PED_DENTE=1), gente('ig_brucie', 'BRUCIE', PED_DENTE=1), gente('ig_michelle', 'MICHELLE', 'f', 'MICHELLA', GARUPA=1, SO_CLIPES='idle,walk,run', PED_DENTE=1), junto=True, sai=['ROMAN.DAT', 'ROMANA.DAT', 'JACOB.DAT', 'JACOBA.DAT', 'BRUCIE.DAT', 'MICHELLE.DAT', 'MICHELLA.DAT'])
passo('gangues', 'Gangues e motoqueiros', 'niko', *[gente(n, f'GANG{i}', 'p', SO_CLIPES='idle,walk,run,cai,cai_t,cai_e,cai_d,mira') for i, n in enumerate('m_y_grus_lo_01 m_y_gjam_lo_01 m_y_glat_lo_01 m_y_gafr_lo_01'.split())], gente('m_m_gbik_lo_03', 'MOTQ0', 'b', 'MOTQA'), *[gente(n, f'MOTQ{i + 1}') for i, n in enumerate('m_y_gbik_hi_01 m_y_gbik_hi_02 m_y_gbik02_lo_02'.split())], junto=True, sai=[f'GANG{i}{s}.DAT' for i in range(4) for s in ('', 'A')] + ['MOTQ0.DAT', 'MOTQ1.DAT', 'MOTQ2.DAT', 'MOTQ3.DAT', 'MOTQA.DAT'])
passo('lost', 'Gangue do The Lost and Damned (so com os episodios instalados)', 'niko', *[gente(f'm_y_glost_0{i + 1}', f'LOST{i}', PED_IMG='../TLAD/pc/models/cdimages/componentpeds.img') for i in range(3)], junto=True, opcional=True)
passo('iguais', 'Juntando animacoes repetidas', 'pedestres atendentes policia amigos gangues', py('merge_duplicates.py', RUN), py('fix_stretching.py', RUN, RUN))
# ---- objetos, carros e motos
passo('armas', 'Armas, objetos e fogo', 'niko', py('weapons.py', G, RUN), py('weapons.py', G, RUN, 'props'), py('fire.py', G, RUN), py('glass.py', G, RUN), sai=['ARMAS.DAT', 'PROPS.DAT', 'FOGO.DAT', 'GLASS.DAT'])
passo('carros', 'Carros e o trem (93)', '', py('cars.py', G, RUN), sai=['CARROS.DAT', 'CARROS.IDX', 'HINGES.DAT', 'CARTEX.DAT'])
passo('motos', 'Motos, barco e helicoptero', 'carros', py('vehicles.py', G, RUN), sai=['VEIC.DAT'])
passo('fichas', 'Peso, molas, motor e voo de cada veiculo', '', py('vehicle_specs.py', G, RUN), sai=['FICHAS.DAT'])
# ---- cenas
def show(nome, titulo, dir_, passos_, **env): return passo(nome, titulo, 'niko', faz(copia, r('PERS.DAT'), os.path.join(TMP, dir_, 'PERS.DAT')), faz(copia, r('PERS.DAT'), os.path.join(TMP, dir_, 'player.ped')), *[('par', '', list(g), {}) for _, g in itertools.groupby([py('cutscenes.py', G, RUN, os.path.join(TMP, dir_), *p.split(), **env) for p in passos_], lambda c: c[2][3])])  # as pessoas ao mesmo tempo, os sons tambem
show('perestroika', 'Apresentacoes do Perestroika', 'cabare', ['gente cs_magician', 'gente cs_assistant', 'gente cs_melody', 'gente cs_eli_jester', 'gente m_y_cowboy_01', 'objetos', 'cenas'] + [f'som {n}' for n in range(1, 9)] + ['junta'])
show('comedia', 'Clube de comedia', 'clube', ['gente cs_ricky', 'gente cs_kat', 'objetos', 'cenas'] + [f'som {n}' for n in range(1, 7)] + ['junta'], CLUBE=1)
show('apartamento', 'Cena do apartamento do Roman', 'mansao', ['gente cs_roman_d', 'gente player', 'objetos', 'cenas', 'som 1', 'junta'], MANSAO=1)
def cena(n):
    d = os.path.join(TMP, 'cenas', f'cena{n}'); q = subprocess.run([sys.executable, '-B', os.path.join(T, 'cutscenes.py'), G, RUN, d, 'nomes'], env=dict(os.environ, CENA=str(n)), capture_output=True, text=True).stdout.split()
    for m in q: roda(py('cutscenes.py', G, RUN, d, 'gente', m, CENA=n), 'cenas', False)
    for p in (['objetos'], ['cenas'], ['som', '1']): roda(py('cutscenes.py', G, RUN, d, *p, CENA=n), 'cenas', True)
passo('cenas', 'Cenas do menu', 'niko', *[('seq', str(n), [faz(copia, r('PERS.DAT'), os.path.join(TMP, 'cenas', f'cena{n}', 'PERS.DAT')), faz(copia, r('PERS.DAT'), os.path.join(TMP, 'cenas', f'cena{n}', 'player.ped')), faz(cena, n)], {}) for n in range(1, ST.LAST + 1)], junto=True)
passo('cenas_som', 'Som das cenas', 'cenas', py('cutscenes.py', G, RUN, os.path.join(TMP, 'cenas', 'cena1'), 'junta', CENA=1), faz(apaga, r('CENA11.DAT')), sai=['CENASS.DAT'] + [f'CENA{n}.DAT' for n in range(1, ST.LAST + 1) if n != 11])  # a 11 so entra porque a tabela de som espera todas; o arquivo dela nao vai para o disco
passo('conversas', 'Conversas no carro', '', py('conversations.py', G, RUN), sai=['CONVERSA.DAT'])
# ---- salas
SC = os.path.join(TMP, 'sala3c'); LZ = os.path.join(TMP, 'luz'); BANCA_ = os.path.join(TMP, 'banca')
passo('salas', 'Interiores', 'mapa carros', py('interiors.py', G, RUN), py('interiors.py', G, RUN, SCREENS='1'), sai=['CACHORRO.DAT', 'INT0.DAT', 'INT31.DAT', 'SCREENS.DAT'])
def luzes(*n):  # um Blender por sala, para usar os nucleos
    def um(i): d = tmp('luz', f'e{i}'); copia(r(f'INT{i}.DAT'), os.path.join(d, f'INT{i}.DAT')); roda(blender(d, d), 'luz', True); copia(os.path.join(d, f'INT{i}.DAT'), r(f'INT{i}.DAT'))
    with cf.ThreadPoolExecutor(max(2, a.processos // 2)) as ex: list(ex.map(um, [i for i in n if os.path.exists(r(f'INT{i}.DAT'))]))
passo('luz', 'Luz dos interiores', 'salas', faz(luzes, *range(32)), py('maisonette.py', r('INT30.DAT'), r('INT30.DAT')), py('balcony.py', RUN, RUN))
def sala3c(): copia(os.path.join(SC, 'INT3.DAT'), r('INT3C.DAT'))
passo('sala_cena', 'Sala da cena do Roman', 'carros mapa', faz(tmp, 'sala3c'), faz(copia, r('CARROS.DAT'), os.path.join(SC, 'CARROS.DAT')), py('interiors.py', G, SC, 'shitholesave', SEM='bm_sofabed|gb_diningchr02|cj_int_door_10|dinner_plate_2b'), faz(apaga, os.path.join(SC, 'CARROS.DAT')), blender(SC, SC), faz(sala3c), sai=['INT3C.DAT'])
def salaDaCena(n):
    d = tmp('salac', str(n)); [copia(r(f'CENA{c}.DAT'), os.path.join(d, f'CENA{c}.DAT')) for c in range(1, ST.LAST + 1) if c != 11]
    roda(py('interiors.py', G, d, f'cena{n}'), 'salas_cenas', True); roda(blender(d, d), 'salas_cenas', True); copia(os.path.join(d, f'INT{n}.DAT'), r(f'INT{n}.DAT'))
passo('salas_cenas', 'Salas que so aparecem nas cenas', 'cenas_som salas', *[faz(salaDaCena, n) for n in SALAS_], junto=True, sai=[f'INT{n}.DAT' for n in SALAS_])
def salaDaMissao(n):  # r88: the interiors the missions walk into, with their floor map
    d = tmp('salam', str(n)); roda(py('interiors.py', G, d, f'mission{n}'), 'salas_missoes', True); roda(blender(d, d), 'salas_missoes', True); [copia(os.path.join(d, f), r(f)) for f in (f'INT{n}.DAT', f'NAV{n}.DAT')]
passo('salas_missoes', 'Salas das missoes', 'salas', *[faz(salaDaMissao, n) for n in sorted(ST.MISSION)], junto=True, sai=[f'{x}{n}.DAT' for n in sorted(ST.MISSION) for x in ('INT', 'NAV')])
passo('banca_modelo', 'Banca de jornal', 'salas', faz(tmp, 'banca'), py('interiors.py', G, BANCA_, 'banca'), faz(lambda: copia(os.path.join(BANCA_, 'INT33.DAT'), r('BANCAM.DAT'))), sai=['BANCAM.DAT'])
passo('oficinas', 'Pecas do lava-rapido e das oficinas', 'salas', py('service_props.py', G, RUN), sai=['LAVA.DAT'])
passo('assentos', 'Lugares de sentar', 'salas', py('seats.py', G, RUN), sai=['SALAS.DAT'])
passo('portas', 'Portas das salas', 'mapa salas_missoes', py('doors.py', G, RUN), sai=['PORTAS.DAT'])
# ---- ruas e colisao
passo('calcadas', 'Calcadas', 'mapa', py('sidewalks.py', os.path.join(RX, 'cru'), RUN), sai=['CALCADA.DAT'])
passo('ruas', 'Ruas e semaforos', 'calcadas', py('streets.py', G, RUN), sai=['RUAS.DAT'])
passo('trilhos', 'Trilhos do trem elevado', '', py('trains.py', G, RUN), sai=['TRAINS.DAT'])
passo('radar', 'Radar', 'calcadas', py('radar.py', RUN), sai=['MAPA.DAT'])
passo('extra', 'Tuneis e fachadas', 'mapa portas', py('extra.py', G, RUN, RUN, RX), py('floors.py', RUN, RUN), py('window_glass.py', G, RUN, RUN, RX), py('patches.py', RUN, RUN, RX), sai=['EXTRA.DAT', 'EXTRA.IDX'])
passo('colisao', 'Colisao', 'extra ruas', py('collision.py', RUN, RX, RUN, a.processos), py('piles.py', RUN, RX), py('extra_objects.py', RUN, RX, RUN), faz(tmp, 'agua'), py('fix_water.py', RUN, RX, os.path.join(TMP, 'agua')), faz(lambda: [copia(os.path.join(TMP, 'agua', f), r(f)) for f in os.listdir(os.path.join(TMP, 'agua'))]), sai=['COLIS.DAT', 'COLIS.IDX', 'PILHAS.DAT', 'LAGOS.DAT'])
ANT = os.path.join(W, 'antes'); MOLD = os.path.join(W, 'molduras.npz')
passo('fachadas', 'Vitrines e fachadas', 'colisao luz', faz(lambda: [copia(r(f), os.path.join(ANT, f)) for f in ('EXTRA.DAT', 'EXTRA.IDX')]), py('frames.py', G, RUN, RX, MOLD), py('storefronts.py', ANT, RUN, RX, MOLD), sai=['APAGA.DAT'])
passo('bancas', 'Bancas de jornal na rua', 'fachadas banca_modelo', py('newsstands.py', G, RUN, RUN), sai=['BANCA.DAT'])
passo('frentes', 'Frente do apartamento de Alderney', 'bancas', py('building_fronts.py', G, RUN, RX), sai=['EXTRA.DAT', 'EXTRA.IDX', 'APAGA.DAT'])
GR = os.path.join(TMP, 'grades')
passo('grades', 'Grades e cercas', 'colisao', faz(tmp, 'grades'), py('railings.py', RUN, RX, GR), py('fences.py', RUN, RX, os.path.join(GR, 'GRADES.DAT'), r('GRADES.DAT')), py('railings.py', 'limpa', RUN, r('GRADES.DAT')), py('fences.py', RUN, RX, r('GRADES.DAT'), r('GRADES.DAT'), VIADUTO=1), sai=['GRADES.DAT'])
passo('grelhas', 'Grades de chao', 'colisao', py('manholes.py', RUN, RX, RUN), py('grates.py', RUN, RX), sai=['BUEIROS.DAT'])
passo('escadas', 'Escadas de mao', 'mapa', py('ladders.py', G, RX, RUN), sai=['ESCADAS.DAT'])
passo('longe', 'Cidade de longe e sombra dos predios', 'mapa', py('city.py', RUN, RUN), py('heights.py', RUN, RUN), sai=['CIDADE.DAT', 'ALTURA.DAT'])
passo('arvores', 'Arvores de longe', 'mapa', py('trees.py', G, RUN, RX), sai=['ARVORES.DAT'])
passo('vidros', 'Vidros dos abrigos', 'mapa', py('shelter_glass.py', G, RUN), sai=['VIDROS.DAT'])
# ---- som, telas
passo('sons', 'Sons e falas', '', py('sounds.py', G, RUN), py('ball.py', RUN), py('minigame_sounds.py', G, RUN), py('engines.py', G, RUN), sai=['SOM.DAT', 'FALAS.DAT', 'MOTOR.DAT', 'MOTOV.DAT'])
passo('radios', 'Radios', '', py('radios.py', G, RUN), sai=['RADIO.DAT'])
passo('radio_bar', 'Radio do bar', '', py('bar_radio.py', G, RUN), sai=['MASSIVEB.DAT'])
passo('musica', 'Musica do comeco e da pausa', '', py('music.py', G, RUN), sai=['MUSICA.DAT', 'PAUSA.DAT', 'SOM2.DAT'])
passo('telas', 'Telas, HUD, celular e ceu', '', py('loading.py', G, RUN), py('hud.py', G, RUN), py('logos.py', G, RUN), py('phone.py', G, RUN, os.path.join(AQ, '..', '..', 'builds', 'engine', 'celular.png')), py('sky.py', G, RUN), py('save_icon.py', G, RUN), py('interface.py', G, RUN), py('menu_art.py', G, RUN), sai=['UI.DAT', 'BOWL.DAT', 'WICON.DAT', 'RADAR.DAT', 'MENU.DAT', 'LOAD.DAT', 'HUD.DAT', 'SCOPE.DAT', 'LOGOS.DAT', 'FONE.DAT', 'NUVEM.DAT', 'ICONE.DAT', 'ICONSYS.DAT'])
# ---- r87: sites dos computadores (usa o Edge ou o Chrome da maquina so para montar as paginas) e missoes
def missoes():
    d = os.path.join(T, '..', '..', 'tools', 'mission_adapter')
    roda(py('pack.py', G, RUN, dir=d), 'missoes', True); roda(py('people.py', G, RUN, tmp('mpeds'), dir=d), 'missoes', True); roda(py('rooms.py', G, RUN, dir=d), 'missoes', True)  # r88: the original scripts, their recordings, people and movements
passo('internet', 'Sites do TW@', '', py('internet.py', G, RUN), sai=['INTERNET.DAT'])
passo('missoes', 'Missoes', 'niko', faz(missoes), sai=['SCRIPTS.DAT', 'SPEECH.DAT', 'MPEDS.DAT', 'ROOMS.DAT'])
# ---- disco
passo('disco', 'Organizando a cidade para o disco', 'colisao ruas frentes', py('disc_layout.py', RUN), sai=['MZ.IDX', 'MZ0.DAT'])
def motor():
    for f in ('LIBERTY.ELF', 'AUDSRV.IRX'): copia(os.path.join(a.motor, f), r(f))
def confere():
    f = [x for p in PASSOS if not p['o'] for x in p['s'] if not (x.startswith('MUNDO') or x == 'COLIS.DAT') and (not os.path.exists(r(x)) or not os.path.getsize(r(x)))]  # MUNDO* e COLIS.DAT ja viraram MZ*
    if f: raise RuntimeError(fala('faltam arquivos: ', 'missing files: ') + ' '.join(f))
ISO = os.path.join(SAI, fala('LibertyCityPS2.iso', 'ProjectLiberty-PS2.iso'))
passo('iso', 'Gravando a ISO', ' '.join(p['n'] for p in PASSOS), faz(motor), faz(confere), py('iso.py', RUN, ISO + '.parte'), faz(lambda: os.replace(ISO + '.parte', ISO)))
if EN:
    T_ = dict(l.split('|') for l in '''ler|Reading the city (models and textures)
luzes|City lights and water
reduzir|Shrinking the city for the PS2
mapa|Splitting the city into chunks
niko|Niko and his animations
roupas|Niko's outfits
pecas|Wardrobe pieces
pedestres|Pedestrians
cabelo|Pedestrian hair
atendentes|Shop clerks
balcoes|Bartenders, waitresses and other clerks
danca|Nightclub dances
boates|Maisonette 9 and Bahama Mamas crowds
policia|Police and NOOSE
amigos|Roman, Little Jacob, Brucie and Michelle
gangues|Gangs and bikers
lost|The Lost gang (only if the Episodes are installed)
iguais|Merging repeated animations
armas|Weapons, props and fire
carros|Cars
motos|Bikes, boat and helicopter
perestroika|Perestroika shows
comedia|Comedy club shows
apartamento|Roman's apartment cutscene
cenas|Cutscenes
cenas_som|Cutscene audio
conversas|Car conversations
salas|Interiors
luz|Interior lighting
sala_cena|Roman's cutscene room
salas_cenas|Cutscene-only rooms
salas_missoes|Mission interiors
banca_modelo|News stand model
oficinas|Car wash and paint shop parts
fichas|Vehicle handling sheet
assentos|Seats
portas|Interior doors
calcadas|Sidewalks
ruas|Streets and traffic lights
trilhos|Tracks of the elevated trains
radar|Radar map
extra|Tunnels and storefronts
colisao|Collision
fachadas|Shop windows and facades
bancas|News stands
frentes|Alderney apartment front
grades|Railings and fences
grelhas|Floor grates
escadas|Ladders
longe|Distant city and building shadows
arvores|Distant trees
vidros|Shelter glass
sons|Sounds and voices
radios|Radio stations
radio_bar|Bar radio
internet|TW@ web sites
missoes|Missions
musica|Intro and pause music
telas|Screens, HUD, phone and sky
disco|Arranging the city on the disc
iso|Writing the ISO'''.split('\n'))
    for p in PASSOS: p['t'] = T_[p['n']]
# ---- quem roda
if a.lista: [print(f"{p['n']:14} {p['t']}  <- {' '.join(p['d'])[:80]}") for p in PASSOS]; sys.exit()
tranca = threading.Lock(); vagas = threading.Semaphore(a.processos); LOG = os.path.join(W, 'log'); FEITO = os.path.join(W, fala('feito', 'done'))
def log(n): return os.path.join(LOG, (T_[n] if EN else n) + '.txt')
def diz(*x):
    with tranca: print(*x, flush=True)
def roda(c, nome, exige=True):
    tipo, alvo, args, env = c
    if tipo == 'fn': return alvo(*args)
    if tipo == 'par':
        with cf.ThreadPoolExecutor(a.processos) as ex: return [f.result() for f in [ex.submit(roda, x, nome, exige) for x in args]]
    if tipo == 'seq': return [roda(x, nome, exige) for x in args]
    linha = [sys.executable, '-B', '-u', alvo, *args] if tipo == 'py' else [BL, '-b', '--factory-startup', '-P', alvo, '--', *args]
    with vagas: q = subprocess.run(linha, env=dict(os.environ, PYTHONIOENCODING='utf-8', **env), stdout=subprocess.PIPE, stderr=subprocess.STDOUT, creationflags=0x4000 if os.name == 'nt' else 0)
    with tranca, open(log(nome), 'ab') as f: f.write((' '.join([f'{k}={v}' for k, v in env.items()] + linha) + '\n').encode() + q.stdout + b'\n')
    if exige and (q.returncode or tipo == 'bl' and b'Traceback' in q.stdout): raise RuntimeError(f"{os.path.basename(alvo)} {' '.join(args[-3:])}: " + q.stdout.decode('utf-8', 'replace').strip()[-600:])
# ---- limpeza: nome -> (o que apagar, passos que ainda leem, passos que fazem de novo)
def depende(n):  # todos os passos que vem depois de n
    s = {n}
    for p in PASSOS:
        if s & set(p['d']): s.add(p['n'])
    return s
TEMP_ = {n: ([os.path.join(TMP, d)], [n], [n]) for n, d in dict(roupas='roupa', perestroika='cabare', comedia='clube', apartamento='mansao', luz='luz', sala_cena='sala3c', salas_cenas='salac', banca_modelo='banca', grades='grades', colisao='agua').items()}
TEMP_['cenas'] = ([os.path.join(TMP, 'cenas')], ['cenas', 'cenas_som'], ['cenas'])
TEMP_['fachadas'] = ([ANT, MOLD], ['fachadas'], ['fachadas'])
TEMP_['cru'] = ([os.path.join(RX, 'cru')], 'ler luzes reduzir mapa calcadas extra colisao fachadas frentes grades grelhas escadas arvores vidros'.split(), ['ler', 'luzes'])
TEMP_['redux'] = ([os.path.join(RX, 'redux'), os.path.join(RX, 'nativo')], 'reduzir mapa colisao grades grelhas'.split(), ['reduzir'])
TEMP_['mapa'] = ([r(f'MUNDO{i}.DAT') for i in range(4)] + [r('COLIS.DAT')], sorted(depende('mapa') - {'iso'}), ['mapa', 'colisao'])
TEMP_['tudo'] = ([RUN, TMP, RX], [p['n'] for p in PASSOS], [p['n'] for p in PASSOS])
MARCA = os.path.join(W, fala('montador.txt', 'builder.txt')); varre = threading.Lock()  # MARCA: a pasta foi criada aqui, entao pode ser limpa
def feito(n): return os.path.exists(os.path.join(FEITO, n))
def limpou(g): return os.path.join(FEITO, 'limpo-' + g)
def limpa():
    if a.guarda or not os.path.exists(MARCA): return
    with varre:
        for g, (alvos, leem, _) in TEMP_.items():
            if not all(map(feito, leem)) or not any(map(os.path.exists, alvos)): continue
            open(limpou(g), 'w').close()  # antes de apagar: se parar no meio, a proxima vez sabe que falta
            for x in alvos:
                try: shutil.rmtree(x) if os.path.isdir(x) else apaga(x)
                except OSError: shutil.rmtree(x, ignore_errors=True)  # arquivo preso por outro programa: tenta de novo no proximo passo
def repoe(alvo):  # um passo que falta precisa de algo ja apagado: refaz quem produz
    mudou = True
    while mudou:
        mudou = False
        for g, (_, leem, fazem) in TEMP_.items():
            if os.path.exists(limpou(g)) and any(n in alvo and not feito(n) for n in leem):
                apaga(limpou(g), *[os.path.join(FEITO, n) for n in fazem]); alvo |= set(fazem); mudou = True
def executa(p):
    t0 = time.time(); diz('##COMECA', p['n'], p['t']); apaga(log(p['n']))
    try:
        if p['j']:
            with cf.ThreadPoolExecutor(a.processos) as ex:
                for f in [ex.submit(roda, c, p['n']) for c in p['c']]: f.result()
        else:
            for c in p['c']: roda(c, p['n'])
        f = [x for x in p['s'] if not os.path.exists(r(x)) or not os.path.getsize(r(x))]
        if f: raise RuntimeError(fala('nao saiu: ', 'not produced: ') + ' '.join(f))
    except Exception as e:
        if not p['o']: raise
        diz('##AVISO', p['n'], fala('pulado:', 'skipped:'), str(e).splitlines()[-1][:200])
    open(os.path.join(FEITO, p['n']), 'w').write(f'{time.time() - t0:.0f}'); diz('##FEITO', p['n'], f'{time.time() - t0:.0f}s'); limpa()
if __name__ == '__main__':
    falta = [x for x in ('GTAIV.exe', 'pc/data/maps', 'pc/data/cdimages/gtxd.img', 'common/data/gtxd.ide', 'common/data/water.dat') if not os.path.exists(os.path.join(G, x))]
    if falta: sys.exit('##ERRO ' + fala('Esta pasta nao e uma instalacao do GTA IV de PC (falta ', 'This folder is not a PC install of GTA IV (missing ') + ', '.join(falta) + ').' + fala(' O jogo precisa estar no seu computador.', ' The game must be installed on this computer.'))
    if not os.path.exists(BL): sys.exit(fala('##ERRO Blender nao encontrado: ', '##ERRO Blender not found: ') + BL)
    if os.path.commonpath([os.path.abspath(G).lower(), SAI.lower()]) == os.path.abspath(G).lower(): sys.exit(fala('##ERRO A pasta de saida nao pode ficar dentro da pasta do GTA IV.', '##ERRO The output folder cannot be inside the GTA IV folder.'))
    if not any(map(os.path.exists, (RUN, FEITO, TMP, RX, T, X))): os.makedirs(W, exist_ok=True); open(MARCA, 'w').close()
    [os.makedirs(d, exist_ok=True) for d in (RUN, LOG, FEITO, TMP, RX)]
    shutil.copytree(AQ, T, dirs_exist_ok=True, ignore=shutil.ignore_patterns('__pycache__')); shutil.copytree(os.path.join(AQ, '..', '..', 'tools', 'redux'), X, dirs_exist_ok=True, ignore=shutil.ignore_patterns('__pycache__')); shutil.copytree(os.path.join(AQ, '..', '..', 'tools', 'mission_adapter'), os.path.join(W, 'tools', 'mission_adapter'), dirs_exist_ok=True, ignore=shutil.ignore_patterns('__pycache__'))
    [copia(os.path.join(AQ, '..', 'src', 'gameplay', f), os.path.join(W, 'engine', 'src', 'gameplay', f)) for f in ('subway_entrances.h', 'niko_bones.h', 'car_names.h')]  # railings.py e cutscenes.py usam
    import json; c_ = os.path.join(X, 'config.json'); j = json.load(open(c_)); j['jogo'] = G; j['ler']['processos'] = a.processos; json.dump(j, open(c_, 'w'), indent=1)
    os.environ.update(TEMP=tmp('temp'), TMP=tmp('temp')); so, sem, refaz = ([y for y in x.split(',') if y] for x in (a.so, a.sem, a.refaz)); [apaga(os.path.join(FEITO, x)) for x in refaz]
    if feito('iso') and not os.path.exists(ISO): apaga(os.path.join(FEITO, 'iso'))  # o jogador apagou a ISO
    alvo = {p['n'] for p in PASSOS if (not so or p['n'] in so) and p['n'] not in sem}; repoe(alvo); so = so and sorted(alvo); sem = [n for n in sem if n not in alvo]; limpa()
    fila = [p for p in PASSOS if (not so or p['n'] in so) and p['n'] not in sem]; nomes = {p['n'] for p in fila}; ok = {p['n'] for p in fila if os.path.exists(os.path.join(FEITO, p['n']))} | ({p['n'] for p in PASSOS} - nomes)
    fila = [p for p in fila if p['n'] not in ok]; diz('##TOTAL', len(PASSOS), len(PASSOS) - len(fila)); vivos, erros = {}, []
    with cf.ThreadPoolExecutor(6) as ex:
        while fila or vivos:
            for p in [p for p in fila if all(d in ok for d in p['d'])]:
                if len(vivos) >= 6: break
                fila.remove(p); vivos[ex.submit(executa, p)] = p
            if not vivos: break  # o que sobrou depende de um passo que falhou
            for f in cf.wait(vivos, return_when=cf.FIRST_COMPLETED)[0]:
                p = vivos.pop(f)
                if f.exception(): erros.append((p, f.exception())); diz('##FALHOU', p['n'], str(f.exception()).splitlines()[-1][:200])
                else: ok.add(p['n'])
    if erros: sys.exit('\n'.join(f"##ERRO {p['t']}: {e}" for p, e in erros))
    diz('##PRONTO', ISO if 'iso' in nomes else RUN)

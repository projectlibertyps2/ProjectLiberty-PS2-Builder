"""r87: the people of Maisonette 9 and Bahama Mamas, read from the club scripts of The Ballad of Gay Tony: who stands, sits or dances where, with which movement. Use: nightclubs.py <GTA IV folder> <output>
Writes CLUB30/CLUB31.DAT (people and patrol points), CLUB30F/M, CLUB31F/M.DAT (movements of that house, women and men) and CLUBP0..14.DAT (bodies).
CLUBnn.DAT: 'CLUB', u32 people, u32 points; people {f32 x, y, z, heading; u8 body, type, seated, fixed; char clip[8]}; points {f32 x, y, z, heading}. Room coordinates, z of the feet.
Types: 1 crowd, 4 walks, 5 staff, 8 doorman, 10 dancer."""
import concurrent.futures, math, os, struct, subprocess, sys
here = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, os.path.join(here, '..', '..', 'tools', 'mission_adapter')); import sco, vm
from vm import L, i2f
game, out = sys.argv[1], sys.argv[2]; I = sco.images(game)['tbogt']
WOMEN = {30: ('f_y_clubeuro_01', 'f_y_hotchick_01', 'f_y_hotchick_02', 'f_y_trendy_01'), 31: ('f_y_pgirl_01', 'f_y_pgirl_02')}
MEN = {30: ('m_y_clubwhite_01', 'm_y_clubblack_01', 'm_y_clubeuro_02', 'm_y_clubeuro_03'), 31: ('m_y_guido_01', 'm_y_guido_02')}
BODIES = [*WOMEN[30], *MEN[30], *WOMEN[31], *MEN[31], 'm_y_doorman_02', 'm_y_barmaison', 'ig_deejay']; KEEP = {1, 3, 4, 5, 6, 8, 10, 12}
# script, table of people, table of movement names, fills the general names, patrol points, movement pack, where the room is on the map (position, quarter turn)
CLUBS = {30: ('ambnightclubm92.sco', 0x1ca7, 1476, 0x4f00, 1534, 'missamb_m9.wad', (-480.887, 153.42, 6.823), 0), 31: ('ambnightclubbm2.sco', 0x1b60, 1716, 0x53f4, 1763, 'missamb_bama.wad', (-390.854, 404.924, 5.099), 1)}
def run(*a, **env):
    r = subprocess.run([sys.executable, '-B', *a], env={**os.environ, **env}, stdin=subprocess.DEVNULL, capture_output=True, text=True, encoding='utf-8', errors='replace')
    if r.returncode: sys.exit(r.stdout[-1500:] + r.stderr[-1500:])
    return r.stdout
if not os.environ.get('ONLY_PLACES') and not os.environ.get('NO_BODIES'):
    def body(i, n):  # the full body and, after it, a lighter one for who is far (same textures, which it does not repeat): file + light body + u32 where it starts
        line = run(os.path.join(here, 'character.py'), game, out, n, f'CLUBP{i}.DAT', PED_EPISODE='TBoGT').strip().splitlines()[-2][:90]; run(os.path.join(here, 'character.py'), game, out, n, f'light{i}.tmp', PED_EPISODE='TBoGT', PED_LIGHT='.38')
        f, g = os.path.join(out, f'CLUBP{i}.DAT'), os.path.join(out, f'light{i}.tmp'); a, b = open(f, 'rb').read(), open(g, 'rb').read(); os.remove(g); nb, nv, nt, ntx = struct.unpack_from('<4I', b); assert ntx == struct.unpack_from('<I', a, 12)[0]
        end = lambda d: 16 + struct.unpack_from('<I', d)[0] * 104 + struct.unpack_from('<I', d, 4)[0] * 28 + struct.unpack_from('<I', d, 8)[0] * 8; ta, tb = (d[(end(d) + 15) & ~15:] for d in (a, b))
        if len(ta) != len(tb): sys.exit(n + ': the light body has other textures')
        a += b'\0' * (-len(a) % 16); open(f, 'wb').write(a + b[:(end(b) + 15) & ~15] + struct.pack('<I', len(a))); print(n, line, '| light', nv, 'vertices', nt, 'triangles', ta == tb)
    with concurrent.futures.ThreadPoolExecutor(4) as T: list(T.map(lambda x: body(*x), enumerate(BODIES)))
if not os.environ.get('ONLY_PLACES') and not os.environ.get('NO_BODIES'): (lambda d: open(os.path.join(out, 'STAFF7.DAT'), 'wb').write(d[:struct.unpack('<I', d[-4:])[0]]))(open(os.path.join(out, 'CLUBP13.DAT'), 'rb').read())  # the counters of both houses
for room, (name, people, names, general, points, pack, O, turn) in CLUBS.items():
    v = vm.VM(sco.Script(I.ler(name), name), lambda v, h, a: 0); v.run(people); v.run(general); txt = lambda i: v.txt(L + 4 * (names + 1 + i)); P, used, count = [], {}, [0, 0]
    def place(x, y, z, r):
        x, y, z = x - O[0], y - O[1], z - O[2]; r = math.radians(r)
        if turn: x, y, r = y, -x, r - math.pi / 2
        return x, y, z, math.atan2(-math.sin(r), -math.cos(r))
    for i in range(v.m[L + 4 * 139]):
        w = [v.m.get(L + 4 * (140 + 15 * i + k), 0) for k in range(15)]; kind, model = w[1], w[13]
        if kind not in KEEP: continue
        a = txt(w[14]).lower() if 0 < w[14] < 15 or w[14] > 17 else ''
        if a.startswith(('girl_', 'guy_', 'wash', 'bath')): continue  # the toilets are not built
        sex = 0 if model in (1, 3, 4) else 1; fixed = int(a.startswith('dj_'))  # the DJ stands in his booth, where nobody walks
        if a.startswith(('male_', 'm_')): sex = 1  # the script gives one man's movement to a woman; the movement decides
        if a.startswith(('female_', 'f_')): sex = 0
        body = BODIES.index('ig_deejay' if a.startswith('dj_') else 'm_y_doorman_02' if model == 8 else 'm_y_barmaison' if kind == 5 and model == 7 else (MEN if sex else WOMEN)[room][count[sex] % len(WOMEN[room])]); count[sex] += 1
        if a: a = used.setdefault((a, sex), ('d' if any(q in a for q in ('dance', 'energy', 'paired', 'dj_')) else 'c') + str(len(used)))
        seat = next((k[0] for k, q in used.items() if q == a), ''); seat = int('sitting' in seat or 'couch' in seat or 'chair' in seat or 'stool' in seat)
        P.append(struct.pack('<4f4B8s', *place(*(i2f(q) for q in w[7:11])), body, {3: 1, 6: 4, 12: 10}.get(kind, kind), seat, fixed, a.encode()))
    Q = [struct.pack('<4f', *place(*(i2f(v.m.get(L + 4 * (points + 1 + 7 * i + k), 0)) for k in range(4)))) for i in range(v.m[L + 4 * points]) if v.m.get(L + 4 * (points + 1 + 7 * i + 4), 0) == 0 and v.m.get(L + 4 * (points + 7 + 7 * i), 0) == 17]
    open(os.path.join(out, f'CLUB{room}.DAT'), 'wb').write(b'CLUB' + struct.pack('<2I', len(P), len(Q)) + b''.join(P) + b''.join(Q)); print(room, len(P), 'people', len(Q), 'points', used)
    GENERAL = ('female_chair_alone', 'female_idle', 'female_stand_chat', 'male_stand_chat', 'girl_a_argue', 'girl_b_argue', 'm_drunk_a', 'm_drunk_b')
    if os.environ.get('ONLY_PLACES'): continue
    for sex, letter, ref, body in ((0, 'F', 'f_y_clubeuro_01', 'CLUBP0.DAT'), (1, 'M', 'm_y_clubwhite_01', 'CLUBP4.DAT')):  # men and women have their bones in a different order: one file each
        mine = {k: q for (k, s_), q in used.items() if s_ == sex}
        clips = [('move_m@generic.wad', ('idle', 'walk')) if sex else ('move_f@girl_club.wad', ('idle', 'walk')), (pack, tuple((k, q) for k, q in mine.items() if k not in GENERAL)), ('missnightclub.wad', tuple((k, q) for k, q in mine.items() if k in GENERAL)),
            ('busted.wad', ((0x7938b290, 'rende_fica'),)), ('amb@flee.wad', (('stand_into_ball', 'agacha'),)), ('dam_ko.wad', (('ko_front', 'cai'), ('ko_back', 'cai_t')))]  # the same reactions of every room
        if sex: clips += [('amb@bouncer_idles_a.wad', (('lookaround_b', 'guard0'), ('shake_legs', 'guard1'), ('crack_knuckles', 'guard2'))), ('amb@bar.wad', (('clean_glass', 'glass'), ('wipe_counter', 'wipe')))]
        t = run(os.path.join(here, 'animations.py'), game, out, ref, body, f'CLUB{room}{letter}.DAT', 'x', EPISODE='TBoGT', CLIPS=repr([c for c in clips if c[1]])); print('\n'.join(l[:78] for l in t.splitlines() if 'KB' in l or 'nao esta' in l))

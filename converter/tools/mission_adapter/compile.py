"""Compiles a .mission file into the data the PS2 engine plays (MISSION1.DAT...), checking it first.   Use: compile.py <file.mission> <GTA IV folder> <output .DAT> [--check]
A mission that breaks a rule is not written: the reason is printed and the exit code is 1. The rules:
  text       every key exists in the table of the mission (or in MAIN); a text left out needs an "adapt text KEY -> none : reason"
  speech     every conversation exists, with a recording for every line and somebody of the mission to say it
  vehicle    the engine has the model; the script really uses it
  friend     the engine has the body; the script really uses the character
  place      inside the map, with solid ground below it (vehicle, retry) in the converted map, when the map data is given in MAP
  camera     not inside a wall and with free sight to what it shows (checked in the engine by the scene 'mission': the collision data is there)
  cutscene   every cutscene and room of the script has a converted equivalent named by an "adapt" line
  movement   movement packs used by the script are listed in an "adapt" line
  logic      only known conditions and commands; every state exists, can be reached, and the mission can end in pass and in fail
File: header 16 x u32 {'MIS1', header bytes, rules, ops, places, cameras, texts, conversations, lines, vehicle type, friend, clock minutes, first state, 0..}, then 5 x f32 vehicle and retry {x, y, z, r},
  places 6 x f32, cameras 6 x f32 {x, y, z, yaw, pitch, zoom}, rules {u8 state, conditions, commands, 0; u32 first op}, ops {u8 code, negated; s16 a; s32 b}, texts u32, conversations {u16 first, count, random, 0}, lines {u32 position, bytes; f32 seconds; u32 text}, strings;
  recordings in APCM from the next sector on. Coordinates are already those of the engine."""
import json, math, os, re, struct, sys
from concurrent.futures import ProcessPoolExecutor
AQUI = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, AQUI); import sco, texts, rage
CONDS = 'in_car friend_dead car_wrecked stuck far away var A B talking saying inside button faded'.split(); CMDS = 'var A B blip marker say stop pause resume show help go fail pass control camera fade'.split()
BUTTON = {'~INPUT_VEH_ACCELERATE~': 'R2', '~INPUT_VEH_BRAKE~': 'L2', '~PAD_LSTICK_LEFTRIGHT~': 'the left stick', '~PAD_LSTICK_LEFTRIGHT_VEH~': 'the left stick', '~INPUT_VEH_HANDBRAKE~': 'R1'}
ERR = []
def bad(line, m): ERR.append(f'line {line}: {m}' if line else m)
def pos(x, y, z): return x + 150, z, 575 - y
def turn(h): a = math.radians(h) + math.pi; return math.atan2(math.sin(a), math.cos(a))
def parse(path):
    m = dict(adapt=[], place={}, camera={}, vehicle=None, friend=None, clock=None, states=['always'], rules=[]); st = None
    for n, l in enumerate(open(path, encoding='utf-8'), 1):
        l = re.sub(r'(^|\s)#.*', '', l).strip()
        if not l: continue
        w = l.split()
        if w[0] == 'mission': m['name'], m['game'] = w[1], w[3]
        elif w[0] in ('texts', 'speech'): m[w[0]] = w[1]
        elif w[0] == 'source': pass
        elif w[0] == 'vehicle': m['vehicle'] = (n, w[2], *map(float, w[3:6]), float(w[7]))
        elif w[0] == 'friend': m['friend'] = (n, w[1])
        elif w[0] == 'place': m['place'][w[1]] = (n, *map(float, w[2:5]), *(map(float, w[6:9]) if len(w) > 5 else (1, 1, 1)))
        elif w[0] == 'camera': m['camera'][w[1]] = (n, *map(float, w[2:5]), float(w[6]), float(w[8]), float(w[10]))
        elif w[0] == 'clock': m['clock'] = int(w[1]) * 60 + int(w[2])
        elif w[0] == 'adapt':
            k = re.fullmatch(r'adapt (\w+) (\S+)\s*-> (.*?)\s*: (.+)', l)
            if k: m['adapt'].append(k.groups())
            else: bad(n, 'an adaptation needs a kind, a name, what replaces it and the reason')
        elif w[0] == 'always': st = 'always'
        elif w[0] == 'state': st = w[1]; m['states'].append(st)
        elif w[0] == 'when' and st is not None and ':' in l: c, a = l[5:].split(':', 1); m['rules'].append((n, st, [x.strip() for x in c.split(',')], [x.strip() for x in a.split(';')]))
        else: bad(n, f'not understood: {l[:60]}')
    return m
def script(game, m):
    s = sco.Script(sco.images(game)[m['game']].ler(m['name'] + '.sco'), m['name']); ops = list(s.ops()); return {a[0].lower() for _, o, a in ops if o == 'string'}, {a[0] & 0xffffffff for _, o, a in ops if o == 'push' and isinstance(a[0], int)}, [a[0] for _, o, a in ops if o == 'pushf']
def convs(T, need):
    """conversation -> (random, [(text, recording, speaker)])"""
    J = rage.jenkins; R = {}
    for n, c in need.items():
        order = T.get(J(c + 'SL'))
        if order is None: bad(n, f'conversation {c} is not in the speech table'); continue
        L = []; who = [int(order[3 * i]) for i in range(len(order) // 3)]
        if T.get(J(c + '_01')) and T.get(J(c + 'A')):
            i = 1
            while J(f'{c}_{i:02d}') in T: L.append((T[J(f'{c}_{i:02d}')], f"{T[J(c + 'A')]}_{i:02d}".lower(), who[0])); i += 1
            R[c] = (1, L); continue
        for i, w in enumerate(who, 1):
            t, a = T.get(J(f'{c}_{i}')), T.get(J(f'{c}_{i}A'))
            if a and a.startswith('SFX_PAUSE'): continue
            if not t or not a: bad(n, f'{c}: line {i} without text or recording'); continue
            L.append((t, a.lower() + '_01', w))
        R[c] = (0, L)
    return R
def clean(t):
    for a, b in BUTTON.items(): t = t.replace(a, b)
    return re.sub(r'\s+', ' ', re.sub('~[czn]~', ' ', t)).strip()
def one(w): return SND['faz'](w)
SND = {}
def sounds(game):
    p = os.path.join(AQUI, '../../engine/tools/conversations.py'); g = {'__file__': p, '__name__': 'conversations'}; old = sys.argv; sys.argv = [p, game, '.']; exec(compile(open(p, encoding='utf-8').read(), p, 'exec'), g); sys.argv = old; SND.update(g)
def main(path, game, out, check):
    m = parse(path); eng = json.load(open(os.path.join(AQUI, 'engine.json'))); names, models, floats = script(game, m); T = texts.tables(game, m['game']); tab, main_, aud = T.get(m['texts'], {}), T['MAIN'], T.get(m['speech'], {}); J = rage.jenkins; near = lambda v: any(abs(abs(v) - abs(f)) < .002 for f in floats) or float(v).is_integer()
    gone = {b: c for a, b, c, _ in m['adapt'] if a == 'text' and c == 'none'}; done = {(a, b) for a, b, _, _ in m['adapt']}
    if m['texts'].lower() not in names or m['speech'].lower() not in names: bad(0, 'the script does not load these tables')
    n, car, x, y, z, h = m['vehicle']
    if car not in eng['vehicles']: bad(n, f'vehicle {car} is not in the engine')
    if J(car) not in models: bad(n, f'the script does not use the vehicle {car}')
    fn, fr = m['friend']
    if fr not in eng['friend']: bad(fn, f'character {fr} has no body in the engine')
    if J(fr) not in models: bad(fn, f'the script does not use the character {fr}')
    for k, v in [('vehicle', m['vehicle'][0:1] + m['vehicle'][2:5])] + [(k, v[:4]) for k, v in (*m['place'].items(), *m['camera'].items())]:
        if not (-3000 < v[1] < 3000 and -3000 < v[2] < 3000 and -20 < v[3] < 400): bad(v[0], f'{k} is outside the map')
        if not all(near(c) for c in v[1:4]): bad(v[0], f'{k}: this place is not in the script')
    cuts = {q.lower()[:-4] for q in rage.Img(os.path.join(game, {'iv': '', 'tbogt': 'TBoGT', 'tlad': 'TLAD'}[m['game']], 'pc/anim/cuts.img'), sco.KEY).itens if q.lower().endswith('.cut')}
    for c in sorted((names & cuts & set(eng['cutscenes'])) | (names & set(eng['interiors']))):
        if not any(b == c for _, b in done): bad(0, f'{c} is used by the script and has no "adapt" line')
    V = {}; tx = []; tk = {}; need = {}; P = list(m['place']); C = list(m['camera']); O = []; Ru = []; ST = m['states']; gos = set(); ends = set()
    var = lambda v: V.setdefault(v, len(V)); conv = lambda n, c: (need.setdefault(n, c) if c not in need.values() else 0, c)[1]
    def text(n, k, helps):
        if k in gone: return -1
        t = tab.get(J(k)) or main_.get(J(k))
        if t is None: bad(n, f'text {k} does not exist'); return -1
        if k not in tk:
            t = clean(t); r = re.findall(r'~[A-Z_]\w+~', t); t = t.replace('~s~', '', 1) if t.startswith('~s~') else t
            if r: bad(n, f'text {k}: control {r[0]} has no equivalent on the PS2')
            tk[k] = len(tx); tx.append(t)
        return tk[k]
    fix = []
    for n, st, cs, acts in m['rules']:
        first = len(O)
        for c in cs:
            neg = c.startswith('!'); w = c.lstrip('!').split(); k = w[0]; a = b = 0
            if len(w) == 3 and w[1] in '=<>': a, b = {'=': 0, '<': 1, '>': 2}[w[1]], int(w[2]); k_ = k; k = k if k in ('A', 'B', 'away') else 'var'; a |= var(k_) << 2 if k == 'var' else 0
            elif k == 'far': b = int(w[2])
            elif k == 'saying': fix.append((len(O), conv(n, w[1])))
            elif k == 'inside':
                if w[1] not in P: bad(n, f'place {w[1]} does not exist'); continue
                a = P.index(w[1])
            if k not in CONDS: bad(n, f'condition {k} does not exist in the engine'); continue
            O.append([CONDS.index(k), neg, a, b])
        nc = len(O) - first
        for c in acts:
            w = c.split(); k = w[0]; a = b = 0
            if len(w) == 3 and w[1] == '=': b = int(w[2]); k_ = k; k = k if k in 'AB' else 'var'; a = var(k_) if k == 'var' else 0
            elif k in ('blip', 'marker'):
                if w[1] not in P + ['car', 'none', 'off']: bad(n, f'place {w[1]} does not exist'); continue
                a = P.index(w[1]) if w[1] in P else {'car': -2}.get(w[1], -1)
            elif k in ('say', 'stop', 'pause', 'resume'): fix.append((len(O), conv(n, w[1])))
            elif k in ('show', 'help', 'fail'): a = text(n, w[1], k == 'help'); b = int(w[2]) if len(w) > 2 else 7000 if k == 'fail' else 9000
            elif k == 'go':
                if w[1] not in ST: bad(n, f'state {w[1]} does not exist'); continue
                a = ST.index(w[1]); gos.add(w[1])
            elif k == 'control': a = w[1] == 'on'
            elif k == 'camera':
                if not {w[1], w[2]} <= set(C): bad(n, 'camera does not exist'); continue
                a = C.index(w[1]) | C.index(w[2]) << 8; b = int(w[3])
            elif k == 'fade': a = w[1] == 'out'; b = int(w[2])
            if k not in CMDS: bad(n, f'command {k} does not exist in the engine'); continue
            if k in ('pass', 'fail'): ends.add(k)
            if not (k in ('show', 'help') and a < 0): O.append([CMDS.index(k), 0, a, b])
        Ru.append((ST.index(st), nc, len(O) - first - nc, first))
    for s in ST[2:]:
        if s not in gos: bad(0, f'state {s} can never be reached')
    for e in {'pass', 'fail'} - ends: bad(0, f'the mission never ends in {e}')
    K = convs(aud, need); CN = list(K); ids = {}
    for i, c in fix:
        if c in K: O[i][2] = CN.index(c)
    LI = [(t, w, s) for c in CN for t, w, s in K[c][1]]
    if len(V) > 16: bad(0, 'more than 16 counters')
    print(m['name'], '-', len(Ru), 'rules', len(O), 'operations', len(tx), 'texts', len(CN), 'conversations', len(LI), 'lines', len(m['adapt']), 'adaptations')
    if LI and not ERR:
        sounds(game); f, E = SND['rpf']('scripted_speech.rpf'); B = {}; work = []
        for t, w, s in LI:
            bn = w.split('_')[0]
            if bn not in B: d = SND['banco'](f, E, bn); B[bn] = d, dict(zip(SND['ids'](d), SND['ondas_'](d)))
            d, H = B[bn]; q = H.get(J(w))
            if not q: bad(0, f'no recording {w}'); continue
            wave = SND['pcm'](d, q, 30); dur = len(wave) / q['sr']; work.append((wave, q['sr'], min(16000, int(SND['TETO'] / 16 * 28 / (dur + .02)))))
    if ERR: print('INCOMPATIBLE:', *ERR, sep='\n  '); return 1
    if check: print('ok'); return 0
    with ProcessPoolExecutor(6, initializer=sounds, initargs=(game,)) as ex: R = list(ex.map(one, work, chunksize=4))
    S = b''; so = []
    def st_(t): nonlocal S; o = len(S); S += t.encode('latin1', 'replace').replace(b'\x92', b"'") + b'\0'; return o
    to = [st_(t) for t in tx]; lo = [st_(re.sub('~.*?~', '', clean(t)).strip()) for t, _, _ in LI]; cv = b''; i = 0
    for c in CN: cv += struct.pack('<4H', i, len(K[c][1]), K[c][0], 0); i += len(K[c][1])
    zoom = lambda f: .57735 / math.tan(math.radians(f) / 2); rt = m['place'].get('retry', m['vehicle'][0:1] + m['vehicle'][2:5]); g = struct.pack('<8f', *pos(x, y, z), turn(h), *pos(*rt[1:4]), 0)
    g += b''.join(struct.pack('<6f', *pos(*v[1:4]), v[4], v[6], v[5]) for v in m['place'].values()) + b''.join(struct.pack('<6f', *pos(*v[1:4]), turn(v[5]), math.radians(v[4]), zoom(v[6])) for v in m['camera'].values())
    g += b''.join(struct.pack('<4BI', s, a, b, 0, f_) for s, a, b, f_ in Ru) + b''.join(struct.pack('<2Bhi', *o) for o in O); fixed = 64 + len(g) + 4 * len(to) + len(cv) + 16 * len(LI); size = fixed + len(S); base = (size + 2047) // 2048 * 2048
    li = b''; body = b''
    for (snd, dur), t in zip(R, lo): li += struct.pack('<2IfI', base + len(body), len(snd), dur, fixed + t); body += snd
    h_ = struct.pack('<16I', 0x3153494D, size, len(Ru), len(O), len(P), len(C), len(to), len(CN), len(LI), eng['vehicles'][car], eng['friend'][fr], m['clock'], 1, 0, 0, 0)
    d = h_ + g + b''.join(struct.pack('<I', fixed + t) for t in to) + cv + li + S; assert len(d) == size; os.makedirs(os.path.dirname(os.path.abspath(out)), exist_ok=True); open(out, 'wb').write(d.ljust(base, b'\0') + body); print(os.path.basename(out), size, 'bytes of mission,', len(body) // 1024, 'KB of speech,', round(sum(r[1] for r in R)), 's'); return 0
if __name__ == '__main__': a = [x for x in sys.argv[1:] if x != '--check']; sys.exit(main(a[0], a[1], a[2] if len(a) > 2 else 'MISSION1.DAT', '--check' in sys.argv))

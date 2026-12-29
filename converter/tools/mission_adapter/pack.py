"""Packs the original scripts so that the PS2 engine runs them: SCRIPTS.DAT (instructions, texts, globals) and SPEECH.DAT (recordings).   Use: pack.py <GTA IV folder> <output folder> [--no-speech]
Everything is found by reading the scripts of missions/order.txt: the scripts they start, the text tables they load and the recordings of those tables. No mission has code of its own here.
Formats: see engine/src/gameplay/script_vm.c. The instructions stay as in the game; only the 4 bytes of each native call become an index into the list of natives of the script."""
import json, os, re, struct, sys
from concurrent.futures import ProcessPoolExecutor
AQUI = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, AQUI); import sco, texts, rage, flow
J = rage.jenkins; NAME = json.load(open(os.path.join(AQUI, 'native_names.json'))); BASE = ['speechcontrol']
SKIP = {'spcellphoneendcall', 'spcellphonecalling', 'spcellphone', 'spcellphonemain'}  # the phone of the engine answers in their place (script_natives.c)
# what each button of the original is on the PS2 controls of this engine
BUTTON = {'PICKUP': 'L1', 'FRONTEND_ACCEPT': 'X', 'ACCEPT': 'X', 'PHONE_ACCEPT': 'X', 'AIM': 'L2', 'ATTACK': 'R2', 'VEH_EXIT': 'Triangle', 'ENTER': 'Triangle', 'VEH_HORN': 'L3', 'FRONTEND_CANCEL': 'Circle', 'CANCEL': 'Circle', 'PHONE_CANCEL': 'Circle', 'SPRINT': 'X', 'JUMP': 'Square', 'PHONE_TAKE_OUT': 'Up', 'VEH_BRAKE': 'L2', 'VEH_ACCELERATE': 'R2', 'VEH_HANDBRAKE': 'R1', 'VEH_HEADLIGHT': 'Square', 'VEH_CIN_CAM': 'Circle', 'VEH_ATTACK': 'L1', 'MELEE_ATTACK1': 'Circle', 'MELEE_ATTACK2': 'Triangle', 'FRONTEND_PAUSE': 'Start', 'VEH_NEXT_RADIO': 'Right', 'VEH_PREV_RADIO': 'Left',
    'PAD_LSTICK_ALL': 'the left stick', 'PAD_RSTICK_ALL': 'the right stick', 'PAD_LSTICK_UPDOWN': 'the left stick', 'PAD_LSTICK_LEFTRIGHT': 'the left stick', 'PAD_RSTICK_UP': 'the right stick down', 'PAD_RSTICK_UPDOWN': 'the right stick', 'PAD_RSTICK_LEFTRIGHT': 'the right stick', 'PAD_LB': 'L1', 'PAD_RB': 'R1', 'PAD_LT': 'L2', 'PAD_RT': 'R2', 'PAD_Y': 'Triangle', 'PAD_X': 'Square', 'PAD_A': 'X', 'PAD_B': 'Circle', 'PAD_UP': 'Up', 'PAD_DOWN': 'Down', 'PAD_LEFT': 'Left', 'PAD_RIGHT': 'Right', 'PAD_BACK': 'Select', 'PAD_START': 'Start', 'PAD_DPAD_DOWN': 'Down', 'PAD_DPAD_UP': 'Up', 'PAD_DPAD_ALL': 'the D-pad', 'PAD_DPAD_LEFTRIGHT': 'Left and Right'}
def clean(t):
    t = re.sub(r'~([A-Z_0-9]{3,})~', lambda m: BUTTON.get(m[1].replace('INPUT_', '', 1), '') if not m[1].startswith(('BLIP', 'COL')) else '', t); t = re.sub(r'~n~', ' ', t); t = re.sub(r'<br ?/?>', '\x01', t); t = re.sub(r'</?a[^>]*>', '', t)
    return re.sub(r'\s+', ' ', t).strip().replace('\x01', '~n~').encode('latin1', 'replace').replace(b'\x92', b"'").replace(b'\x93', b'"').replace(b'\x94', b'"')
def al(b, n=16): return b + bytes(-len(b) % n)
def order():
    return [l.split('#')[0].split()[0] for l in open(os.path.join(AQUI, 'missions', 'order.txt'), encoding='utf-8') if l.split('#')[0].strip()]
def reach(I, names):
    """the scripts, with the ones they start; name -> Script"""
    R, todo = {}, list(names); have = {n[:-4].lower(): n for n in I.itens if n.lower().endswith('.sco')}
    while todo:
        n = todo.pop().lower()
        if n in R or n in SKIP or n not in have: continue
        s = R[n] = sco.Script(I.ler(have[n]), n); L = list(s.ops())
        if any(o == 'native' and NAME.get('%08x' % a[2], '') in ('REQUEST_SCRIPT', 'START_NEW_SCRIPT', 'START_NEW_SCRIPT_WITH_ARGS') for _, o, a in L): todo += [a[0] for _, o, a in L if o == 'string' and a[0].lower() in have and not a[0].lower().startswith('dating')]
    return R
def code(s):
    c = bytearray(s.code); N = []
    for o, n, a in s.ops():
        if n == 'native':
            if a[2] not in N: N.append(a[2])
            struct.pack_into('<I', c, o + 3, N.index(a[2]))
    c = al(bytes(c)); l = struct.pack(f'<{len(s.locals)}I', *s.locals); h = struct.pack('<8I', 0x314F4353, len(s.code), len(s.locals), len(N), 32, 32 + len(c), 32 + len(c) + len(l), 0)
    return h + c + l + struct.pack(f'<{len(N)}I', *N), N
def globs(R, g):
    """the pages of globals the scripts touch, with the values main.sco gives them"""
    use = {}
    for s in R.values():
        L = list(s.ops())
        for i, (o, n, a) in enumerate(L[:-1]):
            if L[i + 1][1] != 'global' or n not in ('push', 'pushs'): continue
            b = a[0]; end = b + 1; q = i + 2; off = 0
            if L[q][1] == 'push' and L[q + 1][1] == 'add': off = L[q][2][0] // 4; q += 2
            if L[q][1] == 'array' and L[i - 1][1] in ('push', 'pushs'): end = b + off + 1 + (g[b + off] if g[b + off] < 4000 else 0) * L[i - 1][2][0]
            use[b] = max(use.get(b, 0), end, b + off + 64)
    for b, n in ((91, 160), (8394, 1), (8499, 130), (9921, 10), (10978, 1), (13391, 1 + 73 * 28), (15605, 61), (15654, 101), (15946, 1 + 111 * 61)): use[b] = max(use.get(b, 0), b + n)  # what story.c hands over
    P = []
    for b, e in sorted(use.items()):
        if P and b <= P[-1][1] + 32: P[-1][1] = max(P[-1][1], e)
        else: P.append([b, e])
    P = [[b, min(e, len(g))] for b, e in P]; h = struct.pack('<I', len(P)); at = 4 + 16 * len(P); d = b''  # each region only takes memory when a script touches it; the file has just the values that are not zero
    for b, e in P: v = [(i - b, g[i]) for i in range(b, e) if g[i]]; h += struct.pack('<4I', b, e - b, len(v), at + len(d)); d += b''.join(struct.pack('<Ii', *x) for x in v)
    return h + d
def words(s): return {a[0] for _, o, a in s.ops() if o == 'string'}
def sounds(game):
    p = os.path.join(AQUI, '../../engine/tools/conversations.py'); g = {'__file__': p, '__name__': 'conversations'}; old = sys.argv; sys.argv = [p, game, '.']; exec(compile(open(p, encoding='utf-8').read(), p, 'exec'), g); sys.argv = old; SND.update(g)
SND = {}; KEEP = {J(p + c): 1 for p in ('CONT_',) for c in [a + str(i) + b for a in 'FCG' for i in range(1, 27) for b in ('', 'b')] + ['DI', 'MA', 'BU', 'AA', 'MD']} | {J(f'M_{i}'): 1 for i in range(1, 100)} | {J(f'TM_NAME_{i}'): 1 for i in range(100)} | {J('UNREAD_MESSAGES'): 1}
def bank(job):
    """one bank: every recording asked, ready for the SPU2"""
    bn, want = job; f, E = SND.setdefault('RPF_', None) or SND['rpf']('scripted_speech.rpf'); SND['RPF_'] = (f, E); out = {}
    try: d = SND['banco'](f, E, bn)
    except Exception: return out
    H = dict(zip(SND['ids'](d), SND['ondas_'](d)))
    for w in want:
        q = H.get(J(w + '_01')) or H.get(J(w))
        if q: y = SND['pcm'](d, q, 30); dur = len(y) / q['sr']; out[w] = SND['faz']((y, q['sr'], min(16000, int(SND['TETO'] / 16 * 28 / (dur + .02)))))
    return out
def main(game, out, speech=True):
    I = sco.images(game)['iv']; miss = order(); R = reach(I, BASE + miss); T = texts.tables(game, 'iv'); up = {k.lower(): k for k in T}; items = {}; W = set().union(*map(words, R.values())); tabs = set()
    for n, s in R.items():
        items[n], N = code(s); L = words(s); tabs |= {up[w.lower()] for w in L if w.lower() in up and w.upper() != 'MAIN'}
    if any(b[1] == 'global' and a[1].startswith('push') and a[2] and a[2][0] == 968 for s in R.values() for L in [list(s.ops())] for a, b in zip(L, L[1:])): tabs |= {t for t in T if t == 'EMAILBK' or re.fullmatch(r'EBK\d+', t)}  # a mission that writes to Niko needs the texts of the mail
    items['=flow'], G, calls, _, _ = flow.build(game, set(miss)); tabs |= {up[t.lower()] for t in calls if t.lower() in up}
    names = set(); need = {}; TB = {}
    for t in sorted(tabs):
        K = T[t]; rec = {}
        if t.lower().endswith(('au', 'aud')) or t == 'GCKKC1A':
            for v in K.values():
                v = v.strip()
                if re.fullmatch(r"[A-Za-z0-9']+_[A-Za-z0-9_']+", v) and not v.startswith('SFX'): rec[v] = 1
        TB[t] = K, rec
        for r in rec: need.setdefault(r.split('_')[0].lower(), set()).add(r.lower())
    body = {}
    if speech:
        sounds(game)
        with ProcessPoolExecutor(6, initializer=sounds, initargs=(game,)) as ex:
            for r in ex.map(bank, sorted((b, sorted(w)) for b, w in need.items())): body.update(r)
        pos = {}; o = 0
        with open(os.path.join(out, 'SPEECH.DAT'), 'wb') as f:
            for w, (snd, dur) in body.items(): pos[w] = o, len(snd), int(dur * 1000); f.write(snd); o += len(snd)
            f.write(bytes(-o % 2048))
        json.dump(pos, open(os.path.join(out, '..', 'speech.json'), 'w'))
    else: p = os.path.join(out, '..', 'speech.json'); pos = json.load(open(p)) if os.path.exists(p) else {}
    lost = [r for _, rec in TB.values() for r in rec if r.lower() not in pos]
    def table(K, rec):
        ks = sorted(K); st = b'\0'; H = b''; at = 16 + 8 * len(ks)
        rs = sorted((J(r), pos[r.lower()]) for r in rec if r.lower() in pos); rs = [x for i, x in enumerate(rs) if not i or x[0] != rs[i - 1][0]]; at2 = at + 16 * len(rs)
        for k in ks: H += struct.pack('<2I', k, at2 + len(st)); st += clean(K[k]) + b'\0'
        return struct.pack('<4I', len(ks), len(rs), 16, at) + H + b''.join(struct.pack('<4I', h, *p) for h, p in rs) + st
    for t, (K, rec) in TB.items(): items['#' + t] = table(K, rec)
    pd = {J(w) for w in words(sco.Script(I.ler(next(x for x in I.itens if x.lower() == 'main.sco')), 'main')) if w.startswith('PD_')} | {J(w) for w in ('PC_SSL_TT0', 'PC_SSL_OP1', 'PC_CSW_TT0', 'PC_CSW_TT1', 'PC_CSW_TT3')}  # the records of the police computer
    hs = {J(w) for w in W}; items['#MAIN'] = table({k: v for k, v in T['MAIN'].items() if k in hs or k in pd or KEEP.get(k)}, {}); items['=globals'] = globs(R, G)
    items['#SMS'] = table({k: T['MAIN'][k] for k in (J(f'TM_{a}_{i}') for a in range(100) for i in range(1, 60)) if k in T['MAIN']}, {})  # text messages of the phone: read only while the page is open
    extra = os.path.join(out, '..', 'script_items.json')  # people, objects, paths: written by the other steps
    toc = b''; data = b''; sec = (16 + 32 * len(items) + 2047) // 2048
    for n, b in items.items(): toc += struct.pack('<24s2I', n.encode(), sec + len(data) // 2048, len(b)); data += al(b, 2048)
    open(os.path.join(out, 'SCRIPTS.DAT'), 'wb').write(al(struct.pack('<4I', 0x31524353, len(items), 0, 0) + toc, 2048) + data)
    print(len(miss), 'missions,', len(R), 'scripts,', len(TB), 'text tables,', len(pos), 'recordings', sum(p[1] for p in pos.values()) >> 20, 'MB,', len(lost), 'without a recording', lost[:8], '; SCRIPTS.DAT', len(data) >> 10, 'KB; globals', len(items['=globals']) >> 10, 'KB; main texts', len(items['#MAIN']) >> 10, 'KB')
    print({n: len(b) >> 10 for n, b in items.items()})
if __name__ == '__main__': a = [x for x in sys.argv[1:] if not x.startswith('--')]; main(a[0], a[1], '--no-speech' not in sys.argv)

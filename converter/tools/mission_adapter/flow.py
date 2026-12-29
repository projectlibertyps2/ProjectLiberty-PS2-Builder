"""The story of the original, taken from main.sco itself: its set-up code runs here (vm.py) and leaves in memory, for each of the 28 characters, the list of commands of his part of the story
("DO MISSION", "PHONE_PLAYER", "SYNCHRONISATION_WALL"...), the table of missions and the places where they start. The engine follows these lists (engine/src/gameplay/story.c); nothing is written by hand.
Item "=flow": u32 {commands, missions, commands at, missions at, strands at, texts at}; command {u8 op, s8 who, s16 mission; s32 p[4]; u16 label, table} (24 bytes, texts as offsets, 0 = none);
mission {u8 strand, index, type, ready; s16 number, icon; float x, y, z; u8 foot, car, titled, 0; char key[8]; char script[24]} (56 bytes); strand {u16 first, count; char name[12]} x 28."""
import json, os, struct, sys
AQUI = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, AQUI); import sco, vm, rage
CONTACT, TRIGGER, STRANDS, PEOPLE = 9387, 26758, 28, 15946
class Main:
    """main.sco after its first moments, with its memory"""
    def __init__(s, I):
        N = json.load(open(os.path.join(AQUI, 'native_names.json'))); have = {n.lower(): n for n in I.itens}; s.clean = sco.Script(I.ler(have['startup.sco'])).globals; s.sc = sco.Script(I.ler(have['main.sco']), 'main'); s.waits = 0
        def native(v, h, a):
            n = N.get('%08x' % h, '')
            if n == 'WAIT':
                s.waits += 1
                if s.waits > 4: raise vm.Stop('ready')
                return 0
            if n == 'GET_GAME_TIMER': v.m[a[0]] = s.waits * 33; return 0
            if n in ('SET_BIT', 'CLEAR_BIT'): x = v.rd(a[0]); v.m[a[0]] = vm.s32(x | 1 << a[1] if n[0] == 'S' else x & ~(1 << a[1])); return 0
            if n == 'IS_BIT_SET': return a[0] >> a[1] & 1
            return int(n.startswith('HAS_') and 'LOADED' in n or n in ('IS_PLAYER_PLAYING', 'IS_SCREEN_FADED_IN', 'GET_PLAYER_CHAR'))
        s.v = vm.VM(s.sc, native, {vm.G + 4 * i: x for i, x in enumerate(s.clean) if x})
        try: s.v.run(0, (), 10 ** 8)
        except vm.Stop as e: assert str(e) == 'ready', (e, hex(s.v.pc))
        # the script "initial" fills the phone book
        w = vm.VM(sco.Script(I.ler(have['initial.sco']), 'initial'), native); own = {k: x for k, x in s.v.m.items() if k < vm.G}; mine = w.m; w.m = s.v.m; w.text, w.tx = s.v.text, s.v.tx; w.m.update(mine); s.waits = 0
        try: w.run(0, (), 10 ** 7)
        except vm.Stop as e: pass
        for k in [k for k in s.v.m if k < vm.G or k >= vm.K]: del s.v.m[k]
        s.v.m.update(own)
    def g(s, i): return s.v.m.get(vm.G + 4 * i, 0)
    def f(s, i): return vm.i2f(s.g(i))
    def t(s, i): x = s.g(i); return s.v.text[(x - vm.T) // 4] if x >= vm.T else ''
    def globals(s):
        """the values the globals have when the first mission begins; a text goes to the words it takes, as in the game"""
        out = list(s.clean); n = len(out)
        for i in range(n):
            x = s.g(i)
            if x < vm.T: out[i] = x if not (vm.L <= x < vm.G) else 0
        for i in range(n):
            if s.g(i) >= vm.T:
                b = s.t(i).encode('latin1') + b'\0'; b += bytes(-len(b) % 4)
                for k in range(len(b) // 4): out[i + k] = struct.unpack_from('<i', b, 4 * k)[0]
        return out
    def programs(s):
        L = list(s.sc.ops()); at = None; P = []
        for i, (o, n, a) in enumerate(L):
            if n == 'enter': at = o
            if n == 'string' and a[0].startswith('START:') and 'SETUP_MISSION_FLOW' in a[0]: P.append((at, next(L[j][2][0] for j in range(i, i + 4000) if L[j + 1][1] == 'global' and L[j][1] in ('push', 'pushs') and 33000 < L[j][2][0] < 65055)))
        for e, b in P: s.v.st.clear(); s.v.run(e, (), 10 ** 7)
        return [b for _, b in P]
def build(game, ready):
    I = sco.images(game)['iv']; M = Main(I); base = M.globals(); n = M.g(32639); T = b'\0'; pos = {'': 0}; miss = b''; tabs = set(); info = []
    def txt(x):
        nonlocal T
        if x not in pos: pos[x] = len(T); T += x.encode('latin1') + b'\0'
        return pos[x]
    for i in range(n):
        b = TRIGGER + 1 + 28 * i; strand, idx, num, kind, cp = (M.g(b + k) for k in range(5)); c = CONTACT + 1 + 7 * cp if cp < 50 else 0; name = M.t(b + 9).lower()
        miss += struct.pack('<4BHh3f4B8s24s', strand, idx, kind, int(name in ready), num & 0xffff, M.g(c + 3) if c else 0, *((M.f(c), M.f(c + 1), M.f(c + 2)) if c else (0, 0, 0)), int(bool(c and M.g(c + 4))), int(bool(c and M.g(c + 5))), int(bool(M.g(b + 27) & 4)), 0, M.t(b + 5).encode()[:7], name.encode()[:23]); info.append((strand, idx, kind, name, num, cp))
    names = [M.t(PEOPLE + 1 + 111 * i + 35) for i in range(STRANDS)]; P = M.programs(); cmd = b''; st = {}; total = 0
    # whose list is it: the first mission it starts tells (the strand of the trigger with that name); the original goes from 0 on in the same order as the lists
    key = {nm: i for i, nm in enumerate(names) if nm}; L = list(M.sc.ops()); order = []
    for o, k, a in L:
        if k == 'string' and a[0].startswith('START:') and 'SETUP_MISSION_FLOW' in a[0]: w, q = a[0].split()[1].split('_')[:2]; order.append(key.get(w[0] + q, -1))
    for who, b in zip(order, P):
        k = M.g(b); first = total
        for i in range(k):
            w = [M.g(b + 1 + 20 * i + j) for j in range(20)]
            if w[0] == 0 and not any(w) and i and M.g(b + 1 + 20 * (i - 1)) == 146: break
            lab, tab = M.t(b + 1 + 20 * i + 11), M.t(b + 1 + 20 * i + 15)
            if w[0] in (22, 23) and lab.endswith(('AU', 'AUD')): lab, tab = tab, lab  # some commands have the table first
            if tab and 22 <= w[0] <= 47: tabs.add(tab)
            cmd += struct.pack('<Bbh4i2H', w[0] & 255, w[2] if -128 < w[2] < 128 else 0, w[1], *w[6:10], txt(lab), txt(tab)); total += 1
        st[who] = (first, total - first)
    while len(T) % 4: T += b'\0'
    S = b''.join(struct.pack('<2H12s', *st.get(i, (0, 0)), names[i].encode()[:11]) for i in range(STRANDS)); a = 24; b = a + len(cmd); c = b + len(miss); d = c + len(S)
    return struct.pack('<6I', total, n, a, b, c, d) + cmd + miss + S + T, base, tabs, info, st
if __name__ == '__main__':
    F, base, tabs, info, st = build(sys.argv[1], set()); print(len(F), 'bytes', st); print(sorted(tabs)); print([x for x in info if x[0] < 7 and x[2] < 4])

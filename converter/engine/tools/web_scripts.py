"""The sites of the game that are filled in by scripts (web*.sco: the dating site, the careers of the lawyers...). Used by internet.py: runs the original script of a page and gives back
the HTML it writes in each named place of the page, once for every state of the story the script looks at, and what each of its buttons does (the page it opens, the values it leaves in the globals)."""
import itertools, json, os, sys
AQUI = os.path.dirname(os.path.abspath(__file__)); MA = os.path.join(AQUI, '..', '..', 'tools', 'mission_adapter'); sys.path.insert(0, MA)
import sco, vm, flow
OWN = [(830, 960), (967, 1400 - 1)]  # the browser and the mailbox themselves: not a state of the story
URL, EVENT, GO, GOURL = 857, 851 + 3, 830, 831
class Site:
    def __init__(s, game):
        s.I = sco.images(game)['iv']; s.have = {n[:-4].lower(): n for n in s.I.itens if n.lower().endswith('.sco')}; s.N = json.load(open(os.path.join(MA, 'native_names.json'))); s.base = flow.Main(s.I).globals(); s.sc = {}
        m = s.script('computermain'); L = list(m.ops()); k = next(i for i, x in enumerate(L) if x[1] == 'string' and x[2][0] == 'webEyefind'); s.find = max(o for o, n, a in L[:k] if n == 'enter')
    def script(s, n):
        n = n.lower()
        if n not in s.sc and n in s.have: s.sc[n] = sco.Script(s.I.ler(s.have[n]), n)
        return s.sc.get(n)
    def of(s, url):
        """name of the script of an address, '' when the page has none"""
        v = vm.VM(s.script('computermain'), lambda v, h, a: sco.rage.jenkins(v.txt(a[0]).lower()) if s.N.get('%08x' % h) == 'GET_HASH_KEY' else 0); a = vm.K - 4096
        v.native = lambda v, h, a: vm.s32(sco.rage.jenkins(v.txt(a[0]).lower())) if s.N.get('%08x' % h) == 'GET_HASH_KEY' else 0
        try: v.run(s.find, (v.intern(url), a), 20000)
        except Exception: return ''
        return v.txt(a) if a in v.m else ''
    def run(s, name, url, args, state, event=None):
        """-> (objects {place: html}, globals read, written, (url, args) it goes to or None, reload)"""
        c = s.script(name); ob = {}; ids = []; out = {'go': None, 'waits': 0, 'again': 0}; seen = [7]
        def native(v, h, a):
            n = s.N.get('%08x' % h, '')
            if n == 'WAIT':
                out['waits'] += 1; first = out['waits'] == 1
                if v.m.get(vm.G + 4 * GO): out['go'] = v.txt(vm.G + 4 * GOURL), tuple(v.m.get(vm.G + 4 * (GOURL + 17 + i), 0) for i in range(2))
                if out['go'] or (first and event is None) or out['waits'] > 3: raise vm.Stop('page')
                v.m[vm.G + 4 * EVENT] = event if first else -1; v.new = {} if first else v.new; return 0
            if n == 'CREATE_HTML_SCRIPT_OBJECT': ids.append(v.txt(a[0])); ob[ids[-1]] = ''; return len(ids)
            if n == 'DELETE_ALL_HTML_SCRIPT_OBJECTS': ob.clear(); return 0
            if n.endswith('TO_HTML_SCRIPT_OBJECT') and 0 < a[0] <= len(ids) and ids[a[0] - 1] in ob: x = v.txt(a[1]); ob[ids[a[0] - 1]] += x if n.startswith('ADD_TO') else f'<text name="{x}"/>' if n.startswith('ADD_STRING') else f'<text name="{x}" n="{a[2]}"/>'; return 0
            if n == 'RELOAD_WEB_PAGE': out['again'] = 1; return 0
            if n == 'GET_BITS_IN_RANGE': return (a[0] & 0xffffffff) >> a[1] & ((1 << a[2] - a[1] + 1) - 1)
            if n == 'GENERATE_RANDOM_INT_IN_RANGE': seen[0] = (seen[0] * 1103515245 + 12345) & 0x7fffffff; v.m[a[2]] = a[0] + (seen[0] >> 8) % max(1, a[1] - a[0]); return 0
            return int(n.startswith(('DOES_', 'HAS_', 'LOAD_TXD')))
        g = {vm.G + 4 * i: vm.s32(x) for i, x in enumerate(s.base) if x and i < 3000}; g.update({vm.G + 4 * i: x for i, x in state.items()}); g.update({vm.G + 4 * EVENT: -1, vm.G + 4 * (URL + 81): 1, vm.G + 4 * (URL + 4): 0, vm.G + 4 * GO: 0, vm.G + 4 * (URL + 10): -1}); v = vm.VM(c, native, g); v.new = {}; read = set()
        n = len(c.locals); v.m[vm.L + 4 * (n - 20)] = v.intern(url); v.m[vm.L + 4 * (n - 4)] = 3
        for i in range(3): v.m[vm.L + 4 * (n - 3 + i)] = args[i] if i < len(args) else -1
        class Mem(dict):
            def get(d, k, e=None):
                if isinstance(k, int) and vm.G <= k < vm.G + 4 * 70000: read.add((k - vm.G) // 4)
                return dict.get(d, k, e)
            def __setitem__(d, k, x):
                if vm.G <= k < vm.G + 4 * 70000: v.new[(k - vm.G) // 4] = x
                dict.__setitem__(d, k, x)
        v.m = Mem(v.m)
        try: v.run(0, (), 3000000)
        except vm.Stop as e:
            if str(e) != 'page': raise
        own = lambda i: any(a <= i <= b for a, b in OWN); return ob, {i for i in read if not own(i)}, {i: x for i, x in v.new.items() if not own(i)}, out['go'], out['again']
    def values(s, name, g):
        """the values the script compares a global with"""
        L = list(s.script(name).ops()); V = set()
        for i, (o, n, a) in enumerate(L):
            if n == 'global' and L[i - 1][2] and L[i - 1][2][0] == g:
                for q in L[i + 1:i + 5]:
                    if q[1] in ('push', 'pushs'): V.add(q[2][0])
                    if q[1] == 'switch': V |= {k for k, _ in q[2]}
        return V or {0, 1}
    def states(s, name, url, args):
        """every state of the story the page depends on (at most 3 globals), the present one first"""
        r = set()
        for _ in range(3):  # a value may make it look at another one
            w = {g for d in s.mix(name, r) for g in s.run(name, url, args, d)[1] if g > 900 and len(s.values(name, g)) < 5}
            if len(w) > 3 or w == r: break
            r = w
        return s.mix(name, r) if len(w) < 4 else [{}]
    def mix(s, name, r):
        r = sorted(r); b = {g: vm.s32(s.base[g]) for g in r}; return [b] + [d for d in (dict(zip(r, c)) for c in itertools.product(*[sorted(s.values(name, g) | {b[g]}) for g in r])) if d != b]
if __name__ == '__main__':
    X = Site(sys.argv[1])
    for u, a in (('www.love-meet.net/maleProfiles.html', (-1, -1)), ('www.love-meet.net/profile.html', (1, 0)), ('www.goldberglignerandshyster.com/careers.html', (-1, -1)), ('www.goldberglignerandshyster.com/resume.html', (-1, -1)), ('www.craplist.net/', (-1, -1))):
        n = X.of(u); print(u, n)
        if not n: continue
        for d in X.states(n, u, a): ob = X.run(n, u, a, d)[0]; print('  ', d, {k: len(x) for k, x in ob.items()}, list(ob.values())[:1][0][:200] if ob else '')
        for e in (0, 1, 2): print('   event', e, X.run(n, u, a, {965: 1}, e)[2:])

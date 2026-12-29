"""What the missions of missions/order.txt use from the game: people, vehicles, movements, driven routes, objects, cutscenes, rooms. Everything is read from the scripts.   Use: resources.py <GTA IV folder> [out.json]"""
import collections, glob, json, os, re, sys
AQUI = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, AQUI); import pack, sco, rage
J = rage.jenkins; N = pack.NAME
def rows(path, sect=None):
    on = sect is None
    for l in open(path, encoding='latin1'):
        l = l.split('#')[0].strip()
        if sect and l.lower() == sect: on = True; continue
        if sect and l.lower() == 'end': on = False
        if on and l: yield [x.strip() for x in l.split(',')]
def models(game):
    c = os.path.join(game, 'common', 'data'); M = {}
    for f in glob.glob(os.path.join(game, 'pc', '**', '*.ide'), recursive=True) + glob.glob(os.path.join(c, '**', '*.ide'), recursive=True):
        for s, kind in (('objs', 'object'), ('tobj', 'object'), ('anim', 'object')):
            for r in rows(f, s): M.setdefault(J(r[0].lower()), (kind, r[0].lower(), r[1].lower() if len(r) > 1 else ''))
    for r in rows(os.path.join(c, 'default.ide'), 'weap'): M.setdefault(J(r[0].lower()), ('object', r[0].lower(), r[1].lower()))  # what the people carry: bricks, tools, bottles
    for r in rows(os.path.join(c, 'peds.ide'), 'peds'): M[J(r[0].lower())] = ('ped', r[0].lower(), ','.join(r[1:9]))
    for r in rows(os.path.join(c, 'vehicles.ide'), 'cars'): M[J(r[0].lower())] = ('car', r[0].lower(), r[3] if len(r) > 3 else '')
    return M
ANIM = {'TASK_PLAY_ANIM', 'TASK_PLAY_ANIM_NON_INTERRUPTABLE', 'TASK_PLAY_ANIM_SECONDARY_UPPER_BODY', 'TASK_PLAY_ANIM_SECONDARY_IN_CAR', 'TASK_PLAY_ANIM_UPPER_BODY', 'TASK_PLAY_ANIM_WITH_FLAGS', 'TASK_PLAY_ANIM_WITH_ADVANCED_FLAGS', 'TASK_PLAY_ANIM_SECONDARY', 'PLAY_CAR_ANIM', 'PLAY_ENTITY_ANIM'}
def scan(s, M):
    r = dict(ped={}, car={}, object={}, anim=set(), carrec=set(), maybe=set(), cut=set(), room=set(), weapon=set(), unknown=set()); L = list(s.ops()); W = [a[0] for _, o, a in L if o == 'string']
    for i, (o, n, a) in enumerate(L):
        if n == 'push' and abs(a[0]) > 0xffff:
            h = a[0] & 0xffffffff
            if h in M: r[M[h][0]][M[h][1]] = 1
        if n != 'native': continue
        w = N.get('%08x' % a[2], ''); st = []; j = i - 1
        if w in ANIM:
            while j > 0 and i - j < 40 and L[j][1] != 'native':
                if L[j][1] == 'string': st.insert(0, L[j][2][0])
                j -= 1
            if len(st) >= 2: r['anim'].add((st[-1].lower(), st[-2].lower()))
            elif st: r['anim'].add(('?', st[-1].lower()))
        elif w in ('START_CUTSCENE_NOW', 'INIT_CUTSCENE', 'REQUEST_ANIMS') and L[i - 1][1] == 'string': r['cut' if w != 'REQUEST_ANIMS' else 'anim'].add(L[i - 1][2][0].lower() if w != 'REQUEST_ANIMS' else (L[i - 1][2][0].lower(), '*'))
        elif w in ('REQUEST_CAR_RECORDING',) and L[i - 1][1] in ('push', 'pushs'): r['carrec'].add(L[i - 1][2][0])
        elif w == 'REQUEST_CAR_RECORDING' and not r['maybe']: r['maybe'] = {x[0] for _, o, x in L if o in ('push', 'pushs') and x and isinstance(x[0], int) and 40 < x[0] < 3000}  # the number comes from a table of the script (the cars of a chase): every number it holds that is the name of a recorded path
        elif w in ('SET_ROOM_FOR_CHAR_BY_NAME', 'SET_ROOM_FOR_VIEWPORT_BY_NAME') and L[i - 1][1] == 'string': r['room'].add(L[i - 1][2][0].lower())
        elif w in ('GIVE_WEAPON_TO_CHAR', 'GIVE_DELAYED_WEAPON_TO_CHAR'):
            for k in range(i - 1, i - 9, -1):
                if L[k][1] in ('push', 'pushs') and 0 < L[k][2][0] < 20: r['weapon'].add(L[k][2][0])
    return {k: sorted(v) for k, v in r.items()}
if __name__ == '__main__':
    g = sys.argv[1]; I = sco.images(g)['iv']; M = models(g); T = {k: collections.Counter() for k in ('ped', 'car', 'object', 'anim', 'carrec', 'cut', 'room', 'weapon')}; out = {}
    for n in pack.order():
        out[n] = {}
        for k, s in pack.reach(I, [n]).items():
            r = scan(s, M)
            for q in T:
                for x in r[q]: out[n].setdefault(q, []).append(x) if x not in out[n].get(q, []) else 0
        for q in T: T[q].update(out[n].get(q, []))
    if len(sys.argv) > 2: json.dump(out, open(sys.argv[2], 'w'), indent=0)
    for q in T: print(q, len(T[q]), ' '.join(f'{"/".join(k) if isinstance(k, tuple) else k}:{v}' for k, v in sorted(T[q].items(), key=lambda x: (-x[1], str(x[0])))))

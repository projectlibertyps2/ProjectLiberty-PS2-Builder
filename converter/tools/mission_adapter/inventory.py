"""Inventory of the interactive content of GTA IV and its episodes: for every script, what it uses and what the PS2 engine lacks to play it.
Use: inventory.py <GTA IV folder> <output folder>      Writes inventory.json (complete, local use only: has names and texts of the game) and inventory.md (counts and candidates).
Everything here is evidence found in the files: a model is listed because its hash is a constant in the code; a cutscene, a text or a movement because its name is a string of the script; an objective because the
script shows that text. Nothing is guessed from the name of the script. What each native command does is only known for those in natives.json; the others are counted, not interpreted."""
import collections, json, os, re, sys
AQUI = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, AQUI); import sco, texts, rage
ROOT = {'iv': '', 'tbogt': 'TBoGT/', 'tlad': 'TLAD/'}
GOAL = [('chase', r'\b(chase|catch|don.t let .* (get away|escape))\b'), ('follow', r'\b(follow|tail)\b'), ('protect', r'\b(protect|defend)\b'), ('kill', r'\b(kill|take out|deal with|eliminate|whack|execute|shoot|clear)\b'), ('destroy', r'\b(destroy|blow up|trash)\b'),
        ('steal', r'\b(steal|jack)\b'), ('lose_police', r'\b(lose (the|your) (cops|wanted|police|heat)|lose the)\b'), ('eat_or_buy', r'\b(buy|get (some )?food|eat)\b'), ('phone', r'\b(call|phone|answer)\b'), ('photo', r'\b(photo|picture)\b'), ('minigame_dance', r'\b(dance|drinking)\b'),
        ('pick_up', r'\b(pick up|collect|grab|find|search)\b'), ('wait', r'\bwait\b'), ('enter_vehicle', r'\bget (in|into|on|onto)\b'), ('return', r'\b(return|go back|come back)\b'), ('drive', r'\b(drive|take .* to|park)\b'), ('goto', r'\b(go to|go into|get to|enter|head|leave|walk|meet)\b')]
def ide(game, w):
    M = {}
    for f, kind in (('peds.ide', 'character'), ('vehicles.ide', 'vehicle'), ('default.ide', 'object')):
        p = os.path.join(game, ROOT[w], 'common/data', f)
        if os.path.exists(p):
            for l in open(p, encoding='latin1'):
                n = l.split(',')[0].strip().lower()
                if ',' in l and re.fullmatch(r'\w+', n): M.setdefault(rage.jenkins(n), (kind, n))
    return M
def library(imgs, base):
    """The scripts share a library with the table of every contact of the phone. How often that table alone names each character: only what a script names beyond it is really used by it."""
    L = {}
    for w, im in imgs.items():
        M = {**base['iv'], **base[w]}
        for n in im.itens:
            if n.endswith('.sco'):
                try: c = collections.Counter(M[a[0] & 0xffffffff][1] for _, o, a in sco.Script(im.ler(n), n).ops() if o == 'push' and M.get(a[0] & 0xffffffff, ' ')[0] == 'character')
                except ValueError: continue
                if len(c) > 24:
                    for k, v in c.items(): L.setdefault((w, k), []).append(v)
    return {k: min(v) for k, v in L.items() if len(v) > 40}
def folder(game, w, img, ext):
    p = os.path.join(game, ROOT[w], img); return {n.lower()[:-len(ext)] for n in rage.Img(p, sco.KEY).itens if n.lower().endswith(ext)} if os.path.exists(p) else set()
def main(game, out):
    imgs = sco.images(game); eng = json.load(open(os.path.join(AQUI, 'engine.json'))); known = json.load(open(os.path.join(AQUI, 'natives.json'))); src = open(os.path.join(AQUI, '../../engine/tools/cars.py'), encoding='utf-8').read()
    cars = set(re.findall(r"\('(\w+)', \(", src)) | {'rom'}; base = {k: ide(game, k) for k in ROOT}; R = []; LIB = library(imgs, base)
    G = {k: texts.tables(game, k) for k in imgs}; W = {k: folder(game, k, 'pc/anim/anim.img', '.wad') for k in imgs}; C = {k: folder(game, k, 'pc/anim/cuts.img', '.cut') for k in imgs}
    for w, im in imgs.items():
        M = {**base['iv'], **base[w]}; T = {**G['iv'], **G[w]}; wad = W['iv'] | W[w]; cut = C['iv'] | C[w]
        for n in sorted(im.itens):
            if not n.lower().endswith('.sco'): continue
            try: s = sco.Script(im.ler(n), n); ops = list(s.ops())
            except ValueError as e: R.append({'game': w, 'name': n[:-4], 'error': str(e)}); continue
            r = {k: set() for k in ('character', 'vehicle', 'object', 'cutscene', 'movement', 'text_table', 'speech', 'interior', 'goal')}; nat = collections.Counter(); S = []; P = 0; who = collections.Counter(); loaded = set()
            for i, (_, o, a) in enumerate(ops):
                if o in ('push', 'pushf') and a and isinstance(a[0], int) and (m := M.get(a[0] & 0xffffffff)): (who.update([m[1]]) if m[0] == 'character' else r[m[0]].add(m[1]))
                elif o == 'native':
                    nat[f'{a[2]:08x}'] += 1
                    if f'{a[2]:08x}' == '2e9b1f77' and ops[i - 1][1] == 'string': r['interior'].add(ops[i - 1][2][0].lower())
                    if f'{a[2]:08x}' == '53591dd7' and ops[i - 1][1] == 'string': loaded.add(ops[i - 1][2][0].lower())
                elif o == 'string': S.append(a[0])
                if o == 'pushf' and i + 2 < len(ops):
                    q = [x[2][0] for x in ops[i:i + 6] if x[1] == 'pushf'][:3]; P += len(q) == 3 and 60 < max(abs(q[0]), abs(q[1])) < 3200 and abs(q[2]) < 200 and min(abs(q[0]), abs(q[1])) > 20
            for t in S:
                l = t.lower()
                if l in cut: r['cutscene'].add(l)
                if l in wad: r['movement'].add(l)
                if t.upper() in T: r['speech' if t.upper().endswith('AU') or 'AUD' in t.upper() else 'text_table'].add(t.upper())
            r['character'] = {k for k, v in who.items() if len(who) < 25 or v > LIB.get((w, k), 0)}; r['cutscene'] = loaded & cut or r['cutscene']
            for tb in r['text_table']:
                for t in set(S):
                    v = T[tb].get(rage.jenkins(t))
                    if v and '~s~' in v and not re.search(r'HELP|FAIL|_H\d', t.upper()) and '~r~' not in v:
                        c = re.sub('~.*?~', '', v).strip(); g = next((k for k, x in GOAL if re.search(x, c.lower())), 'other'); r['goal'].add((g, t))
            miss = []; adapt = []; unk = sum(1 for k in nat if k not in known); goals = {g for g, _ in r['goal']}
            for g in sorted(goals): e = eng['mechanics'].get(g); (miss if e and e[0] == 'unsupported' else adapt if not e or e[0] == 'adaptation' else []).append(f'{g}: ' + (e[1] if e else 'objective text not recognised, read by hand'))
            for c in sorted(r['cutscene']):
                if c not in eng['cutscenes']: adapt.append(f'cutscene {c} not converted')
            for c in sorted(r['vehicle']):
                if c not in cars: adapt.append(f'vehicle {c} not converted')
            for c in sorted(r['character']):
                if c not in eng['friend'] and c not in eng['player']: adapt.append(f'character {c} not converted for missions')
            for c in sorted(r['interior']):
                if c not in eng['interiors']: adapt.append(f'room {c} not linked to a room of the engine')
            for c in sorted(r['movement']): adapt.append(f'movement pack {c} to convert')
            mission = bool(r['goal']) and bool(r['speech'] or r['cutscene']); R.append({'game': w, 'name': n[:-4], 'mission': mission, 'code': len(s.code), 'natives': len(nat), 'natives_unknown': unk, 'positions': P, **{k: sorted(v) for k, v in r.items()}, 'adaptation': adapt, 'unsupported': miss,
                'class': '' if not mission else 'incompatible' if miss else 'adaptation' if adapt else 'direct'})
    os.makedirs(out, exist_ok=True); json.dump(R, open(os.path.join(out, 'inventory.json'), 'w'), indent=1)
    X = [r for r in R if r.get('mission')]; L = ['# Inventory of the interactive content', '', 'Generated by `tools/mission_adapter/inventory.py`. Counts and names only; texts stay in the local `inventory.json`.', '', '| Game | Scripts | With objectives and speech or cutscene | Direct | Needs adaptation | Incompatible today |', '|---|---|---|---|---|---|']
    for w in imgs: q = [r for r in X if r['game'] == w]; k = collections.Counter(r['class'] for r in q); L.append(f"| {w} | {sum(r['game'] == w for r in R)} | {len(q)} | {k['direct']} | {k['adaptation']} | {k['incompatible']} |")
    L += ['', '## Why they are incompatible', '', '| Missing mechanic | Scripts | Reason |', '|---|---|---|']; k = collections.Counter(x.split(':')[0] for r in X for x in r['unsupported'])
    L += [f"| {a} | {b} | {eng['mechanics'][a][1]} |" for a, b in k.most_common()]; L += ['', '## Work asked for most often', '', '| Adaptation | Scripts |', '|---|---|']
    k = collections.Counter(re.sub(r'^(cutscene|vehicle|character|room|movement pack) .*', r'\1 to convert or link', x) for r in X for x in {re.sub(r'^(cutscene|vehicle|character|room|movement pack) .*', r'\1', y) for y in r['adaptation']}); L += [f'| {a} | {b} |' for a, b in k.most_common(16)]
    score = lambda r: (len(r['adaptation']), len(r['character']) + len(r['vehicle']), r['code']); ok = sorted((r for r in X if not r['unsupported']), key=score); L += ['', '## Nearest to playable', '', '| Script | Work items | Characters | Vehicles | Rooms | Cutscenes | Objectives | Code bytes |', '|---|---|---|---|---|---|---|---|']
    L += [f"| {r['game']}:{r['name']} | {len(r['adaptation'])} | {len(r['character'])} | {len(r['vehicle'])} | {len(r['interior'])} | {len(r['cutscene'])} | {', '.join(sorted({g for g, _ in r['goal']}))} | {r['code']} |" for r in ok[:25]]
    open(os.path.join(out, 'inventory.md'), 'w', encoding='utf-8').write('\n'.join(L) + '\n'); print(len(R), 'scripts', len(X), 'missions', [r for r in R if 'error' in r][:3])
if __name__ == '__main__': main(sys.argv[1], sys.argv[2])

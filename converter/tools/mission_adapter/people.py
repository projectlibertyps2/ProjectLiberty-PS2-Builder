"""The people, movements and vehicles paths the missions of missions/order.txt ask for -> MPEDS.DAT.   Use: people.py <GTA IV folder> <output folder> <work folder>
The list comes from the scripts (resources.py); each body goes through engine/tools/character.py and each group of movements through engine/tools/animations.py, the same tools of the people of the street.
MPEDS.DAT: sectors of 2048 bytes; header {'MPED', items, 0, 0}, items sorted by hash {hash, first sector, bytes, kind}. The names: body = model name; movements "a:<group>:<name>" (people) and "p:<group>:<name>" (Niko); "r:<number>" path of a recorded vehicle."""
import concurrent.futures as cf, glob, json, os, struct, subprocess, sys
AQUI = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, AQUI); import pack, sco, rage, resources
J = rage.jenkins; TOOLS = os.path.join(AQUI, '..', '..', 'engine', 'tools')
SKEL = 'm_y_goon_01'  # every body has the same 80 bones
BASE = [('move_m@generic.wad', ('idle',)), ('veh@std.wad', ('get_in_ds', 'get_out_ds', ('get_in_ps', 'carona_entra'), ('get_out_ps', 'carona_sai'), ('sit_pass', 'carona'), ('sit_drive', 'dirige'), ('steer_l', 'dirige_e'), ('steer_r', 'dirige_d'))),
    ('move_player.wad', ('sprint',)), ('busted.wad', (('idle_2_hands_up', 'rende'), (0x7938b290, 'rende_fica'))), ('cellphone.wad', (('cellphone_talk', 'cel_fala'),)), ('move_crouch.wad', (('idle', 'ag_parado'), ('walk', 'ag_anda'))),
    ('gun@ak47.wad', (('fire', 'a_fire'), ('reload', 'a_reload'))), ('gun@shotgun.wad', (('fire', 's_fire'),)), ('gun@uzi.wad', (('fire', 'u_fire'),)), ('move_rifle.wad', (('idle', 'longa_parado'), ('walk', 'longa_anda'), ('run', 'longa_corre'))), ('jump_std.wad', ('jump_on_spot',))]
BIKE = [('move_m@generic.wad', ('idle',))] + [(f'veh@bike_{w}.wad', (('sit_drive', f'moto_{n}'), ('sit_pass', f'garupa_{n}'), ('get_in_ds', f'sobe_{n}'), ('get_out_ds', f'desce_{n}')) + ((('get_in_ps', 'garupa_sobe'), ('get_out_ps', 'garupa_desce')) if n == 'free' else ())) for w, n in (('spt', 'spt'), ('dirt', 'dirt'), ('freeway', 'free'), ('chopper', 'chop'), ('scooter', 'scoot'))]
def run(tool, out, args, env):
    r = subprocess.run([sys.executable, '-B', os.path.join(TOOLS, tool), *args], env={**os.environ, **env}, stdin=subprocess.DEVNULL, capture_output=True, text=True, errors='replace')
    return '' if r.returncode == 0 and os.path.exists(out) else (r.stdout + r.stderr)[-300:]
# what Niko does behind cover, read from the disc when he takes cover: turn to the other side, look out, step out to aim and back, fire without looking
COVER = {f'cover_{s}_{h}_{w}': ['rifle_idle', 'pistol_flip_180', 'rifle_flip_180', 'unarmed_flip_180'] + (['pistol_peek', 'rifle_peek', 'unarmed_peek', 'pistol_normal_fire_intro', 'pistol_normal_fire_outro', 'rifle_normal_fire_intro', 'rifle_normal_fire_outro', 'pistol_blindfire', 'uzi_blindfire', 'ak47_blindfire', 'shotgun_blindfire', 'rifle_blindfire', 'rocket_blindfire'] if h + w != 'highcentre' else []) for s in 'lr' for h in ('high', 'low') for w in ('centre', 'corner')}
def main(game, out, work):
    os.makedirs(work, exist_ok=True); I = sco.images(game)['iv']; M = resources.models(game); key = sco.KEY; peds, groups, recs, words, maybe = set(), set(), set(), set(), set()
    for s in pack.reach(I, pack.order()).values():
        r = resources.scan(s, M); peds |= set(r['ped']); recs |= set(r['carrec']); maybe |= set(r['maybe']); words |= {w.lower() for w in pack.words(s)}; groups |= {g for g, _ in r['anim'] if g != '?'}
    peds.add(SKEL); im = rage.Img(glob.glob(os.path.join(game, 'pc', '**', 'anim.img'), recursive=True)[0], key); clips = {}
    groups |= {w for w in words if w + '.wad' in im.itens and w != 'move_player'}  # some scripts keep the name of the group in a variable
    for g in sorted(groups):
        if g + '.wad' not in im.itens: print('no movements', g); continue
        w = rage.Rsc(im.ler(g + '.wad')); n = w.u16(0x14); have = set(struct.unpack_from(f'<{n}I', w.s, w.p(0x10))); L = sorted(x for x in words if J(x) in have and len(x) > 2)
        if L: clips[g] = L
    jobs = []
    with cf.ThreadPoolExecutor(6) as ex:
        F = {p: ex.submit(run, 'character.py', os.path.join(work, p + '.DAT'), [game, work, p, p + '.DAT'], {}) for p in sorted(peds) if not os.path.exists(os.path.join(work, p + '.DAT'))}
        for p, f in F.items():
            e = f.result()
            if e: print('body', p, e)
        A = {'a:@base': (SKEL, SKEL + '.DAT', BASE), 'a:@bike': (SKEL, SKEL + '.DAT', BIKE)}
        for g, L in clips.items(): A['a:' + g] = (SKEL, SKEL + '.DAT', [('move_m@generic.wad', ('idle',)), (g + '.wad', tuple(L))]); A['p:' + g] = ('player', 'PERS.DAT', [('move_player.wad', ('idle',)), (g + '.wad', tuple(L))])
        for g, L in COVER.items(): clips.setdefault(g, L); A['p:' + g] = ('player', 'PERS.DAT', [('move_player.wad', ('idle',)), (g + '.wad', tuple(L))])
        niko = os.path.join(work, 'PERS.DAT')  # Niko's own bones: without them none of his movements can be made
        if not os.path.exists(niko) or not os.path.getsize(niko): b = open(os.path.join(out, 'PERS.DAT'), 'rb').read(); open(niko, 'wb').write(b)
        name = lambda k: k.replace(':', '_').replace('@', '-') + '.DAT'
        F = {k: ex.submit(run, 'animations.py', os.path.join(work, name(k)), [game, work, p, m, name(k), 'y'], {'CLIPS': repr(L)}) for k, (p, m, L) in A.items() if not os.path.exists(os.path.join(work, name(k)))}
        for k, f in F.items():
            e = f.result()
            if e: print('movements', k, e)
    items = {}
    for p in peds:
        q = os.path.join(work, p + '.DAT')
        if os.path.exists(q): items[p] = open(q, 'rb').read(), 1
    for k in A:
        q = os.path.join(work, name(k))
        if os.path.exists(q):
            own = clips.get(k[2:], [])
            for c, b in split(open(q, 'rb').read(), ['@idle'] + own if own else ()).items():
                if c != '@idle' and (c != 'idle' or k == 'a:@base' or 'idle' in own): items[k + ':' + c] = b, 2
    img = rage.Img(os.path.join(game, 'common', 'data', 'cdimages', 'carrec.img'), key).itens; recs |= {n for n in maybe if f'carrec{n:03d}.rrr' in img}
    for n in recs:
        b = carrec(game, key, n)
        if b: items[f'r:{n}'] = b, 3
    if clips and not any(k.startswith('p:') for k in items): sys.exit('no movement of Niko was made: MPEDS.DAT not written')
    import objects; W = objects.wanted(game); no = objects.build(game, W, os.path.join(work, 'obj')); print('objects', len(W), 'not made', no)
    for o in W:
        q = os.path.join(work, 'obj', o + '.OBJ')
        if os.path.exists(q): items[o] = open(q, 'rb').read(), 4
    save(os.path.join(out, 'MPEDS.DAT'), items); print(len(peds), 'people', len(A), 'groups of movements', len(recs), 'paths', sum(v[1] == 2 for v in items.values()), 'movements, the biggest', sorted(((len(v[0]) >> 10, k) for k, v in items.items() if v[1] > 1), reverse=True)[:12], sorted({struct.unpack_from('<I', v[0])[0] for v in items.values() if v[1] == 1}))
def carrec(game, key, n):
    im = rage.Img(os.path.join(game, 'common', 'data', 'cdimages', 'carrec.img'), key); k = f'carrec{n:03d}.rrr'
    if k not in im.itens: print('no path', n); return None
    return im.ler(k)
def split(d, names=()):  # one block for each movement, so that the console holds only what is on the screen; names: the whole names, as the block keeps 20 letters
    n, nb = struct.unpack_from('<2I', d); C = [struct.unpack_from('<20sf2I', d, 8 + 32 * i) for i in range(n)]; z = (len(d) - 8 - 32 * n) // sum(c[2] for c in C); o = {}
    for i, (name, dur, q, off) in enumerate(C): s = name.split(b'\0')[0].decode(); o[names[i] if i < len(names) and names[i].startswith(s) else s] = struct.pack('<2I20sf2I', 1, nb, name, dur, q, 40) + d[off:off + q * z]
    return o
def save(path, items):
    L = sorted((J(k), v[0], v[1]) for k, v in items.items()); sec = (16 + 16 * len(L) + 2047) // 2048; h = struct.pack('<4s3I', b'MPED', len(L), 0, 0); d = b''
    for k, b, kind in L: h += struct.pack('<4I', k, sec + len(d) // 2048, len(b), kind); d += pack.al(b, 2048)
    open(path, 'wb').write(pack.al(h, 2048) + d)
if __name__ == '__main__': main(*sys.argv[1:4])

"""Armas (ARMAS.DAT) ou objetos de mao dos pedestres (PROPS.DAT) da copia do jogador, no espaco do osso da mao direita.
Uso: weapons.py <pasta do GTA IV> <saida> [props]
ARMAS.DAT: u32 armas; por arma {u32 verts, tris, texturas, 0}, verts {f32 pos[3], uv[2]}, tris {u16 v[3], tex}, alinhado a 16, texturas TexD."""
import glob, os, struct, subprocess, sys, tempfile, numpy as np
RX = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'tools', 'redux')
sys.path += [os.path.join(RX, 'read'), os.path.join(RX, 'reduce')]
import rage, texture as X
g, saida = sys.argv[1], sys.argv[2]
im = rage.Img(glob.glob(os.path.join(g, 'pc', '**', 'weapons.img'), recursive=True)[0], rage.chave(os.path.join(g, 'GTAIV.exe')))
# the hand holds every model by its own bone gun_grip (r88; before, the places were found by eye). Order: weapon_info.h (mesh)
ARMAS = [('w_glock', None, 260), ('w_uzi', None, 300), ('w_shotgun', None, 400), ('w_ak47', None, 520), ('w_grenade', None, 160), ('rpg', None, 420), ('w_mp5', None, 420), ('w_m4', None, 480), ('cj_rpg_rocket', (0, 0, 0), 120), ('w_bat', (0, 0, 0), 220),
         ('w_eagle', None, 260), ('w_pumpshot', None, 420), ('w_psg1', None, 440), ('w_rifle', None, 400), ('w_knife', None, 140), ('w_molotov', None, 170), ('w_cue', (0, 0, 0), 54)]
def grip(r):
    sk = r.p(0x0C); b = r.p(sk)
    for i in range(r.u16(sk + 0x14)):
        o = b + 0xE0 * i
        if r.s[r.p(o):r.p(o) + 16].split(b'\0')[0] in (b'gun_grip', b'cue_grip'): return tuple(-x for x in struct.unpack_from('<3f', r.s, o + 0x20))
    return 0, 0, 0
arq = 'ARMAS.DAT'
if len(sys.argv) > 3:
    arq = 'PROPS.DAT'; ARMAS = [('ec_char_brollie', (0, 0, 0), 260), ('amb_newspaper_2', (0, 0, 0), 60), ('amb_mobile_2', (-.006, -.004, -.03), 160), ('#capacete', (0, 0, 0), 380), ('#dinheiro', (0, 0, 0), 60)]  # o capacete do Niko nas motos, no espaco do osso da cabeca
REDUTOR = r"""
import bpy, bmesh, sys, numpy as np
Z = np.load(sys.argv[-2]); out = {}
bpy.ops.wm.read_factory_settings(use_empty=True)
for n in sorted({k.split('|')[0] for k in Z.files}):
    p, uv, t, m = (Z[n + '|' + x] for x in ('p', 'uv', 't', 'm')); alvo = int(Z[n + '|alvo'])
    me = bpy.data.meshes.new(n); ob = bpy.data.objects.new(n, me); bpy.context.scene.collection.objects.link(ob)
    bm = bmesh.new(); ul = bm.loops.layers.uv.new('uv'); solda = {}; vs = []
    for q in p:
        k = tuple(np.round(q, 5))
        if k not in solda: solda[k] = bm.verts.new(q.tolist())
        vs.append(solda[k])
    for tri, mt in zip(t, m):
        vv = [vs[i] for i in tri]
        if len(set(vv)) < 3: continue
        try: f = bm.faces.new(vv)
        except ValueError: continue
        f.material_index = int(mt)
        for l, i in zip(f.loops, tri): l[ul].uv = uv[i].tolist()
    for _ in range(int(m.max()) + 1): me.materials.append(bpy.data.materials.new('m'))
    bm.to_mesh(me); bm.free(); bpy.context.view_layer.objects.active = ob
    if len(me.polygons) > alvo:
        d = ob.modifiers.new('d', 'DECIMATE'); d.ratio = alvo / len(me.polygons); d.use_collapse_triangulate = True; d.delimit = {'UV', 'MATERIAL'}
        bpy.ops.object.modifier_apply(modifier='d')
    me = ob.data; me.calc_loop_triangles(); U = me.uv_layers[0].data; idx = {}; P, T, UV = [], [], []
    for lt in me.loop_triangles:
        tri = []
        for li in lt.loops:
            vi = me.loops[li].vertex_index; u = U[li].uv; k = (vi, round(u[0], 4), round(u[1], 4))
            if k not in idx: idx[k] = len(P); P.append(list(me.vertices[vi].co)); UV.append([u[0], u[1]])
            tri.append(idx[k])
        T.append(tri + [lt.material_index])
    for x, a in zip(('p', 'uv', 't'), (P, UV, T)): out[n + '|' + x] = np.array(a)
    bpy.data.objects.remove(ob)
np.savez(sys.argv[-1], **out)
"""
ent, texs, POS = {}, {}, {}
for n, pos_, alvo in ARMAS:
    POS[n] = pos_
    if n == '#capacete':
        ip = rage.Img(glob.glob(os.path.join(g, 'pc', '**', 'pedprops.img'), recursive=True)[0], rage.chave(os.path.join(g, 'GTAIV.exe'))); r = rage.Rsc(ip.ler('player_p.wdd')); tx = rage.texturas(rage.Rsc(ip.ler('player_p.wtd')))
        ms = rage.drawable(r, rage.wdd(r)[rage.jenkins('p_head_002')])['lods'][0]; tx = {k: v for k, v in tx.items() if 'head_diff_002_a' in k}
    elif n == '#dinheiro':  # maco de notas que cai de quem morre
        ip = rage.Img(glob.glob(os.path.join(g, 'pc', '**', 'minigame.img'), recursive=True)[0], rage.chave(os.path.join(g, 'GTAIV.exe'))); r = rage.Rsc(ip.ler('cj_cash_pile_1.wdr')); D_ = rage.drawable(r); ms = D_['lods'][0]; tx = rage.texturas(r, D_['txd']) if D_['txd'] else {}
        if not tx:
            for x in ip.itens:
                if x.endswith('.wtd'):
                    t_ = rage.texturas(rage.Rsc(ip.ler(x)))
                    if any(m['tex'] in t_ for m in ms): tx = t_; break
        print('dinheiro', [(m['tex'], len(m['tri']), m['pos'].min(0).round(3).tolist(), m['pos'].max(0).round(3).tolist()) for m in ms], list(tx)[:8])
    else:
        r = rage.Rsc(im.ler(n + '.wdr')); tx = rage.texturas(rage.Rsc(im.ler(n + '.wtd'))); POS[n] = pos_ or grip(r)
        ms = [m for m in rage.drawable(r)['lods'][0] if len(m['pos']) > 8]
    nomes = list(dict.fromkeys(m['tex'] for m in ms))
    cand = [k for k in tx if k != 'icon' and not k.endswith(('_n', '_s'))]
    texs[n] = [tx[x if x in tx else cand[0]] for x in nomes]
    off = np.cumsum([0] + [len(m['pos']) for m in ms[:-1]])
    ent.update({n + '|p': np.concatenate([m['pos'] for m in ms]), n + '|uv': np.concatenate([m['uv'] for m in ms]),
                n + '|t': np.concatenate([m['tri'].astype(int) + o for m, o in zip(ms, off)]), n + '|m': np.concatenate([np.full(len(m['tri']), nomes.index(m['tex'])) for m in ms]), n + '|alvo': alvo})
bl = os.path.abspath(os.path.join(os.path.dirname(sys.executable), '..', '..', '..', 'blender.exe'))
with tempfile.TemporaryDirectory() as tmp:
    a_, b_, s_ = (os.path.join(tmp, x) for x in ('in.npz', 'out.npz', 'redutor.py')); np.savez(a_, **ent); open(s_, 'w').write(REDUTOR)
    res = subprocess.run([bl, '-b', '--factory-startup', '-P', s_, '--', a_, b_], capture_output=True, text=True)
    if not os.path.exists(b_): sys.exit('o Blender nao reduziu as armas:\n' + res.stdout[-2000:] + res.stderr[-2000:])
    with np.load(b_) as z: M = {x: z[x] for x in z.files}
out = struct.pack('<I12x', len(ARMAS))
for n, _, _ in ARMAS:
    desloc = POS[n]
    p, uv, t = (M[n + '|' + x] for x in ('p', 'uv', 't')); uv = uv - np.floor(uv.min(0)); uv = np.clip(uv, .002, .998)
    out += struct.pack('<4I', len(p), len(t), len(texs[n]), 0) + np.column_stack([p + desloc, uv]).astype('<f4').tobytes() + t.astype('<u2').tobytes()
    out += b'\0' * (-len(out) % 16)
    for w, h, f, niv, dados in texs[n]:
        a = X.encolhe(rage.decodifica(w, h, f, dados, 256, niv), 64, 64)
        if a.shape[2] == 3: a = np.concatenate([a, np.full((64, 64, 1), 255, 'u1')], 2)
        a = a.copy(); a[..., 3] = 255; at, _ = X.paleta(a, 16)
        cores, ix = np.unique(at.reshape(-1, 4), axis=0, return_inverse=True); ix = ix.reshape(64, 64).astype('u1')
        pal = np.zeros((16, 4), 'u1'); pal[:len(cores)] = cores; pal[:, 3] = 128
        out += struct.pack('<4H8x', 0, 64, 64, 0) + pal.tobytes() + (ix[:, ::2] | ix[:, 1::2] << 4).tobytes(); out += b'\0' * (-len(out) % 16)
    print(n, p.min(0).round(3).tolist(), p.max(0).round(3).tolist(), len(p), 'vertices', len(t), 'triangulos', len(texs[n]), 'textura(s)')
open(os.path.join(saida, arq), 'wb').write(out); print(f'{arq} {len(out) // 1024} KB')

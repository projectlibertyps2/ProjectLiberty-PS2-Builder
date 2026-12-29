"""Carros da copia do jogador -> CARROS.DAT, separados em pecas pelos ossos do veiculo. Uso: cars.py <pasta do GTA IV> <saida>
CARROS.DAT: u32 carros; por carro f32[20] {solo, raio da roda, dobradica xyz, banco xyz, 4 rodas xyz} e 7 malhas (carroceria, interior, porta, vidros, vidro da porta, roda, longe), cada uma {u32 verts, tris, texturas; f32 altura do chao}, verts {f32 pos[3], uv[2], luz}, tris {u16 v[3], tex}, alinhado a 16, texturas TexD."""
import glob, os, struct, subprocess, sys, tempfile, numpy as np
RX = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'tools', 'redux')
sys.path += [os.path.join(RX, 'read'), os.path.join(RX, 'reduce')]
import rage, texture as X
g, saida = sys.argv[1], sys.argv[2]
im = rage.Img(glob.glob(os.path.join(g, 'pc', '**', 'vehicles.img'), recursive=True)[0], rage.chave(os.path.join(g, 'GTAIV.exe')))
CARROS = [('admiral', (110, 30, 28)), ('taxi', (214, 160, 30)), ('banshee', (40, 70, 130)), ('bobcat', (60, 90, 62)), ('police', (226, 229, 232)), ('oracle', (170, 174, 180)), ('merit', (44, 44, 48)), ('rom', (60, 62, 66)), ('sabregt', (150, 40, 30)), ('dukes', (40, 44, 60)), ('emperor', (120, 112, 96)), ('stratum', (90, 96, 104)), ('sentinel', (20, 22, 26)), ('pmp600', (150, 150, 156)), ('cavalcade', (30, 32, 36)), ('washington', (70, 30, 32)), ('esperanto', (110, 100, 80)), ('futo', (200, 200, 204)), ('sultan', (40, 60, 110)), ('ingot', (120, 128, 110)), ('pony', (230, 230, 226)), ('ambulance', (232, 232, 228)), ('firetruk', (176, 22, 20)),
    ('infernus', (200, 90, 20)), ('comet', (190, 170, 40)), ('minivan', (100, 116, 130)), ('patriot', (70, 74, 50)), ('landstalker', (50, 60, 80)), ('schafter', (90, 92, 98)), ('vigero', (120, 30, 60)), ('burrito', (210, 208, 200)), ('feroci', (130, 134, 140)), ('cabby', (214, 160, 30)), ('primo', (84, 70, 56)), ('mule', (222, 222, 218)),
    # r66: esportivos, sedas, vans, caminhoes e onibus. Entram sempre no fim (a ordem e a do motor, cars.c)
    ('turismo', (196, 30, 26)), ('supergt', (150, 156, 164)), ('coquette', (34, 60, 120)), ('sultanrs', (60, 66, 74)), ('feltzer', (30, 32, 40)), ('cognoscenti', (28, 28, 34)), ('stretch', (16, 16, 20)), ('huntley', (24, 34, 60)), ('habanero', (120, 32, 34)), ('rancher', (128, 84, 44)), ('rebla', (170, 172, 178)), ('premier', (110, 116, 124)), ('pres', (80, 24, 28)), ('perennial', (96, 104, 86)), ('manana', (150, 60, 40)), ('marbella', (120, 120, 128)), ('lokus', (40, 56, 86)), ('hakumai', (170, 164, 150)), ('dilettante', (126, 150, 164)), ('intruder', (56, 60, 70)), ('uranus', (140, 34, 40)), ('willard', (104, 92, 74)), ('vincent', (66, 80, 100)), ('virgo', (90, 40, 36)), ('voodoo', (70, 40, 110)), ('ruiner', (24, 24, 28)), ('peyote', (60, 150, 150)), ('blista', (180, 60, 30)), ('df8', (180, 180, 186)), ('buccaneer', (40, 70, 50)), ('faction', (110, 70, 30)), ('fortune', (140, 140, 146)), ('solair', (120, 124, 130)), ('pinnacle', (50, 56, 66)), ('chavos', (156, 40, 36)), ('stalion', (170, 110, 30)), ('speedo', (196, 198, 200)), ('moonbeam', (110, 84, 60)), ('steed', (224, 224, 220)), ('boxville', (206, 206, 200)), ('benson', (222, 222, 218)), ('yankee', (220, 220, 216)), ('biff', (150, 130, 60)), ('packer', (120, 34, 30)), ('phantom', (40, 60, 110)), ('flatbed', (90, 100, 96)), ('trash', (222, 224, 220)), ('stockade', (66, 84, 70)), ('mrtasty', (236, 226, 216)), ('romero', (18, 18, 20)), ('noose', (28, 30, 34)), ('bus', (214, 218, 222)),
    ('nstockade', (30, 32, 36)),  # r73: o carro-forte da NOOSE
    ('police2', (226, 229, 232)), ('polpatriot', (226, 229, 232)), ('fbi', (12, 13, 18)), ('pstockade', (226, 229, 232)),
    ('subway_lo', (170, 172, 176))]  # r88: the car of the elevated line, for the trains of the missions  # r87: the other special units: patrol Merit, NOOSE Patriot, FIB, police armoured truck
if os.environ.get('SO_CARROS'): CARROS = [c for c in CARROS if c[0] in os.environ['SO_CARROS'].split(',')]  # refaz so estes (juntar com junta_carros)  # ambulancia e bombeiros: so chamados (nao andam no transito)
COMUM = rage.texturas(rage.Rsc(im.ler('vehshare.wtd')))
def ossos(r, o):
    sk = r.p(o + 0x0C); b = r.p(sk)
    return {r.txt(r.p(b + 0xE0 * i)): np.array(struct.unpack_from('<3f', r.s, b + 0xE0 * i + 0x20)) for i in range(r.u16(sk + 0x14))}
def roda(r, o, k=0):
    """r87: the wheel of the game itself (tyre, rim, disc), with the materials of the main model."""
    for off in range(0, len(r.s) - 0x80, 16):
        if off != o and r.u32(off) == r.u32(o) and r.u32(off + 0x40) >> 28 == 5:
            try:
                L = rage.drawable(r, off, r.p(o + 8))['lods']
            except Exception: continue
            ms = L[0]
            if ms and all(.2 < np.ptp(m['pos'][:, 2]) < 1.3 and np.ptp(m['pos'][:, 0]) < .6 for m in ms): return L[k] or ms
    return []
REDUTOR = r"""
import bpy, bmesh, sys, numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree
Z = np.load(sys.argv[-2]); out = {}
GRANDES = ('mule', 'ambulance', 'firetruk', 'steed', 'boxville', 'benson', 'yankee', 'biff', 'packer', 'phantom', 'flatbed', 'trash', 'stockade', 'nstockade', 'pstockade', 'mrtasty', 'bus', 'stretch')
# r85: the body budget goes to what can be seen from outside; engine bay and underside keep a small share of their own
DIRS = [Vector((np.cos(a) * np.cos(e), np.sin(a) * np.cos(e), np.sin(e))) for e, k in ((-.12, 12), (.15, 12), (.5, 10), (.95, 6), (1.4, 3)) for a in np.arange(k) * 2 * np.pi / k + e]
def visible(car, p, t):
    P, F = [], []; b = 0
    for x in ('corpo', 'porta', 'porta2', 'porta3', 'porta4', 'mala', 'dentro'):
        k = f'{car}@{x}'
        if k + '|p' in Z.files: q = Z[k + '|p']; P += q.tolist(); F += (Z[k + '|t'] + b).tolist(); b += len(q)
    tree = BVHTree.FromPolygons(P, F); T = p[t]; N = np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0]); N /= np.linalg.norm(N, axis=1, keepdims=True) + 1e-12; r = np.zeros(len(t), bool)
    for i, (tri, n) in enumerate(zip(T, N)):
        n = Vector(n.tolist())
        for w in ((1/3, 1/3, 1/3), (.8, .1, .1), (.1, .8, .1), (.1, .1, .8)):
            c = Vector((tri.T @ np.array(w)).tolist())
            for d in DIRS:
                s = n.dot(d)
                if abs(s) < .06: continue
                if tree.ray_cast(c + n * (.004 if s > 0 else -.004) + d * .002, d, 9)[0] is None: r[i] = True; break
            if r[i]: break
    return r
def erro(ob, pts):
    tree = BVHTree.FromPolygons([v.co[:] for v in ob.data.vertices], [q.vertices[:] for q in ob.data.polygons]); return float(np.percentile([(tree.find_nearest(Vector(q))[3] or 0) for q in pts.tolist()], 97)) if len(pts) else 0
bpy.ops.wm.read_factory_settings(use_empty=True)
def reduz(n, p, uv, t, m, alvo, P, T, UV, tol=9, teto=0):
    me = bpy.data.meshes.new(n); ob = bpy.data.objects.new(n, me); bpy.context.scene.collection.objects.link(ob)
    bm = bmesh.new(); ul = bm.loops.layers.uv.new('uv'); ul2 = bm.loops.layers.uv.new('mud'); solda = {}; vs = []
    for q in p:
        k = tuple(np.round(q, 4))
        if k not in solda: solda[k] = bm.verts.new(q.tolist())
        vs.append(solda[k])
    for tri, mt in zip(t, m):
        vv = [vs[i] for i in tri]
        if len(set(vv)) < 3: continue
        try: f = bm.faces.new(vv)
        except ValueError: continue
        f.material_index = int(mt)
        for l, i in zip(f.loops, tri): l[ul].uv = uv[i][:2].tolist(); l[ul2].uv = uv[i][2:4].tolist()
    for _ in range(int(m.max()) + 1): me.materials.append(bpy.data.materials.new('m'))
    bm.to_mesh(me); bm.free(); bpy.context.view_layer.objects.active = ob
    if len(me.polygons) > alvo:
        cheio = me.copy(); us = np.unique(t); pts = p[us][::max(1, len(us) // 1500)]
        while 1:
            d = ob.modifiers.new('d', 'DECIMATE'); d.ratio = alvo / len(cheio.polygons); d.use_collapse_triangulate = True
            bpy.ops.object.modifier_apply(modifier='d'); e = erro(ob, pts)
            if e < tol or alvo >= teto: break
            alvo = min(int(alvo * 1.15), teto); ob.data = cheio.copy()
        if tol < 1: print('ERRO', n, alvo, round(e * 1000, 1), 'mm', flush=True)
    me = ob.data; me.calc_loop_triangles(); U = me.uv_layers['uv'].data; U2 = me.uv_layers['mud'].data; idx = {}
    for lt in me.loop_triangles:
        tri = []
        for li in lt.loops:
            vi = me.loops[li].vertex_index; u = (*U[li].uv, *U2[li].uv); k = (vi, *(round(q, 3) for q in u))
            if k not in idx: idx[k] = len(P); P.append(list(me.vertices[vi].co)); UV.append(list(u))
            tri.append(idx[k])
        T.append(tri + [lt.material_index])
    bpy.data.objects.remove(ob)
for n in sorted({k.split('|')[0] for k in Z.files}):
    p, uv, t, m = (Z[n + '|' + x] for x in ('p', 'uv', 't', 'm')); alvo = int(Z[n + '|alvo']); fica = np.atleast_1d(Z[n + '|fica']) if n + '|fica' in Z.files else np.zeros(0, int); q0 = np.isin(m, fica); T0, M0 = t[q0], m[q0]  # letreiros: nao passam pela reducao, que borrava as letras
    if len(T0): t, m = t[~q0], m[~q0]
    if uv.shape[1] == 2: uv = np.column_stack([uv, uv])
    P, T, UV = [], [], []
    car, peca_ = (n.split('@') + [''])[:2]
    if peca_ == 'corpo' and len(t) > alvo:
        v = visible(car, p, t); print('VISIVEL', car, int(v.sum()), 'de', len(t), flush=True)
        if (~v).any() and v.any(): reduz(n, p, uv, t[~v], m[~v], 170, P, T, UV); t, m = t[v], m[v]
        reduz(n, p, uv, t, m, alvo, P, T, UV, .016, alvo + (1100 if car in GRANDES else 500))
    elif peca_ in ('mala', 'porta3', 'porta4'): reduz(n, p, uv, t, m, alvo, P, T, UV, .016, int(alvo * 1.5))
    elif len(t): reduz(n, p, uv, t, m, alvo, P, T, UV)
    if len(T0): us, inv = np.unique(T0, return_inverse=True); b0 = len(P); P += p[us].tolist(); UV += uv[us].tolist(); T += [[int(a) + b0 for a in f] + [int(q)] for f, q in zip(inv.reshape(-1, 3), M0)]
    for x, a in zip(('p', 'uv', 't'), (P, UV, T)): out[n + '|' + x] = np.array(a)
np.savez(sys.argv[-1], **out)
"""
def luz(p, t):
    """Luz assada por vertice: vem de cima, entao nao muda quando o carro gira."""
    f = np.cross(p[t[:, 1]] - p[t[:, 0]], p[t[:, 2]] - p[t[:, 0]]); _, ix = np.unique(np.round(p, 3), axis=0, return_inverse=True); n = np.zeros((ix.max() + 1, 3))
    for j in range(3): np.add.at(n, ix[t[:, j]], f)
    n = n[ix]; n /= np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-9); z = n[:, 2]
    alto = p[:, 2] > np.percentile(p[:, 2], 97)
    if z[alto].mean() < 0: z = -z
    return np.clip(.52 + .50 * np.maximum(z, 0) + .55 * np.maximum(z, 0) ** 6 + .12 * z, .38, 1.55)
def junta(ms, mat):
    off = np.cumsum([0] + [len(m['pos']) for m in ms[:-1]])
    return (np.concatenate([m['pos'] for m in ms]), np.concatenate([np.column_stack([m['uv'], m.get('mud', m['uv'])]) for m in ms]),
            np.concatenate([m['tri'].astype(int) + o for m, o in zip(ms, off)]), np.concatenate([np.full(len(m['tri']), mat(m)) for m in ms]))
# r86: pecas moveis que ficam dentro da carroceria e dos vidros, marcadas por triangulo (byte alto do numero da textura): 1 porta-malas, 2 e 3 portas de tras; nos vidros 1 para-brisa, 2 vidro de tras, 3 e 4 laterais de tras
GRUPO = {3: ('door_dside_r', 'window_lr'), 4: ('door_pside_r', 'window_rr'), 5: ('boot',), 6: ('windscreen',), 7: ('windscreen_r',)}
def pecas(r, o, ms, nomes):
    """Por malha do LOD 0, o osso dominante de cada vertice (indice local, traduzido pela paleta da geometria)."""
    out = []
    for mo in r.lista(r.p(o + 0x40)):
        for ge in r.lista(mo + 4):
            vb = r.p(ge + 0xc); nv, st, dec = r.u16(vb + 4), r.u32(vb + 0xc), r.p(vb + 0x10)
            d = rage._decl(r.u32(dec), struct.unpack_from('<Q', r.s, dec + 8)[0]); b, vo = r.dado(vb + 8); v = np.frombuffer(b, 'u1', nv * st, vo).reshape(nv, st)
            ix = v[:, d[2][0] + 2].astype(int); npal = r.u16(ge + 0x3e)
            if npal: ix = np.frombuffer(r.s, '<u2', npal, r.p(ge + 0x38))[np.minimum(ix, npal - 1)].astype(int)
            out.append(np.isin(ix, [i for i, x in enumerate(nomes) if x in ('door_dside_f', 'window_lf')]) * 1 + np.isin(ix, [i for i, x in enumerate(nomes) if x in ('door_pside_f', 'window_rf')]) * 2 + sum(np.isin(ix, [i for i, x in enumerate(nomes) if x in g_]) * c_ for c_, g_ in GRUPO.items()))
    assert [len(x) for x in out] == [len(m['pos']) for m in ms]
    return out
def cilindro(raio, x0, x1, n=14):
    """Pneu e aro de cinco raios nas medidas da roda do jogo; o lado de fora e o -x."""
    a = np.arange(n) * 2 * np.pi / n; anel = lambda x, r: np.column_stack([np.full(n, x), np.cos(a) * r, np.sin(a) * r])
    out = []
    def faixa(A, B, cor, sel=None):
        t = np.array([[k, (k + 1) % n, n + k, (k + 1) % n, n + (k + 1) % n, n + k] for k in range(n) if sel is None or sel(k)]).reshape(-1, 3)
        out.append(dict(pos=np.concatenate([A, B]), uv=np.zeros((2 * n, 2)), tri=t, tex=None, shader=('cor', cor)))
    pneu, aro, vao = (24, 24, 26), (168, 170, 176), (58, 58, 62); ri = raio * .64
    faixa(anel(x0, raio), anel(x1, raio), pneu)
    faixa(anel(x0, raio), anel(x0, ri), pneu)
    raiado = lambda k: (k * 5 // n) != ((k + 1) * 5 // n)
    faixa(anel(x0 + .02, ri), anel(x0 + .02, ri * .3), aro, raiado)
    faixa(anel(x0 + .02, ri), anel(x0 + .02, ri * .3), vao, lambda k: not raiado(k))
    faixa(anel(x0 + .02, ri * .3), anel(x0 + .02, .001), aro)
    return out
def janelas(m):
    return 'vehicle_generic_glasswindows' in (m['tex'] or '')
def so_de_fora(ms):
    """r85: the windows come twice in the game files (outer and inner face, under another shader). The inner one was going into the opaque headlight piece and made the opposite windows look frosted; two layers of glass were also twice as opaque. One layer stays."""
    p = np.concatenate([m['pos'][m['tri']] for m in ms]); c = p.mean(1); n = np.cross(p[:, 1] - p[:, 0], p[:, 2] - p[:, 0]); a = np.linalg.norm(n, axis=1, keepdims=True); n /= np.maximum(a, 1e-9); meio = np.array([0, 0, np.percentile(c[:, 2], 20) - .3])
    fora = (n * (c - meio)).sum(1) > 0; amostra = np.concatenate([p @ np.eye(3)] + [((p[:, [0]] * i + p[:, [1]] * j + p[:, [2]] * (4 - i - j)) / 4) for i in range(5) for j in range(5 - i)], 1); F = amostra[fora].reshape(-1, 3); Fn = np.repeat(n[fora], amostra.shape[1], 0); fica = np.ones(len(p), bool)
    for i in np.flatnonzero(~fora):
        d = F - c[i]; q = (d ** 2).sum(1) < .16 ** 2
        if q.any() and (np.abs((d[q] * n[i]).sum(1)) + (1 + Fn[q] @ n[i]) * .1 < .05).any(): fica[i] = False
    out, b = [], 0
    for m in ms:
        s = fica[b:b + len(m['tri'])]; b += len(m['tri'])
        if s.any(): out.append(dict(m, tri=m['tri'][s]))
    return out
ent, info, HINGE, TRK = {}, {}, {}, {}
SOBRA = ('mala', 'porta3', 'porta4', 'vidro1', 'vidro2', 'vidro3', 'vidro4')
# r87: o canal alfa de cada vertice do vidro das luzes diz qual lampada e. Farol: 0 e 1 os farois, 2 e 3 os piscas da frente, 4 a luz extra (letreiro do taxi). Lanterna: 0 e 1 posicao, 2 e 3 freio, 4 e 5 re, 6 e 7 piscas de tras, 8 freio do meio
LAMPADA = {1: ('farol', 0), 2: ('farol', 1), 5: ('farol', 2), 6: ('farol', 3), 14: ('farol', 4), 3: ('lanterna', 0), 4: ('lanterna', 1), 9: ('lanterna', 2), 10: ('lanterna', 3), 12: ('lanterna', 4), 13: ('lanterna', 5), 7: ('lanterna', 6), 8: ('lanterna', 7), 11: ('lanterna', 8)}  # e a de numero 0, sempre ligada com as outras (gabaritos do onibus, letreiros): 4 no farol, 9 na lanterna
PARTILHA = ('vehicle_generic_detail2', 'vehicle_generic_tyrewallblack')  # r87: texturas de todos os veiculos, guardadas uma vez so (CARTEX.DAT)
def pintura(r, o):
    """Os nomes das texturas que cada tinta usa: a quarta lista do shader paint3 (a segunda pintura: letreiros, faixas, linha do onibus) e se a sujeira e a de caminhao."""
    liv, trk = None, 0
    for m in r.lista(r.p(o + 8) + 8):
        sh = r.txt(r.p(m + 0x48)) if r.p(m + 0x48) else ''
        if 'paint' not in sh: continue
        par, k, tp = r.p(m + 0x14), r.u32(m + 0x1c), r.p(m + 0x24); tx = []
        for i in range(k):
            if r.s[tp + i] == 0: t = r.p(par + 4 * i); tx.append(rage.nome_tex(r.txt(r.p(t + 0x14))) if t and r.p(t + 0x14) else '')
        trk |= any('mud_truck' in t for t in tx)
        if 'paint3' in sh and liv is None and len(tx) > 2: liv = tx[2]
    return liv, trk
PECAS = ('corpo', 'dentro', 'porta', 'vidro', 'vidroporta', 'roda', 'longe', 'farol', 'lanterna', 'porta2', 'vidroporta2')  # as duas ultimas (r71): a porta do carona, que tambem abre
ALVO = dict(porta2=300, vidroporta2=50, corpo=1700, dentro=450, porta=420, vidro=220, vidroporta=50, roda=210, longe=420, farol=110, lanterna=120, mala=150, porta3=210, porta4=210, vidro1=60, vidro2=60, vidro3=40, vidro4=40)  # longe: o carro do transito, desenhado pelo processador; no GTA de PS2 o de longe tem poucas centenas de triangulos
info_liv = {}; TREM = ('subway_lo',)  # r88: one stiff body, with the wheels of the bogies drawn as plain cylinders
for n, cor in CARROS:
    r = rage.Rsc(im.ler(n + '.wft')); o = r.p(0xB4); L = rage.drawable(r, o)['lods']; B = ossos(r, o)
    propria = rage.texturas(rage.Rsc(im.ler(n + '.wtd'))); pinta = n not in ('taxi', 'cabby', 'police', 'ambulance', 'firetruk', 'nstockade', 'police2', 'polpatriot', 'pstockade', 'fbi');
    nl_, TRK[n] = pintura(r, o); LIV = propria.get(nl_, COMUM.get(nl_)) if nl_ else None  # r87: a segunda pintura de todo veiculo que tem uma (antes so a de 4; onibus, carro-forte, taxis, furgoes e caminhoes perdiam a deles)
    for lod_ in L:
        for m_ in lod_:
            if 'paint' not in m_['shader']: continue
            u1, u2 = m_['uv'], m_.get('uv2'); lama = u1
            if 'paint3' in m_['shader'] and u2 is not None and LIV is not None and m_['tex'] not in propria: m_['uv'] = u2
            elif 'paint1' in m_['shader'] and u2 is not None: lama = u2
            m_['mud'] = np.where(np.abs(lama) > 8, np.mod(lama, 1), lama)
    mats = [('cor', (180, 180, 180) if pinta else cor)]
    def chave_de(m):
        sh = m['shader']
        if 'badge' in sh: return ('dec', propria[m['tex']]) if m['tex'] in propria else ('nada', 0)
        if 'paint' in sh and m['tex'] in propria: return ('tex', propria[m['tex']])  # tinta com desenho proprio: anuncios do onibus, bau dos caminhoes
        if 'paint3' in sh and LIV is not None: return ('liv', LIV)
        if 'paint' in sh: return mats[0]
        if janelas(m): return ('vidro', (112, 140, 156))
        if 'glass' in sh and 'light' in (m['tex'] or '') and m['tex'] in propria: return ('tex', propria[m['tex']])  # barra de luzes do teto
        if 'glass' in sh: return ('vidro', (112, 140, 156))
        if 'interior' in sh: return ('cor', (58, 52, 46))
        if m['tex'] in PARTILHA: return ('com', PARTILHA.index(m['tex']))
        if 'tire' in sh: return ('cor', (24, 24, 26))
        if m['tex'] in propria: return ('tex', propria[m['tex']])
        if m['tex'] in COMUM: return ('tex', COMUM[m['tex']])
        return ('cor', (70, 70, 72))
    def mat(m, c=None):
        chave_ = c or chave_de(m)
        for i, x in enumerate(mats):
            if x[0] == chave_[0] and (x[1] is chave_[1] if x[0] in ('tex', 'liv', 'dec') else x[1] == chave_[1]): return i
        mats.append(chave_); return len(mats) - 1
    porta = pecas(r, o, L[0], list(B)) if n not in TREM else [np.zeros(len(m['pos']), int) for m in L[0]]; grupos = {x: [] for x in PECAS + SOBRA}
    for m, dp in zip(L[0], porta):
        sh = m['shader']
        if any(x in sh for x in ('shuts', 'tire')) or chave_de(m)[0] == 'nada': continue
        naPorta, naOutra = ((dp[m['tri']] == q_).sum(1) >= 2 for q_ in (1, 2))
        movel = {c_: (dp[m['tri']] == c_).sum(1) >= 2 for c_ in GRUPO}
        if n in ('bus',): movel = {c_: q_ & (c_ >= 6) for c_, q_ in movel.items()}  # as portas do onibus sao de dobrar
        for sel, e in ((naPorta, 1), (naOutra, 2), *((q_, c_) for c_, q_ in movel.items()), (~naPorta & ~naOutra & ~np.any(list(movel.values()), 0), 0)):
            if not sel.any(): continue
            us, inv = np.unique(m['tri'][sel], return_inverse=True)
            sub = dict(m, pos=m['pos'][us], uv=m['uv'][us], tri=inv.reshape(-1, 3), **({'mud': m['mud'][us]} if 'mud' in m else {}))
            if 'light' in sh and e not in (1, 2) and not janelas(m) and m['cor'] is not None: # o vidro de cada lampada, para acender sozinha
                a_ = np.asarray(m['cor'])[us][:, 3].astype(int)[sub['tri'][:, 0]]; resto = ~np.isin(a_, list(LAMPADA))
                for q_, (nome_, c_) in LAMPADA.items():
                    if (a_ == q_).any(): grupos[nome_].append(dict(sub, tri=sub['tri'][a_ == q_], lampada=c_))
                y_ = sub['pos'][sub['tri']][:, :, 1].mean(1)
                for nome_, c_, q_ in (('farol', 4, resto & (y_ > 0)), ('lanterna', 9, resto & (y_ <= 0))):
                    if q_.any(): grupos[nome_].append(dict(sub, tri=sub['tri'][q_], lampada=c_))
                continue
            g_ = ('vidro', 'vidroporta', 'vidroporta2', 'vidro3', 'vidro4', 'vidro2', 'vidro1', 'vidro2')[e] if 'glass' in sh or janelas(m) else ('', 'porta', 'porta2', 'porta3', 'porta4', 'mala', 'corpo', 'corpo')[e] if e else 'dentro' if 'interior' in sh else 'corpo'
            grupos[g_].append(sub)
    for x in ('vidro', 'vidroporta', 'vidroporta2', 'vidro1', 'vidro2', 'vidro3', 'vidro4'):
        w_ = [m for m in grupos[x] if janelas(m)]
        if w_: a_ = sum(len(m['tri']) for m in w_); w_ = so_de_fora(w_); grupos[x] = [m for m in grupos[x] if not janelas(m)] + w_; print(n, x, a_, '->', sum(len(m['tri']) for m in w_), 'triangulos de janela')
    grupos['longe'] = [m for m in (L[1] or L[0]) if not any(x in m['shader'] for x in ('badge', 'shuts', 'tire', 'interior', 'light'))]
    W = roda(r, o) or (cilindro(.38, -.07, .07, 10) if n in TREM else [])
    if not W: sys.exit(f'{n}: roda nao encontrada')
    raio = max(np.abs(m['pos'][:, 2]).max() for m in W)
    Wp = np.concatenate([m['pos'] for m in W]); grupos['roda'] = roda(r, o, 1) or W
    for x in ('mala', 'porta3', 'porta4'):  # lasca de poucos triangulos nao e porta
        if sum(len(m['tri']) for m in grupos[x]) < 12: grupos['corpo'] += grupos[x]; grupos[x] = []
    def meio_(x): q_ = np.concatenate([m['pos'][m['tri'].ravel()] for m in grupos[x]]); return (q_.min(0) + q_.max(0)) / 2, np.ptp(q_, 0)
    if not grupos['vidro'] and any(grupos[y] for y in SOBRA[3:]): y = next(y for y in SOBRA[3:] if grupos[y]); grupos['vidro'] = [dict(grupos[y][0], tri=grupos[y][0]['tri'][:1])]  # todo o vidro tem dono: um triangulo segura a peca
    h_ = np.zeros(12, 'f4'); fl_ = 0
    for b_, x, osso_ in ((1, 'porta3', 'door_dside_r'), (2, 'porta4', 'door_pside_r')):
        if grupos[x]:
            c_, t_ = meio_(x); d_ = B[osso_]; v_ = c_ - d_; barn = t_[0] > t_[1]; fora_ = np.array([0, -1.]) if barn else np.array([np.sign(d_[0]), 0]); fl_ |= b_ | (16 if barn else 0); h_[b_ * 3 - 3:b_ * 3] = d_[0], d_[1], np.sign(-v_[1] * fora_[0] + v_[0] * fora_[1]) * (1.7 if barn else 1.12)
    if grupos['mala']:
        c_, t_ = meio_('mala'); d_ = B['boot']; fl_ |= 4; h_[6:9] = d_[1], d_[2], -1.5 if c_[2] - d_[2] > .15 else 1.2
        if grupos['vidro2'] and 'windscreen_r' in B:
            w_ = meio_('vidro2')[0]; fl_ |= 8 * int(np.abs(w_ - B['windscreen_r'] - d_).sum() < np.abs(w_ - B['windscreen_r']).sum())  # tampa que leva o vidro junto
    h_[9] = fl_; h_[10:12] = B['seat_pside_r'][1:3] if 'seat_pside_r' in B else (0, 0); HINGE[n] = h_; print(n, 'moveis', fl_, h_[:9].round(2).tolist())
    for x in PECAS + SOBRA:
        if not grupos[x]:
            if x in SOBRA: continue
            if x not in ('vidroporta', 'vidro', 'dentro', 'farol', 'lanterna', 'porta2', 'vidroporta2') and n not in TREM: sys.exit(f'{n}: peca {x} vazia')
            continue
        def mat_(m): return mat(m) + 64 * m.get('lampada', 0)
        p_, uv, t, mi = junta(grupos[x], mat_)
        if n in ('police', 'police2', 'polpatriot') and x == 'vidro':  # barra do teto: no jogo a tampa e clara e a cor vem da lampada; aqui metade vermelha, metade azul
            tx_ = next((i_ for i_, c_ in enumerate(mats) if c_[0] == 'tex' and c_[1] is propria.get('noose_lights')), -1); q_ = mi == tx_; cx_ = p_[t][:, :, 0].mean(1)
            mi = np.where(q_ & (cx_ < 0), mat(None, ('cor', (190, 24, 24))), np.where(q_, mat(None, ('cor', (28, 60, 200))), mi))
        fica_ = [i_ for i_, c_ in enumerate(mats) if c_[0] == 'dec' or (c_[0] == 'liv' and (mi == i_).sum() < 700)]
        if x in ('corpo', 'porta', 'porta2', 'porta3', 'porta4', 'mala') and np.isin(mi, fica_).any(): ent[f'{n}@{x}|fica'] = np.array(fica_)
        k = f'{n}@{x}'; ent.update({k + '|p': p_, k + '|uv': uv, k + '|t': t, k + '|m': mi, k + '|alvo': (3200 if n in TREM and x == 'corpo' else ALVO[x]) - (sum(ALVO[y] for y in ('mala', 'porta3', 'porta4') if grupos[y]) if x == 'corpo' else 0)})
    p_, uv, t, mi = junta(cilindro(raio, Wp[:, 0].min(), Wp[:, 0].max(), 8), lambda m: mat(m, m['shader'])); k = f'{n}@rodaL'; ent.update({k + '|p': p_, k + '|uv': uv, k + '|t': t, k + '|m': mi, k + '|alvo': 999})  # roda de 6 lados so para o carro de longe
    rodas = [B[x] for x in ('wheel_lf', 'wheel_lr', 'wheel_rf', 'wheel_rr')]
    info[n] = (mats, rodas, raio, B['door_dside_f'], B['seat_dside_f'])
bl = os.path.abspath(os.path.join(os.path.dirname(sys.executable), '..', '..', '..', 'blender.exe'))
with tempfile.TemporaryDirectory() as tmp:
    s_ = os.path.join(tmp, 'redutor.py'); open(s_, 'w').write(REDUTOR); M, filas = {}, []; nomes = [n for n, _ in CARROS]; nf = min(5, len(nomes))
    for i in range(nf):  # r85: five Blenders side by side
        a_, b_ = (os.path.join(tmp, f'{x}{i}.npz') for x in ('in', 'out')); meus = set(nomes[i::nf]); np.savez(a_, **{k: v for k, v in ent.items() if k.split('@')[0] in meus}); log = open(os.path.join(tmp, f'log{i}.txt'), 'w+')
        filas.append((subprocess.Popen([bl, '-b', '--factory-startup', '-P', s_, '--', a_, b_], stdout=log, stderr=subprocess.STDOUT), b_, log))
    for pr_, b_, log in filas:
        pr_.wait(); log.seek(0); txt = log.read(); log.close(); print('\n'.join(l for l in txt.splitlines() if l.startswith('ERRO')))
        if not os.path.exists(b_): sys.exit('o Blender nao reduziu os carros:\n' + txt[-2000:])
        with np.load(b_) as z: M.update({x: z[x] for x in z.files})
out = struct.pack('<I12x', len(CARROS))
def letreiro():
    """LCPD em azul sobre branco, com faixa: desenhado aqui ponto a ponto."""
    L_ = {'L': ('10000',) * 6 + ('11111',), 'C': ('01110', '10001', '10000', '10000', '10000', '10001', '01110'), 'P': ('11110', '10001', '10001', '11110', '10000', '10000', '10000'), 'D': ('11110', '10001', '10001', '10001', '10001', '10001', '11110')}
    a = np.full((64, 64, 4), 255, 'u1'); a[..., :3] = (226, 229, 232); x = 3
    for c in 'LCPD':
        g_ = np.kron(np.array([[int(k) for k in l] for l in L_[c]]), np.ones((6, 2))) > 0; a[4:46, x:x + 10][g_[:, :10]] = (28, 46, 120, 255); x += 15
    a[52:58] = (28, 46, 120, 255); a[60:62] = (150, 30, 34, 255); return a
def mapa(v, lado): a = X.encolhe(rage.decodifica(*v[:3], v[4], 512 if lado > 128 else 256, v[3]), lado, lado); return a if a.shape[2] == 4 else np.concatenate([a, np.full((lado, lado, 1), 255, 'u1')], 2)
def textura16(a, k=0, alfa=128, fura=False, cinza=False):
    """TexD: 16 cores. fura: o que e transparente na textura do jogo vira a cor 15, que nao se desenha."""
    lado = a.shape[0]; a = a.copy(); fora = a[..., 3] < 110 if fura else np.zeros((lado, lado), bool); a[..., 3] = 255
    if fora.any() and not fora.all(): a[fora, :3] = a[~fora][:, :3].mean(0)
    at, _ = X.paleta(a, 15 if fura else 16); cores, ix = np.unique(at.reshape(-1, 4), axis=0, return_inverse=True); ix = ix.reshape(lado, lado).astype('u1'); pal = np.zeros((16, 4), 'u1'); pal[:len(cores)] = cores; pal[:, 3] = alfa
    if cinza: c_, ix = cinzas(a); pal[:, :3] = c_
    if fura: ix[fora] = 15; pal[15] = 0
    b = struct.pack('<4H8x', 0, lado, lado, k) + pal.tobytes() + (ix[:, ::2] | ix[:, 1::2] << 4).tobytes(); return b + b'\0' * (-len(b) % 16)
def cinzas(a, tons=10):
    """r87: paleta das texturas de detalhe: tons de cinza de verdade para metal e plastico e o resto para as cores vivas (a reducao comum misturava as duas coisas, e o cromado saia bege)."""
    p = a[..., :3].reshape(-1, 3).astype('f4'); s_ = p.max(1) - p.min(1); g_ = s_ < 40; y = p.mean(1); c = np.quantile(y[g_], (np.arange(tons) + .5) / tons)
    for _ in range(20): k = np.abs(y[g_][:, None] - c).argmin(1); c = np.array([y[g_][k == i].mean() if (k == i).any() else c[i] for i in range(tons)])
    v = p[~g_]; r = np.random.default_rng(1); n = 16 - tons; d = v[r.choice(len(v), n)]
    for _ in range(25): k = ((v[:, None] - d) ** 2).sum(2).argmin(1); d = np.array([v[k == i].mean(0) if (k == i).any() else v[r.integers(len(v))] for i in range(n)])
    ix = np.zeros(len(p), 'u1'); ix[g_] = np.abs(y[g_][:, None] - c).argmin(1); ix[~g_] = tons + ((v[:, None] - d) ** 2).sum(2).argmin(1); return np.concatenate([np.repeat(c[:, None], 3, 1), d]).round().astype('u1'), ix.reshape(a.shape[:2])
def usa_pintura(U, T, v):
    """Triangulos em que a segunda pintura tem alguma coisa desenhada."""
    a = mapa(v, 64)[..., 3] >= 110; r = np.zeros(len(T), bool); w = [(i / 6, j / 6, (6 - i - j) / 6) for i in range(7) for j in range(7 - i)]
    for q in w: c = np.floor(np.mod((U[T[:, :3], :2] * np.array(q)[None, :, None]).sum(1), .99999) * 64).astype(int); r |= a[c[:, 1], c[:, 0]]
    return r
def malha(P, U, T, mats, lado_tex, grupo=None):
    """P, U {pintura, sujeira}, T {tres vertices, material}. Tinta: o triangulo sai com o mapa da sujeira e a marca 0x4000; a segunda pintura vai por cima, em triangulos proprios."""
    grupo = np.zeros(len(T), int) if grupo is None else grupo; T = T.copy(); LZ = luz(P, T[:, :3]); liv = [i for i, m in enumerate(mats) if m[0] == 'liv']; T = np.column_stack([T, np.zeros(len(T), int)])
    for i in liv:
        q = T[:, 3] == i
        if q.any(): k = np.flatnonzero(q)[usa_pintura(U, T[q], mats[i][1])]; d = T[k].copy(); T[q, 3] = 0; d[:, 4] = 1; T = np.concatenate([T, d]); grupo = np.concatenate([grupo, grupo[k]])
    tinta = T[:, 3] == 0; V = np.concatenate([np.column_stack([P, U[:, :2], LZ]), np.column_stack([P, U[:, 2:4] if U.shape[1] > 2 else U, LZ])]); T[tinta, :3] += len(P); mats = list(mats)
    com = next((i for i, m in enumerate(mats) if m == ('com', 0)), -1)
    if com >= 0 and (T[:, 3] == com).any():  # a textura de detalhes vai em quatro quadros de 128 (o limite do motor); so o triangulo que atravessa quadros fica com a inteira, reduzida
        k = np.flatnonzero(T[:, 3] == com); u = V[T[k, :3], 3:5].copy(); u -= np.floor(u.min(1, keepdims=True) + .002); q = np.floor(u.mean(1) * 2); w = u * 2 - q[:, None]; bom = (q >= 0).all(1) & (q <= 1).all(1) & (w > -.02).all((1, 2)) & (w < 1.02).all((1, 2)); k, w, q = k[bom], np.clip(w[bom], .004, .996), q[bom].astype(int)
        N = V[T[k, :3]].reshape(-1, 6).copy(); N[:, 3:5] = w.reshape(-1, 2); T[k, :3] = np.arange(len(N)).reshape(-1, 3) + len(V); V = np.concatenate([V, N]); T[k, 3] = len(mats) + q[:, 0] + 2 * q[:, 1]; mats += [('com', 4 + i) for i in range(4)]
    V, iv = np.unique(V.round(5), axis=0, return_inverse=True); T[:, :3] = iv.reshape(-1)[T[:, :3]]; us, inv = np.unique(T[:, :3], return_inverse=True); V = V[us]; T[:, :3] = inv.reshape(-1, 3)
    usados = sorted(set(T[:, 3].tolist())); cod = np.searchsorted(usados, T[:, 3]); ordem = np.lexsort((cod, T[:, 4], grupo)); T, cod, tinta, grupo = T[ordem], cod[ordem], tinta[ordem], grupo[ordem]; T = np.column_stack([T[:, :3], cod | grupo << 8 | tinta * 0x4000])
    b = struct.pack('<3I4x', len(V), len(T), len(usados)) + V.astype('<f4').tobytes() + T.astype('<u2').tobytes(); b += b'\0' * (-len(b) % 16)
    for tipo, v in [mats[i] for i in usados]:
        if tipo == 'com': b += struct.pack('<4H8x', 0, 0, 0, v) + bytes(64); continue
        if tipo in ('tex', 'liv', 'dec'): b += textura16(mapa(v, 64 if tipo == 'dec' else max(lado_tex, 64) if tipo == 'liv' else lado_tex), fura=tipo != 'tex')
        else: a = np.zeros((16, 16, 4), 'u1'); a[..., :3] = v; b += textura16(a, alfa=46 if tipo == 'vidro' else 128)
    return b
cor_de = dict(CARROS)
for n, _ in CARROS:
    mats, rodas, raio, dobra, banco = info[n]
    solo = float(min(c[2] for c in rodas) - raio)
    out += struct.pack('<20f', solo, raio, *dobra, *banco, *np.concatenate(rodas))
    for x in PECAS:
        if f'{n}@{x}|p' not in M: out += struct.pack('<16x'); continue
        P, U, T = (M[f'{n}@{x}|' + y] for y in ('p', 'uv', 't')); G_ = None
        if x in ('corpo', 'vidro'):  # as pecas moveis entram no fim, cada uma com o seu numero
            G_ = np.zeros(len(T), int)
            for q_, y in enumerate(('mala', 'porta3', 'porta4') if x == 'corpo' else ('vidro1', 'vidro2', 'vidro3', 'vidro4')):
                if f'{n}@{y}|p' in M: t_ = M[f'{n}@{y}|t'].copy(); t_[:, :3] += len(P); P = np.concatenate([P, M[f'{n}@{y}|p']]); U = np.concatenate([U, M[f'{n}@{y}|uv']]); T = np.concatenate([T, t_]); G_ = np.concatenate([G_, np.full(len(t_), q_ + 1)])
        if x == 'longe':
            wp, wuv, wt = (M[f'{n}@rodaL|' + y] if f'{n}@rodaL|p' in M else M[f'{n}@roda|' + y] for y in ('p', 'uv', 't')); Ps, Us, Ts = [P], [U], [T]; nv = len(P)
            for c in rodas:
                q, tt = wp.copy(), wt.copy()
                if c[0] > 0: q[:, 0] *= -1; tt[:, [0, 1]] = tt[:, [1, 0]]
                tt[:, :3] += nv; Ps.append(q + c); Us.append(wuv); Ts.append(tt); nv += len(q)
            P, U, T = np.concatenate(Ps), np.concatenate(Us), np.concatenate(Ts)
        if x in ('farol', 'lanterna'): T = T.copy(); G_ = T[:, 3] >> 6; T[:, 3] &= 63
        if G_ is not None and len(G_) < len(T): G_ = np.concatenate([G_, np.zeros(len(T) - len(G_), int)])
        out += malha(P, U, T, mats, 32 if x == 'longe' else 128 if n in ('police', 'ambulance', 'firetruk', 'nstockade', 'taxi', 'cabby', 'bus', 'stockade', 'noose', 'police2', 'polpatriot', 'pstockade') and x in ('corpo', 'porta', 'porta2') else 64, G_)
        print(n, x, len(P), 'vertices', len(T), 'triangulos')
open(os.path.join(saida, 'CARROS.DAT'), 'wb').write(out); print(f'CARROS.DAT {len(out) // 1024} KB')
idx = struct.pack('<I12x', len(CARROS)); q = 16  # CARROS.IDX: por carro os 20 numeros, onde comeca, tamanho e quantas texturas (o motor nao precisa mais ler o arquivo todo na partida)
for _ in CARROS:
    o = q; q += 80; nt = 0
    for _k in PECAS:
        nv_, nt_, nx_ = struct.unpack_from('<3I', out, q); q += 16 + nv_ * 24 + nt_ * 8; q += -q % 16
        for _j in range(nx_): w_, h_ = struct.unpack_from('<2H', out, q + 2); nt += w_ > 0; q += 80 + w_ * h_ // 2; q += -q % 16
    if nt > 40: sys.exit(f"carro com {nt} texturas: o motor guarda 40")
    idx += out[o:o + 80] + struct.pack('<4I', o, q - o, nt, TRK[_[0]])
assert q == len(out); open(os.path.join(saida, 'CARROS.IDX'), 'wb').write(idx)
open(os.path.join(saida, 'HINGES.DAT'), 'wb').write(struct.pack('<I12x', len(CARROS)) + b''.join(HINGE[n].astype('<f4').tobytes() for n, _ in CARROS))  # r86: dobradicas das portas de tras {x, y, angulo aberta} x 2, porta-malas {y, z, angulo}, marcas (1, 2: portas; 4: porta-malas; 8: leva o vidro; 16: portas de furgao), banco de tras {y, z}
# CARTEX.DAT (r87): as texturas de todos os veiculos: detalhes (grades, para-choques, placas, luzes), pneu e aro, e as duas mascaras de sujeira do jogo (a transparencia e a quantidade de barro)
def barro(v):
    a = mapa(v, 128); q = a[..., :3].mean(2); n = np.clip(np.round(q / 255 * 15), 0, 15).astype('u1'); pal = np.zeros((16, 4), 'u1'); pal[:, :3] = 255; pal[:, 3] = np.round(np.arange(16) / 15 * 128); return struct.pack('<4H8x', 0, 128, 128, 0) + pal.tobytes() + (n[:, ::2] | n[:, 1::2] << 4).tobytes()
open(os.path.join(saida, 'CARTEX.DAT'), 'wb').write(textura16(mapa(COMUM[PARTILHA[0]], 128), cinza=True) + textura16(mapa(COMUM[PARTILHA[1]], 128)) + barro(COMUM['vehicle_genericmud_car']) + barro(COMUM.get('vehicle_genericmud_truck', COMUM['vehicle_genericmud_car'])) + b''.join(textura16(mapa(COMUM[PARTILHA[0]], 256)[y:y + 128, x:x + 128], cinza=True) for y in (0, 128) for x in (0, 128)))

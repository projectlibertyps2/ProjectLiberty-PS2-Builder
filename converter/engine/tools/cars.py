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
    # r66: esportivos, sedas, vans, caminhoes e onibus. Entram sempre no fim (a ordem e a do motor, carros.c)
    ('turismo', (196, 30, 26)), ('supergt', (150, 156, 164)), ('coquette', (34, 60, 120)), ('sultanrs', (60, 66, 74)), ('feltzer', (30, 32, 40)), ('cognoscenti', (28, 28, 34)), ('stretch', (16, 16, 20)), ('huntley', (24, 34, 60)), ('habanero', (120, 32, 34)), ('rancher', (128, 84, 44)), ('rebla', (170, 172, 178)), ('premier', (110, 116, 124)), ('pres', (80, 24, 28)), ('perennial', (96, 104, 86)), ('manana', (150, 60, 40)), ('marbella', (120, 120, 128)), ('lokus', (40, 56, 86)), ('hakumai', (170, 164, 150)), ('dilettante', (126, 150, 164)), ('intruder', (56, 60, 70)), ('uranus', (140, 34, 40)), ('willard', (104, 92, 74)), ('vincent', (66, 80, 100)), ('virgo', (90, 40, 36)), ('voodoo', (70, 40, 110)), ('ruiner', (24, 24, 28)), ('peyote', (60, 150, 150)), ('blista', (180, 60, 30)), ('df8', (180, 180, 186)), ('buccaneer', (40, 70, 50)), ('faction', (110, 70, 30)), ('fortune', (140, 140, 146)), ('solair', (120, 124, 130)), ('pinnacle', (50, 56, 66)), ('chavos', (156, 40, 36)), ('stalion', (170, 110, 30)), ('speedo', (196, 198, 200)), ('moonbeam', (110, 84, 60)), ('steed', (224, 224, 220)), ('boxville', (206, 206, 200)), ('benson', (222, 222, 218)), ('yankee', (220, 220, 216)), ('biff', (150, 130, 60)), ('packer', (120, 34, 30)), ('phantom', (40, 60, 110)), ('flatbed', (90, 100, 96)), ('trash', (222, 224, 220)), ('stockade', (66, 84, 70)), ('mrtasty', (236, 226, 216)), ('romero', (18, 18, 20)), ('noose', (28, 30, 34)), ('bus', (214, 218, 222)),
    ('nstockade', (30, 32, 36))]  # r73: o carro-forte da NOOSE
if os.environ.get('SO_CARROS'): CARROS = [c for c in CARROS if c[0] in os.environ['SO_CARROS'].split(',')]  # refaz so estes (juntar com junta_carros)  # ambulancia e bombeiros: so chamados (nao andam no transito)
COMUM = rage.texturas(rage.Rsc(im.ler('vehshare.wtd')))
def ossos(r, o):
    sk = r.p(o + 0x0C); b = r.p(sk)
    return {r.txt(r.p(b + 0xE0 * i)): np.array(struct.unpack_from('<3f', r.s, b + 0xE0 * i + 0x20)) for i in range(r.u16(sk + 0x14))}
def roda(r, o):
    for off in range(0, len(r.s) - 0x80, 16):
        if off != o and r.u32(off) == r.u32(o) and r.u32(off + 0x40) >> 28 == 5:
            try:
                L = rage.drawable(r, off)['lods']
            except Exception: continue
            ms = L[0]
            if ms and all(.2 < np.ptp(m['pos'][:, 2]) < 1.3 and np.ptp(m['pos'][:, 0]) < .6 for m in ms): return ms
    return []
REDUTOR = r"""
import bpy, bmesh, sys, numpy as np
Z = np.load(sys.argv[-2]); out = {}
bpy.ops.wm.read_factory_settings(use_empty=True)
for n in sorted({k.split('|')[0] for k in Z.files}):
    p, uv, t, m = (Z[n + '|' + x] for x in ('p', 'uv', 't', 'm')); alvo = int(Z[n + '|alvo']); fica = int(Z[n + '|fica']) if n + '|fica' in Z.files else -1; T0 = t[m == fica]  # letreiros: nao passam pela reducao, que borrava as letras
    if len(T0): t, m = t[m != fica], m[m != fica]
    me = bpy.data.meshes.new(n); ob = bpy.data.objects.new(n, me); bpy.context.scene.collection.objects.link(ob)
    bm = bmesh.new(); ul = bm.loops.layers.uv.new('uv'); solda = {}; vs = []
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
        for l, i in zip(f.loops, tri): l[ul].uv = uv[i].tolist()
    for _ in range(int(m.max()) + 1): me.materials.append(bpy.data.materials.new('m'))
    bm.to_mesh(me); bm.free(); bpy.context.view_layer.objects.active = ob
    if len(me.polygons) > alvo:
        d = ob.modifiers.new('d', 'DECIMATE'); d.ratio = alvo / len(me.polygons); d.use_collapse_triangulate = True
        bpy.ops.object.modifier_apply(modifier='d')
    me = ob.data; me.calc_loop_triangles(); U = me.uv_layers[0].data; idx = {}; P, T, UV = [], [], []
    for lt in me.loop_triangles:
        tri = []
        for li in lt.loops:
            vi = me.loops[li].vertex_index; u = U[li].uv; k = (vi, round(u[0], 3), round(u[1], 3))
            if k not in idx: idx[k] = len(P); P.append(list(me.vertices[vi].co)); UV.append([u[0], u[1]])
            tri.append(idx[k])
        T.append(tri + [lt.material_index])
    if len(T0): us, inv = np.unique(T0, return_inverse=True); b0 = len(P); P += p[us].tolist(); UV += uv[us].tolist(); T += [[int(a) + b0 for a in f] + [fica] for f in inv.reshape(-1, 3)]
    for x, a in zip(('p', 'uv', 't'), (P, UV, T)): out[n + '|' + x] = np.array(a)
    bpy.data.objects.remove(ob)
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
    return (np.concatenate([m['pos'] for m in ms]), np.concatenate([m['uv'] for m in ms]),
            np.concatenate([m['tri'].astype(int) + o for m, o in zip(ms, off)]), np.concatenate([np.full(len(m['tri']), mat(m)) for m in ms]))
def pecas(r, o, ms, nomes):
    """Por malha do LOD 0, o osso dominante de cada vertice (indice local, traduzido pela paleta da geometria)."""
    out = []
    for mo in r.lista(r.p(o + 0x40)):
        for ge in r.lista(mo + 4):
            vb = r.p(ge + 0xc); nv, st, dec = r.u16(vb + 4), r.u32(vb + 0xc), r.p(vb + 0x10)
            d = rage._decl(r.u32(dec), struct.unpack_from('<Q', r.s, dec + 8)[0]); b, vo = r.dado(vb + 8); v = np.frombuffer(b, 'u1', nv * st, vo).reshape(nv, st)
            ix = v[:, d[2][0] + 2].astype(int); npal = r.u16(ge + 0x3e)
            if npal: ix = np.frombuffer(r.s, '<u2', npal, r.p(ge + 0x38))[np.minimum(ix, npal - 1)].astype(int)
            out.append(np.isin(ix, [i for i, x in enumerate(nomes) if x in ('door_dside_f', 'window_lf')]) * 1 + np.isin(ix, [i for i, x in enumerate(nomes) if x in ('door_pside_f', 'window_rf')]) * 2)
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
ent, info = {}, {}
PECAS = ('corpo', 'dentro', 'porta', 'vidro', 'vidroporta', 'roda', 'longe', 'farol', 'lanterna', 'porta2', 'vidroporta2')  # as duas ultimas (r71): a porta do carona, que tambem abre
ALVO = dict(porta2=300, vidroporta2=50, corpo=1560, dentro=450, porta=380, vidro=220, vidroporta=50, roda=400, longe=260, farol=90, lanterna=90)  # longe: o carro do transito, desenhado pelo processador; no GTA de PS2 o de longe tem poucas centenas de triangulos
info_liv = {}
for n, cor in CARROS:
    r = rage.Rsc(im.ler(n + '.wft')); o = r.p(0xB4); L = rage.drawable(r, o)['lods']; B = ossos(r, o)
    propria = rage.texturas(rage.Rsc(im.ler(n + '.wtd'))); pinta = n not in ('taxi', 'cabby', 'police', 'ambulance', 'firetruk', 'nstockade');
    LIV = (COMUM.get('vehicle_generic_police_livery') or propria.get('police_livery')) if n == 'police' else propria.get({'ambulance': 'ambulance_decals', 'firetruk': 'firetruck_decals', 'nstockade': 'nstockade_livery'}.get(n))  # ambulancia (AMBULANCE, emblemas) e bombeiros (FIRE, numero) usam o mesmo tipo de pintura; pintura de verdade da viatura (LCPD, POLICE, numero): vai na segunda coordenada de textura da pintura 3
    if LIV is not None:
        for lod_ in L:
            for m_ in lod_:
                if 'paint3' in m_['shader'] and m_.get('uv2') is not None: m_['uv'] = m_['uv2']
    info_liv[n] = LIV is not None; mats = [('cor', (180, 180, 180))] if pinta else []
    def chave_de(m):
        sh = m['shader']
        if 'paint3' in sh and LIV is not None: return ('liv', (LIV, cor))
        if 'paint' in sh: return ('cor', (180, 180, 180) if pinta else cor)
        if 'glass' in sh and 'light' in (m['tex'] or '') and m['tex'] in propria: return ('tex', propria[m['tex']])  # barra de luzes do teto
        if 'glass' in sh: return ('vidro', (112, 140, 156))
        if 'interior' in sh: return ('cor', (58, 52, 46))
        if 'tire' in sh: return ('cor', (24, 24, 26))
        if m['tex'] in propria: return ('tex', propria[m['tex']])
        if m['tex'] in COMUM: return ('tex', COMUM[m['tex']])
        return ('cor', (70, 70, 72))
    def mat(m, c=None):
        chave_ = c or chave_de(m)
        for i, x in enumerate(mats):
            if x[0] == chave_[0] and (x[1] is chave_[1] if x[0] == 'tex' else x[1][0] is chave_[1][0] if x[0] == 'liv' else x[1] == chave_[1]): return i
        mats.append(chave_); return len(mats) - 1
    porta = pecas(r, o, L[0], list(B)); grupos = {x: [] for x in PECAS}
    for m, dp in zip(L[0], porta):
        sh = m['shader']
        if any(x in sh for x in ('badge', 'shuts', 'tire')): continue
        naPorta, naOutra = ((dp[m['tri']] == q_).sum(1) >= 2 for q_ in (1, 2))
        for sel, e in ((naPorta, 1), (naOutra, 2), (~naPorta & ~naOutra, 0)):
            if not sel.any(): continue
            us, inv = np.unique(m['tri'][sel], return_inverse=True)
            sub = dict(m, pos=m['pos'][us], uv=m['uv'][us], tri=inv.reshape(-1, 3))
            if 'light' in sh and not e: # o vidro do farol e da lanterna, para acender sozinho
                y_ = sub['pos'][sub['tri']][:, :, 1].mean(1)
                for nome_, k_ in (('farol', y_ > 0), ('lanterna', y_ <= 0)):
                    if k_.any(): grupos[nome_].append(dict(sub, tri=sub['tri'][k_]))
                continue
            g_ = ('vidro', 'vidroporta', 'vidroporta2')[e] if 'glass' in sh else ('', 'porta', 'porta2')[e] if e else 'dentro' if 'interior' in sh else 'corpo'
            grupos[g_].append(sub)
    grupos['longe'] = [m for m in (L[1] or L[0]) if not any(x in m['shader'] for x in ('badge', 'shuts', 'tire', 'interior', 'light'))]
    W = roda(r, o)
    if not W: sys.exit(f'{n}: roda nao encontrada')
    raio = max(np.abs(m['pos'][:, 2]).max() for m in W)
    Wp = np.concatenate([m['pos'] for m in W]); grupos['roda'] = cilindro(raio, Wp[:, 0].min(), Wp[:, 0].max())
    for x in PECAS:
        if not grupos[x]:
            if x not in ('vidroporta', 'vidro', 'dentro', 'farol', 'lanterna', 'porta2', 'vidroporta2'): sys.exit(f'{n}: peca {x} vazia')
            continue
        def mat_(m): return mat(m, ('cor', cor) if x == 'longe' and LIV is not None and n != 'police' and 'paint3' in m['shader'] else None)
        p_, uv, t, mi = junta(grupos[x], (lambda m: mat(m, m['shader'])) if x == 'roda' else mat_)
        if n == 'police' and x == 'vidro':  # barra do teto: no jogo a tampa e clara e a cor vem da lampada; aqui metade vermelha, metade azul
            tx_ = next((i_ for i_, c_ in enumerate(mats) if c_[0] == 'tex' and c_[1] is propria.get('noose_lights')), -1); q_ = mi == tx_; cx_ = p_[t][:, :, 0].mean(1)
            mi = np.where(q_ & (cx_ < 0), mat(None, ('cor', (190, 24, 24))), np.where(q_, mat(None, ('cor', (28, 60, 200))), mi))
        liv_ = next((i_ for i_, c_ in enumerate(mats) if c_[0] == 'liv'), -1)
        if x in ('corpo', 'porta', 'porta2') and liv_ >= 0 and (mi == liv_).any(): ent[f'{n}@{x}|fica'] = liv_
        k = f'{n}@{x}'; ent.update({k + '|p': p_, k + '|uv': uv, k + '|t': t, k + '|m': mi, k + '|alvo': ALVO[x]})
    p_, uv, t, mi = junta(cilindro(raio, Wp[:, 0].min(), Wp[:, 0].max(), 6), lambda m: mat(m, m['shader'])); k = f'{n}@rodaL'; ent.update({k + '|p': p_, k + '|uv': uv, k + '|t': t, k + '|m': mi, k + '|alvo': 999})  # roda de 6 lados so para o carro de longe
    rodas = [B[x] for x in ('wheel_lf', 'wheel_lr', 'wheel_rf', 'wheel_rr')]
    info[n] = (mats, rodas, raio, B['door_dside_f'], B['seat_dside_f'])
bl = os.path.abspath(os.path.join(os.path.dirname(sys.executable), '..', '..', '..', 'blender.exe'))
with tempfile.TemporaryDirectory() as tmp:
    a_, b_, s_ = (os.path.join(tmp, x) for x in ('in.npz', 'out.npz', 'redutor.py')); np.savez(a_, **ent); open(s_, 'w').write(REDUTOR)
    res = subprocess.run([bl, '-b', '--factory-startup', '-P', s_, '--', a_, b_], capture_output=True, text=True)
    if not os.path.exists(b_): sys.exit('o Blender nao reduziu os carros:\n' + res.stdout[-2000:] + res.stderr[-2000:])
    with np.load(b_) as z: M = {x: z[x] for x in z.files}
out = struct.pack('<I12x', len(CARROS))
def letreiro():
    """LCPD em azul sobre branco, com faixa: desenhado aqui ponto a ponto."""
    L_ = {'L': ('10000',) * 6 + ('11111',), 'C': ('01110', '10001', '10000', '10000', '10000', '10001', '01110'), 'P': ('11110', '10001', '10001', '11110', '10000', '10000', '10000'), 'D': ('11110', '10001', '10001', '10001', '10001', '10001', '11110')}
    a = np.full((64, 64, 4), 255, 'u1'); a[..., :3] = (226, 229, 232); x = 3
    for c in 'LCPD':
        g_ = np.kron(np.array([[int(k) for k in l] for l in L_[c]]), np.ones((6, 2))) > 0; a[4:46, x:x + 10][g_[:, :10]] = (28, 46, 120, 255); x += 15
    a[52:58] = (28, 46, 120, 255); a[60:62] = (150, 30, 34, 255); return a
def malha(P, U, T, mats, lado_tex):
    usados = sorted(set(T[:, 3].tolist())); T = T.copy(); T[:, 3] = np.searchsorted(usados, T[:, 3])
    b = struct.pack('<3I4x', len(P), len(T), len(usados)) + np.column_stack([P, U, luz(P, T[:, :3])]).astype('<f4').tobytes() + T.astype('<u2').tobytes()
    b += b'\0' * (-len(b) % 16)
    for tipo, v in [mats[i] for i in usados]:
        lado = lado_tex if tipo in ('tex', 'liv') else 64 if tipo == 'img' else 16
        if tipo == 'img': a = v.copy()
        elif tipo == 'liv':  # pintura sobre o branco do carro, pela transparencia da textura do jogo
            t_, c_ = v; l_ = X.encolhe(rage.decodifica(*t_[:3], t_[4], 512, t_[3]), lado, lado).astype('f4'); al = l_[..., 3:4] / 255 if l_.shape[2] == 4 else 1
            a = np.zeros((lado, lado, 4), 'u1'); a[..., :3] = np.clip(l_[..., :3] * al + np.array(c_, 'f4') * (1 - al), 0, 255).astype('u1')
        elif tipo != 'tex': a = np.zeros((lado, lado, 4), 'u1'); a[..., :3] = v
        else:
            a = X.encolhe(rage.decodifica(*v[:3], v[4], 256, v[3]), lado, lado)
            if a.shape[2] == 3: a = np.concatenate([a, np.full((lado, lado, 1), 255, 'u1')], 2)
            a = a.copy()
        a[..., 3] = 255; at, _ = X.paleta(a, 16)
        cores, ix = np.unique(at.reshape(-1, 4), axis=0, return_inverse=True); ix = ix.reshape(lado, lado).astype('u1')
        pal = np.zeros((16, 4), 'u1'); pal[:len(cores)] = cores; pal[:, 3] = 46 if tipo == 'vidro' else 128
        b += struct.pack('<4H8x', 0, lado, lado, 0) + pal.tobytes() + (ix[:, ::2] | ix[:, 1::2] << 4).tobytes(); b += b'\0' * (-len(b) % 16)
    return b
cor_de = dict(CARROS)
for n, _ in CARROS:
    mats, rodas, raio, dobra, banco = info[n]
    if n == 'police' and not info_liv.get(n): mats = mats + [('img', letreiro())]  # so se a pintura do jogo nao for achada
    solo = float(min(c[2] for c in rodas) - raio)
    out += struct.pack('<20f', solo, raio, *dobra, *banco, *np.concatenate(rodas))
    for x in PECAS:
        if f'{n}@{x}|p' not in M: out += struct.pack('<16x'); continue
        P, U, T = (M[f'{n}@{x}|' + y] for y in ('p', 'uv', 't'))
        if x == 'longe':
            wp, wuv, wt = (M[f'{n}@rodaL|' + y] if f'{n}@rodaL|p' in M else M[f'{n}@roda|' + y] for y in ('p', 'uv', 't')); Ps, Us, Ts = [P], [U], [T]; nv = len(P)
            for c in rodas:
                q, tt = wp.copy(), wt.copy()
                if c[0] > 0: q[:, 0] *= -1; tt[:, [0, 1]] = tt[:, [1, 0]]
                tt[:, :3] += nv; Ps.append(q + c); Us.append(wuv); Ts.append(tt); nv += len(q)
            P, U, T = np.concatenate(Ps), np.concatenate(Us), np.concatenate(Ts)
        if n == 'police' and x in ('corpo', 'longe') and not info_liv.get(n):  # letreiro proprio nas duas laterais (sem a pintura do jogo)
            perto = (P[:, 2] > solo + .55) & (P[:, 2] < solo + .85) & (np.abs(P[:, 1] + .35) < .75); lx = np.abs(P[perto, 0]).max() + .012; z0, z1, y0, y1 = solo + .50, solo + .84, -1.05, .35
            for s_ in (-1, 1):
                q = np.array([[s_ * lx, y0, z0], [s_ * lx, y1, z0], [s_ * lx, y1, z1], [s_ * lx, y0, z1]]); u_ = np.array([[0, 1], [1, 1], [1, 0], [0, 0]], float)
                if s_ < 0: u_[:, 0] = 1 - u_[:, 0]
                b0 = len(P); P = np.concatenate([P, q]); U = np.concatenate([U, u_ * .98 + .01]); T = np.concatenate([T, np.array([[a_ + b0, b_ + b0, c_ + b0, len(mats) - 1] for a_, b_, c_ in ((0, 1, 2), (0, 2, 3), (2, 1, 0), (3, 2, 0))])])
        if n == 'police' and x in ('corpo', 'porta', 'porta2', 'longe'):  # faixa azul das laterais (no GTA IV vem da segunda cor; aqui pinta os triangulos brancos de lado na altura da faixa)
            ib_ = [i for i, m_ in enumerate(mats) if m_[0] == 'cor' and m_[1] == cor_de['police']]; az_ = ('cor', (36, 82, 170))
            if ib_:
                if az_ not in mats: mats.append(az_)
                ka_ = mats.index(az_); Tr_ = P[T[:, :3]]; nn_ = np.cross(Tr_[:, 1] - Tr_[:, 0], Tr_[:, 2] - Tr_[:, 0]); nn_ /= np.linalg.norm(nn_, axis=1, keepdims=True) + 1e-9; zc_ = Tr_[:, :, 2].mean(1)
                faixa_ = np.isin(T[:, 3], ib_) & (np.abs(nn_[:, 0]) > .75) & (zc_ > solo + .62) & (zc_ < solo + .80); T = T.copy(); T[faixa_, 3] = ka_
        out += malha(P, U, T, mats, 32 if x == 'longe' else 128 if (x == 'corpo' and n in ('admiral', 'taxi')) or (x in ('corpo', 'porta', 'porta2') and n in ('police', 'ambulance', 'firetruk', 'nstockade')) else 64 if x == 'corpo' else 32)
        print(n, x, len(P), 'vertices', len(T), 'triangulos')
open(os.path.join(saida, 'CARROS.DAT'), 'wb').write(out); print(f'CARROS.DAT {len(out) // 1024} KB')
idx = struct.pack('<I12x', len(CARROS)); q = 16  # CARROS.IDX: por carro os 20 numeros, onde comeca, tamanho e quantas texturas (o motor nao precisa mais ler o arquivo todo na partida)
for _ in CARROS:
    o = q; q += 80; nt = 0
    for _k in PECAS:
        nv_, nt_, nx_ = struct.unpack_from('<3I', out, q); q += 16 + nv_ * 24 + nt_ * 8; q += -q % 16; nt += nx_
        for _j in range(nx_): w_, h_ = struct.unpack_from('<2H', out, q + 2); q += 80 + w_ * h_ // 2; q += -q % 16
    if nt > 40: sys.exit(f"carro com {nt} texturas: o motor guarda 40")
    idx += out[o:o + 80] + struct.pack('<4I', o, q - o, nt, 0)
assert q == len(out); open(os.path.join(saida, 'CARROS.IDX'), 'wb').write(idx)

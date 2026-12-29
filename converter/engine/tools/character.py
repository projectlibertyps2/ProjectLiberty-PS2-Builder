"""playerped.rpf ou um pedestre de componentpeds.img, da copia do jogador -> malha leve com skinning + esqueleto.
Uso: character.py <pasta do GTA IV> <saida> [pedestre arquivo.DAT]
PERS.DAT: u32 ossos, verts, tris, texturas; osso {f32 pos[3], quat[4], inv[12]; i32 pai; char nome[24]}; vert {f32 pos[3], uv[2]; u8 osso[4], peso[4]};
tri {u16 v[3], tex}; alinhado a 16, texturas no formato TexD do MUNDO.DAT. Espaco do jogo (Z para cima, metros)."""
import glob, hashlib, os, struct, subprocess, sys, tempfile, numpy as np
AQUI = os.path.dirname(os.path.abspath(__file__)); RX = os.path.join(AQUI, '..', '..', 'tools', 'redux')
sys.path += [os.path.join(RX, 'read'), os.path.join(RX, 'reduce')]
import rage, texture as X
g, saida = sys.argv[1], sys.argv[2]; k = rage.chave(os.path.join(g, 'GTAIV.exe'))
ped, arq = (sys.argv[3], sys.argv[4]) if len(sys.argv) > 4 else (None, 'PERS.DAT')
d = open(os.path.join(g, 'pc', 'models', 'cdimages', 'playerped.rpf'), 'rb').read()
_, tocsize, count, _, enc = struct.unpack_from('<4s4I', d); toc = d[0x800:0x800 + tocsize]
if enc: toc = rage.aes(k, toc)
F = {}
for i in range(1, count):
    a, b, c, e = struct.unpack_from('<4I', toc, i * 16)
    if c & 0x80000000: continue
    res = (e & 0xc0000000) == 0xc0000000; off = c & 0x7fffff00 if res else c; o = count * 16 + a
    F[toc[o:toc.index(b'\0', o)].decode('latin1').lower()] = d[off:off + (b if res else e & 0xbfffffff)]
D = {}; TXD = None
if ped:
    pim = rage.Img(glob.glob(os.path.join(g, os.environ.get('PED_EPISODE', ''), 'pc', '**', os.environ.get('PED_IMG', 'componentpeds.img')), recursive=True)[0], k)
    F['player.wft'] = pim.ler(ped + '.wft'); dd = rage.Rsc(pim.ler(ped + '.wdd')); W = rage.wdd(dd); TXD = rage.texturas(rage.Rsc(pim.ler(ped + '.wtd')))
    VAR = dict(x.split('=') for x in os.environ.get('PED_VAR', '').split(',') if '=' in x)  # PED_VAR="uppr=001,...": outra peca do mesmo personagem
    for parte in ('head', 'hair', 'uppr', 'lowr', 'feet', 'hand') + (('teef',) if os.environ.get('PED_DENTE') else ()):
        if parte in VAR and not any(rage.jenkins(f'{parte}_{VAR[parte]}_{s_}') in W for s_ in 'mru'): del VAR[parte]  # essa peca nao existe: fica a primeira
        for suf in 'mru':
            h = rage.jenkins(f'{parte}_{VAR.get(parte, "000")}_{suf}')
            if h in W: D[parte] = (dd, W[h])
    if not {'head', 'uppr', 'lowr'} <= set(D): sys.exit(f'{ped}: pecas nao reconhecidas {list(D)}')
r = rage.Rsc(F['player.wft']); sk = r.p(r.p(0xB4) + 0x0C); base = r.p(sk); nb = r.u16(sk + 0x14)
pai = [-1] * nb; ind = lambda p: (p - base) // 0xE0
for i in range(nb):
    c = r.p(base + 0xE0 * i + 0x0C)
    while c:
        pai[ind(c)] = i; c = r.p(base + 0xE0 * ind(c) + 8)
nomes, L, Q, G = [], [], [], []
def mat(p, q):
    x, y, z, w = q; M = np.eye(4)
    M[:3, :3] = [[1-2*(y*y+z*z), 2*(x*y-z*w), 2*(x*z+y*w)], [2*(x*y+z*w), 1-2*(x*x+z*z), 2*(y*z-x*w)], [2*(x*z-y*w), 2*(y*z+x*w), 1-2*(x*x+y*y)]]; M[:3, 3] = p; return M
for i in range(nb):
    o = base + 0xE0 * i; nomes.append(r.txt(r.p(o))); f = struct.unpack_from('<12f', r.s, o + 0x20); L.append(f[:3]); Q.append(f[8:12])
    assert pai[i] < i
    G.append((G[pai[i]] if pai[i] >= 0 else np.eye(4)) @ mat(L[-1], Q[-1]))
pecas = [('head_000_r', 1500, 128), ('hair_000_u', 460, 64), ('uppr_000_u', 1700, 128), ('lowr_000_u', 700, 128), ('hand_000_r', 800, 64), ('feet_000_u', 450, 64)]
# roupa escolhida (lojas): ROUPA="uppr=005b,lowr=002a,feet=001a" troca a peca e a cor; sem ela, a roupa de sempre
ROUPA = {a: b for a, b in (x.split('=') for x in os.environ.get('ROUPA', '').split(',') if '=' in x)}
if not ped: pecas = [(f"{n[:4]}_{ROUPA[n[:4]][:3]}_{n[-1]}" if n[:4] in ROUPA else n, a, l) for n, a, l in pecas]
if ped:
    alvos = {'head': (380, 64), 'hair': (110, 64), 'uppr': (480, 64), 'lowr': (320, 64), 'feet': (120, 32), 'hand': (140, 32), 'teef': (40, 32)}
    if 'PED_LIGHT' in os.environ: alvos = {x: (int(a_ * float(os.environ['PED_LIGHT'])), l_) for x, (a_, l_) in alvos.items()}  # r87: the same person with fewer triangles, seen from far
    if 'PED_ALVO' in os.environ: alvos = {x: (int(a_ * float(os.environ['PED_ALVO'])), l_ if x in ('feet', 'hand', 'teef') else 128 if x != 'hair' else 64) for x, (a_, l_) in alvos.items()}  # artistas do palco, vistos de perto pela camera
    pecas = [(x, *alvos[x]) for x in D if any(t.startswith(f'{x}_diff_{VAR.get(x, "000")}_a') for t in TXD)]
# chapeu (lojas): ROUPA="...,chap=000a" poe o p_head_000 do pedprops.img (player_p), preso ao osso da cabeca
CHAP = None
if not ped and 'chap' in ROUPA:
    pp_ = rage.Img(glob.glob(os.path.join(g, 'pc', '**', 'pedprops.img'), recursive=True)[0], k); dd_ = rage.Rsc(pp_.ler('player_p.wdd')); W_ = rage.wdd(dd_)
    CHAP = (dd_, W_[rage.jenkins('p_head_' + ROUPA['chap'][:3])]); TCH = rage.texturas(rage.Rsc(pp_.ler('player_p.wtd')))['p_head_diff_' + ROUPA['chap'][:3] + '_' + (ROUPA['chap'][3:] or 'a')]
    pecas.append(('chap', 300, 64)); CAB = next(i for i, x in enumerate(nomes) if x.lower() in ('skel_head', 'head', 'char_head'))
if not ped and 'olho' in ROUPA:  # oculos: p_eyes_00n, mesma ideia do chapeu
    pq_ = rage.Img(glob.glob(os.path.join(g, 'pc', '**', 'pedprops.img'), recursive=True)[0], k); dq_ = rage.Rsc(pq_.ler('player_p.wdd'))
    OLHO = (dq_, rage.wdd(dq_)[rage.jenkins('p_eyes_' + ROUPA['olho'][:3])]); TOL = rage.texturas(rage.Rsc(pq_.ler('player_p.wtd')))['p_eyes_diff_' + ROUPA['olho'][:3] + '_' + (ROUPA['olho'][3:] or 'a')]
    pecas.append(('olho', 160, 32)); CAB = next(i for i, x in enumerate(nomes) if x.lower() in ('skel_head', 'head', 'char_head'))
if ped and os.environ.get('PED_OLHO'):  # oculos do proprio pedestre (cs_kat_p)
    pq_ = rage.Img(glob.glob(os.path.join(g, 'pc', '**', 'pedprops.img'), recursive=True)[0], k); prop = 'cs_liljacob' if ped.startswith('cs_liljacob') else ped; dq_ = rage.Rsc(pq_.ler(prop + '_p.wdd')); OLHO = (dq_, rage.wdd(dq_)[rage.jenkins('p_eyes_000')]); TOL = rage.texturas(rage.Rsc(pq_.ler(prop + '_p.wtd')))['p_eyes_diff_000_a']
    pecas.append(('olho', 160, 32)); CAB = next(i for i, x in enumerate(nomes) if x.lower() in ('skel_head', 'head', 'char_head'))
if ped and os.environ.get('PED_PROP'):  # r87: acessorios que a propria cena pede (secao [PROPS] do .cut): "head=000,eyes=000"
    pq_ = rage.Img(glob.glob(os.path.join(g, 'pc', '**', 'pedprops.img'), recursive=True)[0], k); CAB = next(i for i, x in enumerate(nomes) if x.lower() in ('skel_head', 'head', 'char_head'))
    for lugar_, num_ in (x.split('=') for x in os.environ['PED_PROP'].split(',')):
        nome_ = f'p_{lugar_}_{num_}'
        for b_ in (ped, ped.rsplit('_', 1)[0]):  # cs_mallorie_d usa os de cs_mallorie
            if b_ + '_p.wdd' in pq_.itens: break
        else: print('sem acessorios proprios:', ped); continue
        dq_ = rage.Rsc(pq_.ler(b_ + '_p.wdd')); W_ = rage.wdd(dq_); T_ = rage.texturas(rage.Rsc(pq_.ler(b_ + '_p.wtd'))); t_ = next((x for x in sorted(T_) if x.startswith(f'p_{lugar_}_diff_{num_}')), None)
        if rage.jenkins(nome_) not in W_ or not t_: print('acessorio nao existe:', b_, nome_); continue
        if lugar_ == 'head': CHAP, TCH = (dq_, W_[rage.jenkins(nome_)]), T_[t_]; pecas.append(('chap', 200, 32))
        else: OLHO, TOL = (dq_, W_[rage.jenkins(nome_)]), T_[t_]; pecas.append(('olho', 220, 64))
        print('acessorio:', b_, nome_, t_)
def malha(n):
    if n in ('chap', 'olho'):  # peca rigida: posicoes no espaco do osso da cabeca
        r, ini = CHAP if n == 'chap' else OLHO; out = []
        for mo in r.lista(r.p(ini + 0x40)):
            for ge in r.lista(mo + 4):
                vb, ib = r.p(ge + 0xc), r.p(ge + 0x1c); nv, st, dc = r.u16(vb + 4), r.u32(vb + 0xc), r.p(vb + 0x10)
                de = rage._decl(r.u32(dc), struct.unpack_from('<Q', r.s, dc + 8)[0]); b, vo = r.dado(vb + 8); v = np.frombuffer(b, 'u1', nv * st, vo).reshape(nv, st)
                b, io = r.dado(ib + 8); t = np.frombuffer(b, '<u2', r.u32(ib + 4) // 3 * 3, io).reshape(-1, 3).astype(int)
                pos = rage._campo(v, *de[0])[:, :3].astype('f8'); pos = pos @ G[CAB][:3, :3].T + G[CAB][:3, 3]
                w = np.zeros((nv, 4)); w[:, 0] = 1; out.append((pos, rage._campo(v, *de[6])[:, :2], w, np.full((nv, 4), CAB), t))
        off = np.cumsum([0] + [len(x[0]) for x in out[:-1]])
        return [np.concatenate([x[j] for x in out]) for j in range(4)] + [np.concatenate([x[4] + q for x, q in zip(out, off)])]
    r, ini = D[n] if ped else (rage.Rsc(F[n + '.wdr']), 0); out = []; vistos = set()
    for mo in r.lista(r.p(ini + 0x40)):
        for ge in r.lista(mo + 4):
            vb, ib = r.p(ge + 0xc), r.p(ge + 0x1c); nv, st, dc = r.u16(vb + 4), r.u32(vb + 0xc), r.p(vb + 0x10)
            de = rage._decl(r.u32(dc), struct.unpack_from('<Q', r.s, dc + 8)[0]); b, vo = r.dado(vb + 8); v = np.frombuffer(b, 'u1', nv * st, vo).reshape(nv, st)
            b, io = r.dado(ib + 8); t = np.frombuffer(b, '<u2', r.u32(ib + 4) // 3 * 3, io).reshape(-1, 3).astype(int)
            pos = rage._campo(v, *de[0])[:, :3]; h = hashlib.sha1(pos.tobytes() + t.tobytes()).digest()
            if h in vistos: continue  # o cabelo vem repetido, uma vez por passada do shader
            vistos.add(h)
            pal = np.frombuffer(r.s, '<u2', r.u16(ge + 0x3e), r.p(ge + 0x38))
            w = rage._campo(v, *de[1])[:, [2, 1, 0, 3]].astype('f8') / 255; bi = rage._campo(v, *de[2])[:, [2, 1, 0, 3]]
            out.append((pos, rage._campo(v, *de[6])[:, :2], w, pal[np.minimum(bi, len(pal) - 1)], t))
    off = np.cumsum([0] + [len(x[0]) for x in out[:-1]])
    return [np.concatenate([x[j] for x in out]) for j in range(4)] + [np.concatenate([x[4] + q for x, q in zip(out, off)])]
REDUTOR = r"""
import bpy, bmesh, sys, numpy as np
Z = np.load(sys.argv[-2]); out = {}
bpy.ops.wm.read_factory_settings(use_empty=True)
for n in sorted({k.split('|')[0] for k in Z.files}):
    p, uv, w, b, t = (Z[n + '|' + x] for x in ('p', 'uv', 'w', 'b', 't')); alvo = int(Z[n + '|alvo'])
    me = bpy.data.meshes.new(n); ob = bpy.data.objects.new(n, me); bpy.context.scene.collection.objects.link(ob)
    for o in range(int(b.max()) + 1): ob.vertex_groups.new(name=str(o))
    bm = bmesh.new(); dl = bm.verts.layers.deform.verify(); ul = bm.loops.layers.uv.new('uv'); solda = {}; vs = []
    for i, q in enumerate(p):
        k = tuple(np.round(q, 5)) + ((int(b[i][w[i].argmax()]),) if n + '|boca' in Z.files else ())  # o labio de cima e o de baixo se tocam: nao podem colar
        if k not in solda:
            v = bm.verts.new(q.tolist())
            for o, x in zip(b[i], w[i]):
                if x > 0: v[dl][int(o)] = v[dl].get(int(o), 0) + float(x)
            solda[k] = v
        vs.append(solda[k])
    for tri in t:
        vv = [vs[i] for i in tri]
        if len(set(vv)) < 3: continue
        try: f = bm.faces.new(vv)
        except ValueError: continue
        f.smooth = True
        for l, i in zip(f.loops, tri): l[ul].uv = uv[i].tolist()
    bm.to_mesh(me); bm.free()
    bpy.context.view_layer.objects.active = ob
    if len(me.polygons) > alvo:
        m = ob.modifiers.new('d', 'DECIMATE'); m.ratio = alvo / len(me.polygons); m.use_collapse_triangulate = True; m.delimit = {'UV'}
        if n + '|boca' in Z.files:  # labios: a reducao acontece no resto da cabeca
            esf = Z[n + '|boca'].reshape(-1, 4); vg = ob.vertex_groups.new(name='reduz')
            for v in me.vertices: vg.add([v.index], float(np.clip(min((np.linalg.norm(np.array(v.co) - e[:3]) - e[3]) / (.015 if i_ == 0 else .008) for i_, e in enumerate(esf)), 0, 1)), 'REPLACE')  # boca e, nos outros personagens, os dois olhos
            m.vertex_group = 'reduz'; m.vertex_group_factor = 4 if n != 'head' else 1.5 if len(esf) == 1 else 4
        bpy.ops.object.modifier_apply(modifier='d')
    me = ob.data; me.calc_loop_triangles(); U = me.uv_layers[0].data; idx = {}; P, T2, W, B, UV = [], [], [], [], []
    for lt in me.loop_triangles:
        tri = []
        for li in lt.loops:
            vi = me.loops[li].vertex_index; u = U[li].uv; k = (vi, round(u[0], 4), round(u[1], 4))
            if k not in idx:
                idx[k] = len(P); ve = me.vertices[vi]
                g = sorted(((e.weight, e.group) for e in ve.groups if e.weight > 1e-4 and ob.vertex_groups[e.group].name != 'reduz'), reverse=True)[:4]; g += [(0, 0)] * (4 - len(g))
                P.append(list(ve.co)); UV.append([u[0], u[1]]); W.append([x for x, _ in g]); B.append([int(ob.vertex_groups[y].name) for _, y in g])
            tri.append(idx[k])
        T2.append(tri)
    for x, a in zip(('p', 'uv', 'w', 'b', 't'), (P, UV, W, B, T2)): out[n + '|' + x] = np.array(a)
    bpy.data.objects.remove(ob)
np.savez(sys.argv[-1], **out)
"""
ent = {}
for n, alvo, _ in pecas:
    p, uv, w, b, t = malha(n); ent.update({n + '|p': p, n + '|uv': uv, n + '|w': w, n + '|b': b, n + '|t': t, n + '|alvo': alvo})
BOCA = {}  # Niko: os 8 lugares de textura estao ocupados, entao os dentes (teef_000) entram na malha e na textura da cabeca
if not ped:
    p, uv, w, b, t = malha('head_000_r'); lab = np.isin(b[np.arange(len(b)), w.argmax(1)], [i for i, x in enumerate(nomes) if 'LipJnt' in x]); c_ = (p[lab].min(0) + p[lab].max(0)) / 2; ent['head_000_r|boca'] = np.r_[c_, .03]
    p, uv, w, b, t = malha('teef_000_u'); ent.update({'teef_000_u|p': p, 'teef_000_u|uv': uv, 'teef_000_u|w': w, 'teef_000_u|b': b, 'teef_000_u|t': t, 'teef_000_u|alvo': 260}); ent['head_000_r|alvo'] = 1700
    t_ = list(rage.texturas(rage.Rsc(F['teef_diff_000_a_uni.wtd'])).values())[0]; im = rage.decodifica(*t_[:3], t_[4], 256, t_[3])[..., :3].astype(float); BOCA['im'] = im; o_ = im[(uv[:, 1] * im.shape[0]).astype(int).clip(0, im.shape[0] - 1), (uv[:, 0] * im.shape[1]).astype(int).clip(0, im.shape[1] - 1)]; lu = o_.mean(1)
    BOCA['cor'] = [o_[(lu >= np.percentile(lu, a)) & (lu <= np.percentile(lu, z))].mean(0) for a, z in ((25, 50), (85, 99))]
if ped and 'teef' in D and 'head' in [x for x, *_ in pecas]:  # personagem de cena ou amigo: labios inteiros e dentes, como o Niko
    p, uv, w, b, t = malha('head'); lab = np.isin(b[np.arange(len(b)), w.argmax(1)], [i for i, x in enumerate(nomes) if 'lip' in x.lower() or 'mouth' in x.lower()])
    if lab.any(): ent['head|boca'] = np.r_[(p[lab].min(0) + p[lab].max(0)) / 2, .028]; ent['head|alvo'] = 1100; ent['teef|alvo'] = 110
    if lab.any():  # r80: a boca inteira levava os triangulos das palpebras e o olho quase fechava: as duas orbitas ficam como no jogo
        RAIO_O = float(os.environ.get('PED_RAIOLHO', .016))
        uvo_ = []
        for l_ in 'lr':
            i_ = [i for i, x in enumerate(nomes) if x.lower() == l_ + '_eyejnt']; s_ = np.isin(b[np.arange(len(b)), w.argmax(1)], i_)
            if not s_.any(): continue
            uvo_.append(uv[s_])
            e_ = (p[s_].min(0) + p[s_].max(0)) / 2; fr_ = np.sign(e_[1] - p[:, 1].mean()); t = t[~(s_[t] & ((p[t][:, :, 1] - e_[1]) * fr_ < .001)).all(1)]; ent['head|t'] = t  # sem a metade de tras do globo, que ninguem ve
            for ro_ in (RAIO_O, RAIO_O + .003):  # olho um pouco maior: a esfera cresce ate pegar as palpebras
                d_ = np.linalg.norm(p - e_, axis=1) < ro_; q_ = int((d_[t].all(1)).sum())
                if q_ >= 60: break
            ent['head|boca'] = np.concatenate([ent['head|boca'].reshape(-1, 4), [[*e_, ro_]]]); ent['head|alvo'] += q_; print('olho', l_, e_.round(3), q_, 'triangulos')
OLHOUV = (np.concatenate(uvo_).min(0), np.concatenate(uvo_).max(0)) if 'uvo_' in globals() and uvo_ else None
bl = os.path.abspath(os.path.join(os.path.dirname(sys.executable), '..', '..', '..', 'blender.exe'))
with tempfile.TemporaryDirectory() as tmp:
    a_, b_, s_ = (os.path.join(tmp, x) for x in ('in.npz', 'out.npz', 'redutor.py')); np.savez(a_, **ent); open(s_, 'w').write(REDUTOR)
    res = subprocess.run([bl, '-b', '--factory-startup', '-P', s_, '--', a_, b_], capture_output=True, text=True)
    if not os.path.exists(b_): sys.exit('o Blender nao reduziu o modelo:\n' + res.stdout[-2000:] + res.stderr[-2000:])
    with np.load(b_) as z: M = {x: z[x] for x in z.files}
V, T, TX = [], [], []; nv = 0
for ti, (n, _, lado) in enumerate(pecas):
    if n == 'chap': t_ = TCH
    elif n == 'olho': t_ = TOL
    elif ped: t_ = TXD[sorted(x for x in TXD if x.startswith(f'{n}_diff_{VAR.get(n, "000")}_a'))[0]]
    else:
        p_ = n.split('_')[0]; nome = sorted(x for x in F if x.startswith(f"{p_}_diff_{ROUPA[p_][:3]}_{ROUPA[p_][3:] or 'a'}" if p_ in ROUPA else p_ + '_diff_000_a') and x.endswith('.wtd'))[0]; t_ = list(rage.texturas(rage.Rsc(F[nome])).values())[0]
    im = X.encolhe(rage.decodifica(*t_[:3], t_[4], 256, t_[3]), lado, lado)
    if im.shape[2] == 3: im = np.concatenate([im, np.full((lado, lado, 1), 255, 'u1')], 2)
    # r87: vale a opacidade da textura do jogo: as lentes de Mallorie, Mickey, Jacob, Dmitri e do agente tem so 16 a 30% (da para ver os olhos): vazadas; de 45% para cima (Michelle, capacetes) sao escuras de verdade
    im = im.copy(); im[..., 3] = np.where(im[..., 3] < (110 if n == 'olho' else 90), 0, 255) if n.startswith('hair') or n == 'olho' else 255
    dente = not ped and n.startswith('head')
    ol_ = None
    if n == 'head' and ped and OLHOUV is not None:  # r80: contraste no globo ocular e quatro cores so dele, para a pupila aparecer na tela do PS2
        a0, a1 = np.floor(OLHOUV[0] * lado).astype(int).clip(0, lado), np.ceil(OLHOUV[1] * lado).astype(int).clip(0, lado); ol_ = np.zeros((lado, lado), bool); ol_[a0[1]:a1[1], a0[0]:a1[0]] = True
        if not 40 <= ol_.sum() <= lado * lado // 5: ol_ = None  # area estranha: fica como estava
    if ol_ is not None:
        c_ = im[ol_][:, :3].astype(float); lu = c_.mean(1); lo, hi = np.percentile(lu, 2), np.percentile(lu, 85); v_ = ((lu - lo) / max(hi - lo, 1)).clip(0, 1); c_ = lu[:, None] + (c_ - lu[:, None]) * .7; c_ = c_ * ((12 + 168 * v_ ** 1.35) / np.maximum(lu, 1))[:, None]; im[ol_, :3] = c_.clip(0, 235)
        at = im.copy(); at[ol_] = X.paleta(im[ol_].reshape(1, -1, 4), 4)[0].reshape(-1, 4); at[~ol_] = X.paleta(im[~ol_].reshape(1, -1, 4), 12)[0].reshape(-1, 4)
    else: at, _ = X.paleta(im, 14 if dente else 16)
    if dente:  # canto livre do rosto: escala gengiva -> dente
        at = np.array(at)
        for q_ in range(2): at[114 + 6 * q_:120 + 6 * q_, 87:103] = [*np.round(BOCA['cor'][q_]).astype(int), 255]
    cores, ix = np.unique(at.reshape(-1, 4), axis=0, return_inverse=True)
    if len(cores) > 16: sys.exit(f'{n}: paleta com {len(cores)} cores')
    ix = ix.reshape(lado, lado).astype('u1'); pal = np.zeros((16, 4), 'u1'); pal[:len(cores)] = cores; pal[:, 3] = np.where(pal[:, 3] < 128, 0, 128)
    TX.append(struct.pack('<4H8x', 0, lado, lado, 0) + pal.tobytes() + (ix[:, ::2] | ix[:, 1::2] << 4).tobytes())
    p, uv, w, b, t = (M[n + '|' + x] for x in ('p', 'uv', 'w', 'b', 't'))
    if dente:
        q = [M['teef_000_u|' + x] for x in ('p', 'uv', 'w', 'b', 't')]; hh, ww = BOCA['im'].shape[:2]; c_ = BOCA['im'][(q[1][:, 1] * hh).astype(int).clip(0, hh - 1), (q[1][:, 0] * ww).astype(int).clip(0, ww - 1)].mean(1)
        e_ = np.interp(c_, [x.mean() for x in BOCA['cor']], [0, 1]); uv2 = np.column_stack([np.full(len(c_), 95 / 128), (117 + 6 * e_) / 128]); t = np.concatenate([t, q[4] + len(p)]); p, uv, w, b = (np.concatenate(z_) for z_ in ((p, q[0]), (uv, uv2), (w, q[2]), (b, q[3]))); print('dentes', len(q[4]), 'triangulos, cores', [x.round().tolist() for x in BOCA['cor']])
    b = b.astype(int); uv = np.clip(uv, .002, .998)
    s = np.maximum(w.sum(1, keepdims=True), 1e-6); w8 = np.round(w / s * 255).astype(int); w8[np.arange(len(w8)), w8.argmax(1)] += 255 - w8.sum(1)
    V.append(b''.join(struct.pack('<5f8B', *p[i], *uv[i], *b[i], *w8[i]) for i in range(len(p)))); T.append(np.column_stack([t + nv, np.full(len(t), ti)]).astype('<u2')); nv += len(p)
    print(n, len(p), 'vertices', len(t), 'triangulos')
T = np.concatenate(T)
out = struct.pack('<4I', nb, nv, len(T), len(TX))
for i in range(nb): out += struct.pack('<19fi24s', *L[i], *Q[i], *np.linalg.inv(G[i])[:3].ravel(), pai[i], nomes[i].encode()[:23])
out += b''.join(V) + T.tobytes(); out += b'\0' * (-len(out) % 16)
for x in TX: out += x + b'\0' * (-len(x) % 16)
open(os.path.join(saida, arq), 'wb').write(out)
P = np.array([m[:3, 3] for m in G]); print(f'{arq} {len(out)//1024} KB, {nb} ossos, {nv} vertices, {len(T)} triangulos; ossos bbox', P.min(0).round(2), P.max(0).round(2))
for i, n in enumerate(nomes): print(i, pai[i], n, end=' | ')

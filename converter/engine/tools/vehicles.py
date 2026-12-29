"""Motos, barco e helicoptero da copia do jogador -> VEIC.DAT. Uso: vehicles.py <pasta do GTA IV> <saida>
VEIC.DAT: u32 veiculos; por veiculo f32[4] {chao, banco xyz} e uma malha no formato do CARROS.DAT; nos 4 bytes livres do cabecalho da malha,
u16 primeiro vertice e u16 primeiro triangulo das rodas (0 = sem rodas): metade do resto e a da frente, metade a de tras."""
import os, sys
aqui = os.path.dirname(os.path.abspath(__file__)); base = open(os.path.join(aqui, 'cars.py'), encoding='utf-8').read()
exec(base[:base.index('\nent, info') + 1])
RODAS = {'pcj': (((0, .76, -.22), (0, -.75, -.22)), .31), 'sanchez': (((0, .85, -.17), (0, -.68, -.18)), .35)}
def pas(centro, raio, eixo, n):
    out = []; a, b = [i for i in range(3) if i != eixo]
    for k in range(n):
        g_ = k * 2 * np.pi / n; u = np.zeros(3); v = np.zeros(3); u[a], u[b] = np.cos(g_), np.sin(g_); v[a], v[b] = -np.sin(g_), np.cos(g_); w = raio * .035
        q = np.array([u * .15 - v * w, u * raio - v * w, u * raio + v * w, u * .15 + v * w]) + centro
        out.append(dict(pos=q, uv=np.zeros((4, 2)), tri=np.array([[0, 1, 2], [0, 2, 3], [0, 2, 1], [0, 3, 2]]), cor=(34, 34, 36)))
    return out
# rodas proprias das motos, separadas do corpo para girar no jogo: pneu redondo com gomos, aro, disco de freio e raios conforme o tipo
#            meia largura, aro (fracao do raio), estilo, raios, cor do aro, cor dos raios
ESTILO = {'pcj': (.068, .70, 'liga', 5, (188, 146, 52), (188, 146, 52)), 'pcj:preta': (.068, .70, 'liga', 3, (176, 34, 30), (44, 44, 48)), 'pcj:prata': (.068, .70, 'liga', 6, (52, 54, 60), (74, 76, 84)),
          'sanchez': (.052, .74, 'arame', 16, (58, 92, 168), (176, 178, 184)), 'hellfury': (.075, .66, 'arame', 20, (206, 208, 214), (198, 200, 206)), 'faggio': (.050, .56, 'disco', 5, (196, 198, 202), (150, 152, 158)),
          'nrg900': (.070, .70, 'liga', 3, (210, 170, 40), (50, 50, 54)), 'zombieb': (.078, .68, 'arame', 20, (206, 208, 214), (198, 200, 206)), 'hexer': (.078, .68, 'liga', 5, (200, 202, 208), (150, 152, 158)), 'bobber': (.078, .64, 'arame', 18, (60, 60, 64), (170, 172, 178))}
def rodaMoto(n, raio, c, traseira):
    w, fr, est, nr, corA, corR = ESTILO[n]; ri = raio * fr; N = 16; a = np.arange(N) * 2 * np.pi / N; out = []; w = w * (1.18 if traseira else 1)
    anel = lambda x, r: np.column_stack([np.full(N, x), np.cos(a) * r, np.sin(a) * r])
    def faixa(A, B, cor, sel, dupla=False):
        t = np.array([[k, (k + 1) % N, N + k, (k + 1) % N, N + (k + 1) % N, N + k] for k in range(N) if sel(k)]).reshape(-1, 3)
        if dupla: t = np.concatenate([t, t[:, [1, 0, 2]]])
        out.append(dict(pos=np.concatenate([A, B]), uv=np.zeros((2 * N, 2)), tri=t, cor=cor))
    def placa(p, q, l, x0, x1, cor):  # raio: lamina vista dos dois lados, de p a q (no plano da roda)
        p, q = np.array(p, float), np.array(q, float); u = (q - p) / np.linalg.norm(q - p); v = np.array([-u[1], u[0]]) * l
        P_ = np.array([[x0, *(p - v)], [x0, *(p + v)], [x1, *(q + v * .7)], [x1, *(q - v * .7)]]); out.append(dict(pos=P_, uv=np.zeros((4, 2)), tri=np.array([[0, 1, 2], [0, 2, 3], [2, 1, 0], [3, 2, 0]]), cor=cor))
    A_ = [(-w * .62, ri), (-w, raio * .87), (-w * .5, raio * .985), (w * .5, raio * .985), (w, raio * .87), (w * .62, ri)]; todos = lambda k: True
    for j in range(5):
        if j in (1, 2, 3):  # banda de rodagem com gomos claros e escuros: da para ver girar
            faixa(anel(*A_[j]), anel(*A_[j + 1]), (22, 22, 24), lambda k: k % 2 == 0); faixa(anel(*A_[j]), anel(*A_[j + 1]), (40, 40, 43), lambda k: k % 2 == 1)
        else: faixa(anel(*A_[j]), anel(*A_[j + 1]), (28, 28, 30), todos)
    for s in (-1, 1): faixa(anel(s * w * .62, ri), anel(s * w * .45, ri * .88), corA, todos, True)
    cu = raio * .13  # cubo
    for s in (-1, 1): faixa(anel(s * w * .75, cu), anel(s * w * .75, .001), (92, 94, 100), todos, True)
    pt = lambda g, r: (np.cos(g) * r, np.sin(g) * r)
    if est == 'liga':
        for k in range(nr):
            g = k * 2 * np.pi / nr
            if nr == 6: placa(pt(g, cu * .8), pt(g, ri * .9), raio * .05, 0, 0, corR)
            else: placa(pt(g, cu * .8), pt(g, ri * .5), raio * .085, 0, 0, corR); placa(pt(g, ri * .45), pt(g + .26, ri * .9), raio * .05, 0, 0, corR); placa(pt(g, ri * .45), pt(g - .26, ri * .9), raio * .05, 0, 0, corR)
    elif est == 'arame':
        for k in range(nr): g = k * 2 * np.pi / nr; placa(pt(g + (.5 if k % 2 else -.5), cu * .9), pt(g, ri * .9), .0055, (-1 if k % 4 < 2 else 1) * w * .6, 0, corR)
    else:
        for s in (-1, 1): faixa(anel(s * w * .4, ri * .9), anel(s * w * .66, cu), corR, lambda k: k % 4 != 3, True); faixa(anel(s * w * .4, ri * .9), anel(s * w * .66, cu), (46, 46, 50), lambda k: k % 4 == 3, True)
    if est != 'disco': faixa(anel(w * .82, raio * .42), anel(w * .82, raio * .27), (124, 126, 132), todos, True)  # disco de freio
    for m in out: m['pos'] = m['pos'] + np.array(c); m['roda'] = 1
    return out
def extras(n):
    out = []
    if n in RODAS:
        centros, raio = RODAS[n]
        for i, c in enumerate(centros): out += rodaMoto(n, raio, c, i)
    if n in ('maverick', 'tourmav'): out += pas((0, .01, 2.73), 5.1, 2, 4) + pas((-.33, -7.45, 1.44), .85, 0, 2)
    if n == 'annihilator': out += pas((0, 0, 2.95), 6.3, 2, 4) + pas((.34, -9.97, 2.9), 1.25, 0, 4)
    return out
VEIC = [('pcj', (150, 24, 20), 2400, 'seat_f'), ('sanchez', (200, 140, 20), 2200, 'seat_f'), ('pcj:preta', (24, 24, 26), 2400, 'seat_f'), ('pcj:prata', (168, 170, 176), 2400, 'seat_f'),
        ('hellfury', (22, 22, 24), 2400, 'seat_f'), ('faggio', (168, 170, 176), 1800, 'seat_f'), ('nrg900', (30, 70, 160), 1700, 'seat_f'), ('zombieb', (120, 24, 24), 1700, 'seat_f'), ('hexer', (60, 62, 68), 1700, 'seat_f'), ('bobber', (40, 60, 44), 1700, 'seat_f'),  # motos de motoclube (chopper preto) e scooter; as motos: vermelho, preto e prata
        ('dinghy', (215, 215, 210), 1500, 'seat_dside_f'), ('maverick', (30, 46, 92), 2000, 'seat_dside_f'), ('tourmav', (222, 222, 218), 2000, 'seat_dside_f'),
        ('annihilator', (46, 50, 56), 2400, 'seat_dside_f')]  # tourmav: o helicoptero dos passeios, com a pintura propria; annihilator: o da NOOSE
ent, info, LIVREIA, LUZES = {}, {}, [None], {}
for n, cor, alvo, banco in VEIC:
    nm = n.split(':')[0]; r = rage.Rsc(im.ler(nm + '.wft')); o = r.p(0xB4); L = rage.drawable(r, o)['lods']; B = ossos(r, o)
    propria = rage.texturas(rage.Rsc(im.ler(nm + '.wtd'))); mats = []
    if nm in RODAS and n != nm: RODAS[n] = RODAS[nm]
    if n not in RODAS and nm not in ('dinghy', 'maverick', 'tourmav', 'annihilator'):  # rodas pelos ossos do modelo (moto nova)
        W_ = roda(r, o); ra_ = max(np.abs(m['pos'][:, 2]).max() for m in W_) if W_ else .32
        fu_, wf_, sw_, wr_ = (np.array(B.get(k, (0, 0, 0)), float) for k in ('forks_u', 'wheel_lf', 'swingarm', 'wheel_lr')); c_, s_ = np.cos(np.radians(25)), np.sin(np.radians(25))  # ossos relativos ao pai; o garfo vem inclinado 25 graus (confere com as rodas medidas da PCJ)
        f_ = (fu_[1] + wf_[1] * c_ - wf_[2] * s_, fu_[2] + wf_[2] * c_ + wf_[1] * s_); t_ = (sw_[1] + wr_[1], sw_[2] + wr_[2])
        RODAS[n] = (((0, float(f_[0]), float(f_[1])), (0, float(t_[0]), float(t_[1]))), float(ra_)); print(n, 'rodas', RODAS[n])
    def mat(m):
        sh = m['shader']
        if 'paint3' in sh and nm == 'tourmav': c = ('tex', propria['tourmav_liv']); LIVREIA[0] = c[1]
        elif 'paint' in sh: c = ('cor', cor)
        elif 'glass' in sh: c = ('cor', (52, 64, 74))
        elif 'interior' in sh: c = ('cor', (58, 52, 46))
        elif m['tex'] in propria: c = ('tex', propria[m['tex']])
        elif m['tex'] in COMUM: c = ('tex', COMUM[m['tex']])
        else: c = ('cor', (60, 60, 62))
        for i, x in enumerate(mats):
            if x[0] == c[0] and (x[1] is c[1] if x[0] == 'tex' else x[1] == c[1]): return i
        mats.append(c); return len(mats) - 1
    ms = [m for m in L[0] if 'badge' not in m['shader'] and 'tire' not in m['shader'] and ('mesh' not in m['shader'] or n not in RODAS)]
    if nm == 'tourmav':
        for m in ms:
            if 'paint3' in m['shader'] and m['uv2'] is not None: m['uv'] = m['uv2']  # a pintura usa o segundo mapa
    luzes = [m for m in ((L[1] if len(L) > 1 else None) or L[0]) if 'emissive' in m['shader']] if n in RODAS else []  # r87: farol, lanterna, piscas e painel vem do modelo original, sem reducao (a reducao comum apagava a lanterna)
    if luzes: [mat(m) for m in ms]; ms = [m for m in ms if 'emissive' not in m['shader']]
    p_, uv, t, mi = junta(ms, mat); print(n, 'materiais', [m['tex'] for m in ms][:6], 'luzes', sum(len(m['tri']) for m in luzes)); LUZES[n] = luzes, propria
    ent.update({f'{n}|p': p_, f'{n}|uv': uv, f'{n}|t': t, f'{n}|m': mi, f'{n}|alvo': alvo})
    info[n] = (mats, min(c[2] for c in RODAS[n][0]) - RODAS[n][1] if n in RODAS else float(p_[:, 2].min()), B[banco])
bl = os.path.abspath(os.path.join(os.path.dirname(sys.executable), '..', '..', '..', 'blender.exe'))
with tempfile.TemporaryDirectory() as tmp:
    a_, b_, s_ = (os.path.join(tmp, x) for x in ('in.npz', 'out.npz', 'redutor.py')); np.savez(a_, **ent); open(s_, 'w').write(REDUTOR)
    res = subprocess.run([bl, '-b', '--factory-startup', '-P', s_, '--', a_, b_], capture_output=True, text=True)
    if not os.path.exists(b_): sys.exit('o Blender nao reduziu os veiculos:\n' + res.stdout[-2000:] + res.stderr[-2000:])
    with np.load(b_) as z: M = {x: z[x] for x in z.files}
out = struct.pack('<I12x', len(VEIC))
for n, *_ in VEIC:
    mats, solo, banco = info[n]; P, U, T = (M[f'{n}|' + y] for y in ('p', 'uv', 't'))
    U = U[:, :2]; nvB, ntB, iL, marca = 0, 0, -1, np.zeros(len(P))
    for m in LUZES[n][0]:  # cada lampada com o numero dela (cor alfa do original: 1 e 2 farol, 3 e 4 lanterna, 5 a 8 piscas, 0 e 14 painel) no lugar da luz assada: 10 + numero
        if iL < 0: iL = len(mats); mats += [('tex', LUZES[n][1][m['tex']]), ('acesa', LUZES[n][1][m['tex']])]
        a_ = np.asarray(m['cor'])[:, 3].astype(int)
        for k_ in np.unique(a_[m['tri'][:, 0]]):
            s_ = m['tri'][a_[m['tri'][:, 0]] == k_].astype(int); us, ix = np.unique(s_, return_inverse=True)
            T = np.concatenate([T, np.column_stack([ix.reshape(-1, 3) + len(P), np.full(len(s_), iL)])]); P = np.concatenate([P, m['pos'][us]]); U = np.concatenate([U, m['uv'][us]]); marca = np.concatenate([marca, np.full(len(us), 10 + k_)])
    for m in extras(n):
        if m.get('roda') and not nvB: nvB, ntB = len(P), len(T)  # daqui em diante, as duas rodas (mesmo numero de vertices)
        c = ('cor', tuple(m['cor']))
        if c not in [x for x in mats if x[0] == 'cor']: mats.append(c)
        k_ = next(i for i, x in enumerate(mats) if x[0] == 'cor' and x[1] == c[1])
        T = np.concatenate([T, np.column_stack([m['tri'] + len(P), np.full(len(m['tri']), k_)])]); P = np.concatenate([P, m['pos']]); U = np.concatenate([U, m['uv']])
    usados = sorted(set(T[:, 3].tolist()) | ({iL + 1} if iL >= 0 else set())); T = T.copy(); T[:, 3] = np.searchsorted(usados, T[:, 3])
    LZ = np.asarray(luz(P, T[:, :3]), float).copy()
    LZ[:len(marca)][marca > 0] = marca[marca > 0]
    if nvB: LZ[nvB:] = .92  # a luz assada giraria junto com a roda
    b = struct.pack('<4f', solo, *banco) + struct.pack('<3I2H', len(P), len(T), len(usados), nvB, ntB) + np.column_stack([P, U, LZ]).astype('<f4').tobytes() + T.astype('<u2').tobytes()
    b += b'\0' * (-len(b) % 16)
    for tipo, v in [mats[i] for i in usados]:
        liv = tipo == 'tex' and v is LIVREIA[0]; lado = 128 if liv else 64 if tipo == 'acesa' or v is (mats[iL][1] if iL >= 0 else 0) else 32 if tipo == 'tex' else 16
        if tipo == 'cor': a = np.zeros((lado, lado, 4), 'u1'); a[..., :3] = v
        else:
            a = rage.decodifica(*v[:3], v[4], 256, v[3])
            if liv and a.shape[2] == 4: k_ = a[..., 3:].astype('f4') / 255; a = np.concatenate([(a[..., :3] * k_ + np.array((222, 222, 218)) * (1 - k_)).astype('u1'), np.full(a.shape[:2] + (1,), 255, 'u1')], 2)
            a = X.encolhe(a, lado, lado)
            if a.shape[2] == 3: a = np.concatenate([a, np.full((lado, lado, 1), 255, 'u1')], 2)
            a = a.copy()
            if tipo == 'acesa': a[..., :3] = np.minimum(a[..., :3] * (255 / np.maximum(a[..., :3].max(2, keepdims=True).astype('f4'), 40)), 255).astype('u1')  # a lente acesa: a mesma cor, no maximo
        a[..., 3] = 255; at, _ = X.paleta(a, 16)
        cores, ix = np.unique(at.reshape(-1, 4), axis=0, return_inverse=True); ix = ix.reshape(lado, lado).astype('u1')
        pal = np.zeros((16, 4), 'u1'); pal[:len(cores)] = cores; pal[:, 3] = 128
        b += struct.pack('<4H8x', 0, lado, lado, 0) + pal.tobytes() + (ix[:, ::2] | ix[:, 1::2] << 4).tobytes(); b += b'\0' * (-len(b) % 16)
    out += b; print(n, len(P), 'vertices', len(T), 'triangulos', len(usados), 'texturas')
open(os.path.join(saida, 'VEIC.DAT'), 'wb').write(out); print(f'VEIC.DAT {len(out) // 1024} KB')
import handlebars as guidao; guidao.separa(saida)  # r77: garfo, farol e guidao viram com a roda da frente

"""Pecas do mapa que o GTA IV guarda como salas (piso de tunel, terreo de loja, fachada, escada de predio) e que a conversao do mapa pula -> EXTRA.DAT e EXTRA.IDX.
Uso: extra.py <pasta do GTA IV> <saida> <pasta com MUNDO.IDX> <builds/redux>
EXTRA.IDX: u32 texturas, u32 n; n x {u32 chunk (ordem do MUNDO.IDX), setor, tamanho, geometria, partes}. EXTRA.DAT: malhas no formato do MUNDO*.DAT, alinhadas a 2048."""
import json, math, os, re, struct, sys
aqui = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'interiors.py'); s_ = open(aqui, encoding='utf-8').read(); __file__ = aqui
MUNDO, REDUX = sys.argv[3:5]; sys.argv = sys.argv[:3]
FONTE_ = s_; INI_ = s_.index("ent, info = {}, []"); cab_ = s_[:INI_]
exec(cab_)
I_ = json.load(open(os.path.join(REDUX, 'cru', 'instancias.json'))); I_ = I_ if isinstance(I_, list) else next(v for v in I_.values() if isinstance(v, list))
PEC = [c for c in I_ if c.get('motivo') == 'interior (MLO)' and c.get('ide') != 'subwayxr' and c['nome'] not in ('limo', 'safe1', 'brucie', 'cargo_cabs', 'cargobridge', 'cargo_hold', 'portacabin')]
if os.environ.get('EXTRA_ONLY'): PEC = [c for c in PEC if c['nome'] == os.environ['EXTRA_ONLY']]  # one piece, to try it
PLATAF_ = ('ss_submilo01', 'subsmall')  # plataformas do metro: ficam para a sala da estacao
blocos = []; cur = None
for f_ in glob.glob(os.path.join(g, 'pc', 'data', 'maps', '**', '*.ide'), recursive=True):
    t_ = open(f_, encoding='latin1').read(); a_ = t_.lower().find('\nmlo')
    if a_ < 0: continue
    for l in t_[a_ + 1:].splitlines()[1:]:
        if l.strip().lower() == 'end': break
        if not l.startswith('\t') and l.count(',') >= 5 and re.match(r'\w', l): cur = l.split(',')[0].strip().lower(); blocos.append((cur, []))
        elif cur and l.startswith('\t') and l.count(',') >= 9: blocos[-1][1].append([x.strip() for x in l.split(',')])
tipos = sorted({c['nome'] for c in PEC} & {n for n, b in blocos if b}); blocos = [(n, b) for n, b in blocos if n in tipos]
def valido(o):
    try: q = [float(x) for x in o[1:8]]
    except ValueError: return False
    return len(q) == 7 and abs(sum(x * x for x in q[3:]) - 1) < .1
blocos = [(n, [o for o in b if valido(o)]) for n, b in blocos]
INTS = [(n, r'.', NAO_ + r'|limbo|decal|dirt|grime|overlay', 9000 if 'tun' in n else 3200 if n == 'k_china_14x11' else 1100, []) for n in tipos]; NAV = {}
corpo = FONTE_[INI_:FONTE_.index('# ---- mapa de piso')]
LOJAS = ('burgershot', 'km_cbmilo01', 'bowl', 'ts_rockcafe1', 'hospmilo01', 'intcafe', 'cabaret', 'shitholesave', 'bronxsavehouse', 'k_china_14x11')  # salas com fachada que se ve de perto: forma exata, sem objeto miudo
def troca(a, b):
    global corpo; assert corpo.count(a) == 1, a[:80]; corpo = corpo.replace(a, b)
_a = corpo.index("METRO, PORTAS_M = metro()"); _b = corpo.index("def blocos_limpos("); corpo = corpo[:_a] + "METRO = []\n" + corpo[_b:]
troca("if chave_ in ('subway_hi', 'bowl') or not len(m['tri']): continue", "continue")  # vidro entra depois, pelo window_glass.py
troca("grande = (D_ > 3.2) & (N_ / np.maximum(D_, 1) < (150 if k == 'metro' else 900))", "grande = (D_ > 2.2) & (N_ < (4000 if 'tun' in k else 700 if k == 'k_china_14x11' else 3500 if k in LOJAS else 260))")
troca("        elif grupo: grupos.append(grupo)", "        if grupo and np.linalg.norm(np.ptp(np.concatenate([m['pos'] for m in grupo]), axis=0)) > (.5 if 'tun' in chave_ else 2.2 if chave_ in LOJAS else 1.6): grupos.append(grupo)")
troca("    procura({m['tex'] for m in ms}); lista =", "    FALTA_.update(m['tex'] for m in ms if m['tex'] not in TEX)\n    if not grupos: info.append(None); continue\n    lista =")
troca("for chave_, sim, nao, alvo_, extras in INTS:", "FALTA_ = set()\nfor chave_, sim, nao, alvo_, extras in INTS:")
# reducao: o que ja e leve passa direto; o resto vai para varios Blenders ao mesmo tempo, e o resultado fica guardado
a0 = corpo.index("bl = os.path.abspath("); a1 = corpo.index("def divide(", a0)
corpo = corpo[:a0] + '''M = {}; pesado = []
for q in sorted({x.split('|')[0] for x in ent}):
    p, uv, t, m, al = (ent[f'{q}|{x}'] for x in ('p', 'uv', 't', 'm', 'alvo'))
    if al < 0 or len(t) <= max(al, 12): M[f'{q}|p'], M[f'{q}|uv'], M[f'{q}|t'] = np.asarray(p, float), np.asarray(uv, float), np.column_stack([t, m]).astype(int)
    else: pesado.append(q)
print('leves', len(M) // 3, 'para o Blender', len(pesado), flush=True)
bl = os.path.abspath(os.path.join(os.path.dirname(sys.executable), '..', '..', '..', 'blender.exe')); NB = 8
with tempfile.TemporaryDirectory() as tmp:
    s_ = os.path.join(tmp, 'redutor.py'); open(s_, 'w').write(REDUTOR); L_ = []
    pesado.sort(key=lambda q: -len(ent[f'{q}|t']))
    for n_ in range(NB):
        a_, b_ = (os.path.join(tmp, f'{x}{n_}.npz') for x in ('in', 'out')); grupo_ = pesado[n_::NB]
        if grupo_: np.savez(a_, **{f'{q}|{x}': ent[f'{q}|{x}'] for q in grupo_ for x in ('p', 'uv', 't', 'm', 'alvo')}); L_.append((subprocess.Popen([bl, '-b', '--factory-startup', '-P', s_, '--', a_, b_], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL), b_))
    for pr_, b_ in L_:
        pr_.wait()
        with np.load(b_) as z: M.update({x: z[x] for x in z.files})
''' + corpo[a1:]
fim_ = corpo.index("for n_, lista in enumerate(info):"); corpo = corpo[:fim_]
# texturas: todos os dicionarios uma vez so, antes de escolher as cores
def corta_(v):  # so os bytes desta textura: a vista de rage.texturas vai ate o fim do arquivo, e copiar todas assim pedia 28 GB de memoria
    w, h, f, n, d = v; dx = f in (b'DXT1', b'DXT3', b'DXT5'); b = 8 if f == b'DXT1' else 16
    return w, h, f, n, bytes(d[:sum(max(1, ((w >> i) + 3) // 4) * max(1, ((h >> i) + 3) // 4) * b if dx else max(1, w >> i) * max(1, h >> i) * (4 if f[0] == 21 else 1) for i in range(max(1, n)))])
for nome_, im_ in todos:
    for x in im_.itens:
        if x.endswith('.wtd') and nome_ not in BASE:
            try:
                for k_, v_ in rage.texturas(rage.Rsc(im_.ler(x))).items():
                    if k_ not in TEX: TEX[k_] = corta_(v_)
            except Exception: pass
import pickle
GUARDA = os.path.join(saida, 'extra.pkl')
if os.path.exists(GUARDA): g0, s0 = g, saida; exec(corpo[corpo.index('def divide('):]); info, M, MIUDO, FALTA_ = pickle.load(open(GUARDA, 'rb')); tipos = [t for t in tipos]
else:
    for k_, v_ in list(TEX.items()): TEX[k_] = corta_(v_)  # as que vieram de interiors.py; bytes, para poder guardar
    exec(corpo); visto_ = {}
    def limpa(m): return m if m[0] != 'tex' else (m[0], visto_.setdefault(id(m[1]), (*m[1][:4], bytes(m[1][4]))))
    info = [l and [(k_, [limpa(m) for m in mats_], pt_) for k_, mats_, pt_ in l] for l in info]
    if os.environ.get('EXTRA_GUARDA'): pickle.dump((info, M, MIUDO, FALTA_), open(GUARDA, 'wb'))  # 7 GB: so para quem vai repetir a conversao
print('tipos', len(tipos), 'texturas sem arquivo', len([x for x in FALTA_ if x]))
# ---- cada tipo vira uma lista de triangulos com material global; depois cada instancia e espalhada pelos chunks
d = open(os.path.join(MUNDO, 'MUNDO.IDX'), 'rb').read(); nch, ntex, T = struct.unpack_from('<3i', d); CH = {}
for i in range(nch): ix, iy, y0, *b = struct.unpack_from('<2h7f', d, 32 + 64 * i); CH[ix, iy] = (i, y0, 64 if b[4] - y0 > 254 else 128)
MAT, TEXD = {}, []
def textura(m):
    kk = (id(m[1]) if m[0] == 'tex' else m[1])
    if kk in MAT: return MAT[kk]
    tipo, v = m; lado = 64 if tipo == 'tex' else 16
    if tipo != 'tex': a = np.zeros((lado, lado, 4), 'u1'); a[..., :3] = v
    else:
        a = rage.decodifica(*v[:3], v[4], 256, v[3])
        if min(a.shape[:2]) < lado: a = a[np.arange(lado) * a.shape[0] // lado][:, np.arange(lado) * a.shape[1] // lado]
        else: a = X.encolhe(a, lado, lado)
        if a.shape[2] == 3: a = np.concatenate([a, np.full((lado, lado, 1), 255, 'u1')], 2)
        a = a.copy()
    a[..., 3] = 255; at = a if len(np.unique(a.reshape(-1, 4), axis=0)) <= 16 else X.paleta(np.clip(a.astype('i4') + np.random.default_rng(1).integers(-1, 2, a.shape), 0, 255).astype('u1'), 16)[0]
    cores, ind = np.unique(at.reshape(-1, 4), axis=0, return_inverse=True); ind = ind.reshape(lado, lado).astype('u1'); pal = np.zeros((16, 4), 'u1'); pal[:len(cores)] = cores; pal[:, 3] = 128
    MAT[kk] = len(TEXD); t_ = struct.pack('<4H8x', ntex + 1200 + len(TEXD), lado, lado, 0) + pal.tobytes() + (ind[:, ::2] | ind[:, 1::2] << 4).tobytes(); TEXD.append(t_ + b'\0' * (-len(t_) % 16)); return MAT[kk]
GEO = {}
for nome, lista in zip(tipos, info):
    if not lista: continue
    k, mats, partes = lista[0]
    if reune(k, partes) is not None: continue
    P, U, T3, F_ = (M[f'{k}|' + y] for y in ('p', 'uv', 't', 'f')); P, U, T3 = divide(P, U, T3, F_, 12.0); T3 = T3[np.isfinite(P[T3[:, :3]]).all((1, 2)) & np.isfinite(U[T3[:, :3]]).all((1, 2))]; mt = np.array([textura(m) for m in mats]); v = np.concatenate([P[T3[:, :3]], U[T3[:, :3]]], 2)
    N = np.cross(v[:, 1, :3] - v[:, 0, :3], v[:, 2, :3] - v[:, 0, :3]); N /= np.linalg.norm(N, axis=1)[:, None] + 1e-9; GEO[nome] = (v, mt[T3[:, 3]], .80 + .15 * np.abs(N[:, 2]) + .07 * np.abs(N[:, 0]))
# giro: conforme a sala, o WPL guarda o giro direto ou invertido. Vale o que poe o piso da peca no buraco que existe no chao da cidade
S3 = 976000; arqs = {}
por = {}
for c in PEC:
    if c['nome'] not in GEO or c['nome'] in PLATAF_: continue
    v, m, luz = GEO[c['nome']]; R = gira(c['quat'], -1);  # a lista do redux guarda o giro ao contrario do WPL
    w = v[:, :, :3] @ R.T + c['pos']; w = np.stack([w[..., 0] + 150, w[..., 2], 575 - w[..., 1]], -1); ce = w.mean(1); cel = np.stack([np.floor(ce[:, 0] / T), np.floor(-ce[:, 2] / T)], 1).astype(int)
    for q in np.unique(cel, axis=0):
        s = (cel == q).all(1)
        if tuple(q) in CH: por.setdefault(tuple(q), []).append((np.concatenate([w[s], v[s][:, :, 3:]], 2), m[s], luz[s]))
pad = lambda b: b + b'\0' * (-len(b) % 16); idx_, setor = b'', 0
with open(os.path.join(saida, 'EXTRA.DAT'), 'wb') as out:
    for (ix, iy), L in sorted(por.items(), key=lambda t: CH[t[0]][0]):
        i, y0, ey = CH[ix, iy]; V, m, luz = (np.concatenate([x[j] for x in L]) for j in range(3)); ce = V[:, :, :3].mean(1); cl = np.floor(ce / 4).astype(int); o = np.lexsort((cl[:, 1], cl[:, 2], cl[:, 0], m)); V, m, luz = V[o], m[o], luz[o]; Pa, Lo, Da, nd = [], [], [], 0
        for mi in np.unique(m):
            s = m == mi; t, lz = V[s], luz[s]; uv = t[:, :, 3:]; uv = (uv - np.floor(uv.min(1))[:, None]).reshape(-1, 2); esc = max(float(np.abs(uv).max()), 1e-3) / 32000; l0 = len(Lo); p = np.round((t[:, :, :3].reshape(-1, 3) - [ix * T, y0, -iy * T]) * [512, ey, 512]).clip(-32767, 32767); co = np.clip(np.round(np.repeat(lz, 3) * 15), 6, 16).astype('<u2'); co = (co | co << 5 | co << 10 | 0x8000).astype('<u2')
            for j in range(0, len(p), 78):
                q = p[j:j + 78]; a, b = q.min(0), q.max(0); Lo.append((*((a + b) / 2), *((b - a) / 2 + 1), nd, len(q))); x = pad(np.column_stack([q, np.zeros(len(q))]).astype('<i2').tobytes()) + pad(np.round(uv[j:j + 78] / esc).astype('<i2').tobytes()) + pad(co[j:j + 78].tobytes()) * 2; Da.append(x); nd += len(x)
            Pa.append((ntex + 1200 + int(mi), 0, l0, len(Lo) - l0, esc))
        h = 16 * len(Pa) + 32 * len(Lo); geo = b''.join(struct.pack('<2H2If', *x) for x in Pa) + b''.join(struct.pack('<6f2I', *x[:6], x[6] + h, x[7]) for x in Lo) + b''.join(Da); tudo = geo + struct.pack('<I12x', len(Pa)) + b''.join(TEXD[int(x[0]) - ntex - 1200] for x in Pa)
        idx_ += struct.pack('<5I', i, setor, len(tudo), len(geo), len(Pa)); out.write(tudo + b'\0' * (-len(tudo) % 2048)); setor += (len(tudo) + 2047) // 2048
open(os.path.join(saida, 'EXTRA.IDX'), 'wb').write(struct.pack('<2I', len(TEXD), len(por)) + idx_); print(f'EXTRA.DAT {setor * 2048 / 2**20:.0f} MB em {len(por)} chunks, {len(TEXD)} texturas, {sum(len(x[1]) for L in por.values() for x in L)} triangulos')

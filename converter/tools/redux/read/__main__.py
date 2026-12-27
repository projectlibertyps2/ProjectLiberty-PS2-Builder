"""GTA IV -> formato neutro (ver FORMATO.md). Uso: __main__.py [--centro x,y --raio m] [--fase ler|inventario]"""
import argparse, collections, hashlib, json, multiprocessing as mp, os, sys, time
sys.path.insert(0, os.path.abspath(os.path.join(os.path.dirname(__file__), '..')))
import numpy as np
from read import png, rage
from read.map_data import Jogo
from progress import Progresso, RAIZ
CFG = json.load(open(os.path.join(os.path.dirname(__file__), '..', 'config.json'))); OUT = os.path.join(RAIZ, CFG['saida'], 'cru'); J = None
def inicia(): global J; J = Jogo(CFG['jogo'])
def arquivo(n):
    d = J.defs[n]
    if d['wdd'] != 'null': return d['wdd'] + '.wdd'
    return next((n + e for e in ('.wdr', '.wft') if n + e in J.arq), None)
def grava(f, fn):
    tmp = f'{f}.{os.getpid()}.tmp'; fn(tmp)
    for i in range(40):
        try: return os.replace(tmp, f)
        except PermissionError:  # outro processo gravando o mesmo arquivo
            if os.path.exists(f) and f.endswith('.png'): return os.remove(tmp)
            time.sleep(.05)
    raise PermissionError(f)
def converte(grupo):
    """grupo = (arquivo do modelo, [nomes]). Devolve [(nome, info | None, erro | None)]"""
    arq, nomes = grupo; R = []
    try: r = rage.Rsc(J.ler(arq)); tab = rage.wdd(r) if arq.endswith('.wdd') else None
    except Exception as e: return [(n, None, f'{arq}: {e!r}') for n in nomes]
    cache = {}
    def txd(n):
        if n not in cache: cache[n] = rage.texturas(rage.Rsc(J.ler(n + '.wtd'))) if n + '.wtd' in J.arq else {}
        return cache[n]
    for n in nomes:
        try:
            D = rage.fragmento(r) if arq.endswith('.wft') else rage.drawable(r, tab[rage.jenkins(n)] if tab is not None else 0); emb = rage.texturas(r, D['txd']) if D['txd'] else {}; mats, faltam, arr, geo = {}, [], {}, []
            for L, ms in enumerate(D['lods']):
                gl = []
                for m in ms:
                    k = (m['tex'], m['shader'])
                    if k not in mats:
                        t = None
                        if m['tex']:
                            for d in [emb] + [txd(x) for x in J.cadeia_txd(J.defs[n]['txd'])]:
                                if m['tex'] in d: t = d[m['tex']]; break
                        info = dict(id=len(mats), nome=m['tex'], shader=m['shader'], tex=None, tam=None, alfa=False)
                        if t:
                            a = rage.decodifica(*t[:3], t[4], CFG['ler']['textura_max'], t[3]); info['alfa'] = bool(a[..., 3].min() < 250); a = a if info['alfa'] else a[..., :3]
                            h = hashlib.sha1(repr(a.shape).encode() + a.tobytes()).hexdigest()[:16]; info.update(tex=h, tam=t[:2]); f = os.path.join(OUT, 'texturas', h + '.png')
                            if not os.path.exists(f): grava(f, lambda x: png.escreve(x, a))
                        elif m['tex']: faltam.append(m['tex'])
                        mats[k] = info
                    i = len(geo); geo.append(0); gl.append(dict(g=i, mat=mats[k]['id'], tris=len(m['tri'])))
                    arr.update({f'{i}_pos': m['pos'], f'{i}_uv': m['uv'].astype('f4'), f'{i}_tri': m['tri']})
                    if m['cor'] is not None: arr[f'{i}_cor'] = m['cor']
                D['lods'][L] = gl
            meta = dict(nome=n, lods=D['lods'], mats=list(mats.values()), faltam=faltam)
            def salva(x):
                with open(x, 'wb') as fp: np.savez_compressed(fp, meta=np.frombuffer(json.dumps(meta).encode(), 'u1'), **arr)
            assert arr, 'modelo sem malha'; grava(os.path.join(OUT, 'modelos', n + '.npz'), salva); R.append((n, [sum(g['tris'] for g in l) for l in D['lods']] + [faltam], None))
        except Exception as e: R.append((n, None, f'{arq}: {e!r}'))
    return R
def visivel(d): return d['hora'] is None or bool(d['hora'] >> 12 & 1)
def main():
    a = argparse.ArgumentParser(); a.add_argument('--centro'); a.add_argument('--raio', type=float, default=0); a.add_argument('--fase', default='ler'); a = a.parse_args()
    for x in ('modelos', 'texturas'): os.makedirs(os.path.join(OUT, x), exist_ok=True)
    P = Progresso(a.fase); P.etapa('abrindo arquivos do jogo', 1, 0, 3); inicia(); I = J.instancias()
    if a.centro: cx, cy = map(float, a.centro.split(',')); I0 = [r for r in I if (r['pos'][0] - cx) ** 2 + (r['pos'][1] - cy) ** 2 <= a.raio ** 2]
    else: I0 = I
    for r in I:
        d = J.defs.get(r['nome']); r['motivo'] = 'nome desconhecido (so hash)' if d is None else 'interior (MLO)' if d.get('mlo') else 'objeto noturno' if not visivel(d) else None if arquivo(r['nome']) else 'sem arquivo de modelo'
        if d: r.update(dist=d['dist'], ide=d['ide'], wdflags=d['flags'])
    idx = os.path.join(OUT, 'modelos.jsonl'); feito = {}
    if os.path.exists(idx):
        for l in open(idx):
            try: x = json.loads(l); feito[x[0]] = x
            except ValueError: pass
    feito = {n: x for n, x in feito.items() if x[2] is None and os.path.exists(os.path.join(OUT, 'modelos', n + '.npz'))}
    g = collections.defaultdict(list)
    for n in sorted({r['nome'] for r in I0 if r['motivo'] in (None, 'objeto noturno')}):
        if n not in feito: g[arquivo(n)].append(n)
    P.etapa('modelos', sum(map(len, g.values())), 3, 97)
    with mp.Pool(CFG['ler']['processos'], inicia) as pool, open(idx, 'a') as f:
        for R in pool.imap_unordered(converte, sorted(g.items())):
            for x in R:
                feito[x[0]] = x; f.write(json.dumps(x) + '\n'); P.passo()
                if x[2]: P.erro(f'{x[0]}: {x[2]}')
            f.flush()
    for r in I:
        if not r['motivo'] and r['nome'] in feito and feito[r['nome']][2]: r['motivo'] = 'erro: ' + feito[r['nome']][2]
    P.etapa('gravando posicoes', 1, 97, 100); grava(os.path.join(OUT, 'instancias.json'), lambda x: json.dump(I, open(x, 'w')))
    ok = [r for r in I0 if not r['motivo']]; m = collections.Counter(r['motivo'].split(':')[0] for r in I0 if r['motivo'])
    print(f'{len(I0)} instancias, {len(ok)} ok, fora: {dict(m)}; modelos {len(feito)}, com erro {sum(x[2] is not None for x in feito.values())}, com textura faltando {sum(bool(x[1] and x[1][4]) for x in feito.values())}'); P.fim()
if __name__ == '__main__': main()

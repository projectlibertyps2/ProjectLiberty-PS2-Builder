"""Formato neutro -> formato neutro Redux. Uso: __main__.py [--centro x,y --raio m]"""
import argparse, hashlib, json, math, multiprocessing as mp, os, re, sys, zlib
sys.path.insert(0, os.path.abspath(os.path.join(os.path.dirname(__file__), '..')))
import numpy as np
from read import png
from progress import Progresso, RAIZ
from reduce import mesh as M, billboards as telao, texture as X
CFG = json.load(open(os.path.join(os.path.dirname(__file__), '..', 'config.json'))); R = CFG['reduzir']; E0, S0 = (os.path.join(RAIZ, CFG['saida'], x) for x in ('cru', 'redux'))
ALFA = re.compile('alpha|cutout|decal|tree|glass|glue|wire|grass|hair'); SUJO = re.compile('dirt|grime|stain|drip|leak|crack|glue|oil|puddle|litter|graf')
VEG = {'ext_veg', 'int_veg'}; VERSAO = zlib.crc32(b'8' + json.dumps(R, sort_keys=True).encode())
def carrega(n):
    z = np.load(os.path.join(E0, 'modelos', n + '.npz')); me = json.loads(z['meta'].tobytes()); P = []
    for g in next((l for l in me['lods'] if l), []):
        i = g['g']; t = z[f'{i}_tri']; k = np.isfinite(z[f'{i}_pos']).all(1) & np.isfinite(z[f'{i}_uv']).all(1); t = t[k[t].all(1)]; c = z[f'{i}_cor'] if f'{i}_cor' in z else np.full((len(k), 4), 255, 'u1'); P.append(dict(p=z[f'{i}_pos'][t].astype('f8'), uv=z[f'{i}_uv'][t].astype('f8'), cor=c[t], mat=np.full(len(t), g['mat'])))
    return (M.junta(*P) if P else None), me['mats']
def imagem(m): return m['img'] if 'img' in m else png.le(os.path.join(E0, 'texturas', m['tex'] + '.png'))
def recortado(m): return bool(m['alfa'] and ALFA.search(m['shader']))
def tex(m, px):
    a = imagem(m); px = R['textura_px_telao'] if 'img' in m else px; alfa = a.shape[2] == 4 and bool(ALFA.search(m['shader'])); a = a if alfa else a[..., :3]; w, h = X.tamanho(a.shape[1], a.shape[0], px, R['textura_lado_min'])
    if alfa: a = X.recorte(a, px, R['textura_lado_min'], R['textura_px_fachada']); h, w = a.shape[:2]
    else: a = X.encolhe(a, w, h)
    p, e = X.paleta(a, R['cores']); n = R['cores']
    if e > R['erro_cor_max']: p, e = X.paleta(a, 256, 2); n = 256
    f = hashlib.sha1(repr(p.shape).encode() + p.tobytes()).hexdigest()[:16]; c = os.path.join(S0, 'texturas', f + '.png')
    if not os.path.exists(c):
        t = f'{c}.{os.getpid()}'; png.escreve(t, p)
        try: os.replace(t, c)
        except PermissionError: os.remove(t)
    return dict(tex=f, tam=[w, h], alfa=alfa, cores=n)
def modelo(arg):
    n, prop, veg, lod = arg
    try:
        rng = np.random.default_rng(zlib.crc32(n.encode())); s, mats = carrega(n)
        if s is None or not len(s['mat']): return n, dict(fora='vazio'), None
        t0 = len(s['mat']); tam = np.ptp(s['p'].reshape(-1, 3), 0)
        if tam.max() < R['prop_min_m']: return n, dict(fora='miudo', t0=t0, t1=0), None
        ruim = np.array([bool('decal' in m['shader'] and SUJO.search(m['nome'] or '')) for m in mats]); s = M.limpa(M.pega(s, ~ruim[s['mat']])); s, mats, nt = telao.estatico(s, mats, recortado, imagem, R['textura_px_telao']) if len(s['mat']) else (s, mats, 0); op = np.array([not (m['alfa'] and ALFA.search(m['shader'])) for m in mats]); nr = 0; uv = (0, 0); nota = ''
        if not len(s['mat']): return n, dict(fora='so sujeira', t0=t0, t1=0), None
        if veg:
            alvo = R['arvore_tris'] if tam[2] > R['arbusto_altura_m'] else R['arbusto_tris']; k = op[s['mat']]; P = []
            if k.any():
                tr = M.pega(s, k)
                for e in (.1, .2, .4): q = M.reduz(tr, e); P = [q]; tr = q if len(q['mat']) else tr
            if (~k).any(): P.append(M.ralear(M.pega(s, ~k), alvo, rng))
            s = M.junta(*P)
        else:
            k = op[s['mat']]; fo = M.pega(s, ~k); s = M.sem_miudos(M.pega(s, k), R['peca_min_m'] if not prop else .15)  # recorte (folha, letreiro, grade) nao conta como miudeza
            if tam.max() < 5 and len(fo['mat']) > R['planta_tris']: fo = M.ralear(fo, R['planta_tris'], rng)
            s = M.junta(s, fo); s = M.visiveis(s, op, rng) if len(s['mat']) else s; s, nr = M.rampas(s, R['escada_angulo_max']) if len(s['mat']) else (s, 0)
            if not len(s['mat']): return n, dict(fora='so miudezas', t0=t0, t1=0), None
            e = R['erro_prop_m'] if prop else float(np.clip(np.linalg.norm(tam) * R['erro_rel'], R['erro_min_m'], R['erro_max_m']))
            for f in (1, .5, .2, .05, 0):
                q = M.reduz(s, e * f) if f else s; uv = M.teste_uv(s, q, rng) if f else (0, 0)
                if len(q['mat']) and uv[0] <= R['uv_erro_max_m'] and uv[1] <= R['uv_area_ruim_max']: break
            nota = '' if f == 1 else f'erro x{f} por causa do UV'; teto = R['teto_prop'] if prop else R['teto_lod'] if lod else R['teto_predio']; s = q
            for f in (2, 4, 7):  # peca ainda pesada: aumenta o erro aos poucos, com o mesmo teste de UV
                if len(s['mat']) <= teto: break
                q = M.reduz(s, e * f); u2 = M.teste_uv(s, q, rng)
                if not len(q['mat']) or u2[0] > R['uv_erro_max_m'] or u2[1] > R['uv_area_ruim_max'] * 2: break
                s, uv, nota = q, u2, f'teto: erro x{f}'
        us = np.unique(s['mat']); sc = M.escala_uv(s); nm, arr, geo = [], {}, []
        for j, k in enumerate(us):
            m = mats[k]; q = M.pega(s, s['mat'] == k); d = dict(id=j, nome=m['nome'], shader=m['shader'], tex=None, tam=None, alfa=False, luz=bool(m.get('luz') or 'emissive' in m['shader']))
            if m['tex']: d.update(tex(m, R['textura_px_telao'] if ('emissive' in m['shader'] or m.get('painel')) and M.normal(q['p'])[1].sum() > R['telao_area_m2'] and sc[k] > 5 else R['textura_px_prop'] if prop or veg else R['textura_px_fachada'] if tam[2] > R['fachada_altura_m'] and sc[k] > R['fachada_repeticao_m'] and M.normal(q['p'])[1].sum() > 400 else R['textura_px']))
            nm.append(d); v = np.column_stack([np.round(q['p'].reshape(-1, 3), 4), np.round(q['uv'].reshape(-1, 2), 5), q['cor'].reshape(-1, 4)]); v, i = np.unique(v, axis=0, return_inverse=True); geo.append(dict(g=j, mat=j, tris=len(q['mat']))); arr.update({f'{j}_pos': v[:, :3].astype('f4'), f'{j}_uv': v[:, 3:5].astype('f4'), f'{j}_cor': v[:, 5:].astype('u1'), f'{j}_tri': i.reshape(-1, 3).astype('u4')})
        f = os.path.join(S0, 'modelos', n + '.npz'); t = f'{f}.{os.getpid()}'
        with open(t, 'wb') as fp: np.savez_compressed(fp, meta=np.frombuffer(json.dumps(dict(nome=n, lods=[geo, [], [], []], mats=nm, faltam=[])).encode(), 'u1'), **arr)
        os.replace(t, f); return n, dict(t0=t0, t1=len(s['mat']), rampas=nr, teloes=nt, uv=uv, nota=nota), None
    except Exception as e:
        import traceback; return n, None, f'{n}: {e!r} {traceback.format_exc().splitlines()[-3].strip()}'
def main():
    a = argparse.ArgumentParser(); a.add_argument('--centro'); a.add_argument('--raio', type=float, default=0); a.add_argument('--fase', default='reduzir'); a.add_argument('--refazer', action='store_true'); a.add_argument('--processos', type=int, default=R['processos']); a = a.parse_args()
    for x in ('modelos', 'texturas'): os.makedirs(os.path.join(S0, x), exist_ok=True)
    I = json.load(open(os.path.join(E0, 'instancias.json'))); ar = {r['area'] for r in I}; c = [float(x) for x in a.centro.split(',')] if a.centro else None
    I0 = [r for r in I if r['motivo'] in (None, 'objeto noturno') and (not c or math.dist(r['pos'][:2], c) <= a.raio)]; U = {r['nome']: (r['nome'], r['ide'] not in ar, r['ide'] in VEG or 'tree' in r['nome'] and not r['folha'], not r['folha']) for r in I0}; idx = os.path.join(S0, f'modelos-{VERSAO:08x}.jsonl'); F = {}
    if a.refazer and os.path.exists(idx): os.remove(idx)
    if os.path.exists(idx):
        for l in open(idx):
            try: x = json.loads(l); F[x[0]] = x
            except ValueError: pass
    fz = [U[n] for n in sorted(U) if n not in F or F[n][2]]; P = Progresso(a.fase); P.etapa('reduzindo modelos', len(fz), 0, 98)
    with mp.Pool(a.processos) as pool, open(idx, 'a') as fp:
        for x in pool.imap_unordered(modelo, fz):
            F[x[0]] = x; fp.write(json.dumps(x) + '\n'); fp.flush(); P.passo()
            if x[2]: P.erro(x[2])
    for r in I:
        x = F.get(r['nome'])
        if not r['motivo'] and x: r['motivo'] = 'erro: ' + x[2] if x[2] else 'redux: ' + x[1]['fora'] if 'fora' in x[1] else None
    json.dump(I, open(os.path.join(S0, 'instancias.json'), 'w')); P.fim()
    v = [F[r['nome']][1] for r in I0 if r['folha'] and not F[r['nome']][2]]; mm = [F[n] for n in U if F[n][1] and 't1' in F[n][1]]
    print('detalhe: instancias', len(v), '->', sum('fora' not in x for x in v), '| triangulos', sum(x.get('t0', 0) for x in v), '->', sum(x.get('t1', 0) for x in v), '| erros', sum(bool(F[n][2]) for n in U)); print('teloes em imagem unica', sum(m[1].get('teloes', 0) for m in mm), '| rampas', sum(m[1].get('rampas', 0) for m in mm), '| modelos contidos pelo UV', sum(bool(m[1].get('nota')) for m in mm), 'de', len(mm))
if __name__ == '__main__': main()

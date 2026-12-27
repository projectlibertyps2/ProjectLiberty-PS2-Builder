"""Relatorio de completude + vista de cima (1 px = 2 m) a partir de cru/."""
import collections, json, math, multiprocessing as mp, os, sys
sys.path.insert(0, os.path.abspath(os.path.join(os.path.dirname(__file__), '..')))
import numpy as np
from read import png
from progress import Progresso, RAIZ
D = os.path.join(RAIZ, json.load(open(os.path.join(os.path.dirname(__file__), '..', 'config.json')))['saida']); C = os.path.join(D, 'cru')
X0, Y1, M, W, H = -2400, 2400, 2, 2750, 2050
def rot(q):
    x, y, z, w = np.array(q) / math.sqrt(sum(a * a for a in q)); return np.array([[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)], [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)], [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]])
def pontos(nome, cache, rng):
    z = np.load(os.path.join(C, 'modelos', nome + '.npz')); me = json.loads(z['meta'].tobytes()); P, K = [], []
    for g in next((l for l in me['lods'] if l), []):
        p, t, u, m = z[f"{g['g']}_pos"], z[f"{g['g']}_tri"], z[f"{g['g']}_uv"], me['mats'][g['mat']]
        if not len(t): continue
        a, b, c = p[t[:, 0]], p[t[:, 1]], p[t[:, 2]]; ar = np.abs(np.cross(b[:, :2] - a[:, :2], c[:, :2] - a[:, :2])) / 2; s = ar.sum()
        if s < .5 or not np.isfinite(s): continue
        i = rng.choice(len(t), int(min(s * 1.5, 60000)) + 1, p=ar / s); r = rng.random((len(i), 2)); r = np.where(r.sum(1)[:, None] > 1, 1 - r, r); w = np.column_stack([1 - r.sum(1), r])[..., None]
        P.append((p[t[i]] * w).sum(1)); q = (u[t[i]] * w).sum(1)
        if m['tex'] is None: K.append(np.full((len(i), 3), 110, 'u1')); continue
        if m['tex'] not in cache: cache[m['tex']] = png.le(os.path.join(C, 'texturas', m['tex'] + '.png'))
        im = cache[m['tex']]; h, l, n = im.shape; px = im[np.floor(np.nan_to_num(q[:, 1]) % 1 * h).astype(int) % h, np.floor(np.nan_to_num(q[:, 0]) % 1 * l).astype(int) % l]
        if n == 4: k = px[:, 3] > 100; P[-1] = P[-1][k]; px = px[k]
        K.append(px[:, :3])
    return (np.concatenate(P), np.concatenate(K)) if P else None
def area(args):
    """Z-buffer de cima de um grupo de instancias, guardado em disco (nao passa pela fila entre processos)."""
    n, I = args; z = np.full(W * H, -1e9, 'f4'); cor = np.zeros((W * H, 3), 'u1'); lod = np.zeros(W * H, bool); rng = np.random.default_rng(0); tex, mod = {}, {}; falhas = []
    for r in sorted(I, key=lambda r: r['nome']):
        try:
            if r['nome'] not in mod: mod.clear(); mod[r['nome']] = pontos(r['nome'], tex, rng)
            if mod[r['nome']] is None: continue
            p, k = mod[r['nome']]; p = p @ rot(r['quat']).T + r['pos']; x, y = ((p[:, 0] - X0) / M).astype(int), ((Y1 - p[:, 1]) / M).astype(int); o = (x >= 0) & (x < W) & (y >= 0) & (y < H); i, h, k = (y * W + x)[o], p[o, 2].astype('f4'), k[o]
            if not r['folha']: lod[i] = True; continue
            s = np.argsort(h); i, h, k = i[s], h[s], k[s]; np.maximum.at(z, i, h); v = h >= z[i]; cor[i[v]] = k[v]
        except Exception as e: falhas.append(f"{r['nome']}: {e!r}")
    f = os.path.join(D, f'_vista{n}.npz'); np.savez(f, z=z, cor=cor, lod=lod); return f, len(I), falhas
def main():
    I = json.load(open(os.path.join(C, 'instancias.json'))); P = Progresso('inventario'); g = collections.defaultdict(list)
    for r in I:
        if not r['motivo']: g[r['area']].append(r)
    P.etapa('vista de cima, posicoes', sum(map(len, g.values())), 90, 99); z = np.full(W * H, -1e9, 'f4'); cor = np.tile(np.array([46, 74, 98], 'u1'), (W * H, 1)); lod = np.zeros(W * H, bool); falhas = []
    with mp.Pool(6) as pool:
        for f, n, e in pool.imap_unordered(area, list(enumerate(g.values()))):
            with np.load(f) as d: v = d['z'] > z; cor[v] = d['cor'][v]; z[v] = d['z'][v]; lod |= d['lod']
            os.remove(f); P.passo(n); falhas += e
    png.escreve(os.path.join(D, 'mapa_de_cima.png'), cor.reshape(H, W, 3))
    b = lambda a: a[:H // 8 * 8, :W // 8 * 8].reshape(H // 8, 8, W // 8, 8).sum((1, 3)); hd, ld = b((z > -1e8).reshape(H, W)), b(lod.reshape(H, W)); bur = np.argwhere((ld > 20) & (hd == 0))
    t = collections.defaultdict(collections.Counter); fora = collections.defaultdict(collections.Counter)
    for r in I:
        k = r['motivo'] and r['motivo'].split(':')[0]; t[r['area']][k or 'ok'] += 1
        if k: fora[k][r['nome'] or hex(r['hash'])] += 1
    ms = [json.loads(l) for l in open(os.path.join(C, 'modelos.jsonl'))]; ms = {m[0]: m for m in ms}; ft = {n: m[1][4] for n, m in ms.items() if m[1] and m[1][4]}
    L = ['# Inventário do mapa', '', f'- Instâncias no jogo: {len(I)}', f"- Colocadas: {sum(c['ok'] for c in t.values())}, das quais {sum(r['folha'] and not r['motivo'] for r in I)} no maior detalhe e o resto LOD"] + [f'- Fora, {k}: {sum(c.values())} ({len(c)} modelos)' for k, c in fora.items()]
    L += [f'- Modelos convertidos: {sum(m[2] is None for m in ms.values())}, com erro: {sum(m[2] is not None for m in ms.values())}', f'- Modelos com alguma textura não achada: {len(ft)}', f'- Falhas ao desenhar a vista: {len(falhas)}', f'- Células de 16 m com LOD e sem nenhuma peça detalhada: {len(bur)} de {int((ld > 20).sum())}', '', '| Área | Esperadas | Colocadas | Fora |', '|---|---|---|---|']
    L += [f"| {a} | {sum(c.values())} | {c['ok']} | {sum(c.values()) - c['ok']} |" for a, c in sorted(t.items())]
    L += ['', '## Buracos (x, y)', ', '.join(f'({X0 + (c * 8 + 4) * M}, {Y1 - (l * 8 + 4) * M})' for l, c in bur[:200]), '', '## Fora, por modelo'] + [f'- {k}: ' + ', '.join(f'{n} x{q}' for n, q in c.most_common()) for k, c in fora.items()]
    L += ['', '## Texturas não achadas'] + [f"- {n}: {', '.join(v)}" for n, v in sorted(ft.items())] + ['', '## Erros'] + [f'- {m[2]}' for m in ms.values() if m[2]] + falhas
    open(os.path.join(D, 'inventario.md'), 'w', encoding='utf-8').write('\n'.join(L)); print('\n'.join(L[2:12])); P.b = 100; P.fim(100)
if __name__ == '__main__': main()

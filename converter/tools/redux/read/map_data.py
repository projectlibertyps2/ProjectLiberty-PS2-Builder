"""Indice do jogo: IMGs, IDEs (definicoes) e WPLs (posicoes)."""
import collections, glob, os, re
from .rage import Img, chave, jenkins, wpl
class Jogo:
    def __init__(s, raiz):
        s.raiz = raiz; k = chave(os.path.join(raiz, 'GTAIV.exe')); s.arq = {}; s.imgs = []; s.avisos = []
        for f in sorted(glob.glob(os.path.join(raiz, 'pc', 'data', 'maps', '**', '*.img'), recursive=True)) + [os.path.join(raiz, 'pc', 'data', 'cdimages', 'gtxd.img')]:
            try: im = Img(f, k)
            except Exception as e: s.avisos.append(f'{os.path.basename(f)}: {e}'); continue
            s.imgs.append(im)
            for n in im.itens: s.arq.setdefault(n, im)
        s.defs, s.txdp, mlo = {}, {}, {}
        for f in glob.glob(os.path.join(raiz, 'pc', 'data', 'maps', '**', '*.ide'), recursive=True) + [os.path.join(raiz, 'common', 'data', 'gtxd.ide')]: s._ide(f, mlo)
        for n, d in mlo.items(): s.defs.setdefault(n, d)
        s.hash = {jenkins(n): n for n in s.defs}
    def _ide(s, f, mlo):
        sec = None
        for l in open(f, encoding='latin1'):
            l = l.split('#')[0].strip()
            if not l: continue
            if ',' not in l and sec is None: sec = l.lower(); continue
            if l.lower() == 'end': sec = None; continue
            c = [x.strip() for x in l.split(',')]
            if sec == 'txdp' and len(c) > 1: s.txdp[c[0].lower()] = c[1].lower()
            elif sec in ('objs', 'tobj', 'anim', 'tanm'):
                a = 1 if sec in ('anim', 'tanm') else 0; n = c[0].lower()
                try: s.defs.setdefault(n, dict(txd=c[1].lower(), dist=float(c[2 + a]), flags=int(c[3 + a]), hora=int(c[-1]) if sec in ('tobj', 'tanm') else None, wdd=c[15 + a].lower() if len(c) > 15 + a else 'null', ide=os.path.basename(f)[:-4].lower()))
                except (ValueError, IndexError) as e: s.avisos.append(f'IDE {os.path.basename(f)}: {l[:60]}: {e}')
            elif sec == 'mlo' and c[-1] and len(c) == 8 and all(re.match(r'^-?\d+$', x) for x in c[1:4]): mlo.setdefault(c[0].lower(), dict(mlo=True, txd='null', dist=0, flags=0, hora=None, wdd='null', ide=os.path.basename(f)[:-4].lower()))
    def ler(s, n): return s.arq[n].ler(n)
    def instancias(s):
        """Lista de dicts. 'pai' = indice global da instancia LOD; 'folha' = ninguem aponta para ela (maior detalhe)."""
        R = []; usadas = {m.lower() for m in re.findall(r'^IPL platform:.*/(\w+)\.IPL', open(os.path.join(s.raiz, 'common', 'data', 'gta.dat'), encoding='latin1').read(), re.M | re.I)}
        for f in sorted(glob.glob(os.path.join(s.raiz, 'pc', 'data', 'maps', '**', '*.wpl'), recursive=True)):
            area = os.path.basename(f)[:-4].lower()
            if area not in usadas: continue
            fontes = [(area, open(f, 'rb').read())]
            for im in s.imgs:
                if os.path.basename(im.caminho)[:-4].lower() == area: fontes += [(n[:-4], im.ler(n)) for n in sorted(im.itens) if n.endswith('.wpl')]
            base = len(R)
            for fonte, d in fontes:
                for p, q, h, fl, lod, di in wpl(d): R.append(dict(nome=s.hash.get(h), hash=h, area=area, fonte=fonte, pos=p, quat=q, flags=fl, pai=base + lod if lod >= 0 else -1, dist=di))
        com = {r['pai'] for r in R}
        for i, r in enumerate(R): r['folha'] = i not in com
        return R
    def cadeia_txd(s, n):
        v = set()
        while n and n != 'null' and n not in v: v.add(n); yield n; n = s.txdp.get(n)

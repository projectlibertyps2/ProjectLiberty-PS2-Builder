"""r87: the web sites of the game (pc/html/*.whm, from the player's own copy) -> INTERNET.DAT, for the computers of the TW@ internet cafe.
Usage: internet.py <GTA IV folder> <output folder> [work folder]
A .whm file is the page already parsed by the game's own tools: a tree of nodes with the final style of each one, plus its pictures. This script writes
the same tree back as HTML, lets the browser that comes with Windows (Edge, headless, no network) lay it out, and stores the picture of the page
in 128 x 64 tiles of 16 colours together with the rectangle of every link. The PS2 only shows tiles and follows links.
INTERNET.DAT: 'WEB1', u32 pages, u32 bytes of the index, u32 sector of the bar (4 tiles with the original buttons, 1 with the two pointers); page {char url[56]; u32 sector, bytes; u16 height, links, tiles; u16 0} (72 bytes);
then for each page {s16 arguments[2]; u16 global, s16 value x 3} (16 bytes: the page is shown only when those globals have those values; global 0: none), u32 actions, action {u16 global; s16 value} (the pages that the scripts of the game fill in: web_scripts.py); then, at each sector:
link {s16 x, y, w, h, page (-2: the page before), action + 1} (12 bytes) padded to 16; tiles, 4 per row {u16 0, 128, 64; 10 bytes; u8 palette[64]; u8 pixels[4096]}, two pixels per byte."""
import concurrent.futures as cf, glob, html, os, re, struct, subprocess, sys, tempfile, zlib, numpy as np
AQUI = os.path.dirname(os.path.abspath(__file__)); RX = os.path.join(AQUI, '..', '..', 'tools', 'redux'); sys.path += [os.path.join(RX, 'read'), os.path.join(RX, 'reduce')]
import rage, texture as X
G, OUT = sys.argv[1], sys.argv[2]; W = os.path.abspath(sys.argv[3] if len(sys.argv) > 3 else os.path.join(tempfile.gettempdir(), 'liberty_web')); os.makedirs(W, exist_ok=True)
ROOT = os.path.join(G, 'pc', 'html'); LARG, ESC = 640, .8  # the pages were made for 640 points; the PS2 screen has 512
TAG = 'html title a body b br center code dl dt dd div embed em head h1 h2 h3 h4 h5 h6 img i link li meta object ol p param span strong style table tr th td ul #text #script'.split()
VAL = 'left right center justify top bottom middle inherit xx-small x-small small medium large x-large xx-large block table-row table-cell inline none solid underline overline line-through blink repeat no-repeat repeat-x repeat-y collapse separate'.split()
EDGE = next((p for b in ('ProgramFiles(x86)', 'ProgramFiles', 'LocalAppData') for n in (r'Microsoft\Edge\Application\msedge.exe', r'Google\Chrome\Application\chrome.exe') for p in [os.path.join(os.environ.get(b, ''), n)] if os.path.exists(p)), None)

ESPERA = [60]
def png(p, im):
    h, w = im.shape[:2]; r = np.concatenate([np.zeros((h, 1), 'u1'), im.reshape(h, -1)], 1).tobytes(); c = lambda t, d: struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d))
    open(p, 'wb').write(b'\x89PNG\r\n\x1a\n' + c(b'IHDR', struct.pack('>2I5B', w, h, 8, 6 if im.shape[2] == 4 else 2, 0, 0, 0)) + c(b'IDAT', zlib.compress(r, 1)) + c(b'IEND', b''))
def lepng(p):
    d = open(p, 'rb').read(); w, h, _, t = struct.unpack('>2I2B', d[16:26]); n = {2: 3, 6: 4}[t]; o, z = 8, b''
    while o < len(d):
        q, k = struct.unpack('>I4s', d[o:o + 8]); z += d[o + 8:o + 8 + q] if k == b'IDAT' else b''; o += 12 + q
    r = np.frombuffer(zlib.decompress(z), 'u1').reshape(h, 1 + w * n); im = np.zeros((h, w * n), 'u1'); ant = np.zeros(w * n, int)
    for y in range(h):
        f, l = r[y, 0], r[y, 1:].astype(int)
        if f == 1: l = np.cumsum(l.reshape(w, n), 0).ravel() & 255
        elif f == 2: l = (l + ant) & 255
        elif f in (3, 4):
            l = l.tolist(); a_ = ant.tolist()
            for i in range(w * n):
                e = l[i - n] if i >= n else 0; c = a_[i]
                if f == 3: l[i] = (l[i] + (e + c) // 2) & 255
                else: k = a_[i - n] if i >= n else 0; pr = e + c - k; pa, pb, pc = abs(pr - e), abs(pr - c), abs(pr - k); l[i] = (l[i] + (e if pa <= pb and pa <= pc else c if pb <= pc else k)) & 255
            l = np.array(l)
        im[y] = l; ant = l
    return im.reshape(h, w, n)[..., :3]

GXT = {}; SITIOS = []; VAR = {}
def roteiros(bons):
    """the pages the scripts of the game fill in: one picture for each state of the story and each set of arguments. VAR: 'page?arguments|state' -> {rel, args, conds, nome, acts}"""
    import web_scripts; S = web_scripts.Site(G); fila = []; feito = set(); real = {p[:-4].lower(): p for p in bons}; ACHA = lambda u: real.get(re.sub(r'\.html?$', '', u.lower().strip('/'))) or real.get(u.lower().strip('/') + '/index')
    for p in bons:
        u = re.sub(r'/index$', '', p[:-4]); u += '.html' if '/' in u else ''; n = S.of(u)
        if n and n.lower() not in ('webemail', 'webeyefind', 'webeyefindsearch', 'webdatingfullprofile') and S.script(n): fila.append((p, n, u, (-1, -1)))
    while fila and len(VAR) < 160:
        p, n, u, a = fila.pop(0)
        if (p, a) in feito: continue
        feito.add((p, a))
        try: E = S.states(n, u, a); R_ = [(d, S.run(n, u, a, d)[0]) for d in E]
        except Exception as e: print('script', n, 'of', p, 'not run:', repr(e)[:80]); continue
        ant = {}
        for d, ob in R_:
            hrefs = {int(x) for t in ob.values() for x in re.findall(r'href="(\d+)"', t)} | ({1, 2} if not any(ob.values()) else set()); acts = {}
            for h in hrefs:
                try: _, _, w, go, again = S.run(n, u, a, d, h)
                except Exception: continue
                if go and ACHA(go[0]): q = ACHA(go[0]); g = tuple(go[1]); m = S.of(go[0]); m and fila.append((q, m, go[0], g)); acts[h] = (q, g, w)
                elif w or again: acts[h] = (p, a, w)
            if not any(ob.values()) and not acts: continue
            k = f'{p}?{a[0]},{a[1]}|' + ','.join(f'{g}={v}' for g, v in d.items()); VAR[k] = dict(rel=p, args=a, conds=list(d.items())[:3], nome=re.sub(r'\W', '_', k), acts=acts, ob=ob)
    return S
def textos():
    """american.gxt: key hash -> text. Many boxes of the pages only have the name of a line of the text file"""
    d = open(os.path.join(G, 'common', 'text', 'american.gxt'), 'rb').read()
    for i in range(struct.unpack_from('<I', d, 8)[0] // 12):
        o = struct.unpack_from('<8sI', d, 12 + i * 12)[1]; o += 0 if d[o:o + 4] == b'TKEY' else 8; q = struct.unpack_from('<I', d, o + 4)[0]; t = o + 16 + q
        for a, h in struct.iter_unpack('<2I', d[o + 8:o + 8 + q // 8 * 8]):
            if h in GXT: continue
            e = f = t + a
            while d[f:f + 2] != b'\0\0': f += 2
            GXT[h] = d[e:f].decode('utf-16le', 'replace')
def frase(k):
    t = html.escape(GXT.get(rage.jenkins(k.lower()), '')); return re.sub(r'~[^~]{1,12}~', '', re.sub(r'~n~', '<br>', t, flags=re.I)).replace('\n', '<br>')
def dentro(t, base, IM):
    """HTML written by a script of the game -> the same with the pictures and the texts in place"""
    def img(m):
        a = dict(re.findall(r'(\w+)="([^"]*)"', m[0])); q = f"{a.get('txd', '')}_{a.get('src', '')}".lower() + '.png'; p = os.path.join(W, q)
        if not os.path.exists(p):
            f = os.path.join(G, 'pc', 'textures', a.get('txd', '').lower() + '.wtd')
            if not os.path.exists(f): return ''
            for n, x in rage.texturas(rage.Rsc(open(f, 'rb').read())).items(): png(os.path.join(W, f"{a['txd']}_{n}".lower() + '.png'), np.ascontiguousarray(rage.decodifica(*x[:3], x[4], 1024, x[3])))
        return f'<img src="{q}" width="{a.get("width", "")}" height="{a.get("height", "")}">'
    t = re.sub(r'<a href="([^"]*)"([^>]*)>', lambda m: f'<span data-l="{"#" * m[1].isdigit()}{m[1]}" style="text-decoration:underline;color:{(re.search(chr(35) + "[0-9A-Fa-f]{6}", m[2]) or ["#003399"])[0]}">', t).replace('</a>', '</span>')
    t = re.sub(r'<img [^>]*>', img, t); t = re.sub(r'<text name="([^"]*)" ?(?:n="(\d+)")?/>', lambda m: frase(m[1])[:int(m[2]) if m[2] else None], t)
    t = re.sub(r'background="([^"]*)"', lambda m: 'style="background-image:url(%s)"' % IM.get(re.split(r'[/\\]', m[1])[-1].rsplit('.', 1)[0].lower(), ''), t); return t
def pagina(rel, ob=None, nome=None):
    """tree of the .whm -> HTML with the same tags and the same final styles"""
    r = rage.Rsc(open(os.path.join(ROOT, rel), 'rb').read()); s = r.s; f = lambda o: struct.unpack_from('<f', s, o)[0]; base = nome or re.sub(r'\W', '_', rel[:-4]); IM = {}
    if r.u32(12) >> 28 == 5:
        for n, t in rage.texturas(r, r.p(12)).items():
            im = rage.decodifica(*t[:3], t[4], 1024, t[3]); q = f'{base}_{n}.png'; png(os.path.join(W, q), np.ascontiguousarray(im)); IM[n] = q
    cor = lambda c: f'rgba({c >> 16 & 255},{c >> 8 & 255},{c & 255},{(c >> 24) / 255:.2f})'; ptr = lambda o: r.txt(r.u32(o) & 0xfffffff) if r.u32(o) >> 28 == 5 else ''
    arq = lambda n: IM.get(re.split(r'[/\\]', n)[-1].rsplit('.', 1)[0].lower())
    def no(o, mae):
        if r.u32(o + 4) == 1: return html.escape(ptr(o + 0xd8)).replace('\x99', '&trade;')
        t = r.u32(o + 0xd8); tag = TAG[t] if t < len(TAG) else 'span'; e = o + 0x14; at = lambda q: VAL[r.u32(e + q)] if r.u32(e + q) < len(VAL) else ''
        if tag in ('head', 'style', 'meta', 'link', 'title', 'embed', 'object', 'param'): return ''
        if tag == '#script' and ptr(o + 0xe0).startswith('randomSearch_'):  # the game picks random sites of its own here; the picture is fixed, so the pick is made once
            q = SITIOS[zlib.crc32((rel + ptr(o + 0xe0)).encode()) % len(SITIOS)]; return f'<span data-l="{q}" style="color:#006699;font-size:16px;text-decoration:underline">{q}</span>'
        if tag == '#script' and ob and ptr(o + 0xe0) in ob: x = dentro(ob[ptr(o + 0xe0)], base, IM); return f'<table width="100%"><tr>{x}</tr></table>' if x.startswith('<th') else f'<span style="font-size:13px">{x}</span>'
        if tag == '#script': return ''  # filled in by the game's scripts while it runs (adverts, mail count): not in the file
        if tag == 'br': return '<br>'
        link = ptr(o + 0xe0) if tag in ('a', 'img', '#text') else ''; c = []
        w, h = f(e + 4), f(e + 8); px = lambda n, v: c.append(f'{n}:{v:g}px') if v > 0 else None
        if w > 0 and tag != 'tr': px('width', w)
        if h > 0: px('height', h)
        if s[e + 0xb8]: c.append('background-color:' + cor(r.u32(e + 0x20)))
        g = r.u32(e + 0x24)
        if g >> 28 == 5:
            n = next((q for q in IM if q == r.txt(r.p((g & 0xfffffff) + 0x14)).lower().split('/')[-1].split(':')[-1].removesuffix('.dds')), None) if r.u32((g & 0xfffffff) + 0x14) >> 28 == 5 else None
            if n: c.append(f"background-image:url('{IM[n]}');background-repeat:{at(0x30) or 'repeat'}")
        c.append('color:' + cor(r.u32(e + 0x34) | 0xff000000)); fs = r.u32(e + 0x48); c.append(f'font-size:{max(15, round(min(fs, 60) * 1.12))}px') if 4 < fs < 200 and tag not in ('table',) else None
        if at(0x38): c.append('text-align:' + at(0x38))
        if at(0x3c): c.append('vertical-align:' + at(0x3c))
        if at(0x40) and at(0x40) != 'none': c.append('text-decoration:' + at(0x40))
        if r.u32(e + 0x4c) == 1: c.append('font-style:italic')
        if r.u32(e + 0x50) == 1 or tag in ('b', 'strong', 'h1', 'h2', 'h3', 'th'): c.append('font-weight:bold')
        for i, l in enumerate(('bottom', 'left', 'right', 'top')):
            b = e + 0x58 + 12 * i
            if at(b + 4 - e) == 'solid' and f(b + 8) > 0: c.append(f'border-{l}:{f(b + 8):g}px solid {cor(r.u32(b))}')
            px(f'margin-{l}', f(e + 0x88 + 4 * i)); px(f'padding-{l}', f(e + 0x98 + 4 * i))
        a = f' style="{";".join(c)}"'
        if tag == 'img': n = arq(link); return f'<img src="{n}"{a}>' if n else f'<span{a}></span>'
        if tag == 'table': a += f' cellpadding="{max(0, f(e + 0xa8)):g}" cellspacing="{max(0, f(e + 0xac)):g}"'
        if tag in ('td', 'th'): a += f' colspan="{max(1, r.u32(e + 0xb0) & 255)}" rowspan="{max(1, r.u32(e + 0xb4) & 255)}"'
        if tag == 'a' and link: a += f' data-l="{html.escape(link)}"'
        k = r.u32(o + 0xc); m = ''.join(no(r.p((k & 0xfffffff) + 4 * i), tag) for i in range(r.u16(o + 0x10))) if k >> 28 == 5 else ''
        if tag == '#text': tag = 'span'; m = frase(link) + m
        if tag == 'html': return m
        return f'<{tag}{a}>{m}</{tag}>'
    js = "<script>onload=function(){var o=[document.documentElement.scrollHeight];document.querySelectorAll('[data-l]').forEach(function(a){var b=[...a.querySelectorAll('img')].concat([a]);b.forEach(function(e){[...e.getClientRects()].forEach(function(r){if(r.width>3&&r.height>3)o.push([r.x,r.y,r.width,r.height,a.dataset.l].join('|'))})})});var d=document.createElement('pre');d.id='saida';d.style.display='none';d.textContent=o.join('\\n');document.body.appendChild(d)}</script>"
    t = no(r.p(0), ''); t = t.replace('<body', '<body', 1) if '<body' in t else f'<body>{t}</body>'
    open(os.path.join(W, base + '.html'), 'w', encoding='utf-8').write(f'<!doctype html><meta charset="utf-8"><style>html{{overflow:hidden}}body{{margin:0;width:{LARG}px;font-family:Arial,sans-serif;overflow-x:hidden}}table{{border-collapse:separate;max-width:{LARG}px}}img{{border:0}}a{{cursor:pointer}}h1,h2,h3,h4,p{{margin:4px 0}}</style>{t}{js}'); return base

def edge(i, *a):
    d = os.path.join(W, f'perfil{i}'); return subprocess.run([EDGE, '--headless=new', '--disable-gpu', '--no-first-run', '--no-default-browser-check', '--disable-extensions', '--disable-sync', '--disable-background-networking', '--host-resolver-rules=MAP * ~NOTFOUND', '--allow-file-access-from-files', '--hide-scrollbars', f'--user-data-dir={d}', *a], capture_output=True, timeout=ESPERA[0]).stdout
def foto(i, rel):
    base = VAR[rel]['nome'] if rel in VAR else re.sub(r'\W', '_', rel[:-4]); u = 'file:///' + os.path.join(W, base + '.html').replace('\\', '/'); p = os.path.join(W, base + '.shot.png'); t = ''
    for _ in range(3):
        t = edge(i, f'--window-size={LARG},480', '--dump-dom', u).decode('utf-8', 'replace'); m = re.search(r'<pre id="saida"[^>]*>(.*?)</pre>', t, re.S)
        if m: break
    if not m: return rel, None, []
    o = html.unescape(m.group(1)).split(); H = max(480, min(3200, int(float(o[0])))); lk = [l.split('|', 4) for l in o[1:]]
    lk = [(*[float(v) * ESC for v in l[:4]], l[4]) for l in lk if len(l) == 5]
    if os.environ.get('SO_LINKS') and os.path.exists(p): return rel, H, lk
    for _ in range(3):
        if os.path.exists(p): os.remove(p)
        edge(i, f'--window-size={LARG},{H}', f'--force-device-scale-factor={ESC}', f'--screenshot={p}', u)
        if os.path.exists(p): return rel, H, lk
    return rel, None, []

def ladrilho(t):
    un = lambda a: (lambda c, ix: (c.view('u1').reshape(-1, 4), ix))(*np.unique(np.ascontiguousarray(a).view('<u4').ravel(), return_inverse=True)); c, ix = un(t)
    if len(c) > 16: c, ix = un(np.asarray(X.paleta(t, 16)[0]).astype('u1'))
    pal = np.zeros((16, 4), 'u1'); pal[:len(c)] = c[:16]; pal[:, 3] = np.where(pal[:, 3] < 128, 0, 128); ix = ix.reshape(64, 128).astype('u1')
    return struct.pack('<3H10x', 0, 128, 64) + pal.tobytes() + (ix[:, ::2] | ix[:, 1::2] << 4).tobytes()
def barra():
    """the bar of the browser and the pointers, from browser.wtd and computer.wtd"""
    T = {}
    for f in ('browser', 'computer'):
        r = rage.Rsc(open(os.path.join(G, 'pc', 'textures', f + '.wtd'), 'rb').read()); T.update({n: np.asarray(rage.decodifica(*t[:3], t[4], 1024, t[3])).astype(float) for n, t in rage.texturas(r).items()})
    q = np.zeros((64, 512, 3)); f = T['topbarpattern'][..., :3]; ys = np.arange(48) * f.shape[0] // 48; q[:48] = np.tile(f[ys], (1, 512 // f.shape[1] + 1, 1))[:, :512]; q[47] = 90
    def poe(n, x, y, h):
        a = T[n]; w = round(a.shape[1] * h / a.shape[0]); X_ = X.encolhe(a.astype('u1'), w, h) if False else np.stack([[a[int(j * a.shape[0] / h):int(np.ceil((j + 1) * a.shape[0] / h)), int(i * a.shape[1] / w):int(np.ceil((i + 1) * a.shape[1] / w))].mean((0, 1)) for i in range(w)] for j in range(h)]); k = X_[..., 3:] / 255; q[y:y + h, x:x + w] = X_[..., :3] * k + q[y:y + h, x:x + w] * (1 - k)
    poe('backbut', 6, 6, 36); poe('forbut', 42, 6, 36); poe('homebut', 84, 6, 36); poe('mailbut', 136, 6, 36); poe('closebut', 470, 6, 36); q[11:37, 190:462] = 120; q[12:36, 191:461] = 250
    c = np.zeros((64, 128, 4), 'u1')
    for i, n in enumerate(('mousepointer', 'mouselink')): a = T[n].astype('u1'); v, u = np.where(a[..., 3] > 127); a = a[v.min():v.min() + 32, u.min():u.min() + 32]; c[:a.shape[0], 64 * i:64 * i + a.shape[1]] = np.where(a[..., 3:] > 127, a, 0)
    q = np.dstack([q.clip(0, 255).astype('u1'), np.full((64, 512), 255, 'u1')]); return b''.join(ladrilho(q[:, x:x + 128]) for x in range(0, 512, 128)) + ladrilho(c)
def ladrilhos(rel, H, nome=None):
    im = lepng(os.path.join(W, (nome or re.sub(r'\W', '_', rel[:-4])) + '.shot.png')); h = int(H * ESC); h = min(h, len(im)); lin = np.where((im[:h] != im[h - 1, 0]).any((1, 2)))[0]; h = min(h, (lin[-1] + 24) if len(lin) else h); h = max(h, 384); q = np.full(((h + 63) // 64 * 64, 512, 3), im[min(h, len(im)) - 1, 0], 'u1'); a = im[:min(len(q), h), :512]; q[:len(a), :a.shape[1]] = a; o = []
    for y in range(0, len(q), 64):
        for x in range(0, 512, 128):
            o.append(ladrilho(np.dstack([q[y:y + 64, x:x + 128], np.full((64, 128), 255, 'u1')])))
    return h, o

if __name__ == '__main__':
    if not EDGE: sys.exit('no Edge or Chrome on this computer: INTERNET.DAT not made (the TW@ computers stay off)')
    PAG = sorted(os.path.relpath(p, ROOT).replace('\\', '/') for p in glob.glob(os.path.join(ROOT, '**', '*.whm'), recursive=True)); so = os.environ.get('SITES')
    textos()
    if so: PAG = [p for p in PAG if re.search(so, p)]
    SITIOS.extend(sorted(p[:-10] for p in PAG if p.endswith('/index.whm') and p.startswith('www.') and 'eyefind' not in p))
    PAG.sort(key=lambda p: p != 'www.eyefind.info/index.whm'); bons = []
    for p in PAG:
        try: pagina(p); bons.append(p)
        except Exception as e: print('not read:', p, repr(e)[:120])
    try: roteiros(bons)
    except Exception as e: print('the scripts of the pages were not read:', repr(e)[:200])
    for k in list(VAR):
        try: pagina(VAR[k]['rel'], VAR[k]['ob'], VAR[k]['nome'])
        except Exception as e: print('not made:', k, repr(e)[:120]); del VAR[k]
    com = {v['rel'] for v in VAR.values()}; bons = [p for p in bons if p not in com]; bons += list(VAR); print(len(VAR), 'pages filled in by', len(com), 'scripts')
    import json; ja = os.path.join(W, 'paginas.json'); N = int(os.environ.get('PROCESSOS', 6)); livres = list(range(N)); import threading; tr = threading.Lock()
    def um(p):
        with tr: i = livres.pop()
        try: return foto(i, p)
        except Exception as e: print('failed:', p, repr(e)[:100]); return p, None, []
        finally:
            with tr: livres.append(i)
    if os.environ.get('SO_JUNTA') and os.path.exists(ja): R = [tuple(r) for r in json.load(open(ja))]
    else:
        with cf.ThreadPoolExecutor(N) as ex: R = [r for r in ex.map(um, bons) if r[1]]
        ESPERA[0] = 240; ok = {r[0] for r in R}; falta = [p for p in bons if p not in ok]  # a busy computer: one at a time, with more time
        for _ in range(2):
            if falta: print('once more:', len(falta), 'pages'); R += [r for r in map(um, falta) if r[1]]; ok = {r[0] for r in R}; falta = [p for p in bons if p not in ok]
        R.sort(key=lambda r: bons.index(r[0])); print('pages left out:', falta or 'none')
        json.dump(R, open(ja, 'w'))
    ID = {}; QV = {}
    for i, (p, *_) in enumerate(R): ID.setdefault((VAR[p]['rel'] if p in VAR else p)[:-4].lower(), i); QV.setdefault((VAR[p]['rel'], tuple(VAR[p]['args'])) if p in VAR else (p, (-1, -1)), i)
    ACT = []
    def faz(p, l):
        """a link the script of the page answers to -> page, action + 1"""
        if l == 'BACK': return -2, 0
        a = VAR[p]['acts'].get(int(l.strip('#'))) if p in VAR else None
        if not a: return -1, 0
        i = QV.get((a[0], tuple(a[1])), -1); w = list(a[2].items())[:1]
        if w and w[0] not in ACT: ACT.append(w[0])
        return i, ACT.index(w[0]) + 1 if w else 0
    def acha(l):
        l = l.lower().replace('\\', '/').split('#')[0].split('?')[0].removeprefix('http://').strip('/'); l = re.sub(r'\.(html?|whm|php)$', '', l)
        for c in (l, l + '/index', 'www.' + l, 'www.' + l + '/index'):
            if c in ID: return ID[c]
        return -1
    with cf.ProcessPoolExecutor(N) as ex: TT = list(ex.map(ladrilhos, [r[0] for r in R], [r[1] for r in R], [VAR[r[0]]['nome'] if r[0] in VAR else None for r in R]))
    cab = b''; dados = b''; ini = (16 + 88 * len(R) + 4 + 4 * 256 + 2047) // 2048; blocos = []; pos = ini; mortos = 0
    for (p, H, lk), (h, t) in zip(R, TT):
        L = []; vistos = set()
        for x, y, w, a, l in lk:
            i, z = faz(p, l) if l == 'BACK' or l.strip('#').isdigit() else (acha(l), 0); c = (int(x), int(y), int(np.ceil(w)), int(np.ceil(a)), i, z)
            if i == -1: mortos += 1; continue
            if c in vistos or y > h: continue
            vistos.add(c); L.append(c)
        L = L[:160]; b = b''.join(struct.pack('<6h', *c) for c in L); b += b'\0' * (-len(b) % 16) + b''.join(t); u = re.sub(r'/index$', '', (VAR[p]['rel'] if p in VAR else p)[:-4]); cab += struct.pack('<56s2I4H', u.encode()[:55], pos, len(b), h, len(L), len(t), 0); b += b'\0' * (-len(b) % 2048); blocos.append(b); pos += len(b) // 2048
    b = barra(); blocos.append(b + b'\0' * (-len(b) % 2048)); cab += b''.join(struct.pack('<2h', *(VAR[p]['args'] if p in VAR else (-1, -1))) + b''.join(struct.pack('<Hh', *c) for c in ((VAR[p]['conds'] if p in VAR else []) + [(0, 0)] * 3)[:3]) for p, *_ in R); assert len(ACT) <= 256; cab += struct.pack('<I', len(ACT)) + b''.join(struct.pack('<Hh', *x) for x in ACT)
    cab = struct.pack('<4s3I', b'WEB2', len(R), 16 + len(cab), pos) + cab; pos += len(blocos[-1]) // 2048; cab += b'\0' * (ini * 2048 - len(cab))
    open(os.path.join(OUT, 'INTERNET.DAT'), 'wb').write(cab + b''.join(blocos)); print(f'INTERNET.DAT {(pos * 2048) >> 20} MB, {len(R)} of {len(PAG)} pages, links without a page in the game: {mortos}, tallest {max(h for h, _ in TT)}')

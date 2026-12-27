"""Ruas, vagas e semaforos -> RUAS.DAT. Uso: streets.py <pasta do GTA IV> <pasta com MUNDO.IDX e MUNDO*.DAT>
RUAS.DAT: u32 nos, ligacoes, vagas, semaforos; nos {s16 x*4, z*4, y*16, u16 n; u32 primeira}; ligacoes u16 no; vagas {s16 x*4, z*4, y*16, rumo*1000}; semaforos {s16 x*4, z*4, y*16, u16 eixo leste-oeste}."""
import glob, math, os, struct, sys, numpy as np
sys.path.append(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'tools', 'redux', 'read'))
import rage
g, saida = sys.argv[1], sys.argv[2]; k = rage.chave(os.path.join(g, 'GTAIV.exe')); OX, OY = -150., 575.
def ps2(x, y, z): return round((x - OX) * 4), round(-(y - OY) * 4), round(z * 16)
im = rage.Img(os.path.join(g, 'pc', 'data', 'cdimages', 'paths.img'), k); arqs = {}; ident = {}; nos = []; expressa = []
for n in sorted(im.itens):
    b = im.ler(n); N, C, _, L = struct.unpack_from('<4I', b); area = int(''.join(c for c in n if c.isdigit())); arqs[area] = (b, N, C, L)
    for i in range(C):
        ident[area, i] = len(nos); x, y, z = struct.unpack_from('<3h', b, 16 + 32 * i + 20); nos.append(ps2(x / 8, y / 8, z / 64)); expressa.append(struct.unpack_from('<I', b, 16 + 32 * i + 28)[0] >> 21 & 1)
# via expressa: a marca do jogo, ou pista que passa mais de 6 m por cima de outra (viaduto)
cel_ = {}
for i, (x, z, y) in enumerate(nos): cel_.setdefault((x // 120, z // 120), []).append(i)
for i, (x, z, y) in enumerate(nos):
    if not expressa[i] and any((nos[j][0] - x) ** 2 + (nos[j][1] - z) ** 2 < 96 ** 2 and y - nos[j][2] > 96 for a in (-1, 0, 1) for b in (-1, 0, 1) for j in cel_.get((x // 120 + a, z // 120 + b), ())): expressa[i] = 1
saidas = [[] for _ in nos]
for area, (b, N, C, L) in arqs.items():
    ini = [struct.unpack_from('<H', b, 16 + 32 * i + 18)[0] for i in range(N)] + [L]
    for i in range(C):
        for l in range(ini[i], ini[i + 1]):
            d = struct.unpack_from('<2H', b, 16 + 32 * N + 8 * l)
            if d in ident: saidas[ident[area, i]].append(ident[d])
assert len(nos) < 65536
vagas = []
def wpl(b):
    h = struct.unpack_from('<17I', b)
    if h[0] != 3 or not h[4] or h[3] or h[2]: return
    o = 68 + h[1] * 48
    for j in range(h[4]):
        x, y, z, dx, dy = struct.unpack_from('<5f', b, o + 56 * j)
        if not (abs(x) < 4000 and abs(y) < 4000 and 0.5 < math.hypot(dx, dy) < 40): continue
        vagas.append((*ps2(x, y, z), round(math.atan2(dx, -dy) * 1000)))
for p in glob.glob(os.path.join(g, 'pc', 'data', 'maps', '**', '*'), recursive=True):
    if p.lower().endswith('.wpl'): wpl(open(p, 'rb').read())
    elif p.lower().endswith('.img'):
        try: i2 = rage.Img(p, k)
        except Exception: continue
        for x in i2.itens:
            if x.endswith('.wpl'): wpl(i2.ler(x))
I = open(os.path.join(saida, 'MUNDO.IDX'), 'rb').read(); nch, _, T = struct.unpack_from('<3i', I); SETP = 976000
F = {}; pts = []
for c in range(nch):
    o = 32 + 64 * c; ix, iy, y0 = struct.unpack_from('<2hf', I, o); b4 = struct.unpack_from('<f', I, o + 24)[0]
    setor, tam, geo, cont = struct.unpack_from('<4I', I, o + 32); nl, npa = cont & 0xffff, cont >> 16
    if not nl: continue
    f = F.get(setor // SETP) or F.setdefault(setor // SETP, open(os.path.join(saida, f'MUNDO{setor // SETP}.DAT'), 'rb'))
    f.seek(setor % SETP * 2048); partes = f.read(16 * npa)
    sem = [struct.unpack_from('<2H2I', partes, 16 * j) for j in range(npa)]
    sem = [x for x in sem if x[1] & 8]
    if not sem: continue
    lotes = f.read(32 * nl); esc = 64 if b4 - y0 > 254 else 128
    for _, fl, l0, ln in sem:
        for l in range(l0, l0 + ln):
            cx, cy, cz = struct.unpack_from('<3f', lotes, 32 * l); pts.append((ix * T + cx / 512, -iy * T + cz / 512, y0 + cy / esc, fl >> 6 & 1))
sems = {}
for x, z, y, e in pts: sems.setdefault((round(x / 3), round(z / 3), e), (round(x * 4), round(z * 4), round(y * 16), e))
sems = list(sems.values())
out = struct.pack('<4I', len(nos), sum(map(len, saidas)), len(vagas), len(sems)); p = 0
for (x, z, y), s, e in zip(nos, saidas, expressa): out += struct.pack('<3hHI', x, z, y, len(s) | e << 15, p); p += len(s)  # bit 15: via expressa
print('nos de via expressa:', sum(expressa), 'de', len(nos))
for s in saidas: out += struct.pack(f'<{len(s)}H', *s)
out += b'\0' * (-len(out) % 4)
for v in vagas: out += struct.pack('<4h', *v)
for s in sems: out += struct.pack('<3hH', *s)
open(os.path.join(saida, 'RUAS.DAT'), 'wb').write(out)
print(f'RUAS.DAT {len(out) // 1024} KB: {len(nos)} nos, {p} ligacoes, {len(vagas)} vagas, {len(sems)} semaforos')

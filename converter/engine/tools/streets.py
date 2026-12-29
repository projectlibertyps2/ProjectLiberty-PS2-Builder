"""Ruas, vagas e semaforos -> RUAS.DAT. Uso: streets.py <pasta do GTA IV> <pasta com MUNDO.IDX e MUNDO*.DAT> [pasta de saida]
RUAS.DAT: u32 nos, ligacoes, vagas, semaforos; nos {s16 x*4, z*4, y*16, u16 n; u32 primeira}; ligacoes u16 no; vagas {s16 x*4, z*4, y*16, rumo*1000}; semaforos {s16 x*4, z*4, y*16, u16 eixo leste-oeste}.
r87: no fim, um u8 por ligacao: faixas de ida (3 bits) e de volta (3 bits), do arquivo original (0 de ida = contramao). Bit 31 dos semaforos: o arquivo tem as faixas.
No: bit 15 via expressa, bit 14 viela, patio ou rua sem saida (o transito nao entra). As rotas de barco e os nos sem ligacao (carros parados) nao entram na malha das ruas."""
import glob, math, os, struct, sys, numpy as np
sys.path.append(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'tools', 'redux', 'read'))
import rage
g, saida = sys.argv[1], sys.argv[2]; k = rage.chave(os.path.join(g, 'GTAIV.exe')); OX, OY = -150., 575.
def ps2(x, y, z): return round((x - OX) * 4), round(-(y - OY) * 4), round(z * 16)
im = rage.Img(os.path.join(g, 'pc', 'data', 'cdimages', 'paths.img'), k); arqs = {}; ident = {}; nos = []; expressa = []; viela = []; barco = []
for n in sorted(im.itens):
    b = im.ler(n); N, C, _, L = struct.unpack_from('<4I', b); area = int(''.join(c for c in n if c.isdigit())); arqs[area] = (b, N, C, L)
    for i in range(C):
        ident[area, i] = len(nos); x, y, z = struct.unpack_from('<3h', b, 16 + 32 * i + 20); nos.append(ps2(x / 8, y / 8, z / 64)); expressa.append(struct.unpack_from('<I', b, 16 + 32 * i + 28)[0] >> 21 & 1); tipo_ = b[16 + 32 * i + 27]; barco.append(tipo_ == 1); viela.append(tipo_ & 31 != 19 or tipo_ >> 5 == 7)  # tipo: 5 bits de baixo 19 = rua, 1 = barco; 3 de cima 0 = transito normal, 7 = nenhum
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
            if d in ident: saidas[ident[area, i]].append((ident[d], b[16 + 32 * N + 8 * l + 5] & 63))
# ruas sem saida que nao vieram marcadas: descasca as pontas
grau = [len(s) for s in saidas]; fila = [i for i, s in enumerate(grau) if s == 1]
while fila:
    i = fila.pop()
    if viela[i]: pass
    elif grau[i] <= 1: viela[i] = 1
    for j, _ in saidas[i]:
        if viela[i] and grau[j] > 0 and (i, j) not in ident:
            ident[i, j] = 1; grau[j] -= 1
            if grau[j] == 1 and not viela[j]: fila.append(j)
novo = {}; usa = [i for i, s in enumerate(saidas) if s and not barco[i]]
for i in usa: novo[i] = len(novo)
saidas = [[(novo[j], f) for j, f in saidas[i] if j in novo] for i in usa]; nos, expressa, viela = ([v[i] for i in usa] for v in (nos, expressa, viela))
print('vielas e ruas sem saida:', sum(map(bool, viela)), 'de', len(nos), '; so entram e nao saem:', sum(not v and not any(f & 7 and not viela[j] for j, f in s) for s, v in zip(saidas, viela)))
# a malha original tem uns poucos pontos em que os dois sentidos se encontram e ninguem pode sair: o trecho que so leva ate la recebe o bit 6 (o transito nao entra); o sentido fica como esta
ruim = {(a, b) for a, s in enumerate(saidas) for b, f in s if not f & 7}; bons = [[(b, f) for b, f in s if f & 7 and not viela[b]] for s in saidas]; mudou, fecha = True, set()
while mudou:
    mudou = False
    for a, s in enumerate(bons):
        if viela[a]: continue
        for b, f in list(s):
            if not bons[b]: s.remove((b, f)); fecha.add((a, b)); mudou = True
            elif all(q == a for q, _ in bons[b]) and (b, a) in fecha: s.remove((b, f)); fecha.add((a, b)); mudou = True
saidas = [[(b, f | 64 * ((a, b) in fecha)) for b, f in s] for a, s in enumerate(saidas)]; print('trechos que so levavam a um ponto sem saida:', len(fecha))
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
out = struct.pack('<4I', len(nos), sum(map(len, saidas)), len(vagas), len(sems) | 1 << 31); p = 0
for (x, z, y), s, e, v in zip(nos, saidas, expressa, viela): out += struct.pack('<3hHI', x, z, y, len(s) | e << 15 | bool(v) << 14, p); p += len(s)  # bit 15: via expressa
print('nos de via expressa:', sum(expressa), 'de', len(nos))
for s in saidas: out += struct.pack(f'<{len(s)}H', *(j for j, _ in s))
out += b'\0' * (-len(out) % 4)
for v in vagas: out += struct.pack('<4h', *v)
for s in sems: out += struct.pack('<3hH', *s)
out += bytes(f for s in saidas for _, f in s); saida = sys.argv[3] if len(sys.argv) > 3 else saida
open(os.path.join(saida, 'RUAS.DAT'), 'wb').write(out)
print(f'RUAS.DAT {len(out) // 1024} KB: {len(nos)} nos, {p} ligacoes, {len(vagas)} vagas, {len(sems)} semaforos')

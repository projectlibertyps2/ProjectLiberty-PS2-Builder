"""Ficha de cada carro, moto e helicoptero (handling.dat da copia do jogador) -> FICHAS.DAT. Uso: vehicle_specs.py <pasta do GTA IV> <saida>
FICHAS.DAT: 'FICH', u32 carros, u32 veiculos, u32 colunas; por veiculo f32[52], na ordem do CARROS.DAT e depois na do VEIC.DAT:
0 a 27 as colunas do arquivo (massa, arrasto, boia, centro de massa xyz, tracao, marchas, forca, inercia, final, freio, freio na frente, freio de mao, esterco,
pneu: maximo, minimo, angulo lateral, mola, frente; suspensao: forca, amortecedor na compressao e na volta, curso acima e abaixo, altura, frente; dano na batida);
28 em diante a linha extra: 15 numeros das motos ('!') ou 22 do voo ('$'); r87: 53 a 55 o resto do dano: tiro, deformacao, motor."""
import os, re, struct, sys
jogo, saida = sys.argv[1:3]; aqui = os.path.dirname(os.path.abspath(__file__)); dados = os.path.join(jogo, 'common', 'data'); NC = 56
base, moto, voo = {}, {}, {}
for l in open(os.path.join(dados, 'handling.dat'), encoding='latin-1'):
    p = l.split(';')[0].split()
    if not p: continue
    alvo = moto if p[0] == '!' else voo if p[0] == '$' else base if re.match(r'[A-Z]', p[0]) else None
    if alvo is None: continue
    nome, num = (p[1], p[2:]) if alvo is not base else (p[0], p[1:32])
    try: alvo[nome] = [float(x) for x in num]
    except ValueError: pass
ide = {}
for l in open(os.path.join(dados, 'vehicles.ide'), encoding='latin-1'):
    p = [x.strip() for x in l.split(',')]
    if len(p) > 6 and p[2] in ('car', 'bike', 'boat', 'heli', 'plane'): ide[p[0].lower()] = p[3]
def lista(arq, nome):  # so os nomes, na ordem do arquivo de malhas
    t = open(os.path.join(aqui, arq), encoding='utf-8').read(); i = t.index(nome + ' = ['); k = t.index('[', i); n = 0
    for j in range(k, len(t)):
        n += (t[j] == '[') - (t[j] == ']')
        if not n: return [x[0].split(':')[0] for x in eval(t[k:j + 1])]
def linha(m):
    h = ide.get(m) or ide['zombieb']  # a Hexer e do The Lost and Damned: sem a ficha dela, vale a da Zombie
    v = base[h][:28] + (moto.get(h) or voo.get(h) or [])
    assert len(base[h]) == 31 and len(v) <= NC - 3, (m, len(base[h]), len(v)); return v + [0.0] * (NC - 3 - len(v)) + base[h][28:]
C, V = lista('cars.py', 'CARROS'), lista('vehicles.py', 'VEIC')
b = struct.pack('<4s3I', b'FICH', len(C), len(V), NC) + b''.join(struct.pack(f'<{NC}f', *linha(m)) for m in C + V)
open(os.path.join(saida, 'FICHAS.DAT'), 'wb').write(b); print(f'FICHAS.DAT {len(C)} carros, {len(V)} veiculos, {len(b)} bytes')

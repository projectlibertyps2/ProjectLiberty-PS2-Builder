"""Monta o ISO de DVD da engine a partir de builds/engine/run. Uso: iso.py <pasta run> <saida.iso>
ISO 9660 com o arranjo de um DVD de PS2; o ELF entra como LCRD_000.01, nome que o OPL aceita."""
import os, shutil, struct, sys
pasta, saida = sys.argv[1], sys.argv[2]
TAB, RAIZ = (257, 258), 261
def dois(v): return struct.pack('<I', v) + struct.pack('>I', v)
def dois16(v): return struct.pack('<H', v) + struct.pack('>H', v)
DATA = bytes([126, 12, 16, 0, 0, 0, 0])
def registro(nome, lba, tam, dir_=False, xa=True):
    n = 33 + len(nome) + (len(nome) % 2 == 0); r = (bytes([0, 0]) + dois(lba) + dois(tam) + DATA + bytes([2 if dir_ else 0, 0, 0]) + dois16(1) + bytes([len(nome)]) + nome).ljust(n, b'\0') + bytes(14 if xa else 0); return bytes([len(r)]) + r[1:]
cnf = b'BOOT2 = cdrom0:\\LCRD_000.01;1\r\nVER = 1.00\r\nVMODE = NTSC\r\n'
import checksums as somas
if os.path.exists(os.path.join(pasta, 'MZ.IDX')): somas.atualiza(pasta)  # SOMA.DAT: confere cada pedaco do mapa lido
dados = sorted(a for a in os.listdir(pasta) if a.endswith(('.DAT', '.IDX', '.IRX')) and a != 'RADAR.DAT')
mz = os.path.exists(os.path.join(pasta, 'MZ.IDX'))  # mapa novo (disc_layout.py): o antigo e o COLIS.DAT nao vao para o disco
if mz: dados = [a for a in dados if not (a.startswith('MUNDO') or a == 'COLIS.DAT')]
idx = 'MZ.IDX' if mz else 'MUNDO.IDX'
mundo = [a for a in dados if a.startswith('MZ' if mz else 'MUNDO') and a.endswith('.DAT')]
# o CDVDMAN nao acha arquivos alem do primeiro setor da pasta: o resto vai junto num DADOS.PAK
dentro = [a for a in dados if a not in mundo and a not in (idx, 'AUDSRV.IRX', 'COLIS.DAT', 'EXTRA.DAT')]
pak = os.path.join(os.path.dirname(os.path.abspath(saida)), 'DADOS.PAK')
with open(pak, 'wb') as o:
    ent = sm = b''; s = 5  # indice em 5 setores (o jogo le 10 KB): entradas de 24 bytes e, depois delas, a soma de cada arquivo (ate 365)
    for a in dentro:
        t = os.path.getsize(os.path.join(pasta, a)); ent += struct.pack('<16s2I', a.encode(), s, t); sm += struct.pack('<I', somas.arquivo(os.path.join(pasta, a)))
        o.seek(s * 2048)
        with open(os.path.join(pasta, a), 'rb') as g: shutil.copyfileobj(g, o, 1 << 22)
        s += (t + 2047) // 2048
    assert len(dentro) <= 365; cab = struct.pack('<I4s2I', len(dentro), b'SOMA', somas.soma(ent + sm), somas.arquivo(os.path.join(pasta, idx))) + ent + sm
    o.truncate(s * 2048); o.seek(0); o.write(cab)
dados = ['AUDSRV.IRX', idx] + mundo
arq = [('SYSTEM.CNF', None), ('LCRD_000.01', 'LIBERTY.ELF')] + [('AUDSRV.IRX', 'AUDSRV.IRX'), ('DADOS.PAK', pak), (idx, idx)] + ([] if mz else [('COLIS.DAT', 'COLIS.DAT')]) + [('EXTRA.DAT', 'EXTRA.DAT')] + [(a, a) for a in mundo]
tam = {n: len(cnf) if f is None else os.path.getsize(os.path.join(pasta, f)) for n, f in arq}
def pasta_raiz(L, tr):
    regs = [registro(b'\0', RAIZ, tr, True), registro(b'\1', RAIZ, tr, True)] + [registro(n.encode() + b';1', L.get(n, 0), tam[n]) for n in sorted(tam)]
    out = b''
    for r in regs:
        if len(out) % 2048 + len(r) > 2048: out += bytes(-len(out) % 2048)
        out += r
    return out + bytes(-len(out) % 2048)
tr = len(pasta_raiz({}, 0)); lba = RAIZ + tr // 2048 + 32; L = {}
for n, f in arq: L[n] = lba; lba += (tam[n] + 2047) // 2048
total = (lba + 150 + 15) // 16 * 16
if total * 2048 > 4700372992: sys.exit(f'nao cabe num DVD de 4,7 GB: {total * 2048 / 1e9:.2f} GB')
raiz = pasta_raiz(L, tr); c = lambda s, n: s.encode().ljust(n)
pvd = b'\1CD001\1\0' + c('PLAYSTATION', 32) + c('LIBERTYPS2', 32) + bytes(8) + dois(total) + bytes(32) + dois16(1) + dois16(1) + dois16(2048) + dois(10) + struct.pack('<2I', TAB[0], 0) + struct.pack('>2I', TAB[1], 0) + registro(b'\0', RAIZ, tr, True, False) + c('LIBERTYPS2', 128) + c('', 128) + c('', 128) + c('PLAYSTATION', 128) + c('', 111) + (b'2026121600000000\0') * 2 + (b'0' * 16 + b'\0') * 2 + b'\1\0'
tab = lambda f: b'\1\0' + struct.pack(f + 'I', RAIZ) + struct.pack(f + 'H', 1) + b'\0\0'
with open(saida, 'wb') as o:
    for s, d in ((16, pvd), (17, b'\xffCD001\1'), (18, b'\0BEA01\1'), (19, b'\0NSR02\1'), (20, b'\0TEA01\1'), (TAB[0], tab('<')), (TAB[1], tab('>')), (RAIZ, raiz)): o.seek(s * 2048); o.write(d)
    for n, f in arq:
        o.seek(L[n] * 2048)
        if f is None: o.write(cnf); continue
        with open(os.path.join(pasta, f), 'rb') as g: shutil.copyfileobj(g, o, 1 << 22)
    o.truncate(total * 2048)
print(f'{os.path.basename(saida)}: {len(arq)} arquivos, {total * 2048 / 2**30:.2f} GiB ({total * 2048 / 1e9:.2f} GB)')
os.remove(pak)

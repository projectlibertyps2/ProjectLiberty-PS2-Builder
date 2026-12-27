"""Monta o ISO de DVD (ISO 9660) com MAPA.ELF, MUNDO.IDX e MUNDOn.DAT. Uso: iso.py <pasta> <saida.iso>
Arranjo de um DVD de PS2: marcas BEA01/NSR02/TEA01 nos setores 18 a 20, tabelas em 257 e 258, pasta principal em 261, arquivos a partir de 300."""
import os, shutil, struct, sys
TAB, RAIZ, INI = (257, 258), 261, 300
def dois(v): return struct.pack('<I', v) + struct.pack('>I', v)
def dois16(v): return struct.pack('<H', v) + struct.pack('>H', v)
DATA = bytes([126, 12, 16, 0, 0, 0, 0])
def registro(nome, lba, tam, pasta=False, xa=True):
    n = 33 + len(nome) + (len(nome) % 2 == 0); r = (bytes([0, 0]) + dois(lba) + dois(tam) + DATA + bytes([2 if pasta else 0, 0, 0]) + dois16(1) + bytes([len(nome)]) + nome).ljust(n, b'\0') + bytes(14 if xa else 0); return bytes([len(r)]) + r[1:]
def monta(pasta, saida):
    # as partes MUNDOn.DAT ficam coladas no disco: o programa usa um setor continuo
    open(os.path.join(pasta, 'SYSTEM.CNF'), 'wb').write(b'BOOT2 = cdrom0:\\LCRD_000.01;1\r\nVER = 1.00\r\nVMODE = NTSC\r\n'); tem = os.listdir(pasta); arq = ['SYSTEM.CNF', 'MAPA.ELF', 'MUNDO.IDX'] + [a for a in ('TESTE.TXT',) if a in tem] + sorted(a for a in tem if a.startswith('MUNDO') and a.endswith('.DAT')); lba, L = INI, {}
    for a in arq: t = os.path.getsize(os.path.join(pasta, a)); L[a] = (lba, t); lba += (t + 2047) // 2048
    total = (lba + 150 + 15) // 16 * 16; assert total * 2048 <= 4700372992, f'nao cabe num DVD: {total * 2048 / 1e9:.2f} GB'
    # o ELF entra como LCRD_000.01: o OPL exige nome no formato XXXX_000.00
    fs = b''.join(registro(n.encode() + b';1', *L[a]) for n, a in sorted(('LCRD_000.01' if a == 'MAPA.ELF' else a, a) for a in arq)); tr = len(fs) + 2 * 48; raiz = registro(b'\0', RAIZ, tr, True) + registro(b'\1', RAIZ, tr, True) + fs; assert len(raiz) == tr and tr <= 2048; c = lambda s, n: s.encode().ljust(n)
    pvd = b'\1CD001\1\0' + c('PLAYSTATION', 32) + c('LCREDUX', 32) + bytes(8) + dois(total) + bytes(32) + dois16(1) + dois16(1) + dois16(2048) + dois(10) + struct.pack('<2I', TAB[0], 0) + struct.pack('>2I', TAB[1], 0) + registro(b'\0', RAIZ, tr, True, False) + c('LCREDUX', 128) + c('', 128) + c('', 128) + c('PLAYSTATION', 128) + c('', 111) + (b'2026121600000000\0') * 2 + (b'0' * 16 + b'\0') * 2 + b'\1\0'
    tab = lambda f: b'\1\0' + struct.pack(f + 'I', RAIZ) + struct.pack(f + 'H', 1) + b'\0\0'
    with open(saida, 'wb') as f:
        for s, d in ((16, pvd), (17, b'\xffCD001\1'), (18, b'\0BEA01\1'), (19, b'\0NSR02\1'), (20, b'\0TEA01\1'), (TAB[0], tab('<')), (TAB[1], tab('>')), (RAIZ, raiz)): f.seek(s * 2048); f.write(d.ljust(2048, b'\0'))
        for a in arq:
            f.seek(L[a][0] * 2048)
            with open(os.path.join(pasta, a), 'rb') as g: shutil.copyfileobj(g, f, 1 << 22)
        f.truncate(total * 2048)
    print(os.path.basename(saida), f'{total * 2048 / 1e6:.0f} MB')
if __name__ == '__main__': monta(*sys.argv[1:3])

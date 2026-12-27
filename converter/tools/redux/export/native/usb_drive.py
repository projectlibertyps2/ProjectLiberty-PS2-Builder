"""Pasta pronta para o pendrive: MAPA.ELF, MUNDO.IDX e o mapa em pedacos de 64 MB (M000.DAT...).
Uso: usb_drive.py <pasta do exporta> <pasta LIBERTY> [imagem.img]   (a imagem FAT32 serve so para testar no PCSX2)"""
import glob, os, shutil, struct, sys
PED, MB = 64 << 20, 1 << 20
def separa(orig, dest):
    os.makedirs(dest, exist_ok=True); n = 0; g = None; falta = 0
    for a in ('MAPA.ELF', 'MUNDO.IDX'): shutil.copyfile(os.path.join(orig, a), os.path.join(dest, a))
    for a in sorted(glob.glob(os.path.join(orig, 'MUNDO[0-9].DAT'))):
        with open(a, 'rb') as f:
            while b := f.read(min(MB, falta or MB)):
                if not falta: g and g.close(); g = open(os.path.join(dest, f'M{n:03d}.DAT'), 'wb'); n += 1; falta = PED
                g.write(b); falta -= len(b)
    g.close(); return n
def imagem(pasta, saida):
    """FAT32 com MBR e blocos de 32 KB, com a pasta LIBERTY dentro."""
    arq = sorted(os.listdir(pasta)); cl = 32768; ini = 2048; res = 32; tam = [os.path.getsize(os.path.join(pasta, a)) for a in arq]; nc = max(66000, 2 + sum((t + cl - 1) // cl for t in tam) + 64)
    sf = ((nc + 2) * 4 + 511) // 512; tot = res + 2 * sf + nc * 64; fat = [0x0FFFFFF8, 0x0FFFFFFF, 0x0FFFFFFF, 0x0FFFFFFF]; pos = []
    for t in tam: k = (t + cl - 1) // cl; a = len(fat); pos.append(a); fat += list(range(a + 1, a + k)) + [0x0FFFFFFF]
    ent = lambda n, at, c, t: n + bytes([at]) + bytes(8) + struct.pack('<HIHI', c >> 16, 0, c & 65535, t); nome = lambda a: (a.split('.')[0].ljust(8) + a.split('.')[1].ljust(3)).encode()
    bs = bytearray(512); bs[:90] = b'\xEB\x58\x90MSDOS5.0' + struct.pack('<HBHBHHBHHHII', 512, 64, res, 2, 0, 0, 0xF8, 0, 63, 255, ini, tot) + struct.pack('<IHHIHH', sf, 0, 0, 2, 1, 6) + bytes(12) + b'\x80\0\x29' + b'1234' + b'PENDRIVE   FAT32   '; bs[510:] = b'\x55\xAA'
    mbr = bytearray(512); mbr[446:462] = b'\0\xFE\xFF\xFF\x0C\xFE\xFF\xFF' + struct.pack('<II', ini, tot); mbr[510:] = b'\x55\xAA'; fs = bytearray(512); fs[:4] = b'RRaA'; fs[484:496] = b'rrAa' + b'\xff' * 8; fs[510:] = b'\x55\xAA'
    dados = lambda c: (ini + res + 2 * sf + (c - 2) * 64) * 512
    with open(saida, 'wb') as f:
        for s, b in ((0, mbr), (ini, bs), (ini + 1, fs), (ini + 6, bs)): f.seek(s * 512); f.write(b)
        for k in (0, 1): f.seek((ini + res + k * sf) * 512); f.write(struct.pack(f'<{len(fat)}I', *fat))
        f.seek(dados(2)); f.write(ent(b'LIBERTY    ', 16, 3, 0)); f.seek(dados(3)); f.write(ent(b'.          ', 16, 3, 0) + ent(b'..         ', 16, 0, 0) + b''.join(ent(nome(a), 32, c, t) for a, c, t in zip(arq, pos, tam)))
        for a, c in zip(arq, pos):
            f.seek(dados(c))
            with open(os.path.join(pasta, a), 'rb') as g: shutil.copyfileobj(g, f, 1 << 22)
        f.truncate((ini + tot) * 512)
if __name__ == '__main__':
    print(separa(*sys.argv[1:3]), 'pedacos')
    if len(sys.argv) > 3: imagem(*sys.argv[2:4]); print('imagem', os.path.getsize(sys.argv[3]) // MB, 'MB')

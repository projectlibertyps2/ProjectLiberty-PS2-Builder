"""Corpos com o mesmo esqueleto dividem as animacoes: o *A.DAT repetido (ou com diferenca so de milimetros) vira um bilhete de 32 bytes "IGUAL" + nome do original.
Uso: merge_duplicates.py <pasta>"""
import glob, os, struct, sys, numpy as np
donos = []; antes = depois = 0
for grupo in (['PED%d' % i for i in range(50)] + ['ROMAN', 'JACOB'], ['GANG%d' % i for i in range(8)] + ['COP', 'COP1', 'COP2'], ['FUNC%d' % i for i in range(16)]):
    for n in grupo:
        f = os.path.join(sys.argv[1], n + 'A.DAT')
        if not os.path.exists(f): continue
        d = open(f, 'rb').read(); antes += len(d)
        if d[:5] == b'IGUAL': depois += len(d); continue
        nc, nb = struct.unpack_from('<2I', d); ini = 8 + 32 * nc; par = None
        for outro, e in donos:
            if len(e) != len(d) or e[:ini] != d[:ini]: continue
            passo = nb * 8 + 24; cp_ = open(f[:-5] + '.DAT', 'rb').read(); nm_ = [cp_[16 + 104 * j + 80:16 + 104 * (j + 1)].split(b'\0')[0] for j in range(nb)]; ord_ = lambda x: [x_[16 + 104 * j + 80:16 + 104 * (j + 1)].split(b'\0')[0] for x_ in [open(os.path.join(sys.argv[1], x[:-5] + '.DAT'), 'rb').read()] for j in range(nb)]
            if nm_ != ord_(outro): continue
            fica = np.repeat([not n_.startswith(b'Extra') for n_ in nm_], 4)  # cabelo e chapeu: o motor usa o encaixe do proprio corpo
            a, b = (np.frombuffer(x, 'u1', offset=ini)[:(len(x) - ini) // passo * passo].reshape(-1, passo) for x in (d, e))
            q = np.abs(a[:, :nb * 8].copy().view('<i2').astype(int) - b[:, :nb * 8].copy().view('<i2'))[:, fica].max(); p = np.abs(a[:, nb * 8:].copy().view('<f4') - b[:, nb * 8:].copy().view('<f4')).max()
            if q < 300 and p < .025: par = outro; break
            print(f'  {n}A parecido com {outro}, mas difere: giro {q}, posicao {p:.3f} m')
        if par: d = b'IGUAL'.ljust(16, b'\0') + par.encode().ljust(16, b'\0'); open(f, 'wb').write(d)
        else: donos.append((n + 'A.DAT', d))
        depois += len(d)
print(f'animacoes de pessoas: {antes // 1024} KB -> {depois // 1024} KB')

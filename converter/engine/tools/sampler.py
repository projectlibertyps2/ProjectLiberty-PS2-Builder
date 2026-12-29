"""Le host:amostra.bin (build.ps1 -Def AMOSTRA) e mostra onde a EE gasta o tempo, por funcao: python sampler.py LIBERTY.ELF a.bin [b.bin ...] [-n 40]"""
import sys, struct, subprocess, bisect, os
a = sys.argv[1:]; N = 40
if '-n' in a: i = a.index('-n'); N = int(a[i + 1]); del a[i:i + 2]
nm = os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../builds/ps2dev/ee/bin/mips64r5900el-ps2-elf-nm.exe')
s = sorted((int(l.split()[0], 16), l.split()[2]) for l in subprocess.run([nm, a[0]], capture_output=True, text=True).stdout.splitlines() if len(l.split()) == 3 and l.split()[1] in 'tT')
e = [x[0] for x in s]; T = {}; L = {}; qT = qL = nT = nL = 0
for f in a[1:]:
    d = open(f, 'rb').read(); b, n, t, l, qt, ql, p, _ = struct.unpack_from('<8I', d); qT += qt; qL += ql; nT += t; nL += l
    for D, o in ((T, 32), (L, 32 + n * 2)):
        for k, v in enumerate(struct.unpack_from('<%dH' % n, d, o)):
            if v: i = bisect.bisect_right(e, b + (k << p) + (1 << p) // 2) - 1; g = s[i][1] if i >= 0 else '?'; D[g] = D.get(g, 0) + v
ms = 1933 / 9216.0  # um tique
print('quadros %d (%.1f ms), lentos %d (%.1f ms); fora do codigo (nucleo do sistema): %.1f%%' % (qT, nT * ms / qT, qL, nL * ms / max(qL, 1), 100 - 100 * sum(T.values()) / nT))
print('%-28s %10s %10s' % ('funcao', 'ms/quadro', 'ms/lento'))
for g, v in sorted(T.items(), key=lambda x: -max(x[1] / qT, L.get(x[0], 0) / max(qL, 1)))[:N]: print('%-28s %10.2f %10.2f' % (g, v * ms / qT, L.get(g, 0) * ms / max(qL, 1)))

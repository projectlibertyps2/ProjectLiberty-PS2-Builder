// LZ4 em bloco com escolha otima dos trechos (o formato e o mesmo; o jogo descompacta igual, so ha menos bytes para ler do disco).
// Fala com o Python por stdin/stdout: pedido {int32 tamanho, bytes}, resposta {int32 tamanho, bytes}. Tamanho 0 encerra.
using System; using System.IO;
static class Aperta {
    const int HB = 16, JAN = 65535, MIN = 4, FUNDO = 192, BOM = 512;
    static int[] cab = new int[1 << HB], ant = new int[1 << 20], mL = new int[1 << 20], mO = new int[1 << 20], pr = new int[1 << 20], esc = new int[1 << 20];
    static int Ext(int v) { return v < 15 ? 0 : (v - 15) / 255 + 1; }
    // pena: quantos bytes vale evitar uma sequencia a mais (cada uma custa tempo na descompactacao), em 1/8 de byte
    public static byte[] Comprime(byte[] b, int n, int pena) {
        if (ant.Length < n + 1) { int t = n + 4096; ant = new int[t]; mL = new int[t]; mO = new int[t]; pr = new int[t]; esc = new int[t]; }
        for (int i = 0; i < cab.Length; i++) cab[i] = -1;
        int lim = n - 12, fim = n - 5;
        for (int i = 0; i < n; i++) { mL[i] = 0; if (i > lim) continue;
            uint v = (uint)(b[i] | b[i + 1] << 8 | b[i + 2] << 16 | b[i + 3] << 24); int h = (int)(v * 2654435761u >> (32 - HB)), c = cab[h], best = 3, bo = 0, k = 0; ant[i] = c; cab[h] = i;
            if (i > 0 && mL[i - 1] > BOM) { mL[i] = mL[i - 1] - 1; mO[i] = mO[i - 1]; continue; }
            while (c >= 0 && i - c <= JAN && k++ < FUNDO) { if (i + best < fim && b[c + best] == b[i + best]) { int l = 0, m = fim - i; while (l < m && b[c + l] == b[i + l]) l++; if (l > best) { best = l; bo = i - c; if (l > BOM) break; } } c = ant[c]; }
            if (bo > 0) { mL[i] = best; mO[i] = bo; } }
        // de tras para a frente: o menor custo (em 1/8 de byte) para gravar de i ate o fim
        pr[n] = 0; int seq = 24 + pena;
        for (int i = n - 1; i >= 0; i--) { int c = pr[i + 1] + 8, e = 0;
            if (mL[i] >= MIN) { int L = mL[i], a = L > 80 ? L - 24 : MIN; for (int l = L; l >= MIN; l--) { if (l < a && l > 40) { l = 40; a = MIN; } int q = seq + Ext(l - 4) * 8 + pr[i + l]; if (q < c) { c = q; e = l; } } }
            pr[i] = c; esc[i] = e; }
        var o = new MemoryStream(n); int p = 0, lit = 0;
        while (p < n) { if (esc[p] == 0) { p++; continue; } Emite(o, b, lit, p, mO[p], esc[p]); p += esc[p]; lit = p; }
        Emite(o, b, lit, n, 0, 0); return o.ToArray();
    }
    static void Emite(MemoryStream o, byte[] b, int a, int z, int off, int m) {
        int l = z - a, ml = m > 0 ? m - 4 : 0; o.WriteByte((byte)(Math.Min(l, 15) << 4 | (m > 0 ? Math.Min(ml, 15) : 0)));
        if (l >= 15) { int r = l - 15; while (r >= 255) { o.WriteByte(255); r -= 255; } o.WriteByte((byte)r); }
        o.Write(b, a, l); if (m == 0) return; o.WriteByte((byte)off); o.WriteByte((byte)(off >> 8));
        if (ml >= 15) { int r = ml - 15; while (r >= 255) { o.WriteByte(255); r -= 255; } o.WriteByte((byte)r); }
    }
    static bool Le(Stream s, byte[] b, int n) { int p = 0; while (p < n) { int k = s.Read(b, p, n - p); if (k <= 0) return false; p += k; } return true; }
    static int Main(string[] a) {
        int pena = a.Length > 0 ? int.Parse(a[0]) : 4; Stream e = Console.OpenStandardInput(), s = Console.OpenStandardOutput(); byte[] t = new byte[4], b = new byte[1 << 20];
        while (Le(e, t, 4)) { int n = BitConverter.ToInt32(t, 0); if (n == 0) break;
            if (n < 0) { // malha em tiras (tristrips.cs): {-tamanho, partes, escala y (float), quantos apagados, os lugares deles, confere} e a malha
                n = -n; var c = new byte[16]; if (!Le(e, c, 16)) return 1; int na = BitConverter.ToInt32(c, 8), nl; var ap = new System.Collections.Generic.HashSet<int>(); var q = new byte[na * 4]; if (!Le(e, q, na * 4)) return 1; for (int i = 0; i < na; i++) ap.Add(BitConverter.ToInt32(q, i * 4));
                var g = new byte[n]; if (!Le(e, g, n)) return 1; int np = BitConverter.ToInt32(c, 0); var m = Tiras.Faz(g, np, BitConverter.ToSingle(c, 4), ap, out nl); int ok = BitConverter.ToInt32(c, 12) == 0 || Tiras.Confere(g, m, np, ap) ? 1 : 0;
                s.Write(BitConverter.GetBytes(m.Length), 0, 4); s.Write(BitConverter.GetBytes(nl), 0, 4); s.Write(BitConverter.GetBytes(ok), 0, 4); s.Write(m, 0, m.Length); s.Flush(); continue; }
            if (b.Length < n) b = new byte[n + 65536]; if (!Le(e, b, n)) return 1; byte[] r = Comprime(b, n, pena); s.Write(BitConverter.GetBytes(r.Length), 0, 4); s.Write(r, 0, r.Length); s.Flush(); }
        if (a.Length > 1) Console.Error.WriteLine("tri {0} (fora {1}) vert {2} -> {3} lotes {4} -> {5} raio medio {6:F2} -> {7:F2} m", Tiras.nTri, Tiras.nMorto, Tiras.nVa, Tiras.nVd, Tiras.nLa, Tiras.nLd, Tiras.rA / Tiras.nLa, Tiras.rD / Tiras.nLd);
        return 0;
    }
}

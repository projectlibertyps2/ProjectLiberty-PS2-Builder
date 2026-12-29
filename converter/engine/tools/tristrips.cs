// Malhas do mapa em tiras de triangulos (r81): vizinhos repetem 1 vertice em vez de 3. Mesmos vertices, mesmos triangulos, menos bytes.
// Entrada: a malha do MZ (partes, lotes, vertices, tabela das 4 celulas) e a lista de triangulos que o motor ja apagava (APAGA.DAT), que saem de vez.
// Parte em tira tem o bit 0x8000 em fl. No w da posicao: 2048 = o triangulo que termina neste vertice nao se desenha; + 8192 = o sentido das faces inverte daqui em diante.
// Uma tira so junta triangulos do mesmo plano, porque a luz do sol e calculada por face (world/luzdia.c).
using System; using System.Collections.Generic; using System.IO;
static class Tiras {
    public const int MAXV = 78, TIRA = 0x8000, PULA = 2048, VIRA = 8192;
    struct V : IEquatable<V> { public short x, y, z, u, v; public ushort a, b; public bool Equals(V o) { return x == o.x && y == o.y && z == o.z && u == o.u && v == o.v && a == o.a && b == o.b; } public override int GetHashCode() { return x * 73856093 ^ y * 19349663 ^ z * 83492791 ^ u * 2971 ^ v * 6101 ^ a * 31 ^ b * 131; } }
    class Tri { public int a, b, c; public float nx, ny, nz; public bool usado; public int vez; }
    static ushort U16(byte[] g, int o) { return (ushort)(g[o] | g[o + 1] << 8); } static short S16(byte[] g, int o) { return (short)(g[o] | g[o + 1] << 8); }
    static int A16(int n) { return (n + 15) & ~15; }
    static long Ar(int a, int b) { return a < b ? (long)a << 32 | (uint)b : (long)b << 32 | (uint)a; }
    struct It { public int v, w; public It(int a, int b) { v = a; w = b; } }
    public static long nTri, nVa, nVd, nLa, nLd, nMorto; public static double rA, rD;
    public static byte[] Faz(byte[] g, int np, float ey, HashSet<int> fora, out int nlSai) {
        int nl = 0; for (int i = 0; i < np; i++) nl = Math.Max(nl, BitConverter.ToInt32(g, 16 * i + 4) + BitConverter.ToInt32(g, 16 * i + 8));
        var partes = new MemoryStream(); var lotes = new List<List<KeyValuePair<V, int>>>(); int bl = 16 * np;
        for (int i = 0; i < np; i++) {
            ushort tex = U16(g, 16 * i), fl = U16(g, 16 * i + 2); int ini = BitConverter.ToInt32(g, 16 * i + 4), n = BitConverter.ToInt32(g, 16 * i + 8);
            var id = new Dictionary<V, int>(); var vs = new List<V>(); var T = new List<Tri>(); bool plano = (fl & 6) == 0;
            for (int l = ini; l < ini + n; l++) { int q = bl + 32 * l, off = BitConverter.ToInt32(g, q + 24), nv = BitConverter.ToInt32(g, q + 28), pu = off + A16(nv * 8), pa = pu + A16(nv * 4), pb = pa + A16(nv * 2); nLa++; nVa += nv; rA += Raio(g, q);
                for (int s = 0; s + 2 < nv; s += 3) { nTri++; if (fora != null && fora.Contains(off + s * 8)) { nMorto++; continue; } int[] k = new int[3];
                    for (int j = 0; j < 3; j++) { V v; int o = off + (s + j) * 8; v.x = S16(g, o); v.y = S16(g, o + 2); v.z = S16(g, o + 4); o = pu + (s + j) * 4; v.u = S16(g, o); v.v = S16(g, o + 2); v.a = U16(g, pa + (s + j) * 2); v.b = U16(g, pb + (s + j) * 2); if (!id.TryGetValue(v, out k[j])) { k[j] = vs.Count; id[v] = k[j]; vs.Add(v); } }
                    V A = vs[k[0]], B = vs[k[1]], C = vs[k[2]]; long ax = B.x - A.x, ay = B.y - A.y, az = B.z - A.z, bx = C.x - A.x, by = C.y - A.y, bz = C.z - A.z, cx = ay * bz - az * by, cy = az * bx - ax * bz, cz = ax * by - ay * bx;
                    if (cx == 0 && cy == 0 && cz == 0) { nMorto++; continue; } // sem area: nao desenha nada
                    var t = new Tri { a = k[0], b = k[1], c = k[2] }; double X = cx / (double)ey / 512, Y = cy / 512.0 / 512, Z = cz / (double)ey / 512, m = 1 / Math.Sqrt(X * X + Y * Y + Z * Z); t.nx = (float)(X * m); t.ny = (float)(Y * m); t.nz = (float)(Z * m); T.Add(t); } }
            var sai = Fitas(T, vs, plano); int nTira = 0; foreach (var f in sai) nTira += f.Count; int a0 = lotes.Count; bool tira = nTira < T.Count * 3 * .95;
            if (tira) Junta(sai, vs, lotes); else for (int s = 0; s < T.Count; s += 26) { var L = new List<KeyValuePair<V, int>>(); for (int j = s; j < Math.Min(s + 26, T.Count); j++) { L.Add(new KeyValuePair<V, int>(vs[T[j].a], 0)); L.Add(new KeyValuePair<V, int>(vs[T[j].b], 0)); L.Add(new KeyValuePair<V, int>(vs[T[j].c], 0)); } lotes.Add(L); }
            partes.Write(BitConverter.GetBytes(tex), 0, 2); partes.Write(BitConverter.GetBytes((ushort)(fl | (tira ? TIRA : 0))), 0, 2); partes.Write(BitConverter.GetBytes(a0), 0, 4); partes.Write(BitConverter.GetBytes(lotes.Count - a0), 0, 4); partes.Write(g, 16 * i + 12, 4);
        }
        var o_ = new MemoryStream(); var P = partes.ToArray(); o_.Write(P, 0, P.Length); int pos = 16 * np + 32 * lotes.Count; var cab = new BinaryWriter(o_); var dados = new MemoryStream(); var w_ = new BinaryWriter(dados);
        foreach (var L in lotes) { int[] a = { 32767, 32767, 32767 }, b = { -32768, -32768, -32768 }; foreach (var e in L) { int[] c = { e.Key.x, e.Key.y, e.Key.z }; for (int j = 0; j < 3; j++) { a[j] = Math.Min(a[j], c[j]); b[j] = Math.Max(b[j], c[j]); } }
            for (int j = 0; j < 3; j++) cab.Write((a[j] + b[j]) * .5f); for (int j = 0; j < 3; j++) cab.Write((b[j] - a[j]) * .5f); cab.Write(pos + (int)dados.Length); cab.Write(L.Count); nLd++; nVd += L.Count; { double x = b[0] - a[0], y = (b[1] - a[1]) * (512 / ey), z = b[2] - a[2]; rD += Math.Sqrt(x * x + y * y + z * z) / 1024; }
            foreach (var e in L) { w_.Write(e.Key.x); w_.Write(e.Key.y); w_.Write(e.Key.z); w_.Write((short)e.Value); } Z16(w_, dados); foreach (var e in L) { w_.Write(e.Key.u); w_.Write(e.Key.v); } Z16(w_, dados); foreach (var e in L) w_.Write(e.Key.a); Z16(w_, dados); foreach (var e in L) w_.Write(e.Key.b); Z16(w_, dados); }
        dados.WriteTo(o_); o_.Write(g, g.Length - 16, 16); nlSai = lotes.Count; return o_.ToArray();
    }
    static double Raio(byte[] g, int q) { double x = BitConverter.ToSingle(g, q + 12), y = BitConverter.ToSingle(g, q + 16) * 4, z = BitConverter.ToSingle(g, q + 20); return Math.Sqrt(x * x + y * y + z * z) / 512; }
    static void Z16(BinaryWriter w, MemoryStream m) { while ((m.Length & 15) != 0) w.Write((byte)0); }
    // o vertice que falta para o triangulo t pela aresta a-b; -1 se a aresta nao e dele. dir: 1 se t percorre a->b
    static int Falta(Tri t, int a, int b, out int dir) { dir = 1; if (t.a == a && t.b == b) return t.c; if (t.b == a && t.c == b) return t.a; if (t.c == a && t.a == b) return t.b; dir = 0; if (t.a == b && t.b == a) return t.c; if (t.b == b && t.c == a) return t.a; if (t.c == b && t.a == a) return t.b; return -1; }
    static int vezN = 1;
    static List<List<It>> Fitas(List<Tri> T, List<V> vs, bool plano) {
        var E = new Dictionary<long, List<int>>(); var R = new List<List<It>>();
        for (int i = 0; i < T.Count; i++) foreach (long e in new[] { Ar(T[i].a, T[i].b), Ar(T[i].b, T[i].c), Ar(T[i].c, T[i].a) }) { List<int> l; if (!E.TryGetValue(e, out l)) E[e] = l = new List<int>(2); if (l.Count == 0 || l[l.Count - 1] != i) l.Add(i); }
        Func<Tri, Tri, bool> casa = (p, q) => !plano || p.nx * q.nx + p.ny * q.ny + p.nz * q.nz > .9985f; // 3 graus
        Func<int, int> grau = i => { int n = 0; var t = T[i]; foreach (long e in new[] { Ar(t.a, t.b), Ar(t.b, t.c), Ar(t.c, t.a) }) foreach (int j in E[e]) if (j != i && !T[j].usado && casa(t, T[j])) { n++; break; } return n; };
        var ord = new int[T.Count]; var ch = new long[T.Count]; for (int i = 0; i < ord.Length; i++) { ord[i] = i; ch[i] = (long)grau(i) << 32 | (uint)i; } Array.Sort(ch, ord); var fila = new Queue<int>(ord);
        while (fila.Count > 0) { int i = fila.Dequeue(); if (T[i].usado) continue; List<It> me = null; List<int> mu = null; double mq = 0; var t = T[i]; int[] c = { t.a, t.b, t.c };
            for (int r = 0; r < 6; r++) { int a = c[r % 3], b = c[(r + (r < 3 ? 1 : 2)) % 3], d = c[(r + (r < 3 ? 2 : 1)) % 3]; List<int> us; var s = Anda(T, E, i, a, b, d, r < 3 ? 1 : 0, casa, out us); double q = us.Count / (double)(s.Count + 1); if (me == null || q > mq + 1e-9) { me = s; mu = us; mq = q; } }
            foreach (int j in mu) T[j].usado = true; R.Add(me); prim[me] = Min(mu); }
        R.Sort((p, q) => prim[p].CompareTo(prim[q])); prim.Clear(); return R; }
    static Dictionary<List<It>, int> prim = new Dictionary<List<It>, int>(); static int Min(List<int> l) { int m = l[0]; foreach (int x in l) if (x < m) m = x; return m; }
    // w do It: 0 desenha, 1 nao desenha, 3 nao desenha e o sentido inverte. cedo: a aresta seguinte tambem pode ser a de tras, com um vertice repetido
    static List<It> Anda(List<Tri> T, Dictionary<long, List<int>> E, int i, int a, int b, int d, int dir, Func<Tri, Tri, bool> casa, out List<int> us) {
        int vez = ++vezN; var s = new List<It>(); us = new List<int> { i }; T[i].vez = vez; // sentido: no indice k da tira a face (k-2, k-1, k) e direta quando 'g' vale 1 depois de contar k
        int g = 0; s.Add(new It(a, 1)); g ^= 1; s.Add(new It(b, 1)); g ^= 1; g ^= 1; // g no terceiro vertice = 1 (3 trocas)
        if (g != dir) { s[0] = new It(a, 3); g ^= 1; } s.Add(new It(d, 0)); int p = a; a = b; b = d;
        while (s.Count < MAXV) { int f = -1, w = -1, k = 0; g ^= 1; List<int> l; if (E.TryGetValue(Ar(a, b), out l)) foreach (int j in l) if (!T[j].usado && T[j].vez != vez && casa(T[i], T[j])) { w = Falta(T[j], a, b, out k); if (w >= 0 && k == g) { f = j; break; } }
            if (f >= 0) { T[f].vez = vez; us.Add(f); s.Add(new It(w, 0)); p = a; a = b; b = w; continue; }
            if (s.Count + 2 > MAXV) break; // troca: repete p sem desenhar; a aresta passa a ser b-p
            if (E.TryGetValue(Ar(b, p), out l)) foreach (int j in l) if (!T[j].usado && T[j].vez != vez && casa(T[i], T[j])) { w = Falta(T[j], b, p, out k); if (w >= 0) { f = j; break; } }
            if (f < 0) break; g ^= 1; bool vira = k != g; if (vira) g ^= 1; s.Add(new It(p, vira ? 3 : 1)); s.Add(new It(w, 0)); T[f].vez = vez; us.Add(f); int b0 = b; a = p; b = w; p = b0; }
        return s; }
    // enche os lotes de 78 vertices; o sentido e contado do comeco do lote, entao a primeira ponta de cada tira acerta a conta
    static void Junta(List<List<It>> F, List<V> vs, List<List<KeyValuePair<V, int>>> lotes) {
        var usada = new bool[F.Count]; int falta = F.Count, ini = 0;
        while (falta > 0) { var L = new List<KeyValuePair<V, int>>(); int olha = 0; while (usada[ini]) ini++;
            for (int i = ini; i < F.Count && olha < 12 && L.Count < MAXV - 2; i++) { if (usada[i]) continue; if (L.Count + F[i].Count > MAXV) { olha++; continue; } usada[i] = true; falta--; int par = L.Count & 1, vir = 0;
                foreach (var e in L) vir ^= (e.Value & VIRA) != 0 ? 1 : 0; // estado ate aqui
                for (int j = 0; j < F[i].Count; j++) { int w = F[i][j].w == 0 ? 0 : F[i][j].w == 1 ? PULA : PULA | VIRA; if (j == 0 && (par ^ vir) != 0) w ^= VIRA; L.Add(new KeyValuePair<V, int>(vs[F[i][j].v], w)); } }
            lotes.Add(L); } }
    // confere: os triangulos da malha nova, com sentido, sao os mesmos da velha menos os apagados e os sem area
    static void Soma(byte[] g, int np, HashSet<int> fora, Dictionary<string, int> D, int s0) { int bl = 16 * np; for (int i = 0; i < np; i++) { int tex = U16(g, 16 * i), fl = U16(g, 16 * i + 2), ini = BitConverter.ToInt32(g, 16 * i + 4), n = BitConverter.ToInt32(g, 16 * i + 8); bool tira = (fl & TIRA) != 0;
            for (int l = ini; l < ini + n; l++) { int q = bl + 32 * l, off = BitConverter.ToInt32(g, q + 24), nv = BitConverter.ToInt32(g, q + 28), pu = off + A16(nv * 8), pa = pu + A16(nv * 4), pb = pa + A16(nv * 2), gi = 0;
                for (int j = 0; j < 3; j++) { float c = BitConverter.ToSingle(g, q + 4 * j), m = BitConverter.ToSingle(g, q + 12 + 4 * j); for (int s = 0; s < nv; s++) { int x = S16(g, off + s * 8 + 2 * j); if (s0 < 0 && (x < c - m - .01f || x > c + m + .01f)) throw new Exception("caixa do lote"); } } if (s0 < 0 && nv > MAXV) throw new Exception("lote grande");
                for (int s = tira ? 0 : 2; s < nv; s += tira ? 1 : 3) { int w = S16(g, off + s * 8 + 6); if (tira) { gi ^= 1; if ((w & VIRA) != 0) gi ^= 1; if (w != 0) continue; if (s < 2) throw new Exception("tira comeca desenhando"); } else if (fora != null && fora.Contains(off + (s - 2) * 8)) continue;
                    var k = new string[3]; for (int j = 0; j < 3; j++) { int e = s - 2 + j; k[j] = BitConverter.ToString(g, off + e * 8, 6) + BitConverter.ToString(g, pu + e * 4, 4) + BitConverter.ToString(g, pa + e * 2, 2) + BitConverter.ToString(g, pb + e * 2, 2); }
                    { int o = off + (s - 2) * 8; long ax = S16(g, o + 8) - S16(g, o), ay = S16(g, o + 10) - S16(g, o + 2), az = S16(g, o + 12) - S16(g, o + 4), bx = S16(g, o + 16) - S16(g, o), by = S16(g, o + 18) - S16(g, o + 2), bz = S16(g, o + 20) - S16(g, o + 4); if (ay * bz == az * by && az * bx == ax * bz && ax * by == ay * bx) continue; }
                    if (tira && gi == 0) { var t = k[0]; k[0] = k[1]; k[1] = t; } int me = string.CompareOrdinal(k[0], k[1]) <= 0 ? (string.CompareOrdinal(k[0], k[2]) <= 0 ? 0 : 2) : string.CompareOrdinal(k[1], k[2]) <= 0 ? 1 : 2;
                    string ch = i + ":" + tex + ":" + (fl & 0x7FFF) + ":" + k[me] + k[(me + 1) % 3] + k[(me + 2) % 3]; int v; D.TryGetValue(ch, out v); D[ch] = v + s0; } } } }
    public static bool Confere(byte[] a, byte[] b, int np, HashSet<int> fora) { var D = new Dictionary<string, int>(); Soma(a, np, fora, D, 1); Soma(b, np, null, D, -1); foreach (var v in D.Values) if (v != 0) return false; for (int i = 1; i <= 16; i++) if (a[a.Length - i] != b[b.Length - i]) return false; return true; }
}

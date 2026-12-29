// Project Liberty Builder: builds the PS2 ISO from the user's own PC copy of GTA IV. No game file ships with it.
// The converter (Python tools) and the PS2 engine are embedded and unpacked to <output>\work\builder; the job itself is run by engine/tools/build.py.
// No window: ProjectLibertyBuilder.exe --auto "<GTA IV folder>" "<output folder>" [extra build.py options]
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.IO;
using System.IO.Compression;
using System.Linq;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Text;
using System.Text.RegularExpressions;
using System.Windows.Forms;
using Microsoft.Win32;

[assembly: AssemblyTitle("Project Liberty Builder")]
[assembly: AssemblyProduct("Project Liberty Builder")]
[assembly: AssemblyVersion("1.0.0.0")]

static class Core
{
    public const string IsoName = "ProjectLiberty-PS2.iso";
    public const int NeedGb = 25;

    public static Stream Resource(string name) { return Assembly.GetExecutingAssembly().GetManifestResourceStream(name); }

    static readonly Version Tested = new Version(5, 2);

    // the Blender version in that folder, 5.2 or newer: <blender>\<version>\python\bin\python.exe (Blender ships Python with NumPy)
    public static Version BlenderVersion(string blender)
    {
        try
        {
            if (string.IsNullOrEmpty(blender) || !File.Exists(Path.Combine(blender, "blender.exe"))) return null;
            Version best = null, v;
            foreach (string d in Directory.GetDirectories(blender))
                if (Version.TryParse(Path.GetFileName(d), out v) && v >= Tested && (best == null || v > best) && File.Exists(Path.Combine(d, @"python\bin\python.exe"))) best = v;
            return best;
        }
        catch (Exception) { return null; }
    }

    // null: this version was tested
    public static string BlenderNote(string blender)
    {
        Version v = BlenderVersion(blender);
        return v == null || v == Tested ? null : "Note: Blender " + v + " has not been tested with this builder. If the build fails, install Blender " + Tested + ".";
    }

    public static string Python(string blender)
    {
        Version v = BlenderVersion(blender);
        return v == null ? null : Path.Combine(blender, v.ToString(), @"python\bin\python.exe");
    }

    static string Reg(string key, string value)
    {
        try { return Registry.GetValue(key, value, null) as string; } catch { return null; }
    }

    static IEnumerable<string> SteamLibraries()
    {
        string steam = Reg(@"HKEY_CURRENT_USER\Software\Valve\Steam", "SteamPath");
        if (string.IsNullOrEmpty(steam)) yield break;
        yield return steam.Replace('/', '\\');
        string vdf = Path.Combine(steam, @"steamapps\libraryfolders.vdf"), text = "";
        try { if (File.Exists(vdf)) text = File.ReadAllText(vdf); } catch (IOException) { }
        foreach (Match m in Regex.Matches(text, "\"path\"\\s+\"([^\"]+)\"")) yield return m.Groups[1].Value.Replace(@"\\", @"\");
    }

    static IEnumerable<string> Drives() { return DriveInfo.GetDrives().Where(d => d.DriveType == DriveType.Fixed).Select(d => d.Name); }

    public static string FindBlender()
    {
        var l = new List<string>();
        foreach (string b in new[] { Environment.GetEnvironmentVariable("ProgramW6432"), Environment.GetFolderPath(Environment.SpecialFolder.ProgramFiles) })
            if (!string.IsNullOrEmpty(b) && Directory.Exists(Path.Combine(b, "Blender Foundation"))) l.AddRange(Directory.GetDirectories(Path.Combine(b, "Blender Foundation")));
        foreach (string s in SteamLibraries()) l.Add(Path.Combine(s, @"steamapps\common\Blender"));
        return l.Where(x => BlenderVersion(x) != null).OrderBy(x => BlenderVersion(x)).FirstOrDefault() ?? ""; // the tested one first
    }

    public static string FindGame()
    {
        var l = new List<string>();
        foreach (string s in SteamLibraries()) l.Add(Path.Combine(s, @"steamapps\common\Grand Theft Auto IV\GTAIV"));
        foreach (string k in new[] { @"SOFTWARE\WOW6432Node\Rockstar Games\Grand Theft Auto IV", @"SOFTWARE\Rockstar Games\Grand Theft Auto IV" }) l.Add(Reg(@"HKEY_LOCAL_MACHINE\" + k, "InstallFolder"));
        foreach (string d in Drives())
            foreach (string s in new[] { @"Program Files\Rockstar Games\Grand Theft Auto IV", @"Program Files (x86)\Rockstar Games\Grand Theft Auto IV", @"Program Files (x86)\Steam\steamapps\common\Grand Theft Auto IV\GTAIV", @"SteamLibrary\steamapps\common\Grand Theft Auto IV\GTAIV", @"Games\Grand Theft Auto IV" }) l.Add(Path.Combine(d, s));
        return l.FirstOrDefault(x => !string.IsNullOrEmpty(x) && File.Exists(Path.Combine(x, "GTAIV.exe"))) ?? "";
    }

    // null: good to go
    public static string Problem(string game, string output, string blender)
    {
        string o, g;
        try
        {
            if (game.Trim() == "" || !File.Exists(Path.Combine(game, "GTAIV.exe")) || !Directory.Exists(Path.Combine(game, @"pc\data\maps"))) return "Choose your GTA IV folder (the one with GTAIV.exe in it).";
            if (Python(blender) == null) return "Blender 5.2 or newer was not found. It is free: click \"Get Blender\", install it, then try again.";
            if (output.Trim() == "") return "Choose where to build.";
            o = Path.GetFullPath(output).TrimEnd('\\') + "\\"; g = Path.GetFullPath(game).TrimEnd('\\') + "\\";
        }
        catch (Exception) { return "One of the folders is not valid."; }
        if (o.StartsWith(g, StringComparison.OrdinalIgnoreCase)) return "The output folder cannot be inside the GTA IV folder.";
        try
        {
            long free = new DriveInfo(Path.GetPathRoot(o)).AvailableFreeSpace >> 30;
            if (free < NeedGb && !Directory.Exists(Path.Combine(o, "work"))) return "You need " + NeedGb + " GB free on that drive. It has " + free + " GB.";
        }
        catch (Exception) { return "That drive could not be opened."; }
        return null;
    }

    [StructLayout(LayoutKind.Sequential)]
    class MemoryStatus { public uint length = 64, load; public ulong total, free, a, b, c, d, e; }
    [DllImport("kernel32.dll")] static extern bool GlobalMemoryStatusEx([In, Out] MemoryStatus m);

    // as many jobs as the processor takes, with about 1.5 GB of RAM for each
    static int Jobs()
    {
        var m = new MemoryStatus(); int ram = GlobalMemoryStatusEx(m) ? (int)(m.total / 1610612736UL) : 4;
        return Math.Max(2, Math.Min(12, Math.Min(Environment.ProcessorCount * 3 / 4, ram)));
    }

    static string Q(string s) { s = s.TrimEnd('\\'); return "\"" + (s.EndsWith(":") ? s + "\\\\" : s) + "\""; }

    public static Process Start(string game, string output, string blender, string extra)
    {
        string tools = Path.Combine(output, @"work\builder");
        if (Directory.Exists(tools)) Directory.Delete(tools, true);
        Directory.CreateDirectory(tools);
        using (var z = new ZipArchive(Resource("payload.zip"))) z.ExtractToDirectory(tools);
        if (extra.IndexOf("--processos") < 0) extra = "--processos " + Jobs() + " " + extra;
        var i = new ProcessStartInfo(Python(blender), "-B -u " + Q(Path.Combine(tools, @"engine\tools\build.py")) + " --english --jogo " + Q(game) + " --saida " + Q(output) + " --motor " + Q(Path.Combine(tools, "ps2")) + " " + extra)
        { UseShellExecute = false, CreateNoWindow = true, RedirectStandardOutput = true, RedirectStandardError = true, StandardOutputEncoding = Encoding.UTF8, StandardErrorEncoding = Encoding.UTF8 };
        i.EnvironmentVariables["PYTHONIOENCODING"] = "utf-8";
        var p = new Process { StartInfo = i, EnableRaisingEvents = true };
        p.Start(); Job.Add(p); return p;
    }
}

// closing the window also ends every program it started; the PC does not go to sleep in the middle of a build
static class Job
{
    [StructLayout(LayoutKind.Sequential)] struct Basic { public long a, b; public uint flags; public UIntPtr c, d; public uint e; public UIntPtr f; public uint g, h; }
    [StructLayout(LayoutKind.Sequential)] struct Extended { public Basic b; public ulong i0, i1, i2, i3, i4, i5; public UIntPtr m0, m1, m2, m3; }
    [DllImport("kernel32.dll", CharSet = CharSet.Unicode)] static extern IntPtr CreateJobObject(IntPtr a, string n);
    [DllImport("kernel32.dll")] static extern bool SetInformationJobObject(IntPtr j, int c, ref Extended i, int t);
    [DllImport("kernel32.dll")] static extern bool AssignProcessToJobObject(IntPtr j, IntPtr p);
    [DllImport("kernel32.dll")] static extern bool TerminateJobObject(IntPtr j, uint c);
    [DllImport("kernel32.dll")] static extern uint SetThreadExecutionState(uint f);
    [StructLayout(LayoutKind.Sequential)] struct Throttling { public uint version, control, state; }
    [DllImport("kernel32.dll")] static extern bool QueryInformationJobObject(IntPtr j, int c, IntPtr b, int n, IntPtr r);
    [DllImport("kernel32.dll")] static extern IntPtr OpenProcess(uint a, bool i, int id);
    [DllImport("kernel32.dll")] static extern bool CloseHandle(IntPtr h);
    [DllImport("kernel32.dll")] static extern bool SetProcessInformation(IntPtr h, int c, ref Throttling t, int n);
    static IntPtr job; static System.Threading.Thread cores;

    // The converter runs at low priority so the PC stays usable, but Windows 11 then keeps it on the slow cores of hybrid processors.
    // Turning power throttling off for each process gives it every core, still at low priority: about 3 times faster.
    static void AllCores()
    {
        var seen = new HashSet<int>(); const int max = 512; IntPtr b = Marshal.AllocHGlobal(8 + max * IntPtr.Size);
        for (; ; System.Threading.Thread.Sleep(500))
        {
            if (!QueryInformationJobObject(job, 3, b, 8 + max * IntPtr.Size, IntPtr.Zero)) continue;
            var now = new HashSet<int>(); int n = Math.Min(max, Marshal.ReadInt32(b, 4));
            for (int k = 0; k < n; k++)
            {
                int id = (int)Marshal.ReadIntPtr(b, 8 + k * IntPtr.Size); now.Add(id); if (seen.Contains(id)) continue;
                IntPtr h = OpenProcess(0x200, false, id); if (h == IntPtr.Zero) continue;
                try { var t = new Throttling { version = 1, control = 1, state = 0 }; SetProcessInformation(h, 4, ref t, Marshal.SizeOf(typeof(Throttling))); } catch (EntryPointNotFoundException) { return; }
                finally { CloseHandle(h); }
            }
            seen = now;
        }
    }

    public static void Add(Process p)
    {
        job = CreateJobObject(IntPtr.Zero, null); var i = new Extended(); i.b.flags = 0x2000;
        SetInformationJobObject(job, 9, ref i, Marshal.SizeOf(typeof(Extended))); AssignProcessToJobObject(job, p.Handle);
        if (cores == null) { cores = new System.Threading.Thread(AllCores) { IsBackground = true }; cores.Start(); }
    }
    public static void Stop() { if (job != IntPtr.Zero) TerminateJobObject(job, 1); }
    public static void Awake(bool on) { SetThreadExecutionState(on ? 0x80000001u : 0x80000000u); }
}

class Bar : Control
{
    double value;
    public Bar() { SetStyle(ControlStyles.OptimizedDoubleBuffer | ControlStyles.AllPaintingInWmPaint | ControlStyles.UserPaint, true); AccessibleRole = AccessibleRole.ProgressBar; AccessibleName = "Progress"; }
    public double Value { get { return value; } set { this.value = Math.Max(0, Math.Min(1, value)); Invalidate(); } }
    protected override void OnPaint(PaintEventArgs e)
    {
        e.Graphics.Clear(Color.FromArgb(44, 48, 56));
        using (var b = new SolidBrush(Color.FromArgb(240, 168, 48))) e.Graphics.FillRectangle(b, 0, 0, (int)(Width * value), Height);
    }
}

class MainWindow : Form
{
    static readonly Color Back = Color.FromArgb(18, 20, 24), Field = Color.FromArgb(32, 35, 42), Ink = Color.FromArgb(236, 238, 242), Soft = Color.FromArgb(160, 166, 178), Accent = Color.FromArgb(240, 168, 48);
    readonly TextBox game, output, blender, log; readonly Button go; readonly Bar bar; readonly Label status; readonly Timer clock; readonly Image logo;
    readonly Dictionary<string, string> running = new Dictionary<string, string>();
    Process process; int total = 1, done; string error; bool stopped; DateTime started;

    Button MakeButton(string text, int x, int y, int w, int h, bool main)
    {
        var b = new Button { Text = text, Left = x, Top = y, Width = w, Height = h, FlatStyle = FlatStyle.Flat, BackColor = main ? Accent : Field, ForeColor = main ? Color.Black : Ink, UseVisualStyleBackColor = false };
        b.FlatAppearance.BorderSize = main ? 0 : 1; b.FlatAppearance.BorderColor = Color.FromArgb(70, 76, 88); Controls.Add(b); return b;
    }

    TextBox Row(int y, string name, string value, string question)
    {
        Controls.Add(new Label { Text = name, Left = 24, Top = y, Width = 500, Height = 20, ForeColor = Soft });
        var t = new TextBox { Left = 24, Top = y + 22, Width = 540, Text = value, AccessibleName = name, BackColor = Field, ForeColor = Ink, BorderStyle = BorderStyle.FixedSingle }; Controls.Add(t);
        var b = MakeButton("Browse", 574, y + 20, 82, 28, false); b.AccessibleName = "Browse: " + name;
        b.Click += (s, e) => { using (var d = new FolderBrowserDialog { Description = question, SelectedPath = t.Text }) if (d.ShowDialog(this) == DialogResult.OK) t.Text = d.SelectedPath; };
        return t;
    }

    public MainWindow()
    {
        SuspendLayout(); AutoScaleDimensions = new SizeF(96, 96); AutoScaleMode = AutoScaleMode.Dpi;
        Text = "Project Liberty Builder"; Icon = Icon.ExtractAssociatedIcon(Application.ExecutablePath); Font = new Font("Segoe UI", 9.5f); BackColor = Back; ForeColor = Ink;
        ClientSize = new Size(680, 660); FormBorderStyle = FormBorderStyle.FixedSingle; MaximizeBox = false; StartPosition = FormStartPosition.CenterScreen; DoubleBuffered = true;
        logo = Image.FromStream(Core.Resource("header.png"));
        Controls.Add(new PictureBox { Image = logo, SizeMode = PictureBoxSizeMode.Zoom, Left = 190, Top = 18, Width = 300, Height = 166, AccessibleName = "Project Liberty" });
        game = Row(200, "Your GTA IV folder (PC)", Core.FindGame(), "The folder with GTAIV.exe in it");
        output = Row(258, "Where to build (" + Core.NeedGb + " GB free)", Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.UserProfile), "ProjectLiberty"), "The ISO will be saved here");
        blender = Row(316, "Blender folder (5.2 or newer)", Core.FindBlender(), "The folder with blender.exe in it");
        go = MakeButton("Build ISO", 24, 384, 150, 40, true); go.Font = new Font("Segoe UI Semibold", 11f); go.Click += (s, e) => { if (process == null) Begin(); else StopBuild(); };
        var get = new LinkLabel { Text = "Get Blender (free)", Left = 526, Top = 316, Width = 130, Height = 20, TextAlign = ContentAlignment.TopRight, LinkColor = Accent, ActiveLinkColor = Ink }; get.LinkClicked += (s, e) => Process.Start("https://www.blender.org/download/"); Controls.Add(get); get.BringToFront();
        Controls.Add(new Label { Left = 190, Top = 384, Width = 466, Height = 40, ForeColor = Soft, TextAlign = ContentAlignment.MiddleLeft, Text = "Your GTA IV folder is only read, never changed. You can stop at any time: the next build continues from there." });
        bar = new Bar { Left = 24, Top = 442, Width = 632, Height = 8 }; Controls.Add(bar);
        status = new Label { Left = 24, Top = 458, Width = 632, Height = 42, Text = "Ready." }; Controls.Add(status);
        log = new TextBox { Left = 24, Top = 506, Width = 632, Height = 134, Multiline = true, ReadOnly = true, ScrollBars = ScrollBars.Vertical, BackColor = Field, ForeColor = Soft, BorderStyle = BorderStyle.None, AccessibleName = "Log" }; Controls.Add(log);
        clock = new Timer { Interval = 1000 }; clock.Tick += (s, e) => Show_();
        FormClosing += (s, e) =>
        {
            if (process == null) return;
            if (MessageBox.Show(this, "The build is still running. Stop and close?\nWhat is already done is kept for next time.", Text, MessageBoxButtons.YesNo) == DialogResult.No) e.Cancel = true; else Job.Stop();
        };
        ResumeLayout(false); PerformLayout(); ActiveControl = go;
    }

    void Write(string s) { log.AppendText(s + Environment.NewLine); }

    void Show_()
    {
        var t = DateTime.Now - started; bar.Value = done / (double)total;
        status.Text = "Step " + done + " of " + total + "   " + (int)t.TotalHours + t.ToString(@"\:mm\:ss") + Environment.NewLine + string.Join(", ", running.Values.Take(3)) + (running.Count > 3 ? "..." : "");
    }

    void Lock(bool on)
    {
        foreach (Control c in Controls) if (c is Button && c != go || c == game || c == output || c == blender) c.Enabled = !on;
        go.Text = on ? "Stop" : "Build ISO"; Job.Awake(on);
    }

    void Begin()
    {
        if (Core.Python(blender.Text) == null) { string b = Core.FindBlender(); if (b != "") blender.Text = b; } // installed after this window was opened
        string f = Core.Problem(game.Text, output.Text, blender.Text);
        if (f != null) { MessageBox.Show(this, f, Text, MessageBoxButtons.OK, MessageBoxIcon.Warning); return; }
        error = null; stopped = false; done = 0; total = 1; running.Clear(); log.Clear(); started = DateTime.Now; Lock(true);
        Process q;
        try { process = q = Core.Start(game.Text, output.Text, blender.Text, ""); }
        catch (Exception x) { process = null; Lock(false); MessageBox.Show(this, "Could not start: " + x.Message, Text, MessageBoxButtons.OK, MessageBoxIcon.Error); return; }
        DataReceivedEventHandler h = (s, e) => { if (e.Data != null) Ui(() => Line(e.Data)); };
        q.OutputDataReceived += h; q.ErrorDataReceived += h; q.BeginOutputReadLine(); q.BeginErrorReadLine();
        string note = Core.BlenderNote(blender.Text); if (note != null) Write(note);
        clock.Start(); Show_();
        System.Threading.ThreadPool.QueueUserWorkItem(_ => { q.WaitForExit(); int c = q.ExitCode; Ui(() => End(c)); });
    }

    void Ui(Action a) { try { BeginInvoke(a); } catch (InvalidOperationException) { } }

    void Line(string l)
    {
        string[] c = l.Split(new[] { ' ' }, 3);
        if (c[0] == "##TOTAL" && c.Length > 2) { int.TryParse(c[1], out total); int.TryParse(c[2], out done); total = Math.Max(1, total); if (done > 0) Write(done + " steps were already done."); }
        else if (c[0] == "##COMECA" && c.Length > 2) running[c[1]] = c[2];
        else if (c[0] == "##FEITO" && c.Length > 1) { done++; string n; if (running.TryGetValue(c[1], out n)) { Write("Done: " + n); running.Remove(c[1]); } }
        else if (c[0] == "##ERRO") error = (error == null ? "" : error + Environment.NewLine) + l.Substring(7);
        else if (c[0] == "##FALHOU" && c.Length > 1) running.Remove(c[1]);
        else if (c[0] == "##AVISO") Write("Note: " + l.Substring(8));
        else if (error != null && !l.StartsWith("##")) error += Environment.NewLine + l;
    }

    void StopBuild() { stopped = true; Job.Stop(); }

    void End(int code)
    {
        clock.Stop(); process = null; Lock(false); running.Clear(); string iso = Path.Combine(output.Text, Core.IsoName);
        if (code == 0 && File.Exists(iso))
        {
            bar.Value = 1; status.Text = "Done: " + iso; Write("Your ISO is ready. Open it in PCSX2, or copy it to a USB drive with USBUtil to play with OPL.");
            Process.Start("explorer.exe", "/select,\"" + iso + "\"");
        }
        else if (stopped) status.Text = "Stopped. Click Build ISO to continue from where it was.";
        else { status.Text = "Something went wrong. Click Build ISO to try again."; Write("Error: " + (error ?? "code " + code)); Write("Details: " + Path.Combine(output.Text, @"work\log")); }
    }
}

static class Program
{
    [DllImport("kernel32.dll")] static extern bool AttachConsole(int p);
    [STAThread]
    static int Main(string[] a)
    {
        if (a.Length >= 3 && a[0] == "--auto")
        {
            AttachConsole(-1); string b = Core.FindBlender(), f = Core.Problem(a[1], a[2], b); if (f != null) { Console.WriteLine(f); return 2; }
            if (Core.BlenderNote(b) != null) Console.WriteLine(Core.BlenderNote(b));
            Job.Awake(true);
            using (Process p = Core.Start(a[1], a[2], b, string.Join(" ", a.Skip(3))))
            {
                p.ErrorDataReceived += (s, e) => { if (e.Data != null) Console.WriteLine(e.Data); }; p.BeginErrorReadLine();
                string l; while ((l = p.StandardOutput.ReadLine()) != null) Console.WriteLine(l); p.WaitForExit(); return p.ExitCode;
            }
        }
        Application.EnableVisualStyles(); Application.SetCompatibleTextRenderingDefault(false); Application.Run(new MainWindow()); return 0;
    }
}

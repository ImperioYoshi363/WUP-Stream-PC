// App.cs: WUP Stream PC's window (2026-12-22). It finds the GamePad, asks what is wanted and starts wup_motor.exe (motor.c),
// which does the rest. Closing the engine's stdin ends the session, so it also ends if this window dies.
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Net;
using System.Net.NetworkInformation;
using System.Net.Sockets;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Threading;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Interop;
using System.Windows.Markup;
using System.Windows.Media;
using System.Windows.Media.Imaging;
using System.Windows.Shapes;
using System.Windows.Threading;

[assembly: AssemblyTitle("WUP Stream PC")]
[assembly: AssemblyProduct("WUP Stream PC")]
[assembly: AssemblyCopyright("ImperioYoshi363, GPL-3.0-or-later")]
[assembly: AssemblyVersion("1.0.0.0")]
[assembly: System.Runtime.Versioning.TargetFramework(".NETFramework,Version=v4.7.2")]

class App
{
    const string Name = "WUP Stream PC";
    const double SearchSeconds = 6, SilenceSeconds = 5;      // the GamePad announces itself every second

    [DllImport("dwmapi.dll")] static extern int DwmSetWindowAttribute(IntPtr h, int a, ref int v, int n);
    [DllImport("user32.dll")] static extern bool SetForegroundWindow(IntPtr h);
    [DllImport("user32.dll")] static extern bool ShowWindow(IntPtr h, int how);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern IntPtr FindWindow(string c, string t);

    enum S { Buscando, Encontrado, Perdido, Conectando, Conectado, Cerrando }

    readonly string dir = AppDomain.CurrentDomain.BaseDirectory;
    Window w;
    TextBlock estado, ayuda, avisoIp;
    Ellipse punto;
    Button conectar, cambiarIp;
    TextBox ip;
    TextBlock capaTitulo, capaTexto;
    ProgressBar capaBarra;
    Button capaSi, capaNo;
    FrameworkElement contenido, capa;
    Instalador installer;
    Button cambiarIdioma;
    bool languageChosen, vigemAsked;
    Action onYes, onNo;
    FrameworkElement panelIp, opciones, panelBotones, panelPs4;
    RadioButton modoPantalla, modoMando, mandoXbox, mandoPs4, botonesXbox, botonesNintendo;
    readonly DispatcherTimer timer = new DispatcherTimer { Interval = TimeSpan.FromMilliseconds(250) };
    readonly Stopwatch clock = Stopwatch.StartNew();

    S state = S.Buscando;
    double searchFrom, seenAt = -1000, closingAt;
    string seenIp, sessionIp, message;                       // message: how the last session ended (null: fine)
    bool manual, listening, loading = true, closeAfter, byHand, logoShown = true, noSound;
    Process engine;
    string reason;
    StreamWriter log;

    // for tests: only this address counts as a GamePad (a real one in the house must not be taken by a test)
    static readonly string onlyFrom = Environment.GetEnvironmentVariable("WUPSTREAM_PC_SOLO");

    [STAThread]
    static int Main(string[] args)
    {
        if (args.Length >= 2 && args[0] == "--dibujos") { if (args.Length > 2) T.Idioma = Math.Max(0, Array.IndexOf(T.Codigos, args[2])); Dibujos.Guardar(args[1]); return 0; }
        bool first;
        using (new Mutex(true, "Local\\WUPStreamPC" + onlyFrom, out first))
        {
            if (!first)
            {
                IntPtr h = FindWindow(null, Name);
                if (h != IntPtr.Zero) { ShowWindow(h, 9); SetForegroundWindow(h); }
                return 0;
            }
            return new App().Run();
        }
    }

    T Get<T>(string n) where T : class { return (T)w.FindName(n); }

    int Run()
    {
        using (var s = Assembly.GetExecutingAssembly().GetManifestResourceStream("ventana.xaml")) w = (Window)XamlReader.Load(s);
        estado = Get<TextBlock>("Estado"); ayuda = Get<TextBlock>("Ayuda"); avisoIp = Get<TextBlock>("AvisoIp"); punto = Get<Ellipse>("Punto");
        conectar = Get<Button>("Conectar"); cambiarIp = Get<Button>("CambiarIp"); ip = Get<TextBox>("Ip");
        panelIp = Get<FrameworkElement>("PanelIp"); opciones = Get<FrameworkElement>("Opciones");
        panelBotones = Get<FrameworkElement>("PanelBotones"); panelPs4 = Get<FrameworkElement>("PanelPs4");
        modoPantalla = Get<RadioButton>("ModoPantalla"); modoMando = Get<RadioButton>("ModoMando");
        mandoXbox = Get<RadioButton>("MandoXbox"); mandoPs4 = Get<RadioButton>("MandoPs4");
        botonesXbox = Get<RadioButton>("BotonesXbox"); botonesNintendo = Get<RadioButton>("BotonesNintendo");

        using (var s = Assembly.GetExecutingAssembly().GetManifestResourceStream("icono.ico"))
        {
            var frames = new IconBitmapDecoder(s, BitmapCreateOptions.None, BitmapCacheOption.OnLoad).Frames;
            Get<Image>("Icono").Source = frames.OrderBy(f => Math.Abs(f.PixelWidth - 64)).First();
            w.Icon = frames.OrderBy(f => -f.PixelWidth).First();
        }
        Get<Image>("ImgPs4").Source = Dibujos.Mando(true, false);
        Get<Image>("ImgBotonesXbox").Source = Dibujos.Botones(0);
        Get<Image>("ImgBotonesNintendo").Source = Dibujos.Botones(1);
        Get<Image>("ImgBotonesPs4").Source = Dibujos.Botones(2);

        contenido = Get<FrameworkElement>("Contenido"); capa = Get<FrameworkElement>("Capa"); capaBarra = Get<ProgressBar>("CapaBarra");
        capaTitulo = Get<TextBlock>("CapaTitulo"); capaTexto = Get<TextBlock>("CapaTexto");
        capaSi = Get<Button>("CapaSi"); capaNo = Get<Button>("CapaNo");
        Get<Image>("ImgCapa").Source = Dibujos.Mando(false, true);
        capaSi.Click += delegate { if (onYes != null) onYes(); };
        capaNo.Click += delegate { if (onNo != null) onNo(); };
        Get<Image>("IconoIdioma").Source = Get<Image>("Icono").Source;
        for (int i = 0; i < 4; i++) { int n = i; var b = Get<Button>("Idioma" + n); b.Content = T.Nombres[n]; b.Click += delegate { PickLanguage(n); }; }
        cambiarIdioma = Get<Button>("CambiarIdioma");
        cambiarIdioma.Click += delegate { AskLanguage(); };
        w.ContentRendered += delegate { if (languageChosen) CheckVigem(Ask); else AskLanguage(); };

        LoadSettings();
        foreach (var r in new[] { modoPantalla, modoMando, mandoXbox, mandoPs4, botonesXbox, botonesNintendo }) r.Checked += delegate { SaveSettings(); Refresh(); };
        ip.TextChanged += delegate { SaveSettings(); Refresh(); };
        cambiarIp.Click += delegate { manual = !manual; message = null; Refresh(); if (manual) { ip.Focus(); ip.SelectAll(); } };
        conectar.Click += delegate { if (engine == null) Connect(); else Disconnect(); };
        w.SourceInitialized += delegate { int on = 1; DwmSetWindowAttribute(new WindowInteropHelper(w).Handle, 20, ref on, 4); };
        w.MaxHeight = SystemParameters.WorkArea.Height;
        w.Closing += (o, e) => { if (installer != null) installer.Cancelar(); if (engine != null) { e.Cancel = true; closeAfter = true; Disconnect(); } };
        timer.Tick += delegate { Tick(); };
        loading = false;
        ApplyLanguage();
        Listen();
        Refresh();
        timer.Start();
        return new Application().Run(w);
    }

    // ---- the language: asked the first time, kept in the settings, and changed with the button at the top
    void AskLanguage()
    {
        for (int i = 0; i < 4; i++)
        {
            var b = Get<Button>("Idioma" + i);
            bool now = i == T.Idioma;                                  // (the first time: the one Windows is in)
            b.Background = new SolidColorBrush(Dibujos.C(now ? "#31D4C3" : "#26384F"));
            b.Foreground = new SolidColorBrush(Dibujos.C(now ? "#06211F" : "#EFF7FF"));
        }
        contenido.IsEnabled = false;
        Get<FrameworkElement>("CapaIdioma").Visibility = Visibility.Visible;
        Get<Button>("Idioma" + T.Idioma).Focus();
    }

    void PickLanguage(int n)
    {
        if (n != T.Idioma) message = null;                            // (it was said in the other language)
        T.Idioma = n; languageChosen = true;
        SaveSettings();
        ApplyLanguage();
        Get<FrameworkElement>("CapaIdioma").Visibility = Visibility.Collapsed;
        contenido.IsEnabled = true;
        Refresh();
        if (!vigemAsked) CheckVigem(Ask); else cambiarIdioma.Focus();
    }

    void ApplyLanguage()
    {
        foreach (string k in T.Todos.Keys) w.Resources["t_" + k] = T.S(k);
        Get<TextBlock>("IdiomaActual").Text = T.Nombres[T.Idioma];
    }

    // ---- ViGEmBus: without it there is no virtual controller, so the window offers to install it and is of no use until then
    void CheckVigem(Action<int> then)                                // then(0 there, 1 not installed, 2 it does not answer)
    {
        new Thread(() =>
        {
            int r = 0;                                                // (no engine: Connect says so)
            try
            {
                using (var p = Process.Start(new ProcessStartInfo(System.IO.Path.Combine(dir, "wup_motor.exe"), "comprobar") { UseShellExecute = false, CreateNoWindow = true }))
                    if (p.WaitForExit(15000)) r = p.ExitCode; else { p.Kill(); r = 2; }
            }
            catch (Exception) { }
            w.Dispatcher.BeginInvoke(new Action(() => then(r)));
        }) { IsBackground = true }.Start();
    }

    // The sheet over the window. yes == null: nothing to press but "no"; bar: -2 none, -1 busy, 0..100.
    void Sheet(string title, string text, string yes, Action doYes, string no, Action doNo, int bar = -2)
    {
        capaTitulo.Text = title; capaTexto.Text = text;
        capaSi.Content = yes; capaSi.Visibility = yes != null ? Visibility.Visible : Visibility.Collapsed; onYes = doYes;
        capaNo.Content = no; capaNo.Visibility = no != null ? Visibility.Visible : Visibility.Collapsed; onNo = doNo;
        capaBarra.Visibility = bar == -2 ? Visibility.Collapsed : Visibility.Visible;
        capaBarra.IsIndeterminate = bar == -1;
        if (bar >= 0) capaBarra.Value = bar;
        contenido.IsEnabled = false;
        if (capa.Visibility != Visibility.Visible) capa.Visibility = Visibility.Visible;
        if (yes != null) capaSi.Focus();
    }

    void Ask(int r)
    {
        vigemAsked = true;
        if (r == 0) { capa.Visibility = Visibility.Collapsed; contenido.IsEnabled = true; Refresh(); return; }
        if (r == 2) Sheet(T.S("v_mudo"), T.S("v_mudo_nota"), T.S("v_de_nuevo"), Install, T.S("v_cerrar"), w.Close);
        else Sheet(T.S("v_falta"), T.S("v_falta_nota"), T.S("v_instalar"), Install, T.S("v_no"), Refused);
    }

    void Refused()
    {
        Sheet(T.S("v_sin"), T.S("v_sin_nota"), T.S("v_instalar"), Install, T.S("v_cerrar"), w.Close);
    }

    void Failed(string why)
    {
        Sheet(T.S("v_no_instalado"), T.S("v_no_instalado_nota", why), T.S("v_otra_vez"), Install, T.S("v_cerrar"), w.Close);
    }

    void Install()
    {
        if (installer != null) return;
        var me = installer = new Instalador();
        Action<int> show = pct =>
        {
            if (me != installer) return;
            if (pct >= 0) Sheet(T.S("v_descargando"), T.S("v_desde"), null, null, T.S("cancelar"), me.Cancelar, pct);
            else Sheet(T.S("v_instalando"), T.S("v_instalando_nota"), null, null, null, null, -1);
        };
        show(0);
        capaNo.Focus();
        new Thread(() =>
        {
            string detail;
            var fin = me.Instalar(p => w.Dispatcher.BeginInvoke(new Action(() => show(p))), out detail);
            w.Dispatcher.BeginInvoke(new Action(() =>
            {
                installer = null;
                switch (fin)
                {
                    case Instalador.Fin.Cancelado: Refused(); break;
                    case Instalador.Fin.SinPermiso: Failed(T.S("v_permiso")); break;
                    case Instalador.Fin.SinDescarga: Failed(T.S("v_descarga_mal", detail)); break;
                    case Instalador.Fin.NoOficial: Failed(T.S("v_no_oficial")); break;
                    case Instalador.Fin.Fallo: Failed(T.S("v_error", detail)); break;
                    default: Installed(fin == Instalador.Fin.Reiniciar, 5); break;
                }
            }));
        }) { IsBackground = true }.Start();
    }

    void Installed(bool restart, int tries)                           // (Windows may take a few seconds to start the driver)
    {
        CheckVigem(r =>
        {
            if (r == 0) { message = null; Ask(0); return; }
            if (tries > 0)
            {
                var t = new DispatcherTimer { Interval = TimeSpan.FromSeconds(1) };
                t.Tick += delegate { t.Stop(); Installed(restart, tries - 1); };
                t.Start();
                return;
            }
            if (restart) Sheet(T.S("v_reinicia"), T.S("v_reinicia_nota"), null, null, T.S("v_cerrar"), w.Close);
            else Sheet(T.S("v_aun_no"), T.S("v_aun_no_nota"), T.S("v_de_nuevo"), Install, T.S("v_cerrar"), w.Close);
        });
    }

    // ---- the GamePad on the network: 'B' to port 50001 every second while no computer is connected to it
    void Listen()
    {
        var u = new Socket(AddressFamily.InterNetwork, SocketType.Dgram, ProtocolType.Udp);
        try
        {
            u.SetSocketOption(SocketOptionLevel.Socket, SocketOptionName.ReuseAddress, true);
            u.Bind(new IPEndPoint(IPAddress.Any, 50001));
        }
        catch (SocketException) { u.Close(); return; }
        listening = true;
        var t = new Thread(() =>
        {
            var b = new byte[64];
            while (true)
            {
                EndPoint from = new IPEndPoint(IPAddress.Any, 0);
                try { if (u.ReceiveFrom(b, ref from) < 1 || b[0] != 'B') continue; }
                catch (SocketException) { Thread.Sleep(200); continue; }
                string a = ((IPEndPoint)from).Address.ToString();
                w.Dispatcher.BeginInvoke(new Action(() => Seen(a)));
            }
        }) { IsBackground = true };
        t.Start();
    }

    void Seen(string a)
    {
        if (engine != null || onlyFrom != null && a != onlyFrom) return;
        double t = clock.Elapsed.TotalSeconds;
        if (seenIp != a && t - seenAt < SilenceSeconds) return;       // (two GamePads: the first one, while it is there)
        bool news = state != S.Encontrado || seenIp != a;
        seenIp = a; seenAt = t; state = S.Encontrado;
        if (news && reason == "perdido") message = T.S("perdido_listo");
        else if (news && reason == "noresponde") message = null;
        if (news) Refresh();
    }

    static bool ValidIp(string s, out IPAddress a)
    {
        a = null;
        var p = s.Trim().Split('.');
        byte b;
        if (p.Length != 4 || p.Any(x => x.Length == 0 || x.Length > 3 || !x.All(char.IsDigit) || !byte.TryParse(x, out b))) return false;
        a = new IPAddress(p.Select(x => byte.Parse(x)).ToArray());
        byte first = a.GetAddressBytes()[0];
        return first > 0 && first < 224;
    }

    static List<UnicastIPAddressInformation> MyAddresses()
    {
        var l = new List<UnicastIPAddressInformation>();
        try
        {
            foreach (var n in NetworkInterface.GetAllNetworkInterfaces())
                if (n.OperationalStatus == OperationalStatus.Up && n.NetworkInterfaceType != NetworkInterfaceType.Loopback &&
                    n.GetIPProperties().GatewayAddresses.Any(g => g.Address.AddressFamily == AddressFamily.InterNetwork && !g.Address.Equals(IPAddress.Any)))
                    l.AddRange(n.GetIPProperties().UnicastAddresses.Where(u => u.Address.AddressFamily == AddressFamily.InterNetwork));
        }
        catch (NetworkInformationException) { }
        return l;
    }

    static bool SameNetwork(IPAddress a)
    {
        var mine = MyAddresses();
        if (IPAddress.IsLoopback(a) || mine.Count == 0) return true;   // (nothing to compare with: say nothing)
        byte[] x = a.GetAddressBytes();
        return mine.Any(u =>
        {
            byte[] y = u.Address.GetAddressBytes(), m = u.IPv4Mask.GetAddressBytes();
            return !Enumerable.Range(0, 4).Any(i => (x[i] & m[i]) != (y[i] & m[i]));
        });
    }

    // ---- the session
    string TargetIp()
    {
        IPAddress a;
        if (!manual && state == S.Encontrado) return seenIp;
        return (manual || state == S.Perdido) && ValidIp(ip.Text, out a) ? a.ToString() : null;
    }

    void Connect()
    {
        string to = TargetIp();
        if (to == null) return;
        string exe = System.IO.Path.Combine(dir, "wup_motor.exe");
        if (!File.Exists(exe)) { message = T.S("falta_motor"); Refresh(); return; }
        bool only = modoMando.IsChecked == true, ps4 = mandoPs4.IsChecked == true, xbox = botonesXbox.IsChecked == true;
        var si = new ProcessStartInfo(exe, to + (only ? " mando" : " pantalla") + (ps4 ? " ps4" : " xbox") + (xbox ? " xbox" : " nintendo"))
        { UseShellExecute = false, CreateNoWindow = true, RedirectStandardInput = true, RedirectStandardError = true, WorkingDirectory = dir };
        foreach (string k in si.EnvironmentVariables.Keys.Cast<string>().Where(k => k.StartsWith("wupstream_", StringComparison.OrdinalIgnoreCase)).ToList())
            si.EnvironmentVariables.Remove(k);
        si.EnvironmentVariables["WUPSTREAM_KBPS"] = "8000";            // (as the launcher before this one: the validated settings)
        si.EnvironmentVariables["WUPSTREAM_PRIORITY"] = "1";
        OpenLog(si.Arguments);
        var p = new Process { StartInfo = si, EnableRaisingEvents = true };
        StreamWriter mylog = log;
        reason = null; message = null; sessionIp = to; byHand = state != S.Encontrado; logoShown = true; noSound = false;
        p.ErrorDataReceived += (o, e) =>
        {
            if (e.Data == null) return;
            if (mylog != null) lock (mylog) { try { mylog.WriteLine(DateTime.Now.ToString("HH:mm:ss.fff ") + e.Data); } catch (Exception) { } }
            if (e.Data.StartsWith("@")) w.Dispatcher.BeginInvoke(new Action(() => Said(p, e.Data.Substring(1))));
        };
        try { p.Start(); }
        catch (Exception x) { if (log != null) log.Close(); message = T.S("motor_no_abre", x.Message); Refresh(); return; }
        engine = p;
        state = S.Conectando;
        p.BeginErrorReadLine();
        byte[] picture = only ? Dibujos.PantallaBgra(ps4, xbox) : null;
        new Thread(() =>
        {
            if (picture != null) try { p.StandardInput.BaseStream.Write(picture, 0, picture.Length); p.StandardInput.BaseStream.Flush(); } catch (Exception) { }
            p.WaitForExit();                                          // (also waits for its last lines)
            int code = p.ExitCode;
            w.Dispatcher.BeginInvoke(new Action(() => Ended(p, code)));
        }) { IsBackground = true }.Start();
        Refresh();
    }

    // the sessions one after another; past 1 MB the file becomes the "anterior" one and a new one begins
    void OpenLog(string what)
    {
        string f = System.IO.Path.Combine(dir, "WUP Stream PC.log"), old = System.IO.Path.Combine(dir, "WUP Stream PC (anterior).log");
        try
        {
            if (File.Exists(f) && new FileInfo(f).Length > 1000000) { File.Delete(old); File.Move(f, old); }
            log = new StreamWriter(f, true) { AutoFlush = true };
            log.WriteLine("==== " + DateTime.Now.ToString("yyyy-MM-dd HH:mm:ss") + "  " + what);
        }
        catch (Exception) { log = null; }
    }

    void Said(Process p, string s)
    {
        if (p != engine) return;
        if (s == "conectado" && state == S.Conectando) state = S.Conectado;
        else if (s.StartsWith("imagen ")) logoShown = s.EndsWith("1");
        else if (s.StartsWith("sonido ")) noSound = s.EndsWith("0");
        else if (s.StartsWith("fin ")) reason = s.Substring(4);
        Refresh();
    }

    void Disconnect()
    {
        if (engine == null || state == S.Cerrando) return;
        state = S.Cerrando; closingAt = clock.Elapsed.TotalSeconds;
        try { engine.StandardInput.BaseStream.Close(); } catch (Exception) { }
        Refresh();
    }

    void Ended(Process p, int code)
    {
        if (p != engine) return;
        engine.Dispose(); engine = null;
        if (log != null) { lock (log) log.Close(); log = null; }
        bool byUser = state == S.Cerrando;
        if (closeAfter) { w.Close(); return; }
        if (!byUser)
            switch (reason)
            {
                case "noresponde": message = T.S("no_responde", sessionIp); break;
                case "perdido": message = T.S("perdido"); break;
                case "vigem": message = T.S("sin_mando"); CheckVigem(Ask); break;
                case "mando": message = T.S("mando_quitado"); break;
                case "pantalla": message = T.S("sin_pantalla"); break;
                case "usuario": break;
                default: message = T.S("motor_cerrado", code); break;
            }
        state = byHand ? S.Perdido : S.Buscando; searchFrom = clock.Elapsed.TotalSeconds; seenAt = -1000;   // (by hand: the IP stays there)
        Refresh();
    }

    void Tick()
    {
        double t = clock.Elapsed.TotalSeconds;
        if (state == S.Cerrando && t - closingAt > 10) { try { engine.Kill(); } catch (Exception) { } closingAt = t; }
        if (state == S.Encontrado && t - seenAt > SilenceSeconds) { state = S.Buscando; searchFrom = t; Refresh(); }
        if (state == S.Buscando && (!listening || t - searchFrom > SearchSeconds)) { state = S.Perdido; Refresh(); }
        if (state == S.Buscando) punto.Opacity = 0.65 + 0.35 * Math.Sin(t * 5); else punto.Opacity = 1;
    }

    // ---- what the window says
    void Refresh()
    {
        if (loading) return;
        bool idle = engine == null, xbox = mandoXbox.IsChecked == true, typing = idle && (manual || state == S.Perdido);
        Get<Image>("ImgXbox").Source = Dibujos.Mando(false, botonesXbox.IsChecked == true);
        panelBotones.Visibility = xbox ? Visibility.Visible : Visibility.Hidden;
        panelPs4.Visibility = xbox ? Visibility.Hidden : Visibility.Visible;
        opciones.IsEnabled = cambiarIdioma.IsEnabled = idle;
        panelIp.Visibility = typing ? Visibility.Visible : Visibility.Collapsed;
        cambiarIp.Visibility = idle && state != S.Perdido || idle && manual ? Visibility.Visible : Visibility.Collapsed;
        cambiarIp.Content = T.S(manual ? "buscar_solo" : "escribir_ip");

        IPAddress a;
        bool valid = ValidIp(ip.Text, out a);
        avisoIp.Text = ip.Text.Trim().Length == 0 ? "" : !valid ? T.S("ip_mal") :
            !SameNetwork(a) ? T.S("ip_otra_red") : "";

        string color = "#F2B632", e, h = "";
        switch (state)
        {
            case S.Conectando: e = T.S("conectando", sessionIp); break;
            case S.Cerrando: e = T.S("desconectando"); break;
            case S.Conectado:
                color = "#31D4C3"; e = T.S("conectado");
                h = modoMando.IsChecked == true ? T.S(logoShown ? "logo_visible" : "logo_oculto")
                    : T.S(noSound ? "sin_sonido" : "en_pantalla");
                break;
            default:
                if (manual) { e = T.S("por_ip"); h = T.S("por_ip_nota"); }
                else if (state == S.Encontrado) { color = "#31D4C3"; e = T.S("encontrado"); h = "IP " + seenIp; }
                else if (state == S.Buscando) { e = T.S("buscando"); h = T.S("abre"); }
                else
                {
                    string mine = string.Join(" / ", MyAddresses().Select(u => u.Address.ToString()).Distinct());
                    e = T.S("no_detecta"); color = "#F0686C";
                    h = (mine.Length > 0 ? T.S("misma_red_ip", mine) : T.S("misma_red")) + " " + T.S("abre") + " " + T.S("sigo");
                }
                break;
        }
        if (idle && message != null) { color = "#F0686C"; h = message + (state == S.Encontrado ? "" : "\n" + h); }
        punto.Fill = new SolidColorBrush(Dibujos.C(color));
        estado.Text = e; ayuda.Text = h;
        conectar.Content = T.S(idle ? "conectar" : state == S.Cerrando ? "desconectando" : state == S.Conectando ? "cancelar" : "desconectar");
        conectar.IsEnabled = idle ? TargetIp() != null : state != S.Cerrando;
        conectar.SetValue(Control.BackgroundProperty, new SolidColorBrush(Dibujos.C(idle ? "#31D4C3" : "#F0686C")));
    }

    // ---- the choices, next to the program
    string SettingsPath { get { return System.IO.Path.Combine(dir, "WUP Stream PC.ini"); } }

    void LoadSettings()
    {
        var v = new Dictionary<string, string>();
        try { foreach (var l in File.ReadAllLines(SettingsPath)) { int i = l.IndexOf('='); if (i > 0) v[l.Substring(0, i).Trim()] = l.Substring(i + 1).Trim(); } }
        catch (Exception) { }
        Func<string, string, bool> is_ = (k, x) => v.ContainsKey(k) && v[k] == x;
        (is_("uso", "mando") ? modoMando : modoPantalla).IsChecked = true;
        (is_("mando", "ps4") ? mandoPs4 : mandoXbox).IsChecked = true;
        (is_("botones", "nintendo") ? botonesNintendo : botonesXbox).IsChecked = true;
        int lang = v.ContainsKey("idioma") ? Array.IndexOf(T.Codigos, v["idioma"]) : -1;
        if (lang >= 0) { T.Idioma = lang; languageChosen = true; }
        ip.Text = v.ContainsKey("ip") ? v["ip"] : "";
    }

    void SaveSettings()
    {
        if (loading) return;
        try
        {
            File.WriteAllLines(SettingsPath, new[] { "uso=" + (modoMando.IsChecked == true ? "mando" : "pantalla"),
                "mando=" + (mandoPs4.IsChecked == true ? "ps4" : "xbox"), "botones=" + (botonesNintendo.IsChecked == true ? "nintendo" : "xbox"), "ip=" + ip.Text.Trim(), "idioma=" + (languageChosen ? T.Codigos[T.Idioma] : "") });
        }
        catch (Exception) { }                                         // (a folder that cannot be written: they are only not kept)
    }
}

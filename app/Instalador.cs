// Instalador.cs: ViGEmBus, the driver that makes the virtual controller. Only after the user says yes in the window: the
// official setup is downloaded from GitHub, compared with the fingerprint (SHA-256) that Microsoft publishes for it in
// winget (manifests/v/ViGEm/ViGEmBus/1.22.0), and only then run; Windows asks for the administrator's permission.
using System;
using System.ComponentModel;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Net;
using System.Security.Cryptography;
using System.Threading;

class Instalador
{
#if PRUEBA                                                    // (tests\pc_vigem.ps1: a pretend setup on this computer)
    static readonly string Url = Environment.GetEnvironmentVariable("PRUEBA_URL"), Sha256 = Environment.GetEnvironmentVariable("PRUEBA_SHA");
#else
    const string Url = "https://github.com/nefarius/ViGEmBus/releases/download/v1.22.0/ViGEmBus_1.22.0_x64_x86_arm64.exe";
    const string Sha256 = "89220A7865076B342892F98865F3499FB7C4CFD673159E89D352C360FD014C6A";
#endif
    public enum Fin { Instalado, Reiniciar, Cancelado, SinPermiso, SinDescarga, NoOficial, Fallo }

    volatile bool cancel;
    HttpWebRequest request;
    public void Cancelar() { cancel = true; var r = request; if (r != null) r.Abort(); }

    // On its own thread. progress: 0..100 while it downloads, then -1: the setup runs (it can no longer be cancelled).
    public Fin Instalar(Action<int> progress, out string detail)
    {
        detail = "";
        string folder = Path.Combine(Path.GetTempPath(), "wup_" + Guid.NewGuid().ToString("N")), file = Path.Combine(folder, "ViGEmBus_1.22.0_x64_x86_arm64.exe");
        try
        {
            try { Directory.CreateDirectory(folder); Download(file, progress); }
            catch (Exception x) { detail = x.Message; return cancel ? Fin.Cancelado : Fin.SinDescarga; }

            // The file stays open, closed to writers, from the comparison until the setup ends: what runs is what was compared.
            using (var f = new FileStream(file, FileMode.Open, FileAccess.Read, FileShare.Read))
            {
                string got;
                using (var h = SHA256.Create()) got = BitConverter.ToString(h.ComputeHash(f)).Replace("-", "");
                if (!string.Equals(got, Sha256, StringComparison.OrdinalIgnoreCase)) { detail = got; return Fin.NoOficial; }
                if (cancel) return Fin.Cancelado;
                progress(-1);
                var si = new ProcessStartInfo(file, "/qn /norestart") { UseShellExecute = true, Verb = "runas", WorkingDirectory = Environment.SystemDirectory };
#if PRUEBA
                si.Verb = "";
#endif
                using (var p = Process.Start(si))
                {
                    p.WaitForExit();
                    detail = p.ExitCode.ToString();
                    return p.ExitCode == 0 ? Fin.Instalado : p.ExitCode == 3010 || p.ExitCode == 1641 ? Fin.Reiniciar : p.ExitCode == 1602 ? Fin.Cancelado : Fin.Fallo;
                }
            }
        }
        catch (Win32Exception x) { detail = x.Message; return x.NativeErrorCode == 1223 ? Fin.SinPermiso : Fin.Fallo; }   // (1223: "No" to Windows)
        catch (Exception x) { detail = x.Message; return Fin.Fallo; }
        finally { try { Directory.Delete(folder, true); } catch (Exception) { } }
    }

    void Download(string file, Action<int> progress)
    {
        ServicePointManager.SecurityProtocol |= SecurityProtocolType.Tls12;
        request = (HttpWebRequest)WebRequest.Create(Url);
        request.Timeout = request.ReadWriteTimeout = 20000;
        if (cancel) throw new OperationCanceledException();
        using (var r = request.GetResponse())
        using (var from = r.GetResponseStream())
        using (var to = new FileStream(file, FileMode.CreateNew, FileAccess.Write))
        {
            var b = new byte[65536];
            long all = r.ContentLength, sum = 0;
            int n, last = -1;
            while ((n = from.Read(b, 0, b.Length)) > 0)
            {
                if (cancel) throw new OperationCanceledException();
                if ((sum += n) > 50000000) throw new IOException(T.S("v_grande"));
                to.Write(b, 0, n);
                int pct = all > 0 ? (int)(sum * 100 / all) : 0;
                if (pct != last) progress(last = pct);
            }
            if (all > 0 && sum != all) throw new IOException(T.S("v_cortada"));
        }
    }
}

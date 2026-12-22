#include "NbmGpu.hpp"
#include "NbmHostDialogs.hpp"
#include "NbmGpuLeakGuard.hpp"   // voce 481: gpuLeakMemoActive

#include <QDate>
#include <QFile>
#include <QFileInfo>
#include <QCoreApplication>
#include <QGuiApplication>
#include <QProcess>
#include <QRegularExpression>
#include <QTextStream>
#include "Logger.hpp"
#include "qt_helpers.hpp"
#include <QtGui/qtguiglobal.h>
// NBMODES-IC8TEM (7/12): la Qt 5.15 dei pacchetti Linux e' senza OpenGL: li' la prova dice «niente OpenGL»
#if QT_CONFIG(opengl)
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QOpenGLFunctions>
#endif
#include <QSettings>
#include <QThread>

#ifdef _WIN32
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  include <windows.h>
#  include <dxgi.h>
#endif

namespace nbm
{
  namespace
  {
#ifdef _WIN32
    void dxgiInfo (GpuInfo & g)
    {
      auto dll = LoadLibraryW (L"dxgi.dll");
      if (!dll) return;
      using Create = HRESULT (WINAPI *) (REFIID, void **);
      auto create = reinterpret_cast<Create> (reinterpret_cast<void *> (GetProcAddress (dll, "CreateDXGIFactory1")));
      IDXGIFactory1 * f = nullptr;
      if (create && SUCCEEDED (create (__uuidof (IDXGIFactory1), reinterpret_cast<void **> (&f))) && f)
        {
          IDXGIAdapter1 * a = nullptr;
          qint64 best = -1;
          for (UINT i = 0; f->EnumAdapters1 (i, &a) != DXGI_ERROR_NOT_FOUND; ++i)
            {
              DXGI_ADAPTER_DESC1 d;
              if (SUCCEEDED (a->GetDesc1 (&d)))
                {
                  bool const sw = d.Flags & DXGI_ADAPTER_FLAG_SOFTWARE;
                  qint64 const score = (sw ? 0 : (qint64 (1) << 40)) + qint64 (d.DedicatedVideoMemory) + qint64 (d.SharedSystemMemory) / 4;
                  if (score > best)
                    {
                      best = score;
                      g.name = QString::fromWCharArray (d.Description).trimmed ();
                      g.dedicatedMB = qint64 (d.DedicatedVideoMemory / (1024 * 1024));
                      g.sharedMB = qint64 (d.SharedSystemMemory / (1024 * 1024));
                      g.software = sw;
                    }
                }
              a->Release ();
            }
          f->Release ();
        }
      // la DLL resta caricata: la usa anche Qt
    }

    // Contatori PDH caricati a runtime: su Windows 7 "GPU Engine" non esiste e si risponde -1.
    struct Pdh
    {
      using Open = LONG (WINAPI *) (LPCWSTR, DWORD_PTR, HANDLE *);
      using Add = LONG (WINAPI *) (HANDLE, LPCWSTR, DWORD_PTR, HANDLE *);
      using Collect = LONG (WINAPI *) (HANDLE);
      using Array = LONG (WINAPI *) (HANDLE, DWORD, LPDWORD, LPDWORD, void *);
      HMODULE dll {LoadLibraryW (L"pdh.dll")};
      Open open {dll ? reinterpret_cast<Open> (reinterpret_cast<void *> (GetProcAddress (dll, "PdhOpenQueryW"))) : nullptr};
      Add add {dll ? reinterpret_cast<Add> (reinterpret_cast<void *> (GetProcAddress (dll, "PdhAddEnglishCounterW"))) : nullptr};
      Collect collect {dll ? reinterpret_cast<Collect> (reinterpret_cast<void *> (GetProcAddress (dll, "PdhCollectQueryData"))) : nullptr};
      Array array {dll ? reinterpret_cast<Array> (reinterpret_cast<void *> (GetProcAddress (dll, "PdhGetFormattedCounterArrayW"))) : nullptr};
      HANDLE query {nullptr};
      HANDLE counter {nullptr};
      bool ok {false};
      Pdh ()
      {
        if (!open || !add || !collect || !array) return;
        if (open (nullptr, 0, &query) != 0) return;
        if (add (query, L"\\GPU Engine(*engtype_3D)\\Utilization Percentage", 0, &counter) != 0) return;
        collect (query);
        ok = true;
      }
    };
#endif
  }

  namespace
  {
    // prova reale di un contesto OpenGL nel processo corrente
    void probeOpenGl (GpuInfo & g)
    {
#if !QT_CONFIG(opengl)
      g.glOk = false;
#else
      QOffscreenSurface surface;
      surface.create ();
      QOpenGLContext ctx;
      if (surface.isValid () && ctx.create () && ctx.makeCurrent (&surface))
        {
          auto * f = ctx.functions ();
          auto str = [f] (GLenum e) {
            auto const * s = reinterpret_cast<char const *> (f->glGetString (e));
            return s ? QString::fromLatin1 (s) : QString {};
          };
          g.glRenderer = str (GL_RENDERER);
          g.glVersion = str (GL_VERSION);
          auto const fmt = ctx.format ();
          g.glOk = ctx.isValid () && (fmt.majorVersion () >= 2 || ctx.isOpenGLES ());
          ctx.doneCurrent ();
        }
#endif
    }
  }

  int runGpuProbe (int argc, char * argv[])
  {
    QGuiApplication app {argc, argv};
    GpuInfo g;
    probeOpenGl (g);
    QTextStream out {stdout};
    out << "NBMGPU " << (g.glOk ? 1 : 0) << '\n' << g.glRenderer << '\n' << g.glVersion << '\n';
    out.flush ();
    return 0;
  }

  GpuInfo const& detectGpu ()
  {
    static GpuInfo const info = [] {
      GpuInfo g;
#ifdef _WIN32
      dxgiInfo (g);
#endif
      bool probed = false;
      // solo dal programma stesso (non dai test, che hanno un altro eseguibile)
      if (QFileInfo {QCoreApplication::applicationFilePath ()}.baseName ().startsWith ("nbmodes", Qt::CaseInsensitive)
          && !QCoreApplication::arguments ().contains ("--nbm-gpu-probe-inline"))
        {
          QProcess p;
          p.start (QCoreApplication::applicationFilePath (), {"--nbm-gpu-probe"});
          if (p.waitForFinished (8000) && p.exitStatus () == QProcess::NormalExit)
            {
              auto const lines = QString::fromUtf8 (p.readAllStandardOutput ()).remove ('\r').split ('\n');
              auto const at = lines.indexOf (QRegularExpression {"^NBMGPU [01]$"});
              if (at >= 0)
                {
                  g.glOk = lines[at].endsWith ('1');
                  g.glRenderer = lines.value (at + 1).trimmed ();
                  g.glVersion = lines.value (at + 2).trimmed ();
                  probed = true;
                }
            }
          else
            p.kill ();
        }
      if (probed)
        LOG_INFO ("GPU: sonda in processo separato: OpenGL " << (g.glOk ? "si" : "no") << ", " << g.glRenderer);
      else
        {
          probeOpenGl (g);   // ripiego: prova nel processo (vecchio comportamento)
          LOG_INFO ("GPU: sonda nel processo: OpenGL " << (g.glOk ? "si" : "no") << ", " << g.glRenderer);
        }
      auto const r = g.glRenderer.toLower ();
      if (r.contains ("llvmpipe") || r.contains ("softpipe") || r.contains ("swrast")
          || r.contains ("gdi generic") || r.contains ("basic render")) g.software = true;
      if (g.name.isEmpty ()) g.name = g.glRenderer;
      return g;
    } ();
    return info;
  }

  // IC8TEM-Claude (17/12, voce 462, IC8TEM: «valutare nuove ottimizzazioni cpu gpu ram»): HostProfile::key chiede solo
  // il nome della scheda, a ogni avvio (1,5 s dopo la finestra). Passando da detectGpu () lanciava ogni volta un secondo
  // nbmodes.exe (--nbm-gpu-probe) e lo aspettava nel thread grafico: misurato 0,7-0,9 s di finestra ferma e 0,3-0,4 s di
  // CPU su i7 con 2 core, picco di 75 MB del processo figlio; sui PC vecchi circa 2-3 s. Sotto i 6 GB di RAM la sonda
  // non serve a nient'altro (gpuWaterfallWanted risponde prima). Il nome viene da DXGI come in detectGpu (); solo se
  // DXGI non lo dà si ripiega su detectGpu (), che usa il renderer OpenGL: la chiave resta identica in tutti i casi.
  QString gpuName ()
  {
#ifdef Q_OS_MACOS
    // IC8TEM-Claude (20/12, voce 551, IC8TEM: «più programmi aperti sul mac mandino in crisi nbmodes»): sul Mac la sonda
    // OpenGL gira dentro il programma (l'eseguibile si chiama wsjtx). La voce 543 l'aveva tolta dalla cascata in «Auto»,
    // ma HostProfile::key la chiamava lo stesso a ogni avvio passando da qui: driver OpenGL caricato nel processo e,
    // sui MacBook a due schede, la scheda piu' potente accesa per niente. Il nome qui serve solo da chiave.
    return QStringLiteral ("macOS");
#else
    static QString const dxgiName = [] {
      GpuInfo g;
#ifdef _WIN32
      dxgiInfo (g);
#endif
      return g.name;
    } ();
    return dxgiName.isEmpty () ? detectGpu ().name : dxgiName;
#endif
  }

  int gpuLoadPercent ()
  {
#ifdef _WIN32
    static Pdh pdh;
    if (!pdh.ok) return -1;
    if (pdh.collect (pdh.query) != 0) return -1;
    // PDH_FMT_DOUBLE = 0x200; PDH_MORE_DATA = 0x800007D2
    DWORD bytes = 0, count = 0;
    pdh.array (pdh.counter, 0x200, &bytes, &count, nullptr);
    if (!bytes) return -1;
    QByteArray buf (int (bytes), '\0');
    if (pdh.array (pdh.counter, 0x200, &bytes, &count, buf.data ()) != 0) return -1;
    struct Item { LPWSTR name; struct { DWORD status; DWORD pad; double value; } v; };
    double sum = 0;
    auto const * items = reinterpret_cast<Item const *> (buf.constData ());
    for (DWORD i = 0; i < count; ++i) sum += items[i].v.value;
    return int (std::min (100.0, sum) + 0.5);
#else
    return -1;
#endif
  }

  qint64 availableRamMB ()
  {
#ifdef _WIN32
    MEMORYSTATUSEX m;
    m.dwLength = sizeof m;
    return GlobalMemoryStatusEx (&m) ? qint64 (m.ullAvailPhys / (1024 * 1024)) : -1;
#else
    QFile f {"/proc/meminfo"};
    if (!f.open (QIODevice::ReadOnly)) return -1;
    while (!f.atEnd ())
      {
        auto const l = f.readLine ();
        if (l.startsWith ("MemAvailable:"))
          return l.mid (13).trimmed ().split (' ').value (0).toLongLong () / 1024;
      }
    return -1;
#endif
  }

  GpuWaterfall gpuWaterfallSetting (QSettings * s)
  {
    return s ? GpuWaterfall (s->value ("NBM/GpuWaterfall", 0).toInt ()) : GpuWaterfall::Auto;
  }

  bool gpuWaterfallWanted (QSettings * s, QString * why)
  {
    auto const set = gpuWaterfallSetting (s);
    auto say = [why] (QString const& t) { if (why) *why = t; };
    if (set == GpuWaterfall::Off) {say (QObject::tr ("drawn by the CPU (your choice)")); return false;}
    // IC8TEM-Claude (10/12, voce 160, IC8TEM: «una nuova ottimizzazione delle risorse cpu e ram»): in «Auto» la cascata
    // si disegna con la GPU solo da 6 GB di RAM in su (prima 3 GB). Il driver OpenGL dentro il processo costa da 30 a
    // 75 MB di RAM e circa 100 MB di memoria impegnata (75 misurati col driver Intel di IC8TEM); con Qt 5 anche tutta la
    // finestra passa da OpenGL. Sui PC da 4 GB conviene il disegno raster di WSJT-X. Il controllo viene prima di
    // detectGpu (), che qui non serve (dalla voce 462 HostProfile::key prende il nome della scheda da gpuName (), senza
    // sonda: sotto i 6 GB la sonda non gira piu'). La scelta esplicita «GPU» non cambia.
    if (set == GpuWaterfall::Auto)
      {
        auto const ram = totalRamMB ();
        if (ram > 0 && ram < 6000) {say (QObject::tr ("drawn by the CPU: less than 6 GB of RAM")); return false;}
#ifdef Q_OS_MAC
        // IC8TEM-Claude (19/12, voce 543, IK0LYL su macOS 10.15: chiusure improvvise): sul Mac la sonda OpenGL non gira in
        // un processo a parte (l'eseguibile si chiama wsjtx, non nbmodes) e QOpenGLWidget su Qt 5 porta tutta la finestra
        // in OpenGL, con i driver dei Mac Intel la parte meno provata. In «Auto» la cascata resta alla CPU; «GPU» la accende
        {say (QObject::tr ("drawn by the CPU (Auto on macOS)")); return false;}
#endif
        // IC8TEM-Claude (17/12, voce 481, IC8TEM: «abbiamo troppa ram consumata»): con questa scheda la guardia
        // (NbmGpuLeakGuard.hpp) ha gia' visto la memoria crescere senza fermarsi con la cascata su GPU: in «Auto» resta
        // alla CPU anche nelle sessioni dopo, per 7 giorni (18/12, IC8TEM; poi si riprova: un driver nuovo puo' averla
        // corretta). nbm::gpuLeakMemoActive in NbmGpuLeakGuard.hpp.
        // Valore «scheda|aaaa-mm-gg». La scelta esplicita «GPU» lo toglie (MainWindow) e la guardia resta accesa
        auto const leak = s ? s->value ("NBM/GpuLeakCard").toString () : QString {};
        if (gpuLeakMemoActive (leak, gpuName (), QDate::currentDate ()))
          {say (QObject::tr ("drawn by the CPU: with this graphics card the GPU waterfall kept taking more memory")); return false;}
      }
    auto const& g = detectGpu ();
    if (!g.glOk) {say (QObject::tr ("drawn by the CPU: OpenGL not available")); return false;}
    if (set == GpuWaterfall::On) {say (QObject::tr ("drawn by the GPU (your choice)")); return true;}
    if (g.software) {say (QObject::tr ("drawn by the CPU: only a software graphics driver is present")); return false;}
    auto const load = gpuLoadPercent ();
    if (load > 70) {say (QObject::tr ("drawn by the CPU: the GPU is already %1% busy").arg (load)); return false;}
    say (QObject::tr ("drawn by the GPU (OpenGL)"));
    return true;
  }
}

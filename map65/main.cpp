#include <fftw3.h>
#ifdef QT5
#include <QtWidgets>
#else
#include <QtGui>
#endif
#include <QApplication>
#include <QStandardPaths>
#ifdef _WIN32
#include <windows.h>
#endif

#include "revision_utils.hpp"
#include "mainwindow.h"
#include "fortran_mutex.hpp"
#include "globals.h"
#include "runtime_paths.h"
#include "sample_rates.h"
#include "Network/NbmIqLaunch.hpp"
#include "widgets/NbmIqSource.hpp"

#include <cstdio>

extern "C" void set_runtime_params_(int rate_hz, int nfft, int nfft_big);
extern "C" int symspec_fft_size_(int rate_hz);

extern "C" {
  // Fortran procedures we need
  void four2a_ (_Complex float *, int * nfft, int * ndim, int * isign, int * iform, int len);
}

extern int g_sampleRate;
extern int active_nfft;
int g_activeNfft = 32768;   // default

int main(int argc, char *argv[])
{
#ifdef _WIN32
#  ifdef MAP_GUI_SUBSYSTEM
    FreeConsole();
#  endif
#endif

#ifdef _WIN32
#  ifdef MAP_GUI_SUBSYSTEM
#    pragma message("MAP_GUI_SUBSYSTEM is defined in C++")
#  else
#    pragma message("MAP_GUI_SUBSYSTEM is NOT defined in C++")
#  endif
#endif
  // IC8TEM-Claude (22/12, voce 565, IC8TEM: «sdrplay, le extio, ic7610 per uso di map65 e qmap»): NBMODES apre MAP65 con
  // --nbmodes-iq=PORTA; --test-mode va messo prima di qualunque percorso
  NbmIqLaunch::current () = NbmIqLaunch::parse (argc, argv);
  if (NbmIqLaunch::current ().testMode) QStandardPaths::setTestModeEnabled (true);
  QApplication a {argc, argv};
  a.setApplicationName ("MAP65");
  a.setApplicationVersion ("3.8.5");
  a.setAttribute (Qt::AA_DontUseNativeMenuBar);
  
  QString appDir = QApplication::applicationDirPath();
  QString dataDir = writableMap65DataDir();
  // IC8TEM-Claude (29/12, voce 813, IC8TEM: «sia in map65, sia in qmap deve partire un popup con la fonte scelta e
  // l'assegnazione della polarizzazione»): prima di leggere il campionamento e le impostazioni, che dipendono dalla scelta
  nbm::IqSource iqSource {map65SettingsFile(appDir, dataDir), nbm::IqProgram::Map65, appDir, NbmIqLaunch::current ().testMode};
  iqSource.start ();
  QSettings settings(map65SettingsFile(appDir, dataDir), QSettings::IniFormat);
  settings.beginGroup("Common");
  int srFlag = readFSam96000(settings, 1);
  settings.endGroup();
  if (NbmIqLaunch::current ().active ()) srFlag = 1;   // voce 565: NBMODES manda 96000 Hz, qualunque cosa dica il .ini
  g_sampleRate = sampleRateForCode(srFlag);
  if (g_sampleRate == 95238) g_sampleRate = 96000;   // 95238 still sizes buffers at 96000

// ------------------------------------------------------------
// NEW: compute active FFT sizes for MAP65
// ------------------------------------------------------------
int active_rate = g_sampleRate;

active_nfft = symspec_fft_size_(active_rate);

g_activeNfft = active_nfft;

// big FFT size (56 symbols * sample rate)
int active_nfft_big = 56 * active_rate;

// ------------------------------------------------------------
// Push runtime parameters into Fortran BEFORE MainWindow starts
// ------------------------------------------------------------
set_runtime_params_(active_rate, active_nfft, active_nfft_big);

// ------------------------------------------------------------
// allocate buffers now that sample rate is known
// ------------------------------------------------------------
id.resize(4 * 60 * g_sampleRate);

  MainWindow w;
  
  w.show ();
  iqSource.attach (&w);
  QObject::connect (&a, &QApplication::lastWindowClosed, &a, &QApplication::quit);
  auto result = a.exec ();

  // clean up lazily initialized FFTW3 resources
  {
    std::lock_guard<std::mutex> lock(g_fortran_decode_mutex);
    int nfft {-1};
    int ndim {1};
    int isign {1};
    int iform {1};
    // free FFT plan resources
    four2a_ (nullptr, &nfft, &ndim, &isign, &iform, 0);
  }
  fftwf_forget_wisdom ();
  fftwf_cleanup ();

  return result;
}

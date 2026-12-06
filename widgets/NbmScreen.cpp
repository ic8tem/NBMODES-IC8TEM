// NBMODES-IC8TEM - schermo piccolo (GPLv3)
// IC8TEM-Claude (6/12, compilazione 1.4.0): spostate da NbmTheme.cpp (eseguibile) a libwsjt_qt, perche' le chiama
// anche Configuration.cpp: la compilazione di collaudo si fermava al link di test_astro con
// «undefined reference to nbm::isSmallScreen()». Dichiarazioni in widgets/NbmTheme.hpp.
#include "widgets/NbmTheme.hpp"
#include <QByteArray>
#include <QGuiApplication>
#include <QRect>
#include <QScreen>

namespace nbm
{
  // IC8TEM-Claude (5/12): scelta dell'operatore nelle Impostazioni (Visualizzazione > Schermo), letta all'avvio
  static int g_screenSizeMode = 0;
  void setScreenSizeMode (int mode) {g_screenSizeMode = mode;}

  bool isSmallScreen ()
  {
    auto const env = qgetenv ("NBM_SMALL_SCREEN");
    if (!env.isEmpty ()) return env != "0";
    if (g_screenSizeMode == 1) return true;
    if (g_screenSizeMode == 2) return false;
    auto * s = QGuiApplication::primaryScreen ();
    if (!s) return false;
    auto const g = s->geometry ();
    return g.width () < 1600 || g.height () < 900;
  }
}

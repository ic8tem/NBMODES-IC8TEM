#include <QtTest>
#include <QCheckBox>
#include <QLabel>
#include <QScreen>
#include <QRegion>
#include <QSettings>
#include <QTemporaryDir>

#include "widgets/astro.h"
#include "widgets/nbm_eme_trx.hpp"
#include "widgets/itoneAndicw.h"

int volatile itone[MAX_NUM_SYMBOLS] {};
float gran () { return 0; }

// ---------------------------------------------------------------------------
// Voce 25 (F2): Doppler EME di NBMODES confrontato con MSHV-IC8TEM.
//
// Numeri di riferimento presi fuori dal repository: funzioni astro di
// MSHV-IC8TEM (src/HvTxW/HvAstroDataW/hvastrodataw.cpp: astro, MoonDop,
// moon2, grid2deg) compilate da sole al banco l'8/12/2026, con ora a secondi
// interi e frequenza in MHz interi come fa MSHV. dop = Doppler a una via
// Me->Luna->DX (xdop1+xdop2), dop00 = eco propria (2*xdop1), in Hz.
// NBMODES usa le effemeridi JPL (contrib/Ephemeris/JPLEPH), MSHV la formula
// analitica moon2: la differenza e' l'errore di moon2, non di NBMODES.
// ---------------------------------------------------------------------------
extern "C" {
  void astrosub(int nyear, int month, int nday, double uth, double freqMoon,
                const char * mygrid, const char * hisgrid, bool use_home_coordinates,
                double home_latitude, double home_longitude,
                double * azsun, double * elsun, double * azmoon,
                double * elmoon, double * azmoondx, double * elmoondx, int * ntsky,
                int * ndop, int * ndop00, double * ramoon, double * decmoon, double * dgrd,
                double * poloffset, double * xnr, bool extraazel, double * techo, double * width1,
                double * width2, bool bTx, const char * AzElFileName,
                const char * jpleph, int * ephemeris_result);
}

namespace
{
  struct MshvDoppler
  {
    int year, month, day, hour, minute;
    char const * mygrid;
    char const * hisgrid;
    int mhz;
    double dop;      // MSHV-IC8TEM: Doppler Me->Luna->DX, Hz
    double dop00;    // MSHV-IC8TEM: eco propria, Hz
  };

  MshvDoppler const mshv_reference[] = {
    {2026, 12, 8, 12, 0, "JN70ES", "FN42LL", 144, 45.524, -138.128},
    {2026, 12, 8, 12, 0, "JN70ES", "FN42LL", 432, 136.571, -414.385},
    {2026, 12, 8, 12, 0, "JN70ES", "FN42LL", 1296, 409.712, -1243.155},
    {2026, 12, 8, 12, 0, "JN70ES", "FN42LL", 10368, 3277.692, -9945.242},
    {2026, 12, 8, 12, 0, "JN70ES", "PM95VQ", 144, -158.665, -138.128},
    {2026, 12, 8, 12, 0, "JN70ES", "PM95VQ", 432, -475.995, -414.385},
    {2026, 12, 8, 12, 0, "JN70ES", "PM95VQ", 1296, -1427.984, -1243.155},
    {2026, 12, 8, 12, 0, "JN70ES", "PM95VQ", 10368, -11423.872, -9945.242},
    {2026, 12, 8, 12, 0, "JN70ES", "QF56OD", 144, -131.548, -138.128},
    {2026, 12, 8, 12, 0, "JN70ES", "QF56OD", 432, -394.644, -414.385},
    {2026, 12, 8, 12, 0, "JN70ES", "QF56OD", 1296, -1183.931, -1243.155},
    {2026, 12, 8, 12, 0, "JN70ES", "QF56OD", 10368, -9471.452, -9945.242},
    {2026, 12, 8, 12, 0, "JN70ES", "KP20LE", 144, -133.433, -138.128},
    {2026, 12, 8, 12, 0, "JN70ES", "KP20LE", 432, -400.300, -414.385},
    {2026, 12, 8, 12, 0, "JN70ES", "KP20LE", 1296, -1200.899, -1243.155},
    {2026, 12, 8, 12, 0, "JN70ES", "KP20LE", 10368, -9607.192, -9945.242},
    {2027, 3, 21, 18, 30, "JN70ES", "FN42LL", 144, 192.262, 247.904},
    {2027, 3, 21, 18, 30, "JN70ES", "FN42LL", 432, 576.785, 743.711},
    {2027, 3, 21, 18, 30, "JN70ES", "FN42LL", 1296, 1730.356, 2231.133},
    {2027, 3, 21, 18, 30, "JN70ES", "FN42LL", 10368, 13842.846, 17849.060},
    {2027, 3, 21, 18, 30, "JN70ES", "PM95VQ", 144, -54.750, 247.904},
    {2027, 3, 21, 18, 30, "JN70ES", "PM95VQ", 432, -164.251, 743.711},
    {2027, 3, 21, 18, 30, "JN70ES", "PM95VQ", 1296, -492.752, 2231.133},
    {2027, 3, 21, 18, 30, "JN70ES", "PM95VQ", 10368, -3942.012, 17849.060},
    {2027, 3, 21, 18, 30, "JN70ES", "QF56OD", 144, -65.198, 247.904},
    {2027, 3, 21, 18, 30, "JN70ES", "QF56OD", 432, -195.594, 743.711},
    {2027, 3, 21, 18, 30, "JN70ES", "QF56OD", 1296, -586.781, 2231.133},
    {2027, 3, 21, 18, 30, "JN70ES", "QF56OD", 10368, -4694.249, 17849.060},
    {2027, 3, 21, 18, 30, "JN70ES", "KP20LE", 144, 186.444, 247.904},
    {2027, 3, 21, 18, 30, "JN70ES", "KP20LE", 432, 559.332, 743.711},
    {2027, 3, 21, 18, 30, "JN70ES", "KP20LE", 1296, 1677.996, 2231.133},
    {2027, 3, 21, 18, 30, "JN70ES", "KP20LE", 10368, 13423.965, 17849.060},
    {2026, 6, 15, 3, 15, "JN70ES", "FN42LL", 144, 71.018, 250.466},
    {2026, 6, 15, 3, 15, "JN70ES", "FN42LL", 432, 213.054, 751.398},
    {2026, 6, 15, 3, 15, "JN70ES", "FN42LL", 1296, 639.161, 2254.193},
    {2026, 6, 15, 3, 15, "JN70ES", "FN42LL", 10368, 5113.287, 18033.547},
    {2026, 6, 15, 3, 15, "JN70ES", "PM95VQ", 144, 100.534, 250.466},
    {2026, 6, 15, 3, 15, "JN70ES", "PM95VQ", 432, 301.601, 751.398},
    {2026, 6, 15, 3, 15, "JN70ES", "PM95VQ", 1296, 904.804, 2254.193},
    {2026, 6, 15, 3, 15, "JN70ES", "PM95VQ", 10368, 7238.428, 18033.547},
    {2026, 6, 15, 3, 15, "JN70ES", "QF56OD", 144, 69.802, 250.466},
    {2026, 6, 15, 3, 15, "JN70ES", "QF56OD", 432, 209.405, 751.398},
    {2026, 6, 15, 3, 15, "JN70ES", "QF56OD", 1296, 628.215, 2254.193},
    {2026, 6, 15, 3, 15, "JN70ES", "QF56OD", 10368, 5025.717, 18033.547},
    {2026, 6, 15, 3, 15, "JN70ES", "KP20LE", 144, 213.777, 250.466},
    {2026, 6, 15, 3, 15, "JN70ES", "KP20LE", 432, 641.330, 751.398},
    {2026, 6, 15, 3, 15, "JN70ES", "KP20LE", 1296, 1923.991, 2254.193},
    {2026, 6, 15, 3, 15, "JN70ES", "KP20LE", 10368, 15391.927, 18033.547},
  };

  struct NbmDoppler { int dop; int dop00; int result; };

  NbmDoppler nbm_doppler (MshvDoppler const& r, char const * jpleph = NBM_TEST_JPLEPH)
  {
    double azsun, elsun, azmoon, elmoon, azmoondx, elmoondx, ramoon, decmoon, dgrd,
      poloffset, xnr, techo, width1, width2;
    int ntsky, dop {0}, dop00 {0}, result {-1};
    QByteArray const my {r.mygrid}, his {r.hisgrid};
    astrosub (r.year, r.month, r.day, r.hour + r.minute / 60.0, r.mhz * 1.e6,
              my.constData (), his.constData (), false, 0., 0.,
              &azsun, &elsun, &azmoon, &elmoon, &azmoondx, &elmoondx, &ntsky,
              &dop, &dop00, &ramoon, &decmoon, &dgrd, &poloffset, &xnr, false,
              &techo, &width1, &width2, false, "", jpleph, &result);
    return {dop, dop00, result};
  }

  // Tolleranza: 1 Hz per l'arrotondamento a Hz interi (NBMODES nint, MSHV int) piu'
  // lo scarto di moon2 (MSHV) contro JPL (NBMODES). Misurato l'8/12/2026 su questa
  // tabella: fino a 3,78 Hz per GHz su Me->Luna->DX e 3,56 Hz per GHz sull'eco propria
  // (circa 0,5 m/s di velocita' radiale della Luna: 38-40 Hz a 10368 MHz, 1 Hz a 144 MHz).
  // Si tiene 4,5 e 4,0 Hz per GHz. JPL e SLALIB (terzo calcolo) restano entro 0,4 Hz per GHz.
  double tolerance (int mhz, bool echo)
  {
    return 1.0 + (echo ? 4.0e-9 : 4.5e-9) * mhz * 1.e6;
  }

  // Formule di MSHV-IC8TEM, HvAstroDataW::ComputeDoppler (scostamento dallo
  // sked in Hz), con il Doppler dell'eco del DX congelato nell'istante stesso.
  struct RxTx { double rx; double tx; };
  enum MshvMethod {DOP_FULL, DOP_OWN_ECHO, DOP_CFOM, DOP_ON_DX_ECHO, DOP_CALL_DX, DOP_NONE};
  RxTx mshv_correction (MshvMethod method, double full, double self, double shift)
  {
    double const x1 = 0.5 * self;
    double const x2 = full - x1;
    RxTx c {0., 0.};
    switch (method)
      {
      case DOP_FULL: c = {full, -full}; break;
      case DOP_OWN_ECHO: c = {self, 0.}; break;
      case DOP_CFOM: c = {x1, -x1}; break;
      case DOP_ON_DX_ECHO:
      case DOP_CALL_DX: c = {full, 2.0 * x2 - full}; break;
      default: break;
      }
    c.tx += shift;
    return c;
  }
}

class TestAstro : public QObject
{
  Q_OBJECT

private slots:
  void restores_visible_position ();
  void preserves_position_across_available_screens ();
  void recovers_unavailable_position_data ();
  void recovers_unavailable_position ();
  void keeps_title_bar_visible_after_layout_growth ();
  void doppler_matches_mshv_reference ();
  void doppler_methods_match_mshv ();
  void doppler_methods_differences_from_mshv ();
  void doppler_jpl_matches_analytic_fallback ();
  void rig_step_rounding_is_symmetric ();
  void cfom_echo_offset_after_rig_rounding ();
  void blank_dx_grid_has_no_doppler ();
  void tx_shift_checkbox_selects_method ();
  void noise_temperature_per_band ();
};

// IC8TEM-Claude (22/12, voce 558): senza locatore DX il Doppler del DX e' zero anche quando non si scrive azel.dat
void TestAstro::blank_dx_grid_has_no_doppler ()
{
  auto r = mshv_reference[3];   // 10 GHz: lo sbaglio era di migliaia di Hz
  auto const with_grid = nbm_doppler (r);
  QVERIFY (qAbs (with_grid.dop) > 1000);
  r.hisgrid = "      ";
  auto const blank = nbm_doppler (r);
  QCOMPARE (blank.result, 0);
  QCOMPARE (blank.dop, 0);
  QCOMPARE (blank.dop00, with_grid.dop00);
  r.hisgrid = "";
  QCOMPARE (nbm_doppler (r).dop, 0);
}

// voce 558: con «No Doppler» la spunta Tx Shift vale subito, senza ripremere il pulsante
void TestAstro::tx_shift_checkbox_selects_method ()
{
  QTemporaryDir directory;
  QVERIFY (directory.isValid ());
  QSettings settings {directory.filePath ("settings.ini"), QSettings::IniFormat};
  settings.setValue ("Astro/DopplerTracking", true);
  Astro window {&settings, nullptr};
  auto const shift = window.findChild<QCheckBox *> ("cbEnableShift");
  QVERIFY (shift);
  int updates = 0;
  connect (&window, &Astro::tracking_update, this, [&updates] {++updates;});
  QCOMPARE (window.DopplerMethod (), 0);
  shift->setChecked (true);
  QCOMPARE (window.DopplerMethod (), 10);
  QVERIFY (window.doppler_tracking ());
  QCOMPARE (updates, 1);
  shift->setChecked (false);
  QCOMPARE (window.DopplerMethod (), 0);
  QCOMPARE (updates, 2);
  window.selectOwnEcho ();        // con un metodo Doppler scelto la spunta non lo cambia
  shift->setChecked (true);
  QCOMPARE (window.DopplerMethod (), 3);
  disconnect (&window, nullptr, this, nullptr);
}

// voce 558: la temperatura di rumore scritta dall'operatore si legge, e i valori di serie sono unici
void TestAstro::noise_temperature_per_band ()
{
  QTemporaryDir directory;
  QVERIFY (directory.isValid ());
  QSettings settings {directory.filePath ("settings.ini"), QSettings::IniFormat};
  QCOMPARE (nbm::emetrx::value (&settings, "144"), 80.0);
  QCOMPARE (nbm::emetrx::value (&settings, "432"), 60.0);
  QCOMPARE (nbm::emetrx::value (&settings, "1296"), 40.0);
  settings.setValue (nbm::emetrx::key ("432"), 95.0);
  QCOMPARE (nbm::emetrx::value (&settings, "432"), 95.0);
}

void TestAstro::restores_visible_position ()
{
  bool checked = false;
  for (auto screen : QGuiApplication::screens ())
    {
      for (auto tracking : {false, true})
        {
          QTemporaryDir directory;
          QVERIFY (directory.isValid ());
          QSettings settings {directory.filePath ("settings.ini"), QSettings::IniFormat};
          auto const saved = screen->availableGeometry ().topLeft () + QPoint {20, 30};
          settings.setValue ("Astro/window/pos", saved);
          settings.setValue ("Astro/DopplerTracking", tracking);
          Astro window {&settings, nullptr};
          window.findChild<QLabel *> ("text_label")->setText (QString {"UTC: 12:34:56\n"}.repeated (10));
          window.show ();
          QCoreApplication::processEvents ();
          if (!screen->availableGeometry ().contains (QRect {saved, window.frameGeometry ().size ()}))
            continue;
          checked = true;
          QCOMPARE (window.pos (), saved);
        }
    }
  if (!checked) QSKIP ("No screen has enough available space for the populated dialog");
}

void TestAstro::preserves_position_across_available_screens ()
{
  if (QGuiApplication::screens ().size () < 2)
    QSKIP ("No multi-screen desktop is available");
  QTemporaryDir directory;
  QVERIFY (directory.isValid ());
  QSettings settings {directory.filePath ("settings.ini"), QSettings::IniFormat};
  QPoint saved;
  QRegion available_region;
  {
    Astro window {&settings, nullptr};
    auto const label = window.findChild<QLabel *> ("text_label");
    auto const tracking = window.findChild<QCheckBox *> ("cbDopplerTracking");
    label->setText (QString {"UTC: 12:34:56\n"}.repeated (10));
    window.show ();
    QCoreApplication::processEvents ();
    auto const compact_size = window.frameGeometry ().size ();
    tracking->setChecked (true);
    QCoreApplication::processEvents ();
    auto const expanded_size = window.frameGeometry ().size ();
    QVERIFY (expanded_size != compact_size);
    auto const frame_offset = window.frameGeometry ().topLeft () - window.pos ();
    bool located = false;
    for (auto screen : QGuiApplication::screens ())
      {
        auto const siblings = screen->virtualSiblings ();
        QRegion desktop;
        for (auto sibling : siblings) desktop += sibling->availableGeometry ();
        auto const straddles = [&] (QRect const& frame) {
          if (!QRegion {frame}.subtracted (desktop).isEmpty ()) return false;
          for (auto sibling : siblings)
            if (sibling->availableGeometry ().contains (frame)) return false;
          return true;
        };
        auto const first = screen->availableGeometry ();
        for (auto sibling : siblings)
          {
            if (sibling == screen) continue;
            auto const second = sibling->availableGeometry ();
            QPoint top_left;
            if (first.right () + 1 == second.left ())
              top_left = {second.left () - compact_size.width () / 2,
                          qMax (first.top (), second.top ()) + 20};
            else if (first.bottom () + 1 == second.top ())
              top_left = {qMax (first.left (), second.left ()) + 20,
                          second.top () - compact_size.height () / 2};
            else continue;
            if (!straddles (QRect {top_left, compact_size})
                || !straddles (QRect {top_left, expanded_size})) continue;
            saved = top_left - frame_offset;
            available_region = desktop;
            located = true;
            break;
          }
        if (located) break;
      }
    if (!located) QSKIP ("No available screen boundary fits both dialog layouts");
    tracking->setChecked (false);
    QCoreApplication::processEvents ();
    window.hide ();
    window.move (saved);
    window.show ();
    QCoreApplication::processEvents ();
    QCOMPARE (window.pos (), saved);
    QVERIFY (QRegion {window.frameGeometry ()}.subtracted (available_region).isEmpty ());
    tracking->setChecked (true);
    QCoreApplication::processEvents ();
    QVERIFY (window.frameGeometry ().size () != compact_size);
    QCOMPARE (window.pos (), saved);
    QVERIFY (QRegion {window.frameGeometry ()}.subtracted (available_region).isEmpty ());
    window.close ();
    QCOMPARE (settings.value ("Astro/window/pos").toPoint (), saved);
  }
  QCOMPARE (settings.value ("Astro/window/pos").toPoint (), saved);
  Astro restored {&settings, nullptr};
  restored.findChild<QLabel *> ("text_label")->setText (QString {"UTC: 12:34:56\n"}.repeated (10));
  restored.show ();
  QCoreApplication::processEvents ();
  QCOMPARE (restored.pos (), saved);
  QVERIFY (QRegion {restored.frameGeometry ()}.subtracted (available_region).isEmpty ());
}

void TestAstro::recovers_unavailable_position_data ()
{
  QTest::addColumn<QPoint> ("saved");
  QTest::addColumn<bool> ("tracking");
  auto bounds = QGuiApplication::primaryScreen ()->availableGeometry ();
  for (auto screen : QGuiApplication::screens ())
    bounds = bounds.united (screen->availableGeometry ());
  for (auto tracking : {false, true})
    {
      auto const suffix = tracking ? "-tracking" : "-compact";
      QTest::newRow (qPrintable (QString {"disconnected-right"} + suffix))
        << QPoint {bounds.right () + 1000, bounds.top ()} << tracking;
      QTest::newRow (qPrintable (QString {"disconnected-left"} + suffix))
        << QPoint {bounds.left () - 1000, bounds.top ()} << tracking;
      QTest::newRow (qPrintable (QString {"above-screens"} + suffix))
        << QPoint {bounds.left (), bounds.top () - 1000} << tracking;
      QTest::newRow (qPrintable (QString {"below-screens"} + suffix))
        << QPoint {bounds.left (), bounds.bottom () + 1000} << tracking;
      QTest::newRow (qPrintable (QString {"hidden-title-bar"} + suffix))
        << QPoint {bounds.left (), bounds.top () - 10} << tracking;
      QTest::newRow (qPrintable (QString {"clipped-right-edge"} + suffix))
        << QPoint {bounds.right () - 10, bounds.top ()} << tracking;
      QTest::newRow (qPrintable (QString {"clipped-bottom-edge"} + suffix))
        << QPoint {bounds.left (), bounds.bottom () - 10} << tracking;
    }
}

void TestAstro::recovers_unavailable_position ()
{
  QFETCH (QPoint, saved);
  QFETCH (bool, tracking);
  QTemporaryDir directory;
  QVERIFY (directory.isValid ());
  QSettings settings {directory.filePath ("settings.ini"), QSettings::IniFormat};
  settings.setValue ("Astro/window/pos", saved);
  settings.setValue ("Astro/DopplerTracking", tracking);
  QPoint recovered;
  {
    Astro window {&settings, nullptr};
    window.findChild<QLabel *> ("text_label")->setText (QString {"UTC: 12:34:56\n"}.repeated (25));
    window.show ();
    QCoreApplication::processEvents ();
    bool accessible = false;
    for (auto screen : QGuiApplication::screens ())
      {
        auto const available = screen->availableGeometry ();
        auto const frame = window.frameGeometry ();
        auto const visible = frame.intersected (available);
        accessible |= available.contains (frame.topLeft ())
          && visible.size () == frame.size ().boundedTo (available.size ());
      }
    QVERIFY (accessible);
    QVERIFY (window.pos () != saved);
    recovered = window.pos ();
    window.close ();
    QCOMPARE (settings.value ("Astro/window/pos").toPoint (), recovered);
  }
  Astro restored {&settings, nullptr};
  restored.findChild<QLabel *> ("text_label")->setText (QString {"UTC: 12:34:56\n"}.repeated (25));
  restored.show ();
  QCoreApplication::processEvents ();
  QCOMPARE (restored.pos (), recovered);
}

void TestAstro::keeps_title_bar_visible_after_layout_growth ()
{
  QTemporaryDir directory;
  QVERIFY (directory.isValid ());
  QSettings settings {directory.filePath ("settings.ini"), QSettings::IniFormat};
  Astro window {&settings, nullptr};
  window.show ();
  QCoreApplication::processEvents ();
  auto available = QGuiApplication::primaryScreen ()->availableGeometry ();
  for (auto screen : QGuiApplication::screens ())
    if (screen->availableGeometry ().bottom () > available.bottom ())
      available = screen->availableGeometry ();
  auto const initial_height = window.frameGeometry ().height ();
  window.move (available.bottomRight () - QPoint {window.frameGeometry ().width () - 1,
                                                initial_height - 1});
  window.findChild<QLabel *> ("text_label")->setText (QString {"UTC: 12:34:56\n"}.repeated (25));
  window.findChild<QCheckBox *> ("cbDopplerTracking")->setChecked (true);
  QCoreApplication::processEvents ();
  auto const frame = window.frameGeometry ();
  QVERIFY (frame.height () > initial_height);
  bool accessible = false;
  for (auto screen : QGuiApplication::screens ())
    {
      auto const bounds = screen->availableGeometry ();
      accessible |= bounds.contains (frame.topLeft ())
        && frame.intersected (bounds).size () == frame.size ().boundedTo (bounds.size ());
    }
  QVERIFY (accessible);
}

void TestAstro::doppler_matches_mshv_reference ()
{
  double worst_full {0.}, worst_self {0.};
  for (auto const& r : mshv_reference)
    {
      auto const n = nbm_doppler (r);
      QCOMPARE (n.result, 0);   // effemeridi JPL
      auto const d_full = n.dop - r.dop;
      auto const d_self = n.dop00 - r.dop00;
      qInfo ("%04d-%02d-%02d %02d:%02d %s-%s %5d MHz  dop NBM %7d MSHV %10.3f (%+.1f)  "
             "dop00 NBM %7d MSHV %10.3f (%+.1f)",
             r.year, r.month, r.day, r.hour, r.minute, r.mygrid, r.hisgrid, r.mhz,
             n.dop, r.dop, d_full, n.dop00, r.dop00, d_self);
      worst_full = qMax (worst_full, (qAbs (d_full) - 1.0) / r.mhz);
      worst_self = qMax (worst_self, (qAbs (d_self) - 1.0) / r.mhz);
      QVERIFY2 (qAbs (d_full) <= tolerance (r.mhz, false),
                qPrintable (QString {"Doppler DX %1 %2 MHz: NBMODES %3, MSHV %4"}
                            .arg (r.hisgrid).arg (r.mhz).arg (n.dop).arg (r.dop)));
      QVERIFY2 (qAbs (d_self) <= tolerance (r.mhz, true),
                qPrintable (QString {"eco propria %1 MHz: NBMODES %2, MSHV %3"}
                            .arg (r.mhz).arg (n.dop00).arg (r.dop00)));
    }
  // scarto peggiore oltre l'arrotondamento, in Hz per MHz (= velocita' in m/s / 299,79)
  qInfo ("scarto peggiore: Me->Luna->DX %.3f Hz/GHz, eco propria %.3f Hz/GHz",
         1000. * worst_full, 1000. * worst_self);
}

void TestAstro::doppler_jpl_matches_analytic_fallback ()
{
  // Terzo calcolo, indipendente da MSHV: senza file JPL NBMODES usa la Luna
  // analitica di SLALIB (sla_DMOON). Se JPL e SLALIB coincidono e MSHV no,
  // lo scarto e' di moon2 (MSHV), non di NBMODES.
  QTemporaryDir directory;
  QVERIFY (directory.isValid ());
  auto const missing = directory.filePath ("JPLEPH-assente").toLocal8Bit ();
  double worst {0.};
  for (auto const& r : mshv_reference)
    {
      auto const fallback = nbm_doppler (r, missing.constData ());
      QCOMPARE (fallback.result, 1);   // fallback analitico
      auto const jpl = nbm_doppler (r);
      QCOMPARE (jpl.result, 0);
      worst = qMax (worst, double (qMax (qAbs (jpl.dop - fallback.dop), qAbs (jpl.dop00 - fallback.dop00))));
      // 1 Hz di arrotondamento piu' 0,5 Hz per GHz (misurato 8/12: al piu' 4 Hz a 10368 MHz)
      auto const tol = 1.0 + 5.0e-10 * r.mhz * 1.e6;
      QVERIFY2 (qAbs (jpl.dop - fallback.dop) <= tol && qAbs (jpl.dop00 - fallback.dop00) <= tol,
                qPrintable (QString {"%1 MHz %2: JPL %3/%4, SLALIB %5/%6"}.arg (r.mhz).arg (r.hisgrid)
                            .arg (jpl.dop).arg (jpl.dop00).arg (fallback.dop).arg (fallback.dop00)));
    }
  qInfo ("JPL contro SLALIB: scarto massimo %.0f Hz", worst);
}

void TestAstro::doppler_methods_match_mshv ()
{
  // Stesso Doppler (quello di NBMODES) nelle formule dei due programmi: qui si
  // confronta solo come ogni metodo usa il Doppler, per i metodi che MSHV-IC8TEM
  // e NBMODES definiscono allo stesso modo.
  struct Pair { qint32 nbm; MshvMethod mshv; };
  Pair const same[] = {{1, DOP_FULL}, {2, DOP_CFOM}, {4, DOP_ON_DX_ECHO}};
  for (auto const& r : mshv_reference)
    {
      auto const n = nbm_doppler (r);
      for (int shift : {0, 2000000, -600000000})
        {
          for (auto const& p : same)
            {
              Astro::FrequencyDelta rx {0}, tx {0};
              Astro::dopplerCorrection (p.nbm, n.dop, n.dop00, shift, false, rx, tx);
              auto const m = mshv_correction (p.mshv, n.dop, n.dop00, shift);
              // 1 Hz: NBMODES divide l'eco propria per 2 fra interi
              QVERIFY2 (qAbs (rx - m.rx) <= 1.0 && qAbs (tx - m.tx) <= 1.0,
                        qPrintable (QString {"metodo %1 %2 MHz %3: NBMODES rx %4 tx %5, MSHV rx %6 tx %7"}
                                    .arg (p.nbm).arg (r.mhz).arg (r.hisgrid).arg (rx).arg (tx)
                                    .arg (m.rx).arg (m.tx)));
            }
          // Own Echo (con Tx Shift dall'8/12, come MSHV) e nessun metodo con Tx Shift: uguali
          Astro::FrequencyDelta rx {0}, tx {0};
          Astro::dopplerCorrection (3, n.dop, n.dop00, shift, false, rx, tx);
          auto m = mshv_correction (DOP_OWN_ECHO, n.dop, n.dop00, shift);
          QCOMPARE (double (rx), m.rx);
          QCOMPARE (double (tx), m.tx);
          Astro::dopplerCorrection (10, n.dop, n.dop00, shift, false, rx, tx);
          m = mshv_correction (DOP_NONE, n.dop, n.dop00, shift);
          QCOMPARE (double (rx), m.rx);
          QCOMPARE (double (tx), m.tx);
        }
    }
}

void TestAstro::doppler_methods_differences_from_mshv ()
{
  // Differenze volute (non errori di NBMODES), fissate qui perche' non cambino
  // di nascosto. Vedi docs/COMMIT-MANCANTI.md voce 25.
  int const dop {-9471}, dop00 {-9945}, shift {2000000};
  Astro::FrequencyDelta rx {0}, tx {0};

  // Call DX: NBMODES (come WSJT-X) ascolta sullo sked e trasmette in modo che il
  // DX senta la sua eco; MSHV-IC8TEM sposta lo sked sulla TX del DX e poi fa On DX Echo.
  Astro::dopplerCorrection (5, dop, dop00, shift, false, rx, tx);
  QCOMPARE (rx, Astro::FrequencyDelta {0});
  QCOMPARE (tx, Astro::FrequencyDelta {shift - dop00});

  // Own Echo: dall'8/12 (decisione IC8TEM) NBMODES aggiunge il Tx Shift come MSHV-IC8TEM
  // (prima la TX restava sempre sullo sked): non e' piu' una differenza.
  Astro::dopplerCorrection (3, dop, dop00, shift, false, rx, tx);
  QCOMPARE (rx, Astro::FrequencyDelta {dop00});
  QCOMPARE (tx, Astro::FrequencyDelta {shift});
  QCOMPARE (mshv_correction (DOP_OWN_ECHO, dop, dop00, shift).tx, double (shift));

  // Full Doppler in modo Echo: NBMODES non corregge la RX (l'eco si cerca in audio).
  Astro::dopplerCorrection (1, dop, dop00, 0, true, rx, tx);
  QCOMPARE (rx, Astro::FrequencyDelta {0});
  QCOMPARE (tx, Astro::FrequencyDelta {-dop});

  // On DX Echo: NBMODES ricalcola l'eco del DX a ogni aggiornamento, MSHV-IC8TEM la
  // congela a inizio QSO: stessi numeri solo nell'istante del congelamento.
  Astro::dopplerCorrection (4, dop, dop00, 0, false, rx, tx);
  QCOMPARE (tx, Astro::FrequencyDelta {2 * (dop - dop00 / 2) - dop});
}

// voce 27: passo della radio. Prima (x+50)/100*100 portava -130 a 0 e -60 a 0.
void TestAstro::rig_step_rounding_is_symmetric ()
{
  using FD = Astro::FrequencyDelta;
  QCOMPARE (Astro::roundToStep (FD {130}, 100, false), FD {100});
  QCOMPARE (Astro::roundToStep (FD {-130}, 100, false), FD {-100});
  QCOMPARE (Astro::roundToStep (FD {160}, 100, false), FD {200});
  QCOMPARE (Astro::roundToStep (FD {-160}, 100, false), FD {-200});
  QCOMPARE (Astro::roundToStep (FD {-60}, 100, false), FD {-100});
  QCOMPARE (Astro::roundToStep (FD {-14}, 10, false), FD {-10});
  QCOMPARE (Astro::roundToStep (FD {-16}, 10, false), FD {-20});
  QCOMPARE (Astro::roundToStep (FD {-29}, 20, false), FD {-20});
  QCOMPARE (Astro::roundToStep (FD {-31}, 20, false), FD {-40});
  // troncamento (risoluzione negativa nelle impostazioni): verso zero come prima
  QCOMPARE (Astro::roundToStep (FD {-190}, 100, true), FD {-100});
  QCOMPARE (Astro::roundToStep (FD {190}, 100, true), FD {100});
  // passo 0: nessun arrotondamento
  QCOMPARE (Astro::roundToStep (FD {-1234}, 0, false), FD {-1234});
}

// voce 27: con CFOM l'eco torna su 1500 Hz salvo lo scarto del passo della radio;
// quello scarto va passato ad avecho (prima gli si passava sempre 0 e l'eco si perdeva).
void TestAstro::cfom_echo_offset_after_rig_rounding ()
{
  using FD = Astro::FrequencyDelta;
  int const dop00 = -27845;           // eco a 10368 MHz, ordine di grandezza reale
  FD rx, tx;
  Astro::dopplerCorrection (2, -14000, dop00, 0, true, rx, tx);
  // senza arrotondamento l'eco cade sul tono (entro 1 Hz per dop00 dispari)
  QVERIFY (qAbs (Astro::echoAudioOffset (dop00, rx, tx)) <= 1);
  for (int step : {10, 20, 100})
    {
      FD const rxr = Astro::roundToStep (rx, step, false);
      FD const txr = Astro::roundToStep (tx, step, false);
      int const off = Astro::echoAudioOffset (dop00, rxr, txr);
      QCOMPARE (off, int (dop00 + txr - rxr));
      QVERIFY2 (qAbs (off) <= step, qPrintable (QString {"passo %1 scarto %2"}.arg (step).arg (off)));
    }
  // senza correzione alla radio l'eco resta al Doppler pieno
  QCOMPARE (Astro::echoAudioOffset (dop00, 0, 0), dop00);
  // Tx Shift del transverter (2 MHz): sta nella TX ma non sposta l'eco in audio
  int const shift = 2000000;
  Astro::dopplerCorrection (2, -14000, dop00, shift, true, rx, tx);
  QVERIFY (qAbs (Astro::echoAudioOffset (dop00, rx, tx, shift)) <= 1);
  FD const rxr = Astro::roundToStep (rx, 100, false);
  FD const txr = Astro::roundToStep (tx, 100, false);
  QVERIFY (qAbs (Astro::echoAudioOffset (dop00, rxr, txr, shift)) <= 100);
  // Own Echo col Tx Shift: l'eco cade sul tono, come senza
  Astro::dopplerCorrection (3, -14000, dop00, shift, true, rx, tx);
  QCOMPARE (Astro::echoAudioOffset (dop00, rx, tx, shift), 0);
}

QTEST_MAIN (TestAstro)
#include "test_astro.moc"

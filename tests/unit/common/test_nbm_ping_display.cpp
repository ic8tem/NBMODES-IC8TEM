// IC8TEM-Claude (10/12, voce 160): il pannello del periodo del display MS si ridisegna solo nella striscia delle colonne
// nuove (widgets/NbmPingDisplay.cpp). Qui si controlla, pixel per pixel, che quello che resta sullo schermo dopo una
// sequenza di ridisegni parziali (immagine della finestra presa dal backing store del QPA offscreen) sia uguale a quello
// che resta dopo un ridisegno completo dello stesso stato (repaint ()), anche con QT_SCALE_FACTOR 1,25, 1,5 e 2: display in finestra e incorporato, 2D e 1D, T/R 15 e 30 s, Velocita'
// 9 e 4 (pannello aggiornato ogni blocco o ogni 6), con velo «RX escluso» acceso e spento a meta' periodo, una decodifica e la riga bianca spostata.
#include <QtTest>
#include <QAbstractButton>
#include <QApplication>
#include <QBackingStore>
#include <QCheckBox>
#include <QComboBox>
#include <QSlider>
#include <QLabel>
#include <QLayout>
#include <QPushButton>
#include <QSettings>
#include <QTemporaryDir>
#include <cmath>
#include <random>
#include <vector>
#include "widgets/NbmPingDisplay.hpp"

namespace
{
  struct PaintCounter : QObject
  {
    int full {0}, partial {0};
    QSize size;
    bool eventFilter (QObject * o, QEvent * e) override
    {
      if (e->type () == QEvent::Paint)
        {
          auto const r = static_cast<QPaintEvent *> (e)->rect ();
          if (r.size () == static_cast<QWidget *> (o)->size ()) ++full; else ++partial;
        }
      return false;
    }
  };

  std::vector<short> audio (double seconds, unsigned seed)
  {
    std::mt19937 rng {seed};
    std::normal_distribution<double> g {0.0, 300.0};
    std::uniform_real_distribution<double> u {0.0, 1.0};
    std::vector<short> x (std::size_t (seconds * 12000));
    for (auto & v : x) v = short (std::lround (g (rng)));
    for (int i = 0; i < int (seconds); ++i)
      {
        double const t0 = u (rng) * (seconds - 2), f = 600 + u (rng) * 1800, amp = 500 + u (rng) * 8000, len = 0.05 + u (rng) * 0.8;
        for (int k = 0; k < int (len * 12000); ++k)
          {
            std::size_t const at = std::size_t (t0 * 12000) + std::size_t (k);
            if (at >= x.size ()) break;
            double const t = k / 12000.0;
            x[at] = short (std::max (-32767.0, std::min (32767.0, x[at] + amp * std::min (1.0, t / 0.005) * std::exp (-3 * t / len)
                                                                    * std::sin (2 * M_PI * f * t))));
          }
      }
    return x;
  }
}

class TestNbmPingDisplay : public QObject
{
  Q_OBJECT

  QTemporaryDir dir_;

  // il pannello com'e' sullo schermo: immagine del backing store della finestra (QPA offscreen: un QImage in pixel del
  // dispositivo, anche con QT_SCALE_FACTOR diverso da 1, dove grabWindow non segue la scala)
  static QImage onScreen (QWidget * panel)
  {
    auto * win = panel->window ();
    QPoint const at = panel->mapTo (win, QPoint {0, 0});
    qreal const dpr = panel->devicePixelRatioF ();
    auto * dev = win->backingStore () ? win->backingStore ()->paintDevice () : nullptr;
    if (!dev || dev->devType () != QInternal::Image) return {};
    return static_cast<QImage *> (dev)->copy (qRound (at.x () * dpr), qRound (at.y () * dpr), qRound (panel->width () * dpr),
                                              qRound (panel->height () * dpr)).convertToFormat (QImage::Format_RGB32);
  }

  // differenze fra cio' che i ridisegni parziali hanno lasciato sullo schermo e lo schermo dopo un ridisegno completo
  // (repaint (), sincrono) dello stesso stato: stessa strada di disegno, cambia solo la zona ridisegnata
  static int differences (QWidget * panel, QString * where)
  {
    QCoreApplication::processEvents ();
    QImage const screen = onScreen (panel);
    panel->repaint ();
    QImage const ref = onScreen (panel);
    if (screen.isNull () || ref.isNull ()) {*where = "backing store non raster"; return -1;}
    if (!qEnvironmentVariableIsEmpty ("NBM_TEST_SAVE"))   // per guardare le differenze: <cartella>/<pannello>-schermo.png e -disegno.png
      {
        screen.save (qEnvironmentVariable ("NBM_TEST_SAVE") + "/" + panel->objectName () + "-schermo.png");
        ref.save (qEnvironmentVariable ("NBM_TEST_SAVE") + "/" + panel->objectName () + "-disegno.png");
      }
    int n = 0, xa = 1 << 30, xb = -1, ya = 1 << 30, yb = -1;
    for (int y = 0; y < ref.height (); ++y)
      {
        auto const * a = reinterpret_cast<QRgb const *> (screen.constScanLine (y));
        auto const * b = reinterpret_cast<QRgb const *> (ref.constScanLine (y));
        for (int x = 0; x < ref.width (); ++x)
          if (a[x] != b[x])
            {
              if (!n) *where = QString {"primo pixel diverso (%1,%2): schermo %3 disegno %4"}.arg (x).arg (y)
                                 .arg (a[x], 8, 16, QLatin1Char ('0')).arg (b[x], 8, 16, QLatin1Char ('0'));
              ++n;
              xa = std::min (xa, x); xb = std::max (xb, x); ya = std::min (ya, y); yb = std::max (yb, y);
            }
      }
    if (n) *where += QString {", riquadro x %1-%2 y %3-%4 (pixel del dispositivo)"}.arg (xa).arg (xb).arg (ya).arg (yb);
    return n;
  }

  void run (bool embedded, bool oneDisplay, double T, int speed)
  {
    {
      QSettings st;
      st.clear ();
      st.setValue ("NBM/PingDisplay/Speed", speed);
      st.setValue ("NBM/PingDisplay/OneDisplay", oneDisplay);
      st.setValue ("NBM/PingDisplay/Live", false);   // niente clic automatici: qui conta solo il disegno
      st.setValue ("NBM/PingDisplay/CurveLevelDb", speed == 4 ? 6 : 0);   // riga bianca alzata in due casi
    }
    nbm::PingDisplay d;
    bool excluded = false;
    // come nel programma il velo dipende dal periodo: qui solo il secondo (utc 1200xx con xx = T)
    QString const excludedUtc = QString::asprintf ("1200%02d", int (T));
    d.rxExcluded = [&excluded, excludedUtc] (QString const& utc) {return excluded && utc == excludedUtc;};
    d.setEmbedded (embedded);
    if (embedded) d.setEmbeddedPanelHeight (150);
    d.resize (1000, embedded ? 520 : 760);
    d.show ();
    QVERIFY (QTest::qWaitForWindowExposed (&d));
    auto * full = d.findChild<QWidget *> ("nbmPingFull");
    auto * prev = d.findChild<QWidget *> ("nbmPingPrev");
    QVERIFY (full && prev);
    PaintCounter count;
    full->installEventFilter (&count);
    auto const x = audio (2 * T + 3, unsigned (T * 10 + speed));
    int const per = int (T * 12000);
    int checks = 0, feeds = 0;
    int const every = std::max (1, 10 - speed);   // come PingDisplay::feed: il pannello si aggiorna ogni 10-Velocita' blocchi
    for (int period = 0; period < 2; ++period)
      {
        QString const utc = QString::asprintf ("1200%02d", int (period * T));
        for (int k = 3584; ; k += 3584)
          {
            int const kk = std::min (k, per);
            // i cambi di stato arrivano prima del blocco: con Velocita' < 9 dopo un blocco lo schermo e' indietro di proposito
            if (period == 1 && kk >= per / 3 && kk < per / 3 + 3584) excluded = true;          // velo acceso
            if (period == 1 && kk >= 2 * per / 3 && kk < 2 * per / 3 + 3584) excluded = false; // e spento
            if (period == 1 && kk >= per / 2 && kk < per / 2 + 3584)
              d.addDecodeLine (QString::asprintf ("%s%4d%5.1f%5d%-4s%s", qPrintable (utc), -5, kk / 12000.0 - 1.0, 120, " &", "IK1ABC IZ8XYZ JN70"));
            d.feed (x.data () + period * per, kk, utc, T);
            ++feeds;
            QCoreApplication::processEvents ();
            // si confronta solo dopo un blocco che ha aggiornato il pannello: negli altri lo schermo e' indietro di proposito
            // (come prima della voce 160), mentre il ridisegno completo disegna lo stato di adesso
            if (feeds % every == 0 && (every > 1 || (k / 3584) % 4 == 0 || kk == per))
              {
                QString where;
                int const diff = differences (full, &where);
                if (diff)
                  QFAIL (qPrintable (QString {"T %1 velocita' %2 %3 %4, periodo %5, k %6: %7 pixel diversi, %8"}
                                     .arg (T).arg (speed).arg (embedded ? "incorporato" : "finestra").arg (oneDisplay ? "1D" : "2D")
                                     .arg (period).arg (kk).arg (diff).arg (where)));
                ++checks;
              }
            if (kk == per) break;
          }
      }
    if (prev->isVisible ())
      {
        QString where;
        QCOMPARE (differences (prev, &where), 0);
      }
    qInfo () << "controlli" << checks << "ridisegni completi" << count.full << "parziali" << count.partial;
    QVERIFY (checks > 10);
    // con Velocita' 9 quasi tutti i ridisegni sono parziali; con 4 sono pochi e pesano quelli completi (periodo nuovo,
    // velo, decodifica, controlli di questo test)
    QVERIFY2 (speed == 9 ? count.partial > count.full : count.partial > 0, "la striscia nuova non e' stata usata");
  }

private Q_SLOTS:
  void initTestCase ()
  {
    QVERIFY (dir_.isValid ());
    QCoreApplication::setOrganizationName ("NBMODES-test");
    QCoreApplication::setApplicationName ("test_nbm_ping_display");
    QSettings::setDefaultFormat (QSettings::IniFormat);
    QSettings::setPath (QSettings::IniFormat, QSettings::UserScope, dir_.path ());
  }

  // IC8TEM-Claude (18/12, voce 491, nota della 461 secondo giro): il display del secondo canale ha le sue chiavi
  // (NBM/PingDisplay2); al primo avvio copia una volta i valori del primo; poi le sue scelte non toccano il primo
  void second_channel_has_own_keys ()
  {
    namespace pk = nbm::pingkeys;
    // regole pure
    QCOMPARE (pk::key (pk::Channel::First, "Tone"), QStringLiteral ("NBM/PingDisplay/Tone"));
    QCOMPARE (pk::key (pk::Channel::Second, "Tone"), QStringLiteral ("NBM/PingDisplay2/Tone"));
    QCOMPARE (pk::keysToCopy ({"Tone", "Speed"}, {}), (QStringList {"Tone", "Speed"}));
    QCOMPARE (pk::keysToCopy ({"Tone", "Speed"}, {"Speed"}), (QStringList {"Tone"}));      // il secondo vince
    QVERIFY (pk::keysToCopy ({"Tone", "Speed"}, {pk::copiedMarker ()}).isEmpty ());         // una volta sola
    QVERIFY (pk::keysToCopy ({}, {}).isEmpty ());                                           // primo mai regolato
    {
      QSettings st;
      st.clear ();
      st.setValue ("NBM/PingDisplay/Live", false);
      st.setValue ("NBM/PingDisplay/Palette", 2);
      st.setValue ("NBM/PingDisplay/CurveLevelDb", 6);
      st.setValue ("NBM/PingDisplay/Msk144Also/FSK", true);
    }
    {
      nbm::PingDisplay second {nullptr, nbm::PingDisplay::Channel::Second};
      QCOMPARE (second.channel (), nbm::PingDisplay::Channel::Second);
      auto * pal = second.findChild<QComboBox *> ("nbmPingPalette");
      QVERIFY (pal);
      QCOMPARE (pal->currentIndex (), 2);                 // valore copiato dal primo
      auto * level = second.findChild<QSlider *> ("nbmPingCurveLevel");
      QVERIFY (level);
      QCOMPARE (level->value (), 6);
      pal->setCurrentIndex (1);
      level->setValue (-4);
    }
    {
      QSettings st;
      QCOMPARE (st.value ("NBM/PingDisplay/Palette").toInt (), 2);        // il primo non cambia
      QCOMPARE (st.value ("NBM/PingDisplay/CurveLevelDb").toInt (), 6);
      QCOMPARE (st.value ("NBM/PingDisplay2/Palette").toInt (), 1);
      QCOMPARE (st.value ("NBM/PingDisplay2/CurveLevelDb").toInt (), -4);
      QVERIFY (st.value ("NBM/PingDisplay2/Msk144Also/FSK").toBool ());
      QVERIFY (st.value ("NBM/PingDisplay2/" + pk::copiedMarker ()).toBool ());
      st.setValue ("NBM/PingDisplay/Palette", 0);                         // cambio del primo dopo la copia
    }
    {
      nbm::PingDisplay second {nullptr, nbm::PingDisplay::Channel::Second};   // nessuna nuova copia
      QCOMPARE (second.findChild<QComboBox *> ("nbmPingPalette")->currentIndex (), 1);
      nbm::PingDisplay first;
      QCOMPARE (first.findChild<QComboBox *> ("nbmPingPalette")->currentIndex (), 0);
      QCOMPARE (first.findChild<QSlider *> ("nbmPingCurveLevel")->value (), 6);
    }
    QSettings {}.clear ();
  }

  // voce 160: un periodo azzerato non tiene le zone della rete N1 del periodo prima (ne' le toglie al periodo copiato)
  // voce 908: ping non letti degli ultimi periodi, al massimo 20, con l'audio del loro periodo; la riga che esce da una
  // rilettura va accanto al ping e non nel periodo in corso
  void unread_pings_are_kept_and_reread ()
  {
    nbm::PingDisplay d;
    double const T = 15;
    int const per = int (T * 12000), periods = 8;
    auto const x = audio (T * periods, 908);
    auto feed = [&] (int p) {
        for (int k = 3584; k <= per; k += 3584) d.feed (x.data () + p * per, k, QString::asprintf ("1200%02d", p), T);
      };
    feed (0);
    feed (1);
    QVERIFY (d.lostPings ().isEmpty ());         // il periodo 0 e' ancora nel display
    for (int p = 2; p < periods; ++p) feed (p);
    QVERIFY (!d.lostPings ().isEmpty ());
    QVERIFY (d.lostPings ().size () <= nbm::PingDisplay::kLostMax);
    for (auto const& l : d.lostPings ()) QVERIFY (!d.holdsPeriod (l.utc));
    QVERIFY (d.lostPings ().first ().utc >= d.lostPings ().last ().utc);
    int const n = d.lostPings ().size () - 1;
    auto const l = d.lostPings ().at (n);
    int const at = l.utc.right (2).toInt ();
    QVERIFY (!d.takeLost (l.utc, l.seg.t0, "CQ IK3BNO JN55"));      // nessuno l'ha chiesto
    int calls = 0;
    connect (&d, &nbm::PingDisplay::pick, this, [&] (double t0, double t1, bool wide) {
        ++calls;
        QVERIFY (d.manualPicking ());
        QVERIFY (!wide);
        QVERIFY (t0 <= l.seg.t0 && t1 >= l.seg.t1);
        QCOMPARE (d.pickSource ().utc, l.utc);
        QVERIFY (std::equal (d.pickSource ().samples.cbegin (), d.pickSource ().samples.cend (), x.begin () + at * per));
      });
    d.rereadLost (n);
    QCOMPARE (calls, 1);
    int const rows = d.shown ().decodes.size ();
    QVERIFY (d.takeLost (l.utc, l.seg.t0, "CQ IK3BNO JN55"));
    QVERIFY (d.takeLost (l.utc, l.seg.t0, "CQ IK3BNO JN55"));
    QCOMPARE (d.lostPings ().at (n).read, QString {"CQ IK3BNO JN55"});
    QCOMPARE (d.shown ().decodes.size (), rows);
    QVERIFY (!d.takeLost (d.shown ().utc, 1.0, "CQ IK3BNO JN55"));  // periodo in corso: riga normale
    d.rereadLost (99);
    QCOMPARE (calls, 1);
  }

  // voce 908: un ping letto non finisce fra i non letti, ne' quelli di un periodo escluso dalla ricezione
  void read_pings_are_not_unread ()
  {
    double const T = 15;
    int const per = int (T * 12000);
    auto const x = audio (T * 4, 909);
    for (bool excluded : {false, true})
      {
        nbm::PingDisplay d;
        if (excluded) d.rxExcluded = [] (QString const&) {return true;};
        for (int p = 0; p < 4; ++p)
          {
            for (int k = 3584; k <= per; k += 3584) d.feed (x.data () + p * per, k, QString::asprintf ("1300%02d", p), T);
            if (!excluded)
              for (double t = 0; t < T; t += 0.4)
                {
                  nbm::PingDecode r;
                  r.utc = d.shown ().utc;
                  r.t = t;
                  r.message = QString {"RIGA %1"}.arg (t);
                  d.addDecode (r);
                }
          }
        QVERIFY (d.lostPings ().isEmpty ());
      }
  }

  void clear_drops_auto_zones ()
  {
    nbm::PingPeriod p;
    p.autoZones << nbm::PingPeriod::Auto {1.0, 1.5, 0, 0.9f};
    nbm::PingPeriod const previous = p;
    p.clear ();
    QVERIFY (p.autoZones.isEmpty ());
    QCOMPARE (previous.autoZones.size (), 1);
  }

  // IC8TEM-Claude (17/12, voce 464, IC8TEM: «rimpicciolire questa schermata almeno del 33% mantenendo inalterata la
  // grandezza delle scritte»): la finestra a parte parte piu' piccola di almeno il 33%, il layout non la fa crescere, puo'
  // scendere ancora (restringendo la cascata, non i caratteri), la frase dei clic si accorcia con «…» e niente esce
  void window_33_percent_smaller_same_fonts ()
  {
    {
      QSettings st;
      st.clear ();
      st.setValue ("NBM/PingDisplay/Live", false);
    }
    nbm::PingDisplay d;
    QCOMPARE (d.size (), nbm::PingDisplay::defaultWindowSize ());
    QVERIFY (nbm::pingsize::shrinkPercent (nbm::pingsize::kOldWidth, d.width ()) >= 33);
    QVERIFY (nbm::pingsize::shrinkPercent (nbm::pingsize::kOldHeight, d.height ()) >= 33);
    d.show ();
    QVERIFY (QTest::qWaitForWindowExposed (&d));
    QCoreApplication::processEvents ();
    // il minimo del layout sta sotto il 67% della vecchia misura (la riga in alto fissava la finestra a oltre 1450 px)
    QVERIFY2 (d.minimumSizeHint ().width () <= nbm::pingsize::kOldWidth * 67 / 100, qPrintable (QString::number (d.minimumSizeHint ().width ())));
    QVERIFY2 (d.minimumSizeHint ().height () <= nbm::pingsize::kOldHeight * 67 / 100, qPrintable (QString::number (d.minimumSizeHint ().height ())));
    QVERIFY2 (d.size () == nbm::PingDisplay::defaultWindowSize (), qPrintable (QString ("la finestra e' cresciuta: %1x%2").arg (d.width ()).arg (d.height ())));
    auto fonts = [&d] {
        QStringList l;
        for (auto * w : d.findChildren<QWidget *> ())
          if (qobject_cast<QLabel *> (w) || qobject_cast<QAbstractButton *> (w)) l << w->objectName () + '|' + w->font ().toString ();
        return l;
      };
    auto const before = fonts ();
    QVERIFY (before.size () > 10);
    // finestra stretta: la piu' piccola che il layout permette (chiesta molto piu' piccola)
    d.resize (200, 200);
    QTest::qWait (150);
    QVERIFY2 (d.width () <= nbm::pingsize::kOldWidth * 67 / 100 && d.height () <= nbm::pingsize::kOldHeight * 67 / 100,
              qPrintable (QString ("minimo %1x%2").arg (d.width ()).arg (d.height ())));
    QVERIFY (d.width () < nbm::PingDisplay::defaultWindowSize ().width () && d.height () < nbm::PingDisplay::defaultWindowSize ().height ());
    QCOMPARE (fonts (), before);   // le scritte hanno gli stessi caratteri
    // a tutte le larghezze (la piu' stretta possibile, una intermedia, quella di partenza) niente esce dalla finestra e il
    // minimo in altezza segue la larghezza (la riga in alto va a capo)
    for (int width : {200, 640, nbm::PingDisplay::defaultWindowSize ().width ()})
      {
        d.resize (width, 200);
        QTest::qWait (150);
        QRect const win {QPoint {0, 0}, d.size ()};
        QVERIFY2 (d.height () >= d.layout ()->minimumHeightForWidth (d.width ()), qPrintable (QString ("altezza %1 sotto il minimo %2 a larghezza %3")
                                                                                          .arg (d.height ()).arg (d.layout ()->minimumHeightForWidth (d.width ())).arg (d.width ())));
        for (auto * w : d.findChildren<QWidget *> ())
          if (w->isVisible () && !w->objectName ().startsWith ("qt_"))
            {
              QRect const r {w->mapTo (&d, QPoint {0, 0}), w->size ()};
              QString const name = w->objectName ().isEmpty () ? QString::fromLatin1 (w->metaObject ()->className ()) : w->objectName ();
              QVERIFY2 (win.contains (r), qPrintable (QString ("%1 esce dalla finestra: %2,%3 %4x%5 in %6x%7").arg (name)
                                                       .arg (r.x ()).arg (r.y ()).arg (r.width ()).arg (r.height ()).arg (win.width ()).arg (win.height ())));
            }
      }
    // la larghezza minima segue il layout (non resta quella vecchia) e dentro la finestra principale non resta il minimo della finestra a parte
    QCOMPARE (d.minimumWidth (), d.minimumSizeHint ().width ());
    d.setEmbedded (true);
    QTest::qWait (100);
    // incorporata: nessun minimo restato della finestra a parte, valgono quelli del layout
    QCOMPARE (d.minimumWidth (), d.minimumSizeHint ().width ());
    QCOMPARE (d.minimumHeight (), d.minimumSizeHint ().height ());
    d.setEmbedded (false);
    d.resize (200, 200);   // di nuovo al minimo per la frase dei clic
    QTest::qWait (150);
    QCOMPARE (d.minimumWidth (), d.minimumSizeHint ().width ());
    // la frase dei clic ha il fumetto con tutto il testo quando e' accorciata: qui la finestra e' al minimo
    QLabel * hint = nullptr;
    for (auto * l : d.findChildren<QLabel *> ())
      if (l->accessibleName ().contains ("▭") && l->isVisible ()) {hint = l; break;}
    QVERIFY (hint);
    QVERIFY2 (hint->width () < hint->sizeHint ().width (), qPrintable (QString ("frase non accorciata: %1 su %2").arg (hint->width ()).arg (hint->sizeHint ().width ())));
    QVERIFY (hint->accessibleName ().contains ("▭") && hint->accessibleName ().contains ("⬚"));   // la frase intera resta disponibile
    // con posto la frase sta tutta (i caratteri del banco di prova sono piu' larghi di quelli del programma: non si prova a 820 px)
    d.resize (1500, 700);
    QTest::qWait (150);
    // «Periodo precedente» e «Finestra principale» stanno a destra, come prima, a qualunque larghezza (ultima riga)
    QPushButton * mainBtn = nullptr;
    for (auto * b : d.findChildren<QPushButton *> ())
      if (b->text () == "Main window") mainBtn = b;
    QVERIFY (mainBtn);
    for (int width : {1500, 820, 640, 560})
      {
        d.resize (width, 700);
        QTest::qWait (150);
        int const right = mainBtn->mapTo (&d, QPoint {mainBtn->width (), 0}).x ();
        QVERIFY2 (right >= d.width () - 12 && right <= d.width (), qPrintable (QString ("Finestra principale non a destra: bordo %1 su %2 (larghezza %3)").arg (right).arg (d.width ()).arg (width)));
      }
    d.resize (1500, 700);
    QTest::qWait (150);
    QVERIFY (hint->width () >= hint->sizeHint ().width ());
  }

  // foto della 1.19 (1/1): FSK441 nella vista MSHV a 1366 e 1024, i comandi del modo si coprivano
  void mode_row_shortens_instead_of_clipping ()
  {
    QWidget host;
    nbm::PingDisplay d {&host};
    d.setParent (&host, Qt::Widget);   // come nella finestra principale: di suo e' una finestra a parte
    d.setEmbedded (true);
    d.show ();
    auto * mode = d.findChild<QPushButton *> ("nbmPingMode_FSK441");
    QVERIFY (mode);
    mode->click ();
    host.resize (6000, 700);   // larga: senza caratteri installati (ctest) i testi occupano il doppio
    d.setGeometry (0, 0, 6000, 600);
    host.show ();
    QVERIFY (QTest::qWaitForWindowExposed (&host));
    auto * row = d.findChild<QWidget *> ("nbmPingStatus");
    auto * n = d.findChild<QCheckBox *> ("nbmFskEngineN");
    QVERIFY (row && n && row->isVisible () && n->isVisible ());
    QString const whole = n->text ();
    QVERIFY (whole.size () > 3);
    int const need = row->layout ()->minimumSize ().width (), frame = d.width () - row->width ();
    auto const clipped = [row] {
        QStringList out;
        for (auto * w : row->findChildren<QWidget *> ())
          if (w->isVisible () && !w->inherits ("QLineEdit") && w->width () < w->minimumSizeHint ().width ())
            out << QString {"%1 «%2»: %3 su %4"}.arg (w->metaObject ()->className (), w->objectName ()).arg (w->width ()).arg (w->minimumSizeHint ().width ());
        return out.join ("; ");
      };
    for (int less : {0, 20, 60, 100, 130, 100, 20, 0})   // stringendo e riallargando
      {
        d.setGeometry (0, 0, need + frame - less, 600);
        QTest::qWait (30);
        QVERIFY2 (clipped ().isEmpty (), qPrintable (QString {"meno %1: "}.arg (less) + clipped ()));
        if (less >= 20) QCOMPARE (n->text (), QString {"(N)"});
      }
    d.setGeometry (0, 0, need + frame + 40, 600);
    QTest::qWait (30);
    QCOMPARE (n->text (), whole);
    d.setGeometry (0, 0, need + frame - 100, 600);
    QTest::qWait (30);
    d.setEmbedded (false);            // fuori dalla finestra le altre viste copiano la scritta intera
    QCOMPARE (n->text (), whole);
  }

  // prova completa della 1.19 (1/1): vista MSHV in tedesco a 800x640, il cursore del livello copriva «0 dB»
  void controls_row_shortens_instead_of_clipping ()
  {
    QWidget host;
    nbm::PingDisplay d {&host};
    d.setParent (&host, Qt::Widget);
    d.setEmbedded (true);
    d.show ();
    host.resize (6000, 700);
    d.setGeometry (0, 0, 6000, 600);
    host.show ();
    QVERIFY (QTest::qWaitForWindowExposed (&host));
    auto * row = d.findChild<QWidget *> ("nbmPingControls");
    auto * slider = d.findChild<QSlider *> ("nbmPingCurveLevel");
    QVERIFY (row && slider && slider->isVisible ());
    auto * group = slider->parentWidget ();
    auto * label = group->findChild<QLabel *> ();             // la prima: «White line level»
    auto * zero = group->findChild<QPushButton *> ();
    QVERIFY (label && zero && label->isVisible () && label->text ().contains ("line"));
    int const need = row->layout ()->minimumSize ().width (), frame = d.width () - row->width ();
    int const text = label->sizeHint ().width ();
    for (int less : {0, 10, text / 2, text, text + 20, text / 2, 0})   // stringendo e riallargando
      {
        d.setGeometry (0, 0, need + frame - less, 600);
        QTest::qWait (30);
        QVERIFY2 (slider->geometry ().right () < zero->geometry ().left () && zero->geometry ().right () < group->width ()
                  && group->geometry ().right () < row->width (), qPrintable (QString {"meno %1: cursore fino a %2, pulsante %3-%4, gruppo %5"}
                    .arg (less).arg (slider->geometry ().right ()).arg (zero->geometry ().left ()).arg (zero->geometry ().right ()).arg (group->width ())));
        QVERIFY2 (slider->width () >= 50, qPrintable (QString {"meno %1: cursore largo %2"}.arg (less).arg (slider->width ())));
        if (less >= 10) QVERIFY (!label->isVisible ());
      }
    d.setGeometry (0, 0, need + frame + 40, 600);
    QTest::qWait (30);
    QVERIFY (label->isVisible ());
    d.setGeometry (0, 0, need + frame - text, 600);
    QTest::qWait (30);
    d.setEmbedded (false);            // fuori dalla vista MSHV la scritta torna
    QVERIFY (label->isVisible ());
  }
  void window_2d_30s () {run (false, false, 30, 9);}
  void window_2d_15s_speed4 () {run (false, false, 15, 4);}
  void embedded_2d_30s () {run (true, false, 30, 9);}
  void embedded_1d_15s () {run (true, true, 15, 9);}
  void embedded_1d_30s_speed4 () {run (true, true, 30, 4);}

  // IC8TEM-Claude (16/12, voce 447 A2/A3): misura, solo con NBM_MISURE=1. Display chiuso come in MSK144 (non si vede ma
  // calcola): 4 periodi da 30 s a blocchi di 3584 campioni; tempo di feed per secondo d'audio = % di un core
  void misura447 ()
  {
    if (!qEnvironmentVariableIsSet ("NBM_MISURE")) QSKIP ("solo con NBM_MISURE");
    nbm::PingDisplay d;
    double const T = 30;
    int const per = int (T * 12000);
    auto const x = audio (4 * T + 1, 447u);
    QElapsedTimer t;
    t.start ();
    for (int period = 0; period < 4; ++period)
      {
        QString const utc = QString::asprintf ("12%02d00", period);
        for (int k = 3584; ; k += 3584)
          {
            int const kk = std::min (k, per);
            d.feed (x.data () + period * per, kk, utc, T);
            if (kk == per) break;
          }
      }
    double const ms = t.nsecsElapsed () / 1e6;
    qInfo ("misura447 ping: %.0f ms per 120 s d'audio = %.2f%% di un core", ms, ms / 1200.0);
  }
};

QTEST_MAIN (TestNbmPingDisplay)
#include "test_nbm_ping_display.moc"

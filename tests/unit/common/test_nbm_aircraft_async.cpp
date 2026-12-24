// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (11/12, voce 174): le finestre di Airscatter per la tabella KST si calcolano in un thread di lavoro
// (GridWindowsJob). Qui, solo con dati finti (aerei a caso con seme fisso, nessuna KST e nessuna rete):
// - risultati identici al calcolo in linea (16 percorsi, 0 differenze);
// - la richiesta dal thread della finestra non calcola (misura: tempo della richiesta contro il calcolo in linea);
// - mai due lotti insieme, nessun locatore calcolato due volte nello stesso giro;
// - giro nuovo (aerei nuovi) a calcolo in corso: il lotto vecchio si scarta, vale quello nuovo;
// - KST chiusa (cancel) o programma chiuso (distruzione) col calcolo in corso: si ferma, nessuna chiamata dopo.
#include <QtTest>
#include <QElapsedTimer>
#include <QRandomGenerator>
#include <QThreadPool>

#include "widgets/NbmAircraft.hpp"
#include "widgets/NbmAircraftAsync.hpp"

using namespace nbm;

namespace
{
  bool sameWindows (QList<AsWindow> const& a, QList<AsWindow> const& b)
  {
    if (a.size () != b.size ()) return false;
    for (int i = 0; i < a.size (); ++i)
      if (a[i].ac.flight != b[i].ac.flight || a[i].start != b[i].start || a[i].durationS != b[i].durationS
          || a[i].doppler144 != b[i].doppler144 || a[i].doppler432 != b[i].doppler432
          || a[i].elevation != b[i].elevation || a[i].azimuth != b[i].azimuth)
        return false;
    return true;
  }

  QList<Aircraft> fakePlanes (quint32 seed, int n, double lat0, double dLat, double lon0, double dLon)
  {
    QRandomGenerator rng {seed};
    QList<Aircraft> planes;
    for (int i = 0; i < n; ++i)
      {
        Aircraft a;
        a.flight = QString {"FAKE%1-%2"}.arg (seed).arg (i);
        a.type = "A320";
        a.lat = lat0 + rng.bounded (dLat);
        a.lon = lon0 + rng.bounded (dLon);
        a.altFt = 3000 + rng.bounded (38000);
        a.gsKt = 40 + rng.bounded (520);
        a.trackDeg = rng.bounded (360.0);
        planes << a;
      }
    return planes;
  }

  // gli stessi 8 percorsi della prova del prefiltro, piu' 8 (16 in tutto)
  QStringList const kGrids {"JN54", "JN45", "JN61", "JM78", "IN52", "JN33", "KN04", "JO62",
                            "JN63", "JN52", "JN81", "JM68", "JN44", "JO50", "KN13", "JN74"};

  // aerei sparsi su mezza Europa piu' fitti attorno all'Italia centrale (finestre vere verso molti percorsi)
  QList<Aircraft> planesFor (GeoPoint const& me, int sparse, int dense)
  {
    auto planes = fakePlanes (19, sparse, 36.0, 16.0, 0.0, 24.0);
    auto const dx = GeoPoint::fromLocator ("JN54");
    auto const mid = aircraft::destination (me, aircraft::bearingDeg (me, dx), aircraft::distanceKm (me, dx) / 2);
    planes << fakePlanes (190, dense, mid.lat - 3.0, 6.0, mid.lon - 4.0, 8.0);
    return planes;
  }

  QStringList manyGrids (int n)   // n locatori a 4 caratteri sparsi sull'Europa, diversi fra loro (n <= 100)
  {
    static char const * const kFields[] {"IN", "IO", "JN", "JO", "JM", "KN", "KO", "IM"};
    QStringList out;
    for (int i = 0; i < n; ++i)
      out << QString {"%1%2"}.arg (QLatin1String {kFields[i % 8]}).arg ((i * 37) % 100, 2, 10, QChar {'0'});
    return out;
  }
}

class TestNbmAircraftAsync : public QObject
{
  Q_OBJECT

private:
  GeoPoint const me_ {GeoPoint::fromLocator ("JN70CN")};
  QDateTime const now_ {QDate {2026, 12, 11}, QTime {9, 0}, Qt::UTC};

private Q_SLOTS:
  void init ()
  {
    aircraft::setPrefilter (true);   // come nel programma (NBM/AS/Prefilter vero di serie)
    aircraft::GridWindowsJob::resetCounters ();
  }
  void cleanup ()
  {
    aircraft::GridWindowsJob::waitForDone ();
    aircraft::setPrefilter (false);
  }

  // lotto nel thread = calcolo in linea, per tutti e 16 i percorsi; con e senza prefiltro
  void sameAsInline_data ()
  {
    QTest::addColumn<bool> ("prefilter");
    QTest::newRow ("prefiltro acceso") << true;
    QTest::newRow ("prefiltro spento") << false;
  }
  void sameAsInline ()
  {
    QFETCH (bool, prefilter);
    aircraft::setPrefilter (prefilter);
    auto const planes = planesFor (me_, 80, 60);
    QStringList ready;
    aircraft::GridWindowsJob job {[&ready] (QStringList const& g, int) {ready << g;}};
    QList<AsWindow> w;
    for (auto const& g : kGrids) QVERIFY (!job.windows (me_, g, planes, 1, now_, 25.0, &w));
    QCOMPARE (job.pending (), kGrids.size ());
    QTRY_COMPARE_WITH_TIMEOUT (ready.size (), kGrids.size (), 120000);
    int differences = 0, total = 0;
    for (auto const& g : kGrids)
      {
        QList<AsWindow> fromThread;
        QVERIFY (job.windows (me_, g, planes, 1, now_, 25.0, &fromThread));
        auto const inLine = aircraft::windows (me_, GeoPoint::fromLocator (g), planes, now_, 900, 25.0);
        if (!sameWindows (fromThread, inLine)) ++differences;
        total += inLine.size ();
      }
    qInfo ("16 percorsi, %d finestre in tutto, %d differenze, %d lotti", total, differences,
           aircraft::GridWindowsJob::batches ());
    QVERIFY2 (total > 0, "i dati finti devono dare finestre vere");
    QCOMPARE (differences, 0);
    QCOMPARE (aircraft::GridWindowsJob::batches (), 1);   // tutti i locatori di un elenco in un lotto solo
    // lo stesso locatore in maiuscolo/minuscolo/spazi e' lo stesso
    QVERIFY (job.windows (me_, " jn54 ", planes, 1, now_, 25.0, &w));
    // locatore non valido: niente da calcolare, risposta subito
    QVERIFY (job.windows (me_, "XX", planes, 1, now_, 25.0, &w));
    QVERIFY (w.isEmpty ());
  }

  // misura: 150 aerei, 100 utenti KST (100 locatori diversi). Il thread della finestra fa solo la richiesta.
  void guiDoesNotCompute ()
  {
    auto const planes = planesFor (me_, 90, 60);
    auto const grids = manyGrids (100);
    QElapsedTimer clock;
    clock.start ();
    aircraft::GridWindowsCache inLineCache;
    for (auto const& g : grids) inLineCache.windows (me_, g, planes, 1, now_, 25.0);
    qint64 const inLineMs = clock.elapsed ();
    int readyMs = -1;
    int readyCount = 0;
    aircraft::GridWindowsJob job {[&] (QStringList const& g, int ms) {readyCount += g.size (); readyMs = ms;}};
    clock.restart ();
    qint64 worst = 0;
    for (auto const& g : grids)
      {
        QElapsedTimer one;
        one.start ();
        job.windows (me_, g, planes, 1, now_, 25.0, nullptr);
        worst = qMax (worst, one.nsecsElapsed ());
      }
    qint64 const requestMs = clock.elapsed ();
    QTRY_COMPARE_WITH_TIMEOUT (readyCount, grids.size (), 120000);
    qInfo ("150 aerei x 100 locatori: in linea (prima) %lld ms nel thread della finestra; ora richiesta %lld ms "
           "(la piu' lunga %.3f ms), calcolo nel thread di lavoro %d ms", inLineMs, requestMs, worst / 1e6, readyMs);
    QVERIFY2 (requestMs < 200, "la richiesta non deve calcolare");
    for (auto const& g : grids)
      {
        QList<AsWindow> a;
        QVERIFY (job.windows (me_, g, planes, 1, now_, 25.0, &a));
        QVERIFY (sameWindows (a, inLineCache.windows (me_, g, planes, 1, now_, 25.0)));
      }
  }

  // richieste ripetute mentre il lotto gira: mai due lotti insieme, ogni locatore calcolato una volta sola
  void oneBatchAtATime ()
  {
    aircraft::setPrefilter (false);   // lotto lento, per avere tempo di chiedere mentre gira
    auto const planes = planesFor (me_, 80, 60);
    auto const first = kGrids.mid (0, 6);
    auto const second = kGrids.mid (4, 8);   // 4,5 gia' nel primo lotto; 6..11 nuovi
    QStringList ready;
    aircraft::GridWindowsJob job {[&ready] (QStringList const& g, int) {ready << g;}};
    for (auto const& g : first) job.windows (me_, g, planes, 7, now_, 25.0, nullptr);
    QTRY_VERIFY (job.running ());
    for (int round = 0; round < 3; ++round)   // tre elenchi utenti di fila mentre il primo lotto gira
      {
        for (auto const& g : first) QVERIFY (!job.windows (me_, g, planes, 7, now_, 25.0, nullptr));
        for (auto const& g : second) job.windows (me_, g, planes, 7, now_, 25.0, nullptr);
      }
    QVERIFY2 (job.running (), "il primo lotto deve essere ancora in corso (PC troppo veloce?)");
    QCOMPARE (job.pending (), 6);   // solo i 6 nuovi; quelli del lotto in corso non si ripetono
    QTRY_COMPARE_WITH_TIMEOUT (ready.size (), 12, 120000);
    QTRY_VERIFY (!job.running ());
    QCOMPARE (aircraft::GridWindowsJob::batches (), 2);
    QCOMPARE (aircraft::GridWindowsJob::maxParallel (), 1);
    QCOMPARE (job.cache ().computed (), 12);   // 12 locatori diversi, 12 calcoli
    QCOMPARE (QSet<QString> (ready.begin (), ready.end ()).size (), 12);
  }

  // aerei nuovi (giro dopo) mentre il lotto vecchio gira: il vecchio si scarta, nella cache c'e' il nuovo
  void newRoundDuringBatch ()
  {
    aircraft::setPrefilter (false);
    auto const planes1 = planesFor (me_, 80, 60);
    auto planes2 = planes1;
    for (auto& a : planes2) a.trackDeg = std::fmod (a.trackDeg + 90.0, 360.0);   // altre rotte: altre finestre
    auto const grids = kGrids.mid (0, 5);
    QList<QStringList> ready;
    aircraft::GridWindowsJob job {[&ready] (QStringList const& g, int) {ready << g;}};
    for (auto const& g : grids) job.windows (me_, g, planes1, 1, now_, 25.0, nullptr);
    QTRY_VERIFY (job.running ());
    for (auto const& g : grids) QVERIFY (!job.windows (me_, g, planes2, 2, now_, 25.0, nullptr));
    QCOMPARE (job.pending (), grids.size ());
    QTRY_COMPARE_WITH_TIMEOUT (ready.size (), 1, 120000);   // solo il lotto del giro 2 arriva
    QTRY_VERIFY (!job.running ());
    QCOMPARE (aircraft::GridWindowsJob::batches (), 2);
    QCOMPARE (aircraft::GridWindowsJob::maxParallel (), 1);
    int differences = 0;
    for (auto const& g : grids)
      {
        QList<AsWindow> w;
        QVERIFY (job.windows (me_, g, planes2, 2, now_, 25.0, &w));
        if (!sameWindows (w, aircraft::windows (me_, GeoPoint::fromLocator (g), planes2, now_, 900, 25.0))) ++differences;
      }
    QCOMPARE (differences, 0);
    QVERIFY (!job.windows (me_, grids.first (), planes1, 1, now_, 25.0, nullptr));   // il giro 1 non c'e' piu'
  }

  // finestra KST chiusa col calcolo in corso: il lotto si ferma, niente risultati, la cache resta vuota;
  // una richiesta dopo riparte normalmente (un lotto solo per volta)
  void cancelWhileRunning ()
  {
    aircraft::setPrefilter (false);
    auto const planes = planesFor (me_, 300, 100);
    auto const grids = manyGrids (60);
    int readyCalls = 0;
    aircraft::GridWindowsJob job {[&readyCalls] (QStringList const&, int) {++readyCalls;}};
    for (auto const& g : grids) job.windows (me_, g, planes, 1, now_, 25.0, nullptr);
    QTRY_VERIFY (job.running ());
    QElapsedTimer clock;
    clock.start ();
    job.cancel ();
    QCOMPARE (job.pending (), 0);
    // durante l'arresto una richiesta nuova aspetta: mai due lotti insieme
    job.windows (me_, "JN54", planes, 1, now_, 25.0, nullptr);
    QTRY_VERIFY_WITH_TIMEOUT (aircraft::GridWindowsJob::cancelledBatches () == 1, 30000);
    qInfo ("arresto del lotto (60 locatori, 400 aerei, senza prefiltro) dopo %lld ms", clock.elapsed ());
    QTRY_COMPARE_WITH_TIMEOUT (readyCalls, 1, 60000);   // solo JN54
    QCOMPARE (aircraft::GridWindowsJob::maxParallel (), 1);
    QCOMPARE (job.cache ().size (), 1);
  }

  // programma chiuso col calcolo in corso: il lavoro si distrugge, il thread si ferma presto, nessuna chiamata dopo
  void destroyWhileRunning ()
  {
    aircraft::setPrefilter (false);
    auto const planes = planesFor (me_, 300, 100);
    auto const grids = manyGrids (60);
    int readyCalls = 0;
    {
      aircraft::GridWindowsJob job {[&readyCalls] (QStringList const&, int) {++readyCalls;}};
      for (auto const& g : grids) job.windows (me_, g, planes, 1, now_, 25.0, nullptr);
      QTRY_VERIFY (job.running ());
    }
    QElapsedTimer clock;
    clock.start ();
    QVERIFY (aircraft::GridWindowsJob::waitForDone (30000));
    qInfo ("thread fermato %lld ms dopo la distruzione del lavoro", clock.elapsed ());
    QCOMPARE (aircraft::GridWindowsJob::cancelledBatches (), 1);
    QTest::qWait (200);   // eventuali eventi rimasti: nessuno deve arrivare
    QCOMPARE (readyCalls, 0);
  }

  // distruzione subito dopo la richiesta, prima che il lotto parta: nessun lotto, nessuna chiamata
  void destroyBeforeStart ()
  {
    auto const planes = planesFor (me_, 80, 60);
    int readyCalls = 0;
    {
      aircraft::GridWindowsJob job {[&readyCalls] (QStringList const&, int) {++readyCalls;}};
      job.windows (me_, "JN54", planes, 1, now_, 25.0, nullptr);
    }
    QTest::qWait (100);
    QCOMPARE (aircraft::GridWindowsJob::batches (), 0);
    QCOMPARE (readyCalls, 0);
  }

  // ---- PathWindowsJob (24/12): finestre verso il DX in un thread di lavoro
  void pathSameAsInline ()
  {
    auto const planes = planesFor (me_, 80, 60);
    auto const me = me_, dx = GeoPoint::fromLocator ("JN54");
    auto const now = now_;
    auto * const gui = QThread::currentThread ();
    bool other = false;
    int calls = 0;
    aircraft::PathWindowsJob::Result got;
    aircraft::PathWindowsJob job;
    job.start ([=, &other] (std::atomic_bool const&) {
        other = QThread::currentThread () != gui;
        aircraft::PathWindowsJob::Result r;
        r.windows = aircraft::windows (me, dx, planes, now, 900, 25.0);
        r.note = "prova";
        return r;
      }, [&] (aircraft::PathWindowsJob::Result const& r) {++calls; got = r;});
    QVERIFY (job.running ());
    QTRY_COMPARE_WITH_TIMEOUT (calls, 1, 30000);
    QVERIFY (other);
    QVERIFY (!job.running ());
    QCOMPARE (got.note, QString {"prova"});
    auto const inlineW = aircraft::windows (me, dx, planes, now, 900, 25.0);
    QVERIFY (!inlineW.isEmpty ());
    QVERIFY (sameWindows (got.windows, inlineW));
  }

  // annullato o distrutto col lavoro in corso: il lavoro se ne accorge, nessuna chiamata; il successivo parte dopo
  void pathCancelAndRestart ()
  {
    std::atomic<int> active {0}, most {0}, begun {0};
    int first = 0, second = 0;
    auto slow = [&] (std::atomic_bool const& cancel) {
        ++begun;
        most = qMax (most.load (), ++active);
        for (int i = 0; i < 3000 && !cancel; ++i) QThread::msleep (10);
        QThread::msleep (50);
        --active;
        return aircraft::PathWindowsJob::Result {};
      };
    auto quick = [&] (std::atomic_bool const&) {
        most = qMax (most.load (), ++active);
        --active;
        return aircraft::PathWindowsJob::Result {};
      };
    {
      aircraft::PathWindowsJob job;
      job.start (slow, [&] (aircraft::PathWindowsJob::Result const&) {++first;});
      QTRY_COMPARE (begun.load (), 1);
      job.cancel ();
      QVERIFY (!job.running ());
      job.start (quick, [&] (aircraft::PathWindowsJob::Result const&) {++second;});
      QTRY_COMPARE_WITH_TIMEOUT (second, 1, 10000);
      QVERIFY (!job.running ());
      job.start (slow, [&] (aircraft::PathWindowsJob::Result const&) {++first;});
      QTRY_COMPARE (begun.load (), 2);
    }
    QVERIFY (aircraft::PathWindowsJob::waitForDone (10000));
    QTest::qWait (100);
    QCOMPARE (first, 0);
    QCOMPARE (second, 1);
    QCOMPARE (most.load (), 1);
  }
};

QTEST_GUILESS_MAIN (TestNbmAircraftAsync)
#include "test_nbm_aircraft_async.moc"

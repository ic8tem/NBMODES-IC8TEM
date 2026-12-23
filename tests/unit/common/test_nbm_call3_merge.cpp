// IC8TEM-Claude (22/12, voce 550, G1): l'aggiornamento quotidiano di CALL3 con record compatti (Call3Updater::merge) deve
// dare lo stesso testo, lo stesso riepilogo e lo stesso conto della merge di prima (mergeReference), su casi a caso con
// tutte le regole (blocchi a mano, fissi, cluster, doppioni, 4 -> 6 caratteri, imparati vecchi e nuovi, fonti non valide,
// grid_data.bin) e sul CALL3.TXT di serie. Misura anche la memoria impegnata: picco e quella che resta (riga «MISURA»).
#include <QtTest>
#include <QDataStream>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QRandomGenerator>
#include <QTemporaryDir>

#include "widgets/NbmCall3.hpp"
#include "widgets/NbmCall3Files.hpp"

#ifdef _WIN32
#include <windows.h>
#include <psapi.h>
#endif

using nbm::Call3Source;
using nbm::Call3Updater;

namespace
{
  struct Mem {double now {0}; double peak {0};};

  Mem mem ()
  {
    Mem m;
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS_EX pmc {};
    pmc.cb = sizeof pmc;
    if (GetProcessMemoryInfo (GetCurrentProcess (), reinterpret_cast<PROCESS_MEMORY_COUNTERS *> (&pmc), sizeof pmc))
      {
        m.now = pmc.PrivateUsage / 1048576.;
        m.peak = pmc.PeakPagefileUsage / 1048576.;
      }
#endif
    return m;
  }

  // la prima riga ha l'ora: le due merge possono cadere in minuti diversi
  QByteArray body (QByteArray const& text) {return text.mid (text.indexOf ("\n// Fonti"));}

  QString randomCall (QRandomGenerator& g)
  {
    static char const * const pre[] {"IK", "I", "DL", "K", "W", "OH", "EA8/OH", "F", "JA", "G"};
    QString c = QString::fromLatin1 (pre[g.bounded (10)]) + QString::number (g.bounded (10));
    int const n = 1 + g.bounded (3);
    for (int i = 0; i < n; ++i) c += QChar ('A' + g.bounded (26));
    if (!g.bounded (40)) c += "/P";
    return c;
  }

  QString randomGrid (QRandomGenerator& g, bool six)
  {
    // pochi quadrati: cosi' un locatore di 6 caratteri estende spesso quello di 4
    QString r = QStringLiteral ("JN") + QString::number (60 + g.bounded (4));
    if (six) {r += QChar ('A' + g.bounded (24)); r += QChar ('A' + g.bounded (24));}
    return r;
  }

  QByteArray lines (QRandomGenerator& g, int n)
  {
    QByteArray r;
    for (int i = 0; i < n; ++i)
      {
        auto l = randomCall (g) + ',' + randomGrid (g, g.bounded (2)) + (g.bounded (2) ? ",,," : "");
        switch (g.bounded (60))
          {
          case 0: l = l.toLower (); break;
          case 1: l = "  " + l + " "; break;
          case 2: l = "// " + l; break;
          case 3: l = "SENZANUMERI,JN61"; break;
          case 4: l = randomCall (g) + ",ZZ99"; break;
          case 5: l.clear (); break;
          case 6: l = "ZZZZ,JN61"; break;
          default: break;
          }
        r += l.toLatin1 () + (g.bounded (5) ? "\n" : "\r\n");
      }
    return r;
  }

  QByteArray binary (QRandomGenerator& g, int n)
  {
    QByteArray d;
    QDataStream ds {&d, QIODevice::WriteOnly};
    ds.setByteOrder (QDataStream::BigEndian);
    ds << quint32 (n);
    for (int i = 0; i < n; ++i) ds << (g.bounded (9) ? randomCall (g) : '<' + randomCall (g) + '>') << randomGrid (g, g.bounded (2));
    return qCompress (d);
  }

  QByteArray learnedLines (QRandomGenerator& g, int n)
  {
    QByteArray r {"// imparati\n"};
    for (int i = 0; i < n; ++i)
      {
        r += (randomCall (g) + ',' + randomGrid (g, g.bounded (2))).toLatin1 ();
        if (g.bounded (3)) r += ',' + QDate::currentDate ().addDays (-g.bounded (1500)).toString ("yyyy-MM-dd").toLatin1 ();
        r += '\n';
      }
    return r;
  }

  void compare (QList<Call3Source> const& s, QList<QByteArray> const& d, QByteArray const& prev, QByteArray const& learned,
                QByteArray const& fixed, QByteArray const& installed, bool ok)
  {
    auto const a = Call3Updater::merge (s, d, prev, learned, fixed, installed);
    auto const b = Call3Updater::mergeReference (s, d, prev, learned, fixed, installed);
    QCOMPARE (a.ok, b.ok);
    QCOMPARE (a.ok, ok);
    QCOMPARE (a.count, b.count);
    QCOMPARE (a.summary, b.summary);
    QCOMPARE (body (a.text).size (), body (b.text).size ());
    QVERIFY (body (a.text) == body (b.text));
  }
}

namespace
{
  // tiene un file in modo che gli altri non lo leggano: su Windows aperto senza condivisione (come un antivirus; con
  // 'replaceable' resta permesso sostituirlo), altrove senza permessi. held () falso = da root si legge lo stesso
  class Hold
  {
  public:
    explicit Hold (QString const& path, bool replaceable = false) : path_ {path}
    {
#ifdef _WIN32
      h_ = CreateFileW (reinterpret_cast<wchar_t const *> (QDir::toNativeSeparators (path).utf16 ()), GENERIC_READ,
                        replaceable ? FILE_SHARE_DELETE : 0, nullptr, OPEN_EXISTING, 0, nullptr);
#else
      Q_UNUSED (replaceable);
      QFile::setPermissions (path, QFileDevice::Permissions {});
#endif
    }
    ~Hold ()
    {
#ifdef _WIN32
      if (h_ != INVALID_HANDLE_VALUE) CloseHandle (h_);
#else
      QFile::setPermissions (path_, QFileDevice::ReadOwner | QFileDevice::WriteOwner);
#endif
    }
    bool held () const {QFile f {path_}; return !f.open (QIODevice::ReadOnly);}
  private:
    Q_DISABLE_COPY (Hold)
    QString path_;
#ifdef _WIN32
    HANDLE h_ {INVALID_HANDLE_VALUE};
#endif
  };

  void put (QString const& path, QByteArray const& text)
  {
    QFile f {path};
    QVERIFY (f.open (QIODevice::WriteOnly));
    QCOMPARE (f.write (text), qint64 (text.size ()));
  }

  QByteArray get (QString const& path) {QFile f {path}; return f.open (QIODevice::ReadOnly) ? f.readAll () : QByteArray {"?"};}
}

class TestNbmCall3Merge : public QObject
{
  Q_OBJECT
private slots:
  void sameTextOnRandomFiles_data ()
  {
    QTest::addColumn<uint> ("seed");
    for (uint s = 1; s <= 12; ++s) QTest::newRow (qPrintable (QString::number (s))) << s;
  }

  void sameTextOnRandomFiles ()
  {
    QFETCH (uint, seed);
    QRandomGenerator g {seed};
    auto const src = Call3Updater::sources ();
    QList<QByteArray> data {lines (g, 60000), seed % 3 ? lines (g, 4000) : lines (g, 100), binary (g, 30000)};
    if (seed % 4 == 0) data[0].clear ();   // scaricamento fallito
    QByteArray prev;
    if (seed % 5)
      {
        prev = "// CALL3.TXT\n// [LIVETROPOVHF-MANUALI] voci inserite a mano\n" + lines (g, 200)
          + "// [NBMODES-FISSI]\n" + lines (g, 100) + "// [LIVETROPOVHF-CLUSTER]\n" + lines (g, 300)
          + "// [LIVETROPOVHF-FONTI]\n" + lines (g, 40000);
      }
    else prev = lines (g, 40000);          // file senza segnaposto
    compare (src, data, prev, learnedLines (g, 3000), seed % 2 ? lines (g, 400) : QByteArray {}, lines (g, 90000), true);
  }

  // un nominativo che toUpper porta fuori dal Latin-1 (ÿ -> U+0178): si usa la merge di prima, stesso testo
  void exoticCallFallsBack ()
  {
    QRandomGenerator g {77};
    auto const src = Call3Updater::sources ();
    QByteArray const odd {"\xff" "1AB,JN61\n"};
    compare (src, {lines (g, 80000) + odd, lines (g, 1000), binary (g, 1000)}, lines (g, 500), {}, {}, lines (g, 90000), true);
    compare (src, {lines (g, 80000), {}, {}}, odd + lines (g, 500), {}, {}, lines (g, 90000), true);
    compare (src, {lines (g, 80000), {}, {}}, lines (g, 500), odd, {}, lines (g, 90000), true);
    compare (src, {lines (g, 80000), {}, {}}, lines (g, 500), {}, odd, lines (g, 90000), true);
  }

  void tooSmallIsRefused ()
  {
    QRandomGenerator g {5};
    compare (Call3Updater::sources (), {lines (g, 1000), {}, {}}, lines (g, 1000), {}, {}, {}, false);
  }

  // il CALL3.TXT di serie (1,3 milioni di righe) come fonte, installato e file precedente: il caso di ogni giorno
  void sameTextAndLessMemoryOnRealFile ()
  {
    QFile f {NBM_CALL3_SOURCE};
    QVERIFY (f.open (QIODevice::ReadOnly));
    auto const real = f.readAll ();
    QVERIFY (real.size () > 10000000);
    QRandomGenerator g {9};
    auto const src = Call3Updater::sources ();
    QList<QByteArray> const data {real, lines (g, 5000), binary (g, 100000)};
    auto const learned = learnedLines (g, 4000);
    QElapsedTimer t;

    auto const m0 = mem ();
    t.start ();
    auto a = Call3Updater::merge (src, data, real, learned, {}, real);
    auto const ta = t.elapsed ();
    auto const m1 = mem ();
    auto const textA = body (a.text);
    a = {};
    auto const m2 = mem ();
    t.start ();
    auto b = Call3Updater::mergeReference (src, data, real, learned, {}, real);
    auto const tb = t.elapsed ();
    auto const m3 = mem ();
    auto const textB = body (b.text);
    b = {};
    auto const m4 = mem ();
    qInfo ("MISURA voce 550, CALL3 di serie: nuova picco +%.0f MB, resta %+.0f MB, %lld ms; prima picco +%.0f MB, resta %+.0f MB, %lld ms",
           m1.peak - m0.now, m2.now - m0.now, (long long) ta, m3.peak - m2.now, m4.now - m2.now, (long long) tb);
    QVERIFY (textA.size () > 10000000);
    QVERIFY (textA == textB);
#ifdef _WIN32
    QVERIFY (m1.peak - m0.now < 0.6 * (m3.peak - m2.now));
#endif
  }

  // IC8TEM-Claude (22/12, voce 566): fonti uguali all'ultima fusione = file non toccato; ogni differenza = fusione intera
  Q_SLOT void sameSourcesSkipTheMerge ()
  {
    QTemporaryDir dir;
    auto const installed = dir.filePath ("CALL3.TXT");
    QFile f {installed};
    QVERIFY (f.open (QIODevice::WriteOnly));
    f.write ("IC8TEM,JN70CN,,,\n");
    f.close ();
    QList<QByteArray> const data {"uno", "due", "tre"};
    auto const key = Call3Updater::sourcesKey (data, installed);
    QVERIFY (!key.isEmpty ());
    QCOMPARE (Call3Updater::sourcesKey (data, installed), key);
    // la prima riga di CALL3.TXT (ora della fusione): un'altra copia rimessa al suo posto si rifa'
    auto const merged = Call3Updater::mergeKey (key, "// riscritto il 2026-12-22 18:31 UTC\nIC8TEM,JN70CN,,,\n");
    QCOMPARE (Call3Updater::mergeKey (key, "// riscritto il 2026-12-22 18:31 UTC\r\nIK0NHT,JN61,,,\n"), merged);
    QVERIFY (Call3Updater::mergeKey (key, "// riscritto il 2026-12-21 18:31 UTC\nIC8TEM,JN70CN,,,\n") != merged);
    QVERIFY (Call3Updater::mergeKey ({}, "// riscritto il 2026-12-22 18:31 UTC\n").isEmpty ());
    QVERIFY (Call3Updater::sameAsLast (key, key, 1000, 1000));
    QVERIFY (Call3Updater::sameAsLast (key, key, 1200, 1000));       // G7VRD ha aggiunto locatori
    QVERIFY (!Call3Updater::sameAsLast (key, key, 0, 1000));         // file sparito
    QVERIFY (!Call3Updater::sameAsLast (key, key, 800, 1000));       // file accorciato
    QVERIFY (!Call3Updater::sameAsLast (key, {}, 1000, 1000));       // prima volta, menu, 30 giorni
    QVERIFY (!Call3Updater::sameAsLast (key, key, 1000, 0));
    QVERIFY (Call3Updater::sourcesKey ({"uno", "due", "tre!"}, installed) != key);
    QVERIFY (Call3Updater::sourcesKey ({"un", "odue", "tre"}, installed) != key);
    auto const missing = Call3Updater::sourcesKey ({"uno", {}, "tre"}, installed);
    QVERIFY (missing.isEmpty ());                                    // una fonte non scaricata
    QVERIFY (!Call3Updater::sameAsLast (missing, missing, 1000, 1000));
    QVERIFY (f.open (QIODevice::Append));
    f.write ("IK0NHT,JN61,,,\n");
    f.close ();
    QVERIFY (Call3Updater::sourcesKey (data, installed) != key);     // programma aggiornato
  }

  // IC8TEM-Claude (22/12, voce 673): un file che c'e' ma non si legge non e' vuoto: niente si riscrive, con un errore chiaro
  Q_SLOT void unreadableFilesAreNotRewritten ()
  {
    QTemporaryDir dir;
    auto const call3 = dir.filePath ("CALL3.TXT"), bak = dir.filePath ("CALL3.bak");
    auto const learned = dir.filePath ("CALL3-imparati.txt"), installed = dir.filePath ("installato.txt");
    QRandomGenerator g {673};
    QByteArray const mine {"// CALL3.TXT\n// [LIVETROPOVHF-MANUALI] voci inserite a mano\nIC8TEM,JN70CN,,,\n// [LIVETROPOVHF-FONTI]\n"};
    auto const before = mine + lines (g, 500);
    QByteArray const learnedBefore {"IK0NHT,JN61ES,2026-12-20\n"};
    put (call3, before);
    put (bak, "copia di prima\n");
    put (learned, learnedBefore);
    put (installed, lines (g, 90000));
    QList<QByteArray> const data {lines (g, 80000), {}, {}};

    for (auto const& file : {call3, learned, installed})
      for (bool const replaceable : {false, true})
        {
          {
            Hold const hold {file, replaceable};
            if (!hold.held ()) QSKIP ("qui il file si legge comunque (root)");
            auto const r = Call3Updater::mergeFiles (call3, installed, data);
            QVERIFY (!r.ok);
            QVERIFY2 (r.text.contains (QFileInfo {file}.fileName ()) && r.text.contains ("cannot be read now"), qPrintable (r.text));
          }
          QCOMPARE (get (call3), before);
          QCOMPARE (get (learned), learnedBefore);
          QCOMPARE (get (bak), QByteArray {"copia di prima\n"});
        }

    // CALL3-imparati.txt: si riprova, poi si rinuncia senza scrivere
    QHash<QString, QString> const news {{"IK0NHT", "IK0NHT,JN61FV,2026-12-22"}, {"IW2DNI", "IW2DNI,JN45,2026-12-22"}};
    {
      Hold const hold {learned, true};
      QElapsedTimer t;
      t.start ();
      QVERIFY (!nbm::call3files::addLearned (learned, news, 3, 50));
      QVERIFY (t.elapsed () >= 90);
    }
    QCOMPARE (get (learned), learnedBefore);

    // liberi: tutto come sempre, e i nominativi a mano restano
    QVERIFY (nbm::call3files::addLearned (learned, news, 3, 50));
    auto const after = get (learned);
    QVERIFY (after.contains ("IK0NHT,JN61FV") && !after.contains ("JN61ES") && after.contains ("IW2DNI,JN45"));
    auto const r = Call3Updater::mergeFiles (call3, installed, data);
    QVERIFY2 (r.ok, qPrintable (r.text));
    QVERIFY (get (call3).contains ("\nIC8TEM,JN70CN,"));
    QCOMPARE (get (bak), before);

    // un file che manca va bene: si crea
    QVERIFY (QFile::remove (learned) && QFile::remove (call3));
    QVERIFY (nbm::call3files::addLearned (learned, news, 1, 0));
    QVERIFY (Call3Updater::mergeFiles (call3, installed, data).ok);
  }

  // voce 676: i nominativi della fonte EME restano a parte per la deep search JT65, che ne carica 10.000 al massimo
  void emeCallsKeptForDeepSearch ()
  {
    QTemporaryDir dir;
    QVERIFY (dir.isValid ());
    auto const call3 = dir.filePath ("CALL3.TXT"), eme = dir.filePath ("CALL3-EME.txt");
    QByteArray w7gj {"// W7GJ\nW7GJ,DN27UB,EME\nw7gj,DN27,EME\nDK5EW,JN48MB,EME,note\nrovinata\n"};
    for (int i = 0; i < 400; ++i) w7gj += "K" + QByteArray::number (i % 10) + char ('A' + i / 26 % 26) + char ('A' + i % 26) + char ('A' + i % 10) + ",FN42,EME\n";
    // le altre fonti mancano: CALL3.TXT non si fa (meno di 50.000), l'elenco EME si'
    QVERIFY (!Call3Updater::mergeFiles (call3, {}, {QByteArray {}, w7gj, QByteArray {}}).ok);
    auto read = [&eme] {QFile f {eme}; return f.open (QIODevice::ReadOnly) ? f.readAll () : QByteArray {};};
    auto const first = read ();
    QVERIFY (first.startsWith ("// ") && first.contains ("\nW7GJ,DN27UB,,,\nDK5EW,JN48MB,,,\n"));
    QCOMPARE (first.count ("W7GJ,DN27"), 1);
    QVERIFY (!first.contains ("rovinata"));
    // uguale: non si riscrive; fonte mancante o rovinata: resta quello di prima
    QVERIFY (!Call3Updater::writeEmeList (call3, {QByteArray {}, w7gj, QByteArray {}}));
    QVERIFY (!Call3Updater::writeEmeList (call3, {QByteArray {}, QByteArray {}, QByteArray {}}));
    QVERIFY (!Call3Updater::writeEmeList (call3, {QByteArray {}, "<html>errore</html>\nW7GJ,DN27\n", QByteArray {}}));
    QCOMPARE (read (), first);
    QVERIFY (Call3Updater::writeEmeList (call3, {QByteArray {}, w7gj + "I2FAK,JN45OB,EME\n", QByteArray {}}));
    QVERIFY (read ().contains ("\nI2FAK,JN45OB,,,\n"));
    QCOMPARE (Call3Updater::sources ()[1].name, QString {"W7GJ (EME)"});
  }
};

QTEST_GUILESS_MAIN (TestNbmCall3Merge)
#include "test_nbm_call3_merge.moc"

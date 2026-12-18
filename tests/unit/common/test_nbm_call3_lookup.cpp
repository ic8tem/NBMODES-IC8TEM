// IC8TEM-Claude (16/12, voce 419, IC8TEM: «la ricerca quadrati in msk144 con vista mshv non funziona», «ancora qua non
// va»): «Ricerca» si fermava a 999.999 righe di CALL3.TXT e i nominativi dopo OM6KDD non si trovavano mai. Qui un
// CALL3 finto di oltre 1.000.000 di righe, generato nel test: l'indice (Call3Index::load + lookup) e la lettura
// completa (Call3Index::scan) devono trovare gli stessi locatori, anche in fondo al file, con commenti, nominativi
// con /, minuscole, doppioni e righe fuori ordine; G7Locator::call3Grid deve accorgersi di un file cambiato.
#include <QtTest>
#include <QElapsedTimer>
#include <QFile>
#include <QNetworkAccessManager>
#include <QTemporaryDir>
#include <QDir>   // voce 486: call3FailedAndMissing
#include <QThread>

#include "widgets/NbmG7.hpp"
#include "widgets/NbmLateCallDb.hpp"   // voce 486: regola della fase tardiva di prima (callOfLine)

#include <QFileInfo>
#include <QHash>
#include <QRegularExpression>
#include <QSet>
#include <QSaveFile>                      // voce 486: closeWaitsForUpdate
#include <QSemaphore>
#include <QtConcurrent/QtConcurrentRun>

using nbm::Call3Index;

namespace
{
  // IC8TEM-Claude (17/12, voce 486, IC8TEM: «stanotte»): Call3Index::load come era prima della lettura veloce (QString,
  // split ed espressione regolare per riga), copiata qui per confrontare voce per voce. Riempie anche i nominativi che la
  // fase tardiva prendeva da CALL3.TXT (nbm::late::callOfLine su ogni riga)
  namespace before
  {
    bool valid_grid (QString const& g)
    {
      static QRegularExpression const re {"^[A-R]{2}[0-9]{2}([A-X]{2})?$"};
      return re.match (g).hasMatch ();
    }
    bool split_line (QString const& raw, QString& call, QString& grid)
    {
      auto const line = raw.trimmed ();
      if (line.isEmpty () || line.startsWith ("//") || line.startsWith ("ZZZZ")) return false;
      auto const p = line.split (',');
      if (p.size () < 2) return false;
      call = p[0].trimmed ().toUpper ();
      grid = p[1].trimmed ().toUpper ();
      return !call.isEmpty () && valid_grid (grid);
    }
    struct Index
    {
      QHash<QString, QPair<QString, bool>> first;   // nominativo -> locatore e voce fissa, prima riga valida
      QHash<QString, int> counts;                   // locatori a 6 caratteri
      QSet<QString> late;                           // nominativi della fase tardiva di prima
    };
    Index load (QString const& path)
    {
      Index r;
      QFile f {path};
      if (!f.open (QIODevice::ReadOnly)) return r;
      bool pinned = false;
      QString call, grid;
      while (!f.atEnd ())
        {
          auto const bytes = f.readLine ();
          auto const lc = nbm::late::callOfLine (bytes);
          if (lc.size () >= 3) r.late.insert (QString::fromLatin1 (lc));
          auto const raw = QString::fromLatin1 (bytes);
          auto const t = raw.trimmed ();
          if (t == "// [LIVETROPOVHF-MANUALI]" || t == "// [LIVETROPOVHF-CLUSTER]") {pinned = true; continue;}
          if (t == "// [LIVETROPOVHF-FONTI]") {pinned = false; continue;}
          if (!split_line (raw, call, grid)) continue;
          if (grid.size () == 6) ++r.counts[grid];
          if (!r.first.contains (call)) r.first.insert (call, qMakePair (grid, pinned));
        }
      return r;
    }
  }

  // righe difficili per la lettura veloce (voce 486)
  bool writeTricky (QString const& path)
  {
    QFile f {path};
    if (!f.open (QIODevice::WriteOnly)) return false;
    QByteArray out;
    out += "// CALL3 difficile della prova voce 486\n";
    out += "// [LIVETROPOVHF-MANUALI]\n";
    out += "  dl1abc , jn70ab ,,,\n";            // voce a mano, minuscole e spazi
    out += "// [LIVETROPOVHF-CLUSTER]\n";
    out += "\tW2XYZ\t,\tFN20\t,x\n";              // tabulazioni
    out += "  // [LIVETROPOVHF-FONTI]  \r\n";     // marcatore con spazi e CR
    out += "DL1ABC,JO62,,,\n";                   // doppione della voce a mano: vale quella
    out += "2E0AJS,,,,\n";                       // senza locatore: solo «noto»
    out += "G4ABC,ZZ99,,,\n";                    // locatore non valido...
    out += "G4ABC,IO91,,,\n";                    // ...poi valido
    out += "NOCOMMA1\n";                         // senza virgola
    out += "AB,JN70\n";                          // nominativo corto
    out += "ZZZZ,JN70\nZZZZAB,JN70\n,JN70\n";
    out += "K1A B,FN42\n";                       // spazio in mezzo
    out += "OH2\xE9X,KP20\n";                    // lettera accentata (via di prima)
    out += "\xA0" "DL2NB,JO50\n";                // spazio non ASCII
    out += "EA1" + QByteArray (1, '\0') + "XX,IN53\n";   // byte zero
    out += "EA2ZZ,IN53\r\n";
    out += "F5AAA,JN18AB,extra,,,\nF5AAB,jn18ab\nF5AAC,JN18A\nF5AAD,JN1\nF5AAE,SS00\nF5AAF,JN18YY\n";
    out += "\x01" "F5AAG,JN18\n";                // carattere di controllo (QString::trimmed non lo toglie)
    out += "F5AAH,\x01JN18\n";
    out += "\n   \n";
    for (int i = 0; i < 50; ++i) out += "PH" + QByteArray::number (i) + "A,AA00AA\n";   // segnaposto
    for (int i = 0; i < 49; ++i) out += "PH" + QByteArray::number (i) + "B,BB11BB\n";   // non segnaposto
    // revisione: righe difficili a cavallo del blocco da 1 MB della lettura veloce e righe piu' lunghe di un blocco
    while (out.size () < (1 << 20) - 40) out += "PAD" + QByteArray::number (out.size ()) + ",JN70\n";
    out += "//" + QByteArray ((1 << 20) - 8 - out.size (), 'x') + "\n";   // la riga dopo comincia 5 byte prima del confine
    out += "  hb9abc , jn47ab\r\n";
    out += "\tHB9ABD,JN47\n";
    out += "LONG1,JN70," + QByteArray (1100000, 'x') + "\n";
    out += "LONG2" + QByteArray (1100000, ' ') + ",JN71\n";
    out += "VK2ZZZ,QF56";                        // ultima riga senza a capo
    return f.write (out) == out.size ();
  }

  int const kFiller = 1050000;   // righe di riempimento prima dei nominativi da cercare (oltre il vecchio limite)

  bool writeBig (QString const& path)
  {
    QFile f {path};
    if (!f.open (QIODevice::WriteOnly)) return false;
    QByteArray out;
    out.reserve (32 * 1024 * 1024);
    out += "// CALL3.TXT finto della prova voce 419\n";
    out += "// W9ZZZ,EN52,,,  (commento: non si deve trovare)\n";
    out += "DL1XX,ZZ99,,,\n";              // locatore non valido: vale la riga valida dopo
    out += "W1AW,FN31PR,,,\n";             // doppione: vale la prima
    for (int i = 0; i < kFiller; ++i)
      out += "AB" + QByteArray::number (i).rightJustified (7, '0') + ",JN70,,,\n";
    out += "DL1XX,JO62,,,\n";
    out += "OM8ABC,JN98,,,\n";
    out += "ON4KST,JO20AA,,,\n";
    out += "PA3XYZ,JO21\n";               // senza altre virgole
    out += "S51QQQ,JN76,,,\n";
    out += "sp5xyz,ko02ab,,,\n";           // minuscole
    out += "  UR5ABC , KN29 ,,,\n";         // spazi
    out += "VE3ABC,FN03,,,\n";
    out += "W1AW,FN42,,,\n";
    out += "EA8/OH2TTT,IL18,,,\n";          // nominativo con /
    out += "YU1ABC,KN04FR,,,\n";
    out += "Z31AA,KN01\r\n";               // fine riga di Windows
    out += "AA1AA,JN61,,,\n";               // fuori ordine, in fondo
    out += "\xA0" "DL2NB,JO50,,,\n";        // spazio non ASCII davanti (QString::trimmed lo toglie)
    out += "K1LONG,FN42,";                  // riga piu' lunga del buffer di scan, con il locatore giusto
    out += QByteArray (2000, 'x') + "\n";
    out += "W1AWX" + QByteArray (2000, ' ') + ",FN43\n";   // pezzo di riga lunga che non deve sembrare una riga
    out += "ZZZZZZ\n";
    return f.write (out) == out.size ();
  }
}

class TestNbmCall3Lookup : public QObject
{
  Q_OBJECT
private Q_SLOTS:
  void initTestCase ()
  {
    QVERIFY (dir_.isValid ());
    path_ = dir_.filePath ("CALL3.TXT");
    QVERIFY (writeBig (path_));
  }

  void beyondOldLimit_data ()
  {
    QTest::addColumn<QString> ("call");
    QTest::addColumn<QString> ("grid");
    QTest::newRow ("OM8") << "OM8ABC" << "JN98";
    QTest::newRow ("ON") << "ON4KST" << "JO20AA";
    QTest::newRow ("PA senza altre virgole") << "PA3XYZ" << "JO21";
    QTest::newRow ("S5") << "S51QQQ" << "JN76";
    QTest::newRow ("SP minuscolo nel file") << "SP5XYZ" << "KO02AB";
    QTest::newRow ("cercato in minuscolo") << "sp5xyz" << "KO02AB";
    QTest::newRow ("UR con spazi") << "UR5ABC" << "KN29";
    QTest::newRow ("VE 4 caratteri") << "VE3ABC" << "FN03";
    QTest::newRow ("W doppione: la prima") << "W1AW" << "FN31PR";
    QTest::newRow ("con /") << "EA8/OH2TTT" << "IL18";
    QTest::newRow ("YU") << "YU1ABC" << "KN04FR";
    QTest::newRow ("Z3 con CR LF") << "Z31AA" << "KN01";
    QTest::newRow ("fuori ordine") << "AA1AA" << "JN61";
    QTest::newRow ("spazio non ASCII") << "DL2NB" << "JO50";
    QTest::newRow ("riga lunga") << "K1LONG" << "FN42";
    QTest::newRow ("virgola oltre il buffer") << "W1AWX" << "FN43";
    QTest::newRow ("locatore non valido prima") << "DL1XX" << "JO62";
    QTest::newRow ("riempimento ultimo") << QString {"AB%1"}.arg (kFiller - 1, 7, 10, QChar {'0'}) << "JN70";
    QTest::newRow ("assente") << "ZZ9ZZZ" << "";
    QTest::newRow ("solo nel commento") << "W9ZZZ" << "";
    QTest::newRow ("pezzo di nominativo") << "W1A" << "";
    QTest::newRow ("base senza /") << "OH2TTT" << "";
    QTest::newRow ("ZZZZ finale") << "ZZZZZZ" << "";
  }

  void beyondOldLimit ()
  {
    QFETCH (QString, call);
    QFETCH (QString, grid);
    if (!index_) index_ = Call3Index::load (path_);
    QVERIFY (index_->size () > 1000000);
    QString g;
    QCOMPARE (index_->lookup (call.toUpper (), &g), grid.size ());
    QCOMPARE (g, grid);
    QString s {"x"};
    QCOMPARE (Call3Index::scan (path_, call, &s), grid.size ());
    QCOMPARE (s, grid);
  }

  void missingFile ()
  {
    QString g {"x"};
    QCOMPARE (Call3Index::scan (dir_.filePath ("non-c-e.TXT"), "W1AW", &g), 0);
    QVERIFY (g.isEmpty ());
    QCOMPARE (Call3Index::scan (path_, "  ", &g), 0);
    qint64 size = 0, ms = 0;
    Call3Index::fileStamp (dir_.filePath ("non-c-e.TXT"), &size, &ms);
    QCOMPARE (size, qint64 (-1));
    QCOMPARE (ms, qint64 (-1));
  }

  // l'indice di G7Locator vale finche' il file e' quello da cui e' fatto; un file cambiato (tasto «Aggiungi»,
  // scaricamento dalle Impostazioni) fa rispondere false (chi chiama legge il file) e rileggere l'indice
  void staleIndex ()
  {
    QTemporaryDir d;
    QVERIFY (d.isValid ());
    auto const path = d.filePath ("CALL3.TXT");
    {
      QFile f {path};
      QVERIFY (f.open (QIODevice::WriteOnly));
      f.write ("// prova\nIK0PET,JN61,,,\n");
    }
    QNetworkAccessManager nam;
    nbm::G7Locator g7 {&nam, path};
    g7.setEnabled (false);
    QString g;
    QTRY_VERIFY_WITH_TIMEOUT (g7.call3Grid ("IK0PET", &g), 20000);
    QCOMPARE (g, QStringLiteral ("JN61"));
    QVERIFY (g7.call3Grid ("ik0pet", &g));
    QCOMPARE (g, QStringLiteral ("JN61"));
    QVERIFY (g7.call3Grid ("YU1ABC", &g));
    QVERIFY (g.isEmpty ());
    QThread::msleep (50);   // ora di modifica diversa anche sui dischi con orologio grossolano
    {
      QFile f {path};
      QVERIFY (f.open (QIODevice::Append));
      f.write ("YU1ABC,KN04FR,,,\n");
    }
    QVERIFY (!g7.call3Grid ("YU1ABC", &g));                   // file cambiato: non si usa l'indice vecchio
    QCOMPARE (Call3Index::scan (path, "YU1ABC", &g), 6);     // chi chiama legge il file
    QCOMPARE (g, QStringLiteral ("KN04FR"));
    QTRY_VERIFY_WITH_TIMEOUT (g7.call3Grid ("YU1ABC", &g), 20000);   // indice riletto in sottofondo
    QCOMPARE (g, QStringLiteral ("KN04FR"));
    QVERIFY (QFile::remove (path));
    QVERIFY (!g7.call3Grid ("YU1ABC", &g));                   // file sparito: neanche
  }

  // prova a mano su una copia del CALL3.TXT vero: NBM_CALL3_REAL=<copia> NBM_CALL3_CALLS=W1AW,YU1ABC,...
  // (senza la variabile si salta); stampa righe, locatori e tempi, e l'indice e la lettura completa devono coincidere
  void realFile ()
  {
    auto const path = qEnvironmentVariable ("NBM_CALL3_REAL");
    if (path.isEmpty ()) QSKIP ("NBM_CALL3_REAL non impostata");
    QElapsedTimer t;
    t.start ();
    auto const idx = Call3Index::load (path);
    qInfo ("indice: %d voci in %lld ms", idx->size (), t.elapsed ());
    for (auto const& call : qEnvironmentVariable ("NBM_CALL3_CALLS").split (',', Qt::SkipEmptyParts))
      {
        QString g, s;
        int const n = idx->lookup (call.trimmed ().toUpper (), &g);
        t.restart ();
        int const m = Call3Index::scan (path, call, &s);
        qInfo ("%s: indice %s, lettura completa %s in %lld ms", qPrintable (call), qPrintable (g), qPrintable (s), t.elapsed ());
        QCOMPARE (m, n);
        QCOMPARE (s, g);
      }
  }

  // IC8TEM-Claude (18/12, voce 486, IC8TEM: «Ogni ora e alla chiusura»): CALL3.TXT si riscrive al piu' una volta l'ora
  void saveEveryHour ()
  {
    QVERIFY (!nbm::call3SaveDue (false, 2 * nbm::kCall3SaveMs));   // niente da scrivere
    QVERIFY (!nbm::call3SaveDue (true, 10 * 60 * 1000));           // il vecchio ritmo di 10 minuti non basta piu'
    QVERIFY (!nbm::call3SaveDue (true, 50 * 60 * 1000));           // quinto giro del timer: non ancora
    // sesto giro: anche se il timer arriva un po' prima dell'ora (revisione: senza margine si scriveva dopo 70 minuti)
    QVERIFY (nbm::call3SaveDue (true, nbm::kCall3SaveMs - 1));
    QVERIFY (nbm::call3SaveDue (true, nbm::kCall3SaveMs - 30 * 1000));
    QVERIFY (!nbm::call3SaveDue (true, nbm::kCall3SaveMs - nbm::kCall3SaveSlackMs - 1));
    QVERIFY (nbm::call3SaveDue (true, nbm::kCall3SaveMs));
    QVERIFY (nbm::call3SaveDue (true, 3 * nbm::kCall3SaveMs));
  }

  // IC8TEM-Claude (18/12, voce 486): segnale per «Preparo l'elenco dei nominativi…» della 487 e la fase tardiva che
  // chiede all'indice dei locatori (anche i nominativi senza locatore)
  void indexBuildingAndKnown ()
  {
    QTemporaryDir d;
    QVERIFY (d.isValid ());
    auto const path = d.filePath ("CALL3.TXT");
    {
      QFile f {path};
      QVERIFY (f.open (QIODevice::WriteOnly));
      f.write ("// prova\nIK0PET,JN61,,,\n2E0AJS,,,,\n");
    }
    QNetworkAccessManager nam;
    nbm::G7Locator g7 {&nam, path};
    g7.setEnabled (false);
    QTRY_VERIFY_WITH_TIMEOUT (!g7.indexBuildingNow () && g7.call3Known ("IK0PET"), 20000);
    QVERIFY (g7.call3Known ("2E0AJS"));
    QVERIFY (!g7.call3Known ("YU1ABC"));
    QSignalSpy spy {&g7, &nbm::G7Locator::indexBuilding};
    g7.reloadIndex ();
    QTRY_COMPARE_WITH_TIMEOUT (spy.count (), 2, 20000);
    QCOMPARE (spy.at (0).at (0).toBool (), true);
    QCOMPARE (spy.at (1).at (0).toBool (), false);
    QVERIFY (g7.call3Known ("ik0pet"));
  }

  // IC8TEM-Claude (18/12, voce 486, sessione generale: «se alla chiusura è in corso lo scaricamento quotidiano di CALL3,
  // flushAtClose non deve saltare»): la scrittura di chiusura aspetta la riscrittura dell'aggiornamento e poi aggiunge i
  // suoi locatori al file nuovo (prima si saltava: i locatori dell'ultima ora andavano persi)
  void closeWaitsForUpdate ()
  {
    QTemporaryDir d;
    QVERIFY (d.isValid ());
    auto const path = d.filePath ("CALL3.TXT");
    {
      QFile f {path};
      QVERIFY (f.open (QIODevice::WriteOnly));
      f.write ("// prima\nIK0PET,JN61,,,\n");
    }
    QSemaphore go;
    QFuture<void> update = QtConcurrent::run ([path, &go] {
        go.acquire ();   // l'aggiornamento finisce solo quando lo dice il test
        QSaveFile out {path};
        if (out.open (QIODevice::WriteOnly)) {out.write ("// aggiornato\nIK0PET,JN61,,,\nOH2BH,KP20,,,\n"); out.commit ();}
      });
    QHash<QString, QString> learned;
    learned.insert ("YU1ABC", "KN04");
    auto close = nbm::G7Locator::writeAfter (path, learned, {QFuture<void> {}, update});
    QThread::msleep (300);
    QVERIFY (!close.isFinished ());   // aspetta l'aggiornamento
    {
      QFile f {path};
      QVERIFY (f.open (QIODevice::ReadOnly));
      QVERIFY (!f.readAll ().contains ("YU1ABC"));
    }
    go.release ();
    close.waitForFinished ();
    QFile f {path};
    QVERIFY (f.open (QIODevice::ReadOnly));
    auto const text = f.readAll ();
    QVERIFY2 (text.contains ("OH2BH,KP20"), text.constData ());    // il file dell'aggiornamento resta
    QVERIFY2 (text.contains ("YU1ABC,KN04"), text.constData ());   // e il locatore della chiusura c'e'
    QVERIFY (text.contains ("IK0PET,JN61"));
  }

  // IC8TEM-Claude (18/12, voce 486, sessione generale): lettura dell'indice non riuscita -> la fase tardiva legge
  // CALL3.TXT da se' (call3Failed); file assente -> indice vuoto ma pronto (niente da leggere a parte)
  void call3FailedAndMissing ()
  {
    QTemporaryDir d;
    QVERIFY (d.isValid ());
    QNetworkAccessManager nam;
    {
      auto const path = d.filePath ("CALL3.TXT");
      QVERIFY (QDir {d.path ()}.mkdir ("CALL3.TXT"));   // c'e' ma non si apre come file: timbro -2
      nbm::G7Locator g7 {&nam, path};
      g7.setEnabled (false);
      QTRY_VERIFY_WITH_TIMEOUT (!g7.indexBuildingNow () && g7.call3Failed (), 20000);
      QVERIFY (!g7.call3Ready ());
      QVERIFY (!g7.call3Known ("IK0PET"));   // e parte la rilettura (la prima subito, poi ogni 60 s)
      QTRY_VERIFY_WITH_TIMEOUT (!g7.indexBuildingNow (), 20000);
      QVERIFY (g7.call3Failed ());
    }
    {
      nbm::G7Locator g7 {&nam, d.filePath ("assente/CALL3.TXT")};
      g7.setEnabled (false);
      QTRY_VERIFY_WITH_TIMEOUT (!g7.indexBuildingNow () && g7.call3Ready (), 20000);
      QVERIFY (!g7.call3Failed ());
    }
  }

  // IC8TEM-Claude (17/12, voce 486): la lettura veloce da' lo stesso indice della lettura di prima (stessi nominativi,
  // locatori, voci fisse e segnaposto), e known () conosce tutti i nominativi che la fase tardiva prendeva da CALL3.TXT
  void sameAsBefore_data ()
  {
    QTest::addColumn<QString> ("which");
    QTest::newRow ("difficile") << "tricky";
    QTest::newRow ("grande finto") << "big";
    QTest::newRow ("CALL3 di serie") << "source";
  }

  void sameAsBefore ()
  {
    QFETCH (QString, which);
    QString path = path_;
    if (which == "tricky")
      {
        path = dir_.filePath ("CALL3-difficile.TXT");
        QVERIFY (writeTricky (path));
      }
    else if (which == "source")
      {
#ifdef NBM_CALL3_SOURCE
        path = QString {NBM_CALL3_SOURCE};
#endif
        if (path == path_ || !QFileInfo::exists (path)) QSKIP ("CALL3.TXT dei sorgenti non trovato");
      }
    QElapsedTimer t;
    t.start ();
    auto const ref = before::load (path);
    qint64 const tRef = t.elapsed ();
    t.restart ();
    auto const idx = Call3Index::load (path);
    qint64 const tNew = t.elapsed ();
    qInfo ("%s: %d voci, prima %lld ms, ora %lld ms", qPrintable (which), idx->size (), tRef, tNew);
    QCOMPARE (idx->size (), ref.first.size ());
    for (auto it = ref.first.cbegin (); it != ref.first.cend (); ++it)
      {
        QString g;
        bool p = false;
        int const n = idx->lookup (it.key (), &g, &p);
        if (n != it.value ().first.size () || g != it.value ().first || p != it.value ().second)
          QFAIL (qPrintable (QString {"%1: prima %2%3, ora %4%5"}.arg (it.key (), it.value ().first, it.value ().second ? " fisso" : "",
                                                                    g, p ? " fisso" : "")));
      }
    for (auto it = ref.counts.cbegin (); it != ref.counts.cend (); ++it)
      if (idx->placeholder (it.key ()) != (it.value () >= 50)) QFAIL (qPrintable ("segnaposto " + it.key ()));
    // la fase tardiva confronta parole del messaggio (lettere, cifre e /): tutti quei nominativi devono essere noti
    static QRegularExpression const word {"^[A-Z0-9/]+$"};
    int late = 0;
    for (auto const& c : ref.late)
      {
        auto const u = c.toUpper ();
        if (!word.match (u).hasMatch () || u.startsWith ("ZZZZ")) continue;
        ++late;
        if (!idx->known (u)) QFAIL (qPrintable ("fase tardiva: non noto " + u));
      }
    QVERIFY (!idx->known ("ZX9QQQ"));
    if (which == "tricky")
      {
        QVERIFY (idx->known ("2E0AJS"));
        QVERIFY (idx->known ("NOCOMMA1"));
        QCOMPARE (idx->lookup ("2E0AJS"), 0);
        QCOMPARE (idx->lookup ("G4ABC"), 4);
        QVERIFY (idx->placeholder ("AA00AA"));
        QVERIFY (!idx->placeholder ("BB11BB"));
        QString g;
        bool p = false;
        QCOMPARE (idx->lookup ("DL1ABC", &g, &p), 6);
        QVERIFY (p);
        QCOMPARE (g, QString {"JN70AB"});
        QCOMPARE (idx->lookup ("VK2ZZZ"), 4);
        QCOMPARE (idx->lookup ("HB9ABC", &g), 6);
        QCOMPARE (g, QString {"JN47AB"});
        QCOMPARE (idx->lookup ("LONG1"), 4);
        QCOMPARE (idx->lookup ("LONG2", &g), 4);
        QCOMPARE (g, QString {"JN71"});
        // commenti, marcatori e righe ZZZZ restano fuori anche da known ()
        QVERIFY (!idx->known ("ZZZZAB"));
        QVERIFY (!idx->known ("// [LIVETROPOVHF-FONTI]"));
      }
    qInfo ("%s: %d nominativi della fase tardiva tutti noti", qPrintable (which), late);
  }

private:
  QTemporaryDir dir_;
  QString path_;
  std::shared_ptr<Call3Index> index_;
};

QTEST_GUILESS_MAIN (TestNbmCall3Lookup)
#include "test_nbm_call3_lookup.moc"

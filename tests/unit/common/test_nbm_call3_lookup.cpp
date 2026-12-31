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
#include "widgets/NbmCall3Pending.hpp"  // voce 492: CALL3-in-attesa.txt
#include "widgets/NbmTestNoNet.hpp"     // voce 492 secondo punto: niente download in prova

#include <QFileInfo>
#include <QHash>
#include <QRegularExpression>
#include <QSet>
#include <QSaveFile>                      // voce 486: closeWaitsForUpdate
#include <QSemaphore>
#include <QScopeGuard>                    // voce 492
#include <QtConcurrent/QtConcurrentRun>

using nbm::Call3Index;

namespace
{
  // IC8TEM-Claude (18/12, voce 492 seguito, sessione generale: «correggilo»): righe come quelle del CALL3.TXT di serie e di
  // quello dell'aggiornamento quotidiano (segnaposto con la spiegazione dopo, blocco // [NBMODES-FISSI], cluster con la
  // data). Prima tutto finiva in testa e in fondo si aggiungevano tre blocchi vuoti con le voci imparate, sotto quelle
  // vecchie (la prima vince: una stazione spostata restava col locatore vecchio)
  QByteArray seriesCall3 ()
  {
    return QByteArray {
      "// CALL3.TXT di NBMODES-IC8TEM, 2026-12-08 (dal CALL3.TXT di LIVETROPOVHF del 2026-12-04, stesso formato e stesse regole)\n"
      "// Version: NBMODES 2026-12-08\n"
      "// Contains 7 unique callsigns.\n"
      "//\n"
      "// [LIVETROPOVHF-MANUALI] voci inserite a mano: valgono sopra tutto e restano agli aggiornamenti / manual entries: win over everything and survive updates\n"
      "IK8ZZZ,JN70AA,,,\n"
      "// [NBMODES-FISSI] locatori dai log ADIF di IC8TEM: valgono sopra cluster e fonti e restano agli aggiornamenti / fixed locators from IC8TEM's logs\n"
      "IK0PET,JN61FU,,,\n"
      "I0AMW,JN61,,,\n"
      "// [LIVETROPOVHF-CLUSTER] locatore a 6 caratteri dichiarato dalla stazione negli spot automatici (DM4X, RBN), data dell'ultima conferma / locator declared by the station itself\n"
      "YU4DUI,KN04FS,2026-12-01,,\n"
      "// [LIVETROPOVHF-FONTI] tutte le altre voci / all other entries\n"
      "1A3A,JN61FV93,,,\n"       // locatore a 8 caratteri: 56.737 righe cosi' nel CALL3.TXT di serie (revisione)
      "2E0AJS,IO91WM57,,,\n"
      "DL1ABC,JO62,,,\n"
      "OH2BH,KP20IC,,,\n"
      "W1AW,FN31PR,,,\n"};
  }
  QByteArray readAllOf (QString const& path)
  {
    QFile f {path};
    return f.open (QIODevice::ReadOnly) ? f.readAll () : QByteArray {};
  }
  void writeAllOf (QString const& path, QByteArray const& bytes)
  {
    QFile f {path};
    QVERIFY (f.open (QIODevice::WriteOnly | QIODevice::Truncate));
    QCOMPARE (f.write (bytes), qint64 (bytes.size ()));
  }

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
          // voce 492 seguito (18/12): segnaposto anche con la spiegazione dopo e blocco FISSI, come Call3Updater::merge
          // (prima il confronto era esatto e sul CALL3 di serie a mano, fisse e cluster non risultavano fissate)
          if (t.startsWith ("// [LIVETROPOVHF-MANUALI]") || t.startsWith ("// [NBMODES-FISSI]")
              || t.startsWith ("// [LIVETROPOVHF-CLUSTER]")) {pinned = true; continue;}
          if (t.startsWith ("// [LIVETROPOVHF-FONTI]")) {pinned = false; continue;}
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
    // voce 492 seguito: blocco FISSI con la spiegazione dopo il segnaposto, come nel CALL3 di serie, e un commento «// [»
    out += "// [NBMODES-FISSI] locatori fissi / fixed locators\n";
    out += "I0AMW,JN61,,,\n";
    out += "// [ALTRO] un commento qualsiasi\n";
    out += "// [LIVETROPOVHF-CLUSTER] localit\xE0 dichiarata\n";   // revisione: segnaposto per la via lenta (byte > 0x7F)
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

  // IC8TEM-Claude (31/12, voce 887): il locatore sta in 4 byte. Primo e ultimo valore di ogni coppia, 4 e 6 caratteri,
  // fissati e no, letti dal file e corretti sul posto
  void packedGrids ()
  {
    QStringList const grids {"AA00", "AA00AA", "RR99", "RR99XX", "AR09AX", "RA90XA", "JN61", "JN61AA", "JN71XX"};
    QTemporaryDir dir;
    auto const path = dir.filePath ("CALL3.TXT");
    QFile f {path};
    QVERIFY (f.open (QIODevice::WriteOnly));
    f.write ("// [LIVETROPOVHF-MANUALI]\n");
    for (int i = 0; i < grids.size (); ++i) f.write (QString {"F%1XX,%2,,,\n"}.arg (i).arg (grids[i]).toLatin1 ());
    f.write ("// [LIVETROPOVHF-FONTI]\n");
    for (int i = 0; i < grids.size (); ++i) f.write (QString {"L%1XX,%2,,,\n"}.arg (i).arg (grids[i]).toLatin1 ());
    f.close ();
    auto const idx = Call3Index::load (path);
    QCOMPARE (idx->size (), 2 * grids.size ());
    auto const check = [&] (QString const& call, QString const& grid, bool fixed) {
        QString g;
        bool pinned = !fixed;
        return idx->lookup (call, &g, &pinned) == grid.size () && g == grid && pinned == fixed;
      };
    std::vector<std::pair<QString, QString>> changes;
    for (int i = 0; i < grids.size (); ++i)
      {
        QVERIFY2 (check (QString {"F%1XX"}.arg (i), grids[i], true), qPrintable (grids[i]));
        QVERIFY2 (check (QString {"L%1XX"}.arg (i), grids[i], false), qPrintable (grids[i]));
        auto const& next = grids[(i + 1) % grids.size ()];
        changes.emplace_back (QString {"F%1XX"}.arg (i), next);
        changes.emplace_back (QString {"L%1XX"}.arg (i), next);
        changes.emplace_back (QString {"N%1XX"}.arg (i), next);
      }
    idx->patch (changes, {});
    QCOMPARE (idx->size (), 3 * grids.size ());
    for (int i = 0; i < grids.size (); ++i)
      {
        auto const& next = grids[(i + 1) % grids.size ()];
        QVERIFY2 (check (QString {"F%1XX"}.arg (i), grids[i], true), qPrintable (grids[i]));   // fissata: resta
        QVERIFY2 (check (QString {"L%1XX"}.arg (i), next, false), qPrintable (next));
        QVERIFY2 (check (QString {"N%1XX"}.arg (i), next, false), qPrintable (next));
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
    // voce 492 (revisione): se una verifica qui sotto fallisce, il thread dell'aggiornamento non resta fermo per sempre
    auto release = qScopeGuard ([&go, update] () mutable {if (!update.isFinished ()) {go.release (); update.waitForFinished ();}});
    QHash<QString, QString> learned;
    learned.insert ("YU1ABC", "KN04");
    // voce 492: come flushAtClose, prima il file a parte e poi la scrittura in sottofondo
    QVERIFY (nbm::G7Locator::savePending (path, learned));
    auto const pending = d.filePath (nbm::call3pending::fileName ());
    auto close = nbm::G7Locator::writeAfter (path, learned, {QFuture<void> {}, update});
    QThread::msleep (300);
    QVERIFY (!close.isFinished ());   // aspetta l'aggiornamento
    {
      QFile f {path};
      QVERIFY (f.open (QIODevice::ReadOnly));
      QVERIFY (!f.readAll ().contains ("YU1ABC"));
    }
    QCOMPARE (nbm::G7Locator::loadPending (path), learned);   // voce 492: intanto il locatore e' al sicuro nel file
    go.release ();
    close.waitForFinished ();
    QFile f {path};
    QVERIFY (f.open (QIODevice::ReadOnly));
    auto const text = f.readAll ();
    QVERIFY2 (text.contains ("OH2BH,KP20"), text.constData ());    // il file dell'aggiornamento resta
    QVERIFY2 (text.contains ("YU1ABC,KN04"), text.constData ());   // e il locatore della chiusura c'e'
    QVERIFY (text.contains ("IK0PET,JN61"));
    QVERIFY (!QFile::exists (pending));   // voce 492: scritto, il file a parte non serve piu'
  }

  // voce 492 seguito: apply_learned sul CALL3.TXT di serie (seriesCall3, sopra), via veloce e via completa
  void applyLearnedSeriesLayout ()
  {
    QTemporaryDir d;
    QVERIFY (d.isValid ());
    auto const path = d.filePath ("CALL3.TXT");
    writeAllOf (path, seriesCall3 ());
    QHash<QString, QString> const learned {
      {"ZZ9XYZ", "JN70AB"},     // nuovo
      {"OH2BH", "!KP20LE"},     // stazione spostata: si sostituisce
      {"DL1ABC", "JO62QM"},     // da 4 a 6 caratteri dello stesso quadrato
      {"IK0PET", "!JN61FV"},    // voce fissa: non si tocca
      {"YU4DUI", "!KN04AA"},    // cluster: non si tocca
      {"IK8ZZZ", "!JN70BB"},    // a mano: non si tocca
      {"1A3A", "JN61FV"}};      // riga senza locatore valido: la voce nuova la sostituisce
    QCOMPARE (nbm::G7Locator::applyLearned (path, learned), 4);
    QByteArray const expect {
      "// CALL3.TXT di NBMODES-IC8TEM, 2026-12-08 (dal CALL3.TXT di LIVETROPOVHF del 2026-12-04, stesso formato e stesse regole)\n"
      "// Version: NBMODES 2026-12-08\n"
      "// Contains 7 unique callsigns.\n"
      "//\n"
      "// [LIVETROPOVHF-MANUALI] voci inserite a mano: valgono sopra tutto e restano agli aggiornamenti / manual entries: win over everything and survive updates\n"
      "IK8ZZZ,JN70AA,,,\n"
      "// [NBMODES-FISSI] locatori dai log ADIF di IC8TEM: valgono sopra cluster e fonti e restano agli aggiornamenti / fixed locators from IC8TEM's logs\n"
      "IK0PET,JN61FU,,,\n"
      "I0AMW,JN61,,,\n"
      "// [LIVETROPOVHF-CLUSTER] locatore a 6 caratteri dichiarato dalla stazione negli spot automatici (DM4X, RBN), data dell'ultima conferma / locator declared by the station itself\n"
      "YU4DUI,KN04FS,2026-12-01,,\n"
      "// [LIVETROPOVHF-FONTI] tutte le altre voci / all other entries\n"
      "1A3A,JN61FV,,,\n"
      "2E0AJS,IO91WM57,,,\n"        // tenuta com'era (prima la via completa la perdeva)
      "DL1ABC,JO62QM,,,\n"
      "OH2BH,KP20LE,,,\n"
      "W1AW,FN31PR,,,\n"
      "ZZ9XYZ,JN70AB,,,\n"};
    auto const fast = readAllOf (path);
    QCOMPARE (fast, expect);   // le voci al loro posto, nessun blocco in piu'
    // via completa (righe con CR LF: la via veloce non le prende) = stesso file, byte per byte
    QByteArray crlf = seriesCall3 ();
    crlf.replace ("\n", "\r\n");
    writeAllOf (path, crlf);
    QCOMPARE (nbm::G7Locator::applyLearned (path, learned), 4);
    QCOMPARE (readAllOf (path), expect);
    // l'indice legge il risultato: la stazione spostata e quella nuova hanno il locatore nuovo, le voci fisse il loro
    auto const idx = Call3Index::load (path);
    QString g;
    QCOMPARE (idx->lookup ("OH2BH", &g), 6);
    QCOMPARE (g, QStringLiteral ("KP20LE"));
    bool pinned = false;
    QCOMPARE (idx->lookup ("IK0PET", &g, &pinned), 6);
    QCOMPARE (g, QStringLiteral ("JN61FU"));
    // voce 492 seguito: segnaposto con la spiegazione riconosciuti anche dall'indice: a mano, fisse e cluster fissate
    QVERIFY (pinned);
    QVERIFY (idx->lookup ("IK8ZZZ", &g, &pinned) && pinned);
    QVERIFY (idx->lookup ("YU4DUI", &g, &pinned) && pinned);
    QVERIFY (idx->lookup ("OH2BH", &g, &pinned) && !pinned);
    QVERIFY (idx->known ("2E0AJS"));   // la fase tardiva lo conosce ancora
    QCOMPARE (idx->lookup ("1A3A", &g), 6);
    // una seconda scrittura resta pulita
    QCOMPARE (nbm::G7Locator::applyLearned (path, {{"AB1CDE", "FN42"}}), 1);
    auto const again = readAllOf (path);
    QCOMPARE (again.count ("// [LIVETROPOVHF-FONTI]"), 1);
    QCOMPARE (again.count ("// [NBMODES-FISSI]"), 1);
    QVERIFY (again.contains ("\nAB1CDE,FN42,,,\nDL1ABC,JO62QM,,,\n"));
  }

  // voce 834: le righe che non cambiano restano dai byte; un file fuori ordine subito dopo una riga cambiata non deve
  // passare per buono. Stesso risultato della via completa (righe con CR LF)
  void applyLearnedByteRuns ()
  {
    QTemporaryDir d;
    QVERIFY (d.isValid ());
    auto const path = d.filePath ("CALL3.TXT");
    QByteArray head;
    for (auto const& l : seriesCall3 ().split ('\n')) {head += l + '\n'; if (l.startsWith ("// [LIVETROPOVHF-FONTI]")) break;}
    QHash<QString, QString> const learned {{"DK5AA", "!JO43AA"}, {"DK5AB", "JO43BB"}};
    for (QByteArray const body : {"DK5AA,JN58,,,\nDK5AC,JN58,,,\nDK5AD,JN58AB,,,\n", "DK5AA,JN58,,,\nDK4ZZ,JN58,,,\nDK5AD,JN58AB,,,\n",
                                  "DK5AA,JN58,,,\nIK0PET,JN58,,,\nIK0PEU,JN58WM57,,,\n", "DK4AA,JN58,,,\nDK4AA,JN59,,,\n"})
      {
        writeAllOf (path, head + body);
        QCOMPARE (nbm::G7Locator::applyLearned (path, learned), 2);
        auto const bytes = readAllOf (path);
        auto crlf = head + body;
        crlf.replace ("\n", "\r\n");
        writeAllOf (path, crlf);
        QCOMPARE (nbm::G7Locator::applyLearned (path, learned), 2);
        QCOMPARE (bytes, readAllOf (path));
      }
  }

  // un file gia' sporcato dalla via di prima si ripulisce alla prima scrittura senza perdere voci; le voci dei blocchi
  // doppi in fondo (i locatori imparati scritti allora) valgono, salvo sopra le voci fisse, a mano e del cluster
  void applyLearnedCleansDirtyFile ()
  {
    QTemporaryDir d;
    QVERIFY (d.isValid ());
    auto const path = d.filePath ("CALL3.TXT");
    // come lo lasciava la via di prima: il file intero (senza righe vuote) e in fondo i tre segnaposto nudi
    QByteArray const dirty = seriesCall3 ()
      + "// [LIVETROPOVHF-MANUALI]\n"
        "W1AW,FN31PQ,,,\n"   // revisione: voce a mano aggiunta sotto il segnaposto nudo, dopo la stessa fra le fonti
        "// [LIVETROPOVHF-CLUSTER]\n// [LIVETROPOVHF-FONTI]\n"
        "IK0PET,JN61FV,,,\nOH2BH,KP20LE,,,\nZZ9XYZ,JN70AB,,,\n";
    writeAllOf (path, dirty);
    QCOMPARE (nbm::G7Locator::applyLearned (path, {{"AB1CDE", "FN42"}}), 1);
    auto const text = readAllOf (path);
    for (auto const m : {"// [LIVETROPOVHF-MANUALI]", "// [NBMODES-FISSI]", "// [LIVETROPOVHF-CLUSTER]", "// [LIVETROPOVHF-FONTI]"})
      QVERIFY2 (text.count (m) == 1, m);
    QVERIFY (text.contains ("// [LIVETROPOVHF-FONTI] tutte le altre voci"));   // il segnaposto resta con la spiegazione
    QVERIFY2 (text.endsWith ("// [LIVETROPOVHF-FONTI] tutte le altre voci / all other entries\n"
                             "1A3A,JN61FV93,,,\n2E0AJS,IO91WM57,,,\n"
                             "AB1CDE,FN42,,,\nDL1ABC,JO62,,,\nOH2BH,KP20LE,,,\nZZ9XYZ,JN70AB,,,\n"), text.constData ());
    // W1AW e' a mano: una volta sola, nel blocco a mano (come Call3Updater::merge), non anche fra le fonti
    QVERIFY (text.contains ("\nIK8ZZZ,JN70AA,,,\nW1AW,FN31PQ,,,\n// [NBMODES-FISSI]"));
    QCOMPARE (text.count ("W1AW,"), 1);
    QVERIFY (text.contains ("\nIK0PET,JN61FU,,,\nI0AMW,JN61,,,\n// [LIVETROPOVHF-CLUSTER]"));
    QVERIFY (!text.contains ("IK0PET,JN61FV"));   // sotto la voce fissa non valeva neanche prima
    QVERIFY (text.contains ("\nYU4DUI,KN04FS,2026-12-01,,\n"));
    // nessun nominativo perso: tutti quelli del file sporcato ci sono ancora
    for (auto const c : {"IK8ZZZ", "IK0PET", "I0AMW", "YU4DUI", "1A3A", "2E0AJS", "DL1ABC", "OH2BH", "W1AW", "ZZ9XYZ"})
      QVERIFY2 (text.contains (QByteArray {"\n"} + c + ','), c);
    // e dopo la pulizia la scrittura successiva prende la via veloce: stesso risultato della via completa
    QByteArray const clean = text;
    QCOMPARE (nbm::G7Locator::applyLearned (path, {{"AB1CDF", "FN43"}}), 1);
    auto const fast = readAllOf (path);
    QByteArray crlf = clean;
    crlf.replace ("\n", "\r\n");
    writeAllOf (path, crlf);
    QCOMPARE (nbm::G7Locator::applyLearned (path, {{"AB1CDF", "FN43"}}), 1);
    QCOMPARE (readAllOf (path), fast);
  }

  // IC8TEM-Claude (18/12, voce 492 seguito, revisione avversaria): uno spot del cluster non cambia in memoria una voce
  // a mano o fissa del CALL3 di serie (segnaposto con la spiegazione dopo); una voce delle fonti invece si'
  void clusterKeepsPinned ()
  {
    QTemporaryDir d;
    QVERIFY (d.isValid ());
    auto const path = d.filePath ("CALL3.TXT");
    writeAllOf (path, seriesCall3 ());
    QNetworkAccessManager nam;
    nbm::G7Locator g7 {&nam, path};
    g7.setEnabled (false);
    QTRY_VERIFY_WITH_TIMEOUT (!g7.indexBuildingNow () && g7.call3Ready (), 20000);
    QVERIFY (!g7.clusterCorrection ("IK0PET", "JN61FV"));   // fissa
    QVERIFY (!g7.clusterCorrection ("IK8ZZZ", "JN70AB"));   // a mano
    QVERIFY (!g7.clusterCorrection ("YU4DUI", "KN04FT"));   // cluster
    QVERIFY (g7.clusterCorrection ("OH2BH", "KP20LE"));     // fonti: si'
    QString g;
    QVERIFY (g7.call3Grid ("IK0PET", &g));
    QCOMPARE (g, QStringLiteral ("JN61FU"));
  }

  // IC8TEM-Claude (18/12, voce 492 secondo punto, IC8TEM: «Sì, niente download in prova»): in --test-mode niente
  // aggiornamento di CALL3.TXT e niente controllo degli aggiornamenti; resta solo l'elenco finto da file della voce 29
  void testNoNet ()
  {
    using namespace nbm::testnet;
    QCOMPARE (call3Update (false), Net::Allowed);
    QCOMPARE (call3Update (true), Net::Blocked);
    QCOMPARE (programUpdate (false, false), Net::Allowed);
    QCOMPARE (programUpdate (false, true), Net::Allowed);   // fuori dalle prove la variabile non conta
    QCOMPARE (programUpdate (true, false), Net::Blocked);
    QCOMPARE (programUpdate (true, true), Net::FakeList);
    // voce 492 terzo punto: pulsanti di scaricamento della parte WSJT-X (CALL3, CALL3 EME, cty.dat, libhamlib) e LoTW
    QCOMPARE (fileDownload (false), Net::Allowed);
    QCOMPARE (fileDownload (true), Net::Blocked);
    QVERIFY (lotwFetch (true, false));
    QVERIFY (!lotwFetch (true, true));    // in prova mai, neanche se il file manca
    QVERIFY (!lotwFetch (false, false));  // fuori dalle prove si scarica solo quando serve, come prima
    QVERIFY (!lotwFetch (false, true));
  }

  // IC8TEM-Claude (18/12, voce 492, IC8TEM: «File a parte»): le regole di CALL3-in-attesa.txt, senza file
  void pendingRules ()
  {
    using namespace nbm::call3pending;
    // file a meta' dopo uno spegnimento di colpo: valgono solo le righe intere e nella forma giusta
    QByteArray const raw {"// commento\nYU1ABC,KN04\r\n  oh2bh , !KP20AB \nDL1XX,JO6\nW1AW,FN31PR,,,\nAB,JN61\n"
                          "IK0PET,JN61\nBAD CALL,JN61\nK1ABC,SS00\nK1ABC2,!JN61\n\nIK0PET,JN62AA\nS51QQQ,JN76"};
    auto const p = parse (raw);
    QCOMPARE (p.size (), 3);
    QCOMPARE (p.value ("YU1ABC"), QStringLiteral ("KN04"));
    QVERIFY (!p.contains ("OH2BH"));                              // minuscole: non e' una riga scritta da NBMODES
    QCOMPARE (p.value ("IK0PET"), QStringLiteral ("JN62AA"));     // l'ultima vince
    QCOMPARE (p.value ("K1ABC2"), QStringLiteral ("!JN61"));      // sostituisce quello di CALL3.TXT
    QVERIFY (!p.contains ("S51QQQ"));                             // riga tagliata (senza a capo): non vale
    QVERIFY (!p.contains ("W1AW") && !p.contains ("DL1XX") && !p.contains ("AB") && !p.contains ("K1ABC"));
    QVERIFY (parse (QByteArray (4096, '\0')).isEmpty ());        // zeri di NTFS
    QVERIFY (parse ("").isEmpty ());
    QVERIFY (parse (QByteArray::fromHex ("c3a8e282ac0a2c0a2c2c0a")).isEmpty ());
    QVERIFY (valueOk ("JN61") && valueOk ("!JN61AB") && !valueOk ("!!JN61") && !valueOk ("JN61A") && !valueOk ("jn61"));
    QVERIFY (callOk ("EA8/OH2TTT") && !callOk ("IK") && !callOk ("<IK0PET>") && !callOk ("IK0PET,"));
    // si legge quello che si scrive
    QHash<QString, QString> a {{"YU1ABC", "KN04"}, {"K1ABC2", "!JN61AB"}, {"EA8/OH2TTT", "IL18"}};
    QCOMPARE (parse (text (a)), a);
    QCOMPARE (text (a), text (QHash<QString, QString> {{"EA8/OH2TTT", "IL18"}, {"K1ABC2", "!JN61AB"}, {"YU1ABC", "KN04"}}));
    // chiusura: il lotto (piu' nuovo) vince su quello che il file ha gia'
    auto const m = merge ({{"YU1ABC", "KN04"}, {"OH2BH", "KP20"}}, {{"YU1ABC", "KN04FR"}, {"W1AW", "FN31"}});
    QCOMPARE (m, (QHash<QString, QString> {{"YU1ABC", "KN04FR"}, {"OH2BH", "KP20"}, {"W1AW", "FN31"}}));
    // dopo la scrittura si tolgono solo le voci scritte con lo stesso locatore: un locatore diverso nel file (piu' nuovo,
    // messo dalla chiusura mentre un salvataggio scriveva quello vecchio) resta
    QCOMPARE (remainder (m, {{"YU1ABC", "KN04AA"}, {"W1AW", "FN31"}}),
              (QHash<QString, QString> {{"YU1ABC", "KN04FR"}, {"OH2BH", "KP20"}}));
    QVERIFY (remainder (m, m).isEmpty ());
    // ...salvo i locatori ripresi all'avvio, sostituiti in learned_ da uno piu' nuovo: la voce del file non serve piu'
    QCOMPARE (remainder (m, {{"YU1ABC", "KN04AA"}}, {{"YU1ABC", "KN04FR"}}),
              (QHash<QString, QString> {{"OH2BH", "KP20"}, {"W1AW", "FN31"}}));
    // ma un ripreso che il lotto non ha resta, e un ripreso diverso da quello del file non toglie niente
    QCOMPARE (remainder (m, {{"W1AW", "FN31"}}, {{"OH2BH", "KP20"}}).size (), 2);
    QCOMPARE (remainder (m, {{"YU1ABC", "KN04AA"}}, {{"YU1ABC", "KN04"}}).size (), 3);
    // all'avvio
    QCOMPARE (startStep (false, true, false, false, false), Step::Nothing);
    QCOMPARE (startStep (true, true, false, false, false), Step::Write);
    QCOMPARE (startStep (true, false, false, false, false), Step::Wait);   // indice non pronto
    QCOMPARE (startStep (true, true, true, false, false), Step::Wait);     // salvataggio in corso
    QCOMPARE (startStep (true, true, false, true, false), Step::Wait);     // aggiornamento quotidiano in corso
    QCOMPARE (startStep (true, true, false, false, true), Step::Wait);     // chiusura della finestra di prima
    // i locatori ripresi non aspettano l'ora; senza, si aspetta come prima
    QVERIFY (nbm::call3SaveDue (true, 0, true));
    QVERIFY (!nbm::call3SaveDue (false, 0, true));
    QVERIFY (!nbm::call3SaveDue (true, 10 * 60 * 1000, false));
    QVERIFY (nbm::call3SaveDue (true, nbm::kCall3SaveMs, false));
  }

  // voce 492: la chiusura non ha fatto in tempo (processo uscito dopo 30 s): al prossimo avvio i locatori valgono
  // subito, entrano in CALL3.TXT in sottofondo e il file a parte si cancella; una riga tagliata non rompe niente
  void pendingNextStart ()
  {
    QTemporaryDir d;
    QVERIFY (d.isValid ());
    auto const path = d.filePath ("CALL3.TXT");
    {
      QFile f {path};
      QVERIFY (f.open (QIODevice::WriteOnly));
      f.write ("// prova\nIK0PET,JN61,,,\nOH2BH,KP20,,,\n");
    }
    auto const pending = d.filePath (nbm::call3pending::fileName ());
    {
      QFile f {pending};
      QVERIFY (f.open (QIODevice::WriteOnly));
      f.write ("// in attesa\nYU1ABC,KN04FR\nOH2BH,!KP20LE\nS51QQQ,JN7");   // l'ultima riga e' tagliata
    }
    QNetworkAccessManager nam;
    nbm::G7Locator g7 {&nam, path};
    g7.setEnabled (false);
    QVERIFY (g7.leftovers ());
    QCOMPARE (g7.known ("YU1ABC"), QStringLiteral ("KN04FR"));   // valgono subito
    QCOMPARE (g7.known ("OH2BH"), QStringLiteral ("KP20LE"));
    QTRY_VERIFY_WITH_TIMEOUT (!g7.leftovers () && !g7.writing (), 30000);
    QVERIFY (!QFile::exists (pending));
    QFile f {path};
    QVERIFY (f.open (QIODevice::ReadOnly));
    auto const text = f.readAll ();
    QVERIFY2 (text.contains ("YU1ABC,KN04FR"), text.constData ());
    QVERIFY2 (text.contains ("OH2BH,KP20LE"), text.constData ());   // stazione spostata: sostituito
    QVERIFY2 (!text.contains ("OH2BH,KP20,"), text.constData ());
    QVERIFY (!text.contains ("S51QQQ"));
    QVERIFY (text.contains ("IK0PET,JN61"));
    // l'indice si e' aggiornato (sul posto o riletto) e risponde col file nuovo
    QString g;
    QTRY_VERIFY_WITH_TIMEOUT (g7.call3Grid ("YU1ABC", &g), 20000);
    QCOMPARE (g, QStringLiteral ("KN04FR"));
  }

  // voce 492: all'avvio l'aggiornamento quotidiano sta riscrivendo CALL3.TXT: i locatori ripresi aspettano e il file a
  // parte resta; finito l'aggiornamento (che rilegge l'indice) entrano nel file nuovo
  void pendingWaitsForUpdate ()
  {
    QTemporaryDir d;
    QVERIFY (d.isValid ());
    auto const path = d.filePath ("CALL3.TXT");
    {
      QFile f {path};
      QVERIFY (f.open (QIODevice::WriteOnly));
      f.write ("// prova\nIK0PET,JN61,,,\n");
    }
    QVERIFY (nbm::G7Locator::savePending (path, {{"YU1ABC", "KN04"}}));
    QNetworkAccessManager nam;
    nbm::G7Locator g7 {&nam, path};
    g7.setEnabled (false);
    bool updating = true;
    g7.canWrite = [&updating] {return !updating;};
    QTRY_VERIFY_WITH_TIMEOUT (!g7.indexBuildingNow (), 20000);
    QThread::msleep (500);
    QCoreApplication::processEvents ();
    QVERIFY (g7.leftovers () && !g7.writing ());
    QVERIFY (QFile::exists (d.filePath (nbm::call3pending::fileName ())));
    {
      QSaveFile out {path};   // l'aggiornamento riscrive CALL3.TXT
      QVERIFY (out.open (QIODevice::WriteOnly));
      out.write ("// aggiornato\nIK0PET,JN61,,,\nOH2BH,KP20,,,\n");
      QVERIFY (out.commit ());
    }
    updating = false;
    g7.reloadIndex ();   // come MainWindow alla fine dell'aggiornamento
    QTRY_VERIFY_WITH_TIMEOUT (!g7.leftovers () && !g7.writing (), 30000);
    QVERIFY (!QFile::exists (d.filePath (nbm::call3pending::fileName ())));
    QFile f {path};
    QVERIFY (f.open (QIODevice::ReadOnly));
    auto const text = f.readAll ();
    QVERIFY2 (text.contains ("OH2BH,KP20") && text.contains ("YU1ABC,KN04"), text.constData ());
  }

  // voce 492: file a parte solo di zeri (spegnimento di colpo): si toglie, nessun errore, CALL3.TXT non si tocca; e due
  // chiusure in fila nello stesso processo (cambio di configurazione) tengono le righe di tutte e due finche' non sono
  // scritte
  void pendingJunkAndTwoCloses ()
  {
    QTemporaryDir d;
    QVERIFY (d.isValid ());
    auto const path = d.filePath ("CALL3.TXT");
    QByteArray const call3 {"// prova\nIK0PET,JN61,,,\n"};
    {
      QFile f {path};
      QVERIFY (f.open (QIODevice::WriteOnly));
      f.write (call3);
    }
    auto const pending = d.filePath (nbm::call3pending::fileName ());
    {
      QFile f {pending};
      QVERIFY (f.open (QIODevice::WriteOnly));
      f.write (QByteArray (2048, '\0'));
    }
    QNetworkAccessManager nam;
    {
      nbm::G7Locator g7 {&nam, path};
      g7.setEnabled (false);
      QVERIFY (!g7.leftovers ());
      QVERIFY (!QFile::exists (pending));
      QTRY_VERIFY_WITH_TIMEOUT (!g7.indexBuildingNow (), 20000);
    }
    QFile f {path};
    QVERIFY (f.open (QIODevice::ReadOnly));
    QCOMPARE (f.readAll (), call3);
    // prima chiusura e seconda (piu' nuova per YU1ABC) prima che la prima abbia scritto
    QVERIFY (nbm::G7Locator::savePending (path, {{"YU1ABC", "KN04"}, {"OH2BH", "KP20"}}));
    QVERIFY (nbm::G7Locator::savePending (path, {{"YU1ABC", "KN04FR"}, {"W1AW", "FN31"}}));
    QCOMPARE (nbm::G7Locator::loadPending (path),
              (QHash<QString, QString> {{"YU1ABC", "KN04FR"}, {"OH2BH", "KP20"}, {"W1AW", "FN31"}}));
    // la prima ha scritto il suo lotto: YU1ABC resta, perche' il file ha il locatore piu' nuovo della seconda
    // (revisione avversaria: prima si toglieva e, se la seconda non finiva, tornava il locatore vecchio)
    nbm::G7Locator::settlePending (path, {{"YU1ABC", "KN04"}, {"OH2BH", "KP20"}});
    QCOMPARE (nbm::G7Locator::loadPending (path), (QHash<QString, QString> {{"YU1ABC", "KN04FR"}, {"W1AW", "FN31"}}));
    nbm::G7Locator::settlePending (path, {{"YU1ABC", "KN04FR"}, {"W1AW", "FN31"}});   // e poi la seconda
    QVERIFY (!QFile::exists (pending));
    nbm::G7Locator::settlePending (path, {{"W1AW", "FN31"}});   // senza file: niente
    QVERIFY (!QFile::exists (pending));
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
        p = false;
        QCOMPARE (idx->lookup ("I0AMW", &g, &p), 4);   // voce 492 seguito: blocco FISSI con la spiegazione
        QVERIFY (p);
        QVERIFY (!idx->known ("// [ALTRO] un commento qualsiasi"));
        QVERIFY (idx->lookup ("W2XYZ", &g, &p) == 4 && p);   // dopo il segnaposto CLUSTER letto dalla via lenta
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

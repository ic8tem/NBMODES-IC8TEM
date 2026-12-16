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
#include <QThread>

#include "widgets/NbmG7.hpp"

using nbm::Call3Index;

namespace
{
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

private:
  QTemporaryDir dir_;
  QString path_;
  std::shared_ptr<Call3Index> index_;
};

QTEST_GUILESS_MAIN (TestNbmCall3Lookup)
#include "test_nbm_call3_lookup.moc"

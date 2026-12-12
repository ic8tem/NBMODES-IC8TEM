// IC8TEM-Claude (12/12, voce 390 A1, IC8TEM: «studia se è ancora possibile ottenere ottimizzazioni dell'uso di CPU e
// RAM, senza distruggere le prestazioni dell'intero programma»): il database dei nominativi della fase tardiva fatto
// di hash (widgets/NbmLateCallDb.hpp) deve rispondere come il QSet<QString> di prima, riga per riga dei file
// ALLCALL7.TXT / CALL3.TXT, con meno di un quinto della memoria.

#include <QtTest>
#include <QSet>
#include <QRandomGenerator>

#include "widgets/NbmLateCallDb.hpp"

namespace
{
  // la regola di prima (mainwindow_late.cpp fino alla 1.10.0)
  QString oldCall (QByteArray const& raw)
  {
    auto const l = raw.trimmed ();
    if (l.isEmpty () || l.startsWith ("//")) return {};
    auto const c = QString::fromLatin1 (l.left (l.indexOf (',') < 0 ? l.size () : l.indexOf (','))).toUpper ();
    return c.size () >= 3 ? c : QString {};
  }

  QString randomCall (QRandomGenerator& g)
  {
    static char const L[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    static char const D[] = "0123456789";
    QString c;
    int const pre = 1 + int (g.bounded (2));
    for (int i = 0; i < pre; ++i) c += QLatin1Char (L[g.bounded (26)]);
    c += QLatin1Char (D[g.bounded (10)]);
    int const suf = 1 + int (g.bounded (3));
    for (int i = 0; i < suf; ++i) c += QLatin1Char (L[g.bounded (26)]);
    return c;
  }
}

class TestNbmLateCallDb : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void sameAnswersAsTheOldSet ()
  {
    QList<QByteArray> const lines {
      "// commento", "", "   ", "IK0ABC", "ik0abc,JN61,,", "  IC8TEM ,JN70", "IC8TEM,JN70", "K1JT,FN20,Joe",
      "AB", "A1,xx", "DL/IK0ABC,JO62", "EA8/DL1ABC", "VE3NEA,FN03\r", "W1AW/P,FN31", "3D2AG", "OK1-RAY"};
    QSet<QString> old;
    nbm::late::CallDb db;
    for (auto const& l : lines)
      {
        auto const c = oldCall (l);
        if (!c.isEmpty ()) old.insert (c);
        db.add (nbm::late::callOfLine (l));
      }
    db.finish ();
    QCOMPARE (db.size (), std::size_t (old.size ()));
    for (auto const& c : old) QVERIFY2 (db.contains (c), qPrintable (c));
    for (auto const& q : {"IK0ABC", "IC8TEM", "K1JT", "DL/IK0ABC", "W1AW/P", "VE3NEA", "3D2AG", "OK1-RAY",
                          "IK0ABD", "AB", "A1", "IC8TE", "W1AW", "DL1ABC", "VE3NEA,FN03", "IC8TEM "})
      QCOMPARE (db.contains (QString::fromLatin1 (q)), old.contains (QString::fromLatin1 (q)));
  }

  void emptyDbKnowsNothing ()
  {
    nbm::late::CallDb db;
    QVERIFY (!db.contains (QStringLiteral ("IK0ABC")));
    db.finish ();
    QVERIFY (!db.contains (QStringLiteral ("IK0ABC")));
  }

  // 300.000 nominativi a caso: tutti trovati, nessuno degli altri 300.000 scambiato per noto, 8 byte a voce
  void manyCallsNoFalseHits ()
  {
    QRandomGenerator g {390};
    QSet<QString> in;
    nbm::late::CallDb db;
    while (in.size () < 300000)
      {
        auto const c = randomCall (g);
        if (in.contains (c)) continue;
        in.insert (c);
        db.add (nbm::late::callOfLine (c.toLatin1 () + ",JN61"));
      }
    db.finish ();
    QCOMPARE (db.size (), std::size_t (in.size ()));
    QVERIFY (db.bytes () <= 300000 * sizeof (quint64) + 64);
    for (auto const& c : in) QVERIFY (db.contains (c));
    int checked = 0, wrong = 0;
    while (checked < 300000)
      {
        auto const c = randomCall (g) + QStringLiteral ("X");   // quelli già inseriti si saltano qui sotto
        if (in.contains (c)) continue;
        ++checked;
        if (db.contains (c)) ++wrong;
      }
    QCOMPARE (wrong, 0);
  }
};

QTEST_GUILESS_MAIN (TestNbmLateCallDb)
#include "test_nbm_late_calldb.moc"

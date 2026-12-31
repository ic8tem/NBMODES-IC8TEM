// IC8TEM-Claude (29/12, voce 828): righe della fase mobile di MSK144 solo in aggiunta (widgets/NbmMskMobile.hpp)
#include <QtTest>
#include <random>
#include "widgets/NbmMskMobile.hpp"

using namespace nbm::mskmobile;

namespace
{
  struct Shown {QString utc; int dB; double T; QString msg; char src; bool mobile;};
  struct Row {double t; int snr; QString message; bool mobile;};

  // le due regole come le usano nbmFastDecodeLine e addDecodeLine
  bool band (QList<Shown> & l, Shown const& s)
  {
    if (seenBy (l, s.utc, s.msg, s.T, s.mobile)) return false;
    l << s;
    return true;
  }
  void list (QList<Row> & l, Row const& d)
  {
    int const at = place (l, d);
    if (at >= 0) l[at] = d; else if (at == -1) l << d;
  }
}

class TestNbmMskMobileRows : public QObject
{
  Q_OBJECT

private slots:
  // voce 900: la sigla «a2» sta fuori dal messaggio
  void apTag ()
  {
    QString const l = "120000  -3  4.1 1500 &  IC8TEM IK3BNO R-07";
    QString const t = withApTag (l);
    QVERIFY (t.endsWith (" a2"));
    QCOMPARE (t.mid (24, 37).trimmed (), QString {"IC8TEM IK3BNO R-07"});
    QCOMPARE (t.size (), 24 + 37 + 3);
    QCOMPARE (withApTag ("riga strana"), QString {"riga strana"});
  }

  // la riga di oggi (o di MSHV) arriva dopo quella mobile: passa lo stesso, coi suoi dB
  void todayAfterMobile ()
  {
    QList<Shown> l;
    QVERIFY (band (l, {"120000", -3, 4.1, "K1ABC W9XYZ EN37", 'W', true}));
    QVERIFY (band (l, {"120000", 4, 4.3, "K1ABC W9XYZ EN37", 'W', false}));
    QCOMPARE (seenBy (l, QString {"120000"}, QString {"K1ABC W9XYZ EN37"}, 4.3, false), 'W');
    QList<Shown> m;
    QVERIFY (band (m, {"120000", -3, 4.1, "K1ABC W9XYZ EN37", 'W', true}));
    QVERIFY (band (m, {"120000", 4, 4.3, "K1ABC W9XYZ EN37", 'M', false}));
  }

  // la riga mobile dopo una di oggi, di MSHV o un'altra mobile non si mostra
  void mobileAfterToday ()
  {
    for (char const src : {'W', 'M', 'B'})
      {
        QList<Shown> l {{"120000", 4, 4.3, "K1ABC W9XYZ EN37", src, false}};
        QVERIFY (!band (l, {"120000", -3, 4.1, "K1ABC W9XYZ EN37", 'W', true}));
        QCOMPARE (l.size (), 1);
      }
    QList<Shown> l {{"120000", 4, 4.3, "K1ABC W9XYZ EN37", 'W', true}};
    QVERIFY (!band (l, {"120000", -3, 4.1, "K1ABC W9XYZ EN37", 'W', true}));
    QVERIFY (band (l, {"120000", -3, 9.1, "K1ABC W9XYZ EN37", 'W', true}));    // un altro ping
    QVERIFY (band (l, {"120000", -3, 4.1, "K1ABC W9XYZ R-03", 'W', true}));    // un altro messaggio
    QVERIFY (band (l, {"120030", -3, 4.1, "K1ABC W9XYZ EN37", 'W', true}));    // un altro periodo
  }

  // l'elenco del display: la riga di oggi prende il posto di quella mobile, con tutti i suoi valori
  void listReplaces ()
  {
    QList<Row> l;
    list (l, {4.1, -3, "A", true});
    list (l, {4.3, 4, "A", false});
    QCOMPARE (l.size (), 1);
    QCOMPARE (l[0].snr, 4);
    QCOMPARE (l[0].mobile, false);
    list (l, {4.2, -5, "A", true});
    QCOMPARE (l.size (), 1);
    QCOMPARE (l[0].snr, 4);
    // c'e' gia' una riga di oggi vicina: come oggi si scarta, e la mobile piu' vicina resta com'e'
    QList<Row> m {{4.0, -3, "A", true}, {4.35, 4, "A", false}};
    QCOMPARE (place (m, Row {4.2, 7, "A", false}), -2);
  }

  // sequenze a caso: le righe di oggi mostrate sono le stesse, nello stesso ordine, con e senza righe mobili in mezzo
  void randomSequences ()
  {
    std::mt19937 r {828};
    std::uniform_real_distribution<double> U {0, 1};
    for (int n = 0; n < 2000; ++n)
      {
        QList<Shown> with, without;
        QList<Row> lw, lo;
        double t = 0;
        for (int i = 0; i < 40; ++i)
          {
            t += 0.3 * U (r);
            bool const mob = U (r) < 0.4;
            QString const msg = U (r) < 0.6 ? "A" : "B";
            Shown const s {"120000", i, t, msg, U (r) < 0.7 || mob ? 'W' : 'M', mob};
            bool const a = band (with, s);
            if (!mob) QCOMPARE (a, band (without, s));
            Row const d {t, i, msg, mob};
            list (lw, d);
            if (!mob) list (lo, d);
          }
        QList<int> a, b, c, e;
        for (auto const& w : with) if (!w.mobile) a << w.dB;
        for (auto const& w : without) b << w.dB;
        for (auto const& w : lw) if (!w.mobile) c << w.snr;
        for (auto const& w : lo) e << w.snr;
        std::sort (c.begin (), c.end ());
        std::sort (e.begin (), e.end ());
        QCOMPARE (a, b);
        QCOMPARE (c, e);
      }
  }
};

QTEST_APPLESS_MAIN (TestNbmMskMobileRows)
#include "test_nbm_msk_mobile_rows.moc"

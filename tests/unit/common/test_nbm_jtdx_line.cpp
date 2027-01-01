// IC8TEM-Claude (7/12): riga di decodifica in stile JTDX
#include <QtTest>
#include "widgets/NbmJtdxLine.hpp"
#include "Decoder/decodedtext.h"

using namespace nbm::jtdxLine;

class TestNbmJtdxLine : public QObject
{
  Q_OBJECT
private Q_SLOTS:
  void compactAndExpand ()
  {
    QString const wsjtx = QStringLiteral ("143600 -19  0.6 1870 ~  IK4LZH RA9AGL -22");
    QString head = wsjtx;
    QCOMPARE (compactHeader (&head), 2);
    QCOMPARE (head, QStringLiteral ("143600 -19  0.6 1870 ~ IK4LZH RA9AGL -22"));
    QCOMPARE (expand (head, 2), wsjtx);
    // righe gia' scritte col vecchio segno 3 (spazio del DT tolto) si rileggono ancora
    QCOMPARE (expand (QStringLiteral ("143600 -19 0.6 1870 ~ IK4LZH RA9AGL -22"), 3), wsjtx);
    // DT negativo: resta lo spazio fra dB e DT, se no «-3-0.1»
    QString const negative = QStringLiteral ("143600  -3 -0.1 1251 ~  UA6ANQ OE6BAU 73");
    QString c = negative;
    QCOMPARE (compactHeader (&c), 2);
    QCOMPARE (c, QStringLiteral ("143600  -3 -0.1 1251 ~ UA6ANQ OE6BAU 73"));
    QCOMPARE (expand (c, 2), negative);
    QString odd = QStringLiteral ("free text without columns");
    QCOMPARE (compactHeader (&odd), 0);
    QCOMPARE (expand (odd, 0), odd);
  }
  void styleMovesLotwAndHint ()
  {
    QString const line = QStringLiteral ("143600 -20  0.2  601 ~  KB9ZM JG4AKL RR73            a1") + QChar::Nbsp + QStringLiteral ("  Japan  ●");
    auto const st = style (line, false);
    QCOMPARE (st.compact, 2);
    // pallino dopo 22 caratteri di messaggio (colonna 44 di WSJT-X, meno lo spazio tolto dopo il modo, piu' i secondi)
    QCOMPARE (st.marker, 44 - 1 + 2 + 1);
    QVERIFY (st.marker > 0);
    QCOMPARE (st.text.at (st.marker), QChar {0x25CF});
    QVERIFY (st.text.endsWith (QStringLiteral ("Japan a1")));
    QCOMPARE (st.text.at (st.marker - 1), QChar::Nbsp);
    // il doppio clic legge solo prima del separatore, rimesso nelle colonne di WSJT-X
    DecodedText const dt {expand (st.text, st.compact)};
    QCOMPARE (dt.frequencyOffset (), 601);
    QCOMPARE (dt.message ().trimmed (), QStringLiteral ("KB9ZM JG4AKL RR73"));
  }
  void lateMarkAndNoLotw ()
  {
    QString const line = QStringLiteral ("143600 -12  0.1  335 ~  JE1FQV DL7VTE -10       (L)") + QChar::Nbsp + QStringLiteral ("  Germany");
    auto const st = style (line, false);
    QCOMPARE (st.text.at (st.marker), QChar::Nbsp);
    QVERIFY (st.text.endsWith (QStringLiteral ("Germany (L)")));
  }
  // la sigla gia' nella parte aggiunta (dopo il nbsp, da sola o dopo il paese) va dopo il paese con uno spazio
  void hintInAppendage ()
  {
    auto st = style (QStringLiteral ("060522 -10  0.3  815 ~  K1ABC VK2XYZ -12") + QChar::Nbsp + QStringLiteral ("a1"), false);
    QVERIFY (st.text.endsWith (QStringLiteral (" a1")));
    QVERIFY (st.text.mid (st.text.indexOf (QChar::Nbsp)).contains (QStringLiteral (" a1")));
    st = style (QStringLiteral ("060522 -10  0.3  815 ~  K1ABC VK2XYZ -12") + QChar::Nbsp + QStringLiteral ("Australia a2"), false);
    QVERIFY (st.text.endsWith (QStringLiteral ("Australia a2")));
    // 8/12: la sigla scritta prima del paese («a9 Bulgaria», come la prepara DisplayText) va dopo il paese
    st = style (QStringLiteral ("075430 -12  0.1 1484 ~  CQ LZ2ZD KN23") + QChar::Nbsp + QStringLiteral ("a9 Bulgaria"), false);
    QVERIFY (st.text.endsWith (QStringLiteral ("Bulgaria a9")));
    QCOMPARE (st.text.at (st.marker), QChar::Nbsp);
    st = style (QStringLiteral ("075430 -12  0.1 1484 ~  CQ LZ2ZD KN23") + QChar::Nbsp + QStringLiteral ("a7 (L) Bulgaria"), false);
    QVERIFY (st.text.endsWith (QStringLiteral ("Bulgaria a7 (L)")));
    // voce 716: «(B)» del Q65 segue la sigla
    st = style (QStringLiteral ("0754 -27  2.5 1484 :  CQ LZ2ZD KN23") + QChar::Nbsp + QStringLiteral ("q0 (B) Bulgaria"), false);
    QVERIFY (st.text.endsWith (QStringLiteral ("Bulgaria q0 (B)")));
    st = style (QStringLiteral ("0754 -27  2.5 1484 :  CQ LZ2ZD KN23") + QChar::Nbsp + QStringLiteral ("q0# (B) Bulgaria"), false);
    QVERIFY (st.text.endsWith (QStringLiteral ("Bulgaria q0# (B)")));
    // voce 646: la marca delle a priori mostrate dopo sta subito dopo il pallino
    st = style (QStringLiteral ("075430 -24  0.1 1484 ~  CQ LZ2ZD KN23") + QChar::Nbsp + QStringLiteral ("a1 [BYP] Bulgaria"), false);
    QCOMPARE (st.text.mid (st.marker + 1), QStringLiteral ("[BYP] Bulgaria a1"));
    // voce 938: la marca [?] non si confonde col «?» delle decodifiche incerte
    st = style (QStringLiteral ("075430 -24  0.1 1484 ~  IC8TEM LZ2ZD KN23") + QChar::Nbsp + QStringLiteral ("a2 [?] Bulgaria"), false);
    QCOMPARE (st.text.mid (st.marker + 1), QStringLiteral ("[?] Bulgaria a2"));
  }
  // 8/12: «il pallino nel primo carattere utile dopo il rigo grigio»
  void markerAfterPeriodLine ()
  {
    QString const sep = QStringLiteral ("------ 2026-12-08 - 07:54:30 UTC - 10m - FT8 ------");
    auto const st = style (QStringLiteral ("075430 -12  0.1 1484 ~  CQ LZ2ZD KN23"), false, 44, sep.size ());
    QCOMPARE (st.marker, sep.size ());
    QCOMPARE (st.text.at (st.marker - 1), QChar::Nbsp);
    QVERIFY (st.text.startsWith (QStringLiteral ("075430 -12  0.1 1484 ~ CQ LZ2ZD KN23")));
  }
  // DT positivo e negativo: messaggio e pallino nella stessa colonna
  void sameColumnWithNegativeDt ()
  {
    auto const pos = style (QStringLiteral ("035700 -11  0.2  698 ~  <RD4AM> W1AW/4 RR73"), false);
    auto const neg = style (QStringLiteral ("035645 -20 -0.4 2301 ~  AA1SL WD8OQS -03"), false);
    QCOMPARE (pos.text.indexOf (QLatin1Char ('~')), neg.text.indexOf (QLatin1Char ('~')));
    QCOMPARE (pos.marker, neg.marker);
  }
};

QTEST_GUILESS_MAIN (TestNbmJtdxLine)
#include "test_nbm_jtdx_line.moc"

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
    QCOMPARE (compactHeader (&head), 3);
    QCOMPARE (head, QStringLiteral ("143600 -19 0.6 1870 ~ IK4LZH RA9AGL -22"));
    QCOMPARE (expand (head, 3), wsjtx);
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
    QCOMPARE (st.compact, 3);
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
  }
};

QTEST_GUILESS_MAIN (TestNbmJtdxLine)
#include "test_nbm_jtdx_line.moc"

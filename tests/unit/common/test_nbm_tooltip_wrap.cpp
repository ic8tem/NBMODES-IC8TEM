// IC8TEM-Claude (9/12, voce 88): la funzione che decide se e come un fumetto va a capo
#include <QtTest>
#include <QApplication>
#include <QFontMetrics>
#include <QLabel>
#include <QTextDocument>
#include <QToolTip>

#include "widgets/NbmToolTipWrap.hpp"

using nbm::ToolTipWrap;

class TestNbmToolTipWrap final
  : public QObject
{
  Q_OBJECT

private:
  QFontMetrics fm () const {return QFontMetrics {QToolTip::font ()};}

  // il fumetto della finestra Log, voce 56 (italiano e tedesco: le frasi piu' lunghe)
  QString const longIt {QStringLiteral ("Mostra e conta come lavorati solo i QSO da questa data e ora UTC (AAAAMMGGhhmmss): "
                                        "i QSO precedenti tornano a comparire come nuovi nelle decodifiche. Il log non viene modificato")};
  QString const longDe {QStringLiteral ("Nur QSOs ab diesem UTC-Datum und dieser Uhrzeit (JJJJMMTThhmmss) als gearbeitet anzeigen und zählen: "
                                        "ältere QSOs erscheinen in den Dekodierungen wieder als neu. Das Log selbst wird nicht verändert")};

private Q_SLOTS:
  void shortTextUnchanged ()
  {
    QString out {QStringLiteral ("untouched")};
    QCOMPARE (nbm::toolTipWrapDecision (QStringLiteral ("Azzera il log"), fm (), 480, &out), ToolTipWrap::Unchanged);
    QCOMPARE (out, QStringLiteral ("untouched"));
    QCOMPARE (nbm::toolTipWrapDecision (QString {}, fm ()), ToolTipWrap::Unchanged);
    QCOMPARE (nbm::toolTipWrapDecision (QStringLiteral ("   "), fm ()), ToolTipWrap::Unchanged);
  }

  void longTextWrapped_data ()
  {
    QTest::addColumn<QString> ("text");
    QTest::newRow ("it") << longIt;
    QTest::newRow ("de") << longDe;
  }

  void longTextWrapped ()
  {
    QFETCH (QString, text);
    QVERIFY (fm ().horizontalAdvance (text) > 480);
    QString out;
    QCOMPARE (nbm::toolTipWrapDecision (text, fm (), 480, &out), ToolTipWrap::WrapPlain);
    QVERIFY (Qt::mightBeRichText (out));
    QVERIFY (out.contains (QStringLiteral ("white-space:pre-wrap")));
    // il testo resta lo stesso, parola per parola
    QTextDocument doc;
    doc.setHtml (out);
    QCOMPARE (doc.toPlainText (), text);
  }

  void specialCharsEscaped ()
  {
    QString const text = QStringLiteral ("Usa <CALL> & <GRID> nei messaggi liberi, ") + longIt;
    QString out;
    QCOMPARE (nbm::toolTipWrapDecision (text, fm (), 480, &out), ToolTipWrap::WrapPlain);
    QVERIFY (out.contains (QStringLiteral ("&lt;CALL&gt; &amp; &lt;GRID&gt;")));
    QTextDocument doc;
    doc.setHtml (out);
    QCOMPARE (doc.toPlainText (), text);
  }

  void htmlLeftAlone ()
  {
    QString out {QStringLiteral ("untouched")};
    QString const html = QStringLiteral ("<html><head/><body><p>") + longIt + QStringLiteral ("</p></body></html>");
    QCOMPARE (nbm::toolTipWrapDecision (html, fm (), 480, &out), ToolTipWrap::CapHtml);
    QCOMPARE (out, QStringLiteral ("untouched"));   // il testo HTML non si tocca
    QCOMPARE (nbm::toolTipWrapDecision (QStringLiteral ("<table><tr><td>") + longIt + QStringLiteral ("</td></tr></table>"), fm ()),
              ToolTipWrap::Unchanged);
    QCOMPARE (nbm::toolTipWrapDecision (QStringLiteral ("<p style='white-space:nowrap'>") + longIt + QStringLiteral ("</p>"), fm ()),
              ToolTipWrap::Unchanged);
    QCOMPARE (nbm::toolTipWrapDecision (QStringLiteral ("<pre>") + longIt + QStringLiteral ("</pre>"), fm ()), ToolTipWrap::Unchanged);
  }

  void lineBreaksRespected ()
  {
    // righe gia' corte: nulla da fare anche se il testo intero e' lungo
    QString const lines = QStringLiteral ("Riga uno del fumetto\nRiga due del fumetto\nRiga tre del fumetto\nRiga quattro\nRiga cinque\nRiga sei");
    QCOMPARE (nbm::toolTipWrapDecision (lines, fm ()), ToolTipWrap::Unchanged);
    // una riga lunga in mezzo: si va a capo e gli a-capo che c'erano restano
    QString const mixed = QStringLiteral ("Titolo\n") + longIt + QStringLiteral ("\r\nUltima riga");
    QString out;
    QCOMPARE (nbm::toolTipWrapDecision (mixed, fm (), 480, &out), ToolTipWrap::WrapPlain);
    QTextDocument doc;
    doc.setHtml (out);
    QCOMPARE (doc.toPlainText (), QStringLiteral ("Titolo\n") + longIt + QStringLiteral ("\nUltima riga"));
  }

  void labelWidthCapped_data ()
  {
    longTextWrapped_data ();
  }

  void labelWidthCapped ()
  {
    QFETCH (QString, text);
    QLabel label {text};
    label.setFont (QToolTip::font ());
    label.setMargin (2);
    label.resize (label.sizeHint ());
    int const before = label.width ();
    QVERIFY (before > 480);
    QVERIFY (nbm::applyToolTipWrap (&label));
    QVERIFY2 (label.width () > 400 && label.width () <= 480 + 10, qPrintable (QStringLiteral ("larghezza %1").arg (label.width ())));
    QVERIFY (label.height () >= 2 * QFontMetrics {label.font ()}.lineSpacing ());   // almeno due righe
    QVERIFY (label.wordWrap ());
    // gia' fatto: non si ripete
    QVERIFY (!nbm::applyToolTipWrap (&label));
    // testo nuovo corto sulla stessa etichetta (Qt riusa il fumetto): non si tocca
    label.setText (QStringLiteral ("Corto"));
    QVERIFY (!nbm::applyToolTipWrap (&label));
  }
};

QTEST_MAIN (TestNbmToolTipWrap)
#include "test_nbm_tooltip_wrap.moc"

// IC8TEM-Claude (23/12, voce 751, IC8TEM: Annulla = «Prekliči»): pulsanti standard di Qt nelle lingue senza qtbase. I
// testi stanno nel contesto QPlatformTheme dei nostri wsjtx_*.ts; tabella Si' / No / Chiudi / Salva data da IC8TEM.
#include <QtTest>
#include <QAbstractButton>
#include <QDialogButtonBox>
#include <QPushButton>
#include <QSet>
#include <QTranslator>

class TestNbmQtButtons : public QObject
{
  Q_OBJECT

  static QString plain (QString text)
  {
    text.remove (QRegularExpression {QStringLiteral ("\\(&\\w\\)")});   // «हाँ(&Y)»
    return text.remove (QLatin1Char {'&'});
  }

private slots:
  void buttons_data ()
  {
    QTest::addColumn<QStringList> ("want");   // OK, Annulla, Si', No, Chiudi, Salva
    auto row = [] (char const * lang, char const * list) {
        QTest::newRow (lang) << QString::fromUtf8 (list).split (QLatin1Char {'|'});
      };
    row ("sl", "OK|Prekliči|Da|Ne|Zapri|Shrani");
    row ("sv", "OK|Avbryt|Ja|Nej|Stäng|Spara");
    row ("et", "OK|Loobu|Jah|Ei|Sule|Salvesta");
    row ("nb", "OK|Avbryt|Ja|Nei|Lukk|Lagre");
    row ("ro", "OK|Anulează|Da|Nu|Închide|Salvează");
    row ("el", "OK|Ακύρωση|Ναι|Όχι|Κλείσιμο|Αποθήκευση");
    row ("lt", "Gerai|Atšaukti|Taip|Ne|Uždaryti|Išsaugoti");
    row ("hi", "ठीक है|रद्द करें|हाँ|नहीं|बंद करें|सहेजें");
    row ("id", "OK|Batal|Ya|Tidak|Tutup|Simpan");
    row ("is", "Í lagi|Hætta við|Já|Nei|Loka|Vista");
    row ("th", "ตกลง|ยกเลิก|ใช่|ไม่|ปิด|บันทึก");
    row ("ur", "ٹھیک ہے|منسوخ کریں|ہاں|نہیں|بند کریں|محفوظ کریں");
  }

  void buttons ()
  {
    using B = QDialogButtonBox;
    QFETCH (QStringList, want);
    QTranslator t;
    QVERIFY (t.load (QStringLiteral ("wsjtx_") + QTest::currentDataTag (), QStringLiteral (NBM_QM_DIR)));
    QVERIFY (qApp->installTranslator (&t));
    B box {B::Ok | B::Cancel | B::Yes | B::No | B::Close | B::Save};
    QStringList got;
    for (auto b : {B::Ok, B::Cancel, B::Yes, B::No, B::Close, B::Save}) got << plain (box.button (b)->text ());
    QCOMPARE (got, want);

    // tutti i pulsanti hanno la loro traduzione, tutte diverse; scorciatoie diverse fra Si' e No
    B all {B::Ok | B::Save | B::SaveAll | B::Open | B::Yes | B::YesToAll | B::No | B::NoToAll | B::Abort | B::Retry | B::Ignore
           | B::Close | B::Cancel | B::Discard | B::Help | B::Apply | B::Reset | B::RestoreDefaults};
    QCOMPARE (all.buttons ().size (), 18);
    QStringList translated;
    for (auto * b : all.buttons ()) translated << b->text ();
    QSet<QString> keys;
    for (auto b : {B::Yes, B::YesToAll, B::No, B::NoToAll}) keys << QKeySequence::mnemonic (all.button (b)->text ()).toString ();
    keys.remove (QString {});
    QCOMPARE (keys.size (), 4);
    qApp->removeTranslator (&t);
    QCOMPARE (QSet<QString> (translated.begin (), translated.end ()).size (), 18);
    B english {all.standardButtons ()};
    for (auto * b : english.buttons ())
      {
        auto const text = b->text ();
        if (text != QLatin1String ("OK") && text != QLatin1String ("Reset")) QVERIFY2 (!translated.contains (text), qPrintable (text));
      }
  }
};

QTEST_MAIN (TestNbmQtButtons)
#include "test_nbm_qt_buttons.moc"

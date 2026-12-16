// SPDX-License-Identifier: GPL-3.0-or-later
// Voce 444: le caselle di testo dei filtri non tagliano a 32767 caratteri (IC8TEM: «avere lunghezza illimitata»).
#include <QLineEdit>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>
#include <QWidget>

#include "widgets/NbmUnlimitedBoxes.hpp"

class TestNbmUnlimitedBoxes : public QObject
{
  Q_OBJECT

  static QString longList (int n)
  {
    QStringList calls;
    for (int i = 0; i < n; ++i) calls << QStringLiteral ("IK%1ABC").arg (i);
    return calls.join (QLatin1Char {' '});
  }

private slots:
  void defaultLimitTruncates ()
  {
    // come era prima: Qt taglia senza dire nulla
    QLineEdit e;
    e.setText (longList (10000));
    QCOMPARE (e.text ().size (), 32767);
  }

  void filterBoxesUnlimited ()
  {
    QWidget root;
    QStringList names {"Blacklist1", "Blacklist12", "Whitelist3", "Pass7", "Territory1", "Territory4",
                       "highlight_orange_callsigns", "highlight_blue_callsigns"};
    QList<QLineEdit *> boxes;
    for (auto const& name : names)
      {
        auto * e = new QLineEdit {&root};
        e->setObjectName (name);
        boxes << e;
      }
    auto * other = new QLineEdit {&root};
    other->setObjectName ("callsign_line_edit");
    auto * nested = new QWidget {&root};
    auto * deep = new QLineEdit {nested};
    deep->setObjectName ("Pass12");

    QCOMPARE (nbm::unlimitFilterBoxes (&root), names.size () + 1);
    auto const text = longList (5000);
    QVERIFY (text.size () > 40000);   // oltre 32767; piu' lungo QLineEdit impiega secondi a disporlo
    for (auto * e : boxes)
      {
        e->setText (text);
        QCOMPARE (e->text (), text);
      }
    deep->setText (text);
    QCOMPARE (deep->text (), text);
    other->setText (text);
    QCOMPARE (other->text ().size (), 32767);    // le altre caselle restano come sono
  }

  void notAFilterName ()
  {
    QWidget root;
    for (auto const& name : {"Blacklist", "Blacklist1x", "xPass1", "highlight_red_callsigns", ""})
      {
        auto * e = new QLineEdit {&root};
        e->setObjectName (name);
      }
    QCOMPARE (nbm::unlimitFilterBoxes (&root), 0);
    QCOMPARE (nbm::unlimitFilterBoxes (nullptr), 0);
  }

  void savedAndReadBackWhole ()
  {
    // il giro completo: casella -> QSettings (file .ini) -> casella, senza perdere nulla
    QTemporaryDir dir;
    QVERIFY (dir.isValid ());
    auto const path = dir.filePath ("prova.ini");
    QWidget root;
    auto * e = new QLineEdit {&root};
    e->setObjectName ("Blacklist1");
    nbm::unlimitFilterBoxes (&root);
    auto const text = longList (5000);
    e->setText (text);
    {
      QSettings s {path, QSettings::IniFormat};
      s.setValue ("Blacklist1", e->text ());
    }
    QWidget root2;
    auto * e2 = new QLineEdit {&root2};
    e2->setObjectName ("Blacklist1");
    nbm::unlimitFilterBoxes (&root2);
    QSettings s {path, QSettings::IniFormat};
    e2->setText (s.value ("Blacklist1").toString ());
    QCOMPARE (e2->text (), text);
  }
};

QTEST_MAIN (TestNbmUnlimitedBoxes)
#include "test_nbm_unlimited_boxes.moc"

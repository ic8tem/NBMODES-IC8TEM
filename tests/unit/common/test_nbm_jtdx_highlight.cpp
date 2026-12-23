// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (16/12): righe nominativi / locatori / paesi della vista JTDX da evidenziare (widgets/NbmJtdxHighlight.hpp).
// Solo la regola di confronto, senza finestre: cosa si legge dalle caselle e quali decodifiche si evidenziano.
#include <QElapsedTimer>
#include <QTest>

#include <QSettings>
#include <QTemporaryDir>

#include "widgets/NbmHighlightDialog.hpp"
#include "widgets/NbmJtdxHighlight.hpp"

using nbm::JtdxHighlight;

class TestNbmJtdxHighlight final
  : public QObject
{
  Q_OBJECT

private:
  static JtdxHighlight make (QString const& calls, QString const& grids, QString const& countries,
                             QStringList const& names = {})
  {
    JtdxHighlight h;
    h.calls = JtdxHighlight::parseWords (calls);
    h.grids = JtdxHighlight::parseWords (grids);
    h.countries = JtdxHighlight::parseCountries (countries);
    h.countryNames = names;
    h.prepare ();
    return h;
  }

private slots:
  void parseWords ()
  {
    QCOMPARE (JtdxHighlight::parseWords (" ic8tem, K1ABC;3y*  jn70\n\tIC8TEM "),
              (QStringList {"IC8TEM", "K1ABC", "3Y*", "JN70"}));
    QVERIFY (JtdxHighlight::parseWords (" , ;\n").isEmpty ());
  }

  void parseCountries ()
  {
    // i nomi con spazi restano interi; un pezzo di soli prefissi separati da spazi vale piu' voci
    QCOMPARE (JtdxHighlight::parseCountries ("Italy, United States; I OH SP,hb9"),
              (QStringList {"ITALY", "UNITED STATES", "I", "OH", "SP", "HB9"}));
    QCOMPARE (JtdxHighlight::parseCountries ("Fed. Rep. of Germany"), (QStringList {"FED. REP. OF GERMANY"}));
  }

  void calls ()
  {
    auto const h = make ("IC8TEM, 3Y*, */QRP, K1*A", {}, {});
    QVERIFY (h.matchesCall ("IC8TEM"));
    QVERIFY (h.matchesCall ("ic8tem"));
    QVERIFY (h.matchesCall ("<IC8TEM>"));
    QVERIFY (h.matchesCall ("IC8TEM/P"));        // nominativo base
    QVERIFY (h.matchesCall ("EA8/IC8TEM"));
    QVERIFY (!h.matchesCall ("IC8TE"));
    QVERIFY (!h.matchesCall ("IC8TEMX"));
    QVERIFY (h.matchesCall ("3Y0J"));
    QVERIFY (!h.matchesCall ("K3Y0J"));          // * solo dove scritto
    QVERIFY (h.matchesCall ("DL1ABC/QRP"));
    QVERIFY (h.matchesCall ("K1ABA"));
    QVERIFY (!h.matchesCall ("K1ABC"));
    QVERIFY (!h.matchesCall (""));
    QVERIFY (!h.matchesCall ("CQ"));
    QVERIFY (h.matchesCall ("LA/3Y0J"));         // revisione: il jolly anche sul nominativo base
    auto const g = make ("G3AB, C*, *", {}, {});
    QVERIFY (g.matchesCall ("VP8A/G3AB"));       // a parita' vince la parte di destra, come Radio::base_callsign
    QVERIFY (!g.matchesCall ("CQ"));             // il destinatario puo' essere CQ, QRZ, DE: mai evidenziato
    QVERIFY (!g.matchesCall ("QRZ"));
    QVERIFY (!g.matchesCall ("DE"));
    QVERIFY (g.matchesCall ("CT1ABC"));
  }

  void callsWithDots ()
  {
    // un punto nella voce non e' un jolly
    auto const h = make ("K1.BC*", {}, {});
    QVERIFY (h.matchesCall ("K1.BCD"));
    QVERIFY (!h.matchesCall ("K1ABCD"));
  }

  void grids ()
  {
    auto const h = make ({}, "JN70, KN*, jo6*", {});
    QVERIFY (h.matchesGrid ("JN70"));
    QVERIFY (h.matchesGrid ("jn70ab"));          // un quadrato a 4 vale per i suoi sotto-quadrati
    QVERIFY (!h.matchesGrid ("JN71"));
    QVERIFY (h.matchesGrid ("KN05"));
    QVERIFY (h.matchesGrid ("JO62"));
    QVERIFY (!h.matchesGrid ("JO72"));
    QVERIFY (!h.matchesGrid (""));
    QVERIFY (!h.matchesGrid ("RR"));              // RR73 non e' un locatore: arriva vuoto o corto
    auto const six = make ({}, "KN05AB", {});
    QVERIFY (six.matchesGrid ("KN05"));          // revisione: il messaggio FT8 porta solo 4 caratteri
    QVERIFY (six.matchesGrid ("KN05AB"));
    QVERIFY (!six.matchesGrid ("KN05AC"));
    QVERIFY (!six.matchesGrid ("KN06"));
    auto const star = make ({}, "KN05A*, *05CD", {});    // voce 644, revisione: anche con l'asterisco, come nei Filtri
    QVERIFY (star.matchesGrid ("KN05"));
    QVERIFY (star.matchesGrid ("KN05AB"));
    QVERIFY (!star.matchesGrid ("KN05CX"));
    QVERIFY (star.matchesGrid ("JN05CD"));
    QVERIFY (!star.matchesGrid ("JN05"));                 // l'asterisco nel quadrato: non si sa quale sia
    auto const field = make ({}, "JN, KN0", {});        // voci corte: valgono come prefisso
    QVERIFY (field.matchesGrid ("JN70AB"));
    QVERIFY (field.matchesGrid ("KN05"));
    QVERIFY (!field.matchesGrid ("KN15"));
    QVERIFY (!field.matchesGrid ("JO70"));
  }

  // revisione: 11.000 locatori esatti non costano 11.000 espressioni per riga
  void longGridList ()
  {
    QStringList grids;
    for (char a = 'A'; a <= 'R'; ++a)
      for (char b = 'A'; b <= 'R'; ++b)
        for (int n = 0; n < 100; ++n)
          if (grids.size () < 20000 && n % 3 == 0)
            grids << QStringLiteral ("%1%2%3").arg (QChar {a}).arg (QChar {b}).arg (n, 2, 10, QChar {'0'});
    auto const h = make ({}, grids.join (' '), {});
    QVERIFY (h.gridPatterns.isEmpty ());
    QElapsedTimer t;
    t.start ();
    int hits = 0;
    for (int i = 0; i < 10000; ++i)
      hits += h.matchesGrid (QStringLiteral ("JN%1").arg (i % 100, 2, 10, QChar {'0'})) ? 1 : 0;
    QCOMPARE (hits, 3400);
    QVERIFY2 (t.elapsed () < 500, qPrintable (QStringLiteral ("%1 ms").arg (t.elapsed ())));
  }

  void countries ()
  {
    // OH e HB9 tradotti da chi carica (cty.dat): qui a mano
    auto const h = make ({}, {}, "Italy, OH, HB9", {"Finland", "Switzerland"});
    QVERIFY (h.matchesCountry ("Italy", "I"));
    QVERIFY (h.matchesCountry ("ITALY", ""));
    QVERIFY (h.matchesCountry ("Finland", "OH"));
    QVERIFY (h.matchesCountry ("Switzerland", "HB"));   // HB9 -> Svizzera, prefisso principale HB
    QVERIFY (h.matchesCountry ("", "OH"));
    QVERIFY (!h.matchesCountry ("Sweden", "SM"));
    QVERIFY (!h.matchesCountry ("", ""));
    // foto 16/12: «Germany» scritto nella lista, cty.dat dice «Fed. Rep. of Germany» e lo schermo «Germany»
    auto const de = make ({}, {}, "Germany");
    QVERIFY (de.matchesCountry ("Fed. Rep. of Germany", "DL", "Germany"));
    QVERIFY (!de.matchesCountry ("Fed. Rep. of Germany", "DL"));
  }

  void switchedOff ()
  {
    auto h = make ("IC8TEM", "JN70", "Italy");
    QVERIFY (h.any ());
    h.callsOn = false;
    h.gridsOn = false;
    h.countriesOn = false;
    QVERIFY (!h.any ());
    QVERIFY (!h.matchesCall ("IC8TEM"));
    QVERIFY (!h.matchesGrid ("JN70"));
    QVERIFY (!h.matchesCountry ("Italy", "I"));
    QVERIFY (!make ({}, {}, {}).any ());
  }

  // IC8TEM: «non deve essere limitata a 32000 caratteri (come jtdx), ma avere lunghezza illimitata»: una lista di
  // 20.000 nominativi (oltre 150.000 caratteri) si legge tutta, anche l'ultimo, e il confronto resta rapido
  void longList ()
  {
    QStringList many;
    for (int i = 0; i < 20000; ++i) many << QStringLiteral ("K%1ZZ").arg (i);
    auto const text = many.join (QStringLiteral (", "));
    QVERIFY (text.size () > 150000);
    auto const h = make (text, {}, {});
    QCOMPARE (h.calls.size (), 20000);
    QVERIFY (h.matchesCall ("K0ZZ"));
    QVERIFY (h.matchesCall ("K19999ZZ"));
    QVERIFY (!h.matchesCall ("K20000ZZ"));
    QElapsedTimer t;
    t.start ();
    int hits = 0;
    for (int i = 0; i < 10000; ++i) hits += h.matchesCall (QStringLiteral ("K%1ZZ").arg (i * 3)) ? 1 : 0;
    QCOMPARE (hits, 6667);
    QVERIFY2 (t.elapsed () < 2000, qPrintable (QStringLiteral ("%1 ms").arg (t.elapsed ())));
  }

  // voce 441, «In tutte le viste»: la finestra Evidenzia legge e scrive le stesse chiavi della vista JTDX
  void dialogSameSettings ()
  {
    QTemporaryDir dir;
    QVERIFY (dir.isValid ());
    QSettings s {dir.filePath ("prova.ini"), QSettings::IniFormat};
    s.setValue (nbm::HighlightKeys::calls (), "3Y0J, IC8TEM");
    s.setValue (nbm::HighlightKeys::countries (), "Germany");
    s.setValue (nbm::HighlightKeys::gridsOn (), false);
    s.setValue (nbm::HighlightKeys::color (), "#123456");
    int reloads = 0;
    {
      nbm::HighlightDialog d {&s, [&reloads] {++reloads;}};
      QCOMPARE (d.callsEdit ()->toPlainText (), QStringLiteral ("3Y0J, IC8TEM"));
      QCOMPARE (d.countriesEdit ()->toPlainText (), QStringLiteral ("Germany"));
      QVERIFY (d.callsSwitch ()->isChecked ());
      d.reject ();                                   // Annulla: nulla cambia, nessun ricaricamento
    }
    QCOMPARE (reloads, 0);
    QString many;
    for (int i = 0; i < 6000; ++i) many += QStringLiteral ("IK%1ABC\n").arg (i);
    QVERIFY (many.size () > 40000);                  // oltre i 32767 di QLineEdit (voce 444)
    {
      nbm::HighlightDialog d {&s, [&reloads] {++reloads;}};
      d.callsEdit ()->setPlainText (many);
      d.gridsEdit ()->setPlainText ("JN70\nKN*");
      d.callsSwitch ()->setChecked (false);
      d.setColour (QColor {"#ff8800"});
      d.accept ();
    }
    QCOMPARE (reloads, 1);
    QCOMPARE (s.value (nbm::HighlightKeys::calls ()).toString (), many);
    QCOMPARE (s.value (nbm::HighlightKeys::callsOn ()).toBool (), false);
    QCOMPARE (s.value (nbm::HighlightKeys::gridsOn ()).toBool (), false);   // non toccata: resta com'era
    QCOMPARE (s.value (nbm::HighlightKeys::color ()).toString (), QStringLiteral ("#ff8800"));
    // le righe a capo valgono come separatori
    auto h = nbm::JtdxHighlight {};
    h.calls = nbm::JtdxHighlight::parseWords (many);
    h.grids = nbm::JtdxHighlight::parseWords (s.value (nbm::HighlightKeys::grids ()).toString ());
    h.prepare ();
    QCOMPARE (h.calls.size (), 6000);
    QVERIFY (h.matchesCall ("IK5999ABC"));
    QVERIFY (h.matchesGrid ("KN05"));
  }
};

QTEST_MAIN (TestNbmJtdxHighlight)

#include "test_nbm_jtdx_highlight.moc"

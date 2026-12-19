#include <QtTest>
#include <QRegularExpression>
#include <random>

#include "HighlightingRules.hpp"

// IC8TEM-Claude (16/12, voce 447 A7): le due funzioni com'erano prima (una regex nuova a ogni controllo), per il
// confronto riga per riga con quelle nuove (liste spezzate una volta sola)
namespace old447
{
  bool containsDelimitedToken (QString const& entries, QString const& token, QChar delimiter)
  {
    QRegularExpression const re (QStringLiteral ("(?:^|[,;])")
      + QRegularExpression::escape (token) + QRegularExpression::escape (delimiter));
    return re.match (entries).hasMatch ();
  }
  bool matchesDirectionalCall (QString const& configured_entries, QString const& directional_call)
  {
    auto const wanted = directional_call.trimmed ();
    if (wanted.isEmpty ()) return false;
    for (auto const& entry : configured_entries.split (','))
      if (entry.trimmed ().compare (wanted, Qt::CaseInsensitive) == 0) return true;
    return false;
  }
  bool matchesCallsignPrefix (QString const& configured_entries, QString const& call)
  {
    if (call.size () < 3) return false;
    bool const matched =
      containsDelimitedToken (configured_entries, call, ',')
      || containsDelimitedToken (configured_entries, call.left (3), ';')
      || containsDelimitedToken (configured_entries, call.left (2), ';')
      || (containsDelimitedToken (configured_entries, call.left (1), ';') && call.at (1).isDigit ())
      || containsDelimitedToken (configured_entries, call.left (1) + "*", ';');
    if (!matched) return false;
    return !configured_entries.contains ("!" + call.left (2) + "!")
        && !configured_entries.contains ("!" + call.left (3) + "!");
  }
}

class TestHighlightingRules
  : public QObject
{
  Q_OBJECT

private:
  Q_SLOT void directional_call_matching_data ()
  {
    QTest::addColumn<QString> ("configured_entries");
    QTest::addColumn<QString> ("directional_call");
    QTest::addColumn<bool> ("matches");

    QTest::newRow ("first entry") << "DX,POTA,SOTA," << "DX" << true;
    QTest::newRow ("middle entry") << "DX,POTA,SOTA," << "POTA" << true;
    QTest::newRow ("last entry") << "DX,POTA,SOTA," << "SOTA" << true;
    QTest::newRow ("last without trailing comma") << "DX,POTA,SOTA" << "SOTA" << true;
    QTest::newRow ("documented spaces") << "DX, POTA, SOTA," << "POTA" << true;
    QTest::newRow ("single entry") << "POTA" << "POTA" << true;
    QTest::newRow ("single trailing comma") << "POTA," << "POTA" << true;
    QTest::newRow ("legacy leading comma") << ",POTA," << "POTA" << true;
    QTest::newRow ("empty fields") << ",, POTA ,," << "POTA" << true;
    QTest::newRow ("lowercase entry") << "dx,pota," << "POTA" << true;
    QTest::newRow ("callsign suffix") << "K1DX," << "DX" << false;
    QTest::newRow ("longer token") << "NOTPOTA," << "POTA" << false;
    QTest::newRow ("prefix syntax") << "VK;ZL;T88;" << "VK" << false;
    QTest::newRow ("missing entry") << "DX,POTA," << "SOTA" << false;
    QTest::newRow ("empty configuration") << "" << "DX" << false;
    QTest::newRow ("empty directional call") << "DX," << "" << false;
  }

  Q_SLOT void directional_call_matching ()
  {
    QFETCH (QString, configured_entries);
    QFETCH (QString, directional_call);
    QFETCH (bool, matches);

    QCOMPARE (HighlightingRules::matchesDirectionalCall (configured_entries, directional_call), matches);
  }

  Q_SLOT void callsign_prefix_matching_data ()
  {
    QTest::addColumn<QString> ("configured_entries");
    QTest::addColumn<QString> ("call");
    QTest::addColumn<bool> ("matches");

    QTest::newRow ("exact callsign") << "W1AW," << "W1AW" << true;
    QTest::newRow ("exact callsign, no match") << "W1AW," << "K1ABC" << false;
    QTest::newRow ("3-char prefix") << ";OK9;" << "OK9ABC" << true;
    QTest::newRow ("3-char prefix, unanchored substring is not a match") << ";HOK9;" << "OK9ABC" << false;
    QTest::newRow ("2-char prefix") << ";VK;" << "VK2ABC" << true;
    QTest::newRow ("bare 1-char prefix matches digit-second call") << ";K;" << "K1ABC" << true;
    QTest::newRow ("bare 1-char prefix does not match compound entity") << ";K;" << "KH6ABC" << false;
    QTest::newRow ("wildcard 1-char prefix matches digit-second call") << ";K*;" << "K1ABC" << true;
    QTest::newRow ("wildcard 1-char prefix matches compound entity") << ";K*;" << "KH6ABC" << true;
    QTest::newRow ("exclusion overrides wildcard for 3-char prefix") << ";K*;!KH6!" << "KH6ABC" << false;
    QTest::newRow ("exclusion overrides wildcard for 2-char prefix") << ";K*;!KL!" << "KL7ABC" << false;
    QTest::newRow ("all three named exclusions apply") << ";K*;!KH6!KL!KP!" << "KP4ABC" << false;
    QTest::newRow ("exclusion does not affect plain matches") << ";K*;!KH6!" << "K1ABC" << true;
    QTest::newRow ("exclusion does not affect an unrelated 2-char prefix") << ";K*;VK;!KH6!" << "VK2ABC" << true;
    QTest::newRow ("no configured entries") << "" << "K1ABC" << false;
    QTest::newRow ("call too short") << ";K*;" << "K1" << false;
    QTest::newRow ("documented format's first prefix has no leading semicolon")
        << "VK;ZL;T88;" << "VK2ABC" << true;
    QTest::newRow ("exact callsign does not match as a substring tail of a longer entry")
        << "AK1ABC," << "K1ABC" << false;
    QTest::newRow ("exact callsign still matches when properly delimited alongside a longer entry")
        << "AK1ABC,K1ABC," << "K1ABC" << true;
  }

  Q_SLOT void callsign_prefix_matching ()
  {
    QFETCH (QString, configured_entries);
    QFETCH (QString, call);
    QFETCH (bool, matches);

    QCOMPARE (HighlightingRules::matchesCallsignPrefix (configured_entries, call), matches);
  }

  // voce 447 A7: liste e nominativi a caso (pochi caratteri, cosi' i casi limite escono spesso: separatori doppi,
  // spazi, '*', '!', minuscole, lista vuota), due liste alternate come arancio e blu, e la lista che cambia
  Q_SLOT void same_result_as_before_on_random_lists ()
  {
    std::mt19937 rng {447u};
    // revisione: anche lettere non ASCII (sharp s, I con punto, Deseret fuori dal BMP), a capo e caratteri speciali
    // delle regex; le coppie di surrogati restano intere
    QStringList const alphabet {"K", "K", "1", "A", "B", "2", "*", "!", ",", ",", ";", ";", " ", "k", "v",
                                QString::fromUtf8 ("\xC3\x9F"), QString::fromUtf8 ("\xC4\xB0"), "\n", ".", "(", "\\",
                                QString::fromUtf8 ("\xF0\x90\x90\x80"), QString::fromUtf8 ("\xF0\x90\x90\xA8")};
    QStringList const callChars {"K", "K", "A", "B", "1", "2", "k", "v", "/", QString::fromUtf8 ("\xC3\x9F"),
                                 QString::fromUtf8 ("\xF0\x90\x90\x80"), QString::fromUtf8 ("\xF0\x90\x90\xA8")};
    auto randomText = [&] (QStringList const& units, int maxLen) {
        QString t;
        int const n = int (rng () % unsigned (maxLen + 1));
        for (int i = 0; i < n; ++i) t += units.at (int (rng () % unsigned (units.size ())));
        return t;
      };
    int compared = 0, hits = 0, dirHits = 0;
    for (int round = 0; round < 3000; ++round)
      {
        QString const orange = randomText (alphabet, 40), blue = randomText (alphabet, 40);
        for (int k = 0; k < 20; ++k)
          {
            QString const call = randomText (callChars, 7);
            for (auto const& list : {orange, blue})
              {
                bool const a = HighlightingRules::matchesCallsignPrefix (list, call);
                QCOMPARE (a, old447::matchesCallsignPrefix (list, call));
                bool const dir = HighlightingRules::matchesDirectionalCall (list, call);
                QCOMPARE (dir, old447::matchesDirectionalCall (list, call));
                dirHits += dir;
                hits += a;
                ++compared;
              }
          }
      }
    // CQ direzionali: liste a parole intere (virgole), cosi' anche l'uguaglianza senza maiuscole scatta spesso
    for (int round = 0; round < 3000; ++round)
      {
        QStringList words;
        for (int w = 0; w < 4; ++w) words << randomText (callChars, 3);
        QString const list = words.join (QStringLiteral (" , "));
        QString const call = (rng () % 2 ? words.at (int (rng () % 4u)).toLower () : randomText (callChars, 3));
        bool const dir = HighlightingRules::matchesDirectionalCall (list, call);
        QCOMPARE (dir, old447::matchesDirectionalCall (list, call));
        dirHits += dir;
      }
    QVERIFY (hits > 100);   // la prova vede anche i casi in cui l'evidenziazione scatta
    QVERIFY (dirHits > 100);
    qInfo ("voce 447: %d confronti uguali, %d evidenziati, %d CQ direzionali", compared, hits, dirHits);
  }

  // voce 447 A7: misura, solo con NBM_MISURE=1: una riga con arancio e blu accesi, liste corte e da 32.000 caratteri
  Q_SLOT void misura447 ()
  {
    if (!qEnvironmentVariableIsSet ("NBM_MISURE")) QSKIP ("solo con NBM_MISURE");
    for (int words : {12, 3000})
      {
        QString orange, blue;
        for (int i = 0; i < words; ++i)
          {
            orange += QStringLiteral ("K%1AB%2,").arg (i % 10).arg (i);
            blue += QStringLiteral ("J%1;").arg (i);
          }
        char const * calls[] {"IC8TEM", "DL5EAG", "K1ABC", "JA1XYZ", "VK2AB", "PY2XX", "OH8ZZ", "EA7AAA"};
        int const n = words > 100 ? 2000 : 20000;
        QElapsedTimer t;
        t.start ();
        int tot = 0;
        for (int i = 0; i < n; ++i)
          {
            QString const c = calls[i % 8];
            tot += HighlightingRules::matchesCallsignPrefix (orange, c) + HighlightingRules::matchesCallsignPrefix (blue, c);
          }
        double const now = t.nsecsElapsed () / 1e3 / n;
        t.restart ();
        for (int i = 0; i < n / 10; ++i)
          {
            QString const c = calls[i % 8];
            tot += old447::matchesCallsignPrefix (orange, c) + old447::matchesCallsignPrefix (blue, c);
          }
        double const before = t.nsecsElapsed () / 1e3 / (n / 10);
        qInfo ("misura447 evidenziazione: %d parole (%d caratteri), arancio+blu a riga: prima %.1f us, dopo %.2f us (%d)",
               words, int (orange.size ()), before, now, tot);
      }
  }
};

QTEST_MAIN (TestHighlightingRules);

#include "test_highlighting_rules.moc"

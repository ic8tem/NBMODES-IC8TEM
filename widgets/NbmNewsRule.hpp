#ifndef NBM_NEWS_RULE_HPP___
#define NBM_NEWS_RULE_HPP___

// IC8TEM-Claude (18/12, voce 491 punto 6, IC8TEM: «Sì, una volta»): al primo avvio di una versione nuova una
// finestrella leggera con le novità della versione e il pulsante per il manuale; poi non ricompare. La versione per
// cui e' gia' stata vista si salva in [MultiSettings] (NbmNewsSeenForVersion, senza «/», come NbmSplashOffForVersion
// della voce 489). Mai in --test-mode senza NBM_TEST_GUI, mai con --force-setup e mai nello stesso avvio della
// finestra del primo avvio: in quel caso resta per l'avvio dopo.
// A OGNI VERSIONE NUOVA: aggiornare newsVersion () e items () (testi da .github/note-release/vX.Y.Z.md, «Le 10
// novità»), con le traduzioni. Finche' newsVersion () resta vecchia la finestrella non compare (niente novita' vecchie
// spacciate per nuove). Prova in tests/unit/common/test_nbm_splash_checkbox.cpp (newsShownOncePerVersion).

#include <QCoreApplication>
#include <QRegularExpression>
#include <QString>
#include <QStringList>

namespace nbm
{
  namespace news
  {
    inline QString seenForVersionKey () {return QStringLiteral ("NbmNewsSeenForVersion");}

    // versione di cui parlano i testi qui sotto
    inline QString newsVersion () {return QStringLiteral ("1.19.0");}

    // «1.11.0-v491» -> «1.11»; vuoto se non comincia con due numeri
    inline QString majorMinor (QString const& version)
    {
      static QRegularExpression const re {QStringLiteral ("^\\s*(\\d+)\\.(\\d+)")};
      auto const m = re.match (version);
      return m.hasMatch () ? m.captured (1) + QLatin1Char {'.'} + m.captured (2) : QString {};
    }

    struct Start
    {
      bool testModeWithoutGui;   // --test-mode delle prove automatiche (senza NBM_TEST_GUI)
      bool forceSetup;           // --force-setup
      bool firstRunNow;          // in questo avvio si apre la finestra del primo avvio
    };

    // Si mostra se i testi sono di questa versione (stessi X.Y) e non sono ancora stati visti con questa versione.
    inline bool shouldShow (QString const& seenFor, QString const& currentVersion, Start const& start)
    {
      if (start.testModeWithoutGui || start.forceSetup || start.firstRunNow) return false;
      auto const current = currentVersion.trimmed ();
      if (current.isEmpty () || majorMinor (current) != majorMinor (newsVersion ())) return false;
      return seenFor.trimmed () != current;
    }

    // le novita', in inglese (traduzioni nel contesto «NbmNews»)
    inline QStringList items ()
    {
      static char const * const texts[] = {
        QT_TRANSLATE_NOOP ("NbmNews", "MSK144: the WSJT-X and MSHV decoders now work together on every ping, with help from the two known callsigns."),
        QT_TRANSLATE_NOOP ("NbmNews", "FT8 and FT4: more weak signals. Borderline lines are grey with «?» and start no automatic reply. FT8 reports in dB are now like those of WSJT-X."),
        QT_TRANSLATE_NOOP ("NbmNews", "PTT guard on Windows: if NBMODES crashes while transmitting, a small separate program puts the radio back to receive."),
        QT_TRANSLATE_NOOP ("NbmNews", "Transmission can stop by itself when nobody has touched the PC for the minutes you choose (off by default). Multi Answer is always off at start."),
        QT_TRANSLATE_NOOP ("NbmNews", "If the decoder does not restart, NBMODES stays open, stops transmitting and tries again. In MSK144 you can go on transmitting."),
        QT_TRANSLATE_NOOP ("NbmNews", "The menu is always in sight (IK0NHT). Stations already in the log are struck through in every message (IZ8EDJ)."),
        QT_TRANSLATE_NOOP ("NbmNews", "The «is calling you» warning stays on screen while somebody is calling you (IZ0BTV). Two new high contrast themes. Ctrl and the mouse wheel change the size of the decodes."),
        QT_TRANSLATE_NOOP ("NbmNews", "eQSL, QRZ and Club Log: without a network the QSOs wait and go out by themselves. «Not sent», in the Log window, says which ones are missing and why."),
        QT_TRANSLATE_NOOP ("NbmNews", "Saved WAV files: 5 GB at most, or the size you choose. The first time you are warned three days before anything is deleted."),
        QT_TRANSLATE_NOOP ("NbmNews", "Closing NBMODES during a QSO: you can choose «Close at end of QSO»."),
      };
      QStringList out;
      for (auto const * t : texts) out << QCoreApplication::translate ("NbmNews", t);
      return out;
    }

    // testo semplice della finestrella (niente HTML): titolo a parte, righe numerate
    inline QString text ()
    {
      QString t;
      auto const list = items ();
      for (int i = 0; i < list.size (); ++i) t += QStringLiteral ("%1. %2\n").arg (i + 1).arg (list.at (i));
      return t.trimmed ();
    }
  }
}

#endif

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
    inline QString newsVersion () {return QStringLiteral ("1.13.0");}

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
        QT_TRANSLATE_NOOP ("NbmNews", "Satellites: QO-100 is now a band like the others, in full duplex if the radio can do it. New RS-44 band in FT4 with automatic Doppler (CE3SX)."),
        QT_TRANSLATE_NOOP ("NbmNews", "Two kinds of profile: the light ones, as before, and the full ones, which also change radio, audio and all the settings (IZ5MMT, IU1MJS, IT9RWB)."),
        QT_TRANSLATE_NOOP ("NbmNews", "Change station on the fly in FT8: your click goes on the air at once, without the 4.5-second limit. With Multi Answer on, the station you click comes first (IU1DOF)."),
        QT_TRANSLATE_NOOP ("NbmNews", "Log: Multi Answer QSOs can be saved without the Log QSO window, also in a separate ADIF file (DK5EW). NBMODES can read the log of another program to know who you have already worked (IW1DQS)."),
        QT_TRANSLATE_NOOP ("NbmNews", "Radio or audio not answering: Monitor turns on anyway, the sound card restarts by itself and the notices are seen in every view (IK0NHT)."),
        QT_TRANSLATE_NOOP ("NbmNews", "In every view: Clear DX button, skipped Tx1 stays skipped, RX and TX lines of the waterfall as you like them (CE3SX). F1 opens the NBMODES manual, with text search."),
        QT_TRANSLATE_NOOP ("NbmNews", "SDRplay, ExtIO and IC-7610 also for MAP65 and QMAP. Q65: signal reports corrected, and listening in several narrow windows together (DK5EW)."),
        QT_TRANSLATE_NOOP ("NbmNews", "Mac: corrected the causes we found of NBMODES closing by itself (DV6YDG, IK0LYL). If it still happens, send us the macOS report."),
        QT_TRANSLATE_NOOP ("NbmNews", "Lighter: the MSHV decoders use about 30% less CPU with the same decodes, and Decodium starts only when it is needed."),
        QT_TRANSLATE_NOOP ("NbmNews", "Saved WAV files are now really deleted after 7 days. To keep them: ☰ › File › Save › Keep saved WAV files › Forever."),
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

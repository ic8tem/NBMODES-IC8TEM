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
    inline QString newsVersion () {return QStringLiteral ("1.11.0");}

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
        QT_TRANSLATE_NOOP ("NbmNews", "Simpler window: a single ☰ menu, profile and Mode/Band drop-downs in the blue bar, JTDX view in columns."),
        QT_TRANSLATE_NOOP ("NbmNews", "0-3000 Hz spectrum by default on new installations, but decoding always reaches at least 4000 Hz, also with the MSHV decoders."),
        QT_TRANSLATE_NOOP ("NbmNews", "TX on the same frequency as the DX: now allowed (box on for everybody, can be turned off in Settings). With W&P+ Hunt and Multi Answer the stop stays."),
        QT_TRANSLATE_NOOP ("NbmNews", "No more freezes with the radio: stuck CAT detected with a warning after 45 s, TCI (ExpertSDR, SunSDR) reconnecting by itself, program closing without waits."),
        QT_TRANSLATE_NOOP ("NbmNews", "If NBMODES does not respond for 60 s a warning appears with the support zip ready. The program never closes by itself."),
        QT_TRANSLATE_NOOP ("NbmNews", "A second NBMODES on the same radio starts in listen-only mode: no conflicts and no transmission."),
        QT_TRANSLATE_NOOP ("NbmNews", "Less RAM: about 80 MB less, panel history at 2000 lines on 4 GB PCs and in the 32-bit version, GPU waterfall moved to the CPU if the driver leaks memory."),
        QT_TRANSLATE_NOOP ("NbmNews", "Fast CALL3: the callsign list loads in under half a second instead of 7 and is saved every hour. Late \"(L)\" decodes from two open NBMODES no longer mix."),
        QT_TRANSLATE_NOOP ("NbmNews", "Better JTDX import: light and dark colours, Wanted lists, sound alerts and filters."),
        QT_TRANSLATE_NOOP ("NbmNews", "Updated manual in Italian, English and 19 more languages."),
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

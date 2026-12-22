// NBMODES-IC8TEM - Guasti di file che si ripetono, senza finestre (GPLv3)
// IC8TEM-Claude (23/12, voce 698, seguito della 651): ALL.TXT, WAV, c2, WSPR_history.txt, FoxQSO.txt e il file di stato si
// scrivono da soli, anche a ogni riga decodificata. Se il disco e' pieno o un programma li tiene aperti, prima si apriva una
// finestra che copriva Halt TX a radio in aria, e a stazione incustodita se ne impilavano altre. Ora un riquadro rosso, uno
// per file: non si riscrive lo stesso avviso a ogni riga, e appena il file si scrive di nuovo sparisce da solo.
// Pura (test_nbm_file_alert); la usa mainwindow_v496.cpp
#ifndef NBM_FILE_ALERT_HPP
#define NBM_FILE_ALERT_HPP

#include <QHash>
#include <QString>

namespace nbm
{
  class FileAlerts
  {
  public:
    static constexpr qint64 kAgainMs = 60000;

    // vero = da mostrare (e scrivere nel registro): il primo, un errore diverso, o dopo un minuto
    bool failed (QString const& file, QString const& text, qint64 now)
    {
      auto const at = files_.constFind (file);
      if (at != files_.constEnd () && at->text == text && now - at->ms < kAgainMs) return false;
      files_.insert (file, {text, now});
      return true;
    }

    // vero = era in errore: l'avviso si toglie. Si chiama a ogni scrittura riuscita
    bool ok (QString const& file) {return !files_.isEmpty () && files_.remove (file) > 0;}

  private:
    struct Last {QString text; qint64 ms;};
    QHash<QString, Last> files_;
  };
}

#endif

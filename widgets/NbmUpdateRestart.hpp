// NBMODES-IC8TEM - riavvio dopo l'aggiornamento e impostazioni di prima (GPLv3)
// IC8TEM-Claude (20/12, voce 546, tester IU1DOF, IC8TEM: «inserisci commit che appena si aggiorna lui si riavvia e
// recupera le impostazioni»). Registro verboso di IU1DOF del 20/12 (UTC):
//   09:26:20 «AGGIORNAMENTO: riavvio per passare dalla 1.10.0 alla 1.11.0»; la chiusura finisce in un crash
//            (crash-20261220-092626.txt, «QProcess: Destroyed while process nbmodes-decoder.exe is still running»);
//   09:26-09:30 nessuna riga: la copia vecchia resta viva col blocco dell'istanza. Lo script della 1.10.0 dopo 120 giri
//            copia lo stesso e l'operatore riapre NBMODES: «NBMODES e' gia' aperto... give this instance a name» e la
//            seconda istanza della 1.10.0 parte con un .ini nuovo e vuoto (foto delle 10:29 locali: finestra vuota,
//            144,174 MHz; «ha perso tutte impostazioni»). Il .ini vero era intatto (09:30:14, nominativo IU1DOF);
//   09:30:15 «AGGIORNAMENTO non riuscito verso la 1.11.0 (tentativo 1): ... ERRORE 32 ... libhamlib-4.dll»: file in uso,
//            copia a meta'. Ogni nuovo tentativo dello script riavvia nbmodes.exe con una copia gia' aperta e ripropone
//            la finestra della seconda copia («esce questa finestra ogni 15min»).
// La 1.11.0 ha gia' tolto la copia forzata (voce 454 seguito) e la seconda istanza vuota (voce 479). Qui il resto:
//  - il NBMODES avviato dallo script di aggiornamento lo sa (variabile NBM_UPD_RESTART): non propone mai la seconda
//    istanza; se trova NBMODES gia' aperto esce zitto (riga in apply.log); se trova una copia bloccata propone solo
//    «Chiudi la copia bloccata e riparti normalmente»;
//  - se dopo 4 minuti la versione vecchia non si e' chiusa lo script non copia (come prima) ma riavvia lo stesso
//    NBMODES, che guarda la copia bloccata come sopra: l'operatore non resta senza programma;
//  - prima dell'aggiornamento si salva il .ini (<nome>.ini.nbm-update); al primo avvio dopo, se il .ini manca, e'
//    rovinato o non ha piu' il nominativo mentre la copia ce l'ha, si rimette la copia da solo e lo si scrive nel
//    registro. La copia si cancella quando il programma e' partito con le sue impostazioni.
// Funzioni pure o quasi (file, nessuna finestra): le prova test_nbm_update_restart.
#ifndef NBM_UPDATE_RESTART_HPP
#define NBM_UPDATE_RESTART_HPP

#include <QByteArray>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcessEnvironment>
#include <QSaveFile>
#include <QSettings>
#include <QString>
#include <QStringList>
#include <QVector>

#include "NbmIniBackup.hpp"

namespace nbm
{
  namespace updrestart
  {
    // IC8TEM-Claude (22/12, voce 631): MAP65 e QMAP si aprono dalla finestra di NBMODES (voce 565) e restano aperti quando
    // NBMODES si chiude: tengono occupate una trentina di DLL della stessa cartella e l'aggiornamento non poteva riuscire
    // (8-9 minuti di tentativi, poi la versione di prima; alla seconda volta quella nuova non si proponeva piu').
    // Quelli di un'altra cartella (WSJT-X) non contano; percorso non leggibile = si aspetta, che non rovina niente
    struct RunningProgram {QString name; QString path;};
    inline QStringList programsHoldingFolder (QVector<RunningProgram> const& running, QString const& folder)
    {
      auto const real = [] (QString const& p) {
        auto const c = QFileInfo {p}.canonicalFilePath ();
        return QDir::cleanPath (QDir::fromNativeSeparators (c.isEmpty () ? p : c));
      };
      QStringList out;
      for (auto const& p : running)
        {
          QString shown;
          if (!p.name.compare (QLatin1String ("map65.exe"), Qt::CaseInsensitive)) shown = QStringLiteral ("MAP65");
          else if (!p.name.compare (QLatin1String ("qmap.exe"), Qt::CaseInsensitive)) shown = QStringLiteral ("QMAP");
          else continue;
          if (!p.path.isEmpty ()
              && real (QFileInfo {QDir::fromNativeSeparators (p.path)}.path ()).compare (real (folder), Qt::CaseInsensitive)) continue;
          if (!out.contains (shown)) out << shown;
        }
      out.sort ();
      return out;
    }

    // variabili che applyAndRestart passa allo script (e che lo script passa al NBMODES che riavvia)
    inline QStringList envNames ()
    {
      return {QStringLiteral ("NBM_UPD_RESTART"), QStringLiteral ("NBM_UPD_FROM"), QStringLiteral ("NBM_UPD_TO"),
              QStringLiteral ("NBM_UPD_LOG"), QStringLiteral ("NBM_UPD_SRC"), QStringLiteral ("NBM_UPD_DST"),
              QStringLiteral ("NBM_UPD_EXE"), QStringLiteral ("NBM_UPD_ARGS"), QStringLiteral ("NBM_UPD_BAK")};
    }

    struct Restart
    {
      bool active {false};   // questo NBMODES l'ha avviato lo script di aggiornamento
      QString from, to;      // versioni (dalla, alla)
      QString log;           // apply.log dello script: ci si scrive se si esce senza finestre
    };

    inline Restart fromEnvironment (QProcessEnvironment const& env)
    {
      Restart r;
      r.active = env.value (QStringLiteral ("NBM_UPD_RESTART")) == QStringLiteral ("1");
      if (!r.active) return r;
      r.from = env.value (QStringLiteral ("NBM_UPD_FROM"));
      r.to = env.value (QStringLiteral ("NBM_UPD_TO"));
      r.log = env.value (QStringLiteral ("NBM_UPD_LOG"));
      return r;
    }

    // le variabili non passano ai processi figli (decoder, un NBMODES riavviato a mano dal programma): solo il primo
    // avvio dopo l'aggiornamento e' «avviato dallo script»
    inline void clearEnvironment ()
    {
      for (auto const& n : envNames ()) qunsetenv (n.toLatin1 ().constData ());
    }

    // il NBMODES riavviato dallo script non propone mai la seconda istanza (IU1DOF: la finestra tornava a ogni tentativo)
    inline bool offerSecondInstance (Restart const& r) {return !r.active;}

    // riga in fondo ad apply.log (la legge reportPreviousUpdate al prossimo avvio); solo ASCII, cmd la scrive in OEM
    inline bool noteInApplyLog (Restart const& r, QString const& what, QDateTime const& now = QDateTime::currentDateTime ())
    {
      if (r.log.isEmpty ()) return false;
      QFile f {r.log};
      if (!f.open (QIODevice::Append | QIODevice::Text)) return false;
      QByteArray const line = (now.toString (QStringLiteral ("dd/MM/yyyy HH:mm:ss")) + ' ' + what + '\n').toLatin1 ();
      return f.write (line) == line.size ();
    }

    // ------------------------------------------------------------------ impostazioni di prima

    inline QString settingsBackupPath (QString const& ini) {return ini + QStringLiteral (".nbm-update");}

    inline QString callsignIn (QString const& ini)
    {
      if (!QFileInfo::exists (ini)) return {};
      QSettings const s {ini, QSettings::IniFormat};
      auto const mine = s.value (QStringLiteral ("Configuration/MyCall")).toString ().trimmed ();
      if (!mine.isEmpty ()) return mine;
      // voce 650: il profilo in uso puo' non averlo: impostazioni di serie sono quelle dove non ce l'ha nessun profilo
      for (auto const& k : s.allKeys ())
        if (k.startsWith (QLatin1String ("MultiSettings/")) && k.endsWith (QLatin1String ("/Configuration/MyCall")))
          {
            auto const other = s.value (k).toString ().trimmed ();
            if (!other.isEmpty ()) return other;
          }
      return {};
    }

    // prima di lanciare lo script: copia del .ini com'e' ora (sano). Vero se l'ha scritta
    inline bool saveBeforeUpdate (QString const& ini)
    {
      QByteArray data;
      if (inibackup::checkFile (ini, &data) != inibackup::Health::Good) return false;
      QSaveFile out {settingsBackupPath (ini)};
      if (!out.open (QIODevice::WriteOnly)) return false;
      if (out.write (data) != data.size ()) {out.cancelWriting (); return false;}
      return out.commit ();
    }

    enum class Recover
    {
      NoBackup,     // nessun aggiornamento in sospeso: niente da fare (il caso di ogni giorno)
      IniGood,      // il .ini c'e', e' sano e ha il nominativo (o la copia non ne ha uno migliore)
      Locked,       // il .ini non si apre (antivirus, OneDrive): non si tocca, come la voce 499
      BackupBad,    // il .ini e' da rimettere ma la copia non e' buona
      Restored,     // rimessa la copia di prima dell'aggiornamento
      Failed        // la copia andava rimessa ma la scrittura non e' riuscita
    };

    struct RecoverResult
    {
      Recover what {Recover::NoBackup};
      inibackup::Health found {inibackup::Health::Good};
      bool noCall {false};      // .ini sano ma senza nominativo (di serie, come un primo avvio)
      QString keptAs;           // dove e' rimasto il .ini trovato (se c'era)
    };

    inline char const * recoverText (Recover r)
    {
      switch (r)
        {
        case Recover::NoBackup: return "nessuna copia di prima dell'aggiornamento";
        case Recover::IniGood: return "impostazioni a posto";
        case Recover::Locked: return "impostazioni non leggibili ora (bloccate da un altro programma): non toccate";
        case Recover::BackupBad: return "copia di prima dell'aggiornamento non buona";
        case Recover::Restored: return "rimesse le impostazioni di prima dell'aggiornamento";
        case Recover::Failed: return "impostazioni di prima dell'aggiornamento NON rimesse (scrittura non riuscita)";
        }
      return "?";
    }

    // al primo avvio dopo l'aggiornamento, prima di aprire il .ini (dopo la voce 499, che rimette .lastgood a un .ini
    // rovinato). Si guarda solo se la copia .nbm-update c'e': gli avvii normali costano una QFileInfo::exists
    inline RecoverResult recoverAfterUpdate (QString const& ini, QDateTime const& now = QDateTime::currentDateTime ())
    {
      RecoverResult r;
      QString const bak = settingsBackupPath (ini);
      if (!QFileInfo::exists (bak)) return r;
      r.found = inibackup::checkFile (ini);
      if (r.found == inibackup::Health::Unreadable) {r.what = Recover::Locked; return r;}
      QByteArray good;
      bool const backupGood = inibackup::checkFile (bak, &good) == inibackup::Health::Good;
      QString const backupCall = backupGood ? callsignIn (bak) : QString {};
      if (r.found == inibackup::Health::Good)
        {
          r.noCall = callsignIn (ini).isEmpty ();
          // sano col nominativo, o la copia non ha niente di meglio: si tiene quello che c'e'
          if (!r.noCall || backupCall.isEmpty ()) {r.what = Recover::IniGood; return r;}
        }
      if (!backupGood) {r.what = Recover::BackupBad; return r;}
      // quello trovato si tiene accanto (per capire cosa e' successo); senza quella copia non si sovrascrive niente
      if (r.found != inibackup::Health::Missing)
        {
          QString const kept = ini + QStringLiteral (".dopo-aggiornamento-") + now.toString (QStringLiteral ("yyyyMMdd-HHmmss"));
          if (!QFile::copy (ini, kept)) {r.what = Recover::Failed; return r;}
          r.keptAs = kept;
        }
      QSaveFile out {ini};
      if (!out.open (QIODevice::WriteOnly) || out.write (good) != good.size ())
        {
          out.cancelWriting ();
          r.what = Recover::Failed;
          return r;
        }
      r.what = out.commit () ? Recover::Restored : Recover::Failed;
      return r;
    }

    // dopo l'avvio con le impostazioni giuste (reportPreviousUpdate): la copia non serve piu'
    inline bool dropBackup (QString const& ini)
    {
      QString const bak = settingsBackupPath (ini);
      return !QFileInfo::exists (bak) || QFile::remove (bak);
    }

    // ------------------------------------------------------------------ lo script

    // lo script che aspetta la chiusura, fa la copia di riserva, copia la nuova versione e riavvia. Percorsi e argomenti
    // stanno nelle variabili d'ambiente NBM_UPD_* (vedi Updater::applyAndRestart). Prima in NbmUpdater.cpp; qui per la
    // prova (voce 546).
    inline QString applyScript (QString const& pid)
    {
      QString script;
      script += "@echo off\r\n";
      script += "set S=%SystemRoot%\\System32\r\n";
      script += "set n=0\r\n";
      script += QString {"echo %date% %time% NBMODES %NBM_UPD_FROM% verso %NBM_UPD_TO%: attendo la chiusura (PID %1)> \"%NBM_UPD_LOG%\"\r\n"}.arg (pid);
      script += ":wait\r\n";
      script += QString {"\"%S%\\tasklist.exe\" /FI \"PID eq %1\" 2>nul | \"%S%\\find.exe\" \" %1 \" >nul\r\n"}.arg (pid);
      script += "if errorlevel 1 goto copy\r\n";
      script += "set /a n+=1\r\n";
      // IC8TEM-Claude (17/12, voce 454 seguito, verifica 451 R5-8): prima, dopo 120 giri (2-4 minuti) si copiava anche col
      // processo vecchio ancora vivo (chiusura bloccata da CAT o Hamlib): robocopy saltava exe e DLL bloccati e sostituiva
      // il resto (installazione mista), poi partiva una seconda istanza sulla stessa radio. Ora si rinuncia: niente copia,
      // una riga nel registro; al prossimo avvio NBMODES lo dice e riprova (al massimo due volte).
      script += "if %n% GEQ 120 goto giveup\r\n";
      script += "\"%S%\\ping.exe\" -n 2 127.0.0.1 >nul\r\n";
      script += "goto wait\r\n";
      script += ":copy\r\n";
      script += "\"%S%\\ping.exe\" -n 3 127.0.0.1 >nul\r\n";
      // IC8TEM-Claude (17/12, voce 454 seguito, sessione generale): copia di riserva dei soli file che si sostituiscono in
      // <installazione>\.nbm-old. Primo robocopy: l'albero della nuova versione con file vuoti (/CREATE); secondo: da
      // installazione a riserva solo i file che ci sono gia' (/XL salta quelli che la riserva non ha). Se la copia vera
      // si ferma a meta' (antivirus, disco) si rimettono i vecchi (/MIN:1 salta i segnaposto vuoti dei file nuovi).
      // Senza /IS i file rimasti uguali (quelli che la copia non e' riuscita a scrivere, magari ancora bloccati) si saltano.
      script += "if exist \"%NBM_UPD_BAK%.ok\" del /f /q \"%NBM_UPD_BAK%.ok\"\r\n";
      script += "if exist \"%NBM_UPD_BAK%\" rmdir /s /q \"%NBM_UPD_BAK%\"\r\n";
      script += "\"%S%\\robocopy.exe\" \"%NBM_UPD_SRC%\" \"%NBM_UPD_BAK%\" /E /CREATE /XJ /R:2 /W:1 /NP /NJH /NJS /NFL /NDL >> \"%NBM_UPD_LOG%\"\r\n";
      script += "if errorlevel 8 goto nobackup\r\n";
      script += "\"%S%\\robocopy.exe\" \"%NBM_UPD_DST%\" \"%NBM_UPD_BAK%\" /E /XL /IS /IT /XJ /XD \"%NBM_UPD_BAK%\" /R:15 /W:1 /NP /NJH /NJS /NFL /NDL >> \"%NBM_UPD_LOG%\"\r\n";
      script += "if errorlevel 8 goto nobackup\r\n";
      script += "echo %date% %time% copia di riserva fatta>> \"%NBM_UPD_LOG%\"\r\n";
      script += "\"%S%\\robocopy.exe\" \"%NBM_UPD_SRC%\" \"%NBM_UPD_DST%\" /E /XJ /R:15 /W:1 /NP /NJH /NJS >> \"%NBM_UPD_LOG%\"\r\n";
      script += "set rc=%errorlevel%\r\n";
      // redirezione in testa: con «echo robocopy 1>> file» cmd prende «1>>» per un handle e il numero si perde
      script += ">> \"%NBM_UPD_LOG%\" echo robocopy %rc%\r\n";
      script += "if %rc% GEQ 8 goto restore\r\n";
      // IC8TEM-Claude (17/12, voce 454, IC8TEM: la copia di riserva si tiene «Fino al primo avvio riuscito»): qui non si
      // cancella piu'; il segno <installazione>\.nbm-old.ok (fuori dalla riserva, cosi' la riserva contiene solo i file
      // vecchi) dice a NBMODES che la copia e' finita bene e che, se la versione nuova parte bene, la riserva si puo'
      // togliere (Updater::dropBackupIfStartedWell). Se l'avvio fallisce, resta.
      // via i segnaposto vuoti dei file nuovi (/CREATE): nella riserva restano solo i file della versione di prima, e chi
      // torna indietro a mano puo' ricopiarla tutta sopra l'installazione senza mettere file vuoti al posto dei nuovi
      script += "for /r \"%NBM_UPD_BAK%\" %%f in (*) do if %%~zf==0 del /f /q \"%%f\" >nul 2>&1\r\n";
      script += "> \"%NBM_UPD_BAK%.ok\" echo %NBM_UPD_FROM% %NBM_UPD_TO%\r\n";
      script += "echo %date% %time% copia riuscita: la copia di riserva resta fino al primo avvio riuscito>> \"%NBM_UPD_LOG%\"\r\n";
      script += "start \"\" \"%NBM_UPD_EXE%\"%NBM_UPD_ARGS%\r\n";
      script += "goto :eof\r\n";
      script += ":restore\r\n";
      script += "\"%S%\\robocopy.exe\" \"%NBM_UPD_BAK%\" \"%NBM_UPD_DST%\" /E /MIN:1 /XJ /R:15 /W:1 /NP /NJH /NJS /NFL /NDL >> \"%NBM_UPD_LOG%\"\r\n";
      script += "if errorlevel 8 goto restorefailed\r\n";
      script += "echo %date% %time% copia non riuscita: rimessa la versione di prima dalla copia di riserva>> \"%NBM_UPD_LOG%\"\r\n";
      script += "rmdir /s /q \"%NBM_UPD_BAK%\"\r\n";
      script += "start \"\" \"%NBM_UPD_EXE%\"%NBM_UPD_ARGS%\r\n";
      script += "goto :eof\r\n";
      script += ":restorefailed\r\n";
      script += "echo %date% %time% copia non riuscita e versione di prima NON rimessa del tutto: i file vecchi restano in \"%NBM_UPD_BAK%\">> \"%NBM_UPD_LOG%\"\r\n";
      script += "start \"\" \"%NBM_UPD_EXE%\"%NBM_UPD_ARGS%\r\n";
      script += "goto :eof\r\n";
      script += ":nobackup\r\n";
      script += "echo %date% %time% copia di riserva non riuscita: aggiornamento non fatto, niente copiato>> \"%NBM_UPD_LOG%\"\r\n";
      script += "if exist \"%NBM_UPD_BAK%\" rmdir /s /q \"%NBM_UPD_BAK%\"\r\n";
      script += "start \"\" \"%NBM_UPD_EXE%\"%NBM_UPD_ARGS%\r\n";
      script += "goto :eof\r\n";
      script += ":giveup\r\n";
      script += QString {"echo %date% %time% NBMODES (PID %1) ancora aperto dopo 4 minuti: aggiornamento non fatto, niente copiato>> \"%NBM_UPD_LOG%\"\r\n"}.arg (pid);
      // IC8TEM-Claude (20/12, voce 546, IU1DOF, IC8TEM: «appena si aggiorna lui si riavvia»): prima qui lo script finiva
      // e, con la copia vecchia ferma nella chiusura (crash del 20/12 09:26), l'operatore restava senza NBMODES e lo
      // riapriva a mano, trovando la domanda della seconda istanza. Ora riavvia lo stesso NBMODES (niente e' stato
      // copiato, e' la versione di prima): col segno NBM_UPD_RESTART non propone la seconda istanza, aspetta la copia
      // che si sta chiudendo, propone di chiudere quella bloccata, o esce zitto se trova NBMODES aperto e vivo
      script += "start \"\" \"%NBM_UPD_EXE%\"%NBM_UPD_ARGS%\r\n";
      return script;
    }
  }
}

#endif

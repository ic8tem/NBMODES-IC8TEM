// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (18/12, voce 496 pezzo 4, IC8TEM: «Spiego cosa fare»): decoder (o una sua DLL) che manca all'avvio, per
// esempio perche' l'antivirus l'ha messo in quarantena. Prima: «Decoder Error» con il testo di sistema e chiusura di
// NBMODES, senza dire quale file mancava ne' cosa fare. Ora un popup dice quale file, come ripristinarlo dalla quarantena
// o di reinstallare NBMODES, e c'e' una riga nel registro. Finche' il file manca la decodifica non parte e non c'e' il
// riavvio automatico del pezzo 1 (niente cicli): si riprova solo con il pulsante «Riprova» del popup.
// Qui le regole, pure (test_nbm_decoder_missing); il popup in widgets/mainwindow_v496.cpp.
#ifndef NBM_DECODER_MISSING_HPP
#define NBM_DECODER_MISSING_HPP

#include <QFileInfo>
#include <QString>
#include <QStringList>
#include <QtGlobal>

#include <functional>

namespace nbm
{
  namespace decmissing
  {
    enum class Cause
    {
      None,      // non e' un file che manca: il comportamento di prima
      Exe,       // l'eseguibile non c'e'
      Blocked,   // l'eseguibile c'e' ma Windows non lo avvia (antivirus che lo blocca, permessi)
      Dll        // l'eseguibile parte ma il caricatore di Windows non trova una DLL (o la trova sbagliata)
    };

    // codici di uscita del caricatore di Windows prima che il programma parta
    static constexpr quint32 kDllNotFound = 0xC0000135u;     // STATUS_DLL_NOT_FOUND
    static constexpr quint32 kEntryPointNotFound = 0xC0000139u;
    static constexpr quint32 kBadImage = 0xC000007Bu;        // STATUS_INVALID_IMAGE_FORMAT (DLL a 32 bit in un 64 bit)

    inline bool loaderCode (int exitCode)
    {
      auto const c = quint32 (exitCode);
      return c == kDllNotFound || c == kEntryPointNotFound || c == kBadImage;
    }

    // il decoder e wsprd si lanciano senza estensione (NBM_DECODER_EXE = «nbmodes-decoder»): Windows aggiunge «.exe»,
    // QFileInfo::exists no. Il nome del file vero, per vedere se c'e' e per il popup (revisione del 18/12)
    inline QString exeFile (QString const& program, bool windows)
    {
      if (windows && !program.isEmpty () && QFileInfo {program}.suffix ().isEmpty ()) return program + QStringLiteral (".exe");
      return program;
    }

    // startError: il processo non e' partito (QProcess FailedToStart); startExit: e' uscito prima della stretta di mano
    inline Cause cause (bool startError, bool startExit, int exitCode, bool exeExists)
    {
      if (!startError && !startExit) return Cause::None;
      if (!exeExists) return Cause::Exe;
      if (startError) return Cause::Blocked;
      if (loaderCode (exitCode)) return Cause::Dll;
      return Cause::None;
    }

    // DLL del programma che servono al decoder (MinGW, gfortran, FFTW), accanto all'eseguibile nell'installazione. Ogni
    // voce puo' avere alternative separate da «|» (libgcc a 64 bit seh, a 32 bit dw2)
    inline QStringList runtimeDlls ()
    {
      return {QStringLiteral ("libgcc_s_seh-1.dll|libgcc_s_dw2-1.dll"), QStringLiteral ("libgfortran-5.dll"),
              QStringLiteral ("libquadmath-0.dll"), QStringLiteral ("libwinpthread-1.dll"),
              QStringLiteral ("libstdc++-6.dll"), QStringLiteral ("libgomp-1.dll"), QStringLiteral ("libfftw3f-3.dll"),
              QStringLiteral ("libfftw3f_threads-3.dll")};
    }

    // voci di runtimeDlls che non ci sono (nessuna delle alternative); exists dice se un nome c'e' nella cartella
    inline QStringList missingDlls (std::function<bool (QString const&)> const& exists)
    {
      QStringList out;
      for (auto const& item : runtimeDlls ())
        {
          bool found = false;
          auto const alts = item.split (QLatin1Char {'|'});
          for (auto const& name : alts)
            if (exists (name)) {found = true; break;}
          if (!found) out << alts.first ();
        }
      return out;
    }

    // popup una volta sola per file (lo stesso errore puo' arrivare piu' volte prima della chiusura): vero se va
    // mostrato. shown: file gia' segnalati
    inline bool firstTime (QStringList& shown, QString const& file)
    {
      if (shown.contains (file, Qt::CaseInsensitive)) return false;
      shown << file;
      return true;
    }
  }
}

#endif

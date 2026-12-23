// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (18/12, voce 496 pezzo 4, IC8TEM: «Spiego cosa fare»): decoder (o una sua DLL) che manca all'avvio, per
// esempio perche' l'antivirus l'ha messo in quarantena. Prima: «Decoder Error» con il testo di sistema e chiusura di
// NBMODES, senza dire quale file mancava ne' cosa fare. Ora un popup dice quale file, come ripristinarlo dalla quarantena
// o di reinstallare NBMODES, e c'e' una riga nel registro. Finche' il file manca la decodifica non parte e non c'e' il
// riavvio automatico del pezzo 1 (niente cicli): si riprova solo con il pulsante «Riprova» del popup.
// Qui le regole, pure (test_nbm_decoder_missing); il popup in widgets/mainwindow_v496.cpp.
#ifndef NBM_DECODER_MISSING_HPP
#define NBM_DECODER_MISSING_HPP

#include <QCoreApplication>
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

    // IC8TEM-Claude (22/12, voce 651): che cosa fare dipende dal sistema. L'antivirus che mette in quarantena il decoder e' il
    // caso di Windows; sul Mac e su Linux il file manca da un'installazione rimasta a meta', e si rimette installando di nuovo
    enum class Os {Windows, Mac, Linux};

    inline Os thisOs ()
    {
#if defined (Q_OS_WIN)
      return Os::Windows;
#elif defined (Q_OS_MACOS)
      return Os::Mac;
#else
      return Os::Linux;
#endif
    }

    inline QString popupText (Os os, QString const& file)
    {
      switch (os)
        {
        case Os::Windows:
          break;
        case Os::Mac:
          return QCoreApplication::translate ("MainWindow", "NBMODES cannot start the decoder because this file is missing or "
                                              "blocked:\n\n%1\n\nQuit NBMODES and install it again: open the downloaded .dmg, drag "
                                              "NBMODES to the Applications folder and choose Replace, then start it from there. "
                                              "Your settings and your log stay.\n\n"
                                              "Until the file is back, decoding does not start.").arg (file);
        case Os::Linux:
          return QCoreApplication::translate ("MainWindow", "NBMODES cannot start the decoder because this file is missing or "
                                              "blocked:\n\n%1\n\nInstall NBMODES again: download the package, or use the "
                                              "reinstall command of your package manager (with apt: sudo apt install "
                                              "--reinstall nbmodes-ic8tem). Your settings and your log stay.\n\n"
                                              "Until the file is back, decoding does not start.").arg (file);
        }
      return QCoreApplication::translate ("MainWindow", "NBMODES cannot start the decoder because this file is missing or blocked:\n\n%1\n\n"
                                          "Often the antivirus has moved it to quarantine. Open the antivirus, look in the quarantine "
                                          "(or protection history), restore the file and allow it, for example by adding the NBMODES folder "
                                          "to the exclusions. Otherwise reinstall NBMODES.\n\n"
                                          "Until the file is back, decoding does not start.").arg (file);
    }

    // suggerimento della scritta rossa nella barra di stato
    inline QString barTip (Os os)
    {
      return Os::Windows == os
        ? QCoreApplication::translate ("MainWindow", "A decoder file is missing or blocked, often by the antivirus. "
                                       "Click to see which file and how to restore it.")
        : QCoreApplication::translate ("MainWindow", "A decoder file is missing or blocked. Click to see which file and what to do.");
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

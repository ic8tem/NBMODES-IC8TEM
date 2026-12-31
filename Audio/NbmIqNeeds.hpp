// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef NBM_IQ_NEEDS_HPP
#define NBM_IQ_NEEDS_HPP
// IC8TEM-Claude (22/12, voce 565, IC8TEM: «sdrplay, le extio, ic7610 per uso di map65 e qmap»): cosa serve al ricevitore
// scelto per MAP65 e QMAP (API SDRplay, DLL ExtIO, driver dell'IC-7610, transverter), detto prima di aprirlo. Si guarda solo
// se i file ci sono e se sono a 32 o a 64 bit: niente si carica, si scarica o si installa.
// Provato in tests/unit/common/test_nbm_map65_window.cpp.
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QLocale>
#include <QString>
#include <QStringList>
#include <utility>
#include "Audio/NbmD3xxFind.hpp"
#include "Audio/NbmIc7610Auto.hpp"

namespace nbm
{
  namespace iqneeds
  {
    struct Places
    {
      QString appDir;              // cartella di nbmodes.exe
      QString systemDir;           // System32
      QStringList programFiles;    // radici Program Files, 64 e 32 bit
      QStringList sdrplay;         // libreria della API SDRplay: i file che prova Audio/NbmSdrPlay.cpp
    };

    // Info: niente da installare, ma una cosa da sapere o da fare
    enum class Level {Ok, Info, Missing};
    struct Need {Level level; QString text;};

    // virgola o punto come nelle caselle, senza separatore delle migliaia
    inline QString mhz (double hz)
    {
      QLocale l;
      l.setNumberOptions (QLocale::OmitGroupSeparator);
      return l.toString (hz / 1e6, 'f', 3) + QStringLiteral (" MHz");
    }

    inline Places thisPc (QString const& appDir)
    {
      Places p;
      p.appDir = appDir;
#if defined (Q_OS_WIN)
      p.systemDir = qEnvironmentVariable ("SystemRoot", QStringLiteral ("C:\\Windows")) + QStringLiteral ("/System32");
      for (auto const * v : {"ProgramW6432", "ProgramFiles", "ProgramFiles(x86)"})
        {
          auto const r = qEnvironmentVariable (v);
          if (!r.isEmpty () && !p.programFiles.contains (r, Qt::CaseInsensitive)) p.programFiles << r;
        }
      // il motore prova prima il nome da solo: cartella del programma, System32 e PATH (non i percorsi di rete, lenti)
      for (auto const& dir : QStringList {appDir, p.systemDir} + qEnvironmentVariable ("PATH").split (';', Qt::SkipEmptyParts))
        if (!dir.startsWith (QStringLiteral ("\\\\"))) p.sdrplay << dir + QStringLiteral ("/sdrplay_api.dll");
      p.sdrplay << QStringLiteral ("C:/Program Files/SDRplay/API/x64/sdrplay_api.dll")
                << QStringLiteral ("C:/Program Files/SDRplay/API/x86/sdrplay_api.dll");
#elif defined (Q_OS_MACOS)
      p.sdrplay << QStringLiteral ("/usr/local/lib/libsdrplay_api.so.3") << QStringLiteral ("/usr/local/lib/libsdrplay_api.so");
#else
      for (auto const * dir : {"/usr/local/lib", "/usr/lib", "/usr/lib64", "/usr/lib/x86_64-linux-gnu", "/usr/lib/aarch64-linux-gnu"})
        p.sdrplay << QString {dir} + QStringLiteral ("/libsdrplay_api.so.3") << QString {dir} + QStringLiteral ("/libsdrplay_api.so");
#endif
      return p;
    }

    inline bool usable (QString const& file)
    {
#if defined (Q_OS_WIN)
      return d3xx::peMachineOfFile (file) == d3xx::processMachine ();
#else
      return QFileInfo::exists (file);
#endif
    }

    // stessi posti e stesso ordine di Audio/NbmSdrIcomD3xx.cpp: prima i percorsi fissi, poi le cartelle da cercare
    inline bool haveD3xx (QString const& device, Places const& p)
    {
#if defined (Q_OS_WIN)
      for (auto const& f : d3xx::candidateFiles (device, p.appDir, p.systemDir, p.programFiles, {})) if (usable (f)) return true;
      QStringList dirs;
      for (auto const& r : p.programFiles)
        dirs << d3xx::dirsWithDll (r, {QStringLiteral ("Icom*"), QStringLiteral ("FTDI*"), QStringLiteral ("HDSDR*")}, 3);
      dirs << d3xx::dirsWithDll (p.systemDir + QStringLiteral ("/DriverStore/FileRepository"),
                                 {QStringLiteral ("ftdibus3*"), QStringLiteral ("ftd3xx*")}, 3);
      for (auto const& d : dirs) if (usable (d + QStringLiteral ("/FTD3XX.dll"))) return true;
#else
#if defined (Q_OS_MACOS)
      bool const mac = true;
#else
      bool const mac = false;
#endif
      for (auto const& f : d3xx::unixCandidates (device, p.appDir, mac)) if (f.contains ('/') && usable (f)) return true;
#endif
      return false;
    }

    inline Need extio (QString const& device, Places const& p)
    {
      auto const file = d3xx::cleanUserPath (device);
      if (file.isEmpty ())
        return {Level::Missing, QCoreApplication::translate ("nbm::Map65Window", "Choose the ExtIO DLL of your receiver: its maker supplies it (ExtIO_….dll).")};
      auto const m = d3xx::peMachineOfFile (file);
      if (m == d3xx::PeMachine::Missing) return {Level::Missing, QCoreApplication::translate ("nbm::Map65Window", "The file does not exist.")};
      // voce 813: anche queste col ponte, se c'e' (Audio/NbmSdrExtIo.cpp); se no dentro NBMODES
      if (m == d3xx::PeMachine::X64 && m == d3xx::processMachine ()
          && QFileInfo::exists (p.appDir + QStringLiteral ("/extio64/nbm-extio64.exe")))
        return {Level::Ok, QCoreApplication::translate ("nbm::Map65Window", "64-bit DLL: NBMODES opens it with its nbm-extio64.exe program.")};
      if (m == d3xx::processMachine () && !(m == d3xx::PeMachine::X86
                                            && QFileInfo::exists (p.appDir + QStringLiteral ("/extio32/nbm-extio32.exe"))))
        return {Level::Ok, QCoreApplication::translate ("nbm::Map65Window", "%1-bit DLL: NBMODES opens it directly.").arg (d3xx::bitsText (m))};
      if (m == d3xx::PeMachine::X86)              // col ponte (Audio/NbmSdrExtIoBridge.cpp)
        return QFileInfo::exists (p.appDir + QStringLiteral ("/extio32/nbm-extio32.exe"))
          ? Need {Level::Ok, QCoreApplication::translate ("nbm::Map65Window", "32-bit DLL: NBMODES opens it with its nbm-extio32.exe program.")}
          : Need {Level::Missing, QCoreApplication::translate ("nbm::Map65Window", "32-bit DLL: it needs the nbm-extio32.exe program of NBMODES, which is missing. Install NBMODES again.")};
      if (m == d3xx::PeMachine::X64)
        return {Level::Missing, QCoreApplication::translate ("nbm::Map65Window", "64-bit DLL: it needs the 64-bit NBMODES.")};
      return {Level::Missing, QCoreApplication::translate ("nbm::Map65Window", "This file is not a DLL for this computer.")};
    }

    // ifHz: frequenza a cui lavora il ricevitore (senza il transverter); halfHz: quanto si puo' stare lontani dal suo centro
    inline Need check (QString const& backend, QString const& device, double ifHz, double halfHz, Places const& p)
    {
      if (backend == QLatin1String ("sdrplay"))
        {
          for (auto const& f : p.sdrplay)
            if (usable (f)) return {Level::Ok, QCoreApplication::translate ("nbm::Map65Window", "SDRplay API found.")};
          return {Level::Missing, QCoreApplication::translate ("nbm::Map65Window", "SDRplay API not found: install the SDRplay API 3.x from %1, then come back here.")
                    .arg (QStringLiteral ("<a href=\"https://www.sdrplay.com/api/\">sdrplay.com</a>"))};
        }
      auto const engine = ic7610::effectiveBackend (backend, device);   // voce 833
      if (engine == QLatin1String ("extio")) return extio (device, p);
      auto const within = QString::number (qRound (halfHz / 1e3));
      if (engine.startsWith (QLatin1String ("ic7610")))
        {
          bool found = haveD3xx (device, p);
          Need n {found ? Level::Ok : Level::Missing, QCoreApplication::translate ("nbm::Map65Window", "I/Q driver found (FTD3XX).")};
          if (engine == ic7610::autoKey () && !found)      // voce 833: va bene anche la DLL ExtIO di Icom, come nel motore
            for (auto const& f : ic7610::userFiles (device) + ic7610::knownExtIo (p.appDir, p.programFiles))
              if (f.kind == ic7610::Kind::ExtIo && !found)
                {
                  auto const e = extio (f.path, p);
                  if ((found = e.level == Level::Ok)) n = e;
                }
#if defined (Q_OS_WIN)
          if (!found) n.text = QCoreApplication::translate ("nbm::Map65Window", "FTD3XX.dll not found: install the Icom USB I/Q package (folder drivers\\icom-ic7610-usb-iq of NBMODES).");
#elif defined (Q_OS_MACOS)
          if (!found) n.text = d3xx::unixMissingMessage (true);
#else
          if (!found) n.text = d3xx::unixMissingMessage (false);
#endif
          // la radio riceve fino a 60 MHz; il centro e' la frequenza del suo Main
          if (ifHz > 60e6)
            return {Level::Missing, n.text + ' ' + QCoreApplication::translate ("nbm::Map65Window", "By itself the IC-7610 receives only HF and 50 MHz: for this band write the transverter oscillator below.")};
          n.text += ' ' + QCoreApplication::translate ("nbm::Map65Window", "Keep the Main of the radio within %1 kHz of %2.").arg (within, mhz (ifHz));
          return n;
        }
      if (backend == QLatin1String ("tci"))
        return {Level::Info, QCoreApplication::translate ("nbm::Map65Window", "The centre is the one of the radio: tune it (DDS) within %1 kHz of %2.").arg (within, mhz (ifHz))};
      if (backend == QLatin1String ("rtl_tcp"))
        return {Level::Info, QCoreApplication::translate ("nbm::Map65Window", "Start rtl_tcp first. Without an address: this computer, port 1234.")};
      if (backend == QLatin1String ("spyserver"))
        return {Level::Info, QCoreApplication::translate ("nbm::Map65Window", "Start SpyServer first. Without an address: this computer, port 5555.")};
      // IC8TEM-Claude (29/12, voce 813, IC8TEM: «voglio implementare quanti più sdr in map65 e qmap»): se la libreria manca, o e' a
      // 32 bit, lo dice il motore aprendo, con i posti dove l'ha cercata
      for (auto const& l : {std::make_pair ("rtlsdr", "rtlsdr"), std::make_pair ("airspy", "airspy"),
                            std::make_pair ("airspyhf", "airspyhf"), std::make_pair ("hackrf", "hackrf")})
        if (backend == QLatin1String (l.first))
          return {Level::Info, QCoreApplication::translate ("nbm::Map65Window", "It uses the %1 library installed with the receiver, with the same bits as NBMODES. Close the other programs that use it.").arg (QLatin1String (l.second))};
      if (backend == QLatin1String ("soapy"))
        return {Level::Info, QCoreApplication::translate ("nbm::Map65Window", "It uses SoapySDR (for example from PothosSDR) and the module of your receiver. NBMODES only receives.")};
      if (backend == QLatin1String ("hpsdr"))
        return ifHz > 61.44e6
          ? Need {Level::Missing, QCoreApplication::translate ("nbm::Map65Window", "These receivers reach 61 MHz: for this band write the transverter oscillator below.")}
          : Need {Level::Info, QCoreApplication::translate ("nbm::Map65Window", "Protocol 1 on the local network. NBMODES only receives and never keys the transmitter. Close the other programs that use it.")};
      if (backend == QLatin1String ("soundiq"))
        return device.trimmed ().isEmpty ()
          ? Need {Level::Missing, QCoreApplication::translate ("nbm::Map65Window", "Write the name of the sound card, or part of it.")}
          : Need {Level::Info, QCoreApplication::translate ("nbm::Map65Window", "NBMODES does not tune this receiver: tune it to %1 with its program.").arg (mhz (ifHz))};
      if (backend == QLatin1String ("file"))
        return {Level::Info, QCoreApplication::translate ("nbm::Map65Window", "An I/Q recording, for tests: choose a real receiver to use MAP65 and QMAP.")};
      return {Level::Missing, QCoreApplication::translate ("nbm::Map65Window", "This receiver is too narrow for MAP65 and QMAP: choose another one.")};
    }
  }
}

#endif

// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (29/12, voce 833, IK0XBX: «ik0xbx ha problemi ad usare nbmodes con ic7610. crea un ibrido di funzionamento»):
// l'I/Q dell'IC-7610 si legge per due strade, la DLL ExtIO di Icom e la FTD3XX.dll di FTDI, e l'operatore doveva sapere quale.
// Aveva scelto «IC-7610 diretto» col file dell'altra. Qui la scelta della strada, senza aprire niente: il motore e'
// Audio/NbmSdrIc7610Auto.cpp. Provato in tests/unit/common/test_nbm_ic7610_auto.cpp.
#ifndef NBM_IC7610_AUTO_HPP
#define NBM_IC7610_AUTO_HPP

#include "Audio/NbmD3xxFind.hpp"
#include "Audio/NbmRadioCenter.hpp"

#include <QByteArray>
#include <QFile>
#include <QFileInfo>
#include <QList>
#include <QString>
#include <QStringList>

namespace nbm
{
  namespace ic7610
  {
    inline QString autoKey () {return QStringLiteral ("ic7610auto");}

    // Sorgente salvata col file dell'altra strada (la foto di IK0XBX, o il contrario): ci pensa l'automatico. Solo dal nome: gira
    // nel thread della finestra. Fuori da Windows la strada e' una sola
    inline QString effectiveBackend (QString const& backend, QString const& device)
    {
#if defined (Q_OS_WIN)
      auto const file = d3xx::cleanUserPath (device);
      bool const dll = file.endsWith (QStringLiteral (".dll"), Qt::CaseInsensitive);
      if (backend == QLatin1String ("ic7610") && dll && !d3xx::isFtd3xxName (file)
          && extioCenterIsRadio (QFileInfo {file}.completeBaseName ())) return autoKey ();
      if (backend == QLatin1String ("extio") && d3xx::isFtd3xxName (file)) return autoKey ();
#else
      Q_UNUSED (device);
#endif
      return backend;
    }

    // l'I/Q e' centrato sul Main della radio, per qualunque strada
    inline bool centredOnRadio (QString const& backend, QString const& device)
    {
      return backend == QLatin1String ("ic7610") || backend == autoKey ()
        || (backend == QLatin1String ("extio") && extioCenterIsRadio (QFileInfo {d3xx::cleanUserPath (device)}.completeBaseName ()));
    }

    enum class Kind {Other, ExtIo, D3xx};

    // Che cos'e' un file: dal nome, e se il nome non lo dice da quello che c'e' dentro. La DLL ExtIO di un'altra radio e' «Other»:
    // non la si apre al posto dell'IC-7610
    inline Kind kindOf (QString const& path, QByteArray const& content = {})
    {
      if (d3xx::isFtd3xxName (path)) return Kind::D3xx;
      auto const name = QFileInfo {path}.completeBaseName ();
      if (name.contains (QStringLiteral ("extio"), Qt::CaseInsensitive) && extioCenterIsRadio (name)) return Kind::ExtIo;
      auto const has = [&content] (char const * text) {
          QByteArray wide;                     // anche a 16 bit, come le risorse di Windows
          for (auto const * c = text; *c; ++c) (wide += *c) += '\0';
          return content.contains (text) || content.contains (wide);
        };
      if (content.contains ("InitHW") && content.contains ("StartHW"))
        return extioCenterIsRadio (name) || has ("IC-7610") || has ("IC7610") ? Kind::ExtIo : Kind::Other;
      return content.contains ("FT_CreateDeviceInfoList") ? Kind::D3xx : Kind::Other;
    }

    struct File {QString path; Kind kind; d3xx::PeMachine machine;};

    inline File lookAt (QString const& path)
    {
      File f {path, kindOf (path), d3xx::peMachineOfFile (path)};
      if (f.kind == Kind::Other && f.machine != d3xx::PeMachine::Missing && f.machine != d3xx::PeMachine::NotPe)
        {
          QFile in {path};
          if (in.open (QIODevice::ReadOnly)) f.kind = kindOf (path, in.read (32 << 20));
        }
      return f;
    }

    // Quello scritto in «File o DLL»: un file, o una cartella che ne ha
    inline QList<File> userFiles (QString const& device)
    {
      auto const user = d3xx::cleanUserPath (device);
      QList<File> out;
      if (user.endsWith (QStringLiteral (".dll"), Qt::CaseInsensitive)) out << lookAt (user);
      else if (d3xx::mayBeDir (user) && QFileInfo {user}.isDir ())
        for (auto const * n : {"/ExtIO_IC7610.dll", "/FTD3XX.dll"})
          if (QFileInfo::exists (user + QLatin1String (n))) out << lookAt (user + QLatin1String (n));
      return out;
    }

    // Dove il pacchetto di Icom mette la sua DLL, nell'ordine in cui si prova. programFiles: le radici, 64 e 32 bit
    inline QList<File> knownExtIo (QString const& appDir, QStringList const& programFiles)
    {
      auto const name = QStringLiteral ("ExtIO_IC7610.dll");
      QList<File> out;
      if (QFileInfo::exists (appDir + QLatin1Char ('/') + name)) out << lookAt (appDir + QLatin1Char ('/') + name);
      for (auto const& r : programFiles)
        for (auto const& d : d3xx::dirsWithDll (r, {QStringLiteral ("HDSDR*"), QStringLiteral ("Icom*")}, 3, name))
          out << lookAt (d + QLatin1Char ('/') + name);
      return out;
    }

    inline bool opens (File const& f, d3xx::PeMachine app)
    {
      // una ExtIO a 32 bit va anche con NBMODES a 64 (nbm-extio32.exe); la FTD3XX.dll solo con gli stessi bit
      return f.machine == app || (f.kind == Kind::ExtIo && f.machine == d3xx::PeMachine::X86 && app == d3xx::PeMachine::X64);
    }

    // C'e' solo una ExtIO a 64 bit, e NBMODES e' a 32: dire «manca» sarebbe sbagliato
    inline bool only64 (QList<File> const& files, d3xx::PeMachine app)
    {
      bool found = false;
      for (auto const& f : files)
        if (f.kind == Kind::ExtIo)
          {
            if (opens (f, app)) return false;
            found = found || f.machine == d3xx::PeMachine::X64;
          }
      return found && app == d3xx::PeMachine::X86;
    }

    enum class Route {ExtIo, Direct};
    struct Step {Route route; QString file;};   // Direct senza file: la FTD3XX la cerca il suo motore
    int constexpr MaxExtIo = 2;                 // con la diretta tre tentativi in tutto, poi ci si ferma

    // Le strade da provare, una dopo l'altra. Prima la ExtIO, l'unica gia' provata con una radio vera; prima la diretta se
    // l'operatore ha indicato proprio la FTD3XX.dll buona, o se la radio ha il driver WinUSB, che la DLL di Icom non usa
    inline QList<Step> plan (QList<File> const& user, QList<File> const& known, d3xx::PeMachine app, d3xx::UsbDriver driver, bool windows)
    {
      if (!windows) return {{Route::Direct, {}}};
      QList<Step> extio;
      QString d3xxFile;
      auto const add = [&] (File const& f) {
          if (f.kind != Kind::ExtIo || !opens (f, app) || extio.size () >= MaxExtIo) return;
          for (auto const& s : extio) if (!s.file.compare (f.path, Qt::CaseInsensitive)) return;
          extio << Step {Route::ExtIo, f.path};
        };
      for (auto const& f : user)
        {
          add (f);
          if (f.kind == Kind::D3xx && opens (f, app)) d3xxFile = f.path;
        }
      bool const directFirst = (!d3xxFile.isEmpty () && extio.isEmpty ()) || driver == d3xx::UsbDriver::WinUsb;
      for (auto const& f : known) add (f);
      Step const direct {Route::Direct, d3xxFile};
      return directFirst ? QList<Step> {direct} + extio : extio + QList<Step> {direct};
    }

    // Un messaggio solo quando non va nessuna strada: la prima riga dice la prima cosa da fare, il resto e' il dettaglio
    // extioError, directError: perche' non si sono aperte, vuoto se non si sono provate. extioFirst: e' extioError a dire che cosa
    // fare (manca nbm-extio32.exe, il CAT non risponde, una DLL che non si chiude)
    inline QString failure (d3xx::UsbDriver driver, QString const& extioError, QString const& directError, bool extioFirst)
    {
      QString first;
      if (driver == d3xx::UsbDriver::NoDriver) first = d3xx::noDeviceMessage (driver);
      else if (extioFirst) first = extioError;
      else if (extioError.isEmpty () && driver != d3xx::UsbDriver::WinUsb)
        first = QCoreApplication::translate ("nbm::SdrAudioInput", "ExtIO_IC7610.dll is missing: turn the radio off, run %1 in the folder drivers\\icom-ic7610-usb-iq of NBMODES, then turn the radio on.")
          .arg (d3xx::icomSetup ());
      else
        first = QCoreApplication::translate ("nbm::SdrAudioInput", "the IC-7610 is connected but does not give its I/Q: close HDSDR and any other program that uses it, then turn the radio off and on.");
      if (!extioError.isEmpty () && first != extioError) first += QStringLiteral ("\nExtIO: ") + extioError;
      if (!directError.isEmpty ()) first += QStringLiteral ("\nFTD3XX: ") + directError;
      return first;
    }
  }
}

#endif

// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef NBM_IQ_SOURCES_HPP
#define NBM_IQ_SOURCES_HPP
// IC8TEM-Claude (22/12, voce 705): le sorgenti SDR e i loro nomi in un posto solo, per la finestra «Sorgente SDR in
// ricezione» e per la linguetta QO-100 delle Impostazioni. La linguetta aveva un elenco suo, senza SpyServer e KiwiSDR, e a
// ogni OK li cambiava in SDRplay. Una sorgente nuova si aggiunge qui e in makeIqBackend (Audio/NbmSdrInput.cpp).
// Provato in tests/unit/common/test_nbm_qo100_page.cpp.
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSettings>
#include <QString>
#include <QStandardPaths>
#include <QStringList>

namespace nbm
{
  namespace iqsources
  {
    // le chiavi di NBM/Sdr/Backend su questa piattaforma, nell'ordine delle tendine (extio solo Windows)
    inline QStringList names ()
    {
      QStringList n {"file"};
#if defined (Q_OS_WIN)
      n << "extio";
#endif
      n << "sdrplay" << "tci"
        // IC8TEM-Claude (29/12, voce 833, IK0XBX: «crea un ibrido di funzionamento»): su Windows una scelta sola per l'IC-7610. Chi
        // ha salvato «ic7610» se lo ritrova: lo aggiungono le finestre
#if defined (Q_OS_WIN)
        << "ic7610auto"
#else
        << "ic7610"
#endif
        << "soundiq" << "sdrangel" << "rtl_tcp" << "spyserver" << "kiwisdr" << "kiwisdr-audio"
        << "rtlsdr" << "airspy" << "airspyhf" << "hackrf" << "soapy" << "hpsdr";   // voce 813: in fondo
      return n;
    }

    // Nome e, fra parentesi, che cosa si scrive in «File o DLL». Le traduzioni sono quelle della finestra, nel contesto di
    // MainWindow. Una sorgente che non e' qui si mostra con la sua chiave
    inline QString label (QString const& name)
    {
      struct Source {char const * name; char const * text;};
      static Source const sources[] {
        {"file", QT_TRANSLATE_NOOP ("MainWindow", "I/Q WAV file (I left, Q right)")},
        {"extio", QT_TRANSLATE_NOOP ("MainWindow", "ExtIO DLL (32 or 64 bit)")},
        {"ic7610auto", QT_TRANSLATE_NOOP ("MainWindow", "IC-7610 (automatic: NBMODES finds the driver by itself; File or DLL can stay empty)")},
        // IC8TEM-Claude (19/12, voce 537, IK0NHT): la DLL va della stessa larghezza del programma; File o DLL = file o cartella
        {"ic7610", QT_TRANSLATE_NOOP ("MainWindow", "IC-7610 direct, [USB 2] I/Q port (FTDI D3XX driver: FTD3XX.dll with the same bits as the program; its file or folder in File or DLL, empty = automatic search)")},
        {"soundiq", QT_TRANSLATE_NOOP ("MainWindow", "I/Q from a stereo sound card (FUNcube, Softrock, FiFi-SDR; sound card name in File or DLL)")},
        {"sdrplay", QT_TRANSLATE_NOOP ("MainWindow", "SDRplay RSP (SDRplay API 3.x)")},
        {"tci", QT_TRANSLATE_NOOP ("MainWindow", "TCI I/Q (ExpertSDR, SunSDR; address in File or DLL, e.g. localhost:40001)")},
        {"sdrangel", QT_TRANSLATE_NOOP ("MainWindow", "SDRangel (all other SDRs; its program or start script in File or DLL, API 127.0.0.1:8091, I/Q on UDP 9998)")},
        // IC8TEM-Claude (5/12, S4 etichetta): nome leggibile al posto di «rtl_tcp»
        {"rtl_tcp", QT_TRANSLATE_NOOP ("MainWindow", "RTL-SDR via network (rtl_tcp; address in File or DLL, e.g. 192.168.1.20:1234 gain=30, empty = 127.0.0.1:1234)")},
        // IC8TEM-Claude (16/12, voce 44b S7): solo ricezione; campionamento da rate= (di serie 48 kS/s)
        {"spyserver", QT_TRANSLATE_NOOP ("MainWindow", "SpyServer (Airspy, HF+, RTL-SDR via network, receive only; address in File or DLL, e.g. 192.168.1.20:5555 rate=48000 gain=10, empty = 127.0.0.1:5555)")},
        // IC8TEM-Claude (16/12, voce 44b S7): KiwiSDR in I/Q, solo ricezione, il centro segue la radio
        {"kiwisdr", QT_TRANSLATE_NOOP ("MainWindow", "KiwiSDR I/Q (HF receiver via network, 0-30 MHz, receive only, follows the radio; address in File or DLL, e.g. kiwi.example.org:8073 pwd=secret ritardo=0.8)")},
        // IC8TEM-Claude (16/12, voce 44b S7): KiwiSDR in audio USB gia' demodulato (il piu' leggero)
        {"kiwisdr-audio", QT_TRANSLATE_NOOP ("MainWindow", "KiwiSDR audio (USB demodulated by the receiver, lightest on the network, 0-30 MHz, receive only, follows the radio; address in File or DLL, e.g. kiwi.example.org:8073 pwd=secret ritardo=1 comp=0)")},
        // IC8TEM-Claude (29/12, voce 813, IC8TEM: «voglio implementare quanti più sdr in map65 e qmap»)
        {"rtlsdr", QT_TRANSLATE_NOOP ("MainWindow", "RTL-SDR on USB (serial number in File or DLL, empty = the first one)")},
        {"airspy", QT_TRANSLATE_NOOP ("MainWindow", "Airspy R2 and Mini on USB (serial number in File or DLL, empty = the first one)")},
        {"airspyhf", QT_TRANSLATE_NOOP ("MainWindow", "Airspy HF+ on USB (serial number in File or DLL, empty = the first one)")},
        {"hackrf", QT_TRANSLATE_NOOP ("MainWindow", "HackRF on USB, receive only (serial number in File or DLL, empty = the first one)")},
        {"soapy", QT_TRANSLATE_NOOP ("MainWindow", "SoapySDR (Lime, Pluto, USRP, bladeRF and others; device in File or DLL, e.g. driver=lime)")},
        {"hpsdr", QT_TRANSLATE_NOOP ("MainWindow", "HPSDR protocol 1 (Hermes-Lite 2, ANAN, Red Pitaya; IP address in File or DLL, empty = automatic search)")}};
      for (auto const& s : sources) if (name == QLatin1String {s.name}) return QCoreApplication::translate ("MainWindow", s.text);
      return name;
    }

    // IC8TEM-Claude (29/12, voce 813, IC8TEM: «Sì, preparale»): dove si tengono le regolazioni di una DLL ExtIO, che da sola non
    // le salva. Lo stesso file per NBMODES e per nbmodes --iq-source; in modo prova la cartella e' quella delle prove
    inline QString extioSettingsFile (QString const& dll)
    {
      auto const path = QDir::fromNativeSeparators (dll.trimmed ()).toLower ();
      if (path.isEmpty ()) return {};
      auto const dir = QStandardPaths::writableLocation (QStandardPaths::GenericDataLocation) + QStringLiteral ("/NBMODES-IC8TEM/extio");
      auto const hash = QCryptographicHash::hash (path.toUtf8 (), QCryptographicHash::Sha1).toHex ().left (8);
      return dir + '/' + QFileInfo {path}.completeBaseName () + '-' + QString::fromLatin1 (hash) + QStringLiteral (".json");
    }

    // IC8TEM-Claude (29/12, voce 821): NBMODES ha gia' visto questa DLL muovere la radio (paracadute, voce 810): anche aperta da MAP65
    // o QMAP non va mandata sulla IF
    inline bool movesTheRadio (QString const& dll)
    {
      QSettings const s {QStandardPaths::writableLocation (QStandardPaths::ConfigLocation) + QStringLiteral ("/NBMODES-IC8TEM.ini"), QSettings::IniFormat};
      return s.value ("NBM/Sdr/HoldCenterDlls").toStringList ().contains (QFileInfo {dll}.completeBaseName (), Qt::CaseInsensitive);
    }

    // solo il nome, senza la spiegazione fra parentesi (larghe in cinese e in giapponese)
    inline QString shortLabel (QString const& name)
    {
      return label (name).section (QRegularExpression {QStringLiteral ("\\s*[(（]")}, 0, 0);
    }
  }
}

#endif

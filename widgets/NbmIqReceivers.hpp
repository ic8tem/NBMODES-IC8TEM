// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef NBM_IQ_RECEIVERS_HPP
#define NBM_IQ_RECEIVERS_HPP
// IC8TEM-Claude (29/12, voce 813, IC8TEM: «voglio implementare quanti più sdr in map65 e qmap»): i ricevitori che danno almeno
// 96 kHz di I/Q e le bande, in un posto solo per la finestra di NBMODES (NbmMap65Window) e per il popup di MAP65 e QMAP
// (NbmIqSource). Un ricevitore nuovo si aggiunge qui, in Audio/NbmIqSources.hpp e in makeIqBackend.
#include <QCoreApplication>
#include <QLocale>
#include <QRegularExpression>
#include <QString>
#include <QVector>

namespace nbm
{
  namespace iqreceivers
  {
    // MHz. Il centro contiene entro 40 kHz le frequenze Q65 di models/FrequencyList.cpp, che da 5,7 GHz in su stanno a .200
    struct Band {char const * key; char const * name; double from, to, center;};
    inline QVector<Band> const& bands ()
    {
      static QVector<Band> const list {
        {"6m", "6 m", 50, 54, 50.190}, {"2m", "2 m", 144, 148, 144.125}, {"1.25m", "1.25 m", 222, 225, 222.080},
        {"70cm", "70 cm", 420, 450, 432.080}, {"33cm", "33 cm", 902, 928, 902.080}, {"23cm", "23 cm", 1240, 1300, 1296.090},
        {"13cm", "13 cm", 2300, 2450, 2304.090}, {"9cm", "9 cm", 3300, 3500, 3400.090}, {"6cm", "6 cm", 5650, 5925, 5760.160},
        {"3cm", "3 cm", 10000, 10500, 10368.160}, {"1.25cm", "1.25 cm", 24000, 24250, 24048.160}};
      return list;
    }

    // voce 820: il centro per MSKMAP. In 2 m la chiamata MSK144 e' 144,360 e in 6 m 50,280 (Regione 1): dentro anche quello che c'e'
    // attorno. Nelle altre bande l'MSK144 non ha un posto fisso
    inline double msk144Centre (Band const& b)
    {
      return QLatin1String {b.key} == QLatin1String {"2m"} ? 144.350 : QLatin1String {b.key} == QLatin1String {"6m"} ? 50.270 : b.center;
    }

    inline int bandOf (double mhz)            // -1 = fuori da tutte
    {
      int band = bands ().size () - 1;
      while (band >= 0 && !(mhz >= bands ()[band].from && mhz <= bands ()[band].to)) --band;
      return band;
    }

    // device: che cosa si scrive nel suo campo; hint: esempio a campo vuoto; rates: campionamenti utili dal piu' basso, uno solo =
    // fisso; two: puo' dare due canali sullo stesso orologio, per due antenne; shown: nella tendina anche se non e' in uso
    enum class Device {None, File, Address, Card, Serial};
    struct Receiver {QString key; char const * label; Device device; char const * hint; QVector<int> rates; bool two; bool shown;};
    inline QVector<Receiver> const& all ()
    {
#if defined (Q_OS_WIN)
      bool constexpr autoIcom = true;          // voce 833: due strade, sceglie il motore; altrove c'e' solo la diretta
#else
      bool constexpr autoIcom = false;
#endif
      static QVector<Receiver> const list {
        {"sdrplay", QT_TRANSLATE_NOOP ("nbm::Map65Window", "SDRplay RSP"), Device::Serial, QT_TRANSLATE_NOOP ("nbm::Map65Window", "empty = the first one"), {96000, 192000, 384000, 768000, 2000000}, true, true},
        {"rtlsdr", QT_TRANSLATE_NOOP ("nbm::Map65Window", "RTL-SDR (USB)"), Device::Serial, QT_TRANSLATE_NOOP ("nbm::Map65Window", "empty = the first one"), {240000, 960000, 1920000, 2400000}, false, true},
        {"airspy", QT_TRANSLATE_NOOP ("nbm::Map65Window", "Airspy R2 and Mini"), Device::Serial, QT_TRANSLATE_NOOP ("nbm::Map65Window", "empty = the first one"), {192000, 384000, 768000, 2500000}, false, true},
        {"airspyhf", QT_TRANSLATE_NOOP ("nbm::Map65Window", "Airspy HF+"), Device::Serial, QT_TRANSLATE_NOOP ("nbm::Map65Window", "empty = the first one"), {192000, 384000, 768000}, false, true},
        {"hackrf", QT_TRANSLATE_NOOP ("nbm::Map65Window", "HackRF (receive only)"), Device::Serial, QT_TRANSLATE_NOOP ("nbm::Map65Window", "empty = the first one"), {192000, 384000, 768000, 2000000}, false, true},
        {"soapy", QT_TRANSLATE_NOOP ("nbm::Map65Window", "SoapySDR (Lime, Pluto, USRP, bladeRF…)"), Device::Serial, "driver=lime", {96000, 192000, 384000, 768000, 2000000}, true, true},
        {"hpsdr", QT_TRANSLATE_NOOP ("nbm::Map65Window", "Hermes-Lite 2, ANAN, Red Pitaya (HPSDR)"), Device::Address, QT_TRANSLATE_NOOP ("nbm::Map65Window", "empty = automatic search"), {96000, 192000, 384000}, true, true},
        {"extio", QT_TRANSLATE_NOOP ("nbm::Map65Window", "ExtIO DLL"), Device::File, "ExtIO_….dll", {96000, 192000, 384000, 768000, 2000000}, false, true},
        {"ic7610auto", QT_TRANSLATE_NOOP ("nbm::Map65Window", "IC-7610 (automatic)"), Device::File,
         QT_TRANSLATE_NOOP ("nbm::Map65Window", "empty = automatic search"), {1920000}, false, autoIcom},
        {"ic7610", QT_TRANSLATE_NOOP ("nbm::Map65Window", "IC-7610 ([USB 2] port)"), Device::File,
         QT_TRANSLATE_NOOP ("nbm::Map65Window", "empty = automatic search"), {1920000}, false, !autoIcom},
        {"tci", QT_TRANSLATE_NOOP ("nbm::Map65Window", "TCI (SunSDR, ExpertSDR)"), Device::Address, "localhost:40001", {96000, 192000, 384000}, false, true},
        {"rtl_tcp", QT_TRANSLATE_NOOP ("nbm::Map65Window", "RTL-SDR via network (rtl_tcp)"), Device::Address, "127.0.0.1:1234 gain=30", {240000, 960000, 2048000, 2400000}, false, true},
        {"spyserver", QT_TRANSLATE_NOOP ("nbm::Map65Window", "SpyServer (Airspy, HF+)"), Device::Address, "127.0.0.1:5555 gain=10", {96000, 192000, 384000, 768000}, false, true},
        {"soundiq", QT_TRANSLATE_NOOP ("nbm::Map65Window", "Stereo sound card (FUNcube, Softrock)"), Device::Card, "FUNcube", {96000, 192000, 384000}, true, true},
        // solo se e' gia' quello scelto, come gli altri motori (troppo stretti), che stanno sotto l'ultimo
        {"file", QT_TRANSLATE_NOOP ("nbm::Map65Window", "I/Q WAV file"), Device::File, "", {}, false, false},
        {"", "", Device::Address, "", {}, false, false}};
      return list;
    }
    inline Receiver const& find (QString const& key)
    {
      for (auto const& r : all ()) if (r.key == key) return r;
      return all ().last ();
    }

    inline QString labelOf (QString const& key)
    {
      auto const& r = find (key);
      return r.key.isEmpty () ? key : QCoreApplication::translate ("nbm::Map65Window", r.label);
    }

    inline QString rateText (double hz)
    {
      return hz < 1e6 ? QLocale {}.toString (hz / 1e3, 'g', 6) + QStringLiteral (" kS/s") : QLocale {}.toString (hz / 1e6, 'g', 6) + QStringLiteral (" MS/s");
    }

    // il piu' basso che basta per i 96 kHz con un po' di margine attorno
    inline int bestRate (QVector<int> const& rates)
    {
      for (int r : rates) if (r >= 192000) return r;
      return rates.isEmpty () ? 0 : rates.last ();
    }

    // SpyServer legge il campionamento solo dall'indirizzo (rate=192000, anche 192k): qui lo sceglie la tendina
    inline QRegularExpression const& rateToken ()
    {
      static QRegularExpression const re {QStringLiteral ("[\\s,;&?]*\\brate=([0-9.]*)([km]?)[^\\s,;&?]*"), QRegularExpression::CaseInsensitiveOption};
      return re;
    }

    // «File o DLL» come lo vuole il motore
    inline QString deviceFor (QString const& backend, QString device, int rate)
    {
      if (backend == QLatin1String ("spyserver"))
        device = (device.remove (rateToken ()) + QStringLiteral (" rate=%1").arg (rate)).trimmed ();
      return device;
    }
  }
}

#endif

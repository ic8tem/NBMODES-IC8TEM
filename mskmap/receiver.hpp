// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef NBM_MSKMAP_RECEIVER_HPP
#define NBM_MSKMAP_RECEIVER_HPP
// IC8TEM-Claude (29/12, voce 820): dai pacchetti Linrad a 96 kHz (Audio/NbmIqOut.hpp: NBMODES, nbmodes --iq-source o Linrad)
// alle decodifiche. Due thread: uno svuota la porta e non aspetta mai, uno decodifica, a priorita' bassa. Se il PC non ce la fa
// si lasciano prima le medie lunghe e solo dopo si perdono blocchi, e lo si dice.
#include <QMetaType>
#include <QMutex>
#include <QString>
#include <QThread>
#include <QVector>
#include <QWaitCondition>
#include <atomic>
#include <complex>
#include <cstdint>
#include <deque>
#include <vector>
#include "mskmap/engine.hpp"

namespace nbm
{
  namespace mskmap
  {
    double constexpr Rate = 96000.0;
    double constexpr HalfBand = 44000.0;       // il flusso e' pulito fin qui
    double constexpr Audio = 1500.0;           // la frequenza scritta e' quella della radio: il segnale sta 1500 Hz sopra

    // I campioni di un pacchetto, tolti coniugato e segno alternato. receive: LinradPolarization::Receive, per quelli a due canali
    struct Unpacked {std::vector<std::complex<float>> samples; double centerMHz {0}; std::uint16_t block {0}; bool ok {false};};
    Unpacked unpack (char const * bytes, int size, int receive);

    struct Line                                // una riga della finestra; la stessa id torna quando il ping si allunga
    {
      int id {0};
      qint64 utcMs {0};
      double mhz {0};                          // centro del segnale meno 1500 Hz: radio piu' DF (qsylink::dialFor e dfOf)
      int db {0}, ms {0}, frames {1};
      QString message;
    };
    struct State {bool receiving {false}, silent {false}, slow {false}; double centerMHz {0}; int load {0}; qint64 lostBlocks {0}, lostPackets {0};};

    // I canali da cercare, in Hz dal centro del ricevitore, per i segnali da low a high. Ognuno sta su «radio al kHz intero + 1500 Hz»: un
    // segnale senza Doppler ne occupa il mezzo, e i 500 Hz di tolleranza, il massimo di F Tol in MSK144, valgono uguali ai due lati
    struct Channels {double low, high;};
    Channels channelsFor (double centerMHz, double low, double high);

    class Decoder final : public QThread
    {
      Q_OBJECT
    public:
      static int constexpr Columns = 880;      // righe dello spettro: 100 Hz l'una

      explicit Decoder (QObject * parent = nullptr);
      ~Decoder () override;
      // tratto da decodificare, scarti in Hz dal centro (frequenze della radio)
      void setRange (double low, double high);
      // dal thread della porta: campioni in fila, quelli persi gia' messi a zero; utcMs = adesso, istante dell'ultimo
      void push (std::vector<std::complex<float>> const&, double centerMHz, qint64 utcMs, qint64 lostPackets);
      double waiting ();                       // secondi in coda
      void stop ();

      Q_SIGNAL void decoded (nbm::mskmap::Line line, bool isNew);
      Q_SIGNAL void spectrum (QVector<float> power, double centerMHz);
      Q_SIGNAL void state (nbm::mskmap::State state);

    protected:
      void run () override;

    private:
      QMutex mutex_;
      QWaitCondition more_;
      std::deque<std::complex<float>> queue_;
      double center_ {0}, low_ {-HalfBand - Audio}, high_ {HalfBand - Audio};
      qint64 endMs_ {0}, lostPackets_ {0}, skipped_ {0};
      bool stop_ {false}, changed_ {true}, jumped_ {false};
    };

    class Port final : public QThread
    {
      Q_OBJECT
    public:
      Port (int port, bool onlyHere, Decoder *, QObject * parent = nullptr);
      ~Port () override;
      Q_SIGNAL void failed (QString text);

    protected:
      void run () override;

    private:
      int port_;
      bool onlyHere_;
      Decoder * decoder_;
      std::atomic<bool> stop_ {false};
    };
  }
}

Q_DECLARE_METATYPE (nbm::mskmap::Line)
Q_DECLARE_METATYPE (nbm::mskmap::State)

#endif

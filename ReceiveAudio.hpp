#ifndef RECEIVE_AUDIO_HPP
#define RECEIVE_AUDIO_HPP

#include "NbmLazyAlloc.hpp"
#include "NbmSatDoppler.hpp"
#include "widgets/NbmClockFix.hpp"
#include "commons.h"
#include "DecDataMutex.hpp"
#include <QMetaType>
#include <QMutexLocker>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <memory>
#include <vector>

struct ReceiveAudioSourceState
{
  quint64 epoch = 0;
  int frames = 0;
};

struct ReceiveAudioBlock
{
  quint64 epoch;
  int start;
  int periodFrames;
  std::vector<short> samples;
  std::shared_ptr<ReceiveAudioSourceState const> source;
  // IC8TEM-Claude (9/12, voce 55): il periodo e' cominciato al cambio di periodo dell'orologio
  // (non a meta' periodo dopo Monitor, cambio di modo o di scheda): solo cosi' i suoi campioni
  // sono al loro posto e, se ne mancano pochi in coda, si puo' decodificarlo lo stesso.
  bool periodAligned = false;
  int end () const { return start + int (samples.size ()); }
  int sourceFrames () const { return source ? source->frames : 0; }
};
using ReceiveAudio = std::shared_ptr<ReceiveAudioBlock const>;
Q_DECLARE_METATYPE (ReceiveAudio)

inline std::atomic<quint64>& receiveAudioEpochCounter ()
{
  static std::atomic<quint64> counter {0};
  return counter;
}

// IC8TEM-Claude (11/12, voce 180 = T1 #14, piano T1 secondo giro): il produttore usa solo l'audio (d2) e il
// numero di campioni (params.kin). Prima teneva un dec_data_t intero: ss e savg (5,0 MB) prenotati per niente,
// per ogni sorgente (scheda audio e TCI). Stessi nomi dei campi, cosi' Detector e TCITransceiver non cambiano.
// voce 481 A9: area solo riservata e impegnata al primo uso (NbmLazyAlloc.hpp): mai direttamente a un'API di sistema
struct ReceiveAudioStaging
{
  short int d2[NTMAX*RX_SAMPLE_RATE];
  struct { int kin; } params;
};

// Producer methods are called under dec_data_mutex. Each receive backend owns
// independent staging storage; queued blocks retain source freshness state.
class ReceiveAudioProducer
{
public:
  ReceiveAudioProducer ()
    : data_ {nbm::lazy_zero_new<ReceiveAudioStaging> ()}
    , source_ {std::make_shared<ReceiveAudioSourceState> ()}
  {
  }

  ReceiveAudioStaging& data () { return *data_; }
  int frames () const { return source_->frames; }
  int capturedEnd () const { return capturedEnd_; }

  void setFrames (int frames)
  {
    data_->params.kin = frames;
    source_->frames = frames;
    if (frames > dirtyEnd_) dirtyEnd_ = frames;
  }

  void reset (double period, bool periodAligned = false)
  {
    periodAligned_ = periodAligned;
    source_->epoch = receiveAudioEpochCounter ().fetch_add (1) + 1;
    capturedEnd_ = 0;
    auto const capacity = sizeof data_->d2 / sizeof data_->d2[0];
    auto const periodFrames = static_cast<std::size_t> (
      std::ceil (period * RX_SAMPLE_RATE));
    // NBMODES-IC8TEM (T1, 30/11): le pagine mai scritte sono gia' a zero (memoria su richiesta):
    // si azzera solo fin dove l'audio e' arrivato. Prima il Detector nasceva con il periodo massimo
    // (1800 s) e il primo azzeramento rendeva residenti tutti i 43 MB del buffer.
    auto const toClear = std::min ({capacity, periodFrames, static_cast<std::size_t> (dirtyEnd_)});
    std::fill_n (data_->d2, toClear, qint16 {0});
    if (periodFrames >= static_cast<std::size_t> (dirtyEnd_)) dirtyEnd_ = 0;
    setFrames (0);
  }

  ReceiveAudio capture (int end, double period)
  {
    static int const registered = qRegisterMetaType<ReceiveAudio> ("ReceiveAudio");
    (void) registered;
    auto block = std::make_shared<ReceiveAudioBlock> ();
    block->epoch = source_->epoch;
    block->start = capturedEnd_;
    block->periodFrames = std::min (NTMAX * RX_SAMPLE_RATE,
                                    int (period * RX_SAMPLE_RATE));
    block->samples.assign (data_->d2 + capturedEnd_, data_->d2 + end);
    // IC8TEM-Claude (22/12, voce 660, IC8TEM: «puoi applicare anche il doppler per il passaggio»): su RS-44 l'audio segue il
    // Doppler dentro il periodo, dove il dial resta fermo. Da qui passano scheda audio, SDR e TCI, non i file WAV
    doppler_.follow (nbm::satdop::audioRamp (), block->samples, nbm::clockfix::nowMs ());
    block->source = source_;
    block->periodAligned = periodAligned_;
    capturedEnd_ = end;
    return block;
  }

private:
  std::unique_ptr<ReceiveAudioStaging, nbm::LazyDelete<ReceiveAudioStaging>> data_;
  std::shared_ptr<ReceiveAudioSourceState> source_;
  int capturedEnd_ = 0;
  int dirtyEnd_ = 0;     // fin dove d2 puo' contenere audio vecchio
  bool periodAligned_ = false;   // voce 55: periodo nato al cambio di periodo dell'orologio
  nbm::satdop::AudioShifter doppler_;   // voce 660
};

// GUI-owned assembly. Reject obsolete periods (their timestamps and settings
// need no longer describe current operation), gaps and duplicate delivery.
// DSP may mutate the accepted buffer without affecting producer storage.
class ReceiveAudioConsumer
{
public:
  bool accept (ReceiveAudio const& block, dec_data_t& target)
  {
    {
      QMutexLocker lock {&dec_data_mutex ()};
      if (!block || !block->source || block->epoch != block->source->epoch
          || block->epoch <= invalidThrough_) return false;
    }
    if (block->samples.empty () || block->start < 0 || block->end () > NTMAX * RX_SAMPLE_RATE
        || block->periodFrames < 0 || block->periodFrames > NTMAX * RX_SAMPLE_RATE)
      return false;
    if (block->epoch != epoch_)
      {
        if (block->epoch < epoch_ || block->start != 0) return false;
        auto const clearFrames = std::min (NTMAX * RX_SAMPLE_RATE,
          std::max ({periodFrames_, block->periodFrames, target.params.kin}));
        // voce 481 A9: stessi zeri di prima, ma le pagine mai impegnate non si toccano (sono gia' a zero): dopo un
        // periodo lungo o un primo blocco con 1800 s non si impegnano 43 MB per scriverci zeri
        nbm::lazy_zero (target.d2, std::size_t (clearFrames) * sizeof target.d2[0]);
        periodFrames_ = block->periodFrames;
        target.params.kin = 0;
        epoch_ = block->epoch;
      }
    if (block->start != target.params.kin) return false;
    std::copy (block->samples.begin (), block->samples.end (), target.d2 + block->start);
    target.params.kin = block->end ();
    return true;
  }
  void invalidate ()
  {
    QMutexLocker lock {&dec_data_mutex ()};
    invalidThrough_ = receiveAudioEpochCounter ().load ();
    epoch_ = 0;
  }
  quint64 epoch () const { return epoch_; }
private:
  quint64 epoch_ = 0;
  quint64 invalidThrough_ = 0;
  int periodFrames_ = 0;
};
#endif

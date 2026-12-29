// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (S1): motore SDRplay. L'API SDRplay 3.x NON e' inclusa nell'installer: si installa
// dal sito SDRplay (https://www.sdrplay.com/api/) e qui viene caricata a runtime. Le strutture
// sotto riportano solo la disposizione dei campi usati, come da specifica pubblica dell'API 3.15
// (sdrplay_api_DeviceT, ..._RxChannelParamsT fino a ctrlParams.agc).
//
// Tutto quello che c'e' qui gira nel thread di WorkerBackend (voce 707), fuorche' stream (), pairStream () ed event (), del thread
// dell'API.
//
// IC8TEM-Claude (29/12, voce 813, IC8TEM: «voglio implementare quanti più sdr in map65 e qmap» e «l'assegnazione della
// polarizzazione»): con dualPol un RSPduo da' i suoi due sintonizzatori insieme, sullo stesso orologio (Dual Tuner): un'antenna a
// croce ha una polarizzazione per ingresso. Config "device" = numero di serie (vuoto = il primo), e le regolazioni IqControl.
#include "Audio/NbmSdrInput.hpp"
#include "Audio/NbmSdrWorker.hpp"

#include <QCoreApplication>
#include <QLibrary>
#include <QRegularExpression>
#include <QStringList>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <functional>
#include <memory>
#include <mutex>
#include <vector>
#if defined (_WIN32)
#if !defined (NOMINMAX)
#define NOMINMAX
#endif
#include <windows.h>
#endif
#include "Logger.hpp"
#include "qt_helpers.hpp"

namespace nbm
{
  namespace
  {
    namespace sp
    {
      using Handle = void *;
      enum {Success = 0};
      enum {Tuner_A = 1, Tuner_Both = 3};
      enum {RspDuoMode_Single_Tuner = 1, RspDuoMode_Dual_Tuner = 2};
      enum {Rsp1 = 1, Rsp2 = 2, RspDuo = 3, RspDx = 4, Rsp1B = 6, RspDxR2 = 7, Rsp1A = 255};   // hwVer
      enum {If_1_620 = 1620};
      enum {Update_Dev_Fs = 0x00000001, Update_Tuner_Gr = 0x00008000, Update_Tuner_Frf = 0x00020000,
            Update_Ctrl_Agc = 0x01000000, Update_Rsp2_AmPort = 0x00000100, Update_Rsp2_Antenna = 0x00000200,
            Update_RspDuo_AmPort = 0x10000000};
      enum {Update_Ext1_RspDx_Antenna = 0x00000004};
      enum {Event_DeviceRemoved = 2, Event_DeviceFailure = 4};           // sdrplay_api_EventT; il secondo c'e' dalla 3.15
      struct DeviceT
      {
        char SerNo[64];
        unsigned char hwVer;
        int tuner;
        int rspDuoMode;
        unsigned char valid;
        double rspDuoSampleFreq;
        Handle dev;
      };
      struct FsFreqT {double fsHz; unsigned char syncUpdate; unsigned char reCal;};
      struct SyncUpdateT {unsigned int sampleNum, period;};
      struct ResetFlagsT {unsigned char gain, rf, fs;};
      struct Rsp1aParamsT {unsigned char rfNotch, dabNotch;};
      struct Rsp2ParamsT {unsigned char extRef;};
      struct RspDuoParamsT {int extRef;};
      struct RspDxParamsT {unsigned char hdr, biasT; int antennaSel; unsigned char rfNotch, dabNotch;};
      struct DevParamsT
      {
        double ppm;
        FsFreqT fsFreq;
        SyncUpdateT syncUpdate;
        ResetFlagsT resetFlags;
        int mode;
        unsigned int samplesPerPkt;
        Rsp1aParamsT rsp1a;
        Rsp2ParamsT rsp2;
        RspDuoParamsT rspDuo;
        RspDxParamsT rspDx;
      };
      struct GainValuesT {float curr, max, min;};
      struct GainT {int gRdB; unsigned char LNAstate; unsigned char syncUpdate; int minGr; GainValuesT gainVals;};
      struct RfFreqT {double rfHz; unsigned char syncUpdate;};
      struct DcOffsetTunerT {unsigned char dcCal; unsigned char speedUp; int trackTime; int refreshRateTime;};
      struct TunerParamsT {int bwType; int ifType; int loMode; GainT gain; RfFreqT rfFreq; DcOffsetTunerT dcOffsetTuner;};
      struct DcOffsetT {unsigned char DCenable; unsigned char IQenable;};
      struct DecimationT {unsigned char enable; unsigned char decimationFactor; unsigned char wideBandSignal;};
      struct AgcT {int enable; int setPoint_dBfs; unsigned short attack_ms, decay_ms, decay_delay_ms, decay_threshold_dB; int syncUpdate;};
      struct ControlParamsT {DcOffsetT dcOffset; DecimationT decimation; AgcT agc; int adsbMode;};
      struct Rsp1aTunerT {unsigned char biasT;};
      struct Rsp2TunerT {unsigned char biasT; int amPortSel, antennaSel; unsigned char rfNotch;};     // porta AM 1 = Hi-Z; antenne 5 e 6
      struct RspDuoTunerT {unsigned char biasT; int tuner1AmPortSel; unsigned char amNotch, rfNotch, dabNotch;};   // 1 = Hi-Z
      struct RxChannelHead                                              // inizio di ..._RxChannelParamsT
      {
        TunerParamsT tunerParams;
        ControlParamsT ctrlParams;
        Rsp1aTunerT rsp1aTuner;
        Rsp2TunerT rsp2Tuner;
        RspDuoTunerT rspDuoTuner;
      };
      struct DeviceParamsT {DevParamsT * devParams; RxChannelHead * rxChannelA; RxChannelHead * rxChannelB;};
      struct StreamCbParamsT {unsigned int firstSampleNum; int grChanged, rfChanged, fsChanged; unsigned int numSamples;};
      using StreamCb = void (*) (short *, short *, StreamCbParamsT *, unsigned int, unsigned int, void *);
      using EventCb = void (*) (int, int, void *, void *);
      struct CallbackFnsT {StreamCb StreamACbFn; StreamCb StreamBCbFn; EventCb EventCbFn;};
    }

    // IC8TEM-Claude (29/12, voce 813): i due flussi dell'RSPduo arrivano in chiamate separate, e fra le due polarizzazioni conta
    // la fase: un solo campione di sfasamento a 45 kHz dal centro la gira di 65-130 gradi. Ogni campione va quindi al posto che
    // gli da' firstSampleNum, e si consegna solo quello che c'e' gia' in tutti e due i canali. Un buco in un canale solo diventa
    // silenzio li', senza spostare l'altro. Un canale fermo non trattiene l'altro piu' di size_ campioni.
    class PairQueue
    {
    public:
      std::function<void (std::complex<float> const *, std::complex<float> const *, int)> out;
      std::function<void ()> onApart;            // i due conteggi non si incontrano (una volta sola)

      void start (double rate, int decimation)
      {
        size_ = 8192;
        while (size_ < rate / 16) size_ *= 2;    // almeno 60 ms
        decimation_ = decimation;
        unit_ = decimation > 1 ? 0 : 1;
        rate_ = rate;
        for (auto& c : ch_)
          {
            c = Channel {};
            c.ring.assign (size_t (size_), {});
          }
        out_ = 0;
        haveRef_ = apart_ = false;
      }

      qint64 lost (int channel) const {return ch_[channel].lost;}
      qint64 restarts () const {return restarts_;}

      void feed (int which, quint32 first, short const * xi, short const * xq, int n)
      {
        if (n <= 0) return;
        std::lock_guard<std::mutex> lock {mutex_};
        auto& c = ch_[which];
        auto& other = ch_[1 - which];
        // il conteggio va coi campioni consegnati o con quelli prima della decimazione? La specifica non lo dice: lo dicono i
        // primi due blocchi di fila
        if (!unit_)
          {
            quint32 const step = first - c.rawPrev;
            if (c.nPrev && step == quint32 (c.nPrev)) unit_ = 1;
            else if (c.nPrev && step == quint32 (c.nPrev) * quint32 (decimation_)) unit_ = decimation_;
            c.rawPrev = first;
            c.nPrev = n;
            if (!unit_) return;
          }
        qint64 pos = position (first);
        if (c.started)
          {
            // Indietro, o avanti piu' di quello che si tiene mentre l'altro non c'e' arrivato: il conteggio e' ripartito. Finche'
            // non riparte anche l'altro, i blocchi vecchi che gli restano da consegnare non c'entrano
            qint32 const step = qint32 (first - c.rawNext);
            bool const behind = c.epoch < other.epoch;
            if (step < 0 || (step > size_ * unit_ && (behind || !other.started || pos < c.end || pos > other.end + size_)))
              {
                if (behind) {c.epoch = other.epoch; c.end = out_;}
                else
                  {
                    ++c.epoch;
                    ++restarts_;
                    begin (c, first, &pos);
                    other.end = out_;
                  }
              }
          }
        else if (!haveRef_) begin (c, first, &pos);
        else c.end = out_;
        c.started = true;
        c.rawNext = first + quint32 (n) * quint32 (unit_);
        if (c.epoch < other.epoch)
          {
            if (other.end - epochStart_ < size_) return;      // non riparte: era un salto dell'altro solo
            c.epoch = other.epoch;
            c.end = std::max (c.end, out_);
          }
        if (pos + n < out_ - size_ || pos > std::max (c.end, other.end) + size_)
          {
            // non c'entra con l'altro: mai abbinarli a caso
            away_ += n;
            if (!apart_ && away_ > rate_ * 2)
              {
                apart_ = true;
                if (onApart) onApart ();
              }
            return;
          }
        away_ = 0;
        refRaw_ = first;
        refPos_ = pos;
        int skip = 0;
        if (pos < c.end) skip = int (std::min<qint64> (n, c.end - pos));     // gia' dato per perso
        else if (pos > c.end)
          {
            if (c.end > epochStart_) c.lost += pos - c.end;
            write (which, nullptr, nullptr, pos - c.end);
          }
        write (which, xi + skip, xq + skip, n - skip);
      }

    private:
      struct Channel
      {
        std::vector<std::complex<float>> ring;
        qint64 end {0};                          // fin dove c'e' (posizione del prossimo campione)
        qint64 lost {0};
        quint64 epoch {0};                       // quante volte e' ripartito il suo conteggio
        quint32 rawNext {0}, rawPrev {0};
        int nPrev {0};
        bool started {false};
      };

      // 32 bit che girano: sempre rispetto all'ultimo blocco buono
      qint64 position (quint32 first) const {return refPos_ + qint32 (first - refRaw_) / std::max (1, unit_);}

      void begin (Channel& c, quint32 first, qint64 * pos)
      {
        haveRef_ = true;
        refRaw_ = first;
        *pos = refPos_ = out_ = epochStart_ = c.end = std::max (ch_[0].end, ch_[1].end);
      }

      // xi nullo = silenzio
      void write (int which, short const * xi, short const * xq, qint64 n)
      {
        auto& c = ch_[which];
        auto& other = ch_[1 - which];
        for (qint64 done = 0; done < n;)
          {
            qint64 const at = c.end & (size_ - 1);
            int const k = int (std::min ({n - done, size_ - at, size_ / 4}));
            qint64 const room = c.end + k - size_;            // da qui in giu' si deve essere gia' consegnato
            if (room > out_ && other.end < room)
              {
                other.lost += room - other.end;
                while (other.end < room) other.ring[size_t (other.end++ & (size_ - 1))] = {};
                deliver ();
              }
            for (int i = 0; i < k; ++i)
              c.ring[size_t (at + i)] = xi ? std::complex<float> {xi[done + i] / 32768.f, xq[done + i] / 32768.f} : std::complex<float> {};
            c.end += k;
            done += k;
            deliver ();
          }
      }

      void deliver ()
      {
        qint64 const to = std::min (ch_[0].end, ch_[1].end);
        while (out_ < to)
          {
            qint64 const at = out_ & (size_ - 1);
            int const k = int (std::min (to - out_, size_ - at));
            if (out) out (&ch_[0].ring[size_t (at)], &ch_[1].ring[size_t (at)], k);
            out_ += k;
          }
      }

      std::mutex mutex_;                         // non e' scritto che le due chiamate vengano dallo stesso thread
      Channel ch_[2];
      qint64 size_ {8192};                       // potenza di 2
      qint64 out_ {0}, refPos_ {0}, epochStart_ {0}, restarts_ {0}, away_ {0};
      quint32 refRaw_ {0};
      double rate_ {0};
      int decimation_ {1}, unit_ {0};
      bool haveRef_ {false}, apart_ {false};
    };

    class SdrplayBackend final : public IqBackend
    {
    public:
      ~SdrplayBackend () override {close ();}
      QString name () const override {return "sdrplay";}
      double sampleRate () const override {return rate_;}
      double centerHz () const override {return center_;}
      bool stopped () const override {return gone_;}
      int channels () const override {return dual_ ? 2 : 1;}

      // campionamento: fs tra 2 e 10 MHz decimato a potenza di 2 fino a circa la frequenza chiesta
      struct Rate
      {
        double fs;
        int decim;
        double out () const {return fs / decim;}
      };
      static Rate rateFor (QVariantMap const& config)
      {
        double const want = std::max (62500.0, config.value ("rate", 192000).toDouble ());
        int decim = 1;
        // voce 813, Dual Tuner: coi convertitori a 6 MHz e la IF a 1620 kHz l'API consegna 2 MS/s per canale, da decimare
        if (config.value ("dualPol").toBool ())
          {
            while (decim < 32 && want * decim * 2 <= 2.0e6) decim *= 2;
            return {2.0e6, decim};
          }
        while (decim < 32 && want * decim * 2 <= 10.0e6 && want * decim < 2.0e6) decim *= 2;
        return {std::max (want * decim, 2.0e6), decim};
      }

      bool open (QVariantMap const& config, QString * error) override
      {
        // IC8TEM-Claude (16/12, voce 381 seguito, IC8TEM: «fai partire altre sessioni che sono ferme»): messaggi d'errore del
        // motore in inglese con la traduzione italiana (prima solo italiano anche con l'interfaccia in inglese); si vedono nel
        // riquadro «Errore della sorgente SDR» (voce 381)
        auto fail = [&] (QString const& e) {
            if (error) *error = e;
            close ();                    // anche il ricevitore gia' preso: rilasciarlo dopo voleva dire chiamare una DLL scaricata
            return false;
          };
        if (!loadLibrary ())
          return fail (QCoreApplication::translate ("nbm::SdrAudioInput", "SDRplay API not found: install it from https://www.sdrplay.com/api/ (it is not included in NBMODES)"));
        if (open_ () != sp::Success) return fail (QCoreApplication::translate ("nbm::SdrAudioInput", "sdrplay_api_Open: the SDRplay service is not running"));
        apiOpen_ = true;
        float ver = 0;
        apiVersion_ (&ver);
        if (ver < 3.0f) return fail (QCoreApplication::translate ("nbm::SdrAudioInput", "SDRplay API version %1 is too old (3.x needed)").arg (ver));
        lock_ ();
        sp::DeviceT devs[16] {};
        unsigned int n = 0;
        getDevices_ (devs, &n, 16);
        if (!n) {unlock_ (); return fail (QCoreApplication::translate ("nbm::SdrAudioInput", "no RSP connected"));}
        // voce 813: il ricevitore scelto dall'operatore, o il primo. Per due polarizzazioni il primo RSPduo
        dual_ = config.value ("dualPol").toBool ();
        auto const serial = serialFrom (config.value ("device").toString ());
        unsigned int chosen = 0;
        if (!serial.isEmpty ())
          {
            QStringList found;
            for (chosen = 0; chosen < n && serialOf (devs[chosen]).compare (serial, Qt::CaseInsensitive); ++chosen) found << serialOf (devs[chosen]);
            if (chosen == n)
              {
                unlock_ ();
                return fail (QCoreApplication::translate ("nbm::SdrAudioInput", "SDRplay receiver with serial number %1 not found (connected: %2)").arg (serial, found.join (", ")));
              }
          }
        else if (dual_)
          for (unsigned int i = 0; i < n; ++i)
            if (devs[i].hwVer == sp::RspDuo) {chosen = i; break;}
        dev_ = devs[chosen];
        if (dual_ && dev_.hwVer != sp::RspDuo)
          {
            unlock_ ();
            return fail (QCoreApplication::translate ("nbm::SdrAudioInput", "two polarizations need an RSPduo: this SDRplay receiver has only one tuner"));
          }
        if (dual_ && (dev_.tuner != sp::Tuner_Both || !(dev_.rspDuoMode & sp::RspDuoMode_Dual_Tuner)))   // meta' ce l'ha un altro
          {
            unlock_ ();
            return fail (QCoreApplication::translate ("nbm::SdrAudioInput", "RSP busy with another program"));
          }
        if (dual_) {dev_.tuner = sp::Tuner_Both; dev_.rspDuoMode = sp::RspDuoMode_Dual_Tuner; dev_.rspDuoSampleFreq = DuoFs;}
        else if (dev_.hwVer == 3) {dev_.tuner = sp::Tuner_A; dev_.rspDuoMode = sp::RspDuoMode_Single_Tuner;}
        if (select_ (&dev_) != sp::Success) {unlock_ (); return fail (QCoreApplication::translate ("nbm::SdrAudioInput", "RSP busy with another program"));}
        unlock_ ();
        selected_ = true;
        sp::DeviceParamsT * p = nullptr;
        if (getParams_ (dev_.dev, &p) != sp::Success || !p || !p->devParams || !p->rxChannelA || (dual_ && !p->rxChannelB))
          return fail (QCoreApplication::translate ("nbm::SdrAudioInput", "sdrplay_api_GetDeviceParams failed"));
        auto const rate = rateFor (config);
        p->devParams->fsFreq.fsHz = dual_ ? DuoFs : rate.fs;
        double const out = rate.out ();
        center_ = config.value ("centerHz").toDouble ();
        rx_ = p->rxChannelA;
        rxB_ = dual_ ? p->rxChannelB : nullptr;
        devParams_ = p->devParams;
        gRdB_ = config.value ("sdrplayGr", 40).toInt ();
        lna_ = config.value ("sdrplayLna", 2).toInt ();
        agc_ = config.value ("sdrplayAgc", false).toBool ();
        ant_ = antennaNow ();
        int const lnaBefore = lna_;
        auto const saved = config.value ("controls").toMap ();        // voce 813: quelle scelte nella finestra vincono
        for (auto const& c : controlList ())
          {
            int const option = optionOf (c, saved.value (c.id).toString ());
            if (option >= 0) choose (c.id, option);
          }
        for (auto * const channel : {rx_, rxB_})
          {
            if (!channel) continue;
            auto& rx = *channel;
            rx.tunerParams.bwType = out <= 300e3 ? 200 : out <= 600e3 ? 300 : out <= 1536e3 ? 600 : 1536;
            rx.tunerParams.ifType = dual_ ? sp::If_1_620 : 0;           // IF zero, che il Dual Tuner non ha
            rx.tunerParams.rfFreq.rfHz = center_;
            rx.ctrlParams.decimation.enable = rate.decim > 1;
            rx.ctrlParams.decimation.decimationFactor = (unsigned char) rate.decim;
            // IC8TEM-Claude (22/12, voce 565, IC8TEM: «sdrplay, le extio, ic7610 per uso di map65 e qmap»): con la IF zero la banda
            // serve tutta (MAP65 e QMAP usano 90 dei 192 kHz, da un lato del centro): 1 come fa SoapySDRPlay3 con la IF zero.
            // Voce 813: anche in Dual Tuner, dove di banda ce n'e' ancora meno (125 kS/s): 0 sarebbe la media dei campioni
            rx.ctrlParams.decimation.wideBandSignal = 1;
            rx.ctrlParams.dcOffset.DCenable = 1;
            rx.ctrlParams.dcOffset.IQenable = 1;
          }
        putGain ();
        putAgc ();
        rate_ = out;
        if (dual_)
          {
            pairs_.out = [this] (std::complex<float> const * a, std::complex<float> const * b, int n) {if (onPair) onPair (a, b, n);};
            pairs_.onApart = [this] {
                LOG_ERROR ("SDRplay: i due canali dell'RSPduo non hanno lo stesso conteggio dei campioni");
                if (onWarning) onWarning (QCoreApplication::translate ("nbm::SdrAudioInput", "the two channels of the RSPduo are not aligned: reopen the SDR source"));
              };
            pairs_.start (out, rate.decim);
          }
        sp::CallbackFnsT cb {dual_ ? &SdrplayBackend::pairStream<0> : &SdrplayBackend::stream,
                             dual_ ? &SdrplayBackend::pairStream<1> : nullptr, &SdrplayBackend::event};
        bool started = init_ (dev_.dev, &cb, this) == sp::Success;
        // voce 813: gli stadi dell'LNA permessi cambiano con la banda, e con quello salvato per un'altra l'API non parte
        if (!started && lna_ != lnaBefore)
          {
            LOG_WARN ("SDRplay: non parte con LNA " << lna_ << ", si riprova con " << lnaBefore);
            lna_ = lnaBefore;
            putGain ();
            started = init_ (dev_.dev, &cb, this) == sp::Success;
          }
        if (!started) return fail (QCoreApplication::translate ("nbm::SdrAudioInput", "sdrplay_api_Init: stream not started"));
        running_ = true;
        LOG_INFO ("SDRplay: API " << ver << ", RSP hwVer " << int (dev_.hwVer) << " (" << dev_.SerNo << "), fs "
                  << rate.fs << " / " << rate.decim << " = " << out << " S/s, centro " << center_ << " Hz"
                  << (dual_ ? ", due canali (Dual Tuner)" : ""));
        if (onControls) onControls (controlList ());
        return true;
      }

      void close () override
      {
        if (running_)
          {
            uninit_ (dev_.dev);
            running_ = false;
            if (dual_) LOG_INFO ("SDRplay: campioni persi " << pairs_.lost (0) << " (A) e " << pairs_.lost (1) << " (B), ripartenze " << pairs_.restarts ());
          }
        rx_ = rxB_ = nullptr;
        devParams_ = nullptr;
        if (selected_) {lock_ (); release_ (&dev_); unlock_ (); selected_ = false;}
        if (apiOpen_) {close_ (); apiOpen_ = false;}
        lib_.unload ();
      }

      bool setCenterHz (double hz) override
      {
        if (!running_ || !rx_) return false;
        // voce 813: i due sintonizzatori con una chiamata sola, cosi' restano sulla stessa frequenza; un rifiuto li lascia dov'erano
        rx_->tunerParams.rfFreq.rfHz = hz;
        if (rxB_) rxB_->tunerParams.rfFreq.rfHz = hz;
        if (update_ (dev_.dev, tuners (), sp::Update_Tuner_Frf, 0) != sp::Success)
          {
            rx_->tunerParams.rfFreq.rfHz = center_;
            if (rxB_) rxB_->tunerParams.rfFreq.rfHz = center_;
            return false;
          }
        center_ = hz;
        return true;
      }

      // IC8TEM-Claude (29/12, voce 813, IC8TEM: «voglio implementare quanti più sdr in map65 e qmap»): una regolazione dalla
      // finestra. L'API puo' rifiutarla (gli stadi dell'LNA cambiano con la banda): si torna al valore vero e lo si dice
      void setControl (QString const& id, int option) override
      {
        if (!running_ || !rx_) return;
        auto const list = controlList ();
        for (auto const& c : list)
          {
            if (c.id != id || option < 0 || option >= c.options.size ()) continue;
            int const reason = choose (id, option);
            bool const dx = id == "ant" && isDx ();
            if (update_ (dev_.dev, tuners (), dx ? 0 : reason, dx ? reason : 0) != sp::Success)
              {
                LOG_WARN ("SDRplay: " << id << " = " << c.options[option] << " rifiutato");
                if (c.current >= 0) choose (id, c.current);
                else if (id == "ant") ant_ = -1;
              }
          }
        if (onControls) onControls (controlList ());
      }

    private:
      static double constexpr DuoFs = 6.0e6;             // l'altra, 8 MHz, e' per il modo Master
      static int constexpr MinGr = 20, MaxGr = 59;

      int tuners () const {return dual_ ? sp::Tuner_Both : sp::Tuner_A;}
      bool isDx () const {return dev_.hwVer == sp::RspDx || dev_.hwVer == sp::RspDxR2;}

      static QString serialOf (sp::DeviceT const& d) {return QString::fromLatin1 (d.SerNo, int (qstrnlen (d.SerNo, sizeof d.SerNo)));}

      // Nello stesso campo un'altra sorgente puo' aver lasciato un file, una scheda audio o un indirizzo: un numero di serie e'
      // di sole lettere e cifre
      static QString serialFrom (QString const& device)
      {
        auto const t = device.trimmed ();
        static QRegularExpression const serial {"^(?=.*[0-9])[0-9A-Za-z]{4,63}$"};
        return serial.match (t).hasMatch () ? t : QString {};
      }

      int lnaStates () const
      {
        switch (dev_.hwVer)
          {
          case sp::Rsp1: return 4;
          case sp::Rsp2: return 9;
          case sp::RspDuo: case sp::Rsp1A: case sp::Rsp1B: return 10;
          case sp::RspDx: case sp::RspDxR2: return 28;
          default: return 0;                               // un modello nuovo: non si sa
          }
      }

      QStringList antennas () const
      {
        if (dev_.hwVer == sp::Rsp2) return {QCoreApplication::translate ("nbm::SdrAudioInput", "Antenna A"), QCoreApplication::translate ("nbm::SdrAudioInput", "Antenna B"), "Hi-Z"};
        if (isDx ()) return {QCoreApplication::translate ("nbm::SdrAudioInput", "Antenna A"), QCoreApplication::translate ("nbm::SdrAudioInput", "Antenna B"), QCoreApplication::translate ("nbm::SdrAudioInput", "Antenna C")};
        if (dev_.hwVer == sp::RspDuo && !dual_) return {QCoreApplication::translate ("nbm::SdrAudioInput", "Tuner 1, 50 ohm"), QCoreApplication::translate ("nbm::SdrAudioInput", "Tuner 1, Hi-Z")};
        return {};
      }

      int antennaNow () const
      {
        if (dev_.hwVer == sp::Rsp2)
          return rx_->rsp2Tuner.amPortSel == 1 ? 2 : rx_->rsp2Tuner.antennaSel == 6 ? 1 : rx_->rsp2Tuner.antennaSel == 5 ? 0 : -1;
        if (isDx ()) return devParams_->rspDx.antennaSel >= 0 && devParams_->rspDx.antennaSel < 3 ? devParams_->rspDx.antennaSel : -1;
        if (dev_.hwVer == sp::RspDuo) return rx_->rspDuoTuner.tuner1AmPortSel == 1;
        return -1;
      }

      // I numeri che si leggono non cambiano con la lingua: si salva il testo
      IqControls controlList () const
      {
        IqControls list;
        IqControl gain {"gain", QCoreApplication::translate ("nbm::SdrAudioInput", "IF gain reduction"), {}, gRdB_ >= MinGr && gRdB_ <= MaxGr ? gRdB_ - MinGr : -1};
        for (int i = MinGr; i <= MaxGr; ++i) gain.options << QString {"%1 dB"}.arg (i);
        list << gain;
        if (int const n = lnaStates ())
          {
            IqControl lna {"lna", QCoreApplication::translate ("nbm::SdrAudioInput", "LNA gain reduction step (0 = most gain)"), {}, lna_ >= 0 && lna_ < n ? lna_ : -1};
            for (int i = 0; i < n; ++i) lna.options << QString::number (i);
            list << lna;
          }
        list << IqControl {"agc", QCoreApplication::translate ("nbm::SdrAudioInput", "AGC"), {QCoreApplication::translate ("nbm::SdrAudioInput", "Off"), QCoreApplication::translate ("nbm::SdrAudioInput", "On")}, agc_ ? 1 : 0};
        auto const ports = antennas ();
        if (!ports.isEmpty ()) list << IqControl {"ant", QCoreApplication::translate ("nbm::SdrAudioInput", "Antenna input"), ports, ant_};
        return list;
      }

      // -1 = niente di salvato, o un'opzione che questo ricevitore non ha. Le parole possono essere state salvate in inglese
      static int optionOf (IqControl const& c, QString const& text)
      {
        if (text.isEmpty ()) return -1;
        int const i = c.options.indexOf (text);
        if (i >= 0) return i;
        for (auto english : {"Off", "On", "Antenna A", "Antenna B", "Antenna C", "Tuner 1, 50 ohm", "Tuner 1, Hi-Z"})
          if (text == english) return c.options.indexOf (QCoreApplication::translate ("nbm::SdrAudioInput", english));
        return -1;
      }

      void putGain ()
      {
        for (auto * const rx : {rx_, rxB_})
          if (rx)
            {
              rx->tunerParams.gain.gRdB = gRdB_;
              rx->tunerParams.gain.LNAstate = (unsigned char) lna_;
            }
      }
      void putAgc ()
      {
        for (auto * const rx : {rx_, rxB_}) if (rx) rx->ctrlParams.agc.enable = agc_ ? 3 : 0;   // 5 Hz o spento
      }

      // la mette nei parametri dell'API (tutti e due i canali) e torna il motivo da dare a Update
      int choose (QString const& id, int option)
      {
        if (id == "gain") {gRdB_ = MinGr + option; putGain (); return sp::Update_Tuner_Gr;}
        if (id == "lna") {lna_ = option; putGain (); return sp::Update_Tuner_Gr;}
        if (id == "agc")
          {
            agc_ = option;
            putAgc ();
            if (!agc_) putGain ();                         // l'AGC lascia nei parametri il guadagno suo
            return sp::Update_Ctrl_Agc | (agc_ ? 0 : int (sp::Update_Tuner_Gr));
          }
        ant_ = option;                                     // "ant"
        if (dev_.hwVer == sp::Rsp2)
          {
            rx_->rsp2Tuner.amPortSel = option == 2;
            if (option < 2) rx_->rsp2Tuner.antennaSel = 5 + option;
            return sp::Update_Rsp2_AmPort | (option < 2 ? int (sp::Update_Rsp2_Antenna) : 0);
          }
        if (isDx ()) {devParams_->rspDx.antennaSel = option; return sp::Update_Ext1_RspDx_Antenna;}
        rx_->rspDuoTuner.tuner1AmPortSel = option;
        return sp::Update_RspDuo_AmPort;
      }

      bool loadLibrary ()
      {
        QStringList const names {
#if defined (Q_OS_WIN)
          "sdrplay_api", "C:/Program Files/SDRplay/API/x64/sdrplay_api.dll",
          "C:/Program Files/SDRplay/API/x86/sdrplay_api.dll"
#elif defined (Q_OS_MAC)
          "/usr/local/lib/libsdrplay_api.so.3", "/usr/local/lib/libsdrplay_api.so", "sdrplay_api"
#else
          "libsdrplay_api.so.3", "/usr/local/lib/libsdrplay_api.so.3", "/usr/local/lib/libsdrplay_api.so"
#endif
        };
        for (auto const& n : names)
          {
            lib_.setFileName (n);
#if defined (Q_OS_WIN)
            // IC8TEM-Claude (29/12, voce 813, revisione): per nome Windows guarda anche nella cartella corrente, che puo' essere di chiunque: qui no
            wchar_t before[2048] {};
            GetDllDirectoryW (DWORD (sizeof before / sizeof *before), before);
            SetDllDirectoryW (L"");
            bool const loaded = lib_.load ();
            SetDllDirectoryW (before[0] ? before : nullptr);
            if (loaded) break;
#else
            if (lib_.load ()) break;
#endif
          }
        if (!lib_.isLoaded ()) return false;
        auto r = [&] (char const * s) {return lib_.resolve (s);};
        open_ = reinterpret_cast<int (*) ()> (r ("sdrplay_api_Open"));
        close_ = reinterpret_cast<int (*) ()> (r ("sdrplay_api_Close"));
        apiVersion_ = reinterpret_cast<int (*) (float *)> (r ("sdrplay_api_ApiVersion"));
        lock_ = reinterpret_cast<int (*) ()> (r ("sdrplay_api_LockDeviceApi"));
        unlock_ = reinterpret_cast<int (*) ()> (r ("sdrplay_api_UnlockDeviceApi"));
        getDevices_ = reinterpret_cast<int (*) (sp::DeviceT *, unsigned int *, unsigned int)> (r ("sdrplay_api_GetDevices"));
        select_ = reinterpret_cast<int (*) (sp::DeviceT *)> (r ("sdrplay_api_SelectDevice"));
        release_ = reinterpret_cast<int (*) (sp::DeviceT *)> (r ("sdrplay_api_ReleaseDevice"));
        getParams_ = reinterpret_cast<int (*) (sp::Handle, sp::DeviceParamsT **)> (r ("sdrplay_api_GetDeviceParams"));
        init_ = reinterpret_cast<int (*) (sp::Handle, sp::CallbackFnsT *, void *)> (r ("sdrplay_api_Init"));
        uninit_ = reinterpret_cast<int (*) (sp::Handle)> (r ("sdrplay_api_Uninit"));
        update_ = reinterpret_cast<int (*) (sp::Handle, int, int, int)> (r ("sdrplay_api_Update"));
        bool const ok = open_ && close_ && apiVersion_ && lock_ && unlock_ && getDevices_ && select_ && release_
          && getParams_ && init_ && uninit_ && update_;
        if (!ok) lib_.unload ();
        return ok;
      }

      static void stream (short * xi, short * xq, sp::StreamCbParamsT *, unsigned int n, unsigned int, void * ctx)
      {
        auto * self = static_cast<SdrplayBackend *> (ctx);
        auto& b = self->buf_;
        b.resize (n);
        for (unsigned int i = 0; i < n; ++i) b[i] = {xi[i] / 32768.f, xq[i] / 32768.f};
        if (self->onSamples) self->onSamples (b.data (), int (n));
      }
      template<int Which>
      static void pairStream (short * xi, short * xq, sp::StreamCbParamsT * p, unsigned int n, unsigned int, void * ctx)
      {
        static_cast<SdrplayBackend *> (ctx)->pairs_.feed (Which, p->firstSampleNum, xi, xq, int (n));
      }
      // IC8TEM-Claude (22/12, voce 632): cavo USB staccato o ricevitore guasto. Prima non lo sapeva nessuno: il flusso restava
      // fermo e niente lo riapriva, nemmeno col cavo riattaccato. Thread dell'API: qui non si chiude niente, l'avviso va in coda
      // alla sorgente (WorkerBackend) e il ricevitore lo riapre setConfig
      static void event (int id, int, void *, void * ctx)
      {
        if (id != sp::Event_DeviceRemoved && id != sp::Event_DeviceFailure) return;
        auto * self = static_cast<SdrplayBackend *> (ctx);
        if (self->gone_.exchange (true)) return;
        LOG_ERROR ("SDRplay: " << (id == sp::Event_DeviceRemoved ? "ricevitore staccato" : "ricevitore guasto"));
        if (self->onHealth) self->onHealth (5, -1);
        if (self->onWarning)
          self->onWarning (QCoreApplication::translate ("nbm::SdrAudioInput", "the SDRplay receiver was unplugged or has stopped: check its USB cable, then reopen the SDR source to try again"));
      }

      QLibrary lib_;
      int (*open_) () {}; int (*close_) () {}; int (*apiVersion_) (float *) {};
      int (*lock_) () {}; int (*unlock_) () {};
      int (*getDevices_) (sp::DeviceT *, unsigned int *, unsigned int) {};
      int (*select_) (sp::DeviceT *) {}; int (*release_) (sp::DeviceT *) {};
      int (*getParams_) (sp::Handle, sp::DeviceParamsT **) {};
      int (*init_) (sp::Handle, sp::CallbackFnsT *, void *) {};
      int (*uninit_) (sp::Handle) {};
      int (*update_) (sp::Handle, int, int, int) {};
      sp::DeviceT dev_ {};
      sp::RxChannelHead * rx_ {nullptr}, * rxB_ {nullptr};
      sp::DevParamsT * devParams_ {nullptr};
      bool dual_ {false}, agc_ {false};
      int gRdB_ {40}, lna_ {2}, ant_ {-1};
      PairQueue pairs_;
      bool apiOpen_ {false}, selected_ {false}, running_ {false};
      std::atomic<bool> gone_ {false};
      double rate_ {0}, center_ {0};
      std::vector<std::complex<float>> buf_;
    };

    // controllo della disposizione dei campi rispetto alla specifica dell'API 3.15
    static_assert (offsetof (sp::DeviceT, dev) == 88 || sizeof (void *) != 8, "sdrplay_api_DeviceT");
    static_assert (offsetof (sp::TunerParamsT, rfFreq) == 40, "sdrplay_api_TunerParamsT.rfFreq");
    static_assert (offsetof (sp::RxChannelHead, ctrlParams) == 72, "sdrplay_api_RxChannelParamsT.ctrlParams");
    static_assert (offsetof (sp::ControlParamsT, agc) == 8, "sdrplay_api_ControlParamsT.agc");
    static_assert (offsetof (sp::RxChannelHead, rsp2Tuner) == 108 && offsetof (sp::RxChannelHead, rspDuoTuner) == 124, "sdrplay_api_RxChannelParamsT, antenne");
    static_assert (offsetof (sp::DevParamsT, rspDx) == 52 && offsetof (sp::RspDxParamsT, antennaSel) == 4, "sdrplay_api_DevParamsT.rspDxParams");
  }

  std::unique_ptr<IqBackend> makeSdrplayBackend ()
  {
    return std::unique_ptr<IqBackend> {new WorkerBackend {std::unique_ptr<IqBackend> {new SdrplayBackend},
          [] (QVariantMap const& config) {return SdrplayBackend::rateFor (config).out ();}, true}};
  }
}

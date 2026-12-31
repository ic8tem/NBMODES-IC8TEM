// SPDX-License-Identifier: GPL-3.0-or-later
#include "Audio/NbmSdrAngel.hpp"
#include "Audio/NbmSdrCal.hpp"
#include "Audio/NbmSdrClosings.hpp"
#include "Audio/NbmIqOut.hpp"
#include "Audio/NbmIc7610Auto.hpp"
#include "Audio/NbmIqSources.hpp"
#include "Audio/NbmKiwiIq.hpp"
#include "Audio/NbmRadioCenter.hpp"
#include "Audio/NbmSdrInput.hpp"
#include "Audio/NbmSmartBlanker.hpp"

#include "Audio/soundin.h"
#include "lib/nbm_iqchan.hpp"
#include "widgets/NbmCloseOrder.hpp"
#include "widgets/NbmWideModes.hpp"
#include "Logger.hpp"
#include "qt_helpers.hpp"

#include <QAudioDeviceInfo>
#include <QCoreApplication>
#include <QDataStream>
#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QHostAddress>
#include <QUdpSocket>
#include <QMutexLocker>
#include <QThread>
#include <QTimer>
#include <QElapsedTimer>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <thread>

#include "moc_NbmSdrInput.cpp"

namespace nbm
{
  namespace
  {
    // Motore "file": WAV stereo 16 bit con I a sinistra e Q a destra (come registrano HDSDR,
    // SDRuno, SDR Console), ripetuto in tempo reale. Serve per il collaudo senza SDR e per
    // riascoltare registrazioni I/Q. Il centro viene dalla configurazione (centerHz).
    // IC8TEM-Claude (13/12, voce 381, IC8TEM: «iw2dni è utente sunsdr …»): i messaggi d'errore dei motori si vedono
    // nel riquadro rosso: in inglese con la traduzione (contesto della sorgente SDR), prima solo in italiano
    class FileIqBackend final : public IqBackend
    {
    public:
      ~FileIqBackend () override {close ();}
      QString name () const override {return "file";}
      double sampleRate () const override {return rate_;}
      double centerHz () const override {return center_;}

      bool open (QVariantMap const& config, QString * error) override
      {
        QFile f {config.value ("device").toString ()};
        if (!f.open (QIODevice::ReadOnly))
          {
            if (error) *error = QCoreApplication::translate ("nbm::SdrAudioInput", "I/Q file not found: %1").arg (f.fileName ());
            return false;
          }
        auto const all = f.readAll ();
        // intestazione RIFF minima: cerca "fmt " e "data"
        auto chunk = [&] (char const * id) {
            int p = 12;
            while (p + 8 <= all.size ())
              {
                quint32 len;
                memcpy (&len, all.constData () + p + 4, 4);
                if (all.mid (p, 4) == id) return qMakePair (p + 8, int (len));
                p += 8 + int (len) + (len & 1);
              }
            return qMakePair (-1, 0);
          };
        auto const fmt = chunk ("fmt ");
        auto const data = chunk ("data");
        if (!all.startsWith ("RIFF") || fmt.first < 0 || data.first < 0)
          {
            if (error) *error = QCoreApplication::translate ("nbm::SdrAudioInput", "the I/Q file is not a WAV file");
            return false;
          }
        quint16 channels, bits;
        quint32 rate;
        memcpy (&channels, all.constData () + fmt.first + 2, 2);
        memcpy (&rate, all.constData () + fmt.first + 4, 4);
        memcpy (&bits, all.constData () + fmt.first + 14, 2);
        if (channels != 2 || bits != 16)
          {
            if (error) *error = QCoreApplication::translate ("nbm::SdrAudioInput", "the I/Q file must be a 16-bit stereo WAV (I left, Q right)");
            return false;
          }
        rate_ = rate;
        center_ = config.value ("centerHz").toDouble ();
        int const frames = std::min (data.second, int (all.size ()) - data.first) / 4;
        iq_.resize (frames);
        auto const * s = reinterpret_cast<qint16 const *> (all.constData () + data.first);
        for (int i = 0; i < frames; ++i) iq_[i] = {s[2 * i] / 32768.f, s[2 * i + 1] / 32768.f};
        if (iq_.empty ())
          {
            if (error) *error = QCoreApplication::translate ("nbm::SdrAudioInput", "the I/Q file is empty");
            return false;
          }
        run_ = true;
        thread_ = std::thread {[this] {loop ();}};
        return true;
      }

      void close () override
      {
        run_ = false;
        if (thread_.joinable ()) thread_.join ();
      }

    private:
      void loop ()
      {
        int const block = std::max (256, int (rate_ / 50));     // 20 ms
        qint64 const t0 = QDateTime::currentMSecsSinceEpoch ();
        qint64 sent = 0;
        size_t pos = 0;
        std::vector<std::complex<float>> buf (block);
        while (run_)
          {
            qint64 const due = qint64 ((QDateTime::currentMSecsSinceEpoch () - t0) * rate_ / 1000.0);
            if (sent + block > due)
              {
                std::this_thread::sleep_for (std::chrono::milliseconds (5));
                continue;
              }
            for (int i = 0; i < block; ++i)
              {
                buf[i] = iq_[pos];
                if (++pos >= iq_.size ()) pos = 0;
              }
            if (onSamples) onSamples (buf.data (), block);
            sent += block;
          }
      }

      std::vector<std::complex<float>> iq_;
      double rate_ {0}, center_ {0};
      std::atomic<bool> run_ {false};
      std::thread thread_;
    };
  }

  // definiti nei file dei singoli motori (Windows/ExtIO, SDRplay, TCI); qui solo il registro
  std::unique_ptr<IqBackend> makeExtIoBackend ();
  std::unique_ptr<IqBackend> makeSdrplayBackend ();
  std::unique_ptr<IqBackend> makeTciIqBackend ();
  std::unique_ptr<IqBackend> makeIcomD3xxBackend ();
  std::unique_ptr<IqBackend> makeIc7610AutoBackend ();   // voce 833
  std::unique_ptr<IqBackend> makeSoundIqBackend ();
  std::unique_ptr<IqBackend> makeRtlTcpBackend ();      // IC8TEM-Claude (5/12, S4)
  std::unique_ptr<IqBackend> makeSpyServerBackend ();   // IC8TEM-Claude (16/12, voce 44b S7)
  std::unique_ptr<IqBackend> makeKiwiIqBackend ();      // IC8TEM-Claude (16/12, voce 44b S7, KiwiSDR I/Q)
  // voce 813
  std::unique_ptr<IqBackend> makeRtlSdrBackend ();
  std::unique_ptr<IqBackend> makeAirspyBackend ();
  std::unique_ptr<IqBackend> makeAirspyHfBackend ();
  std::unique_ptr<IqBackend> makeHackRfBackend ();
  std::unique_ptr<IqBackend> makeSoapyBackend ();
  std::unique_ptr<IqBackend> makeHpsdrBackend ();
  std::unique_ptr<IqBackend> makeKiwiAudioBackend ();   // IC8TEM-Claude (16/12, voce 44b S7, KiwiSDR audio USB)

  QStringList iqBackendNames () {return iqsources::names ();}   // voce 705: lo stesso elenco della linguetta QO-100

  std::unique_ptr<IqBackend> makeIqBackend (QString const& name)
  {
    if (name == "file") return std::unique_ptr<IqBackend> {new FileIqBackend};
#if defined (Q_OS_WIN)
    if (name == "extio") return makeExtIoBackend ();
#endif
    if (name == "sdrplay") return makeSdrplayBackend ();
    if (name == "tci") return makeTciIqBackend ();
    if (name == "ic7610") return makeIcomD3xxBackend ();
    if (name == "ic7610auto") return makeIc7610AutoBackend ();
    if (name == "soundiq") return makeSoundIqBackend ();
    if (name == "sdrangel") return makeSdrAngelBackend ();
    if (name == "rtl_tcp") return makeRtlTcpBackend ();
    if (name == "rtlsdr") return makeRtlSdrBackend ();
    if (name == "airspy") return makeAirspyBackend ();
    if (name == "airspyhf") return makeAirspyHfBackend ();
    if (name == "hackrf") return makeHackRfBackend ();
    if (name == "soapy") return makeSoapyBackend ();
    if (name == "hpsdr") return makeHpsdrBackend ();
    if (name == "spyserver") return makeSpyServerBackend ();
    if (name == "kiwisdr") return makeKiwiIqBackend ();
    if (name == "kiwisdr-audio") return makeKiwiAudioBackend ();
    return {};
  }

  SdrAudioInput::SdrAudioInput (QObject * parent)
    : AudioInputSource {parent}
    , card_ {new SoundInput {this}}
    , timer_ {new QTimer {this}}
  {
    qRegisterMetaType<nbm::IqControls> ("nbm::IqControls");   // voce 813: il segnale passa da un thread all'altro
    connect (card_, &AudioInputSource::error, this, &AudioInputSource::error);
    connect (card_, &AudioInputSource::status, this, &AudioInputSource::status);
    connect (card_, &AudioInputSource::streamDescriptorChanged, this, [this] (AudioStreamDescriptor d) {
        if (!sdrMain_) setStreamDescriptor (d);
      });
    timer_->setTimerType (Qt::PreciseTimer);
    timer_->setInterval (20);
    connect (timer_, &QTimer::timeout, this, &SdrAudioInput::pump);
    // IC8TEM-Claude (13/12, voce 381, IC8TEM: «come fa ad accorgersi che sta realmente ricevendo la seconda fonte?»):
    // stato del flusso per il riquadro Stato ogni 2 s (una lettura sotto il mutex, niente calcoli sull'I/Q)
    statsTimer_ = new QTimer {this};
    statsTimer_->setInterval (2000);
    connect (statsTimer_, &QTimer::timeout, this, &SdrAudioInput::reportStats);
  }

  SdrAudioInput::~SdrAudioInput ()
  {
    stopSdr ();
    // IC8TEM-Claude (22/12, voce 707): il ricevitore si chiude in un altro thread, e NBMODES non finisce prima di lui: resterebbe
    // preso. Se la sua DLL non risponde si esce lo stesso, ma diretti, come col filo dell'audio fermo (voce 652)
    if (SdrClosings::wait (SdrClosings::last (), closing::kSdrWaitMs)) return;
    LOG_ERROR ("Chiusura: il ricevitore SDR (" << SdrClosings::running ().join (", ") << ") non si e' chiuso entro "
               << closing::kSdrWaitMs / 1000.0 << " s, lo si lascia");
    ++closing::abandonedThreads ();
  }

  // Dichiarato sulla IF, ma il suo centro e' la radio (IC-7610 anche con la DLL ExtIO, SunSDR): metterlo sulla IF la sposterebbe
  bool SdrAudioInput::iqOutOnTheIf (QVariantMap const& c)
  {
    auto const name = c.value ("backend").toString ();
    return c.value ("iqOut").toBool () && c.value ("iqOutIfHz").toDouble () > 0 && !name.startsWith (QLatin1String ("ic7610")) && name != QLatin1String ("tci")
      && !(name == QLatin1String ("extio") && (c.value ("extioHoldCenter").toBool ()
                                               || extioCenterIsRadio (QFileInfo {c.value ("device").toString ()}.completeBaseName ())));
  }

  bool SdrAudioInput::onlyTheIf (QVariantMap& c)
  {
    iftap::Tap const tap {c.value ("iqOutIfHz").toDouble (), false};
    if (!iqOutOnTheIf (c)) return false;
    bool const others = c.value ("enabled").toBool () || c.value ("ch2Enabled").toBool () || !c.value ("wideDials").toList ().isEmpty ()
      || c.value ("qo100").toBool ();
    for (auto const * k : {"enabled", "ch2Enabled", "ch2FollowDial", "qo100"}) c[k] = false;
    c["wideDials"] = QVariantList {};
    if (others) c["iqOutIfOthers"] = true;
    // dove aprire il ricevitore: la scheda audio e il file stanno gia' sulla IF, gli altri un po' di lato (riga dello zero)
    auto const name = c.value ("backend").toString ();
    c["centerHz"] = name == QLatin1String ("soundiq") || name == QLatin1String ("file") ? tap.ifHz
      : double (qRound64 (iftap::sdrCentre (tap, c.value ("rate").toDouble ())));
    return others;
  }

  void SdrAudioInput::setConfig (QVariantMap config)
  {
    if (config.take ("operatorRetry").toBool ()) kiwi::operatorRetry ();   // voce 830
    config["backend"] = ic7610::effectiveBackend (config.value ("backend").toString (), config.value ("device").toString ());   // voce 833
    onlyTheIf (config);
    auto const key = [] (QVariantMap const& c) {
        return QStringList {c.value ("enabled").toString (), c.value ("backend").toString (),
                            c.value ("device").toString (), c.value ("rate").toString (),
                            c.value ("ch2Enabled").toString (),
                            // revisione: l'uscita I/Q apre l'SDR solo se non e' gia' aperto per la ricezione
                            // (con «Ricevi dall'SDR» la casella non riapre il flusso: ci pensa applyDial)
                            // voce 829: lo stesso per la banda larga, se no ogni cambio di linguetta bucava la ricezione
                            c.value ("enabled").toBool () || c.value ("wideDials").toList ().isEmpty () ? QString {} : QString {"w"},
                            c.value ("enabled").toBool () ? QString {} : c.value ("iqOut").toString ()}.join ('|');
      };
    bool const changed = key (config) != key (config_);
    // IC8TEM-Claude (11/12, voce 13): con l'audio di ricezione dal TCI la sorgente audio non parte (lastSink_ vuoto) e
    // l'I/Q gira da solo per il secondo canale o la banda larga (startSecondOnly). Prima ogni cambio restava senza
    // effetto: il flusso non si chiudeva piu' (CPU sprecata sui PC vecchi a finestra chiusa) e un indirizzo o un
    // motore nuovo non si riapriva. Il motore si riapre solo se cambia lui (non per le frequenze: la riconnessione
    // TCI costa qualche secondo di ascolto) o se ha finito i tentativi (riaprire la finestra = riprovare).
    auto const engine = [] (QVariantMap const& c) {
        return QStringList {c.value ("backend").toString (), c.value ("device").toString (), c.value ("rate").toString (),
                            c.value ("dualPol").toBool () ? "2" : "",   // voce 813: uno o due canali si decide aprendo
                            c.value ("tciControl").toString (), c.value ("tciControlRx").toString ()}.join ('|');
      };
    bool const engineChanged = engine (config) != engine (config_);
    if (config.take ("retry").toBool () || changed || engineChanged) gaveUp_ = false;   // voce 833
    // IC8TEM-Claude (22/12, voce 565): quello che un motore legge solo quando si apre: il campionamento chiesto alla DLL ExtIO, il
    // centro della scheda audio I/Q (non si sintonizza da qui), il guadagno dell'SDRplay. La finestra della DLL invece si apre e
    // si chiude mentre va
    auto const engineName = config.value ("backend").toString ();
    auto const differs = [&] (char const * k) {return config.value (k) != config_.value (k);};
    bool const openAgain = engineName == "extio" ? differs ("extioSetRate") : engineName == "soundiq" ? differs ("centerHz")
      : engineName == "sdrplay" && (differs ("sdrplayLna") || differs ("sdrplayGr") || differs ("sdrplayAgc"));
    bool const windowAsked = config.value ("extioShowGui").toBool () != config_.value ("extioShowGui").toBool ();
    // la ricezione viene dalla scheda audio, prima e dopo: cambia solo l'SDR, e la scheda non si ferma (aprire o chiudere MAP65
    // lasciava un buco nel periodo che si stava ricevendo)
    bool const cardStays = lastSink_ && !config.value ("enabled").toBool () && !config_.value ("enabled").toBool ();
    config_ = config;
    // IC8TEM-Claude (9/12, QO-100): all'accensione si riparte dall'ultima correzione salvata
    qoOn_ = config_.value ("qo100").toBool ();
    if (qoOn_ && !qoWasOn_)
      {
        qoDrift_ = config_.value ("qo100DriftHz", 0.0).toDouble ();
        qoFilter_.reset (qoDrift_);
      }
    if (!qoOn_) qoDrift_ = 0;
    qoWasOn_ = qoOn_;
    if (ppmEff () != ppmLogged_)
      {
        ppmLogged_ = ppmEff ();
        LOG_INFO ("SDR: correzione del quarzo " << ppmLogged_ << " ppm");
      }
    applyNoiseBlanker ();
    // voce 565: un motore fermo da solo (la DLL ExtIO e' andata in errore, tentativi finiti) si riapre anche con la sorgente
    // audio partita. Se la ricezione principale viene dalla scheda audio si riapre solo l'SDR
    bool const again = backend_ && (openAgain || backend_->stopped ());
    bool const missing = !backend_ && !gaveUp_ && iqOnlyNeeded (); // non si era aperto: una configurazione, anche uguale, lo riprova
    if (changed || engineChanged || openAgain) failMs_ = 0;      // un ricevitore o un uso diverso si prova subito
    bool const wasSuspended = suspended_;              // voce 565: a Monitor spento non si riaccende la ricezione
    // la sorgente audio e' gia' partita (scheda o SDR): se cambia il motore la si riavvia
    if (lastSink_ && !cardStays && (changed || (again && sdrMain_)))
      {
        // voce 610: tornando dall'SDR alla scheda qui non se ne apre nessuna: quella dell'ultima partenza puo' mancare, e il suo
        // numero essere di un'altra. La apre per nome MainWindow (nbmApplySdrConfig)
        start (QAudioDeviceInfo {}, lastFrames_, lastSink_.data (), lastDownSample_, lastChannel_);
        if (wasSuspended) suspend ();
      }
    else if (cardStays ? changed || again || missing : backend_ && !sdrMain_ && (!lastSink_ || again))
      {
        bool const need = iqOnlyNeeded ();
        if (!need)
          {
            if (backend_) LOG_INFO ("SDR: secondo canale, banda larga e uscita I/Q spenti, chiudo il flusso I/Q");
            stopSdr ();
          }
        else if (!backend_ || engineChanged || again)
          {
            if (backend_)
              LOG_INFO ("SDR: " << (engineChanged || openAgain ? "sorgente cambiata" : "nuovo tentativo dopo la resa") << ", riapro il flusso I/Q");
            startSdr (nullptr, false);
            if (lastSink_ && wasSuspended)
              {
                QMutexLocker lock {&mutex_};
                suspended_ = true;
              }
          }
        else
          applyDial ();
      }
    else
      applyDial ();
    if (windowAsked && backend_) backend_->showWindow (config_.value ("extioShowGui").toBool ());
  }

  void SdrAudioInput::startSecondOnly ()
  {
    // IC8TEM-Claude (11/12, revisione voce 13): setConfig ha appena provato ad aprire lo stesso motore e non c'e'
    // riuscito: un secondo tentativo subito darebbe solo un secondo messaggio d'errore
    if (!backend_ && QDateTime::currentMSecsSinceEpoch () - failMs_ < 2000) return;
    if (sdrMain_ || backend_ || gaveUp_ || !iqOnlyNeeded ()) return;
    startSdr (nullptr, false);
  }

  // IC8TEM-Claude (11/12, revisione voce 13): con SunSDR in trasmissione l'I/Q del ricevitore puo' fermarsi o andare a
  // zero; senza saperlo la «rete» del TCI riconnetteva a ogni periodo di TX. Solo un'informazione: non tocca la TX.
  void SdrAudioInput::setTransmitting (bool on)
  {
    if (tx_ && !on) txEndMs_ = QDateTime::currentMSecsSinceEpoch ();   // voce 392: coda della pausa in TX
    tx_ = on;
    if (backend_) backend_->setTransmitting (on);
  }

  // IC8TEM-Claude (29/12, voce 833): un CAT che va e viene non deve riaprire l'SDR ogni volta
  void SdrAudioInput::setRadioKnown (bool on)
  {
    config_["radioKnown"] = on;
    if (!on || !waitsCat_ || backend_ || sdrMain_ || !iqOnlyNeeded ()) return;
    LOG_INFO ("SDR: la radio adesso risponde, riprovo l'IC-7610");
    bool const wasSuspended = suspended_;
    startSdr (nullptr, false);
    if (lastSink_ && wasSuspended)
      {
        QMutexLocker lock {&mutex_};
        suspended_ = true;
      }
  }

  void SdrAudioInput::setRadioShift (double hz, double stationHz)
  {
    if (hz == radioShift_ && stationHz == radioStation_) return;
    radioShift_ = hz;
    radioStation_ = stationHz;
    if (backend_ && iqOut_ && (tap_.on () || backend_->name () == "ic7610")) applyDial ();
  }

  void SdrAudioInput::setDial (double rfHz)
  {
    dialRf_ = rfHz;
    applyDial ();
  }

  void SdrAudioInput::holdCenter ()
  {
    config_["extioHoldCenter"] = true;
    if (backend_) backend_->holdCenter ();
  }

  void SdrAudioInput::setControl (QString id, int option)
  {
    if (backend_) backend_->setControl (id, option);
  }

  void SdrAudioInput::tellControls () {Q_EMIT controls (controls_);}

  void SdrAudioInput::applyDial ()
  {
    if (!backend_) return;
    double const ifHz = ifOf (dialRf_);
    QMutexLocker chanLock {&chanMutex_};   // voce 380, revisione: prima di mutex_ (vedi l'ordine nel .hpp)
    QMutexLocker lock {&mutex_};
    // voce 821: da qui in poi, con la IF, il ricevitore non si sposta piu' con la radio
    auto const tap = wantedTap ();
    if (tap.on () != tap_.on ())
      {
        follower_ = {};
        iqOutTuned_ = 0;
        iqOutKey_.clear ();                // livello e tempi si rifanno
      }
    tap_ = tap;
    tapErrHz_ = std::abs (tap.ifHz * ppmEff ()) * 1e-6;
    if (backend_->name () == "ic7610" && dialRf_ > 0)
      {
        // IC-7610: l'I/Q e' centrato sul Main, che e' la frequenza della radio
        // voce 557: senza la deriva dell'LNB (QO-100), che non muove la radio: prima si spostavano insieme centro e canale
        // e la correzione del beacon non correggeva niente
        double const main = dialRf_ - config_.value ("loOffsetHz").toDouble ();
        backend_->setRadioCenterHz (main);
        if (channel_) channel_->setCenter (main);
      }
    // IC8TEM-Claude (16/12, voce 44b S7): KiwiSDR audio, il ricevitore demodula USB sulla frequenza chiesta: la portante
    // va sempre sulla sintonia (a 12 kHz il canale con 1 kHz di spostamento starebbe ancora «in banda», ma il KiwiSDR
    // taglia sopra 4900 Hz). Fuori dalla gamma del KiwiSDR setCenterHz da' false e il canale resta com'era
    else if (backend_->tracksDial () && channel_ && dialRf_ > 0 && backend_->setCenterHz (ifHz))
      channel_->setCenter (backend_->centerHz ());
    if (channel_) channel_->setDial (ifHz);
    bool const two = config_.value ("ch2Enabled").toBool () && config_.value ("ch2DialHz").toDouble () > 0;
    double const if2pre = ifOf (config_.value ("ch2DialHz").toDouble ());
    // centro fuori: lo si sposta 50 kHz sotto la sintonia (fuori dalla riga dello zero) o a meta' dei due canali.
    // IC8TEM-Claude (16/12, voce 44b S7, revisione): al massimo un quarto del campionamento: SpyServer a 48 kS/s ha
    // solo +-24 kHz e 50 kHz lasciavano il canale fuori banda per sempre (nessun audio). Da 200 kS/s in su non cambia.
    double const fsNow = backend_->sampleRate ();
    double const off1 = std::min (50000.0, 0.25 * fsNow), off2 = std::min (30000.0, 0.25 * fsNow);
    // IC8TEM-Claude (16/12, voce 44b S7, KiwiSDR): sotto i 22 kS/s (KiwiSDR a 12 kS/s) nemmeno fs/4 basta: l'audio
    // 100-4900 Hz del canale (centro 2500 Hz, +-2450) sta nella banda solo col centro sull'audio stesso, e un secondo
    // canale lontano non ci sta comunque. Il KiwiSDR non ha la riga dello zero (I/Q digitale). Revisione: solo a
    // campionamento basso e con la sintonia nota (prima anche rtl_tcp con due canali lontani finiva con lo zero a 2500 Hz
    // audio, e senza sintonia il KiwiSDR andava a 2,5 kHz); un solo comando di sintonia per spostamento.
    bool const lowRate = fsNow > 0 && fsNow < 22000.0;
    if (channel_ && !channel_->inBand () && (!lowRate || dialRf_ > 0)
        && backend_->setCenterHz (lowRate ? ifHz + 2500.0 : two ? (ifHz + if2pre) / 2.0 - off2 : ifHz - off1))
      channel_->setCenter (backend_->centerHz ());
    // IC8TEM-Claude (9/12, QO-100): se il campionamento basta, il centro va tra il dial e il beacon PSK, cosi' lo
    // spettro li vede tutti e due e la correzione dell'LNB si misura mentre si ascolta il segmento digitale
    if (qoOn_ && channel_ && dialRf_ > 0)
      {
        double const fs = backend_->sampleRate ();
        double const ifBeacon = ifOf (config_.value ("qo100BeaconHz", double (nbm::qo100::kBeaconPsk)).toDouble ());
        double const c = backend_->centerHz ();
        bool const both = std::abs (ifHz - c) < 0.45 * fs && std::abs (ifBeacon - c) < 0.45 * fs;
        if (!both && std::abs (ifHz - ifBeacon) + 40000.0 < 0.85 * fs && backend_->setCenterHz ((ifHz + ifBeacon) / 2.0))
          {
            channel_->setCenter (backend_->centerHz ());
            LOG_INFO ("QO-100: centro dell'SDR " << qint64 (backend_->centerHz ()) << " Hz (dial e beacon insieme)");
          }
      }
    if (channel_) channel_->setGain (std::pow (10.0, config_.value ("gainDb", 0.0).toDouble () / 20.0));
    // popup 7: il secondo canale segue la frequenza della radio (stessa frequenza da due fonti)
    bool const follow = config_.value ("ch2FollowDial").toBool ();
    double const if2 = ifOf (follow ? dialRf_ : config_.value ("ch2DialHz").toDouble ());
    if (config_.value ("ch2Enabled").toBool () && (follow ? dialRf_ > 0 : config_.value ("ch2DialHz").toDouble () > 0))
      {
        // IC8TEM-Claude (13/12, voce 380, punto 1): direttamente a 12 kHz (prima 48 kHz e poi 1 campione su 4 senza filtro)
        if (!channel2_) channel2_.reset (new IqChannel {backend_->sampleRate (), backend_->centerHz (), if2, IqChannel::OutRate12});
        channel2_->setCenter (backend_->centerHz ());
        channel2_->setDial (if2);
        // popup 7 (solo secondo canale, ricezione principale dalla radio): il centro segue il secondo canale
        // voce 44b: il KiwiSDR audio (tracksDial) va sempre sulla frequenza del secondo canale
        bool const track2 = backend_->tracksDial ();
        if (!channel_ && (track2 || !channel2_->inBand ())
            && backend_->setCenterHz (track2 ? if2 : lowRate ? if2 + 2500.0 : if2 - off2))
          channel2_->setCenter (backend_->centerHz ());
        channel2_->setGain (std::pow (10.0, config_.value ("gainDb", 0.0).toDouble () / 20.0));
        // IC8TEM-Claude (17/12, voce 457, verifica 451 R1-8): gli avvisi una volta per frequenza, non a ogni QSY
        bool const warnNew = qint64 (if2) != ch2WarnedHz_;
        if (!channel2_->inBand ())
          {
            if (warnNew) LOG_WARN ("SDR: secondo canale " << qint64 (if2) << " Hz fuori dalla banda dell'SDR");
            ch2WarnedHz_ = qint64 (if2);
          }
        // IC8TEM-Claude (16/12, voce 44b, revisione): col KiwiSDR audio il flusso e' solo la banda USB sopra la portante
        // del canale principale: un secondo canale su un'altra frequenza sembrava «in banda» a 12 kHz ma prendeva
        // l'immagine rovesciata (sotto) o la banda tagliata a 4900 Hz (sopra), senza avviso. Si spegne e si dice
        else if (track2 && std::abs (if2 - backend_->centerHz ()) >= 1.0)
          {
            if (warnNew) LOG_WARN ("SDR: secondo canale " << qint64 (if2) << " Hz non disponibile col KiwiSDR audio (solo la frequenza della radio)");
            ch2WarnedHz_ = qint64 (if2);
            channel2_.reset ();
            QMutexLocker o {&outMutex_};   // voce 44b su rel1100: pending2_ lo usano anche il thread secondario e pump
            pending2_.clear ();
          }
        else ch2WarnedHz_ = -1;   // canale buono: un problema che torna si dice di nuovo
      }
    else
      {
        channel2_.reset ();
        ch2WarnedHz_ = -1;   // IC8TEM-Claude (17/12, voce 457, revisione): riacceso, l'avviso torna
        QMutexLocker o {&outMutex_};
        pending2_.clear ();
      }
    // T2: canali a banda larga (frequenze RF fisse, es. le frequenze delle spedizioni in HF)
    auto const wd = config_.value ("wideDials").toList ();
    // IC8TEM-Claude (16/12, voce 44b, revisione): col KiwiSDR audio (solo la banda USB sulla sintonia) i canali a banda
    // larga darebbero immagini: restano tutti «fuori banda» (avviso gia' esistente) e il centro non si sposta per loro
    wideBlocked_ = backend_->tracksDial ();
    // voce 392: anche quando cambia la correzione in ppm (i canali si rifanno con la FI nuova)
    double const wideLoNow = config_.value ("wideLoHz", config_.value ("loOffsetHz")).toDouble ();   // voce 829
    if (wd != wideDials_ || wide_.size () != size_t (wd.size ()) || widePpm_ != ppmEff () || wideLoSet_ != wideLoNow)
      {
        wideLoSet_ = wideLoNow;
        wideDials_ = wd;
        widePpm_ = ppmEff ();
        ++wideVer_;                    // voce 380: il thread secondario non mescola blocchi dei canali vecchi e nuovi
        wide_.clear ();
        wideOutSent_ = QList<int> {-1};
        {
          QMutexLocker o {&outMutex_};
          pendingWide_.assign (wd.size (), {});
        }
        // voce 380, punto 4: a piena frequenza (cosi' il conto dei «fuori banda» e' quello dell'SDR); la decimazione
        // comune la rimette applyWideDecimation qui sotto, se i canali nuovi ci stanno
        wideDec_.reset ();
        wideDecK_ = 0;
        for (auto const& v : wd)
          wide_.emplace_back (new IqChannel {backend_->sampleRate (), wideCenterHz (),
                                             wideIfOf (v.toDouble ()), IqChannel::OutRate12});   // voce 380, punto 1
        int out = 0;
        for (auto const& w : wide_) if (!w->inBand ()) ++out;
        if (!wd.isEmpty ()) LOG_INFO ("SDR: " << wd.size () << " canali a banda larga, fuori banda " << out);
      }
    // voce 829: elenco tornato quello di prima (HF, VHF, HF mentre si trasmetteva): i canali sono gia' giusti, ma chi li ha chiesti
    // aspetta la conferma, e senza scarterebbe l'audio per sempre
    if (int const gen = config_.value ("wideGen").toInt (); gen != wideGen_)
      {
        wideGen_ = gen;
        wideOutSent_ = QList<int> {-1};
      }
    // IC8TEM-Claude (10/12, voce 115): SDR solo per i canali a banda larga (nessun canale principale ne' secondo):
    // il centro va dove ci stanno tutti, se la loro distesa ci sta (prima restava quello delle impostazioni e i canali
    // fuori si saltavano senza dirlo). L'IC-7610 no: il suo I/Q e' centrato sul Main della radio.
    // Voce 829: con MAP65 o QMAP che ricevono il centro lo sceglie solo tuneForIqOut, qui sotto. Prima aprendo la banda larga ci si
    // spostava, e a loro restava un buco nel minuto senza che nessuno lo dicesse
    bool const iqOutOn = config_.value ("iqOut").toBool () && config_.value ("iqOutCenterHz").toDouble () > 0 && !qoOn_;
    if (!channel_ && !channel2_ && !wide_.empty () && !iqOutOn && backend_->name () != "ic7610" && !wideBlocked_)
      {
        QList<double> ifs;
        for (auto const& v : wideDials_) ifs << wideIfOf (v.toDouble ());
        double c = 0;
        if (!nbm::wide::outOfBand (ifs, backend_->centerHz (), backend_->sampleRate ()).isEmpty ()
            && nbm::wide::wideCenter (ifs, backend_->sampleRate (), c) && backend_->setCenterHz (c))
          LOG_INFO ("SDR: centro " << qint64 (backend_->centerHz ()) << " Hz per i canali a banda larga");
      }
    tuneForIqOut (ifHz, if2);          // voce 565: per ultimo, quando si sa quali altri canali devono restare dentro
    for (auto& w : wide_) w->setCenter (wideCenterHz ());
    applyWideDecimation ();            // voce 380, punto 4: dopo il centro (decide su dove stanno ora i canali)
    // voce 380, revisione: i blocchi gia' in coda col centro di prima non si canalizzano col centro nuovo (audio di
    // un'altra frequenza RF): diventano silenzio (i tempi del periodo restano giusti)
    if (backend_->centerHz () != sideCenterHz_)
      {
        sideCenterHz_ = backend_->centerHz ();
        ++sideCenterGen_;
      }
    // IC8TEM-Claude (12/12, voce 394, IC8TEM: «1 2 3» sulle funzioni di JTSkimmer, F19): uscita I/Q a 96 kHz per
    // QMAP/MAP65. I filtri si rifanno solo quando cambia la frequenza di campionamento; FI (centro, LO del transverter,
    // ppm, deriva del QO-100) e centro dell'SDR ritoccano solo l'NCO (revisione: col QO-100 ogni Hz di deriva rifaceva
    // tabelle da 512 KB sotto il mutex).
    {
      // voce 565: kHz interi. Voce 821: con l'SDR sulla IF il centro e' dov'e' la radio
      double const rf = tap_.on () ? follower_.follow (tap_, tapRadioHz (), backend_->centerHz (), backend_->sampleRate (), QDateTime::currentMSecsSinceEpoch (), tapErrHz_)
        : LinradStream::roundCenter (config_.value ("iqOutCenterHz").toDouble ());
      // MAP65 segnala da solo a PSK Reporter: si manda solo col centro vero. L'IC-7610 lo sa dal CAT (iqOutWait), il TCI dal
      // dds del server; tutti gli altri lo decidono loro
      bool const on = config_.value ("iqOut").toBool () && !config_.value ("iqOutWait").toBool ()
        && backend_->centerKnown () && rf > 0;
      QString const key = on ? QString::number (qRound64 (backend_->sampleRate ())) + (backend_->channels () > 1 ? "x2" : "") : QString {};
      if (key == iqOutKey_ && rf != iqOutRf_ && tap_.on ())
        {
          // voce 821: la radio si e' spostata. Si va avanti senza fermare niente; l'I/Q gia' pronto era della frequenza di prima
          iqOutRf_ = rf;
          QMutexLocker o {&outMutex_};
          std::fill (pendingIq_.begin (), pendingIq_.end (), std::complex<float> {});
          std::fill (pendingIqB_.begin (), pendingIqB_.end (), std::complex<float> {});
        }
      else if (key != iqOutKey_ || rf != iqOutRf_)
        {
          if (key != iqOutKey_)
            {
              iqOut_.reset (on ? new IqOut {backend_->sampleRate (), iqCenterHz (), iqIfOf (rf)} : nullptr);
              iqOutB_.reset (on && backend_->channels () > 1 ? new IqOut {backend_->sampleRate (), iqCenterHz (), iqIfOf (rf)} : nullptr);
            }
          iqOutKey_ = key;
          iqOutRf_ = rf;
          iqOutWarnAt_ = -1;
          {
            QMutexLocker o {&outMutex_};
            pendingIq_.clear ();
            pendingIqB_.clear ();
          }
          if (iqStream_) iqStream_->restart ();
          // revisione: il canalizzatore costa circa 0,1 G cicli/s a 2,4 MS/s e quasi mezzo core a 10 MS/s
          if (iqOut_ && backend_->sampleRate () > 3.0e6)
            LOG_WARN ("SDR: uscita I/Q con " << qint64 (backend_->sampleRate ()) << " S/s: CPU alta sui PC vecchi, meglio 2,4 MS/s o meno");
          if (iqOut_)
            LOG_INFO ("SDR: uscita I/Q per QMAP/MAP65 centrata su " << qint64 (rf) << " Hz (FI " << qint64 (iqIfOf (rf)) << " Hz), "
                      << qint64 (backend_->sampleRate ()) << " -> 96000 S/s, decimazione " << iqOut_->decimation ());
        }
      if (iqOut_)
        {
          if (!iqStream_) iqStream_.reset (new LinradStream);
          iqStream_->setCenter (rf);
          iqStream_->setDual (bool (iqOutB_));
          iqStream_->setHold (config_.value ("iqOutHold").toBool ());
          iqOut_->setOut (iqIfOf (rf));
          iqOut_->setCenter (iqCenterHz ());
          if (iqOutB_)
            {
              iqOutB_->setOut (iqIfOf (rf));
              iqOutB_->setCenter (iqCenterHz ());
            }
          setIqDests ();
          if (!(tap_.on () ? iftap::reaches (tap_, backend_->centerHz (), backend_->sampleRate ()) : iqOut_->inBand ()) && iqCenterHz () != iqOutWarnAt_)
            {
              iqOutWarnAt_ = iqCenterHz ();
              if (!iqOut_->rateOk ())
                LOG_WARN ("SDR: uscita I/Q, campionamento di " << qint64 (backend_->sampleRate ()) << " S/s troppo basso (servono 96000)");
              else
                LOG_WARN ("SDR: uscita I/Q " << qint64 (rf) << " Hz fuori dalla banda dell'SDR (centro "
                          << qint64 (tap_.on () ? iqCenterHz () : iqCenterHz () + iqLo ()) << " Hz" << (tap_.on () ? ", sulla IF, " : ", ") << qint64 (backend_->sampleRate ())
                          << " S/s): niente pacchetti");
            }
        }
      int state = iqOutState ();
      if (state == IqOutSending && iqOutSent_ != IqOutSending) state = IqOutNoSamples;   // i campioni li vede reportStats
      if (state != iqOutSent_) reportIqOut (state);
    }
    {
      QList<int> out;
      for (size_t i = 0; i < wide_.size (); ++i) if (wideBlocked_ || !wide_[i]->inBand ()) out << int (i);   // voce 44b
      double const half = 0.5 * backend_->sampleRate ();
      double const c = wideCenterHz () + wideLo ();
      if (!wide_.empty () && (out != wideOutSent_ || (!out.isEmpty () && std::abs (c - wideBandSent_) > 1.0)))
        {
          wideOutSent_ = out;
          wideBandSent_ = c;
          if (!out.isEmpty ())
            {
              QStringList f;
              for (int i : out) f << QString::number (wideDials_.value (i).toDouble () / 1e6, 'f', 4);
              LOG_WARN ("SDR: canali a banda larga fuori dalla banda dell'SDR (" << qint64 (c - half) << "-" << qint64 (c + half)
                        << " Hz), non decodificati: " << f.join (", ").toStdString ());
            }
          Q_EMIT wideBand (out, c - half, c + half, wideGen_);
        }
    }
    if (channel_)
      LOG_INFO ("SDR: sintonia RF " << qint64 (dialRf_) << " Hz, FI " << qint64 (ifHz) << " Hz, centro "
                << qint64 (backend_->centerHz ()) << " Hz" << (channel_->inBand () ? "" : " (FUORI BANDA)"));
  }

  void SdrAudioInput::start (QAudioDeviceInfo const& device, int framesPerBuffer,
                             AudioDevice * sink, unsigned downSampleFactor,
                             AudioDevice::Channel channel)
  {
    lastFrames_ = framesPerBuffer;
    lastSink_ = sink;
    lastDownSample_ = downSampleFactor;
    lastChannel_ = channel;
    if (!config_.value ("enabled").toBool ())
      {
        // voce 565: l'SDR che gia' riceve per conto suo non si riapre insieme alla scheda. A radio spenta la scheda riparte da
        // sola ogni 5 s, e ogni volta il buco spostava il resto del minuto di MAP65 e QMAP
        bool const goesOn = iqGoesOn ();
        if (!goesOn) stopSdr ();
        card_->start (device, framesPerBuffer, sink, downSampleFactor, channel);
        {
          // voce 607: sempre, anche se adesso l'SDR non serve: restava «in pausa» dal Monitor spento, e il secondo canale o la
          // banda larga accesi dopo non ricevevano. Chi vuole la ricezione ferma chiama suspend () subito dopo
          QMutexLocker lock {&mutex_};
          suspended_ = false;
        }
        // popup 7: ricezione principale dalla radio, l'SDR solo per il secondo canale. Voce 565: se non si e' aperto non ci si
        // riprova a ogni giro della scheda; l'operatore lo riprova dalla sua finestra (setConfig)
        if (!goesOn && !gaveUp_ && iqOnlyNeeded () && QDateTime::currentMSecsSinceEpoch () - failMs_ > 60000) startSdr (nullptr, false);
        return;
      }
    card_->stop ();
    if (downSampleFactor != 4)
      {
        LOG_ERROR ("SDR: serve il percorso audio a 48 kHz (fattore di decimazione " << downSampleFactor << ")");   // voce 381, revisione
        Q_EMIT sdrError (tr ("SDR input needs the 48 kHz audio path (downsample factor 4)."));   // voce 381: non e' la scheda audio
        return;
      }
    startSdr (sink, true);
  }

  bool SdrAudioInput::iqGoesOn () const
  {
    return backend_ && !sdrMain_ && iqOnlyNeeded () && !backend_->stopped ()
      && (backend_->opening () || backend_->keepsTrying () || QDateTime::currentMSecsSinceEpoch () - iqSeenMs_ < 10000);
  }

  void SdrAudioInput::openFailed (QString const& name, QString const& why)
  {
    sink_ = nullptr;
    failMs_ = QDateTime::currentMSecsSinceEpoch ();
    gaveUp_ = name == ic7610::autoKey ();
    waitsCat_ = gaveUp_ && !config_.value ("radioKnown").toBool ();
    LOG_ERROR ("SDR: apertura " << name << " non riuscita: " << why);
    // voce 381: non e' la scheda audio
    Q_EMIT sdrError (tr ("SDR source \"%1\": %2").arg (name == ic7610::autoKey () ? QStringLiteral ("IC-7610") : name, why));
  }

  // nel thread del motore; y = secondo canale, preso negli stessi istanti (voce 813)
  void SdrAudioInput::gotSamples (std::complex<float> const * x, std::complex<float> const * y, int n)
  {
    QElapsedTimer pt;
    pt.start ();
    qint64 const arrived = QDateTime::currentMSecsSinceEpoch ();   // voce 380: prima del mutex e della canalizzazione
    QMutexLocker lock {&mutex_};
    iqIn_ += n;                                // voce 13: si contano anche senza canale principale
    iqTotal_ += n;                             // voce 381: per la riga SDR del riquadro Stato
    if (qoOn_ && !suspended_ && n > 0)        // IC8TEM-Claude (9/12, QO-100): I/Q per lo spettro e il beacon
      {
        if (qoRing_.size () != (size_t (1) << 17)) {qoRing_.assign (size_t (1) << 17, {}); qoPos_ = qoFill_ = 0;}
        for (int i = 0; i < n; ++i)
          {
            qoRing_[qoPos_] = x[i];
            qoPos_ = (qoPos_ + 1) & (qoRing_.size () - 1);
          }
        qoFill_ = std::min (qoRing_.size (), qoFill_ + size_t (n));
      }
    // voce 565: a Monitor spento e in trasmissione continua solo l'uscita I/Q: MAP65 e QMAP contano i campioni
    // dall'inizio del minuto, un buco spostava tutto il resto
    bool const onlyIqOut = suspended_;
    if (onlyIqOut ? !iqOut_ : !channel_ && !channel2_ && wide_.empty () && !iqOut_) return;
    if (nb_ && !y)                             // voce 50: impulsi tolti prima di ogni canale. Voce 813: con due canali no, la fase fra i due deve restare quella vera
      {
        nbOut_.clear ();
        nb_->process (x, n, nbOut_);
        x = nbOut_.data ();
        n = int (nbOut_.size ());
        if (n <= 0) return;
      }
    // voce 380, punto 3: secondo canale, canali larghi e uscita I/Q nel thread a priorita' normale (dopo il blanker:
    // stessi campioni di prima). Qui resta solo il canale principale.
    if (channel2_ || !wide_.empty () || iqOut_) pushSide (x, y, n, arrived, backend_ ? backend_->sampleRate () : 0.0, onlyIqOut);
    size_t const before = pending_.size ();
    if (channel_ && !onlyIqOut) channel_->process (x, n, pending_);
    static int slow = 0;
    if (pt.elapsed () > 15 && ++slow % 50 == 1) LOG_WARN ("SDR: canalizzazione lenta, " << pt.elapsed () << " ms per " << n << " campioni");
    size_t const keep = std::max<size_t> (48000, pending_.size () - before);   // voce 565: il blocco appena arrivato intero
    if (pending_.size () > keep * 2)           // oltre 2 s non consumati: si perde il piu' vecchio
      {
        pending_.erase (pending_.begin (), pending_.end () - keep);
        ++overflows_;
      }
  }

  void SdrAudioInput::startSdr (AudioDevice * sink, bool main)
  {
    stopSdr ();
    sdrMain_ = main;
    gaveUp_ = waitsCat_ = false;
    quint64 const opening = ++openings_;
    auto const name = config_.value ("backend", "file").toString ();
    backend_ = makeIqBackend (name);
    if (!backend_)
      {
        LOG_ERROR ("SDR: motore " << name << " non disponibile su questo computer");   // voce 381, revisione: anche senza finestra
        Q_EMIT sdrError (tr ("SDR source \"%1\" is not available on this computer.").arg (name));   // voce 381
        return;
      }
    if (main && (!sink || !sink->initialize (QIODevice::WriteOnly, AudioDevice::Mono)))
      {
        backend_.reset ();
        Q_EMIT sdrError (tr ("Failed to initialize audio sink device"));   // voce 381: il Detector, non la scheda audio
        return;
      }
    sink_ = main ? sink : nullptr;
    backend_->onSamples = [this] (std::complex<float> const * x, int n) {gotSamples (x, nullptr, n);};
    backend_->onPair = [this] (std::complex<float> const * a, std::complex<float> const * b, int n) {gotSamples (a, b, n);};   // voce 813
    backend_->onCenterChanged = [this] (double hz) {
        {
          QMutexLocker chanLock {&chanMutex_};   // voce 380, revisione: prima di mutex_
          QMutexLocker lock {&mutex_};
          if (channel_) channel_->setCenter (hz);
          if (channel2_) channel2_->setCenter (hz);
          if (hz != sideCenterHz_)
            {
              sideCenterHz_ = hz;
              ++sideCenterGen_;
            }
        }
        applyDial ();
        // IC8TEM-Claude (13/12, voce 381): la riga «SDR TCI I/Q …: centro … MHz» esce all'apertura, prima del dds,
        // col centro della finestra (28 MHz di serie): quando arriva il centro vero la si scrive di nuovo, una volta
        // (i cambi dopo li dice gia' la riga «SDR: sintonia RF … centro …» di applyDial)
        if (!centerLogged_ && backend_ && backend_->centerKnown ())
          {
            centerLogged_ = true;
            auto const text = statusText ();
            LOG_INFO (text << " (centro annunciato dal server)");
            Q_EMIT sdrStatus (text);
          }
      };
    // IC8TEM-Claude (11/12, voce 13): correzioni del motore (TCI): nuova frequenza di campionamento -> canali rifatti;
    // stato del flusso -> finestra a banda larga. Il motore TCI chiama dal thread di questa sorgente.
    backend_->onRateChanged = [this] (double) {rebuildForRate ();};
    // voce 810. Anche sulla IF (voce 821): se la radio ci va davvero, quella DLL comanda la radio
    backend_->onCenterAsked = [this] (double hz) {Q_EMIT centerAsked (hz);};
    if (name == ic7610::autoKey ()) backend_->radioCentre = [this] {   // voce 833
        return config_.value ("radioKnown").toBool () ? radioStartCenter (0, dialRf_, radioShift_, startLo ()) : 0;
      };
    backend_->onControls = [this] (IqControls const& list) {   // voce 813
        controls_ = list;
        tellControls ();
      };
    health_ = 0;                                   // voce 381: stato della correzione per la riga SDR
    healthDetail_ = -1;
    centerLogged_ = false;
    backend_->onHealth = [this] (int code, int detail) {
        health_ = code;
        healthDetail_ = detail;
        Q_EMIT streamHealth (code, detail);
      };
    // IC8TEM-Claude (16/12, voce 44b S7): avvisi del motore (KiwiSDR pieno, password, ritardo) nella barra di stato
    backend_->onWarning = [this] (QString const& text) {Q_EMIT sdrWarning (text);};
    // voce 565: aperto (o no) in un secondo momento
    backend_->onOpened = [this, name, opening] (QString const& error) {
        if (error.isEmpty ())
          {
            openMs_ = iqSeenMs_ = QDateTime::currentMSecsSinceEpoch ();
            rebuildForRate ();
            auto const text = statusText ();
            LOG_INFO (text);
            Q_EMIT sdrStatus (text);
            Q_EMIT status (text);
            reportStats ();
            return;
          }
        // questa e' una chiamata del motore: lo si chiude al giro dopo, se intanto non l'ha gia' fatto qualcun altro
        QMetaObject::invokeMethod (this, [this, name, opening, error] {
            if (!backend_ || opening != openings_) return;
            bool const wasMain = sdrMain_;
            stopSdr ();
            sdrMain_ = wasMain;
            openFailed (name, error);
          }, Qt::QueuedConnection);
      };
    backend_->setTransmitting (tx_);
    startSide ();                                  // voce 380, punto 3: prima di open (i motori a thread mandano subito)
    QString err;
    auto config = config_;
    // IC8TEM-Claude (28/12, voce 806, IK0NHT): la DLL ExtIO dell'IC-7610 si apre dove sta la radio, se no la sposterebbe
    // voce 810: e cosi' una DLL che il paracadute ha gia' visto muovere la radio
    if (name == QLatin1String ("extio") && (config.value ("extioHoldCenter").toBool ()
                                            || extioCenterIsRadio (QFileInfo {config.value ("device").toString ()}.completeBaseName ())))
      // voce 829: aperta solo per la banda larga vale l'oscillatore della sua linguetta
      config["centerHz"] = radioStartCenter (config.value ("centerHz").toDouble (), dialRf_, radioShift_,
                                             startLo ());
    if (!backend_->open (config, &err))
      {
        stopSide ();
        backend_.reset ();
        openFailed (name, err);
        return;
      }
    {
      QMutexLocker lock {&mutex_};
      if (main)
        channel_.reset (new IqChannel {backend_->sampleRate (), backend_->centerHz (),
                                       ifOf (dialRf_)});
      pending_.clear ();
      suspended_ = false;
    }
    applyNoiseBlanker ();
    applyDial ();
    frames_ = 0;
    overflows_ = 0;
    {
      QMutexLocker lock {&mutex_};
      iqIn_ = 0;
      iqTotal_ = 0;                  // voce 381
    }
    iqLogMs_ = iqLoggedMs_ = QDateTime::currentMSecsSinceEpoch ();
    openMs_ = statsMs_ = iqSeenMs_ = iqLogMs_;   // voce 381
    statsIq_ = 0;
    AudioStreamDescriptor d;
    d.sample_rate_hz = 48000;
    d.sample_encoding = AudioStreamDescriptor::SampleEncoding::SignedInteger;
    d.sample_size_bits = 16;
    d.byte_order = AudioStreamDescriptor::ByteOrder::LittleEndian;
    d.channel_count = 1;
    d.channel_layout = AudioStreamDescriptor::ChannelLayout::Mono;
    d.clock_domain = AudioStreamDescriptor::ClockDomain::SystemClock;
    d.timing_evidence = AudioStreamDescriptor::TimingEvidence::CaptureTimeAnchored;
    // IC8TEM-Claude (16/12, voce 44b S7): ritardo noto subito (ritardo= a mano); quello misurato arriva in pump
    descriptor_ = d;
    latencyApplied_ = backend_->latencyMs ();
    latencyChangedMs_ = 0;
    d.arrival_latency_ms = latencyApplied_;
    if (latencyApplied_) LOG_INFO ("SDR: ritardo della sorgente " << latencyApplied_ << " ms tolto dall'ora dei campioni");
    if (main) setStreamDescriptor (d);
    statsTimer_->start ();           // voce 381
    timer_->start ();
    // voce 381: col TCI, prima del dds, il centro e' quello della finestra e la riga lo dice
    if (backend_->centerKnown ()) centerLogged_ = true;
    if (!backend_->opening ())       // voce 565: se no la riga giusta la scrive onOpened
      {
        auto const text = statusText ();
        LOG_INFO (text);
        Q_EMIT sdrStatus (text);
        Q_EMIT status (text);
      }
    reportStats ();                  // voce 381: la riga SDR compare subito («in avvio»)
  }

  // IC8TEM-Claude (16/12, voce 380, punto 3, IC8TEM: «per trattare il discorso di tci a 96khz»): prima tutti i canali
  // si canalizzavano nel thread che riceve l'I/Q. Col TCI e' m_audioThread (HighPriority), lo stesso del Modulator e
  // dell'uscita TX: con «Riempi» (11-15 canali larghi) a 192 kHz su un PC a 2 core l'audio di trasmissione poteva
  // aspettare la canalizzazione. Ora secondo canale, canali larghi e uscita I/Q vanno in un thread solo, a priorita'
  // normale (std::thread su Windows: THREAD_PRIORITY_NORMAL), con una coda corta (mezzo secondo di I/Q, al massimo 1M
  // campioni = 8 MB): se il PC non sta al passo si scartano i blocchi piu' vecchi e lo si dice nel registro (JTSkimmer
  // butta via tutta la coda; qui solo il necessario, i canali larghi tengono quasi tutto il periodo). Il canale
  // principale resta nel thread del motore: verso il Detector niente cambia.
  void SdrAudioInput::startSide ()
  {
    if (side_.joinable ()) return;
    {
      std::lock_guard<std::mutex> l {sideMutex_};
      sideStop_ = false;
      sideQueue_.clear ();
      sideQueued_ = 0;
    }
    sideDropped_ = 0;
    sideBusyNs_ = 0;
    sideAudioNs_ = 0;
    sideLogMs_ = QDateTime::currentMSecsSinceEpoch ();
    side_ = std::thread {[this] {sideLoop ();}};
  }

  void SdrAudioInput::stopSide ()
  {
    if (!side_.joinable ()) return;
    {
      std::lock_guard<std::mutex> l {sideMutex_};
      sideStop_ = true;
    }
    sideCv_.notify_all ();
    side_.join ();
    std::lock_guard<std::mutex> l {sideMutex_};
    sideQueue_.clear ();
    sideQueued_ = 0;
    sidePool_.clear ();
    if (qint64 const d = sideDropped_.exchange (0))
      LOG_WARN ("SDR: canali secondari, " << d << " campioni I/Q scartati dall'ultima riga (PC indietro)");
  }

  // dal thread del motore, con mutex_ preso (ordine: mutex_ e poi sideMutex_)
  void SdrAudioInput::pushSide (std::complex<float> const * x, std::complex<float> const * y, int n, qint64 arrivedMs, double fs, bool onlyIqOut)
  {
    if (n <= 0 || !side_.joinable ()) return;
    size_t const limit = std::min (size_t (std::max (fs, 48000.0) / 2), size_t (1) << 20);
    {
      std::lock_guard<std::mutex> l {sideMutex_};
      SideBlock b;
      if (!sidePool_.empty ())
        {
          b.iq = std::move (sidePool_.back ());
          sidePool_.pop_back ();
        }
      b.iq.assign (x, x + n);
      if (y) b.iqB.assign (y, y + n);  // voce 813
      b.ms = arrivedMs;
      b.fs = fs;
      b.gen = sideGen_.load ();
      b.cgen = sideCenterGen_.load ();
      b.gap = 0;
      b.onlyIqOut = onlyIqOut;
      sideQueued_ += size_t (n);
      sideQueue_.push_back (std::move (b));
      while (sideQueued_ > limit && sideQueue_.size () > 1)   // coda piena: via i blocchi piu' vecchi
        {
          auto& old = sideQueue_.front ();
          sideQueued_ -= old.iq.size ();
          sideDropped_ += qint64 (old.iq.size ());
          // voce 380, revisione: quanto si scarta diventa silenzio prima del blocco dopo, non audio attaccato a quello
          // di prima (DT falso, come la pausa in TX della voce 392)
          size_t const gone = old.gap + old.iq.size ();
          if (sidePool_.size () < 8) sidePool_.push_back (std::move (old.iq));
          sideQueue_.pop_front ();
          sideQueue_.front ().gap += gone;
        }
    }
    sideCv_.notify_one ();
  }

  void SdrAudioInput::sideLoop ()
  {
    // buffer del solo thread secondario: si canalizza qui, poi si aggiunge ai campioni pronti con un giro breve
    std::vector<short> loc2;
    std::vector<std::vector<short>> locWide;
    std::vector<std::complex<float>> locIq, locIqB;
    double carry12 = 0, carry96 = 0;                   // frazioni di campione del silenzio (blocchi scartati)
    auto put = [] (auto& dst, auto const& src, size_t zeros, size_t keep) {
      typename std::decay_t<decltype (dst)>::value_type const z {};
      dst.insert (dst.end (), std::min (zeros, keep * 2), z);   // mai piu' di 2 s di silenzio in un colpo
      dst.insert (dst.end (), src.begin (), src.end ());
      keep = std::max (keep, src.size ());             // voce 565: il blocco appena arrivato resta intero (certe DLL: 2 s)
      if (dst.size () > keep * 2) dst.erase (dst.begin (), dst.end () - keep);   // oltre 2 s: l'ultimo secondo
    };
    for (;;)
      {
        SideBlock b;
        {
          std::unique_lock<std::mutex> l {sideMutex_};
          sideCv_.wait (l, [this] {return sideStop_ || !sideQueue_.empty ();});
          if (sideStop_) return;
          b = std::move (sideQueue_.front ());
          sideQueue_.pop_front ();
          sideQueued_ -= b.iq.size ();
        }
        // voce 380, revisione: mai mutex_ (onSamples), e chanMutex_ solo un canale alla volta; la spia conta il
        // lavoro, non l'attesa dei lucchetti
        if (b.gen == sideGen_.load () && !b.iq.empty () && b.fs > 0)
          {
            qint64 busy = 0;
            auto const * x = b.iq.data ();
            int const n = int (b.iq.size ());
            bool const live = b.cgen == sideCenterGen_.load ();   // se no: centro cambiato, il blocco diventa silenzio
            auto const * xw = x;
            int nw = n;
            quint64 wver = 0;
            size_t nWide = 0;
            {
              QMutexLocker chan {&chanMutex_};
              QElapsedTimer t;
              t.start ();
              wver = wideVer_;
              nWide = b.onlyIqOut ? 0 : wide_.size ();
              // voce 380, punto 4: i canali larghi leggono l'I/Q gia' decimato una volta sola per tutti
              if (live && wideDec_ && nWide > 0)
                {
                  wideDec_->process (x, n, wideDecOut_);
                  xw = wideDecOut_.data ();
                  nw = int (wideDecOut_.size ());
                }
              busy += t.nsecsElapsed ();
            }
            loc2.clear ();
            locIq.clear ();
            locIqB.clear ();
            locWide.resize (nWide);
            for (auto& v : locWide) v.clear ();
            if (live)
              {
                for (size_t w = 0; w < nWide; ++w)
                  {
                    QMutexLocker chan {&chanMutex_};
                    if (wideVer_ != wver) break;     // canali rifatti nel frattempo: questo blocco non va ai nuovi
                    QElapsedTimer t;
                    t.start ();
                    if (wide_[w]->inBand () && !wideBlocked_ && nw > 0) wide_[w]->process (xw, nw, locWide[w]);   // voce 44b: non col KiwiSDR audio
                    busy += t.nsecsElapsed ();
                  }
                {
                  QMutexLocker chan {&chanMutex_};
                  QElapsedTimer t;
                  t.start ();
                  bool const runs = iqOutRuns ();
                  if (runs) iqOut_->process (x, n, locIq);   // voce 394 (dopo il blanker)
                  if (iqOutB_ && runs)   // voce 813: stesso blocco, stesso giro del primo canale
                    {
                      if (b.iqB.size () != b.iq.size ()) b.iqB.assign (b.iq.size (), {});
                      iqOutB_->process (b.iqB.data (), n, locIqB);
                    }
                  if (runs)
                    for (auto * v : {&locIq, &locIqB})
                      {
                        // voce 821: la radio corre e il centro nuovo arriva fra un attimo: silenzio, ma i tempi restano giusti
                        if (!iqOut_->inBand (tap_.on () ? iftap::Follower::KeepHz + tapErrHz_ : 0.0)) std::fill (v->begin (), v->end (), std::complex<float> {});
                        else iftap::upright (tap_, v->data (), v->size ());
                      }
                  busy += t.nsecsElapsed ();
                }
                {
                  QMutexLocker chan {&chanMutex_};
                  QElapsedTimer t;
                  t.start ();
                  // IC8TEM-Claude (22/12, voce 557): solo in banda, come i canali larghi e l'uscita I/Q. Prima il secondo
                  // canale fuori banda si ripiegava dentro il campionamento e si decodificava un'altra frequenza
                  if (channel2_ && channel2_->inBand () && !b.onlyIqOut) channel2_->process (x, n, loc2);
                  busy += t.nsecsElapsed ();
                }
              }
            // silenzio al posto dei campioni scartati (coda piena) e dei blocchi del centro di prima
            double const quiet = double (b.gap) + (live ? 0.0 : double (n));
            carry12 += quiet * 12000.0 / b.fs;
            carry96 += quiet * 96000.0 / b.fs;
            size_t const z12 = size_t (carry12), z96 = size_t (carry96);
            carry12 -= double (z12);
            carry96 -= double (z96);
            {
              QMutexLocker chan {&chanMutex_};
              QMutexLocker out {&outMutex_};
              if (wideVer_ == wver)
                for (size_t w = 0; w < nWide && w < wide_.size () && w < pendingWide_.size (); ++w)
                  if (wide_[w]->inBand () && !wideBlocked_) put (pendingWide_[w], locWide[w], z12, 12000);
              // voce 813: i due canali restano lunghi uguali anche se fra il calcolo e qui l'uscita e' stata rifatta
              if (iqOutRuns () && (!iqOutB_ || locIqB.size () == locIq.size ()))
                {
                  put (pendingIq_, locIq, z96, 96000);
                  if (iqOutB_) put (pendingIqB_, locIqB, z96, 96000);
                }
              if (channel2_ && channel2_->inBand () && !b.onlyIqOut) put (pending2_, loc2, z12, 12000);
              // voce 380, punto 5: l'ora dei canali secondari e' quella d'arrivo dell'ultimo blocco canalizzato
              iqArrivalMs_ = std::max (iqArrivalMs_, b.ms);
            }
            sideBusyNs_ += busy;
          }
        if (b.fs > 0) sideAudioNs_ += qint64 (double (b.iq.size ()) * 1e9 / b.fs);
        std::lock_guard<std::mutex> l {sideMutex_};
        if (sidePool_.size () < 8) sidePool_.push_back (std::move (b.iq));
      }
  }

  // IC8TEM-Claude (16/12, voce 380, punto 4, IC8TEM: «per trattare il discorso di tci a 96khz»): decimazione comune
  // prima dei canali larghi. Si accende solo se conviene (almeno WideDecMin canali: sotto, il filtro comune costa piu'
  // di quello che fa risparmiare) e solo se tutti i canali stanno nella banda utile dopo la decimazione (il centro non
  // si sposta: col TCI e' il DDS). Fino a 48 kHz. Isteresi di 2 kHz per salire di un passo: un centro che si muove di
  // poco (deriva del QO-100, DDS ritoccato) non rifa' i canali a ogni giro.
  namespace
  {
    int constexpr WideDecMin = 4;
    double constexpr WideDecMarginHz = 2000.0;
  }

  int SdrAudioInput::wideDecSteps (double fs, double center) const
  {
    if (wideDials_.size () < WideDecMin || fs <= 0) return 0;
    int k = 0;
    for (int t = 1; fs / double (1 << t) >= 48000.0 && t <= 8; ++t)
      {
        double const half = IqDecimator::usableHalf (fs, t) - (t > wideDecK_ ? WideDecMarginHz : 0.0);
        bool fits = true;
        for (auto const& v : wideDials_)
          if (std::abs (wideIfOf (v.toDouble ()) + 2500.0 - center) + 2450.0 > half) {fits = false; break;}
        if (!fits) break;
        k = t;
      }
    return k;
  }

  void SdrAudioInput::applyWideDecimation ()
  {
    if (!backend_) return;
    double const fs = backend_->sampleRate ();
    int const k = wide_.empty () ? 0 : wideDecSteps (fs, wideCenterHz ());
    if (k == wideDecK_) return;
    wideDecK_ = k;
    ++wideVer_;
    wideDec_.reset (k > 0 ? new IqDecimator {k} : nullptr);
    double const fsW = fs / double (1 << k);
    wide_.clear ();
    for (auto const& v : wideDials_)
      wide_.emplace_back (new IqChannel {fsW, wideCenterHz (), wideIfOf (v.toDouble ()), IqChannel::OutRate12});
    {
      QMutexLocker o {&outMutex_};
      pendingWide_.assign (size_t (wideDials_.size ()), {});
    }
    if (k > 0)
      LOG_INFO ("SDR: " << wideDials_.size () << " canali a banda larga dopo una decimazione comune " << qint64 (fs) << " -> "
                << qint64 (fsW) << " S/s (banda utile +-" << qint64 (IqDecimator::usableHalf (fs, k)) << " Hz dal centro)");
    else
      LOG_INFO ("SDR: canali a banda larga a piena frequenza (" << qint64 (fs) << " S/s), decimazione comune spenta");
  }

  // IC8TEM-Claude (13/12, voce 381): riga del registro con motore, campionamento e centro. Col TCI, finche' il server
  // non manda il dds, il centro e' quello della finestra e la riga lo dice (prima sembrava il centro vero)
  QString SdrAudioInput::statusText () const
  {
    if (!backend_) return {};
    return QString {"SDR %1: %2 kS/s, centro %3 MHz%4"}
      .arg (backend_->label ()).arg (backend_->sampleRate () / 1000.0, 0, 'f', 1).arg (backend_->centerHz () / 1e6, 0, 'f', 4)
      .arg (backend_->centerKnown () ? QString {} : QString {" (della finestra, in attesa del dds dal server)"});
  }

  // IC8TEM-Claude (13/12, voce 381, IC8TEM: «iw2dni è utente sunsdr, ed usa protocollo tci: se attiva la sorgente sdr
  // in ricezione, come fa ad accorgersi che sta realmente ricevendo la seconda fonte?»): ogni 2 s lo stato del flusso
  // va alla riga «SDR» del riquadro Stato. Solo letture: un contatore sotto il mutex, niente lavoro sull'I/Q.
  void SdrAudioInput::reportStats ()
  {
    if (!backend_) return;
    qint64 const now = QDateTime::currentMSecsSinceEpoch ();
    qint64 total = 0;
    {
      QMutexLocker lock {&mutex_};
      total = iqTotal_;
    }
    qint64 const dt = now - statsMs_;
    qint64 perSec = 0;
    // revisione: subito dopo l'apertura (dt di pochi ms) un blocco del motore darebbe un valore assurdo (960 campioni
    // in 1 ms = «960 kS/s»): sotto mezzo secondo niente misura, si misura al giro dopo
    if (dt >= 500)
      {
        perSec = total >= statsIq_ ? (total - statsIq_) * 1000 / dt : 0;
        statsIq_ = total;
        statsMs_ = now;
        if (perSec > 0 || tx_) iqSeenMs_ = now;        // in TX il SunSDR puo' fermare l'I/Q: non e' un guasto
      }
    Q_EMIT sdrStats (backend_->label (), backend_->sampleRate (), backend_->centerHz () + lo (), backend_->centerKnown (),
                     perSec, health_, healthDetail_, backend_->opening () && !health_ ? 0 : now - openMs_, sdrMain_, tx_);
    // voce 565: stato dell'uscita I/Q; un ricevitore aperto che non manda niente non e' «in funzione»
    if (dt >= 500 || iqOutSent_ == IqOutOff)
      {
        int const state = iqOutState ();
        // voce 632: un motore fermo da solo lo e' subito, anche se nei due secondi prima qualche campione e' arrivato
        bool const silent = backend_->stopped () || (perSec <= 0 && !tx_);
        if (state != IqOutOff) reportIqOut (state == IqOutSending && silent ? int (IqOutNoSamples) : state);
      }
  }

  void SdrAudioInput::stopSdr ()
  {
    timer_->stop ();
    // voce 381: la riga SDR del riquadro Stato si nasconde (solo se c'era un SDR aperto)
    if (statsTimer_->isActive ()) Q_EMIT sdrStats (QString {}, 0, 0, false, 0, 0, -1, 0, false, false);
    statsTimer_->stop ();
    sdrMain_ = false;
    logNoiseBlanker ("chiusura");
    {
      QMutexLocker lock {&mutex_};
      nb_.reset ();
    }
    if (backend_)
      {
        backend_->close ();
        backend_.reset ();
        LOG_INFO ("SDR: chiuso");
        controls_.clear ();            // voce 813
        tellControls ();
        Q_EMIT streamHealth (0, -1);   // voce 13: la finestra non resta con l'avviso del flusso di prima
      }
    stopSide ();                       // voce 380, punto 3: dopo il motore (niente piu' blocchi), senza lucchetti presi
    QMutexLocker chanLock {&chanMutex_};
    QMutexLocker lock {&mutex_};
    QMutexLocker outLock {&outMutex_};
    channel_.reset ();
    pending_.clear ();
    channel2_.reset ();
    pending2_.clear ();
    wide_.clear ();
    ++wideVer_;
    wideOutSent_ = QList<int> {-1};   // voce 115: al prossimo avvio si dice di nuovo
    pendingWide_.clear ();
    wideDials_.clear ();
    wideDec_.reset ();                // voce 380, punto 4
    wideDecK_ = 0;
    iqOut_.reset ();                  // voce 394
    pendingIq_.clear ();
    iqOutB_.reset ();                 // voce 813
    pendingIqB_.clear ();
    iqOutKey_.clear ();
    iqOutRf_ = 0;
    iqOutTuned_ = 0;
    tap_ = {};                        // voce 821
    follower_ = {};
    if (iqStream_) iqStream_->restart ();
    if (iqOutSent_ != IqOutOff) reportIqOut (IqOutOff);   // voce 565: la finestra MAP65 e QMAP lo dice
  }

  // IC8TEM-Claude (11/12, voce 13): il server TCI manda a un'altra frequenza di campionamento (ha rifiutato quella
  // chiesta): i canali fatti per quella vecchia sposterebbero tutto e nessuna decodifica uscirebbe. Si rifanno con la
  // nuova (applyDial ricrea secondo canale e canali larghi, il blanker si rifa' da se')
  void SdrAudioInput::rebuildForRate ()
  {
    if (!backend_) return;
    ++sideGen_;                        // voce 380, punto 3: i blocchi in coda alla frequenza vecchia si scartano
    double const fs = backend_->sampleRate ();
    {
      QMutexLocker chanLock {&chanMutex_};   // voce 380, revisione: ordine chanMutex_, mutex_, outMutex_
      QMutexLocker lock {&mutex_};
      QMutexLocker outLock {&outMutex_};
      if (channel_) channel_.reset (new IqChannel {fs, backend_->centerHz (), ifOf (dialRf_)});
      pending_.clear ();
      channel2_.reset ();
      pending2_.clear ();
      wide_.clear ();
      ++wideVer_;
      pendingWide_.clear ();
      wideDials_.clear ();
      wideDec_.reset ();              // voce 380, punto 4: si rifa' in applyDial con la frequenza nuova
      wideDecK_ = 0;
      wideOutSent_ = QList<int> {-1};
      qoPos_ = qoFill_ = 0;
      iqOut_.reset ();                // voce 394: si rifa' in applyDial con la frequenza nuova
      pendingIq_.clear ();
      iqOutB_.reset ();               // voce 813
      pendingIqB_.clear ();
      iqOutKey_.clear ();
    }
    LOG_INFO ("SDR: canali rifatti per " << qint64 (fs) << " S/s");
    applyNoiseBlanker ();
    applyDial ();
  }

  bool SdrAudioInput::iqOnlyNeeded () const
  {
    return config_.value ("ch2Enabled").toBool () || !config_.value ("wideDials").toList ().isEmpty ()
      || (config_.value ("iqOut").toBool () && config_.value ("iqOutCenterHz").toDouble () > 0);
  }

  // IC8TEM-Claude (12/12, voce 394, F19): pacchetti Linrad da 174 campioni (552 al secondo) verso QMAP/MAP65 (di
  // serie 127.0.0.1:50004, la porta di QMAP). Nel thread della sorgente (pump), a ogni giro.
  // Durante la propria TX sulla stessa banda (pausa in TX della voce 392) i campioni sono zeri: i tempi restano giusti.
  // IC8TEM-Claude (22/12, voce 565): livello automatico, tempi e silenzio in LinradStream (Audio/NbmIqOut.hpp), una o due
  // porte (MAP65 e QMAP insieme: con la porta in comune i pacchetti arrivano a uno solo).
  void SdrAudioInput::sendIqOut (std::vector<std::complex<float>> const& iq, std::vector<std::complex<float>> const& iqB, bool mute)
  {
    if (!iqOutRuns () || !iqStream_ || iqDests_.empty ()) return;
    iqPackets_ += iqStream_->feed (iq.data (), iqB.size () == iq.size () ? iqB.data () : nullptr, iq.size (), QDateTime::currentMSecsSinceEpoch (), mute,
                                   [this] (char const * bytes, int size) {
        bool sent = false, full = false;
        for (auto& d : iqDests_)
          {
            if (d.socket->writeDatagram (bytes, size, d.host, d.port) == size) {sent = true; continue;}
            auto const error = d.socket->error ();
            if (error == QAbstractSocket::TemporaryError) full = true;
            // programma non ancora aperto: Windows lo dice al pacchetto dopo, non e' un guasto
            else if (error != QAbstractSocket::ConnectionRefusedError)
              {
                static qint64 lastMs = 0;
                qint64 const now = QDateTime::currentMSecsSinceEpoch ();
                if (now - lastMs > 60000)
                  {
                    lastMs = now;
                    LOG_WARN ("SDR: uscita I/Q, invio alla porta " << d.port << " non riuscito: " << d.socket->errorString ());
                  }
              }
          }
        return sent || !full;                          // rete piena: il pacchetto si rimanda al giro dopo
      });
  }

  void SdrAudioInput::setIqDests ()
  {
    QString const hostText = config_.value ("iqOutHost", "127.0.0.1").toString ().trimmed ();
    int const ports[] {config_.value ("iqOutPort", 50004).toInt (), config_.value ("iqOutPort2").toInt (), config_.value ("iqOutPort3").toInt ()};
    QString const key = QStringLiteral ("%1|%2|%3|%4").arg (hostText).arg (ports[0]).arg (ports[1]).arg (ports[2]);
    if (key == iqDestKey_) return;
    iqDestKey_ = key;
    for (auto& d : iqDests_) d.socket->deleteLater ();
    iqDests_.clear ();
    // indirizzo IP (o «localhost»): niente ricerca di nomi qui, bloccherebbe il thread della sorgente
    QHostAddress const host = hostText.isEmpty () || hostText.compare (QLatin1String ("localhost"), Qt::CaseInsensitive) == 0
      ? QHostAddress {QHostAddress::LocalHost} : QHostAddress {hostText};
    if (!host.isNull ())
      for (int port : ports)
        if (port > 0 && port < 65536 && std::none_of (iqDests_.begin (), iqDests_.end (), [port] (auto const& d) {return d.port == port;}))
          iqDests_.push_back ({host, quint16 (port), new QUdpSocket {this}});
    if (iqDests_.empty ())
      LOG_WARN ("SDR: uscita I/Q, indirizzo non valido: " << hostText << " (serve un indirizzo IP)");
    else
      LOG_INFO ("SDR: uscita I/Q verso " << iqDests_[0].host.toString () << ", porta " << iqDests_[0].port
                << (iqDests_.size () > 1 ? QStringLiteral (" e %1").arg (iqDests_[1].port) : QString {})
                << (iqDests_.size () > 2 ? QStringLiteral (" e %1").arg (iqDests_[2].port) : QString {}));
  }

  bool SdrAudioInput::iqOutFits () const
  {
    double const rf = LinradStream::roundCenter (config_.value ("iqOutCenterHz").toDouble ());
    double const fs = backend_->sampleRate ();
    return fs >= IqOut::OutRate && std::abs (iqIfOf (rf) - backend_->centerHz ()) + IqOut::HalfBand <= 0.5 * fs;
  }

  // IC8TEM-Claude (22/12, voce 565): il centro dell'SDR per l'uscita I/Q. Da sola, l'uscita vuole sempre lo zero del
  // ricevitore fuori dai 90 kHz di MAP65 e QMAP (prima, col centro della finestra uguale a quello dell'uscita, la riga dello
  // zero cadeva in mezzo alle stazioni). Con altri canali accesi ci si sposta solo se serve e se restano dentro anche loro.
  // Con IC-7610, TCI e KiwiSDR il centro e' quello della radio o del ricevitore: non si tocca.
  void SdrAudioInput::tuneForIqOut (double ifMain, double if2)
  {
    double const rf = LinradStream::roundCenter (config_.value ("iqOutCenterHz").toDouble ());
    if (!config_.value ("iqOut").toBool () || rf <= 0 || qoOn_) return;
    if (tap_.on ())                    // voce 821: una volta sola, la banda non c'entra
      {
        double const c = iftap::sdrCentre (tap_, backend_->sampleRate ());
        if (iftap::reaches (tap_, backend_->centerHz (), backend_->sampleRate ()) && (iqOutTuned_ == 0 || std::abs (c - iqOutTuned_) < 500.0)) return;
        if (!backend_->setCenterHz (c)) return;
        iqOutTuned_ = c;
        LOG_INFO ("SDR: centro " << qint64 (backend_->centerHz ()) << " Hz, fermo sulla IF della radio (" << qint64 (tap_.ifHz) << " Hz"
                  << (tap_.inverted ? ", spettro invertito" : "") << ")");
        return;
      }
    if (backend_->name () == "ic7610" || backend_->name () == "tci" || backend_->tracksDial ()) return;
    std::vector<std::pair<double, double>> others;
    auto add = [&others] (double dialIf) {others.emplace_back (dialIf + 50.0, dialIf + 4950.0);};
    if (channel_ && dialRf_ > 0) add (ifMain);
    if (channel2_) add (if2);
    auto const needed = others;        // voce 829: la banda larga ci sta se puo', ma MAP65 e QMAP vengono prima di lei
    for (auto const& v : wideDials_) add (wideIfOf (v.toDouble ()));
    double center = 0;
    if (!iqOutCenter (iqIfOf (rf), backend_->sampleRate (), others, center)
        && !iqOutCenter (iqIfOf (rf), backend_->sampleRate (), needed, center)) return;
    // il ppm e il LO possono ritoccare il centro di pochi Hz: non si risintonizza per cosi' poco
    if (others.empty () ? iqOutFits () && std::abs (center - iqOutTuned_) < 500.0 : iqOutFits ()) return;
    if (!backend_->setCenterHz (center)) return;
    iqOutTuned_ = center;
    if (channel_) channel_->setCenter (backend_->centerHz ());
    if (channel2_) channel2_->setCenter (backend_->centerHz ());
    LOG_INFO ("SDR: centro " << qint64 (backend_->centerHz ()) << " Hz per l'uscita I/Q");
  }

  int SdrAudioInput::iqOutState () const
  {
    if (!backend_ || !iqOut_) return IqOutOff;
    if (!iqOut_->rateOk ()) return IqOutRateTooLow;
    if (tap_.on () ? !iftap::reaches (tap_, backend_->centerHz (), backend_->sampleRate ()) : !iqOut_->inBand ()) return IqOutOutOfBand;
    return iqDests_.empty () ? IqOutBadAddress : IqOutSending;
  }

  void SdrAudioInput::reportIqOut (int state)
  {
    qint64 const now = QDateTime::currentMSecsSinceEpoch ();
    qint64 const dt = now - iqStatusMs_;
    int const packets = dt >= 500 && dt < 60000 ? int (iqPackets_ * 1000 / dt) : 0;
    iqStatusMs_ = now;
    iqPackets_ = 0;
    iqOutSent_ = state;
    double const noise = iqStream_ ? iqStream_->noise () : 0.0;
    Q_EMIT iqOutStatus (state, backend_ ? backend_->label () : QString {}, backend_ ? backend_->sampleRate () : 0.0,
                        !backend_ ? 0.0 : tap_.on () ? backend_->centerHz () : iqCenterHz () + iqLo (), iqOutRf_, noise > 0 ? 20 * std::log10 (noise) : 0.0,
                        packets);
    auto const items = state == IqOutOff ? QList<int> {} : tapItems ();
    if (items != tapSent_) Q_EMIT iqOutTap (tapSent_ = items);
  }

  // IC7610, TCI e KiwiSDR: il centro e' la radio, o un ricevitore lontano. Una DLL che comanda la radio si riconosce anche solo aprendola
  iftap::Tap SdrAudioInput::wantedTap () const
  {
    iftap::Tap const t {config_.value ("iqOutIfHz").toDouble (), config_.value ("iqOutIfInverted").toBool ()};
    if (!backend_ || !iqOutOnTheIf (config_) || backend_->centerIsRadio () || backend_->tracksDial ()) return {};
    return t;
  }

  double SdrAudioInput::tapRadioHz () const
  {
    double const written = config_.value ("iqOutCenterHz").toDouble ();
    if (dialRf_ <= 0) return written;
    return iftap::radioRf ({dialRf_, radioShift_, radioStation_, config_.value ("iqOutLoHz").toDouble ()}, written);
  }

  bool SdrAudioInput::iqOutRuns () const
  {
    return iqOut_ && (iqOut_->inBand () || (tap_.on () && iqOut_->rateOk ()));
  }

  QList<int> SdrAudioInput::tapItems () const
  {
    iftap::Facts f;
    f.tap = {config_.value ("iqOutIfHz").toDouble (), config_.value ("iqOutIfInverted").toBool ()};
    if (!backend_ || !f.tap.on ()) return {};
    f.fs = backend_->sampleRate ();
    f.open = !backend_->opening ();
    f.centreIsRadio = f.open && !tap_.on ();
    f.centreRead = backend_->centerRead ();
    f.sdrHz = backend_->centerHz ();
    f.byHand = dialRf_ <= 0 || config_.value ("iqOutByHand").toBool ();
    f.radioAnswers = !config_.value ("iqOutRadioSilent").toBool ();
    f.txKnown = dialRf_ > 0;
    f.othersOff = config_.value ("iqOutIfOthers").toBool ();
    QList<int> items;
    for (auto i : iftap::check (f)) items << int (i);
    return items;
  }

  double SdrAudioInput::lo () const
  {
    return config_.value ("loOffsetHz").toDouble () + (qoOn_ ? qoDrift_ : 0.0);
  }

  // Oscillatore con cui si apre una DLL che porta la radio dove le si dice (voci 806, 829 e 833): sbagliato, la sposterebbe
  double SdrAudioInput::startLo () const
  {
    return config_.value (!sdrMain_ && !config_.value ("ch2Enabled").toBool () && config_.contains ("wideLoHz") ? "wideLoHz" : "loOffsetHz").toDouble ();
  }

  // IC8TEM-Claude (29/12, voce 829, IK0NHT: «non deve poter confondere eventuale ascolto con transverter»): la linguetta HF ha
  // sempre 0, quella VHF il suo. Con quello della ricezione i canali HF finivano 116 MHz piu' in la' e non si sentiva niente
  double SdrAudioInput::wideLo () const
  {
    return config_.value ("wideLoHz", config_.value ("loOffsetHz")).toDouble () + (qoOn_ ? qoDrift_ : 0.0);
  }

  double SdrAudioInput::wideIfOf (double rfHz) const
  {
    return nbm::sdrcal::correctIf (rfHz - wideLo (), ppmEff ());
  }

  // L'IC-7610 e' centrata sulla frequenza della radio: quella mostrata, meno lo stesso oscillatore dei canali
  double SdrAudioInput::wideCenterHz () const
  {
    if (backend_->name () != "ic7610" || dialRf_ <= 0) return backend_->centerHz ();
    return dialRf_ - config_.value ("wideLoHz", config_.value ("loOffsetHz")).toDouble ();
  }

  // IC8TEM-Claude (22/12, voce 565, IC8TEM: «sdrplay, le extio, ic7610 per uso di map65 e qmap»): l'uscita I/Q ha il suo
  // oscillatore (config iqOutLoHz): quello della ricezione (loOffsetHz) puo' essere di un'altra banda o dell'LNB del QO-100
  double SdrAudioInput::iqLo () const
  {
    return config_.value ("iqOutLoHz", config_.value ("loOffsetHz")).toDouble () + (qoOn_ ? qoDrift_ : 0.0);
  }

  double SdrAudioInput::iqIfOf (double rfHz) const
  {
    return nbm::sdrcal::correctIf (tap_.on () ? iftap::sdrOf (tap_, tapRadioHz (), rfHz) : rfHz - iqLo (), ppmEff ());
  }

  // Dove sta davvero il centro del ricevitore, per l'uscita I/Q. L'IC-7610 e' centrato sul suo Main, cioe' sulla frequenza
  // vera della radio: quella mostrata piu' il transverter delle Impostazioni e la correzione Doppler (radioShift_). Se supera
  // i 60 MHz, dove la radio non arriva, il transverter lo conta gia' lei e si toglie qui
  double SdrAudioInput::iqCenterHz () const
  {
    if (backend_->name () != "ic7610" || dialRf_ <= 0) return backend_->centerHz ();
    double const radio = dialRf_ + radioShift_;
    return radio > 60.0e6 ? radio - iqLo () : radio;
  }

  // IC8TEM-Claude (12/12, voce 392, IC8TEM: «1 2 3» sulle funzioni di JTSkimmer, F2): correzione del quarzo dell'SDR.
  // Prima c'era solo il ppm=… nell'indirizzo di rtl_tcp: con gli altri motori un SDR che sbaglia di 10 ppm a 28 MHz
  // metteva le decodifiche 280 Hz fuori. Non si applica due volte: col QO-100 la deriva la misura gia' il beacon (lo
  // spettro e' senza correzione), con IC-7610 e TCI l'I/Q viene dalla radio (si calibra la radio), con rtl_tcp il ppm=
  // dell'indirizzo lo corregge gia' l'apparecchio.
  double SdrAudioInput::ppmEff () const
  {
    double const p = config_.value ("ppm", 0.0).toDouble ();
    if (p == 0.0 || qoOn_) return 0.0;
    auto const b = config_.value ("backend").toString ();
    if (b == "tci" || b.startsWith ("ic7610")) return 0.0;
    if (b.startsWith ("kiwisdr")) return 0.0;  // voce 44b: il KiwiSDR e' tenuto in passo dal GPS (si corregge da se')
    if (b == "rtl_tcp" && config_.value ("device").toString ().contains ("ppm=", Qt::CaseInsensitive)) return 0.0;
    return qBound (-500.0, p, 500.0);
  }

  double SdrAudioInput::ifOf (double rfHz) const
  {
    return nbm::sdrcal::correctIf (rfHz - lo (), ppmEff ());
  }

  void SdrAudioInput::resetQo100Drift ()
  {
    qoDrift_ = 0;
    qoFilter_.reset (0);
    LOG_INFO ("QO-100: correzione del beacon azzerata");
    applyDial ();
  }

  // IC8TEM-Claude (9/12, QO-100): spettro dell'I/Q e misura del beacon PSK (deriva dell'LNB)
  void SdrAudioInput::qo100Measure ()
  {
    if (!qoOn_ || !backend_) return;
    qint64 const now = QDateTime::currentMSecsSinceEpoch ();
    if (now - qoLastMs_ < 250) return;
    qoLastMs_ = now;
    double const fs = backend_->sampleRate ();
    if (fs <= 0) return;
    size_t N = 4096;
    while (N < (size_t (1) << 16) && fs / double (N) > 20.0) N <<= 1;   // bin di ~15-20 Hz
    std::vector<std::complex<float>> x;
    {
      QMutexLocker lock {&mutex_};
      size_t const want = std::min (qoFill_, N * 4);
      if (want < N) return;
      x.resize (want);
      size_t const mask = qoRing_.size () - 1;
      size_t start = (qoPos_ + qoRing_.size () - want) & mask;
      for (size_t i = 0; i < want; ++i) x[i] = qoRing_[(start + i) & mask];
    }
    auto const p = nbm::qo100::powerSpectrum (x.data (), x.size (), N, 4);
    if (p.empty ()) return;
    double const binHz = fs / double (N);
    double const loRaw = config_.value ("loOffsetHz").toDouble ();
    double const freq0Rf = backend_->centerHz () - fs / 2.0 + loRaw;   // RF senza correzione
    double const beacon = config_.value ("qo100BeaconHz", double (nbm::qo100::kBeaconPsk)).toDouble ();
    double const search = config_.value ("qo100SearchHz", 25000.0).toDouble ();
    auto const fix = nbm::qo100::findBeacon (p, freq0Rf, binHz, beacon, search);
    bool const track = config_.value ("qo100Track", true).toBool ();
    if (qoFilter_.add (fix) && track)
      {
        double const before = qoDrift_;
        qoDrift_ = qoFilter_.value ();
        if (std::abs (qoDrift_ - before) >= 1.0)
          {
            static qint64 lastLog = 0;
            if (now - lastLog > 60000 || std::abs (qoDrift_ - before) > 500)
              {
                lastLog = now;
                LOG_INFO ("QO-100: beacon a " << qint64 (fix.rfHz) << " Hz, deriva LNB " << qint64 (qoDrift_) << " Hz, S/N "
                          << qRound (fix.snrDb) << " dB");
              }
            applyDial ();
          }
      }
    QVector<float> db;
    if (config_.value ("qo100Spectrum").toBool ())
      {
        db.resize (int (p.size ()));
        for (size_t i = 0; i < p.size (); ++i) db[int (i)] = float (10.0 * std::log10 (std::max (1e-20, p[i])));
      }
    Q_EMIT qo100Update (db, freq0Rf, binHz, fix.found, fix.offsetHz, fix.snrDb, qoFilter_.locked (), fix.inBand, qoDrift_);
  }

  void SdrAudioInput::pump ()
  {
    qo100Measure ();
    std::vector<short> out, out2;
    std::vector<QVector<short>> wideOut;
    // IC8TEM-Claude (13/12, voce 380, punto 5): l'ora dei campioni del secondo canale e dei canali larghi e' quella
    // d'arrivo dell'ultimo blocco I/Q (presa nello stesso giro di mutex in cui si prendono i campioni), non quella di
    // questo giro del timer: con il thread occupato (canalizzazione, PC lento) il timer arriva tardi e i campioni
    // finivano nel periodo dopo, o il periodo partiva spostato (DT falso).
    qint64 blockMs = 0;
    {
      QMutexLocker lock {&mutex_};
      out.swap (pending_);
    }
    {
      QMutexLocker lock {&outMutex_};             // voce 380, revisione: non mutex_ (giro breve, niente attese)
      blockMs = iqArrivalMs_;
      // voce 380, punto 1: secondo canale e canali larghi escono gia' a 12 kHz dal canalizzatore (filtrati), niente
      // piu' 1 campione su 4
      out2.swap (pending2_);
      for (auto& p : pendingWide_)
        {
          wideOut.emplace_back (int (p.size ()));
          std::copy (p.begin (), p.end (), wideOut.back ().begin ());
          p.clear ();
        }
    }
    // IC8TEM-Claude (12/12, voce 392, IC8TEM: «1 2 3» sulle funzioni di JTSkimmer, F20): durante la propria TX (e per
    // mezzo secondo dopo) l'SDR con l'antenna in comune sente solo il proprio segnale: i canali della banda larga e il
    // secondo canale che stanno sulla banda della radio ricevono zeri al posto dell'audio. Zeri e non campioni scartati
    // (revisione): cosi' i tempi del periodo restano giusti (prima i campioni dopo la pausa si attaccavano a quelli di
    // prima e il DT diventava falso); WideWatch non decodifica un periodo soprattutto muto (CPU risparmiata, niente
    // righe false). Niente pausa col QO-100 (si riceve in full duplex). JTSkimmer ha una pausa simile (spenta di serie,
    // ferma tutto); qui la si spegne nella finestra Sorgente SDR.
    qint64 const nowMs = QDateTime::currentMSecsSinceEpoch ();
    // IC8TEM-Claude (16/12, voce 44b S7, KiwiSDR): il ritardo di rete del motore si toglie dall'ora dei campioni.
    // Canale principale: nel descrittore del Detector, che lo toglie dall'ora d'arrivo; secondo canale e canali larghi:
    // dalla loro ora. Un solo valore per tutti, cambiato solo se si sposta di almeno 300 ms e, dopo il primo, al massimo
    // ogni 5 minuti: a ogni cambio il Detector ricomincia il periodo (revisione: con 100 ms e una volta al minuto la
    // mediana di Internet faceva perdere fino a un periodo FT8 su quattro; 300 ms di DT l'FT8 li regge).
    qint64 const latency = backend_ ? backend_->latencyMs () : 0;
    if (qAbs (latency - latencyApplied_) >= 300 && (latencyChangedMs_ == 0 || nowMs - latencyChangedMs_ >= 300000))
      {
        LOG_INFO ("SDR: ritardo della sorgente " << latency << " ms (prima " << latencyApplied_ << ") tolto dall'ora dei campioni");
        latencyApplied_ = latency;
        latencyChangedMs_ = nowMs;
        if (sdrMain_)
          {
            AudioStreamDescriptor d = descriptor_;
            d.arrival_latency_ms = latency;
            setStreamDescriptor (d);
          }
      }
    qint64 const stampMs = (blockMs > 0 && blockMs <= nowMs ? blockMs : nowMs) - latencyApplied_;   // voce 380, punto 5
    bool const txMute = !qoOn_ && !config_.value ("satDuplex").toBool ()   // voce 660: trasmetto su un'altra banda
      && nbm::sdrcal::txPaused (config_.value ("txPause", true).toBool (), tx_, nowMs, txEndMs_);
    if (txMute != txMuted_)
      {
        txMuted_ = txMute;
        if (!wideOut.empty () || channel2_)
          LOG_INFO ("SDR: " << (txMute ? "TX, canali SDR sulla banda della radio in pausa" : "fine TX, canali SDR ripresi"));
      }
    if (!suspended_)
      for (size_t w = 0; w < wideOut.size (); ++w)
        if (!wideOut[w].isEmpty ())
          {
            if (txMute && nbm::sdrcal::sameBand (wideDials_.value (int (w)).toDouble (), dialRf_)) wideOut[w].fill (0);
            Q_EMIT wideChannel (int (w), wideOut[w], stampMs);
          }
    if (!out2.empty () && !suspended_)
      {
        QVector<short> v (int (out2.size ()));   // voce 380: gia' a 12 kHz
        double const rf2 = config_.value ("ch2FollowDial").toBool () ? dialRf_ : config_.value ("ch2DialHz").toDouble ();
        bool const mute2 = txMute && nbm::sdrcal::sameBand (rf2, dialRf_);
        for (int i = 0; i < v.size (); ++i) v[i] = mute2 ? short (0) : out2[size_t (i)];
        Q_EMIT secondChannel (v, stampMs);
      }
    // IC8TEM-Claude (16/12, voce 380, punto 3): spia del thread dei canali secondari ogni 30 s (prima la spia
    // «canalizzazione lenta» guardava un blocco alla volta e non contava il secondo canale)
    if (nowMs - sideLogMs_ >= 30000)
      {
        sideLogMs_ = nowMs;
        qint64 const busy = sideBusyNs_.exchange (0), audio = sideAudioNs_.exchange (0), drop = sideDropped_.exchange (0);
        if (audio > 0 && busy * 10 > audio * 7)
          LOG_WARN ("SDR: canali secondari lenti, " << busy * 100 / audio << "% del tempo reale (" << wideOut.size ()
                    << " canali larghi" << (channel2_ ? ", secondo canale" : "") << (iqOut_ ? ", uscita I/Q" : "") << ")");
        if (drop > 0)
          LOG_WARN ("SDR: canali secondari indietro, " << drop << " campioni I/Q scartati in 30 s (PC lento o troppi canali)");
      }
    {
      // voce 821: la radio puo' essersi fermata mentre il centro nuovo aspettava il suo turno. Prima di prendere l'I/Q pronto, che
      // e' ancora della frequenza di prima
      if (tap_.on () && iqOut_ && iqOutRf_ != follower_.follow (tap_, tapRadioHz (), backend_->centerHz (), backend_->sampleRate (), QDateTime::currentMSecsSinceEpoch (), tapErrHz_))
        applyDial ();
      std::vector<std::complex<float>> iq, iqB;
      {
        QMutexLocker lock {&outMutex_};
        iq.swap (pendingIq_);
        iqB.swap (pendingIqB_);
      }
      // voce 565: a ogni giro, anche senza campioni (il silenzio lo mette LinradStream) e a Monitor spento
      sendIqOut (iq, iqB, iftap::txMute (tap_, txMute, txMute && nbm::sdrcal::txInOutput (iqOutRf_, iqLo (), dialRf_, dialRf_ + radioShift_)));
    }
    // IC8TEM-Claude (11/12, voce 13): senza canale principale (secondo canale, banda larga) nel registro non c'era
    // niente sul flusso: ora si contano i campioni I/Q ogni minuto e si scrive subito un minuto vuoto (flusso fermo),
    // altrimenti una riga ogni 10 minuti (registro corto)
    if (!sdrMain_ && backend_)
      {
        qint64 const now = QDateTime::currentMSecsSinceEpoch ();
        if (now - iqLogMs_ >= 60000)
          {
            qint64 n = 0;
            {
              QMutexLocker lock {&mutex_};
              n = iqIn_;
              iqIn_ = 0;
            }
            if (n == 0 || now - iqLoggedMs_ >= 600000)
              {
                LOG_INFO ("SDR " << backend_->name () << " (secondo canale/banda larga): " << n << " campioni I/Q in "
                          << (now - iqLogMs_) / 1000 << " s, " << wideOut.size () << " canali larghi");
                iqLoggedMs_ = now;
              }
            iqLogMs_ = now;
          }
      }
    if (out.empty () || !sink_ || !sdrMain_ || suspended_) return;
    QElapsedTimer w;
    w.start ();
    sink_->write (reinterpret_cast<char const *> (out.data ()), qint64 (out.size () * sizeof (short)));
    if (w.elapsed () > 200) LOG_WARN ("SDR: scrittura nel Detector lenta, " << w.elapsed () << " ms");
    frames_ += qint64 (out.size ());
    static qint64 lastLog = 0;
    qint64 const now = QDateTime::currentMSecsSinceEpoch ();
    if (now - lastLog > 60000)
      {
        lastLog = now;
        LOG_INFO ("SDR: " << frames_ << " campioni a 48 kHz scritti, persi " << overflows_);
        logNoiseBlanker ("ogni minuto");
      }
  }

  // voce 50: NB-smart acceso dalla configurazione (nbSmart/nbSmartDb) o, se la chiave non c'e',
  // dalla variabile d'ambiente NBM_SDR_NBSMART ("1"/"on" = acceso a 14 dB, un numero = soglia in dB)
  void SdrAudioInput::applyNoiseBlanker ()
  {
    bool on = config_.value ("nbSmart", false).toBool ();
    double db = config_.value ("nbSmartDb", SmartBlanker::DefaultThresholdDb).toDouble ();
    if (!config_.contains ("nbSmart"))
      {
        auto const env = qEnvironmentVariable ("NBM_SDR_NBSMART").trimmed ().toLower ();
        bool num = false;
        double const v = env.toDouble (&num);
        on = env == "on" || env == "yes" || (num && v > 0);
        if (num && v >= 6) db = v;
      }
    double const fs = backend_ ? backend_->sampleRate () : 0.0;
    QMutexLocker lock {&mutex_};
    if (!on || fs <= 0)
      {
        if (nb_) LOG_INFO ("SDR: NB-smart spento");
        nb_.reset ();
        return;
      }
    if (nb_ && nb_->sampleRate () == fs)
      {
        if (nb_->thresholdDb () != db) nb_->setThresholdDb (db);
        return;
      }
    nb_.reset (new SmartBlanker {fs, db});
    LOG_INFO ("SDR: NB-smart acceso, soglia " << nb_->thresholdDb () << " dB, " << fs / 1000.0 << " kS/s, ritardo massimo "
              << nb_->maxLatency () << " campioni");
  }

  void SdrAudioInput::logNoiseBlanker (char const * when)
  {
    QMutexLocker lock {&mutex_};
    if (!nb_ || nb_->samples () <= 0) return;
    LOG_INFO ("SDR: NB-smart (" << when << "): " << nb_->pulses () << " impulsi tolti, "
              << 100.0 * double (nb_->blankedSamples ()) / double (nb_->samples ()) << "% dei campioni interpolati, "
              << nb_->longEvents () << " tratti alti lunghi lasciati stare");
  }

  void SdrAudioInput::suspend ()
  {
    if (!sdrMain_)
      {
        card_->suspend ();
        QMutexLocker lock {&mutex_};
        suspended_ = true;
        return;
      }
    {
      QMutexLocker lock {&mutex_};
      suspended_ = true;
      pending_.clear ();
    }
    if (sink_) sink_->finishInput ();
  }

  void SdrAudioInput::resume ()
  {
    if (!sdrMain_)
      {
        card_->resume ();
        QMutexLocker lock {&mutex_};
        suspended_ = false;
        return;
      }
    if (sink_) sink_->reset ();
    QMutexLocker lock {&mutex_};
    suspended_ = false;
  }

  void SdrAudioInput::stop ()
  {
    lastSink_ = nullptr;
    if (!sdrMain_) {card_->stop (); stopSdr (); return;}
    if (sink_) sink_->finishInput ();
    stopSdr ();
    sink_ = nullptr;
    clearStreamDescriptor ();
  }

  void SdrAudioInput::reset (bool reportDroppedFrames)
  {
    if (!sdrMain_) {card_->reset (reportDroppedFrames); return;}
    if (sink_) sink_->reset ();
  }
}

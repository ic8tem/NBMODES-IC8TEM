#ifndef NBM_VOLUME_WATCH_HPP__
#define NBM_VOLUME_WATCH_HPP__

// IC8TEM-Claude (16/12, voce 446, IC8TEM: «si nota che in ft8 c'è un progressivo abbassamento del volume di
// ricezione, che non trova giustificazione in un cambio delle impostazioni audio del sistema operativo»).
//
// Due aiuti per il registro verboso, senza timer fissi:
//
//  - watchVolume: una riga per ogni cambio di un volume (Vol RX, AGC software, Vol TX), con valore di prima, valore
//    di dopo e causa (rotella, cursore, tastiera, valore scritto, Vol RX automatico, programma). Prima c'era solo
//    «Volume RX: N dB» al rilascio del cursore trascinato: i cambi con la rotella non lasciavano traccia (nel
//    registro di IC8TEM Vol RX e' sceso da -9 a -18 dB fra il 07/12 e l'08/12 senza nessuna riga «Volume RX»).
//    I cambi ravvicinati (una rotellata di piu' scatti, un trascinamento) fanno una riga sola, 1,5 s dopo
//    l'ultimo: il timer a scatto singolo parte solo quando il volume cambia.
//
//  - AudioAvg: la media del livello audio in ricezione ogni 5 minuti, con banda, modo, Vol RX e AGC. Prima il
//    registro scriveva il livello solo quando cambiava fascia (basso, OK, alto): un calo lento dentro la fascia
//    OK (20-45 dB) non si vedeva. Si alimenta dalla spia del livello (nbmLevel, circa 12 volte al secondo) con
//    pochi conti; i secondi di trasmissione non contano. Se cambiano banda, modo, Vol RX o AGC la media in corso si
//    chiude subito, cosi' ogni riga descrive una sola regolazione.
//
// Le parti di decisione sono qui (senza registro) per le prove in tests/unit/common/test_nbm_volume_watch.cpp; il
// collegamento al registro e alla finestra principale sta in widgets/mainwindow_v446.cpp.

#include <algorithm>
#include <cmath>
#include <functional>

#include <QLocale>
#include <QObject>
#include <QSlider>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QVariant>
#include <QtGlobal>

#include "widgets/NbmWheelGuard.hpp"

namespace nbm
{
  // ---- righe dei cambi di volume -------------------------------------------------------------------------------

  namespace volumewatch
  {
    // stato di un cursore sorvegliato: figlio del cursore, sparisce con lui
    class State final : public QObject
    {
    public:
      State (QSlider * s, QString const& name, double scale, int decimals, std::function<void (QString const&)> sink,
             int quietMs)
        : QObject {s}, name_ {name}, scale_ {scale}, dec_ {decimals}, sink_ {std::move (sink)}
      {
        setObjectName (QStringLiteral ("nbmVolumeWatch"));
        last_ = s->value ();
        lastBand_ = s->property ("nbmBand");
        timer_.setSingleShot (true);
        timer_.setInterval (quietMs);
        QObject::connect (&timer_, &QTimer::timeout, this, [this] {flush ();});
        QObject::connect (s, &QSlider::valueChanged, this, [this, s] (int v) {changed (s, v);});
      }

      // chiusura del programma meno di 1,5 s dopo un cambio: la riga in sospeso si scrive lo stesso (il registro
      // vive piu' a lungo della finestra principale, main.cpp)
      ~State () override
      {
        if (active_) flush ();
      }

      // il valore come lo mostra l'etichetta accanto al cursore (Vol TX e' in decimi di dB)
      QString text (int v) const
      {
        return QLocale::c ().toString (v / scale_, 'f', dec_);
      }

    private:
      void changed (QSlider * s, int v)
      {
        if (!active_)
          {
            // l'AGC software si ricarica per banda con i segnali bloccati: il valore «di prima» allora non e' noto
            QVariant const band = s->property ("nbmBand");
            fromKnown_ = band == lastBand_;
            lastBand_ = band;
            from_ = last_;
            causes_.clear ();
            active_ = true;
          }
        QString const cause = QString::fromLatin1 (volumeChangeCause ());
        if (!causes_.contains (cause)) causes_ << cause;
        last_ = v;
        timer_.start ();
      }

      void flush ()
      {
        active_ = false;
        if (fromKnown_ && from_ == last_) return;   // andato e tornato: niente da dire
        QString const from = fromKnown_ ? text (from_) : QStringLiteral ("?");
        if (sink_) sink_ (QStringLiteral ("%1 cambiato: %2 -> %3 dB (%4)")
                          .arg (name_, from, text (last_), causes_.join (QStringLiteral (", "))));
      }

      QString name_;
      double scale_;
      int dec_;
      std::function<void (QString const&)> sink_;
      QTimer timer_;
      int last_ {0};
      int from_ {0};
      bool fromKnown_ {true};
      bool active_ {false};
      QVariant lastBand_;
      QStringList causes_;
    };
  }

  // sorveglia un cursore di volume: una riga per ogni cambio (una sola se lo stesso cursore e' gia' sorvegliato)
  inline void watchVolume (QSlider * s, QString const& name, double scale, int decimals,
                           std::function<void (QString const&)> sink, int quietMs = 1500)
  {
    if (!s || s->findChild<volumewatch::State *> (QStringLiteral ("nbmVolumeWatch"), Qt::FindDirectChildrenOnly)) return;
    new volumewatch::State {s, name, scale, decimals, std::move (sink), quietMs};
  }

  // ---- potenza RF via CAT (voce 446, secondo commit) ------------------------------------------------------------

  // IC8TEM-Claude (16/12, voce 446): il cursore «Potenza» manda la potenza alla radio 300 ms dopo l'ultimo cambio;
  // il registro diceva solo «l'operatore chiede N%», anche quando era stata la rotella passata per caso. Qui il
  // valore di partenza (l'ultimo letto dalla radio o mandato) e le cause del gruppo di cambi, per una riga sola.
  // Con Hamlib la potenza si legge solo all'apertura e dopo ogni comando: se l'operatore gira la manopola della
  // radio, il «da» e' l'ultimo valore noto al programma, non quello vero.
  class RfPowerLog
  {
  public:
    // valore letto dalla radio o appena mandato: e' il «da» del prossimo gruppo di cambi
    void baseline (int percent)
    {
      if (!active_) base_ = percent;
    }

    void changed (char const * cause)
    {
      if (!active_)
        {
          from_ = base_;
          causes_.clear ();
          active_ = true;
        }
      QString const c = QString::fromLatin1 (cause ? cause : "programma");
      if (!causes_.contains (c)) causes_ << c;
    }

    // radio chiusa o riaperta (anche col gruppo di cambi in corso, comando mai partito): si riparte da zero
    void reset ()
    {
      active_ = false;
      causes_.clear ();
      base_ = from_ = -1;
    }

    // al momento del comando alla radio
    QString finish (int percent)
    {
      QString const why = causes_.isEmpty () ? QStringLiteral ("cursore") : causes_.join (QStringLiteral (", "));
      QString const line = (active_ && from_ >= 0 && from_ != percent)
        ? QStringLiteral ("Potenza RF: %1% -> %2% (%3), comando alla radio").arg (from_).arg (percent).arg (why)
        : QStringLiteral ("Potenza RF: %1% (%2), comando alla radio").arg (percent).arg (why);
      active_ = false;
      causes_.clear ();
      base_ = percent;
      return line;
    }

  private:
    int base_ {-1};
    int from_ {-1};
    bool active_ {false};
    QStringList causes_;
  };

  // ---- media del livello audio ogni 5 minuti ---------------------------------------------------------------------

  struct AudioSetting
  {
    QString band;
    QString mode;
    int rxGainDb {0};
    int attenDb {0};
    bool operator == (AudioSetting const& o) const
    {
      return rxGainDb == o.rxGainDb && attenDb == o.attenDb && band == o.band && mode == o.mode;
    }
    bool operator != (AudioSetting const& o) const {return !(*this == o);}
  };

  struct AudioSummary
  {
    AudioSetting setting;
    float meanDb {0};
    float minDb {0};
    float maxDb {0};
    float peakDb {0};
    int samples {0};
    qint64 spanMs {0};
  };

  class AudioAvg
  {
  public:
    static constexpr qint64 periodMs = 5 * 60 * 1000;   // una riga ogni 5 minuti
    static constexpr qint64 gapMs = 30 * 1000;          // Monitor fermo o scheda riaperta: la media si chiude
    static constexpr int minSamples = 24;               // circa 2 s di ricezione: meno non vale una riga
    static constexpr qint64 txTailMs = 1500;            // dopo la TX la radio e' ancora muta per un attimo

    // un campione della spia del livello; true se c'e' una riga da scrivere (in *out)
    bool feed (float db, float peakDb, bool tx, AudioSetting const& setting, qint64 nowMs, AudioSummary * out)
    {
      bool ready = false;
      // pausa lunga senza campioni (Monitor fermo, scheda riaperta, PC sospeso) o regolazione cambiata: chiude la
      // media in corso. La TX non e' una pausa: i suoi campioni arrivano (e non contano), cosi' in JT65 la media
      // non si chiude a ogni trasmissione
      if (n_ && (nowMs - lastCallMs_ > gapMs || nowMs < lastCallMs_ || (!tx && setting != setting_)))
        {
          ready = close (out);
        }
      lastCallMs_ = nowMs;
      if (tx) txMs_ = nowMs;
      // la trasmissione (anche Tune, PTT, file WAV) e la sua coda non contano
      if (tx || (txMs_ >= 0 && nowMs - txMs_ < txTailMs) || !std::isfinite (db) || !std::isfinite (peakDb))
        return ready;
      if (!n_)
        {
          setting_ = setting;
          startMs_ = nowMs;
          sum_ = 0;
          min_ = max_ = db;
          peak_ = peakDb;
        }
      sum_ += db;
      min_ = std::min (min_, db);
      max_ = std::max (max_, db);
      peak_ = std::max (peak_, peakDb);
      ++n_;
      lastMs_ = nowMs;
      if (!ready && nowMs - startMs_ >= periodMs) ready = close (out);
      return ready;
    }

    static QString line (AudioSummary const& s)
    {
      qint64 const sec = (s.spanMs + 500) / 1000;
      QString const span = sec >= 60 ? QStringLiteral ("%1 min").arg ((sec + 30) / 60) : QStringLiteral ("%1 s").arg (sec);
      return QStringLiteral ("AUDIO media %1: %2 dB (da %3 a %4, picco %5), %6 %7, Vol RX %8 dB, AGC %9 dB")
        .arg (span)
        .arg (qRound (s.meanDb)).arg (qRound (s.minDb)).arg (qRound (s.maxDb)).arg (qRound (s.peakDb))
        .arg (s.setting.band.isEmpty () ? QStringLiteral ("?") : s.setting.band, s.setting.mode)
        .arg (s.setting.rxGainDb).arg (s.setting.attenDb);
    }

  private:
    bool close (AudioSummary * out)
    {
      bool const enough = n_ >= minSamples;
      if (enough && out)
        {
          out->setting = setting_;
          out->meanDb = float (sum_ / n_);
          out->minDb = min_;
          out->maxDb = max_;
          out->peakDb = peak_;
          out->samples = n_;
          out->spanMs = lastMs_ - startMs_;
        }
      n_ = 0;
      return enough && out;
    }

    AudioSetting setting_;
    qint64 startMs_ {0};
    qint64 lastMs_ {0};
    qint64 lastCallMs_ {0};
    qint64 txMs_ {-1};
    double sum_ {0};
    float min_ {0};
    float max_ {0};
    float peak_ {0};
    int n_ {0};
  };

  // dB del volume RX dal guadagno lineare (RxGain.hpp tiene il fattore, non i dB)
  inline int linearToDb (float g)
  {
    return g > 0.f ? qRound (20.f * std::log10 (g)) : -999;
  }

  // ---- collegamento alla finestra principale (widgets/mainwindow_v446.cpp) ----------------------------------------

  // una riga nel registro per ogni cambio di Vol RX, AGC software e Vol TX (outAttenuation, in decimi di dB)
  void v446WatchVolumes (QSlider * rxGain, QSlider * rxAtten, QSlider * txAtten);

  // dalla spia del livello: ogni 5 minuti una riga «AUDIO media» (rxAtten porta la banda nella proprieta' nbmBand);
  // notLive: TX, Tune, PTT o audio da file (come nbmRxAutoFeed)
  void v446AudioFeed (float db, float peakDb, bool notLive, QString const& mode, QSlider const * rxAtten);
}

#endif

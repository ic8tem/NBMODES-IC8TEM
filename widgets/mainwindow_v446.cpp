// IC8TEM-Claude (16/12, voce 446, IC8TEM: «si nota che in ft8 c'è un progressivo abbassamento del volume di
// ricezione, che non trova giustificazione in un cambio delle impostazioni audio del sistema operativo»): il
// collegamento al registro verboso delle righe sui volumi e della media del livello audio. La logica e il perche'
// stanno in widgets/NbmVolumeWatch.hpp; la rotella solo dopo un clic in widgets/NbmWheelGuard.cpp.

#include "widgets/NbmVolumeWatch.hpp"

#include <QElapsedTimer>

#include "Audio/RxGain.hpp"
#include "Logger.hpp"

namespace nbm
{
  namespace
  {
    void logLine (QString const& line)
    {
      LOG_INFO (line.toStdString ());
    }
  }

  void v446WatchVolumes (QSlider * rxGain, QSlider * rxAtten, QSlider * txAtten)
  {
    watchVolume (rxGain, QStringLiteral ("Volume RX"), 1., 0, logLine);
    watchVolume (rxAtten, QStringLiteral ("AGC (attenuazione RX software)"), 1., 0, logLine);
    watchVolume (txAtten, QStringLiteral ("Vol TX (attenuazione)"), 10., 1, logLine);
  }

  void v446AudioFeed (float db, float peakDb, bool notLive, QString const& mode, QSlider const * rxAtten)
  {
    static AudioAvg avg;
    static QElapsedTimer clock;   // monotono: non salta con la correzione dell'orologio
    if (!clock.isValid ()) clock.start ();
    AudioSetting setting;
    if (rxAtten) setting.band = rxAtten->property ("nbmBand").toString ();
    setting.mode = mode;
    setting.rxGainDb = linearToDb (g_rx_gain.load (std::memory_order_relaxed));
    setting.attenDb = linearToDb (g_rx_atten.load (std::memory_order_relaxed));
    AudioSummary s;
    if (avg.feed (db, peakDb, notLive, setting, clock.elapsed (), &s)) logLine (AudioAvg::line (s));
  }
}

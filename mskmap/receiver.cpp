// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM, voce 820: vedi receiver.hpp
#include "mskmap/receiver.hpp"

#include <QDateTime>
#include <QElapsedTimer>
#include <QHostAddress>
#include <QMutexLocker>
#include <QUdpSocket>
#include <algorithm>
#include <cmath>
#include <cstring>
#include "Network/LinradPolarization.hpp"

namespace nbm
{
  namespace mskmap
  {
    Unpacked unpack (char const * bytes, int size, int receive)
    {
      Unpacked u;
      int constexpr Header = 24, Most = 1392;
      if (size <= Header || size > Header + Most) return u;
      std::int8_t kind;
      std::memcpy (&u.centerMHz, bytes, 8);
      std::memcpy (&u.block, bytes + 20, 2);
      std::memcpy (&kind, bytes + 22, 1);
      int const frame = kind == 1 ? 4 : kind == -1 || kind == 2 ? 8 : kind == -2 ? 16 : 0;
      if (!frame || (size - Header) % frame || !std::isfinite (u.centerMHz)) return u;
      int const n = (size - Header) / frame;
      alignas (8) char data[Most];
      std::memcpy (data, bytes + Header, std::size_t (size - Header));
      bool const shorts = LinradPolarization::toOne (data, kind, n, receive) == 1;
      // un campione si' e uno no col segno cambiato: la fila continua nel pacchetto dopo, e con un numero dispari conta il blocco
      int const odd = n & 1 ? u.block & 1 : 0;
      u.samples.resize (std::size_t (n));
      for (int i = 0; i < n; ++i)
        {
          float v[2];
          if (shorts)
            {
              std::int16_t s[2];
              std::memcpy (s, data + 4 * i, 4);
              v[0] = s[0];
              v[1] = s[1];
            }
          else std::memcpy (v, data + 8 * i, 8);
          if (!std::isfinite (v[0]) || !std::isfinite (v[1])) v[0] = v[1] = 0;
          float const sign = (i + odd) & 1 ? 1.f : -1.f;
          u.samples[std::size_t (i)] = {v[0] * sign, -v[1] * sign};
        }
      u.ok = true;
      return u;
    }

    // ---------------------------------------------------------------- Decoder

    Decoder::Decoder (QObject * parent)
      : QThread {parent}
    {
      setStackSize (8 << 20);                  // i decodificatori in Fortran; sul Mac un thread ne ha mezzo mega
      qRegisterMetaType<nbm::mskmap::Line> ();
      qRegisterMetaType<nbm::mskmap::State> ();
      qRegisterMetaType<QVector<float>> ();
    }

    Decoder::~Decoder () {stop ();}

    void Decoder::stop ()
    {
      {
        QMutexLocker lock {&mutex_};
        stop_ = true;
        more_.wakeAll ();
      }
      wait ();
    }

    Channels channelsFor (double centerMHz, double low, double high)
    {
      double const c = std::round (centerMHz * 1e6), first = std::ceil ((c - HalfBand - Audio) / 1000) * 1000 + Audio - c;
      double const a = std::floor ((c + low + 500 - Audio) / 1000) * 1000 + Audio - c, b = std::ceil ((c + high - 500 - Audio) / 1000) * 1000 + Audio - c;
      double const from = std::max (first, a);
      return {from, std::max (from, std::min (HalfBand, b))};
    }

    void Decoder::setRange (double low, double high)
    {
      QMutexLocker lock {&mutex_};
      low_ = qBound (-HalfBand - Audio, low, HalfBand - Audio - 1000);
      high_ = qBound (low_ + 1000, high, HalfBand - Audio);
      changed_ = true;
      more_.wakeAll ();
    }

    void Decoder::push (std::vector<std::complex<float>> const& samples, double centerMHz, qint64 utcMs, qint64 lostPackets)
    {
      QMutexLocker lock {&mutex_};
      if (centerMHz != center_)
        {
          queue_.clear ();                     // un altro pezzo di banda
          center_ = centerMHz;
          jumped_ = true;
        }
      queue_.insert (queue_.end (), samples.begin (), samples.end ());
      // indietro di 10 s: si butta il vecchio, meglio poco ritardo che tutto in ritardo. Lo si fa qui: con la CPU tutta presa da altri il
      // thread di decodifica, a bassa priorita', puo' restare fermo per minuti, e la coda crescerebbe di 46 MB al minuto
      std::size_t const hop = Engine::Hop * std::size_t (Rate / 12000), most = std::size_t (10 * Rate);
      if (queue_.size () > most)
        {
          std::size_t const n = std::min (queue_.size () / hop, (queue_.size () - most + hop - 1) / hop);
          queue_.erase (queue_.begin (), queue_.begin () + std::ptrdiff_t (n * hop));
          skipped_ += qint64 (n);
        }
      endMs_ = utcMs;
      lostPackets_ = lostPackets;
      more_.wakeAll ();
    }

    double Decoder::waiting ()
    {
      QMutexLocker lock {&mutex_};
      return double (queue_.size ()) / Rate;
    }

    void Decoder::run ()
    {
      std::unique_ptr<Engine> engine;
      PingList pings;
      Engine::Config config;
      config.ratio = int (Rate / 12000);
      int const block = Engine::Block * config.ratio, hop = Engine::Hop * config.ratio;
      std::vector<std::complex<float>> x (std::size_t (block), std::complex<float> {});
      State s;
      bool fast = false;                       // niente medie lunghe: il PC non ce la fa
      qint64 busyNs = 0, told = 0;
      double stream = 0;                       // secondi di flusso dall'inizio
      QElapsedTimer clock, since;
      clock.start ();
      since.start ();
      auto const tell = [&] {
          s.load = int (100.0 * double (busyNs) / double (qMax<qint64> (1, since.nsecsElapsed ())) + 0.5);
          s.slow = fast;
          Q_EMIT state (s);
          busyNs = 0;
          since.restart ();
          told = clock.elapsed ();
        };
      for (;;)
        {
          double center;
          qint64 firstMs = 0;
          bool rebuilt = false;
          {
            QMutexLocker lock {&mutex_};
            if (!stop_ && !changed_ && int (queue_.size ()) < block && !more_.wait (&mutex_, 1500) && s.receiving)
              {
                s.receiving = false;
                lock.unlock ();
                tell ();
                continue;
              }
            if (stop_) return;
            if (changed_ || !engine)
              {
                changed_ = false;
                rebuilt = true;
              }
            if (int (queue_.size ()) < block && !rebuilt) continue;
            stream += double (skipped_) * hop / Rate;
            s.lostBlocks += skipped_;
            skipped_ = 0;
            // indietro di 3 s: senza medie lunghe
            if (queue_.size () > std::size_t (3 * Rate)) fast = true;
            else if (queue_.size () < std::size_t (block + hop)) fast = false;
            if (jumped_)
              {
                jumped_ = false;
                rebuilt = true;
              }
            center = center_;
            double const low = low_ + Audio, high = high_ + Audio;
            s.lostPackets = lostPackets_;
            bool const ready = int (queue_.size ()) >= block;
            if (ready)
              {
                firstMs = endMs_ - qint64 (double (queue_.size ()) / Rate * 1000);
                std::copy (queue_.begin (), queue_.begin () + block, x.begin ());
                queue_.erase (queue_.begin (), queue_.begin () + hop);
              }
            lock.unlock ();
            if (rebuilt)
              {
                auto const channels = channelsFor (center, low, high);
                config.low = channels.low;
                config.high = channels.high;
                engine.reset ();
                engine.reset (new Engine {config});
                pings.restart ();
              }
            if (!ready) continue;
          }
          QElapsedTimer work;
          work.start ();
          s.receiving = true;
          s.centerMHz = center;
          s.silent = std::all_of (x.begin (), x.end (), [] (std::complex<float> const& v) {return v == std::complex<float> {};});
          engine->setLongAverages (!fast);
          for (auto const& d : engine->process (x.data (), stream))
            {
              bool isNew = false;
              auto const& p = pings.add (d, &isNew);
              Line l;
              l.id = p.id;
              l.utcMs = firstMs + qint64 ((p.from - stream) * 1000);
              l.mhz = center + (p.hz - Audio) / 1e6;
              l.db = qBound (-20, qRound (p.db), 60);
              l.ms = qRound ((p.to - p.from) * 1000);
              l.frames = p.frames;
              l.message = QString::fromLatin1 (p.message.c_str ());
              Q_EMIT decoded (l, isNew);
            }
          auto const power = engine->spectrum (-HalfBand, HalfBand, Columns);
          QVector<float> copy (int (power.size ()));
          std::copy (power.begin (), power.end (), copy.begin ());
          if (!s.silent) Q_EMIT spectrum (copy, center);
          busyNs += work.nsecsElapsed ();
          stream += hop / Rate;
          if (clock.elapsed () - told > 1000) tell ();
        }
    }

    // ---------------------------------------------------------------- Port

    Port::Port (int port, bool onlyHere, Decoder * decoder, QObject * parent)
      : QThread {parent}
      , port_ {port}
      , onlyHere_ {onlyHere}
      , decoder_ {decoder}
    {
    }

    Port::~Port ()
    {
      stop_ = true;
      wait ();
    }

    void Port::run ()
    {
      QUdpSocket socket;
      // Linrad puo' stare su un altro PC e si ascolta su tutte le schede; se no solo su questo, e il firewall non chiede niente
      if (!socket.bind (onlyHere_ ? QHostAddress::LocalHost : QHostAddress::AnyIPv4, quint16 (port_), QUdpSocket::DontShareAddress))
        {
          Q_EMIT failed (tr ("UDP port %1 is used by another program.").arg (port_));
          return;
        }
      socket.setSocketOption (QAbstractSocket::ReceiveBufferSizeSocketOption, 4 << 20);
      std::vector<std::complex<float>> batch;
      char bytes[2048];
      bool first = true;
      std::uint16_t next = 0;
      double center = 0;
      qint64 lost = 0;
      QElapsedTimer quiet;
      quiet.start ();
      auto const flush = [&] {
          if (!batch.empty ()) decoder_->push (batch, center, QDateTime::currentMSecsSinceEpoch (), lost);
          batch.clear ();
        };
      while (!stop_)
        {
          if (!socket.hasPendingDatagrams () && !socket.waitForReadyRead (100)) continue;
          while (socket.hasPendingDatagrams ())
            {
              auto const size = socket.readDatagram (bytes, sizeof bytes);
              if (size < 0) break;
              auto u = unpack (bytes, int (size), LinradPolarization::current ().receive);
              if (!u.ok) continue;
              if (quiet.restart () > 2000) first = true;
              if (u.centerMHz != center)
                {
                  flush ();
                  center = u.centerMHz;
                  first = true;
                }
              int const gap = first ? 0 : std::uint16_t (u.block - next);
              // pochi pacchetti persi diventano silenzio, i tempi restano giusti; un salto lungo e' una pausa della sorgente
              if (gap > 0 && gap < 1000)
                {
                  lost += gap;
                  batch.resize (batch.size () + std::size_t (gap) * u.samples.size ());
                }
              next = std::uint16_t (u.block + 1);
              first = false;
              batch.insert (batch.end (), u.samples.begin (), u.samples.end ());
              if (batch.size () > 48000) flush ();
            }
          flush ();
        }
    }
  }
}

#include "moc_receiver.cpp"

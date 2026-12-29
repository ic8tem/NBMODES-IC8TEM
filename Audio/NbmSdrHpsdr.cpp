// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (29/12, voce 813, IC8TEM: «voglio implementare quanti più sdr in map65 e qmap»): ricevitori in rete col protocollo 1
// di openHPSDR: Hermes-Lite 2, ANAN/Hermes/Angelia/Orion, Red Pitaya. SOLA RICEZIONE: vedi NbmSdrHpsdr.hpp. I pacchetti di comando
// escono da un posto solo, send (), che non manda niente se receiveOnly () dice di no.
//
// open (), close (), setCenterHz () e setControl () girano nel thread di WorkerBackend (voce 707); la rete tutta in loop (), un
// thread suo. Con dualPol due ricevitori della scheda, uno per convertitore, sullo stesso orologio.
#include "Audio/NbmSdrHpsdr.hpp"
#include "Audio/NbmSdrInput.hpp"
#include "Audio/NbmSdrWorker.hpp"

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QNetworkInterface>
#include <QStringList>
#include <QUdpSocket>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <complex>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>
#include "Logger.hpp"
#include "qt_helpers.hpp"

namespace nbm
{
  std::unique_ptr<IqBackend> makeHpsdrBackend ();

  namespace
  {
    using Complex = std::complex<float>;

    class HpsdrBackend final : public IqBackend
    {
    public:
      ~HpsdrBackend () override {close ();}
      QString name () const override {return "hpsdr";}
      double sampleRate () const override {return rate_;}
      double centerHz () const override {return center_;}
      int channels () const override {return dual_ ? 2 : 1;}
      bool keepsTrying () const override {return true;}      // scheda spenta o cavo di rete staccato: ci riprova loop ()

      static double rateFor (QVariantMap const& config) {return hpsdr::pickRate (config.value ("rate", 192000).toDouble ());}

      bool open (QVariantMap const& config, QString * error) override
      {
        dual_ = config.value ("dualPol").toBool ();
        rate_ = rateFor (config);
        center_ = config.value ("centerHz").toDouble ();
        saved_ = config.value ("controls").toMap ();
        address_ = hpsdr::parseDevice (config.value ("device").toString ());
        if (!address_.ok)
          {
            if (error) *error = QCoreApplication::translate ("nbm::SdrAudioInput", "HPSDR: cannot read the address \"%1\" (example: 192.168.1.20; empty = automatic search)").arg (config.value ("device").toString ());
            return false;
          }
        stop_ = false;
        opened_ = false;
        error_.clear ();
        thread_ = std::thread {[this] {loop ();}};
        std::unique_lock<std::mutex> lock {mutex_};
        answer_.wait (lock, [this] {return opened_;});
        if (error_.isEmpty ()) return true;
        if (error) *error = error_;
        lock.unlock ();
        close ();
        return false;
      }

      void close () override
      {
        stop_ = true;
        if (thread_.joinable ()) thread_.join ();
      }

      bool setCenterHz (double hz) override
      {
        if (!(hz >= 0 && hz <= board_.maxHz ())) return false;
        center_ = hz;
        tune_ = true;
        return true;
      }

      void setControl (QString const& id, int option) override
      {
        auto const list = controlList ();
        if (!list.isEmpty () && list[0].id == id && option >= 0 && option < list[0].options.size ()) level_ = option;
        if (onControls) onControls (controlList ());
      }

    private:
      static int constexpr ReplyMs = 500, SettleMs = 100, CommandMs = 5, SilentMs = 2000, RetryMinMs = 2000, RetryMaxMs = 10000;
      static int constexpr LiteGain = 32;                     // +20 dB, il solito della Hermes-Lite 2

      struct Found
      {
        hpsdr::Board board;
        QHostAddress host;
        quint16 port {0};
      };

      // ---- comandi ----

      void send (QUdpSocket& s, char const * packet)
      {
        if (!hpsdr::receiveOnly (packet))
          {
            if (!refused_) LOG_ERROR ("HPSDR: pacchetto di comando non di sola ricezione, non mandato");
            refused_ = true;
            return;
          }
        s.writeDatagram (packet, hpsdr::PacketSize, host_, port_);
      }

      hpsdr::Settings settings () const
      {
        hpsdr::Settings s;
        s.board = board_;
        s.rate = int (rate_);
        s.dual = dual_;
        s.hz = center_;
        s.level = level_;
        return s;
      }

      // Prima tutta la configurazione, poi l'avvio: i primi campioni sono gia' quelli giusti. SettleMs copre le schede che i comandi li
      // leggono solo dopo l'avvio, e con un ricevitore invece di due i campioni starebbero in posti diversi
      void start (QUdpSocket& s)
      {
        writer_.restart ();
        for (int i = 0; i < 9; ++i) send (s, writer_.next (settings ()));
        s.writeDatagram (hpsdr::startStop (true), host_, port_);
        haveSequence_ = false;
        fill_ = 0;
        settle_ = -1;
      }

      // ---- scoperta ----

      static QList<QHostAddress> broadcasts ()
      {
        QList<QHostAddress> list;
        for (auto const& i : QNetworkInterface::allInterfaces ())
          {
            if (!(i.flags () & QNetworkInterface::IsUp) || (i.flags () & QNetworkInterface::IsLoopBack)) continue;
            for (auto const& e : i.addressEntries ())
              if (!e.broadcast ().isNull () && !list.contains (e.broadcast ())) list << e.broadcast ();
          }
        if (list.isEmpty ()) list << QHostAddress {QHostAddress::Broadcast};
        return list;
      }

      // le risposte arrivate entro ms; con un indirizzo dato basta la sua
      void listen (QUdpSocket& s, int ms, std::vector<Found> * found, QString * protocol2)
      {
        QElapsedTimer t;
        t.start ();
        char data[2048];
        while (!stop_ && t.elapsed () < ms)
          {
            if (!s.hasPendingDatagrams () && !s.waitForReadyRead (int (std::max<qint64> (1, std::min<qint64> (50, ms - t.elapsed ())))))
              {
                std::this_thread::sleep_for (std::chrono::milliseconds (2));    // un rifiuto della rete torna subito
                continue;
              }
            Found f;
            auto const n = s.readDatagram (data, sizeof data, &f.host, &f.port);
            if (n < 0) continue;
            if (!address_.host.isNull () && !f.host.isEqual (address_.host, QHostAddress::ConvertV4MappedToIPv4)) continue;
            if (hpsdr::isReply2 (data, n) && protocol2) *protocol2 = f.host.toString ();
            if (!hpsdr::parseReply (data, n, &f.board)) continue;
            if (std::none_of (found->begin (), found->end (), [&f] (Found const& o) {return o.board.mac == f.board.mac && o.host == f.host;}))
              found->push_back (f);
            if (!address_.host.isNull ()) return;
          }
      }

      // Con l'indirizzo dato si chiede solo a lui; se non risponde, all'ultimo tentativo anche a tutta la rete (qualche firmware
      // risponde solo cosi'), mai pero' per questo stesso PC
      void ask (QUdpSocket& s, QByteArray const& packet, bool everyone)
      {
        if (!address_.host.isNull ()) s.writeDatagram (packet, address_.host, address_.port);
        if (address_.host.isNull () || (everyone && !address_.host.isLoopback ()))
          for (auto const& b : broadcasts ()) s.writeDatagram (packet, b, address_.port);
      }

      QString discover (QUdpSocket& s)
      {
        std::vector<Found> found;
        for (int i = 0; i < 3 && found.empty () && !stop_; ++i)
          {
            ask (s, hpsdr::discovery (), i == 2);
            listen (s, ReplyMs, &found, nullptr);
          }
        if (found.empty ())
          {
            QString other;
            ask (s, hpsdr::discovery2 (), true);
            listen (s, ReplyMs, &found, &other);
            if (!other.isEmpty ())
              return QCoreApplication::translate ("nbm::SdrAudioInput", "the HPSDR receiver at %1 uses protocol 2: NBMODES needs the firmware with protocol 1").arg (other);
          }
        if (found.empty ())
          return address_.host.isNull ()
            ? QCoreApplication::translate ("nbm::SdrAudioInput", "no HPSDR receiver found on the local network: check that it is on, or write its IP address (the firewall may block the search)")
            : QCoreApplication::translate ("nbm::SdrAudioInput", "no HPSDR receiver answers at %1").arg (address_.host.toString ());
        Found const * best = nullptr;
        for (auto const& f : found)
          {
            LOG_INFO ("HPSDR: " << f.board.name () << " a " << f.host.toString () << ", MAC " << QString::fromLatin1 (f.board.mac.toHex (':'))
                      << ", firmware " << f.board.version << (f.board.busy ? ", in uso" : ""));
            auto const worth = [this] (Found const& x) {return (dual_ && x.board.adcs () < 2 ? 0 : 2) + (x.board.busy ? 0 : 1);};
            if (!best || worth (f) > worth (*best)) best = &f;
          }
        board_ = best->board;
        host_ = QHostAddress {best->host.toIPv4Address ()};
        port_ = best->port;
        if (dual_ && board_.adcs () < 2)
          return QCoreApplication::translate ("nbm::SdrAudioInput", "%1 has only one antenna input: two polarizations need a receiver with two (ANAN-100D, 200D, 7000, 8000, Red Pitaya)").arg (board_.name ());
        if (board_.busy)
          return QCoreApplication::translate ("nbm::SdrAudioInput", "the HPSDR receiver at %1 is already in use by another program (if there is none, switch the receiver off and on)").arg (host_.toString ());
        double const hz = center_;
        if (!(hz >= 0 && hz <= board_.maxHz ()))
          return QCoreApplication::translate ("nbm::SdrAudioInput", "%1 receives from 0 to %2 MHz: with a transverter write its local oscillator").arg (board_.name ()).arg (board_.maxHz () / 1e6);
        return {};
      }

      // ---- regolazioni ----

      IqControls controlList () const
      {
        if (board_.id == hpsdr::Metis) return {};              // attenuatore sulla scheda Alex, a parte
        IqControl c;
        c.current = level_;
        if (board_.lite ())
          {
            c.id = "gain";
            c.label = QCoreApplication::translate ("nbm::SdrAudioInput", "LNA gain");
            for (int db = -12; db <= 48; ++db) c.options << QString {"%1%2 dB"}.arg (db > 0 ? "+" : "").arg (db);
          }
        else
          {
            c.id = "att";
            c.label = QCoreApplication::translate ("nbm::SdrAudioInput", "Attenuator");
            for (int db = 0; db <= 31; ++db) c.options << QString {"%1 dB"}.arg (db);
          }
        return {c};
      }

      void restoreControls ()
      {
        level_ = board_.lite () ? LiteGain : 0;
        for (auto const& c : controlList ())
          {
            int const i = c.options.indexOf (saved_.value (c.id).toString ());
            if (i >= 0) level_ = i;
          }
      }

      // ---- campioni ----

      void flush ()
      {
        if (!fill_) return;
        if (dual_) {if (onPair) onPair (a_.data (), b_.data (), fill_);}
        else if (onSamples) onSamples (a_.data (), fill_);
        fill_ = 0;
      }

      void silence (qint64 n)
      {
        while (n > 0)
          {
            int const k = int (std::min<qint64> (n, BlockMax - fill_));
            std::fill_n (a_.begin () + fill_, k, Complex {});
            if (dual_) std::fill_n (b_.begin () + fill_, k, Complex {});
            fill_ += k;
            n -= k;
            if (fill_ == BlockMax) flush ();
          }
      }

      // un pacchetto perso e' silenzio al suo posto, lungo uguale nei due canali: il tempo e la fase restano giusti
      void samples (char const * packet)
      {
        int const n = hpsdr::samplesPerPacket (channels ());
        quint32 const sequence = hpsdr::sequenceOf (packet);
        if (haveSequence_)
          {
            qint32 const gap = qint32 (sequence - expected_);
            if (gap < 0 && gap > -1000) return;                // in ritardo: al suo posto c'e' gia' il silenzio
            if (gap > 0 && qint64 (gap) * n <= qint64 (rate_ / 2))
              {
                lost_ += gap;
                silence (qint64 (gap) * n);
              }
          }
        haveSequence_ = true;
        expected_ = sequence + 1;
        if (fill_ + n > BlockMax) flush ();
        hpsdr::toIq (packet, channels (), a_.data () + fill_, b_.data () + fill_);
        fill_ += n;
        if (fill_ >= blockWanted_) flush ();
      }

      void loop ()
      {
        QUdpSocket s;
        // per questo stesso PC (un server che fa da scheda, le prove) la porta non si apre alla rete
        s.bind (address_.host.isLoopback () ? QHostAddress {QHostAddress::LocalHost} : QHostAddress {QHostAddress::AnyIPv4}, 0);
        s.setSocketOption (QAbstractSocket::ReceiveBufferSizeSocketOption, 1 << 20);    // mezzo secondo a 192 kS/s
        auto const error = discover (s);
        if (error.isEmpty ())
          {
            a_.assign (BlockMax, {});
            b_.assign (BlockMax, {});
            blockWanted_ = std::min (BlockMax / 2, int (rate_ / 100));
            lost_ = 0;
            tune_ = false;
            restoreControls ();
            if (onControls) onControls (controlList ());
            start (s);
          }
        {
          std::lock_guard<std::mutex> lock {mutex_};
          error_ = error;
          opened_ = true;
          answer_.notify_all ();                               // open () torna
        }
        if (!error.isEmpty ()) return;                         // anche se si chiude gia': la scheda e' partita e va fermata
        LOG_INFO ("HPSDR: " << board_.name () << " a " << host_.toString () << ", " << rate_ << " S/s, centro " << double (center_) << " Hz"
                  << (dual_ ? ", due ricevitori" : ""));
        receive (s);
        if (!silent_) for (int i = 0; i < 2; ++i) s.writeDatagram (hpsdr::startStop (false), host_, port_);
        LOG_INFO ("HPSDR: chiuso, pacchetti persi " << lost_);
      }

      void receive (QUdpSocket& s)
      {
        char data[2048];
        QElapsedTimer clock;
        clock.start ();
        qint64 lastData = 0, commands = 0, retryAt = 0;
        int retryMs = RetryMinMs;
        bool toldBusy = false;
        silent_ = false;
        while (!stop_)
          {
            bool got = false;
            for (int i = 0; i < 512 && s.hasPendingDatagrams (); ++i)
              {
                QHostAddress from;
                quint16 port = 0;
                auto const n = s.readDatagram (data, sizeof data, &from, &port);
                if (n < 0) break;
                bool const ours = from.isEqual (host_, QHostAddress::ConvertV4MappedToIPv4);
                qint64 const now = clock.elapsed ();
                hpsdr::Board b;
                if (ours && hpsdr::isSamples (data, n))         // un altro apparecchio in rete non entra nel flusso
                  {
                    got = true;
                    lastData = now;
                    if (silent_)
                      {
                        silent_ = toldBusy = false;
                        retryMs = RetryMinMs;
                        commands = now / CommandMs;
                        LOG_INFO ("HPSDR: i campioni sono tornati");
                        if (onHealth) onHealth (0, -1);
                        if (onWarning) onWarning (QCoreApplication::translate ("nbm::SdrAudioInput", "HPSDR: the receiver is back."));
                      }
                    if (settle_ < 0) settle_ = now + SettleMs;
                    if (now >= settle_) samples (data);
                  }
                else if (silent_ && hpsdr::parseReply (data, n, &b) && b.mac == board_.mac)
                  {
                    if (!ours)
                      {
                        // la rete le ha dato un altro indirizzo: vale solo se l'operatore non ne aveva scritto uno
                        if (!address_.host.isNull ()) continue;
                        host_ = QHostAddress {from.toIPv4Address ()};
                        port_ = port;
                        LOG_INFO ("HPSDR: la scheda e' tornata con l'indirizzo " << host_.toString ());
                      }
                    // e' tornata in rete. Se manda gia' a qualcuno non si tocca: a noi non arriva niente, quindi e' di un altro
                    if (!b.busy) start (s);
                    else if (!toldBusy)
                      {
                        toldBusy = true;
                        if (onWarning) onWarning (QCoreApplication::translate ("nbm::SdrAudioInput", "the HPSDR receiver at %1 is already in use by another program (if there is none, switch the receiver off and on)").arg (host_.toString ()));
                      }
                  }
              }
            qint64 const now = clock.elapsed ();
            if (!silent_ && now - lastData > SilentMs)
              {
                silent_ = true;
                retryAt = now;
                LOG_WARN ("HPSDR: nessun campione da " << (now - lastData) << " ms");
                if (onHealth) onHealth (5, -1);
                if (onWarning) onWarning (QCoreApplication::translate ("nbm::SdrAudioInput", "HPSDR: the receiver at %1 no longer sends anything (switched off, or network cable?). NBMODES keeps trying.").arg (host_.toString ()));
              }
            if (silent_)
              {
                if (now >= retryAt)
                  {
                    s.writeDatagram (hpsdr::discovery (), host_, port_);
                    if (address_.host.isNull ()) ask (s, hpsdr::discovery (), true);
                    retryAt = now + retryMs;
                    retryMs = std::min (retryMs * 2, int (RetryMaxMs));
                  }
              }
            else
              {
                if (tune_.exchange (false)) send (s, writer_.tune (settings ()));
                // I comandi tengono vivo il flusso (la Hermes-Lite 2 si ferma se non ne riceve) e ripetono la configurazione.
                // Windows puo' dormire 15 ms: si recuperano, ma non a raffica
                qint64 const due = now / CommandMs;
                for (commands = std::max (commands, due - 4); commands < due; ++commands) send (s, writer_.next (settings ()));
              }
            // un giro ogni pochi ms invece che a ogni pacchetto (fino a 5000 al secondo): meno risvegli sui PC lenti
            if (got || !s.waitForReadyRead (10)) std::this_thread::sleep_for (std::chrono::milliseconds (3));
          }
      }

      static int constexpr BlockMax = 2016;

      // scritti prima che parta il thread, o da lui prima che open () torni
      bool dual_ {false};
      double rate_ {192000};
      QVariantMap saved_;
      hpsdr::Address address_;
      hpsdr::Board board_;
      QHostAddress host_;
      quint16 port_ {0};

      std::atomic<double> center_ {0};
      std::atomic<int> level_ {0};
      std::atomic<bool> tune_ {false}, stop_ {false};

      std::thread thread_;
      std::mutex mutex_;                                       // opened_ ed error_
      std::condition_variable answer_;
      bool opened_ {false};
      QString error_;

      // solo del thread
      hpsdr::CommandWriter writer_;
      std::vector<Complex> a_, b_;
      int fill_ {0}, blockWanted_ {960};
      quint32 expected_ {0};
      bool haveSequence_ {false}, silent_ {false}, refused_ {false};
      qint64 settle_ {-1}, lost_ {0};
    };
  }

  std::unique_ptr<IqBackend> makeHpsdrBackend ()
  {
    return std::unique_ptr<IqBackend> {new WorkerBackend {std::unique_ptr<IqBackend> {new HpsdrBackend}, &HpsdrBackend::rateFor, true}};
  }
}

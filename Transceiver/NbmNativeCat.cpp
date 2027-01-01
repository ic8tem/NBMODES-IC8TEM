// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (11/12, voce 41): driver CAT nativi. Vedi NbmNativeCat.hpp.
#include "NbmNativeCat.hpp"

#include "NbmIcomCiv.hpp"

#include <QElapsedTimer>
#include <QList>

namespace nbm
{
  namespace nativecat
  {
    namespace
    {
      int const controller = 0xE0;     // indirizzo CI-V del programma, come Hamlib e MSHV

      // indirizzi CI-V di serie, in ordine di diffusione (prima i piu' comuni)
      struct IcomEntry {int civ; char const * name;};
      IcomEntry const icom_table[] = {
        {0x94, "IC-7300"}, {0xB6, "IC-7300MK2"}, {0xA4, "IC-705"}, {0xA2, "IC-9700"}, {0x98, "IC-7610"},
        {0x88, "IC-7100"}, {0xAC, "IC-905"}, {0x7C, "IC-9100"}, {0x80, "IC-7410"}, {0x7A, "IC-7600"},
        {0x76, "IC-7200"}, {0x70, "IC-7000"}, {0x8E, "IC-7851"}, {0x74, "IC-7700"}, {0x6A, "IC-7800"},
        {0xB0, "IC-7760"}, {0x6E, "IC-756PROIII"}, {0x64, "IC-756PROII"}, {0x5C, "IC-756PRO"},
        {0x66, "IC-746PRO"}, {0x56, "IC-746"}, {0x5E, "IC-718"}, {0x58, "IC-706MkIIG"}, {0x60, "IC-910H"},
        {0x96, "IC-R8600"},
      };

      QList<QByteArray> civ_frames (QByteArray * buffer)
      {
        QList<QByteArray> frames;
        int at;
        while ((at = buffer->indexOf ("\xFE\xFE")) >= 0)
          {
            int const end = buffer->indexOf (char (0xFD), at + 2);
            if (end < 0)
              {
                buffer->remove (0, at);          // trama a meta': si aspetta il resto
                return frames;
              }
            frames << buffer->mid (at, end - at + 1);
            buffer->remove (0, end + 1);
          }
        if (!buffer->endsWith ('\xFE')) buffer->clear ();
        return frames;
      }

      //
      // Icom CI-V
      //
      class IcomDriver final : public Driver
      {
      public:
        explicit IcomDriver (Link * link) : Driver {Family::IcomCiv, link} {}

        QString identify () override
        {
          // 19 00 all'indirizzo 00 (tutti): la radio risponde col suo indirizzo
          civ_ = 0;
          int found {0};
          try
            {
              auto const reply = command (QByteArray::fromHex ("1900"), nullptr, &found, replyTimeoutMs < 400 ? replyTimeoutMs : 400);
              if (reply.size () >= 3) found = quint8 (reply.at (2));
            }
          catch (Error const&) {}
          if (!found)
            for (auto const& e : icom_table)  // radio che non rispondono al 19 00 in trasmissione libera
              {
                civ_ = e.civ;
                try
                  {
                    command (QByteArray::fromHex ("03"), nullptr, nullptr, replyTimeoutMs < 300 ? replyTimeoutMs : 300);
                    found = e.civ;
                    break;
                  }
                catch (Error const&) {}
              }
          if (!found)
            throw Error {QStringLiteral ("Icom CI-V: no radio answered (check port, baud rate and CI-V Transceive/USB settings)")};
          civ_ = found;
          model_ = icomModelFromAddress (civ_);
          if (model_.isEmpty ()) model_ = QStringLiteral ("Icom CI-V 0x%1").arg (civ_, 2, 16, QChar {'0'}).toUpper ();
          else model_ = QStringLiteral ("Icom ") + model_;
          mode_split_.reset ();
          frequency ();                         // misura i byte della frequenza (5 o 6)
          return model_;
        }

        quint64 frequency () override
        {
          auto const reply = command (QByteArray::fromHex ("03"));
          if (reply.size () < 6)
            throw Error {QStringLiteral ("Icom CI-V: unexpected frequency reply %1").arg (QString::fromLatin1 (reply.toHex (' ')))};
          frequency_bytes_ = reply.size () - 1;
          return icomFromBcd (reply, 1, frequency_bytes_);
        }

        void setFrequency (quint64 hz) override
        {
          bool ok {false};
          auto const set = QByteArray::fromHex ("05") + icomBcd (hz, frequency_bytes_ < 5 ? 5 : frequency_bytes_);
          command (set, &ok);
          if (!ok && exchangeBands && satellite ()) ok = satmode_.otherReceiver (mode_split_, set);   // voci 660 e 712
          if (!ok) throw Error {QStringLiteral ("Icom CI-V: the radio refused the frequency %1 Hz").arg (hz)};
        }

        Mode mode () override
        {
          bool data {false};
          switch (mode_split_.mode (&data))
            {
            case 0x00: return data ? Mode::DataL : Mode::LSB;
            case 0x01: return data ? Mode::DataU : Mode::USB;
            case 0x02: return Mode::AM;
            case 0x03: return Mode::CW;
            case 0x04: return Mode::FSK;
            case 0x05: case 0x06: return data ? Mode::DataFM : Mode::FM;
            case 0x07: return Mode::CWR;
            case 0x08: return Mode::FSKR;
            default: return Mode::Unknown;
            }
        }

        void setMode (Mode m) override
        {
          int civ_mode;
          bool const data = Mode::DataU == m || Mode::DataL == m || Mode::DataFM == m;
          switch (m)
            {
            case Mode::LSB: case Mode::DataL: civ_mode = 0x00; break;
            case Mode::AM: civ_mode = 0x02; break;
            case Mode::CW: civ_mode = 0x03; break;
            case Mode::FSK: civ_mode = 0x04; break;
            case Mode::FM: case Mode::DataFM: civ_mode = 0x05; break;
            case Mode::CWR: civ_mode = 0x07; break;
            case Mode::FSKR: civ_mode = 0x08; break;
            case Mode::Unknown: return;
            default: civ_mode = 0x01; break;
            }
          // voce 557: DATA e filtro dell'operatore restano (Transceiver/NbmIcomCiv.hpp)
          if (!mode_split_.setMode (civ_mode, data)) throw Error {QStringLiteral ("Icom CI-V: the radio refused the mode")};
        }

        bool splitOn () override {return mode_split_.splitOn ();}
        bool splitOff () override {return mode_split_.splitOff ();}

        // voce 660
        bool satellite () const override {return IcomSatMode::available (civ_);}
        bool satelliteOn () override {return satmode_.on (civ_);}
        void setSatellite (bool on) override
        {
          if (!satmode_.set (civ_, on)) throw Error {QStringLiteral ("Icom CI-V: the radio refused the satellite mode")};
        }
        void selectBand (bool sub) override
        {
          if (!satmode_.select (sub)) throw Error {QStringLiteral ("Icom CI-V: the radio refused the Main or Sub band")};
        }
        void setBandFrequency (bool sub, quint64 hz) override
        {
          if (!satmode_.frequency (sub, QByteArray::fromHex ("05") + icomBcd (hz, frequency_bytes_ < 5 ? 5 : frequency_bytes_)))
            throw Error {QStringLiteral ("Icom CI-V: the radio refused the frequency %1 Hz").arg (hz)};
        }
        bool dataModes () const override {return mode_split_.hasDataModes ();}

        void setPtt (bool on, bool) override
        {
          bool ok {false};
          if (on)
            {
              command (QByteArray::fromHex ("1C0001"), &ok);
              if (!ok) throw Error {QStringLiteral ("Icom CI-V: the radio refused to transmit")};
              return;
            }
          // IC8TEM-Claude (11/12, revisione voce 41): il ritorno in ricezione si controlla leggendo
          // lo stato (1C 00), non fidandosi del solo FB (puo' essere quello di un comando precedente)
          for (int attempt = 0; attempt < 3; ++attempt)
            {
              try {command (QByteArray::fromHex ("1C0000"), &ok);} catch (Error const&) {}
              try {if (!pttOn ()) return;} catch (Error const&) {}
            }
          throw Error {QStringLiteral ("Icom CI-V: the radio did not return to receive, switch it off by hand")};
        }

        bool pttOn () override
        {
          bool ok {false};
          auto const r = command (QByteArray::fromHex ("1C00"), &ok);
          return r.size () >= 3 && 0 != quint8 (r.at (2));
        }

        // voce 926: lo stesso «1C 00 00» di setPtt, all'indirizzo trovato; la risposta e' FB
        QByteArray releaseCommand () const override
        {
          if (!civ_) return {};
          return QByteArray::fromHex ("FEFE").append (char (civ_)).append (char (controller)).append (QByteArray::fromHex ("1C0000FD"));
        }
        QByteArray releaseReply () const override
        {
          return QByteArray::fromHex ("FEFE").append (char (controller)).append (char (civ_)).append (QByteArray::fromHex ("FBFD"));
        }

        // voce 413: 18 00 all'indirizzo trovato. La radio puo' spegnersi prima del FB: il silenzio non e' un errore
        void powerOff () override
        {
          bool ok {true};
          try {command (QByteArray::fromHex ("1800"), &ok, nullptr, 500);} catch (Error const&) {return;}
          if (!ok) throw Error {QStringLiteral ("Icom CI-V: the radio refused to switch off")};
        }

        int civ () const {return civ_;}

      private:
        // manda un comando e rende la risposta (dal byte di comando); vuoto con *accepted = FB/FA
        QByteArray command (QByteArray const& body, bool * accepted = nullptr, int * from = nullptr, int timeout = 0)
        {
          int const wait = timeout > 0 ? timeout : replyTimeoutMs;
          for (int attempt = 0; attempt < (timeout > 0 ? 1 : 2); ++attempt)
            {
              link_->clear ();
              buffer_.clear ();
              QByteArray frame {"\xFE\xFE", 2};
              frame.append (char (civ_)).append (char (controller)).append (body).append (char (0xFD));
              link_->write (frame);
              QElapsedTimer t;
              t.start ();
              while (t.elapsed () < wait)
                {
                  auto const chunk = link_->read (int (wait - t.elapsed ()));
                  if (chunk.isEmpty ()) continue;
                  buffer_.append (chunk);
                  for (auto const& f : civ_frames (&buffer_))
                    {
                      if (f.size () < 6) continue;
                      int const to = quint8 (f.at (2));
                      int const sender = quint8 (f.at (3));
                      if (controller == sender) continue;            // eco del comando (USB Echo Back / bus)
                      if (controller != to) continue;                // trasmissione libera o altro controllore
                      if (civ_ && sender != civ_) continue;          // un'altra radio sul bus
                      auto const payload = f.mid (4, f.size () - 5);
                      if (from) *from = sender;
                      if (payload == QByteArray {"\xFB", 1} || payload == QByteArray {"\xFA", 1})
                        {
                          if (accepted) *accepted = payload.at (0) == '\xFB';
                          return {};
                        }
                      bool const sub = body.size () > 1 && (0x1A == quint8 (body.at (0)) || 0x1C == quint8 (body.at (0))
                                                           || 0x19 == quint8 (body.at (0))
                                                           || 0x16 == quint8 (body.at (0)));   // voce 660: 16 5A
                      if (!payload.isEmpty () && payload.at (0) == body.at (0)
                          && (!sub || (payload.size () > 1 && payload.at (1) == body.at (1))))
                        {
                          if (accepted) *accepted = true;
                          return payload;
                        }
                    }
                }
            }
          throw Error {QStringLiteral ("Icom CI-V: the radio did not answer the command %1").arg (QString::fromLatin1 (body.toHex (' ')))};
        }

        int civ_ {0};
        int frequency_bytes_ {5};
        IcomModeSplit mode_split_ {[this] (QByteArray const& body, bool * ok) {return command (body, ok);}};
        IcomSatMode satmode_ {[this] (QByteArray const& body, bool * ok) {return command (body, ok);}};
        QByteArray buffer_;
      };

      //
      // comandi ASCII terminati da ';' (Kenwood, Elecraft, Yaesu NEWCAT)
      //
      class AsciiDriver : public Driver
      {
      protected:
        AsciiDriver (Family f, Link * link) : Driver {f, link} {}

        // manda una domanda («FA;») e rende la risposta senza ';' che comincia con prefix
        QString query (QString const& cmd, QString const& prefix, int timeout = 0)
        {
          int const wait = timeout > 0 ? timeout : replyTimeoutMs;
          for (int attempt = 0; attempt < (timeout > 0 ? 1 : 2); ++attempt)
            {
              link_->clear ();
              buffer_.clear ();
              link_->write (cmd.toLatin1 ());
              QElapsedTimer t;
              t.start ();
              while (t.elapsed () < wait)
                {
                  auto const chunk = link_->read (int (wait - t.elapsed ()));
                  if (chunk.isEmpty ()) continue;
                  buffer_.append (chunk);
                  int end;
                  while ((end = buffer_.indexOf (';')) >= 0)
                    {
                      auto const msg = QString::fromLatin1 (buffer_.left (end)).trimmed ();
                      buffer_.remove (0, end + 1);
                      if (msg == "?" || msg == "E" || msg == "O")
                        throw Error {QStringLiteral ("%1: the radio refused the command %2").arg (familyName (), cmd)};
                      if (msg.startsWith (prefix)) return msg;
                      // altrimenti e' una notizia spontanea (AI) o l'eco di un altro comando: si scarta
                    }
                }
            }
          throw Error {QStringLiteral ("%1: the radio did not answer %2").arg (familyName (), cmd)};
        }

        void send (QString const& cmd)
        {
          link_->clear ();
          link_->write (cmd.toLatin1 ());
        }

      public:
        // voce 413: Kenwood, Elecraft e Yaesu NEWCAT usano PS1;/PS0;. Una radio spenta prende il primo
        // carattere come risveglio (Yaesu: «dummy data» e PS1; entro 1 s): PS1; due volte a 300 ms.
        bool powerOn () override
        {
          send (QStringLiteral ("PS1;"));
          link_->read (300);
          send (QStringLiteral ("PS1;"));
          return true;
        }

        // nessuna risposta ai comandi d'impostazione, e a radio spenta non si puo' rileggere
        void powerOff () override
        {
          send (QStringLiteral ("PS0;"));
          link_->read (200);
        }

      protected:

        QString familyName () const
        {
          return Family::Yaesu == family_ ? QStringLiteral ("Yaesu NEWCAT") : QStringLiteral ("Kenwood");
        }

        quint64 read_vfo_a ()
        {
          auto const r = query (QStringLiteral ("FA;"), QStringLiteral ("FA"));
          bool ok {false};
          auto const hz = r.mid (2).toULongLong (&ok);
          if (!ok) throw Error {QStringLiteral ("%1: unexpected frequency reply %2").arg (familyName (), r)};
          digits_ = r.size () - 2;
          return hz;
        }

        void set_vfo_a (quint64 hz)
        {
          if (QString::number (hz).size () > digits_)
            throw Error {QStringLiteral ("%1: frequency %2 Hz out of range").arg (familyName ()).arg (hz)};
          send (QStringLiteral ("FA%1;").arg (hz, digits_, 10, QChar {'0'}));
          // nessuna risposta ai comandi d'impostazione: si rilegge per sapere se la radio l'ha presa
          auto const now = read_vfo_a ();
          if (now + 10 < hz || now > hz + 10)
            throw Error {QStringLiteral ("%1: the radio refused the frequency %2 Hz (it stays on %3 Hz)")
                         .arg (familyName ()).arg (hz).arg (now)};
        }

        int digits_ {11};
        QByteArray buffer_;
      };

      class KenwoodDriver final : public AsciiDriver
      {
      public:
        explicit KenwoodDriver (Link * link) : AsciiDriver {Family::Kenwood, link} {}

        QString identify () override
        {
          send (QStringLiteral ("AI0;"));                  // niente notizie spontanee
          auto const id = query (QStringLiteral ("ID;"), QStringLiteral ("ID")).mid (2);
          // una Yaesu risponde con 4 cifre: il driver Kenwood non va (TX0/RX hanno altri significati)
          if (id.size () != 3)
            throw Error {QStringLiteral ("Kenwood: ID %1 is not a Kenwood/Elecraft radio").arg (id)};
          model_ = kenwoodModelFromId (id);
          elecraft_ = model_.startsWith ("Elecraft");
          // DA (modo dati) e TX1 (audio dal connettore dati): TS-480, TS-590, TS-890, TS-990
          data_command_ = id == "021" || id == "023" || id == "024" || id == "026";
          tx_data_ = data_command_ || id == "020";
          if (model_.isEmpty ()) model_ = QStringLiteral ("Kenwood (ID %1)").arg (id);
          read_vfo_a ();
          return model_;
        }

        quint64 frequency () override {return read_vfo_a ();}
        void setFrequency (quint64 hz) override {set_vfo_a (hz);}

        Mode mode () override
        {
          auto const r = query (QStringLiteral ("MD;"), QStringLiteral ("MD"));
          bool data {false};
          if (data_command_)
            {
              auto const d = query (QStringLiteral ("DA;"), QStringLiteral ("DA"));
              data = d.mid (2, 1) == "1";
            }
          switch (r.size () > 2 ? r.at (2).toLatin1 () : char (0))
            {
            case '1': return data ? Mode::DataL : Mode::LSB;
            case '2': return data ? Mode::DataU : Mode::USB;
            case '3': return Mode::CW;
            case '4': return data ? Mode::DataFM : Mode::FM;
            case '5': return Mode::AM;
            case '6': return elecraft_ ? Mode::DataU : Mode::FSK;     // K3: MD6 = DATA
            case '7': return Mode::CWR;
            case '9': return elecraft_ ? Mode::DataL : Mode::FSKR;    // K3: MD9 = DATA-REV
            default: return Mode::Unknown;
            }
        }

        void setMode (Mode m) override
        {
          char md;
          bool const data = Mode::DataU == m || Mode::DataL == m || Mode::DataFM == m;
          switch (m)
            {
            case Mode::LSB: case Mode::DataL: md = elecraft_ && data ? '9' : '1'; break;
            case Mode::USB: case Mode::DataU: md = elecraft_ && data ? '6' : '2'; break;
            case Mode::CW: md = '3'; break;
            case Mode::FM: case Mode::DataFM: md = '4'; break;
            case Mode::AM: md = '5'; break;
            case Mode::FSK: md = '6'; break;
            case Mode::CWR: md = '7'; break;
            case Mode::FSKR: md = '9'; break;
            default: return;
            }
          send (QStringLiteral ("MD%1;").arg (QChar {md}));
          if (data_command_) send (data ? QStringLiteral ("DA1;") : QStringLiteral ("DA0;"));
          auto const r = query (QStringLiteral ("MD;"), QStringLiteral ("MD"));
          if (r.mid (2, 1) != QString {QChar {md}})
            throw Error {QStringLiteral ("Kenwood: the radio refused the mode MD%1").arg (QChar {md})};
        }

        void setPtt (bool on, bool rear) override
        {
          if (on)
            {
              send (rear && tx_data_ ? QStringLiteral ("TX1;") : QStringLiteral ("TX;"));
              return;
            }
          for (int attempt = 0; attempt < 3; ++attempt)
            {
              send (QStringLiteral ("RX;"));
              try {if (!pttOn ()) return;} catch (Error const&) {}
            }
          throw Error {QStringLiteral ("Kenwood: the radio did not return to receive, switch it off by hand")};
        }

        QByteArray releaseCommand () const override {return "RX;";}   // voce 926: le Kenwood non rispondono

        bool dataModes () const override {return elecraft_ || data_command_;}   // voce 660

        // IF; campo P8 (0 = RX, 1 = TX) al carattere 28, uguale su TS-480/590/890/990/2000 ed Elecraft.
        // Mai «TX;» per leggere: sulle Kenwood vuol dire trasmetti.
        bool pttOn () override
        {
          auto const r = query (QStringLiteral ("IF;"), QStringLiteral ("IF"));
          return r.size () > 28 && r.at (28) == '1';
        }

      private:
        bool elecraft_ {false};
        bool data_command_ {false};
        bool tx_data_ {false};
      };

      class YaesuDriver final : public AsciiDriver
      {
      public:
        explicit YaesuDriver (Link * link) : AsciiDriver {Family::Yaesu, link} {}

        QString identify () override
        {
          send (QStringLiteral ("AI0;"));
          auto const id = query (QStringLiteral ("ID;"), QStringLiteral ("ID")).mid (2);
          if (id.size () != 4)
            throw Error {QStringLiteral ("Yaesu NEWCAT: ID %1 is not a Yaesu NEWCAT radio").arg (id)};
          model_ = yaesuModelFromId (id);
          if (model_.isEmpty ()) model_ = QStringLiteral ("Yaesu (ID %1)").arg (id);
          read_vfo_a ();                                   // 8 o 9 cifre secondo il modello
          return model_;
        }

        quint64 frequency () override {return read_vfo_a ();}
        void setFrequency (quint64 hz) override {set_vfo_a (hz);}

        Mode mode () override
        {
          auto const r = query (QStringLiteral ("MD0;"), QStringLiteral ("MD"));
          switch (r.size () > 3 ? r.at (3).toLatin1 () : char (0))
            {
            case '1': return Mode::LSB;
            case '2': return Mode::USB;
            case '3': return Mode::CW;
            case '4': case 'B': return Mode::FM;
            case '5': case 'D': return Mode::AM;
            case '6': return Mode::FSK;
            case '7': return Mode::CWR;
            case '8': return Mode::DataL;
            case '9': return Mode::FSKR;
            case 'A': return Mode::DataFM;
            case 'C': return Mode::DataU;
            default: return Mode::Unknown;
            }
        }

        void setMode (Mode m) override
        {
          char md;
          switch (m)
            {
            case Mode::LSB: md = '1'; break;
            case Mode::USB: md = '2'; break;
            case Mode::CW: md = '3'; break;
            case Mode::FM: md = '4'; break;
            case Mode::AM: md = '5'; break;
            case Mode::FSK: md = '6'; break;
            case Mode::CWR: md = '7'; break;
            case Mode::DataL: md = '8'; break;
            case Mode::FSKR: md = '9'; break;
            case Mode::DataFM: md = 'A'; break;
            case Mode::DataU: md = 'C'; break;
            default: return;
            }
          send (QStringLiteral ("MD0%1;").arg (QChar {md}));
          auto const r = query (QStringLiteral ("MD0;"), QStringLiteral ("MD"));
          if (r.mid (3, 1) != QString {QChar {md}})
            throw Error {QStringLiteral ("Yaesu NEWCAT: the radio refused the mode MD0%1").arg (QChar {md})};
        }

        void setPtt (bool on, bool) override
        {
          if (on)
            {
              send (QStringLiteral ("TX1;"));
              return;
            }
          for (int attempt = 0; attempt < 3; ++attempt)
            {
              send (QStringLiteral ("TX0;"));
              try {if (!pttOn ()) return;} catch (Error const&) {}
            }
          throw Error {QStringLiteral ("Yaesu NEWCAT: the radio did not return to receive, switch it off by hand")};
        }

        // voce 926: «TX0;TX;», spento e lettura insieme; «TX;» da solo sulle NEWCAT e' una lettura
        QByteArray releaseCommand () const override {return "TX0;TX;";}
        QByteArray releaseReply () const override {return "TX0;";}

        // «TX;» senza parametro sulle NEWCAT e' la lettura: TX0 ricezione, TX1/TX2 trasmissione
        bool pttOn () override
        {
          auto const r = query (QStringLiteral ("TX;"), QStringLiteral ("TX"));
          return r.size () >= 3 && r.at (2) != '0';
        }
      };
    }

    std::unique_ptr<Driver> Driver::make (Family f, Link * link)
    {
      switch (f)
        {
        case Family::IcomCiv: return std::unique_ptr<Driver> {new IcomDriver {link}};
        case Family::Kenwood: return std::unique_ptr<Driver> {new KenwoodDriver {link}};
        case Family::Yaesu: return std::unique_ptr<Driver> {new YaesuDriver {link}};
        }
      return {};
    }

    QString icomModelFromAddress (int civ)
    {
      for (auto const& e : icom_table)
        if (e.civ == civ) return QString::fromLatin1 (e.name);
      return {};
    }

    QString kenwoodModelFromId (QString const& id)
    {
      if (id == "017") return QStringLiteral ("Elecraft K2/K3/KX3/K4");
      if (id == "019") return QStringLiteral ("Kenwood TS-2000");
      if (id == "020") return QStringLiteral ("Kenwood TS-480");
      if (id == "021") return QStringLiteral ("Kenwood TS-590S");
      if (id == "023") return QStringLiteral ("Kenwood TS-590SG");
      if (id == "024") return QStringLiteral ("Kenwood TS-990S");
      if (id == "026") return QStringLiteral ("Kenwood TS-890S");
      if (id == "015") return QStringLiteral ("Kenwood TS-870S");
      if (id == "018") return QStringLiteral ("Kenwood TS-B2000");
      return {};
    }

    QString yaesuModelFromId (QString const& id)
    {
      static struct {char const * id; char const * name;} const table[] = {
        {"0241", "FT-450"}, {"0310", "FT-950"}, {"0251", "FT-2000"}, {"0362", "FTDX-5000"},
        {"0462", "FTDX-3000"}, {"0583", "FTDX-1200"}, {"0570", "FT-991"}, {"0650", "FT-891"},
        {"0681", "FTDX-101D"}, {"0682", "FTDX-101MP"}, {"0761", "FTDX-10"}, {"0800", "FT-710"},
        {"0101", "FTDX-9000"},
      };
      for (auto const& e : table)
        if (id == QLatin1String {e.id}) return QStringLiteral ("Yaesu ") + QString::fromLatin1 (e.name);
      return {};
    }

    QByteArray icomBcd (quint64 hz, int bytes)
    {
      QByteArray out;
      for (int i = 0; i < bytes; ++i)
        {
          int const lo = hz % 10; hz /= 10;
          int const hi = hz % 10; hz /= 10;
          out.append (char ((hi << 4) | lo));
        }
      return out;
    }

    quint64 icomFromBcd (QByteArray const& data, int offset, int bytes)
    {
      quint64 hz {0};
      for (int i = offset + bytes - 1; i >= offset; --i)
        {
          int const b = quint8 (data.at (i));
          hz = hz * 100 + (b >> 4) * 10 + (b & 0x0F);
        }
      return hz;
    }
  }
}

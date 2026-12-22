// IC8TEM-Claude (11/12, voce 41): driver CAT nativi (Icom CI-V, Kenwood/Elecraft, Yaesu NEWCAT) su una
// radio finta, come test_nbm_icomlan per l'Icom LAN. Nessuna radio vera, nessuna porta seriale.
// Oltre ai comandi si controlla che nessun TX parta fuori da un PTT chiesto (avvio, letture, cambi
// di frequenza e di modo, errori, chiusura) e che la linea DTR/RTS del PTT resti bassa.
#include <memory>

#include <QtTest>
#include <QSignalSpy>

#include "Transceiver/NbmNativeCat.hpp"
#include "Transceiver/NbmNativeCatTransceiver.hpp"
#include "Transceiver/EmulateSplitTransceiver.hpp"
#include "Transceiver/NbmRigCatalog.hpp"

namespace nc = nbm::nativecat;

namespace
{
  // stato della radio finta, condiviso perche' l'adattatore distrugge la porta alla chiusura
  struct RadioState
  {
    quint64 freq {14074000};
    int mode {1};              // Icom 01 / Kenwood '2' / Yaesu 'C' secondo la famiglia
    int data {0};              // voce 557: 0 = spento, 1-3 = DATA1, DATA2, DATA3
    int filter {1};
    bool split {false};        // voce 557: 0F
    bool noSplit {false};      // la radio rifiuta 0F
    bool dataRefusedInCw {false};
    int refuseData {0};        // quanti 1A 06 rifiutare prima di accettarli
    bool ptt {false};
    int txCommands {0};        // quante volte e' arrivato un comando di trasmissione
    QStringList commands;      // comandi ASCII ricevuti (Kenwood/Yaesu)
    QList<QByteArray> frames;  // trame CI-V ricevute
    bool dtr {false}, rts {false};
    bool dtrEverHigh {false}, rtsEverHigh {false};
    bool silent {false};       // la radio non risponde
    bool stuck {false};        // la radio ignora il ritorno in ricezione
    bool open {false};
    QByteArray noise;          // notizie spontanee mandate prima di ogni risposta
    bool off {false};          // voce 413: radio spenta (risponde solo a PS1;)
    int bootSilentIds {0};     // voce 413: ID; senza risposta subito dopo l'accensione
    int writes {0};            // voce 413: tutto quello che arriva alla porta
  };

  class FakePort : public NbmNativeCatTransceiver::Port
  {
  public:
    explicit FakePort (std::shared_ptr<RadioState> s) : s_ {std::move (s)} {}
    void open () override {s_->open = true;}
    void close () override {s_->open = false;}
    void set_lines (bool dtr, bool rts) override {set_dtr (dtr); set_rts (rts);}
    void set_dtr (bool on) override {s_->dtr = on; s_->dtrEverHigh |= on;}
    void set_rts (bool on) override {s_->rts = on; s_->rtsEverHigh |= on;}
    QByteArray read (int) override {auto r = inbox_; inbox_.clear (); return r;}
    void clear () override {inbox_.clear ();}
    void write (QByteArray const& data) override
    {
      ++s_->writes;
      if (s_->silent) return;
      if (!s_->noise.isEmpty ()) inbox_ += s_->noise;
      handle (data);
    }

  protected:
    virtual void handle (QByteArray const&) = 0;
    std::shared_ptr<RadioState> s_;
    QByteArray inbox_;
  };

  class FakeIcom final : public FakePort
  {
  public:
    FakeIcom (std::shared_ptr<RadioState> s, int civ, bool echo, bool broadcast, int freqBytes = 5)
      : FakePort {std::move (s)}, civ_ {civ}, echo_ {echo}, broadcast_ {broadcast}, bytes_ {freqBytes} {}

  private:
    void reply (QByteArray const& payload)
    {
      QByteArray f {"\xFE\xFE\xE0", 3};
      f.append (char (civ_)).append (payload).append (char (0xFD));
      inbox_ += f;
    }
    void ok (bool yes = true) {reply (QByteArray {1, char (yes ? 0xFB : 0xFA)});}

    void handle (QByteArray const& f) override
    {
      s_->frames << f;
      if (s_->off) return;                                     // voce 413: spenta, nessuna risposta
      if (echo_) inbox_ += f;
      if (f.size () < 6 || !f.startsWith ("\xFE\xFE") || quint8 (f.at (f.size () - 1)) != 0xFD) return;
      int const to = quint8 (f.at (2));
      if (to != civ_ && !(0 == to && broadcast_)) return;
      auto const body = f.mid (4, f.size () - 5);
      int const cmd = quint8 (body.at (0));
      if (0x19 == cmd && body.size () == 2) {reply (QByteArray::fromHex ("1900") + QByteArray {1, char (civ_)}); return;}
      if (0x1C == cmd && body.size () == 2 && 0 == body.at (1))
        {reply (QByteArray::fromHex ("1C00") + QByteArray {1, char (s_->ptt ? 1 : 0)}); return;}
      if (0 == to) return;                                    // in trasmissione libera solo il 19 00
      switch (cmd)
        {
        case 0x03: reply (QByteArray::fromHex ("03") + nc::icomBcd (s_->freq, bytes_)); return;
        case 0x05:
          {
            auto const hz = nc::icomFromBcd (body, 1, body.size () - 1);
            if (hz < 30000 || hz > 99000000000ull) {ok (false); return;}
            s_->freq = hz; ok (); return;
          }
        case 0x04: reply (QByteArray::fromHex ("04") + QByteArray {1, char (s_->mode)} + QByteArray {1, char (s_->filter)}); return;
        case 0x06: s_->mode = quint8 (body.at (1)); s_->filter = 1; ok (); return;
        case 0x0F:
          if (s_->noSplit) {ok (false); return;}
          if (body.size () == 1) {reply (QByteArray::fromHex ("0F") + QByteArray {1, char (s_->split ? 1 : 0)}); return;}
          s_->split = body.at (1); ok (); return;
        case 0x18:                                             // voce 413: 18 00 spegne
          if (body.size () == 2 && 0 == body.at (1)) {ok (); s_->off = true; return;}
          ok (false); return;
        case 0x1A:
          if (s_->refuseData > 0) {--s_->refuseData; ok (false); return;}
          if (s_->dataRefusedInCw && 0x03 == s_->mode) {ok (false); return;}
          if (body.size () == 2 && 0x06 == quint8 (body.at (1)))
            {reply (QByteArray::fromHex ("1A06") + QByteArray {1, char (s_->data)} + QByteArray {1, char (s_->filter)}); return;}
          if (body.size () == 4 && 0x06 == quint8 (body.at (1))) {s_->data = body.at (2); if (s_->data) s_->filter = body.at (3); ok (); return;}
          ok (false); return;
        case 0x1C:
          if (body.size () == 3 && 0 == body.at (1))
            {
              if (body.at (2)) {s_->ptt = true; ++s_->txCommands;}
              else if (!s_->stuck) s_->ptt = false;
              ok (); return;
            }
          ok (false); return;
        default: ok (false); return;
        }
    }
    int civ_; bool echo_; bool broadcast_; int bytes_;
  };

  class FakeAscii final : public FakePort
  {
  public:
    // yaesu: «MD0x», FA a 'digits' cifre; altrimenti Kenwood/Elecraft con l'ID dato
    FakeAscii (std::shared_ptr<RadioState> s, QString id, bool yaesu, int digits)
      : FakePort {std::move (s)}, id_ {std::move (id)}, yaesu_ {yaesu}, digits_ {digits} {}

  private:
    void out (QString const& t) {inbox_ += t.toLatin1 ();}

    void handle (QByteArray const& data) override
    {
      for (auto const& c : QString::fromLatin1 (data).split (';', Qt::SkipEmptyParts))
        {
          s_->commands << c;
          if (c == "PS1") {s_->off = false; continue;}               // voce 413
          if (s_->off) continue;                                     // spenta: nessuna risposta
          if (c == "PS0") {s_->off = true; continue;}
          if (c == "ID" && s_->bootSilentIds > 0) {--s_->bootSilentIds; continue;}
          if (c == "AI0") continue;
          if (c == "ID") {out ("ID" + id_ + ";"); continue;}
          if (c == "FA") {out (QStringLiteral ("FA%1;").arg (s_->freq, digits_, 10, QChar {'0'})); continue;}
          if (c.startsWith ("FA"))
            {
              auto const hz = c.mid (2).toULongLong ();
              if (c.size () - 2 != digits_) {out ("?;"); continue;}
              if (hz >= 30000 && hz <= 470000000) s_->freq = hz;           // fuori banda: ignorato
              continue;
            }
          if (!yaesu_ && c == "MD") {out (QStringLiteral ("MD%1;").arg (QChar (char (s_->mode)))); continue;}
          if (!yaesu_ && c.startsWith ("MD")) {s_->mode = c.at (2).toLatin1 (); continue;}
          if (yaesu_ && c == "MD0") {out (QStringLiteral ("MD0%1;").arg (QChar (char (s_->mode)))); continue;}
          if (yaesu_ && c.startsWith ("MD0")) {s_->mode = c.at (3).toLatin1 (); continue;}
          if (!yaesu_ && c == "DA") {out (s_->data ? "DA1;" : "DA0;"); continue;}
          if (!yaesu_ && c.startsWith ("DA")) {s_->data = c.at (2) == '1'; continue;}
          if (c == "IF" && !yaesu_)
            {
              // IF + frequenza (11) + passo (5) + RIT (5) + RIT/XIT/banco (3) + memoria (2) + TX/RX + resto
              out (QStringLiteral ("IF%1     +000000000%2%3000000;").arg (s_->freq, 11, 10, QChar {'0'})
                   .arg (s_->ptt ? '1' : '0').arg (QChar (char (s_->mode))));
              continue;
            }
          if (c == "TX" && yaesu_) {out (s_->ptt ? "TX1;" : "TX0;"); continue;}     // lettura NEWCAT
          if (c == "TX" || c == "TX0" || c == "TX1")
            {
              bool const on = yaesu_ ? c == "TX1" : true;
              if (on) {s_->ptt = true; ++s_->txCommands;}
              else if (!s_->stuck) s_->ptt = false;
              continue;
            }
          if (c == "RX") {if (!s_->stuck) s_->ptt = false; continue;}
          out ("?;");
        }
    }
    QString id_; bool yaesu_; int digits_;
  };

  std::shared_ptr<RadioState> state (int mode) {auto s = std::make_shared<RadioState> (); s->mode = mode; return s;}

  TransceiverFactory::ParameterPack params (char const * rig, TransceiverFactory::PTTMethod ptt, QString const& pttPort = "COM7")
  {
    TransceiverFactory::ParameterPack p {};
    p.rig_name = rig;
    p.serial_port = "COM7";
    p.baud = 19200;
    p.data_bits = TransceiverFactory::default_data_bits;
    p.stop_bits = TransceiverFactory::default_stop_bits;
    p.handshake = TransceiverFactory::handshake_none;
    p.ptt_type = ptt;
    p.ptt_port = pttPort;
    p.audio_source = TransceiverFactory::TX_audio_source_rear;
    p.split_mode = TransceiverFactory::split_mode_none;
    p.poll_interval = 1;
    return p;
  }
}

class TestNbmNativeCat final : public QObject
{
  Q_OBJECT

private:
  // letture e impostazioni comuni: non devono mai trasmettere
  void exercise (nc::Driver & d, RadioState const& s)
  {
    d.setFrequency (7074000);
    QCOMPARE (s.freq, quint64 {7074000});
    QCOMPARE (d.frequency (), quint64 {7074000});
    d.setMode (nc::Mode::DataU);
    QCOMPARE (d.mode (), nc::Mode::DataU);
    d.setMode (nc::Mode::USB);
    QCOMPARE (d.mode (), nc::Mode::USB);
    d.setMode (nc::Mode::CW);
    QCOMPARE (d.mode (), nc::Mode::CW);
    QCOMPARE (s.txCommands, 0);
    QVERIFY (!s.ptt);
  }

private slots:
  void icomFindsTheRadioByBroadcast ()
  {
    auto s = state (0x01);
    FakeIcom port {s, 0x94, true /* eco USB */, true};
    auto d = nc::Driver::make (nc::Family::IcomCiv, &port);
    QCOMPARE (d->identify (), QString {"Icom IC-7300"});
    QCOMPARE (d->frequency (), quint64 {14074000});
    exercise (*d, *s);
    d->setMode (nc::Mode::DataU);
    QVERIFY (s->data);
    QCOMPARE (s->mode, 0x01);
    d->setPtt (true, false);
    QVERIFY (s->ptt);
    QCOMPARE (s->txCommands, 1);
    d->setPtt (false, false);
    QVERIFY (!s->ptt);
  }

  // IC8TEM-Claude (22/12, voce 557, IK0NHT, IC-7610): il DATA e il filtro scelti dall'operatore restano
  void icomKeepsTheDataModeOfTheOperator ()
  {
    auto s = state (0x01);
    s->data = 2;                                  // USB-D2, FIL2
    s->filter = 2;
    FakeIcom port {s, 0x98, false, true};
    auto d = nc::Driver::make (nc::Family::IcomCiv, &port);
    QCOMPARE (d->identify (), QString {"Icom IC-7610"});
    s->frames.clear ();
    d->setMode (nc::Mode::DataU);                 // gia' cosi': solo letture
    for (auto const& f : s->frames) QVERIFY2 (f.size () <= 7 && quint8 (f.at (4)) != 0x06, f.toHex (' ').constData ());
    QCOMPARE (s->data, 2);
    QCOMPARE (s->filter, 2);
    d->setMode (nc::Mode::DataL);                 // cambia il modo, il numero del DATA resta
    QCOMPARE (s->mode, 0x00);
    QCOMPARE (s->data, 2);
    d->setMode (nc::Mode::USB);
    QCOMPARE (s->data, 0);
    d->setMode (nc::Mode::CW);
    d->setMode (nc::Mode::DataU);                 // tornando in DATA si rimettono il numero e il filtro di prima
    QCOMPARE (s->data, 2);
    QCOMPARE (s->filter, 2);
    QCOMPARE (s->txCommands, 0);
  }

  // un rifiuto di 1A 06 (in CW, o uno isolato) non toglie il DATA per tutta la sessione
  void icomDataModeSurvivesARefusal ()
  {
    auto s = state (0x01);
    s->dataRefusedInCw = true;
    FakeIcom port {s, 0x98, false, true};
    auto d = nc::Driver::make (nc::Family::IcomCiv, &port);
    d->identify ();
    d->setMode (nc::Mode::CW);
    QCOMPARE (d->mode (), nc::Mode::CW);
    d->setMode (nc::Mode::DataU);
    QCOMPARE (s->data, 1);
    QCOMPARE (d->mode (), nc::Mode::DataU);
    s->refuseData = 1;
    QCOMPARE (d->mode (), nc::Mode::DataU);       // trama rovinata: resta l'ultimo valore
    QCOMPARE (d->mode (), nc::Mode::DataU);
    // una radio che non l'ha mai avuto: USB semplice, senza errori
    auto old = state (0x01);
    old->refuseData = 1000;
    FakeIcom port2 {old, 0x58, false, true};
    auto e = nc::Driver::make (nc::Family::IcomCiv, &port2);
    e->identify ();
    e->setMode (nc::Mode::DataU);
    QCOMPARE (e->mode (), nc::Mode::USB);
  }

  void icomSplitIsReadAndSwitchedOff ()
  {
    auto s = state (0x01);
    s->split = true;
    FakeIcom port {s, 0x98, false, true};
    auto d = nc::Driver::make (nc::Family::IcomCiv, &port);
    d->identify ();
    QVERIFY (d->splitOn ());
    QVERIFY (d->splitOff ());
    QVERIFY (!s->split);
    QVERIFY (!d->splitOn ());
    // radio senza il comando: nessun errore e non la si interroga piu'
    s->noSplit = true;
    FakeIcom port2 {s, 0x58, false, true};
    auto e = nc::Driver::make (nc::Family::IcomCiv, &port2);
    e->identify ();
    QVERIFY (!e->splitOn ());
    auto const n = s->frames.size ();
    QVERIFY (!e->splitOn ());
    QCOMPARE (s->frames.size (), n);
    QCOMPARE (s->txCommands, 0);
  }

  void icomProbesKnownAddressesWithoutBroadcast ()
  {
    auto s = state (0x01);
    FakeIcom port {s, 0xA2, false, false};
    auto d = nc::Driver::make (nc::Family::IcomCiv, &port);
    d->replyTimeoutMs = 60;
    QCOMPARE (d->identify (), QString {"Icom IC-9700"});
    QCOMPARE (s->txCommands, 0);
  }

  void icomSixByteFrequencyAndRefusal ()
  {
    auto s = state (0x01);
    s->freq = 10368100000ull;
    FakeIcom port {s, 0xAC, false, true, 6};
    auto d = nc::Driver::make (nc::Family::IcomCiv, &port);
    QCOMPARE (d->identify (), QString {"Icom IC-905"});
    QCOMPARE (d->frequency (), quint64 {10368100000ull});
    d->setFrequency (10368200000ull);
    QCOMPARE (s->freq, quint64 {10368200000ull});
    QVERIFY_EXCEPTION_THROWN (d->setFrequency (100), nc::Error);
    QCOMPARE (s->txCommands, 0);
  }

  void icomIgnoresTransceiveFramesAndOtherRadios ()
  {
    auto s = state (0x01);
    // notizia spontanea in trasmissione libera (a 00) e risposta di un'altra radio (0x98)
    s->noise = QByteArray::fromHex ("FEFE00940000407401FD") + QByteArray::fromHex ("FEFEE09803000000000000FD");
    FakeIcom port {s, 0x94, false, true};
    auto d = nc::Driver::make (nc::Family::IcomCiv, &port);
    d->identify ();
    QCOMPARE (d->frequency (), quint64 {14074000});
  }

  void silentRadioIsAnErrorNotATransmission ()
  {
    for (auto f : {nc::Family::IcomCiv, nc::Family::Kenwood, nc::Family::Yaesu})
      {
        auto s = state ('2');
        s->silent = true;
        std::unique_ptr<FakePort> port;
        if (nc::Family::IcomCiv == f) port.reset (new FakeIcom {s, 0x94, false, true});
        else port.reset (new FakeAscii {s, nc::Family::Yaesu == f ? "0570" : "023", nc::Family::Yaesu == f, nc::Family::Yaesu == f ? 9 : 11});
        auto d = nc::Driver::make (f, port.get ());
        d->replyTimeoutMs = 30;
        QVERIFY_EXCEPTION_THROWN (d->identify (), nc::Error);
        QCOMPARE (s->txCommands, 0);
      }
  }

  void kenwoodTs590DataModeAndRearPtt ()
  {
    auto s = state ('2');
    s->noise = "IF00014074000     +00000000002000000;";     // AI rimasto acceso: si scarta
    FakeAscii port {s, "023", false, 11};
    auto d = nc::Driver::make (nc::Family::Kenwood, &port);
    QCOMPARE (d->identify (), QString {"Kenwood TS-590SG"});
    QVERIFY (s->commands.contains ("AI0"));
    exercise (*d, *s);
    QVERIFY (s->commands.contains ("FA00007074000"));
    d->setMode (nc::Mode::DataU);
    QCOMPARE (s->mode, int ('2'));
    QVERIFY (s->data);
    d->setPtt (true, true);
    QCOMPARE (s->commands.last (), QString {"TX1"});
    d->setPtt (false, true);
    QCOMPARE (s->commands.at (s->commands.size () - 2), QString {"RX"});
    QCOMPARE (s->commands.last (), QString {"IF"});             // ritorno in RX riletto
    QVERIFY (!s->ptt);
    d->setPtt (true, false);
    QCOMPARE (s->commands.last (), QString {"TX"});
    d->setPtt (false, false);
    QCOMPARE (s->txCommands, 2);
  }

  void kenwoodTs2000HasNoDataCommand ()
  {
    auto s = state ('2');
    FakeAscii port {s, "019", false, 11};
    auto d = nc::Driver::make (nc::Family::Kenwood, &port);
    QCOMPARE (d->identify (), QString {"Kenwood TS-2000"});
    d->setMode (nc::Mode::DataU);
    QVERIFY (!s->commands.contains ("DA1"));
    QCOMPARE (d->mode (), nc::Mode::USB);
    d->setPtt (true, true);                     // niente TX1 sul TS-2000
    QCOMPARE (s->commands.last (), QString {"TX"});
    QCOMPARE (s->txCommands, 1);
    d->setPtt (false, true);
  }

  void elecraftDataIsMd6 ()
  {
    auto s = state ('2');
    FakeAscii port {s, "017", false, 11};
    auto d = nc::Driver::make (nc::Family::Kenwood, &port);
    QVERIFY (d->identify ().startsWith ("Elecraft"));
    d->setMode (nc::Mode::DataU);
    QCOMPARE (s->mode, int ('6'));
    QCOMPARE (d->mode (), nc::Mode::DataU);
    QCOMPARE (s->txCommands, 0);
  }

  void kenwoodRefusedFrequencyIsReported ()
  {
    auto s = state ('2');
    FakeAscii port {s, "023", false, 11};
    auto d = nc::Driver::make (nc::Family::Kenwood, &port);
    d->identify ();
    QVERIFY_EXCEPTION_THROWN (d->setFrequency (600000000), nc::Error);   // la radio resta dov'era
    QCOMPARE (s->freq, quint64 {14074000});
  }

  void yaesuNineAndEightDigits ()
  {
    {
      auto s = state ('C');
      FakeAscii port {s, "0570", true, 9};
      auto d = nc::Driver::make (nc::Family::Yaesu, &port);
      QCOMPARE (d->identify (), QString {"Yaesu FT-991"});
      QCOMPARE (d->mode (), nc::Mode::DataU);
      exercise (*d, *s);
      QVERIFY (s->commands.contains ("FA007074000"));
      d->setMode (nc::Mode::DataU);
      QCOMPARE (s->mode, int ('C'));
      d->setPtt (true, true);
      QCOMPARE (s->commands.last (), QString {"TX1"});
      d->setPtt (false, true);
      QCOMPARE (s->commands.at (s->commands.size () - 2), QString {"TX0"});
      QCOMPARE (s->commands.last (), QString {"TX"});           // lettura, non trasmissione
      QVERIFY (!s->ptt);
      QCOMPARE (s->txCommands, 1);
    }
    {
      auto s = state ('2');
      FakeAscii port {s, "0241", true, 8};
      auto d = nc::Driver::make (nc::Family::Yaesu, &port);
      QCOMPARE (d->identify (), QString {"Yaesu FT-450"});
      d->setFrequency (50313000);
      QVERIFY (s->commands.contains ("FA50313000"));
      QVERIFY_EXCEPTION_THROWN (d->setFrequency (1296000000), nc::Error);     // 10 cifre: non ci sta
      QCOMPARE (s->txCommands, 0);
    }
  }

  void radioStuckInTransmitIsAnError ()
  {
    for (auto f : {nc::Family::IcomCiv, nc::Family::Kenwood, nc::Family::Yaesu})
      {
        auto s = state (nc::Family::Yaesu == f ? 'C' : nc::Family::Kenwood == f ? '2' : 0x01);
        std::unique_ptr<FakePort> port;
        if (nc::Family::IcomCiv == f) port.reset (new FakeIcom {s, 0x94, false, true});
        else port.reset (new FakeAscii {s, nc::Family::Yaesu == f ? "0570" : "023", nc::Family::Yaesu == f, nc::Family::Yaesu == f ? 9 : 11});
        auto d = nc::Driver::make (f, port.get ());
        d->identify ();
        QVERIFY (!d->pttOn ());
        d->setPtt (true, false);
        QVERIFY (d->pttOn ());
        d->setPtt (false, false);                   // ritorno verificato
        QVERIFY (!s->ptt);
        d->setPtt (true, false);
        s->stuck = true;
        QVERIFY_EXCEPTION_THROWN (d->setPtt (false, false), nc::Error);
        s->stuck = false;
        d->setPtt (false, false);
        QVERIFY (!s->ptt);
      }
  }

  void wrongFamilyIsRefused ()
  {
    auto s = state ('2');
    FakeAscii kenwood {s, "023", false, 11};
    auto y = nc::Driver::make (nc::Family::Yaesu, &kenwood);       // driver Yaesu su una Kenwood
    QVERIFY_EXCEPTION_THROWN (y->identify (), nc::Error);
    auto t = state ('C');
    FakeAscii yaesu {t, "0570", true, 9};
    auto k = nc::Driver::make (nc::Family::Kenwood, &yaesu);       // e viceversa
    QVERIFY_EXCEPTION_THROWN (k->identify (), nc::Error);
    QCOMPARE (s->txCommands + t->txCommands, 0);
  }

  void adapterStuckRadioGoesOfflineWithAnError ()
  {
    Transceiver::logger_type logger;
    auto s = state ('2');
    auto p = params (NbmNativeCatTransceiver::kenwood_name, TransceiverFactory::PTT_method_CAT);
    NbmNativeCatTransceiver rig {&logger, nc::Family::Kenwood,
        [s] () {return std::unique_ptr<NbmNativeCatTransceiver::Port> {new FakeAscii {s, "023", false, 11}};},
        nullptr, p};
    QSignalSpy failures {&rig, &Transceiver::failure};
    rig.start (1);
    Transceiver::TransceiverState st;
    st.online (true);
    st.frequency (14074000);
    st.ptt (true);
    rig.set (st, 2);
    QVERIFY (s->ptt);
    s->stuck = true;
    st.ptt (false);
    rig.set (st, 3);
    QCOMPARE (failures.count (), 1);             // messaggio a schermo, non un RX finto
    rig.stop ();
  }

  void adapterStartReturnsAStuckRadioToReceive ()
  {
    Transceiver::logger_type logger;
    auto s = state ('C');
    s->ptt = true;                               // rimasta in TX da prima
    auto p = params (NbmNativeCatTransceiver::yaesu_name, TransceiverFactory::PTT_method_CAT);
    NbmNativeCatTransceiver rig {&logger, nc::Family::Yaesu,
        [s] () {return std::unique_ptr<NbmNativeCatTransceiver::Port> {new FakeAscii {s, "0570", true, 9}};},
        nullptr, p};
    rig.start (1);
    QVERIFY (!s->ptt);
    rig.stop ();
  }

  void adapterRtsPttWithHardwareHandshakeIsRefused ()
  {
    Transceiver::logger_type logger;
    auto s = state ('C');
    auto p = params (NbmNativeCatTransceiver::yaesu_name, TransceiverFactory::PTT_method_RTS, "COM7");
    p.handshake = TransceiverFactory::handshake_hardware;
    NbmNativeCatTransceiver rig {&logger, nc::Family::Yaesu,
        [s] () {return std::unique_ptr<NbmNativeCatTransceiver::Port> {new FakeAscii {s, "0570", true, 9}};},
        nullptr, p};
    QSignalSpy failures {&rig, &Transceiver::failure};
    rig.start (1);
    QCOMPARE (failures.count (), 1);
    QVERIFY (!s->open);
  }

  //
  // adattatore (NbmNativeCatTransceiver): PTT solo quando chiesto, mai lasciato acceso
  //
  void adapterStartsAndPollsWithoutTransmitting ()
  {
    Transceiver::logger_type logger;
    auto s = state ('2');
    auto p = params (NbmNativeCatTransceiver::kenwood_name, TransceiverFactory::PTT_method_CAT);
    NbmNativeCatTransceiver rig {&logger, nc::Family::Kenwood,
        [s] () {return std::unique_ptr<NbmNativeCatTransceiver::Port> {new FakeAscii {s, "023", false, 11}};},
        nullptr, p};
    QSignalSpy failures {&rig, &Transceiver::failure};
    rig.start (1);
    QCOMPARE (failures.count (), 0);
    QVERIFY (s->open);
    Transceiver::TransceiverState st;
    st.online (true);
    st.frequency (7074000);
    rig.set (st, 2);
    QCOMPARE (s->freq, quint64 {7074000});
    QCOMPARE (s->txCommands, 0);
    st.ptt (true);
    rig.set (st, 3);
    QVERIFY (s->ptt);
    QCOMPARE (s->commands.last (), QString {"TX1"});         // audio posteriore scelto in params
    rig.stop ();                                               // chiusa durante la TX
    QVERIFY (!s->ptt);
    QVERIFY (!s->open);
    QCOMPARE (s->txCommands, 1);
  }

  // IC8TEM-Claude (22/12, voce 557, IK0NHT, IC-7610): split acceso sulla radio: spento all'apertura e, se l'operatore lo
  // riaccende, prima del PTT (se no la TX esce sul Sub, anche su un'altra banda)
  void adapterSwitchesTheSplitOffBeforeTransmitting_data ()
  {
    QTest::addColumn<bool> ("fakeIt");
    QTest::newRow ("split None") << false;
    QTest::newRow ("Fake It") << true;            // lo split della radio non deve chiudere il CAT
  }

  void adapterSwitchesTheSplitOffBeforeTransmitting ()
  {
    QFETCH (bool, fakeIt);
    Transceiver::logger_type logger;
    auto s = state (0x01);
    s->split = true;
    auto p = params (NbmNativeCatTransceiver::icom_name, TransceiverFactory::PTT_method_CAT);
    std::unique_ptr<Transceiver> native {new NbmNativeCatTransceiver {&logger, nc::Family::IcomCiv,
        [s] () {return std::unique_ptr<NbmNativeCatTransceiver::Port> {new FakeIcom {s, 0x98, false, true}};},
        nullptr, p}};
    if (fakeIt) native.reset (new EmulateSplitTransceiver {&logger, std::move (native)});
    auto& rig = *native;
    QSignalSpy failures {&rig, &Transceiver::failure};
    rig.start (1);
    QVERIFY (!s->split);
    Transceiver::TransceiverState st;
    st.online (true);
    st.frequency (14074000);
    rig.set (st, 2);
    s->split = true;                              // tasto SPLIT sulla radio
    QTest::qWait (2500);                          // lettura ogni secondo
    s->frames.clear ();
    st.ptt (true);
    rig.set (st, 3);
    QVERIFY (s->ptt);
    QVERIFY (!s->split);
    int off = -1, tx = -1;
    for (int i = 0; i < s->frames.size (); ++i)
      {
        if (s->frames.at (i) == QByteArray::fromHex ("FEFE98E00F00FD") && off < 0) off = i;
        if (s->frames.at (i) == QByteArray::fromHex ("FEFE98E01C0001FD") && tx < 0) tx = i;
      }
    QVERIFY (off >= 0 && tx > off);
    rig.stop ();
    QVERIFY (!s->ptt);
    QCOMPARE (failures.count (), 0);
  }

  void adapterStartFailureNeverKeys ()
  {
    Transceiver::logger_type logger;
    auto s = state (0x01);
    s->silent = true;
    auto p = params (NbmNativeCatTransceiver::icom_name, TransceiverFactory::PTT_method_DTR, "COM7");
    NbmNativeCatTransceiver rig {&logger, nc::Family::IcomCiv,
        [s] () {
          auto port = new FakeIcom {s, 0x94, false, true};
          return std::unique_ptr<NbmNativeCatTransceiver::Port> {port};
        },
        nullptr, p};
    QSignalSpy failures {&rig, &Transceiver::failure};
    QElapsedTimer t;
    t.start ();
    rig.start (1);
    QCOMPARE (failures.count (), 1);
    QVERIFY (!s->open);
    QVERIFY (!s->dtrEverHigh);
    QCOMPARE (s->txCommands, 0);
    QVERIFY (t.elapsed () < 30000);
  }

  void adapterDtrOnTheCatPortStaysLowUntilPtt ()
  {
    Transceiver::logger_type logger;
    auto s = state ('C');
    s->dtr = s->rts = true;                    // come Windows puo' lasciarle all'apertura
    auto p = params (NbmNativeCatTransceiver::yaesu_name, TransceiverFactory::PTT_method_DTR, "COM7");
    QCOMPARE (NbmNativeCatTransceiver::ptt_line_on_cat_port (p), NbmNativeCatTransceiver::PortLine::dtr);
    NbmNativeCatTransceiver rig {&logger, nc::Family::Yaesu,
        [s] () {return std::unique_ptr<NbmNativeCatTransceiver::Port> {new FakeAscii {s, "0570", true, 9}};},
        nullptr, p};
    rig.start (1);
    QVERIFY (!s->dtr);
    QVERIFY (!s->rts);
    s->dtrEverHigh = false;
    Transceiver::TransceiverState st;
    st.online (true);
    st.frequency (14074000);
    rig.set (st, 2);
    QVERIFY (!s->dtrEverHigh);
    st.ptt (true);
    rig.set (st, 3);
    QVERIFY (s->dtr);
    QCOMPARE (s->txCommands, 0);               // il PTT e' la linea, non il comando CAT
    st.ptt (false);
    rig.set (st, 4);
    QVERIFY (!s->dtr);
    st.ptt (true);
    rig.set (st, 5);
    rig.stop ();
    QVERIFY (!s->dtr);
  }

  void adapterRtsForcedHighIsKeptWhenNotThePttLine ()
  {
    Transceiver::logger_type logger;
    auto s = state ('C');
    auto p = params (NbmNativeCatTransceiver::yaesu_name, TransceiverFactory::PTT_method_CAT);
    p.force_rts = true;
    p.rts_high = true;                         // interfaccia alimentata da RTS
    NbmNativeCatTransceiver rig {&logger, nc::Family::Yaesu,
        [s] () {return std::unique_ptr<NbmNativeCatTransceiver::Port> {new FakeAscii {s, "0570", true, 9}};},
        nullptr, p};
    rig.start (1);
    QVERIFY (s->rts);
    QVERIFY (!s->dtr);
    rig.stop ();
  }

  //
  // IC8TEM-Claude (16/12, voce 413, IZ0BTV): accendere all'avvio e spegnere alla chiusura (radio finte)
  //
  void powerOnAtStartWakesAKenwood ()
  {
    Transceiver::logger_type logger;
    auto s = state ('2');
    s->off = true;
    s->bootSilentIds = 3;                        // tre ID; senza risposta: identify si ritenta dopo l'accensione
    auto p = params (NbmNativeCatTransceiver::kenwood_name, TransceiverFactory::PTT_method_CAT);
    p.poll_interval |= rig__power;
    NbmNativeCatTransceiver rig {&logger, nc::Family::Kenwood,
        [s] () {return std::unique_ptr<NbmNativeCatTransceiver::Port> {new FakeAscii {s, "023", false, 11}};},
        nullptr, p};
    QSignalSpy failures {&rig, &Transceiver::failure};
    rig.start (1);
    QCOMPARE (failures.count (), 0);
    QVERIFY (!s->off);
    QCOMPARE (s->commands.value (0), QString {"PS1"});
    QCOMPARE (s->commands.value (1), QString {"PS1"});
    QCOMPARE (s->txCommands, 0);
    rig.stop ();
    QVERIFY (!s->off);                           // lo stop non spegne mai
    QVERIFY (!s->commands.contains ("PS0"));
  }

  void noPowerOnWhenNotAsked ()
  {
    Transceiver::logger_type logger;
    auto s = state ('C');
    s->off = true;
    auto p = params (NbmNativeCatTransceiver::yaesu_name, TransceiverFactory::PTT_method_CAT);
    NbmNativeCatTransceiver rig {&logger, nc::Family::Yaesu,
        [s] () {return std::unique_ptr<NbmNativeCatTransceiver::Port> {new FakeAscii {s, "0570", true, 9}};},
        nullptr, p};
    QSignalSpy failures {&rig, &Transceiver::failure};
    rig.start (1);
    QCOMPARE (failures.count (), 1);             // radio spenta: il CAT non si collega
    QVERIFY (s->off);
    QVERIFY (!s->commands.contains ("PS1"));
    auto const writes = s->writes;
    rig.power_off ();                            // CAT non collegato (anche: porta tenuta da un'altra istanza)
    QCOMPARE (s->writes, writes);
  }

  void powerOffWhenAskedAndReceiving ()
  {
    Transceiver::logger_type logger;
    auto s = state ('C');
    auto p = params (NbmNativeCatTransceiver::yaesu_name, TransceiverFactory::PTT_method_CAT);
    NbmNativeCatTransceiver rig {&logger, nc::Family::Yaesu,
        [s] () {return std::unique_ptr<NbmNativeCatTransceiver::Port> {new FakeAscii {s, "0570", true, 9}};},
        nullptr, p};
    rig.start (1);
    QVERIFY (s->open);
    rig.power_off ();
    QVERIFY (!s->off);                           // power_off arma soltanto
    QElapsedTimer t;
    t.start ();
    rig.stop ();                                 // la chiusura: prima il ritorno in ricezione, poi PS0;
    QVERIFY (s->off);
    QCOMPARE (s->commands.last (), QString {"PS0"});
    QCOMPARE (s->txCommands, 0);
    QVERIFY (t.elapsed () < 3000);               // niente attese su una radio gia' spenta
  }

  void powerOffNeverDuringTransmit ()
  {
    Transceiver::logger_type logger;
    auto s = state ('2');
    auto p = params (NbmNativeCatTransceiver::kenwood_name, TransceiverFactory::PTT_method_CAT);
    NbmNativeCatTransceiver rig {&logger, nc::Family::Kenwood,
        [s] () {return std::unique_ptr<NbmNativeCatTransceiver::Port> {new FakeAscii {s, "023", false, 11}};},
        nullptr, p};
    rig.start (1);
    Transceiver::TransceiverState st;
    st.online (true);
    st.frequency (14074000);
    st.ptt (true);
    rig.set (st, 2);
    QVERIFY (s->ptt);
    rig.power_off ();
    rig.stop ();
    QVERIFY (!s->off);
    QVERIFY (!s->commands.contains ("PS0"));
    QVERIFY (!s->ptt);
  }

  void icomPowerOffAndNoNativePowerOn ()
  {
    Transceiver::logger_type logger;
    auto s = state (0x01);
    auto p = params (NbmNativeCatTransceiver::icom_name, TransceiverFactory::PTT_method_CAT);
    p.poll_interval |= rig__power;               // Icom nativo: l'accensione non c'e' (serve l'indirizzo)
    NbmNativeCatTransceiver rig {&logger, nc::Family::IcomCiv,
        [s] () {return std::unique_ptr<NbmNativeCatTransceiver::Port> {new FakeIcom {s, 0x94, true, true}};},
        nullptr, p};
    QSignalSpy failures {&rig, &Transceiver::failure};
    rig.start (1);
    QCOMPARE (failures.count (), 0);
    for (auto const& f : s->frames) QVERIFY (!f.contains (QByteArray::fromHex ("1801FD")));
    rig.power_off ();
    QElapsedTimer t;
    t.start ();
    rig.stop ();
    QVERIFY (s->off);
    QCOMPARE (s->frames.last (), QByteArray::fromHex ("FEFE94E01800FD"));
    QCOMPARE (s->txCommands, 0);
    QVERIFY (t.elapsed () < 3000);
  }

  void pttLineClassification ()
  {
    using PL = NbmNativeCatTransceiver::PortLine;
    QCOMPARE (NbmNativeCatTransceiver::ptt_line_on_cat_port (params ("x", TransceiverFactory::PTT_method_RTS, "CAT")), PL::rts);
    QCOMPARE (NbmNativeCatTransceiver::ptt_line_on_cat_port (params ("x", TransceiverFactory::PTT_method_RTS, "com7")), PL::rts);
    QCOMPARE (NbmNativeCatTransceiver::ptt_line_on_cat_port (params ("x", TransceiverFactory::PTT_method_RTS, "COM8")), PL::none);
    QCOMPARE (NbmNativeCatTransceiver::ptt_line_on_cat_port (params ("x", TransceiverFactory::PTT_method_VOX, "COM7")), PL::none);
    QCOMPARE (NbmNativeCatTransceiver::ptt_line_on_cat_port (params ("x", TransceiverFactory::PTT_method_CAT, "COM7")), PL::none);
    QCOMPARE (NbmNativeCatTransceiver::ptt_line_on_cat_port (params ("x", TransceiverFactory::PTT_method_DTR, "")), PL::dtr);
    QCOMPARE (NbmNativeCatTransceiver::ptt_line_on_cat_port (params ("x", TransceiverFactory::PTT_method_DTR, "None")), PL::dtr);
    QCOMPARE (NbmNativeCatTransceiver::ptt_line_on_cat_port (params ("x", TransceiverFactory::PTT_method_DTR, "\\\\.\\COM7")), PL::dtr);
  }

  //
  // elenco unico: alias e motori
  //
  void catalogResolvesWithoutDuplicates ()
  {
    QStringList const keys {"None", "Icom IC-7300", "Yaesu FTDX-10", "Yaesu FTDX-101D", "Yaesu FTX-1", "GUOHETEC Q900",
                            "FlexRadio 6xxx", "TAPR Thetis", "TCI-client1", "Icom LAN", "Kenwood TS-990S",
                            NbmNativeCatTransceiver::icom_name, "Elecraft K3", "Elecraft K3S"};
    using nbm::rigs::resolve;
    QCOMPARE (resolve ("Icom IC-7300", keys), QString {"Icom IC-7300"});              // gia' nell'elenco: uguale
    QCOMPARE (resolve ("icom ic-7300", keys), QString {"Icom IC-7300"});
    QCOMPARE (resolve ("Flex-radio 6xxx", keys), QString {"FlexRadio 6xxx"});         // JTDX
    QVERIFY (resolve ("Guohe Q900", keys).isEmpty ());                               // JTDX: driver Yaesu, da noi guohetec
    QCOMPARE (resolve ("Thetis ", keys), QString {"TAPR Thetis"});
    nbm::rigs::Match how;
    QVERIFY (resolve ("Yaesu FT-DX10", keys).isEmpty ());                            // MSHV: approssimato solo
    QCOMPARE (resolve ("Yaesu FT-DX10", keys, &how), QString {"Yaesu FTDX-10"});     // se chiesto (importazione)
    QCOMPARE (how, nbm::rigs::Match::Squeezed);
    QCOMPARE (resolve ("Flex-radio 6xxx", keys, &how), QString {"FlexRadio 6xxx"});
    QCOMPARE (how, nbm::rigs::Match::Alias);
    QCOMPARE (resolve ("Kenwood TS-990s", keys, &how), QString {"Kenwood TS-990S"});
    QCOMPARE (how, nbm::rigs::Match::Exact);
    QVERIFY (resolve ("Yaesu FT-DX101", keys, &how).isEmpty ());                     // D o MP: a mano
    QVERIFY (resolve ("Elecraft K3/KX3", keys, &how).isEmpty ());                    // K3 o KX3: a mano
    QCOMPARE (resolve ("TCI Client RX1", keys), QString {"TCI-client1"});
    QVERIFY (resolve ("Radio inventata 9000", keys).isEmpty ());
    QVERIFY (resolve ("", keys).isEmpty ());
    // uguale togliendo spazi e trattini, ma con due voci possibili non si sceglie
    QVERIFY (resolve ("Icom IC7300", QStringList {"Icom IC-7300", "Icom IC 7300"}, &how).isEmpty ());

    // ogni alias punta a una voce diversa dal suo nome (niente cicli) e non e' gia' una chiave
    int n {0};
    auto const* a = nbm::rigs::aliases (&n);
    QVERIFY (n > 20);
    for (int i = 0; i < n; ++i)
      QVERIFY2 (QString {a[i].from} != QString {a[i].to}, a[i].from);
  }

  void catalogEngines ()
  {
    using E = nbm::rigs::Engine;
    QCOMPARE (nbm::rigs::engineOf ("Icom IC-7300"), E::Hamlib);
    QCOMPARE (nbm::rigs::engineOf (NbmNativeCatTransceiver::icom_name), E::Native);
    QCOMPARE (nbm::rigs::engineOf (NbmNativeCatTransceiver::kenwood_name), E::Native);
    QCOMPARE (nbm::rigs::engineOf (NbmNativeCatTransceiver::yaesu_name), E::Native);
    QCOMPARE (nbm::rigs::engineOf ("Icom LAN"), E::IcomLan);
    QCOMPARE (nbm::rigs::engineOf ("TCI-client2"), E::Tci);
    QCOMPARE (nbm::rigs::engineOf ("OmniRig Rig 1"), E::OmniRig);
    QCOMPARE (nbm::rigs::engineOf ("DX Lab Suite Commander"), E::DxLab);
    QCOMPARE (nbm::rigs::engineOf ("Ham Radio Deluxe"), E::Hrd);
    QCOMPARE (nbm::rigs::engineOf ("None"), E::None);
  }
};

QTEST_GUILESS_MAIN (TestNbmNativeCat)
#include "test_nbm_native_cat.moc"

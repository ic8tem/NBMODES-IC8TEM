// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (18/12, voce 497, IC8TEM: «Rimetto io il modo giusto»): radio in un modo che non va per i modi digitali
// con Abilita TX acceso (widgets/NbmRigModeFix.hpp). In fondo un piccolo simulatore di una radio che rifiuta il cambio:
// al massimo 2 tentativi in 10 minuti, poi avviso, niente cicli.
#include <QTest>

#include "RadioModePolicy.hpp"
#include "Transceiver/NbmIcomCiv.hpp"
#include "widgets/NbmRigModeFix.hpp"

using namespace nbm::rigmode;

namespace
{
  Situation rx (Mode m)
  {
    Situation s;
    s.catControlsMode = true;
    s.enableTx = true;
    s.observed = m;
    s.wanted = Mode::Data;
    return s;
  }

  // voce 510: quello che fanno Configuration (handle_mode_status, check_usb_reading ogni 500 ms) e nbmRigModeFix, con
  // l'orologio finto. Il CAT dice un modo solo quando cambia e mai col PTT alzato (TransceiverBase)
  struct Rig
  {
    using T = Transceiver;
    RadioModePolicy policy;
    UsbHold hold;
    QVector<qint64> attempts;
    T::MODE wanted {T::DIG_U};
    qint64 now {1000000};
    bool enableTx {true};
    bool tx {false};
    bool refuses {false};     // radio che non distingue USB da DATA: rilegge sempre USB
    int restores {0};
    int stops {0};

    explicit Rig (T::MODE w = T::DIG_U) : wanted {w}
    {
      policy.configure (w);
      command ();
    }

    // modo rimandato alla radio e riletto dopo 1,5 s
    void command ()
    {
      policy.prepare (1);
      now += 1500;
      status (refuses ? T::USB : wanted);
    }

    void status (T::MODE m)
    {
      bool const managed = policy.ready () && policy.has_prepared ();
      if (!hold.reading (wanted == T::DIG_U, m == T::USB, managed, now, tx)) apply (m);
    }

    void wait (int ms)
    {
      for (int t = 0; t < ms; t += 500)
        {
          now += 500;
          if (hold.confirmed (now, tx, true)) apply (T::USB);
        }
    }

    void apply (T::MODE m)
    {
      bool const was = policy.yielded ();
      policy.observe ({m, T::ModeStatusKind::Observed}, 1);
      if (was || !policy.yielded ()) return;
      auto s = rx (m == T::USB ? Mode::Usb : m == T::DIG_U ? Mode::Data : Mode::Am);
      s.wanted = wanted == T::USB ? Mode::Usb : Mode::Data;
      s.enableTx = enableTx;
      s.transmitting = tx;
      if (decide (s, attempts, now) == Action::Restore)
        {
          ++restores;
          noteAttempt (attempts, now);
          command ();
        }
      else
        {
          ++stops;
          enableTx = false;
        }
    }
  };
}

class TestNbmRigModeFix : public QObject
{
  Q_OBJECT

private:
  Q_SLOT void goodModesUntouched ()
  {
    QVector<qint64> a;
    auto usb = rx (Mode::Usb);
    usb.wanted = Mode::Usb;
    QCOMPARE (decide (usb, a, 0), Action::None);
    QCOMPARE (decide (rx (Mode::Data), a, 0), Action::None);
    QCOMPARE (decide (rx (Mode::Unknown), a, 0), Action::None);   // modo non letto: non si giudica
  }

  Q_SLOT void wrongModesRestored_data ()
  {
    QTest::addColumn<int> ("mode");
    for (auto m : {Mode::Am, Mode::Fm, Mode::DataFm, Mode::Cw, Mode::CwR, Mode::Lsb, Mode::DataLsb, Mode::Fsk, Mode::FskR})
      QTest::newRow (qPrintable (name (m))) << int (m);
  }
  Q_SLOT void wrongModesRestored ()
  {
    QFETCH (int, mode);
    QVector<qint64> a;
    QCOMPARE (decide (rx (Mode (mode)), a, 0), Action::Restore);
  }

  Q_SLOT void modeNoneNeverTouches ()
  {
    // Impostazioni › Radio › Mode = None: non si tocca niente
    auto s = rx (Mode::Am);
    s.catControlsMode = false;
    QVector<qint64> a;
    QCOMPARE (decide (s, a, 0), Action::None);
  }

  Q_SLOT void enableTxOffNothing ()
  {
    auto s = rx (Mode::Fm);
    s.enableTx = false;
    QVector<qint64> a;
    QCOMPARE (decide (s, a, 0), Action::None);
  }

  // voce 842 (IK0NHT): clic su FT8 o FT4 con la radio in un altro modo, Abilita TX spento
  Q_SLOT void modeClickRestoresOnce ()
  {
    for (auto m : {Mode::Lsb, Mode::Cw, Mode::Am, Mode::Fm, Mode::Usb})
      {
        auto s = rx (m);
        s.enableTx = false;
        QVERIFY (clickRestores (s, true));
        QVERIFY (clickRestores (s, false));   // radio gia' cosi' all'avvio: controllo non ancora ceduto
        QVector<qint64> a;
        QCOMPARE (decide (s, a, 0), Action::None);   // senza clic la radio resta dove l'ha messa l'operatore
        s.transmitting = true;
        QVERIFY (!clickRestores (s, true));
        s.transmitting = false;
        s.catControlsMode = false;   // Mode = None
        QVERIFY (!clickRestores (s, true));
      }
    auto s = rx (Mode::Data);
    s.enableTx = false;
    QVERIFY (!clickRestores (s, false));   // gia' a posto: niente comandi in piu'
    s.wanted = s.observed = Mode::Usb;
    QVERIFY (!clickRestores (s, false));
  }

  Q_SLOT void neverDuringTx ()
  {
    auto s = rx (Mode::Cw);
    s.transmitting = true;
    QVector<qint64> a;
    QCOMPARE (decide (s, a, 0), Action::StopThenRestore);
  }

  Q_SLOT void twoAttemptsThenGiveUp ()
  {
    QVector<qint64> a;
    qint64 t = 1000000;
    QCOMPARE (decide (rx (Mode::Am), a, t), Action::Restore);
    noteAttempt (a, t);
    QCOMPARE (decide (rx (Mode::Am), a, t + 3000), Action::Restore);
    noteAttempt (a, t + 3000);
    QCOMPARE (decide (rx (Mode::Am), a, t + 6000), Action::GiveUp);
    // dopo 10 minuti dal primo tentativo ne resta uno: un altro si puo'
    QCOMPARE (decide (rx (Mode::Am), a, t + kWindowMs + 1), Action::Restore);
    noteAttempt (a, t + kWindowMs + 1);
    QCOMPARE (a.size (), 2);   // quello scaduto e' tolto
  }

  // radio che rifiuta sempre: a ogni rimando la radio torna in AM e il controllo viene ceduto di nuovo
  Q_SLOT void refusingRadioNoLoop ()
  {
    QVector<qint64> a;
    int sent = 0, stops = 0;
    qint64 t = 5000000;
    for (int i = 0; i < 50; ++i, t += 2000)
      {
        auto const act = decide (rx (Mode::Am), a, t);
        if (act == Action::Restore) {++sent; noteAttempt (a, t);}
        else if (act == Action::GiveUp) ++stops;
      }
    QCOMPARE (sent, kMaxAttempts);
    QCOMPARE (stops, 48);   // il chiamante ferma la TX (Abilita TX spento): in realta' l'evento non torna piu'
  }

  // --- voce 510: DATA nelle Impostazioni e radio in USB ---------------------------------------------------------

  Q_SLOT void usbInsteadOfDataRestored ()
  {
    QVector<qint64> a;
    QCOMPARE (decide (rx (Mode::Usb), a, 0), Action::Restore);
    noteAttempt (a, 0);
    noteAttempt (a, 1000);
    QCOMPARE (decide (rx (Mode::Usb), a, 2000), Action::GiveUp);
    auto s = rx (Mode::Usb);
    s.enableTx = false;
    QCOMPARE (decide (s, {}, 0), Action::None);   // Abilita TX spento: l'operatore puo' andare in fonia
  }

  Q_SLOT void usbOrNoneInSettingsUnchanged ()
  {
    for (auto observed : {Mode::Usb, Mode::Data, Mode::Unknown})
      {
        auto s = rx (observed);
        s.wanted = Mode::Usb;
        QCOMPARE (decide (s, {}, 0), Action::None);
        s.wanted = Mode::Unknown;
        s.catControlsMode = false;
        QCOMPARE (decide (s, {}, 0), Action::None);
      }
    // con USB nelle Impostazioni nessuna lettura si tiene da parte: DATA letto dalla radio vale subito, come prima
    Rig r {Transceiver::USB};
    r.status (Transceiver::DIG_U);
    QVERIFY (!r.hold.pending ());
    QVERIFY (r.policy.yielded ());
    QCOMPARE (r.restores, 0);
    QCOMPARE (r.stops, 1);
  }

  Q_SLOT void operatorSwitchesToUsb ()
  {
    Rig r;
    r.status (Transceiver::USB);
    QVERIFY (r.policy.ready ());          // si aspetta la conferma
    r.wait (2500);
    QCOMPARE (r.restores, 0);
    r.wait (1000);
    QCOMPARE (r.restores, 1);
    QVERIFY (r.policy.ready ());          // rimessa in DATA
    QVERIFY (r.enableTx);
    QCOMPARE (r.stops, 0);
  }

  // una lettura strana ogni 20 s per mezz'ora: nessun QSO fermato e nessun tentativo bruciato
  Q_SLOT void singleOddReadingsNeverStop ()
  {
    Rig r;
    for (int i = 0; i < 90; ++i)
      {
        r.status (Transceiver::USB);
        r.wait (1000);
        r.status (Transceiver::DIG_U);
        r.wait (19000);
      }
    QCOMPARE (r.restores, 0);
    QCOMPARE (r.stops, 0);
    QVERIFY (r.enableTx);
    QVERIFY (r.policy.ready ());
  }

  // lettura strana proprio mentre parte la TX: in TX la radio non si rilegge, il QSO va avanti; il PTT ha rimesso DATA e
  // la prima lettura dopo la TX lo conferma. Se invece la radio resta in USB si rimette a posto in ricezione
  Q_SLOT void oddReadingJustBeforeTx_data ()
  {
    QTest::addColumn<bool> ("back");
    QTest::newRow ("la radio e' in DATA") << true;
    QTest::newRow ("la radio e' davvero in USB") << false;
  }
  Q_SLOT void oddReadingJustBeforeTx ()
  {
    QFETCH (bool, back);
    Rig r;
    r.status (Transceiver::USB);
    r.tx = true;
    r.wait (12600);
    QCOMPARE (r.stops, 0);
    QVERIFY (r.policy.ready ());
    r.tx = false;
    r.wait (1000);
    if (back) r.status (Transceiver::DIG_U);
    r.wait (5000);
    QCOMPARE (r.stops, 0);
    QCOMPARE (r.restores, back ? 0 : 1);
    QVERIFY (r.enableTx);
  }

  // radio che non distingue USB da DATA: 2 tentativi, poi TX ferma come prima, senza cicli
  Q_SLOT void rigWithoutDataStopsAsBefore ()
  {
    Rig r;
    r.refuses = true;
    r.command ();
    r.wait (60000);
    QCOMPARE (r.restores, kMaxAttempts);
    QCOMPARE (r.stops, 1);
    QVERIFY (!r.enableTx);
  }

  // finestra ferma o PC sospeso per 20 s: la lettura non diventa vecchia da sola
  Q_SLOT void frozenWindowDoesNotConfirm ()
  {
    UsbHold h;
    QVERIFY (h.reading (true, true, true, 1000, false));
    QVERIFY (!h.confirmed (21000, false, true));
    QVERIFY (!h.confirmed (5000, false, true));   // orologio tornato indietro
    QVERIFY (h.confirmed (6500, false, true));
    QVERIFY (!h.pending ());
  }

  // OmniRig dice il modo solo quando cambia: USB letto, parte la TX, il PTT rimette DATA e l'avviso arriva in TX (scartato).
  // Dopo la TX nessuno ha smentito USB, ma lo stato della radio e' DATA: non si conferma
  Q_SLOT void omniRigDataPutBackByThePtt ()
  {
    UsbHold h;
    QVERIFY (h.reading (true, true, true, 0, false));
    for (qint64 t = 500; t <= 13000; t += 500) QVERIFY (!h.confirmed (t, true, false));
    for (qint64 t = 13500; t <= 30000; t += 500) QVERIFY (!h.confirmed (t, false, false));
    QVERIFY (!h.pending ());
  }

  // IC-7610 di IK0NHT (USB-D2 per l'audio dalla USB): il CAT legge il modo (04) e poi il DATA (1A 06)
  Q_SLOT void ic7610OfIk0nht ()
  {
    int data = 2;
    bool refuseData = false;
    nbm::IcomModeSplit radio {[&] (QByteArray const& c, bool * ok) {
        if (ok) *ok = true;
        if (c.startsWith (QByteArray::fromHex ("1A06")))
          {
            if (refuseData) {if (ok) *ok = false; return QByteArray {};}
            return QByteArray::fromHex ("1A06") + char (data) + char (1);
          }
        return QByteArray::fromHex ("040101");
      }};
    auto const read = [&radio] {
        bool d = false;
        int const m = radio.mode (&d);
        return m != 1 ? Transceiver::UNK : d ? Transceiver::DIG_U : Transceiver::USB;
      };
    Rig r;
    QCOMPARE (read (), Transceiver::DIG_U);
    // risposta al DATA persa: resta DATA, nemmeno una lettura strana
    refuseData = true;
    QCOMPARE (read (), Transceiver::DIG_U);
    refuseData = false;
    // DATA spento e riacceso subito dal tasto della radio: niente
    data = 0;
    r.status (read ());
    r.wait (1500);
    data = 2;
    r.status (read ());
    r.wait (10000);
    QCOMPARE (r.restores, 0);
    // DATA spento davvero: si rimette, Abilita TX resta acceso
    data = 0;
    QCOMPARE (read (), Transceiver::USB);
    r.status (read ());
    r.wait (4000);
    QCOMPARE (r.restores, 1);
    QCOMPARE (r.stops, 0);
    QVERIFY (r.enableTx);
  }

  Q_SLOT void names ()
  {
    QCOMPARE (name (Mode::Data), QStringLiteral ("DATA"));
    QCOMPARE (name (Mode::Am), QStringLiteral ("AM"));
  }
};

QTEST_GUILESS_MAIN (TestNbmRigModeFix)
#include "test_nbm_rig_mode_fix.moc"

// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM, voce 102 (per la 1.7.1): collaudo guidato dell'IC-7300 in HF (Strumenti › Collaudo guidato IC-7300).
// Logica pura dei passi, senza interfaccia e senza radio: elenco dei passi, esiti, dipendenze, rapporto di testo.
// Il collaudo non comanda mai la radio e non trasmette mai: ogni passo che richiede la TX dice quale pulsante
// della finestra principale preme l'OPERATORE. Provata da test_nbm_ic7300_checkup.
#ifndef NBM_IC7300_CHECKUP_HPP
#define NBM_IC7300_CHECKUP_HPP

#include <QCoreApplication>
#include <QDateTime>
#include <QString>
#include <QStringList>
#include <QVector>

namespace nbm
{
  namespace ic7300check
  {
    enum class Outcome {Pending, Passed, Failed, Skipped};

    struct Step
    {
      QString id;              // chiave fissa (rapporto, prove)
      QString title;
      QString action;          // cosa fa l'operatore
      QString expected;        // esito atteso
      QString txButton;        // vuoto = il passo non trasmette; altrimenti il pulsante che preme l'operatore
      QStringList dependsOn;   // id dei passi che devono essere riusciti perché questo abbia senso
      Outcome outcome {Outcome::Pending};
      QString note;

      bool needsTx () const {return !txButton.isEmpty ();}
    };

    inline QString tr (char const * s) {return QCoreApplication::translate ("NbmIc7300Checkup", s);}

    // I passi, nell'ordine in cui si fanno. Testi in inglese come il resto del programma, tradotti in wsjtx_it.ts.
    inline QVector<Step> defaultSteps ()
    {
      QVector<Step> s;
      auto add = [&s] (char const * id, QString title, QString action, QString expected,
                       QString txButton = {}, QStringList deps = {}) {
        Step st;
        st.id = QString::fromLatin1 (id);
        st.title = title;
        st.action = action;
        st.expected = expected;
        st.txButton = txButton;
        st.dependsOn = deps;
        s.append (st);
      };
      add ("cat_usb", tr ("CAT over USB"),
           tr ("Connect the IC-7300 with the USB cable. Settings › Radio: rig «Icom IC-7300» (Hamlib 3073), the COM port "
               "of the radio, 115200 baud; on the radio: Menu › Set › Connectors › CI-V USB Baud Rate 115200, "
               "CI-V USB Echo Back OFF. Press «Test CAT»."),
           tr ("The «Test CAT» button turns green and the main window shows the frequency of the radio."));
      add ("freq_read", tr ("Frequency read (20 m)"),
           tr ("Turn the main dial of the radio to 14.074 MHz."),
           tr ("The frequency in the main window follows the dial within about one second."),
           {}, {QStringLiteral ("cat_usb")});
      add ("freq_write", tr ("Frequency write (40 m and 20 m)"),
           tr ("Choose 40 m in the band list of the main window, then 20 m."),
           tr ("The radio moves to 7.074.00 and then to 14.074.00, with no error message."),
           {}, {QStringLiteral ("cat_usb")});
      add ("mode_data", tr ("Mode USB-D (DATA)"),
           tr ("Settings › Radio › Mode: «Data/Pkt». Change band once so the mode is sent."),
           tr ("The display of the radio shows USB-D (USB with the D of DATA), not plain USB."),
           {}, {QStringLiteral ("cat_usb")});
      add ("ptt_cat", tr ("PTT over CAT"),
           tr ("Connect a dummy load or a tuned antenna and set the RF power of the radio low (10 %). "
               "Settings › Radio › PTT method: CAT. Press «Test PTT» yourself, then press it again to stop."),
           tr ("The radio goes to TX (red TX light) and comes back to RX when you press the button again."),
           tr ("Test PTT"), {QStringLiteral ("cat_usb")});
      add ("rf_power", tr ("RF power read and set"),
           tr ("Look at the «Power» slider next to Vol TX (it appears only when the radio offers its RF power). "
               "Move it to 10 %."),
           tr ("The slider starts at the RF POWER value of the radio; after moving it the radio shows 10 % "
               "(no transmission is needed)."),
           {}, {QStringLiteral ("cat_usb")});
      add ("audio_rx", tr ("RX audio level"),
           tr ("Settings › Audio › Input: «USB Audio CODEC» of the radio. Listen to 14.074 MHz with the band open."),
           tr ("The level meter at the bottom left stays between 30 and 60 dB (green); the waterfall shows "
               "the FT8 signals."));
      add ("tune_dummy", tr ("Tune at low power into a dummy load"),
           tr ("Dummy load connected, RF power 10 %. Press «Tune» yourself; press it again to stop."),
           tr ("The radio sends a carrier of about 10 W for the time chosen and then stops; SWR close to 1."),
           tr ("Tune"), {QStringLiteral ("ptt_cat")});
      add ("alc_zero", tr ("ALC at zero"),
           tr ("During Tune, show the ALC meter on the radio (METER key). Lower Vol TX (or USB MOD Level "
               "of the radio) until the ALC bar disappears."),
           tr ("ALC at zero with the power still steady: the transmitted signal is clean."),
           tr ("Tune"), {QStringLiteral ("ptt_cat")});
      add ("ft8_decodes", tr ("FT8 decodes on 14.074"),
           tr ("Mode FT8, band 20 m (14.074 MHz), F Tol at the maximum. Wait two periods."),
           tr ("Lines appear in Band Activity within 30 seconds."),
           {}, {QStringLiteral ("audio_rx")});
      add ("dt_check", tr ("DT of the decodes"),
           tr ("Look at the DT column of the decoded lines."),
           tr ("Most stations are between -0.5 and +0.5 s; if not, synchronize the PC clock."),
           {}, {QStringLiteral ("ft8_decodes")});
      add ("ft8_qso", tr ("Complete FT8 QSO with Auto Seq"),
           tr ("Auto Seq on. Double-click a CQ and press «Enable Tx» yourself; answer as usual."),
           tr ("The sequence reaches RR73/73 by itself and the Log QSO window opens."),
           tr ("Enable Tx"), {QStringLiteral ("ptt_cat"), QStringLiteral ("ft8_decodes")});
      add ("watchdog", tr ("TX watchdog"),
           tr ("Settings › General › Tx watchdog: a short time for the test (e.g. 2 min). Call CQ with "
               "«Enable Tx» yourself and wait without touching anything."),
           tr ("When the time is over, TX stops by itself and the watchdog message is shown."),
           tr ("Enable Tx"), {QStringLiteral ("ptt_cat")});
      add ("hold_call", tr ("Right click on Enable Tx (hold the call)"),
           tr ("With a callsign in the DX Call box, right-click «Enable Tx»."),
           tr ("The callsign is held: you call it for the watchdog time, then the program waits again "
               "without calling."),
           tr ("Enable Tx"), {QStringLiteral ("ptt_cat")});
      add ("split", tr ("Split / Fake It"),
           tr ("Settings › Radio › Split operation: «Rig», then «Fake It». Each time, transmit yourself "
               "with «Tune» with the TX frequency above 2000 Hz."),
           tr ("«Rig»: the radio uses VFO B for TX. «Fake It»: the radio frequency moves during TX. "
               "In both cases the audio tone stays between 1500 and 2000 Hz."),
           tr ("Tune"), {QStringLiteral ("ptt_cat")});
      add ("band_return", tr ("Frequency after a band change"),
           tr ("Go to 40 m, then 20 m, then back to 40 m with the band list."),
           tr ("The radio comes back to 7.074.00 in USB-D every time; no wrong band, no wrong mode."),
           {}, {QStringLiteral ("freq_write")});
      return s;
    }

    inline QString outcomeWord (Outcome o)
    {
      switch (o)
        {
        case Outcome::Passed: return tr ("PASSED");
        case Outcome::Failed: return tr ("FAILED");
        case Outcome::Skipped: return tr ("SKIPPED");
        default: return tr ("NOT DONE");
        }
    }

    class Session
    {
    public:
      explicit Session (QVector<Step> steps = defaultSteps ()) : steps_ {steps} {}

      int count () const {return steps_.size ();}
      Step const& step (int i) const {return steps_.at (i);}
      int current () const {return current_;}

      void setCurrent (int i) {if (i >= 0 && i < count ()) current_ = i;}

      // esito del passo i; dopo un esito si va al primo passo ancora da fare dopo i (o si resta all'ultimo)
      void setOutcome (int i, Outcome o, QString const& note = {})
      {
        if (i < 0 || i >= count ()) return;
        steps_[i].outcome = o;
        steps_[i].note = note.trimmed ();
        int next = nextPending (i);
        if (next >= 0) current_ = next;
      }

      void setNote (int i, QString const& note) {if (i >= 0 && i < count ()) steps_[i].note = note.trimmed ();}

      // primo passo da fare dopo «from» (poi dall'inizio), -1 se non ne restano
      int nextPending (int from) const
      {
        for (int k = 1; k <= count (); ++k)
          {
            int const j = (from + k) % count ();
            if (steps_.at (j).outcome == Outcome::Pending) return j;
          }
        return -1;
      }

      int countOf (Outcome o) const
      {
        int n = 0;
        for (auto const& s : steps_) if (s.outcome == o) ++n;
        return n;
      }

      bool isComplete () const {return countOf (Outcome::Pending) == 0;}

      // passi da cui dipende i che NON sono riusciti (non riusciti o saltati): il passo si può fare lo stesso,
      // la finestra lo segnala
      QStringList blockedBy (int i) const
      {
        QStringList out;
        if (i < 0 || i >= count ()) return out;
        for (auto const& dep : steps_.at (i).dependsOn)
          for (auto const& s : steps_)
            if (s.id == dep && (s.outcome == Outcome::Failed || s.outcome == Outcome::Skipped))
              out << s.title;
        return out;
      }

      static QString reportFileName (QDateTime const& utc)
      {
        return QStringLiteral ("collaudo-IC7300-%1.txt").arg (utc.toString (QStringLiteral ("yyyyMMdd-HHmmss")));
      }

      // rapporto di testo: versione, data UTC, riepilogo, un blocco per passo con esito e nota
      QString report (QString const& programVersion, QDateTime const& utc) const
      {
        QString r;
        r += tr ("NBMODES-IC8TEM guided test of the IC-7300 (HF)") + QLatin1Char ('\n');
        r += tr ("Version: %1").arg (programVersion) + QLatin1Char ('\n');
        r += tr ("Date: %1 UTC").arg (utc.toString (QStringLiteral ("yyyy-MM-dd HH:mm:ss"))) + QLatin1Char ('\n');
        r += tr ("Passed %1, failed %2, skipped %3, not done %4 (of %5)")
          .arg (countOf (Outcome::Passed)).arg (countOf (Outcome::Failed)).arg (countOf (Outcome::Skipped))
          .arg (countOf (Outcome::Pending)).arg (count ()) + QLatin1Char ('\n');
        r += tr ("The test never transmits by itself: every transmission was started by the operator.")
          + QLatin1Char ('\n');
        for (int i = 0; i < count (); ++i)
          {
            auto const& s = steps_.at (i);
            r += QLatin1Char ('\n');
            r += QStringLiteral ("%1. [%2] %3 (%4)").arg (i + 1).arg (outcomeWord (s.outcome), s.title, s.id)
              + QLatin1Char ('\n');
            r += QStringLiteral ("   ") + tr ("Expected: %1").arg (s.expected) + QLatin1Char ('\n');
            if (!s.note.isEmpty ())
              {
                QString note = s.note;
                note.replace (QLatin1String ("\r\n"), QLatin1String ("\n"));
                note.replace (QLatin1Char ('\n'), QLatin1String ("\n         "));
                r += QStringLiteral ("   ") + tr ("Note: %1").arg (note) + QLatin1Char ('\n');
              }
          }
        return r;
      }

    private:
      QVector<Step> steps_;
      int current_ {0};
    };
  }
}

#endif

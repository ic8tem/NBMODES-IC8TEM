// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef NBM_RIG_MODE_FIX_HPP_
#define NBM_RIG_MODE_FIX_HPP_
// IC8TEM-Claude (18/12, voce 497, IC8TEM: «Rimetto io il modo giusto»): con Abilita TX acceso il CAT legge un modo che
// non va per i modi digitali (AM, FM, CW, LSB, FSK...): prima NBMODES spegneva Abilita TX e aspettava l'operatore
// («Radio mode not ready; Enable Tx is off»). Ora, se nelle Impostazioni il CAT gestisce il modo (Mode diverso da
// None), riporta la radio nel modo impostato (USB o DATA) e lo scrive nel registro. Con Mode = None non si tocca niente.
// Strada sicura: il modo non si cambia mai durante una TX. Il CAT non legge il modo col PTT alzato (TransceiverBase),
// quindi di solito l'avviso arriva in ricezione: allora si rimanda il modo giusto subito e Abilita TX resta acceso (la
// TX parte solo a modo confermato, guiUpdate guarda radio_mode_ready). Se invece una TX e' ancora in corso (coda del
// PTT, Tune), prima si ferma la TX come prima (Abilita TX spento) e il modo si rimanda a PTT abbassato.
// Niente cicli: al massimo 2 tentativi in 10 minuti; poi la TX si ferma come prima e c'e' un avviso.
// Decisione pura, provata da tests/unit/common/test_nbm_rig_mode_fix.cpp.
#include <QString>
#include <QVector>

namespace nbm
{
  namespace rigmode
  {
    // i modi che il CAT puo' leggere (Transceiver::MODE, tradotto in mainwindow_v497.cpp)
    enum class Mode {Unknown, Usb, Data, Lsb, DataLsb, Cw, CwR, Fsk, FskR, Am, Fm, DataFm};

    constexpr int kMaxAttempts = 2;
    constexpr qint64 kWindowMs = 10 * 60000;

    // buono per i modi digitali: USB o DATA (USB). Non noto: non si giudica
    inline bool unsuitable (Mode m)
    {
      return m != Mode::Unknown && m != Mode::Usb && m != Mode::Data;
    }

    inline QString name (Mode m)
    {
      switch (m)
        {
        case Mode::Usb: return QStringLiteral ("USB");
        case Mode::Data: return QStringLiteral ("DATA");
        case Mode::Lsb: return QStringLiteral ("LSB");
        case Mode::DataLsb: return QStringLiteral ("DATA-L");
        case Mode::Cw: return QStringLiteral ("CW");
        case Mode::CwR: return QStringLiteral ("CW-R");
        case Mode::Fsk: return QStringLiteral ("FSK");
        case Mode::FskR: return QStringLiteral ("FSK-R");
        case Mode::Am: return QStringLiteral ("AM");
        case Mode::Fm: return QStringLiteral ("FM");
        case Mode::DataFm: return QStringLiteral ("DATA-FM");
        default: return QStringLiteral ("?");
        }
    }

    enum class Action
    {
      None,            // non e' il caso (Mode = None, Abilita TX spento, modo buono o non noto): come prima
      Restore,         // in ricezione: rimando subito il modo impostato, Abilita TX resta acceso
      StopThenRestore, // TX in corso: prima la si ferma (come prima), il modo a PTT abbassato
      GiveUp,          // gia' 2 tentativi in 10 minuti: TX ferma come prima e avviso
    };

    struct Situation
    {
      bool catControlsMode {false};   // Impostazioni › Radio › Mode diverso da None
      bool enableTx {false};          // Abilita TX acceso
      bool transmitting {false};      // TX in corso (PTT alzato, audio in uscita, Tune)
      Mode observed {Mode::Unknown};  // modo letto dal CAT
    };

    // tentativi fatti (ms), quelli piu' vecchi di 10 minuti non contano
    inline int recentAttempts (QVector<qint64> const& attempts, qint64 nowMs)
    {
      int n = 0;
      for (auto t : attempts) if (nowMs - t < kWindowMs) ++n;
      return n;
    }

    inline Action decide (Situation const& s, QVector<qint64> const& attempts, qint64 nowMs)
    {
      if (!s.catControlsMode || !s.enableTx || !unsuitable (s.observed)) return Action::None;
      if (recentAttempts (attempts, nowMs) >= kMaxAttempts) return Action::GiveUp;
      return s.transmitting ? Action::StopThenRestore : Action::Restore;
    }

    // un tentativo fatto: si ricorda e si tolgono quelli scaduti
    inline void noteAttempt (QVector<qint64>& attempts, qint64 nowMs)
    {
      QVector<qint64> keep;
      for (auto t : attempts) if (nowMs - t < kWindowMs) keep << t;
      keep << nowMs;
      attempts = keep;
    }
  }
}
#endif

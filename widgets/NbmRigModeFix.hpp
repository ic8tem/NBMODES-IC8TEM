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
// IC8TEM-Claude (22/12, voce 510): con DATA nelle Impostazioni anche USB e' un modo sbagliato (l'audio del PC non arriva o
// arriva il microfono). Prima, a differenza degli altri modi, NBMODES fermava la TX e basta. Una radio che non distingue
// USB da DATA non cambia: gia' prima con DATA non andava in TX; ora si ferma dopo i 2 tentativi, con un avviso che dice di
// scegliere USB. Con USB o Nessuno nelle Impostazioni resta tutto come prima. UsbHold: una lettura isolata non conta.
// Decisione pura, provata da tests/unit/common/test_nbm_rig_mode_fix.cpp.
#include <QString>
#include <QVector>

#include "widgets/NbmCatConfirm.hpp"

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

    // voce 510: DATA nelle Impostazioni e radio in USB
    inline bool usbForData (Mode wanted, Mode observed)
    {
      return wanted == Mode::Data && observed == Mode::Usb;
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
      Mode wanted {Mode::Unknown};    // modo delle Impostazioni: Usb, Data o Unknown (Mode = None)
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
      if (!s.catControlsMode || !s.enableTx) return Action::None;
      if (!unsuitable (s.observed) && !usbForData (s.wanted, s.observed)) return Action::None;
      if (recentAttempts (attempts, nowMs) >= kMaxAttempts) return Action::GiveUp;
      return s.transmitting ? Action::StopThenRestore : Action::Restore;
    }

    // IC8TEM-Claude (29/12, voce 842, IK0NHT: clic su FT8 o FT4 con la radio in LSB, e la radio restava in LSB): clic
    // dell'operatore su un modo digitale. Si rimanda il modo delle Impostazioni anche con Abilita TX spento, una volta
    // per clic. Senza un clic non si fa niente: chi passa in SSB o CW per un po' non viene riportato in DATA.
    // yielded = il controllo del modo e' ceduto (la radio e' in un modo diverso da quello impostato)
    inline bool clickRestores (Situation const& s, bool yielded)
    {
      return s.catControlsMode && !s.transmitting
        && (yielded || unsuitable (s.observed) || usbForData (s.wanted, s.observed));
    }

    // un tentativo fatto: si ricorda e si tolgono quelli scaduti
    inline void noteAttempt (QVector<qint64>& attempts, qint64 nowMs)
    {
      QVector<qint64> keep;
      for (auto t : attempts) if (nowMs - t < kWindowMs) keep << t;
      keep << nowMs;
      attempts = keep;
    }

    // IC8TEM-Claude (22/12, voce 510): radio in DATA e il CAT legge USB. Una lettura sola puo' essere sbagliata (trama
    // rovinata, modo letto mentre la radio passa in TX) e prima fermava la TX. Si tiene da parte: vale solo se in
    // ricezione, per il tempo di una nuova lettura, il CAT non dice altro. Se intanto parte una TX, il PTT porta con
    // se' il modo delle Impostazioni e TransceiverBase::set lo manda alla radio prima di trasmettere (TCI, Icom LAN,
    // OmniRig e DXLab lo mandano senza verificarlo: con una radio che lo rifiuta puo' uscire una TX in USB).
    class UsbHold
    {
    public:
      // lettura di USB con DATA nelle Impostazioni; managed = il modo era a posto. Vero = tenuta da parte.
      // Subito dopo un nostro comando del modo (managed falso) la radio e' gia' stata riletta: vale subito
      bool reading (bool dataWanted, bool usbRead, bool managed, qint64 now, bool tx)
      {
        pending_ = dataWanted && usbRead && managed;
        if (pending_) elapsed_.start (now, tx);
        return pending_;
      }

      // vero una volta sola, quando la lettura tenuta da parte e' confermata. stillUsb = l'ultimo stato della radio e'
      // ancora USB: con OmniRig il DATA rimesso da una TX partita intanto non da' un'altra lettura del modo
      bool confirmed (qint64 now, bool tx, bool stillUsb)
      {
        if (!pending_) return false;
        elapsed_.tick (now, tx);
        if (elapsed_.rx () < catconfirm::kNeedMs) return false;
        pending_ = false;
        return stillUsb;
      }

      void clear () {pending_ = false;}
      bool pending () const {return pending_;}

    private:
      catconfirm::Elapsed elapsed_;
      bool pending_ {false};
    };
  }
}
#endif

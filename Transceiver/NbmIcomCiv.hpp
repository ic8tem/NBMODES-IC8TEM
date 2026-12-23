// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voce 557, IK0NHT, IC-7610): modo, DATA, filtro e split delle Icom via CI-V, in comune fra il CAT
// nativo (NbmNativeCat) e Icom LAN (IcomLanTransceiver), che prima avevano due copie degli stessi difetti. Qui solo i
// comandi: chi li manda e' una funzione, cosi' si prova con una radio finta, senza porte ne' rete.
// Fonti: IC-7610 CI-V Reference Guide (04, 06, 0F, 1A 06, 26) e Basic Manual (pag. 3-2 e 4-9 split, 8-5 e 8-6 MOD).
#ifndef NBM_ICOM_CIV_HPP__
#define NBM_ICOM_CIV_HPP__

#include <functional>
#include <utility>

#include <QByteArray>

namespace nbm
{
  class IcomModeSplit
  {
  public:
    // manda il comando e rende la risposta dal byte di comando in poi; *accepted = false col rifiuto (FA). Senza
    // risposta: eccezione
    using Command = std::function<QByteArray (QByteArray const& body, bool * accepted)>;

    explicit IcomModeSplit (Command command) : command_ {std::move (command)} {}

    void reset ()
    {
      auto command = std::move (command_);
      *this = IcomModeSplit {std::move (command)};
    }

    bool hasDataModes () const {return data_supported_;}   // voce 660: falso solo dopo che la radio ha rifiutato 1A 06

    // modo CI-V della radio (-1 = risposta strana) e DATA acceso o no
    int mode (bool * data)
    {
      auto const r = command_ (QByteArray::fromHex ("04"), nullptr);
      int const m = r.size () >= 2 ? quint8 (r.at (1)) : -1;
      *data = 0 != dataNumber (m);
      return m;
    }

    // Se la radio e' gia' nel modo chiesto non si manda niente. Prima ogni cambio di banda mandava 06 senza filtro e
    // 1A 06 01 01 (DATA1, FIL1): sull'IC-7610 di fabbrica DATA1 prende l'audio dalla presa ACC e DATA2 dalla USB, quindi
    // chi usava USB-D2 trasmetteva senza audio. Dovendo cambiare si rimettono il DATA e il filtro dell'operatore.
    // false = la radio ha rifiutato il modo
    bool setMode (int civMode, bool data)
    {
      bool now_data {false};
      if (mode (&now_data) == civMode && (!data_supported_ || now_data == data)) return true;
      bool ok {false};
      command_ (QByteArray::fromHex ("06") + QByteArray {1, char (civMode)}, &ok);
      if (!ok) return false;
      if (!data_supported_ || !hasData (civMode)) return true;
      auto body = QByteArray::fromHex ("1A06");
      body.append (char (data ? data_ : 0)).append (char (data ? filter_ : 0));
      for (int attempt = 0; attempt < 2; ++attempt)
        {
          command_ (body, &ok);
          if (ok)
            {
              data_seen_ = true;
              now_ = data ? data_ : 0;
              return true;
            }
          if (!data_seen_)
            {
              data_supported_ = false;                   // radio senza DATA: resta il modo semplice
              return true;
            }
        }
      return true;
    }

    // «modo, DATA, filtro» per il comando 26 (modo di una banda o VFO preciso)
    QByteArray modeBytes (int civMode, bool data) const
    {
      data = data && hasData (civMode);
      QByteArray b;
      b.append (char (civMode)).append (char (data ? data_ : 0)).append (char (data ? filter_ : 1));
      return b;
    }

    // split acceso sulla radio (tasto SPLIT, altro programma): la TX esce sul Sub o sul VFO B, anche su un'altra banda.
    // 0F: 00 spento, 01 acceso; 10-12 e' il duplex dei ripetitori e non si tocca. Una radio che non ha mai risposto al
    // comando non si interroga piu'; dopo la prima risposta un silenzio e' un errore vero
    bool splitOn ()
    {
      if (!split_supported_) return false;
      bool ok {false};
      QByteArray r;
      try
        {
          r = command_ (QByteArray::fromHex ("0F"), &ok);
        }
      catch (...)
        {
          if (split_seen_) throw;
          ok = false;
        }
      if (!ok || r.size () < 2)
        {
          if (!split_seen_) split_supported_ = false;
          return false;
        }
      split_seen_ = true;
      return 1 == quint8 (r.at (1));
    }

    // false = la radio ha rifiutato
    bool splitOff ()
    {
      bool ok {false};
      command_ (QByteArray::fromHex ("0F00"), &ok);
      return ok;
    }

  private:
    // il DATA c'e' solo in LSB, USB, AM e FM: negli altri modi 1A 06 non si manda (come Hamlib)
    static bool hasData (int civMode)
    {
      return 0x00 == civMode || 0x01 == civMode || 0x02 == civMode || 0x05 == civMode;
    }

    // DATA acceso (1, 2 o 3), 0 = spento. Prima un solo rifiuto di 1A 06 (in CW, o una trama rovinata) spegneva il DATA
    // fino alla riapertura e la TX partiva in USB, senza l'audio del PC: ora solo se la radio non l'ha mai accettato
    int dataNumber (int civMode)
    {
      if (!data_supported_ || !hasData (civMode)) return 0;
      bool ok {false};
      auto const d = command_ (QByteArray::fromHex ("1A06"), &ok);
      if (ok && d.size () >= 3)
        {
          data_seen_ = true;
          now_ = quint8 (d.at (2));
          if (now_ >= 1 && now_ <= 3) data_ = now_;
          if (now_ && d.size () >= 4 && d.at (3) >= 1 && d.at (3) <= 3) filter_ = d.at (3);
          return now_;
        }
      if (data_seen_) return now_;
      data_supported_ = false;
      return 0;
    }

    Command command_;
    bool data_supported_ {true};
    bool data_seen_ {false};
    int now_ {0};                  // ultimo valore letto o mandato
    int data_ {1};                 // ultimo DATA e filtro visti con il DATA acceso
    int filter_ {1};
    bool split_supported_ {true};
    bool split_seen_ {false};
  };

  // IC8TEM-Claude (22/12, voce 660, IC8TEM: QO-100 e RS-44): modalita' satellite delle Icom, due bande insieme: Main = ricezione
  // (discesa), Sub = trasmissione (salita). In questa modalita' l'IC-9700 rifiuta 25 e 26: si sceglie la banda (07 D0 Main,
  // 07 D1 Sub) e si danno 05 e 06. Tutte le funzioni rendono false se la radio rifiuta.
  // Fonti: IC-9700 CI-V Reference Guide pag. 5, 6 e 24 e Basic Manual pag. 53; IC-9100 Instruction Manual pag. 162 e 163;
  // IC-910H Instruction Manual pag. 52 e 53 (li' il comando e' 1A 07)
  class IcomSatMode
  {
  public:
    explicit IcomSatMode (IcomModeSplit::Command command) : command_ {std::move (command)} {}

    // IC-9700, IC-9100 e IC-910H, con l'indirizzo CI-V di serie
    static bool available (int civ) {return 0xA2 == civ || 0x7C == civ || 0x60 == civ;}

    bool on (int civ)
    {
      bool ok {false};
      auto const r = command_ (function (civ), &ok);
      return ok && r.size () >= 3 && 0 != r.at (2);
    }

    bool set (int civ, bool on) {return sent (function (civ) + QByteArray {1, char (on ? 1 : 0)});}
    bool select (bool sub) {return sent (QByteArray::fromHex (sub ? "07D1" : "07D0"));}

    // frequenza della banda scelta (set = comando 05). La radio la rifiuta se quella banda e' gia' sull'altro ricevitore:
    // si scambiano Main e Sub (07 B0) e si riprova. Rifiutata anche cosi' (fuori banda): si rimettono com'erano
    bool frequency (bool sub, QByteArray const& set)
    {
      if (!select (sub)) return false;
      if (sent (set)) return true;
      if (!exchange ()) return false;
      if (select (sub) && sent (set)) return true;
      exchange ();
      return false;
    }

    // IC8TEM-Claude (23/12, voce 712, IC8TEM): lo stesso fuori dal satellite, dopo che la radio ha rifiutato set (comando 05).
    // L'altro ricevitore puo' essere in FM: il modo e il DATA di prima vengono dietro. Mai in trasmissione
    bool otherReceiver (IcomModeSplit& modes, QByteArray const& set)
    {
      bool data {false};
      auto const civMode = modes.mode (&data);
      if (!exchange ()) return false;
      if (!sent (set))
        {
          exchange ();
          return false;
        }
      if (civMode >= 0) modes.setMode (civMode, data);
      return true;
    }

  private:
    bool exchange () {return sent (QByteArray::fromHex ("07B0"));}
    static QByteArray function (int civ) {return QByteArray::fromHex (0x60 == civ ? "1A07" : "165A");}
    bool sent (QByteArray const& body)
    {
      bool ok {false};
      command_ (body, &ok);
      return ok;
    }

    IcomModeSplit::Command command_;
  };
}

#endif

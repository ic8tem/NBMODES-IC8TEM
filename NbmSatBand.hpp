#ifndef NBM_SAT_BAND_HPP
#define NBM_SAT_BAND_HPP

// IC8TEM-Claude (22/12, voce 659, IC8TEM: «qo-100 deve essere trattato come una banda [...] di fatto interagisci in una
// sorta di split. quindi se puoi addirittura ripristinare da wsjt-x il full duplex per qo-100 allora andiamo bene»):
// regole delle bande satellite (QO-100 e RS-44) senza radio ne' finestre: quando si riceve anche in trasmissione, quale
// riga e' la mia eco, quali periodi le funzioni automatiche non devono contare, chi riceve fra SDR e radio. Le prova
// test_nbm_sat_band.

#include <QList>
#include <QString>
#include <QVector>
#include <QtGlobal>

#include "NbmCrossband.hpp"

namespace nbm
{
  namespace satband
  {
    enum class Band {None, Qo100, Rs44};

    inline Band bandOfName (QString const& satName)
    {
      if (satName == QLatin1String ("QO-100")) return Band::Qo100;
      if (satName == QLatin1String ("RS-44")) return Band::Rs44;
      return Band::None;
    }

    // La banda satellite in uso. pairEngaged e satName: la coppia RX/TX attiva. Il QO-100 si riconosce anche dal solo dial,
    // sulla discesa o sulla salita (radio usata solo per trasmettere, ricezione da un altro programma), come nel log
    // (nbm::crossband::logFrequencies): quei due tratti esistono solo via satellite. RS-44 no: 435,6 e 145,9 MHz
    // servono anche ad altro
    inline Band bandOf (bool pairEngaged, QString const& satName, qint64 rxDial)
    {
      if (pairEngaged) return bandOfName (satName);
      if ((rxDial >= 10489500000LL && rxDial <= 10490000000LL) || (rxDial >= 2400000000LL && rxDial <= 2400500000LL))
        return Band::Qo100;
      return Band::None;
    }

    // La riga scelta nell'elenco delle frequenze e' la discesa di un satellite? Allora vale come il clic sulla sua pillola: nella
    // vista JTDX la banda si sceglie solo da li'
    inline Band bandOfDownlink (qint64 hz)
    {
      return hz >= 10489500000LL && hz <= 10490000000LL ? Band::Qo100
        : hz >= 435610000LL && hz <= 435670000LL ? Band::Rs44 : Band::None;
    }

    // Ricevere mentre si trasmette. menuChoice: la voce del menu, che resta dell'operatore e non si tocca mai; sulle bande
    // satellite in FT8 e FT4 vale da solo
    inline bool fullDuplex (bool menuChoice, Band band, QString const& mode)
    {
      return menuChoice || (band != Band::None && (mode == QLatin1String ("FT8") || mode == QLatin1String ("FT4")));
    }

    // un messaggio mandato: testo, frequenza audio a cui torna, ora (piu' d'uno per periodo con la Multi Answer a slot)
    struct SentMessage
    {
      QString text;
      int hz {0};
      qint64 ms {0};
    };
    using Sent = QList<SentMessage>;

    // annota quelli in aria adesso; restano gli ultimi, quanto basta per le righe che arrivano tardi
    inline void noteSent (Sent& sent, QString const& text, int hz, qint64 nowMs, qint64 keepMs)
    {
      for (int i = sent.size () - 1; i >= 0; --i)
        if ((sent[i].text == text && sent[i].hz == hz) || nowMs - sent[i].ms > keepMs) sent.removeAt (i);
      if (!text.isEmpty ()) sent.append ({text, hz, nowMs});
    }

    inline QString plainText (QString text)
    {
      return text.remove (QLatin1Char ('<')).remove (QLatin1Char ('>')).simplified ();
    }

    // La riga e' la mia eco dal satellite? sender: chi manda, nominativo base; text: il messaggio decodificato; sent: quelli
    // che ho mandato, solo se la riga e' di un periodo in cui trasmettevo (servono per il testo libero, che non ha un
    // mittente: «TNX 73» sulla mia frequenza chiudeva il QSO; lo stesso testo in un altro periodo e' del corrispondente).
    // Fuori dal full duplex mai: chi riceve il proprio nominativo da un'altra strada resta come prima
    inline bool ownEcho (bool duplex, QString const& senderBase, QString const& myBase, QString const& text = {},
                         Sent const& sent = {})
    {
      if (!duplex) return false;
      if (!myBase.isEmpty () && senderBase == myBase) return true;
      auto const t = plainText (text);
      if (t.isEmpty ()) return false;
      for (auto const& s : sent)
        if (plainText (s.text) == t) return true;
      return false;
    }

    // Quanto l'eco torna lontana da dove l'ho mandata (Hz audio): e' l'errore di frequenza di tutta la catena (oscillatore
    // dell'LNB, Doppler). Con piu' slot vale quello col messaggio uguale, se no il piu' vicino. Falso se non ho mandato niente
    inline bool echoOffset (QString const& text, int hz, Sent const& sent, int * offset)
    {
      bool found {false}, same {false};
      auto const t = plainText (text);
      for (auto const& s : sent)
        {
          bool const thisSame = plainText (s.text) == t;
          int const d = hz - s.hz;
          if (found && (same > thisSame || (same == thisSame && qAbs (*offset) <= qAbs (d)))) continue;
          *offset = d;
          same = thisSame;
          found = true;
        }
      return found;
    }

    // Ora di una riga («hhmmss» UTC) in millisecondi: la piu' recente fino a un minuto dopo adesso, anche a cavallo della
    // mezzanotte. -1 se non e' un'ora con i secondi
    inline qint64 lineMs (QString const& hhmmss, qint64 nowMs)
    {
      if (hhmmss.size () != 6) return -1;
      for (auto const c : hhmmss)
        if (c < QLatin1Char ('0') || c > QLatin1Char ('9')) return -1;
      int const h = hhmmss.leftRef (2).toInt (), m = hhmmss.midRef (2, 2).toInt (), s = hhmmss.midRef (4, 2).toInt ();
      if (h > 23 || m > 59 || s > 59) return -1;
      qint64 const day = 86400000;
      qint64 t = nowMs / day * day + ((h * 60 + m) * 60 + s) * qint64 (1000);
      if (t > nowMs + 60000) t -= day;
      else if (t <= nowMs + 60000 - day) t += day;
      return t;
    }

    // I periodi in cui ho trasmesso. In half duplex non si decodificano. In full duplex si', e Multi Answer, Caccia e le altre
    // funzioni automatiche li contavano come giri di ascolto senza risposta: il doppio delle prove, cioe' il corrispondente
    // lasciato a meta' delle chiamate; e una decodifica a priori sbagliata sulla mia frequenza poteva chiudere il QSO. Le
    // righe di quei periodi si vedono e si segnalano, ma non guidano niente: sulle automazioni e' come in half duplex
    class TxPeriods
    {
    public:
      // a ogni giro con la TX accesa (ora corretta, periodo in secondi). Vale solo il cuore del periodo: una coda della TX nei
      // primi 2 s di quello dopo (PTT lento), o una partenza negli ultimi 2, non ne fanno un periodo mio, se no la risposta
      // del corrispondente arrivata li' non guiderebbe la sequenza
      void transmitting (qint64 nowMs, double trPeriodS)
      {
        qint64 const p = index (nowMs, trPeriodS);
        if (p < 0 || p == last_[0]) return;
        qint64 const per = qint64 (trPeriodS * 1000.0 + 0.5), into = nowMs - p * per;
        if (into < 2000 || into > per - 2000) return;
        last_[1] = last_[0];
        last_[0] = p;
      }

      // startMs: inizio del periodo decodificato. In FT4 l'ora scritta nella riga e' tronca al secondo (7,5 -> 7) o
      // arrotondata (-> 8): un secondo dopo si e' in ogni caso dentro quel periodo
      bool contains (qint64 startMs, double trPeriodS) const
      {
        if (startMs <= 0) return false;
        qint64 const p = index (startMs + 1000, trPeriodS);
        return p >= 0 && (p == last_[0] || p == last_[1]);
      }

      void clear () {last_[0] = last_[1] = -1;}

    private:
      static qint64 index (qint64 ms, double trPeriodS)
      {
        qint64 const per = qint64 (trPeriodS * 1000.0 + 0.5);
        return per > 0 && ms > 0 ? ms / per : -1;
      }

      qint64 last_[2] {-1, -1};
    };

    // L'SDR arriva su questa frequenza? Con l'LNB del QO-100 (oscillatore 9750 MHz) in HF e in V-UHF no: prima, tornando su
    // un'altra banda, la ricezione restava sull'SDR e non si sentiva piu' niente fino a spegnerlo a mano. Li' riceve la radio.
    // rfHz <= 0: la frequenza non si sa ancora, si resta sulla scelta dell'operatore
    inline bool sdrReaches (double rfHz, double loHz) {return rfHz <= 0 || rfHz - loHz > 0;}

    // Fra scritte dalla piu' lunga alla piu' corta (larghezze in pixel), la prima che entra nello spazio; altrimenti l'ultima
    inline int variantFor (QVector<int> const& widths, int room)
    {
      for (int i = 0; i < widths.size (); ++i) if (widths[i] <= room) return i;
      return int (widths.size ()) - 1;
    }

    // IC8TEM-Claude (22/12, voce 660, IC8TEM: «in uplink siamo a 145993 LSB e downlink 435612 USB»): come va messa la radio su
    // una banda satellite, al posto delle Impostazioni (active falso: valgono quelle).
    //  - una radio sola: sempre in split, a ricevere e trasmettere insieme su due bande; prima, con lo split su «Nessuno», la
    //    TX era rifiutata finche' non lo si accendeva nelle Impostazioni;
    //  - riceve l'SDR: la radio trasmette soltanto e sta sulla salita anche col VFO di ricezione, lo split resta com'e';
    //  - trasponder invertente: si riceve in USB e si trasmette in LSB, cosi' i toni arrivano dritti. setsTxMode: il CAT sa dare
    //    al VFO di trasmissione un modo diverso; se non lo sa fare i modi li mette l'operatore
    //  - Main e Sub insieme (modalita' satellite della radio) solo se RX e TX sono due bande della radio: vedi twoBands
    enum class Side {Settings, Usb, Lsb};

    // Frequenze vere della radio, tolti i convertitori. Le bande con la modalita' satellite (144, 430, 1240 MHz) distano sempre
    // piu' di 100 MHz. QO-100 con LNB e up-converter tutt'e due a 432 MHz e' una banda sola: la radio rifiuterebbe il Sub
    inline bool twoBands (qint64 rxRadioHz, qint64 txRadioHz) {return qAbs (rxRadioHz - txRadioHz) > 100000000;}

    struct RigSetup
    {
      bool active {false};
      Side rx {Side::Settings};
      Side tx {Side::Settings};
      bool split {false};
      bool duplex {false};
    };

    inline RigSetup rigSetup (Band band, bool inverting, bool sdrReceives, bool settingsSplit, bool setsTxMode, bool twoBands)
    {
      RigSetup r;
      if (band == Band::None || (sdrReceives && !inverting)) return r;
      r.active = true;
      r.split = settingsSplit || !sdrReceives;
      r.duplex = !sdrReceives && twoBands;
      if (!inverting) return r;
      if (sdrReceives) r.rx = r.tx = Side::Lsb;
      else if (setsTxMode) {r.rx = Side::Usb; r.tx = Side::Lsb;}
      return r;
    }

    // Correzione del dial di ricezione della radio quando sulla banda satellite riceve l'SDR: la radio serve solo a
    // trasmettere e sta sulla salita, anche col suo VFO di ricezione
    inline qint64 radioOnUplink (nbm::crossband::Profile const& p, qint64 rxDial)
    {
      return nbm::crossband::map (p, rxDial) - rxDial;
    }
  }
}

#endif

// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (18/12, voce 503, IU1DOF: «nella vista compatta, quando non è in funzione multi answer, se non ci siano
// altri comandi, si possano indicare le stazioni che ci ricevono»): le stazioni che mi hanno ricevuto secondo PSK Reporter,
// una riga per nominativo (la ricezione piu' recente), filtrate per eta' e banda, in ordine di tempo o di distanza.
// Solo QtCore e funzioni inline: la provano i test senza il programma (tests/unit/common/test_heard_list.cpp).
//
// I dati NON comportano richieste nuove: sono le risposte che il programma riceve gia' da retrieve.pskreporter.info
// (C8, sottolineature gialle, ogni 10 minuti; «Chi mi sente», a finestra aperta, ogni 5 minuti). Prima di questa voce
// si teneva solo l'elenco dei nominativi; ora si conserva anche locatore, SNR, frequenza e ora dell'ultima risposta.
#ifndef NBM_HEARD_LIST_HPP
#define NBM_HEARD_LIST_HPP

#include <QByteArray>
#include <QHash>
#include <QString>
#include <QVector>
#include <QXmlStreamReader>
#include <algorithm>

namespace nbm
{
  namespace heard
  {
    struct Entry
    {
      QString call;
      QString grid;          // locatore dichiarato dal ricevitore (fino a 6 caratteri)
      QString band;          // calcolata dal programma dalla frequenza (vuota nei dati grezzi)
      qint64 freq {0};       // Hz
      int snr {0};
      bool hasSnr {true};    // voce 782: false = il rapporto non dice il livello (snr resta 0)
      qint64 t {0};          // secondi UTC della ricezione (flowStartSeconds)
      int km {-1};           // -1 = distanza non nota (locatore mancante o non valido)
      int az {-1};           // voce 782: puntamento in gradi dalla mia stazione, -1 = non noto
      QString mode;          // voce 782: FT8, FT4… (vuoto se il rapporto non lo dice)
    };

    // receptionReport della risposta XML di retrieve.pskreporter.info (attributi come in NbmWhoHearsMe::parse)
    inline QVector<Entry> parse (QByteArray const& xml)
    {
      QVector<Entry> out;
      QXmlStreamReader r {xml};
      while (!r.atEnd ())
        {
          if (r.readNext () != QXmlStreamReader::StartElement || r.name () != QLatin1String ("receptionReport")) continue;
          auto const a = r.attributes ();
          Entry e;
          e.call = a.value (QLatin1String ("receiverCallsign")).toString ().trimmed ().toUpper ();
          e.grid = a.value (QLatin1String ("receiverLocator")).toString ().trimmed ().left (6).toUpper ();
          e.snr = a.value (QLatin1String ("sNR")).toInt (&e.hasSnr);
          e.mode = a.value (QLatin1String ("mode")).toString ().trimmed ().toUpper ();
          e.freq = a.value (QLatin1String ("frequency")).toLongLong ();
          e.t = a.value (QLatin1String ("flowStartSeconds")).toLongLong ();
          if (!e.call.isEmpty () && e.t > 0) out.append (e);
        }
      return out;
    }

    // voce 782: distanza, puntamento e locatore vanno insieme
    inline void keepPlace (Entry& to, Entry const& from)
    {
      if (from.km < 0) return;
      to.km = from.km;
      to.az = from.az;
      to.grid = from.grid;
    }

    // Una riga per nominativo: tra le ricezioni con eta' 0..maxAgeS (rispetto a nowS; fino a 60 s «nel futuro» per
    // l'orologio del PC un po' indietro) e della banda chiesta (vuota = tutte) si tiene la piu' recente (a pari ora il
    // segnale migliore). Ordine: farFirst = distanza decrescente (sconosciuta in fondo), poi le piu' recenti; altrimenti
    // dalla piu' recente. maxRows <= 0 = tutte.
    inline QVector<Entry> pick (QVector<Entry> const& in, qint64 nowS, int maxAgeS, QString const& band, bool farFirst, int maxRows)
    {
      QHash<QString, int> at;   // nominativo -> indice in out
      QVector<Entry> out;
      for (auto const& e : in)
        {
          if (e.call.isEmpty () || e.t > nowS + 60 || nowS - e.t > maxAgeS) continue;
          if (!band.isEmpty () && e.band != band) continue;
          auto const it = at.constFind (e.call);
          if (it == at.cend ()) {at.insert (e.call, out.size ()); out.append (e); continue;}
          auto& cur = out[*it];
          if (e.t > cur.t || (e.t == cur.t && e.snr > cur.snr))
            {
              auto const old = cur;
              cur = e;
              if (cur.km < 0) keepPlace (cur, old);   // stessa stazione: la distanza nota resta
            }
          else if (cur.km < 0) keepPlace (cur, e);
        }
      std::sort (out.begin (), out.end (), [farFirst] (Entry const& a, Entry const& b) {
          if (farFirst && a.km != b.km) return a.km > b.km;   // -1 (sconosciuta) in fondo
          if (a.t != b.t) return a.t > b.t;
          if (a.snr != b.snr) return a.snr > b.snr;
          return a.call < b.call;
        });
      if (maxRows > 0 && out.size () > maxRows) out.resize (maxRows);
      return out;
    }

    // minuti interi trascorsi (0 se nel futuro)
    inline int minutesAgo (qint64 nowS, qint64 t) {return nowS > t ? int ((nowS - t) / 60) : 0;}

    // ultime ricezioni note (thread della GUI): le sostituisce la risposta piu' recente, di chiunque sia
    struct Store
    {
      QVector<Entry> entries;
      qint64 fetchedS {0};   // quando sono arrivate (0 = mai)
      quint32 gen {0};       // cresce a ogni arrivo: chi mostra i dati ricalcola banda e distanza solo allora
      QString call;          // nominativo a cui si riferiscono (vuoto = non ancora noto)
    };
    inline Store& store () {static Store s; return s;}
    // revisione: una risposta partita per un altro nominativo (arrivata dopo il cambio) non entra (false)
    inline bool storeSet (QVector<Entry> const& entries, qint64 nowS, QString const& forCall = {})
    {
      auto& s = store ();
      if (!forCall.isEmpty () && !s.call.isEmpty () && forCall.trimmed ().toUpper () != s.call) return false;
      s.entries = entries;
      s.fetchedS = nowS;
      ++s.gen;
      return true;
    }
    // nominativo nuovo: si svuota tutto
    inline void storeReset (QString const& call)
    {
      auto& s = store ();
      s.entries.clear ();
      s.fetchedS = 0;
      s.call = call.trimmed ().toUpper ();
      ++s.gen;
    }
  }
}

#endif

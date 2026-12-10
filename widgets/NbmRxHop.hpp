// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM - Ascolto a rotazione delle bande, SOLO RICEZIONE (voce 202).
// IC8TEM-Claude (10/12, voce 202, IC8TEM: «Sì, apri e compila»): idea di sq5wbw/BANDHOPPER (SQ5WBW): chi lascia
// la stazione accesa di notte e guarda PSKReporter al mattino cambia banda ogni N periodi, scegliendo le bande
// per giorno, notte e linea grigia calcolati sul proprio locatore. Codice riscritto da zero in C++/Qt.
// Riuso dal band hopping WSPR di WSJT-X (WSPRBandHopping): le stesse quattro parti del giorno (alba in linea
// grigia, giorno, tramonto in linea grigia, notte) e la durata della linea grigia attorno all'evento. Il resto
// di WSPRBandHopping non si riusa: e' il programma coordinato mondiale del WSPR (una banda fissa ogni 2 minuti
// uguale per tutti, percentuale di TX, Tune prima della banda), con le sole frequenze WSPR; qui serve una
// rotazione libera sulle bande FT8/FT4, senza nessuna TX.
// Con la modalita' accesa la trasmissione e' BLOCCATA (Abilita TX, Tune e CQ spenti, controllo anche
// nell'avvio della TX): mai una TX da sola. Qui le impostazioni e le decisioni pure (provate in
// tests/unit/common/test_nbm_rxhop.cpp); il cambio di banda lo fa la finestra principale
// (mainwindow_rxhop.cpp) dopo la passata finale del decoder, quindi le decodifiche e gli spot PSKReporter del
// periodo restano sulla frequenza giusta.
#ifndef NBM_RX_HOP_HPP
#define NBM_RX_HOP_HPP

#include <QDialog>
#include <QSettings>
#include <QString>
#include <QStringList>

#include "widgets/NbmSolar.hpp"

class QLabel;

namespace nbm
{
  namespace rxhop
  {
    struct Settings
    {
      int periods {4};           // periodi di ricezione su ogni banda (FT8: 4 = un minuto)
      int greyMinutes {60};      // finestra della linea grigia attorno ad alba e tramonto (come WSPR: 60)
      QStringList bands[4];      // per parte del giorno (solar::DayPart: notte, alba, giorno, tramonto)

      Settings ()
      {
        bands[int (solar::DayPart::Night)] = QStringList {"160m", "80m", "40m", "30m"};
        bands[int (solar::DayPart::Sunrise)] = QStringList {"80m", "40m", "30m", "20m", "17m"};
        bands[int (solar::DayPart::Day)] = QStringList {"30m", "20m", "17m", "15m", "12m", "10m"};
        bands[int (solar::DayPart::Sunset)] = QStringList {"80m", "40m", "30m", "20m", "17m"};
      }

      QStringList const& bandsFor (solar::DayPart p) const {return bands[qBound (0, int (p), 3)];}

      void load (QSettings * s)
      {
        s->beginGroup ("NBM/RxHop");
        periods = qBound (1, s->value ("Periods", periods).toInt (), 40);
        greyMinutes = qBound (0, s->value ("GreyMinutes", greyMinutes).toInt (), 120);
        static char const * const keys[4] {"Night", "Sunrise", "Day", "Sunset"};
        for (int i = 0; i < 4; ++i)
          if (s->contains (keys[i])) bands[i] = s->value (keys[i]).toStringList ();
        s->endGroup ();
      }

      void save (QSettings * s) const
      {
        s->beginGroup ("NBM/RxHop");
        s->setValue ("Periods", periods);
        s->setValue ("GreyMinutes", greyMinutes);
        static char const * const keys[4] {"Night", "Sunrise", "Day", "Sunset"};
        for (int i = 0; i < 4; ++i) s->setValue (keys[i], bands[i]);
        s->endGroup ();
      }
    };

    // banda dopo current nella lista (in giro); la prima se current non c'e'; vuota se la lista e' vuota
    inline QString nextBand (QStringList const& bands, QString const& current)
    {
      if (bands.isEmpty ()) return {};
      int const i = bands.indexOf (current);
      return i < 0 ? bands.first () : bands[(i + 1) % bands.size ()];
    }

    // bande della parte del giorno senza quelle scartate (la radio le ha rifiutate in questa sessione)
    inline QStringList usable (Settings const& s, solar::DayPart p, QStringList const& skipped)
    {
      QStringList out;
      for (auto const& b : s.bandsFor (p)) if (!skipped.contains (b)) out << b;
      return out;
    }

    struct Step
    {
      enum Kind {Stay, Hop, NoBands} kind {Stay};
      QString band;
    };

    // passo dopo la passata finale di un periodo: periodsOnBand = periodi gia' ascoltati sulla banda attuale
    // (questo compreso). Banda fuori dalla lista (parte del giorno cambiata, o appena acceso): subito alla prima
    // della lista; altrimenti dopo «periods» periodi alla successiva. Una banda sola: si resta.
    inline Step step (Settings const& s, solar::DayPart part, QString const& currentBand, int periodsOnBand,
                      QStringList const& skipped = {})
    {
      auto const bands = usable (s, part, skipped);
      if (bands.isEmpty ()) return {Step::NoBands, {}};
      if (!bands.contains (currentBand)) return {Step::Hop, bands.first ()};
      if (periodsOnBand >= s.periods && bands.size () > 1) return {Step::Hop, nextBand (bands, currentBand)};
      return {Step::Stay, currentBand};
    }

    // la TX resta bloccata con la modalita' accesa: un controllo solo, usato da Abilita TX, Tune e avvio della TX
    inline bool txBlocked (bool rxHopOn) {return rxHopOn;}

    class Dialog : public QDialog
    {
      Q_OBJECT
    public:
      // allBands: bande del modo nella mia regione, dalla piu' bassa; myGrid per mostrare alba e tramonto di oggi
      Dialog (Settings * s, QStringList const& allBands, QString const& myGrid, QWidget * parent);
    Q_SIGNALS:
      void changed ();
    private:
      Settings * s_;
    };
  }
}

#endif

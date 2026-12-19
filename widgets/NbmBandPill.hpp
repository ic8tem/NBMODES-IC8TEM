// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (16/12, voce 453, IC8TEM: «COMMIT IK3BNO - NON CHIAMA LA BANDA 1296», IK3BNO con IC-9700): scelta pura
// della frequenza per il clic su una pillola di banda, e controllo che la radio ci sia andata davvero.
//
// Prima il clic su «23 cm» cercava nell'elenco delle frequenze la riga del modo in uso; senza riga (FT4, MSK144, o un
// elenco salvato senza 1296,174) mandava la frequenza fissa del pulsante, 1296,065 (EME), per tutti i modi. E se la
// radio non cambiava banda (IC-9700 con la banda 23 cm sul ricevitore SUB, radio che risponde «OK» ma resta dov'e'),
// la finestra tornava sulla frequenza della radio senza dire niente: dall'operatore sembrava un clic che non chiama la
// banda. Qui la scelta (provata in tests/unit/common/test_nbm_band_pill.cpp) e il confronto dopo il cambio.
#ifndef NBM_BAND_PILL_HPP__
#define NBM_BAND_PILL_HPP__

#include <cstdlib>
#include <functional>
#include <limits>

#include <QList>
#include <QString>
#include <QtGlobal>

namespace nbm
{
  namespace bandpill
  {
    // riga dell'elenco delle frequenze gia' filtrato per modo e regione (come la tendina Banda)
    struct Entry
    {
      quint64 hz;
      bool preferred;
    };

    enum class Source {List, ModeDefault, ButtonDefault, None};

    struct Target
    {
      quint64 hz {0};
      Source source {Source::None};
      int row {-1};      // riga dell'elenco filtrato (solo con Source::List)
    };

    // Frequenze di serie per modo nelle bande dove l'elenco di WSJT-X non ha una riga per ogni modo. Uso IARU Regione 1
    // e MSHV (LZ2HV, mshv/config_band_all.h): 23 cm FT8 1296,174 (anche nell'elenco di serie), FT4 1296,170, Q65,
    // JT65 ed Echo 1296,065 (EME). MSK144 su 23 cm non ha una frequenza d'uso: resta la frequenza del pulsante.
    inline quint64 modeDefault (QString const& band, QString const& mode)
    {
      if (band == QLatin1String ("23cm"))
        {
          if (mode == QLatin1String ("FT8")) return 1296174000u;
          if (mode == QLatin1String ("FT4")) return 1296170000u;
          if (mode == QLatin1String ("Q65") || mode == QLatin1String ("JT65") || mode == QLatin1String ("Echo"))
            return 1296065000u;
        }
      return 0;
    }

    // Come FrequencyList_v2_101::best_working_frequency (righe della banda di «lookup»: la preferita, se no la piu'
    // vicina), poi la frequenza di serie del modo, poi quella fissa del pulsante.
    inline Target choose (quint64 lookup, quint64 buttonDefault, QString const& mode, QList<Entry> const& rows,
                          std::function<QString (quint64)> const& bandOf)
    {
      Target t;
      QString const band = bandOf (lookup);
      if (!band.isEmpty ())
        {
          qint64 best = std::numeric_limits<qint64>::max ();
          for (int i = 0; i < rows.size (); ++i)
            {
              if (bandOf (rows[i].hz) != band) continue;
              if (rows[i].preferred) return {rows[i].hz, Source::List, i};
              qint64 const d = std::llabs (qint64 (lookup) - qint64 (rows[i].hz));
              if (d < best) {best = d; t = {rows[i].hz, Source::List, i};}
            }
          if (t.source == Source::List) return t;
          if (auto const hz = modeDefault (band, mode)) return {hz, Source::ModeDefault, -1};
        }
      if (buttonDefault) return {buttonDefault, Source::ButtonDefault, -1};
      return {};
    }

    // Esito del cambio di banda chiesto con una pillola, guardando la frequenza che la finestra mostra dopo l'attesa
    // (quella che la radio ha riportato). Con Rig «None» la finestra segue la richiesta e l'esito e' sempre Reached.
    enum class Outcome {Reached, StayedOnOldBand, ElsewhereBand};
    inline Outcome outcome (QString const& wantedBand, QString const& oldBand, QString const& nowBand)
    {
      if (nowBand == wantedBand) return Outcome::Reached;
      if (nowBand == oldBand) return Outcome::StayedOnOldBand;
      return Outcome::ElsewhereBand;
    }

    // Consiglio per l'operatore quando la radio non e' andata sulla banda chiesta. L'IC-9700 (e IC-9100, IC-910) non mette
    // la stessa banda su MAIN e SUB: se la banda chiesta e' sul ricevitore SUB il comando di frequenza puo' essere
    // rifiutato o ignorato. Su IC-9100 e IC-910 i 23 cm sono un modulo a parte (UX-9100, UX-910); sull'IC-9700 ci sono sempre.
    enum class Hint {None, SubReceiver, SubReceiverOrModule};
    inline Hint hint (QString const& rigName, QString const& band)
    {
      bool const ic9700 = rigName.contains (QLatin1String ("IC-9700"), Qt::CaseInsensitive);
      bool const older = rigName.contains (QLatin1String ("IC-9100"), Qt::CaseInsensitive)
        || rigName.contains (QLatin1String ("IC-910"), Qt::CaseInsensitive);
      if (!ic9700 && !older) return Hint::None;
      // revisione: MAIN/SUB riguarda solo le bande di queste radio; per le altre la banda non c'e' proprio
      if (band != QLatin1String ("2m") && band != QLatin1String ("70cm") && band != QLatin1String ("23cm")) return Hint::None;
      if (older && band == QLatin1String ("23cm")) return Hint::SubReceiverOrModule;
      return Hint::SubReceiver;
    }
  }
}

#endif

// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voce 594): il riquadro rosso degli avvisi ha un posto solo e lo usano in tanti (guasto del CAT,
// nessun audio, audio muto, errori dell'SDR, ADIF di un altro programma...). Ognuno riscriveva il testo dell'altro, e
// quello coperto non tornava piu': con la radio spenta «audio muto» cancellava il motivo vero e i collegamenti.
// Qui c'e' l'elenco degli avvisi attivi: se ne vede uno, il piu' importante; quando si risolve torna quello dopo, se
// vale ancora. Sempre un avviso solo a video: il riquadro non cresce. Funzioni pure, senza widget (test_nbm_alerts).
#ifndef NBM_ALERTS_HPP
#define NBM_ALERTS_HPP

#include <algorithm>

#include <QtGlobal>
#include <QHash>
#include <QList>
#include <QString>
#include <QStringList>

namespace nbm
{
  namespace alerts
  {
    // dal piu' importante; a pari importanza si vede l'ultimo arrivato
    enum class Rank {Cat, NoAudio, Silent, Sdr, Info};

    enum class Kind
    {
      State,   // una condizione: vale finche' chi l'ha data non la toglie con clear (). Chiusa a mano resta chiusa
      Once,    // un fatto da sapere: aspetta il suo turno e resta finche' l'operatore non lo chiude
      Reply    // risposta a un gesto (porta occupata, TX rifiutata): si legge subito; se poi la copre altro, decade
    };

    // un avviso chiuso a mano non torna prima di questo tempo, neanche se la condizione va e viene
    static constexpr qint64 kQuietMs = 60000;
    // la risposta a un gesto passa davanti a tutto per questo tempo: se no col CAT guasto un clic non direbbe niente
    static constexpr qint64 kFrontMs = 15000;

    struct Alert
    {
      QString key;
      Rank rank {Rank::Info};
      Kind kind {Kind::Reply};
      QString title;
      QString text;
      bool catLinks {false};     // Dettagli, Impostazioni e ricerca delle impostazioni CAT
      qint64 frontMs {0};        // davanti a tutti per questo tempo
      QString time;              // ora scritta nel riquadro: quando e' nato
      // le mette List
      qint64 raisedMs {0};
      qint64 frontUntil {0};
      qint64 quietUntil {0};
      bool closed {false};
    };

    class List
    {
    public:
      // now: orologio che va solo avanti (nbm::power::uptimeMs)
      void raise (Alert a, qint64 now)
      {
        a.raisedMs = now;
        int const at = indexOf (a.key);
        a.frontUntil = a.frontMs > 0 ? now + a.frontMs : 0;
        if (Kind::State == a.kind)
          {
            // chiuso a mano: con lo stesso testo resta chiuso, con un motivo diverso si rivede, ma non subito
            if (at >= 0 && items_.at (at).closed && items_.at (at).text == a.text) a.closed = true;
            else if (closedAt_.contains (a.key)) a.quietUntil = closedAt_.value (a.key) + kQuietMs;
          }
        if (at >= 0) items_.removeAt (at);
        items_.append (a);
      }

      // la condizione e' finita; falso = non c'era
      bool clear (QString const& key)
      {
        int const at = indexOf (key);
        if (at < 0) return false;
        items_.removeAt (at);
        return true;
      }

      // l'operatore riprova: la chiusura a mano di prima non conta piu'
      void forget (QString const& key) {closedAt_.remove (key);}

      // l'operatore ha chiuso quello che vede. Con la chiave: intanto il primo dell'elenco puo' essere un altro
      void close (QString const& key, qint64 now)
      {
        int const at = indexOf (key);
        if (at < 0) return;
        auto& a = items_[at];
        if (Kind::State != a.kind) {items_.removeAt (at); return;}
        a.closed = true;
        closedAt_.insert (a.key, now);
      }

      void clearAll () {items_.clear ();}

      // l'avviso da mostrare adesso, nullptr se nessuno. Le risposte coperte da altro decadono qui
      Alert const * show (qint64 now)
      {
        int const at = pick (now);
        if (at < 0) return nullptr;
        QString const key = items_.at (at).key;
        for (int i = items_.size () - 1; i >= 0; --i)
          if (Kind::Reply == items_.at (i).kind && items_.at (i).key != key && items_.at (i).frontUntil <= now)
            items_.removeAt (i);
        return &items_.at (indexOf (key));
      }

      // titoli degli altri avvisi che aspettano, dal piu' importante (dopo show ())
      QStringList waiting (qint64 now) const
      {
        int const at = pick (now);
        QList<int> rest;
        for (int i = items_.size () - 1; i >= 0; --i)
          if (i != at && visible (items_.at (i), now)) rest << i;
        std::stable_sort (rest.begin (), rest.end (), [this] (int a, int b) {return items_.at (a).rank < items_.at (b).rank;});
        QStringList titles;
        for (int i : rest) titles << items_.at (i).title;
        return titles;
      }

      bool has (QString const& key) const {return indexOf (key) >= 0;}
      qint64 raisedMs (QString const& key) const {int const at = indexOf (key); return at < 0 ? -1 : items_.at (at).raisedMs;}

    private:
      static bool visible (Alert const& a, qint64 now) {return !a.closed && a.quietUntil <= now;}

      int indexOf (QString const& key) const
      {
        for (int i = 0; i < items_.size (); ++i)
          if (items_.at (i).key == key) return i;
        return -1;
      }

      int pick (qint64 now) const
      {
        int best = -1;
        for (int i = 0; i < items_.size (); ++i)
          {
            auto const& a = items_.at (i);
            if (!visible (a, now)) continue;
            if (best < 0) {best = i; continue;}
            auto const& b = items_.at (best);
            bool const af = a.frontUntil > now, bf = b.frontUntil > now;
            if (af != bf ? af : af || a.rank <= b.rank) best = i;   // l'elenco e' in ordine di arrivo: a pari vince l'ultimo
          }
        return best;
      }

      QList<Alert> items_;
      QHash<QString, qint64> closedAt_;   // ultima chiusura a mano, anche dopo clear ()
    };
  }
}

#endif

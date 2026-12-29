// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (9/12, voce 14; 10/12, voce 104): la fascia in alto della vista compatta si adatta alla larghezza.
// Se la riga non ci sta, a scalini e sempre nello stesso ordine:
//   1. spazi stretti fra i comandi e via la tendina dei profili (se c'e': e' il primo pezzo che cede);
//   2. scritta corta del pulsante Locatori e DXCC (la scritta intera resta nel suggerimento);
//   3. via «nessuna radio» / «● CAT <porta>» (lo stato del CAT resta nel riquadro Stato e nel suggerimento);
//   4. via il livello audio (barretta e dB; il riquadro rosso «nessun audio» resta);
//   5. via il pulsante Locatori e DXCC (resta nel menu ☰);
//   6. frequenza e orologio in cifre piu' piccole (18 -> 14 punti);
//   7. via il pulsante W&P (resta nel menu ☰ con la spunta).
// Prima della voce 104 c'erano solo 1 e 2: a 750 px (e in tedesco gia' a 960 px) la riga restava piu' larga della
// finestra e Qt schiacciava le etichette sotto il loro minimo: la frequenza veniva tagliata e l'orologio le finiva sopra.
// La scelta parte sempre dalla larghezza «con tutto visibile e grande», quindi non dipende dallo stato di prima:
// nascondere o rimostrare un pezzo non fa ripartire il calcolo in un altro modo (niente ciclo di ridisegno, voce 89).
// IC8TEM-Claude (11/12, voce 172): gli stessi scalini anche nella vista MSHV, che usa la stessa fascia. Prima li' cedevano
// solo spazi e scritta e in tedesco a 960 px la frequenza restava tagliata («144,174» invece di «144,174 000»). Nella
// MSHV il livello (scalino 4) e' la scritta «● NN dB» e non la barretta: Parts::inView dice quali pezzi ci sono.
#pragma once

#include <algorithm>
#include <functional>
#include <utility>
#include <QAbstractButton>
#include <QByteArray>
#include <QEvent>
#include <QFont>
#include <QFontMetrics>
#include <QHBoxLayout>
#include <QLabel>
#include <QLayoutItem>
#include <QList>
#include <QObject>
#include <QPointer>
#include <QString>
#include <QVariant>
#include <QWidget>

namespace nbm
{
  namespace compactbar
  {
    // proprieta' messa ai pezzi che la fascia ha fatto cedere: chi li aggiorna non li deve rimostrare
    inline char const * yieldProperty () {return "nbmBarYield";}

    int constexpr lastStep = 7;

    struct Plan
    {
      int step {0};          // 0 = tutto com'e'; 1..7 = scalini qui sopra
      int spacing {10};
      bool shortText {false};
      bool hideCat {false};
      bool hideLevel {false};       // il livello (nella vista 1024 la barretta, all'ultimo scalino)
      bool hideLevelText {false};   // i dB accanto alla barretta
      bool hideGrid {false};
      bool smallDigits {false};
      bool hideWp {false};
      bool hideExtra {false};   // sottoprofili (12/12): la tendina del profilo, primo pezzo che cede
      int need {0};          // larghezza della riga con questa scelta
    };

    // Misure della riga con tutto visibile, spazi larghi, scritta intera e cifre grandi (0 = il pezzo manca):
    struct Widths
    {
      int full {0};          // larghezza voluta, margini compresi
      int gaps {0};          // spazi fra i pezzi visibili
      int textSave {0};      // pixel risparmiati dalla scritta corta
      int cat {0};           // «nessuna radio»
      QList<int> level;      // barretta e dB
      int grid {0};          // pulsante Locatori e DXCC con la scritta corta
      int digitsSave {0};    // pixel risparmiati dalle cifre piccole
      int wp {0};            // pulsante W&P
      int extra {0};         // tendina dei profili (0 = non c'e')
      // IC8TEM-Claude (22/12, voce 562, IK5AEQ): vista 1024. La barretta del livello audio e' essenziale: allo scalino 4
      // cedono solo i dB (la barretta e il suggerimento restano), la barretta solo all'ultimo
      bool keepLevelBar {false};
    };

    // la scelta di uno scalino preciso
    inline Plan at (int step, Widths const& w, int wide = 10, int narrow = 4)
    {
          Plan p;
          p.step = step;
          p.spacing = step >= 1 ? narrow : wide;
          p.shortText = step >= 2;
          p.hideCat = step >= 3 && w.cat > 0;
          p.hideLevel = step >= (w.keepLevelBar ? lastStep : 4) && !w.level.isEmpty ();
          p.hideLevelText = step >= 4 && w.level.size () > 1;
          p.hideGrid = step >= 5 && w.grid > 0;
          p.smallDigits = step >= 6 && w.digitsSave > 0;
          p.hideWp = step >= 7 && w.wp > 0;
          p.hideExtra = step >= 1 && w.extra > 0;
          int need = w.full - w.gaps * (wide - p.spacing) - (p.shortText ? w.textSave : 0);
          if (p.hideCat) need -= w.cat + p.spacing;
          for (int i = 0; i < w.level.size (); ++i)
            if (i == 0 ? p.hideLevel : p.hideLevelText || p.hideLevel) need -= w.level[i] + p.spacing;
          if (p.hideGrid) need -= w.grid + p.spacing;
          if (p.smallDigits) need -= w.digitsSave;
          if (p.hideWp) need -= w.wp + p.spacing;
          if (p.hideExtra) need -= w.extra + p.spacing;
          p.need = need;
          return p;
    }

    // il primo scalino con cui la riga ci sta (o l'ultimo)
    inline Plan plan (int avail, Widths const& w, int wide = 10, int narrow = 4)
    {
      Plan p;
      for (int step = 0; step <= lastStep; ++step)
        if ((p = at (step, w, wide, narrow)).need <= avail) break;
      return p;
    }

    // come plan, ma per tornare indietro di uno scalino servono hyst pixel in piu': le misure delle etichette
    // nascoste e delle cifre piccole hanno qualche pixel di errore, e senza margine la riga potrebbe andare avanti
    // e indietro a ogni ridisegno
    inline Plan planFrom (int prevStep, int avail, Widths const& w, int hyst = 12, int wide = 10, int narrow = 4)
    {
      Plan p = plan (avail, w, wide, narrow);
      if (p.step < prevStep)
        {
          Plan const q = plan (avail - hyst, w, wide, narrow);
          p = at (std::min (prevStep, std::max (p.step, q.step)), w, wide, narrow);
        }
      return p;
    }

    struct Parts
    {
      QAbstractButton * grid {nullptr};   // Locatori e DXCC
      QString gridFull, gridShort;
      QWidget * cat {nullptr};            // «nessuna radio» / «● CAT <porta>»
      QList<QWidget *> level;             // barretta e dB
      QList<QLabel *> digits;             // frequenza e orologio
      int bigPt {18}, smallPt {14};
      std::function<void (bool)> setSmall;   // rimette lo stile delle cifre (piccole = true)
      QWidget * wp {nullptr};             // W&P
      QByteArray wpHiddenProperty;        // proprieta' con cui chi sincronizza W&P lo lascia nascosto (nbm::wp::viewHiddenProperty);
                                          // se c'e', a rimostrarlo e' changed (che risincronizza), non il Fitter
      std::function<bool ()> allow;       // falso (fascia fuori dalle viste compatta e MSHV): cedono solo spazi e scritta
      std::function<void ()> changed;     // dopo che un pezzo e' stato nascosto o rimesso
      // IC8TEM-Claude (11/12, voce 172): falso se il pezzo non fa parte della fascia nella vista di adesso (nella MSHV il
      // livello e' «● NN dB», nella compatta la barretta): non conta nella riga e, se aveva ceduto, perde il segno senza
      // essere rimostrato (lo mostra o nasconde chi aggiorna la fascia). Vuoto = tutti i pezzi ci sono sempre
      std::function<bool (QWidget const *)> inView;
      // IC8TEM-Claude (12/12, voce 390 B1): pixel tolti da chi accorcia un pezzo fuori dal Fitter (nome dell'istanza, solo
      // all'ultimo scalino): si contano come se ci fossero, cosi' gli scalini non tornano indietro per il posto liberato
      std::function<int ()> shortened;
    };

    class Fitter final : public QObject
    {
    public:
      Fitter (QWidget * bar, QHBoxLayout * layout, Parts parts)
        : QObject {bar}, bar_ {bar}, layout_ {layout}, grid_ {parts.grid}, full_ {parts.gridFull}, short_ {parts.gridShort},
          cat_ {parts.cat}, wp_ {parts.wp}, wpProp_ {parts.wpHiddenProperty}, bigPt_ {parts.bigPt}, smallPt_ {parts.smallPt}, setSmall_ {std::move (parts.setSmall)},
          allow_ {std::move (parts.allow)}, changed_ {std::move (parts.changed)}, inView_ {std::move (parts.inView)},
          shortened_ {std::move (parts.shortened)}
      {
        for (auto * l : parts.level) level_ << QPointer<QWidget> {l};
        for (auto * d : parts.digits) digits_ << QPointer<QLabel> {d};
        bar->installEventFilter (this);
      }

      bool eventFilter (QObject *, QEvent * e) override
      {
        if (e->type () == QEvent::Resize || e->type () == QEvent::Show || e->type () == QEvent::LayoutRequest) fit ();
        return false;
      }

      // sottoprofili: la tendina dei profili entra nel conto come primo pezzo che cede
      void setExtra (QWidget * x) {extra_ = x; fit ();}

      // voce 562: proprieta' della fascia messa dalla vista 1024 (vedi Widths::keepLevelBar)
      static char const * keepLevelBarProperty () {return "nbmKeepLevelBar";}
      // voce 562: livello audio e Vol TX sono sulla riga dei secondi, non nella fascia (vista 1024 con la fascia piena)
      static char const * levelBelowProperty () {return "nbmLevelBelow";}

      Plan const& last () const {return last_;}
      Widths const& widths () const {return widths_;}
      bool small () const {return small_;}

      static bool yielded (QWidget const * w) {return w && w->property (yieldProperty ()).toBool ();}

      void fit ()
      {
        if (busy_ || !grid_ || !layout_) return;
        busy_ = true;
        // stato voluto calcolato senza passaggi intermedi e applicato solo se cambia: ogni setSpacing/setText/
        // setVisible rimanda un LayoutRequest, e rimetterli a ogni giro faceva girare il ridisegno senza fine (voce 89)
        int const sp = layout_->spacing ();
        int nonEmpty = 0;
        for (int i = 0; i < layout_->count (); ++i)
          if (auto * it = layout_->itemAt (i)) if (!it->isEmpty ()) ++nonEmpty;
        Widths w;
        w.full = layout_->sizeHint ().width ();
        if (shortened_) w.full += std::max (0, shortened_ ());
        // i pezzi fatti cedere da noi tornano nel conto, come se fossero visibili (solo quelli della vista di adesso)
        auto here = [this] (QWidget * x) {return x && (!inView_ || inView_ (x));};
        auto hiddenByUs = [&here] (QWidget * x) {return here (x) && x->isHidden () && yielded (x);};
        auto shownOrOurs = [&here] (QWidget * x) {return here (x) && (!x->isHidden () || yielded (x));};
        auto addBack = [&] (QWidget * x) {
            if (hiddenByUs (x)) {w.full += itemWidth (x) + sp; ++nonEmpty;}
          };
        // IC8TEM-Claude (11/12, voce 172, revisione): il livello non lo rimostriamo noi ma chi aggiorna la fascia, subito
        // dopo questo fit: se e' della vista conta come visibile anche se ora e' nascosto senza segno (segno appena tolto,
        // vista appena cambiata). Prima la scelta scendeva di uno scalino e risaliva al giro dopo (lampo, lavoro in piu')
        addBack (cat_);
        for (auto const& l : level_)
          if (here (l) && l->isHidden ()) {w.full += itemWidth (l) + sp; ++nonEmpty;}
        addBack (grid_);
        addBack (wp_);
        addBack (extra_);
        w.gaps = std::max (0, nonEmpty - 1);
        int const wide = wide_, narrow = narrow_;
        w.full += w.gaps * (wide - sp);
        QFontMetrics const fm {grid_->font ()};
        int const nowText = fm.horizontalAdvance (grid_->text ());
        int const fullText = fm.horizontalAdvance (full_);
        int const shortText = fm.horizontalAdvance (short_);
        // IC8TEM-Claude (22/12, voce 562, IK5AEQ, foto della vista 1024 in MSK144: «144,150 00» sotto l'orologio): se il
        // pulsante Locatori e DXCC l'ha nascosto la vista, e non uno scalino, nella riga non c'e' e la sua scritta corta non
        // fa risparmiare niente. Prima si contavano ~100 px che non c'erano, la scelta si fermava troppo presto e Qt
        // schiacciava la frequenza e Vol TX
        if (shownOrOurs (grid_))
          {
            w.full += fullText - nowText;
            w.textSave = std::max (0, fullText - shortText);
          }
        w.keepLevelBar = bar_->property (keepLevelBarProperty ()).toBool ();
        // cifre: quanto rendono piccole, misurato sul testo attuale con il carattere grande e con quello piccolo
        for (auto const& d : digits_)
          if (d && !d->isHidden ())
            {
              QFont big = d->font (), sm = d->font ();
              big.setPointSizeF (bigPt_);
              sm.setPointSizeF (smallPt_);
              int const save = std::max (0, QFontMetrics {big}.horizontalAdvance (d->text ()) - QFontMetrics {sm}.horizontalAdvance (d->text ()));
              w.digitsSave += save;
              if (small_) w.full += save;
            }
        bool const allow = !allow_ || allow_ ();
        if (allow)
          {
            if (shownOrOurs (cat_)) w.cat = itemWidth (cat_);
            for (auto const& l : level_)
              if (here (l)) w.level << itemWidth (l);
            if (shownOrOurs (grid_)) w.grid = itemWidth (grid_) - (grid_->text () == short_ ? 0 : fullText - shortText);
            if (shownOrOurs (wp_)) w.wp = itemWidth (wp_);
            if (shownOrOurs (extra_)) w.extra = itemWidth (extra_);
            if (!setSmall_) w.digitsSave = 0;
          }
        else
          w.digitsSave = 0;
        // IC8TEM-Claude (29/12, voce 819): il margine vale solo tornando indietro. Appena la larghezza cambia si conta sempre (per
        // pochi giri, come se si arrivasse dall'ultimo scalino): se no «Locatori e DXCC» restava accorciato o intero secondo da dove si arrivava
        if (bar_->width () != fitWidth_)
          {
            fitWidth_ = bar_->width ();
            free_ = 4;
          }
        Plan const p = planFrom (free_ > 0 ? lastStep : last_.step, bar_->width (), w, 12, wide, narrow);
        if (free_ > 0) --free_;
        widths_ = w;
        last_ = p;
        bool changed = false;
        if (layout_->spacing () != p.spacing) layout_->setSpacing (p.spacing);
        QString const& t = p.shortText ? short_ : full_;
        if (grid_->text () != t) grid_->setText (t);
        auto yieldTo = [&changed, &here] (QWidget * x, bool hide, bool reshow) {
            if (!x) return;
            if (!here (x))   // voce 172: fuori dalla vista non cede; il segno vecchio si toglie, la visibilita' non si tocca
              {
                if (yielded (x))
                  {
                    x->setProperty (yieldProperty (), false);
                    changed = true;
                  }
                return;
              }
            if (hide && !yielded (x))
              {
                x->setProperty (yieldProperty (), true);
                x->hide ();
                changed = true;
              }
            else if (!hide && yielded (x))
              {
                x->setProperty (yieldProperty (), false);
                if (reshow) x->show ();   // il livello lo rimostra chi lo aggiorna (barretta nella compatta, «● NN dB» nella MSHV)
                changed = true;
              }
          };
        yieldTo (cat_, p.hideCat, true);
        for (int i = 0, seen = 0; i < level_.size (); ++i)   // il primo della vista di adesso e' il livello, gli altri i dB
          {
            bool const first = here (level_[i]) && seen++ == 0;
            yieldTo (level_[i], first ? p.hideLevel : p.hideLevel || p.hideLevelText, false);
          }
        yieldTo (extra_, p.hideExtra, true);
        yieldTo (grid_, p.hideGrid, true);
        if (wp_ && here (wp_) && !wpProp_.isEmpty () && wp_->property (wpProp_.constData ()).toBool () != p.hideWp)
          wp_->setProperty (wpProp_.constData (), p.hideWp);
        yieldTo (wp_, p.hideWp, wpProp_.isEmpty ());
        if (setSmall_ && small_ != p.smallDigits)
          {
            small_ = p.smallDigits;
            setSmall_ (small_);
            changed = true;
          }
        busy_ = false;
        if (changed && changed_) changed_ ();
      }

    private:
      // larghezza che il pezzo occupa nella riga (rispetta la misura fissa, come il layout)
      int itemWidth (QWidget * x) const
      {
        if (!x) return 0;
        int const i = layout_->indexOf (x);
        auto * it = i >= 0 ? layout_->itemAt (i) : nullptr;
        if (it && !x->isHidden ()) return it->sizeHint ().width ();
        return std::max (x->minimumWidth (), std::min (x->maximumWidth (), x->sizeHint ().width ()));
      }

      QWidget * bar_;
      QPointer<QHBoxLayout> layout_;
      QPointer<QAbstractButton> grid_;
      QString full_, short_;
      QPointer<QWidget> cat_, wp_, extra_;
      QByteArray wpProp_;
      QList<QPointer<QWidget>> level_;
      QList<QPointer<QLabel>> digits_;
      int bigPt_, smallPt_;
      int fitWidth_ {-1}, free_ {0};   // voce 819
      std::function<void (bool)> setSmall_;
      std::function<bool ()> allow_;
      std::function<void ()> changed_;
      std::function<bool (QWidget const *)> inView_;
      std::function<int ()> shortened_;
      int wide_ {10}, narrow_ {4};
      bool small_ {false};
      Plan last_;
      Widths widths_;
      bool busy_ {false};
    };
  }
}

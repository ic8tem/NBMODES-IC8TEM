// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (18/12, voce 496, IC8TEM: «La riporto sullo schermo»): finestra fuori dallo schermo all'avvio.
// La posizione salvata nel .ini (restoreGeometry) puo' cadere fuori da tutti gli schermi: secondo monitor staccato,
// portatile senza il monitor dell'ufficio, risoluzione piu' bassa, desktop remoto. La finestra si apriva dove nessuno la
// vede. Ora, quando una finestra si mostra, se non cade su nessuno schermo collegato o ne esce per piu' di meta' (o se la
// barra del titolo non si puo' afferrare) torna sullo schermo principale; se e' piu' grande dello schermo si
// ridimensiona. Vale per la finestra principale e per tutte quelle staccate (Astro, display MS, Log, cascata, ...).
// Qui la regola, pura (test_nbm_screen_fit); il filtro degli eventi in widgets/mainwindow_v496.cpp.
#ifndef NBM_SCREEN_FIT_HPP
#define NBM_SCREEN_FIT_HPP

#include <QRect>
#include <QVector>

namespace nbm
{
  namespace screenfit
  {
    // larghezza minima della barra del titolo che deve stare su uno schermo per poter trascinare la finestra
    static constexpr int kTitleGrip = 60;
    static constexpr int kTitleHeight = 24;
    // revisione: su Windows 10 frameGeometry comprende i bordi invisibili (7-8 px per lato): una finestra alta quanto
    // lo schermo o agganciata a meta' schermo risulta piu' grande di qualche pixel e non va rimpicciolita
    static constexpr int kSlack = 16;

    struct Fit
    {
      bool change {false};
      QRect frame;          // cornice nuova (con la barra del titolo), da applicare se change
      bool moved {false};   // riportata sullo schermo principale
      bool resized {false}; // rimpicciolita per stare nello schermo
    };

    inline qint64 area (QRect const& r) {return r.isEmpty () ? 0 : qint64 (r.width ()) * r.height ();}

    // parte della cornice che cade sugli schermi (gli schermi non si sovrappongono)
    inline qint64 visibleArea (QRect const& frame, QVector<QRect> const& screens)
    {
      qint64 a = 0;
      for (auto const& s : screens) a += area (frame.intersected (s));
      return a;
    }

    // frame: cornice della finestra (frameGeometry); screens: zone utili degli schermi collegati
    // (availableGeometry, senza la barra delle applicazioni); primary: zona utile dello schermo principale
    inline Fit fit (QRect const& frame, QVector<QRect> const& screens, QRect const& primary)
    {
      Fit f;
      f.frame = frame;
      if (frame.isEmpty () || primary.isEmpty () || screens.isEmpty ()) return f;
      // barra del titolo: la striscia in alto della cornice, almeno kTitleGrip pixel su uno schermo
      QRect const title {frame.left (), frame.top (), frame.width (), qMin (kTitleHeight, frame.height ())};
      int grip = 0;
      for (auto const& s : screens) grip = qMax (grip, title.intersected (s).width ());
      bool const titleOk = grip >= qMin (kTitleGrip, frame.width ());
      bool const mostlyOff = 2 * visibleArea (frame, screens) < area (frame);
      // schermo su cui sta: quello con la parte piu' grande della finestra; per una finestra da spostare, il principale
      QRect target = primary;
      if (!mostlyOff && titleOk)
        {
          // revisione: una finestra stesa su due monitor (es. una cascata larga 2400 px fra un 1920 e un 1280) e' a
          // posto: la misura si confronta con l'insieme degli schermi che tocca, non con uno solo
          qint64 best = -1;
          QRect touched;
          for (auto const& s : screens)
            {
              auto const a = area (frame.intersected (s));
              if (a > 0) touched = touched.united (s);
              if (a > best) {best = a; target = s;}
            }
          // dentro gli schermi che tocca e non piu' grande: niente da fare
          if (frame.width () <= touched.width () + kSlack && frame.height () <= touched.height () + kSlack) return f;
        }
      QRect r = frame;
      if (r.width () > target.width ()) {r.setWidth (target.width ()); f.resized = true;}
      if (r.height () > target.height ()) {r.setHeight (target.height ()); f.resized = true;}
      bool const outside = mostlyOff || !titleOk;
      if (outside && area (r.intersected (target)) == 0)
        r.moveCenter (target.center ());   // da un altro schermo (staccato): al centro del principale
      // dentro lo schermo, la barra del titolo per prima
      r.moveLeft (qBound (target.left (), r.left (), target.right () - r.width () + 1));
      r.moveTop (qBound (target.top (), r.top (), target.bottom () - r.height () + 1));
      f.moved = outside || r.topLeft () != frame.topLeft ();
      f.change = r != frame;
      f.frame = r;
      return f;
    }

    // IC8TEM-Claude (22/12, voce 561, seguito): misura con cui si apre una finestra dal contenuto che scorre e dai pulsanti
    // fermi in fondo. content: quanto chiede il contenuto; fixed: altezza della riga dei pulsanti; room: posto utile dello
    // schermo, cornice esclusa; bar: spessore di una barra di scorrimento. Se c'e' posto si vede tutto, senza barre
    inline QSize scrollingDialog (QSize const& content, int fixed, QSize const& room, int bar)
    {
      int w = content.width ();
      int h = content.height () + fixed;
      if (h > room.height ()) {h = room.height (); w += bar;}   // si scorre in giu': serve il posto della barra
      if (w > room.width ()) {w = room.width (); h = qMin (h + bar, room.height ());}   // anche di lato, ultimo ripiego
      return {w, h};
    }
  }
}

#endif

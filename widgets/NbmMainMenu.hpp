#ifndef NBM_MAIN_MENU_HPP_
#define NBM_MAIN_MENU_HPP_

// IC8TEM-Claude (16/12, voce 400, IC8TEM: «tutte le viste, unico menu»): un solo menu per tutte le viste. I menu della
// barra (File, Vista, Decodifica, Accessori, Strumenti, Profili, Aiuto) diventano sottomenu di «☰», con «Automatismi» in
// testa. Lo stesso oggetto QMenu si apre dalla barra in alto (viste normale e JTDX) e dal pulsante ☰ della fascia (viste
// compatta e MSHV). Solo widget di Qt: si prova in tests/unit/common/test_nbm_main_menu.cpp.

#include <functional>

#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QKeyEvent>
#include <QKeySequence>
#include <QList>
#include <QMenu>
#include <QMenuBar>
#include <QPointer>
#include <QShortcut>
#include <QString>
#include <QWidget>

namespace nbm
{
  namespace mainmenu
  {
    // Qt 5 fa scattare la scorciatoia di una voce di menu solo se il suo menu sta direttamente nella barra visibile: dentro
    // «☰» tutti i menu sono un livello piu' sotto (e con la barra nascosta non ne scatta nessuna). Le voci con una
    // scorciatoia si legano quindi anche alla finestra: stessa azione, nessun doppione
    inline void bindShortcuts (QWidget * window, QMenu * menu)
    {
      if (!window || !menu) return;
      for (auto * a : menu->actions ())
        {
          if (a->menu ()) bindShortcuts (window, a->menu ());
          else if (!a->shortcut ().isEmpty () && !window->actions ().contains (a)) window->addAction (a);
        }
    }

    // IC8TEM-Claude (22/12, voce 578): Alt+lettera che la finestra principale usa da se' in questo modo
    // (MainWindow::keyPressEvent). I titoli dei menu si traducono e in qualche lingua prendevano la stessa lettera: in
    // francese Alt+O apriva «&Outils» invece di cambiare operatore, in tedesco Alt+Z «&Zubehör» invece di far ripartire il
    // decoder fermo. Alt+H non e' qui: lo prende NbmHaltKey.hpp, prima di tutti
    inline bool windowUses (int key, QString const& mode)
    {
      switch (key)
        {
        case Qt::Key_C: case Qt::Key_G: case Qt::Key_O: case Qt::Key_R: case Qt::Key_Z: return true;
        case Qt::Key_A: return QLatin1String {"Q65"} == mode;
        case Qt::Key_B: return QLatin1String {"FT4"} == mode;
        case Qt::Key_J: case Qt::Key_K: return QLatin1String {"JTTY"} == mode;
        default: return false;
        }
    }

    // la lettera e' gia' di Alt+H o di una voce di menu (Alt+X)?
    inline bool letterTaken (QWidget * window, QKeySequence const& key)
    {
      if (key == QKeySequence {Qt::ALT + Qt::Key_H}) return true;
      for (auto * a : window->findChildren<QAction *> ()) if (a->shortcuts ().contains (key)) return true;
      return false;
    }

    // La lettera di un menu e' anche di un pulsante («&Stop» e «&Strumenti»): con due scorciatoie uguali accese Qt non ne fa
    // scattare nessuna. Quella del menu resta spenta finche' il pulsante si puo' premere: in WSPR Cancella, Ricerca e
    // Log QSO sono nascosti e la lettera apre di nuovo il menu
    class YieldToButtons final
      : public QObject
    {
    public:
      YieldToButtons (QShortcut * open, QWidget * window)
        : QObject {open}
        , open_ {open}
      {
        for (auto * b : window->findChildren<QAbstractButton *> ())
          if (b->window () == window && QKeySequence::mnemonic (b->text ()) == open->key ())
            {
              buttons_ << b;
              b->installEventFilter (this);
            }
        refresh ();
      }

      void refresh ()
      {
        bool usable = false;
        for (auto const& b : buttons_) usable = usable || (b && b->isVisible () && b->isEnabled ());
        open_->setEnabled (!usable);
      }

    protected:
      bool eventFilter (QObject *, QEvent * event) override
      {
        auto const type = event->type ();
        if (QEvent::Show == type || QEvent::Hide == type || QEvent::EnabledChange == type) refresh ();
        return false;
      }

    private:
      QShortcut * open_;
      QList<QPointer<QAbstractButton>> buttons_;
    };

    // IC8TEM-Claude (22/12, voce 568, IK0NHT: «direttamente in orizzontale»; bozzetto approvato docs/bozzetti/V567-568-proposta.html):
    // il titolo senza la lettera sottolineata; «&&» resta una & vera
    inline QString withoutLetter (QString text)
    {
      return text.replace (QLatin1String ("&&"), QString {QChar {1}}).remove (QLatin1Char ('&'))
        .replace (QChar {1}, QLatin1String ("&&"));
    }

    // i menu di primo livello di «☰», nel loro ordine
    inline QList<QAction *> rowEntries (QMenu const * root)
    {
      QList<QAction *> out;
      if (root) for (auto * a : root->actions ()) if (a->menu ()) out << a;
      return out;
    }

    // mette nella barra, dopo «☰ Menu», gli stessi menu (non copie), o li toglie: in «☰» restano sempre. Nella barra stanno
    // senza la lettera sottolineata: con la «&» Qt la registrerebbe una seconda volta, e con due scorciatoie uguali non
    // scatta piu' nemmeno il pulsante con la stessa lettera («&Stop»). Alt+lettera resta quella di collapse ()
    inline void setRow (QMenuBar * bar, QMenu * root, bool on)
    {
      if (!bar || !root) return;
      static char const * const kept = "nbmRowTitle";
      for (auto * a : rowEntries (root))
        {
          bool const there = bar->actions ().contains (a);
          if (on && !there)
            {
              a->setProperty (kept, a->text ());
              a->setText (withoutLetter (a->text ()));
              bar->addAction (a);
            }
          else if (!on && there)
            {
              bar->removeAction (a);
              auto const title = a->property (kept).toString ();
              if (withoutLetter (title) == a->text ()) a->setText (title);   // non cambiato intanto
            }
        }
    }

    // con la riga accesa «☰» aperto riprende le lettere: Ctrl+Maiusc+M e poi V apre Vista come sempre
    inline void keepLettersInside (QMenuBar * bar, QMenu * root)
    {
      QObject::connect (root, &QMenu::aboutToShow, bar, [bar, root] {
          for (auto * a : rowEntries (root))
            {
              auto const title = a->property ("nbmRowTitle").toString ();
              if (bar->actions ().contains (a) && withoutLetter (title) == a->text ()) a->setText (title);
            }
        });
      QObject::connect (root, &QMenu::aboutToHide, bar, [bar, root] {
          for (auto * a : rowEntries (root)) if (bar->actions ().contains (a)) a->setText (withoutLetter (a->text ()));
        });
    }

    // sposta tutte le voci della barra, nello stesso ordine, in un menu nuovo con 'title'; 'first' (Automatismi) va in
    // testa, con una riga sotto. Nella barra resta solo il menu nuovo. 'usedNow': la lettera ora serve a un comando della
    // finestra (windowUses col modo in uso)
    inline QMenu * collapse (QMenuBar * bar, QMenu * first, QString const& title, std::function<bool (int key)> const& usedNow = {})
    {
      auto * root = new QMenu {title, bar};
      root->setObjectName (QStringLiteral ("nbmMenuMain"));
      if (first)
        {
          root->addMenu (first);
          root->addSeparator ();
        }
      QList<QKeySequence> given;   // le lettere gia' date a un menu
      for (auto * a : bar->actions ())
        {
          bar->removeAction (a);
          root->addAction (a);
          // Alt+lettera del titolo (Alt+F, Alt+A, Alt+P...): la barra la dava da sola ai suoi menu; ora apre «☰» su quel
          // sottomenu. Figlia della barra: come prima, vale solo quando la barra si vede
          auto const key = QKeySequence::mnemonic (a->text ());
          // IC8TEM-Claude (22/12, voce 578): nessun menu prende la lettera di un comando: Alt+H ferma la TX, non apre «&Help».
          // Fra due menu con la stessa lettera (in italiano Accessori e Aiuto) la tiene il primo: prima non si apriva niente
          if (key.isEmpty () || given.contains (key) || letterTaken (bar->window (), key)) continue;
          given << key;
          auto * open = new QShortcut {key, bar};
          auto * yield = new YieldToButtons {open, bar->window ()};
          int const letter = key[0] & ~int (Qt::KeyboardModifierMask);
          auto const go = [bar, root, a, open = QPointer<QShortcut> {open}, yield, letter, usedNow] {
              if (usedNow && usedNow (letter))
                {
                  // il tasto va dov'e' il cursore, come se il menu non l'avesse; senza testo, cosi' un campo non lo scrive.
                  // Spenta intanto: Qt cerca le scorciatoie anche per un tasto mandato dal programma
                  open->setEnabled (false);
                  QKeyEvent press {QEvent::KeyPress, letter, Qt::AltModifier};
                  auto * focus = QApplication::focusWidget ();
                  QApplication::sendEvent (focus ? focus : bar->window (), &press);
                  if (open) yield->refresh ();
                  return;
                }
              if (!a->isVisible ()) return;
              if (bar->actions ().contains (a)) {bar->setActiveAction (a); return;}   // voce 568: e' gia' nella barra
              bar->setActiveAction (root->menuAction ());
              root->setActiveAction (a);
            };
          QObject::connect (open, &QShortcut::activated, root, go);
        }
      bar->addMenu (root);
      keepLettersInside (bar, root);   // voce 568
      return root;
    }
  }
}

#endif

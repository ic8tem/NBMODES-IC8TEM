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

    // la lettera e' gia' di Alt+H, di un pulsante della finestra («&Stop») o di una voce di menu (Alt+X)?
    inline bool letterTaken (QWidget * window, QKeySequence const& key)
    {
      if (key == QKeySequence {Qt::ALT + Qt::Key_H}) return true;
      for (auto * b : window->findChildren<QAbstractButton *> ())
        if (b->window () == window && QKeySequence::mnemonic (b->text ()) == key) return true;
      for (auto * a : window->findChildren<QAction *> ()) if (a->shortcuts ().contains (key)) return true;
      return false;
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
          int const letter = key[0] & ~int (Qt::KeyboardModifierMask);
          auto const go = [bar, root, a, open = QPointer<QShortcut> {open}, letter, usedNow] {
              if (usedNow && usedNow (letter))
                {
                  // il tasto va dov'e' il cursore, come se il menu non l'avesse; senza testo, cosi' un campo non lo scrive.
                  // Spenta intanto: Qt cerca le scorciatoie anche per un tasto mandato dal programma
                  open->setEnabled (false);
                  QKeyEvent press {QEvent::KeyPress, letter, Qt::AltModifier};
                  auto * focus = QApplication::focusWidget ();
                  QApplication::sendEvent (focus ? focus : bar->window (), &press);
                  if (open) open->setEnabled (true);
                  return;
                }
              if (!a->isVisible ()) return;
              bar->setActiveAction (root->menuAction ());
              root->setActiveAction (a);
            };
          QObject::connect (open, &QShortcut::activated, root, go);
        }
      bar->addMenu (root);
      return root;
    }
  }
}

#endif

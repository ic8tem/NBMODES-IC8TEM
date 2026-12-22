#ifndef NBM_MAIN_MENU_HPP_
#define NBM_MAIN_MENU_HPP_

// IC8TEM-Claude (16/12, voce 400, IC8TEM: «tutte le viste, unico menu»): un solo menu per tutte le viste. I menu della
// barra (File, Vista, Decodifica, Accessori, Strumenti, Profili, Aiuto) diventano sottomenu di «☰», con «Automatismi» in
// testa. Lo stesso oggetto QMenu si apre dalla barra in alto (viste normale e JTDX) e dal pulsante ☰ della fascia (viste
// compatta e MSHV). Solo widget di Qt: si prova in tests/unit/common/test_nbm_main_menu.cpp.

#include <QAction>
#include <QMenu>
#include <QMenuBar>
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

    // sposta tutte le voci della barra, nello stesso ordine, in un menu nuovo con 'title'; 'first' (Automatismi) va in
    // testa, con una riga sotto. Nella barra resta solo il menu nuovo
    inline QMenu * collapse (QMenuBar * bar, QMenu * first, QString const& title)
    {
      auto * root = new QMenu {title, bar};
      root->setObjectName (QStringLiteral ("nbmMenuMain"));
      if (first)
        {
          root->addMenu (first);
          root->addSeparator ();
        }
      for (auto * a : bar->actions ())
        {
          bar->removeAction (a);
          root->addAction (a);
          // Alt+lettera del titolo (Alt+F, Alt+A, Alt+P...): la barra la dava da sola ai suoi menu; ora apre «☰» su quel
          // sottomenu. Figlia della barra: come prima, vale solo quando la barra si vede
          auto const key = QKeySequence::mnemonic (a->text ());
          // IC8TEM-Claude (22/12, voce 578): Alt+H ferma la TX in ogni lingua (NbmHaltKey.hpp), non apre «&Help» o «&Hilfe»
          if (key.isEmpty () || key == QKeySequence {Qt::ALT + Qt::Key_H}) continue;
          auto * open = new QShortcut {key, bar};
          QObject::connect (open, &QShortcut::activated, root, [bar, root, a] {
              if (!a->isVisible ()) return;
              bar->setActiveAction (root->menuAction ());
              root->setActiveAction (a);
            });
        }
      bar->addMenu (root);
      return root;
    }
  }
}

#endif

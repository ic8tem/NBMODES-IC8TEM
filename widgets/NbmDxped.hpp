#ifndef NBM_DXPED_HPP_
#define NBM_DXPED_HPP_

// IC8TEM-Claude (16/12, voce 402, IC8TEM: «serve inserire i menu per fox-hound e super-fox + super+hound oltre al
// click sul bottone H», «raccordare le opzioni di fox-hound e superfox-superhound in tutte le GUI possibili»): una sola
// scelta fra Spento, Hound, SuperHound, Fox e SuperFox. Menu, pulsante in alto e pulsante H mostrano sempre quello che
// dicono le Impostazioni (attivita' speciale e casella SuperFox): nessuno stato proprio. Qui le decisioni e i widget di
// Qt, provati in tests/unit/common/test_nbm_dxped.cpp; gli agganci alla finestra in widgets/mainwindow_dxped.cpp.

#include <QAction>
#include <QActionGroup>
#include <QMenu>
#include <QString>
#include <QToolButton>

#include <functional>

namespace nbm
{
  namespace dxped
  {
    enum class Choice {Off = 0, Hound = 1, SuperHound = 2, Fox = 3, SuperFox = 4};

    inline bool isHound (Choice c) {return c == Choice::Hound || c == Choice::SuperHound;}
    inline bool isFox (Choice c) {return c == Choice::Fox || c == Choice::SuperFox;}

    // voce 460 (verifica 451 R3-2, IC8TEM: «Sì, spegni il Fox»): Fox, Hound, SuperFox e SuperHound sono solo FT8;
    // in ogni altro modo si spengono tutti (prima si spegneva solo lo Hound)
    inline bool offOutsideFt8 (Choice current, QString const& mode) {return current != Choice::Off && mode != QLatin1String ("FT8");}

    // la scelta che corrisponde alle Impostazioni: attivita' speciale Fox o Hound, piu' la casella SuperFox
    inline Choice choiceOf (bool fox, bool hound, bool superFox)
    {
      if (hound) return superFox ? Choice::SuperHound : Choice::Hound;
      if (fox) return superFox ? Choice::SuperFox : Choice::Fox;
      return Choice::Off;
    }

    // Fox e Hound non si traducono mai (requisito L3): i nomi sono uguali in ogni lingua e in ogni vista
    inline QString name (Choice c)
    {
      switch (c)
        {
        case Choice::Hound: return QStringLiteral ("Hound");
        case Choice::SuperHound: return QStringLiteral ("SuperHound");
        case Choice::Fox: return QStringLiteral ("Fox");
        case Choice::SuperFox: return QStringLiteral ("SuperFox");
        case Choice::Off: break;
        }
      return {};
    }

    struct Situation
    {
      Choice current {Choice::Off};
      Choice wanted {Choice::Off};
      bool otherActivity {false};   // contest o Q65 Pile-up accesi: nessuna delle cinque voci e' segnata
      bool ft8 {true};
      bool onAir {false};           // TX o Accorda in corso
      bool qsoRunning {false};      // Abilita TX acceso, QSO a meta' o Hound in coda al mio Fox
    };

    struct Plan
    {
      bool nothing {false};         // e' gia' cosi': non si tocca niente
      bool refused {false};         // non si cambia durante la trasmissione
      bool askQso {false};          // avviso: c'e' un QSO in corso
      bool askFox {false};          // avviso: si diventa la stazione DXpedition
      bool askSuperFox {false};
      bool ask () const {return askQso || askFox || askSuperFox;}
    };

    inline Plan plan (Situation const& s)
    {
      Plan p;
      p.nothing = s.wanted == s.current
        && (s.wanted == Choice::Off ? !s.otherActivity : s.ft8);
      if (p.nothing) return p;
      p.refused = s.onAir;
      if (p.refused) return p;
      p.askQso = s.qsoRunning;
      // l'avviso esce entrando nel Fox (o passando a SuperFox), non tornando da SuperFox a Fox
      p.askFox = s.wanted == Choice::Fox && !isFox (s.current);
      p.askSuperFox = s.wanted == Choice::SuperFox && s.current != Choice::SuperFox;
      return p;
    }

    inline void setMenuChoice (QMenu * menu, Choice current, bool otherActivity)
    {
      if (!menu) return;
      for (auto * a : menu->actions ())
        {
          auto const v = a->property ("nbmDxped");
          if (v.isValid ()) a->setChecked (!otherActivity && v.toInt () == static_cast<int> (current));
        }
    }

    // le cinque voci, una sola segnata. 'request' chiede il cambio (puo' rifiutarlo o l'operatore puo' dire no);
    // 'refresh' rimette subito la spunta su quello che e' davvero acceso
    inline void fillMenu (QMenu * menu, QString const& offText, std::function<void (Choice)> request,
                          std::function<void ()> refresh)
    {
      auto * group = new QActionGroup {menu};
      group->setExclusionPolicy (QActionGroup::ExclusionPolicy::ExclusiveOptional);
      static char const * const names[] {"nbmActDxpedOff", "nbmActDxpedHound", "nbmActDxpedSuperHound",
                                         "nbmActDxpedFox", "nbmActDxpedSuperFox"};
      for (auto c : {Choice::Off, Choice::Hound, Choice::SuperHound, Choice::Fox, Choice::SuperFox})
        {
          auto * a = menu->addAction (c == Choice::Off ? offText : name (c));
          a->setObjectName (QString::fromLatin1 (names[static_cast<int> (c)]));
          a->setProperty ("nbmDxped", static_cast<int> (c));
          a->setCheckable (true);
          group->addAction (a);
          QObject::connect (a, &QAction::triggered, menu, [c, request, refresh] {
              request (c);
              refresh ();
            });
        }
    }

    // il pulsante in alto: dice sempre che cosa e' acceso. Nella riga delle viste compatta e MSHV (hideWhenOff) non
    // occupa posto finche' Fox e Hound sono spenti; il menu resta in ☰ › Automatismi
    inline void setButtonChoice (QToolButton * button, Choice current, bool hideWhenOff)
    {
      if (!button) return;
      bool const off = current == Choice::Off;
      // si tocca solo se cambia: rimettere il foglio di stile costa, sui PC vecchi si vede
      auto const text = off ? QStringLiteral ("Fox/Hound") : name (current);
      auto const css = off ? QString {}
        : QStringLiteral ("QToolButton {background: #c01818; color: #ffffff; font-weight: 700;"
                          " border: 1px solid #ff8080; border-radius: 5px; padding: 3px 18px 3px 8px;}");
      if (button->text () != text) button->setText (text);
      if (button->styleSheet () != css) button->setStyleSheet (css);
      if (hideWhenOff) button->setVisible (!off);
    }
  }
}

#endif

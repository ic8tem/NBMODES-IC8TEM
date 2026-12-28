#ifndef NBM_DXPED_HPP_
#define NBM_DXPED_HPP_

// IC8TEM-Claude (16/12, voce 402, IC8TEM: «serve inserire i menu per fox-hound e super-fox + super+hound oltre al
// click sul bottone H», «raccordare le opzioni di fox-hound e superfox-superhound in tutte le GUI possibili»): una sola
// scelta fra Spento, Hound, SuperHound, Fox e SuperFox. Menu, pulsante in alto e pulsante H mostrano sempre quello che
// dicono le Impostazioni (attivita' speciale e casella SuperFox): nessuno stato proprio. Qui le decisioni e i widget di
// Qt, provati in tests/unit/common/test_nbm_dxped.cpp; gli agganci alla finestra in widgets/mainwindow_dxped.cpp.

#include <QAction>
#include <QActionGroup>
#include <QHBoxLayout>
#include <QMenu>
#include <QMouseEvent>
#include <QPushButton>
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

    // IC8TEM-Claude (28/12, voce 801, IU1TKT; IC8TEM: «il pulsante hound e super hound sempre visibile in tutte le GUI»):
    // il pulsante in alto quando nella barra blu manca posto. Accanto ci sono H e SH, che dicono gia' Hound e SuperHound:
    // resta «Fox», rosso col Fox e col SuperFox («SFox»)
    inline QString shortName (Choice c) {return c == Choice::SuperFox ? QStringLiteral ("SFox") : QStringLiteral ("Fox");}

    inline int headerWidth (QToolButton const * button, bool small)
    {
      QFont bold = button->font ();
      bold.setBold (true);
      QFontMetrics const fm {bold};
      // largo sempre quanto la scritta piu' lunga in grassetto: l'angolo della barra dei menu non si ridispone da solo
      return small ? fm.horizontalAdvance (shortName (Choice::SuperFox)) + 20
        : fm.horizontalAdvance (QStringLiteral ("SuperHound")) + 40;
    }

    inline void setHeaderChoice (QToolButton * button, Choice current, bool small)
    {
      if (!button) return;
      int const w = headerWidth (button, small);
      if (button->minimumWidth () != w) button->setMinimumWidth (w);
      int const maxW = small ? w : QWIDGETSIZE_MAX;
      if (button->maximumWidth () != maxW) button->setMaximumWidth (maxW);
      if (!small) {setButtonChoice (button, current, false); return;}
      auto const text = shortName (current);
      auto const css = QStringLiteral ("QToolButton {padding: 0px 13px 0px 3px;%1}QToolButton::menu-indicator {right: 2px;}")
        .arg (isFox (current) ? QStringLiteral (" background: #c01818; color: #ffffff; font-weight: 700; border: 1px solid #ff8080;")
                              : QString {});
      if (button->text () != text) button->setText (text);
      if (button->styleSheet () != css) button->setStyleSheet (css);
    }

    // voce 801: i due pulsanti H e SH, uguali in ogni vista. Non hanno uno stato proprio: un clic chiede il cambio (la
    // stessa strada del menu) e subito tornano a dire quello che e' acceso davvero, finche' setState non dice altro
    class Pair final : public QWidget
    {
    public:
      Pair (QWidget * parent, std::function<void (Choice)> request, std::function<void ()> rightClick)
        : QWidget {parent}
      {
        auto * l = new QHBoxLayout {this};
        l->setContentsMargins (0, 0, 0, 0);
        l->setSpacing (2);
        // l'altezza e' quella della riga in cui stanno (nella Vista 1024 la barra dei secondi e' alta 16 px)
        setSizePolicy (QSizePolicy::Fixed, QSizePolicy::Ignored);
        for (auto c : {Choice::Hound, Choice::SuperHound})
          {
            auto * b = new QPushButton {c == Choice::Hound ? QStringLiteral ("H") : QStringLiteral ("SH"), this};
            b->setObjectName (c == Choice::Hound ? QStringLiteral ("nbmHound") : QStringLiteral ("nbmSuperHound"));
            b->setAccessibleName (name (c));
            b->setCheckable (true);
            b->setFocusPolicy (Qt::NoFocus);   // non toglie il cursore al nominativo DX
            b->setCursor (Qt::PointingHandCursor);
            b->setSizePolicy (QSizePolicy::Minimum, QSizePolicy::Ignored);
            b->setContextMenuPolicy (Qt::CustomContextMenu);
            b->setStyleSheet (css (false, true));
            l->addWidget (b);
            (c == Choice::Hound ? hound_ : superHound_) = b;
            connect (b, &QPushButton::clicked, this, [this, c, request] {
                auto const wanted = current_ == c ? Choice::Off : c;
                apply ();   // il clic ha gia' girato il pulsante: torna a dire il vero anche se il cambio e' rifiutato
                request (wanted);
              });
            connect (b, &QWidget::customContextMenuRequested, this, [rightClick] {rightClick ();});
          }
      }

      QPushButton * hound () const {return hound_;}
      QPushButton * superHound () const {return superHound_;}

      // colour: falso con «colori dei pulsanti» spenti nelle Impostazioni: acceso = bianco col bordo nero spesso
      void setState (Choice current, bool enabled, bool colour)
      {
        current_ = current;
        colour_ = colour;
        for (auto * b : {hound_, superHound_})
          if (b->isEnabledTo (this) != enabled) b->setEnabled (enabled);
        apply ();
      }

    protected:
      // il tasto destro sul pulsante non deve arrivare alla finestra: li' vale per il comando che ha il fuoco (Ricerca, Aggiungi...)
      void mousePressEvent (QMouseEvent * e) override {e->accept ();}

    private:
      static QString css (bool on, bool colour)
      {
        return QStringLiteral ("QPushButton {min-height: 0px; min-width: 0px; padding: 0px 5px; font-weight: 700;%1}")
          .arg (!on ? QString {}
                : colour ? QStringLiteral (" background: #c01818; color: #ffffff; border: 1px solid #ff8080;")
                         : QStringLiteral (" background: #ffffff; color: #000000; border: 2px solid #000000; padding: 0px 4px;"));
      }

      void apply ()
      {
        for (auto * b : {hound_, superHound_})
          {
            bool const on = current_ == (b == hound_ ? Choice::Hound : Choice::SuperHound);
            if (b->isChecked () != on) b->setChecked (on);
            // si tocca solo se cambia: rimettere il foglio di stile costa, sui PC vecchi si vede
            auto const want = css (on, colour_);
            if (b->styleSheet () != want) b->setStyleSheet (want);
          }
      }

      QPushButton * hound_ {nullptr};
      QPushButton * superHound_ {nullptr};
      Choice current_ {Choice::Off};
      bool colour_ {true};
    };
  }
}

#endif

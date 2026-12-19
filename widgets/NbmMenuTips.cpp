// IC8TEM-Claude (16/12, voce 412): fumetti dei menu (vedi NbmMenuTips.hpp)
#include "NbmMenuTips.hpp"

#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QCoreApplication>
#include <QGuiApplication>
#include <QHash>
#include <QHelpEvent>
#include <QMenu>
#include <QScreen>
#include <QTextDocument>
#include <QTextDocumentFragment>
#include <QToolTip>
#include <QVariant>
#include <QWidget>

namespace
{
  bool enabled_ {true};

  // nome e fumetto a confronto: senza &, puntini, maiuscole
  QString bare (QString s)
  {
    // un fumetto in HTML che ripete il nome vale come il nome
    if (Qt::mightBeRichText (s)) s = QTextDocumentFragment::fromHtml (s).toPlainText ();
    s.remove (QLatin1Char {'&'});
    s.remove (QStringLiteral ("..."));
    s.remove (QChar {0x2026});
    return s.trimmed ().toCaseFolded ();
  }

  nbm::MenuTipText const * find (QString const& key)
  {
    static QHash<QString, nbm::MenuTipText const *> index;
    if (index.isEmpty ())
      {
        for (auto const& t : nbm::menuTipTable ()) index.insert (QLatin1String {t.key}, &t);
      }
    return key.isEmpty () ? nullptr : index.value (key, nullptr);
  }

  // la voce della tabella per l'azione: per il suo nome o, se apre un sottomenu, per il nome del sottomenu
  nbm::MenuTipText const * entryFor (QAction const * a)
  {
    if (auto const * t = find (a->objectName ())) return t;
    return a->menu () ? find (a->menu ()->objectName ()) : nullptr;
  }

  QString translated (char const * source)
  {
    return source ? QCoreApplication::translate ("NbmMenuTips", source) : QString {};
  }

  QWidget * visibleTip ()
  {
    for (auto * w : QApplication::topLevelWidgets ())
      if (w->inherits ("QTipLabel") && w->isVisible ()) return w;
    return nullptr;
  }
}

namespace nbm
{
  void setMenuTipsEnabled (bool on) {enabled_ = on;}
  bool menuTipsEnabled () {return enabled_;}

  QString ownMenuTip (QAction const * action)
  {
    if (!action) return {};
    QString const tip = action->toolTip ();
    // senza un fumetto suo QAction::toolTip() restituisce il nome
    return bare (tip) == bare (action->text ()) ? QString {} : tip;
  }

  QString menuTipText (QAction const * action, QMenu const * menu)
  {
    if (!action || action->isSeparator ()) return {};
    auto const * entry = entryFor (action);
    QString text = entry && entry->replaces ? QString {} : ownMenuTip (action);
    if (text.isEmpty () && entry) text = translated (entry->text);
    if (text.isEmpty () && menu)
      {
        // una voce che e' solo un valore (1 giorno, un colore, una frequenza): il fumetto del suo sottomenu
        auto const * parent = entryFor (menu->menuAction ());
        if (parent && parent->values)
          {
            text = ownMenuTip (menu->menuAction ());
            if (text.isEmpty ()) text = translated (parent->text);
          }
      }
    if (!action->isEnabled ())
      {
        // il motivo scritto sull'azione vince su quello della tabella (della voce, o del sottomenu dei valori)
        QString why = action->property ("nbmWhyDisabled").toString ();
        if (why.isEmpty () && entry) why = translated (entry->why);
        if (why.isEmpty () && menu)
          {
            auto const * parent = entryFor (menu->menuAction ());
            if (parent && parent->values) why = translated (parent->why);
          }
        if (!why.isEmpty () && !text.contains (why))
          text = text.isEmpty () ? why : text + QLatin1Char {'\n'} + why;
      }
    return text;
  }

  void applyComboTips (QWidget * root)
  {
    if (!root) return;
    // le righe «@nome:indice» della tabella: il fumetto di una voce di tendina (Qt lo mostra da solo)
    for (auto const& t : menuTipTable ())
      {
        if (t.key[0] != '@') continue;
        QString const key = QString::fromLatin1 (t.key + 1);
        int const colon = key.indexOf (QLatin1Char {':'});
        auto * combo = root->findChild<QComboBox *> (key.left (colon));
        int const i = key.mid (colon + 1).toInt ();
        if (combo && i < combo->count ()) combo->setItemData (i, translated (t.text), Qt::ToolTipRole);
      }
  }

  QPoint menuTipPosition (QRect const& menu, QRect const& entry, QSize const& tip,
                          QRect const& screen, QVector<QRect> const& openMenus)
  {
    int const x = qBound (screen.left (), entry.left (), qMax (screen.left (), screen.right () + 1 - tip.width ()));
    int const y = qBound (screen.top (), entry.top (), qMax (screen.top (), screen.bottom () + 1 - tip.height ()));
    QPoint const candidates[] {
        {menu.right () + 1, y}                  // destra
      , {menu.left () - tip.width (), y}        // sinistra
      , {x, menu.bottom () + 1}                 // sotto
      , {x, menu.top () - tip.height ()}        // sopra
    };
    for (auto const& p : candidates)
      {
        QRect const r {p, tip};
        if (!screen.contains (r)) continue;
        bool covers = r.intersects (menu);
        for (auto const& m : openMenus) covers = covers || r.intersects (m);
        if (!covers) return p;
      }
    // non c'e' posto fuori dai menu (finestra piccola): sopra la voce, per non coprire quella dopo; sotto solo se
    // in cima allo schermo non c'e' posto
    if (entry.top () - tip.height () >= screen.top ()) return {x, entry.top () - tip.height ()};
    return {x, entry.bottom () + 1};
  }

  bool showMenuToolTip (QMenu * menu, QHelpEvent const * help)
  {
    // spenti: tutto come prima della voce 412 (parlano solo i menu che gia' avevano i loro fumetti)
    if (!enabled_ || !menu || !help) return false;
    QPoint const at = help->globalPos ();
    // con un sottomenu aperto, l'evento del puntatore sul menu genitore arriva al sottomenu
    if (!menu->rect ().contains (menu->mapFromGlobal (at)))
      {
        if (auto * other = qobject_cast<QMenu *> (QApplication::widgetAt (at))) menu = other;
      }
    auto * action = menu->actionAt (menu->mapFromGlobal (at));
    QString const text = menuTipText (action, menu);
    if (text.isEmpty ())
      {
        QToolTip::hideText ();
        return true;
      }
    QRect const g = menu->actionGeometry (action);
    // senza animazione: il fumetto va spostato subito, a fianco del menu
    bool const fade = QApplication::isEffectEnabled (Qt::UI_FadeTooltip);
    bool const animate = QApplication::isEffectEnabled (Qt::UI_AnimateTooltip);
    QApplication::setEffectEnabled (Qt::UI_FadeTooltip, false);
    QApplication::setEffectEnabled (Qt::UI_AnimateTooltip, false);
    QToolTip::showText (at, text, menu, g);
    QApplication::setEffectEnabled (Qt::UI_AnimateTooltip, animate);
    QApplication::setEffectEnabled (Qt::UI_FadeTooltip, fade);

    auto * tip = visibleTip ();
    if (!tip) return true;
    QRect const entry {menu->mapToGlobal (g.topLeft ()), g.size ()};
    QVector<QRect> open;
    for (auto * w : QApplication::topLevelWidgets ())
      if (w->isVisible () && qobject_cast<QMenu *> (w)) open << w->geometry ();
    auto * screen = QGuiApplication::screenAt (entry.center ());
    if (!screen) screen = QGuiApplication::primaryScreen ();
    if (screen) tip->move (menuTipPosition (menu->geometry (), entry, tip->size (), screen->availableGeometry (), open));
    return true;
  }
}

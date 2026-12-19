// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (19/12, voce 530, IT9SVJ: «restringere ulteriormente i bottoni, quando si usa il carattere ms shell dig. ma
// in generale dovresti restringere i bottoni in tutte le gui»): misura dei pulsanti e dei campi di una finestra, per le
// foto di prova (NBM_GRAB_BUTTONS) e per la prova QtTest test_nbm_button_height. Dice senza guardare la foto:
//  - quanto e' alto ogni pulsante rispetto al testo (altezza del carattere);
//  - se il pulsante e' piu' stretto di quanto chiede il suo testo (testo troncato);
//  - se e' tagliato dal bordo della finestra o di un contenitore (Filtri, Byp... fuori dalla finestra nella foto).
#pragma once

#include <algorithm>

#include <QAbstractButton>
#include <QAbstractScrollArea>
#include <QAbstractSpinBox>
#include <QComboBox>
#include <QLineEdit>
#include <QPushButton>
#include <QRegion>
#include <QString>
#include <QStringList>
#include <QToolButton>
#include <QVector>
#include <QWidget>

namespace nbm
{
  namespace buttons
  {
    struct Item
    {
      QString kind;     // P = QPushButton, T = QToolButton, E = campo (riga, tendina, numero)
      QString name;     // nome dell'oggetto
      QString text;     // testo del pulsante
      QRect rect;       // posizione nella finestra
      int fontH {0};    // altezza del carattere del widget
      int hintW {0};    // larghezza che chiede (sizeHint)
      bool narrow {false};   // piu' stretto di quanto chiede il testo
      bool clipped {false};  // una parte non si vede (bordo della finestra o del contenitore)
      bool scrolls {false};  // ... ma sta in una zona che scorre (si raggiunge con la barra): non e' un taglio
    };

    // un widget conta se e' visibile nella finestra e ha una misura vera (niente pulsanti interni di tendine e campi)
    inline bool counts (QWidget const * w, QWidget const * root)
    {
      if (!w->isVisibleTo (root) || w->width () <= 0 || w->height () <= 0) return false;
      if (auto const * p = w->parentWidget ())
        if (qobject_cast<QComboBox const *> (p) || qobject_cast<QAbstractSpinBox const *> (p)) return false;
      return qobject_cast<QAbstractButton const *> (w) || qobject_cast<QLineEdit const *> (w)
        || qobject_cast<QComboBox const *> (w) || qobject_cast<QAbstractSpinBox const *> (w);
    }

    inline QVector<Item> collect (QWidget * root)
    {
      QVector<Item> out;
      if (!root) return out;
      for (auto * w : root->findChildren<QWidget *> ())
        {
          if (w->window () != root->window ()) continue;   // finestre figlie aperte (Display MS, dialoghi): non qui
          if (!counts (w, root)) continue;
          // caselle e pallini (QCheckBox, QRadioButton) non sono pulsanti con il bordo: si contano solo per i tagli
          bool const plain = qobject_cast<QAbstractButton *> (w) && !qobject_cast<QPushButton *> (w)
            && !qobject_cast<QToolButton *> (w);
          if (plain) continue;
          Item it;
          it.kind = qobject_cast<QPushButton *> (w) ? QStringLiteral ("P")
            : qobject_cast<QToolButton *> (w) ? QStringLiteral ("T") : QStringLiteral ("E");
          it.name = w->objectName ();
          if (auto * b = qobject_cast<QAbstractButton *> (w)) it.text = b->text ().simplified ();
          it.rect = QRect {w->mapTo (root, QPoint {0, 0}), w->size ()};
          it.fontH = w->fontMetrics ().height ();
          it.hintW = w->sizeHint ().width ();
          // testo troncato: solo per i pulsanti con un testo (i campi scorrono, le tendine si aprono)
          it.narrow = it.kind != QLatin1String ("E") && !it.text.isEmpty () && w->width () + 1 < it.hintW;
          // tagliato: la parte visibile e' piu' piccola del widget (la finestra o un contenitore lo coprono)
          if (w->isVisible ())
            {
              auto const vis = w->visibleRegion ().boundingRect ();
              it.clipped = vis.width () < w->width () - 1 || vis.height () < w->height () - 1;
              for (auto * p = w->parentWidget (); it.clipped && p && p != root; p = p->parentWidget ())
                if (auto * area = qobject_cast<QAbstractScrollArea *> (p->parentWidget ()))
                  if (area->viewport () == p) {it.scrolls = true; it.clipped = false;}
            }
          out << it;
        }
      return out;
    }

    inline int median (QVector<int> v)
    {
      if (v.isEmpty ()) return 0;
      std::sort (v.begin (), v.end ());
      return v[v.size () / 2];
    }

    // spazio orizzontale fra ogni pulsante e il primo pulsante alla sua destra sulla stessa riga (mediana)
    inline int medianGap (QVector<Item> const& items)
    {
      QVector<int> gaps;
      for (auto const& a : items)
        {
          if (a.kind == QLatin1String ("E")) continue;
          int best = -1;
          for (auto const& b : items)
            {
              if (&a == &b || b.kind == QLatin1String ("E")) continue;
              if (b.rect.left () <= a.rect.right ()) continue;
              if (b.rect.top () > a.rect.center ().y () || b.rect.bottom () < a.rect.center ().y ()) continue;
              int const g = b.rect.left () - a.rect.right () - 1;
              if (g <= 24 && (best < 0 || g < best)) best = g;
            }
          if (best >= 0) gaps << best;
        }
      return median (gaps);
    }

    // testo per il file <foto>.pulsanti.txt: riassunto in testa, poi una riga per widget
    inline QStringList report (QWidget * root)
    {
      auto const items = collect (root);
      QStringList lines;
      QVector<int> hp, ht, he, margin;
      int narrow = 0, clipped = 0, scrolls = 0;
      for (auto const& it : items)
        {
          (it.kind == QLatin1String ("P") ? hp : it.kind == QLatin1String ("T") ? ht : he) << it.rect.height ();
          if (it.kind != QLatin1String ("E")) margin << it.rect.height () - it.fontH;
          if (it.narrow) ++narrow;
          if (it.clipped) ++clipped;
          if (it.scrolls) ++scrolls;
        }
      auto range = [] (QVector<int> v) {
          if (v.isEmpty ()) return QStringLiteral ("-");
          std::sort (v.begin (), v.end ());
          return QStringLiteral ("%1/%2/%3").arg (v.first ()).arg (v[v.size () / 2]).arg (v.last ());
        };
      lines << QStringLiteral ("finestra %1x%2, carattere %3 %4 pt (%5 px)")
        .arg (root->width ()).arg (root->height ()).arg (root->font ().family ())
        .arg (root->font ().pointSizeF ()).arg (root->fontMetrics ().height ());
      lines << QStringLiteral ("pulsanti %1, altezza min/mediana/max %2; pulsanti-menu %3 alti %4; campi %5 alti %6")
        .arg (hp.size ()).arg (range (hp)).arg (ht.size ()).arg (range (ht)).arg (he.size ()).arg (range (he));
      lines << QStringLiteral ("margine sopra+sotto il testo (altezza - carattere) min/mediana/max %1; spazio fra pulsanti (mediana) %2 px")
        .arg (range (margin)).arg (medianGap (items));
      lines << QStringLiteral ("testo troncato %1, tagliati dal bordo %2, in una zona che scorre %3").arg (narrow).arg (clipped).arg (scrolls);
      for (auto const& it : items)
        lines << QStringLiteral ("%1 %2x%3 @%4,%5 car %6 chiede %7%8%9%10 %11 «%12»")
          .arg (it.kind).arg (it.rect.width ()).arg (it.rect.height ()).arg (it.rect.x ()).arg (it.rect.y ())
          .arg (it.fontH).arg (it.hintW)
          .arg (it.narrow ? QStringLiteral (" TRONCATO") : QString {})
          .arg (it.clipped ? QStringLiteral (" TAGLIATO") : QString {})
          .arg (it.scrolls ? QStringLiteral (" SCORRE") : QString {})
          .arg (it.name).arg (it.text);
      return lines;
    }
  }
}

// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef NBM_IQ_CONTROLS_ROW_HPP
#define NBM_IQ_CONTROLS_ROW_HPP
// IC8TEM-Claude (29/12, voce 813, IC8TEM: «Sì, preparale»): guadagno, attenuatore, AGC e antenna del ricevitore aperto, una
// tendina per ogni regolazione che dichiara (nbm::IqControl). Nella finestra di NBMODES e nel popup di MAP65 e QMAP.
#include <QAbstractItemView>
#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QString>
#include <QStringList>
#include <QVector>
#include <QWidget>
#include <functional>
#include <utility>
#include "widgets/NbmPopupOnlyCombo.hpp"

namespace nbm
{
  class IqControlsRow final : public QWidget
  {
  public:
    struct Item {QString id, label; QStringList options; int current;};
    using Chosen = std::function<void (QString const& id, int option, QString const& text)>;

    explicit IqControlsRow (Chosen chosen, QWidget * parent = nullptr)
      : QWidget {parent}
      , chosen_ {std::move (chosen)}
      , row_ {new QHBoxLayout {this}}
    {
      row_->setContentsMargins (0, 0, 0, 0);
      hide ();
    }

    // le tendine si rifanno solo se cambia l'elenco, non a ogni valore: una aperta sparirebbe sotto il mouse
    void set (QVector<Item> const& items)
    {
      QStringList shape;
      for (auto const& i : items) shape << i.id << i.label << QString::number (i.options.size ()) << i.options;
      if (shape != shape_)
        {
          shape_ = shape;
          combos_.clear ();
          while (auto * item = row_->takeAt (0))
            {
              if (item->widget ())
                {
                  item->widget ()->hide ();
                  item->widget ()->deleteLater ();
                }
              delete item;
            }
          for (auto const& i : items)
            {
              auto * c = new QComboBox;
              c->setObjectName (QStringLiteral ("nbmControl_") + i.id);
              c->addItems (i.options);
              c->setSizeAdjustPolicy (QComboBox::AdjustToContents);
              new PopupOnlyCombo {c};
              row_->addWidget (new QLabel {i.label});
              row_->addWidget (c);
              row_->addSpacing (8);
              auto const id = i.id;
              connect (c, QOverload<int>::of (&QComboBox::activated), this, [this, c, id] (int option) {
                  chosen_ (id, option, c->itemText (option));
                });
              combos_ << c;
            }
          row_->addStretch (1);
        }
      for (int i = 0; i < items.size (); ++i)
        if (!combos_[i]->view ()->isVisible ()) combos_[i]->setCurrentIndex (items[i].current);
      setVisible (!items.isEmpty ());
    }

  private:
    Chosen chosen_;
    QHBoxLayout * row_;
    QVector<QComboBox *> combos_;
    QStringList shape_;
  };
}

#endif

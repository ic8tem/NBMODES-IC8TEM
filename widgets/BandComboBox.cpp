#include "BandComboBox.hpp"

#include <QAbstractItemView>
#include <QStyledItemDelegate>
#include <QScrollBar>
#include <QDebug>
#include "models/FrequencyList.hpp"

namespace
{
  class ListLook final : public QStyledItemDelegate
  {
  public:
    ListLook (QString const& font, Qt::Alignment align, QObject * parent)
      : QStyledItemDelegate {parent}
      , align_ {align}
    {
      own_ = !font.isEmpty () && font_.fromString (font);
      // un valore scritto a mano nel .ini non deve dare un elenco illeggibile o piu' alto dello schermo
      if (own_ && font_.pointSizeF () > 0) font_.setPointSizeF (qBound (6., font_.pointSizeF (), 28.));
    }

  protected:
    void initStyleOption (QStyleOptionViewItem * option, QModelIndex const& index) const override
    {
      QStyledItemDelegate::initStyleOption (option, index);
      if (own_)
        {
          option->font = font_;
          option->fontMetrics = QFontMetrics {font_};
        }
      option->displayAlignment = align_ | Qt::AlignVCenter;
      // a sinistra le righe senza l'asterisco lasciano il suo posto: i numeri partono tutti dallo stesso punto
      QString const star = QStringLiteral ("\u2055 ");
      if (align_ == Qt::AlignLeft && !option->text.startsWith (star))
        {
          int const space = qMax (1, option->fontMetrics.horizontalAdvance (QLatin1Char (' ')));
          option->text.prepend (QString {qRound (double (option->fontMetrics.horizontalAdvance (star)) / space), QLatin1Char (' ')});
        }
    }

  private:
    QFont font_;
    Qt::Alignment align_;
    bool own_ {false};
  };
}

BandComboBox::BandComboBox (QWidget * parent)
  : QComboBox {parent}
{
}

void BandComboBox::setListLook (QString const& font, QString const& align)
{
  // setItemDelegate della vista e non della tendina, che cancellerebbe quello di prima: serve per tornare all'aspetto di serie
  if (!plain_ && (!look_ || view ()->itemDelegate () != look_)) plain_ = view ()->itemDelegate ();
  bool const standard = font.isEmpty () && align != QLatin1String ("left") && align != QLatin1String ("center");
  auto * const before = look_.data ();
  if (standard)
    {
      look_ = nullptr;
      if (before) view ()->setItemDelegate (plain_ ? plain_.data () : new QStyledItemDelegate {this});
    }
  else
    {
      look_ = new ListLook {font, align == QLatin1String ("left") ? Qt::AlignLeft : align == QLatin1String ("center") ? Qt::AlignHCenter : Qt::AlignRight, this};
      view ()->setItemDelegate (look_);
    }
  if (before) before->deleteLater ();
}

// Fix up broken QComboBox item view rendering which doesn't allow for
// a vertical scroll bar in width calculations and ends up eliding the
// item text.
void BandComboBox::showPopup ()
{
  auto minimum_width = view ()->sizeHintForColumn (FrequencyList_v2_101::frequency_mhz_column);
  if (count () > maxVisibleItems ())
    {
      // for some as yet unknown reason, in FT8 mode the scrollbar
      // width is oversize on the first call here
      minimum_width += view ()->verticalScrollBar ()->width ();
    }
  view ()->setMinimumWidth (minimum_width);
  QComboBox::showPopup ();
}

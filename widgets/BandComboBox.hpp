#ifndef BAND_COMBO_BOX_HPP__
#define BAND_COMBO_BOX_HPP__

#include <QComboBox>
#include <QPointer>

class QAbstractItemDelegate;

class BandComboBox
  : public QComboBox
{
public:
  explicit BandComboBox (QWidget * = nullptr);

private:
  void showPopup () override;

  // IC8TEM-Claude (30/12, voce 854, IZ7NLJ: «permettere di modificare il carattere dell'elenco delle frequenze o allinearlo
  // diversamente dall'allineamento a destra»): carattere (QFont::toString; vuoto = quello del programma) e allineamento
  // («right» di serie, «left», «center») dell'elenco che si apre. La casella chiusa resta com'e'
  void setListLook (QString const& font, QString const& align);

private:
  QPointer<QAbstractItemDelegate> plain_;   // chi disegna le righe di serie
  QPointer<QAbstractItemDelegate> look_;
};

#endif

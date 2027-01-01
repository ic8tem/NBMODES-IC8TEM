// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (1/1/2027, voce 941): elenco dei QSO non inviati, aperto dalla finestra Log. Non manda niente da solo: solo «Send
// again», sui QSO scelti. Un QSO resta nell'elenco finche' il servizio non lo accetta.
#ifndef NBM_NOT_SENT_WINDOW_HPP
#define NBM_NOT_SENT_WINDOW_HPP

#include <QDialog>
#include <functional>

#include "widgets/NbmNotSent.hpp"

class QLabel;
class QPushButton;
class QTableWidget;

namespace nbm
{
  class NotSentWindow final : public QDialog
  {
    Q_OBJECT
  public:
    using Entries = QList<notsent::Entry>;
    struct Hooks
    {
      std::function<Entries ()> load;
      std::function<QSet<QString> ()> queued;                 // gia' rimandati, aspettano in coda (notsent::key)
      std::function<QStringList (Entries const&)> resend;     // torna i servizi spenti, dove non e' andato niente
      std::function<void (Entries const&)> remove;
    };
    explicit NotSentWindow (Hooks hooks, QWidget * parent = nullptr);
    void refresh ();

  private:
    Entries selected () const;
    Hooks hooks_;
    Entries entries_;
    QTableWidget * table_;
    QLabel * note_;
    QPushButton * send_;
    QPushButton * remove_;
  };
}

#endif

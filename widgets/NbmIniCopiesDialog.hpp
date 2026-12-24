// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (23/12, voce 739, IC8TEM: «Sì, ultimi 7 giorni»): File › «Impostazioni dei giorni scorsi…». Elenco delle copie
// giornaliere (regole in NbmIniBackup.hpp); la scelta si applica al prossimo avvio. Accettata = chiudere NBMODES adesso.
#ifndef NBM_INI_COPIES_DIALOG_HPP
#define NBM_INI_COPIES_DIALOG_HPP

#include <QDialog>
#include <QString>

class QLabel;
class QPushButton;
class QTreeWidget;

namespace nbm
{
  class IniCopiesDialog final : public QDialog
  {
    Q_OBJECT
  public:
    explicit IniCopiesDialog (QString const& ini, QWidget * parent = nullptr);

    // scrive la copia scelta da rimettere, senza domande (il pulsante le fa prima)
    bool request ();

  private:
    void fill ();
    void refresh ();
    void restore ();

    QString ini_;
    QLabel * pending_;
    QTreeWidget * list_;
    QPushButton * restore_;
    QPushButton * cancel_;
  };
}

#endif

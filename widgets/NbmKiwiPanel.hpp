// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (29/12, voce 832, IC8TEM: «come si fa? a me serve per gli sdr online»): righe in piu' della finestra
// «Sorgente SDR in ricezione» quando la sorgente e' un KiwiSDR: ricevitori usati e preferiti, elenco pubblico nel browser
// dell'operatore, indirizzo capito o no. Prova: tests/unit/common/test_nbm_kiwi_panel.cpp
#ifndef NBM_KIWI_PANEL_HPP
#define NBM_KIWI_PANEL_HPP

#include "Audio/NbmKiwiList.hpp"

#include <QStringList>
#include <QWidget>

class QComboBox;
class QLabel;
class QLineEdit;
class QToolButton;

namespace nbm
{
  class KiwiPanel final : public QWidget
  {
    Q_OBJECT

  public:
    // address: il campo «File o DLL» della finestra, letto e riempito da qui
    KiwiPanel (QLineEdit * address, QStringList const& stored, QWidget * parent = nullptr);
    // con l'OK: il ricevitore scritto passa fra gli usati, e nel campo resta l'indirizzo senza la parte della pagina
    QStringList accept ();
    static QString addressTitle ();

  private:
    void refresh ();

    QLineEdit * address_;
    QList<kiwilist::Entry> list_;
    QComboBox * known_;
    QToolButton * favorite_;
    QToolButton * remove_;
    QLabel * state_;
  };
}

#endif

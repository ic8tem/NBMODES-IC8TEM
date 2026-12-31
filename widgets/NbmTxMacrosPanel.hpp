// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (16/12, voce 427, bozzetto docs/bozzetti/voce-427-macro-mshv-approvato.html approvato alla lettera il
// 15/12): la parte alta della scheda Macro delle Impostazioni, come la scheda Macros di MSHV. Unita' di distanza,
// regione, tipo di attivita' e scambi sono le stesse impostazioni di Generale e Avanzate: Configuration le tiene in
// passo nei due sensi (set...() da fuori, segnali ...Chosen solo per i clic dell'operatore).
#ifndef NBM_TX_MACROS_PANEL_HPP
#define NBM_TX_MACROS_PANEL_HPP

#include <QMap>
#include <QStringList>
#include <QWidget>

class QSettings;
class QRadioButton;
class QLineEdit;
class QSpinBox;
class QComboBox;
class QLabel;
class QGroupBox;

class NbmTxMacrosPanel final : public QWidget
{
  Q_OBJECT

public:
  explicit NbmTxMacrosPanel (QWidget * parent = nullptr);

  // region 0..2 = Regione 1..3, -1 = tutte (resta quella delle macro); activity come SpecialOperatingActivity
  void load (QSettings * settings, int region, int activity, QString const& fdExchange, QString const& ruExchange,
             bool miles);
  void save (QSettings * settings);

  void setMyStation (QString const& call, QString const& grid);
  void setRegion (int region);
  void setActivity (int activity);
  void setExchanges (QString const& fdExchange, QString const& ruExchange);
  void setMiles (bool miles);

  Q_SIGNAL void regionChosen (int region);
  Q_SIGNAL void activityChosen (int activity);
  Q_SIGNAL void exchangesEdited (QString const& fdExchange, QString const& ruExchange);
  Q_SIGNAL void milesChosen (bool miles);

protected:
  bool event (QEvent *) override;

private:
  int region () const;
  int kind () const;
  QStringList texts (QLineEdit * const (&edits)[7]) const;
  void setTexts (QLineEdit * const (&edits)[7], QStringList const& t);
  void fillA ();
  void fillB ();
  void storeB ();        // le righe della colonna B nella mappa dell'attivita' mostrata
  void showB (int activity);
  void refresh ();       // anteprime e avvisi
  void onExchanges (bool fromUser);   // scambio Field Day o Roundup cambiato

  QSettings * settings_ {nullptr};
  QString myCall_;
  QString myGrid_;
  QString fd_;
  QString ru_;
  int activity_ {0};
  QMap<int, QStringList> b_;   // macro della colonna B per attivita' (solo quelle aperte)

  QRadioButton * km_;
  QRadioButton * mi_;
  QRadioButton * region_[3];
  QRadioButton * kind_[3];
  QLineEdit * rsq_;
  QSpinBox * serial_;
  QString qrg_;
  int serialLoaded_ {1};
  QComboBox * activityBox_;
  QLineEdit * fdEdit_;
  QLineEdit * ruEdit_;
  QGroupBox * boxB_;
  QLineEdit * a_[7];
  QLineEdit * bEdit_[7];
  QLabel * aView_[7];
  QLabel * bView_[7];
  QLabel * warnB_;
  QLabel * noteB_;
};

#endif

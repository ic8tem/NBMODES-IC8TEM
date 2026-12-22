// -*- Mode: C++ -*-
#ifndef LogQSO_H_
#define LogQSO_H_

#include <QDialog>

#include <QString>
#include <QScopedPointer>
#include <QDateTime>

#include "HelpTextWindow.hpp"
#include "QsoLogData.hpp"
#include "Radio.hpp"

namespace Ui {
  class LogQSO;
}

class QSettings;
class Configuration;
class QByteArray;
class LogBook;

class LogQSO : public QDialog
{
  Q_OBJECT

public:
  explicit LogQSO(QString const& programTitle, QSettings *, Configuration const *, LogBook *, QWidget *parent = 0);
  ~LogQSO();
  void initLogQSO(QsoLogData const&);
  // voce 585: il programma si chiude, accept () registra senza finestre di avviso
  void setAtClose (bool on) {m_atClose = on;}
  void acceptAtClose ();   // come OK sulla finestra aperta, con quello che l'operatore ci ha gia' scritto

public slots:
  void accept();

signals:
  void nbmProblem (QString const& title, QString const& text);   // voce 698: da far sapere, senza aspettare un OK
  void acceptQSO (QDateTime const& QSO_date_off, QString const& call, QString const& grid
                  , Radio::Frequency dial_freq, QString const& mode
                  , QString const& rpt_sent, QString const& rpt_received
                  , QString const& tx_power, QString const& comments
                  , QString const& name, QDateTime const& QSO_date_on,  QString const& operator_call
                  , QString const& my_call, QString const& my_grid
                  , QString const& exchange_sent, QString const& exchange_rcvd
                  , QString const& propmode, QString const& satellite
                  , QString const& sat_mode
                  , QString const& freqRx, QByteArray const& ADIF);

protected:
  void hideEvent (QHideEvent *);

private:
  void loadSettings ();
  void storeSettings () const;
  void propModeChanged ();
  void commentsChanged(const QString& text);
  void on_addButton_clicked ();

  QScopedPointer<Ui::LogQSO> ui;
  QSettings * m_settings;
  Configuration const * m_config;
  LogBook * m_log;
  QString m_txPower;
  QString m_comments;
  QString m_comments_temp = "";
  QsoLogData m_data;
  QString m_freqRx;
  bool m_atClose {false};   // voce 585
  bool m_accepting {false}; // voce 585: accept () in corso, magari fermo su un suo avviso
  // IC8TEM-Claude (5/12, V9): valori di propagazione, satellite e frequenza RX prima del
  // riempimento automatico di un QSO crossband: rimessi alla chiusura, cosi' i QSO normali
  // successivi (e le impostazioni salvate) non ereditano SAT/QO-100/FREQ_RX
  bool m_xbFilled {false};
  void restoreCrossbandFields ();   // voce 300 (revisione 11/12)
  int m_xbProp {-1};
  int m_xbSat {-1};
  int m_xbSatMode {-1};   // voce 660
  QString m_xbFreqRxText;
  QString m_xbFreqRx;
};

#endif // LogQSO_H

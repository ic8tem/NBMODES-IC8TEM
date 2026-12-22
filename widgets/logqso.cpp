#include "logqso.h"

#include <QLocale>
#include <QString>
#include <QSettings>
#include <QStringList>
#include <QDir>
#include <QTimer>
#include <QPushButton>
#include <QScopedValueRollback>
#include <QRegularExpression>   // IC8TEM-Claude (4/12, da JTDX): distanza nel commento

#include "HelpTextWindow.hpp"
#include "logbook/logbook.h"
#include "MessageBox.hpp"
#include "Configuration.hpp"
#include "models/Bands.hpp"
#include "models/CabrilloLog.hpp"
#include "validators/MaidenheadLocatorValidator.hpp"
#include "qt_helpers.hpp"
#include "PerformanceTrace.hpp"
#include "Logger.hpp"
#include "NbmHunt.hpp"   // IC8TEM-Claude (4/12, da JTDX): nbm::gridDistanceKm per la distanza nel commento
#include "NbmSatMode.hpp"   // IC8TEM-Claude (22/12, voce 660, IV3DXW): SAT_MODE dalle due frequenze del QSO

#include "ui_logqso.h"
#include "moc_logqso.cpp"

namespace
{
  auto const sat_file_name = "sat.dat";
  struct PropMode
  {
    char const * id_;
    char const * name_;
  };
  constexpr PropMode prop_modes[] =
    {
     {"", ""}
     , {"AS", QT_TRANSLATE_NOOP ("LogQSO", "Aircraft scatter")}
     , {"AUE", QT_TRANSLATE_NOOP ("LogQSO", "Aurora-E")}
     , {"AUR", QT_TRANSLATE_NOOP ("LogQSO", "Aurora")}
     , {"BS", QT_TRANSLATE_NOOP ("LogQSO", "Back scatter")}
     , {"ECH", QT_TRANSLATE_NOOP ("LogQSO", "Echolink")}
     , {"EME", QT_TRANSLATE_NOOP ("LogQSO", "Earth-moon-earth")}
     , {"ES", QT_TRANSLATE_NOOP ("LogQSO", "Sporadic E")}
     , {"F2", QT_TRANSLATE_NOOP ("LogQSO", "F2 Reflection")}
     , {"FAI", QT_TRANSLATE_NOOP ("LogQSO", "Field aligned irregularities")}
     , {"INTERNET", QT_TRANSLATE_NOOP ("LogQSO", "Internet-assisted")}
     , {"ION", QT_TRANSLATE_NOOP ("LogQSO", "Ionoscatter")}
     , {"IRL", QT_TRANSLATE_NOOP ("LogQSO", "IRLP")}
     , {"MS", QT_TRANSLATE_NOOP ("LogQSO", "Meteor scatter")}
     , {"RPT", QT_TRANSLATE_NOOP ("LogQSO", "Non-satellite repeater or transponder")}
     , {"RS", QT_TRANSLATE_NOOP ("LogQSO", "Rain scatter")}
     , {"SAT", QT_TRANSLATE_NOOP ("LogQSO", "Satellite")}
     , {"TEP", QT_TRANSLATE_NOOP ("LogQSO", "Trans-equatorial")}
     , {"TR", QT_TRANSLATE_NOOP ("LogQSO", "Tropospheric ducting")}
    };
  struct SatMode
  {
    char const * id_;
    char const * name_;
  };
  constexpr SatMode sat_modes[] =
    {
      {"", ""}
      , {"A", QT_TRANSLATE_NOOP ("LogQSO", "A")}
      , {"B", QT_TRANSLATE_NOOP ("LogQSO", "B")}
      , {"BS", QT_TRANSLATE_NOOP ("LogQSO", "BS")}
      , {"JA", QT_TRANSLATE_NOOP ("LogQSO", "JA")}
      , {"JD", QT_TRANSLATE_NOOP ("LogQSO", "JD")}
      , {"K", QT_TRANSLATE_NOOP ("LogQSO", "K")}
      , {"KA", QT_TRANSLATE_NOOP ("LogQSO", "KA")}
      , {"KT", QT_TRANSLATE_NOOP ("LogQSO", "KT")}
      , {"L", QT_TRANSLATE_NOOP ("LogQSO", "L")}
      , {"LS", QT_TRANSLATE_NOOP ("LogQSO", "LS")}
      , {"LU", QT_TRANSLATE_NOOP ("LogQSO", "LU")}
      , {"LX", QT_TRANSLATE_NOOP ("LogQSO", "LX")}
      , {"S", QT_TRANSLATE_NOOP ("LogQSO", "S")}
      , {"SX", QT_TRANSLATE_NOOP ("LogQSO", "SX")}
      , {"T", QT_TRANSLATE_NOOP ("LogQSO", "T")}
      , {"US", QT_TRANSLATE_NOOP ("LogQSO", "US")}
      , {"UV", QT_TRANSLATE_NOOP ("LogQSO", "UV")}
      , {"VS", QT_TRANSLATE_NOOP ("LogQSO", "VS")}
      , {"VU", QT_TRANSLATE_NOOP ("LogQSO", "VU")}
    };
}

LogQSO::LogQSO(QString const& programTitle, QSettings * settings
               , Configuration const * config, LogBook * log, QWidget *parent)
  : QDialog {parent, Qt::WindowTitleHint | Qt::WindowSystemMenuHint}
  , ui(new Ui::LogQSO)
  , m_settings (settings)
  , m_config {config}
  , m_log {log}
{
  PerformanceTrace::Phase construction {"logqso.construct"};
  ui->setupUi(this);
  setWindowTitle(programTitle + " - Log QSO");
  ui->comboBoxSatellite->addItem ("", "");
  auto const& sat_file_location = writable_override_or_installed_file_path (m_config->writeable_data_dir (),
                                                                           m_config->data_dir (), sat_file_name);
  QFile file {sat_file_location};
  QStringList wordList;
  QTextStream stream(&file);
  if(file.open (QIODevice::ReadOnly | QIODevice::Text)) {
      while (!stream.atEnd()) {
          QString line = stream.readLine();
          wordList = line.split('|');
          ui->comboBoxSatellite->addItem (wordList[1], wordList[0]);
      }
      stream.flush();
      file.close();
  }
  for (auto const& prop_mode : prop_modes)
    {
      ui->comboBoxPropMode->addItem (prop_mode.name_, prop_mode.id_);
    }
  for (auto const& sat_mode : sat_modes)
    {
      ui->comboBoxSatMode->addItem (sat_mode.name_, sat_mode.id_);
    }
  loadSettings ();
  connect (ui->comboBoxPropMode, &QComboBox::currentTextChanged, this, &LogQSO::propModeChanged);
  connect (ui->comments, &QComboBox::currentTextChanged, this, &LogQSO::commentsChanged);
  connect (ui->addButton, &QPushButton::clicked, this, &LogQSO::on_addButton_clicked);
  auto date_time_format = QLocale {}.dateFormat (QLocale::ShortFormat) + " hh:mm:ss";
  ui->start_date_time->setDisplayFormat (date_time_format);
  ui->end_date_time->setDisplayFormat (date_time_format);
  ui->grid->setValidator (new MaidenheadLocatorValidator {this});
}

LogQSO::~LogQSO ()
{
}

void LogQSO::loadSettings ()
{
  m_settings->beginGroup ("LogQSO");
  restoreGeometry (m_settings->value ("geometry", saveGeometry ()).toByteArray ());
  ui->cbTxPower->setChecked (m_settings->value ("SaveTxPower", false).toBool ());
  ui->cbComments->setChecked (m_settings->value ("SaveComments", false).toBool ());
  ui->cbPropMode->setChecked (m_settings->value ("SavePropMode", false).toBool ());
  ui->cbSatellite->setChecked (m_settings->value ("SaveSatellite", false).toBool ());
  ui->cbSatMode->setChecked (m_settings->value ("SaveSatMode", false).toBool ());
  m_comments = m_settings->value ("LogComments", "").toString();
  m_txPower = m_settings->value ("TxPower", "").toString ();

  int prop_index {0};
  if (ui->cbPropMode->isChecked ())
    {
      prop_index = ui->comboBoxPropMode->findData (m_settings->value ("PropMode", "").toString());
    }
  ui->comboBoxPropMode->setCurrentIndex (prop_index);
  int sat_mode_index {0};
  if (ui->cbSatMode->isChecked ())
    {
      sat_mode_index = ui->comboBoxSatMode->findData (m_settings->value ("SatMode", "").toString());
    }
  ui->comboBoxSatMode->setCurrentIndex (sat_mode_index);
  int satellite {0};
  if (ui->cbSatellite->isChecked ())
    {
      satellite = ui->comboBoxSatellite->findData (m_settings->value ("Satellite", "").toString());
    }
  ui->comboBoxSatellite->setCurrentIndex (satellite);
  if (m_settings->value ("PropMode", "") != "SAT")
  {
      ui->cbSatellite->setDisabled(true);
      ui->comboBoxSatellite->setDisabled(true);
      ui->cbSatMode->setDisabled(true);
      ui->comboBoxSatMode->setDisabled(true);
  }
  m_freqRx = m_settings->value ("FreqRx", "").toString ();
  ui->cbFreqRx->setChecked (m_settings->value ("SaveFreqRx", false).toBool ());

  QString comments_location;  // load the content of comments.txt file to the comments combo box
  comments_location = writable_override_or_installed_file_path (m_config->writeable_data_dir (),
                                                               m_config->data_dir (), "comments.txt");
  QFile file2 {comments_location};
  QTextStream stream2(&file2);
  if(file2.open (QIODevice::ReadOnly | QIODevice::Text)) {
      while (!stream2.atEnd()) {
          QString line = stream2.readLine();
          ui->comments->addItem (line);
      }
      stream2.flush();
      file2.close();
  } else {
      ui->comments->addItem ("");
  }
  if (ui->cbComments->isChecked ()) ui->comments->setItemText(ui->comments->currentIndex(), m_comments);

  m_settings->endGroup ();
}

void LogQSO::storeSettings () const
{
  m_settings->beginGroup ("LogQSO");
  m_settings->setValue ("geometry", saveGeometry ());
  m_settings->setValue ("SaveTxPower", ui->cbTxPower->isChecked ());
  m_settings->setValue ("SaveComments", ui->cbComments->isChecked ());
  m_settings->setValue ("SavePropMode", ui->cbPropMode->isChecked ());
  m_settings->setValue ("SaveSatellite", ui->cbSatellite->isChecked ());
  m_settings->setValue ("SaveSatMode", ui->cbSatMode->isChecked ());
  m_settings->setValue ("SaveFreqRx", ui->cbFreqRx->isChecked ());
  m_settings->setValue ("TxPower", m_txPower);
  if (ui->cbComments->isChecked ()) {
    m_settings->setValue ("LogComments", m_comments);
  } else {
    m_settings->setValue ("LogComments", "");
  }
  m_settings->setValue ("PropMode", ui->comboBoxPropMode->currentData ());
  m_settings->setValue ("Satellite", ui->comboBoxSatellite->currentData ());
  m_settings->setValue ("SatMode", ui->comboBoxSatMode->currentData ());
  m_settings->setValue ("FreqRx", m_freqRx);
  m_settings->endGroup ();
}

void LogQSO::initLogQSO(QsoLogData const& data)
{

  if (!isHidden ())
    {
      if (isMinimized ()) showNormal ();
      raise ();
      activateWindow ();
      return;
    }
  // IC8TEM-Claude (11/12, voce 300, revisione): con la registrazione senza finestra (registrazione all'RR73,
  // log automatico) la finestra e' gia' nascosta e hideEvent non arriva: SAT, QO-100 e FREQ_RX del QSO
  // satellite di prima restavano nel QSO successivo (es. 20 m) se le caselle «salva» erano spuntate
  restoreCrossbandFields ();
  m_data = data;
  auto const& hisCall = data.call;
  auto const& hisGrid = data.grid;
  auto mode = data.mode;
  auto const& rptSent = data.rptSent;
  auto const& rptRcvd = data.rptRcvd;
  QPushButton* okBtn = ui->buttonBox->button(QDialogButtonBox::Ok);
  okBtn->setAutoDefault(true);
  okBtn->setDefault(true);
  okBtn->setFocus();
  QPushButton* caBtn = ui->buttonBox->button(QDialogButtonBox::Cancel);
  caBtn->setAutoDefault(false);
  caBtn->setDefault(false);

  ui->call->setText (hisCall);
  if (m_config->log4digitGrids()) {
    ui->grid->setText (hisGrid.left(4));
  } else {
    ui->grid->setText (hisGrid);
  }
  if (hisGrid == "" && m_config->ZZ00()) ui->grid->setText("ZZ00");
  ui->name->clear ();
  if (ui->cbTxPower->isChecked ())
    {
      ui->txPower->setText (m_txPower);
    }
  else
    {
      ui->txPower->clear ();
    }
  if (ui->cbFreqRx->isChecked ())
    {
      ui->freqRx->setText (m_freqRx);
    }
  else
    {
      ui->freqRx->clear ();
    }
  if (ui->cbComments->isChecked ())
    {
      ui->comments->setItemText(ui->comments->currentIndex(), m_comments);
    }
  else
    {
      ui->comments->setCurrentIndex(0);
      ui->comments->setItemText(ui->comments->currentIndex(), "");
    }
  if (m_config->report_in_comments()) {
    auto t=mode;
    if(rptSent!="") t+="  Sent: " + rptSent;
    if(rptRcvd!="") t+="  Rcvd: " + rptRcvd;
    ui->comments->setCurrentIndex(0);
    ui->comments->setItemText(ui->comments->currentIndex(), t);
  }
  if(data.noSuffix and mode.mid(0,3)=="JT9") mode="JT9";
  if(m_config->log_as_RTTY() and mode.mid(0,3)=="JT9") mode="RTTY";
  ui->mode->setText(mode);
  ui->sent->setText(rptSent);
  ui->rcvd->setText(rptRcvd);
  ui->start_date_time->setDateTime (data.dateTimeOn);
  ui->end_date_time->setDateTime (data.dateTimeOff);
  ui->band->setText (m_config->bands ()->find (data.dialFreq));
  // IC8TEM-Claude (16/12, voce 443, IC8TEM: «Tutte e tre», idea dal WSJT-X QO-100 di PA1HD): la frequenza di TX
  // (il FREQ del log: dial + audio TX, la salita per i satelliti) si vede accanto a quella RX. Sola lettura: si
  // cambia solo dalla radio, il log ADIF non cambia
  ui->freqTx->setText (data.dialFreq ? QString::number (data.dialFreq / 1.e6, 'f', 6) : QString {});
  ui->loggedOperator->setText(data.operatorCall);
  ui->exchSent->setText (data.xSent);
  ui->exchRcvd->setText (data.xRcvd);
  if (!ui->cbPropMode->isChecked ())
    {
      ui->comboBoxPropMode->setCurrentIndex (-1);
    }
  if (!ui->cbSatellite->isChecked ())
    {
      ui->comboBoxSatellite->setCurrentIndex (-1);
      ui->comboBoxSatMode->setCurrentIndex (-1);
    }
  // IC8TEM-Claude (5/12, V9): QSO con la coppia crossband: frequenza di ricezione (discesa) e,
  // per i satelliti, propagazione SAT e nome del satellite gia' compilati (si possono cambiare)
  if (data.freqRx)
    {
      if (!m_xbFilled)   // valori da rimettere alla chiusura (hideEvent)
        {
          m_xbFilled = true;
          m_xbProp = ui->comboBoxPropMode->currentIndex ();
          m_xbSat = ui->comboBoxSatellite->currentIndex ();
          m_xbSatMode = ui->comboBoxSatMode->currentIndex ();
          m_xbFreqRxText = ui->freqRx->text ();
          m_xbFreqRx = m_freqRx;
        }
      ui->freqRx->setText (QString::number (data.freqRx / 1.e6, 'f', 6));
      if (data.satName.isEmpty ())   // split 160 m: non e' un satellite
        {
          ui->comboBoxPropMode->setCurrentIndex (-1);
          ui->comboBoxSatellite->setCurrentIndex (-1);
        }
      else
        {
          auto const prop = ui->comboBoxPropMode->findData (QStringLiteral ("SAT"));
          if (prop >= 0) ui->comboBoxPropMode->setCurrentIndex (prop);
          auto sat = ui->comboBoxSatellite->findData (data.satName);
          if (sat < 0)   // satellite della coppia personale che non e' in sat.dat
            {
              ui->comboBoxSatellite->addItem (data.satName, data.satName);
              sat = ui->comboBoxSatellite->count () - 1;
            }
          ui->comboBoxSatellite->setCurrentIndex (sat);
          // IC8TEM-Claude (22/12, voce 660, IV3DXW: «il modo SAT e il nome SAT nei campi»): anche il modo del satellite, dalle
          // due frequenze (RS-44 VU, QO-100 SX). Se la coppia di bande non ha una sigla resta la scelta dell'operatore, ma solo
          // per lo stesso satellite: quella di un altro sarebbe sbagliata
          auto const code = nbm::satmode::code (qint64 (data.dialFreq), qint64 (data.freqRx));
          auto const satMode = code.isEmpty () ? -1 : ui->comboBoxSatMode->findData (code);
          if (satMode >= 0 || sat != m_xbSat) ui->comboBoxSatMode->setCurrentIndex (satMode);
        }
    }

  using SpOp = Configuration::SpecialOperatingActivity;
  auto special_op = data.specOp;

  // put contest name in comments
  if (SpOp::NONE != special_op && SpOp::HOUND != special_op && SpOp::FOX != special_op
      && data.individualContestName && !m_config->report_in_comments()
      && !data.contestName.isEmpty() && !ui->cbComments->isChecked() && m_config->specOp_in_comments()) {
    QString Contest_Name = (data.contestName + " Contest");
    ui->comments->setCurrentIndex(0);
    ui->comments->setItemText(ui->comments->currentIndex(), Contest_Name);
  }
  if (SpOp::NA_VHF == special_op && !data.individualContestName && !m_config->report_in_comments()
      && !ui->cbComments->isChecked() && m_config->specOp_in_comments()) {
    QString Contest_Name = ("NA VHF Contest");
    ui->comments->setCurrentIndex(0);
    ui->comments->setItemText(ui->comments->currentIndex(), Contest_Name);
  }
  if (SpOp::EU_VHF == special_op && !data.individualContestName && !m_config->report_in_comments()
      && !ui->cbComments->isChecked() && m_config->specOp_in_comments()) {
    QString Contest_Name = ("EU VHF Contest");
    ui->comments->setCurrentIndex(0);
    ui->comments->setItemText(ui->comments->currentIndex(), Contest_Name);
  }
  if (SpOp::WW_DIGI == special_op && !data.individualContestName && !m_config->report_in_comments()
      && !ui->cbComments->isChecked() && m_config->specOp_in_comments()) {
    QString Contest_Name = ("WW Digi Contest");
    ui->comments->setCurrentIndex(0);
    ui->comments->setItemText(ui->comments->currentIndex(), Contest_Name);
  }
  if (SpOp::FIELD_DAY == special_op && !data.individualContestName && !m_config->report_in_comments()
      && !ui->cbComments->isChecked() && m_config->specOp_in_comments()) {
    QString Contest_Name = ("ARRL Field Day");
    ui->comments->setCurrentIndex(0);
    ui->comments->setItemText(ui->comments->currentIndex(), Contest_Name);
  }
  if (SpOp::RTTY == special_op && !data.individualContestName && !m_config->report_in_comments()
      && !ui->cbComments->isChecked() && m_config->specOp_in_comments()) {
    QString Contest_Name = ("FT Roundup messages");
    ui->comments->setCurrentIndex(0);
    ui->comments->setItemText(ui->comments->currentIndex(), Contest_Name);
  }
  if (SpOp::ARRL_DIGI == special_op && !data.individualContestName && !m_config->report_in_comments()
      && !ui->cbComments->isChecked() && m_config->specOp_in_comments()) {
    QString Contest_Name = ("ARRL Digi Contest");
    ui->comments->setCurrentIndex(0);
    ui->comments->setItemText(ui->comments->currentIndex(), Contest_Name);
  }
  if (SpOp::HOUND == special_op && !m_config->report_in_comments()
      && !ui->cbComments->isChecked() && m_config->specOp_in_comments()) {
    QString Contest_Name = ("F/H mode");
    if (data.superFox) Contest_Name = ("SF/H mode");
    ui->comments->setCurrentIndex(0);
    ui->comments->setItemText(ui->comments->currentIndex(), Contest_Name);
  }
  if (SpOp::NONE == special_op && !m_config->report_in_comments()
      && !ui->cbComments->isChecked() && m_config->specOp_in_comments()) {
    m_comments = "";
  }

  // IC8TEM-Claude (9/12, voce 5): QSO registrato quando parte il mio RR73: niente finestra di conferma
  if (SpOp::FOX == special_op || data.nbmNoDialog
      || (m_config->autoLog () && ((SpOp::NONE < special_op && special_op < SpOp::FOX)
          || SpOp::ARRL_DIGI == special_op || !m_config->contestingOnly ())))
    {
      // allow auto logging in Fox mode and contests
      accept();
    }
  else
    {
      show();
    }
}

void LogQSO::acceptAtClose ()
{
  if (m_accepting) return;   // l'operatore ha gia' premuto OK: finisce quello, se no il QSO andrebbe nel log due volte
  if (ui->call->text ().trimmed ().isEmpty ()) {reject (); return;}
  m_atClose = true;
  accept ();
  m_atClose = false;
}

void LogQSO::accept()
{
  QScopedValueRollback<bool> accepting {m_accepting, true};
  // IC8TEM-Claude (23/12, voce 698): registrato da solo, senza finestra. Un dato che manca apre la finestra di registrazione
  // e lo dice nel riquadro rosso; un messaggio da chiudere copriva Halt TX. Con la finestra aperta risponde al suo OK
  bool const automatic = isHidden ();
  auto const invalid = [this, automatic] (QString const& why) {
      show ();
      if (automatic) Q_EMIT nbmProblem (tr ("Invalid QSO Data"), ui->call->text () + QStringLiteral (": ") + why);
      else MessageBox::warning_message (this, tr ("Invalid QSO Data"), why);
    };
  auto hisCall = ui->call->text ();
  auto hisGrid = ui->grid->text ();
  auto mode = ui->mode->text ();
  auto rptSent = ui->sent->text ();
  auto rptRcvd = ui->rcvd->text ();
  auto dateTimeOn = ui->start_date_time->dateTime ();
  auto dateTimeOff = ui->end_date_time->dateTime ();
  auto band = ui->band->text ();
  auto name = ui->name->text ();
  m_txPower = ui->txPower->text ();
  auto strDialFreq = QString::number (m_data.dialFreq / 1.e6,'f',6);
  auto operator_call = ui->loggedOperator->text ();
  auto xsent = ui->exchSent->text ().trimmed ();
  auto xrcvd = ui->exchRcvd->text ().trimmed ();

  using SpOp = Configuration::SpecialOperatingActivity;
  auto special_op = m_data.specOp;

  if (special_op == SpOp::NA_VHF or special_op == SpOp::WW_DIGI) {
    if(xrcvd!="" and hisGrid!=xrcvd) hisGrid=xrcvd;
  }

  // IC8TEM-Claude (4/12, da JTDX): «Distance to comments» (distanceToComments) - in coda al commento
  // registrato la distanza fra il mio locatore e quello finale del DX (anche scritto o corretto qui,
  // o dallo scambio NA VHF/WW DIGI), in km o miglia come nel resto del programma. Va solo nel QSO
  // registrato: il commento della finestra, quello salvato e i commenti fissi (Add) restano come sono.
  // Niente se manca uno dei due locatori.
  auto comments = m_comments;
  if (m_config->distance_in_comments ())
    {
      auto const myGrid = m_data.myGrid.isEmpty () ? m_config->my_grid () : m_data.myGrid;
      int const km = nbm::gridDistanceKm (myGrid, hisGrid);
      if (km >= 0)
        {
          int const d = m_config->miles () ? int (km / 1.609344 + 0.5) : km;
          comments = (comments.trimmed ().isEmpty () ? QString {} : comments.trimmed () + "  ")
            + QString::number (d) + (m_config->miles () ? " mi" : " km");
        }
    }

  if ((special_op == SpOp::RTTY and xsent!="" and xrcvd!="")) {
    auto xsent_words = xsent.split(" "
#if QT_VERSION < QT_VERSION_CHECK(5, 15, 0)
                                  , QString::SkipEmptyParts
#else
                                  , Qt::SkipEmptyParts
#endif
                                  );
    auto xrcvd_words = xrcvd.split(" "
#if QT_VERSION < QT_VERSION_CHECK(5, 15, 0)
                                  , QString::SkipEmptyParts
#else
                                  , Qt::SkipEmptyParts
#endif
                                  );
    if(rptSent=="" or !xsent.contains(rptSent+" ")) rptSent=xsent_words.at(0);
    if(rptRcvd=="" or !xrcvd.contains(rptRcvd+" ")) rptRcvd=xrcvd_words.at(0);
  }

  // validate
  if ((SpOp::NONE < special_op && special_op < SpOp::FOX) || (special_op > SpOp::HOUND))
    {
      // voce 585: alla chiusura il QSO va comunque nel log ADIF, manca solo dal riepilogo del contest
      if (m_atClose && (xsent.isEmpty () || xrcvd.isEmpty ()))
        LOG_WARN ("LOG QSO alla chiusura " << hisCall.toStdString () << ": scambio mancante, non entra nel riepilogo del contest");
      else if (xsent.isEmpty () || xrcvd.isEmpty ())
        {
          invalid (tr ("Check exchange sent and received"));
          return;               // without accepting
        }

      else if (!m_log->contest_log ()->add_QSO (m_data.dialFreq, mode, dateTimeOff, hisCall, xsent, xrcvd))
        {
          if (m_atClose) LOG_WARN ("LOG QSO alla chiusura " << hisCall.toStdString () << ": rifiutato dal riepilogo del contest");
          else {
          invalid (tr ("Check all fields"));
          return;               // without accepting
          }
        }
    }

  auto const& prop_mode = ui->comboBoxPropMode->currentData ().toString ();
  auto satellite = ui->comboBoxSatellite->currentData ().toString ();
  auto sat_mode = ui->comboBoxSatMode->currentData ().toString ();
  // Add sat name and sat mode tags only if "Satellite" is selected as prop mode
  if (prop_mode != "SAT") {
    satellite = "";
    sat_mode = "";
  }
  m_freqRx = ui->freqRx->text ();
  // IC8TEM-Claude (5/12, V9): QSO con la coppia crossband: BAND_RX dalla frequenza di ricezione
  // (LoTW: QO-100 BAND 13cm, BAND_RX 3cm). Senza crossband niente BAND_RX, come prima.
  QString bandRx;
  if (m_data.freqRx)
    {
      bool ok {false};
      auto const mhz = m_freqRx.trimmed ().toDouble (&ok);
      if (ok && mhz > 0)
        {
          bandRx = m_config->bands ()->find (Radio::Frequency (qRound64 (mhz * 1e6)));
          if (bandRx == Bands::oob ()) bandRx.clear ();
        }
    }
  //Log this QSO to file "wsjtx.log"
  // IC8TEM-Claude (22/12, voce 553): log diviso della Multi Answer, il QSO va solo nel suo file ADIF (MainWindow::acceptQSO).
  // Se quel file non si scrive acceptQSO lo mette nel log ADIF di sempre e nei log esterni; manca solo da questo vecchio
  // wsjtx.log (testo di WSJT-X), che qui si scrive prima di sapere com'e' andata
  QFile f {writable_file_path (m_config->writeable_data_dir (), "wsjtx.log")};
  if (!m_data.nbmSplit) ensure_parent_directory (f.fileName ());
  if (m_data.nbmSplit) {}
  else if(!f.open(QIODevice::Text | QIODevice::Append)) {
    if (m_atClose) LOG_WARN ("LOG QSO alla chiusura: " << f.fileName ().toStdString () << " non scrivibile (" << f.errorString ().toStdString () << ")");
    // voce 698: qui si aspettava l'OK, e solo dopo il QSO andava nel log ADIF e nei log esterni. A stazione incustodita
    // non ci andava piu'. wsjtx.log e' il vecchio elenco di testo di WSJT-X: si avvisa e si va avanti
    else Q_EMIT nbmProblem (tr ("Log file error"),
                            tr ("Cannot open \"%1\" for append").arg (f.fileName ()) + QStringLiteral (". ")
                            + tr ("Error: %1").arg (f.errorString ()));
  } else {
    QString logEntry=dateTimeOn.date().toString("yyyy-MM-dd,") +
      dateTimeOn.time().toString("hh:mm:ss,") +
      dateTimeOff.date().toString("yyyy-MM-dd,") +
      dateTimeOff.time().toString("hh:mm:ss,") + hisCall + "," +
      hisGrid + "," + strDialFreq + "," + mode +
      "," + rptSent + "," + rptRcvd + "," + m_txPower +
      "," + comments + "," + name + "," + prop_mode +
      "," + satellite + "," + sat_mode + "," + m_freqRx;
    QTextStream out(&f);
    out << logEntry <<
#if QT_VERSION < QT_VERSION_CHECK(5, 15, 0)
                 endl
#else
                 Qt::endl
#endif
                 ;
    f.close();
  }

  //Clean up and finish logging
  Q_EMIT acceptQSO (dateTimeOff
                    , hisCall
                    , hisGrid
                    , m_data.dialFreq
                    , mode
                    , rptSent
                    , rptRcvd
                    , m_txPower
                    , comments
                    , name
                    , dateTimeOn
                    , operator_call
                    , m_data.myCall
                    , m_data.myGrid
                    , xsent
                    , xrcvd
                    , prop_mode
                    , satellite
                    , sat_mode
                    , m_freqRx
                    , m_log->QSOToADIF (hisCall
                                        , hisGrid
                                        , mode
                                        , rptSent
                                        , rptRcvd
                                        , dateTimeOn
                                        , dateTimeOff
                                        , band
                                        , comments
                                        , name
                                        , strDialFreq
                                        , m_data.myCall
                                        , m_data.myGrid
                                        , m_txPower
                                        , operator_call
                                        , xsent
                                        , xrcvd
                                        , prop_mode
                                        , satellite
                                        , sat_mode
                                        , m_freqRx
                                        , m_data.specOp
                                        , bandRx));
  QDialog::accept();
}

void LogQSO::propModeChanged()
{
  if (ui->comboBoxPropMode->currentData() != "SAT") {
      ui->comboBoxSatellite->setCurrentIndex(0);
      ui->comboBoxSatellite->setDisabled(true);
      ui->cbSatellite->setDisabled(true);
      ui->comboBoxSatMode->setCurrentIndex(0);
      ui->comboBoxSatMode->setDisabled(true);
      ui->cbSatMode->setDisabled(true);
  } else {
      ui->comboBoxSatellite->setDisabled(false);
      ui->cbSatellite->setDisabled(false);
      ui->comboBoxSatMode->setDisabled(false);
      ui->cbSatMode->setDisabled(false);
  }
}

void LogQSO::commentsChanged(const QString& text)
{
  int index = ui->comments->findText(text);
  if(index != -1)
  {
    ui->comments->setCurrentIndex(index);
  }
  m_comments = (ui->comments->currentIndex(), text);
  m_comments_temp = (ui->comments->currentIndex(), text);
}

void LogQSO::on_addButton_clicked()
{
  m_settings->setValue ("LogComments", m_comments_temp);
  if (m_comments_temp != "") {
      QString comments_location = m_config->writeable_data_dir().absoluteFilePath("comments.txt");
      if(QFileInfo::exists(m_config->writeable_data_dir().absoluteFilePath("comments.txt"))) {
      QFile file2 {comments_location};
        if (file2.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Append)) {
            QTextStream out(&file2);
            out << m_comments_temp              // append new line to comments.txt
    #if QT_VERSION >= QT_VERSION_CHECK (5, 15, 0)
            << Qt::endl
    #else
            << endl
    #endif
            ;
          file2.close();
          MessageBox::information_message (this,
                                           "Your comment has been added to the comments list.\n\n"
                                           "To edit your comments list, open the file\n"
                                           "\"comments.txt\" from your log directory");
        }
      } else {
          QFile file2 {comments_location};
         if (file2.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Append)) {
             QTextStream out(&file2);
             out << ("\n" + m_comments_temp)    // create file "comments.txt" and add a blank line
    #if QT_VERSION >= QT_VERSION_CHECK (5, 15, 0)
              << Qt::endl
    #else
              << endl
    #endif
            ;
          file2.close();
          MessageBox::information_message (this,
                                           "Your comment has been added to the comments list.\n\n"
                                           "To edit your comments list, open the file\n"
                                           "\"comments.txt\" from your log directory");
         }
      }
      ui->comments->clear();               // clear the comments combo box and reload updated content
      QFile file2 {comments_location};
      QTextStream stream2(&file2);
      if(file2.open (QIODevice::ReadOnly | QIODevice::Text)) {
          while (!stream2.atEnd()) {
              QString line = stream2.readLine();
              ui->comments->addItem (line);
          }
          stream2.flush();
          file2.close();
      }
  }
}

// closeEvent is only called from the system menu close widget for a
// modeless dialog so we use the hideEvent override to store the
// window settings
// IC8TEM-Claude (5/12, V9): dopo un QSO crossband tornano i valori di prima (vedi initLogQSO)
void LogQSO::restoreCrossbandFields ()
{
  if (!m_xbFilled) return;
  m_xbFilled = false;
  ui->comboBoxPropMode->setCurrentIndex (m_xbProp);
  ui->comboBoxSatellite->setCurrentIndex (m_xbSat);
  ui->comboBoxSatMode->setCurrentIndex (m_xbSatMode);   // dopo la propagazione, che lo azzera
  ui->freqRx->setText (m_xbFreqRxText);
  m_freqRx = m_xbFreqRx;
}

void LogQSO::hideEvent (QHideEvent * e)
{
  restoreCrossbandFields ();
  storeSettings ();
  QDialog::hideEvent (e);
}

#include "Configuration.hpp"
#include "lib/nbm_qt_thread_stack.hpp"   // IC8TEM-Claude (20/12, voce 551)
#include "logbook/BandGroups.hpp"
#include "widgets/NbmSafeResult.hpp"      // IC8TEM-Claude (22/12, voce 551)
#include "widgets/NbmNotifyPage.hpp"
#include "widgets/NbmMenuTips.hpp"
#include "widgets/NbmExtrasPage.hpp"      // voci 230-237 (idee da Decodium 4): scheda «Varie»
#include "widgets/NbmCpuLoadPage.hpp"     // voce 531: linguetta «CPU LOAD»
#include "widgets/NbmCfgMore.hpp"        // voce 526: impostazioni NBMODES nelle linguette di WSJT-X
#include "widgets/NbmFullProfiles.hpp"   // voce 650: chiave Wavelog di ogni profilo completo
#include <memory>
#include "widgets/NbmSettingsSearch.hpp"  // voce 233: «Cerca nelle impostazioni»
#include "widgets/NbmQo100Page.hpp"   // IC8TEM-Claude (9/12, QO-100)
#include "widgets/NbmTxMacrosPanel.hpp"   // IC8TEM-Claude (16/12, voce 427): macro Tx1-Tx7 come MSHV
#include "widgets/NbmExperimentalModes.hpp"   // IC8TEM-Claude (11/12, voce 270): Q65 e JT65 bloccati
#include <QDateEdit>
#include <QBoxLayout>
#include <QCheckBox>
#include <QGridLayout>
#include <QGroupBox>
#include <QScrollArea>
#include <QHash>
#include <map>
#include <memory>
#include <QSemaphore>
#include "FrequencyAdapter.hpp"
#include "RadioModePolicy.hpp"

//
// Read me!
//
// This file defines a configuration dialog with the user. The general
// strategy is to expose agreed  configuration parameters via a custom
// interface (See  Configuration.hpp). The state exposed  through this
// public   interface  reflects   stored  or   derived  data   in  the
// Configuration::impl object.   The Configuration::impl  structure is
// an implementation of the PIMPL (a.k.a.  Cheshire Cat or compilation
// firewall) implementation hiding idiom that allows internal state to
// be completely removed from the public interface.
//
// There  is a  secondary level  of parameter  storage which  reflects
// current settings UI  state, these parameters are not  copied to the
// state   store  that   the  public   interface  exposes   until  the
// Configuration:impl::accept() operation is  successful. The accept()
// operation is  tied to the settings  OK button. The normal  and most
// convenient place to store this intermediate settings UI state is in
// the data models of the UI  controls, if that is not convenient then
// separate member variables  must be used to store that  state. It is
// important for the user experience that no publicly visible settings
// are changed  while the  settings UI are  changed i.e.  all settings
// changes   must    be   deferred   until   the    "OK"   button   is
// clicked. Conversely, all changes must  be discarded if the settings
// UI "Cancel" button is clicked.
//
// There is  a complication related  to the radio interface  since the
// this module offers  the facility to test the  radio interface. This
// test means  that the  public visibility to  the radio  being tested
// must be  changed.  To  maintain the  illusion of  deferring changes
// until they  are accepted, the  original radio related  settings are
// stored upon showing  the UI and restored if the  UI is dismissed by
// canceling.
//
// It  should be  noted that  the  settings UI  lives as  long as  the
// application client that uses it does. It is simply shown and hidden
// as it  is needed rather than  creating it on demand.  This strategy
// saves a  lot of  expensive UI  drawing at the  expense of  a little
// storage and  gives a  convenient place  to deliver  settings values
// from.
//
// Here is an overview of the high level flow of this module:
//
// 1)  On  construction the  initial  environment  is initialized  and
// initial   values  for   settings  are   read  from   the  QSettings
// database. At  this point  default values for  any new  settings are
// established by  providing a  default value  to the  QSettings value
// queries. This should be the only place where a hard coded value for
// a   settings  item   is   defined.   Any   remaining  one-time   UI
// initialization is also done. At the end of the constructor a method
// initialize_models()  is called  to  load the  UI  with the  current
// settings values.
//
// 2) When the settings UI is displayed by a client calling the exec()
// operation, only temporary state need be stored as the UI state will
// already mirror the publicly visible settings state.
//
// 3) As  the user makes  changes to  the settings UI  only validation
// need be  carried out since the  UI control data models  are used as
// the temporary store of unconfirmed settings.  As some settings will
// depend  on each  other a  validate() operation  is available,  this
// operation implements a check of any complex multi-field values.
//
// 4) If the  user discards the settings changes by  dismissing the UI
// with the  "Cancel" button;  the reject()  operation is  called. The
// reject() operation calls initialize_models()  which will revert all
// the  UI visible  state  to  the values  as  at  the initial  exec()
// operation.  No   changes  are  moved   into  the  data   fields  in
// Configuration::impl that  reflect the  settings state  published by
// the public interface (Configuration.hpp).
//
// 5) If  the user accepts the  settings changes by dismissing  the UI
// with the "OK" button; the  accept() operation is called which calls
// the validate() operation  again and, if it passes,  the fields that
// are used  to deliver  the settings  state are  updated from  the UI
// control models  or other temporary  state variables. At the  end of
// the accept()  operation, just  before hiding  the UI  and returning
// control to the caller; the new  settings values are stored into the
// settings database by a call to the write_settings() operation, thus
// ensuring that  settings changes are  saved even if  the application
// crashes or is subsequently killed.
//
// 6)  On  destruction,  which   only  happens  when  the  application
// terminates,  the settings  are saved  to the  settings database  by
// calling the  write_settings() operation. This is  largely redundant
// but is still done to save the default values of any new settings on
// an initial run.
//
// To add a new setting:
//
// 1) Update the UI with the new widget to view and change the value.
//
// 2)  Add  a member  to  Configuration::impl  to store  the  accepted
// setting state. If the setting state is dynamic; add a new signal to
// broadcast the setting value.
//
// 3) Add a  query method to the  public interface (Configuration.hpp)
// to access the  new setting value. If the settings  is dynamic; this
// step  is optional  since  value  changes will  be  broadcast via  a
// signal.
//
// 4) Add a forwarding operation to implement the new query (3) above.
//
// 5)  Add a  settings read  call to  read_settings() with  a sensible
// default value. If  the setting value is dynamic, add  a signal emit
// call to broadcast the setting value change.
//
// 6) Add  code to  initialize_models() to  load the  widget control's
// data model with the current value.
//
// 7) If there is no convenient data model field, add a data member to
// store the proposed new value. Ensure  this member has a valid value
// on exit from read_settings().
//
// 8)  Add  any  required  inter-field validation  to  the  validate()
// operation.
//
// 9) Add code to the accept()  operation to extract the setting value
// from  the  widget   control  data  model  and  load   it  into  the
// Configuration::impl  member  that  reflects  the  publicly  visible
// setting state. If  the setting value is dynamic; add  a signal emit
// call to broadcast any changed state of the setting.
//
// 10) Add  a settings  write call  to save the  setting value  to the
// settings database.
//

#include <stdexcept>
#include <iterator>
#include <algorithm>
#include <functional>
#include <limits>
#include <cmath>

#include <QApplication>
#include <QStyle>
#include <QCursor>
#include <QMetaType>
#include <QList>
#include <QPair>
#include <QVariant>
#include <QSettings>
#include <QAudio>
#include <QAudioDeviceInfo>
#include <QAudioInput>
#include <QAudioOutput>
#include <QSound>
#include <QDialog>
#include <QAction>
#include <QKeyEvent>
#include <QScreen>
#include <QScrollArea>
#include <QShowEvent>
#include <QTabBar>
#include <QTabWidget>
#include <QWindow>
#include <QFileDialog>
#include <QDesktopServices>
#include <QFileInfo>
#include <QDateTime>
#include <QListWidget>
#include <QTextEdit>
#include <QLabel>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QScrollArea>
#include <QUrl>
#include <QDir>
#include <QTemporaryFile>
#include <QFormLayout>
#include <QItemSelectionModel>
#include <QString>
#include <QStringList>
#include <QStringListModel>
#include <QLineEdit>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QKeyEvent>
#include <QIntValidator>
#include <QDoubleValidator>
#include <QLocale>
#include <QThread>
#include <QTimer>
#include <QStandardPaths>
#include <QFont>
#include <QFontDialog>
#include <QComboBox>
#include <QStyledItemDelegate>   // voce 41
#include <QAbstractItemView>
#include <QPainter>
#include <QFontMetrics>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QScopedValueRollback>
#include <QScopedPointer>
#include <QSignalBlocker>
#include <QNetworkInterface>
#include <QHostInfo>
#include <QHostAddress>
#include <QStandardItem>
#include <QDebug>
#include <QDateTimeEdit>
#include <QJsonObject>
#include <QJsonDocument>
#include <QJsonArray>
#include <QSerialPortInfo>
#include <QElapsedTimer>
#include <QProgressDialog>
#include <QFutureWatcher>
#include <QtConcurrent>
#include <QEventLoop>
#include <QPointer>
#include <atomic>
#include <QItemSelectionModel>
#include <QMenu>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QToolButton>
#include <QSet>
#include <QMap>
#include <vector>
#include <utility>
#include <iostream>
#include <cstdio>
#include <cstdlib>
#ifdef Q_OS_WIN
#include <qt_windows.h>   // voce 479: TerminateProcess nell'uscita forzata
#endif
#include <boost/log/core.hpp>   // voce 479: flush del registro prima dell'uscita immediata

#include "pimpl_impl.hpp"
#include "Logger.hpp"
#include "L10nLoader.hpp"
#include "PerformanceTrace.hpp"
#include "Transceiver/TxInhibitTransceiver.hpp"
#include "qt_helpers.hpp"
#include "MetaDataRegistry.hpp"
#include "SettingsGroup.hpp"
#include "Transceiver/NbmTciOptions.hpp"   // IC8TEM-Claude (11/12, voce 254)
#include "widgets/FrequencyLineEdit.hpp"
#include "widgets/FrequencyDeltaLineEdit.hpp"
#include "item_delegates/CandidateKeyFilter.hpp"
#include "item_delegates/ForeignKeyDelegate.hpp"
#include "item_delegates/FrequencyDelegate.hpp"
#include "item_delegates/FrequencyDeltaDelegate.hpp"
#include "item_delegates/MessageItemDelegate.hpp"
#include "Transceiver/TransceiverFactory.hpp"
#include "Transceiver/NbmRigPower.hpp"   // voce 413
#include "Transceiver/NbmCatWatch.hpp"   // IC8TEM-Claude (17/12, voce 479)
#include "Transceiver/NbmCatTiming.hpp"   // IC8TEM-Claude (22/12, voce 556): durata di ogni passaggio dell'apertura
#include "Transceiver/NbmRigStateLog.hpp"  // IC8TEM-Claude (22/12, voce 522): riga «#:» solo quando cambia qualcosa
#include "widgets/NbmSpotGate.hpp"       // IC8TEM-Claude (22/12, voce 579): spot solo con una frequenza vera
#include "widgets/NbmNoRigTx.hpp"        // IC8TEM-Claude (22/12, voce 591): niente PTT finche' la radio non risponde
#include "widgets/NbmRigModeFix.hpp"     // IC8TEM-Claude (22/12, voce 510): lettura di USB con DATA nelle Impostazioni
#include "widgets/NbmGuiWatch.hpp"       // IC8TEM-Claude (17/12, voce 487): PTT chiesto e arresto della radio
#include "Transceiver/NbmRigShare.hpp"   // IC8TEM-Claude (17/12, voce 485): una radio, un solo NBMODES
#include "widgets/NbmTciRelay.hpp"         // IC8TEM-Claude (19/12, voce 525): porta del server TCI per gli altri programmi
#include "widgets/NbmTciServerParams.hpp"  // voce 525 seguito: tutti i parametri, gli stessi della finestrina del menu
#include <QLockFile>
#include "Transceiver/CatAutoDetect.hpp"
#include "Transceiver/NbmRigCatalog.hpp"   // IC8TEM-Claude (11/12, voce 41)
#include "widgets/NbmInstanceLock.hpp"   // IC8TEM-Claude (17/12, voce 479): uscita forzata
#include "widgets/NbmCloseGuard.hpp"     // voce 652
#include "Transceiver/Transceiver.hpp"
#include "models/Bands.hpp"
#include "models/IARURegions.hpp"
#include "models/Modes.hpp"
#include "models/FrequencyList.hpp"
#include "models/TransverterOffset.hpp"
#include "models/FrequencySuggestions.hpp"
#include "models/StationList.hpp"
#include "Network/NetworkServerLookup.hpp"
#include "Network/FoxVerifier.hpp"
#include "widgets/MessageBox.hpp"
#include "widgets/SettingsDialogLayout.hpp"
#include "widgets/SuggestedFrequenciesDialog.hpp"
#include "validators/MaidenheadLocatorValidator.hpp"
#include "validators/CallsignValidator.hpp"
#include "Network/LotWUsers.hpp"
#include "Network/Cloudlog.hpp"
#include "Network/NbmWavelogKey.hpp"   // IC8TEM-Claude (22/12, voce 604): quando leggere la chiave dal portachiavi
#include "models/DecodeHighlightingModel.hpp"
#include "logbook/logbook.h"
#include "widgets/LazyFillComboBox.hpp"
#include "Network/FileDownload.hpp"

#include "widgets/NbmTheme.hpp"
#include "widgets/NbmKeywordFilters.hpp"
#include "widgets/NbmUnlimitedBoxes.hpp"     // voce 444: caselle dei filtri senza il limite di 32767 caratteri
#include "widgets/NbmIcomLanSettings.hpp"   // NBMODES-IC8TEM (voce 68)
#include "widgets/NbmFlexDaxLogic.hpp"      // NBMODES-IC8TEM (voce 280)
#include "widgets/NbmBandVisibility.hpp"   // IC8TEM-Claude (9/12, voce 18)
#include "NbmAddressCheck.hpp"           // IC8TEM-Claude (9/12, voce 105)
#include "widgets/NbmAudioDeviceCombo.hpp"   // IC8TEM-Claude (16/12, voce 449, IW1ACL): tendine delle schede audio
#include "widgets/NbmTestNoNet.hpp"   // voce 492 terzo punto: niente download in prova
#include "ui_Configuration.h"
#include "moc_Configuration.cpp"

namespace
{
  // IC8TEM-Claude (16/12, voce 449, IW1ACL): la casella «Nascondi i sottodispositivi ALSA CARD» filtra solo fuori
  // da Windows (come prima: su Windows, anche sotto Wine, i nomi non hanno «CARD=»)
#ifdef WIN32
  constexpr bool kNbmAlsaCardFilter {false};
#else
  constexpr bool kNbmAlsaCardFilter {true};
#endif

  bool is_psk_reporter_destination (QString host)
  {
    host = host.trimmed ();
    if (host.endsWith ('.')) host.chop (1);
    if (host.compare ("pskreporter.info", Qt::CaseInsensitive) == 0
        || host.endsWith (".pskreporter.info", Qt::CaseInsensitive)) return true;

    // The collector address is intentionally separate from the website's shared hosting.
    QHostAddress const collector {QStringLiteral ("15.204.212.142")};
    return QHostAddress {host}.isEqual (collector, QHostAddress::ConvertV4MappedToIPv4);
  }

  class LocationLineEditEnterFilter final : public QObject
  {
  public:
    explicit LocationLineEditEnterFilter (QObject * parent) : QObject {parent} {}

  protected:
    bool eventFilter (QObject * watched, QEvent * event) override
    {
      if (event->type () == QEvent::KeyPress)
        {
          auto key_event = static_cast<QKeyEvent *> (event);
          if (key_event->key () == Qt::Key_Return || key_event->key () == Qt::Key_Enter)
            {
              if (auto edit = qobject_cast<QLineEdit *> (watched))
                {
                  edit->clearFocus ();
                  return true;
                }
            }
        }
      return QObject::eventFilter (watched, event);
    }
  };

  // Centre of a four- or six-character Maidenhead locator, with
  // conventional east-positive longitude.  Four-character locators are
  // treated as their "mm" subsquare, as grid2deg() does.
  bool grid_centre (QString grid, double& lat, double& lon)
  {
    grid = grid.trimmed ();
    if (grid.size () < 4) return false;
    grid = grid.left (6);
    if (grid.size () < 6) grid += "mm";
    if (grid.size () != 6) return false;
    grid[0] = grid[0].toUpper ();
    grid[1] = grid[1].toUpper ();
    grid[4] = grid[4].toLower ();
    grid[5] = grid[5].toLower ();
    if (grid[0] < 'A' || grid[0] > 'R' || grid[1] < 'A' || grid[1] > 'R'
        || !grid[2].isDigit () || !grid[3].isDigit ()
        || grid[4] < 'a' || grid[4] > 'x' || grid[5] < 'a' || grid[5] > 'x') return false;
    auto west = 180. - 20. * (grid[0].unicode () - 'A')
      - 2. * (grid[2].unicode () - '0')
      - 5. * ((grid[4].unicode () - 'a') + .5) / 60.;
    lat = -90. + 10. * (grid[1].unicode () - 'A')
      + (grid[3].unicode () - '0')
      + 2.5 * ((grid[5].unicode () - 'a') + .5) / 60.;
    lon = -west;
    return true;
  }

  // True when lat/lon are just the centre of the locator, i.e. they were
  // derived from My Grid rather than entered as precise coordinates.
  // Coordinates are displayed and stored to six decimal places, so allow
  // for that rounding.
  bool coordinates_are_grid_centre (QString const& grid, double lat, double lon)
  {
    double centre_lat, centre_lon;
    return grid_centre (grid, centre_lat, centre_lon)
      && std::abs (lat - centre_lat) < 1.e-6 && std::abs (lon - centre_lon) < 1.e-6;
  }

  // Convert conventional signed decimal degrees to a six-character
  // Maidenhead locator.  Longitude is east-positive here, matching the UI.
  bool coordinates_to_grid (double lat, double lon, QString& grid)
  {
    if (lat < -90. || lat > 90. || lon < -180. || lon > 180.) return false;

    auto east = lon;
    auto lat_for_grid = lat;
    if (east == 180.) east = std::nextafter (180., 0.);
    if (lat_for_grid == 90.) lat_for_grid = std::nextafter (90., 0.);
    auto x = east + 180.;
    auto y = lat_for_grid + 90.;
    int field_lon = static_cast<int> (std::floor (x / 20.));
    int field_lat = static_cast<int> (std::floor (y / 10.));
    x -= field_lon * 20.;
    y -= field_lat * 10.;
    int square_lon = static_cast<int> (std::floor (x / 2.));
    int square_lat = static_cast<int> (std::floor (y));
    x -= square_lon * 2.;
    y -= square_lat;
    int sub_lon = static_cast<int> (std::floor (x * 12.));
    int sub_lat = static_cast<int> (std::floor (y * 24.));

    grid.clear ();
    grid += QChar::fromLatin1 (static_cast<char> ('A' + field_lon));
    grid += QChar::fromLatin1 (static_cast<char> ('A' + field_lat));
    grid += QChar::fromLatin1 (static_cast<char> ('0' + square_lon));
    grid += QChar::fromLatin1 (static_cast<char> ('0' + square_lat));
    grid += QChar::fromLatin1 (static_cast<char> ('a' + sub_lon));
    grid += QChar::fromLatin1 (static_cast<char> ('a' + sub_lat));
    return true;
  }

  // these undocumented flag values when stored in (Qt::UserRole - 1)
  // of a ComboBox item model index allow the item to be enabled or
  // disabled
  int const combo_box_item_enabled (32 | 1);
  int const combo_box_item_disabled (0);

//  QRegExp message_alphabet {"[- A-Za-z0-9+./?]*"};
  QRegularExpression message_alphabet {"[- @A-Za-z0-9+./?#<>;$]*"};
  QRegularExpression RTTY_roundup_exchange_re {
    R"(
        (
           AL|AZ|AR|CA|CO|CT|DE|FL|GA      # 48 contiguous states
          |ID|IL|IN|IA|KS|KY|LA|ME|MD
          |MA|MI|MN|MS|MO|MT|NE|NV|NH|NJ
          |NM|NY|NC|ND|OH|OK|OR|PA|RI|SC
          |SD|TN|TX|UT|VT|VA|WA|WV|WI|WY
          |NB|NS|QC|ON|MB|SK|AB|BC|NWT|NF  # VE provinces
          |LB|NU|YT|PEI
          |DC                              # District of Columbia
          |DX                              # anyone else
          |SCC                             # Slovenia Contest Club contest
          |DR|FR|GD|GR|OV|ZH|ZL            # Dutch provinces (also FL,NH,UT,NB,LB)
          |X01|X02|X03|X04|X05|X06|X07     # 99 neutral exchanges
          |X08|X09|X10|X11|X12|X13|X14
          |X15|X16|X17|X18|X19|X20|X21
          |X22|X23|X24|X25|X26|X27|X28
          |X29|X30|X31|X32|X33|X34|X35
          |X36|X37|X38|X39|X40|X41|X42
          |X43|X44|X45|X46|X47|X48|X49
          |X50|X51|X52|X53|X54|X55|X56
          |X57|X58|X59|X60|X61|X62|X63
          |X64|X65|X66|X67|X68|X69|X70
          |X71|X72|X73|X74|X75|X76|X77
          |X78|X79|X80|X81|X82|X83|X84
          |X85|X86|X87|X88|X89|X90|X91
          |X92|X93|X94|X95|X96|X97|X98
          |X99
          |[0][0][0][1-9]                  # 4-digit numbers
          |[0][0-9][1-9][0-9]              # between 0001
          |[1-7][0-9][0-9][0-9]            # and 7999
        )
      )", QRegularExpression::CaseInsensitiveOption | QRegularExpression::ExtendedPatternSyntaxOption};

  QRegularExpression field_day_exchange_re {
    R"(
        (
           [1-9]                          # # transmitters (1 to 32 inc.)
          |[0-2]\d
          |3[0-2]
        )
        [A-F]\ *                          # class and optional space
        (
           AB|AK|AL|AR|AZ|BC|CO|CT|DE|EB  # ARRL/RAC section
          |EMA|ENY|EPA|EWA|GA|GH|IA|ID
          |IL|IN|KS|KY|LA|LAX|MB|MDC|ME
          |MI|MN|MO|MS|MT|NB|NC|ND|NE|NFL
          |NH|NL|NLI|NM|NNJ|NNY|NS|NTX|NV
          |OH|OK|ONE|ONN|ONS|OR|ORG|PAC
          |PE|PR|QC|RI|SB|SC|SCV|SD|SDG
          |SF|SFL|SJV|SK|SNJ|STX|SV|TER
          |TN|UT|VA|VI|VT|WCF|WI|WMA|WNY
          |WPA|WTX|WV|WWA|WY
          |DX                             # anyone else
        )
      )", QRegularExpression::CaseInsensitiveOption | QRegularExpression::ExtendedPatternSyntaxOption};

  // IC8TEM-Claude (10/12, voce 203): portachiavi del sistema, impostato da main.cpp (Configuration::set_secret_store)
  Configuration::SecretLoad g_secret_load {nullptr};
  Configuration::SecretStore g_secret_store {nullptr};

  // Magic numbers for file validation
  constexpr quint32 qrg_magic {0xadbccbdb};
  constexpr quint32 qrg_version {101}; // M.mm
  constexpr quint32 qrg_version_100 {100};

  QString cloudlog_connection_check_style (Cloudlog::ConnectionCheckStatus status)
  {
    switch (status)
      {
      case Cloudlog::ConnectionCheckStatus::Success:
        return QStringLiteral ("QPushButton {background-color: green;}");
      case Cloudlog::ConnectionCheckStatus::ReadOnlyKey:
      case Cloudlog::ConnectionCheckStatus::InsufficientScope:
        return QStringLiteral ("QPushButton {background-color: orange;}");
      case Cloudlog::ConnectionCheckStatus::InvalidKey:
      case Cloudlog::ConnectionCheckStatus::StationProfileUnavailable:
      case Cloudlog::ConnectionCheckStatus::EndpointUnavailable:
      case Cloudlog::ConnectionCheckStatus::UploadShapeRejected:
      case Cloudlog::ConnectionCheckStatus::NetworkError:
      case Cloudlog::ConnectionCheckStatus::UnexpectedResponse:
        return QStringLiteral ("QPushButton {background-color: red;}");
      }

    return {};
  }
}


//
// Dialog to get a new Frequency item
//
class FrequencyDialog final
  : public QDialog
{
  Q_OBJECT

public:
  using Item = FrequencyList_v2_101::Item;

  explicit FrequencyDialog (IARURegions * regions_model, Modes * modes_model, QWidget * parent = nullptr)
    : QDialog {parent}
  {
    start_date_time_edit_ = new QDateTimeEdit(QDateTime(QDate::currentDate(), QTime(0,0,0,0), Qt::UTC), parent);
    end_date_time_edit_ = new QDateTimeEdit(QDateTime(QDate::currentDate().addDays(2), QTime(0,0,0,0), Qt::UTC), parent);

    enable_dates_checkbox_ = new QCheckBox {tr ("")};
    start_date_time_edit_->setDisplayFormat("yyyy.MM.dd hh:mm:ss 'UTC'");
    start_date_time_edit_->setTimeSpec(Qt::UTC);
    start_date_time_edit_->setMinimumDate(QDate::currentDate().addDays(-365));

    end_date_time_edit_->setDisplayFormat("yyyy.MM.dd hh:mm:ss 'UTC'");
    end_date_time_edit_->setTimeSpec(Qt::UTC);
    end_date_time_edit_->setMinimumDate(QDate::currentDate().addDays(-365));
    preferred_frequency_checkbox_ = new QCheckBox {tr ("")};

    setWindowTitle (QApplication::applicationName () + " - " +
                    tr ("Add Frequency"));

    region_combo_box_.setModel (regions_model);
    mode_combo_box_.setModel (modes_model);

    auto form_layout = new QFormLayout ();
    form_layout->addRow (tr ("IARU &Region:"), &region_combo_box_);
    form_layout->addRow (tr ("&Mode:"), &mode_combo_box_);
    form_layout->addRow (tr ("&Frequency (MHz):"), &frequency_line_edit_);
    form_layout->addRow (tr ("&Preferred for Band/Mode:"), preferred_frequency_checkbox_);
    form_layout->addRow (tr ("&Description:"), &description_line_edit_);
    form_layout->addRow (tr ("&Enable Date Range:"), enable_dates_checkbox_);
    form_layout->addRow (tr ("S&tart:"), start_date_time_edit_);
    form_layout->addRow (tr ("&End:"), end_date_time_edit_);
    form_layout->addRow (tr ("&Source:"), &source_line_edit_);

    auto main_layout = new QVBoxLayout (this);
    main_layout->addLayout (form_layout);

    button_box = new QDialogButtonBox {QDialogButtonBox::Ok | QDialogButtonBox::Cancel};
    main_layout->addWidget (button_box);

    connect (button_box, &QDialogButtonBox::accepted, this, &FrequencyDialog::accept);
    connect (button_box, &QDialogButtonBox::rejected, this, &FrequencyDialog::reject);
    connect (&frequency_line_edit_, &QLineEdit::textChanged, this, &FrequencyDialog::update_accept_button);
    connect (start_date_time_edit_, &QDateTimeEdit::dateTimeChanged, this, &FrequencyDialog::checkSaneDates);
    connect (end_date_time_edit_, &QDateTimeEdit::dateTimeChanged, this, &FrequencyDialog::checkSaneDates);
    connect (enable_dates_checkbox_, &QCheckBox::stateChanged, this, &FrequencyDialog::toggleValidity);
    toggleValidity();
  }

    void toggleValidity()
    {
        start_date_time_edit_->setEnabled(enable_dates_checkbox_->isChecked());
        end_date_time_edit_->setEnabled(enable_dates_checkbox_->isChecked());
        checkSaneDates();
    }

    void checkSaneDates()
    {
        if (!dates_are_sane ())
        {
            QMessageBox::warning(this, tr("Invalid Date Range"), tr("Start date must be before end date"));
        }
        update_accept_button ();
    }

  Item item () const
  {
    QDateTime start_time = enable_dates_checkbox_->isChecked() ? start_date_time_edit_->dateTime() : QDateTime();
    QDateTime end_time = enable_dates_checkbox_->isChecked() ? end_date_time_edit_->dateTime()  : QDateTime();
    return {
            frequency_line_edit_.frequency(),
            mode_combo_box_.currentData (Qt::EditRole).value<Modes::Mode> (),
            region_combo_box_.currentData (Qt::EditRole).value<IARURegions::Region> (),
            description_line_edit_.text(), source_line_edit_.text(),
            start_time,
            end_time,
            preferred_frequency_checkbox_->isChecked()
    };
  }

private:
  bool dates_are_sane () const
  {
    return !enable_dates_checkbox_->isChecked ()
      || !start_date_time_edit_->dateTime ().isValid ()
      || !end_date_time_edit_->dateTime ().isValid ()
      || start_date_time_edit_->dateTime () <= end_date_time_edit_->dateTime ();
  }

  void update_accept_button ()
  {
    button_box->button (QDialogButtonBox::Ok)->setEnabled (frequency_line_edit_.hasAcceptableInput ()
        && region_combo_box_.currentIndex () >= 0 && mode_combo_box_.currentIndex () >= 0
        && dates_are_sane ());
  }

  QComboBox region_combo_box_;
  QComboBox mode_combo_box_;
  QComboBox voices_combo_box_;
  FrequencyLineEdit frequency_line_edit_;
  QLineEdit description_line_edit_;
  QLineEdit source_line_edit_;
  QDialogButtonBox * button_box;
  QCheckBox *enable_dates_checkbox_;
  QCheckBox *preferred_frequency_checkbox_;
  QDateTimeEdit *end_date_time_edit_;
  QDateTimeEdit *start_date_time_edit_;
};


//
// Dialog to get a new Station item
//
class StationDialog final
  : public QDialog
{
  Q_OBJECT

public:
  explicit StationDialog (StationList const * stations, Bands * bands, QWidget * parent = nullptr)
    : QDialog {parent}
    , filtered_bands_ {new CandidateKeyFilter {bands, stations, 0, 0}}
  {
    setWindowTitle (QApplication::applicationName () + " - " + tr ("Add Station"));

    band_.setModel (filtered_bands_.data ());
      
    auto form_layout = new QFormLayout ();
    form_layout->addRow (tr ("&Band:"), &band_);
    form_layout->addRow (tr ("&Offset (MHz):"), &delta_);
    form_layout->addRow (tr ("&Antenna:"), &description_);

    auto main_layout = new QVBoxLayout (this);
    main_layout->addLayout (form_layout);

    button_box_ = new QDialogButtonBox {QDialogButtonBox::Ok | QDialogButtonBox::Cancel};
    main_layout->addWidget (button_box_);

    connect (button_box_, &QDialogButtonBox::accepted, this, &StationDialog::accept);
    connect (button_box_, &QDialogButtonBox::rejected, this, &StationDialog::reject);
    connect (&delta_, &QLineEdit::textChanged, this, &StationDialog::update_accept_button);

    if (delta_.text ().isEmpty ())
      {
        delta_.setText ("0");
      }
    update_accept_button ();
  }

  StationList::Station station () const
  {
    return {band_.currentText (), delta_.frequency_delta (), description_.text ()};
  }

  int exec () override
  {
    filtered_bands_->set_active_key ();
    return QDialog::exec ();
  }

private:
  void update_accept_button ()
  {
    button_box_->button (QDialogButtonBox::Ok)->setEnabled (delta_.hasAcceptableInput ());
  }

  QScopedPointer<CandidateKeyFilter> filtered_bands_;

  QComboBox band_;
  FrequencyDeltaLineEdit delta_;
  QLineEdit description_;
  QDialogButtonBox * button_box_;
};

class RearrangableMacrosModel
  : public QStringListModel
{
public:
  Qt::ItemFlags flags (QModelIndex const& index) const override
  {
    auto flags = QStringListModel::flags (index);
    if (index.isValid ())
      {
        // disallow drop onto existing items
        flags &= ~Qt::ItemIsDropEnabled;
      }
    return flags;
  }
};




// Internal implementation of the Configuration class.
// NBMODES-IC8TEM: TCI rigs are "TCI-client1/2" (old names "TCI Client RX1/2").
static bool nbm_is_tci_rig (QString const& name)
{
  return name.startsWith ("TCI-client", Qt::CaseInsensitive) || name.startsWith ("TCI Client", Qt::CaseInsensitive);
}

// IC8TEM-Claude (11/12, voce 41, IC8TEM: «Elenco radio = WSJT-X + JTDX + MSHV»): motore di ogni radio,
// scritto a destra nella tendina Radio. Il testo della voce resta il nome salvato nel .ini (currentText ()
// e' usato in tutto il dialogo), il motore e' solo disegnato accanto.
namespace
{
  int const nbm_rig_engine_role = Qt::UserRole + 41;
  int const nbm_missing_card_role = Qt::UserRole + 42;   // voce 593: nome della scheda audio che manca

  QString nbm_rig_engine_text (nbm::rigs::Engine e)
  {
    switch (e)
      {
      case nbm::rigs::Engine::Hamlib: return QCoreApplication::translate ("Configuration", "Hamlib");
      case nbm::rigs::Engine::Native: return QCoreApplication::translate ("Configuration", "native CAT");
      case nbm::rigs::Engine::IcomLan: return QCoreApplication::translate ("Configuration", "Icom LAN");
      case nbm::rigs::Engine::Tci: return QCoreApplication::translate ("Configuration", "TCI");
      case nbm::rigs::Engine::OmniRig: return QCoreApplication::translate ("Configuration", "OmniRig");
      case nbm::rigs::Engine::DxLab: return QCoreApplication::translate ("Configuration", "DX Lab");
      case nbm::rigs::Engine::Hrd: return QCoreApplication::translate ("Configuration", "HRD");
      default: return {};
      }
  }

  class NbmRigEngineDelegate final
    : public QStyledItemDelegate
  {
  public:
    using QStyledItemDelegate::QStyledItemDelegate;

    void paint (QPainter * painter, QStyleOptionViewItem const& option, QModelIndex const& index) const override
    {
      auto const engine = index.data (nbm_rig_engine_role).toString ();
      if (engine.isEmpty ())
        {
          QStyledItemDelegate::paint (painter, option, index);
          return;
        }
      // il nome si accorcia («…») prima di finire sotto la scritta del motore
      QStyleOptionViewItem opt {option};
      initStyleOption (&opt, index);
      auto const room = opt.rect.width () - QFontMetrics {option.font}.horizontalAdvance (engine) - 24;
      if (room > 0) opt.text = opt.fontMetrics.elidedText (opt.text, Qt::ElideRight, room);
      auto const * style = opt.widget ? opt.widget->style () : QApplication::style ();
      style->drawControl (QStyle::CE_ItemViewItem, &opt, painter, opt.widget);
      painter->save ();
      auto colour = option.palette.color (option.state & QStyle::State_Selected ? QPalette::HighlightedText : QPalette::Text);
      colour.setAlpha (150);
      painter->setPen (colour);
      auto font = option.font;
      if (font.pointSizeF () > 1.) font.setPointSizeF (font.pointSizeF () * 0.9);
      painter->setFont (font);
      painter->drawText (option.rect.adjusted (0, 0, -10, 0), Qt::AlignRight | Qt::AlignVCenter, engine);
      painter->restore ();
    }

    QSize sizeHint (QStyleOptionViewItem const& option, QModelIndex const& index) const override
    {
      auto size = QStyledItemDelegate::sizeHint (option, index);
      auto const engine = index.data (nbm_rig_engine_role).toString ();
      if (!engine.isEmpty ()) size.rwidth () += QFontMetrics {option.font}.horizontalAdvance (engine) + 24;
      return size;
    }
  };
}

class Configuration::impl final
  : public QDialog
{
  friend class TestConfigurationRadio;
  Q_OBJECT;

public:
  using FrequencyDelta = Radio::FrequencyDelta;
  using port_type = Configuration::port_type;
  using audio_info_type = QPair<QAudioDeviceInfo , QList<QVariant> >;

  explicit impl (Configuration * self
                 , QNetworkAccessManager * network_manager
                 , QDir const& temp_directory
                 , QSettings * settings
                 , LogBook * logbook
                 , QWidget * parent);
  ~impl ();

  bool have_rig ();
  bool can_control_rig (char const * command) const;
  void mark_rig_offline ();
  static QString summarize_transceiver_failure (QString const& reason);

  RigFrequencyChangePolicy::Activity frequency_change_activity () const;
  bool frequency_change_allowed (RigFrequencyChangePolicy::ChangeKind) const;
  bool transceiver_frequency (Frequency, RigFrequencyChangePolicy::ChangeKind);
  bool transceiver_tx_frequency (Frequency, RigFrequencyChangePolicy::ChangeKind);
  bool request_frequency (RigFrequency::Request const&, RigFrequencyChangePolicy::ChangeKind);
  void dispatch_frequencies ();
  void handle_frequency_result (RigFrequency::Result const&);
  void handle_frequency_observation (RigFrequency::Evidence const&, bool discovery = false);
  void reproject_frequencies ();
  void transceiver_mode (MODE);
  void transceiver_ptt (bool);
  void transceiver_audio (bool);
  void transceiver_tune (bool);
  void transceiver_period (double);
  void transceiver_blocksize (qint32);
  void transceiver_modulator_start (TxEvidence::TxRequest const&);
  void transceiver_enqueue_jtty_pcm (QByteArray const&, TxAudioQueueEpoch, qint64);
  void transceiver_clear_jtty_pcm (TxAudioQueueEpoch);
  void transceiver_modulator_stop (bool);
  void transceiver_spread (double);
  void transceiver_nsym (int);
  void transceiver_trfrequency (double);
  void transceiver_volume (double);
  void transceiver_txvolume (double, bool = false);
  void sync_transceiver (bool force_signal);

  Q_SLOT int exec () override;
  Q_SLOT void accept () override;
  Q_SLOT void reject () override;
  Q_SLOT void done (int) override;

private:
  typedef QList<QAudioDeviceInfo> AudioDevices;
  struct SettingsFocusPage
  {
    QWidget * page;
    QList<QWidget *> tab_stops;
  };

  bool eventFilter (QObject *, QEvent *) override;
  void showEvent (QShowEvent *) override;
  void register_settings_focus_page (QWidget * page, QList<QWidget *> const& tab_stops);
  QList<QWidget *> current_settings_focus_path () const;
  QList<QWidget *> settings_dialog_buttons () const;
  int settings_focus_index (QList<QWidget *> const& path, QWidget * widget) const;
  bool move_settings_focus (QList<QWidget *> const& path, int current_index, bool reverse);

  void read_settings ();
  void write_settings ();

  void find_audio_devices (bool input = true, bool output = true);
  QAudioDeviceInfo find_audio_device (QAudio::Mode, QComboBox *, QString const& device_name);
  void add_missing_card (QComboBox *, QString const& device_name);   // voce 593
  bool audio_appeared (QAudioDeviceInfo const&, QAudio::Mode);   // voce 593
  void nbm_apply_prefill ();
  QVariantMap nbm_prefill_;
  void load_audio_devices (QAudio::Mode, QComboBox *, QAudioDeviceInfo *);
  void nbm_update_flex_dax ();   // voce 280: riga delle schede DAX di SmartSDR
  void nbm_use_flex_dax ();
  void update_audio_channels (QComboBox const *, int, QComboBox *, bool);

  void load_network_interfaces (CheckableItemComboBox *, QStringList current);
  Q_SLOT void validate_network_interfaces (QString const&);
  QStringList get_selected_network_interfaces (CheckableItemComboBox *);
  Q_SLOT void host_info_results (QHostInfo);
  void check_multicast (QHostAddress const&);
  bool update_udp_destination_error (QLineEdit *, QLabel *);
  // IC8TEM-Claude (9/12, voce 105): indirizzo non valido scritto accanto al campo, senza finestre
  QLabel * new_address_label (QWidget * parent, QString const& name);
  void show_address_problem (QLabel *, QWidget * field, QString const& text);
  void check_n1mm_address ();
  void check_cat_address ();

  void find_tab (QWidget *);

  void initialize_models ();
  bool settings_split () const {return rig_params_.split_mode != TransceiverFactory::split_mode_none;}
  bool split_mode () const
  {
    return
      (WSJT_RIG_NONE_CAN_SPLIT || !rig_is_dummy_) &&
      (satellite_rig_.active ? satellite_rig_.split : settings_split ());   // voce 660
  }
  void satellite_rig (SatelliteRig const&);           // voce 660
  void satellite_nudge ();
  void satellite_nudge_later ();
  MODE settings_mode () const;
  MODE configured_mode () const;
  void send_transceiver (MODE = Transceiver::UNK);
  bool prepare_radio_mode ();
  void handle_mode_status (Transceiver::ModeStatus const&, unsigned);
  void apply_mode_status (Transceiver::ModeStatus const&, unsigned);
  bool hold_usb_reading (Transceiver::ModeStatus const&, unsigned);   // voce 510
  void check_usb_reading ();
  void notify_mode_control (RadioModePolicy::State);
  enum class TestPttState { Idle, Preparing, Active };
  void set_test_ptt_state (TestPttState, QString const& status = {});
  void finish_test_ptt_preparation ();
  void stop_test_ptt ();
  bool open_rig (bool force = false);
  bool rig_restart_required (TransceiverFactory::ParameterPack const&, bool) const;
  bool tx_inhibit_blocks_rig_restart (TransceiverFactory::ParameterPack const&, bool) const;
  void warn_tx_inhibit_restart_blocked ();
  void cat_auto_detect ();
  QPushButton * cat_auto_detect_button_ {nullptr};
  bool cat_auto_detect_running_ {false};
  bool cat_auto_detect_on_show_ {false};
  bool open_rig_failure_reported_ {false};   // voce 479: open_rig ha gia' passato il guasto (riquadro rosso)
  bool have_rig_box_open_ {false};           // voce 479: finestra «Failed to open connection to rig» gia' aperta
  //bool set_mode ();
  void close_rig (bool failed = false);
  TransceiverFactory::ParameterPack gather_rig_data ();
  void enumerate_rigs ();
  void normalize_rig_selections (bool restore = false);
  void set_rig_invariants ();
  enum class RadioValidationError { none, invalid_ptt_method, invalid_ptt_port, invalid_footswitch_port };
  static bool footswitch_port_clashes (QString const& footswitch_port, QString const& cat_serial_port,
                                       TransceiverFactory::PTTMethod, QString const& ptt_port);
  void update_footswitch_controls ();
  RadioValidationError validate_radio_settings ();
  bool validate ();
  void fill_port_combo_box (QComboBox *);
  // IC8TEM-Claude (4/12, impostazioni e decodifiche): elenco delle porte seriali letto una volta per
  // apertura delle Impostazioni (availablePorts su Windows 7 con porte virtuali o Bluetooth costa
  // anche secondi, e si chiamava due volte a ogni apertura: piede + CAT in normalize_rig_selections)
  void refresh_serial_ports ();
  QList<QSerialPortInfo> serial_ports_;
  bool serial_ports_known_ {false};
  // IC8TEM-Claude (4/12, impostazioni e decodifiche): dimensione sul contenuto calcolata una volta
  // (preferredWindowSize passa e impagina tutte le schede); si ricalcola se cambiano carattere,
  // DPI o numero di schede
  QSize preferred_size_cache_;
  QString preferred_size_key_;

  void delete_frequencies ();
  void load_frequencies ();
  void merge_frequencies ();
  void save_frequencies ();
  void reset_frequencies ();
  void insert_frequency ();
  void show_suggested_frequencies ();
  void refresh_suggestion_notice ();
  void dismiss_suggestions ();
  void persist_seen_suggestions ();
  void size_frequency_table_columns();

    FrequencyList_v2_101::FrequencyItems read_frequencies_file (QString const&);

  void delete_stations ();
  void insert_station ();
  void handle_cloudlog_connection_check_result (Cloudlog::ConnectionCheckResult const& result);
  void set_cloudlog_station_profiles (QList<Cloudlog::StationProfile> const& profiles);
  qint32 cloudlog_station_profile_id () const;

  Q_SLOT void on_font_push_button_clicked ();
  Q_SLOT void on_decoded_text_font_push_button_clicked ();
  Q_SLOT void on_PTT_port_combo_box_currentTextChanged (QString const&);
  Q_SLOT void on_CAT_port_combo_box_currentTextChanged (QString const&);
  Q_SLOT void on_CAT_serial_baud_combo_box_currentIndexChanged (int);
  Q_SLOT void on_CAT_poll_interval_spin_box_valueChanged (int);
  Q_SLOT void on_test_CAT_push_button_clicked ();
  Q_SLOT void on_test_PTT_push_button_clicked (bool checked);
  Q_SLOT void on_pbTestCloudlog_clicked ();
  Q_SLOT void on_cbCloudlog_toggled (bool checked);
  Q_SLOT void on_cbCloudlogRadio_toggled (bool checked);
  Q_SLOT void on_cbEQSL_toggled (bool checked);
  Q_SLOT void on_force_DTR_combo_box_currentIndexChanged (int);
  Q_SLOT void on_force_RTS_combo_box_currentIndexChanged (int);
  Q_SLOT void on_rig_combo_box_currentIndexChanged (int);
  Q_SLOT void on_refresh_push_button_clicked ();
  Q_SLOT void on_tci_audio_check_box_clicked(bool checked);
  Q_SLOT void on_TCI_spin_box_valueChanged(double a);
  Q_SLOT void on_add_macro_push_button_clicked (bool = false);
  Q_SLOT void on_delete_macro_push_button_clicked (bool = false);
  Q_SLOT void on_move_macro_up_push_button_clicked (bool = false);
  Q_SLOT void on_move_macro_down_push_button_clicked (bool = false);
  Q_SLOT void on_grid_line_edit_editingFinished ();
  Q_SLOT void on_latitude_line_edit_editingFinished ();
  Q_SLOT void on_longitude_line_edit_editingFinished ();
  void update_home_coordinates_style ();
  Q_SLOT void on_add_macro_line_edit_editingFinished ();
  Q_SLOT void delete_macro ();
  void delete_selected_macros (QModelIndexList);
  void move_selected_macros (int);
  void move_selected_highlighting_rule (int);
  void after_CTY_downloaded();
  void set_CTY_DAT_version(QString const& version);
  void error_during_CTY_download (QString const& reason);
  void after_CALL3_downloaded();
  void error_during_CALL3_download (QString const& reason);
  void read_CALL3_version();
  Q_SLOT void on_udp_server_line_edit_textChanged (QString const&);
  Q_SLOT void on_udp_server_line_edit_editingFinished ();
  Q_SLOT void on_save_path_select_push_button_clicked (bool);
  Q_SLOT void on_azel_path_select_push_button_clicked (bool);
  Q_SLOT void on_calibration_intercept_spin_box_valueChanged (double);
  Q_SLOT void handle_leavingSettings ();
  Q_SLOT void on_calibration_slope_ppm_spin_box_valueChanged (double);
  Q_SLOT void handle_transceiver_tciframeswritten (qint64);
  Q_SLOT void handle_transceiver_tci_mod_active (bool);
  Q_SLOT void handle_transceiver_update (TransceiverState const&, unsigned sequence_number);
  Q_SLOT void handle_transceiver_failure (QString const& reason);
  Q_SLOT void on_DXCC_check_box_toggled (bool);
  void update_DXCC_control_availability ();
  Q_SLOT void on_PWR_and_SWR_check_box_toggled (bool);
  void update_PWR_and_SWR_control_availability ();
  void apply_color_preset (DecodeHighlightingModel::ColorPreset const& preset);
  void reset_highlighting (QString const& confirmation, DecodeHighlightingModel::HighlightItems const& items);
  QString adif_log_path (QString const& custom) const
  {
    return custom.isEmpty () ? writable_file_path (writeable_data_dir_, "nbmodes_log.adi") /* IC8TEM */ : custom;
  }
  Q_SLOT void on_move_highlighting_up_push_button_clicked (bool = false);
  Q_SLOT void on_move_highlighting_down_push_button_clicked (bool = false);
  Q_SLOT void on_rescan_log_push_button_clicked (bool);
  Q_SLOT void on_history_sources_push_button_clicked (bool);
  // IC8TEM-Claude (22/12, voce 560, IW1DQS): casella «Usa anche l'ADIF di un altro programma» in Log e LoTW
  void nbm_other_adif_build ();
  void nbm_other_adif_show ();                     // dalla lista delle fonti in modifica alla casella
  void nbm_other_adif_change (bool on, bool pick); // dalla casella alla lista, vale con OK
  QCheckBox * nbm_other_adif_check_ {nullptr};
  QLineEdit * nbm_other_adif_line_ {nullptr};
  QString next_other_adif_path_;
  // IC8TEM-Claude (28/12, voce 805, IZ8ESX): «Aggiungi anche li' i miei QSO nuovi» (logbook/NbmOtherAdifAppend.hpp)
  QCheckBox * nbm_other_append_check_ {nullptr};
  bool next_other_append_ {false};
  bool other_append_touched_ {false};   // cambiata adesso dall'operatore: se no un nominativo nuovo non eredita la scelta
  Q_SLOT void on_CTY_download_button_clicked (bool);
  Q_SLOT void on_CALL3_download_button_clicked (bool);
  Q_SLOT void on_CALL3_EME_download_button_clicked (bool);
  Q_SLOT void on_LotW_CSV_fetch_push_button_clicked (bool);
  Q_SLOT void on_hamlib_download_button_clicked (bool);
  Q_SLOT void on_revert_update_button_clicked (bool);
  void error_during_hamlib_download (QString const& reason);
  void after_hamlib_downloaded();
  void display_file_information();
  void check_visibility();

  Q_SLOT void on_cbx2ToneSpacing_toggled (bool);
  Q_SLOT void on_cbx4ToneSpacing_toggled (bool);
  Q_SLOT void on_prompt_to_log_check_box_toggled (bool);
  Q_SLOT void on_cbAutoLog_toggled (bool);
  void update_logging_control_availability ();
  Q_SLOT void on_Field_Day_Exchange_editingFinished ();
  Q_SLOT void on_RTTY_Exchange_editingFinished ();
  Q_SLOT void on_OTPUrl_textEdited (QString const&);
  Q_SLOT void on_OTPSeed_textEdited (QString const&);
  Q_SLOT void on_cbSortAlphabetically_clicked(bool);
  Q_SLOT void on_cbHideCARD_clicked(bool);
  Q_SLOT void on_Contest_Name_editingFinished ();
  Q_SLOT void on_Blacklist1_editingFinished ();
  Q_SLOT void on_Blacklist2_editingFinished ();
  Q_SLOT void on_Blacklist3_editingFinished ();
  Q_SLOT void on_Blacklist4_editingFinished ();
  Q_SLOT void on_Blacklist5_editingFinished ();
  Q_SLOT void on_Blacklist6_editingFinished ();
  Q_SLOT void on_Blacklist7_editingFinished ();
  Q_SLOT void on_Blacklist8_editingFinished ();
  Q_SLOT void on_Blacklist9_editingFinished ();
  Q_SLOT void on_Blacklist10_editingFinished ();
  Q_SLOT void on_Blacklist11_editingFinished ();
  Q_SLOT void on_Blacklist12_editingFinished ();
  Q_SLOT void on_Whitelist1_editingFinished ();
  Q_SLOT void on_Whitelist2_editingFinished ();
  Q_SLOT void on_Whitelist3_editingFinished ();
  Q_SLOT void on_Whitelist4_editingFinished ();
  Q_SLOT void on_Whitelist5_editingFinished ();
  Q_SLOT void on_Whitelist6_editingFinished ();
  Q_SLOT void on_Whitelist7_editingFinished ();
  Q_SLOT void on_Whitelist8_editingFinished ();
  Q_SLOT void on_Whitelist9_editingFinished ();
  Q_SLOT void on_Whitelist10_editingFinished ();
  Q_SLOT void on_Whitelist11_editingFinished ();
  Q_SLOT void on_Whitelist12_editingFinished ();
  Q_SLOT void on_Pass1_editingFinished ();
  Q_SLOT void on_Pass2_editingFinished ();
  Q_SLOT void on_Pass3_editingFinished ();
  Q_SLOT void on_Pass4_editingFinished ();
  Q_SLOT void on_Pass5_editingFinished ();
  Q_SLOT void on_Pass6_editingFinished ();
  Q_SLOT void on_Pass7_editingFinished ();
  Q_SLOT void on_Pass8_editingFinished ();
  Q_SLOT void on_Pass9_editingFinished ();
  Q_SLOT void on_Pass10_editingFinished ();
  Q_SLOT void on_Pass11_editingFinished ();
  Q_SLOT void on_Pass12_editingFinished ();
  Q_SLOT void on_Territory1_editingFinished ();
  Q_SLOT void on_Territory2_editingFinished ();
  Q_SLOT void on_Territory3_editingFinished ();
  Q_SLOT void on_Territory4_editingFinished ();
  Q_SLOT void on_highlight_orange_callsigns_editingFinished ();
  Q_SLOT void on_highlight_blue_callsigns_editingFinished ();
  Q_SLOT void on_voices_combo_box_currentIndexChanged (int);
  Q_SLOT void on_pb_test_alerts_clicked (bool);
  void read_voices ();
  void read_voice_directory ();

  // typenames used as arguments must match registered type names :(
  Q_SIGNAL void start_transceiver (unsigned seqeunce_number) const;
  Q_SIGNAL void set_transceiver (Transceiver::TransceiverState const&,
                                 unsigned sequence_number) const;
  Q_SIGNAL void stop_transceiver () const;
  Q_SIGNAL void power_off_transceiver () const;   // voce 413: solo alla chiusura di NBMODES, prima di stop
  Q_SIGNAL void release_ptt_transceiver () const;  // voce 494: dal cane da guardia, finestra ferma in TX
  Q_SIGNAL void enqueue_jtty_pcm (QByteArray const&, TxAudioQueueEpoch, qint64) const;
  Q_SIGNAL void clear_jtty_pcm (TxAudioQueueEpoch) const;
  Q_SIGNAL void receive_discontinuity (JttyReceiveReason) const;
  Q_SIGNAL void receive_stop_reason (JttyReceiveReason) const;
  Q_SIGNAL void agc_off () const;
  Q_SIGNAL void rf_power_query () const;          // NBMODES (voce 47)
  Q_SIGNAL void rf_power_set (int percent) const; // NBMODES (voce 47)
  Q_SIGNAL void rx_gain_step (int step_db) const; // NBMODES (voce 91)
  Q_SIGNAL void rx_gain_band (QString const& band) const; // IC8TEM-Claude (11/12, voce 256)
  Q_SIGNAL void rx_gain_restore () const;         // NBMODES (voce 91)
  Q_SIGNAL void receive_drain (quint64 requestId) const;

  PerformanceTrace::Phase construction_trace_;
  Configuration * const self_;  // back pointer to public interface

  QThread * transceiver_thread_;
  // IC8TEM-Claude (17/12, voce 479, IK0LYL): «ping» vuoto al thread della radio ogni 5 s (cat_watch_tick)
  QObject * cat_ping_marker_ {nullptr};
  nbm::cat::ThreadWatch cat_watch_;
  QElapsedTimer cat_watch_clock_;
  void cat_watch_tick ();
  // IC8TEM-Claude (22/12, voce 556, IZ1KGY: «un pò lento il collegamento al "Test CAT"»): avanzamento sotto il pulsante
  // se dura piu' di 1 s, e una riga nel registro con la durata di ogni passaggio (Transceiver/NbmCatTiming.hpp)
  QTimer * cat_open_timer_ {nullptr};
  bool cat_open_late_logged_ {false};
  QString cat_open_label_;   // radio, porta e velocita' dell'apertura in corso, per il registro
  static QString cat_open_step_text (nbm::cat::OpenTiming::Step);
  void cat_open_tick ();
  void cat_open_finished (bool online);
  QString cat_open_line (nbm::cat::OpenTiming::Report const&, bool online, bool test) const;   // vuota: niente nel registro
  QString cat_open_message_;  // testo messo sotto il pulsante dal Test CAT: si toglie solo se e' ancora quello
  void cat_open_show (QString const&);
  void cat_open_hide ();
  // IC8TEM-Claude (17/12, voce 485): blocco della radio fra istanze (stessa COM o stesso host:porta#RX TCI)
  nbm::rigshare::Session rig_share_;
  std::unique_ptr<QLockFile> rig_share_lock_;
  bool rig_listen_only_ {false};
  // IC8TEM-Claude (18/12, voce 491): la radio aperta adesso e' la «None» del solo ascolto (Test CAT non verde); un Test
  // CAT su una radio libera con le Impostazioni aperte lascia il solo ascolto «in sospeso» fino all'OK
  bool rig_opened_listen_only_ {false};
  bool rig_listen_off_pending_ {false};
  QString rig_share_key (TransceiverFactory::ParameterPack const& data) const;
  void rig_share_settle_pending (TransceiverFactory::ParameterPack const& committed, char const * how);
  bool rig_share_apply (TransceiverFactory::ParameterPack& data);
  void rig_share_release (char const * why);
  TransceiverFactory transceiver_factory_;
  QList<QMetaObject::Connection> rig_connections_;

  QScopedPointer<Ui::configuration_dialog> ui_;
  QList<SettingsFocusPage> settings_focus_pages_;

  QNetworkAccessManager * network_manager_;
  QSettings * settings_;
  QString ui_language_preference_;
  bool use_default_geometry_ {false};
  LogBook * logbook_;

  QDir doc_dir_;
  QDir data_dir_;
  QDir temp_dir_;
  QDir writeable_data_dir_;
  QDir default_save_directory_;
  QDir save_directory_;
  QDir default_azel_directory_;
  QDir azel_directory_;

  QFont font_;
  QFont next_font_;

  QFont decoded_text_font_;
  QFont next_decoded_text_font_;

  LotWUsers lotw_users_;
  Cloudlog cloudlog_;

  bool restart_sound_input_device_;
  bool restart_sound_output_device_;
  bool restart_tci_device_;

  Type2MsgGen type_2_msg_gen_;

  QStringListModel macros_;
  NbmTxMacrosPanel * nbm_tx_macros_panel_ {nullptr};   // voce 427
  int nbm_current_activity () const;
  RearrangableMacrosModel next_macros_;
  QAction * macro_delete_action_;

  Bands bands_;
  IARURegions regions_;
  IARURegions::Region region_;
  Modes modes_;
  FrequencyList_v2_101 frequencies_;
  FrequencyList_v2_101 next_frequencies_;
  StationList stations_;
  StationList next_stations_;
  FrequencyAdapter frequency_adapter_;
  RadioModePolicy radio_mode_policy_;
  MODE observed_mode_ = Transceiver::UNK;   // IC8TEM-Claude (18/12, voce 497): ultimo modo letto dal CAT
  // IC8TEM-Claude (22/12, voce 510): USB letto dalla radio in DATA, da confermare (nbm::rigmode::UsbHold)
  nbm::rigmode::UsbHold usb_hold_;
  QTimer * usb_hold_timer_ {nullptr};
  unsigned usb_hold_sequence_ {0};
  quint64 usb_hold_generation_ {0};
  TestPttState test_ptt_state_ = TestPttState::Idle;
  Frequency observed_rx_frequency_ = 0;
  bool reread_rx_frequency_ = false;   // voce 660: in memoria c'e' una frequenza letta prima di un cambio interrotto
  bool deferred_frequency_retry_scheduled_ = false;
  std::function<RigFrequencyChangePolicy::Activity ()> frequency_activity_provider_;
  quint64 legacy_frequency_id_ = quint64 {1} << 63;
  std::array<RigFrequencyChangePolicy::ChangeKind, 2> frequency_kinds_ {{
    RigFrequencyChangePolicy::ChangeKind::TxPathCorrection,
    RigFrequencyChangePolicy::ChangeKind::TxPathCorrection}};

  QAction * frequency_delete_action_;
  QAction * frequency_insert_action_;
  QAction * load_frequencies_action_;
  QAction * save_frequencies_action_;
  QAction * merge_frequencies_action_;
  QAction * reset_frequencies_action_;
  QAction * suggested_frequencies_action_;
  FrequencyDialog * frequency_dialog_;
  QFrame * suggestions_notice_ {nullptr};
  QLabel * suggestions_notice_label_ {nullptr};
  QPushButton * suggestions_browse_button_ {nullptr};
  QPushButton * suggestions_dismiss_button_ {nullptr};
  FrequencySuggestions::NoticeState suggestion_notice_state_;

  QAction station_delete_action_;
  QAction station_insert_action_;
  StationDialog * station_dialog_;

  DecodeHighlightingModel decode_highlighing_model_;
  DecodeHighlightingModel next_decode_highlighing_model_;
  // NBMODES (C5): colori propri per gruppo di bande (HF, VHF, UHF, Up); assente = colori generali
  QHash<QString, DecodeHighlightingModel::HighlightItems> group_items_;
  QHash<QString, DecodeHighlightingModel::HighlightItems> next_group_items_;
  DecodeHighlightingModel::HighlightItems next_general_items_;
  QString editing_group_;
  QComboBox * group_combo_ {nullptr};
  nbm::NotifyPage * notify_page_ {nullptr};
  nbm::ExtrasPage * extras_page_ {nullptr};          // voci 230-237: scheda «Varie»
  nbm::CpuLoadPage * cpu_load_page_ {nullptr};       // voce 531: linguetta «CPU LOAD»
  nbm::CfgMore * nbm_more_ {nullptr};                // voce 526: chiavi NBM/ portate nelle linguette
  void nbm_more_build ();                            // voce 526: crea e colloca i controlli
  void nbm_more_ensure ();                           // voce 526: li crea alla prima apertura (non all'avvio)
  QString nbm_pending_box_;                          // voce 679: riquadro da mostrare alla prossima apertura
  void nbm_show_pending_box ();
  QCheckBox * nbm_tci_on_ {nullptr};                 // voce 526: NBM/TciServer (casella in Segnalazione)
  QSpinBox * nbm_rigctld_port_ {nullptr};            // voce 526: NBM/RigctldPort
  nbm::SettingsSearch * settings_search_ {nullptr};  // voce 233
  // voce 855: linguette interne della scheda Frequenze e filtri della tabella
  void nbm_freq_build_tabs ();
  void nbm_freq_filter_apply ();
  QModelIndexList nbm_freq_selected_rows () const;   // solo le righe che si vedono
  QTabWidget * nbm_freq_tabs_ {nullptr};
  QVBoxLayout * nbm_freq_bands_layout_ {nullptr};
  QComboBox * nbm_freq_band_ {nullptr};
  QComboBox * nbm_freq_mode_ {nullptr};
  nbm::Qo100Page * qo100_page_ {nullptr};   // IC8TEM-Claude (9/12, QO-100)
  QCheckBox * log_current_call_ {nullptr};   // 1/12: filtro del log come JTDX
  QList<QCheckBox *> nbm_band_shown_;   // IC8TEM-Claude (9/12, voce 18): bande mostrate (NBM/HiddenBands), una per banda
  QDoubleSpinBox * nbm_swr_limit_ {nullptr};   // IC8TEM-Claude (10/12, voce 184): soglia SWR (NBM/SwrLimit x100, anche in Strumenti)
  // IC8TEM-Claude (19/12, voce 525 e seguito): parametri del server TCI (NBM/TciServerPort, NBM/TciServerLan...)
  nbm::TciServerParamsEditor * nbm_tci_params_ {nullptr};
  bool nbm_tci_server_port_ok (bool show);
  QSpinBox * nbm_swr_hold_ {nullptr};          // IC8TEM-Claude (10/12, voce 184): secondi sopra soglia (NBM/SwrHoldS)
  QCheckBox * nbm_fsk441_n_ {nullptr};   // IC8TEM-Claude (11/12, voce 210): secondo decoder FSK441 «N» (NBM/Fsk441MotoreN)
  QSpinBox * nbm_ms_giveup_ {nullptr};   // IC8TEM-Claude (6/12, voce 9b): QSO random MS, minuti senza ping poi CQ (NBM/MsGiveUpMin)
  QSpinBox * nbm_dx_not_decoded_ {nullptr};        // IC8TEM-Claude (11/12, voce 250): NBM/DxNotDecodedPeriods
  QCheckBox * nbm_ft4_reply_late_ {nullptr};       // IC8TEM-Claude (24/12, voce 747): NBM/Ft4ReplyLate
  QCheckBox * nbm_tx_on_dx_freq_ {nullptr};        // IC8TEM-Claude (17/12, voce 482, IK0NHT): NBM/AllowTxOnDxFreq
  QCheckBox * nbm_dx_not_decoded_wait_ {nullptr};  // IC8TEM-Claude (11/12, IK0NHT): poi attendi il DX (NBM/DxNotDecodedWait)
  QCheckBox * nbm_hold_dx_busy_ {nullptr};         // voce 251: NBM/HoldWhenDxBusy
  QCheckBox * nbm_strict_directed_cq_ {nullptr};   // voce 251: NBM/StrictDirectedCq
  QCheckBox * nbm_autoseq_repeats_cq_ {nullptr};   // O10: finite le ripetizioni, CQ (acceso) o stop della TX (spento, di serie)
  QSpinBox * nbm_autoseq_repeats_ {nullptr};   // IC8TEM-Claude (5/12 notte): ripetizioni senza risposta, poi CQ (NBM/AutoSeqRepeats)
  QComboBox * nbm_screen_size_ {nullptr};   // IC8TEM-Claude (5/12): Schermo automatico / piccolo / normale (NBM/ScreenSize)
  // IC8TEM-Claude (24/12, voce 774): Q65 e JT65 sempre liberi, la casella resta solo per JTTY
  QCheckBox * nbm_exp_jtty_ {nullptr};   // voce 544: JTTY sbloccato (MultiSettings/NbmModoSperimentaleJTTY)
  QCheckBox * lotw_since_on_ {nullptr};      // 1/12: utenti LoTW solo se l'ultimo caricamento e' da una data in poi
  QDateEdit * lotw_since_date_ {nullptr};
  // IC8TEM-Claude (29/12, voce 827, DD0VF): data limite in piu', anche futura; spenta di serie (Network/NbmLotwWindow.hpp)
  QCheckBox * lotw_until_on_ {nullptr};
  QDateEdit * lotw_until_date_ {nullptr};
  nbm::LotwWindow nbm_lotw_window (int spinDays) const
  {
    return nbm::lotwWindow (spinDays, settings_->value ("NBM/LotwSinceOn", false).toBool (), settings_->value ("NBM/LotwSince").toDate (),
                            settings_->value ("NBM/LotwUntilOn", false).toBool (), settings_->value ("NBM/LotwUntil").toDate (),
                            QDate::currentDate ());
  }
  void nbm_lotw_enable ()   // i giorni contano solo senza date
  {
    lotw_since_date_->setEnabled (lotw_since_on_->isChecked ());
    lotw_until_date_->setEnabled (lotw_until_on_->isChecked ());
    ui_->LotW_days_since_upload_spin_box->setEnabled (!lotw_since_on_->isChecked () && !lotw_until_on_->isChecked ());
  }
  QLineEdit * log_filter_from_ {nullptr};
  QCheckBox * group_separate_ {nullptr};
  void nbm_stash_group ();
  void nbm_cpu_load_bind_own ();   // voce 531: righe della linguetta «CPU LOAD» agganciate alle caselle di qui
  void nbm_load_group (QString const& group);
  std::map<QString, std::unique_ptr<DecodeHighlightingModel>> group_models_;
  void nbm_rebuild_group_models ()
  {
    group_models_.clear ();
    for (auto it = group_items_.cbegin (); it != group_items_.cend (); ++it)
      {
        auto m = std::make_unique<DecodeHighlightingModel> ();
        m->items (it.value ());
        group_models_.emplace (it.key (), std::move (m));
      }
  }
  bool highlight_by_mode_;
  bool best_sp_new_dxcc_ {true};
  bool best_sp_new_call_on_band_ {true};
  QString adif_log_file_;
  QString next_adif_log_file_;
  QStringList supplemental_history_files_;
  QStringList next_supplemental_history_files_;
  HistoryFolders supplemental_history_folders_;
  HistoryFolders next_supplemental_history_folders_;
  QString worked_before_status_;
  QString worked_before_errors_;
  bool highlight_only_fields_;
  bool include_WAE_entities_;
  bool highlight_73_;
  bool highlight_orange_;
  bool highlight_blue_;
  bool bSpecialOp_;
  bool alternate_erase_button_;
  bool show_country_names_;
  int LotW_days_since_upload_;
  int voice_;

  TransceiverFactory::ParameterPack rig_params_;
  TransceiverFactory::ParameterPack saved_rig_params_;
  TransceiverFactory::Capabilities::PortType last_port_type_;
  bool rig_is_dummy_;
  bool rig_answered_ {false};   // voce 579: la radio ha dato una frequenza da quando e' stata aperta
  bool rig_opened_none_ {false};   // voce 591: la radio aperta adesso e' «None» (rig_is_dummy_ e' quella confermata con OK)
  bool rig_awaits_frequency () const   // voce 591
  {
    return nbm::norigtx::awaitsFrequency (rig_active_, rig_opened_none_, rig_is_dummy_, rig_answered_);
  }
  RigFrequency::Ranges rig_tuning_ranges_;
  bool rig_ranges_known_ {false};      // set by the rig's own online update
  bool rig_ranges_fixed_ {false};      // tests only: ranges set by hand
  bool rig_range_override_ {false};    // FreqCal's "Ignore range" box
  bool is_tci_;
  nbm::IcomLanBox * icomlan_box_ {nullptr};   // NBMODES-IC8TEM (voce 68): riquadro Icom LAN della scheda Radio
  QLabel * flex_dax_label_ {nullptr};   // NBMODES-IC8TEM (voce 280): riga e pulsante sotto le schede audio
  QPushButton * flex_dax_button_ {nullptr};
  nbm::flex::Advice flex_dax_advice_ {nbm::flex::Advice::None, {}, {}};
  QStringList flex_dax_inputs_;    // elenco delle schede, letto solo con una radio Flex
  QStringList flex_dax_outputs_;
  bool flex_dax_listed_ {false};
  bool flex_dax_applied_ {false};  // «Usa le DAX» premuto: Annulla rimette le schede salvate
  QString tci_ports_[2];   // NBMODES-IC8TEM: indirizzo di TCI-client1 e TCI-client2
  int tci_client_index (QString const& rig) const {return rig.endsWith ('2') ? 1 : 0;}
  bool rig_active_;
  // IC8TEM-Claude (22/12, voci 661 e 662): casella della taratura cambiata, con OK la radio si riapre. Prima si metteva
  // rig_active_ falso con la radio ancora collegata: lo spegnimento del PTT a fine messaggio (o del Test PTT) si perdeva e
  // la radio restava in trasmissione; col TCI restava a video l'avviso «la radio trasmette ma NBMODES no»
  bool calibration_touched_ {false};
  bool rf_power_asked_ {false};   // NBMODES (voce 47): potenza RF gia' letta dopo l'apertura della radio
  bool tx_inhibit_active_ {false};
  bool tx_inhibit_status_forwarded_ {false};
  quint64 tx_inhibit_generation_ {0};
  bool have_rig_;
  bool rig_changed_;
  TransceiverState cached_rig_state_;
  nbm::RigStateLog rig_state_log_;   // voce 522
  int rig_resolution_;          // see Transceiver::resolution signal
  CalibrationParams calibration_;
  bool frequency_calibration_disabled_; // not persistent
  unsigned transceiver_command_number_;
  bool initializing_models_;
  QString dynamic_grid_;

  // configuration fields that we publish
  QString my_callsign_;
  QString my_grid_;
  double home_latitude_ {0.};
  double home_longitude_ {0.};
  bool have_home_coordinates_ {false};
  QString FD_exchange_;
  QString RTTY_exchange_;
  QString Contest_Name_;
  QString Blacklist1_;
  QString Blacklist2_;
  QString Blacklist3_;
  QString Blacklist4_;
  QString Blacklist5_;
  QString Blacklist6_;
  QString Blacklist7_;
  QString Blacklist8_;
  QString Blacklist9_;
  QString Blacklist10_;
  QString Blacklist11_;
  QString Blacklist12_;
  QString Whitelist1_;
  QString Whitelist2_;
  QString Whitelist3_;
  QString Whitelist4_;
  QString Whitelist5_;
  QString Whitelist6_;
  QString Whitelist7_;
  QString Whitelist8_;
  QString Whitelist9_;
  QString Whitelist10_;
  QString Whitelist11_;
  QString Whitelist12_;
  QString Pass1_;
  QString Pass2_;
  QString Pass3_;
  QString Pass4_;
  QString Pass5_;
  QString Pass6_;
  QString Pass7_;
  QString Pass8_;
  QString Pass9_;
  QString Pass10_;
  QString Pass11_;
  QString Pass12_;
  QString Territory1_;
  QString Territory2_;
  QString Territory3_;
  QString Territory4_;
  QString highlight_orange_callsigns_;
  QString highlight_blue_callsigns_;
  QString hamlib_backed_up_;
  QString cloudLogApiUrl_;
  QString cloudLogApiKey_;
  QString cloudLogApiKeyStored_;   // voce 203: ultima chiave scritta nel portachiavi
  bool cloudLogApiKeyInKeychain_ {false};   // voce 203: vero solo se la chiave attuale e' davvero nel portachiavi
  // IC8TEM-Claude (22/12, voce 650): il suo posto nel portachiavi. Era uno solo: la chiave scritta in un profilo completo cancellava
  // quella degli altri. Resta quello comune finche' un altro profilo non ne mette una diversa
  QString cloudLogKeyAccount_;
  void own_cloudlog_account ();
  nbm::WavelogKey cloudLogApiKeyReader_;     // voce 604: senza indirizzo niente portachiavi all'avvio
  QString cloudLogRadioName_;
  QDir voice_directory_;
  bool send_to_eqsl_;
  QString eqsl_username_;
  QString eqsl_passwd_;
  QString eqsl_nickname_;

  QString OTPUrl_;
  QString OTPSeed_;
  bool  OTPEnabled_;
  bool  ShowOTP_;
  qint32 OTPinterval_;

  qint32 id_interval_;
  qint32 align_steps_;
  qint32 align_steps2_;
  qint32 ntrials_;
  qint32 volume_;
  qint32 aggressive_;
  qint32 RxBandwidth_;
  qint32 cloudLogStationID_;
  bool PWR_and_SWR_;
  // IC8TEM-Claude (16/12, voce 413, IZ0BTV): accensione all'avvio e spegnimento alla chiusura via CAT, come JTDX
  // (stesse chiavi RigPower e RigPower_off). power_on_done_: l'accensione si chiede alla sola prima apertura.
  bool rig_power_on_ {false};
  bool rig_power_off_ {false};
  bool power_on_done_ {false};
  bool rig_emulates_split_ {false};   // voce 455: la radio aperta e' avvolta nel «Fake It»
  SatelliteRig satellite_rig_;        // voce 660: banda satellite scelta
  bool satellite_due_ {false};        // il cambio non e' ancora andato alla radio
  QTimer * satellite_timer_ {nullptr};
  bool rig_sets_tx_mode_ {false};
  bool power_on_now_ {false};
  // spenta a mano (Strumenti): il CAT resta chiuso, niente riaperture da sole (cambio di banda, QSY, riprova
  // dopo un errore) finche' l'utente non sceglie Accendi, preme OK nelle Impostazioni o il pulsante della frequenza
  bool manual_off_ {false};   // accensione chiesta a mano (Strumenti): vale per l'apertura che segue
  int power_off_decision (bool wanted, bool tx_busy, bool shared) const;
  static QString power_off_reason (int decision);
  void power_off_and_close (bool wait);
  bool power_on_capable (QString const& rig) const;
  bool power_off_capable (QString const& rig) const;
  void update_rig_power_availability ();
  bool check_SWR_;
  double degrade_;
  double txDelay_;
  bool tci_audio_;      // NBMODES: receive audio via TCI
  bool tci_tx_audio_;   // NBMODES: transmit audio via TCI
  bool tci_for (QAudio::Mode mode) const {return is_tci_ && (QAudio::AudioInput == mode ? tci_audio_ : tci_tx_audio_);}
  bool id_after_73_;
  bool tx_frequency_corrections_allowed_;
  bool progressBar_red_;
  bool spot_to_psk_reporter_;
  bool psk_reporter_tcpip_;
  bool livecq_upload_ {false};   // voce 811
  bool monitor_off_at_startup_;
  bool monitor_last_used_;
  bool log_as_RTTY_;
  bool report_in_comments_;
  // IC8TEM-Claude (4/12, da JTDX): distanza nel commento del log (distanceToComments)
  bool distance_in_comments_;
  // IC8TEM-Claude (22/12, voce 553, DK5EW: «Better allways log 144.174»): nel log la dial RX, senza l'audio
  bool log_dial_frequency_;
  bool specOp_in_comments_;
  bool prompt_to_log_;
  bool autoLog_;
  bool contestingOnly_;
  bool ZZ00_;
  bool log4digitGrids_;
  bool decodes_from_top_;
  bool insert_blank_;
  bool detailed_blank_;
  bool DXCC_;
  bool gridMap_;
  bool gridMapAll_;
  bool ppfx_;
  bool miles_;
  bool quick_call_;
  // IC8TEM-Claude (4/12, da JTDX): doppio clic copia il nominativo DX negli appunti (CallsignToClipboard)
  bool call_to_clipboard_;
  bool disable_TX_on_73_;
  bool force_call_1st_;
  bool alternate_bindings_;
  int watchdog_;
  int tune_watchdog_time_;
  bool tune_watchdog_;
  bool footswitch_enabled_ {false};
  QString footswitch_port_;
  int footswitch_pin_ {0};
  bool TX_messages_;
  bool enable_VHF_features_;
  bool decode_at_52s_;
  bool kHz_without_k_;
  bool button_coloring_disabled_;
  bool Wait_features_enabled_;
  bool showDistance_;
  bool showAzimuth_;
  bool align_;
  bool repeat_Tx_;
  bool auto_astro_;
  bool single_decode_;
  bool twoPass_;
  bool bSuperFox_;
  bool Individual_Contest_Name_;
  bool NCCC_Sprint_;
  bool Blacklisted_;
  bool Whitelisted_;
  bool AlwaysPass_;
  bool filters_for_Wait_and_Pounce_only_;
  bool filters_for_word2_;
  bool twoDays_;
  bool bCloudLog_;
  bool cloudLogRadioEnabled_;
  int  SelectedActivity_;
  bool x2ToneSpacing_;
  bool x4ToneSpacing_;
  bool use_dynamic_grid_;
  QString opCall_;
  QString udp_server_name_;
  bool udp_server_name_edited_;
  QLabel * udp_server_format_label_ {nullptr};    // voce 105
  QLabel * n1mm_server_format_label_ {nullptr};
  QLabel * cat_address_label_ {nullptr};
  int dns_lookup_id_;
  port_type udp_server_port_;
  QStringList udp_interface_names_;
  QString loopback_interface_name_;
  int udp_TTL_;
  QString n1mm_server_name_;
  port_type n1mm_server_port_;
  bool broadcast_to_n1mm_;
  bool accept_udp_requests_;
  bool udpWindowToFront_;
  bool udpWindowRestore_;
  bool udp_no_low_confidence_;   // IC8TEM-Claude (4/12, da JTDX)
  bool udp_cq_and_me_only_;   // IC8TEM-Claude (4/12, da JTDX)
  bool udp_id_wsjtx_ {false};   // IC8TEM-Claude (11/12, IW1DQS, EasyLog): nome del client UDP «WSJT-X»
  DataMode data_mode_;
  bool bLowSidelobes_;
  bool sortAlphabetically_;
  bool hideCARD_;
  void nbm_log_audio_card_filter () const;   // IC8TEM-Claude (16/12, voce 449, IW1ACL): riga del registro
  bool AzElExtraLines_;
  bool pwrBandTxMemory_;
  bool pwrBandTuneMemory_;
  bool highlight_DXcall_;
  bool clear_DXcall_;
  bool highlight_DXgrid_;
  bool clear_DXgrid_;
  // IC8TEM-Claude (4/12, da JTDX): DX Call e DX Grid vuoti all'uscita (ClearCallGridExit)
  bool clear_dx_on_exit_;
  bool tci_auto_agc_ {false};               // IC8TEM-Claude (9/12, voce 91, IZ0JNY): NBM/TciAutoAgc
  QCheckBox * tci_agc_check_box_ {nullptr};
  QWidget * tci_sr_row_ {nullptr};                 // IC8TEM-Claude (11/12, voce 254): ritardo dell'audio TX TCI
  QSpinBox * tci_tx_buffer_spin_ {nullptr};        // NBM/TciTxBufferMs  // pagina Radio, sotto il riquadro CAT, solo con TCI
  QCheckBox * tci_audio12k_check_ {nullptr};       // NBM/TciAudio12k (12/12, JTDX rc8): audio TCI a 12000 Hz
  bool tci_sent12k_loaded_ {false};                // NBM/TciAudio12kSent letta una volta per sessione (revisione 2)
  bool erase_BandActivity_;
  bool set_RXtoTX_;
  bool alert_CQ_;
  bool alert_MyCall_;
  bool alert_DXCC_;
  bool alert_DXCCOB_;
  bool alert_Grid_;
  bool alert_GridOB_;
  bool alert_Continent_;
  bool alert_ContinentOB_;
  bool alert_CQZ_;
  bool alert_CQZOB_;
  bool alert_ITUZ_;
  bool alert_ITUZOB_;
  bool alert_DXcall_;
  bool alert_Wanted_;
  bool alert_QSYmessage_;
  bool alert_Enabled_;

  QAudioDeviceInfo audio_input_device_;
  QAudioDeviceInfo next_audio_input_device_;
  AudioDevice::Channel audio_input_channel_;
  AudioDevice::Channel next_audio_input_channel_;
  QAudioDeviceInfo audio_output_device_;
  QAudioDeviceInfo next_audio_output_device_;
  AudioDevice::Channel audio_output_channel_;
  AudioDevice::Channel next_audio_output_channel_;
  FileDownload cty_download_;
  FileDownload call3_download_;
  FileDownload hamlib_download_;
  
  bool default_audio_input_device_selected_;
  bool default_audio_output_device_selected_;
  
  friend class Configuration;
};

#include "Configuration.moc"


// delegate to implementation class
void Configuration::set_secret_store (SecretLoad load, SecretStore store)
{
  g_secret_load = load;
  g_secret_store = store;
}

void Configuration::forget_secret (QString const& account)
{
  if (g_secret_store && !account.isEmpty ()) g_secret_store (account, {});
}

Configuration::Configuration (QNetworkAccessManager * network_manager, QDir const& temp_directory,
                              QSettings * settings, LogBook * logbook, QWidget * parent)
  : m_ {this, network_manager, temp_directory, settings, logbook, parent}
{
}

Configuration::~Configuration ()
{
}
QDir Configuration::doc_dir () const {return m_->doc_dir_;}
QDir Configuration::data_dir () const {return m_->data_dir_;}
QDir Configuration::writeable_data_dir () const {return m_->writeable_data_dir_;}
QDir Configuration::temp_dir () const {return m_->temp_dir_;}

void Configuration::set_ui_language_preference (QString const& language)
{
  auto const index = m_->ui_->language_combo_box->findData (language);
  m_->ui_language_preference_ = index < 0 ? QString {} : language;
  m_->ui_->language_combo_box->setCurrentIndex (index < 0 ? 0 : index);
}

void Configuration::select_tab (int index) {m_->ui_->configuration_tabs->setCurrentIndex (index);}
int Configuration::advanced_tab_index () const {return m_->ui_->configuration_tabs->indexOf (m_->ui_->advanced_tab);}   // voce 619
void Configuration::select_frequencies_tab ()
{
  m_->ui_->configuration_tabs->setCurrentWidget (m_->ui_->frequencies_tab);
  if (m_->nbm_freq_tabs_) m_->nbm_freq_tabs_->setCurrentIndex (0);   // voce 855
}
void Configuration::select_macros_tab () {m_->ui_->configuration_tabs->setCurrentWidget (m_->ui_->tx_macros_tab);}   // voce 427
void Configuration::select_box (QString const& object_name) {m_->nbm_pending_box_ = object_name;}   // voce 679
int Configuration::exec () {return m_->exec ();}
bool Configuration::is_active () const {return m_->isVisible ();}

QAudioDeviceInfo const& Configuration::audio_input_device () const {return m_->audio_input_device_;}
AudioDevice::Channel Configuration::audio_input_channel () const {return m_->audio_input_channel_;}
QAudioDeviceInfo const& Configuration::audio_output_device () const {return m_->audio_output_device_;}
QString Configuration::nbm_saved_audio_name (QAudio::Mode mode) const   // voce 593
{
  if (m_->tci_for (mode)) return {};
  SettingsGroup g {m_->settings_, "Configuration"};
  auto const name = m_->settings_->value (QAudio::AudioInput == mode ? "SoundInName" : "SoundOutName").toString ();
  return "TCI audio" == name ? QString {} : name;
}
bool Configuration::nbm_audio_appeared (QAudioDeviceInfo const& device, QAudio::Mode mode) {return m_->audio_appeared (device, mode);}
AudioDevice::Channel Configuration::audio_output_channel () const {return m_->audio_output_channel_;}
bool Configuration::restart_audio_input () const {return m_->restart_sound_input_device_;}
bool Configuration::restart_audio_output () const {return m_->restart_sound_output_device_;}
bool Configuration::restart_tci () const {return m_->restart_tci_device_;}
auto Configuration::type_2_msg_gen () const -> Type2MsgGen {return m_->type_2_msg_gen_;}
QString Configuration::my_callsign () const {return m_->my_callsign_;}
void Configuration::set_my_station (QString const& call, QString const& grid)
{
  // coordinate di casa che erano solo il centro del locatore vecchio: seguono il locatore nuovo (astro, EME);
  // quelle precise dell'operatore restano
  bool const follow_centre = m_->have_home_coordinates_
    && coordinates_are_grid_centre (m_->my_grid_, m_->home_latitude_, m_->home_longitude_);
  m_->my_callsign_ = call;
  m_->my_grid_ = grid;
  m_->ui_->callsign_line_edit->setText (call);
  m_->ui_->grid_line_edit->setText (grid);
  double lat {0.}, lon {0.};
  if (follow_centre && grid_centre (grid, lat, lon))
    {
      m_->home_latitude_ = lat;
      m_->home_longitude_ = lon;
      m_->ui_->latitude_line_edit->setText (QString::number (lat, 'f', 6));
      m_->ui_->longitude_line_edit->setText (QString::number (lon, 'f', 6));
    }
  // stesso gruppo di read_settings/write_settings: dopo un crash il riavvio legge il nominativo giusto
  SettingsGroup g {m_->settings_, "Configuration"};
  m_->settings_->setValue ("MyCall", call);
  m_->settings_->setValue ("MyGrid", grid);
  if (follow_centre)
    {
      m_->settings_->setValue ("HomeLatitude", m_->home_latitude_);
      m_->settings_->setValue ("HomeLongitude", m_->home_longitude_);
    }
  m_->settings_->sync ();
}
QFont Configuration::text_font () const {return m_->font_;}
QFont Configuration::decoded_text_font () const {return m_->decoded_text_font_;}
qint32 Configuration::id_interval () const {return m_->id_interval_;}
qint32 Configuration::align_steps () const {return m_->align_steps_;}
qint32 Configuration::align_steps2 () const {return m_->align_steps2_;}
qint32 Configuration::ntrials() const {return m_->ntrials_;}
qint32 Configuration::volume() const {return m_->volume_;}
qint32 Configuration::aggressive() const {return m_->aggressive_;}
double Configuration::degrade() const {return m_->degrade_;}
double Configuration::txDelay() const {return m_->txDelay_;}
qint32 Configuration::RxBandwidth() const {return m_->RxBandwidth_;}
bool Configuration::tci_audio () const {return m_->tci_audio_;}
bool Configuration::tci_tx_audio () const {return m_->tci_tx_audio_;}
bool Configuration::id_after_73 () const {return m_->id_after_73_;}
bool Configuration::tx_frequency_corrections_allowed () const {return m_->tx_frequency_corrections_allowed_;}
bool Configuration::progressBar_red () const {return m_->progressBar_red_;}
bool Configuration::spot_to_psk_reporter () const
{
  // rig must be open and working to spot externally
  return rig_frequency_known () && m_->spot_to_psk_reporter_;   // voce 579: prima bastava il tentativo di collegamento
}
bool Configuration::psk_reporter_open () const
{
  return is_transceiver_online () && m_->spot_to_psk_reporter_;
}
bool Configuration::psk_reporter_tcpip () const {return m_->psk_reporter_tcpip_;}
bool Configuration::livecq_upload () const {return m_->livecq_upload_;}
bool Configuration::send_to_eqsl () const {return m_->send_to_eqsl_;}
QString Configuration::eqsl_username () const {return m_->eqsl_username_;}
QString Configuration::eqsl_passwd () const {return m_->eqsl_passwd_;}
QString Configuration::eqsl_nickname () const {return m_->eqsl_nickname_;}
bool Configuration::monitor_off_at_startup () const {return m_->monitor_off_at_startup_;}
bool Configuration::monitor_last_used () const {return m_->rig_is_dummy_ || m_->monitor_last_used_;}
bool Configuration::log_as_RTTY () const {return m_->log_as_RTTY_;}
bool Configuration::report_in_comments () const {return m_->report_in_comments_;}
// IC8TEM-Claude (4/12, da JTDX): distanza nel commento del log
bool Configuration::distance_in_comments () const {return m_->distance_in_comments_;}
bool Configuration::log_dial_frequency () const {return m_->log_dial_frequency_;}   // voce 553
bool Configuration::specOp_in_comments () const {return m_->specOp_in_comments_;}
bool Configuration::cloudlog_enabled () const {return m_->bCloudLog_;}
QString Configuration::cloudlog_api_url () const {return m_->cloudLogApiUrl_;}
QString Configuration::cloudlog_api_key () const {return m_->cloudLogApiKey_;}
qint32 Configuration::cloudlog_api_station_id () const {return m_->cloudLogStationID_;}
bool Configuration::cloudlog_radio_enabled () const {return m_->cloudLogRadioEnabled_;}
QString Configuration::cloudlog_radio_name () const {return m_->cloudLogRadioName_;}
bool Configuration::prompt_to_log () const {return m_->prompt_to_log_;}
bool Configuration::autoLog() const {return m_->autoLog_;}
bool Configuration::contestingOnly() const {return m_->contestingOnly_;}
bool Configuration::ZZ00() const {return m_->ZZ00_;}
bool Configuration::log4digitGrids() const {return m_->log4digitGrids_;}
bool Configuration::decodes_from_top () const {return m_->decodes_from_top_;}
bool Configuration::insert_blank () const {return m_->insert_blank_;}
bool Configuration::detailed_blank () const {return m_->detailed_blank_;}
bool Configuration::DXCC () const {return m_->DXCC_;}
bool Configuration::GridMap() const { return m_->gridMap_;}
bool Configuration::GridMapAll() const { return m_->gridMapAll_;}
bool Configuration::ppfx() const {return m_->ppfx_;}
bool Configuration::miles () const {return m_->miles_;}
bool Configuration::quick_call () const {return m_->quick_call_;}
// IC8TEM-Claude (4/12, da JTDX): doppio clic copia il nominativo DX negli appunti
bool Configuration::call_to_clipboard () const {return m_->call_to_clipboard_;}
bool Configuration::disable_TX_on_73 () const {return m_->disable_TX_on_73_;}
bool Configuration::force_call_1st() const {return m_->force_call_1st_;}
bool Configuration::alternate_bindings() const {return m_->alternate_bindings_;}
int Configuration::watchdog () const {return m_->watchdog_;}
void Configuration::set_watchdog (int minutes)
{
  m_->watchdog_ = minutes;
  m_->ui_->tx_watchdog_spin_box->setValue (minutes);
  // IC8TEM-Claude (16/12, voce 445 (1.6), bozzetti approvati da IC8TEM: «Tutto»): scritto nel gruppo Configuration,
  // dove lo legge read_settings; fuori dal gruppo la scelta fatta dalla vista JTDX si perdeva dopo un blocco
  SettingsGroup g {m_->settings_, "Configuration"};
  m_->settings_->setValue ("TxWatchdog", minutes);
}
// IC8TEM-Claude (8/12, vista JTDX fase 2-3): Spot, DT e 1 QSO dalla finestra principale, come set_watchdog
bool Configuration::spot_to_psk_reporter_setting () const {return m_->spot_to_psk_reporter_;}   // la casella, radio o no
void Configuration::set_spot_to_psk_reporter (bool on)
{
  m_->spot_to_psk_reporter_ = on;
  m_->ui_->psk_reporter_check_box->setChecked (on);
  SettingsGroup g {m_->settings_, "Configuration"};   // voce 445 (1.6)
  m_->settings_->setValue ("PSKReporter", on);
}
void Configuration::set_tx_delay (double seconds)
{
  m_->txDelay_ = seconds;
  m_->ui_->sbTxDelay->setValue (seconds);
  SettingsGroup g {m_->settings_, "Configuration"};   // voce 445 (1.6)
  m_->settings_->setValue ("TxDelay", seconds);
}
void Configuration::set_decode_at_52s (bool on)
{
  m_->decode_at_52s_ = on;
  m_->ui_->decode_at_52s_check_box->setChecked (on);
  SettingsGroup g {m_->settings_, "Configuration"};   // revisione: stesso gruppo di read_settings/write_settings
  m_->settings_->setValue ("Decode52", on);
}
void Configuration::set_disable_TX_on_73 (bool on)
{
  m_->disable_TX_on_73_ = on;
  m_->ui_->disable_TX_on_73_check_box->setChecked (on);
  SettingsGroup g {m_->settings_, "Configuration"};   // voce 445 (1.6)
  m_->settings_->setValue ("73TxDisable", on);
}
int Configuration::tune_watchdog_time () const {return m_->tune_watchdog_time_;}
bool Configuration::tune_watchdog () const {return m_->tune_watchdog_;}
bool Configuration::footswitch_enabled () const {return m_->footswitch_enabled_;}
QString Configuration::footswitch_port () const {return m_->footswitch_port_;}
int Configuration::footswitch_pin () const {return m_->footswitch_pin_;}
bool Configuration::footswitch_port_clash () const
{
  auto const serial_CAT = TransceiverFactory::Capabilities::serial
    == m_->transceiver_factory_.CAT_port_type (m_->rig_params_.rig_name);
  return impl::footswitch_port_clashes (m_->footswitch_port_,
                                        serial_CAT ? m_->rig_params_.serial_port : QString {},
                                        m_->rig_params_.ptt_type, m_->rig_params_.ptt_port);
}
int Configuration::nbm_radio_tci_port () const
{
  return nbm::tcirelay::localRadioTciPort (m_->rig_share_key (m_->rig_params_));
}
int Configuration::nbm_cat_port_type () const
{
  // IC8TEM-Claude (11/12, revisione voce 211): radio non piu' fra quelle conosciute (modello Hamlib rinominato):
  // «non noto» (-1), non «nessuna radio» (la mappa const darebbe Capabilities {} = none)
  if (!m_->transceiver_factory_.supported_transceivers ().contains (m_->rig_params_.rig_name)) return -1;
  return static_cast<int> (m_->transceiver_factory_.CAT_port_type (m_->rig_params_.rig_name));
}
bool Configuration::TX_messages () const {return m_->TX_messages_;}
bool Configuration::enable_VHF_features () const {return m_->enable_VHF_features_;}
bool Configuration::decode_at_52s () const {return m_->decode_at_52s_;}
bool Configuration::kHz_without_k () const {return m_->kHz_without_k_;}
bool Configuration::button_coloring_disabled () const {return m_->button_coloring_disabled_;}
bool Configuration::Wait_features_enabled () const {return m_->Wait_features_enabled_;}
bool Configuration::showDistance() const {return m_->showDistance_;}
bool Configuration::showAzimuth() const {return m_->showAzimuth_;}
bool Configuration::align() const {return m_->align_;}
bool Configuration::repeat_Tx () const {return m_->repeat_Tx_;}
bool Configuration::auto_astro () const {return m_->auto_astro_;}
bool Configuration::single_decode () const {return m_->single_decode_;}
bool Configuration::twoPass() const {return m_->twoPass_;}
bool Configuration::superFox() const {return m_->bSuperFox_;}
bool Configuration::Individual_Contest_Name() const {return m_->Individual_Contest_Name_;}
bool Configuration::NCCC_Sprint() const {return m_->NCCC_Sprint_;}
bool Configuration::Blacklisted() const {return m_->Blacklisted_;}
bool Configuration::Whitelisted() const {return m_->Whitelisted_;}
bool Configuration::AlwaysPass() const {return m_->AlwaysPass_;}
bool Configuration::filters_for_Wait_and_Pounce_only() const {return m_->filters_for_Wait_and_Pounce_only_;}
bool Configuration::filters_for_word2() const {return m_->filters_for_word2_;}
bool Configuration::twoDays() const {return m_->twoDays_;}
bool Configuration::PWR_and_SWR () const {return m_->PWR_and_SWR_;}
bool Configuration::check_SWR () const {return m_->check_SWR_;}
bool Configuration::x2ToneSpacing() const {return m_->x2ToneSpacing_;}
bool Configuration::x4ToneSpacing() const {return m_->x4ToneSpacing_;}
bool Configuration::split_mode () const {return m_->split_mode ();}
QString Configuration::opCall() const {return m_->opCall_;}
void Configuration::opCall (QString const& call) {m_->opCall_ = call;}
QString Configuration::udp_server_name () const {return m_->udp_server_name_;}
auto Configuration::udp_server_port () const -> port_type {return m_->udp_server_port_;}
// IC8TEM-Claude (18/12, voce 495, IC8TEM: «popup con richiesta nuove porte o ricerca altre»): la porta scelta nel popup
// all'avvio vale subito e si salva nel gruppo Configuration, dove la legge read_settings (come set_watchdog)
void Configuration::set_udp_server_port (port_type port)
{
  if (!port || port == m_->udp_server_port_) return;
  m_->udp_server_port_ = port;
  m_->ui_->udp_server_port_spin_box->setValue (port);
  SettingsGroup g {m_->settings_, "Configuration"};
  m_->settings_->setValue ("UDPServerPort", port);
  Q_EMIT udp_server_port_changed (port);
}
void Configuration::set_n1mm_output (bool on, QString const& host, port_type port)
{
  m_->broadcast_to_n1mm_ = on;
  m_->n1mm_server_name_ = host;
  m_->n1mm_server_port_ = port;
}

void Configuration::set_n1mm_server_port (port_type port)
{
  if (!port || port == m_->n1mm_server_port_) return;
  m_->n1mm_server_port_ = port;
  m_->ui_->n1mm_server_port_spin_box->setValue (port);
  SettingsGroup g {m_->settings_, "Configuration"};
  m_->settings_->setValue ("N1MMServerPort", port);
}
QStringList Configuration::udp_interface_names () const {return m_->udp_interface_names_;}
int Configuration::udp_TTL () const {return m_->udp_TTL_;}
bool Configuration::accept_udp_requests () const {return m_->accept_udp_requests_;}
QString Configuration::n1mm_server_name () const {return m_->n1mm_server_name_;}
auto Configuration::n1mm_server_port () const -> port_type {return m_->n1mm_server_port_;}
bool Configuration::broadcast_to_n1mm () const {return m_->broadcast_to_n1mm_;}
bool Configuration::broadcast_to_cloudlog () const {return m_->bCloudLog_;}
bool Configuration::lowSidelobes() const {return m_->bLowSidelobes_;}
bool Configuration::udpWindowToFront () const {return m_->udpWindowToFront_;}
bool Configuration::udpWindowRestore () const {return m_->udpWindowRestore_;}
bool Configuration::udp_no_low_confidence () const {return m_->udp_no_low_confidence_;}
bool Configuration::udp_cq_and_me_only () const {return m_->udp_cq_and_me_only_;}
bool Configuration::udp_id_wsjtx () const {return m_->udp_id_wsjtx_;}
Bands * Configuration::bands () {return &m_->bands_;}
Bands const * Configuration::bands () const {return &m_->bands_;}
StationList * Configuration::stations () {return &m_->stations_;}
StationList const * Configuration::stations () const {return &m_->stations_;}
IARURegions::Region Configuration::region () const {return m_->region_;}
FrequencyList_v2_101 * Configuration::frequencies () {return &m_->frequencies_;}
FrequencyList_v2_101 const * Configuration::frequencies () const {return &m_->frequencies_;}
QStringListModel * Configuration::macros () {return &m_->macros_;}
QStringListModel const * Configuration::macros () const {return &m_->macros_;}
QDir Configuration::save_directory () const {return m_->save_directory_;}
QDir Configuration::azel_directory () const {return m_->azel_directory_;}
QString Configuration::rig_name () const {return m_->rig_params_.rig_name;}
bool Configuration::AzElExtraLines () const {return m_->AzElExtraLines_;}
bool Configuration::pwrBandTxMemory () const {return m_->pwrBandTxMemory_;}
bool Configuration::pwrBandTuneMemory () const {return m_->pwrBandTuneMemory_;}
LotWUsers const& Configuration::lotw_users () const {return m_->lotw_users_;}
DecodeHighlightingModel const& Configuration::decode_highlighting () const {return m_->decode_highlighing_model_;}

DecodeHighlightingModel const& Configuration::decode_highlighting_for_band (QString const& band) const
{
  Q_UNUSED (band);   // colori per gruppo di bande tolti (30/11 notte): stessi colori per tutte le bande
  return m_->decode_highlighing_model_;
}

// IC8TEM-Claude (7/12): mette un elenco di colori gia' pronto (serie salvata di un tema, testo bianco tolto)
void Configuration::nbm_set_decode_items (QVariant const& v)
{
  auto const items = v.value<DecodeHighlightingModel::HighlightItems> ();
  if (items.isEmpty ()) return;
  m_->decode_highlighing_model_.items (items);
  m_->next_decode_highlighing_model_.items (items);
  {
    SettingsGroup g {m_->settings_, "Configuration"};
    m_->settings_->setValue ("DecodeHighlighting", QVariant::fromValue (items));
  }
  Q_EMIT decode_highlighting_changed (m_->decode_highlighing_model_);
}

// IC8TEM-Claude (13/12, IC8TEM: «nei popup di primo avvio fare una previsione di come venga stampato a video il carattere di
// decodifica, quindi permettere di cambiarlo subito», dopo la mail di IK0CHU: «non danno la possibilita' di ridimensionare i
// caratteri nelle varie finestre»): stessi passi dell'OK delle Impostazioni (salvataggio, modello dei colori, segnali che
// ridisegnano finestre e decodifiche), senza dover aprire le Impostazioni
void Configuration::nbm_set_fonts (QFont const& text, QFont const& decoded)
{
  auto& m = *m_;
  {
    SettingsGroup g {m.settings_, "Configuration"};
    m.settings_->setValue ("Font", text.toString ());
    m.settings_->setValue ("DecodedTextFont", decoded.toString ());
  }
  m.next_font_ = text;
  if (text != m.font_)
    {
      m.font_ = text;
      Q_EMIT text_font_changed (m.font_);
    }
  m.next_decoded_text_font_ = decoded;
  if (decoded != m.decoded_text_font_)
    {
      m.decoded_text_font_ = decoded;
      m.next_decode_highlighing_model_.set_font (decoded);
      m.decode_highlighing_model_.set_font (decoded);
      m.ui_->highlighting_list_view->reset ();
      Q_EMIT decoded_text_font_changed (m.decoded_text_font_);
    }
}

void Configuration::apply_nbm_decode_colors (bool dark)
{
  if (!m_->decode_highlighing_model_.apply_color_preset (DecodeHighlightingModel::nbm_color_preset (dark)))
    {
      LOG_WARN ("Colori NBMODES: preset non applicabile all'elenco attuale dei colori");
      return;
    }
  {
    // come il bozzetto della scheda Notifications di JTDX (30/11 notte): DXCC, stato, quadrato e
    // nominativo accesi (i primi tre anche per banda), CQZ, ITUZ e prefissi spenti
    m_->decode_highlighing_model_.items (nbm::NotifyPage::jtdxOrder (m_->decode_highlighing_model_.items (), true));
  }
  m_->next_decode_highlighing_model_.items (m_->decode_highlighing_model_.items ());
  {
    SettingsGroup g {m_->settings_, "Configuration"};
    m_->settings_->setValue ("DecodeHighlighting", QVariant::fromValue (m_->decode_highlighing_model_.items ()));
  }
  LOG_INFO ("Colori delle decodifiche NBMODES applicati (" << (dark ? "scuro" : "chiaro") << ")");
  Q_EMIT decode_highlighting_changed (m_->decode_highlighing_model_);
}
bool Configuration::highlight_by_mode () const {return m_->highlight_by_mode_;}
bool Configuration::best_sp_new_dxcc () const {return m_->best_sp_new_dxcc_;}
bool Configuration::best_sp_new_call_on_band () const {return m_->best_sp_new_call_on_band_;}
QString Configuration::adif_log_file_path () const {return m_->adif_log_path (m_->adif_log_file_);}
QStringList const& Configuration::supplemental_history_files () const {return m_->supplemental_history_files_;}
HistoryFolders const& Configuration::supplemental_history_folders () const {return m_->supplemental_history_folders_;}
nbm::otheradif::State Configuration::nbm_other_adif () const
{
  return nbm::otheradif::state (m_->supplemental_history_files_, m_->settings_->value (nbm::otheradif::pathKey ()).toString ());
}

QString Configuration::nbm_other_adif_append (QString const& call) const
{
  return nbm::otheradif::appendTarget (nbm_other_adif (), m_->settings_->value (nbm::otheradif::appendKey ()).toStringList (),
                                       Radio::base_callsign (call));
}

void Configuration::nbm_set_other_adif (bool on, QString const& path)
{
  auto& m = *m_;
  auto const remembered = m.settings_->value (nbm::otheradif::pathKey ()).toString ();
  auto const files = WorkedBefore::normalize_history_files (
    nbm::otheradif::apply (m.supplemental_history_files_, remembered, on, path), adif_log_file_path ());
  if (!path.isEmpty ()) m.settings_->setValue (nbm::otheradif::pathKey (), path);
  if (!on) m.settings_->remove (nbm::otheradif::appendKey ());   // voce 805: riacceso, non ricomincia a scrivere da solo
  bool const changed = files != m.supplemental_history_files_;
  {
    SettingsGroup g {m.settings_, "Configuration"};
    m.settings_->setValue ("SupplementalHistoryFiles", files);
  }
  m.supplemental_history_files_ = files;
  m.next_supplemental_history_files_ = files;
  m.next_other_adif_path_ = m.settings_->value (nbm::otheradif::pathKey ()).toString ();
  m.next_other_append_ = !nbm_other_adif_append (my_callsign ()).isEmpty ();
  m.other_append_touched_ = false;
  m.nbm_other_adif_show ();
  if (changed) Q_EMIT supplemental_history_sources_changed ();
}
void Configuration::set_worked_before_status (QString const& status, QString const& errors)
{
  m_->worked_before_status_ = status;
  m_->worked_before_errors_ = errors;
  m_->ui_->worked_before_status_line_edit->setText (status);
  m_->ui_->worked_before_status_line_edit->setCursorPosition (0);
  m_->ui_->worked_before_status_line_edit->setToolTip (tr ("Open History sources for the full scan report and diagnostic details."));
  Q_EMIT worked_before_status_changed ();
}
bool Configuration::highlight_only_fields () const {return m_->highlight_only_fields_;}
bool Configuration::include_WAE_entities () const {return m_->include_WAE_entities_;}
bool Configuration::highlight_73 () const {return m_->highlight_73_;}
bool Configuration::highlight_orange () const {return m_->highlight_orange_;}
bool Configuration::highlight_blue () const {return m_->highlight_blue_;}
bool Configuration::bSpecialOp () const {return m_->bSpecialOp_;}
bool Configuration::alternate_erase_button () const {return m_->alternate_erase_button_;}
bool Configuration::show_country_names () const {return m_->show_country_names_;}
// IC8TEM-Claude (18/12, voce 502, IC8TEM: «le sottolineature rosse e blu su ww5tt sono originate da te, togliamole in ogni vista gui», foto di IU1DOF): «Evidenzia il nominativo DX» (rosso) e «Evidenzia il locatore DX» (blu) di WSJT-X Improved erano accesi di serie e coprivano i colori di riga di NBMODES. Spenti in ogni vista; le caselle non si vedono piu'.
bool Configuration::highlight_DXcall () const {return false;}
bool Configuration::clear_DXcall () const {return m_->clear_DXcall_;}
bool Configuration::highlight_DXgrid () const {return false;}   // voce 502, vedi sopra
bool Configuration::clear_DXgrid () const {return m_->clear_DXgrid_;}
// IC8TEM-Claude (4/12, da JTDX): DX Call e DX Grid vuoti all'uscita
bool Configuration::clear_dx_on_exit () const {return m_->clear_dx_on_exit_;}
bool Configuration::tci_auto_agc () const {return m_->tci_auto_agc_ && m_->is_tci_;}
bool Configuration::erase_BandActivity () const {return m_->erase_BandActivity_;}
bool Configuration::set_RXtoTX () const {return m_->set_RXtoTX_;}
bool Configuration::alert_CQ () const {return m_->alert_CQ_;}
bool Configuration::alert_MyCall () const {return m_->alert_MyCall_;}
bool Configuration::alert_DXCC () const {return m_->alert_DXCC_;}
bool Configuration::alert_DXCCOB () const {return m_->alert_DXCCOB_;}
bool Configuration::alert_Grid () const {return m_->alert_Grid_;}
bool Configuration::alert_GridOB () const {return m_->alert_GridOB_;}
bool Configuration::alert_Continent () const {return m_->alert_Continent_;}
bool Configuration::alert_ContinentOB () const {return m_->alert_ContinentOB_;}
bool Configuration::alert_CQZ () const {return m_->alert_CQZ_;}
bool Configuration::alert_CQZOB () const {return m_->alert_CQZOB_;}
bool Configuration::alert_ITUZ () const {return m_->alert_ITUZ_;}
bool Configuration::alert_ITUZOB () const {return m_->alert_ITUZOB_;}
bool Configuration::alert_DXcall () const {return m_->alert_DXcall_;}
bool Configuration::alert_Wanted () const {return m_->alert_Wanted_;}
bool Configuration::alert_QSYmessage () const {return m_->alert_QSYmessage_;}
// IC8TEM-Claude (22/12, voce 597, IC8TEM: «avvisi sonori mai»): l'interruttore degli avvisi sonori non si vede piu' e non
// vale piu'. Rimasto acceso, con «Inserisci riga vuota» spento contava un periodo nuovo a ogni riga e la striscia di chi mi
// chiama scadeva dopo 4 righe invece che dopo 4 periodi. La scelta salvata (chiave alert_Enabled) resta com'e'.
bool Configuration::alert_Enabled () const {return false;}


void Configuration::set_CTY_DAT_version(QString const& version)
{
  m_->set_CTY_DAT_version(version);
}

void Configuration::read_CALL3_version ()
{
  m_->read_CALL3_version ();
}

void Configuration::set_calibration (CalibrationParams params)
{
  m_->calibration_ = params;
  m_->reproject_frequencies ();
}

void Configuration::enable_calibration (bool on)
{
  if (m_->frequency_calibration_disabled_ == !on) return;
  m_->frequency_calibration_disabled_ = !on;
  m_->reproject_frequencies ();
}

bool Configuration::is_transceiver_online () const
{
  return m_->rig_active_;
}

bool Configuration::rig_frequency_known () const
{
  return nbm::spotgate::rigFrequencyKnown (m_->rig_active_, m_->rig_is_dummy_, m_->rig_answered_,
                                           !m_->is_tci_ && cat_thread_stuck ());
}

bool Configuration::rig_awaits_frequency () const
{
  return m_->rig_awaits_frequency ();
}

void Configuration::outgoing_dials (Frequency * rx, Frequency * tx) const
{
  auto const& state = m_->cached_rig_state_;
  // come send_transceiver: senza split la TX in cache non va alla radio
  auto const txRig = RigFrequencyChangePolicy::adopted_tx_frequency (state.tx_frequency (), m_->split_mode ());
  if (rx) *rx = m_->frequency_adapter_.decode (RigFrequency::Path::Rx, state.frequency ());
  if (tx) *tx = txRig ? m_->frequency_adapter_.decode (RigFrequency::Path::Tx, txRig) : Frequency {0};
}

bool Configuration::is_dummy_rig () const
{
  return m_->rig_is_dummy_;
}

bool Configuration::cat_reports_changes_only () const
{
  return m_->is_tci_ || m_->rig_params_.rig_name.startsWith (QLatin1String {"OmniRig"});
}

bool Configuration::is_tci () const
{
  return m_->is_tci_;
}

bool Configuration::transceiver_online ()
{
  LOG_TRACE (m_->cached_rig_state_);
  return m_->have_rig ();
}

int Configuration::transceiver_resolution () const
{
  return m_->rig_resolution_;
}

void Configuration::transceiver_offline ()
{
  LOG_TRACE (m_->cached_rig_state_);
  m_->close_rig ();
}

void Configuration::stop_ptt_test ()
{
  m_->stop_test_ptt ();
}

// voce 652: le stesse righe di ~impl
void Configuration::save_settings_now ()
{
  m_->settings_->setValue ("NBM/TciAudio12kSent", nbm::tciopt::sent12k.load ());
  m_->write_settings ();
}

// IC8TEM-Claude (16/12, voce 413): regole comuni allo spegnimento alla chiusura e a quello a mano (menu Strumenti)
int Configuration::impl::power_off_decision (bool wanted, bool tx_busy, bool shared) const
{
  return static_cast<int> (nbm::rigpower::offDecision (
    wanted,
    rig_active_ && cached_rig_state_.online (),
    tx_busy || cached_rig_state_.ptt () || cached_rig_state_.tune (),
    shared,
    power_off_capable (saved_rig_params_.rig_name)));
}

QString Configuration::impl::power_off_reason (int decision)
{
  using nbm::rigpower::OffDecision;
  switch (static_cast<OffDecision> (decision))
    {
    case OffDecision::PowerOff: return {};
    case OffDecision::NotWanted: return tr ("Switching off the radio at closing is not enabled.");
    case OffDecision::NotConnected: return tr ("The CAT is not connected.");
    case OffDecision::Transmitting: return tr ("NBMODES is transmitting or TX is enabled: stop the TX first.");
    case OffDecision::Shared: return tr ("NBMODES shares the radio with other programs (Rigctl or TCI server).");
    case OffDecision::Engine: return tr ("This radio or CAT connection cannot be switched off from NBMODES.");
    }
  return {};
}

// power_off e subito stop, accodati al thread della radio (la radio spegne nello stop, dopo il ritorno in RX)
void Configuration::impl::power_off_and_close (bool wait)
{
  Q_EMIT power_off_transceiver ();
  close_rig ();
  if (wait && transceiver_thread_ && transceiver_thread_->isRunning ())
    {
      auto const done = std::make_shared<QSemaphore> (0);
      auto * marker = new QObject;
      marker->moveToThread (transceiver_thread_);
      // se i 5 s scadono, il marcatore si cancella comunque alla fine del thread
      QObject::connect (transceiver_thread_, &QThread::finished, marker, &QObject::deleteLater);
      QMetaObject::invokeMethod (marker, [done, marker] {done->release (); marker->deleteLater ();}, Qt::QueuedConnection);
      if (!done->tryAcquire (1, 5000))
        LOG_WARN ("voce 413: la radio non ha finito lo spegnimento entro 5 s, NBMODES si chiude lo stesso");
    }
}

bool Configuration::transceiver_power_off_and_offline (bool tx_busy, bool shared)
{
  LOG_TRACE (m_->cached_rig_state_);
  auto const decision = m_->power_off_decision (m_->rig_power_off_, tx_busy, shared);
  if (0 == decision)   // OffDecision::PowerOff
    {
      LOG_INFO ("voce 413: spegnimento della radio chiesto alla chiusura di NBMODES");
      m_->power_off_and_close (true);
      return true;
    }
  if (m_->rig_power_off_)
    LOG_INFO ("voce 413: radio non spenta alla chiusura: " << impl::power_off_reason (decision).toStdString ());
  m_->close_rig ();
  return false;
}

QString Configuration::transceiver_power_off_now (bool tx_busy, bool shared)
{
  auto const decision = m_->power_off_decision (true, tx_busy, shared);
  auto const reason = impl::power_off_reason (decision);
  if (!reason.isEmpty ())
    {
      LOG_INFO ("voce 413: spegnimento a mano rifiutato: " << reason.toStdString ());
      return reason;
    }
  LOG_INFO ("voce 413: spegnimento della radio chiesto a mano (Strumenti)");
  m_->manual_off_ = true;   // prima di chiudere: nessuna riapertura nemmeno dentro i segnali di close_rig
  m_->power_off_and_close (false);
  m_->rig_share_release ("radio spenta a mano");   // voce 485
  return {};
}

void Configuration::transceiver_allow_reopen ()
{
  if (m_->manual_off_) LOG_INFO ("voce 413: il CAT puo' riaprirsi (radio accesa a mano dall'utente)");
  m_->manual_off_ = false;
}

bool Configuration::rig_power_on_available () const
{
  return m_->power_on_capable (m_->rig_params_.rig_name);
}

bool Configuration::rig_power_off_available () const
{
  return m_->power_off_capable (m_->rig_params_.rig_name);
}

bool Configuration::transceiver_power_on_now ()
{
  if (!m_->power_on_capable (m_->rig_params_.rig_name)) return false;
  LOG_INFO ("voce 413: accensione della radio chiesta a mano (Strumenti), il CAT si riapre");
  m_->manual_off_ = false;
  m_->power_on_now_ = true;
  bool const ok = m_->open_rig (true);
  m_->power_on_now_ = false;
  return ok;
}

bool Configuration::transceiver_frequency (Frequency f, RigFrequencyChangePolicy::ChangeKind kind)
{
  LOG_TRACE (f << ' ' << m_->cached_rig_state_);
  if (!m_->frequency_change_allowed (kind)) return false;
  if (!m_->can_control_rig ("transceiver_frequency")) return false;
  return m_->transceiver_frequency (f, kind);
}

bool Configuration::request_frequency (RigFrequency::Request const& request,
                                        RigFrequencyChangePolicy::ChangeKind kind)
{
  if (!m_->can_control_rig ("request_frequency")) return false;
  return m_->request_frequency (request, kind);
}

bool Configuration::rig_ranges_pending () const
{
  return m_->rig_active_ && !m_->rig_ranges_known_;
}

void Configuration::set_rig_tuning_ranges_for_test (RigFrequency::Ranges const& ranges)
{
  m_->rig_tuning_ranges_ = ranges;
  m_->rig_ranges_known_ = true;
  m_->rig_ranges_fixed_ = true;
}

bool Configuration::rig_range_override () const {return m_->rig_range_override_;}
void Configuration::set_rig_range_override (bool override_ranges)
{
  m_->rig_range_override_ = override_ranges;
  SettingsGroup g {m_->settings_, "Configuration"};
  m_->settings_->setValue ("RigRangeOverride", override_ranges);
}

bool Configuration::rig_cannot_tune (Frequency frequency) const
{
  if (!m_->rig_active_ || !frequency || m_->rig_range_override_) return false;
  FrequencyAdapter::Projection projection;
  projection.offset = m_->stations_.offset (frequency);
  projection.intercept = m_->calibration_.intercept;
  projection.slope_ppm = m_->calibration_.slope_ppm;
  projection.calibrated = !m_->frequency_calibration_disabled_;
  // tunable() is empty when no ranges are known, and then the tune is allowed.
  return !RigFrequency::tunable (m_->rig_tuning_ranges_, projection.encode (frequency)).value_or (true);
}

quint64 Configuration::frequency_generation () const
{
  return m_->frequency_adapter_.generation ();
}

void Configuration::set_frequency_activity_provider (
  std::function<RigFrequencyChangePolicy::Activity ()> provider)
{
  m_->frequency_activity_provider_ = std::move (provider);
}

bool Configuration::transceiver_tx_frequency (Frequency f, RigFrequencyChangePolicy::ChangeKind kind)
{
  LOG_TRACE (f << ' ' << m_->cached_rig_state_);
  if (!m_->frequency_change_allowed (kind)) return false;
  if (!m_->can_control_rig ("transceiver_tx_frequency")) return false;
  return m_->transceiver_tx_frequency (f, kind);
}

bool Configuration::prepare_radio_mode ()
{
  return m_->prepare_radio_mode ();
}

bool Configuration::radio_mode_ready () const
{
  return m_->configured_mode () == Transceiver::UNK || m_->rig_is_dummy_
    || m_->radio_mode_policy_.ready ();
}

bool Configuration::rig_mode_controlled () const
{
  return m_->configured_mode () != Transceiver::UNK;
}

bool Configuration::radio_mode_yielded () const
{
  return m_->configured_mode () != Transceiver::UNK && m_->radio_mode_policy_.yielded ();
}

auto Configuration::radio_mode_observed () const -> MODE
{
  return m_->observed_mode_;
}

auto Configuration::radio_mode_configured () const -> MODE
{
  return m_->configured_mode ();
}

void Configuration::satellite_rig (SatelliteRig const& rig)
{
  m_->satellite_rig (rig);
}

auto Configuration::satellite_rig () const -> SatelliteRig const&
{
  return m_->satellite_rig_;
}

bool Configuration::rig_sets_tx_mode () const
{
  return m_->rig_sets_tx_mode_;
}

bool Configuration::settings_split () const
{
  return m_->settings_split ();
}

auto Configuration::settings_mode () const -> MODE
{
  return m_->settings_mode ();
}

void Configuration::transceiver_mode (MODE mode)
{
  LOG_TRACE (mode << ' ' << m_->cached_rig_state_);
  if (!m_->can_control_rig ("transceiver_mode")) return;
  m_->transceiver_mode (mode);
}

void Configuration::transceiver_ptt (bool on)
{
  LOG_TRACE (on << ' ' << m_->cached_rig_state_);
  if (!m_->can_control_rig ("transceiver_ptt")) return;
  m_->transceiver_ptt (on);
}

void Configuration::transceiver_audio (bool on)
{
  LOG_TRACE (on << ' ' << m_->cached_rig_state_);
  if (!m_->can_control_rig ("transceiver_audio")) return;
  m_->transceiver_audio (on);
}

void Configuration::transceiver_tune (bool on)
{
  LOG_TRACE (on << ' ' << m_->cached_rig_state_);
  if (!m_->can_control_rig ("transceiver_tune")) return;
  m_->transceiver_tune (on);
}

void Configuration::transceiver_period (double period)
{
#if WSJT_TRACE_CAT
  qDebug () << "Configuration::transceiver_period:" << period << m_->cached_rig_state_;
#endif

  if (!m_->can_control_rig ("transceiver_period")) return;
  m_->transceiver_period (period);
}

void Configuration::transceiver_receive_policy (ReceivePolicy policy)
{
  m_->cached_rig_state_.receive_policy (policy);
  if (m_->cached_rig_state_.online () && m_->can_control_rig ("transceiver_receive_policy"))
    m_->send_transceiver ();
}

void Configuration::transceiver_receive_discontinuity (JttyReceiveReason reason)
{
  Q_EMIT m_->receive_discontinuity (reason);
}

void Configuration::transceiver_receive_context (quint64 context)
{
  // IC8TEM-Claude (20/12, voce 544): da WSJT-X f638f42 (fix(cat): skip unchanged JTTY receive context updates):
  // con la scheda audio JTTY manda contesto 0 a ogni giro di RX; uguale a prima = niente stato completo alla radio
  if (context == m_->cached_rig_state_.receive_context ()) return;
  m_->cached_rig_state_.receive_context (context);
  if (m_->cached_rig_state_.online () && m_->can_control_rig ("transceiver_receive_context"))
    m_->send_transceiver ();
}

void Configuration::transceiver_agc_off ()
{
  Q_EMIT m_->agc_off ();
}

// NBMODES (voce 91): guadagno RX via TCI, un passo deciso dal regolatore lento della finestra principale
void Configuration::transceiver_rx_gain_band (QString const& band)
{
  if (m_->rig_active_ && m_->is_tci_ && m_->tci_auto_agc_) Q_EMIT m_->rx_gain_band (band);   // voce 256
}

void Configuration::transceiver_rx_gain_step (int step_db)
{
  if (m_->rig_active_ && m_->is_tci_ && m_->tci_auto_agc_) Q_EMIT m_->rx_gain_step (step_db);
}

void Configuration::transceiver_rx_gain_restore ()
{
  if (m_->rig_active_ && m_->is_tci_) Q_EMIT m_->rx_gain_restore ();
}

// NBMODES (voce 47): potenza RF via CAT, chiamata solo dal cursore Potenza mosso dall'operatore
void Configuration::transceiver_rf_power (int percent)
{
  if (m_->rig_active_) Q_EMIT m_->rf_power_set (percent);
}

void Configuration::transceiver_receive_stop_reason (JttyReceiveReason reason)
{
  Q_EMIT m_->receive_stop_reason (reason);
}

void Configuration::requestContinuousReceiveDrain (quint64 requestId)
{
  if (!m_->rig_active_)
    {
      Q_EMIT continuousReceiveDrained (requestId, {});
      return;
    }
  Q_EMIT m_->receive_drain (requestId);
}

void Configuration::transceiver_blocksize (qint32 blocksize)
{
#if WSJT_TRACE_CAT
  qDebug () << "Configuration::transceiver_blocksize:" << blocksize << m_->cached_rig_state_;
#endif

  if (!m_->can_control_rig ("transceiver_blocksize")) return;
  m_->transceiver_blocksize (blocksize);
}

void Configuration::transceiver_modulator_start (TxEvidence::TxRequest request)
{
#if WSJT_TRACE_CAT
  qDebug () << "Configuration::transceiver_modulator_start:" << request.symbols_length << m_->cached_rig_state_;
#endif

  if (!m_->can_control_rig ("transceiver_modulator_start")) return;
  m_->transceiver_modulator_start (request);
}

void Configuration::transceiver_enqueue_jtty_pcm (QByteArray const& samples,
                                                   TxAudioQueueEpoch epoch,
                                                   qint64 enqueueId)
{
  m_->transceiver_enqueue_jtty_pcm (samples, epoch, enqueueId);
}

void Configuration::transceiver_clear_jtty_pcm (TxAudioQueueEpoch epoch)
{
  m_->transceiver_clear_jtty_pcm (epoch);
}

void Configuration::transceiver_modulator_stop (bool on)
{
#if WSJT_TRACE_CAT
  qDebug () << "Configuration::transceiver_stop:" << on << m_->cached_rig_state_;
#endif

  if (!m_->can_control_rig ("transceiver_modulator_stop")) return;
  m_->transceiver_modulator_stop (on);
}

void Configuration::transceiver_spread (double spread)
{
#if WSJT_TRACE_CAT
  qDebug () << "Configuration::transceiver_spread:" << spread << m_->cached_rig_state_;
#endif

  if (!m_->can_control_rig ("transceiver_spread")) return;
  m_->transceiver_spread (spread);
}

void Configuration::transceiver_nsym (qint32 nsym)
{
#if WSJT_TRACE_CAT
  qDebug () << "Configuration::transceiver_nsym:" << nsym << m_->cached_rig_state_;
#endif

  if (!m_->can_control_rig ("transceiver_nsym")) return;
  m_->transceiver_nsym (nsym);
}

void Configuration::transceiver_trfrequency (double trfrequency)
{
#if WSJT_TRACE_CAT
  qDebug () << "Configuration::transceiver_trfrequency:" << trfrequency << m_->cached_rig_state_;
#endif

  if (!m_->can_control_rig ("transceiver_trfrequency")) return;
  m_->transceiver_trfrequency (trfrequency);
}

void Configuration::transceiver_txvolume (qreal txvolume, bool force)
{
#if WSJT_TRACE_CAT
  qDebug () << "Configuration::transceiver_txvolume:" << txvolume << m_->cached_rig_state_;
#endif

  if (!m_->can_control_rig ("transceiver_txvolume")) return;
  m_->transceiver_txvolume (txvolume, force);
}

void Configuration::transceiver_volume (qreal volume)
{
#if WSJT_TRACE_CAT
  qDebug () << "Configuration::transceiver_volume:" << volume << m_->cached_rig_state_;
#endif

  if (!m_->can_control_rig ("transceiver_volume")) return;
  m_->transceiver_volume (volume);
}


void Configuration::sync_transceiver (bool force_signal, bool enforce_mode_and_split)
{
  LOG_TRACE ("force signal: " << force_signal << " enforce_mode_and_split: " << enforce_mode_and_split << ' ' << m_->cached_rig_state_);
  if (!m_->can_control_rig ("sync_transceiver")) return;
  m_->sync_transceiver (force_signal);
  if (!enforce_mode_and_split)
    {
      m_->transceiver_tx_frequency (0, RigFrequencyChangePolicy::ChangeKind::TxPathCorrection);
    }
}

// OTP seed can be empty, in which case it is not used, or a valid 16 character base32 string.
bool Configuration::validate_otp_seed(QString seed)
{
  if (seed.isEmpty())
    {
      return true;
    }
  if (seed.size() != 16)
    {
      return false;
    }
  for (QChar c: seed)
  {
    if (!QString(BASE32_CHARSET).contains(c))
    {
      return false;
    }
  }
  return true;
}
bool Configuration::valid_n1mm_info () const
{
  // do very rudimentary checking on the n1mm server name and port number.
  //
  auto server_name = m_->n1mm_server_name_;
  auto port_number = m_->n1mm_server_port_;
  return(!(server_name.trimmed().isEmpty() || port_number == 0));
}

QString Configuration::my_fixed_grid () const {return m_->my_grid_;}

QString Configuration::my_grid() const
{
  auto the_grid = m_->my_grid_;
  if (m_->use_dynamic_grid_ && m_->dynamic_grid_.size () >= 4) {
    the_grid = m_->dynamic_grid_;
  }
  return the_grid;
}

bool Configuration::has_precise_home_coordinates () const
{
  // Coordinates that are just the centre of My Grid add no precision, so
  // leave the astronomical calculation on its original grid-based path.
  return m_->have_home_coordinates_ && !(m_->use_dynamic_grid_ && m_->dynamic_grid_.size () >= 4)
    && !coordinates_are_grid_centre (m_->my_grid_, m_->home_latitude_, m_->home_longitude_);
}

double Configuration::home_latitude () const
{
  return m_->home_latitude_;
}

double Configuration::home_longitude () const
{
  return m_->home_longitude_;
}

QString Configuration::Field_Day_Exchange() const
{
  return m_->FD_exchange_;
}

QString Configuration::RTTY_Exchange() const
{
  return m_->RTTY_exchange_;
}

QString Configuration::Contest_Name() const
{
  return m_->Contest_Name_;
}

QString Configuration::Blacklist1() const
{
  return m_->Blacklist1_;
}

QString Configuration::Blacklist2() const
{
  return m_->Blacklist2_;
}

QString Configuration::Blacklist3() const
{
  return m_->Blacklist3_;
}

QString Configuration::Blacklist4() const
{
  return m_->Blacklist4_;
}

QString Configuration::Blacklist5() const
{
  return m_->Blacklist5_;
}

QString Configuration::Blacklist6() const
{
  return m_->Blacklist6_;
}

QString Configuration::Blacklist7() const
{
  return m_->Blacklist7_;
}

QString Configuration::Blacklist8() const
{
  return m_->Blacklist8_;
}

QString Configuration::Blacklist9() const
{
  return m_->Blacklist9_;
}

QString Configuration::Blacklist10() const
{
  return m_->Blacklist10_;
}

QString Configuration::Blacklist11() const
{
  return m_->Blacklist11_;
}

QString Configuration::Blacklist12() const
{
  return m_->Blacklist12_;
}

QString Configuration::Whitelist1() const
{
  return m_->Whitelist1_;
}

QString Configuration::Whitelist2() const
{
  return m_->Whitelist2_;
}

QString Configuration::Whitelist3() const
{
  return m_->Whitelist3_;
}

QString Configuration::Whitelist4() const
{
  return m_->Whitelist4_;
}

QString Configuration::Whitelist5() const
{
  return m_->Whitelist5_;
}

QString Configuration::Whitelist6() const
{
  return m_->Whitelist6_;
}

QString Configuration::Whitelist7() const
{
  return m_->Whitelist7_;
}

QString Configuration::Whitelist8() const
{
  return m_->Whitelist8_;
}

QString Configuration::Whitelist9() const
{
  return m_->Whitelist9_;
}

QString Configuration::Whitelist10() const
{
  return m_->Whitelist10_;
}

QString Configuration::Whitelist11() const
{
  return m_->Whitelist11_;
}

QString Configuration::Whitelist12() const
{
  return m_->Whitelist12_;
}

QString Configuration::Pass1() const
{
  return m_->Pass1_;
}

QString Configuration::Pass2() const
{
  return m_->Pass2_;
}

QString Configuration::Pass3() const
{
  return m_->Pass3_;
}

QString Configuration::Pass4() const
{
  return m_->Pass4_;
}

QString Configuration::Pass5() const
{
  return m_->Pass5_;
}

QString Configuration::Pass6() const
{
  return m_->Pass6_;
}

QString Configuration::Pass7() const
{
  return m_->Pass7_;
}

QString Configuration::Pass8() const
{
  return m_->Pass8_;
}

QString Configuration::Pass9() const
{
  return m_->Pass9_;
}

QString Configuration::Pass10() const
{
  return m_->Pass10_;
}

QString Configuration::Pass11() const
{
  return m_->Pass11_;
}

QString Configuration::Pass12() const
{
  return m_->Pass12_;
}

QString Configuration::Territory1() const
{
  return m_->Territory1_;
}

QString Configuration::Territory2() const
{
  return m_->Territory2_;
}

QString Configuration::Territory3() const
{
  return m_->Territory3_;
}

QString Configuration::Territory4() const
{
  return m_->Territory4_;
}

QString Configuration::highlight_orange_callsigns() const
{
  return m_->highlight_orange_callsigns_;
}

QString Configuration::highlight_blue_callsigns() const
{
  return m_->highlight_blue_callsigns_;
}

QDir Configuration::voice_directory () const
{
  return m_->voice_directory_;
}

// IC8TEM-Claude (8/12, voce 65): una casella puo' contenere piu' parole separate da virgola (la finestra Filtri
// mette nell'ultima casella le parole oltre la dodicesima): expand() le riapre in parole singole
// IC8TEM-Claude (16/12, voce 447 A7, IC8TEM: «Sì, fai la A7»): le tre liste si chiedono a ogni riga decodificata (filtri
// e evidenziazione). Riaprirle ogni volta costava 12-15 µs a riga con liste corte e 10-14 ms con 32.000 caratteri (voce
// 444): 0,5-0,7 s per periodo FT8 da 50 righe sul PC di sviluppo. Ora si riaprono solo quando le caselle cambiano: il
// confronto delle 12 caselle con quelle dell'ultima volta e' quasi gratis (testi condivisi). Stesso risultato di expand
namespace
{
  QStringList cachedExpand (QStringList const& boxes, int which)
  {
    thread_local QStringList keys[3];
    thread_local QStringList values[3];
    if (boxes != keys[which])
      {
        keys[which] = boxes;
        values[which] = nbm::KeywordFilters::expand (boxes);
      }
    return values[which];
  }
}

QStringList Configuration::pass_keywords() const
{
  return cachedExpand ({m_->Pass1_, m_->Pass2_, m_->Pass3_, m_->Pass4_, m_->Pass5_, m_->Pass6_,
          m_->Pass7_, m_->Pass8_, m_->Pass9_, m_->Pass10_, m_->Pass11_, m_->Pass12_}, 0);
}

QStringList Configuration::blacklist_keywords() const
{
  return cachedExpand ({m_->Blacklist1_, m_->Blacklist2_, m_->Blacklist3_, m_->Blacklist4_, m_->Blacklist5_, m_->Blacklist6_,
          m_->Blacklist7_, m_->Blacklist8_, m_->Blacklist9_, m_->Blacklist10_, m_->Blacklist11_, m_->Blacklist12_}, 1);
}

QStringList Configuration::whitelist_keywords() const
{
  return cachedExpand ({m_->Whitelist1_, m_->Whitelist2_, m_->Whitelist3_, m_->Whitelist4_, m_->Whitelist5_, m_->Whitelist6_,
          m_->Whitelist7_, m_->Whitelist8_, m_->Whitelist9_, m_->Whitelist10_, m_->Whitelist11_, m_->Whitelist12_}, 2);
}

nbm::KeywordFilters Configuration::keyword_filters () const
{
  nbm::KeywordFilters f;
  f.black = QStringList {m_->Blacklist1_, m_->Blacklist2_, m_->Blacklist3_, m_->Blacklist4_, m_->Blacklist5_, m_->Blacklist6_,
                         m_->Blacklist7_, m_->Blacklist8_, m_->Blacklist9_, m_->Blacklist10_, m_->Blacklist11_, m_->Blacklist12_};
  f.white = QStringList {m_->Whitelist1_, m_->Whitelist2_, m_->Whitelist3_, m_->Whitelist4_, m_->Whitelist5_, m_->Whitelist6_,
                         m_->Whitelist7_, m_->Whitelist8_, m_->Whitelist9_, m_->Whitelist10_, m_->Whitelist11_, m_->Whitelist12_};
  f.pass = QStringList {m_->Pass1_, m_->Pass2_, m_->Pass3_, m_->Pass4_, m_->Pass5_, m_->Pass6_,
                        m_->Pass7_, m_->Pass8_, m_->Pass9_, m_->Pass10_, m_->Pass11_, m_->Pass12_};
  f.territory = QStringList {m_->Territory1_, m_->Territory2_, m_->Territory3_, m_->Territory4_};
  f.blacklisted = m_->Blacklisted_;
  f.whitelisted = m_->Whitelisted_;
  f.alwaysPass = m_->AlwaysPass_;
  f.waitPounceOnly = m_->filters_for_Wait_and_Pounce_only_;
  f.word2 = m_->filters_for_word2_;
  f.twoDays = m_->twoDays_;
  return f;
}

// valori in memoria, campi nascosti della vecchia linguetta (cosi' un OK nelle Impostazioni non li riporta indietro)
// e impostazioni salvate subito, con le stesse chiavi di WSJT-X
void Configuration::set_keyword_filters (nbm::KeywordFilters const& in)
{
  auto const f = [&in] {
      auto c = in;
      c.black = nbm::KeywordFilters::pad (c.black, nbm::KeywordFilters::boxes);
      c.white = nbm::KeywordFilters::pad (c.white, nbm::KeywordFilters::boxes);
      c.pass = nbm::KeywordFilters::pad (c.pass, nbm::KeywordFilters::boxes);
      c.territory = nbm::KeywordFilters::pad (c.territory, nbm::KeywordFilters::territories);
      return c;
    } ();
  auto * ui = m_->ui_.data ();
  QList<QString *> const black {&m_->Blacklist1_, &m_->Blacklist2_, &m_->Blacklist3_, &m_->Blacklist4_, &m_->Blacklist5_, &m_->Blacklist6_,
                                &m_->Blacklist7_, &m_->Blacklist8_, &m_->Blacklist9_, &m_->Blacklist10_, &m_->Blacklist11_, &m_->Blacklist12_};
  QList<QString *> const white {&m_->Whitelist1_, &m_->Whitelist2_, &m_->Whitelist3_, &m_->Whitelist4_, &m_->Whitelist5_, &m_->Whitelist6_,
                                &m_->Whitelist7_, &m_->Whitelist8_, &m_->Whitelist9_, &m_->Whitelist10_, &m_->Whitelist11_, &m_->Whitelist12_};
  QList<QString *> const pass {&m_->Pass1_, &m_->Pass2_, &m_->Pass3_, &m_->Pass4_, &m_->Pass5_, &m_->Pass6_,
                               &m_->Pass7_, &m_->Pass8_, &m_->Pass9_, &m_->Pass10_, &m_->Pass11_, &m_->Pass12_};
  QList<QString *> const terr {&m_->Territory1_, &m_->Territory2_, &m_->Territory3_, &m_->Territory4_};
  QList<QLineEdit *> const blackUi {ui->Blacklist1, ui->Blacklist2, ui->Blacklist3, ui->Blacklist4, ui->Blacklist5, ui->Blacklist6,
                                    ui->Blacklist7, ui->Blacklist8, ui->Blacklist9, ui->Blacklist10, ui->Blacklist11, ui->Blacklist12};
  QList<QLineEdit *> const whiteUi {ui->Whitelist1, ui->Whitelist2, ui->Whitelist3, ui->Whitelist4, ui->Whitelist5, ui->Whitelist6,
                                    ui->Whitelist7, ui->Whitelist8, ui->Whitelist9, ui->Whitelist10, ui->Whitelist11, ui->Whitelist12};
  QList<QLineEdit *> const passUi {ui->Pass1, ui->Pass2, ui->Pass3, ui->Pass4, ui->Pass5, ui->Pass6,
                                   ui->Pass7, ui->Pass8, ui->Pass9, ui->Pass10, ui->Pass11, ui->Pass12};
  QList<QLineEdit *> const terrUi {ui->Territory1, ui->Territory2, ui->Territory3, ui->Territory4};
  auto put = [] (QList<QString *> const& dst, QList<QLineEdit *> const& edits, QStringList const& src) {
      for (int i = 0; i < dst.size (); ++i)
        {
          *dst[i] = src.value (i);
          edits[i]->setText (src.value (i));
        }
    };
  put (black, blackUi, f.black);
  put (white, whiteUi, f.white);
  put (pass, passUi, f.pass);
  put (terr, terrUi, f.territory);
  m_->Blacklisted_ = f.blacklisted;
  m_->Whitelisted_ = f.whitelisted;
  m_->AlwaysPass_ = f.alwaysPass;
  m_->filters_for_Wait_and_Pounce_only_ = f.waitPounceOnly;
  m_->filters_for_word2_ = f.word2;
  m_->twoDays_ = f.twoDays;
  ui->cbBlacklist->setChecked (f.blacklisted);
  ui->cbWhitelist->setChecked (f.whitelisted);
  ui->cbPass->setChecked (f.alwaysPass);
  ui->cb_filters_for_Wait_and_Pounce_only->setChecked (f.waitPounceOnly);
  ui->cb_filters_for_word2->setChecked (f.word2);
  ui->cb_twoDays->setChecked (f.twoDays);
  SettingsGroup g {m_->settings_, "Configuration"};
  f.save (*m_->settings_);
}

auto Configuration::special_op_id () const -> SpecialOperatingActivity
{
  return m_->bSpecialOp_ ? static_cast<SpecialOperatingActivity> (m_->SelectedActivity_) : SpecialOperatingActivity::NONE;
}

void Configuration::set_location (QString const& grid_descriptor)
{
  // change the dynamic grid
  // qDebug () << "Configuration::set_location - location:" << grid_descriptor;
  m_->dynamic_grid_ = grid_descriptor.trimmed ();
}

void Configuration::setSpecial_Q65_Pileup()
{
  m_->bSpecialOp_=true;
  m_->ui_->cbSpecialOpActivity->setChecked(m_->bSpecialOp_);
  m_->ui_->rbQ65pileup->setChecked(true);
  m_->SelectedActivity_ = static_cast<int> (SpecialOperatingActivity::Q65_PILEUP);
  m_->write_settings();
}

void Configuration::setSpecial_Hound()
{
  m_->bSpecialOp_=true;
  m_->ui_->cbSpecialOpActivity->setChecked(m_->bSpecialOp_);
  m_->ui_->rbHound->setChecked(true);
  m_->SelectedActivity_ = static_cast<int> (SpecialOperatingActivity::HOUND);
  m_->write_settings();
}

void Configuration::setSpecial_Fox()
{
  m_->bSpecialOp_=true;
  m_->ui_->cbSpecialOpActivity->setChecked(m_->bSpecialOp_);
  m_->ui_->rbFox->setChecked(true);
  m_->SelectedActivity_ = static_cast<int> (SpecialOperatingActivity::FOX);
  m_->write_settings();
}

void Configuration::setSpecial_None()
{
  m_->bSpecialOp_=false;
  m_->ui_->cbSpecialOpActivity->setChecked(m_->bSpecialOp_);
  m_->write_settings();
}

void Configuration::setSpecial_On()
{
  m_->bSpecialOp_=true;
  m_->ui_->cbSpecialOpActivity->setChecked(m_->bSpecialOp_);
  m_->write_settings();
}

void Configuration::toggle_SF()
{
  if (m_->bSuperFox_) {
    m_->ui_->cbSuperFox->setChecked(false);
  } else {
    m_->ui_->cbSuperFox->setChecked(true);
  }
  m_->bSuperFox_ = m_->ui_->cbSuperFox->isChecked ();
  m_->write_settings();
}

QString Configuration::OTPSeed() const
{
  return m_->OTPSeed_;
}

QString Configuration::OTPUrl() const
{
  return m_->OTPUrl_;
}

unsigned int Configuration::OTPinterval() const
{
  return m_->OTPinterval_;
}

bool Configuration::OTPEnabled() const
{
  return m_->OTPSeed_.size() == 16 && m_->OTPEnabled_;
}

bool Configuration::ShowOTP () const
{
  return m_->ShowOTP_;
}

namespace
{
#if defined (Q_OS_MAC)
  char const * app_root = "/../../../";
#else
  char const * app_root = "/../";
#endif
  QString doc_path ()
  {
#if CMAKE_BUILD
    if (QDir::isRelativePath (CMAKE_INSTALL_DOCDIR))
      {
	// IC8TEM-Claude (19/12, voce 543): anche nel bundle rinominato (NBMODES-IC8TEM.app), vedi qt_helpers.cpp
	QString root {app_root};   // "/../../../" -> "../../.."
	root.chop (1);
	root.remove (0, 1);
	return resolve_installed_data_directory (QApplication::applicationDirPath (),
	                                         QString::fromUtf8 (CMAKE_INSTALL_DOCDIR), root).absolutePath ();
      }
    return CMAKE_INSTALL_DOCDIR;
#else
    return QApplication::applicationDirPath ();
#endif
  }

}

bool Configuration::impl::eventFilter (QObject *object, QEvent *event)
{
  if (event->type () == QEvent::KeyPress)
    {
      auto key_event = static_cast<QKeyEvent *> (event);
      auto const navigation_modifiers = key_event->modifiers ()
        & (Qt::ShiftModifier | Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier);
      auto const is_forward_tab = key_event->key () == Qt::Key_Tab
        && navigation_modifiers == Qt::NoModifier;
      auto const is_reverse_tab = (key_event->key () == Qt::Key_Tab
                                   && navigation_modifiers == Qt::ShiftModifier)
        || (key_event->key () == Qt::Key_Backtab
            && (navigation_modifiers == Qt::NoModifier
                || navigation_modifiers == Qt::ShiftModifier));
      auto const is_tab = is_forward_tab || is_reverse_tab;
      if (is_tab)
        {
          auto const path = current_settings_focus_path ();
          auto object_widget = qobject_cast<QWidget *> (object);
          auto current_index = settings_focus_index (path, QApplication::focusWidget ());
          if (current_index < 0)
            {
              current_index = settings_focus_index (path, object_widget);
            }
          if (current_index >= 0)
            {
              return move_settings_focus (path, current_index, is_reverse_tab);
            }
        }
    }

  return QDialog::eventFilter (object, event);
}

void Configuration::impl::register_settings_focus_page (QWidget * page, QList<QWidget *> const& tab_stops)
{
  settings_focus_pages_.append ({page, tab_stops});

  for (auto control : tab_stops)
    {
      control->setFocusPolicy (Qt::StrongFocus);
      control->installEventFilter (this);
    }
}

void Configuration::impl::showEvent (QShowEvent * event)
{
  // IC8TEM-Claude (9/12, voce 39 G5): stile dei bozzetti col tema scelto (Vista › Tema), rifatto a ogni
  // apertura perche' il tema si cambia anche a finestra chiusa. Stessa regola della finestra principale:
  // nelle prove (--test-mode) senza NBM_TEST_GUI resta l'aspetto «WSJT-X classico».
  auto const nbm_theme = (QStandardPaths::isTestModeEnabled () && !qEnvironmentVariableIsSet ("NBM_TEST_GUI"))
    ? QStringLiteral ("WSJT-X classico") : settings_->value ("NBM/Theme", nbm::defaultThemeName ()).toString ();
  nbm_more_ensure ();   // voce 526: anche quando la finestra si mostra senza exec (prove, foto); prima della misura
  nbm_show_pending_box ();   // voce 679: dopo i controlli della 526 (il riquadro del rotore nasce li')
  SettingsDialogLayout::applyStyle (*this, *ui_, nbm_theme);
  QDialog::showEvent (event);
  if (!event->spontaneous ())
    {
      flex_dax_listed_ = false;   // voce 280: DAX può essere stato avviato nel frattempo
      nbm_update_flex_dax ();
    }

  auto * window = windowHandle ();
  auto * screen = window ? window->screen () : QGuiApplication::primaryScreen ();
  if (!screen)
    {
      return;
    }

  // #14 (3/12): la finestra Impostazioni si adatta SEMPRE al contenuto. Prima la
  // dimensione sul contenuto (preferredWindowSize: larghezza del tab piu' largo,
  // altezza della seconda piu' alta cosi' solo la piu' alta scorre) si usava solo al
  // primo avvio; dopo riapriva alla geometria salvata, che lasciava spazi vuoti o
  // costringeva allo scroll su tab diversi. La posizione salvata resta (restoreGeometry).
  // IC8TEM-Claude (4/12, impostazioni e decodifiche): il calcolo impagina tutte le schede nel thread
  // dell'interfaccia (secondi al primo giro su un PC lento); si rifa' solo se cambia cio' da cui dipende
  QElapsedTimer layout_timer;
  layout_timer.start ();
  auto const size_key = QString {"%1|%2|%3|%4"}.arg (font ().toString ())
    .arg (screen->logicalDotsPerInch ()).arg (ui_->configuration_tabs->count ()).arg (nbm_theme);
  if (!preferred_size_cache_.isValid () || size_key != preferred_size_key_)
    {
      preferred_size_cache_ = SettingsDialogLayout::preferredWindowSize (*this, *ui_);
      preferred_size_key_ = size_key;
    }
  auto const requested_size = preferred_size_cache_;
  auto const layout_ms = layout_timer.elapsed ();
  use_default_geometry_ = false;
  // IC8TEM-Claude (4/12, #14): al primo showEvent su alcuni Windows 7 la cornice non esiste
  // ancora e frameMargins() e' zero: si stima con l'altezza della barra del titolo dello stile,
  // altrimenti la finestra risultava alta una barra del titolo in piu' dello schermo utile.
  auto frame_margins = window ? window->frameMargins () : QMargins {};
  if (frame_margins.isNull ())
    {
      int const side = 8;
      frame_margins = QMargins {side, style ()->pixelMetric (QStyle::PM_TitleBarHeight, nullptr, this) + side,
                                side, side};
    }
  auto const available = screen->availableGeometry ();
  auto const bounded_size = SettingsDialogLayout::boundedWindowSize (
    requested_size, available.size (), frame_margins);
  if (bounded_size != size ())
    {
      resize (bounded_size);
    }
  // IC8TEM-Claude (4/12, #14): anche la POSIZIONE (ricordata da restoreGeometry) deve tenere la
  // finestra intera nello schermo utile, contro lo schermo su cui Qt l'ha messa (non il primario).
  // move() di una finestra vuole l'angolo della cornice: si converte dall'angolo del contenuto
  // con lo scarto reale geometry()-pos(), che vale anche quando la cornice non e' ancora nota.
  QPoint const client_top_left = geometry ().topLeft ();
  QRect const frame {client_top_left - QPoint {frame_margins.left (), frame_margins.top ()},
                     QSize {bounded_size.width () + frame_margins.left () + frame_margins.right (),
                            bounded_size.height () + frame_margins.top () + frame_margins.bottom ()}};
  auto const frame_top_left = SettingsDialogLayout::boundedWindowPosition (frame, available);
  if (frame_top_left != frame.topLeft ())
    {
      auto const target_client = frame_top_left + QPoint {frame_margins.left (), frame_margins.top ()};
      move (target_client - (geometry ().topLeft () - pos ()));
    }
  LOG_INFO (QString {"Impostazioni: schermo utile %1x%2 in %3,%4, finestra %5x%6 (richiesta %7x%8) in %9,%10, impaginazione %11 ms"}
            .arg (available.width ()).arg (available.height ()).arg (available.x ()).arg (available.y ())
            .arg (bounded_size.width ()).arg (bounded_size.height ())
            .arg (requested_size.width ()).arg (requested_size.height ())
            .arg (geometry ().x ()).arg (geometry ().y ()).arg (layout_ms));
}

QList<QWidget *> Configuration::impl::current_settings_focus_path () const
{
  auto const current_page = ui_->configuration_tabs->currentWidget ();
  for (auto const& focus_page : settings_focus_pages_)
    {
      if (focus_page.page == current_page)
        {
          auto path = QList<QWidget *> {ui_->configuration_tabs};
          path.append (focus_page.tab_stops);
          path.append (settings_dialog_buttons ());
          return path;
        }
    }

  return {};
}

QList<QWidget *> Configuration::impl::settings_dialog_buttons () const
{
  QList<QWidget *> buttons;
  auto const button_box = ui_->configuration_dialog_button_box;
  for (auto button : {
       button_box->button (QDialogButtonBox::Ok),
       button_box->button (QDialogButtonBox::Cancel),
       })
    {
      if (button)
        {
          buttons.append (button);
        }
    }

  std::sort (buttons.begin (), buttons.end (), [button_box] (QWidget * lhs, QWidget * rhs) {
    auto const lhs_center = lhs->geometry ().center ();
    auto const rhs_center = rhs->geometry ().center ();
    if (button_box->orientation () == Qt::Vertical && lhs_center.y () != rhs_center.y ())
      {
        return lhs_center.y () < rhs_center.y ();
      }

    if (button_box->layoutDirection () == Qt::RightToLeft)
      {
        return lhs_center.x () > rhs_center.x ();
      }

    return lhs_center.x () < rhs_center.x ();
  });

  return buttons;
}

int Configuration::impl::settings_focus_index (QList<QWidget *> const& path, QWidget * widget) const
{
  if (!widget)
    {
      return -1;
    }

  auto const tab_bar = ui_->configuration_tabs->tabBar ();
  for (int index = 0; index < path.size (); ++index)
    {
      if (path.at (index) == widget
          || (path.at (index) == ui_->configuration_tabs && tab_bar == widget))
        {
          return index;
        }
    }

  return -1;
}

bool Configuration::impl::move_settings_focus (QList<QWidget *> const& path, int current_index, bool reverse)
{
  if (current_index < 0 || path.isEmpty ())
    {
      return false;
    }

  auto const direction = reverse ? -1 : 1;
  for (int offset = 1; offset <= path.size (); ++offset)
    {
      auto const next_index = (current_index + direction * offset + path.size ()) % path.size ();
      auto next = path.at (next_index);
      if (next->isEnabledTo (this) && next->isVisibleTo (this))
        {
          next->setFocus (reverse ? Qt::BacktabFocusReason : Qt::TabFocusReason);
          return true;
        }
    }

  return false;
}

Configuration::impl::impl (Configuration * self, QNetworkAccessManager * network_manager
                           , QDir const& temp_directory, QSettings * settings, LogBook * logbook
                           , QWidget * parent)
  : QDialog {parent}
  , construction_trace_ {"configuration.construct"}
  , self_ {self}
  , transceiver_thread_ {nullptr}
  , ui_ {new Ui::configuration_dialog}
  , network_manager_ {network_manager}
  , settings_ {settings}
  , logbook_ {logbook}
  , doc_dir_ {doc_path ()}
  , data_dir_ {installed_data_directory ()}
  , temp_dir_ {temp_directory}
  , writeable_data_dir_ {QStandardPaths::writableLocation (QStandardPaths::DataLocation)}
  , lotw_users_ {network_manager_}
  , cloudlog_ {self, network_manager_}
  , restart_sound_input_device_ {false}
  , restart_sound_output_device_ {false}
  , restart_tci_device_ {false}
  , frequencies_ {&bands_}
  , next_frequencies_ {&bands_}
  , stations_ {&bands_}
  , next_stations_ {&bands_}
  , frequency_dialog_ {new FrequencyDialog {&regions_, &modes_, this}}
  , station_delete_action_ {tr ("&Delete"), nullptr}
  , station_insert_action_ {tr ("&Insert ..."), nullptr}
  , station_dialog_ {new StationDialog {&next_stations_, &bands_, this}}
  , highlight_by_mode_ {false}
  , highlight_only_fields_ {false}
  , include_WAE_entities_ {false}
  , highlight_73_ {false}
  , highlight_orange_ {false}
  , highlight_blue_ {false}
  , bSpecialOp_ {false}
  , alternate_erase_button_ {false}
  , show_country_names_ {false}
  , LotW_days_since_upload_ {0}
  , last_port_type_ {TransceiverFactory::Capabilities::none}
  , rig_is_dummy_ {false}
  , is_tci_ {false}
  , rig_active_ {false}
  , have_rig_ {false}
  , rig_changed_ {false}
  , rig_resolution_ {0}
  , frequency_calibration_disabled_ {false}
  , transceiver_command_number_ {0}
  , initializing_models_ {false}
  , degrade_ {0.}               // initialize to zero each run, not
                                // saved in settings
  , udp_server_name_edited_ {false}
  , dns_lookup_id_ {-1}
  , audio_input_channel_ {AudioDevice::Mono}
  , next_audio_input_channel_ {AudioDevice::Mono}
  , audio_output_channel_ {AudioDevice::Mono}
  , next_audio_output_channel_ {AudioDevice::Mono}
  , default_audio_input_device_selected_ {false}
  , default_audio_output_device_selected_ {false}
{
  {
    PerformanceTrace::Phase ui_setup {"configuration.ui_setup"};
    ui_->setupUi (this);
  }

  // #14 (3/12): compattazione uniforme delle Impostazioni. Riduce la spaziatura e i margini
  // eccessivi in tutte le schede per togliere lo spazio vuoto, senza toccare la struttura
  // (non allarga mai nulla: agisce solo quando i valori superano le soglie compatte).
  for (auto * lay : ui_->configuration_tabs->findChildren<QLayout *> ())
    {
      if (lay->spacing () > 6) lay->setSpacing (6);
      auto const m = lay->contentsMargins ();
      lay->setContentsMargins (qMin (m.left (), 9), qMin (m.top (), 6),
                               qMin (m.right (), 9), qMin (m.bottom (), 6));
    }

  // NBMODES-IC8TEM (voce 68): riquadro Icom LAN sotto il campo della porta CAT (solo con la radio "Icom LAN")
  icomlan_box_ = new nbm::IcomLanBox {ui_->CAT_control_group_box};
  if (auto * cat_layout = qobject_cast<QBoxLayout *> (ui_->CAT_control_group_box->layout ()))
    cat_layout->insertWidget (1, icomlan_box_);
  icomlan_box_->setVisible (false);

  // IC8TEM-Claude (11/12, voce 280, IC8TEM: «Sì, procedi»): le DAX di SmartSDR sono schede di Windows come
  // le altre; sotto l'elenco una riga di aiuto e, con una radio Flex, il pulsante che le propone.
  {
    auto * flex_row = new QHBoxLayout;
    flex_dax_label_ = new QLabel {ui_->soundcard_group_box};
    flex_dax_label_->setObjectName ("flex_dax_label");
    flex_dax_label_->setWordWrap (true);
    flex_dax_label_->setVisible (false);
    flex_dax_button_ = new QPushButton {tr ("Use DAX"), ui_->soundcard_group_box};
    flex_dax_button_->setObjectName ("flex_dax_button");
    flex_dax_button_->setAutoDefault (false);   // Invio nel dialogo non deve cambiare le schede
    flex_dax_button_->setVisible (false);
    flex_row->addWidget (flex_dax_label_, 1);
    flex_row->addWidget (flex_dax_button_);
    ui_->gridLayout_6->addLayout (flex_row, 4, 0, 1, 5);
    connect (flex_dax_button_, &QPushButton::clicked, this, &Configuration::impl::nbm_use_flex_dax);
    for (auto * combo : {static_cast<QComboBox *> (ui_->sound_input_combo_box)
                         , static_cast<QComboBox *> (ui_->sound_output_combo_box)})
      {
        connect (combo, QOverload<int>::of (&QComboBox::currentIndexChanged), this, [this] {nbm_update_flex_dax ();});
      }
  }

  // IC8TEM-Claude (9/12, voce 91, proposta di IZ0JNY): con il TCI NBMODES può regolare da solo il guadagno
  // di ricezione (agc_gain) per tenere il livello della barretta attorno a 30 dB. Spenta di serie.
  tci_agc_check_box_ = new QCheckBox {tr ("Allow NBMODES to adjust AGC"), ui_->CAT_control_group_box};
  tci_agc_check_box_->setObjectName ("tci_agc_check_box");
  tci_agc_check_box_->setToolTip (tr ("<html><head/><body><p>With a TCI radio (SunSDR/ExpertSDR) NBMODES slowly adjusts the "
                                      "receiver gain (AGC gain) so that the input level stays near 30 dB on the level meter. "
                                      "Only while receiving, at most one 3 dB step every two periods, within 20 dB of the "
                                      "value found at start; the original value is restored when the option is turned off "
                                      "or the radio is closed.</p></body></html>"));
  if (auto * cat_layout = qobject_cast<QBoxLayout *> (ui_->CAT_control_group_box->layout ()))
    cat_layout->insertWidget (2, tci_agc_check_box_);
  tci_agc_check_box_->setVisible (false);
  // IC8TEM-Claude (11/12, voce 254, IC8TEM: «da 250 a 255», JTDX 2.2.160 rc4): ritardo dell'audio TX TCI
  {
    tci_sr_row_ = new QWidget {ui_->CAT_control_group_box};
    auto * h = new QHBoxLayout {tci_sr_row_};
    h->setContentsMargins (0, 0, 0, 0);
    tci_tx_buffer_spin_ = new QSpinBox {tci_sr_row_};
    tci_tx_buffer_spin_->setRange (0, 500);
    tci_tx_buffer_spin_->setSingleStep (10);
    tci_tx_buffer_spin_->setSuffix (tr (" ms"));
    tci_tx_buffer_spin_->setSpecialValueText (tr ("SDR default"));
    tci_tx_buffer_spin_->setToolTip (tr ("TCI TX audio buffering time sent to the SDR program (tx_stream_audio_buffering). "
                                         "0 = do not send it, the SDR program keeps its own value. Do not use it to correct "
                                         "the RX delay: the DT of your TX signal would get wrong."));
    auto * lbl = new QLabel {tr ("TX audio buffer:"), tci_sr_row_};
    lbl->setBuddy (tci_tx_buffer_spin_);
    h->addWidget (lbl);
    h->addWidget (tci_tx_buffer_spin_);
    // IC8TEM-Claude (12/12, IC8TEM: «Rimasti JTDX», JTDX 2.2.160 rc8): audio TCI a 12000 Hz, spento di serie
    tci_audio12k_check_ = new QCheckBox {tr ("Audio at 12 kHz"), tci_sr_row_};
    tci_audio12k_check_->setObjectName ("tci_audio12k_check");
    tci_audio12k_check_->setToolTip (tr ("<html><head/><body><p>Ask the SDR program for TCI audio at 12000 Hz instead of "
                                         "48000 Hz: four times less data and no down-sampling filter, useful on slow PCs. "
                                         "If the SDR program does not accept it, NBMODES keeps working at 48000 Hz. "
                                         "Applies the next time the TCI audio starts.</p></body></html>"));
    h->addWidget (tci_audio12k_check_);
    h->addStretch (1);
    if (auto * cat_layout = qobject_cast<QBoxLayout *> (ui_->CAT_control_group_box->layout ()))
      cat_layout->insertWidget (3, tci_sr_row_);
    tci_sr_row_->setVisible (false);
  }

  // IC8TEM-Claude (4/12): ricerca automatica delle impostazioni CAT, accanto a «Test CAT»
  cat_auto_detect_button_ = new QPushButton {tr ("Find CAT settings"), this};
  cat_auto_detect_button_->setToolTip (tr ("<html><head/><body><p>Tries the serial ports, speeds, handshake and RTS line "
                                           "until the radio answers, then proposes the settings that work.</p>"
                                           "<p>The radio must be on and connected. It never transmits.</p></body></html>"));
  ui_->horizontalLayout_11->insertWidget (1, cat_auto_detect_button_);
  connect (cat_auto_detect_button_, &QPushButton::clicked, this, [this] {cat_auto_detect ();});

  // Strumento di audit (gated): con NBM_DUMP_TABS=<cartella> salva ogni linguetta delle
  // Impostazioni come PNG, per rivedere formattazione e porzioni vuote. Non tocca l'uso normale.
  if (qEnvironmentVariableIsSet ("NBM_DUMP_TABS"))
    {
      QTimer::singleShot (1500, this, [this] {
          QString const dir = qEnvironmentVariable ("NBM_DUMP_TABS");
          auto const wh = qEnvironmentVariable ("NBM_DUMP_SIZE", "1000x760").split ('x');
          resize (wh.value (0, "1000").toInt (), wh.value (1, "760").toInt ());
          show ();
          QCoreApplication::processEvents ();
          auto * tw = ui_->configuration_tabs;
          for (int i = 0; i < tw->count (); ++i)
            {
              tw->setCurrentIndex (i);
              for (int k = 0; k < 4; ++k) QCoreApplication::processEvents ();
              grab ().save (QString {"%1/tab_%2.png"}.arg (dir).arg (i, 2, 10, QChar {'0'}));
            }
          QCoreApplication::quit ();
        });
    }

  ui_->language_combo_box->addItem (tr ("System default"), QString {});
  ui_->language_combo_box->addItem (tr ("English"), QStringLiteral ("en"));
  QList<QPair<QString, QString>> languages;
  for (auto const& language : L10nLoader::available_languages ())
    {
      if (language == "en") continue;
      QLocale const locale {language};
      auto name = locale.nativeLanguageName ();
      if (language.contains ('_')) name += " (" + locale.nativeCountryName () + ')';
      languages.append ({name, language});
    }
  std::sort (languages.begin (), languages.end (), [] (auto const& left, auto const& right) {
      return QString::localeAwareCompare (left.first, right.first) < 0;
    });
  for (auto const& language : languages)
    ui_->language_combo_box->addItem (language.first, language.second);

  SettingsDialogLayout::install (*ui_);

  // IC8TEM-Claude (9/12, voce 105): le righe per l'indirizzo non valido, accanto ai campi
  udp_server_format_label_ = new_address_label (ui_->udp_server_line_edit->parentWidget (), "udp_server_format_label");
  ui_->udp_server_error_layout->insertWidget (0, udp_server_format_label_, 1);   // a tutta riga
  n1mm_server_format_label_ = new_address_label (ui_->n1mm_server_name_line_edit->parentWidget (), "n1mm_server_format_label");
  ui_->n1mm_server_error_layout->insertWidget (0, n1mm_server_format_label_, 1);
  cat_address_label_ = new_address_label (ui_->CAT_control_group_box, "cat_address_error_label");
  if (auto * cat_layout = qobject_cast<QBoxLayout *> (ui_->CAT_control_group_box->layout ()))
    cat_layout->insertWidget (1, cat_address_label_);   // subito sotto il campo della porta
  connect (ui_->CAT_port_combo_box->lineEdit (), &QLineEdit::editingFinished, this, [this] {check_cat_address ();});
  connect (ui_->CAT_port_combo_box, QOverload<int>::of (&QComboBox::activated), this, [this] (int) {check_cat_address ();});
  connect (ui_->CAT_port_combo_box, &QComboBox::editTextChanged, this, [this] {
      cat_address_label_->hide ();   // si ricontrolla quando l'operatore ha finito
      ui_->CAT_port_combo_box->setAccessibleDescription ({});
    });

  connect (ui_->n1mm_server_name_line_edit, &QLineEdit::editingFinished, this, [this] {
      update_udp_destination_error (ui_->n1mm_server_name_line_edit, ui_->n1mm_server_error_label);
      check_n1mm_address ();
    });
  connect (ui_->n1mm_server_name_line_edit, &QLineEdit::textChanged, this, [this] {
      n1mm_server_format_label_->hide ();
      update_udp_destination_error (ui_->n1mm_server_name_line_edit, ui_->n1mm_server_error_label);
    });

  installEventFilter (this);
  ui_->configuration_tabs->setFocusPolicy (Qt::StrongFocus);
  ui_->configuration_tabs->installEventFilter (this);
  ui_->configuration_tabs->tabBar ()->installEventFilter (this);
  ui_->configuration_dialog_button_box->installEventFilter (this);
  for (auto button : settings_dialog_buttons ())
    {
      button->setFocusPolicy (Qt::StrongFocus);
      button->installEventFilter (this);
    }

  auto update_rig_invariants_when_checked = [this] (QButtonGroup *button_group) {
#if QT_VERSION < QT_VERSION_CHECK(5, 15, 0)
    connect (button_group, QOverload<int, bool>::of (&QButtonGroup::buttonToggled),
#else
    connect (button_group, &QButtonGroup::idToggled,
#endif
             this, [this] (int, bool checked) {
               if (checked && !initializing_models_)
                 {
                   set_rig_invariants ();
                 }
             });
  };
  update_rig_invariants_when_checked (ui_->CAT_data_bits_button_group);
  update_rig_invariants_when_checked (ui_->CAT_stop_bits_button_group);
  update_rig_invariants_when_checked (ui_->CAT_handshake_button_group);
  update_rig_invariants_when_checked (ui_->PTT_method_button_group);
  update_rig_invariants_when_checked (ui_->split_mode_button_group);
  update_rig_invariants_when_checked (ui_->TX_mode_button_group);
  update_rig_invariants_when_checked (ui_->TX_audio_source_button_group);
  connect (ui_->tci_audio_check_box, &QCheckBox::toggled, this, &Configuration::impl::stop_test_ptt);
  connect (ui_->tci_tx_audio_check_box, &QCheckBox::toggled, this, &Configuration::impl::stop_test_ptt);
  connect (ui_->tci_tx_audio_check_box, &QCheckBox::clicked, this, [this] (bool checked) {
      tci_tx_audio_ = checked;
      load_audio_devices (QAudio::AudioOutput, ui_->sound_output_combo_box, &next_audio_output_device_);
      next_audio_output_device_ = QAudioDeviceInfo {};
      {
        SettingsGroup g {settings_, "Configuration"};   // voce 593: togliendo la spunta torna la scheda salvata, se c'era
        if (checked || settings_->value ("SoundOutName").toString () != "TCI audio") find_audio_devices (false, true);
      }
      if (is_tci_ && checked) ui_->sound_output_channel_combo_box->setCurrentIndex (0);
    });
  connect (ui_->PWR_and_SWR_check_box, &QCheckBox::toggled, this, &Configuration::impl::stop_test_ptt);
  // IC8TEM-Claude (16/12, voce 413): lo spegnimento si conferma quando si spunta la casella
  connect (ui_->rig_power_off_check_box, &QCheckBox::toggled, this, [this] (bool checked) {
      if (!checked) return;
      if (MessageBox::Yes != MessageBox::query_message (this, tr ("Switch off the radio when NBMODES closes?"),
            tr ("When you confirm the exit from NBMODES, it will switch off the radio via CAT.\n\n"
                "Never during a transmission, after a CAT error or a crash, or while NBMODES shares the radio "
                "(Rigctl or TCI server). Do not use it if other programs reach the radio through a virtual COM "
                "port or a network bridge (ser2net). Some radios cannot be switched on again via CAT: check "
                "yours before relying on it."),
            {}, MessageBox::Yes | MessageBox::No, MessageBox::No))
        {
          QSignalBlocker const quiet {ui_->rig_power_off_check_box};
          ui_->rig_power_off_check_box->setChecked (false);
        }
    });

  auto set_accessible_line_edit_names = [] (QList<QLineEdit *> const& line_edits,
                                            QString const& name_template) {
    for (int index = 0; index < line_edits.size (); ++index)
      {
        line_edits.at (index)->setAccessibleName (name_template.arg (index + 1));
      }
  };
  set_accessible_line_edit_names ({
    ui_->Territory1,
    ui_->Territory2,
    ui_->Territory3,
    ui_->Territory4,
  }, tr ("Wanted territory %1"));
  set_accessible_line_edit_names ({
    ui_->Blacklist1,
    ui_->Blacklist2,
    ui_->Blacklist3,
    ui_->Blacklist4,
    ui_->Blacklist5,
    ui_->Blacklist6,
    ui_->Blacklist7,
    ui_->Blacklist8,
    ui_->Blacklist9,
    ui_->Blacklist10,
    ui_->Blacklist11,
    ui_->Blacklist12,
  }, tr ("Blacklist keyword %1"));
  set_accessible_line_edit_names ({
    ui_->Whitelist1,
    ui_->Whitelist2,
    ui_->Whitelist3,
    ui_->Whitelist4,
    ui_->Whitelist5,
    ui_->Whitelist6,
    ui_->Whitelist7,
    ui_->Whitelist8,
    ui_->Whitelist9,
    ui_->Whitelist10,
    ui_->Whitelist11,
    ui_->Whitelist12,
  }, tr ("Whitelist keyword %1"));
  set_accessible_line_edit_names ({
    ui_->Pass1,
    ui_->Pass2,
    ui_->Pass3,
    ui_->Pass4,
    ui_->Pass5,
    ui_->Pass6,
    ui_->Pass7,
    ui_->Pass8,
    ui_->Pass9,
    ui_->Pass10,
    ui_->Pass11,
    ui_->Pass12,
  }, tr ("Always pass keyword %1"));

  ui_->CAT_port_combo_box->setAccessibleName (tr ("CAT control port"));
  ui_->CAT_serial_baud_combo_box->setAccessibleName (tr ("CAT baud rate"));
  ui_->CAT_default_bit_radio_button->setAccessibleName (tr ("Default CAT data bits"));
  ui_->CAT_7_bit_radio_button->setAccessibleName (tr ("Seven CAT data bits"));
  ui_->CAT_8_bit_radio_button->setAccessibleName (tr ("Eight CAT data bits"));
  ui_->CAT_default_stop_bit_radio_button->setAccessibleName (tr ("Default CAT stop bits"));
  ui_->CAT_one_stop_bit_radio_button->setAccessibleName (tr ("One CAT stop bit"));
  ui_->CAT_two_stop_bit_radio_button->setAccessibleName (tr ("Two CAT stop bits"));
  ui_->CAT_handshake_default_radio_button->setAccessibleName (tr ("Default CAT handshake"));
  ui_->CAT_handshake_none_radio_button->setAccessibleName (tr ("No CAT handshake"));
  ui_->CAT_handshake_xon_radio_button->setAccessibleName (tr ("XON/XOFF CAT handshake"));
  ui_->CAT_handshake_hardware_radio_button->setAccessibleName (tr ("Hardware CAT handshake"));
  ui_->force_DTR_combo_box->setAccessibleName (tr ("Force DTR control line"));
  ui_->force_RTS_combo_box->setAccessibleName (tr ("Force RTS control line"));
  ui_->PTT_VOX_radio_button->setAccessibleName (tr ("VOX PTT method"));
  ui_->PTT_DTR_radio_button->setAccessibleName (tr ("DTR PTT method"));
  ui_->PTT_CAT_radio_button->setAccessibleName (tr ("CAT PTT method"));
  ui_->PTT_RTS_radio_button->setAccessibleName (tr ("RTS PTT method"));
  ui_->PTT_port_combo_box->setAccessibleName (tr ("PTT control port"));
  ui_->TX_source_data_radio_button->setAccessibleName (tr ("Rear or data transmit audio source"));
  ui_->TX_source_mic_radio_button->setAccessibleName (tr ("Front or mic transmit audio source"));
  ui_->mode_none_radio_button->setAccessibleName (tr ("No radio mode control"));
  ui_->mode_USB_radio_button->setAccessibleName (tr ("USB radio mode"));
  ui_->mode_data_radio_button->setAccessibleName (tr ("Data or packet radio mode"));
  ui_->split_none_radio_button->setAccessibleName (tr ("No split operation"));
  ui_->split_rig_radio_button->setAccessibleName (tr ("Rig split operation"));
  ui_->split_emulate_radio_button->setAccessibleName (tr ("Fake It split operation"));
  ui_->CAT_poll_interval_spin_box->setAccessibleName (tr ("CAT poll interval"));
  ui_->footswitch_group_box->setAccessibleName (tr ("Footswitch T/R"));
  ui_->footswitch_enable_check_box->setAccessibleName (tr ("Use footswitch"));
  ui_->footswitch_port_combo_box->setAccessibleName (tr ("Footswitch port"));
  ui_->footswitch_pin_combo_box->setAccessibleName (tr ("Footswitch input line"));
  ui_->calibration_slope_ppm_spin_box->setAccessibleName (tr ("Frequency calibration slope"));
  ui_->calibration_intercept_spin_box->setAccessibleName (tr ("Frequency calibration intercept"));
  ui_->frequencies_table_view->setAccessibleName (tr ("Working frequencies table"));
  suggestions_notice_ = new QFrame {ui_->frequencies_tab};
  suggestions_notice_->setFrameShape (QFrame::StyledPanel);
  auto * suggestions_notice_layout = new QHBoxLayout {suggestions_notice_};
  suggestions_notice_label_ = new QLabel {suggestions_notice_};
  suggestions_notice_label_->setWordWrap (true);
  suggestions_browse_button_ = new QPushButton {tr ("Browse suggestions..."), suggestions_notice_};
  suggestions_dismiss_button_ = new QPushButton {tr ("Dismiss"), suggestions_notice_};
  suggestions_notice_layout->addWidget (suggestions_notice_label_, 1);
  suggestions_notice_layout->addWidget (suggestions_browse_button_);
  suggestions_notice_layout->addWidget (suggestions_dismiss_button_);
  ui_->horizontalLayout->insertWidget (0, suggestions_notice_);
  suggestions_notice_->hide ();
  connect (suggestions_browse_button_, &QPushButton::clicked,
           this, &Configuration::impl::show_suggested_frequencies);
  connect (suggestions_dismiss_button_, &QPushButton::clicked,
           this, &Configuration::impl::dismiss_suggestions);
  ui_->stations_table_view->setAccessibleName (tr ("Station information table"));
  ui_->highlighting_list_view->setAccessibleName (tr ("Decode highlighting rules"));
  ui_->highlighting_list_view->setAccessibleDescription (tr ("Highlighting rules and priorities for decoded messages."));
  ui_->highlighting_actions_tool_button->setAccessibleName (tr ("Decode highlighting actions"));
  ui_->highlighting_actions_tool_button->setAccessibleDescription (
    tr ("Change colors or restore Default 1 colors and enabled state for the selected highlighting rule."));
  ui_->move_highlighting_up_push_button->setAccessibleName (tr ("Move selected highlighting rule up"));
  ui_->move_highlighting_up_push_button->setAccessibleDescription (tr ("Move the selected highlighting rule earlier in priority order."));
  ui_->move_highlighting_down_push_button->setAccessibleName (tr ("Move selected highlighting rule down"));
  ui_->move_highlighting_down_push_button->setAccessibleDescription (tr ("Move the selected highlighting rule later in priority order."));
  ui_->color_presets_tool_button->setAccessibleName (tr ("Decode highlighting color presets"));
  ui_->color_presets_tool_button->setAccessibleDescription (tr ("Apply colors to all decode highlighting rules without changing which rules are enabled or their priority."));
  ui_->reset_highlighting_tool_button->setAccessibleName (tr ("Reset decode highlighting"));
  ui_->reset_highlighting_tool_button->setAccessibleDescription (tr ("Restore colors, enabled rules, and priority order to a complete default configuration."));
  ui_->highlight_orange_callsigns->setAccessibleName (tr ("Orange highlight callsigns and grids"));
  ui_->highlight_blue_callsigns->setAccessibleName (tr ("Blue highlight callsigns and grids"));
  // IC8TEM-Claude (16/12, voce 444, IC8TEM: «non deve essere limitata a 32000 caratteri (come jtdx), ma avere lunghezza
  // illimitata»): le caselle di testo dei filtri (parole chiave, territori, evidenzia arancio e blu) senza il limite di
  // 32767 caratteri di QLineEdit. Qui, prima di read_settings, che rimette nelle caselle il testo salvato
  nbm::unlimitFilterBoxes (this);
  ui_->history_sources_push_button->setAccessibleName (tr ("Manage worked-before history sources"));
  ui_->worked_before_status_line_edit->setAccessibleName (tr ("Worked-before history loading status"));
  ui_->worked_before_status_line_edit->setAccessibleDescription (tr ("Last scan result. Open History sources for source paths and error details."));

  register_settings_focus_page (ui_->general_tab, {
    ui_->callsign_line_edit,
    ui_->grid_line_edit,
    ui_->use_dynamic_grid,
    ui_->region_combo_box,
    ui_->type_2_msg_gen_combo_box,
    ui_->decodes_from_top_check_box,
    ui_->insert_blank_check_box,
    ui_->cb_detailed_blank_line,
    ui_->miles_check_box,
    ui_->cbHighlightDXcall,
    ui_->font_push_button,
    ui_->TX_messages_check_box,
    ui_->cbHighlightDXgrid,
    ui_->decoded_text_font_push_button,
    ui_->DXCC_check_box,
    ui_->ppfx_check_box,
    ui_->show_country_names_check_box,
    ui_->language_combo_box,
    ui_->monitor_off_check_box,
    ui_->enable_VHF_features_check_box,
    ui_->repeat_Tx_check_box,
    ui_->monitor_last_used_check_box,
    ui_->tx_frequency_corrections_check_box,
    ui_->auto_astro_check_box,
    ui_->quick_call_check_box,
    ui_->call_to_clipboard_check_box,   // IC8TEM-Claude (4/12, da JTDX)
    ui_->decode_at_52s_check_box,
    ui_->kHz_without_k_check_box,
    ui_->disable_TX_on_73_check_box,
    ui_->single_decode_check_box,
    ui_->progress_bar_check_box,
    ui_->force_call_1st_check_box,
    ui_->CW_id_after_73_check_box,
    ui_->CW_id_interval_spin_box,
    ui_->alternate_bindings_check_box,
    ui_->tune_watchdog_check_box,
    ui_->tune_watchdog_spin_box,
    ui_->tx_watchdog_spin_box,
    ui_->Map_Grid_to_State,
    ui_->cbEraseBandActivity,
    ui_->alternate_erase_button_check_box,
    ui_->Map_All_Messages,
    ui_->cbRxToTxAfterQSO,
    ui_->enable_Wait_features_check_box,
    ui_->cbClearDXcall,
    ui_->cbClearDXgrid,
    ui_->cbClearDxOnExit,   // IC8TEM-Claude (4/12, da JTDX)
    ui_->disable_button_coloring_check_box,
    ui_->cb_showDistance,
    ui_->cb_showAzimuth,
    ui_->cb_Align,
    ui_->align_spin_box,
    ui_->align_spin_box2,
  });

  register_settings_focus_page (ui_->radio_tab, {
    ui_->rig_combo_box,
    ui_->CAT_poll_interval_spin_box,
    ui_->CAT_port_combo_box,
    ui_->CAT_serial_baud_combo_box,
    ui_->CAT_default_bit_radio_button,
    ui_->CAT_7_bit_radio_button,
    ui_->CAT_8_bit_radio_button,
    ui_->CAT_default_stop_bit_radio_button,
    ui_->CAT_one_stop_bit_radio_button,
    ui_->CAT_two_stop_bit_radio_button,
    ui_->CAT_handshake_default_radio_button,
    ui_->CAT_handshake_none_radio_button,
    ui_->CAT_handshake_xon_radio_button,
    ui_->CAT_handshake_hardware_radio_button,
    ui_->force_DTR_combo_box,
    ui_->force_RTS_combo_box,
    ui_->PTT_VOX_radio_button,
    ui_->PTT_DTR_radio_button,
    ui_->PTT_CAT_radio_button,
    ui_->PTT_RTS_radio_button,
    ui_->PTT_port_combo_box,
    ui_->footswitch_enable_check_box,
    ui_->footswitch_port_combo_box,
    ui_->footswitch_pin_combo_box,
    ui_->TX_source_data_radio_button,
    ui_->TX_source_mic_radio_button,
    ui_->mode_none_radio_button,
    ui_->mode_USB_radio_button,
    ui_->mode_data_radio_button,
    ui_->split_none_radio_button,
    ui_->split_rig_radio_button,
    ui_->split_emulate_radio_button,
    ui_->test_CAT_push_button,
    ui_->test_PTT_push_button,
    ui_->rbHamlib64,
    ui_->rbHamlib32,
    ui_->hamlib_download_button,
    ui_->revert_update_button,
    ui_->PWR_and_SWR_check_box,
    ui_->check_SWR_check_box,
    ui_->rig_power_check_box,          // voce 413
    ui_->rig_power_off_check_box,
  });

  register_settings_focus_page (ui_->audio_tab, {
    ui_->sound_input_combo_box,
    ui_->sound_input_channel_combo_box,
    ui_->sound_output_combo_box,
    ui_->sound_output_channel_combo_box,
    ui_->refresh_push_button,
    ui_->tci_audio_check_box,
    ui_->tci_tx_audio_check_box,
    ui_->TCI_spin_box,
    ui_->cbSortAlphabetically,
    ui_->cbHideCARD,
    ui_->save_path_select_push_button,
    ui_->azel_path_select_push_button,
    ui_->checkBoxAzElExtraLines,
    ui_->checkBoxPwrBandTxMemory,
    ui_->checkBoxPwrBandTuneMemory,
  });

  register_settings_focus_page (ui_->tx_macros_tab, {
    ui_->add_macro_line_edit,
    ui_->add_macro_push_button,
    ui_->delete_macro_push_button,
    ui_->move_macro_up_push_button,
    ui_->move_macro_down_push_button,
    ui_->macros_list_view,
  });

  register_settings_focus_page (ui_->reporting_tab, {
    ui_->prompt_to_log_check_box,
    ui_->opCallEntry,
    ui_->cbAutoLog,
    ui_->cbContestingOnly,
    ui_->cbZZ00,
    ui_->cbLog4digitGrids,
    ui_->log_as_RTTY_check_box,
    ui_->report_in_comments_check_box,
    ui_->distance_in_comments_check_box,   // IC8TEM-Claude (4/12, da JTDX)
    ui_->log_dial_frequency_check_box,     // voce 553
    ui_->specOp_in_comments_check_box,
    ui_->psk_reporter_check_box,
    ui_->psk_reporter_tcpip_check_box,
    ui_->livecq_check_box,                 // voce 811
    ui_->udp_server_line_edit,
    ui_->udp_server_port_spin_box,
    ui_->udp_interfaces_combo_box,
    ui_->udp_TTL_spin_box,
    ui_->accept_udp_requests_check_box,
    ui_->udpWindowToFront,
    ui_->udpWindowRestore,
    ui_->udp_no_low_confidence_check_box,   // IC8TEM-Claude (4/12, da JTDX)
    ui_->udp_cq_and_me_only_check_box,
    ui_->udp_id_wsjtx_check_box,   // IC8TEM-Claude (11/12, IW1DQS, EasyLog)
    ui_->enable_n1mm_broadcast_check_box,
    ui_->n1mm_server_name_line_edit,
    ui_->n1mm_server_port_spin_box,
  });

  register_settings_focus_page (ui_->frequencies_tab, {
    ui_->calibration_slope_ppm_spin_box,
    ui_->calibration_intercept_spin_box,
    suggestions_browse_button_,
    suggestions_dismiss_button_,
    ui_->frequencies_actions_tool_button,
    ui_->frequencies_table_view,
    ui_->stations_actions_tool_button,
    ui_->stations_table_view,
  });

  register_settings_focus_page (ui_->colors_tab, {
    ui_->highlighting_list_view,
    ui_->highlighting_actions_tool_button,
    ui_->move_highlighting_up_push_button,
    ui_->move_highlighting_down_push_button,
    ui_->color_presets_tool_button,
    ui_->reset_highlighting_tool_button,
    ui_->history_sources_push_button,
    ui_->rescan_log_push_button,
    ui_->worked_before_status_line_edit,
    ui_->highlight_by_mode_check_box,
    ui_->highlight_orange_check_box,
    ui_->highlight_orange_callsigns,
    ui_->only_fields_check_box,
    ui_->include_WAE_check_box,
    ui_->highlight_blue_check_box,
    ui_->highlight_blue_callsigns,
    ui_->highlight_73_check_box,
    ui_->LotW_CSV_URL_line_edit,
    ui_->LotW_CSV_fetch_push_button,
    ui_->LotW_days_since_upload_spin_box,
    ui_->CTY_download_button,
    ui_->CALL3_download_button,
    ui_->CALL3_EME_download_button,
  });

  register_settings_focus_page (ui_->advanced_tab, {
    ui_->sbNtrials,
    ui_->sbAggressive,
    ui_->cbTwoPass,
    ui_->sbDegrade,
    ui_->sbBandwidth,
    ui_->sbTxDelay,
    ui_->cbx2ToneSpacing,
    ui_->cbx4ToneSpacing,
    ui_->rbLowSidelobes,
    ui_->rbMaxSensitivity,
    ui_->best_sp_new_dxcc_check_box,
    ui_->best_sp_new_call_on_band_check_box,
    ui_->cbSpecialOpActivity,
    ui_->rbFox,
    ui_->cbSuperFox,
    ui_->rbHound,
    ui_->cbOTP,
    ui_->OTPSeed,
    ui_->sbOTPinterval,
    ui_->cbShowOTP,
    ui_->OTPUrl,
    ui_->rbNA_VHF_Contest,
    ui_->cb_NCCC_Sprint,
    ui_->rbField_Day,
    ui_->Field_Day_Exchange,
    ui_->rbEU_VHF_Contest,
    ui_->rbRTTY_Roundup,
    ui_->RTTY_Exchange,
    ui_->rbWW_DIGI,
    ui_->rbARRL_Digi,
    ui_->rbQ65pileup,
    ui_->cbContestName,
    ui_->Contest_Name,
    ui_->cbCloudlog,
    ui_->leCloudlogApiUrl,
    ui_->leCloudlogApiKey,
    ui_->cbCloudlogStationProfile,
    ui_->pbTestCloudlog,
    ui_->cbCloudlogRadio,
    ui_->leCloudlogRadioName,
    ui_->cbEQSL,
    ui_->eqsluser_edit,
    ui_->eqslpasswd_edit,
    ui_->eqslnick_edit,
  });

  register_settings_focus_page (ui_->alerts_tab, {
    ui_->voices_combo_box,
    ui_->pb_test_alerts,
    ui_->cbContinent,
    ui_->cbContinentOB,
    ui_->cbDXCC,
    ui_->cbDXCCOB,
    ui_->cbCQZ,
    ui_->cbCQZOB,
    ui_->cbITUZ,
    ui_->cbITUZOB,
    ui_->cbGrid,
    ui_->cbGridOB,
    ui_->cbMyCall,
    ui_->cbWanted,
    ui_->cbDXcall,
    ui_->cbQSYmessage,
    ui_->cbCQ,
    ui_->pbAlerts,
  });

  register_settings_focus_page (ui_->filters_tab, {
    ui_->Territory1,
    ui_->Territory2,
    ui_->Territory3,
    ui_->Territory4,
    ui_->cbBlacklist,
    ui_->Blacklist1,
    ui_->Blacklist2,
    ui_->Blacklist3,
    ui_->Blacklist4,
    ui_->Blacklist5,
    ui_->Blacklist6,
    ui_->Blacklist7,
    ui_->Blacklist8,
    ui_->Blacklist9,
    ui_->Blacklist10,
    ui_->Blacklist11,
    ui_->Blacklist12,
    ui_->cbWhitelist,
    ui_->Whitelist1,
    ui_->Whitelist2,
    ui_->Whitelist3,
    ui_->Whitelist4,
    ui_->Whitelist5,
    ui_->Whitelist6,
    ui_->Whitelist7,
    ui_->Whitelist8,
    ui_->Whitelist9,
    ui_->Whitelist10,
    ui_->Whitelist11,
    ui_->Whitelist12,
    ui_->cbPass,
    ui_->Pass1,
    ui_->Pass2,
    ui_->Pass3,
    ui_->Pass4,
    ui_->Pass5,
    ui_->Pass6,
    ui_->Pass7,
    ui_->Pass8,
    ui_->Pass9,
    ui_->Pass10,
    ui_->Pass11,
    ui_->Pass12,
    ui_->cb_filters_for_word2,
    ui_->cb_filters_for_Wait_and_Pounce_only,
    ui_->cb_twoDays,
  });
  // IC8TEM-Claude (8/12, voce 65 «Finestra Filtri unica», IC8TEM: «la finestra dei filtri proveniente da wsjt-x la puoi
  // abbandonare»): la linguetta Filtri sparisce; i suoi campi restano nascosti come appoggio (read/write_settings e
  // accept continuano a usarli) e si impostano dalla finestra Filtri di NBMODES (Configuration::set_keyword_filters)
  ui_->configuration_tabs->removeTab (ui_->configuration_tabs->indexOf (ui_->filters_tab));
  ui_->filters_tab->hide ();
  // IC8TEM-Claude (22/12, voce 597, IC8TEM: «avvisi sonori mai»): anche la linguetta «Avvisi sonori» (Alerts di WSJT-X)
  // sparisce, prometteva suoni che NBMODES non fa. I suoi campi restano nascosti come appoggio, cosi' le chiavi
  // alert_* gia' salvate si rileggono e si riscrivono uguali. La chiave Voice e la cartella sounds servono ancora alla
  // prova dell'audio col tasto destro su «Band Hopping»
  ui_->configuration_tabs->removeTab (ui_->configuration_tabs->indexOf (ui_->alerts_tab));
  ui_->alerts_tab->hide ();

  auto update_visibility_when_toggled = [this] (QAbstractButton *button) {
    connect (button, &QAbstractButton::toggled, this, &Configuration::impl::check_visibility);
  };
  update_visibility_when_toggled (ui_->cbSpecialOpActivity);
  update_visibility_when_toggled (ui_->rbFox);
  update_visibility_when_toggled (ui_->rbHound);
  update_visibility_when_toggled (ui_->rbNA_VHF_Contest);
  update_visibility_when_toggled (ui_->rbEU_VHF_Contest);
  update_visibility_when_toggled (ui_->rbField_Day);
  update_visibility_when_toggled (ui_->rbRTTY_Roundup);
  update_visibility_when_toggled (ui_->rbWW_DIGI);
  update_visibility_when_toggled (ui_->rbARRL_Digi);
  update_visibility_when_toggled (ui_->rbQ65pileup);
  update_visibility_when_toggled (ui_->cbOTP);
  update_visibility_when_toggled (ui_->cbContestName);

  {
    PerformanceTrace::Phase data_directories {"configuration.data_directories"};
    // Make sure the default save directory exists
    QString save_dir {"save"};
    default_save_directory_ = writeable_data_dir_;
    default_azel_directory_ = writeable_data_dir_;
    if (!default_save_directory_.mkpath (save_dir) || !default_save_directory_.cd (save_dir))
      {
        MessageBox::critical_message (this, tr ("Failed to create save directory"),
                                      tr ("path: \"%1\%")
                                      .arg (default_save_directory_.absoluteFilePath (save_dir)));
        throw std::runtime_error {"Failed to create save directory"};
      }

    // we now have a deafult save path that exists

    // make sure samples directory exists
    QString samples_dir {"samples"};
    if (!default_save_directory_.mkpath (samples_dir))
      {
        MessageBox::critical_message (this, tr ("Failed to create samples directory"),
                                      tr ("path: \"%1\"")
                                      .arg (default_save_directory_.absoluteFilePath (samples_dir)));
        throw std::runtime_error {"Failed to create samples directory"};
      }

    // copy in any new sample files to the sample directory
    QDir dest_dir {default_save_directory_};
    dest_dir.cd (samples_dir);
    
    QDir source_dir {":/" + samples_dir};
    source_dir.cd (save_dir);
    source_dir.cd (samples_dir);
    auto list = source_dir.entryInfoList (QStringList {{"*.wav"}}, QDir::Files | QDir::Readable);
    Q_FOREACH (auto const& item, list)
      {
        if (!dest_dir.exists (item.fileName ()))
          {
            QFile file {item.absoluteFilePath ()};
            file.copy (dest_dir.absoluteFilePath (item.fileName ()));
          }
      }
  }

  // this must be done after the default paths above are set
  {
    PerformanceTrace::Phase settings_read {"configuration.settings_read"};
    read_settings ();
  }
  // IC8TEM-Claude (29/12, voce 827): a gruppo «Configuration» chiuso. Dentro read_settings () le chiavi NBM/Lotw... non si trovavano:
  // dopo ogni riavvio «oppure dal» non valeva (tornavano i giorni) finche' non si premeva OK nelle Impostazioni
  lotw_users_.set_window (nbm_lotw_window (LotW_days_since_upload_));
  nbm::applyComboTips (this);   // IC8TEM-Claude (17/12, voce 412): fumetto per le voci delle tendine
  nbm::NotifyPage::loadRules (settings_);   // per modo / bip della scheda Notifiche
  {
    SettingsGroup g {settings_, "Configuration"};
    suggestion_notice_state_ = FrequencySuggestions::NoticeState {
      settings_->value ("SeenSuggestedFrequencyKeys").toStringList (),
      settings_->contains ("SeenSuggestedFrequencyKeys")};
    // IC8TEM-Claude (7/12, voce 33, IC8TEM: «righe nuove di serie (frequenze …) aggiunte una volta sola agli
    // elenchi gia' personalizzati, senza rimettere quelle che l'utente ha cancellato»). Solo per chi ha gia' un
    // elenco di chiavi viste (gli altri hanno ancora l'avviso dei suggerimenti come prima): le voci del catalogo
    // mai viste entrano nell'elenco e diventano viste; quelle viste e poi cancellate non tornano.
    if (settings_->contains ("SeenSuggestedFrequencyKeys"))
      {
        auto const add = FrequencySuggestions::unseen_additions (
          FrequencyList_v2_101::default_items (), frequencies_.frequency_list (),
          settings_->value ("SeenSuggestedFrequencyKeys").toStringList (), bands_);
        if (!add.isEmpty ())
          {
            frequencies_.frequency_list_merge (add);
            settings_->setValue ("FrequenciesForRegionModes_v2", QVariant::fromValue (frequencies_.frequency_list ()));
            QStringList added;
            for (auto const& item : add) added << QString::number (item.frequency_ / 1.e6, 'f', 6);
            LOG_INFO ("Frequenze: " << add.size () << " righe nuove di serie aggiunte una volta sola (" << added.join (", ").toStdString () << ")");
          }
        suggestion_notice_state_.dismiss (FrequencyList_v2_101::default_items ());
        settings_->setValue ("SeenSuggestedFrequencyKeys", suggestion_notice_state_.seen_keys ());
      }
  }

  // IC8TEM-Claude (16/12, voce 449, IW1ACL: «forse appare una finestra trasparente ma vuota»): elenco classico con al
  // massimo 12 voci e la barra di scorrimento anche con gli stili di Linux, popup largo quanto la tendina e opaco
  nbm::audiolist::setupDeviceCombo (ui_->sound_input_combo_box);
  nbm::audiolist::setupDeviceCombo (ui_->sound_output_combo_box);

  // set up dynamic loading of audio devices
  connect (ui_->sound_input_combo_box, &LazyFillComboBox::about_to_show_popup, [this] () {
      QGuiApplication::setOverrideCursor (QCursor {Qt::WaitCursor});
      load_audio_devices (QAudio::AudioInput, ui_->sound_input_combo_box, &next_audio_input_device_);
      update_audio_channels (ui_->sound_input_combo_box, ui_->sound_input_combo_box->currentIndex (), ui_->sound_input_channel_combo_box, false);
      ui_->sound_input_channel_combo_box->setCurrentIndex (next_audio_input_channel_);
      QGuiApplication::restoreOverrideCursor ();
    });
  connect (ui_->sound_output_combo_box, &LazyFillComboBox::about_to_show_popup, [this] () {
      QGuiApplication::setOverrideCursor (QCursor {Qt::WaitCursor});
      load_audio_devices (QAudio::AudioOutput, ui_->sound_output_combo_box, &next_audio_output_device_);
      update_audio_channels (ui_->sound_output_combo_box, ui_->sound_output_combo_box->currentIndex (), ui_->sound_output_channel_combo_box, true);
      ui_->sound_output_channel_combo_box->setCurrentIndex (next_audio_output_channel_);
      QGuiApplication::restoreOverrideCursor ();
    });

  // set up dynamic loading of network interfaces
  connect (ui_->udp_interfaces_combo_box, &LazyFillComboBox::about_to_show_popup, [this] () {
      QGuiApplication::setOverrideCursor (QCursor {Qt::WaitCursor});
      load_network_interfaces (ui_->udp_interfaces_combo_box, udp_interface_names_);
      QGuiApplication::restoreOverrideCursor ();
    });
  connect (ui_->udp_interfaces_combo_box, &QComboBox::currentTextChanged, this, &Configuration::impl::validate_network_interfaces);

  // set up LoTW users CSV file fetching
  connect (&lotw_users_, &LotWUsers::load_finished, [this] () {
    ui_->LotW_CSV_fetch_push_button->setEnabled (true);
  });

  connect(&lotw_users_, &LotWUsers::progress, [this] (QString const& msg) {
      ui_->LotW_CSV_status_label->setText(msg);
  });

  lotw_users_.set_local_file_path (writeable_data_dir_.absoluteFilePath ("lotw-user-activity.csv"));

  connect (&cloudlog_, &Cloudlog::connection_check_finished, this, &Configuration::impl::handle_cloudlog_connection_check_result);

  //
  // validation
  //
  ui_->callsign_line_edit->setValidator (new CallsignValidator {this});
  ui_->grid_line_edit->setValidator (new MaidenheadLocatorValidator {this, MaidenheadLocatorValidator::Length::extended_subsquare});
  auto latitude_validator = new QDoubleValidator {-90.0, 90.0, 8, this};
  latitude_validator->setNotation (QDoubleValidator::StandardNotation);
  latitude_validator->setLocale (QLocale::c ());
  ui_->latitude_line_edit->setValidator (latitude_validator);
  auto longitude_validator = new QDoubleValidator {-180.0, 180.0, 8, this};
  longitude_validator->setNotation (QDoubleValidator::StandardNotation);
  longitude_validator->setLocale (QLocale::c ());
  ui_->longitude_line_edit->setValidator (longitude_validator);

  auto location_enter_filter = new LocationLineEditEnterFilter {this};
  ui_->grid_line_edit->installEventFilter (location_enter_filter);
  ui_->latitude_line_edit->installEventFilter (location_enter_filter);
  ui_->longitude_line_edit->installEventFilter (location_enter_filter);
  // My Grid is only checked once editing is finished (see
  // on_grid_line_edit_editingFinished), since a partly typed locator
  // would briefly make grid-derived coordinates look user-entered.
  for (auto edit : {ui_->latitude_line_edit, ui_->longitude_line_edit})
    {
      connect (edit, &QLineEdit::textChanged, this, &Configuration::impl::update_home_coordinates_style);
    }

  ui_->add_macro_line_edit->setValidator (new QRegularExpressionValidator {message_alphabet, this});
  ui_->Field_Day_Exchange->setValidator (new QRegularExpressionValidator {field_day_exchange_re, this});
  ui_->RTTY_Exchange->setValidator (new QRegularExpressionValidator {RTTY_roundup_exchange_re, this});
  QRegularExpression b32(QString("(^[") + QString(BASE32_CHARSET)+QString(BASE32_CHARSET).toLower() + QString("]{16}$)|(^$)"));
  ui_->OTPSeed->setValidator(new QRegularExpressionValidator(b32, this));

  //
  // assign ids to radio buttons
  //
  ui_->CAT_data_bits_button_group->setId (ui_->CAT_default_bit_radio_button, TransceiverFactory::default_data_bits);
  ui_->CAT_data_bits_button_group->setId (ui_->CAT_7_bit_radio_button, TransceiverFactory::seven_data_bits);
  ui_->CAT_data_bits_button_group->setId (ui_->CAT_8_bit_radio_button, TransceiverFactory::eight_data_bits);

  ui_->CAT_stop_bits_button_group->setId (ui_->CAT_default_stop_bit_radio_button, TransceiverFactory::default_stop_bits);
  ui_->CAT_stop_bits_button_group->setId (ui_->CAT_one_stop_bit_radio_button, TransceiverFactory::one_stop_bit);
  ui_->CAT_stop_bits_button_group->setId (ui_->CAT_two_stop_bit_radio_button, TransceiverFactory::two_stop_bits);

  ui_->CAT_handshake_button_group->setId (ui_->CAT_handshake_default_radio_button, TransceiverFactory::handshake_default);
  ui_->CAT_handshake_button_group->setId (ui_->CAT_handshake_none_radio_button, TransceiverFactory::handshake_none);
  ui_->CAT_handshake_button_group->setId (ui_->CAT_handshake_xon_radio_button, TransceiverFactory::handshake_XonXoff);
  ui_->CAT_handshake_button_group->setId (ui_->CAT_handshake_hardware_radio_button, TransceiverFactory::handshake_hardware);

  ui_->PTT_method_button_group->setId (ui_->PTT_VOX_radio_button, TransceiverFactory::PTT_method_VOX);
  ui_->PTT_method_button_group->setId (ui_->PTT_CAT_radio_button, TransceiverFactory::PTT_method_CAT);
  ui_->PTT_method_button_group->setId (ui_->PTT_DTR_radio_button, TransceiverFactory::PTT_method_DTR);
  ui_->PTT_method_button_group->setId (ui_->PTT_RTS_radio_button, TransceiverFactory::PTT_method_RTS);

  ui_->TX_audio_source_button_group->setId (ui_->TX_source_mic_radio_button, TransceiverFactory::TX_audio_source_front);
  ui_->TX_audio_source_button_group->setId (ui_->TX_source_data_radio_button, TransceiverFactory::TX_audio_source_rear);

  ui_->TX_mode_button_group->setId (ui_->mode_none_radio_button, data_mode_none);
  ui_->TX_mode_button_group->setId (ui_->mode_USB_radio_button, data_mode_USB);
  ui_->TX_mode_button_group->setId (ui_->mode_data_radio_button, data_mode_data);

  ui_->split_mode_button_group->setId (ui_->split_none_radio_button, TransceiverFactory::split_mode_none);
  ui_->split_mode_button_group->setId (ui_->split_rig_radio_button, TransceiverFactory::split_mode_rig);
  ui_->split_mode_button_group->setId (ui_->split_emulate_radio_button, TransceiverFactory::split_mode_emulate);

  ui_->special_op_activity_button_group->setId (ui_->rbNA_VHF_Contest, static_cast<int> (SpecialOperatingActivity::NA_VHF));
  ui_->special_op_activity_button_group->setId (ui_->rbEU_VHF_Contest, static_cast<int> (SpecialOperatingActivity::EU_VHF));
  ui_->special_op_activity_button_group->setId (ui_->rbField_Day, static_cast<int> (SpecialOperatingActivity::FIELD_DAY));
  ui_->special_op_activity_button_group->setId (ui_->rbRTTY_Roundup, static_cast<int> (SpecialOperatingActivity::RTTY));
  ui_->special_op_activity_button_group->setId (ui_->rbWW_DIGI, static_cast<int> (SpecialOperatingActivity::WW_DIGI));
  ui_->special_op_activity_button_group->setId (ui_->rbARRL_Digi, static_cast<int> (SpecialOperatingActivity::ARRL_DIGI));
  ui_->special_op_activity_button_group->setId (ui_->rbFox, static_cast<int> (SpecialOperatingActivity::FOX));
  ui_->special_op_activity_button_group->setId (ui_->rbHound, static_cast<int> (SpecialOperatingActivity::HOUND));
  ui_->special_op_activity_button_group->setId (ui_->rbQ65pileup, static_cast<int> (SpecialOperatingActivity::Q65_PILEUP));

  //
  // setup PTT port combo box drop down content
  //
  {
    PerformanceTrace::Phase serial_ports {"configuration.serial_ports"};
    fill_port_combo_box (ui_->PTT_port_combo_box);
  }
  ui_->PTT_port_combo_box->addItem ("CAT");
  ui_->PTT_port_combo_box->setItemData (ui_->PTT_port_combo_box->count () - 1, "Delegate to proxy CAT service", Qt::ToolTipRole);

  //
  // setup footswitch port and input pin combo boxes
  //
  fill_port_combo_box (ui_->footswitch_port_combo_box);
  ui_->footswitch_pin_combo_box->addItems ({"CTS", "DSR", "DCD", "RI"});
  connect (ui_->footswitch_enable_check_box, &QCheckBox::toggled,
           this, &Configuration::impl::update_footswitch_controls);

  //
  // setup hooks to keep audio channels aligned with devices
  //
  {
    using namespace std;
    using namespace std::placeholders;

    function<void (int)> cb (bind (&Configuration::impl::update_audio_channels, this, ui_->sound_input_combo_box, _1, ui_->sound_input_channel_combo_box, false));
    connect (ui_->sound_input_combo_box, static_cast<void (QComboBox::*)(int)> (&QComboBox::currentIndexChanged), cb);
    cb = bind (&Configuration::impl::update_audio_channels, this, ui_->sound_output_combo_box, _1, ui_->sound_output_channel_combo_box, true);
    connect (ui_->sound_output_combo_box, static_cast<void (QComboBox::*)(int)> (&QComboBox::currentIndexChanged), cb);
  }

  //
  // setup macros list view
  //
  ui_->macros_list_view->setModel (&next_macros_);
  ui_->macros_list_view->setItemDelegate (new MessageItemDelegate {this});
  ui_->macros_list_view->setTabKeyNavigation (false);

  macro_delete_action_ = new QAction {tr ("&Delete"), ui_->macros_list_view};
  macro_delete_action_->setObjectName (QStringLiteral ("nbmActMacroDelete"));   // voce 412
  ui_->macros_list_view->insertAction (nullptr, macro_delete_action_);
  connect (macro_delete_action_, &QAction::triggered, this, &Configuration::impl::delete_macro);

  // IC8TEM-Claude (16/12, voce 427, bozzetto approvato alla lettera il 15/12): sopra le frasi libere le macro Tx1-Tx7
  // come la scheda Macros di MSHV. Regione, km/miglia, attivita' e scambi sono quelli di Generale e Avanzate: qui si
  // tengono in passo nei due sensi
  {
    auto * hostLayout = new QVBoxLayout {ui_->nbm_tx_macros_host};
    hostLayout->setContentsMargins (0, 0, 0, 0);
    nbm_tx_macros_panel_ = new NbmTxMacrosPanel {ui_->nbm_tx_macros_host};
    hostLayout->addWidget (nbm_tx_macros_panel_);
    // come nel bozzetto approvato: le frasi libere sotto le macro, nello stesso scorrimento (a 820 punti d'altezza
    // la scheda divisa in due lasciava vedere solo Tx1)
    ui_->tx_macros_vlayout->removeWidget (ui_->free_macros_group_box);
    hostLayout->addWidget (ui_->free_macros_group_box);
    ui_->macros_list_view->setMinimumHeight (110);
    auto * panel = nbm_tx_macros_panel_;
    connect (panel, &NbmTxMacrosPanel::regionChosen, this, [this] (int r) {
        int const i = ui_->region_combo_box->findData (QVariant::fromValue (static_cast<IARURegions::Region> (IARURegions::R1 + r)), Qt::EditRole);
        if (i >= 0) ui_->region_combo_box->setCurrentIndex (i);
      });
    connect (ui_->region_combo_box, QOverload<int>::of (&QComboBox::currentIndexChanged), this, [this, panel] {
        auto const r = ui_->region_combo_box->currentData (Qt::EditRole).value<IARURegions::Region> ();
        panel->setRegion (r == IARURegions::ALL ? -1 : int (r) - int (IARURegions::R1));
      });
    connect (panel, &NbmTxMacrosPanel::activityChosen, this, [this] (int a) {
        if (a == 0)
          {
            ui_->cbSpecialOpActivity->setChecked (false);
            return;
          }
        ui_->cbSpecialOpActivity->setChecked (true);
        if (auto * b = ui_->special_op_activity_button_group->button (a)) b->setChecked (true);
      });
    connect (ui_->cbSpecialOpActivity, &QAbstractButton::toggled, this, [this, panel] {panel->setActivity (nbm_current_activity ());});
    connect (ui_->special_op_activity_button_group, &QButtonGroup::idToggled, this, [this, panel] (int, bool on) {
        if (on) panel->setActivity (nbm_current_activity ());
      });
    connect (panel, &NbmTxMacrosPanel::exchangesEdited, this, [this] (QString const& fd, QString const& ru) {
        ui_->Field_Day_Exchange->setText (fd);
        ui_->RTTY_Exchange->setText (ru);
      });
    auto exchanges = [this, panel] {panel->setExchanges (ui_->Field_Day_Exchange->text (), ui_->RTTY_Exchange->text ());};
    connect (ui_->Field_Day_Exchange, &QLineEdit::textEdited, this, exchanges);
    connect (ui_->RTTY_Exchange, &QLineEdit::textEdited, this, exchanges);
    connect (panel, &NbmTxMacrosPanel::milesChosen, ui_->miles_check_box, &QCheckBox::setChecked);
    connect (ui_->miles_check_box, &QCheckBox::toggled, panel, &NbmTxMacrosPanel::setMiles);
    auto station = [this, panel] {panel->setMyStation (ui_->callsign_line_edit->text (), ui_->grid_line_edit->text ());};
    connect (ui_->callsign_line_edit, &QLineEdit::textChanged, this, station);
    connect (ui_->grid_line_edit, &QLineEdit::textChanged, this, station);
  }

  // setup IARU region combo box model
  ui_->region_combo_box->setModel (&regions_);

  //
  // setup working frequencies table model & view
  //
  frequencies_.sort (FrequencyList_v2_101::frequency_column);

  ui_->frequencies_table_view->setModel (&next_frequencies_);
  connect (&next_frequencies_, &QAbstractItemModel::dataChanged,
           this, [this] { refresh_suggestion_notice (); });
  connect (&next_frequencies_, &QAbstractItemModel::rowsInserted,
           this, [this] { refresh_suggestion_notice (); });
  connect (&next_frequencies_, &QAbstractItemModel::rowsRemoved,
           this, [this] { refresh_suggestion_notice (); });
  connect (&next_frequencies_, &QAbstractItemModel::modelReset,
           this, [this] { refresh_suggestion_notice (); });
  ui_->frequencies_table_view->setTabKeyNavigation (false);
  ui_->frequencies_table_view->horizontalHeader ()->setSectionResizeMode (QHeaderView::ResizeToContents);

  ui_->frequencies_table_view->horizontalHeader ()->setResizeContentsPrecision (0);
  ui_->frequencies_table_view->horizontalHeader ()->moveSection(8, 3); // swap preferred to be in front of description
  ui_->frequencies_table_view->verticalHeader ()->setSectionResizeMode (QHeaderView::ResizeToContents);
  ui_->frequencies_table_view->verticalHeader ()->setResizeContentsPrecision (0);
  ui_->frequencies_table_view->sortByColumn (FrequencyList_v2_101::frequency_column, Qt::AscendingOrder);
  ui_->frequencies_table_view->setColumnHidden (FrequencyList_v2_101::frequency_mhz_column, true);
  ui_->frequencies_table_view->setColumnHidden (FrequencyList_v2_101::source_column, true);

  // delegates
  ui_->frequencies_table_view->setItemDelegateForColumn (FrequencyList_v2_101::frequency_column, new FrequencyDelegate {this});
  ui_->frequencies_table_view->setItemDelegateForColumn (FrequencyList_v2_101::region_column, new ForeignKeyDelegate {&regions_, 0, this});
  ui_->frequencies_table_view->setItemDelegateForColumn (FrequencyList_v2_101::mode_column, new ForeignKeyDelegate {&modes_, 0, this});

  // actions
  frequency_delete_action_ = new QAction {tr ("&Delete"), ui_->frequencies_table_view};
  frequency_delete_action_->setObjectName (QStringLiteral ("nbmActFreqDelete"));   // voce 412
  ui_->frequencies_table_view->insertAction (nullptr, frequency_delete_action_);
  connect (frequency_delete_action_, &QAction::triggered, this, &Configuration::impl::delete_frequencies);

  frequency_insert_action_ = new QAction {tr ("&Insert ..."), ui_->frequencies_table_view};
  frequency_insert_action_->setObjectName (QStringLiteral ("nbmActFreqInsert"));   // voce 412
  ui_->frequencies_table_view->insertAction (nullptr, frequency_insert_action_);
  connect (frequency_insert_action_, &QAction::triggered, this, &Configuration::impl::insert_frequency);

  suggested_frequencies_action_ = new QAction {tr ("Add suggested frequencies ..."), ui_->frequencies_table_view};
  suggested_frequencies_action_->setObjectName (QStringLiteral ("nbmActFreqSuggested"));   // voce 412
  ui_->frequencies_table_view->insertAction (nullptr, suggested_frequencies_action_);
  connect (suggested_frequencies_action_, &QAction::triggered,
           this, &Configuration::impl::show_suggested_frequencies);

  load_frequencies_action_ = new QAction {tr ("&Load ..."), ui_->frequencies_table_view};
  load_frequencies_action_->setObjectName (QStringLiteral ("nbmActFreqLoad"));   // voce 412
  ui_->frequencies_table_view->insertAction (nullptr, load_frequencies_action_);
  connect (load_frequencies_action_, &QAction::triggered, this, &Configuration::impl::load_frequencies);

  save_frequencies_action_ = new QAction {tr ("&Save as ..."), ui_->frequencies_table_view};
  save_frequencies_action_->setObjectName (QStringLiteral ("nbmActFreqSave"));   // voce 412
  ui_->frequencies_table_view->insertAction (nullptr, save_frequencies_action_);
  connect (save_frequencies_action_, &QAction::triggered, this, &Configuration::impl::save_frequencies);

  merge_frequencies_action_ = new QAction {tr ("&Merge ..."), ui_->frequencies_table_view};
  merge_frequencies_action_->setObjectName (QStringLiteral ("nbmActFreqMerge"));   // voce 412
  ui_->frequencies_table_view->insertAction (nullptr, merge_frequencies_action_);
  connect (merge_frequencies_action_, &QAction::triggered, this, &Configuration::impl::merge_frequencies);

  reset_frequencies_action_ = new QAction {tr ("&Reset"), ui_->frequencies_table_view};
  reset_frequencies_action_->setObjectName (QStringLiteral ("nbmActFreqReset"));   // voce 412
  ui_->frequencies_table_view->insertAction (nullptr, reset_frequencies_action_);
  connect (reset_frequencies_action_, &QAction::triggered, this, &Configuration::impl::reset_frequencies);

  auto frequencies_actions_menu = new QMenu {ui_->frequencies_actions_tool_button};
  frequencies_actions_menu->addAction (frequency_insert_action_);
  frequencies_actions_menu->addAction (frequency_delete_action_);
  frequencies_actions_menu->addSeparator ();
  frequencies_actions_menu->addAction (suggested_frequencies_action_);
  frequencies_actions_menu->addAction (load_frequencies_action_);
  frequencies_actions_menu->addAction (save_frequencies_action_);
  frequencies_actions_menu->addAction (merge_frequencies_action_);
  frequencies_actions_menu->addSeparator ();
  frequencies_actions_menu->addAction (reset_frequencies_action_);
  ui_->frequencies_actions_tool_button->setMenu (frequencies_actions_menu);

  // IC8TEM-Claude (9/12, voce 18 «mostra/nascondi le bande come MSHV»): una casella per banda sotto le frequenze
  // di lavoro. Le bande spente spariscono dalla fascia Banda, dalla tendina della fascia compatta e dalla
  // disposizione MSHV; le frequenze restano nell'elenco (si torna su quella banda dalla tendina delle frequenze o
  // dalla radio). Stessa scelta delle pillole in Vista › Pulsanti dei modi (NBM/HiddenBands)
  {
    auto * box = new QGroupBox {tr ("Bands shown")};
    box->setObjectName (QStringLiteral ("nbmBandsShownBox"));
    box->setToolTip (tr ("Switched off bands disappear from the Band strip, from the band list of the compact strip and "
                         "from the MSHV arrangement. Their frequencies stay in the list of the working frequencies. "
                         "Same choice as View › Mode and band buttons."));
    auto * g = new QGridLayout {box};
    g->setHorizontalSpacing (12);
    g->setVerticalSpacing (2);
    int const cols = 12;
    int n = 0;
    for (auto const& band : nbm::bandButtonBands ())
      {
        // «160m» -> «160 m», «1.25cm» -> «1,25 cm» secondo la lingua
        int unit = band.size ();
        while (unit > 0 && band.at (unit - 1).isLetter ()) --unit;
        QString number = band.left (unit);
        if (number.contains (QLatin1Char {'.'})) number.replace (QLatin1Char {'.'}, QLocale {}.decimalPoint ());
        auto * cb = new QCheckBox {(number + QLatin1Char {' '} + band.mid (unit)).trimmed (), box};
        cb->setProperty ("nbmBand", band);
        g->addWidget (cb, n / cols, n % cols);
        nbm_band_shown_ << cb;
        ++n;
      }
    auto * all = new QPushButton {tr ("All"), box};
    all->setToolTip (tr ("Show all the bands"));
    g->addWidget (all, 0, cols, 1, 1);
    connect (all, &QPushButton::clicked, this, [this] {for (auto * cb : nbm_band_shown_) cb->setChecked (true);});
    ui_->verticalLayout_10->insertWidget (ui_->verticalLayout_10->indexOf (ui_->groupBox_2), box);
  }
  nbm_freq_build_tabs ();   // voce 855

  //
  // setup stations table model & view
  //
  stations_.sort (StationList::band_column);
  ui_->stations_table_view->setModel (&next_stations_);
  ui_->stations_table_view->setTabKeyNavigation (false);
  ui_->stations_table_view->horizontalHeader ()->setSectionResizeMode (QHeaderView::ResizeToContents);
  ui_->stations_table_view->horizontalHeader ()->setResizeContentsPrecision (0);
  ui_->stations_table_view->verticalHeader ()->setSectionResizeMode (QHeaderView::ResizeToContents);
  ui_->stations_table_view->verticalHeader ()->setResizeContentsPrecision (0);
  ui_->stations_table_view->sortByColumn (StationList::band_column, Qt::AscendingOrder);

  // stations delegates
  ui_->stations_table_view->setItemDelegateForColumn (StationList::offset_column, new FrequencyDeltaDelegate {this});
  ui_->stations_table_view->setItemDelegateForColumn (StationList::tx_offset_column, new FrequencyDeltaDelegate {this});
  ui_->stations_table_view->setItemDelegateForColumn (StationList::band_column, new ForeignKeyDelegate {&bands_, &next_stations_, 0, StationList::band_column, this});

  // NBMODES (voce 106): sotto la tabella, la regola del segno dell'offset con un esempio e
  // l'anteprima della riga scelta («la radio andrà a X MHz»), con lo stesso conto di FrequencyAdapter.
  {
    auto * help = new QLabel {ui_->groupBox_2};
    help->setObjectName ("transverter_offset_help_label");
    help->setWordWrap (true);
    help->setTextInteractionFlags (Qt::TextSelectableByMouse);
    ui_->horizontalLayout_3->addWidget (help);
    auto update_help = [this, help] {
      QString text = tr ("Transverter offset = rig frequency - displayed frequency. "
                         "Example: rig on 144 MHz to display 10368 MHz -> offset -10224 MHz.");
      auto const current = ui_->stations_table_view->currentIndex ();
      if (!current.isValid ())
        {
          help->setText (text + QLatin1Char {'\n'} + tr ("Select a row to see where the rig will go."));
          return;
        }
      auto const band = current.sibling (current.row (), StationList::band_column).data (Qt::EditRole).toString ();
      auto const offset = Radio::FrequencyDelta (current.sibling (current.row (), StationList::offset_column).data (Qt::EditRole).toLongLong ());
      auto const tx_offset = Radio::FrequencyDelta (current.sibling (current.row (), StationList::tx_offset_column).data (Qt::EditRole).toLongLong ());
      // frequenza d'esempio: quella di lavoro della banda nella lista Frequenze, altrimenti l'inizio della banda
      Radio::Frequency shown {0};
      auto const working = next_frequencies_.best_working_frequency (band);
      if (working >= 0)
        shown = next_frequencies_.index (working, FrequencyList_v2_101::frequency_column).data (Qt::EditRole).toULongLong ();
      if (!shown)
        {
          auto const band_row = bands_.find (band);
          if (band_row >= 0) shown = bands_.index (band_row, 1).data (Qt::EditRole).toULongLong ();
        }
      if (!shown)
        {
          help->setText (text);
          return;
        }
      auto const rx = TransverterOffset::radio_frequency (shown, offset);
      auto const tx = TransverterOffset::radio_frequency (shown, tx_offset);
      text += QLatin1Char {'\n'};
      if (!rx || !tx)
        text += tr ("%1: with this offset the rig would go below 0 Hz at %2 MHz: check the sign.")
          .arg (band, Radio::pretty_frequency_MHz_string (shown));
      else if (tx == rx)
        text += tr ("%1: to display %2 MHz the rig will go to %3 MHz.")
          .arg (band, Radio::pretty_frequency_MHz_string (shown), Radio::pretty_frequency_MHz_string (rx));
      else
        text += tr ("%1: to display %2 MHz the rig will go to %3 MHz (TX %4 MHz).")
          .arg (band, Radio::pretty_frequency_MHz_string (shown), Radio::pretty_frequency_MHz_string (rx),
                Radio::pretty_frequency_MHz_string (tx));
      help->setText (text);
    };
    connect (ui_->stations_table_view->selectionModel (), &QItemSelectionModel::currentChanged, help, update_help);
    connect (&next_stations_, &QAbstractItemModel::dataChanged, help, update_help);
    connect (&next_stations_, &QAbstractItemModel::modelReset, help, update_help);
    connect (&next_stations_, &QAbstractItemModel::rowsRemoved, help, update_help);
    connect (&next_stations_, &QAbstractItemModel::rowsInserted, help, update_help);
    connect (&next_frequencies_, &QAbstractItemModel::modelReset, help, update_help);
    update_help ();
  }

  // stations actions
  station_delete_action_.setObjectName (QStringLiteral ("nbmActStationDelete"));   // voce 412
  station_insert_action_.setObjectName (QStringLiteral ("nbmActStationInsert"));
  ui_->stations_table_view->addAction (&station_delete_action_);
  connect (&station_delete_action_, &QAction::triggered, this, &Configuration::impl::delete_stations);

  ui_->stations_table_view->addAction (&station_insert_action_);
  connect (&station_insert_action_, &QAction::triggered, this, &Configuration::impl::insert_station);

  auto stations_actions_menu = new QMenu {ui_->stations_actions_tool_button};
  stations_actions_menu->addAction (&station_insert_action_);
  stations_actions_menu->addAction (&station_delete_action_);
  ui_->stations_actions_tool_button->setMenu (stations_actions_menu);

  // IC8TEM-Claude (5/12, schermi piccoli): scelta dello schermo nel riquadro Visualizzazione. Piccolo = pulsanti
  // sottili e carattere di serie a 8 (come la scelta automatica sotto 1600x900); vale dal prossimo avvio.
  {
    nbm_screen_size_ = new QComboBox;
    nbm_screen_size_->addItem (tr ("Automatic (small below 1600x900)"));
    nbm_screen_size_->addItem (tr ("Small screen (e.g. 1440x900, 1366x768)"));
    nbm_screen_size_->addItem (tr ("Normal screen"));
    nbm_screen_size_->setToolTip (tr ("Small screen: slimmer buttons and fields, default font MS Shell Dlg 2 at 10 pt. Takes effect at the next start."));
    auto * lbl = new QLabel {tr ("Screen (at next start):")};
    lbl->setBuddy (nbm_screen_size_);
    int const row = ui_->gridLayout_4->rowCount ();
    ui_->gridLayout_4->addWidget (lbl, row, 0);
    ui_->gridLayout_4->addWidget (nbm_screen_size_, row, 1);
  }
  // IC8TEM-Claude (11/12, voce 270, IC8TEM: «dato che non è mai avvenuto un collaudo in q65 jt65, questi modi restano
  // spenti, e si avvisa con fumetto e popup se l'operatore li vuole abilitare»): le stesse chiavi del popup, una per
  // modo; togliere la spunta rimette il blocco (se il modo e' in uso si torna a FT8 dopo l'OK)
  {
    auto * box = new QGroupBox {tr ("Modes not yet tested on the air")};
    auto * lay = new QVBoxLayout {box};
    auto const tip = tr ("Not yet tested on the air with NBMODES: off by default. Ticked = the mode can be chosen "
                         "(experimental). Reports to ic8tem@gmail.com are welcome.");
    // voce 544 (20/12, IC8TEM per IZ5MMT e I2SVA: «Sì, riaccendilo»): JTTY tornato come modo sperimentale
    nbm_exp_jtty_ = new QCheckBox {tr ("Enable JTTY (experimental)")};
    nbm_exp_jtty_->setToolTip (tip);
    lay->addWidget (nbm_exp_jtty_);
    ui_->verticalLayout_4->insertWidget (qMax (0, ui_->verticalLayout_4->count () - 1), box);   // prima dello spazio finale
  }
  // IC8TEM-Claude (22/12, voce 526 seguito, sessione generale: «a 1024x768 nessuna linguetta scorre di lato»): ripetizioni
  // e rinuncia MS su una riga loro sotto il watchdog; sulla stessa riga la linguetta Generale superava i 1024 px
  auto * nbm_watchdog_row2 = new QHBoxLayout;
  // IC8TEM-Claude (5/12 notte, IC8TEM: «ripetizioni regolabili, 4 di serie»): accanto al watchdog, quante volte
  // l'auto-sequenza FT8/FT4/FT2 ripete lo stesso messaggio senza risposta prima di tornare al CQ (0 = mai)
  {
    nbm_autoseq_repeats_ = new QSpinBox;
    nbm_autoseq_repeats_->setRange (0, 20);
    nbm_autoseq_repeats_->setSpecialValueText (tr ("never"));
    nbm_autoseq_repeats_->setToolTip (tr ("FT8/FT4/FT2 auto-sequence: after this many transmissions of the same message without an answer, stop transmitting, or go back to CQ if \"then CQ\" is ticked (0 = never; the watchdog still applies). Only with Auto Seq on; not used with Multi Answer and the special activities (Fox/Hound, contests)."));
    auto * lbl = new QLabel {tr ("Repeats without answer:")};
    lbl->setBuddy (nbm_autoseq_repeats_);
    nbm_watchdog_row2->addWidget (lbl);
    nbm_watchdog_row2->addWidget (nbm_autoseq_repeats_);
    // IC8TEM-Claude (9/12, osservazione O10 di IC8TEM: «nelle impostazioni serve mettere opzionale con tickbox il
    // comportamento per cui esaurito il watchdog parta il cq»; casella spenta di serie = finite le ripetizioni si ferma
    // la TX, niente CQ)
    nbm_autoseq_repeats_cq_ = new QCheckBox {tr ("then CQ")};
    nbm_autoseq_repeats_cq_->setToolTip (tr ("Ticked: after the repeats without an answer NBMODES clears the DX and calls CQ. Not ticked (default): it stops transmitting (Enable TX off), the DX call stays."));
    nbm_watchdog_row2->addWidget (nbm_autoseq_repeats_cq_);
    connect (nbm_autoseq_repeats_, QOverload<int>::of (&QSpinBox::valueChanged), nbm_autoseq_repeats_cq_, [this] (int v) {nbm_autoseq_repeats_cq_->setEnabled (v > 0);});
  }
  // IC8TEM-Claude (6/12, voce 9b, IC8TEM: «si rinuncia dopo un tempo regolabile senza ping del corrispondente,
  // 10 minuti di serie»): QSO random nei modi meteor scatter
  {
    nbm_ms_giveup_ = new QSpinBox;
    nbm_ms_giveup_->setRange (0, 60);
    nbm_ms_giveup_->setSuffix (tr (" min"));
    nbm_ms_giveup_->setSpecialValueText (tr ("never"));
    nbm_ms_giveup_->setToolTip (tr ("Meteor scatter random QSO (MSK144, FSK441, JTMS, ISCAT, JT6M): with Auto on, after this many minutes without a ping from the station you are calling, go back to CQ (0 = never)."));
    auto * lbl = new QLabel {tr ("MS: give up after:")};
    lbl->setBuddy (nbm_ms_giveup_);
    nbm_watchdog_row2->addSpacing (12);
    nbm_watchdog_row2->addWidget (lbl);
    nbm_watchdog_row2->addWidget (nbm_ms_giveup_);
    nbm_watchdog_row2->addStretch (1);
  }
  if (auto * grid = qobject_cast<QGridLayout *> (ui_->TxWatchdog_Layout->parent ()))
    grid->addLayout (nbm_watchdog_row2, grid->rowCount (), 1, 1, 3);   // come la riga «Ferma la TX se il DX...» sotto
  else
    ui_->TxWatchdog_Layout->addLayout (nbm_watchdog_row2);
  // IC8TEM-Claude (10/12, voce 184, IC8TEM: «ok apri sessione e compila»): protezione SWR come l'idea di VU3EXH
  // (firmware sBITX: SWR sopra soglia per 2 s di fila -> TX fermata). La casella «Ferma la TX» c'era gia' (spenta
  // di serie); accanto ora la soglia (la stessa di Strumenti › Potenza TX e ROS) e i secondi sopra la soglia.
  {
    ui_->check_SWR_check_box->setText (tr ("Halt Tx when SWR stays above"));
    ui_->check_SWR_check_box->setToolTip (tr ("Needs «Read and display PWR and SWR» (Hamlib) or a TCI radio. During a transmission, "
                                              "if the SWR stays above the threshold for the given seconds, NBMODES stops the TX, shows a warning "
                                              "and writes the reason in the verbose log. Off on bands with a transverter. Off by default."));
    nbm_swr_limit_ = new QDoubleSpinBox;
    nbm_swr_limit_->setRange (1.2, 5.0);
    nbm_swr_limit_->setDecimals (1);
    nbm_swr_limit_->setSingleStep (0.1);
    nbm_swr_limit_->setToolTip (tr ("SWR threshold (the same value as Tools › TX power and SWR › Stop TX above SWR)"));
    nbm_swr_hold_ = new QSpinBox;
    nbm_swr_hold_->setRange (0, 10);
    nbm_swr_hold_->setSuffix (tr (" s"));
    nbm_swr_hold_->setSpecialValueText (tr ("2 readings"));
    nbm_swr_hold_->setToolTip (tr ("How long the SWR must stay above the threshold (0 = two high readings in a row, as before)"));
    auto * w = new QWidget;
    w->setObjectName (QStringLiteral ("nbmSwrGuardRow"));
    auto * h = new QHBoxLayout {w};
    h->setContentsMargins (20, 0, 0, 0);
    h->addWidget (nbm_swr_limit_);
    h->addWidget (new QLabel {tr ("for")});
    h->addWidget (nbm_swr_hold_);
    h->addStretch (1);
    // IC8TEM-Claude (22/12, voce 692): sotto la sua casella, non accanto: a 1024x768 la linguetta Radio scorreva di lato
    // (162 px in italiano, 255 in tedesco). La riga 1 e' libera per questo in Configuration.ui
    ui_->gridLayout_25->addWidget (w, 1, 3, 1, 2);
    auto const follow = [this] {
        bool const on = ui_->check_SWR_check_box->isEnabled () && ui_->check_SWR_check_box->isChecked ();
        nbm_swr_limit_->setEnabled (on);
        nbm_swr_hold_->setEnabled (on);
      };
    connect (ui_->check_SWR_check_box, &QCheckBox::toggled, this, follow);
    connect (ui_->PWR_and_SWR_check_box, &QCheckBox::toggled, this, follow);
  }

  // IC8TEM-Claude (19/12, voce 525, IC8TEM: «il server tci per altre applicazioni deve avere la porta modificabile»):
  // in Segnalazioni, sotto le connessioni UDP. Si accende sempre da Strumenti; all'OK si controlla la porta (fuori
  // intervallo, uguale alla radio TCI o al server rigctld, occupata) e il server acceso riparte sulla porta nuova
  {
    auto * box = new QGroupBox {tr ("TCI server for other programs")};
    box->setObjectName (QStringLiteral ("nbmTciServerGroup"));
    auto * v = new QVBoxLayout {box};
    // voce 525 seguito: i campi sono gli stessi della finestrina Strumenti › Server per gli altri programmi › Parametri
    auto * about = new QLabel {tr ("Programs that speak TCI (loggers, panels, skimmers) connect here: they receive the RX audio and "
                                   "the CAT state (frequency, mode, split, TX) and, if allowed, set the frequency. "
                                   "Transmission and mode stay with NBMODES. Turn the server on here or in Tools.")};   // voce 526: casella qui sotto
    about->setWordWrap (true);
    v->addWidget (about);
    nbm_tci_params_ = new nbm::TciServerParamsEditor;
    v->addWidget (nbm_tci_params_);
    if (auto * parent = qobject_cast<QBoxLayout *> (ui_->groupBox_4->parentWidget () ? ui_->groupBox_4->parentWidget ()->layout () : nullptr))
      parent->insertWidget (parent->indexOf (ui_->groupBox_4) + 1, box);
    else
      ui_->gridLayout_16->addWidget (box, ui_->gridLayout_16->rowCount (), 0, 1, -1);   // riserva: dentro il gruppo UDP
  }

  // IC8TEM-Claude (11/12, voce 210, IC8TEM: «mettimi un tickbox per secondo decoder opzionale per FSK441»): stessa
  // chiave della casella nel display MS (NBM/Fsk441MotoreN); si rilegge a ogni apertura (initialize_models) e al
  // salvataggio MainWindow la passa al display, cosi' le due caselle restano allineate nei due sensi
  {
    nbm_fsk441_n_ = new QCheckBox {tr ("FSK441: 2nd decoder (N)")};
    nbm_fsk441_n_->setObjectName (QStringLiteral ("nbm_fsk441_n_check_box"));
    nbm_fsk441_n_->setToolTip (tr ("Second FSK441 decoder (N), on by default. It runs after MSHV on the same audio and looks for pings on the 4 tones only, with the noise of the quietest second of the period; wideband clicks are discarded. CPU: about 20 ms per 30 s period on a recent PC, a few times more on an old one. Lines found only by it are marked (N): they are shown and logged. They advance the auto-sequence only when the line is a whole message from the DX to you, with both callsigns right."));
    ui_->gridLayout_8->addWidget (nbm_fsk441_n_, ui_->gridLayout_8->rowCount (), 0, 1, -1);
  }
  // IC8TEM-Claude (11/12, voci 250-251, IC8TEM: «da 250 a 255», da JTDX 2.2.160 rc9): una riga sotto il watchdog
  if (auto * grid = qobject_cast<QGridLayout *> (ui_->TxWatchdog_Layout->parent ()))
    {
      auto * row = new QHBoxLayout;
      nbm_dx_not_decoded_ = new QSpinBox;
      nbm_dx_not_decoded_->setRange (0, 20);
      nbm_dx_not_decoded_->setSpecialValueText (tr ("never"));
      // revisione 11/12: 1 non si usa (vedi nbm::jtdxseq::onTxStartHeard): dalle frecce 0 <-> 2
      connect (nbm_dx_not_decoded_, QOverload<int>::of (&QSpinBox::valueChanged), nbm_dx_not_decoded_, [this] (int v) {
          static int last = 0;
          if (v == 1) nbm_dx_not_decoded_->setValue (last >= 2 ? 0 : 2);
          else last = v;
        });
      nbm_dx_not_decoded_->setToolTip (tr ("FT8/FT4/FT2 auto-sequence: stop transmitting (Enable TX off, the DX call stays) when the station you are calling has not been decoded at all, not even towards other stations, for this many receive periods in a row (0 = never). Different from \"Repeats without answer\": this one notices a DX that faded out or went QRT."));
      auto * lbl = new QLabel {tr ("Stop TX if the DX is not decoded for:")};
      lbl->setBuddy (nbm_dx_not_decoded_);
      nbm_hold_dx_busy_ = new QCheckBox {tr ("Pause while the DX works another station")};
      nbm_hold_dx_busy_->setToolTip (tr ("While you call the DX (Tx1/Tx2) and he is working another station, NBMODES does not transmit (Enable TX stays on) and resumes by itself when that QSO ends (RR73/73/CQ), or after 4 periods without hearing it."));
      nbm_strict_directed_cq_ = new QCheckBox {tr ("Directed CQ only if for me")};
      nbm_strict_directed_cq_->setToolTip (tr ("Automatic answers to CQ (Wait and Pounce, CQ: First/Max Dist...) skip directed CQs that are not for you: another continent (CQ NA from Europe), CQ DX from your own continent, CQ with a frequency (CQ 145). A double click is always free."));
      row->addWidget (lbl);
      row->addWidget (nbm_dx_not_decoded_);
      row->addSpacing (12);
      row->addWidget (nbm_hold_dx_busy_);
      row->addStretch (1);
      grid->addLayout (row, grid->rowCount (), 1, 1, 3);
      // IC8TEM-Claude (11/12, IK0NHT via IC8TEM: «se io ti chiamo per x volte senza averti decodificato nbmode si dovrebbe
      // mettere in waiting anziche' necessariamente fermarsi»): una riga sua sotto, per non allargare la finestra
      auto * waitRow = new QHBoxLayout;
      nbm_dx_not_decoded_wait_ = new QCheckBox {tr ("then wait for the DX and call again when decoded")};
      nbm_dx_not_decoded_wait_->setObjectName (QStringLiteral ("nbm_dx_not_decoded_wait_check_box"));
      nbm_dx_not_decoded_wait_->setToolTip (tr ("Ticked: when the DX has not been decoded for the periods above, Tx stops as usual and NBMODES then waits for that DX (like right-click on Enable Tx, orange frame): as soon as it is decoded again it is called again, until it is not decoded for the same number of periods or for up to the Tx watchdog time, then NBMODES waits again. After 3 whole calls without a QSO the wait ends; calls cut short because the DX was no longer decoded do not count. A logged QSO, Halt Tx, a right-click on Enable Tx, calling another station or CQ ends the wait. Not ticked (default): Tx just stops."));
      waitRow->addSpacing (24);
      waitRow->addWidget (nbm_dx_not_decoded_wait_);
      waitRow->addStretch (1);
      grid->addLayout (waitRow, grid->rowCount (), 1, 1, 3);
      // IC8TEM-Claude (17/12, voce 482, IK0NHT Pierluigi via IC8TEM: «nbmodes si rifiuta di chiamare sulla stessa
      // frequenza della stazione che si chiama ... Si potrebbe rimuovere?»): la regola di WSJT-X (e di JTDX) che ferma la
      // TX quando il DX risponde a un altro sulla mia frequenza diventa una scelta, accesa di serie (nbm::txondx)
      auto * dxFreqRow = new QHBoxLayout;
      nbm_tx_on_dx_freq_ = new QCheckBox {tr ("Allow TX on the same frequency as the DX")};
      nbm_tx_on_dx_freq_->setObjectName (QStringLiteral ("nbm_tx_on_dx_freq_check_box"));
      nbm_tx_on_dx_freq_->setToolTip (tr ("FT8/FT4: when you call the DX on his own frequency and he answers another station, Tx is not stopped (default). Not ticked: Tx stops, as in WSJT-X and JTDX, so as not to cover that QSO. Fox/Hound, contests, Hunt and Multi Answer keep the stop."));
      dxFreqRow->addWidget (nbm_tx_on_dx_freq_);
      // IC8TEM-Claude (22/12, voce 692): qui e non sulla riga del watchdog, che in tedesco superava i 1024 px
      dxFreqRow->addSpacing (12);
      dxFreqRow->addWidget (nbm_strict_directed_cq_);
      dxFreqRow->addStretch (1);
      grid->addLayout (dxFreqRow, grid->rowCount (), 1, 1, 3);
      // IC8TEM-Claude (24/12, voce 747, IC8TEM: «Decide l'operatore»): decodifica FT4 arrivata a turno di TX gia' iniziato
      nbm_ft4_reply_late_ = new QCheckBox {tr ("FT4: reply at once to late decodes too")};
      nbm_ft4_reply_late_->setObjectName (QStringLiteral ("nbm_ft4_reply_late_check_box"));
      nbm_ft4_reply_late_->setToolTip (tr ("When an FT4 decode arrives after your Tx period has already started. Not ticked (default): Tx starts up to 1.8 s into the period, later it waits for your next Tx period, 15 s later. Ticked: Tx starts up to about 2.3 s into the period (a little less with a longer Tx delay). The start of the message is missing: a DX who hears you well can still decode it, a weak one may not. An RR73 or 73 sent this way is repeated whole in the next Tx period."));
      grid->addWidget (nbm_ft4_reply_late_, grid->rowCount (), 1, 1, 3);
      auto const followWait = [this] (int v) {nbm_dx_not_decoded_wait_->setEnabled (v > 0);};
      connect (nbm_dx_not_decoded_, QOverload<int>::of (&QSpinBox::valueChanged), nbm_dx_not_decoded_wait_, followWait);
    }

  //
  // colours and highlighting setup
  //
  ui_->highlighting_list_view->setModel (&next_decode_highlighing_model_);
  ui_->highlighting_list_view->setTabKeyNavigation (false);
  // NBMODES (30/11 notte): scheda «Notifiche» come JTDX al posto dell'elenco dei colori di WSJT-X;
  // i colori per gruppo di bande (C5) sono tolti. La vecchia scheda resta per il registro e LoTW.
  {
    auto const theme = settings_->value ("NBM/Theme").toString ();
    bool const dark = theme == "Notte" || theme == "Nero" || theme == "Scia meteorica";
    // 1/12: utenti LoTW per data (come MSHV-IC8TEM): chi ha l'ultimo caricamento prima della data non conta
    if (auto * lay = ui_->LotW_days_since_upload_spin_box->parentWidget () ? ui_->LotW_Layout_2 : nullptr)
      {
        lotw_since_on_ = new QCheckBox {tr ("or since")};
        lotw_since_on_->setToolTip (tr ("Calls whose last LoTW upload is older than this date are not counted as LoTW users (the days field is ignored)"));
        lotw_since_date_ = new QDateEdit;
        lotw_since_date_->setDisplayFormat ("dd/MM/yyyy");
        lotw_since_date_->setCalendarPopup (true);
        lotw_since_date_->setDate (QDate::currentDate ().addYears (-1));
        lay->addWidget (lotw_since_on_);
        lay->addWidget (lotw_since_date_);
        // voce 827
        lotw_until_on_ = new QCheckBox {tr ("until")};
        lotw_until_on_->setObjectName (QStringLiteral ("nbmLotwUntilOn"));
        lotw_until_on_->setToolTip (tr ("Counts as LoTW users the calls whose last LoTW upload is not later than this date (the days field is ignored). "
                                        "With a future date, e.g. 01/01/2030, every call in the LoTW list counts, even with old uploads. "
                                        "Together with «or since»: only the uploads between the two dates."));
        lotw_until_date_ = new QDateEdit;
        lotw_until_date_->setObjectName (QStringLiteral ("nbmLotwUntilDate"));
        lotw_until_date_->setToolTip (lotw_until_on_->toolTip ());
        lotw_until_date_->setDisplayFormat ("dd/MM/yyyy");
        lotw_until_date_->setCalendarPopup (true);
        lotw_until_date_->setDate (QDate {QDate::currentDate ().year () + 4, 1, 1});
        lay->addWidget (lotw_until_on_);
        lay->addWidget (lotw_until_date_);
        for (auto * b : {lotw_since_on_, lotw_until_on_}) connect (b, &QCheckBox::toggled, this, [this] {nbm_lotw_enable ();});
      }
    // 1/12: «Filtro del log» di JTDX, sotto i dati della stazione
    {
      auto * box = new QGroupBox {tr ("Logbook filtering")};
      auto * g = new QGridLayout {box};
      log_current_call_ = new QCheckBox {tr ("Use current callsign")};
      log_current_call_->setToolTip (tr ("Worked before counts only the contacts made with My Call (ADIF STATION_CALLSIGN or OPERATOR); "
                                         "contacts without these fields still count"));
      log_filter_from_ = new QLineEdit;
      log_filter_from_->setPlaceholderText (tr ("YYYYMMDDHHMMSS"));
      log_filter_from_->setMaxLength (14);
      log_filter_from_->setValidator (new QRegularExpressionValidator {QRegularExpression {QStringLiteral ("^\\d{0,14}$")}, log_filter_from_});
      log_filter_from_->setToolTip (tr ("Only the contacts from this UTC date/time count as worked before (empty = all the log)"));
      g->addWidget (log_current_call_, 0, 0, 1, 2);
      // IC8TEM-Claude (4/12, #14): etichetta lunga (in italiano ancor di piu'): va a capo invece
      // di allargare tutta la scheda «Log e LoTW» sugli schermi piccoli
      auto * from_label = new QLabel {tr ("Filter logbook starting from date/time (YYYYMMDDHHMMSS)")};
      from_label->setWordWrap (true);
      from_label->setBuddy (log_filter_from_);
      g->addWidget (from_label, 1, 0);
      g->setColumnStretch (0, 1);
      g->addWidget (log_filter_from_, 1, 1);
      if (auto * pl = qobject_cast<QBoxLayout *> (ui_->station_group_box->parentWidget ()->layout ()))
        pl->insertWidget (pl->indexOf (ui_->station_group_box) + 1, box);
      else if (auto * gl = qobject_cast<QGridLayout *> (ui_->station_group_box->parentWidget ()->layout ()))
        {
          int idx = gl->indexOf (ui_->station_group_box), r, c, rs, cs;
          gl->getItemPosition (idx, &r, &c, &rs, &cs);
          gl->addWidget (box, gl->rowCount (), 0, 1, gl->columnCount ());
        }
    }
    // 1/12 23:08 (IC8TEM: errori di grafica): la riga 4 delle Funzionalita' aggiuntive aveva 5 colonne
    // (allineamento + due caselle numeriche) e allargava tutta la scheda Generale oltre la finestra:
    // le due caselle stanno ora nella stessa cella di "Allinea"
    if (auto * gl = qobject_cast<QGridLayout *> (ui_->additional_features_box->layout ()))
      {
        gl->removeWidget (ui_->cb_Align);
        gl->removeWidget (ui_->align_spin_box);
        gl->removeWidget (ui_->align_spin_box2);
        auto * h = new QHBoxLayout;
        h->setSpacing (6);
        h->addWidget (ui_->cb_Align);
        h->addWidget (ui_->align_spin_box);
        h->addWidget (ui_->align_spin_box2);
        h->addStretch (1);
        gl->addLayout (h, 4, 2);
      }
    // IC8TEM-Claude (9/12, QO-100): linguetta «QO-100» subito dopo «Frequenze» (bozzetto QO100-proposta)
    {
      qo100_page_ = new nbm::Qo100Page {settings_};
      qo100_page_->txOffsetFor = [this] (qint64 f) -> qint64 {
          return next_stations_.tx_offset (Radio::Frequency (f));
        };
      auto * qs = new QScrollArea;
      qs->setWidgetResizable (true);
      qs->setFrameShape (QFrame::NoFrame);
      qs->setObjectName ("qo100_tab_scroll_area");
      qs->setSizeAdjustPolicy (QAbstractScrollArea::AdjustIgnored);
      qs->setWidget (qo100_page_);
      ui_->configuration_tabs->insertTab (ui_->configuration_tabs->indexOf (ui_->frequencies_tab) + 1, qs, tr ("QO-100"));
      connect (qo100_page_, &nbm::Qo100Page::openWideView, self_, &Configuration::qo100_wide_view_requested);
      connect (qo100_page_, &nbm::Qo100Page::resetDrift, self_, &Configuration::qo100_reset_drift_requested);
      // IC8TEM-Claude (22/12, voce 656, IC8TEM: «qo-100 deve essere trattato come una banda»): «Usa QO-100» accende e spegne
      // subito anche la sua casella in Frequenze › Bande mostrate
      if (auto * use = qo100_page_->findChild<QCheckBox *> (QStringLiteral ("nbmQo100Use")))
        connect (use, &QCheckBox::toggled, this, [this] (bool on) {
            for (auto * cb : nbm_band_shown_)
              if (cb->property ("nbmBand").toString () == QLatin1String {"QO-100"}) cb->setChecked (on);
          });
    }
    notify_page_ = new nbm::NotifyPage {&next_decode_highlighing_model_, settings_, dark};
    // IC8TEM-Claude (4/12, C13): casella RR73/73 della scheda Notifiche = «Highlight also messages with 73 or RR73»
    notify_page_->bindRr73 (ui_->highlight_73_check_box);
    auto * scroll = new QScrollArea;
    scroll->setWidgetResizable (true);
    scroll->setFrameShape (QFrame::NoFrame);
    // IC8TEM-Claude (4/12, #14): come le aree scorrevoli delle altre schede (SettingsDialogLayout):
    // la scheda non impone la propria dimensione alla finestra; ora conta in preferredWindowSize
    scroll->setObjectName ("notify_tab_scroll_area");
    scroll->setSizeAdjustPolicy (QAbstractScrollArea::AdjustIgnored);
    scroll->setHorizontalScrollBarPolicy (Qt::ScrollBarAsNeeded);
    scroll->setVerticalScrollBarPolicy (Qt::ScrollBarAsNeeded);
    scroll->setWidget (notify_page_);
    int const at = ui_->configuration_tabs->indexOf (ui_->colors_tab);
    ui_->configuration_tabs->insertTab (at, scroll, tr ("Notifications"));
    ui_->configuration_tabs->setTabText (at + 1, tr ("Log and LoTW"));
    // IC8TEM-Claude (11/12, voci 230-237, IC8TEM: «235 236 237 233 234 232 231 230, procedi»): idee da Decodium 4
    // (IU8LMC) in una scheda sola, in fondo: priorita', livello RX, taratura ALC, UDP in piu', RR73 ai deboli
    {
      extras_page_ = new nbm::ExtrasPage {settings_};
      auto * xs = new QScrollArea;
      xs->setWidgetResizable (true);
      xs->setFrameShape (QFrame::NoFrame);
      xs->setObjectName ("extras_tab_scroll_area");
      xs->setSizeAdjustPolicy (QAbstractScrollArea::AdjustIgnored);
      xs->setWidget (extras_page_);
      ui_->configuration_tabs->addTab (xs, tr ("Extras"));
    }
    // IC8TEM-Claude (19/12, voce 531, IT9SVJ: «inserisci nelle impostazioni generali una linguetta o pillola che si chiami
    // CPU LOAD»): il titolo resta «CPU LOAD» in tutte le lingue, come ha chiesto IC8TEM; il resto si traduce
    {
      cpu_load_page_ = new nbm::CpuLoadPage;
      auto * cs = new QScrollArea;
      cs->setWidgetResizable (true);
      cs->setFrameShape (QFrame::NoFrame);
      cs->setObjectName ("cpu_load_tab_scroll_area");
      cs->setSizeAdjustPolicy (QAbstractScrollArea::AdjustIgnored);
      cs->setWidget (cpu_load_page_);
      ui_->configuration_tabs->addTab (cs, QStringLiteral ("CPU LOAD"));
      nbm_cpu_load_bind_own ();
    }
    // IC8TEM-Claude (20/12, voce 526): impostazioni NBMODES nelle linguette di WSJT-X (dopo Varie: ne sposta i riquadri).
    // 22/12 (sessione generale: «costruisci i blocchi nuovi solo quando servono»): la finestra si costruisce a ogni avvio
    // anche se nessuno la apre; i controlli della 526 nascono alla prima apertura (exec o showEvent), nbm_more_ensure
    // voce 233: casella di ricerca sopra le schede (indice fatto alla prima lettera scritta)
    settings_search_ = nbm::installSettingsSearch (ui_->configuration_tabs);
    // IC8TEM-Claude (16/12, voce 413): solo prove a vista (--test-mode e NBM_TEST_GUI): NBM_SETTINGS_FOCUS=<nome del
    // controllo> lo porta in vista quando la sua scheda e' aperta, per fotografare caselle in fondo a una pagina lunga
    if (QStandardPaths::isTestModeEnabled () && qEnvironmentVariableIsSet ("NBM_TEST_GUI")
        && qEnvironmentVariableIsSet ("NBM_SETTINGS_FOCUS"))
      {
        auto * focus_timer = new QTimer {this};
        focus_timer->setInterval (500);
        connect (focus_timer, &QTimer::timeout, this, [this] {
            auto * target = findChild<QWidget *> (qEnvironmentVariable ("NBM_SETTINGS_FOCUS"));
            if (!target || !target->isVisible ()) return;
            for (auto * p = target->parentWidget (); p; p = p->parentWidget ())
              if (auto * area = qobject_cast<QScrollArea *> (p))
                {
                  area->ensureWidgetVisible (target, 20, 120);
                  break;
                }
          });
        focus_timer->start ();
      }
    for (QWidget * w : {static_cast<QWidget *> (ui_->highlighting_list_view), static_cast<QWidget *> (ui_->highlighting_actions_tool_button),
                        static_cast<QWidget *> (ui_->move_highlighting_up_push_button), static_cast<QWidget *> (ui_->move_highlighting_down_push_button),
                        static_cast<QWidget *> (ui_->color_presets_tool_button), static_cast<QWidget *> (ui_->reset_highlighting_tool_button),
                        static_cast<QWidget *> (ui_->highlight_by_mode_check_box)})
      w->hide ();
    ui_->groupBox_12->setTitle (tr ("Worked before"));
    // 1/12 (IC8TEM: «riordina e riformatta» la scheda Registro e LoTW): riquadri compatti in alto,
    // esito della lettura come testo, giorni e data LoTW sulla stessa riga, conteggio LoTW sotto
    ui_->worked_before_status_line_edit->setFrame (false);
    ui_->worked_before_status_line_edit->setStyleSheet ("QLineEdit {background: transparent; border: 0; color: palette(mid);}");
    ui_->rescan_log_push_button->setText (tr ("Rescan the ADIF log"));
    nbm_other_adif_build ();   // voce 560
    ui_->label_14->setText (tr ("LoTW user if uploaded within:"));
    if (auto * h = ui_->LotW_Layout_2)
      {
        for (int i = h->count () - 1; i >= 0; --i)
          if (h->itemAt (i)->spacerItem ()) delete h->takeAt (i);
        h->removeWidget (ui_->LotW_CSV_status_label);
        h->addStretch (1);
        if (auto * form = qobject_cast<QFormLayout *> (ui_->groupBox_11->layout ()))
          form->addRow (QString {}, ui_->LotW_CSV_status_label);
        ui_->LotW_CSV_status_label->setStyleSheet ("QLabel {color: palette(mid);}");
      }
    // IC8TEM-Claude (4/12, «ancora problemi grafica»): dopo SettingsDialogLayout::install il layout della
    // scheda e' quello esterno (solo l'area scorrevole): lo stretch finiva accanto all'area scorrevole e la
    // tagliava a meta' altezza. Si lavora sul layout interno, dentro l'area scorrevole.
    // Le due righe di pulsanti della lista colori (nascosti) restavano alte 20 px per i distanziatori: via.
    for (auto * h : {ui_->horizontalLayout_20, ui_->highlighting_global_actions_layout})
      for (int i = h->count () - 1; i >= 0; --i)
        if (h->itemAt (i)->spacerItem ()) delete h->takeAt (i);
    if (auto * v = qobject_cast<QBoxLayout *> (ui_->verticalLayout_7))
      {
        for (int i = v->count () - 1; i >= 0; --i)
          if (v->itemAt (i)->spacerItem ()) delete v->takeAt (i);
        for (QWidget * g : {static_cast<QWidget *> (ui_->groupBox_12), static_cast<QWidget *> (ui_->groupBox_11),
                            static_cast<QWidget *> (ui_->cty_groupBox), static_cast<QWidget *> (ui_->call3_groupBox)})
          g->setSizePolicy (QSizePolicy::Preferred, QSizePolicy::Maximum);
        v->addStretch (1);
        v->setSpacing (10);
      }
  }
  auto highlighting_actions_menu = new QMenu {ui_->highlighting_actions_tool_button};
  highlighting_actions_menu->addActions (ui_->highlighting_list_view->actions ());
  connect (highlighting_actions_menu, &QMenu::aboutToShow, this, [this, highlighting_actions_menu] {
      auto const has_current_rule = ui_->highlighting_list_view->currentIndex ().isValid ();
      for (auto action : highlighting_actions_menu->actions ())
        {
          action->setEnabled (has_current_rule);
        }
    });
  ui_->highlighting_actions_tool_button->setMenu (highlighting_actions_menu);

  auto color_presets_menu = new QMenu {ui_->color_presets_tool_button};
  auto default_colors_action = nbm::named (color_presets_menu->addAction (tr ("Default 1 colors (original)")), "nbmActColors1");
  connect (default_colors_action, &QAction::triggered, this, [this] {
      apply_color_preset (DecodeHighlightingModel::default_color_preset ());
    });
  auto default2_colors_action = nbm::named (color_presets_menu->addAction (tr ("Default 2 colors (alternative)")), "nbmActColors2");
  connect (default2_colors_action, &QAction::triggered, this, [this] {
      apply_color_preset (DecodeHighlightingModel::default2_color_preset ());
    });
  color_presets_menu->addSeparator ();
  connect (nbm::named (color_presets_menu->addAction (tr ("NBMODES colors (light themes)")), "nbmActColorsLight"), &QAction::triggered, this, [this] {
      apply_color_preset (DecodeHighlightingModel::nbm_color_preset (false));
    });
  connect (nbm::named (color_presets_menu->addAction (tr ("NBMODES colors (dark themes)")), "nbmActColorsDark"), &QAction::triggered, this, [this] {
      apply_color_preset (DecodeHighlightingModel::nbm_color_preset (true));
    });
  color_presets_menu->addSeparator ();
  auto red_green_colors_action = nbm::named (color_presets_menu->addAction (tr ("Red/green color-vision friendly")), "nbmActColorsRedGreen");
  connect (red_green_colors_action, &QAction::triggered, this, [this] {
      apply_color_preset (DecodeHighlightingModel::red_green_color_vision_preset ());
    });
  auto blue_yellow_colors_action = nbm::named (color_presets_menu->addAction (tr ("Blue/yellow color-vision friendly")), "nbmActColorsBlueYellow");
  connect (blue_yellow_colors_action, &QAction::triggered, this, [this] {
      apply_color_preset (DecodeHighlightingModel::blue_yellow_color_vision_preset ());
    });
  auto high_contrast_colors_action = nbm::named (color_presets_menu->addAction (tr ("High contrast")), "nbmActColorsContrast");
  connect (high_contrast_colors_action, &QAction::triggered, this, [this] {
      apply_color_preset (DecodeHighlightingModel::high_contrast_color_preset ());
    });
  color_presets_menu->addSeparator ();
  auto dark_shack_colors_action = nbm::named (color_presets_menu->addAction (tr ("Dark shack")), "nbmActColorsShack");
  connect (dark_shack_colors_action, &QAction::triggered, this, [this] {
      apply_color_preset (DecodeHighlightingModel::dark_shack_color_preset ());
    });
  auto solarized_colors_action = nbm::named (color_presets_menu->addAction (tr ("Solarized")), "nbmActColorsSolarized");
  connect (solarized_colors_action, &QAction::triggered, this, [this] {
      apply_color_preset (DecodeHighlightingModel::solarized_color_preset ());
    });
  auto monochrome_colors_action = nbm::named (color_presets_menu->addAction (tr ("Monochrome")), "nbmActColorsMono");
  connect (monochrome_colors_action, &QAction::triggered, this, [this] {
      apply_color_preset (DecodeHighlightingModel::monochrome_color_preset ());
    });
  ui_->color_presets_tool_button->setMenu (color_presets_menu);

  auto reset_highlighting_menu = new QMenu {ui_->reset_highlighting_tool_button};
  auto reset_default_action = nbm::named (reset_highlighting_menu->addAction (tr ("Default 1")), "nbmActResetColors1");
  connect (reset_default_action, &QAction::triggered, this, [this] {
      reset_highlighting (tr ("Reset all decode highlighting and priorities to Default 1 values"),
                          DecodeHighlightingModel::default_items ());
    });
  auto reset_default2_action = nbm::named (reset_highlighting_menu->addAction (tr ("Default 2")), "nbmActResetColors2");
  connect (reset_default2_action, &QAction::triggered, this, [this] {
      reset_highlighting (tr ("Reset all decode highlighting and priorities to Default 2 values"),
                          DecodeHighlightingModel::default_items2 ());
    });
  ui_->reset_highlighting_tool_button->setMenu (reset_highlighting_menu);

  {
    PerformanceTrace::Phase rig_models {"configuration.rig_models"};
    enumerate_rigs ();
  }
  {
    PerformanceTrace::Phase models {"configuration.models_initialize"};
    initialize_models ();
  }
  restart_tci_device_ = false;

  audio_input_device_ = next_audio_input_device_;
  audio_input_channel_ = next_audio_input_channel_;
  audio_output_device_ = next_audio_output_device_;
  audio_output_channel_ = next_audio_output_channel_;

  bool fetch_if_needed {false};
  for (auto const& item : decode_highlighing_model_.items ())
    {
      if (DecodeHighlightingModel::Highlight::LotW == item.type_)
        {
          fetch_if_needed = item.enabled_;
          break;
        }
    }
  // load the LoTW users dictionary if it exists, fetch and load if it
  // doesn't and we need it
  lotw_users_.load (ui_->LotW_CSV_URL_line_edit->text (), fetch_if_needed);

  transceiver_thread_ = new QThread {this};
  nbm::applySafeStack (transceiver_thread_);   // IC8TEM-Claude (20/12, voce 551): pila sicura sul Mac (lib/nbm_qt_thread_stack.hpp), su Windows invariata (Hamlib)
  transceiver_thread_->start ();
  {
    // IC8TEM-Claude (17/12, voce 479, tester IK0LYL): se il thread della radio resta fermo in una chiamata alla porta
    // nessun errore arriva mai e i cambi di banda restano in coda per sempre. Un oggetto vuoto vive nel thread della
    // radio e ogni 5 s gli si manda un ping: se non torna entro 45 s si avvisa (cat_thread_stuck_changed)
    cat_ping_marker_ = new QObject;
    cat_ping_marker_->moveToThread (transceiver_thread_);
    connect (transceiver_thread_, &QThread::finished, cat_ping_marker_, &QObject::deleteLater);
    cat_watch_clock_.start ();
    auto * cat_watch_timer = new QTimer {this};
    connect (cat_watch_timer, &QTimer::timeout, this, [this] {cat_watch_tick ();});
    cat_watch_timer->start (5000);
    cat_open_timer_ = new QTimer {this};   // voce 556: gira solo durante un Test CAT
    cat_open_timer_->setInterval (250);
    connect (cat_open_timer_, &QTimer::timeout, this, [this] {cat_open_tick ();});
    // IC8TEM-Claude (17/12, voce 487, IC8TEM: «se comunque dovesse bloccarsi, puoi proporre un popup in cui annunci la
    // chiusura»): se la finestra e' ferma e l'utente sceglie di chiudere, il cane da guardia (altro thread) ferma la
    // radio prima di uscire. Il segnale emesso da quel thread arriva in coda al thread della radio (connessione
    // automatica fra thread diversi); Transceiver::stop toglie il PTT e lo split come la chiusura normale. Il marcatore
    // accodato dopo dice che stop e' stato eseguito (gli eventi dello stesso thread si eseguono in ordine).
    nbm::guiwatch::setRigStop ([this] (std::function<void ()> done) {
        Q_EMIT stop_transceiver ();
        QMetaObject::invokeMethod (cat_ping_marker_, [done] {done ();}, Qt::QueuedConnection);
      });
    // IC8TEM-Claude (18/12, voce 494, IC8TEM: «Ferma la TX dopo 15 s»): stessa strada per togliere solo PTT e Tune
    // (Transceiver::release_ptt) con la radio che resta collegata. Senza radio aperta il segnale non e' collegato e
    // non succede nulla; il marcatore conferma comunque che il thread della radio e' vivo
    nbm::guiwatch::setRigRelease ([this] (std::function<void ()> done) {
        Q_EMIT release_ptt_transceiver ();
        QMetaObject::invokeMethod (cat_ping_marker_, [done] {done ();}, Qt::QueuedConnection);
      });
  }

  ui_->eqsluser_edit->setText (eqsl_username_);
  ui_->eqslpasswd_edit->setText (eqsl_passwd_);
  ui_->eqslnick_edit->setText (eqsl_nickname_);
  construction_trace_.finish ();
}

Configuration::impl::~impl ()
{
  nbm::guiwatch::setRigStop ({});   // IC8TEM-Claude (17/12, voce 487): il cane da guardia non tocca piu' questa radio
  nbm::guiwatch::setRigRelease ({});   // voce 494
  {
    PerformanceTrace::Phase transceiver_thread {"transceiver_thread.shutdown"};
    transceiver_thread_->quit ();
    // IC8TEM-Claude (17/12, voce 479, tester IK0LYL, IC8TEM: «l'ho terminato con la X praticamente sperando che si
    // riprendesse al riavvio mi è uscita quella dice vuoi una seconda istanza»): qui si aspettava il thread della radio
    // SENZA limite, e solo dopo si salvavano le impostazioni. Con Hamlib fermo in una chiamata sulla porta (CAT in
    // riconnessione da ore) la finestra spariva ma il processo restava vivo per sempre, con il blocco dell'istanza:
    // il riavvio lo vedeva «gia' aperto». Ora al massimo 10 s; poi si salva tutto, si scrive il perche' nel registro e
    // si esce subito (il thread fermo in Hamlib non si puo' distruggere: QThread chiuderebbe il programma con un errore).
    if (!transceiver_thread_->wait (10000))
      {
        LOG_ERROR ("Chiusura: il thread della radio non si e' fermato entro 10 s (CAT bloccato in Hamlib o nel driver"
                   " della porta): impostazioni salvate, uscita immediata senza aspettarlo");
        settings_->setValue ("NBM/TciAudio12kSent", nbm::tciopt::sent12k.load ());
        write_settings ();
        settings_->sync ();
        boost::log::core::get ()->flush ();
        std::fflush (nullptr);
        if (auto const& release = nbm::instance::beforeForcedExit ()) release ();   // blocco dell'istanza (main.cpp)
        if (rig_share_lock_) rig_share_lock_->unlock ();   // voce 485: e quello della radio
        // revisione: niente ExitProcess (std::_Exit): con il thread fermo che tiene un lock del loader o dell'heap il
        // distacco delle DLL potrebbe bloccarsi anche lui. Si salta pure MultiSettings::exit (cambio di configurazione
        // chiesto proprio ora): le impostazioni sono gia' salvate qui sopra.
#ifdef Q_OS_WIN
        TerminateProcess (GetCurrentProcess (), 0);
#endif
        std::_Exit (0);
      }
  }
  // audio TCI a 12 kHz: dopo la chiusura della radio (do_stop riporta l'SDR a 48000) si salva lo stato vero
  settings_->setValue ("NBM/TciAudio12kSent", nbm::tciopt::sent12k.load ());
  {
    PerformanceTrace::Phase settings_write {"configuration.settings_write"};
    write_settings ();
  }
  nbm::closing::guard ().release ("radio", {});   // voce 652: il blocco sparisce con questo oggetto
}

void Configuration::impl::initialize_models ()
{
  QScopedValueRollback<bool> initializing_models {initializing_models_, true};

  next_font_ = font_;                             // voce 729: annullando le Impostazioni si scordano anche i caratteri provati
  next_decoded_text_font_ = decoded_text_font_;

  ui_->language_combo_box->setCurrentIndex (ui_->language_combo_box->findData (ui_language_preference_));
  next_audio_input_device_ = audio_input_device_;
  next_audio_input_channel_ = audio_input_channel_;
  next_audio_output_device_ = audio_output_device_;
  next_audio_output_channel_ = audio_output_channel_;
  restart_sound_input_device_ = false;
  restart_sound_output_device_ = false;
  restart_tci_device_ = false;

  {
    SettingsGroup g {settings_, "Configuration"};
    find_audio_devices ();
  }
  auto pal = ui_->callsign_line_edit->palette ();
  if (my_callsign_.isEmpty ())
    {
      pal.setColor (QPalette::Base, "#ffccff");
    }
  else
    {
      pal.setColor (QPalette::Base, Qt::white);
    }
  ui_->callsign_line_edit->setPalette (pal);
  ui_->grid_line_edit->setPalette (pal);
  ui_->callsign_line_edit->setText (my_callsign_);
  ui_->grid_line_edit->setText (my_grid_);
  ui_->latitude_line_edit->setText (have_home_coordinates_ ? QString::number (home_latitude_, 'f', 6) : QString {});
  ui_->longitude_line_edit->setText (have_home_coordinates_ ? QString::number (home_longitude_, 'f', 6) : QString {});
  if (!have_home_coordinates_) on_grid_line_edit_editingFinished ();
  update_home_coordinates_style ();
  ui_->use_dynamic_grid->setChecked(use_dynamic_grid_);
  ui_->CW_id_interval_spin_box->setValue (id_interval_);
  ui_->align_spin_box->setValue (align_steps_);
  ui_->align_spin_box2->setValue (align_steps2_);
  ui_->sbNtrials->setValue (ntrials_);
  ui_->TCI_spin_box->setValue (volume_);
  ui_->sbTxDelay->setValue (txDelay_);
  ui_->sbAggressive->setValue (aggressive_);
  ui_->sbDegrade->setValue (degrade_);
  ui_->sbBandwidth->setValue (RxBandwidth_);
  ui_->tci_audio_check_box->setChecked (tci_audio_);
  ui_->tci_tx_audio_check_box->setChecked (tci_tx_audio_);
  ui_->PTT_method_button_group->button (rig_params_.ptt_type)->setChecked (true);
  ui_->PWR_and_SWR_check_box->setChecked (PWR_and_SWR_);
  {
    QSignalBlocker const quiet {ui_->rig_power_off_check_box};   // niente conferma per il valore salvato
    ui_->rig_power_check_box->setChecked (rig_power_on_);
    ui_->rig_power_off_check_box->setChecked (rig_power_off_);
  }
  ui_->check_SWR_check_box->setChecked (check_SWR_);
  update_PWR_and_SWR_control_availability ();
  ui_->save_path_display_label->setText (save_directory_.absolutePath ());
  ui_->azel_path_display_label->setText (azel_directory_.absolutePath ());
  ui_->CW_id_after_73_check_box->setChecked (id_after_73_);
  ui_->tx_frequency_corrections_check_box->setChecked (tx_frequency_corrections_allowed_);
  ui_->progress_bar_check_box->setChecked (progressBar_red_);
  ui_->psk_reporter_check_box->setChecked (spot_to_psk_reporter_);
  ui_->psk_reporter_tcpip_check_box->setChecked (psk_reporter_tcpip_);
  ui_->livecq_check_box->setChecked (livecq_upload_);
  ui_->monitor_off_check_box->setChecked (monitor_off_at_startup_);
  ui_->monitor_last_used_check_box->setChecked (monitor_last_used_);
  ui_->log_as_RTTY_check_box->setChecked (log_as_RTTY_);
  ui_->report_in_comments_check_box->setChecked (report_in_comments_);
  ui_->distance_in_comments_check_box->setChecked (distance_in_comments_);   // IC8TEM-Claude (4/12, da JTDX)
  ui_->log_dial_frequency_check_box->setChecked (log_dial_frequency_);   // voce 553
  ui_->specOp_in_comments_check_box->setChecked (specOp_in_comments_);
  ui_->prompt_to_log_check_box->setChecked (prompt_to_log_);
  ui_->cbAutoLog->setChecked(autoLog_);
  ui_->cbContestingOnly->setChecked(contestingOnly_);
  update_logging_control_availability ();
  ui_->cbZZ00->setChecked(ZZ00_);
  ui_->cbLog4digitGrids->setChecked(log4digitGrids_);
  ui_->decodes_from_top_check_box->setChecked (decodes_from_top_);
  ui_->insert_blank_check_box->setChecked (insert_blank_);
  ui_->cb_detailed_blank_line->setChecked (detailed_blank_);
  ui_->DXCC_check_box->setChecked (DXCC_);
  ui_->ppfx_check_box->setChecked (ppfx_);
  ui_->show_country_names_check_box->setChecked (show_country_names_);
  update_DXCC_control_availability ();
  ui_->Map_Grid_to_State->setChecked(gridMap_);
  ui_->Map_All_Messages->setChecked(gridMapAll_);
  ui_->miles_check_box->setChecked (miles_);
  ui_->quick_call_check_box->setChecked (quick_call_);
  ui_->call_to_clipboard_check_box->setChecked (call_to_clipboard_);   // IC8TEM-Claude (4/12, da JTDX)
  ui_->disable_TX_on_73_check_box->setChecked (disable_TX_on_73_);
  ui_->force_call_1st_check_box->setChecked (force_call_1st_);
  ui_->alternate_bindings_check_box->setChecked (alternate_bindings_);
  ui_->tx_watchdog_spin_box->setValue (watchdog_);
  ui_->tune_watchdog_check_box->setChecked(tune_watchdog_);
  ui_->footswitch_enable_check_box->setChecked (footswitch_enabled_);
  ui_->footswitch_port_combo_box->setCurrentText (footswitch_port_);
  ui_->footswitch_pin_combo_box->setCurrentIndex (footswitch_pin_);
  update_footswitch_controls ();
  ui_->tune_watchdog_spin_box->setValue (tune_watchdog_time_);
  ui_->TX_messages_check_box->setChecked (TX_messages_);
  ui_->enable_VHF_features_check_box->setChecked(enable_VHF_features_);
  ui_->decode_at_52s_check_box->setChecked(decode_at_52s_);
  ui_->kHz_without_k_check_box->setChecked(kHz_without_k_);
  ui_->disable_button_coloring_check_box->setChecked(button_coloring_disabled_);
  ui_->enable_Wait_features_check_box->setChecked(Wait_features_enabled_);
  ui_->cb_showDistance->setChecked(showDistance_);
  ui_->cb_showAzimuth->setChecked(showAzimuth_);
  ui_->cb_Align->setChecked(align_);
  ui_->repeat_Tx_check_box->setChecked(repeat_Tx_);
  ui_->auto_astro_check_box->setChecked(auto_astro_);
  ui_->single_decode_check_box->setChecked(single_decode_);
  ui_->cbTwoPass->setChecked(twoPass_);
  ui_->cbSuperFox->setChecked(bSuperFox_);
  ui_->cbContestName->setChecked(Individual_Contest_Name_);
  ui_->cb_NCCC_Sprint->setChecked(NCCC_Sprint_);
  ui_->cbBlacklist->setChecked(Blacklisted_);
  ui_->cbWhitelist->setChecked(Whitelisted_);
  ui_->cbPass->setChecked(AlwaysPass_);
  ui_->cb_filters_for_Wait_and_Pounce_only->setChecked(filters_for_Wait_and_Pounce_only_);
  ui_->cb_filters_for_word2->setChecked(filters_for_word2_);
  ui_->cb_twoDays->setChecked(twoDays_);
  ui_->cbSpecialOpActivity->setChecked(bSpecialOp_);
  ui_->cbCloudlog->setChecked(bCloudLog_);
  ui_->cbEQSL->setChecked(send_to_eqsl_);
  ui_->leCloudlogApiUrl->setText(cloudLogApiUrl_);
  ui_->leCloudlogApiKey->setText(cloudLogApiKey_);
  ui_->cbCloudlogRadio->setChecked (cloudLogRadioEnabled_);
  ui_->leCloudlogRadioName->setText (cloudLogRadioName_);
  ui_->cbCloudlogStationProfile->clear ();
  if (cloudLogStationID_ > 0)
    {
      ui_->cbCloudlogStationProfile->addItem (QString::number (cloudLogStationID_), cloudLogStationID_);
    }
  on_cbCloudlog_toggled (ui_->cbCloudlog->isChecked ());
  on_cbEQSL_toggled (ui_->cbEQSL->isChecked ());
  ui_->special_op_activity_button_group->button (SelectedActivity_)->setChecked (true);
  ui_->cbx2ToneSpacing->setChecked(x2ToneSpacing_);
  ui_->cbx4ToneSpacing->setChecked(x4ToneSpacing_);
  ui_->type_2_msg_gen_combo_box->setCurrentIndex (type_2_msg_gen_);
  ui_->rig_combo_box->setCurrentText (rig_params_.rig_name);
  ui_->TX_mode_button_group->button (data_mode_)->setChecked (true);
  ui_->split_mode_button_group->button (rig_params_.split_mode)->setChecked (true);
  ui_->CAT_serial_baud_combo_box->setCurrentText (QString::number (rig_params_.baud));
  ui_->CAT_data_bits_button_group->button (rig_params_.data_bits)->setChecked (true);
  ui_->CAT_stop_bits_button_group->button (rig_params_.stop_bits)->setChecked (true);
  ui_->CAT_handshake_button_group->button (rig_params_.handshake)->setChecked (true);
  ui_->cbSortAlphabetically->setChecked(sortAlphabetically_);
  ui_->cbHideCARD->setChecked(hideCARD_);
  ui_->cbHideCARD->setEnabled(sortAlphabetically_);
  ui_->checkBoxAzElExtraLines->setChecked(AzElExtraLines_);
  ui_->checkBoxPwrBandTxMemory->setChecked(pwrBandTxMemory_);
  ui_->checkBoxPwrBandTuneMemory->setChecked(pwrBandTuneMemory_);
  if (rig_params_.force_dtr)
    {
      ui_->force_DTR_combo_box->setCurrentIndex (rig_params_.dtr_high ? 1 : 2);
    }
  else
    {
      ui_->force_DTR_combo_box->setCurrentIndex (0);
    }
  if (rig_params_.force_rts)
    {
      ui_->force_RTS_combo_box->setCurrentIndex (rig_params_.rts_high ? 1 : 2);
    }
  else
    {
      ui_->force_RTS_combo_box->setCurrentIndex (0);
    }
  ui_->TX_audio_source_button_group->button (rig_params_.audio_source)->setChecked (true);
  ui_->CAT_poll_interval_spin_box->setValue (rig_params_.poll_interval & 0x7fff);
  ui_->opCallEntry->setText (opCall_);
  ui_->udp_server_line_edit->setEnabled(false);
  ui_->udp_server_line_edit->setText (udp_server_name_);
  ui_->udp_server_line_edit->setEnabled(true);
  on_udp_server_line_edit_editingFinished ();
  ui_->udp_server_port_spin_box->setValue (udp_server_port_);
  load_network_interfaces (ui_->udp_interfaces_combo_box, udp_interface_names_);
  if (!udp_interface_names_.size ())
    {
      udp_interface_names_ = get_selected_network_interfaces (ui_->udp_interfaces_combo_box);
    }
  ui_->udp_TTL_spin_box->setValue (udp_TTL_);
  ui_->accept_udp_requests_check_box->setChecked (accept_udp_requests_);
  ui_->n1mm_server_name_line_edit->setText (n1mm_server_name_);
  update_udp_destination_error (ui_->n1mm_server_name_line_edit, ui_->n1mm_server_error_label);
  check_n1mm_address ();
  ui_->n1mm_server_port_spin_box->setValue (n1mm_server_port_);
  ui_->enable_n1mm_broadcast_check_box->setChecked (broadcast_to_n1mm_);
  ui_->udpWindowToFront->setChecked(udpWindowToFront_);
  ui_->udpWindowRestore->setChecked(udpWindowRestore_);
  ui_->udp_no_low_confidence_check_box->setChecked (udp_no_low_confidence_);   // IC8TEM-Claude (4/12, da JTDX)
  ui_->udp_cq_and_me_only_check_box->setChecked (udp_cq_and_me_only_);
  ui_->udp_id_wsjtx_check_box->setChecked (udp_id_wsjtx_);   // IC8TEM-Claude (11/12, IW1DQS, EasyLog)
  ui_->calibration_intercept_spin_box->setValue (calibration_.intercept);
  ui_->calibration_slope_ppm_spin_box->setValue (calibration_.slope_ppm);
  ui_->rbLowSidelobes->setChecked(bLowSidelobes_);
  if(!bLowSidelobes_) ui_->rbMaxSensitivity->setChecked(true);

  if (rig_params_.ptt_port.isEmpty ())
    {
      if (ui_->PTT_port_combo_box->count ())
        {
          ui_->PTT_port_combo_box->setCurrentText (ui_->PTT_port_combo_box->itemText (0));
        }
    }
  else
    {
      ui_->PTT_port_combo_box->setCurrentText (rig_params_.ptt_port);
    }

  ui_->region_combo_box->setCurrentIndex (
    ui_->region_combo_box->findData (QVariant::fromValue (region_), Qt::EditRole));

  next_macros_.setStringList (macros_.stringList ());
  next_frequencies_.frequency_list (frequencies_.frequency_list ());
  if (suggestion_notice_state_.acknowledge_present_catalog (
        FrequencyList_v2_101::default_items (), frequencies_.frequency_list ()))
    persist_seen_suggestions ();
  refresh_suggestion_notice ();
  next_stations_.station_list (stations_.station_list ());

  next_decode_highlighing_model_.items (decode_highlighing_model_.items ());
  next_general_items_ = decode_highlighing_model_.items ();
  next_group_items_ = group_items_;
  editing_group_.clear ();
  if (notify_page_) notify_page_->load ();
  if (extras_page_) extras_page_->load ();             // voci 230-237
  if (nbm_more_) nbm_more_->load ();                   // voce 526
  if (settings_search_) settings_search_->invalidate ();   // voce 233: caselle mostrate/nascoste cambiate
  if (qo100_page_) qo100_page_->load ();
  if (cpu_load_page_) cpu_load_page_->load ();         // voce 531: stato vero dei posti originali (dopo il QO-100: NB-smart)
  if (log_current_call_) log_current_call_->setChecked (settings_->value ("NBM/LogUseCurrentCall", false).toBool ());
  if (log_filter_from_) log_filter_from_->setText (settings_->value ("NBM/LogFilterFrom").toString ());
  {
    auto const choice = nbm::bandChoice (*settings_);   // voce 656: la stessa regola delle pillole, QO-100 compresa
    for (auto * cb : nbm_band_shown_) cb->setChecked (nbm::bandWanted (cb->property ("nbmBand").toString (), choice));
  }
  if (group_combo_) group_combo_->setCurrentIndex (0);
  if (group_separate_) {QSignalBlocker b {group_separate_}; group_separate_->setChecked (false); group_separate_->setEnabled (false);}
  ui_->highlighting_list_view->setEnabled (true);
  ui_->highlight_by_mode_check_box->setChecked (highlight_by_mode_);
  ui_->best_sp_new_dxcc_check_box->setChecked (best_sp_new_dxcc_);
  ui_->best_sp_new_call_on_band_check_box->setChecked (best_sp_new_call_on_band_);
  next_adif_log_file_ = adif_log_file_;
  next_supplemental_history_files_ = supplemental_history_files_;
  next_supplemental_history_folders_ = supplemental_history_folders_;
  next_other_adif_path_ = settings_->value (nbm::otheradif::pathKey ()).toString ();   // voce 560
  // voce 805 (senza passare da self_: qui la finestra puo' essere ancora in costruzione)
  next_other_append_ = !nbm::otheradif::appendTarget (nbm::otheradif::state (supplemental_history_files_, next_other_adif_path_),
                                                      settings_->value (nbm::otheradif::appendKey ()).toStringList (),
                                                      Radio::base_callsign (my_callsign_)).isEmpty ();
  other_append_touched_ = false;
  nbm_other_adif_show ();
  ui_->only_fields_check_box->setChecked (highlight_only_fields_);
  ui_->include_WAE_check_box->setChecked (include_WAE_entities_);
  ui_->highlight_73_check_box->setChecked (highlight_73_);
  ui_->highlight_orange_check_box->setChecked (highlight_orange_);
  ui_->highlight_blue_check_box->setChecked (highlight_blue_);
  ui_->alternate_erase_button_check_box->setChecked (alternate_erase_button_);
  ui_->LotW_days_since_upload_spin_box->setValue (LotW_days_since_upload_);
  if (nbm_autoseq_repeats_) nbm_autoseq_repeats_->setValue (qBound (0, settings_->value ("NBM/AutoSeqRepeats", 4).toInt (), 20));
  if (nbm_autoseq_repeats_cq_)
    {
      nbm_autoseq_repeats_cq_->setChecked (settings_->value ("NBM/AutoSeqRepeatsCq", false).toBool ());
      nbm_autoseq_repeats_cq_->setEnabled (!nbm_autoseq_repeats_ || nbm_autoseq_repeats_->value () > 0);
    }
  if (nbm_ms_giveup_) nbm_ms_giveup_->setValue (qBound (0, settings_->value ("NBM/MsGiveUpMin", 10).toInt (), 60));
  if (nbm_swr_limit_) nbm_swr_limit_->setValue (qBound (120u, settings_->value ("NBM/SwrLimit", 250).toUInt (), 500u) / 100.);   // voce 184
  if (nbm_swr_hold_) nbm_swr_hold_->setValue (qBound (0, settings_->value ("NBM/SwrHoldS", 2).toInt (), 10));
  if (nbm_tci_params_) nbm_tci_params_->setParams (nbm::tcirelay::loadParams (*settings_));   // voce 525 e seguito
  if (nbm_swr_limit_) {bool const on = ui_->check_SWR_check_box->isEnabled () && ui_->check_SWR_check_box->isChecked (); nbm_swr_limit_->setEnabled (on); nbm_swr_hold_->setEnabled (on);}
  if (nbm_fsk441_n_) nbm_fsk441_n_->setChecked (settings_->value ("NBM/Fsk441MotoreN", true).toBool ());
  if (nbm_dx_not_decoded_) nbm_dx_not_decoded_->setValue (qBound (0, settings_->value ("NBM/DxNotDecodedPeriods", 0).toInt (), 20));
  if (nbm_dx_not_decoded_wait_)
    {
      nbm_dx_not_decoded_wait_->setChecked (settings_->value ("NBM/DxNotDecodedWait", false).toBool ());
      nbm_dx_not_decoded_wait_->setEnabled (!nbm_dx_not_decoded_ || nbm_dx_not_decoded_->value () > 0);
    }
  // IC8TEM-Claude (11/12, revisione 1.9.0): spenta di serie per la prima release ufficiale (con un DX a slot multipli la
  // TX restava in pausa); chi la vuole la accende qui
  if (nbm_hold_dx_busy_) nbm_hold_dx_busy_->setChecked (settings_->value ("NBM/HoldWhenDxBusy", false).toBool ());
  if (nbm_ft4_reply_late_) nbm_ft4_reply_late_->setChecked (settings_->value ("NBM/Ft4ReplyLate", false).toBool ());   // voce 747
  if (nbm_tx_on_dx_freq_) nbm_tx_on_dx_freq_->setChecked (settings_->value ("NBM/AllowTxOnDxFreq", true).toBool ());   // voce 482
  if (nbm_strict_directed_cq_) nbm_strict_directed_cq_->setChecked (settings_->value ("NBM/StrictDirectedCq", true).toBool ());
  if (nbm_screen_size_) nbm_screen_size_->setCurrentIndex (qBound (0, settings_->value ("NBM/ScreenSize", 0).toInt (), 2));
  if (nbm_exp_jtty_) nbm_exp_jtty_->setChecked (settings_->value (nbm::expmodes::settingsKey ("JTTY"), false).toBool ());   // voce 544
  if (lotw_since_on_)
    {
      auto const d = settings_->value ("NBM/LotwSince").toDate ();
      if (d.isValid ()) lotw_since_date_->setDate (d);
      lotw_since_on_->setChecked (settings_->value ("NBM/LotwSinceOn", false).toBool ());
      auto const until = settings_->value ("NBM/LotwUntil").toDate ();   // voce 827
      if (until.isValid ()) lotw_until_date_->setDate (until);
      lotw_until_on_->setChecked (settings_->value ("NBM/LotwUntilOn", false).toBool ());
      nbm_lotw_enable ();
    }
  ui_->cbHighlightDXcall->setChecked(highlight_DXcall_);
  ui_->cbClearDXcall->setChecked(clear_DXcall_);
  ui_->cbHighlightDXgrid->setChecked(highlight_DXgrid_);
  ui_->cbHighlightDXcall->hide ();   // voce 502: evidenza rossa/blu del DX tolta in ogni vista
  ui_->cbHighlightDXgrid->hide ();
  ui_->cbClearDXgrid->setChecked(clear_DXgrid_);
  ui_->cbClearDxOnExit->setChecked (clear_dx_on_exit_);   // IC8TEM-Claude (4/12, da JTDX)
  if (tci_agc_check_box_) tci_agc_check_box_->setChecked (tci_auto_agc_);   // voce 91
  if (tci_tx_buffer_spin_)   // voce 254
    {
      nbm::tciopt::txBufferMs = qBound (0, settings_->value ("NBM/TciTxBufferMs", 0).toInt (), 500);
      tci_tx_buffer_spin_->setValue (nbm::tciopt::txBufferMs);
    }
  if (tci_audio12k_check_)   // audio TCI a 12000 Hz (JTDX rc8)
    {
      nbm::tciopt::audio12k = settings_->value ("NBM/TciAudio12k", false).toBool ();
      tci_audio12k_check_->setChecked (nbm::tciopt::audio12k);
      // SDR forse lasciato a 12000 da una sessione chiusa male; con l'opzione accesa lo si segna subito (se NBMODES si
      // chiude male dopo aver chiesto 12000, al prossimo avvio a opzione spenta si manda 48000)
      // revisione 2: una volta sola per sessione (initialize_models gira anche a ogni apertura/Annulla delle
      // Impostazioni), prima del thread della radio: niente riarmo del segno e niente gara con rateOnStop
      if (nbm::tciopt::loadSentOnce (tci_sent12k_loaded_, nbm::tciopt::sent12k, nbm::tciopt::audio12k,
                                     settings_->value ("NBM/TciAudio12kSent", false).toBool ()))
        settings_->setValue ("NBM/TciAudio12kSent", nbm::tciopt::sent12k.load ());
    }
  ui_->cbEraseBandActivity->setChecked(erase_BandActivity_);
  ui_->cbRxToTxAfterQSO->setChecked(set_RXtoTX_);
  ui_->cbCQ->setChecked(alert_CQ_);
  ui_->cbMyCall->setChecked(alert_MyCall_);
  ui_->cbDXCC->setChecked(alert_DXCC_);
  ui_->cbDXCCOB->setChecked(alert_DXCCOB_);
  ui_->cbGrid->setChecked(alert_Grid_);
  ui_->cbGridOB->setChecked(alert_GridOB_);
  ui_->cbContinent->setChecked(alert_Continent_);
  ui_->cbContinentOB->setChecked(alert_ContinentOB_);
  ui_->cbCQZ->setChecked(alert_CQZ_);
  ui_->cbCQZOB->setChecked(alert_CQZOB_);
  ui_->cbITUZ->setChecked(alert_ITUZ_);
  ui_->cbITUZOB->setChecked(alert_ITUZOB_);
  ui_->cbDXcall->setChecked(alert_DXcall_);
  ui_->cbWanted->setChecked(alert_Wanted_);
  ui_->cbQSYmessage->setChecked(alert_QSYmessage_);
  ui_->pbAlerts->setChecked(alert_Enabled_);

  ui_->pbTestCloudlog->setStyleSheet ("QPushButton {background-color: none;}");

  check_visibility ();

  normalize_rig_selections (true);
  initializing_models_ = false;
  set_rig_invariants ();
  check_cat_address ();   // voce 105
}

void Configuration::impl::done (int r)
{
  stop_test_ptt ();
  // do this here since window is still on screen at this point
  SettingsGroup g {settings_, "Configuration"};
  settings_->setValue ("window/geometry", saveGeometry ());
  handle_leavingSettings();

  QDialog::done (r);
}

void Configuration::impl::own_cloudlog_account ()   // voce 650: con il gruppo «Configuration» aperto
{
  QSettings all {settings_->fileName (), QSettings::IniFormat};
  auto const account = nbm::fullprof::ownSecretAccount (all, QStringLiteral ("Configuration/CloudLogKeyAccount"), QStringLiteral ("wavelog-api-key"));
  if (account == cloudLogKeyAccount_) return;
  cloudLogKeyAccount_ = account;
  settings_->setValue ("CloudLogKeyAccount", account);
}

void Configuration::impl::read_settings ()
{
  SettingsGroup g {settings_, "Configuration"};
  LOG_INFO(QString{"Configuration Settings (%1)"}.arg(settings_->fileName()));

  use_default_geometry_ = !settings_->contains ("window/geometry");
  if (!use_default_geometry_)
    {
      restoreGeometry (settings_->value ("window/geometry").toByteArray ());
    }

  my_callsign_ = settings_->value ("MyCall", QString {}).toString ();
  my_grid_ = settings_->value ("MyGrid", QString {}).toString ();
  have_home_coordinates_ = settings_->contains ("HomeLatitude") && settings_->contains ("HomeLongitude");
  if (have_home_coordinates_)
    {
      home_latitude_ = settings_->value ("HomeLatitude").toDouble ();
      home_longitude_ = settings_->value ("HomeLongitude").toDouble ();
      have_home_coordinates_ = home_latitude_ >= -90. && home_latitude_ <= 90.
        && home_longitude_ >= -180. && home_longitude_ <= 180.;
    }
  FD_exchange_ = settings_->value ("Field_Day_Exchange",QString {}).toString ();
  RTTY_exchange_ = settings_->value ("RTTY_Exchange",QString {}).toString ();
  Contest_Name_ = settings_->value ("Contest_Name",QString {}).toString ();
  ui_->Field_Day_Exchange->setText(FD_exchange_);
  ui_->RTTY_Exchange->setText(RTTY_exchange_);
  ui_->Contest_Name->setText(Contest_Name_);

  Blacklist1_ = settings_->value ("Blacklist1",QString {}).toString ();
  Blacklist2_ = settings_->value ("Blacklist2",QString {}).toString ();
  Blacklist3_ = settings_->value ("Blacklist3",QString {}).toString ();
  Blacklist4_ = settings_->value ("Blacklist4",QString {}).toString ();
  Blacklist5_ = settings_->value ("Blacklist5",QString {}).toString ();
  Blacklist6_ = settings_->value ("Blacklist6",QString {}).toString ();
  Blacklist7_ = settings_->value ("Blacklist7",QString {}).toString ();
  Blacklist8_ = settings_->value ("Blacklist8",QString {}).toString ();
  Blacklist9_ = settings_->value ("Blacklist9",QString {}).toString ();
  Blacklist10_ = settings_->value ("Blacklist10",QString {}).toString ();
  Blacklist11_ = settings_->value ("Blacklist11",QString {}).toString ();
  Blacklist12_ = settings_->value ("Blacklist12",QString {}).toString ();
  Whitelist1_ = settings_->value ("Whitelist1",QString {}).toString ();
  Whitelist2_ = settings_->value ("Whitelist2",QString {}).toString ();
  Whitelist3_ = settings_->value ("Whitelist3",QString {}).toString ();
  Whitelist4_ = settings_->value ("Whitelist4",QString {}).toString ();
  Whitelist5_ = settings_->value ("Whitelist5",QString {}).toString ();
  Whitelist6_ = settings_->value ("Whitelist6",QString {}).toString ();
  Whitelist7_ = settings_->value ("Whitelist7",QString {}).toString ();
  Whitelist8_ = settings_->value ("Whitelist8",QString {}).toString ();
  Whitelist9_ = settings_->value ("Whitelist9",QString {}).toString ();
  Whitelist10_ = settings_->value ("Whitelist10",QString {}).toString ();
  Whitelist11_ = settings_->value ("Whitelist11",QString {}).toString ();
  Whitelist12_ = settings_->value ("Whitelist12",QString {}).toString ();
  Pass1_ = settings_->value ("Pass1",QString {}).toString ();
  Pass2_ = settings_->value ("Pass2",QString {}).toString ();
  Pass3_ = settings_->value ("Pass3",QString {}).toString ();
  Pass4_ = settings_->value ("Pass4",QString {}).toString ();
  Pass5_ = settings_->value ("Pass5",QString {}).toString ();
  Pass6_ = settings_->value ("Pass6",QString {}).toString ();
  Pass7_ = settings_->value ("Pass7",QString {}).toString ();
  Pass8_ = settings_->value ("Pass8",QString {}).toString ();
  Pass9_ = settings_->value ("Pass9",QString {}).toString ();
  Pass10_ = settings_->value ("Pass10",QString {}).toString ();
  Pass11_ = settings_->value ("Pass11",QString {}).toString ();
  Pass12_ = settings_->value ("Pass12",QString {}).toString ();
  Territory1_ = settings_->value ("Territory1",QString {}).toString ();
  Territory2_ = settings_->value ("Territory2",QString {}).toString ();
  Territory3_ = settings_->value ("Territory3",QString {}).toString ();
  Territory4_ = settings_->value ("Territory4",QString {}).toString ();
  highlight_orange_callsigns_ = settings_->value ("HighlightOrangeCallsigns",QString {}).toString ();
  highlight_blue_callsigns_ = settings_->value ("HighlightBlueCallsigns",QString {}).toString ();
  hamlib_backed_up_ = settings_->value ("HamlibBackedUp",QString {}).toString ();
  ui_->Blacklist1->setText(Blacklist1_);
  ui_->Blacklist2->setText(Blacklist2_);
  ui_->Blacklist3->setText(Blacklist3_);
  ui_->Blacklist4->setText(Blacklist4_);
  ui_->Blacklist5->setText(Blacklist5_);
  ui_->Blacklist6->setText(Blacklist6_);
  ui_->Blacklist7->setText(Blacklist7_);
  ui_->Blacklist8->setText(Blacklist8_);
  ui_->Blacklist9->setText(Blacklist9_);
  ui_->Blacklist10->setText(Blacklist10_);
  ui_->Blacklist11->setText(Blacklist11_);
  ui_->Blacklist12->setText(Blacklist12_);
  ui_->Whitelist1->setText(Whitelist1_);
  ui_->Whitelist2->setText(Whitelist2_);
  ui_->Whitelist3->setText(Whitelist3_);
  ui_->Whitelist4->setText(Whitelist4_);
  ui_->Whitelist5->setText(Whitelist5_);
  ui_->Whitelist6->setText(Whitelist6_);
  ui_->Whitelist7->setText(Whitelist7_);
  ui_->Whitelist8->setText(Whitelist8_);
  ui_->Whitelist9->setText(Whitelist9_);
  ui_->Whitelist10->setText(Whitelist10_);
  ui_->Whitelist11->setText(Whitelist11_);
  ui_->Whitelist12->setText(Whitelist12_);
  ui_->Pass1->setText(Pass1_);
  ui_->Pass2->setText(Pass2_);
  ui_->Pass3->setText(Pass3_);
  ui_->Pass4->setText(Pass4_);
  ui_->Pass5->setText(Pass5_);
  ui_->Pass6->setText(Pass6_);
  ui_->Pass7->setText(Pass7_);
  ui_->Pass8->setText(Pass8_);
  ui_->Pass9->setText(Pass9_);
  ui_->Pass10->setText(Pass10_);
  ui_->Pass11->setText(Pass11_);
  ui_->Pass12->setText(Pass12_);
  ui_->Territory1->setText(Territory1_);
  ui_->Territory2->setText(Territory2_);
  ui_->Territory3->setText(Territory3_);
  ui_->Territory4->setText(Territory4_);
  ui_->highlight_orange_callsigns->setText(highlight_orange_callsigns_);
  ui_->highlight_blue_callsigns->setText(highlight_blue_callsigns_);
  PWR_and_SWR_ = settings_->value ("PWRandSWR", false).toBool ();
  rig_power_on_ = settings_->value ("RigPower", false).toBool ();        // voce 413, chiavi di JTDX
  rig_power_off_ = settings_->value ("RigPower_off", false).toBool ();
  check_SWR_ = settings_->value ("CheckSWR", false).toBool ();

  OTPinterval_ = settings_->value ("OTPinterval", 1).toUInt ();
  OTPUrl_ = settings_->value ("OTPUrl", FoxVerifier::default_url()).toString ();
  OTPSeed_ = settings_->value ("OTPSeed", QString {}).toString ();
  OTPEnabled_ = settings_->value ("OTPEnabled", false).toBool ();
  ShowOTP_ = settings_->value ("ShowOTP", false).toBool ();

  ui_->sbOTPinterval->setValue(OTPinterval_);
  ui_->OTPUrl->setText(OTPUrl_);
  ui_->OTPSeed->setText(OTPSeed_);
  ui_->cbOTP->setChecked(OTPEnabled_);
  ui_->cbShowOTP->setChecked(ShowOTP_);

  // IC8TEM-Claude (5/12, schermi piccoli): sotto 1600x900, se l'operatore non ha scelto un carattere,
  // quello di serie e' MS Shell Dlg 2 a 8 punti (NBM_SMALL_SCREEN=1/0 per le prove)
  // IC8TEM-Claude (12/12, IC8TEM: «con schermi di risoluzione piccola consiglia di base ms shell dlg 10», dopo la schermata
  // di IZ7NLJ a 1280x1024 con Arial 10): di serie MS Shell Dlg 2 a 10 punti (a 8 si leggeva poco)
  QString defaultFont = QGuiApplication::font ().toString ();
  {
    if (nbm::isSmallScreen ()) defaultFont = QFont {QStringLiteral ("MS Shell Dlg 2"), 10}.toString ();
  }
  // IC8TEM-Claude (22/12, voce 554, IW1ACL): anche quello gia' salvato; fuori da Windows non esiste (nbm::portableUiFont)
  bool const fontRead = next_font_.fromString (settings_->value ("Font", defaultFont).toString ());
  if (fontRead) next_font_ = nbm::portableUiFont (next_font_);
  if (fontRead && next_font_ != font_)
    {
      font_ = next_font_;
      Q_EMIT self_->text_font_changed (font_);
    }
  else
    {
      next_font_ = font_;
    }
  // IC8TEM-Claude (12/12, revisione delle unioni 1.10.0): con FreeType (B1, ora di serie) la famiglia
  // "Courier" non viene piu' cambiata in "Courier New" come faceva il motore GDI di Qt (fontDefToLOGFONT),
  // e finisce sul font a punti COURE.FON (niente antialias, misure fisse). Facciamo a mano la stessa
  // sostituzione di GDI, anche per i .ini gia' salvati con "Courier,10,...", ma non se si chiede PreferBitmap.
  bool decoded_font_ok = next_decoded_text_font_.fromString (settings_->value ("DecodedTextFont", "Courier New, 10").toString ());
  if (decoded_font_ok && next_decoded_text_font_.family () == QLatin1String ("Courier")
      && !(next_decoded_text_font_.styleStrategy () & QFont::PreferBitmap))
    {
      next_decoded_text_font_.setFamily (QStringLiteral ("Courier New"));
    }
  if (decoded_font_ok
      && next_decoded_text_font_ != decoded_text_font_)
    {
      decoded_text_font_ = next_decoded_text_font_;
      next_decode_highlighing_model_.set_font (decoded_text_font_);
      ui_->highlighting_list_view->reset ();
      Q_EMIT self_->decoded_text_font_changed (decoded_text_font_);
    }
  else
    {
      next_decoded_text_font_ = decoded_text_font_;
    }

  id_interval_ = settings_->value ("IDint", 0).toInt ();
  align_steps_ = settings_->value ("AlignSteps", 2).toInt ();
  align_steps2_ = settings_->value ("AlignSteps2", 0).toInt ();
  ntrials_ = settings_->value ("nTrials", 6).toInt ();
  volume_ = settings_->value ("volume", 0).toInt ();
  txDelay_ = settings_->value ("TxDelay",0.2).toDouble();
  aggressive_ = settings_->value ("Aggressive", 4).toInt ();
  RxBandwidth_ = settings_->value ("RxBandwidth", 2500).toInt ();
  save_directory_.setPath (settings_->value ("SaveDir", default_save_directory_.absolutePath ()).toString ());
  azel_directory_.setPath (settings_->value ("AzElDir", default_azel_directory_.absolutePath ()).toString ());

  tci_audio_ = settings_->value ("TCIAudio", false).toBool ();
  // NBMODES: RX and TX TCI audio are chosen separately (as in MSHV); the old single switch covered both.
  tci_tx_audio_ = settings_->value ("TCIAudioTX", tci_audio_).toBool ();

  type_2_msg_gen_ = settings_->value ("Type2MsgGen", QVariant::fromValue (Configuration::type_2_msg_3_full)).value<Configuration::Type2MsgGen> ();

  monitor_off_at_startup_ = settings_->value ("MonitorOFF", false).toBool ();
  rig_range_override_ = settings_->value ("RigRangeOverride", false).toBool ();
  monitor_last_used_ = settings_->value ("MonitorLastUsed", false).toBool ();
  spot_to_psk_reporter_ = settings_->value ("PSKReporter", false).toBool ();
  psk_reporter_tcpip_ = settings_->value ("PSKReporterTCPIP", false).toBool ();
  livecq_upload_ = settings_->value ("LiveCQN6NU", false).toBool ();
  eqsl_username_ = settings_->value ("EQSLUser", "").toString ();
  eqsl_passwd_ = settings_->value ("EQSLPasswd", "").toString ();
  eqsl_nickname_ = settings_->value ("EQSLNick", "").toString ();
  send_to_eqsl_ = settings_->value ("EQSLSend", false).toBool ();
  id_after_73_ = settings_->value ("After73", false).toBool ();
  tx_frequency_corrections_allowed_ = settings_->value ("TxQSYAllowed", false).toBool ();
  progressBar_red_ = settings_->value ("ProgressBarRed", true).toBool ();
  use_dynamic_grid_ = settings_->value ("AutoGrid", false).toBool ();

  macros_.setStringList (settings_->value ("Macros", QStringList {"TNX 73 GL"}).toStringList ());

  region_ = settings_->value ("Region", QVariant::fromValue (IARURegions::ALL)).value<IARURegions::Region> ();

  LOG_INFO(QString{"Reading frequencies"});

  if (settings_->contains ("FrequenciesForRegionModes_v2"))
    {
      LOG_INFO(QString{"read_settings found FrequenciesForRegionModes_v2"});
      if (settings_->contains ("FrequenciesForRegionModes"))
        {
          LOG_INFO(QString{"read_settings ALSO found FrequenciesForRegionModes"});
        }

      auto const& v = settings_->value ("FrequenciesForRegionModes_v2");
      if (v.isValid ())
        {
          frequencies_.frequency_list (v.value<FrequencyList_v2_101::FrequencyItems> ());
        }
      else
        {
          frequencies_.reset_to_defaults ();
        }
    }
  else
    {
      LOG_INFO(QString{"read_settings looking for FrequenciesForRegionModes"});
      if (settings_->contains ("FrequenciesForRegionModes")) // has the old ones.
        {
          LOG_INFO(QString{"found FrequenciesForRegionModes"});
          auto const& v = settings_->value("FrequenciesForRegionModes");
          LOG_INFO(QString{"v is %1"}.arg(v.typeName()));
          if (v.isValid())
            {
              LOG_INFO(QString{"read_settings found VALID FrequenciesForRegionModes"});
              FrequencyList_v2_101::FrequencyItems list;
              FrequencyList_v2::FrequencyItems v100 = v.value<FrequencyList_v2::FrequencyItems>();
              LOG_INFO(QString{"read_settings read %1 old_format items from FrequenciesForRegionModes"}.arg(v100.size()));

              Q_FOREACH (auto const& item, v100)
              {
                list << FrequencyList_v2_101::Item{item.frequency_, item.mode_, item.region_, QString(), QString(), QDateTime(),
                                               QDateTime(), false};
              }
              LOG_INFO(QString{"converted %1 items to FrequenciesForRegionModes_v2"}.arg(list.size()));

              frequencies_.frequency_list(list);
            }
            else
            {
              LOG_INFO(QString{"read_settings INVALID FrequenciesForRegionModes"});
              frequencies_.reset_to_defaults();
            }
        }
      else
        {
          frequencies_.reset_to_defaults();
        }
    }

  // NBMODES (1/12): 8 m (40 MHz) e 4 m (70 MHz) nell'elenco delle frequenze, una volta sola anche sugli elenchi gia' salvati
  if (!settings_->value ("NbmBands40_70", false).toBool ())
    {
      FrequencyList_v2_101::FrequencyItems add;
      for (auto const& item : FrequencyList_v2_101::default_items ())
        if ((item.frequency_ >= 40000000u && item.frequency_ < 41000000u) || (item.frequency_ >= 70000000u && item.frequency_ < 71000000u))
          add << item;
      frequencies_.frequency_list_merge (add);
      settings_->setValue ("NbmBands40_70", true);
      LOG_INFO ("Frequenze: aggiunte " << add.size () << " voci degli 8 m (40 MHz) e dei 4 m (70 MHz)");
    }
  // IC8TEM-Claude (20/12, voce 544): JTTY riacceso. Gli elenchi salvati dal 1/12 in poi non hanno le sue frequenze
  // (le toglieva nbmRemovedMode): si aggiungono una volta sola quelle di serie, uguali a WSJT-X 3.3.0-beta13
  // (14,090 MHz e le altre bande)
  if (!settings_->value ("NbmJttyFreqs", false).toBool ())
    {
      FrequencyList_v2_101::FrequencyItems add;
      for (auto const& item : FrequencyList_v2_101::default_items ())
        if (item.mode_ == Modes::JTTY) add << item;
      frequencies_.frequency_list_merge (add);
      settings_->setValue ("NbmJttyFreqs", true);
      LOG_INFO ("Frequenze: aggiunte " << add.size () << " voci JTTY");
    }
  // IC8TEM-Claude (22/12, voce 660): la riga di RS-44 una volta sola anche negli elenchi gia' salvati
  if (!settings_->value ("NbmRs44Freq", false).toBool ())
    {
      FrequencyList_v2_101::FrequencyItems add;
      for (auto const& item : FrequencyList_v2_101::default_items ())
        if (bands_.findListed (item.frequency_) == QLatin1String {"RS-44"}) add << item;
      frequencies_.frequency_list_merge (add);
      settings_->setValue ("NbmRs44Freq", true);
      LOG_INFO ("Frequenze: aggiunta la riga di RS-44");
    }

  stations_.station_list (settings_->value ("stations").value<StationList::Stations> ());
  stations_.set_tx_offsets (settings_->value ("stationsTxOffset").toMap ());   // NBMODES (R5)

  auto highlight_items = settings_->value ("DecodeHighlighting", QVariant::fromValue (DecodeHighlightingModel::default_items ())).value<DecodeHighlightingModel::HighlightItems> ();
  if (!highlight_items.size ()) highlight_items = DecodeHighlightingModel::default_items ();
  highlight_items = DecodeHighlightingModel::complete_items (highlight_items);
  group_items_.clear ();   // NBMODES: colori per gruppo di bande tolti (30/11 notte); le chiavi vecchie si cancellano al salvataggio
  nbm_rebuild_group_models ();
  decode_highlighing_model_.items (highlight_items);
  auto selection_setting = [&] (char const * key, DecodeHighlightingModel::Highlight type) {
    if (!settings_->contains (key))
      {
        auto const enabled = !settings_->contains ("DecodeHighlighting") || std::any_of (
          highlight_items.cbegin (), highlight_items.cend (), [type] (auto const& item) {
            return item.type_ == type && item.enabled_;
          });
        settings_->setValue (key, enabled);
      }
    return settings_->value (key).toBool ();
  };
  best_sp_new_dxcc_ = selection_setting ("BestSPNewDXCC", DecodeHighlightingModel::Highlight::DXCC);
  best_sp_new_call_on_band_ = selection_setting ("BestSPNewCallOnBand", DecodeHighlightingModel::Highlight::CallBand);
  highlight_by_mode_ = settings_->value("HighlightByMode", false).toBool ();
  adif_log_file_ = settings_->value ("AdifLogFile").toString ().trimmed ();
  if (!adif_log_file_.isEmpty ())
    adif_log_file_ = QDir::cleanPath (writeable_data_dir_.absoluteFilePath (adif_log_file_));
  supplemental_history_files_ = WorkedBefore::normalize_history_files (
    settings_->value ("SupplementalHistoryFiles").toStringList (),
    adif_log_path (adif_log_file_));
  supplemental_history_folders_.clear ();
  auto const history_folder_count = settings_->beginReadArray ("SupplementalHistoryFolders");
  for (int index = 0; index < history_folder_count; ++index)
    {
      settings_->setArrayIndex (index);
      supplemental_history_folders_.append ({settings_->value ("Path").toString (),
                                             settings_->value ("IncludeSubfolders", false).toBool ()});
    }
  settings_->endArray ();
  supplemental_history_folders_ = WorkedBefore::normalize_history_folders (supplemental_history_folders_);
  highlight_only_fields_ = settings_->value("OnlyFieldsSought", false).toBool ();
  include_WAE_entities_ = settings_->value("IncludeWAEEntities", false).toBool ();
  highlight_73_ = settings_->value("Highlight73", true).toBool ();
  highlight_orange_ = settings_->value("HighlightOrange", false).toBool ();
  highlight_blue_ = settings_->value("HighlightBlue", false).toBool ();
  alternate_erase_button_ = settings_->value("AlternateEraseButtonBehavior", true).toBool ();
  show_country_names_ = settings_->value("AlwaysShowCountryNames", false).toBool ();
  LotW_days_since_upload_ = settings_->value ("LotWDaysSinceLastUpload", 365).toInt ();

  log_as_RTTY_ = settings_->value ("toRTTY", false).toBool ();
  report_in_comments_ = settings_->value("dBtoComments", false).toBool ();
  // IC8TEM-Claude (4/12, da JTDX): chiave come le altre NBM/
  distance_in_comments_ = settings_->value ("NBM/DistanceToComments", false).toBool ();
  log_dial_frequency_ = settings_->value ("NBM/LogDialFrequency", false).toBool ();   // voce 553, spenta di serie
  specOp_in_comments_ = settings_->value("specOptoComments", false).toBool ();
  rig_params_.rig_name = settings_->value ("Rig", TransceiverFactory::basic_transceiver_name_).toString ();
  rig_is_dummy_ = TransceiverFactory::basic_transceiver_name_ == rig_params_.rig_name;
  rig_params_.tci_port = settings_->value ("CATTCIPort","").toString ();
  // NBMODES-IC8TEM: nomi nuovi delle radio TCI e un indirizzo per ciascuna
  if (rig_params_.rig_name == "TCI Client RX1") rig_params_.rig_name = "TCI-client1";
  if (rig_params_.rig_name == "TCI Client RX2") rig_params_.rig_name = "TCI-client2";
  // IC8TEM-Claude (11/12, voce 41): un nome di JTDX, di un Hamlib vecchio o di MSHV che nell'elenco ha un
  // altro nome va sulla voce giusta (prima restava «None» nella tendina). Un nome che c'e' gia' non cambia.
  {
    auto const resolved = nbm::rigs::resolve (rig_params_.rig_name, transceiver_factory_.supported_transceivers ().keys ());
    if (!resolved.isEmpty () && resolved != rig_params_.rig_name)
      {
        LOG_INFO ("Radio: \"" << rig_params_.rig_name.toStdString () << "\" letta come \"" << resolved.toStdString () << "\" (voce 41)");
        rig_params_.rig_name = resolved;
        rig_is_dummy_ = TransceiverFactory::basic_transceiver_name_ == rig_params_.rig_name;
      }
  }
  is_tci_ = nbm_is_tci_rig (rig_params_.rig_name);
  tci_ports_[0] = settings_->value ("CATTCIPort1", rig_params_.tci_port).toString ();
  tci_ports_[1] = settings_->value ("CATTCIPort2", rig_params_.tci_port).toString ();
  if (rig_params_.rig_name.startsWith ("TCI-client")) rig_params_.tci_port = tci_ports_[tci_client_index (rig_params_.rig_name)];
  rig_params_.network_port = settings_->value ("CATNetworkPort").toString ();
  rig_params_.usb_port = settings_->value ("CATUSBPort").toString ();
  if (icomlan_box_) icomlan_box_->load (settings_, rig_params_.rig_name, rig_params_.network_port);   // voce 68
  rig_params_.serial_port = settings_->value ("CATSerialPort").toString ();
  rig_params_.baud = settings_->value ("CATSerialRate", 4800).toInt ();
  rig_params_.data_bits = settings_->value ("CATDataBits", QVariant::fromValue (TransceiverFactory::default_data_bits)).value<TransceiverFactory::DataBits> ();
  rig_params_.stop_bits = settings_->value ("CATStopBits", QVariant::fromValue (TransceiverFactory::default_stop_bits)).value<TransceiverFactory::StopBits> ();
  rig_params_.handshake = settings_->value ("CATHandshake", QVariant::fromValue (TransceiverFactory::handshake_default)).value<TransceiverFactory::Handshake> ();
  rig_params_.force_dtr = settings_->value ("CATForceDTR", false).toBool ();
  rig_params_.dtr_high = settings_->value ("DTR", false).toBool ();
  rig_params_.force_rts = settings_->value ("CATForceRTS", false).toBool ();
  rig_params_.rts_high = settings_->value ("RTS", false).toBool ();
  rig_params_.ptt_type = settings_->value ("PTTMethod", QVariant::fromValue (TransceiverFactory::PTT_method_VOX)).value<TransceiverFactory::PTTMethod> ();
  rig_params_.audio_source = settings_->value ("TXAudioSource", QVariant::fromValue (TransceiverFactory::TX_audio_source_front)).value<TransceiverFactory::TXAudioSource> ();
  rig_params_.ptt_port = settings_->value ("PTTport").toString ();
  data_mode_ = settings_->value ("DataMode", QVariant::fromValue (data_mode_none)).value<Configuration::DataMode> ();
  bLowSidelobes_ = settings_->value("LowSidelobes",true).toBool();
  prompt_to_log_ = settings_->value ("PromptToLog", false).toBool ();
  autoLog_ = settings_->value ("AutoLog", true).toBool ();
  if (prompt_to_log_ && autoLog_) prompt_to_log_ = false;
  contestingOnly_ = settings_->value ("ContestingOnly", true).toBool ();
  ZZ00_ = settings_->value("ZZ00",false).toBool ();
  log4digitGrids_ = settings_->value ("Log4digitGrids", false).toBool ();
  decodes_from_top_ = settings_->value ("DecodesFromTop", false).toBool ();
  insert_blank_ = settings_->value ("InsertBlank", true).toBool ();
  detailed_blank_ = settings_->value ("DetailedBlank", true).toBool ();
  DXCC_ = settings_->value ("DXCCEntity", true).toBool ();
  gridMap_ = settings_->value("MapGridEntity", true).toBool();
  gridMapAll_ = settings_->value("MapGridAllEntity", true).toBool();
  ppfx_ = settings_->value ("PrincipalPrefix", false).toBool ();
  miles_ = settings_->value ("Miles", false).toBool ();
  quick_call_ = settings_->value ("QuickCall", true).toBool ();
  call_to_clipboard_ = settings_->value ("NBM/CallToClipboard", false).toBool ();   // IC8TEM-Claude (4/12, da JTDX)
  disable_TX_on_73_ = settings_->value ("73TxDisable", true).toBool ();
  force_call_1st_ = settings_->value ("ForceCallFirst", false).toBool ();
  alternate_bindings_ = settings_->value ("AlternateBindings", false).toBool ();
  watchdog_ = settings_->value ("TxWatchdog", 6).toInt ();
  tune_watchdog_ = settings_->value("TuneWatchdog",true).toBool ();
  footswitch_enabled_ = settings_->value ("FootswitchEnabled", false).toBool ();
  footswitch_port_ = settings_->value ("FootswitchPort").toString ();
  footswitch_pin_ = qBound (0, settings_->value ("FootswitchPin", 0).toInt (), 3);
  tune_watchdog_time_ = settings_->value ("TuneWatchdogTime", 90).toInt ();
  TX_messages_ = settings_->value ("Tx2QSO", true).toBool ();
  enable_VHF_features_ = settings_->value("VHFUHF",false).toBool ();
  decode_at_52s_ = settings_->value("Decode52",false).toBool ();
  kHz_without_k_ = settings_->value("kHzWithoutK",false).toBool ();
  button_coloring_disabled_ = settings_->value("TxWarningDisabled",false).toBool ();
  Wait_features_enabled_ = settings_->value("WaitFeaturesEnabled",true).toBool ();
  showDistance_ = settings_->value("showDistance", false).toBool();
  showAzimuth_ = settings_->value("showAzimuth", false).toBool();
  align_ = settings_->value("AlignDistanceAzimuth", true).toBool();
  repeat_Tx_ = settings_->value("RepeatTx",false).toBool ();
  auto_astro_ = settings_->value("AutoAstroWindow",false).toBool ();
  single_decode_ = settings_->value("SingleDecode",false).toBool ();
  twoPass_ = settings_->value("TwoPass",true).toBool ();
  bSuperFox_ = settings_->value("SuperFox",true).toBool ();
  Individual_Contest_Name_ = settings_->value("Individual_Contest_Name",false).toBool ();
  NCCC_Sprint_ = settings_->value("NCCC_Sprint",false).toBool ();
  Blacklisted_ = settings_->value("Blacklisted",false).toBool ();
  Whitelisted_ = settings_->value("Whitelisted",false).toBool ();
  AlwaysPass_ = settings_->value("AlwaysPass",false).toBool ();
  filters_for_Wait_and_Pounce_only_ = settings_->value("FiltersForWaitAndPounceOnly",false).toBool ();
  filters_for_word2_ = settings_->value("FiltersForWord2",false).toBool ();
  twoDays_ = settings_->value("TwoDays",false).toBool ();
  bSpecialOp_ = settings_->value("SpecialOpActivity",false).toBool ();
  bCloudLog_ = settings_->value("CloudLog",false).toBool ();
  cloudLogApiUrl_ = settings_->value ("CloudLogApiUrl", QString {}).toString ();
  // IC8TEM-Claude (10/12, voce 203): la chiave API sta nel portachiavi del sistema; una chiave rimasta nel .ini
  // (versioni prima della 203) si sposta nel portachiavi e si toglie dal .ini, se il portachiavi la accetta
  {
    auto const iniKey = settings_->value ("CloudLogApiKey", QString {}).toString ();
    cloudLogKeyAccount_ = settings_->value ("CloudLogKeyAccount", QStringLiteral ("wavelog-api-key")).toString ();   // voce 650
    if (g_secret_load)
      {
        // una chiave nel .ini e' sempre la piu' recente (con il portachiavi che funziona NBMODES non la scrive
        // piu' li'): vince lei, cosi' non si perde quella di un'altra Configurazione o messa a mano
        if (!iniKey.isEmpty ())
          {
            cloudLogApiKey_ = iniKey;
            own_cloudlog_account ();
            cloudLogApiKeyInKeychain_ = g_secret_store && g_secret_store (cloudLogKeyAccount_, iniKey);
            if (cloudLogApiKeyInKeychain_) settings_->remove ("CloudLogApiKey");
          }
        else
          {
            // voce 604: solo se c'e' l'indirizzo, sul Mac la finestra aspettava il portachiavi a ogni avvio
            cloudLogApiKey_ = cloudLogApiKeyReader_.atStart (cloudLogApiUrl_)
              ? g_secret_load (cloudLogKeyAccount_) : QString {};
            cloudLogApiKeyInKeychain_ = true;
          }
        cloudLogApiKeyStored_ = cloudLogApiKey_;
      }
    else
      {
        cloudLogApiKey_ = iniKey;
        cloudLogApiKeyInKeychain_ = false;
      }
  }
  cloudLogStationID_ = settings_->value("CloudLogStationID",1).toInt ();
  cloudLogRadioEnabled_ = settings_->value ("CloudLogRadioEnabled", false).toBool ();
  cloudLogRadioName_ = settings_->value ("CloudLogRadioName", QStringLiteral ("NBMODES-IC8TEM")).toString ();
  SelectedActivity_ = settings_->value("SelectedActivity",1).toInt ();
  x2ToneSpacing_ = settings_->value("x2ToneSpacing",false).toBool ();
  x4ToneSpacing_ = settings_->value("x4ToneSpacing",false).toBool ();
  if (x4ToneSpacing_) x2ToneSpacing_ = false;
  rig_params_.poll_interval = settings_->value ("Polling", 0).toInt ();
  rig_params_.split_mode = settings_->value ("SplitMode", QVariant::fromValue (TransceiverFactory::split_mode_none)).value<TransceiverFactory::SplitMode> ();
  opCall_ = settings_->value ("OpCall", "").toString ();
  udp_server_name_ = settings_->value ("UDPServer", "127.0.0.1").toString ();
  udp_interface_names_ = settings_->value ("UDPInterface").toStringList ();
  udp_TTL_ = settings_->value ("UDPTTL", 1).toInt ();
  udp_server_port_ = settings_->value ("UDPServerPort", 2237).toUInt ();
  n1mm_server_name_ = settings_->value ("N1MMServer", "127.0.0.1").toString ();
  auto clear_psk_reporter_destination = [this] (QString& host, char const * key) {
      if (is_psk_reporter_destination (host))
        {
          host.clear ();
          // A missing key would restore localhost rather than disable the feed.
          settings_->setValue (key, host);
        }
    };
  clear_psk_reporter_destination (udp_server_name_, "UDPServer");
  clear_psk_reporter_destination (n1mm_server_name_, "N1MMServer");
  n1mm_server_port_ = settings_->value ("N1MMServerPort", 2333).toUInt ();
  broadcast_to_n1mm_ = settings_->value ("BroadcastToN1MM", false).toBool ();
  accept_udp_requests_ = settings_->value ("AcceptUDPRequests", false).toBool ();
  udpWindowToFront_ = settings_->value ("udpWindowToFront",false).toBool ();
  udpWindowRestore_ = settings_->value ("udpWindowRestore",false).toBool ();
  udp_no_low_confidence_ = settings_->value ("NBM/UdpNoLowConfidence", false).toBool ();   // IC8TEM-Claude (4/12, da JTDX)
  udp_cq_and_me_only_ = settings_->value ("NBM/UdpCqAndMeOnly", false).toBool ();
  // IC8TEM-Claude (11/12, IW1DQS: «flusso di dati su porta 2237 con messa a log automatica non giunge a easylog»):
  // spenta di serie, cosi' chi usa JTAlert/GridTracker insieme a WSJT-X continua a vedere due programmi distinti
  udp_id_wsjtx_ = settings_->value ("NBM/UdpIdWsjtx", false).toBool ();
  calibration_.intercept = settings_->value ("CalibrationIntercept", 0.).toDouble ();
  calibration_.slope_ppm = settings_->value ("CalibrationSlopePPM", 0.).toDouble ();
  sortAlphabetically_ = settings_->value("SortAlphabetically",true).toBool ();
  hideCARD_ = settings_->value("HideCARD",true).toBool ();
  AzElExtraLines_ = settings_->value("AzElExtraLines",false).toBool ();
  pwrBandTxMemory_ = settings_->value("pwrBandTxMemory",false).toBool ();
  pwrBandTuneMemory_ = settings_->value("pwrBandTuneMemory",false).toBool ();
  highlight_DXcall_ = settings_->value("highlight_DXcall",true).toBool ();
  clear_DXcall_ = settings_->value("clear_DXcall",false).toBool ();
  highlight_DXgrid_ = settings_->value("highlight_DXgrid",true).toBool ();
  clear_DXgrid_ = settings_->value("clear_DXgrid",false).toBool ();
  clear_dx_on_exit_ = settings_->value ("NBM/ClearDxOnExit", false).toBool ();   // IC8TEM-Claude (4/12, da JTDX)
  tci_auto_agc_ = settings_->value ("NBM/TciAutoAgc", false).toBool ();   // IC8TEM-Claude (9/12, voce 91)
  erase_BandActivity_ = settings_->value("erase_BandActivity",false).toBool ();
  set_RXtoTX_ = settings_->value("set_RXtoTX",false).toBool ();
  alert_CQ_ = settings_->value("alert_CQ",false).toBool ();
  alert_MyCall_ = settings_->value("alert_MyCall",false).toBool ();
  alert_DXCC_ = settings_->value("alert_DXCC",false).toBool ();
  alert_DXCCOB_ = settings_->value("alert_DXCCOB",false).toBool ();
  alert_Grid_ = settings_->value("alert_Grid",false).toBool ();
  alert_GridOB_ = settings_->value("alert_GridOB",false).toBool ();
  alert_Continent_ = settings_->value("alert_Continent",false).toBool ();
  alert_ContinentOB_ = settings_->value("alert_ContinentOB",false).toBool ();
  alert_CQZ_ = settings_->value("alert_CQZ",false).toBool ();
  alert_CQZOB_ = settings_->value("alert_CQZOB",false).toBool ();
  alert_ITUZ_ = settings_->value("alert_ITUZ",false).toBool ();
  alert_ITUZOB_ = settings_->value("alert_ITUZOB",false).toBool ();
  alert_DXcall_ = settings_->value("alert_DXcall",false).toBool ();
  alert_Wanted_ = settings_->value("alert_Wanted",false).toBool ();
  alert_QSYmessage_ = settings_->value("alert_QSYmessage",false).toBool ();
  alert_Enabled_ = settings_->value("alert_Enabled",false).toBool ();
  voice_ = settings_->value ("Voice", 0).toInt ();
  read_voices();
  // Reset Rig to None if TCI was selected but no IP address was specified
  if (is_tci_ && settings_->value("CATTCIPort")=="") {
    rig_params_.rig_name = "None";
    if (rig_params_.ptt_type == TransceiverFactory::PTT_method_CAT) rig_params_.ptt_type = TransceiverFactory::PTT_method_VOX;
  }
#ifdef WIN32
  QTimer::singleShot (2500, this, &Configuration::impl::display_file_information);
#else
  ui_->hamlib_groupBox->setTitle("Hamlib Version");
  ui_->rbHamlib64->setVisible(false);
  ui_->rbHamlib32->setVisible(false);
  ui_->hamlib_download_button->setVisible(false);
  ui_->revert_update_button->setVisible(false);
  ui_->backed_up_text->setVisible(false);
  ui_->backed_up->setVisible(false);
  QTimer::singleShot (2500, this, &Configuration::impl::display_file_information);
#endif
}

// IC8TEM-Claude (22/12, voce 593): input, output = le direzioni da guardare. set_rig_invariants, che gira anche a ogni OK, e le
// caselle dell'audio TCI guardavano tutte e due, da fuori del gruppo e quindi coi nomi vuoti: con l'audio TCI in una sola
// direzione la scheda dell'altra diventava nulla e il suo canale Mono
void Configuration::impl::find_audio_devices (bool input, bool output)
{
  //
  // retrieve audio input device
  //
  auto saved_name = settings_->value ("SoundInName").toString ();
  if (tci_for (QAudio::AudioInput)) saved_name = "TCI audio";  // TCI
  if (input && (next_audio_input_device_.deviceName () != saved_name || next_audio_input_device_.isNull ()))
    {
      next_audio_input_device_ = find_audio_device (QAudio::AudioInput, ui_->sound_input_combo_box, saved_name);
      next_audio_input_channel_ = AudioDevice::fromString (settings_->value ("AudioInputChannel", "Mono").toString ());
      update_audio_channels (ui_->sound_input_combo_box, ui_->sound_input_combo_box->currentIndex (), ui_->sound_input_channel_combo_box, false);
      ui_->sound_input_channel_combo_box->setCurrentIndex (next_audio_input_channel_);
    }
  //
  // retrieve audio output device
  //
  saved_name = settings_->value("SoundOutName").toString();
  if (tci_for (QAudio::AudioOutput)) saved_name = "TCI audio";  // TCI
  if (output && (next_audio_output_device_.deviceName () != saved_name || next_audio_output_device_.isNull ()))
    {
      next_audio_output_device_ = find_audio_device (QAudio::AudioOutput, ui_->sound_output_combo_box, saved_name);
      next_audio_output_channel_ = AudioDevice::fromString (settings_->value ("AudioOutputChannel", "Mono").toString ());
      update_audio_channels (ui_->sound_output_combo_box, ui_->sound_output_combo_box->currentIndex (), ui_->sound_output_channel_combo_box, true);
      ui_->sound_output_channel_combo_box->setCurrentIndex (next_audio_output_channel_);
    }
}

void Configuration::impl::write_settings ()
{
  SettingsGroup g {settings_, "Configuration"};

  settings_->setValue ("MyCall", my_callsign_);
  settings_->setValue ("MyGrid", my_grid_);
  if (have_home_coordinates_)
    {
      settings_->setValue ("HomeLatitude", home_latitude_);
      settings_->setValue ("HomeLongitude", home_longitude_);
    }
  else
    {
      settings_->remove ("HomeLatitude");
      settings_->remove ("HomeLongitude");
    }
  settings_->setValue ("Field_Day_Exchange", FD_exchange_);
  settings_->setValue ("RTTY_Exchange", RTTY_exchange_);
  settings_->setValue ("Contest_Name", Contest_Name_);
  settings_->setValue ("Blacklist1", Blacklist1_);
  settings_->setValue ("Blacklist2", Blacklist2_);
  settings_->setValue ("Blacklist3", Blacklist3_);
  settings_->setValue ("Blacklist4", Blacklist4_);
  settings_->setValue ("Blacklist5", Blacklist5_);
  settings_->setValue ("Blacklist6", Blacklist6_);
  settings_->setValue ("Blacklist7", Blacklist7_);
  settings_->setValue ("Blacklist8", Blacklist8_);
  settings_->setValue ("Blacklist9", Blacklist9_);
  settings_->setValue ("Blacklist10", Blacklist10_);
  settings_->setValue ("Blacklist11", Blacklist11_);
  settings_->setValue ("Blacklist12", Blacklist12_);
  settings_->setValue ("Whitelist1", Whitelist1_);
  settings_->setValue ("Whitelist2", Whitelist2_);
  settings_->setValue ("Whitelist3", Whitelist3_);
  settings_->setValue ("Whitelist4", Whitelist4_);
  settings_->setValue ("Whitelist5", Whitelist5_);
  settings_->setValue ("Whitelist6", Whitelist6_);
  settings_->setValue ("Whitelist7", Whitelist7_);
  settings_->setValue ("Whitelist8", Whitelist8_);
  settings_->setValue ("Whitelist9", Whitelist9_);
  settings_->setValue ("Whitelist10", Whitelist10_);
  settings_->setValue ("Whitelist11", Whitelist11_);
  settings_->setValue ("Whitelist12", Whitelist12_);
  settings_->setValue ("Pass1", Pass1_);
  settings_->setValue ("Pass2", Pass2_);
  settings_->setValue ("Pass3", Pass3_);
  settings_->setValue ("Pass4", Pass4_);
  settings_->setValue ("Pass5", Pass5_);
  settings_->setValue ("Pass6", Pass6_);
  settings_->setValue ("Pass7", Pass7_);
  settings_->setValue ("Pass8", Pass8_);
  settings_->setValue ("Pass9", Pass9_);
  settings_->setValue ("Pass10", Pass10_);
  settings_->setValue ("Pass11", Pass11_);
  settings_->setValue ("Pass12", Pass12_);
  settings_->setValue ("Territory1", Territory1_);
  settings_->setValue ("Territory2", Territory2_);
  settings_->setValue ("Territory3", Territory3_);
  settings_->setValue ("Territory4", Territory4_);
  settings_->setValue ("HighlightOrangeCallsigns", highlight_orange_callsigns_);
  settings_->setValue ("HighlightBlueCallsigns", highlight_blue_callsigns_);
  settings_->setValue ("PWRandSWR", PWR_and_SWR_);
  settings_->setValue ("RigPower", rig_power_on_);                       // voce 413
  settings_->setValue ("RigPower_off", rig_power_off_);
  settings_->setValue ("CheckSWR", check_SWR_);

  settings_->setValue ("Font", font_.toString ());
  settings_->setValue ("DecodedTextFont", decoded_text_font_.toString ());
  settings_->setValue ("IDint", id_interval_);
  settings_->setValue ("AlignSteps", align_steps_);
  settings_->setValue ("AlignSteps2", align_steps2_);
  settings_->setValue ("nTrials", ntrials_);
  settings_->setValue ("volume", volume_);
  settings_->setValue ("TxDelay", txDelay_);
  settings_->setValue ("Aggressive", aggressive_);
  settings_->setValue ("RxBandwidth", RxBandwidth_);
  settings_->setValue ("TCIAudio", tci_audio_);
  settings_->setValue ("TCIAudioTX", tci_tx_audio_);
  settings_->setValue ("CATTCIPort", rig_params_.tci_port);
  settings_->setValue ("CATTCIPort1", tci_ports_[0]);
  settings_->setValue ("CATTCIPort2", tci_ports_[1]);
  settings_->setValue ("PTTMethod", QVariant::fromValue (rig_params_.ptt_type));
  settings_->setValue ("PTTport", rig_params_.ptt_port);
  settings_->setValue ("SaveDir", save_directory_.absolutePath ());
  settings_->setValue ("AzElDir", azel_directory_.absolutePath ());
  // IC8TEM-Claude (22/12, voce 593): scelta una scheda che adesso non c'e' (importata da un altro programma): si salvano il suo
  // nome e il suo canale, se no NBMODES cercava e riapriva quella di prima
  auto const save_missing = [this] (QComboBox const * combo_box, char const * direction, AudioDevice::Channel channel) {
      auto const name = combo_box->currentData (nbm_missing_card_role).toString ();
      if (name.isEmpty ()) return;
      settings_->setValue (QString {"Sound%1Name"}.arg (direction), name);
      settings_->setValue (QString {"Audio%1putChannel"}.arg (direction), AudioDevice::toString (channel));
    };
  if (!audio_input_device_.isNull ()) {
      settings_->setValue ("SoundInName", audio_input_device_.deviceName ());
      settings_->setValue ("AudioInputChannel", AudioDevice::toString (audio_input_channel_));
  } else if (tci_for (QAudio::AudioInput)) {
    settings_->setValue ("SoundInName", "TCI audio");
    settings_->setValue ("AudioInputChannel", "TCI audio");
  } else {
    save_missing (ui_->sound_input_combo_box, "In", audio_input_channel_);
  }
  if (!audio_output_device_.isNull ()) {
    settings_->setValue ("SoundOutName", audio_output_device_.deviceName ());
    settings_->setValue ("AudioOutputChannel", AudioDevice::toString (audio_output_channel_));
  } else if (tci_for (QAudio::AudioOutput)) {
    settings_->setValue ("SoundOutName", "TCI audio");
    settings_->setValue ("AudioOutputChannel", "TCI audio");
  } else {
    save_missing (ui_->sound_output_combo_box, "Out", audio_output_channel_);
  }
  settings_->setValue ("Type2MsgGen", QVariant::fromValue (type_2_msg_gen_));
  settings_->setValue ("MonitorOFF", monitor_off_at_startup_);
  settings_->setValue ("MonitorLastUsed", monitor_last_used_);
  settings_->setValue ("PSKReporter", spot_to_psk_reporter_);
  settings_->setValue ("PSKReporterTCPIP", psk_reporter_tcpip_);
  settings_->setValue ("LiveCQN6NU", livecq_upload_);
  settings_->setValue ("EQSLSend", send_to_eqsl_);
  settings_->setValue ("EQSLUser", eqsl_username_);
  settings_->setValue ("EQSLPasswd", eqsl_passwd_);
  settings_->setValue ("EQSLNick", eqsl_nickname_);
  settings_->setValue ("After73", id_after_73_);
  settings_->setValue ("TxQSYAllowed", tx_frequency_corrections_allowed_);
  settings_->setValue ("ProgressBarRed", progressBar_red_);
  settings_->setValue ("Macros", macros_.stringList ());
  settings_->setValue ("stations", QVariant::fromValue (stations_.station_list ()));
  settings_->setValue ("stationsTxOffset", stations_.tx_offsets ());   // NBMODES (R5)
  settings_->setValue ("FrequenciesForRegionModes_v2", QVariant::fromValue (frequencies_.frequency_list ()));
  settings_->setValue ("DecodeHighlighting", QVariant::fromValue (decode_highlighing_model_.items ()));
  for (auto const& g : {"HF", "VHF", "UHF", "Up"})   // NBMODES (C5)
    {
      auto const key = QString {"DecodeHighlighting_%1"}.arg (g);
      if (group_items_.contains (g)) settings_->setValue (key, QVariant::fromValue (group_items_.value (g)));
      else settings_->remove (key);
    }
  settings_->setValue ("HighlightByMode", highlight_by_mode_);
  settings_->setValue ("BestSPNewDXCC", best_sp_new_dxcc_);
  settings_->setValue ("BestSPNewCallOnBand", best_sp_new_call_on_band_);
  settings_->setValue ("AdifLogFile", adif_log_file_);
  settings_->setValue ("SupplementalHistoryFiles", supplemental_history_files_);
  settings_->beginWriteArray ("SupplementalHistoryFolders", supplemental_history_folders_.size ());
  for (int index = 0; index < supplemental_history_folders_.size (); ++index)
    {
      settings_->setArrayIndex (index);
      auto const& folder = supplemental_history_folders_.at (index);
      settings_->setValue ("Path", folder.path);
      settings_->setValue ("IncludeSubfolders", folder.include_subfolders);
    }
  settings_->endArray ();
  settings_->setValue ("OnlyFieldsSought", highlight_only_fields_);
  settings_->setValue ("IncludeWAEEntities", include_WAE_entities_);
  settings_->setValue ("Highlight73", highlight_73_);
  settings_->setValue ("HighlightOrange", highlight_orange_);
  settings_->setValue ("HighlightBlue", highlight_blue_);
  settings_->setValue ("AlternateEraseButtonBehavior", alternate_erase_button_);
  settings_->setValue ("AlwaysShowCountryNames", show_country_names_);
  settings_->setValue ("LotWDaysSinceLastUpload", LotW_days_since_upload_);
  settings_->setValue ("toRTTY", log_as_RTTY_);
  settings_->setValue ("dBtoComments", report_in_comments_);
  settings_->setValue ("NBM/DistanceToComments", distance_in_comments_);   // IC8TEM-Claude (4/12, da JTDX)
  settings_->setValue ("NBM/LogDialFrequency", log_dial_frequency_);   // voce 553
  settings_->setValue ("specOptoComments", specOp_in_comments_);
  settings_->setValue ("Rig", rig_params_.rig_name);
  settings_->setValue ("CATNetworkPort", rig_params_.network_port);
  if (icomlan_box_) icomlan_box_->save (settings_);   // voce 68 (la password no: portachiavi)
  settings_->setValue ("CATUSBPort", rig_params_.usb_port);
  settings_->setValue ("CATSerialPort", rig_params_.serial_port);
  settings_->setValue ("CATSerialRate", rig_params_.baud);
  settings_->setValue ("CATDataBits", QVariant::fromValue (rig_params_.data_bits));
  settings_->setValue ("CATStopBits", QVariant::fromValue (rig_params_.stop_bits));
  settings_->setValue ("CATHandshake", QVariant::fromValue (rig_params_.handshake));
  settings_->setValue ("DataMode", QVariant::fromValue (data_mode_));
  settings_->setValue ("LowSidelobes",bLowSidelobes_);
  settings_->setValue ("PromptToLog", prompt_to_log_);
  settings_->setValue ("AutoLog", autoLog_);
  settings_->setValue ("ContestingOnly", contestingOnly_);
  settings_->setValue ("ZZ00", ZZ00_);
  settings_->setValue ("Log4digitGrids", log4digitGrids_);
  settings_->setValue ("DecodesFromTop", decodes_from_top_);
  settings_->setValue ("InsertBlank", insert_blank_);
  settings_->setValue ("DetailedBlank", detailed_blank_);
  settings_->setValue ("DXCCEntity", DXCC_);
  settings_->setValue ("MapGridEntity", gridMap_);
  settings_->setValue ("MapGridAllEntity", gridMapAll_);
  settings_->setValue ("PrincipalPrefix", ppfx_);
  settings_->setValue ("Miles", miles_);
  settings_->setValue ("QuickCall", quick_call_);
  settings_->setValue ("NBM/CallToClipboard", call_to_clipboard_);   // IC8TEM-Claude (4/12, da JTDX)
  settings_->setValue ("73TxDisable", disable_TX_on_73_);
  settings_->setValue ("ForceCallFirst", force_call_1st_);
  settings_->setValue ("AlternateBindings", alternate_bindings_);
  settings_->setValue ("TxWatchdog", watchdog_);
  settings_->setValue ("TuneWatchdog", tune_watchdog_);
  settings_->setValue ("FootswitchEnabled", footswitch_enabled_);
  settings_->setValue ("FootswitchPort", footswitch_port_);
  settings_->setValue ("FootswitchPin", footswitch_pin_);
  settings_->remove ("FootswitchInvert"); // option withdrawn: normally open switch only
  settings_->setValue ("TuneWatchdogTime", tune_watchdog_time_);
  settings_->setValue ("Tx2QSO", TX_messages_);
  settings_->setValue ("CATForceDTR", rig_params_.force_dtr);
  settings_->setValue ("DTR", rig_params_.dtr_high);
  settings_->setValue ("CATForceRTS", rig_params_.force_rts);
  settings_->setValue ("RTS", rig_params_.rts_high);
  settings_->setValue ("TXAudioSource", QVariant::fromValue (rig_params_.audio_source));
  settings_->setValue ("Polling", rig_params_.poll_interval);
  settings_->setValue ("SplitMode", QVariant::fromValue (rig_params_.split_mode));
  settings_->setValue ("VHFUHF", enable_VHF_features_);
  settings_->setValue ("Decode52", decode_at_52s_);
  settings_->setValue ("kHzWithoutK", kHz_without_k_);
  settings_->setValue ("TxWarningDisabled", button_coloring_disabled_);
  settings_->setValue ("WaitFeaturesEnabled", Wait_features_enabled_);
  settings_->setValue ("showDistance", showDistance_);
  settings_->setValue ("showAzimuth", showAzimuth_);
  settings_->setValue ("AlignDistanceAzimuth", align_);
  settings_->setValue ("RepeatTx", repeat_Tx_);
  settings_->setValue ("AutoAstroWindow", auto_astro_);
  settings_->setValue ("SingleDecode", single_decode_);
  settings_->setValue ("TwoPass", twoPass_);
  settings_->setValue ("SuperFox", bSuperFox_);
  settings_->setValue ("Individual_Contest_Name", Individual_Contest_Name_);
  settings_->setValue ("NCCC_Sprint", NCCC_Sprint_);
  settings_->setValue ("Blacklisted", Blacklisted_);
  settings_->setValue ("Whitelisted", Whitelisted_);
  settings_->setValue ("AlwaysPass", AlwaysPass_);
  settings_->setValue ("FiltersForWaitAndPounceOnly", filters_for_Wait_and_Pounce_only_);
  settings_->setValue ("FiltersForWord2", filters_for_word2_);
  settings_->setValue ("TwoDays", twoDays_);
  settings_->setValue ("SelectedActivity", SelectedActivity_);
  settings_->setValue ("SpecialOpActivity", bSpecialOp_);
  settings_->setValue ("CloudLog", bCloudLog_);
  settings_->setValue ("CloudLogApiUrl", cloudLogApiUrl_);
  // IC8TEM-Claude (10/12, voce 203): nel portachiavi (solo se cambiata: su Linux e macOS ogni scrittura apre un
  // processo), mai nel .ini. Portachiavi assente o che rifiuta: nel .ini come prima, per non perdere la chiave
  if (g_secret_store && cloudLogApiKeyInKeychain_ && cloudLogApiKey_ == cloudLogApiKeyStored_)
    {
      // gia' nel portachiavi: nulla da scrivere
    }
  else if (g_secret_store && (own_cloudlog_account (), g_secret_store (cloudLogKeyAccount_, cloudLogApiKey_)))
    {
      cloudLogApiKeyStored_ = cloudLogApiKey_;
      cloudLogApiKeyInKeychain_ = true;
      settings_->remove ("CloudLogApiKey");
    }
  else
    {
      cloudLogApiKeyInKeychain_ = false;
      settings_->setValue ("CloudLogApiKey", cloudLogApiKey_);
    }
  settings_->setValue ("CloudLogStationID", cloudLogStationID_);
  settings_->setValue ("CloudLogRadioEnabled", cloudLogRadioEnabled_);
  settings_->setValue ("CloudLogRadioName", cloudLogRadioName_);
  settings_->setValue ("x2ToneSpacing", x2ToneSpacing_);
  settings_->setValue ("x4ToneSpacing", x4ToneSpacing_);
  settings_->setValue ("OpCall", opCall_);
  settings_->setValue ("UDPServer", udp_server_name_);
  settings_->setValue ("UDPServerPort", udp_server_port_);
  settings_->setValue ("UDPInterface", QVariant::fromValue (udp_interface_names_));
  settings_->setValue ("UDPTTL", udp_TTL_);
  settings_->setValue ("N1MMServer", n1mm_server_name_);
  settings_->setValue ("N1MMServerPort", n1mm_server_port_);
  settings_->setValue ("BroadcastToN1MM", broadcast_to_n1mm_);
  settings_->setValue ("AcceptUDPRequests", accept_udp_requests_);
  settings_->setValue ("udpWindowToFront", udpWindowToFront_);
  settings_->setValue ("udpWindowRestore", udpWindowRestore_);
  settings_->setValue ("NBM/UdpNoLowConfidence", udp_no_low_confidence_);   // IC8TEM-Claude (4/12, da JTDX)
  settings_->setValue ("NBM/UdpCqAndMeOnly", udp_cq_and_me_only_);
  settings_->setValue ("NBM/UdpIdWsjtx", udp_id_wsjtx_);   // IC8TEM-Claude (11/12, IW1DQS, EasyLog)
  settings_->setValue ("CalibrationIntercept", calibration_.intercept);
  settings_->setValue ("CalibrationSlopePPM", calibration_.slope_ppm);
  settings_->setValue ("SortAlphabetically", sortAlphabetically_);
  settings_->setValue ("HideCARD", hideCARD_);
  settings_->setValue ("AzElExtraLines", AzElExtraLines_);
  settings_->setValue ("pwrBandTxMemory", pwrBandTxMemory_);
  settings_->setValue ("pwrBandTuneMemory", pwrBandTuneMemory_);
  settings_->setValue ("Region", QVariant::fromValue (region_));
  settings_->setValue ("AutoGrid", use_dynamic_grid_);
  settings_->setValue ("highlight_DXcall", highlight_DXcall_);
  settings_->setValue ("clear_DXcall", clear_DXcall_);
  settings_->setValue ("highlight_DXgrid", highlight_DXgrid_);
  settings_->setValue ("OTPinterval", OTPinterval_);
  settings_->setValue ("OTPUrl", OTPUrl_);
  settings_->setValue ("OTPSeed", OTPSeed_);
  settings_->setValue ("OTPEnabled", OTPEnabled_);
  settings_->setValue ("ShowOTP", ShowOTP_);
  settings_->setValue ("clear_DXgrid", clear_DXgrid_);
  settings_->setValue ("NBM/ClearDxOnExit", clear_dx_on_exit_);   // IC8TEM-Claude (4/12, da JTDX)
  settings_->setValue ("NBM/TciAutoAgc", tci_auto_agc_);   // IC8TEM-Claude (9/12, voce 91)
  settings_->setValue ("erase_BandActivity", erase_BandActivity_);
  settings_->setValue ("set_RXtoTX", set_RXtoTX_);
  settings_->setValue ("alert_CQ", alert_CQ_);
  settings_->setValue ("alert_MyCall", alert_MyCall_);
  settings_->setValue ("alert_DXCC", alert_DXCC_);
  settings_->setValue ("alert_DXCCOB", alert_DXCCOB_);
  settings_->setValue ("alert_Grid", alert_Grid_);
  settings_->setValue ("alert_GridOB", alert_GridOB_);
  settings_->setValue ("alert_Continent", alert_Continent_);
  settings_->setValue ("alert_ContinentOB", alert_ContinentOB_);
  settings_->setValue ("alert_CQZ", alert_CQZ_);
  settings_->setValue ("alert_CQZOB", alert_CQZOB_);
  settings_->setValue ("alert_ITUZ", alert_ITUZ_);
  settings_->setValue ("alert_ITUZOB", alert_ITUZOB_);
  settings_->setValue ("alert_DXcall", alert_DXcall_);
  settings_->setValue ("alert_Wanted", alert_Wanted_);
  settings_->setValue ("alert_QSYmessage", alert_QSYmessage_);
  settings_->setValue ("alert_Enabled", alert_Enabled_);
  settings_->setValue ("Voice", voice_);
  settings_->sync ();
}

void Configuration::impl::normalize_rig_selections (bool restore)
{
  QSignalBlocker cat_signals {ui_->CAT_port_combo_box};
  QSignalBlocker ptt_signals {ui_->PTT_port_combo_box};
  auto const rig = ui_->rig_combo_box->currentText ();
  // IC8TEM-Claude (23/12, voce 729, da WSJT-X 38ac914d9): con «None» l'OK legge questa casella come porta seriale. Venendo da
  // una radio in rete ci restava l'indirizzo, e la porta COM di prima andava persa
  auto const port_type = TransceiverFactory::basic_transceiver_name_ == rig
    ? TransceiverFactory::Capabilities::serial : transceiver_factory_.CAT_port_type (rig);
  if (restore || port_type != last_port_type_)
    {
      last_port_type_ = port_type;
      switch (port_type)
        {
        case TransceiverFactory::Capabilities::serial:
          fill_port_combo_box (ui_->CAT_port_combo_box);
          ui_->CAT_port_combo_box->addItem ("USB");
          ui_->CAT_port_combo_box->setItemData (ui_->CAT_port_combo_box->count () - 1, "Custom USB device", Qt::ToolTipRole);
          ui_->CAT_port_combo_box->setCurrentText (rig_params_.serial_port);
          if (ui_->CAT_port_combo_box->currentText ().isEmpty () && ui_->CAT_port_combo_box->count ())
            {
              ui_->CAT_port_combo_box->setCurrentText (ui_->CAT_port_combo_box->itemText (0));
            }
          ui_->CAT_port_label->setText (tr ("Serial Port:"));
          ui_->CAT_port_combo_box->setToolTip (tr ("Serial port used for CAT control"));
          ui_->CAT_port_combo_box->setEnabled (true);
          break;

        case TransceiverFactory::Capabilities::tci:
          ui_->CAT_port_combo_box->clear ();
          ui_->CAT_port_combo_box->addItems ({"localhost:40001", "localhost:50001", "localhost:40001#2", "localhost:50001#2"});
          ui_->CAT_port_combo_box->setCurrentText (tci_ports_[tci_client_index (ui_->rig_combo_box->currentText ())]);
          ui_->CAT_port_label->setText (tr ("TCI server:"));
          ui_->CAT_port_combo_box->setToolTip (tr ("Address and port of the TCI server for this profile.\nEmpty = localhost:40001.\nExpertSDR3 / SunSDR: port 40001; Thetis: port 50001.\nAdd #2 to use the second receiver (e.g. localhost:40001#2).\nTCI-client1 and TCI-client2 each remember their own address."));
          ui_->CAT_port_combo_box->setEnabled (true);
          break;

        case TransceiverFactory::Capabilities::network:
          ui_->CAT_port_combo_box->clear ();
          ui_->CAT_port_combo_box->setCurrentText (rig_params_.network_port);
          ui_->CAT_port_label->setText (tr ("Network Server:"));
          ui_->CAT_port_combo_box->setToolTip (tr ("Optional hostname and port of network service.\n"
                                                   "Leave blank for a sensible default on this machine.\n"
                                                   "Formats:\n"
                                                   "\thostname:port\n"
                                                   "\tIPv4-address:port\n"
                                                   "\t[IPv6-address]:port"));
          ui_->CAT_port_combo_box->setEnabled (true);
          break;

        case TransceiverFactory::Capabilities::usb:
          ui_->CAT_port_combo_box->clear ();
          ui_->CAT_port_combo_box->setCurrentText (rig_params_.usb_port);
          ui_->CAT_port_label->setText (tr ("USB Device:"));
          ui_->CAT_port_combo_box->setToolTip (tr ("Optional device identification.\n"
                                                   "Leave blank for a sensible default for the rig.\n"
                                                   "Format:\n"
                                                   "\t[VID[:PID[:VENDOR[:PRODUCT]]]]"));
          ui_->CAT_port_combo_box->setEnabled (true);
          break;

        default:
          ui_->CAT_port_combo_box->clear ();
          ui_->CAT_port_combo_box->setEnabled (false);
          break;
        }
    }
  auto const indirect_ptt = transceiver_factory_.has_CAT_indirect_serial_PTT (rig);
  ui_->PTT_port_combo_box->setItemData (ui_->PTT_port_combo_box->findText ("CAT")
                                     , indirect_ptt ? combo_box_item_enabled : combo_box_item_disabled
                                     , Qt::UserRole - 1);
  auto const ptt_port = ui_->PTT_port_combo_box->currentText ();
  if (("CAT" == ptt_port && !indirect_ptt) || "USB" == ptt_port)
    {
      ui_->PTT_port_combo_box->setCurrentIndex (-1);
      ui_->PTT_port_combo_box->clearEditText ();
    }
}

void Configuration::impl::set_rig_invariants ()
{
  if (initializing_models_) return;

  stop_test_ptt ();
  cat_open_hide ();   // voce 556: il testo valeva per la scelta di prima

  normalize_rig_selections ();
  update_rig_power_availability ();   // voce 413
  auto const& rig = ui_->rig_combo_box->currentText ();
  auto const& ptt_port = ui_->PTT_port_combo_box->currentText ();
  auto ptt_method = static_cast<TransceiverFactory::PTTMethod> (ui_->PTT_method_button_group->checkedId ());

  auto CAT_PTT_enabled = transceiver_factory_.has_CAT_PTT (rig);
  auto asynchronous_CAT = transceiver_factory_.has_asynchronous_CAT (rig);
  is_tci_ = nbm_is_tci_rig (ui_->rig_combo_box->currentText());
  if (icomlan_box_) icomlan_box_->setVisible (nbm::IcomLanBox::isIcomLanRig (rig));   // voce 68
  nbm_update_flex_dax ();   // voce 280
  ui_->tci_audio_check_box->setVisible(is_tci_);
  ui_->tci_tx_audio_check_box->setVisible(is_tci_);
  ui_->TCI_spin_box->setVisible(is_tci_);
  if (tci_agc_check_box_) tci_agc_check_box_->setVisible (is_tci_);   // voce 91
  if (tci_sr_row_) tci_sr_row_->setVisible (is_tci_);   // voce 254
//  ui_->refresh_push_button->setVisible(is_tci_);
  if (is_tci_ && (tci_audio_ || tci_tx_audio_)) {
    find_audio_devices (tci_audio_, tci_tx_audio_);   // voce 593: la scheda dell'altra direzione non si tocca
    if (tci_audio_) ui_->sound_input_channel_combo_box->setCurrentIndex (0);
    if (tci_tx_audio_) ui_->sound_output_channel_combo_box->setCurrentIndex (0);
  }
  ui_->test_CAT_push_button->setStyleSheet ({});
  ui_->CAT_poll_interval_label->setEnabled (!asynchronous_CAT);
  ui_->CAT_poll_interval_spin_box->setEnabled (!asynchronous_CAT);

  auto port_type = transceiver_factory_.CAT_port_type (rig);

  bool is_serial_CAT (TransceiverFactory::Capabilities::serial == port_type);
  auto const is_hw_handshake = is_serial_CAT
    && TransceiverFactory::handshake_hardware == static_cast<TransceiverFactory::Handshake> (ui_->CAT_handshake_button_group->checkedId ());
  auto const& cat_port = ui_->CAT_port_combo_box->currentText ();

  // only enable CAT option if transceiver has CAT PTT
  ui_->PTT_CAT_radio_button->setEnabled (CAT_PTT_enabled);
  ui_->PTT_VOX_radio_button->setEnabled (!is_tci_);
  ui_->PTT_DTR_radio_button->setEnabled (!is_tci_);

  auto enable_ptt_port = TransceiverFactory::PTT_method_CAT != ptt_method && TransceiverFactory::PTT_method_VOX != ptt_method;
  ui_->PTT_port_combo_box->setEnabled (enable_ptt_port);
  ui_->PTT_port_label->setEnabled (enable_ptt_port);

  ui_->PTT_RTS_radio_button->setEnabled (!((is_serial_CAT && ptt_port == cat_port && is_hw_handshake) || is_tci_));

  if (TransceiverFactory::basic_transceiver_name_ == rig)
    {
      // makes no sense with rig as "None"
      ui_->monitor_last_used_check_box->setEnabled (false);

      ui_->CAT_control_group_box->setEnabled (false);
      ui_->test_CAT_push_button->setEnabled (false);
      ui_->test_PTT_push_button->setEnabled (TransceiverFactory::PTT_method_DTR == ptt_method
                                             || TransceiverFactory::PTT_method_RTS == ptt_method);
      ui_->TX_audio_source_group_box->setEnabled (false);
      ui_->PWR_and_SWR_check_box->setChecked (false);
      ui_->PWR_and_SWR_check_box->setEnabled (false);
      ui_->check_SWR_check_box->setChecked (false);
      ui_->check_SWR_check_box->setEnabled (false);
    }
  else
    {
      ui_->monitor_last_used_check_box->setEnabled (true);
      ui_->CAT_control_group_box->setEnabled (true);
      if(nbm::rigs::Engine::Native != nbm::rigs::engineOf (ui_->rig_combo_box->currentText()) &&
         !ui_->rig_combo_box->currentText().startsWith("OmniRig") && !ui_->rig_combo_box->currentText().startsWith("DX Lab") &&
         !ui_->rig_combo_box->currentText().startsWith("Ham Radio") && !ui_->rig_combo_box->currentText().startsWith("Kenwood TS-480") &&
         !ui_->rig_combo_box->currentText().startsWith("Kenwood TS-850") &&
         !ui_->rig_combo_box->currentText().startsWith("Kenwood TS-870")) {
         ui_->PWR_and_SWR_check_box->setEnabled (true);
      }
      ui_->test_CAT_push_button->setEnabled (true);
      ui_->test_PTT_push_button->setEnabled (false);
      ui_->TX_audio_source_group_box->setEnabled (transceiver_factory_.has_CAT_PTT_mic_data (rig) && TransceiverFactory::PTT_method_CAT == ptt_method);
      ui_->CAT_serial_port_parameters_group_box->setEnabled (is_serial_CAT);
      ui_->force_DTR_combo_box->setEnabled (is_serial_CAT
                                            && (cat_port != ptt_port
                                                || !ui_->PTT_DTR_radio_button->isEnabled ()
                                                || !ui_->PTT_DTR_radio_button->isChecked ()));
      ui_->force_RTS_combo_box->setEnabled (is_serial_CAT
                                            && !is_hw_handshake
                                            && (cat_port != ptt_port
                                                || !ui_->PTT_RTS_radio_button->isEnabled ()
                                                || !ui_->PTT_RTS_radio_button->isChecked ()));
    }
  ui_->mode_group_box->setEnabled (WSJT_RIG_NONE_CAN_SPLIT
                                   || TransceiverFactory::basic_transceiver_name_ != rig);
  ui_->split_operation_group_box->setEnabled (WSJT_RIG_NONE_CAN_SPLIT
                                              || TransceiverFactory::basic_transceiver_name_ != rig);
  if (cat_auto_detect_button_)
    {
      auto const caps = transceiver_factory_.supported_transceivers ().value (rig);
      cat_auto_detect_button_->setEnabled (!cat_auto_detect_running_ && is_serial_CAT
                                           && ui_->test_CAT_push_button->isEnabled ()
                                           && caps.model_number_ && caps.model_number_ < 99899u);
    }
}

auto Configuration::impl::validate_radio_settings () -> RadioValidationError
{
  set_rig_invariants ();

  if (!ui_->PTT_method_button_group->checkedButton ()->isEnabled ())
    {
      return RadioValidationError::invalid_ptt_method;
    }

  auto ptt_method = static_cast<TransceiverFactory::PTTMethod> (ui_->PTT_method_button_group->checkedId ());
  auto ptt_port = ui_->PTT_port_combo_box->currentText ();
  auto const ptt_port_index = ui_->PTT_port_combo_box->findText (ptt_port);
  if ((TransceiverFactory::PTT_method_DTR == ptt_method || TransceiverFactory::PTT_method_RTS == ptt_method)
      && (ptt_port.trimmed ().isEmpty ()
          || (ptt_port_index >= 0
              && combo_box_item_disabled == ui_->PTT_port_combo_box->itemData (ptt_port_index, Qt::UserRole - 1))))
    {
      return RadioValidationError::invalid_ptt_port;
    }

  if (ui_->footswitch_enable_check_box->isChecked ())
    {
      auto const serial_CAT = TransceiverFactory::Capabilities::serial
        == transceiver_factory_.CAT_port_type (ui_->rig_combo_box->currentText ());
      auto const footswitch_port = ui_->footswitch_port_combo_box->currentText ().trimmed ();
      if (footswitch_port.isEmpty ()
          || footswitch_port_clashes (footswitch_port,
                                      serial_CAT ? ui_->CAT_port_combo_box->currentText () : QString {},
                                      ptt_method, ptt_port))
        {
          return RadioValidationError::invalid_footswitch_port;
        }
    }

  return RadioValidationError::none;
}

bool Configuration::impl::footswitch_port_clashes (QString const& footswitch_port,
                                                   QString const& cat_serial_port,
                                                   TransceiverFactory::PTTMethod ptt_method,
                                                   QString const& ptt_port)
{
  // Reduce a port name to the device it identifies, so different names for
  // the same adapter match: \\.\COM4 and COM4 on Windows; on Linux and
  // macOS symlinks such as /dev/serial/by-id/... resolve to /dev/ttyUSB0.
  auto device = [] (QString port) {
    port = port.trimmed ().remove (QRegularExpression {R"(^\\\\\.\\)"});
#ifndef Q_OS_WIN
    if (!port.isEmpty () && !port.startsWith ('/')) port.prepend ("/dev/");
    auto const canonical = QFileInfo {port}.canonicalFilePath ();
    if (!canonical.isEmpty ()) port = canonical;
#endif
    return port;
  };
#ifdef Q_OS_WIN
  auto constexpr case_sensitivity = Qt::CaseInsensitive;
#else
  auto constexpr case_sensitivity = Qt::CaseSensitive;
#endif
  auto same = [&] (QString const& a, QString const& b) {
    return !b.trimmed ().isEmpty ()
      && 0 == QString::compare (device (a), device (b), case_sensitivity);
  };
  if (footswitch_port.trimmed ().isEmpty ()) return false;
  if (same (footswitch_port, cat_serial_port)) return true;
  return (TransceiverFactory::PTT_method_DTR == ptt_method
          || TransceiverFactory::PTT_method_RTS == ptt_method)
    && same (footswitch_port, ptt_port);
}

void Configuration::impl::update_footswitch_controls ()
{
  auto const enabled = ui_->footswitch_enable_check_box->isChecked ();
  ui_->footswitch_port_label->setEnabled (enabled);
  ui_->footswitch_port_combo_box->setEnabled (enabled);
  ui_->footswitch_pin_label->setEnabled (enabled);
  ui_->footswitch_pin_combo_box->setEnabled (enabled);
}

// IC8TEM-Claude (19/12, voce 525): la porta scelta per il server TCI degli altri programmi va bene? Uguale alla porta
// della radio TCI su questo PC (dall'indirizzo in Impostazioni › Radio) o del server rigctld, oppure occupata da un
// altro programma: no. La prova di apertura solo se la porta e' cambiata (quella in uso la tiene il nostro server).
// IC8TEM-Claude (20/12, voce 526, IC8TEM: «ok tutti approvati, compila»; proposta docs/PROPOSTA-526-IMPOSTAZIONI.md):
// impostazioni NBMODES nelle linguette di WSJT-X. I controlli nuovi li crea nbm::CfgMore (lettura all'apertura,
// scrittura all'OK delle sole chiavi cambiate, segnale nbm_keys_changed); i riquadri di Varie che cambiano posto
// (livello RX, taratura ALC, UDP in piu', stazioni deboli) si spostano interi e restano salvati da ExtrasPage.
// Le voci di menu con le stesse chiavi restano: MainWindow le allinea dopo l'OK (widgets/mainwindow_v526.cpp).
// Niente timer: solo lavoro all'apertura e all'OK.
// IC8TEM-Claude (22/12, voce 526 seguito): i controlli della 526 si costruiscono alla prima apertura. Finche' non ci sono,
// un OK (chiamato dal programma) non scrive niente: CfgMore non esiste. La ricerca in alto e' visibile solo a finestra
// aperta, quindi li trova sempre; le righe di CPU LOAD si riagganciano col segnale nbm_settings_built.
void Configuration::impl::nbm_more_ensure ()
{
  if (nbm_more_) return;
  QElapsedTimer t;
  t.start ();
  nbm_more_build ();
  nbm_more_->load ();
  LOG_INFO (QString {"Impostazioni: controlli NBMODES (voce 526) costruiti alla prima apertura in %1 ms"}.arg (t.elapsed ()));
  Q_EMIT self_->nbm_settings_built ();
  if (cpu_load_page_) cpu_load_page_->load ();         // righe riagganciate alle caselle nuove
  if (settings_search_) settings_search_->invalidate ();
}

// IC8TEM-Claude (23/12, voce 679): le voci di menu che prima avevano una finestrella loro (rotore) aprono le Impostazioni
// sul riquadro giusto: si sceglie la linguetta che lo contiene e, a finestra impaginata, lo si porta in vista
void Configuration::impl::nbm_show_pending_box ()
{
  if (nbm_pending_box_.isEmpty ()) return;
  auto * box = findChild<QWidget *> (nbm_pending_box_);
  nbm_pending_box_.clear ();
  if (!box) return;
  auto * tabs = ui_->configuration_tabs;
  for (int i = 0; i < tabs->count (); ++i)
    if (tabs->widget (i)->isAncestorOf (box))
      {
        tabs->setCurrentIndex (i);
        nbm::showInnerTabs (box, tabs);   // voce 855
        break;
      }
  QPointer<QWidget> const target {box};
  QTimer::singleShot (0, this, [target] {
      if (!target) return;
      for (auto * p = target->parentWidget (); p; p = p->parentWidget ())
        if (auto * area = qobject_cast<QScrollArea *> (p))
          {
            area->ensureWidgetVisible (target, 20, 20);
            break;
          }
      if (auto * first = target->findChild<QCheckBox *> ()) first->setFocus (Qt::OtherFocusReason);
    });
}

void Configuration::impl::nbm_more_build ()
{
  nbm_more_ = new nbm::CfgMore {settings_, this};
  auto * m = nbm_more_;
  // riquadro di Varie che cambia linguetta: si toglie dal suo layout e lo prende il nuovo
  auto take = [this] (char const * name) -> QGroupBox * {
      auto * box = extras_page_ ? extras_page_->findChild<QGroupBox *> (QLatin1String {name}) : nullptr;
      if (box && box->parentWidget () && box->parentWidget ()->layout ()) box->parentWidget ()->layout ()->removeWidget (box);
      return box;
    };
  auto hrow = [] (std::initializer_list<QWidget *> widgets) {
      auto * w = new QWidget;
      auto * h = new QHBoxLayout {w};
      h->setContentsMargins (0, 0, 0, 0);
      for (auto * x : widgets) h->addWidget (x);
      h->addStretch (1);
      return w;
    };
  auto full_row = [] (QGridLayout * g, QWidget * w) {g->addWidget (w, g->rowCount (), 0, 1, -1);};
  auto label_row = [] (QGridLayout * g, QString const& text, QWidget * w) {
      auto * l = new QLabel {text};
      l->setBuddy (w);
      int const r = g->rowCount ();
      g->addWidget (l, r, 0);
      g->addWidget (w, r, 1, 1, -1);
    };

  // ---- 1. Radio › Dati del RIG: ALC e potenza sotto il ROS ----
  {
    auto * alc = m->check ("NBM/AlcAuto", true, tr ("Lower Vol TX when the radio's ALC works"),
                           tr ("If the radio reports the ALC (CAT or TCI) and it works during TX, NBMODES lowers Vol TX by itself: cleaner signal. Same choice as Tools › TX power and SWR."));
    auto * alcw = m->check ("NBM/AlcWarn", false, tr ("Warn if ALC stays over half scale"),
                            tr ("During TX, if the radio ALC stays over 50% for 3 seconds the status bar warns once per transmission: lower Vol TX (digital modes should not use ALC). Needs power and SWR from CAT"));
    auto * pw = m->check ("NBM/PowerWarn", false, tr ("Warn if power drops under half"),
                          tr ("During TX, if the power read from the radio stays under half of the previous transmission on this band for 3 seconds, the status bar warns once: check antenna, amplifier and cables"));
    // una riga ciascuna: insieme allargavano la linguetta Radio oltre uno schermo da 1024 (voce 692: anche in due)
    full_row (ui_->gridLayout_25, alc);
    full_row (ui_->gridLayout_25, alcw);
    full_row (ui_->gridLayout_25, pw);
    if (auto * box = take ("nbmExtrasAlcBox")) full_row (ui_->gridLayout_25, box);
  }

  // ---- 1b. Radio › Controllo CAT: AGC spento via CAT nei modi MS (voce 679) ----
  // prima si accendeva solo dal pulsante del promemoria e non si spegneva piu' (solo nel .ini). Di serie spenta come
  // prima: chi aggiorna non vede cambiare niente; chi aveva premuto il pulsante la trova gia' spuntata
  {
    auto * agc = m->check ("NBM/AgcAutoCat", false, tr ("AGC off via CAT in MS modes"),
                           tr ("Entering MSK144, FSK441, JT6M, JTMS or ISCAT, NBMODES sends the radio the command to turn the AGC off "
                               "(Hamlib: IC-7300, IC-9700, IC-7610 and other radios that accept it). Unticked: a reminder appears instead, "
                               "unless «Don't show again» was ticked. Same choice as the «Turn AGC off via CAT» button of that reminder."));
    if (auto * cat_layout = qobject_cast<QBoxLayout *> (ui_->CAT_control_group_box->layout ()))
      cat_layout->insertWidget (cat_layout->indexOf (tci_agc_check_box_) + 1, agc);
  }

  // ---- 2. Frequenze: limiti TX per banda (NBM/TxLimits/<banda> = "basso alto" in Hz; vuoto = banda ADIF) ----
  {
    auto * box = new QGroupBox {tr ("TX limits per band")};
    box->setObjectName (QStringLiteral ("nbmTxLimitsBox"));
    box->setToolTip (tr ("NBMODES warns before transmitting outside these limits. Default: the whole band (ADIF). "
                         "Narrow them to your licence; «Band default» goes back to the whole band."));
    auto * band = new QComboBox;
    band->setObjectName (QStringLiteral ("nbmTxLimitsBand"));
    auto mhz = [] {
        auto * s = new QDoubleSpinBox;
        s->setDecimals (6);
        s->setRange (0.001, 260000.);
        s->setSingleStep (0.001);
        s->setSuffix (QStringLiteral (" MHz"));
        return s;
      };
    auto * lo = mhz ();
    lo->setObjectName (QStringLiteral ("nbmTxLimitsLow"));
    auto * hi = mhz ();
    hi->setObjectName (QStringLiteral ("nbmTxLimitsHigh"));
    auto * def = new QPushButton {tr ("Band default")};
    auto * h = new QHBoxLayout {box};
    h->addWidget (new QLabel {tr ("Band:")});
    h->addWidget (band);
    h->addWidget (new QLabel {tr ("from")});
    h->addWidget (lo);
    h->addWidget (new QLabel {tr ("to")});
    h->addWidget (hi);
    h->addWidget (def);
    h->addStretch (1);
    struct Edge {qint64 lo; qint64 hi;};
    auto edges = std::make_shared<QHash<QString, Edge>> ();
    auto custom = std::make_shared<QHash<QString, QString>> ();   // "basso alto" in Hz, vuoto = di serie
    auto raw = std::make_shared<QHash<QString, QString>> ();      // valore letto dal .ini (anche non valido)
    for (int r = 0; r < bands_.rowCount (); ++r)
      {
        auto const name = bands_.data (bands_.index (r, 0)).toString ();
        if (name.isEmpty () || name == Bands::oob ()) continue;
        edges->insert (name, {bands_.data (bands_.index (r, 1), Bands::SortRole).toLongLong (),
                              bands_.data (bands_.index (r, 2), Bands::SortRole).toLongLong ()});
        band->addItem (name);
      }
    auto parse = [] (QString const& s, qint64& a, qint64& b) {
        auto const p = s.split (QLatin1Char {' '}, Qt::SkipEmptyParts);
        if (p.size () != 2) return false;
        a = p[0].toLongLong ();
        b = p[1].toLongLong ();
        return a > 0 && a < b;
      };
    auto show = [=] {
        auto const name = band->currentText ();
        auto e = edges->value (name);
        qint64 a {0}, b {0};
        if (parse (custom->value (name), a, b)) e = {a, b};
        QSignalBlocker b1 {lo}, b2 {hi};
        lo->setValue (e.lo / 1e6);
        hi->setValue (e.hi / 1e6);
      };
    auto edit = [=] {
        auto const name = band->currentText ();
        auto const e = edges->value (name);
        qint64 const a = qRound64 (lo->value () * 1e6);
        qint64 const b = qRound64 (hi->value () * 1e6);
        (*custom)[name] = (a == e.lo && b == e.hi) || a >= b ? QString {} : QStringLiteral ("%1 %2").arg (a).arg (b);
      };
    connect (band, &QComboBox::currentTextChanged, box, show);
    connect (lo, QOverload<double>::of (&QDoubleSpinBox::valueChanged), box, edit);
    connect (hi, QOverload<double>::of (&QDoubleSpinBox::valueChanged), box, edit);
    connect (def, &QPushButton::clicked, box, [=] {(*custom)[band->currentText ()].clear (); show ();});
    for (auto it = edges->cbegin (); it != edges->cend (); ++it)
      {
        auto const name = it.key ();
        m->bind (QStringLiteral ("NBM/TxLimits/") + name, QVariant {},
                 [=] {
                   // non toccato: resta il valore del .ini, anche se non valido (un OK senza cambiamenti non lo toglie)
                   if (custom->value (name) == raw->value (name))
                     return raw->value (name).isEmpty () ? QVariant {} : QVariant {raw->value (name)};
                   qint64 a {0}, b {0};
                   return parse (custom->value (name), a, b) ? QVariant {custom->value (name)} : QVariant {};
                 },
                 [=] (QVariant const& v) {
                   (*custom)[name] = v.toString ();
                   (*raw)[name] = v.toString ();
                   if (band->currentText () == name) show ();
                 });
      }
    show ();
    nbm_freq_bands_layout_->insertWidget (1, box);   // voce 855: sotto «Bande mostrate»
  }

  // ---- 3. Generale › Comportamento: regole TX che prima stavano solo nel .ini ----
  {
    full_row (ui_->gridLayout_8, m->check ("NBM/Fsk441CwId", true, tr ("FSK441 and JT6M: CW ID with the 73, even with «CW ID after 73» off"),
                                           tr ("In FSK441 and JT6M the 73 message carries your call in CW in the last seconds of the period. On by default; off = only if «CW ID after 73» is ticked")));
    full_row (ui_->gridLayout_8, m->check ("NBM/FollowDx", true, tr ("RX frequency follows the DX if it moves (FT8, FT4, Q65)"),
                                           tr ("If the station in DX Call transmits far from the RX frequency, the RX frequency moves to it and its line goes to the right window. The TX frequency does not change")));
    full_row (ui_->gridLayout_8, m->check ("NBM/Fsk441Random", true, tr ("FSK441 random: QSY between 144.360 and 144.370"),
                                           tr ("Entering FSK441 from MSK144 on 144.360 the radio goes to 144.370, and back to 144.360 when you return to MSK144. A different frequency (a sked) is never touched")));
  }

  // ---- 4. Radio › Metodo PTT: blocco della TX fra istanze ----
  {
    auto * on = m->check ("NBM/TxLock/Enabled", false, tr ("Block TX if another instance is transmitting"),
                          tr ("For two or more NBMODES instances (started with --rig-name) that share an antenna, an amplifier or a band: an instance never starts transmitting while another instance of the same lock group is transmitting. Same choice as Tools › Lock TX between instances"));
    auto * group = m->line ("NBM/TxLock/Group", QString {}, QStringLiteral ("antenna 1"),
                            tr ("Only the instances with the same group block each other (capitals and spaces at the ends do not count)"));
    group->setMaxLength (40);
    ui_->formLayout_4->addRow (on);
    ui_->formLayout_4->addRow (tr ("Lock group:"), group);
    connect (on, &QCheckBox::toggled, group, &QWidget::setEnabled);
    connect (m, &nbm::CfgMore::loaded, group, [on, group] {group->setEnabled (on->isChecked ());});
  }

  // ---- 5. Generale: fine del QSO (73 dopo RR73 e RR73 ai deboli), sotto Comportamento ----
  {
    auto * send73 = m->check ("NBM/Send73AfterRr73", true, tr ("Send 73 after RR73"),
                              tr ("FT8/FT4/FT2 auto-sequence: after your RR73 send also a 73 (as WSJT-X). Off: the QSO ends with RR73. Same choice as Accessories › FT8/FT4 in the menu"));
    auto * box = take ("nbmExtrasWeakBox");
    if (!box)
      {
        box = new QGroupBox;
        new QVBoxLayout {box};
      }
    box->setTitle (tr ("End of the QSO (FT8, FT4, FT2)"));
    if (auto * l = qobject_cast<QBoxLayout *> (box->layout ())) l->insertWidget (0, send73);
    ui_->verticalLayout_4->insertWidget (ui_->verticalLayout_4->indexOf (ui_->behaviour_group_box) + 1, box);
  }

  // ---- 7. Segnalazione: server per gli altri programmi, UDP in piu', registro ----
  {
    if (auto * udp = take ("nbmExtrasUdpBox"))
      if (auto * parent = qobject_cast<QBoxLayout *> (ui_->groupBox_4->parentWidget () ? ui_->groupBox_4->parentWidget ()->layout () : nullptr))
        parent->insertWidget (parent->indexOf (ui_->groupBox_4) + 1, udp);
    auto * tci_box = findChild<QGroupBox *> (QStringLiteral ("nbmTciServerGroup"));
    nbm_tci_on_ = m->check ("NBM/TciServer", false, tr ("TCI server on"),
                            tr ("The same switch as Tools › Servers for other programs. If the port is busy the server stays off and the main window says so"));
    if (tci_box)
      if (auto * v = qobject_cast<QBoxLayout *> (tci_box->layout ())) v->insertWidget (1, nbm_tci_on_);
    auto * box = new QGroupBox {tr ("Other servers for other programs")};
    box->setObjectName (QStringLiteral ("nbmOtherServersGroup"));
    auto * g = new QGridLayout {box};
    auto * rig = m->check ("NBM/RigctldServer", false, tr ("rigctld server (Hamlib NET rigctl), port"),
                           tr ("Loggers and other programs use Hamlib model 2 (NET rigctl) on 127.0.0.1: they read and set NBMODES' frequency without opening the radio's CAT port. PTT stays with NBMODES."));
    nbm_rigctld_port_ = m->spin ("NBM/RigctldPort", 4532, 1024, 65535, {}, tr ("A new port takes effect at the next start of NBMODES"));
    nbm_rigctld_port_->setGroupSeparatorShown (false);
    g->addWidget (rig, 0, 0);
    g->addWidget (hrow ({nbm_rigctld_port_, new QLabel {tr ("(new port: at the next start)")}}), 0, 1);
    auto * dx = m->check ("NBM/Feeds/Server", false, tr ("DX cluster server (telnet), port"),
                          tr ("Telnet DX cluster server: «DX de» spots of the stations decoded here and by the radio, for N1MM+, DXLog, Log4OM… (connect the logger to 127.0.0.1 and this port). The same station on the same band is spotted at most every 5 minutes"));
    auto * dx_port = m->spin ("NBM/Feeds/ServerPort", 7300, 1024, 65535);
    dx_port->setGroupSeparatorShown (false);
    auto * dx_lan = m->check ("NBM/Feeds/ServerLan", false, tr ("also from the network"),
                              tr ("Also other computers of the local network can connect (Windows may ask to allow it in the firewall)"));
    g->addWidget (dx, 1, 0);
    g->addWidget (hrow ({dx_port, dx_lan}), 1, 1);
    g->setColumnStretch (1, 1);
    if (auto * parent = qobject_cast<QBoxLayout *> (tci_box && tci_box->parentWidget () ? tci_box->parentWidget ()->layout () : nullptr))
      parent->insertWidget (parent->indexOf (tci_box) + 1, box);
    else
      ui_->verticalLayout_5->addWidget (box);
    full_row (ui_->gridLayout_14, m->check ("NBM/DupeWarn", true, tr ("Warn when calling a station already worked (band and mode)"),
                                            tr ("After a double click on a decode, the status bar says if the call is already in the log on this band and mode. Only a warning: the call goes on as usual")));
    full_row (ui_->gridLayout_14, m->check ("NBM/LogDailyCopy", true, tr ("Daily copy of the log (last 14 days)"),
                                            tr ("Every day, and then every hour, the ADIF log and wsjtx.log are copied to the folder log-copies (one folder per day, the last 14 are kept)")));
  }

  // ---- 8. Log: invio a QRZ e Club Log (Avanzate), TQSL e scarichi giornalieri (Registro e LoTW) ----
  {
    auto * up = new QGroupBox {tr ("Log upload (QRZ, Club Log)")};
    up->setObjectName (QStringLiteral ("nbmLogUploadGroup"));
    auto * v = new QVBoxLayout {up};
    v->addWidget (m->check ("NBM/Upload/Qrz", false, tr ("Upload each QSO to QRZ Logbook"),
                            tr ("As soon as you save a QSO it is sent to QRZ.com. Needs the key of your Logbook: the first time NBMODES asks for it and keeps it in the system keychain")));
    v->addWidget (m->check ("NBM/Upload/ClubLog", false, tr ("Upload each QSO to Club Log"),
                            tr ("As soon as you save a QSO it is sent to Club Log. Needs your Club Log login: the first time NBMODES asks for it and keeps it in the system keychain")));
    ui_->gridLayout_9->addWidget (up, ui_->gridLayout_9->rowCount (), 0);

    auto * box = new QGroupBox {tr ("TQSL and daily downloads")};
    box->setObjectName (QStringLiteral ("nbmTqslGroup"));
    auto * f = new QFormLayout {box};
    auto * path = m->line ("NBM/Upload/TqslPath", QString {}, tr ("found by itself"),
                           tr ("tqsl.exe used to send the log to LoTW. Empty: NBMODES looks for it by itself"));
    auto * browse = new QPushButton {QStringLiteral ("…")};
    connect (browse, &QPushButton::clicked, path, [this, path] {
        auto const file = QFileDialog::getOpenFileName (this, tr ("Where is TQSL (TrustedQSL)?"), path->text ());
        if (!file.isEmpty ()) path->setText (QDir::toNativeSeparators (file));
      });
    auto * prow = new QWidget;
    auto * ph = new QHBoxLayout {prow};
    ph->setContentsMargins (0, 0, 0, 0);
    ph->addWidget (path, 1);
    ph->addWidget (browse);
    f->addRow (tr ("TQSL program:"), prow);
    f->addRow (tr ("TQSL station location:"),
               m->line ("NBM/Upload/TqslLocation", QString {}, tr ("asked at the first upload"),
                        tr ("Name of the Station Location in TQSL used to sign the QSOs sent to LoTW")));
    // IC8TEM-Claude (28/12, voce 797): l'interruttore vero e' la voce di menu, che chiede TQSL e posizione se mancano
    f->addRow (m->check ("NBM/Upload/Lotw", false, tr ("Send the QSOs to LoTW by itself"),
                         tr ("The QSOs are signed by TQSL and sent together, at most once every 30 minutes. A warning appears if it fails, and the QSOs stay in the queue")));
    f->addRow (m->check ("NBM/DailyUpdates", true, tr ("Update CALL3.TXT and LoTW every day"),
                         tr ("Once a day downloads the locators and the list of LoTW users by itself.")));
    f->addRow (m->check ("NBM/G7VRD", true, tr ("Fill in missing locators from G7VRD"),
                         tr ("For decoded callsigns that are missing from CALL3.TXT or have only a 4-character locator, asks the public G7VRD API for the 6-character locator (at most 40 per minute, once a day per callsign) and writes it to CALL3.TXT.")));
    ui_->verticalLayout_7->insertWidget (ui_->verticalLayout_7->indexOf (ui_->groupBox_11) + 1, box);
  }

  // ---- 9. Audio: livello di ricezione sotto la scheda audio ----
  if (auto * rx = take ("nbmExtrasRxLevelBox"))
    ui_->verticalLayout_9->insertWidget (ui_->verticalLayout_9->indexOf (ui_->soundcard_group_box) + 1, rx);

  // ---- 10. Varie: il rotore in un posto solo ----
  if (extras_page_)
    {
      auto * box = new QGroupBox {tr ("Rotator")};
      box->setObjectName (QStringLiteral ("nbmRotorGroup"));
      auto * f = new QFormLayout {box};
      f->addRow (m->check ("NBM/Rotor/On", false, tr ("Turn the antenna on a double click on a decode"),
                           tr ("Double click on a decode: the rotator turns the antenna to the azimuth of the station")));
      auto * proto = m->combo ("NBM/Rotor/Proto", QStringLiteral ("pst"),
                               {{tr ("PstRotator (UDP)"), QStringLiteral ("pst")}, {tr ("Hamlib rotctld (TCP)"), QStringLiteral ("rotctld")}});
      f->addRow (tr ("Protocol:"), proto);
      f->addRow (tr ("Host:"), m->line ("NBM/Rotor/Host", QStringLiteral ("127.0.0.1")));
      auto * port = new QSpinBox;
      port->setObjectName (QStringLiteral ("nbmCfg_NBM_Rotor_Port"));
      port->setRange (1, 65535);
      port->setGroupSeparatorShown (false);
      // senza chiave salvata la porta di serie dipende dal protocollo: un OK senza cambiamenti non deve scriverla
      m->bind (QStringLiteral ("NBM/Rotor/Port"), QVariant {},
               [this, port, proto] {
                 bool const rotctld = proto->currentData ().toString () == QLatin1String {"rotctld"};
                 if (!settings_->contains (QStringLiteral ("NBM/Rotor/Port")) && port->value () == (rotctld ? 4533 : 12040))
                   return QVariant {};
                 return QVariant {port->value ()};
               },
               [port, proto] (QVariant const& v) {
                 bool ok = false;
                 int const p = v.toInt (&ok);
                 bool const rotctld = proto->currentData ().toString () == QLatin1String {"rotctld"};
                 port->setValue (ok && p > 0 ? p : (rotctld ? 4533 : 12040));
               });
      // cambiando protocollo la porta di serie segue (12040 PstRotator, 4533 rotctld), come la voce del menu
      connect (proto, QOverload<int>::of (&QComboBox::currentIndexChanged), port, [port, proto] {
          bool const rotctld = proto->currentData ().toString () == QLatin1String {"rotctld"};
          if (port->value () == (rotctld ? 12040 : 4533)) port->setValue (rotctld ? 4533 : 12040);
        });
      f->addRow (tr ("Port:"), port);
      f->addRow (tr ("Antenna lobe (half width):"),
                 m->spin ("NBM/Rotor/Lobe", 25, 5, 180, QStringLiteral ("°"),
                          tr ("After turning, the status bar warns if the station is outside the antenna lobe")));
      auto * hot = m->check ("NBM/Rotor/Hot/On", false, tr ("Meteor scatter: send the rotator to HOT A or HOT B instead of the direct bearing"),
                             tr ("In MSK144, FSK441, JT6M, JTMS and ISCAT send the rotator to HOT A or HOT B instead of the direct bearing"));
      f->addRow (hot);
      f->addRow (tr ("Hot spot:"), m->combo ("NBM/Rotor/Hot/Side", QStringLiteral ("auto"),
                                             {{tr ("Automatic (best side for sporadic meteors now)"), QStringLiteral ("auto")},
                                              {tr ("HOT A (left of the path)"), QStringLiteral ("A")},
                                              {tr ("HOT B (right of the path)"), QStringLiteral ("B")}}));
      auto * method = m->combo ("NBM/Rotor/Hot/Method", QStringLiteral ("ams"),
                                {{tr ("AMS Bulletin 203 table (as WSJT-X)"), QStringLiteral ("ams")},
                                 {tr ("Geometric: distance from the path line"), QStringLiteral ("km")}});
      f->addRow (tr ("Method:"), method);
      auto * km = m->spin ("NBM/Rotor/Hot/Km", 150, 10, 400, tr (" km"),
                           tr ("Distance of the hot spots from the middle of the path, at right angles (W8WN: 50–150 km)"));
      f->addRow (tr ("Distance from the path:"), km);
      f->addRow (tr ("Trail height:"), m->spin ("NBM/Rotor/Hot/LayerKm", 90, 70, 130, tr (" km"),
                                                tr ("Mean height of the meteor trails (E layer): it changes only the elevation shown, not the azimuth")));
      auto km_follow = [km, method] {km->setEnabled (method->currentData ().toString () == QLatin1String {"km"});};
      connect (method, QOverload<int>::of (&QComboBox::currentIndexChanged), km, km_follow);
      connect (m, &nbm::CfgMore::loaded, km, km_follow);
      if (auto * v = qobject_cast<QBoxLayout *> (extras_page_->layout ()))
        {
          int at = v->count ();
          if (at > 0 && v->itemAt (at - 1)->spacerItem ()) --at;   // prima dello spazio finale
          v->insertWidget (at, box);
        }
    }

  // ---- subito dopo: aspetto in Generale › Display ----
  {
    QVector<QPair<QString, QVariant>> themes;
    for (auto const& name : nbm::themeNames ()) themes.push_back ({nbm::themeLabel (name), name});
    label_row (ui_->gridLayout_4, tr ("Theme:"), m->combo ("NBM/Theme", nbm::defaultThemeName (), themes,
                                                           tr ("Colours of the whole program. Changes at once, without restart. Same choice as View › Appearance › Theme")));
    full_row (ui_->gridLayout_4, m->check ("NBM/PrefixBesideCountry", false, tr ("Country prefix beside the name"),
                                           tr ("Writes the country prefix before the country name on the decoded lines (IT9 Sicily).")));
    full_row (ui_->gridLayout_4, m->check ("NBM/MenuTips", true, tr ("Menu tooltips"),
                                           tr ("Shows these explanations when the pointer rests on a menu entry.")));
    // IC8TEM-Claude (30/12, voce 854, IZ7NLJ): carattere e allineamento dell'elenco delle frequenze (BandComboBox::setListLook)
    {
      auto * row = new QWidget;
      auto * h = new QHBoxLayout {row};
      h->setContentsMargins (0, 0, 0, 0);
      auto * pick = new QPushButton;
      pick->setObjectName (QStringLiteral ("nbmCfg_NBM_FreqList_Font"));
      pick->setToolTip (tr ("Font of the list of frequencies that opens from the band box. The button on the right goes back to the program's font."));
      auto * back = new QToolButton;
      back->setObjectName (QStringLiteral ("nbmCfgFreqListFontReset"));
      back->setText (QStringLiteral ("↺"));
      back->setToolTip (tr ("Same as the program"));
      back->setAccessibleName (back->toolTip ());
      h->addWidget (pick, 1);
      h->addWidget (back);
      auto show = [this, pick, back] (QString const& font) {
          QFont f;
          bool const own = !font.isEmpty () && f.fromString (font);
          pick->setProperty ("nbmFont", own ? font : QString {});
          pick->setText (own ? QStringLiteral ("%1, %2").arg (f.family ()).arg (f.pointSize ()) : tr ("Same as the program"));
          back->setEnabled (own);
        };
      show ({});
      connect (pick, &QPushButton::clicked, this, [this, pick, show] {
          QFont f = next_font_;
          f.fromString (pick->property ("nbmFont").toString ());
          bool ok = false;
          f = QFontDialog::getFont (&ok, f, this, tr ("Font of the frequency list"));
          if (ok) show (f.toString ());
        });
      connect (back, &QToolButton::clicked, this, [show] {show ({});});
      m->bind (QStringLiteral ("NBM/FreqList/Font"), QString {}, [pick] {return pick->property ("nbmFont");},
               [show] (QVariant const& v) {show (v.toString ());});
      label_row (ui_->gridLayout_4, tr ("Font of the frequency list:"), row);
    }
    label_row (ui_->gridLayout_4, tr ("Alignment of the frequency list:"),
               m->combo ("NBM/FreqList/Align", QStringLiteral ("right"),
                         {{tr ("To the right"), QStringLiteral ("right")}, {tr ("To the left"), QStringLiteral ("left")}, {tr ("Centred"), QStringLiteral ("center")}},
                         tr ("Where the rows are placed in the list of frequencies that opens from the band box.")));
  }

  // ---- subito dopo: Fox/Hound in Avanzate › Attivita' operative speciali ----
  {
    full_row (ui_->gridLayout_15, m->check ("NBM/HoundAuto", true, tr ("Automatic Hound when a Fox is heard"),
                                            tr ("In normal FT8, when a DXpedition Fox is decoded switch to Hound without changing the radio frequency, and go back to normal FT8 when the QSO with the Fox is over. TX is never enabled automatically.")));
    full_row (ui_->gridLayout_15, m->check ("NBM/HoundFreqWarn", true, tr ("Warn when Hound is on the FT8 calling frequency"),   // voce 817
                                            tr ("Hound or SuperHound on with the radio on the normal FT8 calling frequency (for example 14.074 MHz): a message says so, once. It changes nothing by itself.")));
    full_row (ui_->gridLayout_15, m->check ("NBM/SuperFoxProbe", QThread::idealThreadCount () >= 4,   // = nbm::cpuCount (), che sta fuori dalla libreria
                                            tr ("Recognize SuperFox in normal FT8"),
                                            tr ("In normal FT8 also try the SuperFox decoder in the first (even) periods. Uses some more CPU every 30 seconds.")));
  }

  // ---- subito dopo: Avanzate › Varie (orologio, disegno della cascata, decoder) e JT65 ----
  {
    auto * f = ui_->formLayout_10;
    f->addRow (tr ("NTP server:"), m->line ("NBM/NtpServer", QStringLiteral ("pool.ntp.org"), QStringLiteral ("pool.ntp.org"),
                                            tr ("Server to compare the PC clock with (right click on the clock offers the same choice)")));
    f->addRow (m->check ("NBM/ClockFixAuto", true, tr ("Correct the clock used by NBMODES automatically"),
                         tr ("Corrects the time used by NBMODES by itself: from NTP, or from the DT of the decodes when no NTP server answers. The Windows clock does not change.")));
    f->addRow (tr ("Waterfall drawing:"), m->combo ("NBM/GpuWaterfall", 0,
                                                    {{tr ("Automatic (GPU if suitable)"), 0}, {tr ("Always with the GPU"), 1}, {tr ("Always with the CPU"), 2}},
                                                    tr ("Who draws the waterfall: graphics card or processor. Change it only if the waterfall stutters.")));
    // il secondo decoder FSK441 passa da Comportamento a qui: e' una scelta del decoder (Comportamento era il riquadro piu' pieno)
    if (nbm_fsk441_n_)
      {
        ui_->gridLayout_8->removeWidget (nbm_fsk441_n_);
        f->addRow (nbm_fsk441_n_);
      }
    f->addRow (m->check ("NBM/Late/Mshv", true, tr ("Late phase: MSHV engine"),
                         tr ("Used only with the late phase on (Decode menu). Off saves CPU on old PCs")));
    ui_->formLayout_11->addRow (tr ("JT65: maximum decodes per period:"),
                                m->combo ("NBM/Jt65MaxDecodes", 0, {{tr ("All"), 0}, {QStringLiteral ("4"), 4}, {QStringLiteral ("8"), 8},
                                                                     {QStringLiteral ("16"), 16}, {QStringLiteral ("32"), 32}},
                                          tr ("JT65 stops after this many decodes in one period (as MSHV «Max decoded signals»): on slow computers the decoder finishes in time. All = no limit")));
  }
}

bool Configuration::impl::nbm_tci_server_port_ok (bool show)
{
  if (!nbm_tci_params_) return true;
  int const port = nbm_tci_params_->params ().port;
  int const saved = settings_->value ("NBM/TciServerPort", nbm::tcirelay::kDefaultPort).toInt ();
  int const radio = nbm::tcirelay::localRadioTciPort (rig_share_key (gather_rig_data ()));
  // voce 526: porta rigctld e server acceso dai controlli della pagina (non ancora salvati), se ci sono
  int const rigctld = nbm_rigctld_port_ ? nbm_rigctld_port_->value () : settings_->value ("NBM/RigctldPort", 4532).toInt ();
  bool const tci_on = nbm_tci_on_ ? nbm_tci_on_->isChecked () : settings_->value ("NBM/TciServer", false).toBool ();
  // voce 525 seguito: il controllo (e la scritta rossa) e' quello dei campi condivisi con la finestrina del menu
  auto const why = nbm_tci_params_->check (radio, rigctld, saved, settings_->value ("NBM/TciServerLan", false).toBool (),
                                          tci_on);
  if (why.isEmpty ()) return true;
  // revisione: a server spento e porta invariata solo la scritta rossa (OK non si blocca per un server che non si usa,
  // per esempio un secondo NBMODES che ha come radio TCI proprio il server del primo)
  if (port == saved && !tci_on) return true;
  LOG_INFO ("Impostazioni: porta del server TCI " << port << " rifiutata: " << why.toStdString ());
  if (show)
    {
      find_tab (nbm_tci_params_->portField ());
      MessageBox::critical_message (this, tr ("TCI server for other programs"), why);
    }
  return false;
}

bool Configuration::impl::validate ()
{
  auto const primary_invalid = update_udp_destination_error (ui_->udp_server_line_edit, ui_->udp_server_error_label);
  auto const adif_invalid = update_udp_destination_error (ui_->n1mm_server_name_line_edit, ui_->n1mm_server_error_label);
  if (primary_invalid || adif_invalid)
    {
      find_tab (primary_invalid ? ui_->udp_server_line_edit : ui_->n1mm_server_name_line_edit);
      auto error = primary_invalid ? ui_->udp_server_error_label : ui_->n1mm_server_error_label;
      // Focus scrolling and the expanded layout must settle before revealing the explanation.
      QTimer::singleShot (0, this, [this, error] {
          if (error->isVisible ())
            if (auto scroll = SettingsDialogLayout::pageScrollArea (ui_->reporting_tab))
              scroll->ensureWidgetVisible (error);
        });
      return false;
    }

  // IC8TEM-Claude (19/12, voce 525): porta del server TCI per gli altri programmi
  if (!nbm_tci_server_port_ok (true)) return false;

  auto const radio_error = validate_radio_settings ();

  // Latitude/longitude are conventional signed decimal degrees.  Allow both
  // fields to be empty (legacy/grid-only configuration), but if either is
  // supplied require a complete, in-range pair before accepting Settings.
  auto const latitude_text = ui_->latitude_line_edit->text ().trimmed ();
  auto const longitude_text = ui_->longitude_line_edit->text ().trimmed ();
  if (!latitude_text.isEmpty () || !longitude_text.isEmpty ())
    {
      if (!ui_->latitude_line_edit->hasAcceptableInput ()
          || !ui_->longitude_line_edit->hasAcceptableInput ())
        {
          find_tab (ui_->latitude_line_edit);
          MessageBox::critical_message (this, tr ("Invalid station coordinates"),
                                        tr ("Latitude must be between -90 and +90 degrees, "
                                            "and longitude between -180 and +180 degrees."));
          return false;
        }
    }

  // Do not rely on editingFinished having synchronized My Grid with the
  // coordinate fields before OK is clicked.  A valid coordinate pair must
  // lie inside the displayed six-character locator.
  if (!latitude_text.isEmpty () && !longitude_text.isEmpty ())
    {
      bool lat_ok {false};
      bool lon_ok {false};
      auto lat = latitude_text.toDouble (&lat_ok);
      auto lon = longitude_text.toDouble (&lon_ok);
      QString coordinate_grid;
      auto grid = ui_->grid_line_edit->text ().trimmed ().left (6);
      if (grid.size () < 6) grid += "mm";
      if (lat_ok && lon_ok && coordinates_to_grid (lat, lon, coordinate_grid)
          && coordinate_grid.compare (grid, Qt::CaseInsensitive) != 0)
        {
          find_tab (ui_->grid_line_edit);
          MessageBox::critical_message (this, tr ("Inconsistent station location"),
                                        tr ("Latitude and longitude must lie within the My Grid locator."));
          return false;
        }
    }

  if (ui_->sound_input_combo_box->currentIndex () < 0
      && next_audio_input_device_.isNull ())
    {
      find_tab (ui_->sound_input_combo_box);
      MessageBox::critical_message (this, tr ("Invalid audio input device"));
      return false;
    }

  if (ui_->sound_input_channel_combo_box->currentIndex () < 0
      && next_audio_input_device_.isNull ())
    {
      find_tab (ui_->sound_input_combo_box);
      MessageBox::critical_message (this, tr ("Invalid audio input device"));
      return false;
    }

  if (ui_->sound_output_combo_box->currentIndex () < 0
      && next_audio_output_device_.isNull ())
    {
      find_tab (ui_->sound_output_combo_box);
      MessageBox::information_message (this, tr ("Invalid audio output device"));
      // don't reject as we can work without an audio output
    }

  if (RadioValidationError::invalid_ptt_method == radio_error)
    {
      find_tab (ui_->PTT_method_button_group->checkedButton ());
      MessageBox::critical_message (this, tr ("Invalid PTT method"));
      return false;
    }

  if (RadioValidationError::invalid_ptt_port == radio_error)
    {
      find_tab (ui_->PTT_port_combo_box);
      MessageBox::critical_message (this, tr ("Invalid PTT port"));
      return false;
    }

  if (RadioValidationError::invalid_footswitch_port == radio_error)
    {
      find_tab (ui_->footswitch_port_combo_box);
      MessageBox::critical_message (this, tr ("Invalid footswitch port"),
                                    tr ("Select a serial port for the footswitch that is not "
                                        "used for CAT or PTT."));
      return false;
    }

  if (ui_->rbField_Day->isEnabled () && ui_->rbField_Day->isChecked () &&
      !ui_->Field_Day_Exchange->hasAcceptableInput ())
    {
      find_tab (ui_->Field_Day_Exchange);
      MessageBox::critical_message (this, tr ("Invalid Contest Exchange")
                                    , tr ("You must input a valid ARRL Field Day exchange"));
      return false;
    }

  if (ui_->rbRTTY_Roundup->isEnabled () && ui_->rbRTTY_Roundup->isChecked () &&
      !ui_->RTTY_Exchange->hasAcceptableInput ())
    {
      find_tab (ui_->RTTY_Exchange);
      MessageBox::critical_message (this, tr ("Invalid Contest Exchange")
                                    , tr ("You must input a valid ARRL RTTY Roundup exchange"));
      return false;
    }

  if (dns_lookup_id_ > -1)
    {
      find_tab (ui_->udp_server_line_edit);
      MessageBox::information_message (this, tr ("Pending DNS lookup, please try again later"));
      return false;
    }

  return true;
}

int Configuration::impl::exec ()
{
  // macros can be modified in the main window
  next_macros_.setStringList (macros_.stringList ());

  // voce 427: le macro Tx1-Tx7 si rileggono a ogni apertura (il numero progressivo sale coi QSO registrati)
  if (nbm_tx_macros_panel_)
    {
      auto const r = ui_->region_combo_box->currentData (Qt::EditRole).value<IARURegions::Region> ();
      nbm_tx_macros_panel_->load (settings_, r == IARURegions::ALL ? -1 : int (r) - int (IARURegions::R1),
                                  nbm_current_activity (), ui_->Field_Day_Exchange->text (),
                                  ui_->RTTY_Exchange->text (), ui_->miles_check_box->isChecked ());
      nbm_tx_macros_panel_->setMyStation (ui_->callsign_line_edit->text (), ui_->grid_line_edit->text ());
    }

  have_rig_ = rig_active_;	// record that we started with a rig open
  cat_open_hide ();   // voce 556: via la durata del Test CAT dell'altra volta
  saved_rig_params_ = rig_params_; // used to detect changes that
                                   // require the Transceiver to be
                                   // re-opened
  rig_changed_ = false;

  // IC8TEM-Claude (4/12, impostazioni e decodifiche): tutto quello che segue gira nel thread
  // dell'interfaccia prima che la finestra compaia; si misura, perche' su un PC lento questo blocco
  // ferma cascata e decodifiche (vedi MainWindow::on_actionSettings_triggered)
  QElapsedTimer prepare_timer;
  prepare_timer.start ();
  // pick up USB serial adapters plugged in since the dialog was last shown
  refresh_serial_ports ();   // una sola lettura, usata da piede, CAT e PTT
  auto const ports_ms = prepare_timer.elapsed ();
  // voce 604: chiave di Wavelog non letta all'avvio perche' manca l'indirizzo: qui serve alla sua casella
  if (cloudLogApiKeyReader_.atSettings ())
    cloudLogApiKey_ = cloudLogApiKeyStored_ = g_secret_load (cloudLogKeyAccount_);
  fill_port_combo_box (ui_->footswitch_port_combo_box);

  nbm_more_ensure ();   // voce 526: prima di initialize_models, che poi li carica
  initialize_models ();
  auto const models_ms = prepare_timer.elapsed () - ports_ms;
  nbm_apply_prefill ();
  LOG_INFO (QString {"Impostazioni: preparazione %1 ms (porte seriali %2 ms, %3 porte; valori %4 ms)"}
            .arg (prepare_timer.elapsed ()).arg (ports_ms).arg (serial_ports_.size ()).arg (models_ms));

  if (cat_auto_detect_on_show_)
    {
      cat_auto_detect_on_show_ = false;
      QTimer::singleShot (300, this, [this] {cat_auto_detect ();});
    }

  return QDialog::exec();
}

void Configuration::request_cat_auto_detect ()
{
  m_->cat_auto_detect_on_show_ = true;
  m_->ui_->configuration_tabs->setCurrentIndex (1);
}

// IC8TEM-Claude (4/12, registro IQ6TC FTDX-10): la radio non risponde al CAT («0 chars»). Si provano,
// con Hamlib, velocità, handshake e RTS sulla porta configurata finché la radio dice la sua frequenza, poi
// (solo con il consenso dell'utente) le altre porte COM, e si propone il risultato. Le prove girano in un
// thread di lavoro; il controllo normale della radio resta chiuso intanto (open_rig/have_rig lo rifiutano).
void Configuration::impl::cat_auto_detect ()
{
  if (cat_auto_detect_running_ || !isVisible ()) return;
  auto const rig = ui_->rig_combo_box->currentText ();
  auto const caps = transceiver_factory_.supported_transceivers ().value (rig);
  if (TransceiverFactory::Capabilities::serial != transceiver_factory_.CAT_port_type (rig)
      || !caps.model_number_ || caps.model_number_ >= 99899u)
    {
      MessageBox::information_message (this, tr ("The automatic search works only for radios controlled by Hamlib "
                                                  "through a serial (COM) port."));
      return;
    }
  auto const params = gather_rig_data ();
  if (tx_inhibit_blocks_rig_restart (params, true))
    {
      warn_tx_inhibit_restart_blocked ();
      return;
    }

  CatAutoDetect::Settings current;
  current.port = params.serial_port.trimmed ();
  current.baud = params.baud;
  current.data_bits = params.data_bits;
  current.stop_bits = params.stop_bits;
  current.handshake = params.handshake;
  current.rts = params.force_rts ? (params.rts_high ? CatAutoDetect::Rts::high : CatAutoDetect::Rts::low)
                                 : CatAutoDetect::Rts::unset;
  current.force_dtr = params.force_dtr;
  current.dtr_high = params.dtr_high;

  // PTT su DTR/RTS: sulla stessa porta del CAT quella linea non si forza e Hamlib la tiene bassa; su un'altra
  // porta, quella porta non si apre affatto (aprirla potrebbe mandare in trasmissione la radio)
  bool const serial_ptt = TransceiverFactory::PTT_method_DTR == params.ptt_type
    || TransceiverFactory::PTT_method_RTS == params.ptt_type;
  auto const ptt_port = params.ptt_port.trimmed ();
  bool const ptt_on_cat_port = serial_ptt && (ptt_port.isEmpty () || "None" == ptt_port || ptt_port == current.port);
  QString const ptt_reserved = serial_ptt && !ptt_on_cat_port ? ptt_port : QString {};
  auto const ptt_line = !ptt_on_cat_port ? CatAutoDetect::PttLine::none
    : TransceiverFactory::PTT_method_RTS == params.ptt_type ? CatAutoDetect::PttLine::rts : CatAutoDetect::PttLine::dtr;

  QStringList ports;
  for (auto const& info : QSerialPortInfo::availablePorts ())
    {
      if (info.portName ().contains ("NULL")) continue;
      ports << info.systemLocation ().remove (QRegularExpression {R"(^\\\\\.\\)"});
    }
  std::sort (ports.begin (), ports.end (), [] (QString const& a, QString const& b) {return serial_port_name_less (a, b);});

  auto const own_list = CatAutoDetect::candidates_on_port (current, ptt_line);
  auto const other_list = CatAutoDetect::candidates_other_ports (current, ports, ptt_reserved);
  if (own_list.isEmpty () && other_list.isEmpty ())
    {
      MessageBox::information_message (this, tr ("No serial port to try: connect the radio and choose its CAT port."));
      return;
    }
  QString skipped;
  if (!ptt_reserved.isEmpty ())
    {
      skipped = tr ("\n\nThe PTT port %1 is not tried, so the radio cannot transmit.").arg (ptt_reserved);
    }
  // le altre porte si aprono solo con un consenso esplicito: aprire una porta può muovere per un istante
  // le sue linee RTS/DTR, e una di quelle porte potrebbe essere il PTT della radio
  auto const consent_other_ports = [&] (bool after_failure) {
      QStringList names;
      for (auto const& s : other_list) if (!names.contains (s.port)) names << s.port;
      auto const title = after_failure ? tr ("The radio did not answer on %1. Try the other serial ports?").arg (current.port)
                                       : tr ("Try the serial ports?");
      return MessageBox::Yes == MessageBox::query_message (this, title,
          tr ("Ports to try: %1.\n\nOpening a serial port can move its RTS and DTR lines for an instant: if one of these "
              "ports keys a radio (for example a second USB port of the radio set for PTT), the radio could transmit "
              "for a moment. If in doubt, turn the power down or connect a dummy load first.%2")
          .arg (names.join (", ")).arg (skipped));
    };

  QList<CatAutoDetect::Settings> first_list {own_list};
  bool other_ports_done {false};
  if (first_list.isEmpty ())
    {
      if (!consent_other_ports (false)) return;
      first_list = other_list;
      other_ports_done = true;
    }
  else if (MessageBox::Yes != MessageBox::query_message (this, tr ("Search the CAT settings automatically?"),
                                                         tr ("Up to %1 combinations of speed, handshake and RTS will be tried on %2 "
                                                             "(at most a few minutes; you can stop at any time). "
                                                             "The radio must be on and connected, and no other program may use its port. "
                                                             "Radio control stays closed during the search. Nothing is transmitted.%3")
                                                         .arg (first_list.size ()).arg (current.port).arg (skipped)))
    {
      return;
    }

  // la calibrazione azzera rig_active_ senza fermare la radio: se le connessioni ci sono ancora, la radio
  // tiene ancora la porta e va chiusa davvero
  bool const was_active = rig_active_ || !rig_connections_.isEmpty ();
  if (was_active) rig_active_ = true;
  close_rig ();
  cat_auto_detect_running_ = true;
  cat_auto_detect_button_->setEnabled (false);

  // il controllo normale della radio chiude la porta nel suo thread: la prima prova aspetta che abbia finito
  // (una chiamata bloccante accodata dopo stop_transceiver), così la porta è davvero libera
  QPointer<QObject> barrier;
  if (was_active && transceiver_thread_)
    {
      barrier = new QObject;
      barrier->moveToThread (transceiver_thread_);
    }

  auto const model = caps.model_number_;
  auto const run_phase = [&] (QList<CatAutoDetect::Settings> const& list) {
      auto const cancel = std::make_shared<std::atomic<bool>> (false);
      QProgressDialog progress {tr ("Searching the CAT settings..."), tr ("Stop"), 0, list.size (), this};
      progress.setWindowTitle (tr ("Find CAT settings"));
      progress.setWindowModality (Qt::WindowModal);
      progress.setMinimumDuration (0);
      progress.setAutoClose (false);
      progress.setAutoReset (false);
      progress.setMinimumWidth (420);
      progress.setValue (0);
      // Ferma non nasconde la finestra: resta visibile (e modale) finché la prova in corso non è finita
      auto * stop_button = new QPushButton {tr ("Stop")};
      progress.setCancelButton (stop_button);
      QObject::disconnect (&progress, SIGNAL (canceled ()), &progress, SLOT (cancel ()));
      QPointer<QProgressDialog> dialog {&progress};
      QPointer<QPushButton> stop {stop_button};
      auto const stopping = [cancel, dialog, stop] {
          cancel->store (true);
          if (stop) stop->setEnabled (false);
          if (dialog)
            {
              dialog->setLabelText (tr ("Stopping after the current try..."));
              if (!dialog->isVisible ()) dialog->show ();
            }
        };
      connect (&progress, &QProgressDialog::canceled, this, stopping);
      connect (&progress, &QDialog::rejected, this, stopping);

      QFutureWatcher<CatAutoDetect::Result> watcher;
      QEventLoop loop;
      connect (&watcher, &QFutureWatcher<CatAutoDetect::Result>::finished, &loop, &QEventLoop::quit);
      QPointer<QObject> wait_on {barrier};
      barrier.clear ();
      watcher.setFuture (QtConcurrent::run ([model, list, cancel, dialog, wait_on] {
            if (wait_on)
              {
                QMetaObject::invokeMethod (wait_on.data (), [] {}, Qt::BlockingQueuedConnection);
              }
            return CatAutoDetect::run (model, list, *cancel, [dialog, cancel] (int done, int total, QString const& what) {
                QMetaObject::invokeMethod (qApp, [dialog, cancel, done, total, what] {
                    if (dialog && !cancel->load ())
                      {
                        dialog->setMaximum (total);
                        dialog->setValue (done);
                        dialog->setLabelText (tr ("Try %1 of %2:\n%3").arg (done).arg (total).arg (what));
                      }
                  }, Qt::QueuedConnection);
              });
          }));
      progress.show ();
      if (!watcher.isFinished ()) loop.exec ();
      progress.hide ();
      if (wait_on) wait_on->deleteLater ();
      return nbm::safeResult (watcher, CatAutoDetect::Result {}, "Ricerca della radio");   // voce 551
    };

  auto result = run_phase (first_list);
  if (!result.found && !result.cancelled && !other_ports_done && !other_list.isEmpty () && isVisible ()
      && consent_other_ports (true))
    {
      auto const more = run_phase (other_list);
      auto busy = result.busy_ports;
      for (auto const& p : more.busy_ports) if (!busy.contains (p)) busy << p;
      auto const tried = result.tried + more.tried;
      result = more;
      result.busy_ports = busy;
      result.tried = tried;
    }
  if (barrier) barrier->deleteLater ();
  cat_auto_detect_running_ = false;

  if (result.found)
    {
      auto const& s = result.settings;
      if (MessageBox::Yes == MessageBox::query_message (this, tr ("The radio answered."),
                                                        tr ("Working settings:\n%1\n\nFrequency read from the radio: %2 MHz\n\nApply them?")
                                                        .arg (CatAutoDetect::describe (s))
                                                        .arg (result.frequency_hz / 1e6, 0, 'f', 6)))
        {
          ui_->CAT_port_combo_box->setCurrentText (s.port);
          if (ui_->CAT_port_combo_box->currentText () != s.port) ui_->CAT_port_combo_box->setEditText (s.port);
          ui_->CAT_serial_baud_combo_box->setCurrentText (QString::number (s.baud));
          if (auto * b = ui_->CAT_handshake_button_group->button (s.handshake)) b->setChecked (true);
          if (auto * b = ui_->CAT_stop_bits_button_group->button (s.stop_bits)) b->setChecked (true);
          if (CatAutoDetect::PttLine::rts != s.ptt_line)
            {
              ui_->force_RTS_combo_box->setCurrentIndex (CatAutoDetect::Rts::high == s.rts ? 1
                                                         : CatAutoDetect::Rts::low == s.rts ? 2 : 0);
            }
          if (CatAutoDetect::PttLine::dtr != s.ptt_line)
            {
              ui_->force_DTR_combo_box->setCurrentIndex (s.force_dtr ? (s.dtr_high ? 1 : 2) : 0);
            }
          set_rig_invariants ();
          on_test_CAT_push_button_clicked ();
          // se il Test CAT non è partito (per esempio un'altra impostazione non valida), la radio che era
          // collegata non deve restare chiusa
          if (was_active && !rig_active_) open_rig (true);
          set_rig_invariants ();
          return;
        }
    }
  else if (!result.cancelled)
    {
      QString detail;
      if (!result.busy_ports.isEmpty ())
        {
          detail = tr ("Windows refuses to open %1: another program is using it (or an earlier copy of this program "
                       "did not release it). Close the other program, or restart the PC, and try again.\n\n")
            .arg (result.busy_ports.join (", "));
        }
      detail += tr ("Check on the radio: CAT speed (e.g. CAT RATE), CAT RTS (set it OFF), CAT time-out, "
                    "that the USB cable is the radio's own and the radio is on. Then try again.");
      MessageBox::warning_message (this, tr ("The radio did not answer with any of %1 settings tried.").arg (result.tried),
                                   detail);
    }
  if (was_active) open_rig (true);
  set_rig_invariants ();
}

void Configuration::nbm_qo100_status (QVariantMap const& status)
{
  if (m_->qo100_page_) m_->qo100_page_->setStatus (status);
}

nbm::CpuLoadPage * Configuration::nbm_cpu_load_page () const
{
  return m_->cpu_load_page_;
}

// IC8TEM-Claude (19/12, voce 531, IT9SVJ): righe della linguetta «CPU LOAD» agganciate alle caselle di questa stessa finestra
// (live): cambiano subito la casella originale e la seguono quando la cambia l'operatore; l'OK le salva come sempre
void Configuration::impl::nbm_cpu_load_bind_own ()
{
  auto own = [this] (char const * id, QCheckBox * box) {
      if (!box || !cpu_load_page_) return;
      QString const key = QLatin1String {id};
      cpu_load_page_->bind (key, nbm::CpuLoadPage::Binding {
          [box] {return int (box->isChecked ());},
          [box] (int v) {if (box->isChecked () != (v != 0)) box->setChecked (v != 0);},
          true});
      connect (box, &QCheckBox::toggled, cpu_load_page_, [this, key] {cpu_load_page_->sourceChanged (key);});
    };
  own ("psk_spot", ui_->psk_reporter_check_box);
  own ("cloudlog", ui_->cbCloudlogRadio);
  own ("fsk441_n", nbm_fsk441_n_);
  if (extras_page_) own ("priority", extras_page_->findChild<QCheckBox *> (QStringLiteral ("nbmProcPriority")));
  // IC8TEM-Claude (19/12, voce 531, IT9SVJ, revisione): NB-smart si aggancia alla casella della linguetta QO-100, non alla
  // chiave: il save del QO-100 (dopo quello di CPU LOAD) riscriveva la chiave col valore della sua casella
  if (qo100_page_) own ("nb_smart", qo100_page_->findChild<QCheckBox *> (QStringLiteral ("nbmQo100NbSmart")));
}

void Configuration::nbm_set_prefill (QVariantMap const& values) {m_->nbm_prefill_ = values;}
QVariantMap Configuration::nbm_prefill () const {return m_->nbm_prefill_;}

void Configuration::impl::nbm_apply_prefill ()
{
  if (nbm_prefill_.isEmpty ()) return;
  auto const v = nbm_prefill_;
  nbm_prefill_.clear ();
  if (v.contains ("callsign")) ui_->callsign_line_edit->setText (v["callsign"].toString ());
  if (v.contains ("grid")) ui_->grid_line_edit->setText (v["grid"].toString ());
  if (v.contains ("rig"))
    {
      auto const i = ui_->rig_combo_box->findText (v["rig"].toString (), Qt::MatchFixedString);
      if (i >= 0) ui_->rig_combo_box->setCurrentIndex (i);
    }
  if (v.contains ("cat_port")) ui_->CAT_port_combo_box->setCurrentText (v["cat_port"].toString ());
  if (v.contains ("cat_baud")) ui_->CAT_serial_baud_combo_box->setCurrentText (v["cat_baud"].toString ());
  if (v.contains ("ptt"))
    {
      static QMap<QString, int> const ids {{"VOX", TransceiverFactory::PTT_method_VOX}, {"CAT", TransceiverFactory::PTT_method_CAT},
                                           {"DTR", TransceiverFactory::PTT_method_DTR}, {"RTS", TransceiverFactory::PTT_method_RTS}};
      auto const id = ids.value (v["ptt"].toString (), -1);
      if (id >= 0 && ui_->PTT_method_button_group->button (id)) ui_->PTT_method_button_group->button (id)->setChecked (true);
    }
  if (v.contains ("audio_in"))
    {
      next_audio_input_device_ = find_audio_device (QAudio::AudioInput, ui_->sound_input_combo_box, v["audio_in"].toString ());
      update_audio_channels (ui_->sound_input_combo_box, ui_->sound_input_combo_box->currentIndex (), ui_->sound_input_channel_combo_box, false);
    }
  if (v.contains ("audio_out"))
    {
      next_audio_output_device_ = find_audio_device (QAudio::AudioOutput, ui_->sound_output_combo_box, v["audio_out"].toString ());
      update_audio_channels (ui_->sound_output_combo_box, ui_->sound_output_combo_box->currentIndex (), ui_->sound_output_channel_combo_box, true);
    }
  // IC8TEM-Claude (4/12, import impostazioni): voci in piu' per l'importazione da WSJT-X / JTDX / MSHV.
  // Tutto finisce solo nei controlli del dialogo: si salva con OK, Annulla scarta.
  if (v.contains ("audio_in_channel"))
    {
      next_audio_input_channel_ = AudioDevice::fromString (v["audio_in_channel"].toString ());
      ui_->sound_input_channel_combo_box->setCurrentIndex (next_audio_input_channel_);
    }
  if (v.contains ("audio_out_channel"))
    {
      next_audio_output_channel_ = AudioDevice::fromString (v["audio_out_channel"].toString ());
      ui_->sound_output_channel_combo_box->setCurrentIndex (next_audio_output_channel_);
    }
  if (v.contains ("region"))
    {
      auto const i = ui_->region_combo_box->findData (QVariant::fromValue (static_cast<IARURegions::Region> (v["region"].toInt ())), Qt::EditRole);
      if (i >= 0) ui_->region_combo_box->setCurrentIndex (i);
    }
  auto check_button = [] (QButtonGroup * group, QVariant const& id) {
      if (auto * b = group->button (id.toInt ())) b->setChecked (true);
    };
  if (v.contains ("data_bits")) check_button (ui_->CAT_data_bits_button_group, v["data_bits"]);
  if (v.contains ("stop_bits")) check_button (ui_->CAT_stop_bits_button_group, v["stop_bits"]);
  if (v.contains ("handshake")) check_button (ui_->CAT_handshake_button_group, v["handshake"]);
  if (v.contains ("split_mode")) check_button (ui_->split_mode_button_group, v["split_mode"]);
  if (v.contains ("ptt_port")) ui_->PTT_port_combo_box->setCurrentText (v["ptt_port"].toString ());
  if (v.contains ("poll_interval")) ui_->CAT_poll_interval_spin_box->setValue (v["poll_interval"].toInt () & 0x7fff);
  if (v.contains ("udp_server"))
    {
      ui_->udp_server_line_edit->setText (v["udp_server"].toString ());
      on_udp_server_line_edit_editingFinished ();
    }
  if (v.contains ("udp_port")) ui_->udp_server_port_spin_box->setValue (v["udp_port"].toInt ());
  if (v.contains ("psk_reporter")) ui_->psk_reporter_check_box->setChecked (v["psk_reporter"].toBool ());
  if (v.contains ("prompt_to_log")) ui_->prompt_to_log_check_box->setChecked (v["prompt_to_log"].toBool ());
  if (v.contains ("autolog")) ui_->cbAutoLog->setChecked (v["autolog"].toBool ());
  // IC8TEM-Claude (4/12, import impostazioni): va con autolog, ne decide il significato (logqso.cpp)
  if (v.contains ("contesting_only")) ui_->cbContestingOnly->setChecked (v["contesting_only"].toBool ());
  // IC8TEM-Claude (7/12): colori e scelte della scheda Notifications di JTDX nella scheda Notifiche
  if (v.contains ("jtdx_notify") && notify_page_) notify_page_->applyImport (v["jtdx_notify"].toMap ());
  if (v.contains ("rig") && ui_->rig_combo_box->findText (v["rig"].toString (), Qt::MatchFixedString) < 0)
    LOG_INFO ("Impostazioni: radio importata \"" << v["rig"].toString () << "\" non presente nell'elenco, lasciata com'era");
  LOG_INFO ("Impostazioni: valori importati gia' compilati (" << v.keys ().join (", ") << "), da confermare con OK");
}

// IC8TEM-Claude (4/12, import impostazioni): nome esatto del modello di radio in questo elenco
// (Hamlib + TCI + OmniRig...) e tipo di porta CAT, per scegliere la chiave della porta giusta
QString Configuration::nbm_rig_lookup (QString const& name, QString * port_type, bool * exact) const
{
  auto const& rigs = m_->transceiver_factory_.supported_transceivers ();
  // IC8TEM-Claude (11/12, voce 41): anche gli alias di JTDX e MSHV (nbm::rigs::resolve)
  // (importazione: anche il confronto senza spazi e trattini, ma allora non si spunta da sola)
  nbm::rigs::Match how {nbm::rigs::Match::Exact};
  QString const found = nbm::rigs::resolve (name, rigs.keys (), &how);
  if (exact) *exact = !found.isEmpty () && nbm::rigs::Match::Exact == how;
  if (port_type && !found.isEmpty ())
    {
      switch (m_->transceiver_factory_.CAT_port_type (found))
        {
        case TransceiverFactory::Capabilities::network: *port_type = "network"; break;
        case TransceiverFactory::Capabilities::usb: *port_type = "usb"; break;
        case TransceiverFactory::Capabilities::tci: *port_type = "tci"; break;
        case TransceiverFactory::Capabilities::serial: *port_type = "serial"; break;
        default: *port_type = "none"; break;
        }
    }
  return found;
}

TransceiverFactory::ParameterPack Configuration::impl::gather_rig_data ()
{
  TransceiverFactory::ParameterPack result;
  result.rig_name = ui_->rig_combo_box->currentText ();

  switch (transceiver_factory_.CAT_port_type (result.rig_name))
    {
    case TransceiverFactory::Capabilities::tci:
      result.tci_port = ui_->CAT_port_combo_box->currentText ();
      tci_ports_[tci_client_index (result.rig_name)] = result.tci_port;
      result.network_port = rig_params_.network_port;
      result.usb_port = rig_params_.usb_port;
      result.serial_port = rig_params_.serial_port;
      break;

    case TransceiverFactory::Capabilities::network:
      result.network_port = ui_->CAT_port_combo_box->currentText ();
      result.tci_port = rig_params_.tci_port;
      result.usb_port = rig_params_.usb_port;
      result.serial_port = rig_params_.serial_port;
      break;

    case TransceiverFactory::Capabilities::usb:
      result.usb_port = ui_->CAT_port_combo_box->currentText ();
      result.tci_port = rig_params_.tci_port;
      result.network_port = rig_params_.network_port;
      result.serial_port = rig_params_.serial_port;
      break;

    default:
      result.serial_port = ui_->CAT_port_combo_box->currentText ();
      result.tci_port = rig_params_.tci_port;
      result.network_port = rig_params_.network_port;
      result.usb_port = rig_params_.usb_port;
      break;
    }

  result.baud = ui_->CAT_serial_baud_combo_box->currentText ().toInt ();
  result.data_bits = static_cast<TransceiverFactory::DataBits> (ui_->CAT_data_bits_button_group->checkedId ());
  result.stop_bits = static_cast<TransceiverFactory::StopBits> (ui_->CAT_stop_bits_button_group->checkedId ());
  result.handshake = static_cast<TransceiverFactory::Handshake> (ui_->CAT_handshake_button_group->checkedId ());
  result.force_dtr = ui_->force_DTR_combo_box->isEnabled () && ui_->force_DTR_combo_box->currentIndex () > 0;
  result.dtr_high = ui_->force_DTR_combo_box->isEnabled () && 1 == ui_->force_DTR_combo_box->currentIndex ();
  result.force_rts = ui_->force_RTS_combo_box->isEnabled () && ui_->force_RTS_combo_box->currentIndex () > 0;
  result.rts_high = ui_->force_RTS_combo_box->isEnabled () && 1 == ui_->force_RTS_combo_box->currentIndex ();
  result.poll_interval = ui_->CAT_poll_interval_spin_box->value ();
  if (ui_->PWR_and_SWR_check_box->isChecked ()) result.poll_interval |= do__pwr;
  if (is_tci_ && (ui_->tci_audio_check_box->isChecked () || ui_->tci_tx_audio_check_box->isChecked ())) result.poll_interval |= tci__audio;
  if (is_tci_ && ui_->tci_tx_audio_check_box->isChecked ()) result.poll_interval |= tci__txaudio;
  result.ptt_type = static_cast<TransceiverFactory::PTTMethod> (ui_->PTT_method_button_group->checkedId ());
  result.ptt_port = ui_->PTT_port_combo_box->currentText ();
  result.audio_source = static_cast<TransceiverFactory::TXAudioSource> (ui_->TX_audio_source_button_group->checkedId ());
  result.split_mode = static_cast<TransceiverFactory::SplitMode> (ui_->split_mode_button_group->checkedId ());
  return result;
}

// IC8TEM-Claude (16/12, voce 427): l'attivita' scelta ora nella finestra (0 = nessuna, come SpecialOperatingActivity)
int Configuration::impl::nbm_current_activity () const
{
  return ui_->cbSpecialOpActivity->isChecked () ? qMax (0, ui_->special_op_activity_button_group->checkedId ()) : 0;
}

void Configuration::impl::accept ()
{
  stop_test_ptt ();
  // Called when OK button is clicked.
  if (!validate ())
    {
      return;			// not accepting
    }
  manual_off_ = false;   // voce 413: OK nelle Impostazioni riapre il CAT anche dopo lo spegnimento a mano

  // extract all rig related configuration parameters into temporary
  // structure for checking if the rig needs re-opening without
  // actually updating our live state
  auto temp_rig_params = gather_rig_data ();
  // NBMODES-IC8TEM (voce 68): impostazioni Icom LAN prima di riaprire la radio (password nel portachiavi)
  auto const icomlan_applied = icomlan_box_ ? icomlan_box_->apply (temp_rig_params.rig_name, temp_rig_params.network_port)
                                            : nbm::IcomLanBox::Applied {};
  bool const icomlan_reopen = icomlan_applied.connectionChanged && nbm::IcomLanBox::isIcomLanRig (temp_rig_params.rig_name);

  // open_rig() uses values from models so we use it to validate the
  // Transceiver settings before agreeing to accept the configuration
  if (temp_rig_params != rig_params_
      && tx_inhibit_blocks_rig_restart (temp_rig_params, false))
    {
      warn_tx_inhibit_restart_blocked ();
      return;
    }
  if ((temp_rig_params != rig_params_ || icomlan_reopen) && !open_rig ())
    {
      return;			// not accepting
    }

  QDialog::accept();            // do this before accessing custom
                                // models so that any changes in
                                // delegates in views get flushed to
                                // the underlying models before we
                                // access them

  // IC8TEM-Claude (18/12, voce 491): Test CAT su una radio libera dalla copia in solo ascolto: la TX torna adesso, con
  // l'OK, e solo se la radio confermata e' nostra o senza porta da bloccare (nbm::rigshare::okReleasesListenOnly)
  rig_share_settle_pending (temp_rig_params, "OK");

  sync_transceiver (true);	// force an update

  //
  // from here on we are bound to accept the new configuration
  // parameters so extract values from models and make them live
  //

  if (next_font_ != font_)
    {
      font_ = next_font_;
      Q_EMIT self_->text_font_changed (font_);
    }

  if (next_decoded_text_font_ != decoded_text_font_)
    {
      decoded_text_font_ = next_decoded_text_font_;
      next_decode_highlighing_model_.set_font (decoded_text_font_);
      ui_->highlighting_list_view->reset ();
      Q_EMIT self_->decoded_text_font_changed (decoded_text_font_);
    }

  rig_params_ = temp_rig_params; // now we can go live with the rig
                                 // related configuration parameters
  rig_is_dummy_ = TransceiverFactory::basic_transceiver_name_ == rig_params_.rig_name;
  is_tci_ = nbm_is_tci_rig (rig_params_.rig_name);
  // Check to see whether SoundInThread must be restarted,
  // and save user parameters.
  {
    auto const& selected_device = ui_->sound_input_combo_box->currentData ().value<audio_info_type> ().first;
    if (selected_device != next_audio_input_device_)
      {
        next_audio_input_device_ = selected_device;
      }
  }

  {
    auto const& selected_device = ui_->sound_output_combo_box->currentData ().value<audio_info_type> ().first;
    if (selected_device != next_audio_output_device_)
      {
        next_audio_output_device_ = selected_device;
      }
  }

  if (next_audio_input_channel_ != static_cast<AudioDevice::Channel> (ui_->sound_input_channel_combo_box->currentIndex ()))
    {
      next_audio_input_channel_ = static_cast<AudioDevice::Channel> (ui_->sound_input_channel_combo_box->currentIndex ());
    }
  Q_ASSERT (next_audio_input_channel_ <= AudioDevice::Right);

  if (next_audio_output_channel_ != static_cast<AudioDevice::Channel> (ui_->sound_output_channel_combo_box->currentIndex ()))
    {
      next_audio_output_channel_ = static_cast<AudioDevice::Channel> (ui_->sound_output_channel_combo_box->currentIndex ());
    }
  Q_ASSERT (next_audio_output_channel_ <= AudioDevice::Both);

  if (audio_input_device_ != next_audio_input_device_ || next_audio_input_device_.isNull ())
    {
      audio_input_device_ = next_audio_input_device_;
      restart_sound_input_device_ = true;
    }
  if (audio_input_channel_ != next_audio_input_channel_)
    {
      audio_input_channel_ = next_audio_input_channel_;
      restart_sound_input_device_ = true;
    }
  if (audio_output_device_ != next_audio_output_device_ || next_audio_output_device_.isNull ())
    {
      audio_output_device_ = next_audio_output_device_;
      restart_sound_output_device_ = true;
    }
  if (audio_output_channel_ != next_audio_output_channel_)
    {
      audio_output_channel_ = next_audio_output_channel_;
      restart_sound_output_device_ = true;
    }
  if (icomlan_applied.routingChanged)   // voce 68: l'audio passa alla rete Icom LAN o torna alla scheda
    {
      restart_sound_input_device_ = true;
      restart_sound_output_device_ = true;
    }
  // qDebug () << "Configure::accept: audio i/p:" << audio_input_device_.deviceName ()
  //           << "chan:" << audio_input_channel_
  //           << "o/p:" << audio_output_device_.deviceName ()
  //           << "chan:" << audio_output_channel_
  //           << "reset i/p:" << restart_sound_input_device_
  //           << "reset o/p:" << restart_sound_output_device_;

  my_callsign_ = ui_->callsign_line_edit->text ();
  my_grid_ = ui_->grid_line_edit->text ();
  bool lat_ok {false};
  bool lon_ok {false};
  auto lat = ui_->latitude_line_edit->text ().toDouble (&lat_ok);
  auto lon = ui_->longitude_line_edit->text ().toDouble (&lon_ok);
  have_home_coordinates_ = lat_ok && lon_ok && lat >= -90. && lat <= 90. && lon >= -180. && lon <= 180.;
  if (have_home_coordinates_)
    {
      home_latitude_ = lat;
      home_longitude_ = lon;
    }
  FD_exchange_= ui_->Field_Day_Exchange->text ().toUpper ();
  RTTY_exchange_= ui_->RTTY_Exchange->text ().toUpper ();
  Contest_Name_= ui_->Contest_Name->text ().toUpper ();
  Blacklist1_= ui_->Blacklist1->text ().toUpper ();
  Blacklist2_= ui_->Blacklist2->text ().toUpper ();
  Blacklist3_= ui_->Blacklist3->text ().toUpper ();
  Blacklist4_= ui_->Blacklist4->text ().toUpper ();
  Blacklist5_= ui_->Blacklist5->text ().toUpper ();
  Blacklist6_= ui_->Blacklist6->text ().toUpper ();
  Blacklist7_= ui_->Blacklist7->text ().toUpper ();
  Blacklist8_= ui_->Blacklist8->text ().toUpper ();
  Blacklist9_= ui_->Blacklist9->text ().toUpper ();
  Blacklist10_= ui_->Blacklist10->text ().toUpper ();
  Blacklist11_= ui_->Blacklist11->text ().toUpper ();
  Blacklist12_= ui_->Blacklist12->text ().toUpper ();
  Whitelist1_= ui_->Whitelist1->text ().toUpper ();
  Whitelist2_= ui_->Whitelist2->text ().toUpper ();
  Whitelist3_= ui_->Whitelist3->text ().toUpper ();
  Whitelist4_= ui_->Whitelist4->text ().toUpper ();
  Whitelist5_= ui_->Whitelist5->text ().toUpper ();
  Whitelist6_= ui_->Whitelist6->text ().toUpper ();
  Whitelist7_= ui_->Whitelist7->text ().toUpper ();
  Whitelist8_= ui_->Whitelist8->text ().toUpper ();
  Whitelist9_= ui_->Whitelist9->text ().toUpper ();
  Whitelist10_= ui_->Whitelist10->text ().toUpper ();
  Whitelist11_= ui_->Whitelist11->text ().toUpper ();
  Whitelist12_= ui_->Whitelist12->text ().toUpper ();
  Pass1_= ui_->Pass1->text ().toUpper ();
  Pass2_= ui_->Pass2->text ().toUpper ();
  Pass3_= ui_->Pass3->text ().toUpper ();
  Pass4_= ui_->Pass4->text ().toUpper ();
  Pass5_= ui_->Pass5->text ().toUpper ();
  Pass6_= ui_->Pass6->text ().toUpper ();
  Pass7_= ui_->Pass7->text ().toUpper ();
  Pass8_= ui_->Pass8->text ().toUpper ();
  Pass9_= ui_->Pass9->text ().toUpper ();
  Pass10_= ui_->Pass10->text ().toUpper ();
  Pass11_= ui_->Pass11->text ().toUpper ();
  Pass12_= ui_->Pass12->text ().toUpper ();
  Territory1_= ui_->Territory1->text ();
  Territory2_= ui_->Territory2->text ();
  Territory3_= ui_->Territory3->text ();
  Territory4_= ui_->Territory4->text ();
  highlight_orange_callsigns_= ui_-> highlight_orange_callsigns->text ().toUpper ();
  highlight_blue_callsigns_= ui_-> highlight_blue_callsigns->text ().toUpper ();
  PWR_and_SWR_ = ui_->PWR_and_SWR_check_box->isChecked ();
  rig_power_on_ = ui_->rig_power_check_box->isChecked ();                // voce 413
  rig_power_off_ = ui_->rig_power_off_check_box->isChecked ();
  check_SWR_ = ui_->check_SWR_check_box->isChecked ();

  read_voice_directory ();

  auto const previous_decodes_from_top = decodes_from_top_;

  spot_to_psk_reporter_ = ui_->psk_reporter_check_box->isChecked ();
  psk_reporter_tcpip_ = ui_->psk_reporter_tcpip_check_box->isChecked ();
  livecq_upload_ = ui_->livecq_check_box->isChecked ();
  eqsl_username_ = ui_->eqsluser_edit->text ();
  eqsl_passwd_ = ui_->eqslpasswd_edit->text ();
  eqsl_nickname_ = ui_->eqslnick_edit->text ();
  id_interval_ = ui_->CW_id_interval_spin_box->value ();
  align_steps_ = ui_->align_spin_box->value ();
  align_steps2_ = ui_->align_spin_box2->value ();
  ntrials_ = ui_->sbNtrials->value ();
  volume_ = ui_->TCI_spin_box->value ();
  txDelay_ = ui_->sbTxDelay->value ();
  aggressive_ = ui_->sbAggressive->value ();
  degrade_ = ui_->sbDegrade->value ();
  RxBandwidth_ = ui_->sbBandwidth->value ();
  tci_audio_ = ui_->tci_audio_check_box->isChecked ();
  tci_tx_audio_ = ui_->tci_tx_audio_check_box->isChecked ();
  id_after_73_ = ui_->CW_id_after_73_check_box->isChecked ();
  tx_frequency_corrections_allowed_ = ui_->tx_frequency_corrections_check_box->isChecked ();
  progressBar_red_ = ui_->progress_bar_check_box->isChecked ();
  monitor_off_at_startup_ = ui_->monitor_off_check_box->isChecked ();
  monitor_last_used_ = ui_->monitor_last_used_check_box->isChecked ();
  type_2_msg_gen_ = static_cast<Type2MsgGen> (ui_->type_2_msg_gen_combo_box->currentIndex ());
  log_as_RTTY_ = ui_->log_as_RTTY_check_box->isChecked ();
  report_in_comments_ = ui_->report_in_comments_check_box->isChecked ();
  distance_in_comments_ = ui_->distance_in_comments_check_box->isChecked ();   // IC8TEM-Claude (4/12, da JTDX)
  log_dial_frequency_ = ui_->log_dial_frequency_check_box->isChecked ();   // voce 553
  specOp_in_comments_ = ui_->specOp_in_comments_check_box->isChecked ();
  prompt_to_log_ = ui_->prompt_to_log_check_box->isChecked ();
  autoLog_ = ui_->cbAutoLog->isChecked();
  contestingOnly_ = ui_->cbContestingOnly->isChecked();
  ZZ00_ = ui_->cbZZ00->isChecked ();
  log4digitGrids_ = ui_->cbLog4digitGrids->isChecked();
  decodes_from_top_ = ui_->decodes_from_top_check_box->isChecked ();
  insert_blank_ = ui_->insert_blank_check_box->isChecked ();
  detailed_blank_ = ui_->cb_detailed_blank_line->isChecked ();
  DXCC_ = ui_->DXCC_check_box->isChecked ();
  gridMap_= ui_->Map_Grid_to_State->isChecked ();
  gridMapAll_ = ui_->Map_All_Messages->isChecked();
  ppfx_ = ui_->ppfx_check_box->isChecked ();
  miles_ = ui_->miles_check_box->isChecked ();
  quick_call_ = ui_->quick_call_check_box->isChecked ();
  call_to_clipboard_ = ui_->call_to_clipboard_check_box->isChecked ();   // IC8TEM-Claude (4/12, da JTDX)
  disable_TX_on_73_ = ui_->disable_TX_on_73_check_box->isChecked ();
  force_call_1st_ = ui_->force_call_1st_check_box->isChecked ();
  alternate_bindings_ = ui_->alternate_bindings_check_box->isChecked ();
  watchdog_ = ui_->tx_watchdog_spin_box->value ();
  tune_watchdog_ = ui_->tune_watchdog_check_box->isChecked ();
  footswitch_enabled_ = ui_->footswitch_enable_check_box->isChecked ();
  footswitch_port_ = ui_->footswitch_port_combo_box->currentText ().trimmed ();
  footswitch_pin_ = qMax (0, ui_->footswitch_pin_combo_box->currentIndex ());
  tune_watchdog_time_ = ui_->tune_watchdog_spin_box->value ();
  TX_messages_ = ui_->TX_messages_check_box->isChecked ();
  data_mode_ = static_cast<DataMode> (ui_->TX_mode_button_group->checkedId ());
  auto const previous_mode_control = radio_mode_policy_.state ();
  radio_mode_policy_.configure (configured_mode ());
  notify_mode_control (previous_mode_control);
  bLowSidelobes_ = ui_->rbLowSidelobes->isChecked();
  save_directory_.setPath (ui_->save_path_display_label->text ());
  azel_directory_.setPath (ui_->azel_path_display_label->text ());
  enable_VHF_features_ = ui_->enable_VHF_features_check_box->isChecked ();
  decode_at_52s_ = ui_->decode_at_52s_check_box->isChecked ();
  kHz_without_k_ = ui_->kHz_without_k_check_box->isChecked ();
  button_coloring_disabled_ = ui_->disable_button_coloring_check_box->isChecked ();
  Wait_features_enabled_ = ui_->enable_Wait_features_check_box->isChecked ();
  showDistance_ = ui_->cb_showDistance->isChecked();
  showAzimuth_ = ui_->cb_showAzimuth->isChecked();
  align_ = ui_->cb_Align->isChecked();
  repeat_Tx_ = ui_->repeat_Tx_check_box->isChecked ();
  auto_astro_ = ui_->auto_astro_check_box->isChecked ();
  single_decode_ = ui_->single_decode_check_box->isChecked ();
  twoPass_ = ui_->cbTwoPass->isChecked ();
  bSuperFox_ = ui_->cbSuperFox->isChecked ();
  Individual_Contest_Name_ = ui_->cbContestName->isChecked ();
  NCCC_Sprint_ = ui_->cb_NCCC_Sprint->isChecked ();
  Blacklisted_ = ui_->cbBlacklist->isChecked ();
  Whitelisted_ = ui_->cbWhitelist->isChecked ();
  AlwaysPass_ = ui_->cbPass->isChecked ();
  filters_for_Wait_and_Pounce_only_ = ui_->cb_filters_for_Wait_and_Pounce_only->isChecked ();
  filters_for_word2_ = ui_->cb_filters_for_word2->isChecked ();
  twoDays_ = ui_->cb_twoDays->isChecked ();
  bSpecialOp_ = ui_->cbSpecialOpActivity->isChecked ();
  bCloudLog_ = ui_->cbCloudlog->isChecked ();
  send_to_eqsl_ = ui_->cbEQSL->isChecked ();
  cloudLogApiUrl_ = ui_->leCloudlogApiUrl->text ();
  cloudLogApiKey_ = ui_->leCloudlogApiKey->text ();
  cloudLogStationID_ = cloudlog_station_profile_id ();
  cloudLogRadioEnabled_ = ui_->cbCloudlogRadio->isChecked ();
  cloudLogRadioName_ = ui_->leCloudlogRadioName->text ().trimmed ();
  if (cloudLogRadioName_.isEmpty ())
    {
      cloudLogRadioName_ = QStringLiteral ("NBMODES-IC8TEM");
    }
  SelectedActivity_ = ui_->special_op_activity_button_group->checkedId();
  x2ToneSpacing_ = ui_->cbx2ToneSpacing->isChecked ();
  x4ToneSpacing_ = ui_->cbx4ToneSpacing->isChecked ();
  auto const calibration_changed = calibration_.intercept != ui_->calibration_intercept_spin_box->value ()
    || calibration_.slope_ppm != ui_->calibration_slope_ppm_spin_box->value ();
  calibration_.intercept = ui_->calibration_intercept_spin_box->value ();
  calibration_.slope_ppm = ui_->calibration_slope_ppm_spin_box->value ();
  if (calibration_changed) reproject_frequencies ();
  sortAlphabetically_ = ui_->cbSortAlphabetically->isChecked ();
  hideCARD_ = ui_->cbHideCARD->isChecked ();
  AzElExtraLines_ = ui_->checkBoxAzElExtraLines->isChecked ();
  pwrBandTxMemory_ = ui_->checkBoxPwrBandTxMemory->isChecked ();
  pwrBandTuneMemory_ = ui_->checkBoxPwrBandTuneMemory->isChecked ();
  opCall_=ui_->opCallEntry->text();
  OTPinterval_=ui_->sbOTPinterval->value();
  OTPSeed_=ui_->OTPSeed->text();
  OTPUrl_=ui_->OTPUrl->text();
  OTPEnabled_=ui_->cbOTP->isChecked();
  ShowOTP_=ui_->cbShowOTP->isChecked();

  auto new_server = ui_->udp_server_line_edit->text ().trimmed ();
  auto new_interfaces = get_selected_network_interfaces (ui_->udp_interfaces_combo_box);
  if (new_server != udp_server_name_ || new_interfaces != udp_interface_names_)
    {
      udp_server_name_ = new_server;
      udp_interface_names_ = new_interfaces;
      Q_EMIT self_->udp_server_changed (udp_server_name_, udp_interface_names_);
    }

  auto new_port = ui_->udp_server_port_spin_box->value ();
  if (new_port != udp_server_port_)
    {
      udp_server_port_ = new_port;
      Q_EMIT self_->udp_server_port_changed (udp_server_port_);
    }

  auto new_TTL = ui_->udp_TTL_spin_box->value ();
  if (new_TTL != udp_TTL_)
    {
      udp_TTL_ = new_TTL;
      Q_EMIT self_->udp_TTL_changed (udp_TTL_);
    }

  if (ui_->accept_udp_requests_check_box->isChecked () != accept_udp_requests_)
    {
      accept_udp_requests_ = ui_->accept_udp_requests_check_box->isChecked ();
      Q_EMIT self_->accept_udp_requests_changed (accept_udp_requests_);
    }

  n1mm_server_name_ = ui_->n1mm_server_name_line_edit->text ();
  n1mm_server_port_ = ui_->n1mm_server_port_spin_box->value ();
  broadcast_to_n1mm_ = ui_->enable_n1mm_broadcast_check_box->isChecked ();

  udpWindowToFront_ = ui_->udpWindowToFront->isChecked ();
  udpWindowRestore_ = ui_->udpWindowRestore->isChecked ();
  udp_no_low_confidence_ = ui_->udp_no_low_confidence_check_box->isChecked ();   // IC8TEM-Claude (4/12, da JTDX)
  udp_cq_and_me_only_ = ui_->udp_cq_and_me_only_check_box->isChecked ();
  // IC8TEM-Claude (11/12, IW1DQS, EasyLog): il nuovo nome del client vale subito, senza riavviare
  if (ui_->udp_id_wsjtx_check_box->isChecked () != udp_id_wsjtx_)
    {
      udp_id_wsjtx_ = ui_->udp_id_wsjtx_check_box->isChecked ();
      Q_EMIT self_->udp_id_wsjtx_changed (udp_id_wsjtx_);
    }

  if (macros_.stringList () != next_macros_.stringList ())
    {
      macros_.setStringList (next_macros_.stringList ());
    }

  auto const region_key = ui_->region_combo_box->currentData (Qt::EditRole);
  if (region_key.userType () == qMetaTypeId<IARURegions::Region> ())
    {
      auto const region = region_key.value<IARURegions::Region> ();
      if (region >= IARURegions::ALL && region < IARURegions::SENTINAL) region_ = region;
    }

  if (frequencies_.frequency_list () != next_frequencies_.frequency_list ())
    {
      frequencies_.frequency_list (next_frequencies_.frequency_list ());
      frequencies_.sort (FrequencyList_v2_101::frequency_column);
    }

  if (stations_.station_list () != next_stations_.station_list ())
    {
      stations_.station_list (next_stations_.station_list ());
      stations_.sort (StationList::band_column);
    }

  if (log_current_call_) settings_->setValue ("NBM/LogUseCurrentCall", log_current_call_->isChecked ());
  if (log_filter_from_) settings_->setValue ("NBM/LogFilterFrom", log_filter_from_->text ().trimmed ());
  bool const notifyChanged = notify_page_ && notify_page_->save ();
  if (extras_page_ && extras_page_->save ()) Q_EMIT self_->extras_changed ();   // voci 230-237
  if (nbm_more_)   // voce 526
    {
      auto const keys = nbm_more_->save ();
      if (!keys.isEmpty ()) Q_EMIT self_->nbm_keys_changed (keys);
    }
  if (cpu_load_page_) cpu_load_page_->save ();   // voce 531: le scelte cambiate tornano ai posti originali
  // IC8TEM-Claude (22/12, voce 656): le bande mostrate dopo la linguetta QO-100, che dice se QO-100 e' in uso. Conta solo
  // quello che cambia rispetto a com'e' adesso: un OK senza toccare le caselle non e' una scelta delle bande
  bool const qo100Saved = qo100_page_ && qo100_page_->save ();   // IC8TEM-Claude (9/12, QO-100)
  bool bandsSaved = false;
  if (!nbm_band_shown_.isEmpty ())
    {
      auto const before = nbm::bandChoice (*settings_);
      auto now = before;
      for (auto * cb : nbm_band_shown_)
        {
          auto const band = cb->property ("nbmBand").toString ();
          if (cb->isChecked () != nbm::bandWanted (band, before)) now = nbm::withBand (now, band, cb->isChecked ());
        }
      bandsSaved = nbm::saveBandChoice (*settings_, before, now);
    }
  if (qo100Saved) Q_EMIT self_->qo100_changed ();
  if (bandsSaved) Q_EMIT self_->hidden_bands_changed ();
  nbm_stash_group ();
  if (notifyChanged || decode_highlighing_model_.items () != next_general_items_ || group_items_ != next_group_items_)
    {
      decode_highlighing_model_.items (next_general_items_);
      group_items_ = next_group_items_;
      nbm_rebuild_group_models ();
      Q_EMIT self_->decode_highlighting_changed (decode_highlighing_model_);
    }
  highlight_by_mode_ = ui_->highlight_by_mode_check_box->isChecked ();
  best_sp_new_dxcc_ = ui_->best_sp_new_dxcc_check_box->isChecked ();
  best_sp_new_call_on_band_ = ui_->best_sp_new_call_on_band_check_box->isChecked ();
  highlight_only_fields_ = ui_->only_fields_check_box->isChecked ();
  include_WAE_entities_ = ui_->include_WAE_check_box->isChecked ();
  highlight_73_ = ui_->highlight_73_check_box->isChecked ();
  highlight_orange_ = ui_->highlight_orange_check_box->isChecked ();
  highlight_blue_ = ui_->highlight_blue_check_box->isChecked ();
  alternate_erase_button_ = ui_->alternate_erase_button_check_box->isChecked ();
  show_country_names_ = ui_->show_country_names_check_box->isChecked ();
  LotW_days_since_upload_ = ui_->LotW_days_since_upload_spin_box->value ();
  if (nbm_autoseq_repeats_) settings_->setValue ("NBM/AutoSeqRepeats", nbm_autoseq_repeats_->value ());
  if (nbm_autoseq_repeats_cq_) settings_->setValue ("NBM/AutoSeqRepeatsCq", nbm_autoseq_repeats_cq_->isChecked ());
  if (nbm_ms_giveup_) settings_->setValue ("NBM/MsGiveUpMin", nbm_ms_giveup_->value ());
  if (nbm_swr_limit_) settings_->setValue ("NBM/SwrLimit", unsigned (nbm_swr_limit_->value () * 100. + 0.5));   // voce 184
  if (nbm_swr_hold_) settings_->setValue ("NBM/SwrHoldS", nbm_swr_hold_->value ());
  if (nbm_tci_params_)   // voce 525 e seguito: il server acceso riparte o cambia subito (MainWindow)
    {
      auto const before = nbm::tcirelay::loadParams (*settings_);
      auto const after = nbm_tci_params_->params ();
      if (after != before)
        {
          nbm::tcirelay::saveParams (*settings_, after);
          Q_EMIT self_->nbm_tci_server_params_changed ();
        }
    }
  if (nbm_fsk441_n_) settings_->setValue ("NBM/Fsk441MotoreN", nbm_fsk441_n_->isChecked ());
  if (nbm_dx_not_decoded_) settings_->setValue ("NBM/DxNotDecodedPeriods", nbm_dx_not_decoded_->value ());
  if (nbm_dx_not_decoded_wait_) settings_->setValue ("NBM/DxNotDecodedWait", nbm_dx_not_decoded_wait_->isChecked ());
  if (nbm_hold_dx_busy_) settings_->setValue ("NBM/HoldWhenDxBusy", nbm_hold_dx_busy_->isChecked ());
  if (nbm_ft4_reply_late_) settings_->setValue ("NBM/Ft4ReplyLate", nbm_ft4_reply_late_->isChecked ());   // voce 747
  if (nbm_tx_on_dx_freq_) settings_->setValue ("NBM/AllowTxOnDxFreq", nbm_tx_on_dx_freq_->isChecked ());   // voce 482
  if (nbm_strict_directed_cq_) settings_->setValue ("NBM/StrictDirectedCq", nbm_strict_directed_cq_->isChecked ());
  if (nbm_screen_size_) settings_->setValue ("NBM/ScreenSize", nbm_screen_size_->currentIndex ());
  if (nbm_exp_jtty_) settings_->setValue (nbm::expmodes::settingsKey ("JTTY"), nbm_exp_jtty_->isChecked ());   // voce 544
  if (lotw_since_on_)
    {
      settings_->setValue ("NBM/LotwSinceOn", lotw_since_on_->isChecked ());
      settings_->setValue ("NBM/LotwSince", lotw_since_date_->date ());
      settings_->setValue ("NBM/LotwUntilOn", lotw_until_on_->isChecked ());   // voce 827
      settings_->setValue ("NBM/LotwUntil", lotw_until_date_->date ());
    }
  lotw_users_.set_window (nbm_lotw_window (LotW_days_since_upload_));

  if (ui_->use_dynamic_grid->isChecked() && !use_dynamic_grid_ )
  {
    // turning on so clear it so only the next location update gets used
    dynamic_grid_.clear ();
  }
  use_dynamic_grid_ = ui_->use_dynamic_grid->isChecked();
  highlight_DXcall_ = ui_->cbHighlightDXcall->isChecked();
  clear_DXcall_ = ui_->cbClearDXcall->isChecked();
  highlight_DXgrid_ = ui_->cbHighlightDXgrid->isChecked();
  clear_DXgrid_ = ui_->cbClearDXgrid->isChecked();
  clear_dx_on_exit_ = ui_->cbClearDxOnExit->isChecked ();   // IC8TEM-Claude (4/12, da JTDX)
  if (tci_agc_check_box_)   // voce 91: spenta adesso -> il guadagno RX torna com'era
    {
      bool const was = tci_auto_agc_;
      tci_auto_agc_ = tci_agc_check_box_->isChecked ();
      if (was && !tci_auto_agc_ && rig_active_ && is_tci_) Q_EMIT rx_gain_restore ();
    }
  if (tci_tx_buffer_spin_)   // voce 254: vale al prossimo avvio dell'audio TCI
    {
      nbm::tciopt::txBufferMs = tci_tx_buffer_spin_->value ();
      settings_->setValue ("NBM/TciTxBufferMs", tci_tx_buffer_spin_->value ());
    }
  if (tci_audio12k_check_)   // vale al prossimo avvio dell'audio TCI
    {
      nbm::tciopt::audio12k = tci_audio12k_check_->isChecked ();
      settings_->setValue ("NBM/TciAudio12k", tci_audio12k_check_->isChecked ());
      if (nbm::tciopt::audio12k) settings_->setValue ("NBM/TciAudio12kSent", true);   // vedi initialize_models
    }
  erase_BandActivity_ = ui_->cbEraseBandActivity->isChecked();
  set_RXtoTX_ = ui_->cbRxToTxAfterQSO->isChecked();
  ZZ00_ = ui_->cbZZ00->isChecked();
  NCCC_Sprint_ = ui_->cb_NCCC_Sprint->isChecked();
  Blacklisted_ = ui_->cbBlacklist->isChecked();
  Whitelisted_ = ui_->cbWhitelist->isChecked();
  AlwaysPass_ = ui_->cbPass->isChecked();
  filters_for_Wait_and_Pounce_only_ = ui_->cb_filters_for_Wait_and_Pounce_only->isChecked();
  filters_for_word2_ = ui_->cb_filters_for_word2->isChecked();
  twoDays_ = ui_->cb_twoDays->isChecked();
  alert_CQ_ = ui_->cbCQ->isChecked();
  alert_MyCall_ = ui_->cbMyCall->isChecked();
  alert_DXCC_ = ui_->cbDXCC->isChecked();
  alert_DXCCOB_ = ui_->cbDXCCOB->isChecked();
  alert_Grid_ = ui_->cbGrid->isChecked();
  alert_GridOB_ = ui_->cbGridOB->isChecked();
  alert_Continent_ = ui_->cbContinent->isChecked();
  alert_ContinentOB_ = ui_->cbContinentOB->isChecked();
  alert_CQZ_ = ui_->cbCQZ->isChecked();
  alert_CQZOB_ = ui_->cbCQZOB->isChecked();
  alert_ITUZ_ = ui_->cbITUZ->isChecked();
  alert_ITUZOB_ = ui_->cbITUZOB->isChecked();
  alert_DXcall_ = ui_->cbDXcall->isChecked();
  alert_Wanted_ = ui_->cbWanted->isChecked();
  alert_QSYmessage_ = ui_->cbQSYmessage->isChecked();
  alert_Enabled_ = ui_->pbAlerts->isChecked();

  auto const language = ui_->language_combo_box->currentData ().toString ();
  if (language != ui_language_preference_)
    {
      ui_language_preference_ = language;
      Q_EMIT self_->ui_language_preference_changed (language);
    }

  auto const adif_log_file = next_adif_log_file_.trimmed ().isEmpty ()
    ? QString {} : QDir::cleanPath (writeable_data_dir_.absoluteFilePath (next_adif_log_file_.trimmed ()));
  auto history_files = WorkedBefore::normalize_history_files (
    next_supplemental_history_files_, adif_log_path (adif_log_file));
  auto history_folders = WorkedBefore::normalize_history_folders (next_supplemental_history_folders_);
  bool history_changed = adif_log_file != adif_log_file_
    || history_files != supplemental_history_files_
    || history_folders != supplemental_history_folders_;
  adif_log_file_ = adif_log_file;
  next_adif_log_file_ = adif_log_file;
  supplemental_history_files_ = history_files;
  next_supplemental_history_files_ = history_files;
  supplemental_history_folders_ = history_folders;
  next_supplemental_history_folders_ = history_folders;
  if (!next_other_adif_path_.isEmpty ()) settings_->setValue (nbm::otheradif::pathKey (), next_other_adif_path_);   // voce 560
  // voce 805: la scelta vale per questo nominativo e questo file; spento il file, non si scrive piu' per nessuno
  if (auto const other = nbm::otheradif::state (history_files, next_other_adif_path_); !other.on)
    settings_->remove (nbm::otheradif::appendKey ());
  else if (other_append_touched_)
    settings_->setValue (nbm::otheradif::appendKey (),
                         nbm::otheradif::setAppend (settings_->value (nbm::otheradif::appendKey ()).toStringList (),
                                                    Radio::base_callsign (my_callsign_), other.path, next_other_append_));
  if (nbm_tx_macros_panel_) nbm_tx_macros_panel_->save (settings_);   // voce 427
  write_settings ();		// make visible to all
  flex_dax_applied_ = false;   // voce 280
  if (history_changed) Q_EMIT self_->supplemental_history_sources_changed ();
  if (previous_decodes_from_top != decodes_from_top_)
    {
      Q_EMIT self_->decodes_from_top_changed (decodes_from_top_);
    }
  if (suggestion_notice_state_.commit (FrequencyList_v2_101::default_items (),
                                       frequencies_.frequency_list ()))
    persist_seen_suggestions ();
}

void Configuration::impl::reject ()
{
  stop_test_ptt ();
  suggestion_notice_state_.cancel ();
  if (dns_lookup_id_ > -1)
    {
      QHostInfo::abortHostLookup (dns_lookup_id_);
      dns_lookup_id_ = -1;
    }

  initialize_models ();		// reverts to settings as at exec ()
  // voce 280: initialize_models non ricarica le schede se il nome salvato non è cambiato. IC8TEM-Claude (22/12, voce 593): vale
  // anche per una scheda scelta nella tendina, o importata da un altro programma, e poi annullata: restava li' e la
  // salvava l'OK della volta dopo
  {
    SettingsGroup g {settings_, "Configuration"};
    auto const other = [this] (QAudio::Mode mode, QComboBox const * combo_box, QString const& key) {
        auto const missing = combo_box->currentData (nbm_missing_card_role).toString ();
        return flex_dax_applied_
          || (!tci_for (mode) && (missing.isEmpty () ? combo_box->currentText () : missing) != settings_->value (key).toString ());
      };
    bool const input = other (QAudio::AudioInput, ui_->sound_input_combo_box, "SoundInName");
    bool const output = other (QAudio::AudioOutput, ui_->sound_output_combo_box, "SoundOutName");
    if (input) next_audio_input_device_ = QAudioDeviceInfo {};
    if (output) next_audio_output_device_ = QAudioDeviceInfo {};
    if (input || output) find_audio_devices ();
    flex_dax_applied_ = false;
  }

  // con Annulla la taratura torna quella con cui la radio e' aperta (anche initialize_models tocca le caselle): non si riapre
  calibration_touched_ = false;

  // check if the Transceiver instance changed, in which case we need
  // to re open any prior Transceiver type
  if (rig_changed_)
    {
      if (have_rig_)
        {
          // we have to do this since the rig has been opened since we
          // were exec'ed even though it might fail
          open_rig ();
        }
      else
        {
          close_rig ();
          rig_share_release ("Impostazioni annullate senza radio");   // voce 485
        }
    }
  // IC8TEM-Claude (18/12, voce 491): Annulla dopo un Test CAT su una radio libera: il solo ascolto resta. Revisione
  // avversaria: copia NORMALE, Test CAT su una porta di un altro NBMODES (solo ascolto) e poi Annulla, che riapre la
  // radio di prima (nostra): la TX deve tornare come prima della 491, non restare ferma per tutta la sessione
  rig_share_settle_pending (gather_rig_data (), "Annulla");

  // qDebug () << "Configure::reject: audio i/p:" << audio_input_device_.deviceName ()
  //           << "chan:" << audio_input_channel_
  //           << "o/p:" << audio_output_device_.deviceName ()
  //           << "chan:" << audio_output_channel_
  //           << "reset i/p:" << restart_sound_input_device_
  //           << "reset o/p:" << restart_sound_output_device_;

  QDialog::reject ();
}

void Configuration::impl::on_font_push_button_clicked ()
{
  next_font_ = QFontDialog::getFont (0, next_font_, this);
}

void Configuration::impl::apply_color_preset (DecodeHighlightingModel::ColorPreset const& preset)
{
  if (!next_decode_highlighing_model_.apply_color_preset (preset))
    {
      MessageBox::warning_message (
        this,
        tr ("Color Preset Error"),
        tr ("The selected color preset could not be applied. "
            "Reset decode highlighting to a default configuration and try again."));
    }
}

void Configuration::impl::reset_highlighting (QString const& confirmation, DecodeHighlightingModel::HighlightItems const& items)
{
  if (MessageBox::Yes == MessageBox::query_message (this
                                                    , tr ("Reset Decode Highlighting")
                                                    , confirmation))
    {
      next_decode_highlighing_model_.items (items);
    }
}

void Configuration::impl::on_rescan_log_push_button_clicked (bool /*clicked*/)
{
  if (logbook_) {
    logbook_->rescan ();
  }
}

void Configuration::impl::on_history_sources_push_button_clicked (bool /*clicked*/)
{
  // These outlive the dialog's child widgets, whose handlers refer to them.
  QString primary_path = adif_log_path (next_adif_log_file_);
  QString chosen_log = next_adif_log_file_;
  QDialog dialog {this};
  dialog.setWindowTitle (tr ("Worked-before history sources"));
  auto outer_layout = new QVBoxLayout {&dialog};
  auto scroll = new QScrollArea {&dialog};
  scroll->setWidgetResizable (true);
  scroll->setFrameShape (QFrame::NoFrame);
  auto content = new QWidget;
  auto layout = new QVBoxLayout {content};
  scroll->setWidget (content);
  outer_layout->addWidget (scroll);
  auto explanation = new QLabel {tr ("The WSJT-X log receives new QSOs. Additional ADIF sources supply read-only "
                                    "worked-before history; contacts are not copied into the WSJT-X log. "
                                    "Aliases of the primary log refer to the same writable file. "
                                    "Source and log file changes take effect after Settings OK."), &dialog};
  explanation->setWordWrap (true);
  layout->addWidget (explanation);

  auto primary_label = new QLabel {tr ("WSJT-X log (new QSOs are saved here):"), &dialog};
  primary_label->setWordWrap (true);
  layout->addWidget (primary_label);
  auto primary = new QLineEdit {QDir::toNativeSeparators (primary_path), &dialog};
  primary->setReadOnly (true);
  primary->setAccessibleName (tr ("Writable WSJT-X ADIF log"));
  primary_label->setBuddy (primary);
  auto primary_layout = new QHBoxLayout;
  primary_layout->addWidget (primary);
  auto primary_folder = new QPushButton {tr ("Open folder"), &dialog};
  primary_folder->setAutoDefault (false);
  primary_folder->setFocusPolicy (Qt::StrongFocus);
  primary_folder->setAccessibleName (tr ("Open writable log folder"));
  primary_layout->addWidget (primary_folder);
  layout->addLayout (primary_layout);
  connect (primary_folder, &QPushButton::clicked, &dialog, [primary] {
      QDesktopServices::openUrl (QUrl::fromLocalFile (QFileInfo {QDir::fromNativeSeparators (primary->text ())}.absolutePath ()));
    });
  auto log_actions = new QHBoxLayout;
  auto change_log = new QPushButton {tr ("Change &log..."), &dialog};
  auto default_log = new QPushButton {tr ("Default log"), &dialog};
  change_log->setObjectName ("adif_log_change");
  default_log->setObjectName ("adif_log_default");
  change_log->setAccessibleName (tr ("Choose a different writable ADIF log file"));
  default_log->setAccessibleName (tr ("Use the default writable ADIF log file"));
  for (auto button : {change_log, default_log})
    {
      button->setAutoDefault (false);
      button->setFocusPolicy (Qt::StrongFocus);
    }
  default_log->setEnabled (!chosen_log.isEmpty ());
  log_actions->addWidget (change_log);
  log_actions->addWidget (default_log);
  log_actions->addStretch ();
  layout->addLayout (log_actions);
  change_log->setToolTip (tr ("Choose the file that receives new QSOs. To share one log between WSJT-X instances, "
                             "choose the same file in each. Appends use a lock file next to it, so that folder must be writable."));
  default_log->setToolTip (tr ("Go back to nbmodes_log.adi in the log directory."));
  change_log->setAccessibleDescription (change_log->toolTip ());
  default_log->setAccessibleDescription (default_log->toolTip ());

  auto sources_label = new QLabel {tr ("Additional ADIF &history sources (read-only):"), &dialog};
  sources_label->setWordWrap (true);
  layout->addWidget (sources_label);
  auto sources = new QListWidget {&dialog};
  sources->setObjectName ("history_sources_list");
  sources->setAccessibleName (tr ("Additional read-only ADIF history sources"));
  sources->setAccessibleDescription (tr ("Source types, full paths, and folder scope. Removing a source does not delete its files."));
  sources->setSelectionMode (QAbstractItemView::ExtendedSelection);
  sources->setTextElideMode (Qt::ElideNone);
  sources->setHorizontalScrollBarPolicy (Qt::ScrollBarAsNeeded);
  sources->setMinimumHeight (sources->fontMetrics ().lineSpacing () * 4 + sources->frameWidth () * 2);
  sources->setMaximumHeight (140);
  sources_label->setBuddy (sources);
  auto update_item = [&primary_path] (QListWidgetItem * item) {
      auto const path = item->data (Qt::UserRole).toString ();
      auto const is_folder = item->data (Qt::UserRole + 1).toBool ();
      auto label = (is_folder ? tr ("Folder") : tr ("File")) + " — " + QDir::toNativeSeparators (path);
      if (is_folder)
        label += " — " + (item->data (Qt::UserRole + 2).toBool ()
                            ? tr ("Includes subfolders") : tr ("This folder only"));
      else
        {
          auto const primary_canonical = QFileInfo {primary_path}.canonicalFilePath ();
          auto const canonical = QFileInfo {path}.canonicalFilePath ();
#ifdef Q_OS_WIN
          bool const same_primary = !primary_canonical.isEmpty ()
            && canonical.compare (primary_canonical, Qt::CaseInsensitive) == 0;
#else
          bool const same_primary = !primary_canonical.isEmpty () && canonical == primary_canonical;
#endif
          if (same_primary) label += " — " + tr ("Same file as primary log");
        }
      item->setText (label);
      item->setData (Qt::AccessibleTextRole, label);
      item->setToolTip (label);
    };
  auto append_item = [sources, update_item] (QString const& path, bool is_folder, bool recursive) {
      auto item = new QListWidgetItem {sources};
      item->setData (Qt::UserRole, path);
      item->setData (Qt::UserRole + 1, is_folder);
      item->setData (Qt::UserRole + 2, recursive);
      update_item (item);
      return item;
    };
  auto selected_paths = [sources] {
      QStringList paths;
      for (int row = 0; row != sources->count (); ++row)
        if (!sources->item (row)->data (Qt::UserRole + 1).toBool ())
          paths.append (sources->item (row)->data (Qt::UserRole).toString ());
      return paths;
    };
  auto selected_folders = [sources] {
      HistoryFolders folders;
      for (int row = 0; row != sources->count (); ++row)
        {
          auto const item = sources->item (row);
          if (item->data (Qt::UserRole + 1).toBool ())
            folders.append ({item->data (Qt::UserRole).toString (), item->data (Qt::UserRole + 2).toBool ()});
        }
      return folders;
    };
  for (auto const& path : next_supplemental_history_files_) append_item (path, false, false);
  for (auto const& folder : next_supplemental_history_folders_)
    append_item (folder.path, true, folder.include_subfolders);
  layout->addWidget (sources);
  auto recursive = new QCheckBox {tr ("Include &subfolders"), &dialog};
  recursive->setObjectName ("history_include_subfolders");
  recursive->setAccessibleName (tr ("Include subfolders"));
  recursive->setToolTip (tr ("Also include ADIF files in folders beneath the selected folder."));
  recursive->setAccessibleDescription (recursive->toolTip ());
  recursive->setFocusPolicy (Qt::StrongFocus);
  layout->addWidget (recursive);
  auto discovery_hint = new QLabel {tr ("All .adi and .adif files in added folders are used for worked-before history. "
                                       "New files in added folders are included at startup, when you rescan, or when another change triggers a reload."), &dialog};
  discovery_hint->setWordWrap (true);
  auto actions = new QHBoxLayout;
  auto add = new QPushButton {tr ("Add &files..."), &dialog};
  auto add_folder = new QPushButton {tr ("Add f&older..."), &dialog};
  auto remove = new QPushButton {tr ("&Remove"), &dialog};
  auto folder = new QPushButton {tr ("Open fol&der"), &dialog};
  add->setObjectName ("history_add_files");
  add_folder->setObjectName ("history_add_folder");
  remove->setObjectName ("history_remove");
  folder->setObjectName ("history_open_folder");
  add->setAccessibleName (tr ("Add read-only ADIF history files"));
  add_folder->setAccessibleName (tr ("Add read-only ADIF history folder"));
  remove->setAccessibleName (tr ("Remove selected history sources"));
  folder->setAccessibleName (tr ("Open selected history source folder"));
  for (auto button : {add, add_folder, remove, folder})
    {
      button->setAutoDefault (false);
      button->setFocusPolicy (Qt::StrongFocus);
    }
  actions->addWidget (add);
  actions->addWidget (add_folder);
  actions->addStretch ();
  layout->addLayout (actions);
  auto selection_actions = new QHBoxLayout;
  selection_actions->addWidget (remove);
  selection_actions->addWidget (folder);
  selection_actions->addStretch ();
  layout->addLayout (selection_actions);
  layout->addWidget (discovery_hint);
  auto hint = new QLabel {&dialog};
  hint->setWordWrap (true);
  layout->addWidget (hint);
  auto update_actions = [sources, remove, folder, recursive] {
      auto const selected = sources->selectedItems ();
      remove->setEnabled (!selected.isEmpty ());
      folder->setEnabled (selected.size () == 1);
      QSignalBlocker blocker {recursive};
      bool const single_folder = selected.size () == 1 && selected.first ()->data (Qt::UserRole + 1).toBool ();
      recursive->setEnabled (single_folder);
      recursive->setChecked (single_folder && selected.first ()->data (Qt::UserRole + 2).toBool ());
    };
  connect (sources, &QListWidget::itemSelectionChanged, &dialog, update_actions);
  update_actions ();
  connect (recursive, &QCheckBox::toggled, &dialog, [sources, update_item] (bool checked) {
      auto const selected = sources->selectedItems ();
      if (selected.size () == 1 && selected.first ()->data (Qt::UserRole + 1).toBool ())
        {
          selected.first ()->setData (Qt::UserRole + 2, checked);
          update_item (selected.first ());
        }
    });
  connect (add, &QPushButton::clicked, &dialog, [&dialog, sources, hint, append_item, selected_paths, &primary_path] {
      auto paths = QFileDialog::getOpenFileNames (&dialog, tr ("Add read-only ADIF history"),
                                                 QFileInfo {primary_path}.absolutePath (),
                                                 tr ("ADIF files (*.adi *.adif);;All files (*)"));
      if (paths.isEmpty ()) return;
      auto const existing = selected_paths ();
      auto const proposed = existing + paths;
      auto const normalized = WorkedBefore::normalize_history_files (proposed, primary_path);
      for (auto const& path : normalized)
        if (!existing.contains (path)) append_item (path, false, false);
      hint->setText (normalized.size () < proposed.size ()
        ? tr ("Already selected files and the writable WSJT-X log were skipped.") : QString {});
      if (sources->count ()) sources->setCurrentRow (sources->count () - 1);
      sources->setFocus ();
    });
  connect (add_folder, &QPushButton::clicked, &dialog,
           [&dialog, sources, hint, append_item, selected_folders, &primary_path] {
      auto const path = QFileDialog::getExistingDirectory (&dialog, tr ("Add read-only ADIF history folder"),
                                                          QFileInfo {primary_path}.absolutePath (),
                                                          QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);
      if (path.isEmpty ()) return;
      auto const existing = selected_folders ();
      auto proposed = existing;
      proposed.append ({path, false});
      auto const normalized = WorkedBefore::normalize_history_folders (proposed);
      QListWidgetItem * item = nullptr;
      if (normalized.size () > existing.size ())
        item = append_item (normalized.last ().path, true, false);
      else
        {
          auto const normalized_path = WorkedBefore::normalize_history_folders ({{path, false}}).first ().path;
          for (int row = 0; row != sources->count (); ++row)
            {
              auto candidate = sources->item (row);
              if (!candidate->data (Qt::UserRole + 1).toBool ()) continue;
#ifdef Q_OS_WIN
              if (candidate->data (Qt::UserRole).toString ().compare (normalized_path, Qt::CaseInsensitive) == 0)
#else
              if (candidate->data (Qt::UserRole).toString () == normalized_path)
#endif
                { item = candidate; break; }
            }
        }
      sources->setCurrentItem (item, QItemSelectionModel::ClearAndSelect);
      hint->setText (normalized.size () == existing.size () ? tr ("This folder is already selected.") : QString {});
      sources->setFocus ();
    });
  connect (remove, &QPushButton::clicked, &dialog, [sources, hint] {
      for (auto item : sources->selectedItems ()) delete item;
      hint->setText (tr ("Removed from this selection. The files have not been deleted."));
      sources->setFocus ();
    });
  connect (folder, &QPushButton::clicked, &dialog, [sources] {
      auto const selected = sources->selectedItems ();
      if (selected.size () == 1)
        {
          auto const item = selected.first ();
          auto const path = item->data (Qt::UserRole).toString ();
          QDesktopServices::openUrl (QUrl::fromLocalFile (
            item->data (Qt::UserRole + 1).toBool () ? path : QFileInfo {path}.absolutePath ()));
        }
    });

  auto status_label = new QLabel {tr ("Last scan of saved sources:"), &dialog};
  status_label->setWordWrap (true);
  layout->addWidget (status_label);
  auto status = new QTextEdit {&dialog};
  status->setReadOnly (true);
  status->setMaximumHeight (130);
  status->setMinimumHeight (status->fontMetrics ().lineSpacing () * 3 + status->frameWidth () * 2);
  status->setAccessibleName (tr ("Worked-before scan result and source errors"));
  status_label->setBuddy (status);
  auto update_status = [this, status] {
      auto summary = worked_before_status_.isEmpty () ? tr ("Worked-before history has not been scanned.") : worked_before_status_;
      status->setPlainText (summary + (worked_before_errors_.isEmpty () ? QString {} : "\n\n" + worked_before_errors_));
    };
  update_status ();
  connect (self_, &Configuration::worked_before_status_changed, &dialog, update_status);
  layout->addWidget (status);
  auto rescan = new QPushButton {tr ("Rescan saved sources"), &dialog};
  rescan->setAutoDefault (false);
  rescan->setFocusPolicy (Qt::StrongFocus);
  rescan->setEnabled (logbook_);
  rescan->setToolTip (tr ("Scan the currently saved sources. This dialog's source changes take effect after Settings OK."));
  connect (rescan, &QPushButton::clicked, &dialog, [this] { on_rescan_log_push_button_clicked (false); });
  layout->addWidget (rescan);
  auto apply_log_choice = [this, primary, default_log, sources, update_item, hint, &primary_path, &chosen_log] {
      auto const previous = primary_path;
      primary_path = adif_log_path (chosen_log);
      if (primary_path != previous)
        hint->setText (tr ("The previous log is no longer read for worked-before status unless you add it as a history source."));
      primary->setText (QDir::toNativeSeparators (primary_path));
      primary->setCursorPosition (0);
      default_log->setEnabled (!chosen_log.isEmpty ());
      for (int row = 0; row != sources->count (); ++row) update_item (sources->item (row));
    };
  connect (change_log, &QPushButton::clicked, &dialog, [this, &dialog, primary, apply_log_choice, &chosen_log] {
      auto const path = QFileDialog::getSaveFileName (&dialog, tr ("Writable WSJT-X ADIF log"),
                                                     QDir::fromNativeSeparators (primary->text ()),
                                                     tr ("ADIF files (*.adi *.adif);;All files (*)"),
                                                     nullptr, QFileDialog::DontConfirmOverwrite);
      if (path.isEmpty ()) return;
      auto absolute = [] (QString const& file) {return QDir::cleanPath (QFileInfo {file}.absoluteFilePath ());};
      chosen_log = absolute (path);
      auto const default_path = absolute (adif_log_path ({}));
#ifdef Q_OS_WIN
      if (chosen_log.compare (default_path, Qt::CaseInsensitive) == 0) chosen_log.clear ();
#else
      if (chosen_log == default_path) chosen_log.clear ();
#endif
      apply_log_choice ();
    });
  connect (default_log, &QPushButton::clicked, &dialog, [apply_log_choice, &chosen_log] {
      chosen_log.clear ();
      apply_log_choice ();
    });
  auto buttons = new QDialogButtonBox {QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog};
  buttons->button (QDialogButtonBox::Ok)->setFocusPolicy (Qt::StrongFocus);
  buttons->button (QDialogButtonBox::Cancel)->setFocusPolicy (Qt::StrongFocus);
  connect (buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
  connect (buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
  outer_layout->addWidget (buttons);
  dialog.resize (650, 680);
  auto screen = windowHandle () ? windowHandle ()->screen () : QGuiApplication::primaryScreen ();
  if (screen) dialog.resize (dialog.size ().boundedTo (screen->availableGeometry ().size () - QSize {40, 60}));
  primary->setCursorPosition (0);
  sources->setFocus ();
  if (dialog.exec () == QDialog::Accepted)
    {
      next_adif_log_file_ = chosen_log;
      next_supplemental_history_files_ = selected_paths ();
      next_supplemental_history_folders_ = selected_folders ();
      nbm_other_adif_show ();   // voce 560: la casella segue la lista
    }
}

// IC8TEM-Claude (22/12, voce 560, IW1DQS riferito da IC8TEM: «poter usare il precedente adif di un altro programma per ft8
// (opzionale, perché non tutti vogliono questo)»): la lettura c'era gia', ma solo in fondo a «Fonti dello storico». Qui una
// casella con il suo file, spenta di serie. Lavora sulla stessa lista: niente doppia impostazione.
void Configuration::impl::nbm_other_adif_build ()
{
  auto * grid = qobject_cast<QGridLayout *> (ui_->groupBox_12->layout ());
  if (!grid || nbm_other_adif_check_) return;
  auto * box = new QWidget {ui_->groupBox_12};
  auto * v = new QVBoxLayout {box};
  v->setContentsMargins (0, 0, 0, 0);
  nbm_other_adif_check_ = new QCheckBox {tr ("Also use the ADIF of another program"), box};
  nbm_other_adif_check_->setObjectName (QStringLiteral ("nbm_other_adif_check_box"));
  // IC8TEM-Claude (28/12, voce 805, IZ8ESX: «Lo legge solamente o ci scrive?»): spenta di serie
  nbm_other_append_check_ = new QCheckBox {tr ("Also add my new QSOs there"), box};
  nbm_other_append_check_->setObjectName (QStringLiteral ("nbm_other_adif_append_check_box"));
  nbm_other_append_check_->setToolTip (tr ("Every new QSO made with NBMODES is also added at the end of that file (WSJT-X, JTDX or MSHV log). "
                                          "What is already there is never changed, and a copy of the file is kept first. "
                                          "The other program shows these QSOs when you restart it."));
  nbm_other_adif_line_ = new QLineEdit {box};
  nbm_other_adif_line_->setObjectName (QStringLiteral ("nbm_other_adif_line_edit"));
  nbm_other_adif_line_->setReadOnly (true);
  nbm_other_adif_line_->setAccessibleName (tr ("ADIF file of the other program"));
  auto * pick = new QPushButton {tr ("Choose file…"), box};
  pick->setObjectName (QStringLiteral ("nbm_other_adif_push_button"));
  pick->setAutoDefault (false);
  auto * row = new QHBoxLayout;
  row->addWidget (nbm_other_adif_line_, 1);
  row->addWidget (pick);
  v->addWidget (nbm_other_adif_check_);
  v->addLayout (row);
  v->addWidget (nbm_other_append_check_);
  grid->addWidget (box, grid->rowCount (), 0, 1, qMax (1, grid->columnCount ()));
  connect (nbm_other_append_check_, &QCheckBox::clicked, this, [this] (bool on) {
      next_other_append_ = on;
      other_append_touched_ = true;
      nbm_other_adif_show ();
    });
  connect (nbm_other_adif_check_, &QCheckBox::clicked, this, [this] (bool on) {nbm_other_adif_change (on, false);});
  connect (pick, &QPushButton::clicked, this, [this] {nbm_other_adif_change (true, true);});
}

void Configuration::impl::nbm_other_adif_show ()
{
  if (!nbm_other_adif_check_) return;
  auto const s = nbm::otheradif::state (next_supplemental_history_files_, next_other_adif_path_);
  nbm_other_adif_check_->setChecked (s.on);
  nbm_other_adif_line_->setText (QDir::toNativeSeparators (s.path));
  nbm_other_adif_line_->setToolTip (QDir::toNativeSeparators (s.path));
  nbm_other_adif_line_->setCursorPosition (0);
  nbm_other_adif_line_->setEnabled (s.on);
  bool const append = s.on && next_other_append_;
  nbm_other_append_check_->setEnabled (s.on);
  nbm_other_append_check_->setChecked (append);
  // il fumetto «il file viene solo letto» vale solo finche' e' vero
  nbm_other_adif_check_->setToolTip (append ? nbm_other_append_check_->toolTip ()
    : tr ("The QSOs of WSJT-X, JTDX, MSHV or of your station log also count as worked before, on every band and mode, "
          "following the rules you have chosen. The file is only read: new QSOs go only into the NBMODES log, "
          "and the QSOs of this file are never sent to online services."));
}

void Configuration::impl::nbm_other_adif_change (bool on, bool pick)
{
  auto path = nbm::otheradif::state (next_supplemental_history_files_, next_other_adif_path_).path;
  if (on && (pick || path.isEmpty ()))
    {
      auto start = path;
      if (start.isEmpty ())
        {
          auto const found = nbm::otheradif::candidates ({});
          start = found.isEmpty () ? QDir::homePath () : found.first ().path;
        }
      auto const chosen = QFileDialog::getOpenFileName (this, tr ("ADIF file of the other program"), start,
                                                       tr ("ADIF files (*.adi *.adif);;All files (*)"));
      if (nbm::otheradif::sameFile (chosen, adif_log_path (next_adif_log_file_)))
        MessageBox::information_message (this, tr ("This is the NBMODES log: it is already used."));
      else path = chosen;
      if (chosen.isEmpty () || path != chosen) {nbm_other_adif_show (); return;}   // rinuncia: resta com'era
    }
  if (!on || !nbm::otheradif::sameFile (path, next_other_adif_path_))   // voce 805: su un altro file si scrive solo se lo si chiede
    {
      next_other_append_ = false;
      other_append_touched_ = true;
    }
  next_supplemental_history_files_ = nbm::otheradif::apply (next_supplemental_history_files_, next_other_adif_path_, on, path);
  next_other_adif_path_ = path;
  nbm_other_adif_show ();
}

// IC8TEM-Claude (18/12, voce 492 terzo punto, IC8TEM: «niente download in prova»): in --test-mode i pulsanti di
// scaricamento (cty.dat, CALL3, CALL3 EME, libhamlib) non toccano internet ne' i file: solo una riga nel registro
static bool nbm_test_no_download (char const* what)
{
  if (nbm::testnet::fileDownload (QStandardPaths::isTestModeEnabled ()) != nbm::testnet::Net::Blocked) return false;
  LOG_INFO (what << ": --test-mode, niente scaricamento (prove senza internet)");
  return true;
}

void Configuration::impl::on_CTY_download_button_clicked (bool /*clicked*/)
{
  if (nbm_test_no_download ("cty.dat")) return;
  ui_->CTY_download_button->setEnabled (false); // disable button until download is complete
  QDir dataPath {QStandardPaths::writableLocation (QStandardPaths::DataLocation)};
  cty_download_.configure(network_manager_,
                          "https://www.country-files.com/bigcty/cty.dat",
                          dataPath.absoluteFilePath("cty.dat"),
                          "WSJT-X CTY Downloader");

  connect (&cty_download_, &FileDownload::complete, this, &Configuration::impl::after_CTY_downloaded, Qt::UniqueConnection);
  connect (&cty_download_, &FileDownload::error, this, &Configuration::impl::error_during_CTY_download, Qt::UniqueConnection);
  cty_download_.start_download();
}

void Configuration::impl::set_CTY_DAT_version(QString const& version)
{
  ui_->CTY_file_label->setText(QString{"CTY File Version: %1"}.arg(version));
}

void Configuration::impl::error_during_CTY_download (QString const& reason)
{
  MessageBox::warning_message (this, tr ("Error Loading CTY.DAT"), reason);
  after_CTY_downloaded();
}

void Configuration::impl::after_CTY_downloaded ()
{
  ui_->CTY_download_button->setEnabled (true);
  if (logbook_) {
    logbook_->rescan ();
    ui_->CTY_file_label->setText(QString{"CTY File Version: %1"}.arg(logbook_->cty_version()));
  }
}

void Configuration::impl::on_CALL3_download_button_clicked (bool /*clicked*/)
{
  if (nbm_test_no_download ("CALL3.TXT (WSJT-X Improved)")) return;   // prima di spostare CALL3.TXT in CALL3_backup
  ui_->CALL3_download_button->setEnabled (false); // disable button until download is complete
  QDir dataPath {QStandardPaths::writableLocation (QStandardPaths::DataLocation)};
  QFile g {dataPath.absolutePath() + "/" + "CALL3_backup.TXT"};
  if (g.exists()) QFile::rename(dataPath.absolutePath() + "/" + "CALL3_backup.TXT", dataPath.absolutePath() + "/" + "CALL3_backup.tmp");
  QFile f {dataPath.absolutePath() + "/" + "CALL3.TXT"};
  if (f.exists()) QFile::rename(dataPath.absolutePath() + "/" + "CALL3.TXT", dataPath.absolutePath() + "/" + "CALL3_backup.TXT");
  call3_download_.configure(network_manager_,
                            "https://wsjt-x-improved.sourceforge.io/CALL3.TXT",
                            dataPath.absoluteFilePath("CALL3.TXT"),
                            "Downloading latest CALL3.TXT file");

  connect (&call3_download_, &FileDownload::complete, this, &Configuration::impl::after_CALL3_downloaded, Qt::UniqueConnection);
  connect (&call3_download_, &FileDownload::error, this, &Configuration::impl::error_during_CALL3_download, Qt::UniqueConnection);
  call3_download_.start_download();
  ui_->CALL3_file_label->setText("Downloading ...");
}

void Configuration::impl::on_CALL3_EME_download_button_clicked (bool /*clicked*/)
{
  if (nbm_test_no_download ("CALL3_EME.TXT (WSJT-X Improved)")) return;
  ui_->CALL3_EME_download_button->setEnabled (false); // disable button until download is complete
  QDir dataPath {QStandardPaths::writableLocation (QStandardPaths::DataLocation)};
  QFile g {dataPath.absolutePath() + "/" + "CALL3_backup.TXT"};
  if (g.exists()) QFile::rename(dataPath.absolutePath() + "/" + "CALL3_backup.TXT", dataPath.absolutePath() + "/" + "CALL3_backup.tmp");
  QFile f {dataPath.absolutePath() + "/" + "CALL3.TXT"};
  if (f.exists()) QFile::rename(dataPath.absolutePath() + "/" + "CALL3.TXT", dataPath.absolutePath() + "/" + "CALL3_backup.TXT");
  call3_download_.configure(network_manager_,
                            "https://wsjt-x-improved.sourceforge.io/CALL3_EME.TXT",
                            dataPath.absoluteFilePath("CALL3.TXT"),
                            "Downloading latest CALL3.TXT file");

  connect (&call3_download_, &FileDownload::complete, this, &Configuration::impl::after_CALL3_downloaded, Qt::UniqueConnection);
  connect (&call3_download_, &FileDownload::error, this, &Configuration::impl::error_during_CALL3_download, Qt::UniqueConnection);
  call3_download_.start_download();
  ui_->CALL3_file_label->setText("Downloading ...");
}

void Configuration::impl::error_during_CALL3_download (QString const& reason)
{
  MessageBox::warning_message (this, tr ("Error Loading CALL3.TXT file"), reason);
  ui_->CALL3_download_button->setEnabled (true);
  ui_->CALL3_EME_download_button->setEnabled (true);
  QDir dataPath {QStandardPaths::writableLocation (QStandardPaths::DataLocation)};
  QFile f {dataPath.absolutePath() + "/" + "CALL3.TXT"};
  if (!f.exists()) QFile::copy(dataPath.absolutePath() + "/" + "CALL3_backup.TXT", dataPath.absolutePath() + "/" + "CALL3.TXT");
  QFile g {dataPath.absolutePath() + "/" + "CALL3_backup.TXT"};
  QFile h {dataPath.absolutePath() + "/" + "CALL3_backup.tmp"};
  if (!g.exists() and h.exists()) {
    QFile::rename(dataPath.absolutePath() + "/" + "CALL3_backup.tmp", dataPath.absolutePath() + "/" + "CALL3_backup.TXT");
  } else {
    if (h.exists()) QFile::remove(dataPath.absolutePath() + "/" + "CALL3_backup.tmp");
  }
  read_CALL3_version ();
}

void Configuration::impl::after_CALL3_downloaded ()
{
  ui_->CALL3_download_button->setEnabled (true);
  ui_->CALL3_EME_download_button->setEnabled (true);
  QDir dataPath {QStandardPaths::writableLocation (QStandardPaths::DataLocation)};
  QFile g {dataPath.absolutePath() + "/" + "CALL3_backup.TXT"};
  QFile h {dataPath.absolutePath() + "/" + "CALL3_backup.tmp"};
  if (!g.exists() and h.exists()) {
    QFile::rename(dataPath.absolutePath() + "/" + "CALL3_backup.tmp", dataPath.absolutePath() + "/" + "CALL3_backup.TXT");
  } else {
    if (h.exists()) QFile::remove(dataPath.absolutePath() + "/" + "CALL3_backup.tmp");
  }
  read_CALL3_version ();
}

void Configuration::impl::read_CALL3_version ()
{
  QString text;
  QDir dataPath {QStandardPaths::writableLocation (QStandardPaths::DataLocation)};
  QFile call3file {dataPath.absolutePath() + "/" + "CALL3.TXT"};
    QTextStream call3stream(&call3file);
    if(call3file.open (QIODevice::ReadOnly | QIODevice::Text)) {
        while (!call3stream.atEnd()) {
            text = call3stream.readLine();
            if (text.contains("// Version:")) break;
        }
        call3stream.flush();
        call3file.close();
    }
  if (text.contains("// Version:")) {
    ui_->CALL3_file_label->setText("CALL3 File Version:" + text.mid(11,30));
  } else {
    ui_->CALL3_file_label->setText("CALL3 File Version: not available");
  }
}

void Configuration::impl::on_LotW_CSV_fetch_push_button_clicked (bool /*checked*/)
{
  lotw_users_.load (ui_->LotW_CSV_URL_line_edit->text (), true, true);
  ui_->LotW_CSV_fetch_push_button->setEnabled (false);
}

void Configuration::impl::on_decoded_text_font_push_button_clicked ()
{
  next_decoded_text_font_ = QFontDialog::getFont (0, next_decoded_text_font_, this
                                                  , tr ("WSJT-X Decoded Text Font Chooser")
                                                  , QFontDialog::MonospacedFonts
                                                  );
}

void Configuration::impl::on_hamlib_download_button_clicked (bool /*clicked*/)
{
#ifdef WIN32
  if (nbm_test_no_download ("libhamlib-4.dll")) return;   // revisione: fuori da Windows resta l'avviso di prima
  extern char* hamlib_version2;
  QString hamlib = QString(QLatin1String(hamlib_version2));
  SettingsGroup g {settings_, "Configuration"};
  settings_->setValue ("HamlibBackedUp", hamlib);
  settings_->sync ();
  QDir dataPath = QCoreApplication::applicationDirPath();
  QFile f1 {dataPath.absolutePath() + "/" + "libhamlib-4_old.dll"};
  QFile f2 {dataPath.absolutePath() + "/" + "libhamlib-4_new.dll"};
  if (f1.exists()) f1.remove();
  if (f2.exists()) f2.remove();
  ui_->hamlib_download_button->setEnabled (false);
  ui_->revert_update_button->setEnabled (false);
  if (ui_->rbHamlib32->isChecked()) {
    hamlib_download_.configure(network_manager_,
                               "https://hamlib.sourceforge.net/snapshots-4.7/dll32/libhamlib-4.dll",
                               dataPath.absoluteFilePath("libhamlib-4_new.dll"),
                               "Downloading latest libhamlib-4.dll");
  } else {
    hamlib_download_.configure(network_manager_,
                               "https://hamlib.sourceforge.net/snapshots-4.7/dll64/libhamlib-4.dll",
                               dataPath.absoluteFilePath("libhamlib-4_new.dll"),
                               "Downloading latest libhamlib-4.dll");
  }
  connect (&hamlib_download_, &FileDownload::complete, this, &Configuration::impl::after_hamlib_downloaded, Qt::UniqueConnection);
  connect (&hamlib_download_, &FileDownload::error, this, &Configuration::impl::error_during_hamlib_download, Qt::UniqueConnection);
  ui_->in_use->setText("Downloading ...");

  hamlib_download_.start_download();
#else
  MessageBox::warning_message (this, tr ("Hamlib update only available on Windows."));
#endif
}

void Configuration::impl::error_during_hamlib_download (QString const& reason)
{
  QDir dataPath = QCoreApplication::applicationDirPath();
  MessageBox::warning_message (this, tr ("Error Loading libhamlib-4.dll"), reason);
  ui_->hamlib_download_button->setEnabled (true);
  ui_->revert_update_button->setEnabled (true);
#ifdef WIN32
  extern char* hamlib_version2;
  QString hamlib = QString(QLatin1String(hamlib_version2));
  ui_->in_use->setText(hamlib);
#else
  extern char* hamlib_version2;
  QString hamlib = QString(QLatin1String(hamlib_version2));
  ui_->in_use->setText(hamlib);
#endif
}

void Configuration::impl::after_hamlib_downloaded ()
{
  QDir dataPath = QCoreApplication::applicationDirPath();
  QFile::rename(dataPath.absolutePath() + "/" + "libhamlib-4.dll", dataPath.absolutePath() + "/" + "libhamlib-4_old.dll");
  QTimer::singleShot (1000, this, [=] {
    bool const replaced = QFile::rename(dataPath.absolutePath() + "/" + "libhamlib-4_new.dll", dataPath.absolutePath() + "/" + "libhamlib-4.dll");
    ui_->in_use->setText("Download completed. Restart the program.");
    // IC8TEM-Claude (22/12, voce 566): la DLL ufficiale non ha l'attesa della seriale di NBMODES
    if (replaced)
      LOG_INFO ("voce 566: libhamlib-4.dll ufficiale al posto di quella di NBMODES: dal prossimo avvio la CAT su porta COM usa piu' CPU (per tornare a quella di NBMODES si reinstalla NBMODES)");
    else
      LOG_WARN ("voce 566: libhamlib-4.dll ufficiale scaricata ma non messa al suo posto");
  });
  QTimer::singleShot (1500, this, [=] {
    MessageBox::information_message (this, tr ("Hamlib Update successful \n\nNew Hamlib will be used after restart"));
    ui_->revert_update_button->setEnabled (true);
    ui_->hamlib_download_button->setEnabled (true);
  });
}

void Configuration::impl::on_revert_update_button_clicked (bool /*clicked*/)
{
#ifdef WIN32
  QDir dataPath = QCoreApplication::applicationDirPath();
  QFile f {dataPath.absolutePath() + "/" + "libhamlib-4_old.dll"};
  if (f.exists()) {
    ui_->revert_update_button->setEnabled (false);
    ui_->hamlib_download_button->setEnabled (false);
    QFile::rename(dataPath.absolutePath() + "/" + "libhamlib-4.dll", dataPath.absolutePath() + "/" + "libhamlib-4_new.dll");
    QTimer::singleShot (1000, this, [=] {
      QFile::copy(dataPath.absolutePath() + "/" + "libhamlib-4_old.dll", dataPath.absolutePath() + "/" + "libhamlib-4.dll");
    });
    QTimer::singleShot (2000, this, [=] {
      MessageBox::information_message (this, tr ("Hamlib successfully reverted \n\nReverted Hamlib will be used after restart"));
      ui_->revert_update_button->setEnabled (true);
      ui_->hamlib_download_button->setEnabled (true);
    });
  } else {
    MessageBox::warning_message (this, tr ("No Hamlib update found that could be reverted"));
  }
#else
  MessageBox::warning_message (this, tr ("Hamlib update only available on Windows."));
#endif
}

void Configuration::impl::display_file_information ()
{
#ifdef WIN32
  QDir dataPath = QCoreApplication::applicationDirPath();
  extern char* hamlib_version2;
  QString hamlib = QString(QLatin1String(hamlib_version2));
  ui_->in_use->setText(hamlib);
  QFileInfo fi2(dataPath.absolutePath() + "/" + "libhamlib-4_old.dll");
  QString birthTime2 = fi2.birthTime().toString("yyyy-MM-dd hh:mm");
  QFile f {dataPath.absolutePath() + "/" + "libhamlib-4_old.dll"};
  if (f.exists()) {
    if (hamlib_backed_up_=="") {
      ui_->backed_up->setText(QString{"no hamlib data available, file saved %1"}.arg(birthTime2));
    } else {
      ui_->backed_up->setText(hamlib_backed_up_);
    }
  } else {
      ui_->backed_up->setText("");
  }
#else
  extern char* hamlib_version2;
  QString hamlib = QString(QLatin1String(hamlib_version2));
  ui_->in_use->setText(hamlib);
#endif
}

void Configuration::impl::on_DXCC_check_box_toggled (bool)
{
  update_DXCC_control_availability ();
}

void Configuration::impl::update_DXCC_control_availability ()
{
  auto const enabled = ui_->DXCC_check_box->isChecked ();
  ui_->ppfx_check_box->setEnabled (enabled);
  ui_->show_country_names_check_box->setEnabled (enabled);
}

void Configuration::impl::on_PTT_port_combo_box_currentTextChanged (QString const& /* text */)
{
  set_rig_invariants ();
}

void Configuration::impl::on_CAT_port_combo_box_currentTextChanged (QString const& /* text */)
{
  set_rig_invariants ();
}

void Configuration::impl::on_CAT_serial_baud_combo_box_currentIndexChanged (int /* index */)
{
  set_rig_invariants ();
}

void Configuration::impl::on_rig_combo_box_currentIndexChanged (int /* index */)
{
  set_rig_invariants ();
  check_cat_address ();   // voce 105
  {
    auto const engine = ui_->rig_combo_box->currentData (nbm_rig_engine_role).toString ();
    ui_->rig_combo_box->setToolTip (engine.isEmpty () ? QString {} : tr ("Engine: %1").arg (engine));
  }
  // voce 41: i driver CAT nativi non leggono potenza e ROS
  if(nbm::rigs::Engine::Native == nbm::rigs::engineOf (ui_->rig_combo_box->currentText()) ||
     ui_->rig_combo_box->currentText().startsWith("OmniRig") || ui_->rig_combo_box->currentText().startsWith("DX Lab") ||
     ui_->rig_combo_box->currentText().startsWith("Ham Radio") || ui_->rig_combo_box->currentText().startsWith("Kenwood TS-480") ||
     ui_->rig_combo_box->currentText().startsWith("Kenwood TS-850") ||
     ui_->rig_combo_box->currentText().startsWith("Kenwood TS-870")) {
     ui_->PWR_and_SWR_check_box->setChecked (false);
     ui_->PWR_and_SWR_check_box->setEnabled (false);
     ui_->check_SWR_check_box->setChecked (false);
     ui_->check_SWR_check_box->setEnabled (false);
  }
}

void Configuration::impl::on_PWR_and_SWR_check_box_toggled (bool)
{
  update_PWR_and_SWR_control_availability ();
}

void Configuration::impl::update_PWR_and_SWR_control_availability ()
{
  ui_->check_SWR_check_box->setEnabled (ui_->PWR_and_SWR_check_box->isChecked ());
}

// IC8TEM-Claude (16/12, voce 413): accendere e spegnere via CAT solo con i motori che lo fanno da NBMODES
// (regole in Transceiver/NbmRigPower.hpp): accensione Hamlib e CAT nativo su seriale/USB e TCI, spegnimento
// senza TCI.
bool Configuration::impl::power_on_capable (QString const& rig) const
{
  if (!transceiver_factory_.supported_transceivers ().contains (rig)) return false;
  return nbm::rigpower::canPowerOn (transceiver_factory_.CAT_port_type (rig),
                                    TransceiverFactory::basic_transceiver_name_ == rig)
    && transceiver_factory_.can_switch_power (rig, true);
}

bool Configuration::impl::power_off_capable (QString const& rig) const
{
  if (!transceiver_factory_.supported_transceivers ().contains (rig)) return false;
  return nbm::rigpower::canPowerOff (transceiver_factory_.CAT_port_type (rig),
                                     TransceiverFactory::basic_transceiver_name_ == rig)
    && transceiver_factory_.can_switch_power (rig, false);
}

void Configuration::impl::update_rig_power_availability ()
{
  auto const rig = ui_->rig_combo_box->currentText ();
  ui_->rig_power_check_box->setEnabled (power_on_capable (rig));
  ui_->rig_power_off_check_box->setEnabled (power_off_capable (rig));
}

void Configuration::impl::on_CAT_poll_interval_spin_box_valueChanged (int /* value */)
{
  set_rig_invariants ();
}

void Configuration::impl::on_test_CAT_push_button_clicked ()
{
  if (!validate ())
    {
      return;
    }

  ui_->test_CAT_push_button->setStyleSheet ({});
  bool const opened = open_rig (true);   // voce 491: falso anche se la prova non e' partita (ricerca del CAT, blocco TX)
  if (opened && !rig_opened_listen_only_)   // voce 556
    {
      cat_open_late_logged_ = false;
      cat_open_timer_->start ();
    }

  set_rig_invariants ();
  // IC8TEM-Claude (18/12, voce 491, IC8TEM: i pezzi «per dopo la 1.11.0» si fanno ora): nella copia in solo ascolto la
  // radio scelta e' di un altro NBMODES e si e' aperta la «None», che risponde sempre: prima il pulsante diventava verde
  if (opened && rig_opened_listen_only_)
    {
      ui_->test_CAT_push_button->setStyleSheet ("QPushButton {background-color: red;}");
      LOG_INFO ("Test CAT: radio gia' comandata da un altro NBMODES, nessuna prova");
      MessageBox::warning_message (this, tr ("Radio already in use"),
                                   tr ("Another NBMODES is controlling this radio: the CAT test is not possible from this "
                                       "copy, which only receives the audio. To control the radio from here, close the "
                                       "other NBMODES and restart this one, or choose another radio or port."));
    }
}

// IC8TEM-Claude (22/12, voce 556): passaggio in corso, per l'operatore
QString Configuration::impl::cat_open_step_text (nbm::cat::OpenTiming::Step step)
{
  using Step = nbm::cat::OpenTiming::Step;
  switch (step)
    {
    case Step::Prepare:
    case Step::Queue: return tr ("closing the previous connection");
    case Step::Start:
    case Step::Port: return tr ("opening the port");
    case Step::Server: return tr ("connecting to the program or network");
    case Step::Answer: return tr ("waiting for the answer");
    case Step::Vfo: return tr ("reading the VFOs");
    case Step::Resolution: return tr ("checking the frequency step");
    case Step::Audio: return tr ("starting the audio");
    case Step::FirstRead:
    case Step::Deliver: return tr ("reading the radio");
    }
  return {};
}

void Configuration::impl::cat_open_show (QString const& text)
{
  cat_open_message_ = text;
  ui_->test_PTT_status_label->setText (text);
  ui_->test_PTT_status_label->setVisible (true);
}

void Configuration::impl::cat_open_hide ()
{
  if (!cat_open_message_.isEmpty () && ui_->test_PTT_status_label->text () == cat_open_message_)
    {
      ui_->test_PTT_status_label->clear ();
      ui_->test_PTT_status_label->hide ();
    }
  cat_open_message_.clear ();
}

void Configuration::impl::cat_open_tick ()
{
  nbm::cat::OpenTiming::Step step;
  qint64 elapsed;
  if (!rig_active_ || !nbm::cat::openTiming ().progress (&step, &elapsed))
    {
      cat_open_timer_->stop ();
      cat_open_hide ();
      return;
    }
  if (elapsed >= 10000 && !cat_open_late_logged_)
    {
      cat_open_late_logged_ = true;
      LOG_WARN ("Test CAT: dopo 10 s la radio non e' ancora collegata, passaggio in corso: " << nbm::cat::OpenTiming::name (step));
    }
  if (elapsed < 1000 || !isVisible () || test_ptt_state_ != TestPttState::Idle) return;
  cat_open_show (tr ("Connecting to the radio: %1 (%2 s)").arg (cat_open_step_text (step)).arg (elapsed / 1000));
}

QString Configuration::impl::cat_open_line (nbm::cat::OpenTiming::Report const& report, bool online, bool test) const
{
  // voce 491: in solo ascolto la radio non si apre, e' in mano a un altro NBMODES
  if (!report.valid || rig_opened_listen_only_) return {};
  auto line = cat_open_label_;
  if (test) line += QStringLiteral (" (Test CAT)");
  if (online) line += QStringLiteral (" collegata in %1 ms: ").arg (report.total);
  else line += QStringLiteral (" non collegata dopo %1 ms, ferma in: %2; ")
    .arg (report.total).arg (QString::fromLatin1 (nbm::cat::OpenTiming::name (report.last)));
  return line + report.text ();
}

void Configuration::impl::cat_open_finished (bool online)
{
  auto const report = nbm::cat::openTiming ().finish (online);
  if (!report.valid) return;
  bool const test = cat_open_timer_ && cat_open_timer_->isActive ();
  if (test) cat_open_timer_->stop ();
  cat_open_hide ();
  auto const line = cat_open_line (report, online, test);
  if (line.isEmpty ()) return;
  if (online) LOG_INFO (line.toStdString ());
  else LOG_WARN (line.toStdString ());
  if (!test || !online || report.total < 1000 || !isVisible () || test_ptt_state_ != TestPttState::Idle) return;
  auto const seconds = [] (qint64 ms) {return QLocale {}.toString (ms / 1000., 'f', 1);};
  auto const longest = report.longest ();
  cat_open_show (tr ("Radio connected in %1 s (longest step: %2, %3 s)")
    .arg (seconds (report.total)).arg (cat_open_step_text (longest.step)).arg (seconds (longest.ms)));
}

void Configuration::impl::on_pbTestCloudlog_clicked ()
{
  cloudlog_.checkConnection ({ui_->leCloudlogApiUrl->text (),
                              ui_->leCloudlogApiKey->text (),
                              cloudlog_station_profile_id (), ui_->cbCloudlogRadio->isChecked (),
                              ui_->cbCloudlog->isChecked ()});
}

void Configuration::impl::handle_cloudlog_connection_check_result (Cloudlog::ConnectionCheckResult const& result)
{
  if (!result.stationProfiles.isEmpty ())
    {
      set_cloudlog_station_profiles (result.stationProfiles);
    }

  ui_->pbTestCloudlog->setStyleSheet (cloudlog_connection_check_style (result.status));

  auto tooltip = result.message;
  if (!result.detail.isEmpty ())
    {
      tooltip += QStringLiteral ("\n") + result.detail;
    }
  ui_->pbTestCloudlog->setToolTip (tooltip);
}

void Configuration::impl::set_cloudlog_station_profiles (QList<Cloudlog::StationProfile> const& profiles)
{
  auto const current_id = cloudlog_station_profile_id ();
  ui_->cbCloudlogStationProfile->clear ();
  for (auto const& profile : profiles)
    {
      ui_->cbCloudlogStationProfile->addItem (Cloudlog::stationProfileDisplayText (profile), profile.id);
    }

  if (current_id > 0)
    {
      auto const index = ui_->cbCloudlogStationProfile->findData (current_id);
      if (index >= 0)
        {
          ui_->cbCloudlogStationProfile->setCurrentIndex (index);
        }
      else
        {
          ui_->cbCloudlogStationProfile->insertItem (0, QString::number (current_id), current_id);
          ui_->cbCloudlogStationProfile->setCurrentIndex (0);
        }
    }
  else if (ui_->cbCloudlogStationProfile->count () > 0)
    {
      ui_->cbCloudlogStationProfile->setCurrentIndex (0);
    }
}

qint32 Configuration::impl::cloudlog_station_profile_id () const
{
  bool ok {false};
  auto const current_text = ui_->cbCloudlogStationProfile->currentText ().trimmed ();
  auto const current_index = ui_->cbCloudlogStationProfile->currentIndex ();
  if (current_index >= 0 && ui_->cbCloudlogStationProfile->itemText (current_index).trimmed () == current_text)
    {
      auto const data = ui_->cbCloudlogStationProfile->itemData (current_index);
      auto const id = data.toInt (&ok);
      if (ok && id > 0)
        {
          return id;
        }
    }

  auto const prefix = current_text.section (QStringLiteral (" - "), 0, 0).trimmed ();
  auto const text_id = prefix.toInt (&ok);
  return ok && text_id > 0 ? text_id : 0;
}

void Configuration::impl::on_cbCloudlog_toggled (bool checked)
{
  auto const radio_enabled = ui_->cbCloudlogRadio->isChecked ();
  auto const enabled = checked || radio_enabled;
  ui_->api_url_label->setEnabled (enabled);
  ui_->api_key_label->setEnabled (enabled);
  ui_->station_profile_label->setEnabled (checked);
  ui_->leCloudlogApiUrl->setEnabled (enabled);
  ui_->leCloudlogApiKey->setEnabled (enabled);
  ui_->cbCloudlogStationProfile->setEnabled (checked);
  ui_->pbTestCloudlog->setEnabled (enabled);
  ui_->cloudlog_radio_name_label->setEnabled (radio_enabled);
  ui_->leCloudlogRadioName->setEnabled (radio_enabled);
  ui_->pbTestCloudlog->setStyleSheet ("QPushButton {background-color: none;}");
}

void Configuration::impl::on_cbCloudlogRadio_toggled (bool)
{
  on_cbCloudlog_toggled (ui_->cbCloudlog->isChecked ());
}

void Configuration::impl::on_cbEQSL_toggled (bool checked)
{
  ui_->eqsluser_label->setEnabled (checked);
  ui_->eqslpasswd_label->setEnabled (checked);
  // IC8TEM-Claude (20/12, voce 526): il QTH nickname serve anche all'invio a gruppo della finestra Log
  // (NBM/Upload/EqslQth tolta): si scrive anche con l'invio per QSO spento
  ui_->eqslnick_label->setEnabled (true);
  ui_->eqsluser_edit->setEnabled (checked);
  ui_->eqslpasswd_edit->setEnabled (checked);
  ui_->eqslnick_edit->setEnabled (true);
}

void Configuration::impl::on_test_PTT_push_button_clicked (bool checked)
{
  if (test_ptt_state_ != TestPttState::Idle || !checked)
    {
      bool const active = test_ptt_state_ == TestPttState::Active;
      stop_test_ptt ();
      if (!checked && !active) self_->transceiver_ptt (false);
      return;
    }
  auto const showing_requested_ptt = tx_inhibit_active_;
  if (!showing_requested_ptt)
    {
      ui_->test_PTT_push_button->setChecked (!checked);
    }
  if (!validate ())
    {
      if (showing_requested_ptt) ui_->test_PTT_push_button->setChecked (!checked);
      return;
    }

  auto const rig_data = gather_rig_data ();
  if (tx_inhibit_blocks_rig_restart (rig_data, false))
    {
      ui_->test_PTT_push_button->setChecked (cached_rig_state_.ptt ());
      if (!showing_requested_ptt)
        {
          ui_->test_PTT_push_button->setChecked (!checked);
        }
      MessageBox::warning_message (
        this, tr ("Cannot test PTT while TX inhibit is active"),
        tr ("Wait for the current inhibit hold to clear before testing "
            "changed radio settings or changing PTT state."));
      return;
    }

  if (open_rig ())
    {
      if (rig_awaits_frequency ())   // voce 591: radio appena riaperta con impostazioni nuove
        {
          set_test_ptt_state (TestPttState::Idle,
            tr ("The radio has not given its frequency yet: wait for Test CAT to turn green, or choose a band in the main window, then press Test PTT again."));
        }
      else if (self_->radio_mode_ready ())
        {
          set_test_ptt_state (TestPttState::Active);
          self_->transceiver_ptt (true);
        }
      else
        {
          set_test_ptt_state (TestPttState::Preparing,
            tr ("Preparing radio mode. Click Cancel PTT test to cancel."));
          if (prepare_radio_mode ()) finish_test_ptt_preparation ();
          else set_test_ptt_state (TestPttState::Idle,
            tr ("Cannot prepare the radio mode for the PTT test. Check CAT and wait for transmit activity to stop, then try again."));
        }
    }
  else if (showing_requested_ptt)
    {
      ui_->test_PTT_push_button->setChecked (!checked);
    }
}

void Configuration::impl::set_test_ptt_state (TestPttState state, QString const& status)
{
  test_ptt_state_ = state;
  ui_->test_PTT_push_button->setText (state == TestPttState::Preparing
    ? tr ("Cancel PTT test") : tr ("Test PTT"));
  if (state == TestPttState::Preparing) ui_->test_PTT_push_button->setEnabled (true);
  if (state != TestPttState::Active) ui_->test_PTT_push_button->setChecked (false);
  ui_->test_PTT_push_button->setAccessibleDescription (status);
  ui_->test_PTT_status_label->setText (status);
  ui_->test_PTT_status_label->setVisible (!status.isEmpty ());
}

void Configuration::impl::stop_test_ptt ()
{
  if (test_ptt_state_ == TestPttState::Idle) return;
  bool const active = test_ptt_state_ == TestPttState::Active;
  set_test_ptt_state (TestPttState::Idle);
  if (active) self_->transceiver_ptt (false);
}

void Configuration::impl::finish_test_ptt_preparation ()
{
  if (test_ptt_state_ != TestPttState::Preparing) return;
  if (self_->radio_mode_yielded ())
    {
      set_test_ptt_state (TestPttState::Idle,
        tr ("The radio mode could not be confirmed. Check the radio mode and CAT settings, then try Test PTT again."));
      return;
    }
  if (!self_->radio_mode_ready ()) return;
  if (rig_active_ && rig_awaits_frequency ()) return;   // voce 591: ci torna handle_transceiver_update
  if (!isVisible () || !rig_active_ || !cached_rig_state_.online () || tx_inhibit_active_
      || rig_restart_required (gather_rig_data (), false)
      || !frequency_change_allowed (RigFrequencyChangePolicy::ChangeKind::NominalQsy))
    {
      set_test_ptt_state (TestPttState::Idle,
        tr ("PTT test canceled because the radio is no longer ready to transmit."));
      return;
    }
  set_test_ptt_state (TestPttState::Active);
  self_->transceiver_ptt (true);
}

void Configuration::impl::on_force_DTR_combo_box_currentIndexChanged (int /* index */)
{
  set_rig_invariants ();
}

void Configuration::impl::on_force_RTS_combo_box_currentIndexChanged (int /* index */)
{
  set_rig_invariants ();
}

void Configuration::impl::on_refresh_push_button_clicked ()
{
  //
  // load combo boxes with audio setup choices
  //
//  default_audio_input_device_selected_ = load_audio_devices (QAudio::AudioInput, ui_->sound_input_combo_box, &audio_input_device_);
//  default_audio_output_device_selected_ = load_audio_devices (QAudio::AudioOutput, ui_->sound_output_combo_box, &audio_output_device_);

  update_audio_channels (ui_->sound_input_combo_box, ui_->sound_input_combo_box->currentIndex (), ui_->sound_input_channel_combo_box, false);
  update_audio_channels (ui_->sound_output_combo_box, ui_->sound_output_combo_box->currentIndex (), ui_->sound_output_channel_combo_box, true);

  ui_->sound_input_channel_combo_box->setCurrentIndex (audio_input_channel_);
  ui_->sound_output_channel_combo_box->setCurrentIndex (audio_output_channel_);

  restart_sound_input_device_ = false;
  restart_sound_output_device_ = false;
  restart_tci_device_ = false;
  flex_dax_listed_ = false;   // voce 280
  nbm_update_flex_dax ();
}

void Configuration::impl::on_tci_audio_check_box_clicked(bool checked)
{
  tci_audio_ = checked;
  load_audio_devices (QAudio::AudioInput, ui_->sound_input_combo_box, &next_audio_input_device_);
  next_audio_input_device_ = QAudioDeviceInfo {};
  {
    SettingsGroup g {settings_, "Configuration"};   // voce 593: come sopra per l'uscita
    if (checked || settings_->value ("SoundInName").toString () != "TCI audio") find_audio_devices (true, false);
  }
  if (is_tci_ && checked) ui_->sound_input_channel_combo_box->setCurrentIndex (0);
}

void Configuration::impl::on_TCI_spin_box_valueChanged(double a)
{
  volume_ = a;
}


void Configuration::impl::on_grid_line_edit_editingFinished ()
{
  double centre_lat, centre_lon;
  if (!grid_centre (ui_->grid_line_edit->text (), centre_lat, centre_lon))
    {
      update_home_coordinates_style ();
      return;
    }
  auto grid = ui_->grid_line_edit->text ().trimmed ().left (6);
  if (grid.size () < 6) grid += "mm";

  // If the currently displayed precise coordinates already lie in this
  // six-character square, re-entering the same locator must not discard
  // their extra precision.
  bool lat_ok {false};
  bool lon_ok {false};
  auto current_lat = ui_->latitude_line_edit->text ().toDouble (&lat_ok);
  auto current_lon = ui_->longitude_line_edit->text ().toDouble (&lon_ok);
  if (lat_ok && lon_ok && current_lat >= -90. && current_lat <= 90.
      && current_lon >= -180. && current_lon <= 180.)
    {
      QString coordinate_grid;
      coordinates_to_grid (current_lat, current_lon, coordinate_grid);
      if (coordinate_grid.compare (grid, Qt::CaseInsensitive) == 0)
        {
          update_home_coordinates_style ();
          return;
        }
    }

  ui_->latitude_line_edit->setText (QString::number (centre_lat, 'f', 6));
  ui_->longitude_line_edit->setText (QString::number (centre_lon, 'f', 6));
  update_home_coordinates_style ();
}

void Configuration::impl::update_home_coordinates_style ()
{
  // Highlight coordinates entered by the user; those derived from the
  // centre of My Grid keep the normal appearance.
  bool lat_ok {false};
  bool lon_ok {false};
  auto lat = ui_->latitude_line_edit->text ().toDouble (&lat_ok);
  auto lon = ui_->longitude_line_edit->text ().toDouble (&lon_ok);
  bool user_entered = lat_ok && lon_ok
    && !coordinates_are_grid_centre (ui_->grid_line_edit->text (), lat, lon);
  for (auto edit : {ui_->latitude_line_edit, ui_->longitude_line_edit})
    {
      QPalette pal;
      if (user_entered)
        {
          pal = edit->palette ();
          pal.setColor (QPalette::Base, "#ffffcc");
          pal.setColor (QPalette::Text, Qt::black);
        }
      edit->setPalette (pal);
    }
  auto tip = user_entered ? tr ("Precise coordinates entered by user; used for astronomical calculations.")
                          : tr ("Centre of the My Grid locator; enter precise coordinates for more accurate astronomical calculations.");
  ui_->latitude_line_edit->setToolTip (tr ("Home-station latitude in decimal degrees. North is positive; south is negative.") + '\n' + tip);
  ui_->longitude_line_edit->setToolTip (tr ("Home-station longitude in decimal degrees. East is positive; west is negative.") + '\n' + tip);
}

void Configuration::impl::on_latitude_line_edit_editingFinished ()
{
  on_longitude_line_edit_editingFinished ();
}

void Configuration::impl::on_longitude_line_edit_editingFinished ()
{
  // Clearing both fields reverts to the My Grid position, so show it.
  if (ui_->latitude_line_edit->text ().trimmed ().isEmpty ()
      && ui_->longitude_line_edit->text ().trimmed ().isEmpty ())
    {
      on_grid_line_edit_editingFinished ();
      return;
    }

  bool lat_ok {false};
  bool lon_ok {false};
  auto lat = ui_->latitude_line_edit->text ().toDouble (&lat_ok);
  auto lon = ui_->longitude_line_edit->text ().toDouble (&lon_ok);
  if (!lat_ok || !lon_ok || lat < -90. || lat > 90. || lon < -180. || lon > 180.) return;

  QString grid;
  if (!coordinates_to_grid (lat, lon, grid)) return;
  ui_->grid_line_edit->setText (grid);
  update_home_coordinates_style ();
}

void Configuration::impl::on_add_macro_line_edit_editingFinished ()
{
  ui_->add_macro_line_edit->setText (ui_->add_macro_line_edit->text ().toUpper ());
}

void Configuration::impl::on_delete_macro_push_button_clicked (bool /* checked */)
{
  delete_macro ();
}

void Configuration::impl::delete_macro ()
{
  auto selection_model = ui_->macros_list_view->selectionModel ();
  if (!selection_model->hasSelection ())
    {
      // delete item under cursor if any
      auto index = selection_model->currentIndex ();
      if (index.isValid ())
        {
          next_macros_.removeRow (index.row ());
        }
    }
  else
    {
      // delete the whole selection
      delete_selected_macros (selection_model->selectedRows ());
    }
}

void Configuration::impl::delete_selected_macros (QModelIndexList selected_rows)
{
  // sort in reverse row order so that we can delete without changing
  // indices underneath us
  std::sort (selected_rows.begin (), selected_rows.end (), [] (QModelIndex const& lhs, QModelIndex const& rhs)
             {
               return rhs.row () < lhs.row (); // reverse row ordering
             });

  // now delete them
  Q_FOREACH (auto index, selected_rows)
    {
      next_macros_.removeRow (index.row ());
    }
}

void Configuration::impl::move_selected_macros (int delta)
{
  auto selection_model = ui_->macros_list_view->selectionModel ();
  QModelIndexList selected_rows = selection_model->selectedRows ();
  if (!selection_model->hasSelection () && selection_model->currentIndex ().isValid ())
    {
      selected_rows.append (selection_model->currentIndex ());
    }

  QList<int> rows;
  Q_FOREACH (auto const& index, selected_rows)
    {
      if (index.isValid ())
        {
          rows.append (index.row ());
        }
    }

  std::sort (rows.begin (), rows.end ());
  rows.erase (std::unique (rows.begin (), rows.end ()), rows.end ());
  if (rows.isEmpty ())
    {
      return;
    }

  auto const row_count = next_macros_.rowCount ();
  if ((delta < 0 && rows.first () == 0)
      || (delta > 0 && rows.last () >= row_count - 1))
    {
      return;
    }

  auto messages = next_macros_.stringList ();
  QList<int> moved_rows;
  if (delta < 0)
    {
      Q_FOREACH (auto row, rows)
        {
          qSwap (messages[row], messages[row - 1]);
          moved_rows.append (row - 1);
        }
    }
  else if (delta > 0)
    {
      for (auto row = rows.crbegin (); row != rows.crend (); ++row)
        {
          qSwap (messages[*row], messages[*row + 1]);
          moved_rows.append (*row + 1);
        }
      std::sort (moved_rows.begin (), moved_rows.end ());
    }
  else
    {
      return;
    }

  next_macros_.setStringList (messages);

  selection_model = ui_->macros_list_view->selectionModel ();
  selection_model->clearSelection ();
  Q_FOREACH (auto row, moved_rows)
    {
      auto index = next_macros_.index (row);
      selection_model->select (index, QItemSelectionModel::Select | QItemSelectionModel::Rows);
    }
  ui_->macros_list_view->setCurrentIndex (next_macros_.index (moved_rows.first ()));
}

void Configuration::impl::on_move_macro_up_push_button_clicked (bool /* checked */)
{
  move_selected_macros (-1);
}

void Configuration::impl::on_move_macro_down_push_button_clicked (bool /* checked */)
{
  move_selected_macros (1);
}

void Configuration::impl::move_selected_highlighting_rule (int delta)
{
  auto const current_index = ui_->highlighting_list_view->currentIndex ();
  if (!current_index.isValid () || 0 == delta)
    {
      return;
    }

  auto items = next_decode_highlighing_model_.items ();
  auto const row = current_index.row ();
  auto const target_row = row + delta;
  if (row < 0 || row >= items.size () || target_row < 0 || target_row >= items.size ())
    {
      return;
    }

  qSwap (items[row], items[target_row]);
  next_decode_highlighing_model_.items (items);

  auto const moved_index = next_decode_highlighing_model_.index (target_row, 0);
  ui_->highlighting_list_view->setCurrentIndex (moved_index);
  if (auto selection_model = ui_->highlighting_list_view->selectionModel ())
    {
      selection_model->clearSelection ();
      selection_model->select (moved_index, QItemSelectionModel::Select | QItemSelectionModel::Rows);
    }
}

void Configuration::impl::on_move_highlighting_up_push_button_clicked (bool /* checked */)
{
  move_selected_highlighting_rule (-1);
}

void Configuration::impl::on_move_highlighting_down_push_button_clicked (bool /* checked */)
{
  move_selected_highlighting_rule (1);
}

void Configuration::impl::on_add_macro_push_button_clicked (bool /* checked */)
{
  if (next_macros_.insertRow (next_macros_.rowCount ()))
    {
      auto index = next_macros_.index (next_macros_.rowCount () - 1);
      ui_->macros_list_view->setCurrentIndex (index);
      next_macros_.setData (index, ui_->add_macro_line_edit->text ());
      ui_->add_macro_line_edit->clear ();
    }
}

void Configuration::impl::on_udp_server_line_edit_textChanged (QString const&)
{
  udp_server_name_edited_ = true;
  if (dns_lookup_id_ > -1)
    {
      QHostInfo::abortHostLookup (dns_lookup_id_);
      dns_lookup_id_ = -1;
    }
  if (udp_server_format_label_) udp_server_format_label_->hide ();
  update_udp_destination_error (ui_->udp_server_line_edit, ui_->udp_server_error_label);
}

QLabel * Configuration::impl::new_address_label (QWidget * parent, QString const& name)
{
  auto * label = new QLabel {parent};
  label->setObjectName (name);
  label->setWordWrap (true);
  label->setTextInteractionFlags (Qt::TextSelectableByMouse);
  label->hide ();
  return label;
}

// testo vuoto = va bene, la riga sparisce
void Configuration::impl::show_address_problem (QLabel * label, QWidget * field, QString const& text)
{
  if (!label) return;
  if (!text.isEmpty ())
    {
      label->setText (QStringLiteral ("⚠ ") + text);
      field->setAccessibleDescription (text);
    }
  else if (!label->isHidden ())
    {
      field->setAccessibleDescription ({});
    }
  label->setVisible (!text.isEmpty ());
}

void Configuration::impl::check_n1mm_address ()
{
  auto * edit = ui_->n1mm_server_name_line_edit;
  // per l'indirizzo di PSK Reporter c'è già la sua riga
  auto const problem = is_psk_reporter_destination (edit->text ()) ? nbm::address::Problem::None
    : nbm::address::check (edit->text (), nbm::address::Field::Adif).problem;
  show_address_problem (n1mm_server_format_label_, edit, nbm::address::message (problem));
}

void Configuration::impl::check_cat_address ()
{
  auto const type = transceiver_factory_.CAT_port_type (ui_->rig_combo_box->currentText ());
  auto const text = ui_->CAT_port_combo_box->currentText ();
  auto problem = nbm::address::Problem::None;
  if (TransceiverFactory::Capabilities::network == type)
    problem = nbm::address::check (text, nbm::address::Field::Cat).problem;
  else if (TransceiverFactory::Capabilities::tci == type)
    problem = nbm::address::check (text, nbm::address::Field::Tci).problem;
  show_address_problem (cat_address_label_, ui_->CAT_port_combo_box, nbm::address::message (problem));
}

bool Configuration::impl::update_udp_destination_error (QLineEdit * edit, QLabel * error)
{
  auto const invalid = is_psk_reporter_destination (edit->text ());
  bool const changed = error->isHidden () == invalid;
  error->setVisible (invalid);
  // IC8TEM-Claude (20/12, voce 525 seguito): la pagina Segnalazione ricalcola subito l'altezza, altrimenti con il
  // riquadro del server TCI l'errore restava schiacciato (test_configuration_udp_destinations)
  if (changed) SettingsDialogLayout::refreshPageHeight (error);
  edit->setAccessibleDescription (invalid ? error->text () : QString {});
  return invalid;
}

void Configuration::impl::on_udp_server_line_edit_editingFinished ()
{
  if (update_udp_destination_error (ui_->udp_server_line_edit, ui_->udp_server_error_label))
    {
      show_address_problem (udp_server_format_label_, ui_->udp_server_line_edit, {});
      return;
    }
  auto const checked = nbm::address::check (ui_->udp_server_line_edit->text (), nbm::address::Field::Udp);
  show_address_problem (udp_server_format_label_, ui_->udp_server_line_edit, nbm::address::message (checked.problem));
  if (!isVisible ()) return;

  if (udp_server_name_edited_)
    {
      auto const& server = ui_->udp_server_line_edit->text ().trimmed ();
      QHostAddress ha {server};
      if (!checked.ok () && nbm::address::Problem::MacAmbiguous != checked.problem)
        {
          check_multicast (QHostAddress {});   // voce 105: niente ricerca DNS di un indirizzo scritto male
        }
      else if (server.size () && ha.isNull ())
        {
          // queue a host address lookup
          // qDebug () << "server host DNS lookup:" << server;
#if QT_VERSION >= QT_VERSION_CHECK(5, 9, 0)
          dns_lookup_id_ = QHostInfo::lookupHost (server, this, &Configuration::impl::host_info_results);
#else
          dns_lookup_id_ = QHostInfo::lookupHost (server, this, SLOT (host_info_results (QHostInfo)));
#endif
        }
      else
        {
          check_multicast (ha);
        }
    }
}

void Configuration::impl::host_info_results (QHostInfo host_info)
{
  if (host_info.lookupId () != dns_lookup_id_) return;
  dns_lookup_id_ = -1;
  if (QHostInfo::NoError != host_info.error ())
    {
      // voce 105: accanto al campo, non in una finestra
      show_address_problem (udp_server_format_label_, ui_->udp_server_line_edit
                            , tr ("The name %1 cannot be found (%2).").arg (host_info.hostName (), host_info.errorString ()));
    }
  else
    {
      auto const& server_addresses = host_info.addresses ();
      // qDebug () << "message server addresses:" << server_addresses;
      if (server_addresses.size ())
        {
          check_multicast (server_addresses[0]);
        }
    }
}

void Configuration::impl::check_multicast (QHostAddress const& ha)
{
  auto is_multicast = is_multicast_address (ha);
  ui_->udp_interfaces_label->setVisible (is_multicast);
  ui_->udp_interfaces_combo_box->setVisible (is_multicast);
  ui_->udp_TTL_label->setVisible (is_multicast);
  ui_->udp_TTL_spin_box->setVisible (is_multicast);
  if (isVisible ())
    {
      if (is_MAC_ambiguous_multicast_address (ha))
        {
          // voce 105: il campo si svuota come prima, il perché sta accanto al campo
          ui_->udp_server_line_edit->clear ();
          show_address_problem (udp_server_format_label_, ui_->udp_server_line_edit
                                , nbm::address::message (nbm::address::Problem::MacAmbiguous));
        }
    }
  udp_server_name_edited_ = false;
}

// IC8TEM-Claude (30/12, voce 855, IZ7NLJ via IC8TEM: «fare in modo che la tabella delle frequenze sia leggibile anche su
// monitor di piccola entità (1024x768 o 1366x768)», bozzetto approvato «Sì, falla»): calibrazione, bande mostrate, stazioni e
// limiti TX stavano tutti sotto la tabella, che a 1024x768 si riduceva a zero righe. Ora tre linguette interne, una aperta
// per volta: la tabella ha tutta l'altezza e sopra ci sono i filtri Banda e Modo. I riquadri sono gli stessi di prima.
void Configuration::impl::nbm_freq_build_tabs ()
{
  nbm_freq_tabs_ = new QTabWidget {ui_->frequencies_tab};
  nbm_freq_tabs_->setObjectName (QStringLiteral ("nbmFreqTabs"));
  nbm_freq_tabs_->setDocumentMode (true);
  auto page = [this] (char const * name, QString const& title) {
      auto * w = new QWidget;
      w->setObjectName (QLatin1String {name});
      auto * v = new QVBoxLayout {w};
      v->setContentsMargins (0, 6, 0, 0);
      nbm_freq_tabs_->addTab (w, title);
      return v;
    };
  auto * outer = ui_->verticalLayout_10;
  auto * bands_box = ui_->frequencies_tab->findChild<QGroupBox *> (QStringLiteral ("nbmBandsShownBox"));
  for (QWidget * w : {static_cast<QWidget *> (ui_->groupBox), static_cast<QWidget *> (ui_->groupBox_2),
                      static_cast<QWidget *> (ui_->groupBox_3), static_cast<QWidget *> (bands_box)}) outer->removeWidget (w);

  // 1. la tabella: il titolo del riquadro e' gia' il nome della linguetta, cornice e margini vanno alle righe
  auto * work = page ("nbmFreqWorkPage", ui_->groupBox->title ());
  ui_->groupBox->setTitle (QString {});
  ui_->groupBox->setStyleSheet (QStringLiteral ("QGroupBox#groupBox { border: 0; margin: 0; padding: 0; }"));
  ui_->horizontalLayout->setContentsMargins (0, 0, 0, 0);
  work->addWidget (ui_->groupBox, 1);
  // 2. bande e limiti TX (i limiti nascono alla prima apertura, voce 526)
  nbm_freq_bands_layout_ = page ("nbmFreqBandsPage", tr ("Bands and TX limits"));
  nbm_freq_bands_layout_->addWidget (bands_box);
  nbm_freq_bands_layout_->addStretch (1);
  // 3. transverter e calibrazione
  auto * xvtr = page ("nbmFreqXvtrPage", tr ("Transverters and calibration"));
  xvtr->addWidget (ui_->groupBox_2, 1);
  xvtr->addWidget (ui_->groupBox_3);
  outer->addWidget (nbm_freq_tabs_, 1);

  // filtri e pulsanti sopra la tabella
  auto * row = ui_->working_frequencies_actions_layout;
  auto filter = [this, row] (int at, char const * name, QString const& label, QString const& all, QString const& tip) {
      auto * combo = new QComboBox {ui_->groupBox};
      combo->setObjectName (QLatin1String {name});
      combo->setToolTip (tip);
      combo->setSizeAdjustPolicy (QComboBox::AdjustToContents);
      combo->addItem (all, QString {});
      auto * l = new QLabel {label, ui_->groupBox};
      l->setBuddy (combo);
      row->insertWidget (at, l);
      row->insertWidget (at + 1, combo);
      connect (combo, QOverload<int>::of (&QComboBox::currentIndexChanged), this, [this] (int) {nbm_freq_filter_apply ();});
      return combo;
    };
  nbm_freq_band_ = filter (0, "nbmFreqBandFilter", tr ("Band:"), tr ("All bands"),
                           tr ("Shows only the rows of this band. The others stay in the list."));
  nbm_freq_mode_ = filter (2, "nbmFreqModeFilter", tr ("Mode:"), tr ("All modes"),
                           tr ("Shows only the rows of this mode and those valid for every mode. The others stay in the list."));
  QList<QToolButton *> buttons;
  for (auto * action : {frequency_insert_action_, frequency_delete_action_})
    {
      auto * b = new QToolButton {ui_->groupBox};
      b->setDefaultAction (action);
      b->setToolButtonStyle (Qt::ToolButtonTextOnly);
      row->insertWidget (row->indexOf (ui_->frequencies_actions_tool_button), b);
      buttons << b;
    }
  buttons[0]->setObjectName (QStringLiteral ("nbmFreqInsert"));
  buttons[1]->setObjectName (QStringLiteral ("nbmFreqDelete"));

  // colonne: prima la frequenza, poi modo, preferita e regione
  auto * header = ui_->frequencies_table_view->horizontalHeader ();
  header->moveSection (header->visualIndex (FrequencyList_v2_101::frequency_column), 0);
  header->moveSection (header->visualIndex (FrequencyList_v2_101::mode_column), 1);
  header->moveSection (header->visualIndex (FrequencyList_v2_101::preferred_column), 2);
  header->moveSection (header->visualIndex (FrequencyList_v2_101::region_column), 3);

  // ogni cambio dell'elenco (anche l'ordine) rifa' il filtro una volta sola, a cambi finiti
  auto * later = new QTimer {this};
  later->setSingleShot (true);
  later->setInterval (0);
  connect (later, &QTimer::timeout, this, [this] {nbm_freq_filter_apply ();});
  auto const again = [later] {later->start ();};
  connect (&next_frequencies_, &QAbstractItemModel::dataChanged, later, again);
  connect (&next_frequencies_, &QAbstractItemModel::rowsInserted, later, again);
  connect (&next_frequencies_, &QAbstractItemModel::rowsRemoved, later, again);
  connect (&next_frequencies_, &QAbstractItemModel::modelReset, later, again);
  connect (&next_frequencies_, &QAbstractItemModel::layoutChanged, later, again);
  nbm_freq_filter_apply ();

  // giro del tasto Tab nell'ordine in cui si vedono
  for (auto& focus_page : settings_focus_pages_)
    if (focus_page.page == ui_->frequencies_tab)
      {
        QList<QWidget *> const added {nbm_freq_tabs_->tabBar (), nbm_freq_band_, nbm_freq_mode_, buttons[0], buttons[1]};
        for (auto * w : added)
          {
            w->setFocusPolicy (Qt::StrongFocus);
            w->installEventFilter (this);
          }
        focus_page.tab_stops = QList<QWidget *> {nbm_freq_tabs_->tabBar (), suggestions_browse_button_, suggestions_dismiss_button_,
          nbm_freq_band_, nbm_freq_mode_, buttons[0], buttons[1], ui_->frequencies_actions_tool_button, ui_->frequencies_table_view,
          ui_->stations_actions_tool_button, ui_->stations_table_view,
          ui_->calibration_slope_ppm_spin_box, ui_->calibration_intercept_spin_box};
      }
}

// voce 855: tendine con le bande e i modi presenti nell'elenco, e righe nascoste secondo la scelta
void Configuration::impl::nbm_freq_filter_apply ()
{
  if (!nbm_freq_band_ || !nbm_freq_mode_) return;
  auto * view = ui_->frequencies_table_view;
  int const rows = next_frequencies_.rowCount ();
  QString const every = QString::fromLatin1 (Modes::name (Modes::ALL));
  struct Row {QString band; QString mode;};
  QVector<Row> list;
  list.reserve (rows);
  QMap<Radio::Frequency, QString> bands;   // in ordine di frequenza
  QSet<QString> seen_bands;
  QStringList modes;
  for (int r = 0; r < rows; ++r)
    {
      auto const f = next_frequencies_.index (r, FrequencyList_v2_101::frequency_column).data (Qt::EditRole).value<Radio::Frequency> ();
      Row const one {bands_.find (f), next_frequencies_.index (r, FrequencyList_v2_101::mode_column).data ().toString ()};
      if (!one.band.isEmpty () && !seen_bands.contains (one.band))
        {
          seen_bands.insert (one.band);
          bands.insert (f, one.band);
        }
      if (!one.mode.isEmpty () && one.mode != every && !modes.contains (one.mode)) modes << one.mode;
      list << one;
    }
  modes.sort ();
  auto fill = [] (QComboBox * combo, QStringList const& names) {
      QStringList now;
      for (int i = 1; i < combo->count (); ++i) now << combo->itemData (i).toString ();
      if (now == names) return;
      auto const chosen = combo->currentData ().toString ();
      QSignalBlocker const block {combo};
      while (combo->count () > 1) combo->removeItem (combo->count () - 1);
      for (auto const& n : names) combo->addItem (n, n);
      combo->setCurrentIndex (std::max (0, chosen.isEmpty () ? 0 : combo->findData (chosen)));   // sparita: di nuovo tutte
    };
  fill (nbm_freq_band_, bands.values ());
  fill (nbm_freq_mode_, modes);
  auto const band = nbm_freq_band_->currentData ().toString ();
  auto const mode = nbm_freq_mode_->currentData ().toString ();
  view->setUpdatesEnabled (false);
  for (int r = 0; r < rows; ++r)
    {
      bool const hide = (!band.isEmpty () && list[r].band != band)
        || (!mode.isEmpty () && list[r].mode != mode && list[r].mode != every);
      if (view->isRowHidden (r) != hide) view->setRowHidden (r, hide);
    }
  view->setUpdatesEnabled (true);
}

QModelIndexList Configuration::impl::nbm_freq_selected_rows () const
{
  QModelIndexList shown;
  for (auto const& index : ui_->frequencies_table_view->selectionModel ()->selectedRows ())
    if (!ui_->frequencies_table_view->isRowHidden (index.row ())) shown << index;
  return shown;
}

void Configuration::impl::size_frequency_table_columns()
{
  ui_->frequencies_table_view->setVisible(false);
  ui_->frequencies_table_view->resizeColumnsToContents();
  ui_->frequencies_table_view->setVisible(true);
}

void Configuration::impl::delete_frequencies ()
{
  auto selection_model = ui_->frequencies_table_view->selectionModel ();
  selection_model->select (selection_model->selection (), QItemSelectionModel::SelectCurrent | QItemSelectionModel::Rows);
  next_frequencies_.removeDisjointRows (nbm_freq_selected_rows ());   // voce 855: mai le righe nascoste dal filtro
  ui_->frequencies_table_view->resizeColumnToContents (FrequencyList_v2_101::mode_column);
  size_frequency_table_columns ();
}

void Configuration::impl::load_frequencies ()
{
  auto file_name = QFileDialog::getOpenFileName (this, tr ("Load Working Frequencies"), writeable_data_dir_.absolutePath (), tr ("Frequency files (*.qrg *.qrg.json);;All files (*.*)"));
  if (!file_name.isNull ())
    {
      auto const list = read_frequencies_file (file_name);
      if (list.size ()
          && (!next_frequencies_.frequency_list ().size ()
              || MessageBox::Yes == MessageBox::query_message (this
                                                               , tr ("Replace Working Frequencies")
                                                               , tr ("Are you sure you want to discard your current "
                                                                     "working frequencies and replace them with the "
                                                                     "loaded ones?"))))
        {
          next_frequencies_.frequency_list (list); // update the model
        }
      size_frequency_table_columns();
    }
}

void Configuration::impl::merge_frequencies ()
{
  auto file_name = QFileDialog::getOpenFileName (this, tr ("Merge Working Frequencies"), writeable_data_dir_.absolutePath (), tr ("Frequency files (*.qrg *.qrg.json);;All files (*.*)"));
  if (!file_name.isNull ())
    {
      next_frequencies_.frequency_list_merge (read_frequencies_file (file_name)); // update the model
      size_frequency_table_columns();
    }
}

FrequencyList_v2_101::FrequencyItems Configuration::impl::read_frequencies_file (QString const& file_name)
{
  QFile frequencies_file {file_name};
  FrequencyList_v2_101::FrequencyItems list;
  // IC8TEM-Claude (23/12, voce 729, da WSJT-X 6d7964885): il file che non si apre lo si dice col motivo vero
  if (!frequencies_file.open (QFile::ReadOnly))
    {
      MessageBox::warning_message (this, tr ("Error reading frequency file"), frequencies_file.errorString (), QDir::toNativeSeparators (file_name));
      return list;
    }
  QDataStream ids {&frequencies_file};
  FrequencyList_v2::FrequencyItems list_v100;

  // read file as json if ends with qrg.json.
  if (file_name.endsWith(".qrg.json", Qt::CaseInsensitive))
    {
      try
        {
          FrequencyList_v2_101::ImportReport report;
          list = FrequencyList_v2_101::from_json_file (&frequencies_file, &report);
          if (report.skipped ())
            {
              QStringList reasons;
              if (report.invalid_frequency)
                reasons << tr ("Invalid frequency: %1").arg (report.invalid_frequency);
              if (report.invalid_region)
                reasons << tr ("Unknown region: %1").arg (report.invalid_region);
              if (!report.unknown_modes.isEmpty ())
                {
                  QStringList examples;
                  int unknown_count = 0;
                  for (auto it = report.unknown_modes.cbegin (); it != report.unknown_modes.cend (); ++it)
                    {
                      unknown_count += it.value ();
                      if (examples.size () < 3)
                        examples << tr ("%1 (%2)").arg (it.key ()).arg (it.value ());
                    }
                  reasons << tr ("Unknown mode: %1 (%2)").arg (unknown_count).arg (examples.join (", "));
                }
              if (report.invalid_item)
                reasons << tr ("Invalid dates: %1").arg (report.invalid_item);
              MessageBox::warning_message (this, tr ("Some working frequencies were skipped"),
                                           tr ("Imported %1 of %2 entries. Skipped %3:\n%4")
                                             .arg (report.imported).arg (report.entries).arg (report.skipped ())
                                             .arg (reasons.join ("\n")));
            }
        }
      catch (ReadFileException const &e)
        {
          MessageBox::critical_message(this, tr("Error reading frequency file"), e.message_);
        }
      return list;
    }

  quint32 magic;
  ids >> magic;
  if (qrg_magic != magic)
    {
      MessageBox::warning_message (this, tr ("Not a valid frequencies file"), tr ("Incorrect file magic"));
      return list;
    }
  quint32 version;
  ids >> version;
  // handle version checks and QDataStream version here if
  // necessary
  if (version > qrg_version)
    {
      MessageBox::warning_message (this, tr ("Not a valid frequencies file"), tr ("Version is too new"));
      return list;
    }

  // de-serialize the data using version if necessary to
  // handle old schema
  if (version == qrg_version_100)
    {
      ids >> list_v100;
      Q_FOREACH (auto const& item, list_v100)
        {
          list << FrequencyList_v2_101::Item{item.frequency_, item.mode_, item.region_, QString(), QString(), QDateTime(),
                                         QDateTime(), false};
        }
    }
    else
    {
      ids >> list;
    }

  if (ids.status () != QDataStream::Ok || !ids.atEnd ())
    {
      MessageBox::warning_message (this, tr ("Not a valid frequencies file"), tr ("Contents corrupt"));
      list.clear ();
      return list;
    }
  return list;
}

void Configuration::impl::save_frequencies ()
{
  auto file_name = QFileDialog::getSaveFileName (this, tr ("Save Working Frequencies"), writeable_data_dir_.absolutePath (), tr ("Frequency files (*.qrg *.qrg.json);;All files (*.*)"));
  if (!file_name.isNull ())
    {
      bool b_write_json = file_name.endsWith(".qrg.json", Qt::CaseInsensitive);

      QFile frequencies_file {file_name};
      auto const not_saved = [&] {
        MessageBox::warning_message (this, tr ("Save Working Frequencies"), frequencies_file.errorString (), QDir::toNativeSeparators (file_name));
      };
      if (!frequencies_file.open (QFile::WriteOnly))   // voce 729: prima si taceva
        {
          not_saved ();
          return;
        }

      QDataStream ods {&frequencies_file};

      auto selection_model = ui_->frequencies_table_view->selectionModel ();
      if (!nbm_freq_selected_rows ().isEmpty ()
          && MessageBox::Yes == MessageBox::query_message (this
                                                           , tr ("Only Save Selected  Working Frequencies")
                                                           , tr ("Are you sure you want to save only the "
                                                                 "working frequencies that are currently selected? "
                                                                 "Click No to save all.")))
        {
          selection_model->select (selection_model->selection (), QItemSelectionModel::SelectCurrent | QItemSelectionModel::Rows);
          if (b_write_json)
            {
              next_frequencies_.to_json_file(&frequencies_file, "0x" + QString::number(qrg_magic, 16).toUpper(),
                                               "0x" + QString::number(qrg_version, 16).toUpper(),
                                               next_frequencies_.frequency_list(nbm_freq_selected_rows ()));
            } else
            {
              ods << qrg_magic << qrg_version << next_frequencies_.frequency_list(nbm_freq_selected_rows ());
            }
        }
      else
        {
          if (b_write_json)
            {
              next_frequencies_.to_json_file(&frequencies_file,
                                               "0x" + QString::number(qrg_magic, 16).toUpper(),
                                               "0x" + QString::number(qrg_version, 16).toUpper(),
                                                             next_frequencies_.frequency_list());
            } else
            {
              ods << qrg_magic << qrg_version << next_frequencies_.frequency_list();
            }
        }
      if (!frequencies_file.flush () || QFileDevice::NoError != frequencies_file.error ()) not_saved ();
    }
}

void Configuration::impl::reset_frequencies ()
{
  if (MessageBox::Yes == MessageBox::query_message (this, tr ("Reset Working Frequencies")
                                                    , tr ("Are you sure you want to discard your current "
                                                          "working frequencies and replace them with default "
                                                          "ones?")))
    {
      next_frequencies_.reset_to_defaults ();
    }
    size_frequency_table_columns ();
    refresh_suggestion_notice ();
}

void Configuration::impl::persist_seen_suggestions ()
{
  SettingsGroup g {settings_, "Configuration"};
  settings_->setValue ("SeenSuggestedFrequencyKeys", suggestion_notice_state_.seen_keys ());
}

void Configuration::impl::dismiss_suggestions ()
{
  suggestion_notice_state_.dismiss (FrequencyList_v2_101::default_items ());
  persist_seen_suggestions ();
  suggestions_notice_->hide ();
}

void Configuration::impl::refresh_suggestion_notice ()
{
  auto const visibility = suggestion_notice_state_.visibility (
    FrequencyList_v2_101::default_items (), next_frequencies_.frequency_list ());
  suggestions_notice_label_->setText (
    visibility == FrequencySuggestions::NoticeState::Visibility::New
      ? tr ("New suggested frequencies are available. Choose any you want to add without resetting your list.")
      : tr ("Suggested frequencies are available. Choose any you want to add without resetting your list."));
  suggestions_notice_->setVisible (visibility != FrequencySuggestions::NoticeState::Visibility::Hidden);
}

void Configuration::impl::show_suggested_frequencies ()
{
  QSet<QString> new_keys;
  {
    SettingsGroup g {settings_, "Configuration"};
    if (settings_->contains ("SeenSuggestedFrequencyKeys"))
      {
        auto const seen = settings_->value ("SeenSuggestedFrequencyKeys").toStringList ();
        for (auto const& item : FrequencyList_v2_101::default_items ())
          {
            auto const key = FrequencySuggestions::key (item);
            if (!seen.contains (key)) new_keys.insert (key);
          }
      }
  }

  SuggestedFrequenciesDialog dialog {FrequencyList_v2_101::default_items (),
                                     next_frequencies_.frequency_list (), bands_,
                                     new_keys, this};
  if (dialog.exec () == QDialog::Accepted)
    {
      auto additions = FrequencySuggestions::prepare_additions (
        dialog.selected_items (), next_frequencies_.frequency_list (), bands_);
      suggestion_notice_state_.selected_additions (additions);
      next_frequencies_.frequency_list_merge (additions);
      size_frequency_table_columns ();
    }
  refresh_suggestion_notice ();
}

void Configuration::impl::insert_frequency ()
{
  if (QDialog::Accepted == frequency_dialog_->exec ())
    {
      // voce 855: la riga nuova si deve vedere anche con un filtro scelto
      nbm_freq_band_->setCurrentIndex (0);
      nbm_freq_mode_->setCurrentIndex (0);
      auto const index = next_frequencies_.add (frequency_dialog_->item ());
      ui_->frequencies_table_view->setCurrentIndex (index);
      ui_->frequencies_table_view->selectionModel ()->select (index, QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
      ui_->frequencies_table_view->resizeColumnToContents (FrequencyList_v2_101::mode_column);
      size_frequency_table_columns();
    }
}

void Configuration::impl::delete_stations ()
{
  auto selection_model = ui_->stations_table_view->selectionModel ();
  selection_model->select (selection_model->selection (), QItemSelectionModel::SelectCurrent | QItemSelectionModel::Rows);
  next_stations_.removeDisjointRows (selection_model->selectedRows ());
  ui_->stations_table_view->resizeColumnToContents (StationList::band_column);
  ui_->stations_table_view->resizeColumnToContents (StationList::offset_column);
}

void Configuration::impl::insert_station ()
{
  if (QDialog::Accepted == station_dialog_->exec ())
    {
      auto const index = next_stations_.add (station_dialog_->station ());
      ui_->stations_table_view->setCurrentIndex (index);
      ui_->stations_table_view->selectionModel ()->select (index, QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
      ui_->stations_table_view->resizeColumnToContents (StationList::band_column);
      ui_->stations_table_view->resizeColumnToContents (StationList::offset_column);
    }
}

void Configuration::impl::on_save_path_select_push_button_clicked (bool /* checked */)
{
  QFileDialog fd {this, tr ("Save Directory"), ui_->save_path_display_label->text ()};
  fd.setFileMode (QFileDialog::Directory);
  fd.setOption (QFileDialog::ShowDirsOnly);
  if (fd.exec ())
    {
      if (fd.selectedFiles ().size ())
        {
          ui_->save_path_display_label->setText (fd.selectedFiles ().at (0));
        }
    }
}

void Configuration::impl::on_azel_path_select_push_button_clicked (bool /* checked */)
{
  QFileDialog fd {this, tr ("AzEl Directory"), ui_->azel_path_display_label->text ()};
  fd.setFileMode (QFileDialog::Directory);
  fd.setOption (QFileDialog::ShowDirsOnly);
  if (fd.exec ()) {
    if (fd.selectedFiles ().size ()) {
      ui_->azel_path_display_label->setText(fd.selectedFiles().at(0));
    }
  }
}

void Configuration::impl::on_calibration_intercept_spin_box_valueChanged (double)
{
  calibration_touched_ = true;  // force reset
}

void Configuration::impl::on_calibration_slope_ppm_spin_box_valueChanged (double)
{
  calibration_touched_ = true;  // force reset
}

void Configuration::impl::on_prompt_to_log_check_box_toggled (bool checked)
{
  if (checked) ui_->cbAutoLog->setChecked (false);
  update_logging_control_availability ();
}

void Configuration::impl::on_cbAutoLog_toggled (bool checked)
{
  if (checked) ui_->prompt_to_log_check_box->setChecked (false);
  update_logging_control_availability ();
}

void Configuration::impl::update_logging_control_availability ()
{
  ui_->cbContestingOnly->setEnabled (!ui_->prompt_to_log_check_box->isChecked ());
}

void Configuration::impl::on_cbx2ToneSpacing_toggled (bool checked)
{
  if (checked) ui_->cbx4ToneSpacing->setChecked (false);
}

void Configuration::impl::on_cbx4ToneSpacing_toggled (bool checked)
{
  if (checked) ui_->cbx2ToneSpacing->setChecked (false);
}

void Configuration::impl::check_visibility ()
{
  auto const special_op_enabled = ui_->cbSpecialOpActivity->isChecked ();
  QWidget *activity_controls[] {
    ui_->rbFox,
    ui_->cbSuperFox,
    ui_->rbHound,
    ui_->cbOTP,
    ui_->lblOTPSeed,
    ui_->OTPSeed,
    ui_->lblOTPEvery,
    ui_->sbOTPinterval,
    ui_->cbShowOTP,
    ui_->lblOTPUrl,
    ui_->OTPUrl,
    ui_->rbNA_VHF_Contest,
    ui_->cb_NCCC_Sprint,
    ui_->rbField_Day,
    ui_->labFD,
    ui_->Field_Day_Exchange,
    ui_->rbEU_VHF_Contest,
    ui_->rbRTTY_Roundup,
    ui_->labRTTY,
    ui_->RTTY_Exchange,
    ui_->rbWW_DIGI,
    ui_->rbARRL_Digi,
    ui_->rbQ65pileup,
    ui_->cbContestName,
    ui_->labCN,
    ui_->Contest_Name,
  };
  for (auto control : activity_controls)
    {
      control->setEnabled (special_op_enabled);
    }

  if (ui_->rbField_Day->isChecked() and special_op_enabled) {
    ui_->labFD->setEnabled (true);
    ui_->Field_Day_Exchange->setEnabled (true);
  } else {
    ui_->labFD->setEnabled (false);
    ui_->Field_Day_Exchange->setEnabled (false);
  }
  if (ui_->rbRTTY_Roundup->isChecked() and special_op_enabled) {
    ui_->labRTTY->setEnabled (true);
    ui_->RTTY_Exchange->setEnabled (true);
  } else {
    ui_->labRTTY->setEnabled (false);
    ui_->RTTY_Exchange->setEnabled (false);
  }
  if (ui_->cbContestName->isChecked() and !ui_->rbFox->isChecked() and !ui_->rbHound->isChecked()
      and  !ui_->rbQ65pileup->isChecked() and special_op_enabled) {
    ui_->labCN->setEnabled (true);
    ui_->Contest_Name->setEnabled (true);
  } else {
    ui_->labCN->setEnabled (false);
    ui_->Contest_Name->setEnabled (false);
  }
  if ((ui_->rbFox->isChecked() or ui_->rbHound->isChecked()) and special_op_enabled) {
    ui_->cbSuperFox->setEnabled (true);
    ui_->cbOTP->setEnabled (true);
  } else {
    ui_->cbSuperFox->setEnabled (false);
    ui_->cbOTP->setEnabled (false);
    ui_->cbShowOTP->setEnabled(false);
  }
  if (!ui_->rbFox->isChecked() and !ui_->rbHound->isChecked() and !ui_->rbQ65pileup->isChecked()
      and special_op_enabled) {
    ui_->cbContestName->setEnabled (true);
  } else {
    ui_->cbContestName->setEnabled (false);
  }
  if (ui_->rbNA_VHF_Contest->isChecked() and special_op_enabled) {
    ui_->cb_NCCC_Sprint->setEnabled (true);
  } else {
    ui_->cb_NCCC_Sprint->setEnabled (false);
  }
  if (!ui_->cbOTP->isChecked() or !special_op_enabled) {
    ui_->OTPSeed->setEnabled(false);
    ui_->OTPUrl->setEnabled(false);
    ui_->sbOTPinterval->setEnabled(false);
    ui_->lblOTPSeed->setEnabled(false);
    ui_->lblOTPUrl->setEnabled(false);
    ui_->lblOTPEvery->setEnabled(false);
    ui_->cbShowOTP->setEnabled(false);
  } else {
    if (ui_->rbHound->isChecked()) {
      if (ui_->OTPUrl->text().isEmpty())
      {
        ui_->OTPUrl->setText(FoxVerifier::default_url());
      }
      ui_->OTPUrl->setEnabled(true);
      ui_->lblOTPUrl->setEnabled(true);
      ui_->cbShowOTP->setEnabled(true);
    } else {
      ui_->OTPUrl->setEnabled(false);
      ui_->lblOTPUrl->setEnabled(false);
    }
    if (ui_->rbFox->isChecked()) {
      ui_->sbOTPinterval->setEnabled(true);
      ui_->OTPSeed->setEnabled(true);
      ui_->lblOTPSeed->setEnabled(true);
      ui_->lblOTPEvery->setEnabled(true);
      ui_->cbShowOTP->setEnabled(false);
    } else {
      ui_->OTPSeed->setEnabled(false);
      ui_->lblOTPSeed->setEnabled(false);
      ui_->lblOTPEvery->setEnabled(false);
      ui_->sbOTPinterval->setEnabled(false);
    }
  }
}
void Configuration::impl::on_OTPUrl_textEdited (QString const& url){
    auto text = url;
    if (text.size() == 0)
    {
      ui_->OTPUrl->setText(FoxVerifier::default_url());
    }
}
void Configuration::impl::on_OTPSeed_textEdited (QString const& url){
    ui_->OTPSeed->setText(url.toUpper());
}

void Configuration::impl::on_Field_Day_Exchange_editingFinished ()
{
  QString text = ui_->Field_Day_Exchange->text().toUpper();
  auto class_pos = text.indexOf (QRegularExpression {R"([A-H])"});
  if (class_pos >= 0 && text.size () >= class_pos + 2 && text.at (class_pos + 1) != QChar {' '})
    {
      text.insert (class_pos + 1, QChar {' '});
    }
  ui_->Field_Day_Exchange->setText (text);
}

void Configuration::impl::on_RTTY_Exchange_editingFinished ()
{
  ui_->RTTY_Exchange->setText (ui_->RTTY_Exchange->text ().toUpper ());
}

void Configuration::impl::on_Contest_Name_editingFinished ()
{
  ui_->Contest_Name->setText (ui_->Contest_Name->text ().toUpper ());
}

void Configuration::impl::on_cbSortAlphabetically_clicked (bool)
{
  sortAlphabetically_ = ui_->cbSortAlphabetically->isChecked();
  ui_->cbHideCARD->setEnabled(sortAlphabetically_);
}

void Configuration::impl::on_cbHideCARD_clicked (bool)
{
  hideCARD_ = ui_->cbHideCARD->isChecked();
  // IC8TEM-Claude (16/12, voce 449, IW1ACL: «quando abilito la visualizzazione di tutte le schede audio LINUX: forse
  // appare una finestra trasparente ma vuota»): il registro verboso dice quanti dispositivi ci sono, per capire dai
  // registri dei tester su Linux. Le tendine non si toccano qui (si riempiono, come prima, appena prima di aprirsi):
  // ricaricarle al clic cambiava in silenzio la scheda scelta (voce «(Not found)» persa, scelta tenuta anche con Annulla).
  nbm_log_audio_card_filter ();
}

// IC8TEM-Claude (16/12, voce 449, IW1ACL): conta solo i nomi (availableDevices non apre i dispositivi ALSA)
void Configuration::impl::nbm_log_audio_card_filter () const
{
  auto names = [] (QAudio::Mode mode) {
      QStringList list;
      for (auto const& p : QAudioDeviceInfo::availableDevices (mode)) list << p.deviceName ();
      return list;
    };
  auto const in = nbm::audiolist::countDevices (names (QAudio::AudioInput), hideCARD_, kNbmAlsaCardFilter);
  auto const out = nbm::audiolist::countDevices (names (QAudio::AudioOutput), hideCARD_, kNbmAlsaCardFilter);
  LOG_INFO (nbm::audiolist::cardFilterLogLine (hideCARD_, kNbmAlsaCardFilter, in, out).toStdString ());
}

void Configuration::impl::on_Blacklist1_editingFinished ()
{
  ui_->Blacklist1->setText (ui_->Blacklist1->text ().toUpper ());
}

void Configuration::impl::on_Blacklist2_editingFinished ()
{
  ui_->Blacklist2->setText (ui_->Blacklist2->text ().toUpper ());
}

void Configuration::impl::on_Blacklist3_editingFinished ()
{
  ui_->Blacklist3->setText (ui_->Blacklist3->text ().toUpper ());
}

void Configuration::impl::on_Blacklist4_editingFinished ()
{
  ui_->Blacklist4->setText (ui_->Blacklist4->text ().toUpper ());
}

void Configuration::impl::on_Blacklist5_editingFinished ()
{
  ui_->Blacklist5->setText (ui_->Blacklist5->text ().toUpper ());
}

void Configuration::impl::on_Blacklist6_editingFinished ()
{
  ui_->Blacklist6->setText (ui_->Blacklist6->text ().toUpper ());
}

void Configuration::impl::on_Blacklist7_editingFinished ()
{
  ui_->Blacklist7->setText (ui_->Blacklist7->text ().toUpper ());
}

void Configuration::impl::on_Blacklist8_editingFinished ()
{
  ui_->Blacklist8->setText (ui_->Blacklist8->text ().toUpper ());
}

void Configuration::impl::on_Blacklist9_editingFinished ()
{
  ui_->Blacklist9->setText (ui_->Blacklist9->text ().toUpper ());
}

void Configuration::impl::on_Blacklist10_editingFinished ()
{
  ui_->Blacklist10->setText (ui_->Blacklist10->text ().toUpper ());
}

void Configuration::impl::on_Blacklist11_editingFinished ()
{
  ui_->Blacklist11->setText (ui_->Blacklist11->text ().toUpper ());
}

void Configuration::impl::on_Blacklist12_editingFinished ()
{
  ui_->Blacklist12->setText (ui_->Blacklist12->text ().toUpper ());
}

void Configuration::impl::on_Whitelist1_editingFinished ()
{
  ui_->Whitelist1->setText (ui_->Whitelist1->text ().toUpper ());
}

void Configuration::impl::on_Whitelist2_editingFinished ()
{
  ui_->Whitelist2->setText (ui_->Whitelist2->text ().toUpper ());
}

void Configuration::impl::on_Whitelist3_editingFinished ()
{
  ui_->Whitelist3->setText (ui_->Whitelist3->text ().toUpper ());
}

void Configuration::impl::on_Whitelist4_editingFinished ()
{
  ui_->Whitelist4->setText (ui_->Whitelist4->text ().toUpper ());
}

void Configuration::impl::on_Whitelist5_editingFinished ()
{
  ui_->Whitelist5->setText (ui_->Whitelist5->text ().toUpper ());
}

void Configuration::impl::on_Whitelist6_editingFinished ()
{
  ui_->Whitelist6->setText (ui_->Whitelist6->text ().toUpper ());
}

void Configuration::impl::on_Whitelist7_editingFinished ()
{
  ui_->Whitelist7->setText (ui_->Whitelist7->text ().toUpper ());
}

void Configuration::impl::on_Whitelist8_editingFinished ()
{
  ui_->Whitelist8->setText (ui_->Whitelist8->text ().toUpper ());
}

void Configuration::impl::on_Whitelist9_editingFinished ()
{
  ui_->Whitelist9->setText (ui_->Whitelist9->text ().toUpper ());
}

void Configuration::impl::on_Whitelist10_editingFinished ()
{
  ui_->Whitelist10->setText (ui_->Whitelist10->text ().toUpper ());
}

void Configuration::impl::on_Whitelist11_editingFinished ()
{
  ui_->Whitelist11->setText (ui_->Whitelist11->text ().toUpper ());
}

void Configuration::impl::on_Whitelist12_editingFinished ()
{
  ui_->Whitelist12->setText (ui_->Whitelist12->text ().toUpper ());
}

void Configuration::impl::on_Pass1_editingFinished ()
{
  ui_->Pass1->setText (ui_->Pass1->text ().toUpper ());
}

void Configuration::impl::on_Pass2_editingFinished ()
{
  ui_->Pass2->setText (ui_->Pass2->text ().toUpper ());
}

void Configuration::impl::on_Pass3_editingFinished ()
{
  ui_->Pass3->setText (ui_->Pass3->text ().toUpper ());
}

void Configuration::impl::on_Pass4_editingFinished ()
{
  ui_->Pass4->setText (ui_->Pass4->text ().toUpper ());
}

void Configuration::impl::on_Pass5_editingFinished ()
{
  ui_->Pass5->setText (ui_->Pass5->text ().toUpper ());
}

void Configuration::impl::on_Pass6_editingFinished ()
{
  ui_->Pass6->setText (ui_->Pass6->text ().toUpper ());
}

void Configuration::impl::on_Pass7_editingFinished ()
{
  ui_->Pass7->setText (ui_->Pass7->text ().toUpper ());
}

void Configuration::impl::on_Pass8_editingFinished ()
{
  ui_->Pass8->setText (ui_->Pass8->text ().toUpper ());
}

void Configuration::impl::on_Pass9_editingFinished ()
{
  ui_->Pass9->setText (ui_->Pass9->text ().toUpper ());
}

void Configuration::impl::on_Pass10_editingFinished ()
{
  ui_->Pass10->setText (ui_->Pass10->text ().toUpper ());
}

void Configuration::impl::on_Pass11_editingFinished ()
{
  ui_->Pass11->setText (ui_->Pass11->text ().toUpper ());
}

void Configuration::impl::on_Pass12_editingFinished ()
{
  ui_->Pass12->setText (ui_->Pass12->text ().toUpper ());
}

void Configuration::impl::on_Territory1_editingFinished ()
{
  ui_->Territory1->setText (ui_->Territory1->text ());
}

void Configuration::impl::on_Territory2_editingFinished ()
{
  ui_->Territory2->setText (ui_->Territory2->text ());
}

void Configuration::impl::on_Territory3_editingFinished ()
{
  ui_->Territory3->setText (ui_->Territory3->text ());
}

void Configuration::impl::on_Territory4_editingFinished ()
{
  ui_->Territory4->setText (ui_->Territory4->text ());
}

void Configuration::impl::on_highlight_orange_callsigns_editingFinished ()
{
  ui_->highlight_orange_callsigns->setText (ui_->highlight_orange_callsigns->text ().toUpper ());
}

void Configuration::impl::on_highlight_blue_callsigns_editingFinished ()
{
  ui_->highlight_blue_callsigns->setText (ui_->highlight_blue_callsigns->text ().toUpper ());
}

void Configuration::impl::on_voices_combo_box_currentIndexChanged (int /* index */)
{
  voice_ = ui_->voices_combo_box->currentIndex();
  read_voice_directory ();
}

void Configuration::impl::read_voices ()
{
  auto const base_sounds_directory = app_sounds_directory ();
  if (ui_->voices_combo_box->count () > 0)
    {
      ui_->voices_combo_box->setItemData (0, base_sounds_directory.absolutePath ());
    }

  auto const voiceList = app_voice_manifest_path ();
  QFile file2 {voiceList};
  QTextStream stream2(&file2);
  if(!voiceList.isEmpty () && file2.open (QIODevice::ReadOnly | QIODevice::Text)) {
    auto const voice_root = QFileInfo {file2}.absoluteDir ();
    while (!stream2.atEnd()) {
      QString line = stream2.readLine();
      QString voicePath;
      QString voiceName;
      if (!parse_app_voice_entry (line, voicePath, voiceName))
        {
          continue;
        }
      ui_->voices_combo_box->addItem (voiceName, sounds_subdirectory (voice_root, voicePath).absolutePath ());
    }
    stream2.flush();
    file2.close();
  } else {
    voice_=0;
  }
  if (voice_ < 0 || voice_ >= ui_->voices_combo_box->count ())
    {
      voice_=0;
    }
  ui_->voices_combo_box->setCurrentIndex (voice_);
  read_voice_directory ();
}

void Configuration::impl::read_voice_directory ()
{
  voice_directory_.setPath (ui_->voices_combo_box->currentData ().toString ());
}

void Configuration::impl::on_pb_test_alerts_clicked (bool)
{
  read_voice_directory ();
#ifdef WIN32
  QAudioOutput info(QAudioDeviceInfo::defaultOutputDevice());
  QAudioFormat format;
  format.setCodec("audio/pcm");
  format.setSampleRate (48000);
  format.setChannelCount (1);
  format.setSampleSize (16);
  format.setSampleType(QAudioFormat::SignedInt);
  QAudioOutput* audio;
  audio = new QAudioOutput(format, this);
  QFile *effect = new QFile(this);
  effect->setFileName (voice_directory_.absoluteFilePath ("Testing123.wav"));
  effect->open(QIODevice::ReadOnly);
  audio->start(effect);
#else
  QSound::play (voice_directory_.absoluteFilePath ("Testing123.wav"));  // for Linux and macOS
#endif
}

bool Configuration::impl::have_rig ()
{
  if (manual_off_) return false;   // voce 413: radio spenta a mano, il CAT resta chiuso
  if (cat_auto_detect_running_) return false;   // la ricerca automatica del CAT sta usando la porta
  open_rig_failure_reported_ = false;
  if (!open_rig ())
    {
      // IC8TEM-Claude (17/12, voce 479, tester IK0LYL, IC8TEM: «vivo che non rispondeva»): se la radio non si crea
      // (eccezione nella costruzione: impostazione rifiutata, porta sbagliata) il guasto e' gia' passato alla finestra
      // principale, che mostra il riquadro rosso e riprova da sola ogni 5/30 s. Qui c'era in piu' una finestra modale
      // «Failed to open connection to rig» a ogni tentativo: con la riconnessione automatica si accumulavano e
      // bloccavano tutta la finestra (anche dietro la principale). Resta solo per i rifiuti non gia' segnalati.
      if (open_rig_failure_reported_)
        LOG_WARN ("CAT: apertura della radio non riuscita (gia' segnalata nel riquadro rosso), niente finestra modale");
      else if (!have_rig_box_open_)   // mai una dentro l'altra (il controllo della riconnessione gira ogni 500 ms)
        {
          QScopedValueRollback<bool> open {have_rig_box_open_, true};
          Q_EMIT self_->rig_fault_message (true);   // voce 651
          MessageBox::critical_message (this, tr ("Rig control error")
                                        , tr ("Failed to open connection to rig"));
          Q_EMIT self_->rig_fault_message (false);
        }
    }
  return rig_active_;
}

bool Configuration::impl::can_control_rig (char const * command) const
{
  if (rig_active_) return true;

  // NBMODES-IC8TEM: transceiver_volume arriva ogni ~110 ms; nel log verboso una riga ogni 5 s per comando
  static QHash<QString, qint64> last_logged;
  auto const now = QDateTime::currentMSecsSinceEpoch ();
  auto& last = last_logged[QString::fromLatin1 (command)];
  if (now - last >= 5000)
    {
      LOG_TRACE ("suppressing " << command << " because rig is not active (repeats suppressed for 5 s)");
      last = now;
    }
  return false;
}

void Configuration::impl::mark_rig_offline ()
{
  rig_answered_ = false;   // voce 579
  cached_rig_state_.online (false);
  cached_rig_state_.ptt (false);
  cached_rig_state_.tune (false);
  cached_rig_state_.audio (false);
  cached_rig_state_.tx_audio (false);
}

QString Configuration::impl::summarize_transceiver_failure (QString const& reason)
{
  auto lines = reason.split (QRegularExpression {"[\\r\\n]+"}, SkipEmptyParts);
  for (auto& line: lines)
    {
      line = line.simplified ();
    }
  lines.removeAll (QString {});

  auto summary = lines.isEmpty () ? reason.simplified () : lines.front ();
  if (lines.size () > 1 && lines.back () != summary)
    {
      summary += " | " + lines.back ();
    }

  constexpr int max_summary_length {500};
  if (summary.size () > max_summary_length)
    {
      summary = summary.left (max_summary_length - 3) + "...";
    }
  return summary;
}

bool Configuration::impl::open_rig (bool force)
{
  auto result = false;
  if (cat_auto_detect_running_) return false;   // la ricerca automatica del CAT sta usando la porta

  auto const rig_data = gather_rig_data ();
  if (tx_inhibit_blocks_rig_restart (rig_data, force))
    {
      LOG_INFO ("refusing to restart the rig while TX inhibit is active");
      return false;
    }
  if (rig_restart_required (rig_data, force))
    {
      nbm::cat::openTiming ().begin ();   // voce 556
      cat_open_timer_->stop ();   // lo riavvia solo il Test CAT
      cat_open_hide ();
      cat_open_label_ = QStringLiteral ("CAT: \"%1\"").arg (rig_data.rig_name);
      if (TransceiverFactory::Capabilities::serial == transceiver_factory_.CAT_port_type (rig_data.rig_name))
        cat_open_label_ += QStringLiteral (" su %1 a %2").arg (rig_data.serial_port).arg (rig_data.baud);
      try
        {
          if (is_tci_ && rig_active_ && (tci_audio_ || tci_tx_audio_)) restart_tci_device_ = true;
          // The running footswitch still holds its saved port, which the
          // settings being opened (e.g. Test CAT) may now use for CAT or PTT.
          if (footswitch_enabled_
              && footswitch_port_clashes (footswitch_port_,
                                          TransceiverFactory::Capabilities::serial
                                          == transceiver_factory_.CAT_port_type (rig_data.rig_name)
                                          ? rig_data.serial_port : QString {},
                                          rig_data.ptt_type, rig_data.ptt_port))
            {
              Q_EMIT self_->footswitch_port_needed ();
            }
          close_rig ();
          frequency_adapter_.default_projection (
            {0, calibration_.intercept, calibration_.slope_ppm, !frequency_calibration_disabled_});

          auto const txvolume = cached_rig_state_.txvolume ();
          auto const receive_policy = cached_rig_state_.receive_policy ();
          auto const receive_context = cached_rig_state_.receive_context ();

          // create a new Transceiver object
          // IC8TEM-Claude (16/12, voce 413): «Accendi la radio all'avvio» solo alla prima apertura del CAT della
          // sessione (non a ogni riavvio: chi l'ha spenta a mano la ritrova spenta). Il bit va solo alla radio,
          // non in saved_rig_params_, cosi' non fa sembrare cambiate le impostazioni al prossimo OK.
          auto create_data = rig_data;
          // IC8TEM-Claude (17/12, voce 485): radio gia' comandata da un altro NBMODES -> «None» per questa sessione
          rig_share_apply (create_data);
          rig_opened_none_ = TransceiverFactory::basic_transceiver_name_ == create_data.rig_name;   // voce 591
          if (!power_on_done_ || power_on_now_)
            {
              power_on_done_ = true;
              if ((rig_power_on_ || power_on_now_) && power_on_capable (rig_data.rig_name))
                {
                  create_data.poll_interval |= rig__power;
                  LOG_INFO ("voce 413: accensione della radio chiesta all'apertura del CAT (" << rig_data.rig_name.toStdString () << ")");
                }
            }
          auto rig = transceiver_factory_.create (create_data, transceiver_thread_);
          rig_emulates_split_ = transceiver_factory_.emulates_split (create_data.rig_name, create_data.split_mode);
          rig_sets_tx_mode_ = transceiver_factory_.sets_tx_mode (create_data.rig_name, create_data.split_mode);   // voce 660
          satellite_due_ |= satellite_rig_.active;
          if (satellite_due_) satellite_nudge_later ();
          cached_rig_state_ = Transceiver::TransceiverState {};
          cached_rig_state_.txvolume (txvolume);
          cached_rig_state_.receive_policy (receive_policy);
          cached_rig_state_.receive_context (receive_context);

          // hook up Configuration transceiver control signals to Transceiver slots
          //
          // these connections cross the thread boundary
          rig_connections_ << connect (this, &Configuration::impl::set_transceiver,
                                       rig.get (), &Transceiver::set);
          rig_connections_ << connect (this, &Configuration::impl::enqueue_jtty_pcm,
                                       rig.get (), &Transceiver::enqueue_jtty_pcm);
          rig_connections_ << connect (this, &Configuration::impl::clear_jtty_pcm,
                                       rig.get (), &Transceiver::clear_jtty_pcm);
          rig_connections_ << connect (this, &Configuration::impl::receive_discontinuity,
                                       rig.get (), &Transceiver::receive_discontinuity);
          rig_connections_ << connect (this, &Configuration::impl::receive_stop_reason,
                                       rig.get (), &Transceiver::receive_stop_reason);
          rig_connections_ << connect (this, &Configuration::impl::agc_off,
                                       rig.get (), &Transceiver::set_agc_off);
          rig_connections_ << connect (this, &Configuration::impl::rf_power_query,
                                       rig.get (), &Transceiver::query_rf_power);
          rig_connections_ << connect (this, &Configuration::impl::rf_power_set,
                                       rig.get (), &Transceiver::set_rf_power);
          rig_connections_ << connect (this, &Configuration::impl::rx_gain_step,      // voce 91
                                       rig.get (), &Transceiver::rx_gain_step);
          rig_connections_ << connect (this, &Configuration::impl::rx_gain_band,      // voce 256
                                       rig.get (), &Transceiver::rx_gain_band);
          rig_connections_ << connect (this, &Configuration::impl::rx_gain_restore,
                                       rig.get (), &Transceiver::rx_gain_restore);
          rig_connections_ << connect (rig.get (), &Transceiver::rf_power_level,
                                       self_, &Configuration::transceiver_rf_power_level);
          rig_connections_ << connect (rig.get (), &Transceiver::link_state_changed,      // voce 485
                                       self_, &Configuration::transceiver_link_changed);
          rf_power_asked_ = false;
          rig_connections_ << connect (this, &Configuration::impl::receive_drain,
                                       rig.get (), &Transceiver::requestContinuousReceiveDrain);

          // hook up Transceiver signals to Configuration signals
          //
          // these connections cross the thread boundary
          rig_connections_ << connect (rig.get (), &Transceiver::resolution, this, [=] (int resolution) {
              rig_resolution_ = resolution;
              frequency_adapter_.resolution (FrequencyAdapter::resolution_hz (resolution));
            });
          rig_connections_ << connect (rig.get (), &Transceiver::tciframeswritten, this, &Configuration::impl::handle_transceiver_tciframeswritten);
          rig_connections_ << connect (rig.get (), &Transceiver::receiveAudio, self_, &Configuration::transceiverReceiveAudio);
          rig_connections_ << connect (rig.get (), &Transceiver::continuousAudioAvailable,
                                       self_, &Configuration::continuousAudioAvailable);
          rig_connections_ << connect (rig.get (), &Transceiver::continuousReceptionStopped,
                                       self_, &Configuration::continuousReceptionStopped);
          rig_connections_ << connect (rig.get (), &Transceiver::continuousReceiveDrained,
                                       self_, &Configuration::continuousReceiveDrained);
          rig_connections_ << connect (rig.get (), &Transceiver::tci_mod_active, this, &Configuration::impl::handle_transceiver_tci_mod_active);
          rig_connections_ << connect (rig.get (), &Transceiver::txSourceCommitted, self_, &Configuration::txSourceCommitted);
          rig_connections_ << connect (rig.get (), &Transceiver::rawTxPlayoutSnapshot, self_, &Configuration::rawTxPlayoutSnapshot);
          rig_connections_ << connect (rig.get (), &Transceiver::jtty_drained, self_, &Configuration::transceiver_jtty_drained);
          rig_connections_ << connect (rig.get (), &Transceiver::jtty_progress, self_, &Configuration::transceiver_jtty_progress);
          rig_connections_ << connect (rig.get (), &Transceiver::jtty_enqueue_accepted, self_, &Configuration::transceiver_jtty_enqueue_accepted);
          rig_connections_ << connect (rig.get (), &Transceiver::jtty_enqueue_failed, self_, &Configuration::transceiver_jtty_enqueue_failed);
          auto const frequency_generation = frequency_adapter_.generation ();
          rig_connections_ << connect (rig.get (), &Transceiver::mode_status, this,
            [this, frequency_generation] (Transceiver::ModeStatus const& status, unsigned sequence) {
              if (frequency_generation == frequency_adapter_.generation ()) handle_mode_status (status, sequence);
            });
          rig_connections_ << connect (rig.get (), &Transceiver::update, this,
            [this, frequency_generation] (TransceiverState const& state, unsigned sequence) {
              if (frequency_generation == frequency_adapter_.generation ()) handle_transceiver_update (state, sequence);
              // NBMODES (voce 47): appena la radio e' in linea si legge una volta la potenza RF (nessuna scrittura)
              if (state.online () && !rf_power_asked_)
                {
                  rf_power_asked_ = true;
                  Q_EMIT rf_power_query ();
                }
            });
          rig_connections_ << connect (rig.get (), &Transceiver::frequency_result, this,
            [this, frequency_generation] (RigFrequency::Result const& result) {
              if (frequency_generation == frequency_adapter_.generation ()) handle_frequency_result (result);
            });
          rig_connections_ << connect (rig.get (), &Transceiver::frequency_observation, this,
            [this, frequency_generation] (RigFrequency::Evidence evidence) {
              if (frequency_generation != frequency_adapter_.generation ()) return;
              bool const discovery = !evidence.generation && !evidence.operation;
              if (discovery) evidence.generation = frequency_generation;
              handle_frequency_observation (evidence, discovery);
            });
          rig_connections_ << connect (rig.get (), &Transceiver::foreign_tx, this,       // voce 509
            [this, frequency_generation] (Transceiver::ForeignTxPhase phase) {
              // la fine passa sempre (voce 662): toglie un avviso che senza resterebbe a video
              if (phase == Transceiver::ForeignTxPhase::Ended
                  || (rig_active_ && frequency_generation == frequency_adapter_.generation ())) Q_EMIT self_->transceiver_foreign_tx (phase);
            });
          rig_connections_ << connect (rig.get (), &Transceiver::failure, this,
            [this, frequency_generation] (QString const& reason) {
              if (frequency_generation == frequency_adapter_.generation ()) handle_transceiver_failure (reason);
            });
          if (auto inhibit = qobject_cast<TxInhibitTransceiver *> (rig.get ()))
            {
              auto const generation = tx_inhibit_generation_;
              rig_connections_ << connect (self_, &Configuration::tx_inhibit_command,
                inhibit, &TxInhibitTransceiver::tx_inhibit_command, Qt::QueuedConnection);
              rig_connections_ << connect (self_, &Configuration::tx_inhibit_invalid,
                inhibit, &TxInhibitTransceiver::tx_inhibit_invalid, Qt::QueuedConnection);
              rig_connections_ << connect (
                inhibit, &TxInhibitTransceiver::statusChanged, this,
                [this, generation] (bool supported, bool inhibited,
                        QString const& holder,
                        quint32 hold_rx, quint32 release_rx,
                        quint32 expiries, quint32 invalid) {
                  if (generation != tx_inhibit_generation_) return;
                  tx_inhibit_active_ = inhibited;
                  if (inhibited && test_ptt_state_ == TestPttState::Preparing)
                    set_test_ptt_state (TestPttState::Idle,
                      tr ("PTT test canceled because TX inhibit is active."));
                  if (inhibited)
                    {
                      ui_->test_PTT_push_button->setChecked (cached_rig_state_.ptt ());
                    }
                  tx_inhibit_status_forwarded_ = true;
                  Q_EMIT self_->tx_inhibit_status_changed (
                    supported, inhibited, holder,
                    hold_rx, release_rx, expiries, invalid);
                }, Qt::QueuedConnection);
            }

          // setup thread safe startup and close down semantics
          rig_connections_ << connect (this, &Configuration::impl::start_transceiver, rig.get (), &Transceiver::start);
          rig_connections_ << connect (this, &Configuration::impl::stop_transceiver, rig.get (), &Transceiver::stop);
          rig_connections_ << connect (this, &Configuration::impl::power_off_transceiver, rig.get (), &Transceiver::power_off);
          // voce 494: emesso dal thread del cane da guardia, arriva in coda al thread della radio
          rig_connections_ << connect (this, &Configuration::impl::release_ptt_transceiver, rig.get (), &Transceiver::release_ptt,
                                       Qt::QueuedConnection);

          auto p = rig.release ();	// take ownership

          // schedule destruction on thread quit
          connect (transceiver_thread_, &QThread::finished, p, &QObject::deleteLater);

          // schedule eventual destruction for non-closing situations
          //
          // must   be   queued    connection   to   avoid   premature
          // self-immolation  since finished  signal  is  going to  be
          // emitted from  the object that  will get destroyed  in its
          // own  stop  slot  i.e.  a   same  thread  signal  to  slot
          // connection which by  default will be reduced  to a method
          // function call.
          connect (p, &Transceiver::finished, p, &Transceiver::deleteLater, Qt::QueuedConnection);

          ui_->test_CAT_push_button->setStyleSheet ({});
          rig_active_ = true;
          calibration_touched_ = false;
          LOG_TRACE ("emitting startup_transceiver");
          nbm::cat::openTiming ().queued (++transceiver_command_number_);   // voce 556
          Q_EMIT start_transceiver (transceiver_command_number_); // start rig on its thread
          if(is_tci_) rig_params_ = gather_rig_data ();
          result = true;
        }
      catch (std::exception const& e)
        {
          open_rig_failure_reported_ = true;   // voce 479: il guasto lo mostra handle_transceiver_failure
          handle_transceiver_failure (e.what ());
        }

      saved_rig_params_ = rig_data;
      rig_changed_ = true;
    }
  else
    {
      result = true;
    }
  return result;
}

bool Configuration::impl::rig_restart_required (
  TransceiverFactory::ParameterPack const& rig_data, bool force) const
{
  return force || !rig_active_ || calibration_touched_ || rig_data != saved_rig_params_;
}

bool Configuration::impl::tx_inhibit_blocks_rig_restart (
  TransceiverFactory::ParameterPack const& rig_data, bool force) const
{
  return tx_inhibit_active_ && rig_restart_required (rig_data, force);
}

void Configuration::impl::warn_tx_inhibit_restart_blocked ()
{
  MessageBox::warning_message (
    this, tr ("Cannot change radio settings while TX inhibit is active"),
    tr ("Wait for the current inhibit hold to clear before applying "
        "settings that require restarting the radio."));
}

auto Configuration::impl::configured_mode () const -> MODE
{
  return satellite_rig_.active && Transceiver::UNK != satellite_rig_.rx ? satellite_rig_.rx : settings_mode ();   // voce 660
}

auto Configuration::impl::settings_mode () const -> MODE
{
  switch (data_mode_)
    {
    case data_mode_USB: return Transceiver::USB;
    case data_mode_data: return Transceiver::DIG_U;
    default: return Transceiver::UNK;
    }
}

void Configuration::impl::notify_mode_control (RadioModePolicy::State previous)
{
  if (radio_mode_policy_.yielded () && previous != RadioModePolicy::State::Yielded)
    {
      auto const cancelled = frequency_adapter_.cancel_pending ();
      cached_rig_state_.frequency_request (RigFrequency::Path::Rx, {});
      cached_rig_state_.frequency_request (RigFrequency::Path::Tx, {});
      if (observed_rx_frequency_)
        {
          // IC8TEM-Claude (22/12, voce 660): la radio non conferma il modo mentre cambia banda. Questa puo' essere la frequenza di
          // prima: vale la prossima che legge, senno' il comando dopo riportava la radio indietro
          cached_rig_state_.frequency (observed_rx_frequency_);
          reread_rx_frequency_ = true;
        }
      if (test_ptt_state_ == TestPttState::Active) stop_test_ptt ();
      for (auto const& request : cancelled)
        Q_EMIT self_->frequency_result (
          {request, RigFrequency::Outcome::Deferred, RigFrequency::Basis::Retained, 0});
    }
  if (previous != radio_mode_policy_.state ())
    Q_EMIT self_->radio_mode_control_changed (
      radio_mode_policy_.yielded (), radio_mode_policy_.ready ());
}

// IC8TEM-Claude (22/12, voci 659 e 660, IC8TEM): qui si ricorda soltanto. Alla radio il cambio va con il comando di frequenza che
// segue (send_transceiver): prima, la frequenza in memoria e' ancora quella della banda di prima. Se entro mezzo secondo non ne
// arriva nessuno parte da solo (satellite_nudge)
void Configuration::impl::satellite_rig (SatelliteRig const& rig)
{
  auto const wanted = rig.active ? rig : SatelliteRig {};
  if (wanted.active == satellite_rig_.active && wanted.rx == satellite_rig_.rx && wanted.tx == satellite_rig_.tx
      && wanted.split == satellite_rig_.split && wanted.duplex == satellite_rig_.duplex) return;
  LOG_INFO ("Banda satellite, radio: " << (wanted.active ? "scelta" : "tolta") << ", modo RX " << int (wanted.rx) << ", modo TX "
            << int (wanted.tx) << ", split " << wanted.split << ", duplex " << wanted.duplex);
  satellite_rig_ = wanted;
  satellite_due_ = true;
  // il modo lo decide di nuovo il programma, come a ogni cambio di banda fatto dalla finestra
  auto const previous = radio_mode_policy_.state ();
  radio_mode_policy_.configure (Transceiver::UNK);
  radio_mode_policy_.configure (configured_mode ());
  notify_mode_control (previous);
  satellite_nudge_later ();
}

// Un timer solo: un'altra chiamata lo fa ripartire
void Configuration::impl::satellite_nudge_later ()
{
  if (!satellite_timer_)
    {
      satellite_timer_ = new QTimer {this};
      satellite_timer_->setSingleShot (true);
      satellite_timer_->setInterval (500);
      connect (satellite_timer_, &QTimer::timeout, this, [this] {satellite_nudge ();});
    }
  satellite_timer_->start ();
}

// Entrata o uscita senza un cambio di frequenza (avvio col dial gia' sul satellite, dial girato sulla radio): il cambio va alla
// radio lo stesso, una volta. A radio chiusa non si aspetta: ricomincia open_rig
void Configuration::impl::satellite_nudge ()
{
  if (!satellite_due_ || !rig_active_) return;
  if (cached_rig_state_.online () && cached_rig_state_.frequency () && !reread_rx_frequency_
      && !frequency_adapter_.snapshot (RigFrequency::Path::Rx).pending
      && frequency_change_allowed (RigFrequencyChangePolicy::ChangeKind::NominalQsy)) send_transceiver ();
  else satellite_nudge_later ();   // radio non ancora letta, in trasmissione, o con una frequenza in viaggio: dopo
}

void Configuration::impl::send_transceiver (MODE mode)
{
  // IC8TEM-Claude (18/12, voce 494, IC8TEM: «Ferma la TX dopo 15 s»): il cane da guardia ha tolto PTT, Tune e audio
  // TCI nel thread della radio mentre la finestra era ferma. Lo stato qui dice ancora «in TX»: mandarlo cosi' (per
  // un cambio di frequenza o di volume, appena la finestra riparte) rimetterebbe in trasmissione la radio. Finche' la
  // finestra non ha spento la TX (MainWindow::nbmGuiWatchTxHeld) si manda sempre in ricezione
  if (nbm::guiwatch::txHeld () && (cached_rig_state_.ptt () || cached_rig_state_.tune () || cached_rig_state_.tx_audio ()))
    {
      cached_rig_state_.ptt (false);
      cached_rig_state_.tune (false);
      cached_rig_state_.tx_audio (false);
      nbm::guiwatch::setTxRequested (false);
      LOG_WARN ("Cane da guardia (voce 494): TX fermata a finestra ferma, alla radio si manda PTT spento");
    }
  // voce 660: la frequenza TX della banda di prima non deve riaccendere lo split. Qui e non in satellite_rig: un cambio di banda
  // rifiutato toglie e rimette la banda satellite senza comandi in mezzo, e la salita deve restare
  if (satellite_due_ && !split_mode ())
    {
      cached_rig_state_.split (false);
      cached_rig_state_.tx_frequency (0);
      cached_rig_state_.frequency_request (RigFrequency::Path::Tx, {});
    }
  auto command = cached_rig_state_;
  command.mode (mode);
  // 12/12 (IZ8DSX, IC-9700): con Split operation «None» mai una frequenza TX verso la radio (accenderebbe lo split)
  command.tx_frequency (RigFrequencyChangePolicy::adopted_tx_frequency (command.tx_frequency (), split_mode ()));
  if (satellite_due_ && !command.ptt () && command.frequency ())   // voce 660: il primo comando dopo il cambio porta il modo
    {
      satellite_due_ = false;
      if (Transceiver::UNK == mode) command.mode (mode = configured_mode ());
    }
  if (satellite_rig_.active)
    {
      command.satellite (true);
      command.tx_mode (satellite_rig_.tx);
      command.duplex (satellite_rig_.split && satellite_rig_.duplex);
    }
  auto const sequence = ++transceiver_command_number_;
  if (mode != Transceiver::UNK && !command.ptt ())
    {
      auto const previous = radio_mode_policy_.state ();
      radio_mode_policy_.configure (configured_mode ());
      radio_mode_policy_.prepare (sequence);
      notify_mode_control (previous);
    }
  Q_EMIT set_transceiver (command, sequence);
}

bool Configuration::impl::prepare_radio_mode ()
{
  auto const previous = radio_mode_policy_.state ();
  auto const desired = configured_mode ();
  radio_mode_policy_.configure (desired);
  notify_mode_control (previous);
  if (desired == Transceiver::UNK || rig_is_dummy_) return true;
  if (radio_mode_policy_.state () == RadioModePolicy::State::Preparing) return true;
  if (radio_mode_policy_.ready () && radio_mode_policy_.has_prepared ()
      && cached_rig_state_.mode () == desired) return true;
  if (!frequency_change_allowed (RigFrequencyChangePolicy::ChangeKind::NominalQsy)
      || !have_rig () || !cached_rig_state_.frequency ()) return false;
  cached_rig_state_.online (true);
  send_transceiver (desired);
  return true;
}

void Configuration::impl::handle_mode_status (Transceiver::ModeStatus const& status,
                                               unsigned sequence)
{
  if (!hold_usb_reading (status, sequence)) apply_mode_status (status, sequence);
}

// IC8TEM-Claude (22/12, voce 510): vero = USB letto da una radio che era in DATA, tenuto da parte finche' non e' confermato
bool Configuration::impl::hold_usb_reading (Transceiver::ModeStatus const& status, unsigned sequence)
{
  bool const was_pending = usb_hold_.pending ();
  bool const usb = status.kind == Transceiver::ModeStatusKind::Observed && status.mode == Transceiver::USB;
  bool const held = usb_hold_.reading (
    configured_mode () == Transceiver::DIG_U, usb,
    radio_mode_policy_.ready () && radio_mode_policy_.has_prepared (), QDateTime::currentMSecsSinceEpoch (),
    RigFrequencyChangePolicy::nominal_qsy_locked (frequency_change_activity ()));
  if (!held)
    {
      if (was_pending)
        {
          usb_hold_timer_->stop ();
          LOG_INFO ("MODO RADIO: USB non confermato (modo riletto o rimandato alla radio): non conta");
        }
      return false;
    }
  usb_hold_sequence_ = sequence;
  usb_hold_generation_ = frequency_adapter_.generation ();
  if (!usb_hold_timer_)
    {
      usb_hold_timer_ = new QTimer {this};
      usb_hold_timer_->setInterval (500);
      connect (usb_hold_timer_, &QTimer::timeout, this, [this] {check_usb_reading ();});
    }
  usb_hold_timer_->start ();
  LOG_INFO ("MODO RADIO: letto USB con DATA nelle Impostazioni, aspetto la conferma");
  return true;
}

void Configuration::impl::check_usb_reading ()
{
  // radio chiusa o riaperta, o impostazioni cambiate nel frattempo: la lettura non vale piu'
  if (usb_hold_generation_ != frequency_adapter_.generation () || !rig_active_
      || configured_mode () != Transceiver::DIG_U) usb_hold_.clear ();
  if (usb_hold_.confirmed (QDateTime::currentMSecsSinceEpoch (),
                           RigFrequencyChangePolicy::nominal_qsy_locked (frequency_change_activity ()),
                           is_tci_ || cached_rig_state_.mode () == Transceiver::USB))
    {
      usb_hold_timer_->stop ();
      apply_mode_status ({Transceiver::USB, Transceiver::ModeStatusKind::Observed}, usb_hold_sequence_);
    }
  else if (!usb_hold_.pending ()) usb_hold_timer_->stop ();
}

void Configuration::impl::apply_mode_status (Transceiver::ModeStatus const& status, unsigned sequence)
{
  auto const previous = radio_mode_policy_.state ();
  radio_mode_policy_.configure (configured_mode ());
  radio_mode_policy_.observe (status, sequence);
  // IC8TEM-Claude (18/12, voce 497): il modo letto (o applicato) resta per MainWindow::nbmRigModeFix; non disponibile = UNK
  if (status.kind == Transceiver::ModeStatusKind::Observed || status.kind == Transceiver::ModeStatusKind::Applied)
    observed_mode_ = status.mode;
  else if (status.kind == Transceiver::ModeStatusKind::Unavailable)
    observed_mode_ = Transceiver::UNK;
  LOG_INFO ("Modo della radio: stato " << int (status.kind) << " (0 preparo, 1 letto, 2 applicato, 3 non disponibile)"
            << " modo " << int (status.mode) << " atteso " << int (configured_mode ())
            << " -> controllo " << int (radio_mode_policy_.state ()) << " (0 gestito, 1 preparo, 2 ceduto) seq " << sequence);
  if (radio_mode_policy_.ready () && status.mode == configured_mode ()
      && (status.kind == Transceiver::ModeStatusKind::Observed
          || status.kind == Transceiver::ModeStatusKind::Applied))
    cached_rig_state_.mode (status.mode);
  notify_mode_control (previous);
  finish_test_ptt_preparation ();
}

RigFrequencyChangePolicy::Activity Configuration::impl::frequency_change_activity () const
{
  if (frequency_activity_provider_) return frequency_activity_provider_ ();
  return {false, false, false, false, false, false, false,
          cached_rig_state_.ptt (), cached_rig_state_.tune ()};
}

bool Configuration::impl::frequency_change_allowed (RigFrequencyChangePolicy::ChangeKind kind) const
{
  return RigFrequencyChangePolicy::evaluate (
    kind, frequency_change_activity (), tx_frequency_corrections_allowed_).allowed;
}

bool Configuration::impl::transceiver_frequency (
  Frequency f, RigFrequencyChangePolicy::ChangeKind kind)
{
  return request_frequency ({frequency_adapter_.generation (), ++legacy_frequency_id_,
                             RigFrequency::Path::Rx, f}, kind);
}

bool Configuration::impl::transceiver_tx_frequency (
  Frequency f, RigFrequencyChangePolicy::ChangeKind kind)
{
  return request_frequency ({frequency_adapter_.generation (), ++legacy_frequency_id_,
                             RigFrequency::Path::Tx, f}, kind);
}

bool Configuration::impl::request_frequency (
  RigFrequency::Request const& request, RigFrequencyChangePolicy::ChangeKind kind)
{
  if (radio_mode_policy_.yielded () || !frequency_change_allowed (kind)
      || (request.path == RigFrequency::Path::Tx
          && !RigFrequencyChangePolicy::tx_path_frequency_supported (request.target != 0, split_mode ())))
    return false;
  FrequencyAdapter::Projection projection;
  // NBMODES (R5): offset del transverter separato per RX e TX
  projection.offset = request.target
    ? (request.path == RigFrequency::Path::Tx ? stations_.tx_offset (request.target) : stations_.offset (request.target))
    : 0;
  projection.intercept = calibration_.intercept;
  projection.slope_ppm = calibration_.slope_ppm;
  projection.calibrated = !frequency_calibration_disabled_;
  if (!frequency_adapter_.submit (request, projection)) return false;
  frequency_kinds_[request.path == RigFrequency::Path::Rx ? 0 : 1] = kind;
  dispatch_frequencies ();
  return true;
}

void Configuration::impl::dispatch_frequencies ()
{
  for (auto path : {RigFrequency::Path::Rx, RigFrequency::Path::Tx})
    {
      if (radio_mode_policy_.yielded ()
          || !frequency_change_allowed (frequency_kinds_[path == RigFrequency::Path::Rx ? 0 : 1])) continue;
      auto command = frequency_adapter_.take_dispatch (path);
      if (!command) continue;
      if (path == RigFrequency::Path::Tx && command->target && !split_mode ())
        {
          // voce 660: richiesta TX rimasta in attesa e intanto si e' usciti dalla banda satellite: non serve piu'
          handle_frequency_result ({*command, RigFrequency::Outcome::Established, RigFrequency::Basis::Emulated, command->target});
          continue;
        }
      cached_rig_state_.online (true);
      cached_rig_state_.frequency_request (*command);
      if (path == RigFrequency::Path::Rx)
        {
          cached_rig_state_.frequency (command->target);
          reread_rx_frequency_ = false;
        }
      else
        {
          cached_rig_state_.tx_frequency (command->target);
          cached_rig_state_.split (command->target != 0);
        }
      // voce 810: solo quello che si decide qui, non ogni comando (portano anche la frequenza appena letta)
      Q_EMIT self_->transceiver_commanded (qint64 (command->target), path == RigFrequency::Path::Tx, qint64 (cached_rig_state_.frequency ()));
      send_transceiver (
        frequency_kinds_[path == RigFrequency::Path::Rx ? 0 : 1]
          == RigFrequencyChangePolicy::ChangeKind::NominalQsy
        ? configured_mode () : Transceiver::UNK);
    }
}

void Configuration::impl::handle_frequency_result (RigFrequency::Result const& result)
{
  auto translated = frequency_adapter_.complete (result);
  if (!translated) return;
  if (result.outcome != RigFrequency::Outcome::Pending
      && RigFrequency::same_operation (cached_rig_state_.frequency_request (result.request.path), result.request))
    cached_rig_state_.frequency_request (result.request.path, {});
  Q_EMIT self_->frequency_result (*translated);
  if (translated->outcome == RigFrequency::Outcome::Deferred && !deferred_frequency_retry_scheduled_)
    {
      deferred_frequency_retry_scheduled_ = true;
      auto const generation = frequency_adapter_.generation ();
      QTimer::singleShot (500, this, [this, generation] {
        if (generation != frequency_adapter_.generation ()) return;
        deferred_frequency_retry_scheduled_ = false;
        frequency_adapter_.resume_deferred ();
        dispatch_frequencies ();
      });
    }
  // IC8TEM-Claude (10/12, voce 120): con il TCI una frequenza rifiutata dall'SDR (risposta con un'altra
  // frequenza, base Readback: TCITransceiver::do_frequency) non chiude la radio: il collegamento TCI resta
  // aperto, la finestra da' l'avviso non bloccante e la prossima frequenza scelta riparte sullo stesso
  // collegamento. Un guasto vero (eccezione, base Retained) chiude la radio come prima.
  // Non new_connection (): alzava la generazione e i collegamenti alla radio (rig_connections_, legati
  // alla generazione dell'apertura) scartavano poi ogni aggiornamento, lettura del VFO e risultato
  // della radio ancora aperta: la finestra restava ferma, sorda all'SDR (visto nella prova a vista).
  if (is_tci_ && rig_active_ && translated->outcome == RigFrequency::Outcome::Failed
      && result.basis == RigFrequency::Basis::Readback)
    {
      LOG_WARN ("TCI: frequency " << translated->request.target << " Hz not accepted by the SDR, TCI connection kept open");
      frequency_adapter_.clear_refusal ();
      deferred_frequency_retry_scheduled_ = false;
      Q_EMIT self_->frequency_failure (
        tr ("The SDR did not accept the frequency via TCI. The TCI connection stays open: choose another frequency or band."));
      return;
    }
  if (translated->outcome == RigFrequency::Outcome::Failed
      || translated->outcome == RigFrequency::Outcome::Rejected)
    {
      close_rig (true);
      Q_EMIT self_->frequency_failure (
        tr ("Frequency application could not be established. Retry rig control to restore the requested frequency."));
      return;
    }
  dispatch_frequencies ();
}

void Configuration::impl::handle_frequency_observation (RigFrequency::Evidence const& evidence, bool discovery)
{
  if (evidence.path == RigFrequency::Path::Rx
      && evidence.basis == RigFrequency::Basis::Readback && evidence.value)
    {
      observed_rx_frequency_ = evidence.value;
      if (reread_rx_frequency_) cached_rig_state_.frequency (evidence.value);
      reread_rx_frequency_ = false;
      Q_EMIT self_->transceiver_read (qint64 (evidence.value), cached_rig_state_.ptt ());   // voce 810
    }
  auto translated = frequency_adapter_.observe (evidence, discovery);
  if (!translated) return;
  if (!translated->operation)
    {
      if (evidence.path == RigFrequency::Path::Rx) cached_rig_state_.frequency (evidence.value);
      // 12/12 (IZ8DSX): senza split il VFO B letto all'apertura non diventa la frequenza TX (vedi la politica)
      // 16/12 (IZ1DNQ, HRD con «Fake It»): col Fake It il VFO B letto non diventa la TX (vedi la politica)
      else cached_rig_state_.tx_frequency (RigFrequencyChangePolicy::adopted_tx_frequency (
        evidence.value, cached_rig_state_.tx_frequency (), split_mode (),
        rig_emulates_split_));
      cached_rig_state_.frequency_request (evidence.path, {});
    }
  Q_EMIT self_->frequency_observation (*translated);
}

void Configuration::impl::reproject_frequencies ()
{
  frequency_adapter_.default_projection (
    {0, calibration_.intercept, calibration_.slope_ppm, !frequency_calibration_disabled_});
  if (!rig_active_ || calibration_touched_) return;   // con la taratura cambiata a mano la radio si riapre: niente comandi adesso
  for (auto path : {RigFrequency::Path::Rx, RigFrequency::Path::Tx})
    {
      auto const snapshot = frequency_adapter_.snapshot (path);
      auto const mapping = snapshot.queued ? snapshot.queued : snapshot.pending ? snapshot.pending : snapshot.established;
      if (!mapping) continue;
      FrequencyAdapter::Projection projection;
      projection.offset = mapping->projection.offset;
      projection.intercept = calibration_.intercept;
      projection.slope_ppm = calibration_.slope_ppm;
      projection.calibrated = !frequency_calibration_disabled_;
      frequency_adapter_.submit (
        {frequency_adapter_.generation (), ++legacy_frequency_id_, path, mapping->request.target}, projection);
      frequency_kinds_[path == RigFrequency::Path::Rx ? 0 : 1] = RigFrequencyChangePolicy::ChangeKind::TxPathCorrection;
    }
  dispatch_frequencies ();
}

void Configuration::impl::transceiver_mode (MODE m)
{
  cached_rig_state_.online (true); // we want the rig online
  send_transceiver (m);
}

void Configuration::impl::transceiver_ptt (bool on)
{
  // IC8TEM-Claude (18/12, voce 494): TX fermata dal cane da guardia e non ancora spenta dalla finestra: niente PTT
  // (per esempio un ptt1Timer o un guiUpdate rimasti in coda durante il blocco)
  if (on && nbm::guiwatch::txHeld ())
    {
      LOG_WARN ("Cane da guardia (voce 494): PTT rifiutato, la TX e' stata fermata a finestra ferma");
      return;
    }
  if (on && !self_->radio_mode_ready ()) return;
  if (on && rig_awaits_frequency ())   // voce 591: resterebbe in coda e partirebbe sulla frequenza della radio
    {
      LOG_WARN ("PTT rifiutato: la radio non ha ancora dato la sua frequenza (voce 591)");
      return;
    }
  cached_rig_state_.online (true); // we want the rig online
  cached_rig_state_.ptt (on);
  nbm::guiwatch::setTxRequested (cached_rig_state_.ptt () || cached_rig_state_.tune ());   // voce 487
  // qDebug () << "Configuration::impl::transceiver_ptt: n:" << transceiver_command_number_ + 1 << "on:" << on;
  LOG_TRACE ("emitting set_transceiver: requested state:" << cached_rig_state_);
  send_transceiver (on ? configured_mode () : Transceiver::UNK);
  if (!on)
    {
      frequency_adapter_.resume_deferred ();
      dispatch_frequencies ();
    }
}

void Configuration::impl::transceiver_audio (bool on)
{
  cached_rig_state_.online (true); // we want the rig online
  if (cached_rig_state_.audio() != on)
  {
    cached_rig_state_.audio (on);
//    printf("%s(%0.1f) Configuration #:%d audio: %d\n",QDateTime::currentDateTimeUtc().toString("hh:mm:ss.zzz").toStdString().c_str(),transceiver_command_number_+1,on);
    send_transceiver ();
  }
}

void Configuration::impl::transceiver_tune (bool on)
{
  if (on && nbm::guiwatch::txHeld ())   // voce 494: come transceiver_ptt
    {
      LOG_WARN ("Cane da guardia (voce 494): Tune rifiutato, la TX e' stata fermata a finestra ferma");
      return;
    }
  if (on && !self_->radio_mode_ready ()) return;
  if (on && rig_awaits_frequency ())   // voce 591: come transceiver_ptt
    {
      LOG_WARN ("Tune rifiutato: la radio non ha ancora dato la sua frequenza (voce 591)");
      return;
    }
  cached_rig_state_.online (true); // we want the rig online
  //cached_rig_state_.ptt (on);
  cached_rig_state_.tune (on);
  nbm::guiwatch::setTxRequested (cached_rig_state_.ptt () || cached_rig_state_.tune ());   // voce 487
  // qDebug () << "Configuration::impl::transceiver_ptt: n:" << transceiver_command_number_ + 1 << "on:" << on;
  LOG_TRACE ("emitting set_transceiver: requested state:" << cached_rig_state_);
  send_transceiver ();
}


void Configuration::impl::transceiver_period (double period)
{
  cached_rig_state_.online (true); // we want the rig online
//    printf("%s(%0.1f) Configuration #:%d period: %0.1f cached: %0.1f\n",QDateTime::currentDateTimeUtc().toString("hh:mm:ss.zzz").toStdString().c_str(),transceiver_command_number_+1,period,cached_rig_state_.period());
  cached_rig_state_.period (period);
  send_transceiver ();
}

void Configuration::impl::transceiver_blocksize (qint32 blocksize)
{
  cached_rig_state_.online (true); // we want the rig online
  if (cached_rig_state_.blocksize() != blocksize)
  {
//    printf("%s(%0.1f) Configuration #:%d blocksize: %d cached:%d\n",QDateTime::currentDateTimeUtc().toString("hh:mm:ss.zzz").toStdString().c_str(),transceiver_command_number_+1,blocksize,cached_rig_state_.blocksize());
    cached_rig_state_.blocksize (blocksize);
    send_transceiver ();
  }
}

void Configuration::impl::transceiver_spread (double spread)
{
  cached_rig_state_.online (true); // we want the rig online
  if (cached_rig_state_.spread() != spread)
  {
//    printf("%s(%0.1f) Configuration #:%d spread: %0.1f cached: %0.1f\n",QDateTime::currentDateTimeUtc().toString("hh:mm:ss.zzz").toStdString().c_str(),transceiver_command_number_+1,spread,cached_rig_state_.spread());
    cached_rig_state_.spread (spread);
    send_transceiver ();
  }
}

void Configuration::impl::transceiver_nsym (int nsym)
{
  cached_rig_state_.online (true); // we want the rig online
  if (cached_rig_state_.nsym() != nsym)
  {
//    printf("%s(%0.1f) Configuration #:%d nsym: %d cached:%d\n",QDateTime::currentDateTimeUtc().toString("hh:mm:ss.zzz").toStdString().c_str(),transceiver_command_number_+1,nsym,cached_rig_state_.nsym());
    cached_rig_state_.nsym (nsym);
    send_transceiver ();
  }
}

void Configuration::impl::transceiver_trfrequency (double trfrequency)
{
  cached_rig_state_.online (true); // we want the rig online
  if (cached_rig_state_.trfrequency() != trfrequency)
  {
//    printf("%s(%0.1f) Configuration #:%d trfrequency: %0.1f cached: %0.1f\n",QDateTime::currentDateTimeUtc().toString("hh:mm:ss.zzz").toStdString().c_str(),transceiver_command_number_+1,trfrequency,cached_rig_state_.trfrequency());
    cached_rig_state_.trfrequency (trfrequency);
    send_transceiver ();
  }
}

void Configuration::impl::transceiver_txvolume (double txvolume, bool force)
{
  cached_rig_state_.online (true); // we want the rig online
  if (force || cached_rig_state_.txvolume() != txvolume)
  {
//    printf("%s(%0.1f) Configuration #:%d txvolume: %0.1f cached: %0.1f\n",QDateTime::currentDateTimeUtc().toString("hh:mm:ss.zzz").toStdString().c_str(),transceiver_command_number_+1,txvolume,cached_rig_state_.txvolume());
    cached_rig_state_.txvolume (txvolume);
    send_transceiver ();
  }
}

void Configuration::impl::transceiver_volume (double volume)
{
  cached_rig_state_.online (true); // we want the rig online
  if (cached_rig_state_.volume() != volume)
  {
    //printf("In Configuration::transceiver_volume, volume: %f cached: %f\n",volume,cached_rig_state_.volume());
    cached_rig_state_.volume (volume);
    send_transceiver ();
  }
}

void Configuration::impl::transceiver_modulator_start (TxEvidence::TxRequest const& request)
{
  if (nbm::guiwatch::txHeld ())   // voce 494: niente audio TCI dopo un arresto del cane da guardia
    {
      LOG_WARN ("Cane da guardia (voce 494): audio TCI rifiutato, la TX e' stata fermata a finestra ferma");
      return;
    }
  cached_rig_state_.online (true); // we want the rig online
  if (!cached_rig_state_.tx_audio())
  {
    cached_rig_state_.tx_audio (true);
    cached_rig_state_.tx_request (request);
    //    printf("%s(%0.1f) Configuration #:%d modulator_start: symbolslength=%d framespersymbol=%0.1f frequency=%0.1f tonespacing=%0.1f synchronize= %d dbsnr=%0.1f trperiod=%0.1f\n",QDateTime::currentDateTimeUtc().toString("hh:mm:ss.zzz").toStdString().c_str(),transceiver_command_number_+1,symbolslength,framespersymbol,frequency,tonespacing,synchronize,dbsnr,trperiod);
    send_transceiver ();
  }
//  else printf("%s(%0.1f) Configuration modulator_start: WAS ALLREADY RUNNING\n",QDateTime::currentDateTimeUtc().toString("hh:mm:ss.zzz").toStdString().c_str());
}

void Configuration::impl::transceiver_enqueue_jtty_pcm (QByteArray const& samples,
                                                         TxAudioQueueEpoch epoch,
                                                         qint64 enqueueId)
{
  if (!can_control_rig ("transceiver_enqueue_jtty_pcm"))
    {
      // Without an active transceiver nothing consumes the enqueue signal.
      // Report the failure so the submission is rejected instead of hanging.
      Q_EMIT self_->transceiver_jtty_enqueue_failed (
        epoch, enqueueId, TxAudioQueueEnqueueFailure::BackendUnavailable);
      return;
    }
  Q_EMIT enqueue_jtty_pcm (samples, epoch, enqueueId);
}

void Configuration::impl::transceiver_clear_jtty_pcm (TxAudioQueueEpoch epoch)
{
  Q_EMIT clear_jtty_pcm (epoch);
}

void Configuration::impl::transceiver_modulator_stop (bool on)
{
  cached_rig_state_.online (true); // we want the rig online
  if (cached_rig_state_.tx_audio())
  {
    cached_rig_state_.tx_audio (false);
    cached_rig_state_.quick (on);
//    printf("%s(%0.1f) Configuration #:%d modulator_stop: quick=%d\n",QDateTime::currentDateTimeUtc().toString("hh:mm:ss.zzz").toStdString().c_str(),transceiver_command_number_+1,on);
    send_transceiver ();
  }
//  else printf("%s(%0.1f) Configuration modulator_stop: WAS NOT RUNNING\n",QDateTime::currentDateTimeUtc().toString("hh:mm:ss.zzz").toStdString().c_str());
}

void Configuration::impl::sync_transceiver (bool /*force_signal*/)
{
  // pass this on as cache must be ignored
  // Q_EMIT sync (force_signal);
}

void Configuration::impl::handle_transceiver_tciframeswritten (qint64 count)
{
  Q_EMIT self_->transceiver_TCIframesWritten (count);
}

void Configuration::impl::handle_transceiver_tci_mod_active (bool on)
{
  Q_EMIT self_->transceiver_TCImodActive (on);
}

void Configuration::impl::handle_leavingSettings ()
{
  Q_EMIT self_->leavingSettings (true);
}

void Configuration::impl::handle_transceiver_update (TransceiverState const& state,
                                                     unsigned sequence_number)
{
  // IC8TEM-Claude (22/12, voce 522, log di IW2DNI del 19/12): non a ogni lettura di potenza, ROS e ALC
  if (rig_state_log_.worthALine (state, sequence_number, cached_rig_state_.ptt () || cached_rig_state_.tune ()))
    LOG_TRACE ("#: " << sequence_number << ' ' << state);
  auto const tx_meters = rig_state_log_.finishedTx ();
  if (!tx_meters.isEmpty ()) LOG_TRACE (tx_meters.toStdString ());

  // only follow rig on some information, ignore other stuff
  cached_rig_state_.online (state.online ());
  if(!is_tci_) cached_rig_state_.mode (state.mode ());  //was not present in jtdx

  if (state.online ())
    {
      cat_open_finished (true);   // voce 556: solo la prima volta dopo un'apertura
      if (!rig_ranges_fixed_) rig_tuning_ranges_ = state.tuning_ranges ();
      rig_ranges_known_ = true;
      ui_->test_PTT_push_button->setChecked (
        tx_inhibit_active_ ? cached_rig_state_.ptt () : state.ptt ());

      // IC8TEM-Claude (18/12, voce 491): la «None» del solo ascolto risponde sempre: niente verde, il pulsante resta
      // rosso con «Radio gia' in uso» (on_test_CAT_push_button_clicked) e il Test PTT resta spento
      if (isVisible () && !nbm::rigshare::testCatGreen (true, rig_opened_listen_only_))
        {
          ui_->test_CAT_push_button->setStyleSheet ("QPushButton {background-color: red;}");
          ui_->test_PTT_push_button->setEnabled (false);
        }
      else if (isVisible ())
        {
          ui_->test_CAT_push_button->setStyleSheet ("QPushButton {background-color: green;}");

          auto const& rig = ui_->rig_combo_box->currentText ();
          auto ptt_method = static_cast<TransceiverFactory::PTTMethod> (ui_->PTT_method_button_group->checkedId ());
          auto CAT_PTT_enabled = transceiver_factory_.has_CAT_PTT (rig);
          ui_->test_PTT_push_button->setEnabled ((TransceiverFactory::PTT_method_CAT == ptt_method && CAT_PTT_enabled)
                                                 || TransceiverFactory::PTT_method_DTR == ptt_method
                                                 || TransceiverFactory::PTT_method_RTS == ptt_method);
        }
    }
  else
    {
      if (is_tci_) {
      	if (sequence_number == transceiver_command_number_)  close_rig (); 
      }
      else close_rig();
    }

  // pass on to clients if current command is processed
  if (sequence_number == transceiver_command_number_)
    {
      // IC8TEM-Claude (22/12, voce 579): non cached_rig_state_.online (), che ogni comando mette vero anche se la radio
      // non ha mai risposto. Il TCI puo' dirsi in linea a meta' apertura (voce 556): si aspetta la fine. Senza frequenza
      // (rigctld con la radio spenta risponde 0 Hz) non vale
      nbm::cat::OpenTiming::Step step;
      qint64 elapsed;
      if (rig_active_ && state.online () && state.frequency ()
          && !nbm::cat::openTiming ().progress (&step, &elapsed)) rig_answered_ = true;
      TransceiverState reported_state {state};
      // take off calibration & offset
      reported_state.frequency (frequency_adapter_.decode (RigFrequency::Path::Rx, reported_state.frequency ()));

      if (reported_state.tx_frequency ())
        {
          // take off calibration & offset
          reported_state.tx_frequency (frequency_adapter_.decode (RigFrequency::Path::Tx, reported_state.tx_frequency ()));
        }

      auto const generation = frequency_adapter_.generation ();
      auto const activity_before = frequency_change_activity ();
      Q_EMIT self_->transceiver_update (reported_state);
      if (generation == frequency_adapter_.generation ())
        {
          auto const activity_after = frequency_change_activity ();
          if (activity_before.rigPtt != activity_after.rigPtt || activity_before.rigTune != activity_after.rigTune)
            frequency_adapter_.resume_deferred ();
          dispatch_frequencies ();
        }
      if (rig_answered_) finish_test_ptt_preparation ();   // voce 591: modo confermato prima della frequenza
      // IC8TEM-Claude (22/12, voce 515): modo ceduto solo perche' la radio si era chiusa per un guasto, una volta sola
      if (rig_answered_ && generation == frequency_adapter_.generation () && radio_mode_policy_.restore_after_reopen ())
        {
          if (prepare_radio_mode ())
            LOG_INFO ("Modo della radio: ceduto solo per la chiusura della radio, lo richiedo dopo la riapertura (voce 515)");
        }
    }
}

void Configuration::impl::cat_watch_tick ()
{
  if (cat_auto_detect_running_) return;   // la ricerca delle impostazioni CAT tiene il thread occupato apposta
  qint64 const now = cat_watch_clock_.elapsed ();
  switch (cat_watch_.tick (now, rig_active_))
    {
    case nbm::cat::ThreadWatch::Tick::SendPing:
      // il ritorno passa dalla coda della finestra: se impl sparisce prima, Qt toglie l'evento con lui
      QMetaObject::invokeMethod (cat_ping_marker_, [this] {
          QMetaObject::invokeMethod (this, [this] {
              qint64 const back = cat_watch_clock_.elapsed ();
              if (cat_watch_.pong (back))
                {
                  LOG_WARN ("CAT: il thread della radio risponde di nuovo (era fermo da " << cat_watch_.lastDelayMs () / 1000 << " s)");
                  Q_EMIT self_->cat_thread_stuck_changed (false, cat_watch_.lastDelayMs ());
                }
              nbm::guiwatch::setCatStuck (false);   // voce 487
            }, Qt::QueuedConnection);
        }, Qt::QueuedConnection);
      break;
    case nbm::cat::ThreadWatch::Tick::Stuck:
      LOG_ERROR ("CAT: il thread della radio non risponde da " << cat_watch_.waitingMs (now) / 1000
                 << " s (chiamata ferma in Hamlib o nel driver della porta " << rig_params_.serial_port.toStdString ()
                 << "): i comandi, cambi di banda compresi, restano in coda finche' non si sblocca");
      Q_EMIT self_->cat_thread_stuck_changed (true, cat_watch_.waitingMs (now));
      nbm::guiwatch::setCatStuck (true);   // voce 487
      break;
    case nbm::cat::ThreadWatch::Tick::Nothing:
      break;
    }
}

// IC8TEM-Claude (17/12, voce 485, revisione): CAT chiuso senza riaprirlo (spegnimento a mano, Annulla senza radio):
// la porta e' libera, il blocco si lascia a un'altra copia (non in close_rig, che gira anche dentro open_rig)
void Configuration::impl::rig_share_release (char const * why)
{
  if (!rig_share_lock_) return;
  LOG_INFO ("Radio: lascio il blocco di \"" << rig_share_.held ().toStdString () << "\" (" << why << ")");
  rig_share_lock_.reset ();
  rig_share_.released ();
}

bool Configuration::rig_listen_only () const
{
  return m_->rig_listen_only_;
}

// IC8TEM-Claude (17/12, voce 485, decisione di IC8TEM via sessione generale: con due NBMODES aperti sulla stessa radio
// il secondo «Avvisa e parte senza CAT», riceve solo l'audio, non comanda la radio e non trasmette; IC8TEM: «Stanotte,
// anche se si ritarda»). Prima di creare la radio: se la sua porta COM (o host:porta#RX del TCI) e' gia' presa da un
// altro NBMODES vivo, per tutta la sessione si crea la radio «None» con PTT VOX, solo qui: rig_params_ e il .ini non
// cambiano. La TX la ferma MainWindow (rig_listen_only). Vero se la radio e' in solo ascolto.
// IC8TEM-Claude (18/12, voce 491): Impostazioni chiuse (OK o Annulla) con il ritorno dal solo ascolto in sospeso: la TX
// torna se la radio rimasta aperta e' quella confermata e questa e' nostra o senza porta da bloccare
void Configuration::impl::rig_share_settle_pending (TransceiverFactory::ParameterPack const& committed, char const * how)
{
  if (!rig_listen_off_pending_) return;
  rig_listen_off_pending_ = false;
  if (nbm::rigshare::okReleasesListenOnly (true, rig_share_.before (rig_share_key (committed)))
      && !rig_opened_listen_only_ && rig_listen_only_)
    {
      LOG_INFO ("Radio: \"" << committed.rig_name.toStdString () << "\" confermata (" << how << "), la TX torna possibile");
      rig_listen_only_ = false;
      Q_EMIT self_->rig_listen_only_changed (false, committed.rig_name, QString {}, false);
    }
  else
    LOG_INFO ("Radio: Impostazioni chiuse (" << how << ") con la radio di un altro NBMODES, resta il solo ascolto");
}

QString Configuration::impl::rig_share_key (TransceiverFactory::ParameterPack const& data) const
{
  auto const port_type = transceiver_factory_.CAT_port_type (data.rig_name);
  return nbm::rigshare::key (data.rig_name, TransceiverFactory::Capabilities::tci == port_type, data.tci_port,
                             TransceiverFactory::Capabilities::serial == port_type, data.serial_port);
}

bool Configuration::impl::rig_share_apply (TransceiverFactory::ParameterPack& data)
{
  using Step = nbm::rigshare::Session::Step;
  auto const port_type = transceiver_factory_.CAT_port_type (data.rig_name);
  bool const tci = TransceiverFactory::Capabilities::tci == port_type;
  auto const key = rig_share_key (data);
  QString const where = tci ? data.tci_port : data.serial_port;
  QString const rigName = data.rig_name;
  auto step = rig_share_.before (key);
  if (step != Step::Keep)
    {
      // radio senza porta da bloccare, o cambiata: quella di prima si lascia agli altri
      if (rig_share_lock_)
        {
          LOG_INFO ("Radio: lascio il blocco di \"" << rig_share_.held ().toStdString () << "\"");
          rig_share_lock_.reset ();
          rig_share_.released ();
        }
    }
  if (step == Step::TryLock)
    {
      auto const path = QDir {QStandardPaths::writableLocation (QStandardPaths::TempLocation)}
        .absoluteFilePath (nbm::rigshare::lockFileName (key));
      auto lock = std::make_unique<QLockFile> (path);
      lock->setStaleLockTime (0);   // come il blocco dell'istanza: gli orfani (processo morto) li toglie QLockFile
      // di un altro NBMODES solo se il blocco si legge (PID vivo: gli orfani li ha gia' tolti tryLock); un file
      // illeggibile (rovinato) non si sa di chi sia: generale, «se non si riesce a leggere o scrivere il blocco,
      // l'avvio resta normale e lo scrivi nel registro»
      qint64 pid {0};
      QString app;
      auto const result = nbm::rigshare::take (*lock, path, &pid, &app);
      step = rig_share_.after (key, result);
      if (step == Step::Keep)
        {
          rig_share_lock_ = std::move (lock);
          // IC8TEM-Claude (22/12, voce 652): a chiusura mai finita NBMODES esce lo stesso, e questo blocco lo lascia prima
          nbm::closing::guard ().release ("radio", [this] {if (rig_share_lock_) rig_share_lock_->unlock ();});
          LOG_INFO ("Radio: \"" << data.rig_name.toStdString () << "\" su " << where.toStdString ()
                    << " comandata da questa copia di NBMODES (blocco " << key.toStdString () << ")");
        }
      else if (step == Step::Free)
        {
          // cartella non scrivibile, file illeggibile: non si sa niente degli altri, si apre la radio come prima
          LOG_WARN ("Radio: blocco " << path.toStdString () << (lock->error () == QLockFile::LockFailedError
                                                               ? " presente ma illeggibile" : " non creato")
                    << " (errore " << int (lock->error ()) << "): la radio si apre come sempre, senza controllo delle"
                    " altre copie");
        }
      else
        {
          LOG_WARN ("Radio: \"" << data.rig_name.toStdString () << "\" su " << where.toStdString ()
                    << " e' gia' comandata da un altro NBMODES (" << app.toStdString () << ", PID " << pid
                    << "): questa copia parte senza CAT per tutta la sessione, riceve solo l'audio e non trasmette;"
                    " le impostazioni non cambiano");
        }
    }
  bool const listen = step == Step::ListenOnly;
  if (listen)
    {
      data.rig_name = TransceiverFactory::basic_transceiver_name_;   // «None»: nessuna porta aperta
      data.ptt_type = TransceiverFactory::PTT_method_VOX;            // nessuna porta per il PTT (e la TX e' ferma)
      data.split_mode = TransceiverFactory::split_mode_none;
      data.ptt_port.clear ();                                       // nessuna porta COM per RTS/DTR
      data.force_dtr = data.force_rts = false;
    }
  rig_opened_listen_only_ = listen;
  // IC8TEM-Claude (18/12, voce 491): con le Impostazioni aperte (Test CAT su un'altra porta) il solo ascolto resta
  // fino all'OK (accept); Annulla riapre la radio di prima (reject)
  auto const shown = nbm::rigshare::afterOpen (rig_listen_only_, listen, isVisible ());
  if (shown.pendingOff && !rig_listen_off_pending_)
    LOG_INFO ("Radio: \"" << rigName.toStdString () << "\" su " << where.toStdString ()
              << " libera, ma la TX resta ferma fino all'OK delle Impostazioni");
  rig_listen_off_pending_ = shown.pendingOff;
  if (shown.listenOnly != rig_listen_only_)
    {
      rig_listen_only_ = shown.listenOnly;
      Q_EMIT self_->rig_listen_only_changed (shown.listenOnly, rigName, where, tci);
    }
  return listen;
}

bool Configuration::cat_thread_stuck () const
{
  return m_->cat_watch_.stuck ();
}

// IC8TEM-Claude (18/12, voce 499): vedi Configuration.hpp e widgets/NbmCatPortWatch.hpp
QString Configuration::cat_serial_port () const
{
  if (m_->rig_listen_only_ || m_->is_tci_) return {};   // voce 485: la copia in solo ascolto non si riconnette mai
  if (TransceiverFactory::Capabilities::serial != m_->transceiver_factory_.CAT_port_type (m_->rig_params_.rig_name))
    return {};
  return m_->rig_params_.serial_port;
}

void Configuration::cat_port_lost (QString const& reason)
{
  if (!m_->rig_active_) return;
  m_->handle_transceiver_failure (reason);
}

void Configuration::impl::handle_transceiver_failure (QString const& reason)
{
  LOG_ERROR ("handle_transceiver_failure: " << summarize_transceiver_failure (reason));
  cat_open_finished (false);   // voce 556: niente se la radio era gia' in linea
  close_rig (true);
  ui_->test_PTT_push_button->setChecked (false);

  if (isVisible ())
    {
      // IC8TEM-Claude (22/12, voce 651): a Impostazioni aperte la finestra principale non sa del guasto (qui sotto): Abilita
      // TX, Tune e Multi Answer restavano accesi dietro il messaggio, e la TX ripartiva da sola appena la radio rispondeva
      Q_EMIT self_->rig_fault_message (true);
      MessageBox::critical_message (this, tr ("Rig failure"), reason);
      Q_EMIT self_->rig_fault_message (false);
    }
  else
    {
      // pass on if our dialog isn't active
      Q_EMIT self_->transceiver_failure (reason);
    }
}

void Configuration::impl::close_rig (bool failed)
{
  nbm::guiwatch::setTxRequested (false);   // IC8TEM-Claude (17/12, voce 487, revisione): radio chiusa, niente PTT chiesto
  auto const tx_meters = rig_state_log_.closed ();   // voce 522 (revisione): radio caduta in TX
  if (!tx_meters.isEmpty ()) LOG_TRACE (tx_meters.toStdString ());
  set_test_ptt_state (TestPttState::Idle);
  frequency_adapter_.new_connection ();
  deferred_frequency_retry_scheduled_ = false;
  if (!rig_ranges_fixed_) rig_tuning_ranges_.clear ();
  rig_ranges_known_ = false;
  ui_->test_PTT_push_button->setEnabled (false);

  // revert to no rig configured
  if (rig_active_)
    {
      rig_active_ = false;
      Q_EMIT self_->transceiver_closing (failed);
      ui_->test_CAT_push_button->setStyleSheet ("QPushButton {background-color: red;}");
      LOG_TRACE ("emitting stop_transceiver");
      Q_EMIT stop_transceiver ();
      if (is_tci_) QThread::msleep (100);
      for (auto const& connection: rig_connections_)
        {
          disconnect (connection);
        }
      rig_connections_.clear ();
      Q_EMIT self_->transceiver_rf_power_level (false, 0);   // NBMODES (voce 47): cursore Potenza nascosto
    }
  mark_rig_offline ();
  radio_mode_policy_.closing (failed);   // voce 515
  // Frequency owners must record an interrupted request before mode yield cancels it.
  if (radio_mode_policy_.state () == RadioModePolicy::State::Preparing)
    handle_mode_status ({Transceiver::UNK, Transceiver::ModeStatusKind::Unavailable}, transceiver_command_number_);
  observed_rx_frequency_ = 0;
  reread_rx_frequency_ = false;
  ++tx_inhibit_generation_;
  tx_inhibit_active_ = false;
  if (tx_inhibit_status_forwarded_)
    {
      Q_EMIT self_->tx_inhibit_status_changed (false, false, {}, 0, 0, 0, 0);
      tx_inhibit_status_forwarded_ = false;
    }
}

// find the audio device that matches the specified name, also
// populate into the selection combo box with any devices we find in
// the search
QAudioDeviceInfo Configuration::impl::find_audio_device (QAudio::Mode mode, QComboBox * combo_box
                                                         , QString const& device_name)
{
  using std::copy;
  using std::back_inserter;

  if (device_name.size ())
    {
      Q_EMIT self_->enumerating_audio_devices ();
      auto const& devices = QAudioDeviceInfo::availableDevices (mode);
      Q_FOREACH (auto const& p, devices)
        {
          // qDebug () << "Configuration::impl::find_audio_device: input:" << (QAudio::AudioInput == mode) << "name:" << p.deviceName () << "preferred format:" << p.preferredFormat () << "endians:" << p.supportedByteOrders () << "codecs:" << p.supportedCodecs () << "channels:" << p.supportedChannelCounts () << "rates:" << p.supportedSampleRates () << "sizes:" << p.supportedSampleSizes () << "types:" << p.supportedSampleTypes ();
          if (p.deviceName () == device_name)
            {
              // convert supported channel counts into something we can store in the item model
              QList<QVariant> channel_counts;
              auto scc = p.supportedChannelCounts ();
              copy (scc.cbegin (), scc.cend (), back_inserter (channel_counts));
              combo_box->insertItem (0, device_name, QVariant::fromValue (audio_info_type {p, channel_counts}));
              combo_box->setCurrentIndex (0);
              return p;
            }
        }
      // insert a place holder for the not found device
      if(!tci_for (mode)) add_missing_card (combo_box, device_name);
      else {
          combo_box->insertItem (0, "TCI audio", QVariant::fromValue (audio_info_type {}));
      }
      combo_box->setCurrentIndex (0);
    }
  return {};
}

// IC8TEM-Claude (22/12, voce 593): la voce di una scheda scelta che adesso non c'e'. Il testo e' tradotto: il nome sta nei dati
void Configuration::impl::add_missing_card (QComboBox * combo_box, QString const& device_name)
{
  combo_box->insertItem (0, device_name + " (" + tr ("Not found", "audio device missing") + ")", QVariant::fromValue (audio_info_type {}));
  combo_box->setItemData (0, device_name, nbm_missing_card_role);
}

// IC8TEM-Claude (22/12, voce 593): la scheda salvata, assente quando NBMODES si e' aperto, adesso c'e'. Nella tendina delle
// Impostazioni c'era «NOME (Not found)» senza scheda dietro: rimasta li', il primo OK l'avrebbe tolta di nuovo. A finestra
// aperta non si tocca niente: decide l'operatore, e chi chiama riprova
bool Configuration::impl::audio_appeared (QAudioDeviceInfo const& device, QAudio::Mode mode)
{
  bool const input = QAudio::AudioInput == mode;
  auto& current = input ? audio_input_device_ : audio_output_device_;
  if (device.isNull () || !current.isNull () || tci_for (mode) || isVisible ()) return false;
  current = device;
  (input ? next_audio_input_device_ : next_audio_output_device_) = device;
  auto * combo_box = input ? ui_->sound_input_combo_box : ui_->sound_output_combo_box;
  auto * channel_combo_box = input ? ui_->sound_input_channel_combo_box : ui_->sound_output_channel_combo_box;
  auto const at = combo_box->currentIndex ();
  if (at >= 0 && combo_box->itemData (at).value<audio_info_type> ().first.isNull ()) combo_box->removeItem (at);
  QList<QVariant> channel_counts;
  for (auto n : device.supportedChannelCounts ()) channel_counts << n;
  combo_box->insertItem (0, device.deviceName (), QVariant::fromValue (audio_info_type {device, channel_counts}));
  combo_box->setCurrentIndex (0);
  update_audio_channels (combo_box, 0, channel_combo_box, !input);
  channel_combo_box->setCurrentIndex (input ? audio_input_channel_ : audio_output_channel_);
  return true;
}

// load the available audio devices into the selection combo box
void Configuration::impl::load_audio_devices(QAudio::Mode mode, QComboBox * combo_box, QAudioDeviceInfo * device)
{
  using std::copy;
  using std::back_inserter;

  QString selected_device_name = combo_box->currentText(); // Get the currently selected item text
  QString const missing_card = combo_box->currentData (nbm_missing_card_role).toString ();   // voce 593, in fondo
  QVariant const selected_data = combo_box->currentData ();
  combo_box->clear();

  Q_EMIT self_->enumerating_audio_devices();

  // NBMODES: TCI audio replaces the device list only for the direction that uses it.
  if (tci_for (mode)) {
    QList<QVariant> channel_counts;
    QList<int> scc({1});
    copy (scc.cbegin (), scc.cend (), back_inserter (channel_counts));
    combo_box->addItem ("TCI audio", channel_counts);
      return;
  }
  auto const devices = QAudioDeviceInfo::availableDevices (mode);
  if (sortAlphabetically_) {
    int current_index = -1;
    // Use a vector to store device names and associated audio_info_type
    std::vector<std::pair<QString, audio_info_type>> device_items;

    Q_FOREACH(auto const& p, devices) {
      // IC8TEM-Claude (16/12, voce 449, IW1ACL): prima il filtro sul nome (non apre il dispositivo), poi il formato:
      // con ALSA supportedCodecs() apre ogni dispositivo, inutile farlo per quelli che si nascondono comunque
      if (nbm::audiolist::hiddenByCardFilter (p.deviceName (), hideCARD_, kNbmAlsaCardFilter)) {
          continue; // skip ALSA devices on Linux -- we never use them
      }
      // Check if the device supports the "audio/pcm" codec
      if (!p.supportedCodecs().contains("audio/pcm")) {
          continue; // Skip devices that do not support "audio/pcm"
      }
      // Convert supported channel counts into something we can store in the item model
      QList<QVariant> channel_counts;
      auto scc = p.supportedChannelCounts();
      copy(scc.cbegin(), scc.cend(), back_inserter(channel_counts));

      audio_info_type info = qMakePair(p, channel_counts);
      device_items.emplace_back(p.deviceName(), info);
    }
    // Sort the device items by device name
      std::sort(device_items.begin(), device_items.end(), [](const std::pair<QString, audio_info_type>& a, const std::pair<QString, audio_info_type>& b) {
          return a.first.toLower() < b.first.toLower();
      });
    // Add the sorted items back to the combo box
    for (int i = 0; i < static_cast<int>(device_items.size()); ++i)
    {
      const auto& item = device_items[i];
      combo_box->addItem(item.first, QVariant::fromValue(item.second));
      // Match the device name with the currently selected combo box item
      if (device->deviceName() == item.first) {
        current_index = i;
        combo_box->setCurrentIndex(current_index);
      }
    }
  } else {
    int current_index = -1;
    Q_FOREACH (auto const& p, devices) {
      // qDebug () << "Configuration::impl::load_audio_devices: input:" << (QAudio::AudioInput == mode) << "name:" << p.deviceName () << "preferred format:" << p.preferredFormat () << "endians:" << p.supportedByteOrders () << "codecs:" << p.supportedCodecs () << "channels:" << p.supportedChannelCounts () << "rates:" << p.supportedSampleRates () << "sizes:" << p.supportedSampleSizes () << "types:" << p.supportedSampleTypes ();

      // convert supported channel counts into something we can store in the item model
      QList<QVariant> channel_counts;
      auto scc = p.supportedChannelCounts ();
      copy (scc.cbegin (), scc.cend (), back_inserter (channel_counts));

      combo_box->addItem (p.deviceName (), QVariant::fromValue (audio_info_type {p, channel_counts}));
      if (p == *device) {
          current_index = combo_box->count () - 1;
      }
    }
    combo_box->setCurrentIndex (current_index);
  }
  // IC8TEM-Claude (22/12, voce 593): scheda scelta assente, dall'avvio o sparita dopo (radio spenta): resta la sua voce «NOME
  // (Not found)», scelta. Aprendo la tendina ordinata si passava da soli alla prima dell'elenco, e l'OK dopo la salvava al
  // posto della sua
  if (device->isNull () || combo_box->findText (device->deviceName ()) < 0)
    {
      QString const keep = missing_card.isEmpty () ? selected_device_name : missing_card;   // quella che si vedeva
      int at = keep.isEmpty () ? -1 : combo_box->findText (keep);
      if (at < 0 && (!missing_card.isEmpty () || (!device->isNull () && keep == device->deviceName ())))
        {
          bool present = false;
          for (auto const& p : devices) present = present || p.deviceName () == keep;
          // presente ma fuori dall'elenco (su Linux una scheda occupata, magari da NBMODES, o nascosta dal filtro): voce di prima
          if (present && missing_card.isEmpty ()) combo_box->insertItem (0, keep, selected_data);
          else add_missing_card (combo_box, keep);
          at = 0;
        }
      if (at >= 0) combo_box->setCurrentIndex (at);
    }
  // IC8TEM-Claude (16/12, voce 449, IW1ACL): il popup accorcia i nomi lunghi, il fumetto della voce li mostra interi
  nbm::audiolist::setFullNameTooltips (combo_box);
}


// IC8TEM-Claude (11/12, voce 280, IC8TEM: «Sì, procedi»): la riga delle schede DAX. L'elenco delle schede
// si legge (una volta per apertura o «Aggiorna») solo con una radio Flex e le DAX non ancora scelte.
void Configuration::impl::nbm_update_flex_dax ()
{
  if (!flex_dax_label_ || !isVisible ()) return;
  auto const rig = ui_->rig_combo_box->currentText ();
  auto const in = ui_->sound_input_combo_box->currentText ();
  auto const out = ui_->sound_output_combo_box->currentText ();
  if (!flex_dax_listed_ && nbm::flex::needsDeviceLists (rig, in, out))
    {
      Q_EMIT self_->enumerating_audio_devices ();
      auto const names = [] (QAudio::Mode mode) {
        QStringList list;
        for (auto const& device : QAudioDeviceInfo::availableDevices (mode)) list << device.deviceName ();
        return list;
      };
      flex_dax_inputs_ = names (QAudio::AudioInput);
      flex_dax_outputs_ = names (QAudio::AudioOutput);
      flex_dax_listed_ = true;
    }
  flex_dax_advice_ = nbm::flex::advise (rig, in, out, flex_dax_inputs_, flex_dax_outputs_);
  auto const text = nbm::flex::adviceText (flex_dax_advice_);
  flex_dax_label_->setText (text);
  flex_dax_label_->setVisible (!text.isEmpty ());
  flex_dax_button_->setVisible (nbm::flex::Advice::Propose == flex_dax_advice_.kind);
}

// «Usa le DAX»: cambia solo le tendine del dialogo; si salva con OK, Annulla scarta
void Configuration::impl::nbm_use_flex_dax ()
{
  auto const advice = flex_dax_advice_;   // cambiare tendina ricalcola flex_dax_advice_
  flex_dax_applied_ = true;
  if (!advice.rx.isEmpty ())
    {
      next_audio_input_device_ = find_audio_device (QAudio::AudioInput, ui_->sound_input_combo_box, advice.rx);
      update_audio_channels (ui_->sound_input_combo_box, ui_->sound_input_combo_box->currentIndex (), ui_->sound_input_channel_combo_box, false);
      ui_->sound_input_channel_combo_box->setCurrentIndex (AudioDevice::Mono);
    }
  if (!advice.tx.isEmpty ())
    {
      next_audio_output_device_ = find_audio_device (QAudio::AudioOutput, ui_->sound_output_combo_box, advice.tx);
      update_audio_channels (ui_->sound_output_combo_box, ui_->sound_output_combo_box->currentIndex (), ui_->sound_output_channel_combo_box, true);
      ui_->sound_output_channel_combo_box->setCurrentIndex (AudioDevice::Mono);
    }
  nbm_update_flex_dax ();
}

// load the available network interfaces into the selection combo box
void Configuration::impl::load_network_interfaces (CheckableItemComboBox * combo_box, QStringList current)
{
  combo_box->clear ();
  for (auto const& net_if : QNetworkInterface::allInterfaces ())
    {
      auto flags = QNetworkInterface::IsUp | QNetworkInterface::CanMulticast;
      if ((net_if.flags () & flags) == flags)
        {
          bool check_it = current.contains (net_if.name ());
          if (net_if.flags () & QNetworkInterface::IsLoopBack)
            {
              loopback_interface_name_ = net_if.name ();
              if (!current.size ())
                {
                  check_it = true;
                }
            }
          auto item = combo_box->addCheckItem (net_if.humanReadableName ()
                                               , net_if.name ()
                                               , check_it ? Qt::Checked : Qt::Unchecked);
          auto tip = QString {"name(index): %1(%2) - %3"}.arg (net_if.name ()).arg (net_if.index ())
                       .arg (net_if.flags () & QNetworkInterface::IsUp ? "Up" : "Down");
          auto hw_addr = net_if.hardwareAddress ();
          if (hw_addr.size ())
            {
              tip += QString {"\nhw: %1"}.arg (net_if.hardwareAddress ());
            }
          auto aes = net_if.addressEntries ();
          if (aes.size ())
            {
              tip += "\naddresses:";
              for (auto const& ae : aes)
                {
                  tip += QString {"\n  ip: %1/%2"}.arg (ae.ip ().toString ()).arg (ae.prefixLength ());
                }
            }
          item->setToolTip (tip);
        }
    }
}

// get the select network interfaces from the selection combo box
void Configuration::impl::validate_network_interfaces (QString const& /*text*/)
{
  auto model = static_cast<QStandardItemModel *> (ui_->udp_interfaces_combo_box->model ());
  bool has_checked {false};
  int loopback_row {-1};
  for (int row = 0; row < model->rowCount (); ++row)
    {
      if (model->item (row)->data ().toString () == loopback_interface_name_)
        {
          loopback_row = row;
        }
      else if (Qt::Checked == model->item (row)->checkState ())
        {
          has_checked = true;
        }
    }
  if (loopback_row >= 0)
    {
      if (!has_checked)
        {
          model->item (loopback_row)->setCheckState (Qt::Checked);
        }
      model->item (loopback_row)->setEnabled (has_checked);
    }
}

// get the select network interfaces from the selection combo box
QStringList Configuration::impl::get_selected_network_interfaces (CheckableItemComboBox * combo_box)
{
  QStringList interfaces;
  auto model = static_cast<QStandardItemModel *> (combo_box->model ());
  for (int row = 0; row < model->rowCount (); ++row)
    {
      if (Qt::Checked == model->item (row)->checkState ())
        {
          interfaces << model->item (row)->data ().toString ();
        }
    }
  return interfaces;
}

// enable only the channels that are supported by the selected audio device
void Configuration::impl::update_audio_channels (QComboBox const * source_combo_box, int index, QComboBox * combo_box, bool allow_both)
{
  // disable all items
  for (int i (0); i < combo_box->count (); ++i)
    {
      combo_box->setItemData (i, combo_box_item_disabled, Qt::UserRole - 1);
    }

  Q_FOREACH (QVariant const& v
             , (source_combo_box->itemData (index).value<audio_info_type> ().second))
    {
      // enable valid options
      int n {v.toInt ()};
      if (2 == n)
        {
          combo_box->setItemData (AudioDevice::Left, combo_box_item_enabled, Qt::UserRole - 1);
          combo_box->setItemData (AudioDevice::Right, combo_box_item_enabled, Qt::UserRole - 1);
          if (allow_both)
            {
              combo_box->setItemData (AudioDevice::Both, combo_box_item_enabled, Qt::UserRole - 1);
            }
        }
      else if (1 == n)
        {
          combo_box->setItemData (AudioDevice::Mono, combo_box_item_enabled, Qt::UserRole - 1);
        }
    }
}

void Configuration::impl::find_tab (QWidget * target)
{
  for (auto * parent = target->parentWidget (); parent; parent = parent->parentWidget ())
    {
      auto index = ui_->configuration_tabs->indexOf (parent);
      if (index != -1)
        {
          ui_->configuration_tabs->setCurrentIndex (index);
          nbm::showInnerTabs (target, ui_->configuration_tabs);   // voce 855
          break;
        }
    }
  target->setFocus ();
}

// load all the supported rig names into the selection combo box
void Configuration::impl::enumerate_rigs ()
{
  ui_->rig_combo_box->clear ();

  auto rigs = transceiver_factory_.supported_transceivers ();

  for (auto r = rigs.cbegin (); r != rigs.cend (); ++r)
    {
      if ("None" == r.key ())
        {
          // put None first
          ui_->rig_combo_box->insertItem (0, r.key (), r.value ().model_number_);
        }
      else
        {
          int i;
          for(i=1;i<ui_->rig_combo_box->count() && (r.key().toLower() > ui_->rig_combo_box->itemText(i).toLower());++i);
          if (i < ui_->rig_combo_box->count())  ui_->rig_combo_box->insertItem (i, r.key (), r.value ().model_number_);
          else ui_->rig_combo_box->addItem (r.key (), r.value ().model_number_);
        }
    }

  // IC8TEM-Claude (11/12, voce 41): il motore accanto al nome (testo, suggerimento e delegato)
  if (!dynamic_cast<NbmRigEngineDelegate *> (ui_->rig_combo_box->itemDelegate ()))
    ui_->rig_combo_box->setItemDelegate (new NbmRigEngineDelegate {ui_->rig_combo_box});
  for (int i = 0; i < ui_->rig_combo_box->count (); ++i)
    {
      auto const engine = nbm_rig_engine_text (nbm::rigs::engineOf (ui_->rig_combo_box->itemText (i)));
      ui_->rig_combo_box->setItemData (i, engine, nbm_rig_engine_role);
      if (!engine.isEmpty ()) ui_->rig_combo_box->setItemData (i, tr ("Engine: %1").arg (engine), Qt::ToolTipRole);
    }
  {
    // la tendina aperta abbastanza larga per il nome piu' lungo e il suo motore
    QFontMetrics const fm {ui_->rig_combo_box->view ()->font ()};
    int widest {0};
    for (int i = 0; i < ui_->rig_combo_box->count (); ++i)
      widest = std::max (widest, fm.horizontalAdvance (ui_->rig_combo_box->itemText (i))
                         + fm.horizontalAdvance (ui_->rig_combo_box->itemData (i, nbm_rig_engine_role).toString ()));
    ui_->rig_combo_box->view ()->setMinimumWidth (widest + 60);
  }

  ui_->rig_combo_box->setCurrentText (rig_params_.rig_name);
}

// IC8TEM-Claude (4/12, impostazioni e decodifiche): lettura unica delle porte (filtrate e ordinate),
// rifatta a ogni apertura delle Impostazioni; le caselle si riempiono da qui
void Configuration::impl::refresh_serial_ports ()
{
    // Retrieve available ports and filter out ones with "NULL"
    QList<QSerialPortInfo> ports;
    foreach (const QSerialPortInfo &p, QSerialPortInfo::availablePorts())
    {
        if (!p.portName().contains("NULL")) // virtual serial port pairs
        {
            ports.append(p);
        }
    }

    std::sort(ports.begin(), ports.end(), [](const QSerialPortInfo& a, const QSerialPortInfo& b) {
        return serial_port_name_less(a.portName(), b.portName());
    });
    serial_ports_ = ports;
    serial_ports_known_ = true;
}

void Configuration::impl::fill_port_combo_box(QComboBox* cb)
{
    auto current_text = cb->currentText();
    cb->clear();

    if (!serial_ports_known_) refresh_serial_ports ();
    auto const ports = serial_ports_;

    // Add sorted ports to the combo box
    for (const auto& p : ports)
    {
        // Remove possibly confusing Windows device path (OK because it gets added back by Hamlib)
        cb->addItem(p.systemLocation().remove(QRegularExpression{R"(^\\\\\.\\)"}));

        auto tip = QString{"%1 %2 %3"}.arg(p.manufacturer()).arg(p.serialNumber()).arg(p.description()).trimmed();
        if (tip.size())
        {
            cb->setItemData(cb->count() - 1, tip, Qt::ToolTipRole);
        }
    }

    cb->setEditText(current_text);
}

ENUM_QDATASTREAM_OPS_IMPL (Configuration, DataMode);
ENUM_QDATASTREAM_OPS_IMPL (Configuration, Type2MsgGen);

ENUM_CONVERSION_OPS_IMPL (Configuration, DataMode);
ENUM_CONVERSION_OPS_IMPL (Configuration, Type2MsgGen);

// NBMODES-IC8TEM: aggiornamento quotidiano del CSV degli utenti LoTW
bool Configuration::refresh_lotw_if_stale (int hours)
{
  QFileInfo fi {m_->writeable_data_dir_.absoluteFilePath ("lotw-user-activity.csv")};
  if (fi.exists () && fi.lastModified ().secsTo (QDateTime::currentDateTime ()) < qint64 (hours) * 3600) return false;
  m_->lotw_users_.load (m_->ui_->LotW_CSV_URL_line_edit->text (), true, true);
  return true;
}

// NBMODES (C5) -----------------------------------------------------------------------
void Configuration::impl::nbm_stash_group ()
{
  if (editing_group_.isEmpty ())
    next_general_items_ = next_decode_highlighing_model_.items ();
  else if (next_group_items_.contains (editing_group_))
    next_group_items_[editing_group_] = next_decode_highlighing_model_.items ();
}

void Configuration::impl::nbm_load_group (QString const& group)
{
  editing_group_ = group;
  bool const own = !group.isEmpty () && next_group_items_.contains (group);
  next_decode_highlighing_model_.items (own ? next_group_items_.value (group) : next_general_items_);
  if (group_separate_)
    {
      QSignalBlocker b {group_separate_};
      group_separate_->setEnabled (!group.isEmpty ());
      group_separate_->setChecked (own);
    }
  ui_->highlighting_list_view->setEnabled (group.isEmpty () || own);
}

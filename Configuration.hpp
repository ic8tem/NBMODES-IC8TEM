#ifndef CONFIGURATION_HPP_
#define CONFIGURATION_HPP_

#include <QObject>
#include <QVariant>
#include <functional>
#include <QAudio>
#include <QByteArray>
#include <QFont>
#include <QString>

#include "SpecialOperatingActivity.hpp"
#include "Radio.hpp"
#include "RigFrequencyChangePolicy.hpp"
#include "Audio/TxIdentity.hpp"
#include "Audio/TxPlaybackEvidence.hpp"
#include "Audio/TxRequest.hpp"
#include "models/IARURegions.hpp"
#include "Audio/AudioDevice.hpp"
#include "Transceiver/Transceiver.hpp"
#include "Network/CloudlogConfiguration.hpp"
#include "logbook/HistoryFolder.hpp"
#include "logbook/NbmOtherAdifAppend.hpp"   // voci 560 e 805

// Qt 5 moc generates unqualified argument names for these value types.
using TxSessionId = TxEvidence::TxSessionId;
using TxGeneration = TxEvidence::TxGeneration;
using TxStartSnapshot = TxEvidence::TxStartSnapshot;
using TxRawPlayoutSnapshot = TxEvidence::TxRawPlayoutSnapshot;
#include "otpgenerator.h"

#include "pimpl_h.hpp"

class QSettings;
namespace nbm {struct KeywordFilters;}
namespace nbm {class CpuLoadPage;}   // IC8TEM-Claude (19/12, voce 531, IT9SVJ): linguetta «CPU LOAD»
class QWidget;
class QAudioDeviceInfo;
class QDir;
class QNetworkAccessManager;
class Bands;
class FrequencyList_v2_101;
class StationList;
class QStringListModel;
class LotWUsers;
class Cloudlog;
class DecodeHighlightingModel;
class LogBook;

//
// Class Configuration
//
//  Encapsulates the control, access  and, persistence of user defined
//  settings for the wsjtx GUI.  Setting values are accessed through a
//  QDialog window containing concept orientated tab windows.
//
// Responsibilities
//
//  Provides management of  the CAT and PTT  rig interfaces, providing
//  control access  via a minimal generic  set of Qt slots  and status
//  updates via Qt signals.  Internally  the rig control capability is
//  farmed out  to a  separate thread  since many  of the  rig control
//  functions are blocking.
//
//  All user  settings required by  the wsjtx GUI are  exposed through
//  query methods.  Settings only become  visible once they  have been
//  accepted by the user which is  done by clicking the "OK" button on
//  the settings dialog.
//
//  The QSettings instance  passed to the constructor is  used to read
//  and write user settings.
//
//  Pointers to three QAbstractItemModel  objects are provided to give
//  access to amateur band  information, user working frequencies and,
//  user operating  band information.  These porovide  consistent data
//  models that can  be used in GUI lists or  tables or simply queried
//  for user defined bands, default operating frequencies and, station
//  descriptions.
//
class Configuration final
  : public QObject, public CloudlogConfiguration
{
  Q_OBJECT

public:
  using MODE = Transceiver::MODE;
  using TransceiverState = Transceiver::TransceiverState;
  using Frequency = Radio::Frequency;
  using port_type = quint16;

  enum DataMode {data_mode_none, data_mode_USB, data_mode_data};
  Q_ENUM (DataMode)

  // IC8TEM-Claude (10/12, voce 203): segreti (oggi la chiave API di Cloudlog/Wavelog) nel portachiavi del sistema,
  // mai in chiaro nel .ini. Il portachiavi (widgets/NbmKeychain.cpp) sta nell'eseguibile e non in questa libreria:
  // main.cpp imposta qui le due funzioni prima di creare la finestra. Senza (prove unitarie) vale il .ini come prima.
  using SecretLoad = QString (*) (QString const& account);
  using SecretStore = bool (*) (QString const& account, QString const& secret);   // secret vuoto = togli
  static void set_secret_store (SecretLoad load, SecretStore store);
  static void forget_secret (QString const& account);   // IC8TEM-Claude (22/12, voce 650): profilo completo eliminato
  enum Type2MsgGen {type_2_msg_1_full, type_2_msg_3_full, type_2_msg_5_only};
  Q_ENUM (Type2MsgGen)

  explicit Configuration (QNetworkAccessManager *, QDir const& temp_directory, QSettings * settings,
                          LogBook * logbook, QWidget * parent = nullptr);
  ~Configuration ();

  void set_ui_language_preference (QString const&);
  Q_SIGNAL void ui_language_preference_changed (QString const&) const;

  void select_tab (int);
  int advanced_tab_index () const;   // voce 619: Avanzate cambia posto quando si aggiunge o si toglie una scheda
  void select_macros_tab ();   // IC8TEM-Claude (16/12, voce 427): scheda Macro (Strumenti › Macro MS ci arriva)
  void select_frequencies_tab ();   // NBMODES: link «bande» della fascia in alto
  // voce 679: alla prossima apertura delle Impostazioni, la linguetta col riquadro di questo nome e il riquadro in vista
  void select_box (QString const& object_name);
  // IC8TEM-Claude (4/12): alla prossima apertura delle Impostazioni parte la ricerca automatica del CAT
  void request_cat_auto_detect ();
  int exec ();
  bool is_active () const;

  QDir temp_dir () const;
  QDir doc_dir () const;
  QDir data_dir () const;
  QDir writeable_data_dir () const;

  QAudioDeviceInfo const& audio_input_device () const;
  AudioDevice::Channel audio_input_channel () const;
  QAudioDeviceInfo const& audio_output_device () const;
  AudioDevice::Channel audio_output_channel () const;
  // IC8TEM-Claude (22/12, voce 593): una scheda che manca quando NBMODES si apre (radio con l'audio USB spenta) e' nulla qui
  // sopra, ma il suo nome resta nelle impostazioni: vuoto = nessuna scelta, o audio TCI. nbm_audio_appeared: e' comparsa e
  // torna quella scelta; falso = no (finestra delle Impostazioni aperta, o scheda gia' scelta)
  QString nbm_saved_audio_name (QAudio::Mode) const;
  bool nbm_audio_appeared (QAudioDeviceInfo const&, QAudio::Mode);

  // These query methods should be used after a call to exec() to
  // determine if either the audio input or audio output stream
  // parameters have changed. The respective streams should be
  // re-opened if they return true.
  bool restart_audio_input () const;
  bool restart_audio_output () const;
  bool restart_tci () const;

  QString my_callsign () const;
  QString my_grid () const;
  QString my_fixed_grid () const;   // il locatore delle Impostazioni, mai quello dinamico (GPS / Auto Grid)
  // IC8TEM-Claude (12/12, sottoprofili per nominativo): cambia nominativo e locatore come quando si salvano le
  // Impostazioni, senza aprire la finestra e senza riavviare
  void set_my_station (QString const& call, QString const& grid);
  bool has_precise_home_coordinates () const;
  double home_latitude () const;
  double home_longitude () const;
  QString Field_Day_Exchange() const;
  QString RTTY_Exchange() const;
  QString Contest_Name() const;
  QString Blacklist1() const;
  QString Blacklist2() const;
  QString Blacklist3() const;
  QString Blacklist4() const;
  QString Blacklist5() const;
  QString Blacklist6() const;
  QString Blacklist7() const;
  QString Blacklist8() const;
  QString Blacklist9() const;
  QString Blacklist10() const;
  QString Blacklist11() const;
  QString Blacklist12() const;
  QString Whitelist1() const;
  QString Whitelist2() const;
  QString Whitelist3() const;
  QString Whitelist4() const;
  QString Whitelist5() const;
  QString Whitelist6() const;
  QString Whitelist7() const;
  QString Whitelist8() const;
  QString Whitelist9() const;
  QString Whitelist10() const;
  QString Whitelist11() const;
  QString Whitelist12() const;
  QString Pass1() const;
  QString Pass2() const;
  QString Pass3() const;
  QString Pass4() const;
  QString Pass5() const;
  QString Pass6() const;
  QString Pass7() const;
  QString Pass8() const;
  QString Pass9() const;
  QString Pass10() const;
  QString Pass11() const;
  QString Pass12() const;
  QString Territory1() const;
  QString Territory2() const;
  QString Territory3() const;
  QString Territory4() const;
  QString highlight_orange_callsigns() const;
  QString highlight_blue_callsigns() const;
  QStringList pass_keywords () const;
  QStringList blacklist_keywords () const;
  QStringList whitelist_keywords () const;
  QDir voice_directory () const;
  bool PWR_and_SWR() const;
  bool check_SWR() const;

  void setEU_VHF_Contest();
  QFont text_font () const;
  QFont decoded_text_font () const;
  qint32 id_interval () const;
  qint32 align_steps () const;
  qint32 align_steps2 () const;
  qint32 ntrials() const;
  qint32 volume() const;
  qint32 aggressive() const;
  qint32 RxBandwidth() const;
  double degrade() const;
  double txDelay() const;
  bool tci_audio() const;      // receive audio via TCI
  bool tci_tx_audio() const;   // transmit audio via TCI
  bool id_after_73 () const;
  bool tx_frequency_corrections_allowed () const;
  bool progressBar_red () const;
  // IC8TEM-Claude (22/12, voce 579): vero solo se la frequenza e' vera (rig_frequency_known): da chiedere prima di ogni
  // spot. psk_reporter_open: casella accesa e radio aperta, anche se non ha ancora risposto (dati della stazione, spot
  // gia' in coda, chiusura del collegamento)
  bool spot_to_psk_reporter () const;
  bool psk_reporter_open () const;
  bool psk_reporter_tcpip () const;
  bool livecq_upload () const;   // voce 811: solo la casella; la frequenza vera la guarda chi manda
  bool send_to_eqsl () const;
  QString eqsl_username () const;
  QString eqsl_passwd () const;
  QString eqsl_nickname () const;
  bool monitor_off_at_startup () const;
  bool monitor_last_used () const;
  bool log_as_RTTY () const;
  bool report_in_comments () const;
  bool distance_in_comments () const;   // IC8TEM-Claude (4/12, da JTDX): distanza nel commento del log
  bool log_dial_frequency () const;     // IC8TEM-Claude (22/12, voce 553, DK5EW): FREQ del log = dial RX, senza l'audio
  bool specOp_in_comments () const;
  bool cloudlog_enabled () const;
  QString cloudlog_api_url () const override;
  QString cloudlog_api_key () const override;
  qint32 cloudlog_api_station_id () const override;
  bool cloudlog_radio_enabled () const override;
  QString cloudlog_radio_name () const override;
  bool prompt_to_log () const;
  bool autoLog() const;
  bool contestingOnly() const;
  bool ZZ00() const;
  bool log4digitGrids() const;
  bool decodes_from_top () const;
  bool insert_blank () const;
  bool detailed_blank () const;
  bool DXCC () const;
  bool GridMap() const;
  bool GridMapAll() const;
  bool ppfx() const;
  bool miles () const;
  bool quick_call () const;
  bool call_to_clipboard () const;   // IC8TEM-Claude (4/12, da JTDX): doppio clic copia il nominativo DX negli appunti
  bool disable_TX_on_73 () const;
  bool force_call_1st() const;
  bool alternate_bindings() const;
  int watchdog () const;
  void set_watchdog (int minutes);   // NBMODES: dalla finestra principale
  bool spot_to_psk_reporter_setting () const;   // NBMODES: la casella, anche a radio spenta
  void set_spot_to_psk_reporter (bool);   // NBMODES: dalla finestra principale (vista JTDX)
  void set_tx_delay (double seconds);     // NBMODES: dalla finestra principale (vista JTDX)
  void set_disable_TX_on_73 (bool);       // NBMODES: dalla finestra principale (vista JTDX, 1 QSO)
  void set_decode_at_52s (bool);          // IC8TEM-Claude (11/12, voce 193): dalle preimpostazioni Q65
  int tune_watchdog_time () const;
  bool tune_watchdog () const;

  // Footswitch manual TX input on a serial port status line
  bool footswitch_enabled () const;
  QString footswitch_port () const;
  int footswitch_pin () const;  // 0=CTS 1=DSR 2=DCD 3=RI
  bool footswitch_port_clash () const; // footswitch port is also the CAT or PTT port
  // IC8TEM-Claude (19/12, voce 525 seguito): porta del server TCI della radio scelta se e' su questo PC (0 = no)
  int nbm_radio_tci_port () const;
  int nbm_cat_port_type () const;   // IC8TEM-Claude (10/12, voce 211): TransceiverFactory::Capabilities::PortType della radio scelta
  bool TX_messages () const;
  bool split_mode () const;
  bool enable_VHF_features () const;
  bool decode_at_52s () const;
  bool kHz_without_k () const;
  bool button_coloring_disabled () const;
  bool Wait_features_enabled () const;
  bool showDistance() const ;
  bool showAzimuth() const ;
  bool align() const;
  bool repeat_Tx () const;
  bool auto_astro () const;
  bool single_decode () const;
  bool twoPass() const;
  bool superFox() const;
  bool bFox() const;
  bool bHound() const;
  bool bLowSidelobes() const;
  bool x2ToneSpacing() const;
  bool x4ToneSpacing() const;
  bool MyDx() const;
  bool CQMyN() const;
  bool NDxG() const;
  bool NN() const;
  bool EMEonly() const;
  bool post_decodes () const;
  QString opCall() const;
  void opCall (QString const&);
  QString udp_server_name () const;
  port_type udp_server_port () const;
  // IC8TEM-Claude (18/12, voce 495): porta cambiata dal popup «porta UDP gia' usata da un altro NBMODES» (salvata subito)
  void set_udp_server_port (port_type);
  void set_n1mm_server_port (port_type);
  void set_n1mm_output (bool on, QString const& host, port_type);   // voce 789: solo per le prove, non si salva
  QStringList udp_interface_names () const;
  int udp_TTL () const;
  QString n1mm_server_name () const;
  port_type n1mm_server_port () const;
  bool valid_n1mm_info () const;
  bool broadcast_to_n1mm() const;
  bool broadcast_to_cloudlog() const;
  bool lowSidelobes() const;
  bool accept_udp_requests () const;
  bool udpWindowToFront () const;
  bool udpWindowRestore () const;
  Bands * bands ();
  Bands const * bands () const;
  IARURegions::Region region () const;
  FrequencyList_v2_101 * frequencies ();
  FrequencyList_v2_101 const * frequencies () const;
  StationList * stations ();
  StationList const * stations () const;
  QStringListModel * macros ();
  QStringListModel const * macros () const;
  QDir save_directory () const;
  QDir azel_directory () const;
  QString rig_name () const;
  Type2MsgGen type_2_msg_gen () const;
  bool AzElExtraLines () const;
  bool pwrBandTxMemory () const;
  bool pwrBandTuneMemory () const;
  LotWUsers const& lotw_users () const;
  // NBMODES-IC8TEM: riscarica lotw-user-activity.csv se è più vecchio di 'hours' ore
  bool refresh_lotw_if_stale (int hours);
  Cloudlog const& cloudlog () const;
  DecodeHighlightingModel const& decode_highlighting () const;
  // NBMODES (C5): regole e colori per la banda (gruppo HF/VHF/UHF/Up se ha colori propri)
  DecodeHighlightingModel const& decode_highlighting_for_band (QString const& band) const;
  // NBMODES-IC8TEM: applica e salva i colori delle decodifiche del bozzetto (tema chiaro o scuro)
  // IC8TEM-Claude (7/12): colori delle decodifiche gia' pronti (serie di un tema), salvati e applicati
  void nbm_set_decode_items (QVariant const& items);   // DecodeHighlightingModel::HighlightItems
  // IC8TEM-Claude (13/12): caratteri dell'interfaccia e delle decodifiche scelti dal primo avvio, salvati e applicati subito
  void nbm_set_fonts (QFont const& text, QFont const& decoded);
  void apply_nbm_decode_colors (bool dark);
  bool highlight_by_mode () const;
  bool best_sp_new_dxcc () const;
  bool best_sp_new_call_on_band () const;
  // Full path of the ADIF log that receives new QSOs: nbmodes_log.adi in the
  // data directory unless the user chose another (e.g. shared) location.
  QString adif_log_file_path () const;
  QStringList const& supplemental_history_files () const;
  HistoryFolders const& supplemental_history_folders () const;
  // IC8TEM-Claude (22/12, voce 560, IW1DQS): «Usa anche l'ADIF di un altro programma» (logbook/NbmOtherAdif.hpp).
  // La modifica dal menu si salva e vale subito, come l'OK delle Impostazioni.
  nbm::otheradif::State nbm_other_adif () const;
  void nbm_set_other_adif (bool on, QString const& path);
  // voce 805 (IZ8ESX): file dell'altro programma in cui aggiungere i QSO fatti con questo nominativo; vuoto = nessuno, di serie
  QString nbm_other_adif_append (QString const& call) const;
  void set_worked_before_status (QString const& status, QString const& errors);
  bool highlight_only_fields () const;
  bool include_WAE_entities () const;
  bool highlight_73 () const;
  bool highlight_orange () const;
  bool highlight_blue () const;
  bool bSpecialOp () const;
  bool show_country_names () const;
  bool alternate_erase_button () const;
  void setSpecial_Q65_Pileup();
  void setSpecial_Hound();
  void setSpecial_Fox();
  void setSpecial_None();
  void setSpecial_On();
  void toggle_SF();
  bool highlight_DXcall () const;
  bool clear_DXcall () const;
  bool highlight_DXgrid () const;
  bool clear_DXgrid () const;
  // IC8TEM-Claude (4/12, da JTDX): filtri sulle decodifiche mandate via UDP agli altri programmi
  bool udp_no_low_confidence () const;
  bool udp_cq_and_me_only () const;
  // IC8TEM-Claude (11/12, IW1DQS: «flusso di dati su porta 2237 con messa a log automatica non giunge a easylog»):
  // nome del client UDP «WSJT-X» invece di «NBMODES-IC8TEM», per i programmi di log che accettano solo WSJT-X
  bool udp_id_wsjtx () const;
  bool clear_dx_on_exit () const;   // IC8TEM-Claude (4/12, da JTDX): DX Call e DX Grid vuoti all'uscita
  bool tci_auto_agc () const;       // IC8TEM-Claude (9/12, voce 91): NBMODES regola il guadagno RX via TCI (NBM/TciAutoAgc)
  bool erase_BandActivity () const;
  bool set_RXtoTX () const;
  bool Individual_Contest_Name() const;
  bool NCCC_Sprint() const;
  bool Blacklisted() const;
  bool Whitelisted() const;
  bool AlwaysPass() const;
  bool filters_for_Wait_and_Pounce_only() const;
  bool filters_for_word2() const;
  bool twoDays() const;
  // IC8TEM-Claude (8/12, voce 65): la finestra Filtri di NBMODES legge e scrive i filtri della vecchia linguetta
  nbm::KeywordFilters keyword_filters () const;
  void set_keyword_filters (nbm::KeywordFilters const&);
  bool alert_CQ () const;
  bool alert_MyCall () const;
  bool alert_DXCC () const;
  bool alert_DXCCOB () const;
  bool alert_Grid () const;
  bool alert_GridOB () const;
  bool alert_Continent () const;
  bool alert_ContinentOB () const;
  bool alert_CQZ () const;
  bool alert_CQZOB () const;
  bool alert_ITUZ () const;
  bool alert_ITUZOB () const;
  bool alert_DXcall () const;
  bool alert_Wanted () const;
  bool alert_QSYmessage () const;
  bool alert_Enabled () const;
  bool validate_otp_seed(QString);
  QString OTPSeed() const;
  QString OTPUrl() const;
  bool OTPEnabled() const;
  bool ShowOTP() const;
  unsigned int OTPinterval() const;
//                                      0       1      2         3       4       5      6     7        8           9
  using SpecialOperatingActivity = ::SpecialOperatingActivity;
  SpecialOperatingActivity special_op_id () const;

  struct CalibrationParams
  {
    CalibrationParams ()
      : intercept {0.}
      , slope_ppm {0.}
    {
    }

    CalibrationParams (double the_intercept, double the_slope_ppm)
      : intercept {the_intercept}
      , slope_ppm {the_slope_ppm}
    {
    }

    double intercept;           // Hertz
    double slope_ppm;           // Hertz
  };

  // Temporarily enable or disable calibration adjustments.
  void enable_calibration (bool = true);

  // Set the calibration parameters and enable calibration corrections.
  void set_calibration (CalibrationParams);

  // Set the dynamic grid which is only used if configuration setting is enabled.
  void set_location (QString const&);
  // NBMODES (G4 popup 6): valori importati da MSHV-IC8TEM da mostrare gia' compilati alla
  // prossima apertura delle Impostazioni (l'operatore li controlla e conferma con OK).
  // Chiavi: callsign, grid, rig, cat_port, cat_baud, ptt (DTR/RTS/CAT/VOX), audio_in, audio_out
  void nbm_set_prefill (QVariantMap const&);
  // IC8TEM-Claude (4/12, import impostazioni): valori in attesa (vuoto = nessuno), per unire due
  // importazioni di fila e per scartarli se l'operatore non apre le Impostazioni
  QVariantMap nbm_prefill () const;
  // IC8TEM-Claude (4/12, import impostazioni): altre chiavi del prefill: region (int IARURegions::Region),
  // audio_in_channel / audio_out_channel ("Mono", "Left", "Right", "Both"), data_bits, stop_bits,
  // handshake, split_mode (id dei pulsanti = valore dell'enum), ptt_port, poll_interval, udp_server,
  // udp_port, psk_reporter, prompt_to_log, autolog, contesting_only.
  // Nome esatto del modello di radio nell'elenco di NBMODES (vuoto se non c'e') e tipo di porta CAT
  // ("serial", "network", "usb", "tci", "none").
  // voce 41: *exact = vero solo se il nome c'e' tale e quale (a meno delle maiuscole), non per alias o simili
  QString nbm_rig_lookup (QString const& name, QString * port_type = nullptr, bool * exact = nullptr) const;

  // This method queries if a CAT and PTT connection is operational.
  bool is_transceiver_online () const;

  // IC8TEM-Claude (22/12, voce 579, registro di IK0NHT): la frequenza che si vede e' quella vera? is_transceiver_online e'
  // vero gia' mentre si tenta il collegamento. Qui serve una frequenza data dalla radio dopo l'apertura; con «None» vale
  // quella scelta dall'operatore. Da chiedere prima di mandare la frequenza ad altri (spot, WSPRnet)
  bool rig_frequency_known () const;

  // IC8TEM-Claude (22/12, voce 591): radio vera che non ha ancora dato la sua frequenza (chiusa, in apertura, caduta): la TX
  // non deve partire, andrebbe sulla frequenza della radio e non su quella a video. Falso con «None»
  bool rig_awaits_frequency () const;

  // IC8TEM-Claude (16/12, voce 455, IZ1DNQ log 19:01:30): dial RX e dial TX che il prossimo comando (PTT compreso)
  // manda alla radio, tolti offset e taratura; TX 0 = simplex. Per il controllo prima della TX (nbm::txwin)
  void outgoing_dials (Frequency * rx, Frequency * tx) const;

  // Start the rig connection, safe and normal to call when rig is
  // already open.
  bool transceiver_online ();

  // check if a real rig is configured
  bool is_dummy_rig () const;
  bool is_tci () const;
  // IC8TEM-Claude (22/12, voce 511): la radio dice la frequenza solo quando cambia (TCI, OmniRig), non a ogni lettura
  bool cat_reports_changes_only () const;

  // Frequency resolution of the rig
  //
  //  0 - 1Hz
  //  1 - 10Hz rounded
  // -1 - 10Hz truncated
  //  2 - 100Hz rounded
  // -2 - 100Hz truncated
  int transceiver_resolution () const;

  // Close down connection to rig.
  void transceiver_offline ();
  // IC8TEM-Claude (22/12, voce 652): scrive subito le impostazioni sul disco, come il distruttore. Alla chiusura, prima delle
  // attese che possono non finire: il distruttore viene dopo
  void save_settings_now ();
  // IC8TEM-Claude (22/12, voce 651): toglie il Test PTT delle Impostazioni, se e' acceso: un messaggio di guasto copre il pulsante
  void stop_ptt_test ();
  // IC8TEM-Claude (16/12, voce 413, IZ0BTV): come transceiver_offline, ma alla chiusura normale di NBMODES,
  // con «Spegni la radio alla chiusura» spuntata, prima spegne la radio via CAT. Mai se tx_busy (TX, Tune o
  // TX abilitata), se shared (NBMODES fa da server Rigctl/TCI per altri programmi), con la radio scollegata
  // o con un motore che non lo fa da NBMODES. Aspetta al massimo 5 s che il motore abbia finito.
  // Rende true se lo spegnimento e' stato chiesto alla radio.
  bool transceiver_power_off_and_offline (bool tx_busy, bool shared);
  // Voce 413, comandi a mano (Strumenti › Accensione della radio), anche senza le caselle spuntate.
  // transceiver_power_off_now: stesse regole della chiusura; rende il motivo se rifiuta (vuoto = spenta e
  // CAT chiuso). transceiver_power_on_now: riapre il CAT chiedendo l'accensione (Hamlib, CAT nativo
  // Kenwood/Yaesu, TCI). *_available: il motore delle Impostazioni accettate sa farlo.
  QString transceiver_power_off_now (bool tx_busy, bool shared);
  bool transceiver_power_on_now ();
  // dopo lo spegnimento a mano il CAT non si riapre da solo; questo lo permette di nuovo (pulsante della frequenza)
  void transceiver_allow_reopen ();
  bool rig_power_on_available () const;
  bool rig_power_off_available () const;

  void set_CTY_DAT_version(QString const& version);
  void read_CALL3_version ();

  // Set transceiver frequency in Hertz.
  Q_SLOT bool transceiver_frequency (Frequency, RigFrequencyChangePolicy::ChangeKind);
  bool request_frequency (RigFrequency::Request const&, RigFrequencyChangePolicy::ChangeKind);
  quint64 frequency_generation () const;
  // True only when the open rig's reported ranges exclude this dial frequency
  // (after station offset and calibration); false when no ranges are known or
  // the user checked FreqCal's "Ignore range" box.
  bool rig_cannot_tune (Frequency) const;
  // True while a rig is configured but has not yet reported its ranges
  // (opening, or restarting after Settings).
  bool rig_ranges_pending () const;
  bool rig_range_override () const;
  void set_rig_range_override (bool);
  // Tests only: the in-process "None" rig reports no ranges of its own.
  void set_rig_tuning_ranges_for_test (RigFrequency::Ranges const&);
  void set_frequency_activity_provider (std::function<RigFrequencyChangePolicy::Activity ()>);
  Q_SIGNAL void frequency_result (RigFrequency::Result const&);
  Q_SIGNAL void frequency_observation (RigFrequency::Evidence const&);
  Q_SIGNAL void frequency_failure (QString const&);

  // Setting a non zero TX frequency means split operation
  // rationalise_mode means ensure TX uses same mode as RX.
  Q_SLOT bool transceiver_tx_frequency (Frequency, RigFrequencyChangePolicy::ChangeKind);

  // Request configured mode at the observed dial; readiness is asynchronous.
  bool prepare_radio_mode ();
  bool radio_mode_ready () const;
  bool radio_mode_yielded () const;
  // IC8TEM-Claude (5/12, B2): Impostazioni › Radio › Modo diverso da «Nessuno» (la radio riceve il modo via CAT,
  // anche sul VFO di TX dello split: per la salita in LSB del trasponder invertente serve «Nessuno»)
  bool rig_mode_controlled () const;
  // IC8TEM-Claude (18/12, voce 497): ultimo modo letto dal CAT (UNK se non noto o non disponibile), per «Rimetto io il
  // modo giusto» (MainWindow::nbmRigModeFix)
  Transceiver::MODE radio_mode_observed () const;
  Transceiver::MODE radio_mode_configured () const;   // USB, DIG_U (DATA) o UNK (Mode = None)

  // IC8TEM-Claude (22/12, voci 659 e 660, IC8TEM): banda satellite scelta (QO-100, RS-44). Finche' active, questi valori stanno
  // al posto di Impostazioni > Radio
  struct SatelliteRig
  {
    bool active {false};
    Transceiver::MODE rx {Transceiver::UNK};   // modo del VFO di ricezione; UNK = quello delle Impostazioni
    Transceiver::MODE tx {Transceiver::UNK};   // modo del VFO di trasmissione; UNK = come rx. RS-44 inverte: USB e LSB
    bool split {false};                        // la radio va in split, anche con «Nessuno» nelle Impostazioni; falso = mai
    bool duplex {false};                       // RX e TX su due bande insieme: Main/Sub, modalita' satellite della radio
  };
  // Mai in trasmissione e sempre prima del cambio di frequenza: il cambio arriva alla radio con quel comando
  void satellite_rig (SatelliteRig const&);
  SatelliteRig const& satellite_rig () const;
  // il motore CAT aperto sa dare al VFO di trasmissione un modo diverso da quello di ricezione
  bool rig_sets_tx_mode () const;
  // scelte di Impostazioni > Radio, senza guardare la banda satellite: split chiesto (Rig o Fake It) e modo (USB, DIG_U o UNK)
  bool settings_split () const;
  Transceiver::MODE settings_mode () const;
  Q_SIGNAL void radio_mode_control_changed (bool yielded, bool ready) const;

  // Set transceiver mode.
  Q_SLOT void transceiver_mode (MODE);

  // Set/unset PTT.
  //
  // Note that this must be called even if VOX PTT is selected since
  // the "Emulate Split" mode requires PTT information to coordinate
  // frequency changes.
  Q_SLOT void transceiver_ptt (bool = true);
//  Q_SLOT void transceiver_tune (bool = true);

  // Set/unset Audio streaming for TCI.
  //
  Q_SLOT void transceiver_audio (bool = false);

  // Set/unset Tune for TCI.
  //
  Q_SLOT void transceiver_tune (bool = false);

  // Set period for TCI audio
  //
  Q_SLOT void transceiver_period (double = 15.0);
  Q_SLOT void transceiver_receive_policy (ReceivePolicy);
  Q_SLOT void transceiver_receive_context (quint64);
  Q_SLOT void transceiver_receive_stop_reason (JttyReceiveReason);
  Q_SLOT void transceiver_agc_off ();   // NBMODES (G11)
  Q_SLOT void transceiver_rf_power (int percent);   // NBMODES (voce 47): potenza RF 0-100 % via CAT
  Q_SLOT void transceiver_rx_gain_step (int step_db);
  Q_SLOT void transceiver_rx_gain_band (QString const& band);   // IC8TEM-Claude (11/12, voce 256): guadagno per banda   // NBMODES (voce 91): un passo del guadagno RX via TCI
  Q_SLOT void transceiver_rx_gain_restore ();           // voce 91: guadagno RX com'era all'avvio
  Q_SLOT void requestContinuousReceiveDrain (quint64 requestId);
  Q_SLOT void transceiver_receive_discontinuity (JttyReceiveReason);

  // Set blocksize for TCI audio.
  //
  Q_SLOT void transceiver_blocksize (qint32 = 6912 / 2);

  // Set modulation start TCI audio
  //
  Q_SLOT void transceiver_modulator_start (TxEvidence::TxRequest request = {});

  Q_SLOT void transceiver_enqueue_jtty_pcm (QByteArray const&, TxAudioQueueEpoch, qint64);
  Q_SLOT void transceiver_clear_jtty_pcm (TxAudioQueueEpoch);

  // Set modulation start TCI audio
  //
  Q_SLOT void transceiver_modulator_stop (bool = false);

  // Set spread for TCI audio
  //
  Q_SLOT void transceiver_spread (double = 0.0);

  // Set nsym for TCI audio
  //
  Q_SLOT void transceiver_nsym (int = 79);

  // Set trfrequency for TCI audio
  //
  Q_SLOT void transceiver_trfrequency (double = 1500.0);

  // Attempt to (re-)synchronise transceiver state.
  //
  // Force signal guarantees either a transceiver_update or a
  // transceiver_failure signal.
  //
  // The enforce_mode_and_split parameter ensures that future
  // transceiver updates have the correct mode and split setting
  // i.e. the transceiver is ready for use.
  Q_SLOT void sync_transceiver (bool force_signal = false, bool enforce_mode_and_split = false);

  //
  // These signals indicate a font has been selected and accepted for
  // the application text and decoded text respectively.
  //
  Q_SIGNAL void text_font_changed (QFont) const;
  Q_SIGNAL void decoded_text_font_changed (QFont) const;

  //
  // This signal is emitted when the UDP server changes
  //
  Q_SIGNAL void udp_server_changed (QString& udp_server_name, QStringList const& network_interfaces) const;
  Q_SIGNAL void udp_server_port_changed (port_type server_port) const;
  Q_SIGNAL void udp_TTL_changed (int TTL) const;
  Q_SIGNAL void accept_udp_requests_changed (bool checked) const;
  Q_SIGNAL void udp_id_wsjtx_changed (bool checked) const;   // IC8TEM-Claude (11/12, IW1DQS, EasyLog)

  // signal updates to decode highlighting
  Q_SIGNAL void decode_highlighting_changed (DecodeHighlightingModel const&) const;
  Q_SIGNAL void decodes_from_top_changed (bool enabled) const;
  Q_SIGNAL void supplemental_history_sources_changed () const;
  Q_SIGNAL void worked_before_status_changed () const;
  // IC8TEM-Claude (9/12, voce 18): bande mostrate cambiate in Impostazioni › Frequenze (NBM/HiddenBands)
  Q_SIGNAL void hidden_bands_changed () const;
  // IC8TEM-Claude (9/12, QO-100): linguetta QO-100 salvata (NBM/Qo100/*, NBM/Sdr/*), pulsanti della linguetta
  Q_SIGNAL void qo100_changed () const;
  // IC8TEM-Claude (19/12, voce 525 e seguito): parametri del server TCI per gli altri programmi cambiati in Impostazioni
  // (porta, indirizzo, audio, CAT, formato: tcirelay::loadParams)
  Q_SIGNAL void nbm_tci_server_params_changed () const;
  // IC8TEM-Claude (11/12, voci 230-237): cambiata un'opzione della scheda «Varie» (priorita', UDP in piu', ...)
  Q_SIGNAL void extras_changed () const;
  // IC8TEM-Claude (20/12, voce 526): chiavi NBM/ cambiate nelle linguette (nbm::CfgMore); MainWindow allinea menu e valori
  Q_SIGNAL void nbm_keys_changed (QStringList const& keys) const;
  // voce 526 (22/12): i controlli NBMODES delle linguette sono nati (alla prima apertura delle Impostazioni)
  Q_SIGNAL void nbm_settings_built () const;
  Q_SIGNAL void qo100_wide_view_requested () const;
  Q_SIGNAL void qo100_reset_drift_requested () const;
  // stato dal vivo per la linguetta QO-100 (dialHz, driftHz, snrDb, found, locked, …)
  void nbm_qo100_status (QVariantMap const&);
  // IC8TEM-Claude (19/12, voce 531, IT9SVJ: «una linguetta o pillola che si chiami CPU LOAD»): la finestra principale ci
  // aggancia le sue opzioni (bind) e la misura di Aiuto › Risorse (setProbe)
  nbm::CpuLoadPage * nbm_cpu_load_page () const;

  //
  // These signals are emitted and reflect transceiver state changes
  //

  // signals a change in one of the TransceiverState members
  Q_SIGNAL void transceiver_update (Transceiver::TransceiverState const&) const;
  // IC8TEM-Claude (28/12, voce 810): frequenze vere della radio, senza transverter ne' correzioni, per il paracadute. Quella
  // mandata (rx: dov'e' la ricezione in quel momento) e quella letta. La lettura esce prima di frequency_observation: chi la
  // riceve risponde subito con la TX dello split, e la frequenza sbagliata sembrerebbe chiesta da noi
  Q_SIGNAL void transceiver_commanded (qint64 hz, bool tx, qint64 rx) const;
  Q_SIGNAL void transceiver_read (qint64 rx, bool ptt) const;
  // NBMODES (voce 47): potenza RF letta dalla radio; available = false se la radio non la offre via CAT
  Q_SIGNAL void transceiver_rf_power_level (bool available, int percent) const;
  // IC8TEM-Claude (17/12, voce 485): collegamento TCI perso / tornato, la radio resta aperta (MainWindow: avviso, niente TX)
  Q_SIGNAL void transceiver_link_changed (bool up, bool stale) const;
  // IC8TEM-Claude (22/12, voce 509): radio in TX senza richiesta di NBMODES (TCI): avviso, stop mandato, finita
  Q_SIGNAL void transceiver_foreign_tx (Transceiver::ForeignTxPhase phase) const;
  Q_SIGNAL void transceiver_TCIframesWritten (qint64) const;
  Q_SIGNAL void transceiverReceiveAudio (ReceiveAudio) const;
  Q_SIGNAL void continuousAudioAvailable (JttyReceiveMailboxPtr) const;
  Q_SIGNAL void continuousReceptionStopped (JttyReceiveMailboxPtr) const;
  Q_SIGNAL void continuousReceiveDrained (quint64 requestId, JttyReceiveMailboxPtr) const;
  Q_SIGNAL void transceiver_TCImodActive (bool) const;
  Q_SIGNAL void txSourceCommitted (TxEvidence::TxStartSnapshot) const;
  Q_SIGNAL void rawTxPlayoutSnapshot (TxEvidence::TxRawPlayoutSnapshot) const;
  Q_SIGNAL void transceiver_jtty_drained (TxAudioQueueDrainState drain) const;
  Q_SIGNAL void transceiver_jtty_progress (TxAudioQueueProgress progress) const;
  Q_SIGNAL void transceiver_jtty_enqueue_accepted (qint64 enqueueId, qint64 sampleCount,
                                                   TxAudioQueueProgress progress) const;
  Q_SIGNAL void transceiver_jtty_enqueue_failed (TxAudioQueueEpoch epoch,
                                                  qint64 enqueueId,
                                                  TxAudioQueueEnqueueFailure failure) const;
  Q_SIGNAL void tx_inhibit_status_changed (
    bool supported, bool inhibited, QString const& holder,
    quint32 hold_rx, quint32 release_rx, quint32 expiries, quint32 invalid) const;
  Q_SIGNAL void tx_inhibit_command (QString const& controller, quint32 ttl_ms,
                                    QString const& station) const;
  Q_SIGNAL void tx_inhibit_invalid (quint64 count) const;
  // CAT or PTT is about to be opened on the port the live footswitch uses
  Q_SIGNAL void footswitch_port_needed () const;
  Q_SIGNAL void transceiver_closing (bool failed) const;
  // IC8TEM-Claude (22/12, voce 651): messaggio di guasto della radio che aspetta l'operatore: vero prima di aprirlo, falso dopo
  Q_SIGNAL void rig_fault_message (bool open) const;
  Q_SIGNAL void leavingSettings (bool) const;

  // Signals a failure of a control rig CAT or PTT connection.
  //
  // A failed rig CAT or PTT connection is fatal and the underlying
  // connections are closed automatically. The connections can be
  // re-established with a call to transceiver_online(true) assuming
  // the fault condition has been rectified or is transient.
  Q_SIGNAL void transceiver_failure (QString const& reason) const;

  // IC8TEM-Claude (17/12, voce 479, tester IK0LYL): il thread della radio non risponde da 45 s (chiamata ferma nel
  // driver della porta): vero finche' non torna a rispondere. Il segnale dice i cambi (nbm::cat::ThreadWatch)
  bool cat_thread_stuck () const;
  // IC8TEM-Claude (18/12, voce 499, IC8TEM: «Riconnette da solo»): porta seriale del CAT da guardare (vuota se il CAT
  // non e' seriale, se la radio e' TCI o se questa copia e' in solo ascolto) e chiusura del CAT perche' la porta e'
  // sparita (stessa strada di un guasto di Hamlib: handle_transceiver_failure)
  QString cat_serial_port () const;
  void cat_port_lost (QString const& reason);
  // IC8TEM-Claude (17/12, voce 485): la radio e' comandata da un altro NBMODES, questa copia e' in solo ascolto (niente TX)
  bool rig_listen_only () const;
  Q_SIGNAL void rig_listen_only_changed (bool listenOnly, QString const& rigName, QString const& where, bool tci) const;
  Q_SIGNAL void cat_thread_stuck_changed (bool stuck, qint64 waitingMs) const;

  // signal announces audio devices are being enumerated
  //
  // As this can take some time, particularly on Linux, consumers
  // might like to notify the user.
  Q_SIGNAL void enumerating_audio_devices ();

public slots:
  Q_SLOT void transceiver_volume (double = 0);
  Q_SLOT void transceiver_txvolume (double = 0, bool force = false);

private:
  friend class TestConfigurationRadio;
  class impl;
  pimpl<impl> m_;
};

ENUM_QDATASTREAM_OPS_DECL (Configuration, DataMode);
ENUM_QDATASTREAM_OPS_DECL (Configuration, Type2MsgGen);

ENUM_CONVERSION_OPS_DECL (Configuration, DataMode);
ENUM_CONVERSION_OPS_DECL (Configuration, Type2MsgGen);

#endif

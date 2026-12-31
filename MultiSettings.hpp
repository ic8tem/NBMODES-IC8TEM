#ifndef MULTISETTINGS_HPP__
#define MULTISETTINGS_HPP__

#include <QObject>
#include <QVariant>
#include <QVariantMap>
#include <QString>
#include <QStringList>

#include "pimpl_h.hpp"

class QSettings;
class QMainWindow;
class QMenu;

//
// MultiSettings - Manage multiple configuration names
//
// Responsibilities:
//
//  MultiSettings allows a  Qt application to be  run with alternative
//  settings as  stored in a QSettings  INI style file. As  far as the
//  application is  concerned it uses the  QSettings instance returned
//  by the MultiSettings::settings() method as  if it were the one and
//  only  QSettings object.   The alternative  settings are  stored as
//  QSettings groups which  are children of a root  level group called
//  MultiSettings. The  current settings are themselves  stored at the
//  root so the QSettings group  name MultiSettings is reserved.  Also
//  at the  root level a key  called CurrentMultiSettingsConfiguration
//  is reserved to store the current configuration name.
//
//
// Example Usage:
//
//  #include <QApplication>
//  #include "MultiSettings.hpp"
//  #include "MyMainWindow.hpp"
//
//  int main (int argc, char * argv[]) {
//    QApplication a {argc, argv};
//    MultiSettings multi_settings;
//    int result;
//    do {
//      MyMainWindow main_window {&multi_settings};
//      main_window.show ();
//      result = a.exec ();
//    } while (!result && !multi_settings.exit ());
//    return result;
//  }
//
//  In  the main  window call  MultiSettings::create_menu_actions() to
//  populate an existing QMenu widget with the configuration switching
//  and maintenance actions.  This would normally be done  in the main
//  window class constructor:
//
//  MyMainWindow::MyMainWindow (MultiSettings * multi_settings) {
//    QSettings * settings {multi_settings->settings ()};
//    // ...
//    multi_settings->create_menu_actions (this, ui->configurations_menu);
//    // ...
//  }
//

class MultiSettings
  : public QObject
{
  Q_OBJECT

public:
  // config_name will be  selected if it is  an existing configuration
  // name otherwise  the last used  configuration will be  selected or
  // the default configuration if none exist
  explicit MultiSettings (QString const& config_name = QString {},
                          QString const& settings_file = QString {});

  MultiSettings (MultiSettings const&) = delete;
  MultiSettings& operator = (MultiSettings const&) = delete;
  ~MultiSettings ();

  // Add multiple configurations navigation and maintenance actions to
  // a provided  menu. The provided  main window object  instance will
  // have its close() function called when a "Switch To" configuration
  // action is triggered.
  void create_menu_actions (QMainWindow *, QMenu *);

  // switch to this configuration if it exists
  Q_SLOT void select_configuration (QString const& name);
  QString configuration_name () const;

  // Access to the QSettings object instance.
  QSettings * settings ();

  // Access to values in a common section
  QVariant common_value (QString const& key, QVariant const& default_value = QVariant {}) const;
  void set_common_value (QString const& key, QVariant const& value);
  void remove_common_value (QString const& key);

  // Call this to  determine if the application is  terminating, if it
  // returns  false  then  the   application  main  window  should  be
  // recreated,  shown  and  the application  exec()  function  called
  // again.
  bool exit ();

  // IC8TEM-Claude (16/12, voce 413): true fra la richiesta di cambio di configurazione e la nuova finestra
  // (la finestra si chiude per riaprirsi): li' non si spegne la radio. Solo lettura, non tocca exit ().
  bool restarting () const;

  // IC8TEM-Claude (22/12, voce 569): da chiamare in closeEvent quando l'operatore risponde «No» alla chiusura. Se la
  // chiusura veniva da un cambio, «Azzera» o copia nella configurazione attuale, tutto torna come prima e si puo' riprovare;
  // true se c'era qualcosa da annullare. NON quando la finestra rimanda solo la chiusura (JTTY): li' il cambio resta valido.
  bool cancelRestart ();

  // IC8TEM-Claude (22/12, voce 650, chiesta da Luca IZ5MMT, Maurizio IU1MJS e Carmelo IT9RWB): i profili completi senza i
  // menu di WSJT-X, per la finestra unica dei profili (widgets/mainwindow_profili.cpp). Nomi come nel .ini
  // (nbm::fullprof::shown per mostrarli). Nessuna di queste chiude la finestra; false = non fatto
  QStringList configurations () const;   // tutti, quello in uso compreso, in ordine alfabetico
  QVariant configuration_value (QString const& name, QString const& key, QVariant const& default_value = QVariant {}) const;
  QString name_problem (QString const& typed, QString const& renaming = QString {}) const;   // vedi nbm::fullprof::nameProblem
  // copia di quello in uso, com'e' salvato nel .ini; IC8TEM-Claude (31/12, voce 882): con questi valori sopra (chiave intera,
  // valore non valido = chiave tolta), tutto in una scrittura sola
  bool copy_configuration (QString const& new_name, QVariantMap const& instead = {});
  bool rename_configuration (QString const& name, QString const& new_name);
  bool remove_configuration (QString const& name);     // mai quello in uso
  // --config dopo il costruttore, prima della finestra: main.cpp lo usa se l'istanza era ancora aperta quando il .ini e' stato letto
  void open_configuration (QString const& name);
  // --config: il nome chiesto all'avvio che non esiste (prima si partiva con l'altro senza dire niente)
  QString missing_configuration () const;

  // emitted when the name of the current configuration changes
  Q_SIGNAL void configurationNameChanged (QString name) const;

private:
  class impl;
  pimpl<impl> m_;
};

#endif

#include "MultiSettings.hpp"

#include <stdexcept>

#include <QObject>
#include <QSettings>
#include <QString>
#include <QStringList>
#include <QDir>
#include <QFont>
#include <QApplication>
#include <QStandardPaths>
#include <QMainWindow>
#include <QMenu>
#include <QAction>
#include <QActionGroup>
#include <QDialog>
#include <QLineEdit>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QFormLayout>
#include <QVBoxLayout>
#include <QDialogButtonBox>
#include <QPushButton>
#include <QComboBox>
#include <QLabel>
#include <QList>
#include <QMetaObject>
#include <QPointer>

#include "SettingsGroup.hpp"
#include "widgets/NbmAppSettings.hpp"
#include "widgets/NbmFullProfiles.hpp"   // voce 650
#include "PerformanceTrace.hpp"
#include "qt_helpers.hpp"
#include "widgets/MessageBox.hpp"
#include "pimpl_impl.hpp"

namespace
{
  char const * default_string = QT_TRANSLATE_NOOP ("MultiSettings", "Default");
  char const * multi_settings_root_group = "MultiSettings";
  char const * multi_settings_current_group_key = "CurrentMultiSettingsConfiguration";
  char const * multi_settings_current_name_key = "CurrentName";
  char const * multi_settings_place_holder_key = "MultiSettingsPlaceHolder";

  QString unescape_ampersands (QString s)
  {
    return s.replace ("&&", "&");
  }

  // calculate a useable and unique settings file path
  QString settings_path ()
  {
    auto const& config_directory = QStandardPaths::writableLocation (QStandardPaths::ConfigLocation);
    QDir config_path {config_directory}; // will be "." if config_directory is empty
    if (!config_path.mkpath ("."))
      {
        throw std::runtime_error {"Cannot find a usable configuration path \"" + config_path.path ().toStdString () + '"'};
      }
    return config_path.absoluteFilePath (QApplication::applicationName () + ".ini");
  }

  //
  // Dialog to get a valid new configuration name
  //
  class NameDialog final
    : public QDialog
  {
    Q_OBJECT

  public:
    explicit NameDialog (QString const& current_name,
                         QStringList const& current_names,
                         QWidget * parent = nullptr)
      : QDialog {parent}
    {
      setWindowTitle (tr ("New Configuration Name"));

      auto form_layout = new QFormLayout ();
      form_layout->addRow (tr ("Old name:"), &old_name_label_);
      old_name_label_.setText (current_name);
      form_layout->addRow (tr ("&New name:"), &name_line_edit_);

      auto main_layout = new QVBoxLayout (this);
      main_layout->addLayout (form_layout);

      auto button_box = new QDialogButtonBox {QDialogButtonBox::Ok | QDialogButtonBox::Cancel};
      button_box->button (QDialogButtonBox::Ok)->setEnabled (false);
      main_layout->addWidget (button_box);

      auto name_validator = new QRegularExpressionValidator {QRegularExpression {R"([^/\\]+)"}, this};
      name_line_edit_.setValidator (name_validator);

      connect (&name_line_edit_, &QLineEdit::textChanged, [current_names, button_box] (QString const& name) {
          bool valid {!current_names.contains (name.trimmed ())};
          button_box->button (QDialogButtonBox::Ok)->setEnabled (valid);
        });
      connect (button_box, &QDialogButtonBox::accepted, this, &QDialog::accept);
      connect (button_box, &QDialogButtonBox::rejected, this, &QDialog::reject);
    }

    QString new_name () const
    {
      return name_line_edit_.text ().trimmed ();
    }

  private:
    QLabel old_name_label_;
    QLineEdit name_line_edit_;
  };

  //
  // Dialog to get a valid new existing name
  //
  class ExistingNameDialog final
    : public QDialog
  {
    Q_OBJECT

  public:
    explicit ExistingNameDialog (QStringList const& current_names, QWidget * parent = nullptr)
      : QDialog {parent}
    {
      setWindowTitle (tr ("Configuration to Clone From"));

      name_combo_box_.addItems (current_names);

      auto form_layout = new QFormLayout ();
      form_layout->addRow (tr ("&Source Configuration Name:"), &name_combo_box_);

      auto main_layout = new QVBoxLayout (this);
      main_layout->addLayout (form_layout);

      auto button_box = new QDialogButtonBox {QDialogButtonBox::Ok | QDialogButtonBox::Cancel};
      main_layout->addWidget (button_box);

      connect (button_box, &QDialogButtonBox::accepted, this, &QDialog::accept);
      connect (button_box, &QDialogButtonBox::rejected, this, &QDialog::reject);
    }

    QString name () const
    {
      return name_combo_box_.currentText ();
    }

  private:
    QComboBox name_combo_box_;
  };
}

class MultiSettings::impl final
  : public QObject
{
  Q_OBJECT

public:
  bool restarting () const {return !exit_flag_;}   // voce 413
  bool cancel_restart ();   // voce 569
  explicit impl (MultiSettings const * parent, QString const& config_name,
                 QString const& settings_file);
  bool reposition ();
  void create_menu_actions (QMainWindow * main_window, QMenu * menu);
  bool exit ();

  QSettings settings_;
  QString current_;

  // switch to this configuration
  void select_configuration (QString const& target_name);

  // voce 650
  bool copy_current (QString const& new_name, QVariantMap const& instead);
  bool rename (QString const& name, QString const& new_name);
  bool remove (QString const& name);
  void open (QString const& config_name);   // --config
  QString missing_;             // --config: nome che non c'e'

private:
  using Dictionary = QMap<QString, QVariant>;

  void rebuild_menu ();         // voce 650: i nomi sono cambiati fuori dal menu
  bool move_group (QString const& name, QString const& new_name);   // voce 650

  // create a configuration maintenance sub menu
  QMenu * create_sub_menu (QMenu * parent,
                           QString const& menu_title,
                           QActionGroup * = nullptr);

  // extract all settings from the current QSettings group
  Dictionary get_settings () const;

  // write the settings values from the dictionary to the current group
  void load_from (Dictionary const&, bool add_placeholder = true);
  void insert (Dictionary const&, bool add_placeholder);   // voce 650: come load_from, senza scrivere il file

  // clone this configuration
  void clone_configuration (QMenu *, QMenu const *);

  // update this configuration from another
  void clone_into_configuration (QMenu const *);

  // reset configuration to default values
  void reset_configuration (QMenu const *);

  // change configuration name
  void rename_configuration (QMenu *);

  // remove a configuration
  void delete_configuration (QMenu *);

  // action to take on restart
  enum class RepositionType {unchanged, replace, save_and_replace};
  void restart (RepositionType, PerformanceTrace::RunId run = 0);

  MultiSettings const * parent_;  // required for emitting signals
  QMainWindow * main_window_;
  bool name_change_emit_pending_; // delayed until menu built

  QFont original_font_;

  RepositionType reposition_type_;
  Dictionary new_settings_;
  bool exit_flag_;              // false means loop around with new
                                // configuration
  QString previous_;            // voce 569: configurazione da rimettere se la chiusura e' rifiutata
  QMainWindow * refused_window_ {nullptr};
  PerformanceTrace::RunId restart_run_ {0};
  QActionGroup * configurations_group_;
  QPointer<QMenu> menu_;        // voce 650
};

#include "MultiSettings.moc"
#include "moc_MultiSettings.cpp"

MultiSettings::MultiSettings (QString const& config_name, QString const& settings_file)
  : m_ {this, config_name, settings_file}
{
}

MultiSettings::~MultiSettings ()
{
}

QSettings * MultiSettings::settings ()
{
  return &m_->settings_;
}

QVariant MultiSettings::common_value (QString const& key, QVariant const& default_value) const
{
  QVariant value;
  QSettings * mutable_settings {const_cast<QSettings *> (&m_->settings_)};
  auto const& current_group = mutable_settings->group ();
  if (current_group.size ()) mutable_settings->endGroup ();
  {
    SettingsGroup alternatives {mutable_settings, multi_settings_root_group};
    value = mutable_settings->value (key, default_value);
  }
  if (current_group.size ()) mutable_settings->beginGroup (current_group);
  return value;
}

void MultiSettings::set_common_value (QString const& key, QVariant const& value)
{
  auto const& current_group = m_->settings_.group ();
  if (current_group.size ()) m_->settings_.endGroup ();
  {
    SettingsGroup alternatives {&m_->settings_, multi_settings_root_group};
    m_->settings_.setValue (key, value);
  }
  if (current_group.size ()) m_->settings_.beginGroup (current_group);
}

void MultiSettings::remove_common_value (QString const& key)
{
  if (!key.size ()) return;     // we don't allow global delete as it
                                // would break this classes data model
  auto const& current_group = m_->settings_.group ();
  if (current_group.size ()) m_->settings_.endGroup ();
  {
    SettingsGroup alternatives {&m_->settings_, multi_settings_root_group};
    m_->settings_.remove (key);
  }
  if (current_group.size ()) m_->settings_.beginGroup (current_group);
}

void MultiSettings::create_menu_actions (QMainWindow * main_window, QMenu * menu)
{
  m_->create_menu_actions (main_window, menu);
}

void MultiSettings::select_configuration (QString const& name)
{
  m_->select_configuration (name);
}

QString MultiSettings::configuration_name () const
{
  return m_->current_;
}

bool MultiSettings::exit ()
{
  return m_->exit ();
}

bool MultiSettings::restarting () const
{
  return m_->restarting ();
}

bool MultiSettings::cancelRestart ()
{
  return m_->cancel_restart ();
}

// IC8TEM-Claude (22/12, voce 650): un secondo QSettings sullo stesso file vede subito quello che il primo ha appena scritto (Qt
// tiene una copia sola per processo) e non dipende dal gruppo che il programma puo' avere aperto in quel momento
QStringList MultiSettings::configurations () const
{
  QSettings s {m_->settings_.fileName (), QSettings::IniFormat};
  return nbm::fullprof::names (s);
}

QVariant MultiSettings::configuration_value (QString const& name, QString const& key, QVariant const& default_value) const
{
  QSettings s {m_->settings_.fileName (), QSettings::IniFormat};
  return s.value (name == m_->current_ ? key : nbm::fullprof::groupOf (name) + '/' + key, default_value);
}

QString MultiSettings::name_problem (QString const& typed, QString const& renaming) const
{
  QSettings s {m_->settings_.fileName (), QSettings::IniFormat};
  auto taken = nbm::fullprof::names (s);
  taken.removeOne (renaming);   // «qo-100» puo' diventare «QO-100»
  s.beginGroup (multi_settings_root_group);
  auto reserved = s.childKeys () + s.childGroups ();
  s.endGroup ();
  reserved.removeOne (renaming);
  reserved << multi_settings_current_name_key << multi_settings_place_holder_key;
  return nbm::fullprof::nameProblem (typed, taken, reserved);
}

bool MultiSettings::copy_configuration (QString const& new_name, QVariantMap const& instead)
{
  return name_problem (nbm::fullprof::shown (new_name)).isEmpty () && m_->copy_current (new_name, instead);
}

bool MultiSettings::rename_configuration (QString const& name, QString const& new_name)
{
  return name_problem (nbm::fullprof::shown (new_name), name).isEmpty () && m_->rename (name, new_name);
}

bool MultiSettings::remove_configuration (QString const& name)
{
  return m_->remove (name);
}

void MultiSettings::open_configuration (QString const& name)
{
  m_->settings_.sync ();   // l'altra copia, chiudendosi, puo' averlo riscritto
  m_->current_ = m_->settings_.value (nbm::fullprof::currentKey (), m_->current_).toString ();
  m_->open (name);
  m_->settings_.sync ();
}

QString MultiSettings::missing_configuration () const
{
  return m_->missing_;
}

MultiSettings::impl::impl (MultiSettings const * parent, QString const& config_name,
                           QString const& settings_file)
  : settings_ {settings_file.isEmpty () ? settings_path () : settings_file, QSettings::IniFormat}
  , parent_ {parent}
  , main_window_ {nullptr}
  , name_change_emit_pending_ {true}
  , reposition_type_ {RepositionType::unchanged}
  , exit_flag_ {true}
  , configurations_group_ {new QActionGroup {this}}
{
  if (!settings_.isWritable ())
    {
      throw std::runtime_error {QString {"Cannot access \"%1\" for writing"}
        .arg (settings_.fileName ()).toStdString ()};
    }
  // voce 461 (secondo giro): lo stesso .ini per il display MS e la banda larga (widgets/NbmAppSettings.hpp)
  nbm::appSettingsFile () = settings_.fileName ();

  // deal with transient, now defunct, settings key
  if (settings_.contains (multi_settings_current_group_key))
    {
      current_ = settings_.value (multi_settings_current_group_key).toString ();
      settings_.remove (multi_settings_current_group_key);
      if (current_.size ())
        {
          {
            SettingsGroup alternatives {&settings_, multi_settings_root_group};
            {
              SettingsGroup source_group {&settings_, current_};
              new_settings_ = get_settings ();
            }
            settings_.setValue (multi_settings_current_name_key, tr (default_string));
          }
          reposition_type_ = RepositionType::save_and_replace;
          reposition ();
        }
      else
        {
          SettingsGroup alternatives {&settings_, multi_settings_root_group};
          settings_.setValue (multi_settings_current_name_key, tr (default_string));
        }
    }

  // bootstrap
  {
    SettingsGroup alternatives {&settings_, multi_settings_root_group};
    // use last selected configuration
    current_ = settings_.value (multi_settings_current_name_key).toString ();
    if (!current_.size ())
      {
        // no configurations so use default name
        current_ = tr (default_string);
        settings_.setValue (multi_settings_current_name_key, current_);
      }
  }

  open (config_name);
  settings_.sync ();
}

// IC8TEM-Claude (22/12, voce 650): il nome di --config anche con maiuscole diverse; se non c'e', la finestra lo dice
void MultiSettings::impl::open (QString const& config_name)
{
  if (config_name.isEmpty ()) return;
  // un'istanza nuova lo ha appena copiato dalla principale ed e' gia' quello in uso (main.cpp, nbm::fullprof::borrow)
  auto const in_use = nbm::fullprof::currentName (settings_);
  if (!in_use.isEmpty ()) current_ = in_use;
  auto const wanted = nbm::fullprof::findName (config_name, nbm::fullprof::names (settings_));
  missing_ = wanted.isEmpty () ? config_name : QString {};
  if (wanted.size () && wanted != current_)
    {
      // switch to specified configuration
      {
        SettingsGroup alternatives {&settings_, multi_settings_root_group};
        // save the target settings
        SettingsGroup target_group {&settings_, wanted};
        new_settings_ = get_settings ();
      }
      current_ = wanted;
      reposition_type_ = RepositionType::save_and_replace;
      reposition ();
    }
}

// do actions that can only be done once all the windows are closed
bool MultiSettings::impl::reposition ()
{
  auto const& current_group = settings_.group ();
  if (current_group.size ()) settings_.endGroup ();
  switch (reposition_type_)
    {
    case RepositionType::save_and_replace:
      {
        // save the current settings with the other alternatives
        Dictionary saved_settings {get_settings ()};
        SettingsGroup alternatives {&settings_, multi_settings_root_group};
        // get the current configuration name
        auto previous_group_name = settings_.value (multi_settings_current_name_key, tr (default_string)).toString ();
        // IC8TEM-Claude (22/12, voce 650): «Default» e «default» (le versioni vecchie li lasciavano creare) su Windows sono lo stesso
        // gruppo: il profilo lasciato spariva con la pulizia di quello nuovo, qui sotto. Ora prende un nome libero
        if (previous_group_name != current_ && 0 == previous_group_name.compare (current_, Qt::CaseInsensitive))
          previous_group_name = nbm::fullprof::freeName (previous_group_name, settings_.childGroups () << current_);
        SettingsGroup save_group {&settings_, previous_group_name};
        insert (saved_settings, true);
      }
      // fall through
    case RepositionType::replace:
      // and purge current settings
      for (auto const& key: settings_.allKeys ())
        {
          if (!key.contains (multi_settings_root_group))
            {
              settings_.remove (key);
            }
        }
      // insert the new settings
      // IC8TEM-Claude (22/12, voce 650): il file si scrive una volta sola, in fondo, col nome nuovo. Prima si scriveva anche a
      // meta': un programma morto li' ripartiva col nome vecchio e le impostazioni nuove, e al cambio dopo perdeva quelle vecchie
      insert (new_settings_, false);
      if (!new_settings_.size ())
        {
          // if we are clearing the current settings then we must
          // reset the application font and the font in the
          // application style sheet, this is necessary since the
          // application instance is not recreated
          qApp->setFont (original_font_);
          qApp->setStyleSheet (qApp->styleSheet () + "* {" + font_as_stylesheet (original_font_) + '}');
        }
      // now we have set up the new current we can safely purge it
      // from the alternatives
      {
        SettingsGroup alternatives {&settings_, multi_settings_root_group};
        {
          SettingsGroup purge_group {&settings_, current_};
          settings_.remove (QString {});  // purge entire group
        }
        // switch to the specified configuration name
        settings_.setValue (multi_settings_current_name_key, current_);
      }
      settings_.sync ();
      // fall through
    case RepositionType::unchanged:
      new_settings_.clear ();
      break;
    }
  if (current_group.size ()) settings_.beginGroup (current_group);

  reposition_type_ = RepositionType::unchanged; // reset
  bool exit {exit_flag_};
  exit_flag_ = true;           // reset exit flag so normal exit works

  return exit;
}

// populate a pop up menu with the configurations sub-menus for
// maintenance including select, clone, clone from, delete, rename
// and, reset
void MultiSettings::impl::create_menu_actions (QMainWindow * main_window, QMenu * menu)
{
  main_window_ = main_window;
  menu_ = menu;   // voce 650
  auto const& current_group = settings_.group ();
  if (current_group.size ()) settings_.endGroup ();
  {
    // voce 650: chiuso prima di rimettere il gruppo di chi chiama (dopo una copia i menu si rifanno a programma aperto): prima
    // restava aperto «MultiSettings» e le impostazioni scritte dopo finivano li' dentro
    SettingsGroup alternatives {&settings_, multi_settings_root_group};
    // get the current configuration name
    auto const& current_configuration_name = settings_.value (multi_settings_current_name_key, tr (default_string)).toString ();
    // add the default configuration sub menu
    QMenu * default_menu = create_sub_menu (menu, current_configuration_name, configurations_group_);
    // and set as the current configuration
    default_menu->menuAction ()->setChecked (true);

    // add all the other configurations (voce 650: senza i gruppi finiti li' per sbaglio, voce 570)
    for (auto const& configuration_name: parent_->configurations ())
      {
        if (configuration_name != current_configuration_name) create_sub_menu (menu, configuration_name, configurations_group_);
      }
  }

  if (current_group.size ()) settings_.beginGroup (current_group);

  if (name_change_emit_pending_)
    {
      Q_EMIT parent_->configurationNameChanged (unescape_ampersands (current_));
      name_change_emit_pending_ = false;
    }
}

// call this at the end of the main program loop to determine if the
// main window really wants to quit or to run again with a new configuration
bool MultiSettings::impl::exit ()
{
  auto const run = PerformanceTrace::current_run ();
  PerformanceTrace::milestone ("window.destroyed");
  PerformanceTrace::Phase settings_reposition {"settings.reposition"};
  // ensure that configuration name changed signal gets fired on restart
  name_change_emit_pending_ = true;

  // do any configuration swap required and return exit flag
  auto const exit = reposition ();
  settings_reposition.finish ();
  if (exit)
    {
      PerformanceTrace::finish_run (run, "shutdown.complete");
    }
  return exit;
}

QMenu * MultiSettings::impl::create_sub_menu (QMenu * parent_menu,
                                              QString const& menu_title,
                                              QActionGroup * action_group)
{
  auto sub_menu = parent_menu->addMenu (menu_title);
  if (action_group) action_group->addAction (sub_menu->menuAction ());
  sub_menu->menuAction ()->setCheckable (true);
  sub_menu->setObjectName (QStringLiteral ("nbmMenuConfigEntry"));   // voce 412

  // populate sub-menu actions before showing
  connect (sub_menu, &QMenu::aboutToShow, [this, parent_menu, sub_menu] () {
      // depopulate before populating and showing because on Mac OS X
      // there is an issue with depopulating in QMenu::aboutToHide()
      // with connections being disconnected before they are actioned
      while (!sub_menu->actions ().isEmpty ())
        {
          sub_menu->removeAction (sub_menu->actions ().last ());
        }

      bool is_current {sub_menu->menuAction ()->text () == current_};
      if (!is_current)
        {
          auto select_action = new QAction {tr ("&Switch To"), this};
          sub_menu->addAction (select_action);
      select_action->setObjectName (QStringLiteral ("nbmActConfigSelect"));
          connect (select_action, &QAction::triggered, [this, sub_menu] (bool) {
              select_configuration (sub_menu->title ());
            });
          sub_menu->addSeparator ();
        }

      auto clone_action = new QAction {tr ("&Clone"), this};
      sub_menu->addAction (clone_action);
      clone_action->setObjectName (QStringLiteral ("nbmActConfigClone"));
      connect (clone_action, &QAction::triggered, [this, parent_menu, sub_menu] (bool) {
          clone_configuration (parent_menu, sub_menu);
        });

      auto const& current_group = settings_.group ();
      if (current_group.size ()) settings_.endGroup ();
      SettingsGroup alternatives {&settings_, multi_settings_root_group};
      if (settings_.childGroups ().size ())
        {
          auto clone_into_action = new QAction {tr ("Clone &Into ..."), this};
          sub_menu->addAction (clone_into_action);
      clone_into_action->setObjectName (QStringLiteral ("nbmActConfigCloneInto"));
          connect (clone_into_action, &QAction::triggered, [this, sub_menu] (bool) {
              clone_into_configuration (sub_menu);
            });
        }
      if (current_group.size ()) settings_.beginGroup (current_group);
      auto reset_action = new QAction {tr ("R&eset"), this};
      sub_menu->addAction (reset_action);
      reset_action->setObjectName (QStringLiteral ("nbmActConfigReset"));
      connect (reset_action, &QAction::triggered, [this, sub_menu] (bool) {
          reset_configuration (sub_menu);
        });

      auto rename_action = new QAction {tr ("&Rename ..."), this};
      sub_menu->addAction (rename_action);
      rename_action->setObjectName (QStringLiteral ("nbmActConfigRename"));
      connect (rename_action, &QAction::triggered, [this, sub_menu] (bool) {
          rename_configuration (sub_menu);
        });

      if (!is_current)
        {
          auto delete_action = new QAction {tr ("&Delete"), this};
          sub_menu->addAction (delete_action);
      delete_action->setObjectName (QStringLiteral ("nbmActConfigDelete"));
          connect (delete_action, &QAction::triggered, [this, sub_menu] (bool) {
              delete_configuration (sub_menu);
            });
        }
    });

  return sub_menu;
}

auto MultiSettings::impl::get_settings () const -> Dictionary
{
  Dictionary settings;
  for (auto const& key: settings_.allKeys ())
    {
      // filter out multi settings group and empty settings
      // placeholder
      if (!key.contains (multi_settings_root_group)
          && !key.contains (multi_settings_place_holder_key))
        {
          settings[key] = settings_.value (key);
        }
    }
  return settings;
}

void MultiSettings::impl::load_from (Dictionary const& dictionary, bool add_placeholder)
{
  insert (dictionary, add_placeholder);
  settings_.sync ();
}

void MultiSettings::impl::insert (Dictionary const& dictionary, bool add_placeholder)
{
  if (dictionary.size ())
    {
      for (Dictionary::const_iterator iter = dictionary.constBegin ();
           iter != dictionary.constEnd (); ++iter)
        {
          settings_.setValue (iter.key (), iter.value ());
        }
    }
  else if (add_placeholder)
    {
      // add a placeholder key to stop the alternative configuration
      // name from disappearing
      settings_.setValue (multi_settings_place_holder_key, QVariant {});
    }
}

void MultiSettings::impl::select_configuration (QString const& target_name)
{
  // voce 569: un cambio alla volta (via UDP ne puo' arrivare un altro col popup di chiusura aperto)
  if (main_window_ && exit_flag_ && target_name != current_)
    {
      bool changed {false};
      PerformanceTrace::RunId restart_run {0};
      {
        auto const& current_group = settings_.group ();
        if (current_group.size ()) settings_.endGroup ();
        // position to the alternative settings
        SettingsGroup alternatives {&settings_, multi_settings_root_group};
        if (settings_.childGroups ().contains (target_name))
          {
            auto const run = PerformanceTrace::begin_run ("startup", "configuration_switch");
            PerformanceTrace::milestone (run, "switch.requested");
            changed = true;
            // save the target settings
            SettingsGroup target_group {&settings_, target_name};
            new_settings_ = get_settings ();
            restart_run = run;
          }
        if (current_group.size ()) settings_.beginGroup (current_group);
      }
      if (changed)
        {
          // and set up the restart
          previous_ = current_;
          current_ = target_name;
          Q_EMIT parent_->configurationNameChanged (unescape_ampersands (current_));
          restart (RepositionType::save_and_replace, restart_run);
        }
    }
}

void MultiSettings::impl::clone_configuration (QMenu * parent_menu, QMenu const * menu)
{
  auto const& current_group = settings_.group ();
  if (current_group.size ()) settings_.endGroup ();
  auto const& source_name = menu->title ();

  // settings to clone
  Dictionary source_settings;
  if (source_name == current_)
    {
      // grab the data to clone from the current settings
      source_settings = get_settings ();
    }
  SettingsGroup alternatives {&settings_, multi_settings_root_group};
  if (source_name != current_)
    {
      SettingsGroup source_group {&settings_, source_name};
      source_settings = get_settings ();
    }

  // find a new unique name
  QString new_name_root {source_name + " - Copy"};;
  QString new_name {new_name_root};
  unsigned index {0};
  do
    {
      if (index++) new_name = new_name_root + '(' + QString::number (index) + ')';
    }
  while (settings_.childGroups ().contains (new_name) || new_name == current_);
  SettingsGroup new_group {&settings_, new_name};
  load_from (source_settings);

  // insert the new configuration sub menu in the parent menu
  create_sub_menu (parent_menu, new_name, configurations_group_);
  if (current_group.size ()) settings_.beginGroup (current_group);
}

void MultiSettings::impl::clone_into_configuration (QMenu const * menu)
{
  Q_ASSERT (main_window_);
  if (!main_window_) return;

  auto const& current_group = settings_.group ();
  if (current_group.size ()) settings_.endGroup ();
  auto const& target_name = menu->title ();

  // get the current configuration name
  QString current_group_name;
  QStringList sources;
  {
    SettingsGroup alternatives {&settings_, multi_settings_root_group};
    current_group_name = settings_.value (multi_settings_current_name_key).toString ();

    {
      // get the source configuration name for the clone
      sources = settings_.childGroups ();
      sources << current_group_name;
      sources.removeOne (target_name);
    }
  }

  // pick a source configuration
  ExistingNameDialog dialog {sources, main_window_};
  if (sources.size () && (1 == sources.size () || QDialog::Accepted == dialog.exec ()))
    {
      QString source_name {1 == sources.size () ? sources.at (0) : dialog.name ()};
      if (main_window_
          && MessageBox::Yes == MessageBox::query_message (main_window_,
                                                           tr ("Clone Into Configuration"),
                                                           tr ("Confirm overwrite of all values for configuration \"%1\" with values from \"%2\"?")
                                                           .arg (unescape_ampersands (target_name))
                                                           .arg (unescape_ampersands (source_name))))
        {
          // grab the data to clone from
          if (source_name == current_group_name)
            {
              // grab the data to clone from the current settings
              new_settings_ = get_settings ();
            }
          else
            {
              SettingsGroup alternatives {&settings_, multi_settings_root_group};
              SettingsGroup source_group {&settings_, source_name};
              new_settings_ = get_settings ();
            }

          // purge target settings and replace
          if (target_name == current_)
            {
              // restart with new settings
              restart (RepositionType::replace);
            }
          else
            {
              SettingsGroup alternatives {&settings_, multi_settings_root_group};
              SettingsGroup target_group {&settings_, target_name};
              settings_.remove (QString {}); // purge entire group
              load_from (new_settings_);
              new_settings_.clear ();
            }
        }
    }
  if (current_group.size ()) settings_.beginGroup (current_group);
}

void MultiSettings::impl::reset_configuration (QMenu const * menu)
{
  Q_ASSERT (main_window_);
  if (!main_window_) return;

  auto const& target_name = menu->title ();

  if (!main_window_
      || MessageBox::Yes != MessageBox::query_message (main_window_,
                                                       tr ("Reset Configuration"),
                                                       tr ("Confirm reset to default values for configuration \"%1\"?")
                                                       .arg (unescape_ampersands (target_name))))
    {
      return;
    }

  if (target_name == current_)
    {
      // restart with default settings
      new_settings_.clear ();
      restart (RepositionType::replace);
    }
  else
    {
      auto const& current_group = settings_.group ();
      if (current_group.size ()) settings_.endGroup ();
      SettingsGroup alternatives {&settings_, multi_settings_root_group};
      SettingsGroup target_group {&settings_, target_name};
      settings_.remove (QString {}); // purge entire group
      // add a placeholder to stop alternative configuration name
      // being lost
      settings_.setValue (multi_settings_place_holder_key, QVariant {});
      settings_.sync ();
      if (current_group.size ()) settings_.beginGroup (current_group);
    }
}

void MultiSettings::impl::rename_configuration (QMenu * menu)
{
  Q_ASSERT (main_window_);
  if (!main_window_) return;

  auto const& current_group = settings_.group ();
  if (current_group.size ()) settings_.endGroup ();
  auto const& target_name = menu->title ();

  // gather names we cannot use
  // IC8TEM-Claude (22/12, voce 570): il gruppo si chiude prima della finestra: con «Rinomina» aperta il programma continua a
  // girare e quello che salvava (timer, chiusura via UDP) finiva dentro [MultiSettings], cioe' perso
  QStringList invalid_names;
  {
    SettingsGroup alternatives {&settings_, multi_settings_root_group};
    invalid_names = settings_.childGroups ();
    invalid_names << settings_.value (multi_settings_current_name_key).toString ();
  }

  // get the new name
  NameDialog dialog {target_name, invalid_names, main_window_};
  // main_window_ nullo: intanto e' stato accettato un cambio di configurazione via UDP, vale quello
  if (QDialog::Accepted == dialog.exec () && main_window_)
    {
      if (target_name == current_)
        {
          settings_.setValue (QString {multi_settings_root_group} + '/' + multi_settings_current_name_key, dialog.new_name ());
          settings_.sync ();
          current_ = dialog.new_name ();
          Q_EMIT parent_->configurationNameChanged (unescape_ampersands (current_));
        }
      else
        {
          SettingsGroup alternatives {&settings_, multi_settings_root_group};
          // switch to the target group and fetch the configuration data
          Dictionary target_settings;
          {
            // grab the target configuration settings
            SettingsGroup target_group {&settings_, target_name};
            target_settings = get_settings ();
            // purge the old configuration data
            settings_.remove (QString {}); // purge entire group
          }
          // load into new configuration group name
          SettingsGroup target_group {&settings_, dialog.new_name ()};
          load_from (target_settings);
        }
      // change the action text in the menu
      menu->setTitle (dialog.new_name ());
    }
  if (current_group.size ()) settings_.beginGroup (current_group);
}

void MultiSettings::impl::delete_configuration (QMenu * menu)
{
  Q_ASSERT (main_window_);
  auto const& target_name = menu->title ();

  if (target_name == current_)
    {
      return;               // suicide not allowed here
    }
  else
    {
      if (!main_window_
          || MessageBox::Yes != MessageBox::query_message (main_window_,
                                                           tr ("Delete Configuration"),
                                                           tr ("Confirm deletion of configuration \"%1\"?")
                                                           .arg (unescape_ampersands (target_name))))
        {
          return;
        }
      auto const& current_group = settings_.group ();
      if (current_group.size ()) settings_.endGroup ();
      SettingsGroup alternatives {&settings_, multi_settings_root_group};
      SettingsGroup target_group {&settings_, target_name};
      // purge the configuration data
      settings_.remove (QString {}); // purge entire group
      settings_.sync ();
      if (current_group.size ()) settings_.beginGroup (current_group);
    }
  // update the menu
  menu->deleteLater ();
}

// ---- IC8TEM-Claude (22/12, voce 650): copia, rinomina ed elimina senza menu ne' finestre. Ognuna scrive il file una volta
// sola, a lavoro finito: se il programma muore a meta' il profilo resta quello di prima ----
bool MultiSettings::impl::copy_current (QString const& new_name, QVariantMap const& instead)
{
  if (!exit_flag_) return false;   // si sta gia' cambiando
  QSettings s {settings_.fileName (), QSettings::IniFormat};
  if (!s.isWritable ()) return false;   // prima di toccare: se no la modifica restava in memoria e si scriveva piu' tardi
  Dictionary all;
  for (auto const& key : s.allKeys ())
    if (!key.contains (multi_settings_root_group) && !key.startsWith (nbm::fullprof::kHeld)) all[key] = s.value (key);
  for (auto i = instead.constBegin (); i != instead.constEnd (); ++i)   // voce 882
    if (i.value ().isValid ()) all[i.key ()] = i.value (); else all.remove (i.key ());
  s.beginGroup (nbm::fullprof::groupOf (new_name));
  for (auto i = all.constBegin (); i != all.constEnd (); ++i) s.setValue (i.key (), i.value ());
  if (all.isEmpty ()) s.setValue (multi_settings_place_holder_key, QVariant {});
  s.endGroup ();
  s.sync ();
  rebuild_menu ();
  return QSettings::NoError == s.status ();
}

bool MultiSettings::impl::move_group (QString const& name, QString const& new_name)
{
  QSettings s {settings_.fileName (), QSettings::IniFormat};
  Dictionary all;
  s.beginGroup (nbm::fullprof::groupOf (name));
  for (auto const& key : s.allKeys ()) all[key] = s.value (key);
  s.remove (QString {});
  s.endGroup ();
  if (all.isEmpty ()) return false;
  s.beginGroup (nbm::fullprof::groupOf (new_name));
  for (auto i = all.constBegin (); i != all.constEnd (); ++i) s.setValue (i.key (), i.value ());
  s.endGroup ();
  s.sync ();
  return QSettings::NoError == s.status ();
}

bool MultiSettings::impl::rename (QString const& name, QString const& new_name)
{
  if (!exit_flag_) return false;
  if (name == new_name) return true;
  if (name == current_)
    {
      {
        QSettings s {settings_.fileName (), QSettings::IniFormat};
        if (!s.isWritable ()) return false;
        s.setValue (nbm::fullprof::currentKey (), new_name);
        s.sync ();
      }
      current_ = new_name;
      rebuild_menu ();
      Q_EMIT parent_->configurationNameChanged (unescape_ampersands (current_));
      return true;
    }
  if (!parent_->configurations ().contains (name)
      || !QSettings {settings_.fileName (), QSettings::IniFormat}.isWritable ()) return false;
  bool done {false};
  if (0 == name.compare (new_name, Qt::CaseInsensitive))
    {
      // su Windows «qo-100» e «QO-100» sono la stessa chiave e resterebbe scritto come prima: si passa da un nome provvisorio
      auto const temporary = new_name + QStringLiteral (" ~");
      done = move_group (name, temporary);
      done = move_group (temporary, new_name) && done;   // anche se il file non si e' scritto: il nome provvisorio non resta
    }
  else
    {
      done = move_group (name, new_name);
    }
  rebuild_menu ();
  return done;
}

bool MultiSettings::impl::remove (QString const& name)
{
  // quello in uso non si elimina, nemmeno scritto con altre maiuscole
  if (!exit_flag_ || name.isEmpty () || 0 == name.compare (current_, Qt::CaseInsensitive)
      || !parent_->configurations ().contains (name)) return false;
  QSettings s {settings_.fileName (), QSettings::IniFormat};
  if (!s.isWritable ()) return false;
  s.beginGroup (nbm::fullprof::groupOf (name));
  s.remove (QString {});
  s.endGroup ();
  s.sync ();
  rebuild_menu ();
  return QSettings::NoError == s.status ();
}

void MultiSettings::impl::rebuild_menu ()
{
  if (!menu_ || !main_window_) return;
  for (auto * action : menu_->actions ())
    if (auto * sub_menu = action->menu ())
      {
        menu_->removeAction (action);
        sub_menu->deleteLater ();
      }
  create_menu_actions (main_window_, menu_);
}

void MultiSettings::impl::restart (RepositionType type, PerformanceTrace::RunId run)
{
  Q_ASSERT (main_window_);
  if (!run)
    {
      run = PerformanceTrace::begin_run ("startup", "configuration_switch");
      PerformanceTrace::milestone (run, "switch.requested");
    }
  if (RepositionType::save_and_replace != type) previous_ = current_;   // voce 569: il nome non cambia
  restart_run_ = run;
  reposition_type_ = type;
  exit_flag_ = false;
  refused_window_ = main_window_;
  main_window_->close ();
  if (!exit_flag_) main_window_ = nullptr;   // voce 569: se rifiutata la finestra resta e i menu servono ancora
}

// IC8TEM-Claude (22/12, voce 569): prima un «No» lasciava tutto in sospeso: la chiusura vera dopo riapriva il programma con
// l'altra configurazione e, dopo un «Azzera», cancellava le impostazioni
bool MultiSettings::impl::cancel_restart ()
{
  if (exit_flag_) return false;
  exit_flag_ = true;
  // il «No» puo' arrivare dopo restart () (cambio via UDP a popup gia' aperto: close () torna subito): si rimette la finestra
  main_window_ = refused_window_;
  reposition_type_ = RepositionType::unchanged;
  new_settings_.clear ();
  PerformanceTrace::finish_run (restart_run_, "switch.cancelled");
  if (current_ != previous_)
    {
      current_ = previous_;
      Q_EMIT parent_->configurationNameChanged (unescape_ampersands (current_));
    }
  return true;
}
